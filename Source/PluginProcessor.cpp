#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr double minimumReferenceHz = 400.0;
constexpr double maximumReferenceHz = 480.0;
constexpr double detectionTimeoutSeconds = 30.0;
constexpr double minimumStableListenSeconds = 6.0;
}

DeherzAudioProcessor::DeherzAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, juce::Identifier("DEHERZ"), createParameterLayout())
{
    sourceReferenceParameter = parameters.getRawParameterValue(referenceParameterId);
}

juce::AudioProcessorValueTreeState::ParameterLayout DeherzAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ referenceParameterId, 1 },
        "Source A reference",
        juce::NormalisableRange<float>(400.0f, 480.0f, 0.1f),
        440.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    return layout;
}

void DeherzAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    currentSampleRate = sampleRate;
    configuredChannels = juce::jlimit(1, maxChannels, getTotalNumInputChannels());
    scratchCapacity = juce::jmax(1, maximumExpectedSamplesPerBlock);
    outputScratch.assign(static_cast<size_t>(configuredChannels),
                         std::vector<float>(static_cast<size_t>(scratchCapacity), 0.0f));

    stretcher = std::make_unique<signalsmith::stretch::SignalsmithStretch<float>>();
    stretcher->presetDefault(configuredChannels, static_cast<float>(sampleRate), true);
    stretcher->setTransposeFactor(1.0f);
    setLatencySamples(stretcher->inputLatency() + stretcher->outputLatency());

    transposeFactor.reset(sampleRate, 0.04);
    transposeFactor.setCurrentAndTargetValue(1.0f);

    analyzerWindow = std::make_unique<juce::dsp::WindowingFunction<float>>(
        fftSize, juce::dsp::WindowingFunction<float>::hann, false);
    analysisFftBuffer.assign(static_cast<size_t>(fftSize * 2), 0.0f);
    analysisRing.fill(0.0f);
    analysisWrite = analysisFilled = samplesSinceAnalysis = validAnalysisWindows = 0;
    stableAnalysisWindows = 0;
    listeningDurationSamples = 0.0;
    totalHistogramWeight = 0.0;
    detectorElapsedSeconds.store(0.0f, std::memory_order_relaxed);
    detectorResetRequested.store(false, std::memory_order_relaxed);
}

void DeherzAudioProcessor::releaseResources()
{
    stretcher.reset();
    outputScratch.clear();
    analyzerWindow.reset();
    analysisFftBuffer.clear();
}

bool DeherzAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void DeherzAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int inputChannels = juce::jmin(getTotalNumInputChannels(), configuredChannels);
    const int outputChannels = getTotalNumOutputChannels();
    const int totalSamples = buffer.getNumSamples();

    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, totalSamples);

    if (stretcher == nullptr || inputChannels < 1 || totalSamples < 1 || scratchCapacity < 1)
        return;

    if (detectorState.load(std::memory_order_relaxed) == static_cast<int>(DetectionState::listening)
        && detectorResetRequested.exchange(false, std::memory_order_relaxed))
        resetDetectorOnAudioThread();

    const float sourceHz = sourceReferenceParameter != nullptr
        ? sourceReferenceParameter->load(std::memory_order_relaxed) : 440.0f;
    const float targetFactor = 440.0f / juce::jlimit(400.0f, 480.0f, sourceHz);
    transposeFactor.setTargetValue(targetFactor);

    int offset = 0;
    while (offset < totalSamples)
    {
        const int count = juce::jmin(scratchCapacity, totalSamples - offset);
        for (int channel = 0; channel < inputChannels; ++channel)
            stretcherInputs[static_cast<size_t>(channel)] = buffer.getReadPointer(channel, offset);
        for (int channel = 0; channel < inputChannels; ++channel)
            stretcherOutputs[static_cast<size_t>(channel)] = outputScratch[static_cast<size_t>(channel)].data();

        if (detectorState.load(std::memory_order_relaxed) == static_cast<int>(DetectionState::listening))
        {
            for (int i = 0; i < count; ++i)
            {
                if (detectorState.load(std::memory_order_relaxed)
                    != static_cast<int>(DetectionState::listening))
                    break;

                float mono = 0.0f;
                for (int channel = 0; channel < inputChannels; ++channel)
                    mono += stretcherInputs[static_cast<size_t>(channel)][i];
                mono /= static_cast<float>(inputChannels);
                analysisRing[static_cast<size_t>(analysisWrite)] = mono;
                analysisWrite = (analysisWrite + 1) % fftSize;
                analysisFilled = juce::jmin(fftSize, analysisFilled + 1);
                ++samplesSinceAnalysis;
                listeningDurationSamples += 1.0;

                if (analysisFilled == fftSize && samplesSinceAnalysis >= analysisHop)
                {
                    samplesSinceAnalysis = 0;
                    analyseTuningWindow();
                    detectorElapsedSeconds.store(
                        static_cast<float>(listeningDurationSamples / currentSampleRate),
                        std::memory_order_relaxed);
                }

                if (listeningDurationSamples >= currentSampleRate * detectionTimeoutSeconds)
                {
                    finishDetection(true);
                    break;
                }
            }
        }

        // Advance the smoother by audio time, not by one step per callback.
        transposeFactor.skip(count);
        stretcher->setTransposeFactor(transposeFactor.getCurrentValue());
        stretcher->process(stretcherInputs, count, stretcherOutputs, count);

        for (int channel = 0; channel < inputChannels; ++channel)
            buffer.copyFrom(channel, offset, outputScratch[static_cast<size_t>(channel)].data(), count);
        offset += count;
    }
}

void DeherzAudioProcessor::resetDetectorOnAudioThread() noexcept
{
    analysisRing.fill(0.0f);
    analysisWrite = analysisFilled = samplesSinceAnalysis = validAnalysisWindows = 0;
    stableAnalysisWindows = 0;
    listeningDurationSamples = 0.0;
    totalHistogramWeight = 0.0;
    tuningHistogram.fill(0.0);
    recentReferenceEstimates.fill(440.0);
    detectorElapsedSeconds.store(0.0f, std::memory_order_relaxed);
}

void DeherzAudioProcessor::analyseTuningWindow() noexcept
{
    if (analyzerWindow == nullptr || analysisFftBuffer.size() < static_cast<size_t>(fftSize * 2))
        return;

    double energy = 0.0;
    for (int i = 0; i < fftSize; ++i)
    {
        const int ringIndex = (analysisWrite + i) % fftSize;
        const float sample = analysisRing[static_cast<size_t>(ringIndex)];
        analysisFftBuffer[static_cast<size_t>(i)] = sample;
        energy += static_cast<double>(sample) * sample;
    }
    const double rms = std::sqrt(energy / fftSize);
    if (rms < 0.001)
        return;

    std::fill(analysisFftBuffer.begin() + fftSize, analysisFftBuffer.end(), 0.0f);
    analyzerWindow->multiplyWithWindowingTable(analysisFftBuffer.data(), fftSize);
    analyzerFft.performFrequencyOnlyForwardTransform(analysisFftBuffer.data());

    const int firstBin = juce::jmax(2, static_cast<int>(std::ceil(70.0 * fftSize / currentSampleRate)));
    const int lastBin = juce::jmin(fftSize / 2 - 2,
        static_cast<int>(std::floor(1800.0 * fftSize / currentSampleRate)));
    float strongestPeak = 0.0f;
    for (int bin = firstBin; bin <= lastBin; ++bin)
    {
        const float magnitude = analysisFftBuffer[static_cast<size_t>(bin)];
        if (magnitude > analysisFftBuffer[static_cast<size_t>(bin - 1)]
            && magnitude >= analysisFftBuffer[static_cast<size_t>(bin + 1)])
            strongestPeak = juce::jmax(strongestPeak, magnitude);
    }
    if (strongestPeak <= 0.0f)
        return;

    std::array<PitchEstimate, 256> peaks{};
    int peakCount = 0;
    const float threshold = strongestPeak * 0.015f;
    for (int bin = firstBin; bin <= lastBin && peakCount < static_cast<int>(peaks.size()); ++bin)
    {
        const float left = analysisFftBuffer[static_cast<size_t>(bin - 1)];
        const float middle = analysisFftBuffer[static_cast<size_t>(bin)];
        const float right = analysisFftBuffer[static_cast<size_t>(bin + 1)];
        if (middle < threshold || middle <= left || middle < right)
            continue;

        const double logLeft = std::log(std::max(1.0e-12f, left));
        const double logMiddle = std::log(std::max(1.0e-12f, middle));
        const double logRight = std::log(std::max(1.0e-12f, right));
        const double denominator = logLeft - 2.0 * logMiddle + logRight;
        const double offset = std::abs(denominator) > 1.0e-9
            ? juce::jlimit(-0.5, 0.5, 0.5 * (logLeft - logRight) / denominator) : 0.0;
        const double frequency = (bin + offset) * currentSampleRate / fftSize;
        const int midiNote = static_cast<int>(std::llround(69.0 + 12.0 * std::log2(frequency / 440.0)));
        const double reference = frequency / std::exp2((midiNote - 69) / 12.0);
        if (reference < minimumReferenceHz || reference > maximumReferenceHz)
            continue;
        peaks[static_cast<size_t>(peakCount++)] = { reference, std::sqrt(static_cast<double>(middle)) };
    }

    if (peakCount < 3)
        return;

    double windowWeight = 0.0;
    for (int i = 0; i < peakCount; ++i)
        windowWeight += peaks[static_cast<size_t>(i)].weight;
    if (windowWeight <= 0.0)
        return;

    // Let every analysis window contribute equally. Interpolate between 0.01 Hz bins
    // so small frequency changes don't turn into jagged histogram steps.
    for (int i = 0; i < peakCount; ++i)
    {
        const auto& peak = peaks[static_cast<size_t>(i)];
        const double binPosition = (peak.hz - minimumReferenceHz) * 100.0;
        const int lowerBin = juce::jlimit(0, histogramBinCount - 1,
            static_cast<int>(std::floor(binPosition)));
        const int upperBin = juce::jmin(histogramBinCount - 1, lowerBin + 1);
        const double fraction = binPosition - lowerBin;
        const double weight = peak.weight / windowWeight;
        tuningHistogram[static_cast<size_t>(lowerBin)] += weight * (1.0 - fraction);
        tuningHistogram[static_cast<size_t>(upperBin)] += weight * fraction;
        totalHistogramWeight += weight;
    }

    ++validAnalysisWindows;
    const double estimate = getHistogramEstimate();
    recentReferenceEstimates[static_cast<size_t>((validAnalysisWindows - 1) % historySize)] = estimate;
    detectorElapsedSeconds.store(static_cast<float>(listeningDurationSamples / currentSampleRate),
                                 std::memory_order_relaxed);

    if (validAnalysisWindows >= historySize
        && listeningDurationSamples >= currentSampleRate * minimumStableListenSeconds)
    {
        auto stable = recentReferenceEstimates;
        std::sort(stable.begin(), stable.end());
        const double robustSpread = stable[historySize - 3] - stable[2];
        stableAnalysisWindows = robustSpread <= 0.25 ? stableAnalysisWindows + 1 : 0;
        if (stableAnalysisWindows >= 8)
            finishDetection(true);
    }
}

double DeherzAudioProcessor::getHistogramEstimate() const noexcept
{
    if (totalHistogramWeight <= 0.0)
        return 440.0;

    const auto strongest = std::max_element(tuningHistogram.begin(), tuningHistogram.end());
    const int peakBin = static_cast<int>(std::distance(tuningHistogram.begin(), strongest));
    constexpr int neighborhood = 35; // +/- 0.35 Hz around the strongest tuning cluster.
    const int first = juce::jmax(0, peakBin - neighborhood);
    const int last = juce::jmin(histogramBinCount - 1, peakBin + neighborhood);
    double weight = 0.0;
    double weightedHz = 0.0;
    for (int bin = first; bin <= last; ++bin)
    {
        const double value = tuningHistogram[static_cast<size_t>(bin)];
        weight += value;
        weightedHz += value * (minimumReferenceHz + bin * 0.01);
    }
    return weight > 0.0 ? weightedHz / weight : 440.0;
}

void DeherzAudioProcessor::finishDetection(bool acceptBestAvailable) noexcept
{
    if (acceptBestAvailable && validAnalysisWindows >= 20 && totalHistogramWeight > 0.0)
    {
        const double estimate = getHistogramEstimate();
        detectedReferenceHz.store(static_cast<float>(std::round(estimate * 10.0) / 10.0),
                                  std::memory_order_relaxed);
        detectorState.store(static_cast<int>(DetectionState::resultReady), std::memory_order_relaxed);
    }
    else
    {
        detectorState.store(static_cast<int>(DetectionState::noPitch), std::memory_order_relaxed);
    }
}

void DeherzAudioProcessor::startAutodetect() noexcept
{
    detectorResetRequested.store(true, std::memory_order_relaxed);
    detectorState.store(static_cast<int>(DetectionState::listening), std::memory_order_relaxed);
}

void DeherzAudioProcessor::cancelAutodetect() noexcept
{
    detectorState.store(static_cast<int>(DetectionState::idle), std::memory_order_relaxed);
}

DeherzAudioProcessor::DetectionState DeherzAudioProcessor::getDetectionState() const noexcept
{
    return static_cast<DetectionState>(detectorState.load(std::memory_order_relaxed));
}

float DeherzAudioProcessor::getDetectedReference() const noexcept
{
    return detectedReferenceHz.load(std::memory_order_relaxed);
}

float DeherzAudioProcessor::getDetectionElapsedSeconds() const noexcept
{
    return detectorElapsedSeconds.load(std::memory_order_relaxed);
}

void DeherzAudioProcessor::consumeDetectionResult() noexcept
{
    int expected = static_cast<int>(DetectionState::resultReady);
    detectorState.compare_exchange_strong(expected, static_cast<int>(DetectionState::idle),
                                          std::memory_order_relaxed);
}

juce::AudioProcessorEditor* DeherzAudioProcessor::createEditor()
{
    return new DeherzAudioProcessorEditor(*this);
}

void DeherzAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    const auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destinationData);
}

void DeherzAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DeherzAudioProcessor();
}


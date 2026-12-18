#pragma once

#if defined(__APPLE__)
// Signalsmith's Accelerate backend includes vecLib, whose global Point types
// conflict with JUCE's Point when JUCE's generated header adds using namespace juce.
#include <vecLib/vecLib.h>
#endif

#include <JuceHeader.h>
#include <signalsmith-stretch/signalsmith-stretch.h>

#include <array>
#include <atomic>
#include <memory>
#include <utility>
#include <vector>

class DeherzAudioProcessor final : public juce::AudioProcessor
{
public:
    DeherzAudioProcessor();
    ~DeherzAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    static constexpr const char* referenceParameterId = "sourceReferenceHz";
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    enum class DetectionState : int { idle = 0, listening = 1, resultReady = 2, noPitch = 3 };
    void startAutodetect() noexcept;
    void cancelAutodetect() noexcept;
    DetectionState getDetectionState() const noexcept;
    float getDetectedReference() const noexcept;
    float getDetectionElapsedSeconds() const noexcept;
    void consumeDetectionResult() noexcept;

private:
    static constexpr int fftOrder = 15;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int analysisHop = 4096;
    static constexpr int histogramBinCount = 8001;
    static constexpr int historySize = 16;
    static constexpr int maxChannels = 2;

    struct PitchEstimate { double hz = 0.0; double weight = 0.0; };

    void analyseTuningWindow() noexcept;
    void resetDetectorOnAudioThread() noexcept;
    void finishDetection(bool acceptBestAvailable) noexcept;
    double getHistogramEstimate() const noexcept;

    std::unique_ptr<signalsmith::stretch::SignalsmithStretch<float>> stretcher;
    std::vector<std::vector<float>> outputScratch;
    std::array<const float*, maxChannels> stretcherInputs{};
    std::array<float*, maxChannels> stretcherOutputs{};
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> transposeFactor;
    std::atomic<float>* sourceReferenceParameter = nullptr;
    double currentSampleRate = 44100.0;
    int scratchCapacity = 0;
    int configuredChannels = 0;

    juce::dsp::FFT analyzerFft{ fftOrder };
    std::unique_ptr<juce::dsp::WindowingFunction<float>> analyzerWindow;
    std::array<float, fftSize> analysisRing{};
    std::vector<float> analysisFftBuffer;
    std::array<double, histogramBinCount> tuningHistogram{};
    std::array<double, historySize> recentReferenceEstimates{};
    int analysisWrite = 0;
    int analysisFilled = 0;
    int samplesSinceAnalysis = 0;
    int validAnalysisWindows = 0;
    int stableAnalysisWindows = 0;
    double listeningDurationSamples = 0.0;
    double totalHistogramWeight = 0.0;
    std::atomic<bool> detectorResetRequested{ false };
    std::atomic<int> detectorState{ static_cast<int>(DetectionState::idle) };
    std::atomic<float> detectedReferenceHz{ 440.0f };
    std::atomic<float> detectorElapsedSeconds{ 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeherzAudioProcessor)
};


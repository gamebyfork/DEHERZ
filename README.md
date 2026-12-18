# DEHERZ

DEHERZ corrects the tuning of audio material to A = 440 Hz. The plugin changes pitch while preserving tempo. The original A frequency can be entered manually or detected automatically from stable tonal fragments (up to 30 seconds).

Formats: Windows — VST3; macOS — VST3 and AU; Linux — VST3 and LV2. Standalone is not built.

The plugin applies the ratio `440 / original A frequency`. The build is performed via CMake and the native toolchain of the target OS. Quick guide: [docs/QuickStart.txt](docs/QuickStart.txt). The source code is distributed under AGPLv3; notices: [docs/ThirdPartyNotices.txt](docs/ThirdPartyNotices.txt).

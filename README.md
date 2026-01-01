# Stereo Shaper VST3 Plugin

This is a JUCE-based VST3 plugin that mimics the functionality of the Fruity Stereo Shaper.

<p align="center">
  <img src="Stereo-Shaper.png" alt="Stereo-Shaper.png" />
</p>

## Features

- **4 Mixing Sliders**: Control the level of Left->Left, Left->Right, Right->Left, and Right->Right mixing.
  - **Middle**: Mute.
  - **Up**: Normal Phase. (Halfway = 0dB, Top = +12dB)
  - **Down**: Inverted Phase. (Halfway = 0dB Inverted, Bottom = +12dB Inverted)
- **Delay Knob**: Adds a delay to the Left (negative) or Right (positive) channel (-50ms to +50ms).
- **Phase Knob**: Controls an All-Pass Filter to shift the phase of the signal.
- **Pre/Post Switch**: Determines if the Delay/Phase effects are applied before or after the mixing matrix.

## Build Instructions

### Prerequisites
- Windows: **Visual Studio 2022 or 2026** with "Desktop development with C++" workload installed. (JUCE requires MSVC on Windows; MinGW is not supported).
- CMake (3.15 or higher)
- Git
- Ninja (Recommended for faster builds)

### Building on Windows

1. Open a terminal (Command Prompt or PowerShell).
2. **Important**: Initialize the Visual Studio environment variables by calling `vcvarsall.bat`.
3. Navigate to the project directory.
4. Run the following commands:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The compiled VST3 plugin will be located in `build\StereoShaper_artefacts\Release\VST3\Stereo Shaper.vst3\Contents\x86_64-win`.

### Building on macOS

While the compiled Windows binary (`.vst3`) cannot be used on macOS, the source code is fully cross-platform. To build for macOS:

1.  Install **Xcode** (from the App Store).
2.  Open a terminal in the project directory.
3.  Run:

```bash
cmake -B build -G Xcode -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

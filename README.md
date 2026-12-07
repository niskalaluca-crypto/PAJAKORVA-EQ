# PAJAKORVA EQ

A native JUCE 8 eight-band parametric equalizer plugin, built with CMake for VST3 and Standalone.

## Build

Requires CMake 3.22+, a C++17 compiler, Git (for JUCE FetchContent), and the platform's supported plugin build tools.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target PAJAKORVA_EQ_VST3 PAJAKORVA_EQ_Standalone
```

The three artwork files currently present in this repository (`knob.jpg`, `plugin-background.jpg`, `plugin-logo.jpg`) are embedded into the plugin via JUCE BinaryData, so the UI works in both plugin and standalone builds without external asset paths. `Assets/README.md` documents the current filenames and the requested WebP naming discrepancy.

## Features

- Eight independent, realtime peaking EQ bands with frequency, gain, Q, and enable controls.
- Stereo processing with a pre-EQ FFT spectrum display and a calculated EQ response curve.
- JUCE 8 CMake project generating VST3 and Standalone targets.

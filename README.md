# Delay Catcher

Slip-buffer delay / pitch-slipper plugin (VST3 + standalone), a from-scratch C++/JUCE reimplementation
inspired by the structure of the "Slippy" Max for Live device. Built for guitar in LUNA, usable in any VST3 host.

## Build on Windows
Needs: Visual Studio 2022 (Desktop C++ workload) and CMake 3.22+, plus git (JUCE is downloaded by CMake).

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

Output: `build/DelayCatcher_artefacts/Release/VST3/Delay Catcher.vst3`
Copy that folder to `C:\Program Files\Common Files\VST3\`, then rescan plug-ins in LUNA.

No local toolchain? Push this folder to a GitHub repo; the included workflow builds the VST3 and
attaches it as a downloadable artifact.

## Layout
- `Source/DelayCatcherEngine.h`  DSP (no JUCE dependency)
- `Source/PluginProcessor.*`     parameters, host tempo, randomise logic
- `Source/PluginEditor.*`        UI
- `test/engine_test.cpp`         standalone DSP test (g++ -std=c++17 test/engine_test.cpp)

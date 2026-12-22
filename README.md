# RandomMidi

A JUCE-based MIDI plugin project.

## Overview

RandomMidi is a JUCE C++ plugin that generates random MIDI events. It demonstrates basic JUCE plugin development including:

- Audio plugin framework (VST3, AU, AAX)
- MIDI processing
- GUI interface

## Tutorial steps

The plugin sources are kept step by step under `Source/`:

- `Source/step01` — original built-in JUCE editor (`TextButton` + `Label`)
- `Source/step02` — skinned rack-panel editor using `Assets/module_2u.jpeg`, with an overlaid push-button and seven-segment LED display

CMake builds `step02` by default. To build another step, pass its folder name:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRANDOMMIDI_STEP=step02
cmake --build build
```

To rebuild the original editor:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRANDOMMIDI_STEP=step01
cmake --build build
```

See [`docs/skinning-guide.md`](docs/skinning-guide.md) for the guide on changing from the built-in GUI to the skinned GUI.

## Building

The project is built with CMake and JUCE 9.0.7. CMake uses a local JUCE checkout if found in `-DJUCE_DIR=...`, `$JUCE_DIR`, `./JUCE` or `~/JUCE`, and otherwise downloads JUCE automatically via FetchContent.

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

You can also use the provided presets:

```bash
cmake --preset release --fresh
cmake --build --preset release
```

Built plugins and the standalone application are placed under `build/`.

## License

See LICENSE for details.
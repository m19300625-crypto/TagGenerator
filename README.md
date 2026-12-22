# TagGenerator - Producer Tag Generator VST3 Plugin

[![Build Status](https://github.com/SEU_USUARIO/TagGenerator/actions/workflows/build.yml/badge.svg)](https://github.com/SEU_USUARIO/TagGenerator/actions)
[![Latest Release](https://img.shields.io/github/v/release/SEU_USUARIO/TagGenerator)](https://github.com/SEU_USUARIO/TagGenerator/releases)

A professional VST3/AU/Standalone/CLAP plugin for generating producer tags for Trap, Drill, Hip-Hop, and other genres. Features system TTS integration with a comprehensive FX chain editor.

## 🚀 Quick Start (No Local Build!)

**Download pre-built binaries from [Releases](https://github.com/SEU_USUARIO/TagGenerator/releases):**

| Platform | Formats |
|----------|---------|
| **Windows** | VST3 |
| **macOS** | VST3, AU, Standalone App |
| **Linux** | VST3, CLAP, Standalone |

> Built automatically on every push via GitHub Actions - zero setup required!

## Features

- **System TTS Integration**: Uses Windows SAPI / macOS SpeechSynthesis for voice generation
- **Visual FX Chain Editor**: Drag-and-drop rack-style interface with 8 built-in effects
- **20+ Factory Presets**: Metro Boomin, Wheezy, Southside, Tay Keith, DJ Khaled, Pi'erre Bourne, UK Drill, Rage, Boom Bap, Plugg, Cloud Rap, and creative presets
- **MIDI Triggering**: Play tags via MIDI notes (configurable range/channel)
- **Export to WAV**: Drag generated tags directly to your DAW
- **Real-time Parameter Automation**: All parameters automatable via host

## FX Modules (in default chain order)

1. **Pitch Shift** - ±24 semitones with formant preservation
2. **Formant Shift** - Gender/creature/robot/alien modes
3. **Vocoder** - 8-32 bands, multiple carriers (noise, saw, pulse, FM, sidechain)
4. **Distortion** - Soft/Hard clip, Tube, Tape, Wavefold, Bitcrush, Rectify, Fuzz
5. **Filter** - LP/HP/BP/Notch/Peak/Shelves with drive, envelope follower, LFO
6. **Compressor** - Single/Multi-band (3/4), Upward, Parallel, Sidechain, Saturation
7. **Delay** - Mono/Stereo/Ping-Pong/Multi-Tap/Reverse, tempo-sync, modulation
8. **Reverb** - Plate/Hall/Room/Chamber/Spring/Shimmer/Nonlinear/Reverse

## Building

### Option A: GitHub Actions (Recommended - Zero Setup!)
1. Fork this repo
2. Go to **Actions** tab → Enable workflows
3. Push to main or create a **Release**
4. Download artifacts from **Actions** run or **Releases** page

### Option B: Local Build

#### Prerequisites
- **CMake** 3.22+
- **C++20** compatible compiler
- **JUCE** 7.0+ (clone from https://github.com/juce-framework/JUCE)

#### Windows (Visual Studio 2022 or Build Tools)
```powershell
git clone https://github.com/juce-framework/JUCE.git
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=../JUCE -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
# Output: build/TagGenerator_artefacts/Release/VST3/TagGenerator.vst3
```

#### macOS (Universal)
```bash
git clone https://github.com/juce-framework/JUCE.git
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=../JUCE \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --parallel
# Output: VST3, AU, Standalone App
```

#### Linux
```bash
sudo apt-get install libfreetype6-dev libx11-dev libxinerama-dev libxcursor-dev \
                     libxrandr-dev libasound2-dev libjack-jackd2-dev \
                     libwebkit2gtk-4.1-dev
git clone https://github.com/juce-framework/JUCE.git
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=../JUCE -DJUCE_BUILD_CLAP=ON
cmake --build build --config Release --parallel
# Output: VST3, CLAP, Standalone
```

### Build Scripts Included
- `build_windows.bat` - Windows one-click build
- `build_unix.sh` - macOS/Linux one-click build

## Installation

### Windows
Copy `TagGenerator.vst3` to:
- `C:\Program Files\Common Files\VST3\` (system-wide)
- `%LOCALAPPDATA%\Programs\Common Files\VST3\` (user)

### macOS
Copy to:
- `/Library/Audio/Plug-ins/VST3/` (VST3)
- `/Library/Audio/Plug-ins/Components/` (AU)

## Usage

1. **Load the plugin** on an instrument track (it's a generator, not an effect)
2. **Enter tag text** in the text box (e.g., "YOUNG METRO", "WHEEZY OUTTA HERE")
3. **Select a preset** from the dropdown or customize parameters
4. **Click GENERATE** to synthesize the tag
5. **Click PLAY** to preview, or **EXPORT** to save as WAV
6. **Enable MIDI Trigger** to play tags via MIDI notes (default C2-B2)

### MIDI Mapping
- Default trigger range: C2 (36) to B2 (47) - one octave
- Each note triggers a new generation with current text
- Channel: Omni (0) or specific (1-16)

### Drag & Drop
- Drag preset JSON files onto the plugin to import
- Export presets by right-clicking the preset dropdown (planned)

## Architecture

```
TagGenerator/
├── CMakeLists.txt
├── Source/
│   ├── PluginProcessor.h/cpp      # Main audio processor
│   ├── PluginEditor.h/cpp         # GUI with visual FX chain
│   ├── TTS/
│   │   ├── TTSEngine.h/cpp        # Abstract TTS interface
│   │   ├── WindowsTTS.cpp         # SAPI implementation
│   │   └── MacOSTTS.mm            # NSSpeechSynthesizer
│   ├── FX/
│   │   ├── FXModule.h             # Base module class
│   │   ├── PitchShift.h           # Pitch/formant shifting
│   │   ├── FormantShift.h         # Formant manipulation
│   │   ├── Vocoder.h              # Channel vocoder
│   │   ├── Distortion.h           # Multiple algorithms
│   │   ├── Delay.h                # Multi-mode delay
│   │   ├── Reverb.h               # Algorithmic reverb
│   │   ├── Filter.h               # Multi-mode filter
│   │   └── Compressor.h           # Multi-band compressor
│   ├── Presets/
│   │   ├── PresetManager.h/cpp    # Preset system
│   │   └── (factory presets in code)
│   └── Utils/
│       └── AudioBufferUtils.h     # Audio utilities
└── Resources/
    └── StylePresets.json          # Additional presets
```

## Customization

### Adding New Presets
Edit `Source/Presets/PresetManager.cpp` and add new `create*Preset()` methods, or export from the plugin UI.

### Adding New FX Modules
1. Create new class inheriting from `FXModuleBase`
2. Implement `prepareInternal`, `resetInternal`, `processInternal`
3. Register in `PluginProcessor` constructor
4. Add to default chain order

### Custom TTS Engine
Implement `TTSEngine` interface and register in `TTSEngine::create()`

## License

MIT License - See LICENSE file for details.

## Credits

- **JUCE Framework** - Cross-platform C++ audio framework
- **Windows SAPI / macOS SpeechSynthesis** - System TTS engines
- **RubberBand Library** (optional) - High-quality pitch shifting

## Roadmap

- [ ] Neural TTS integration (Piper/Coqui)
- [ ] Sample-based vocal engine
- [ ] Spectral FX modules
- [ ] Macro controls / Morphing
- [ ] Cloud preset sharing
- [ ] AAX format support
- [ ] Linux VST3/CLAP support

## Support

For issues, feature requests, or contributions, please open an issue on GitHub.
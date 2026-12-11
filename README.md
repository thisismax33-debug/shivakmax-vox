# SHIVAKMAX - Voice to MIDI VST3 Plugin

## Overview
SHIVAKMAX is a VST3 plugin that converts incoming audio (voice, instrument) to MIDI events in real-time.

## Features
- Real-time pitch detection using autocorrelation algorithm
- Automatic BPM detection from audio input
- Note segmentation with timing grid
- Key detection (automatic or manual)
- Pitch correction with snap modes (off/soft/perfect)
- MIDI output to DAW
- Chord mode support (13 chord types)
- Tempo-synced timing (40-240 BPM)
- Fine tune adjustment (-50 to +50 cents)

## Installation
1. Load the plugin in your DAW (FL Studio, Ableton Live, etc.)
2. Enable audio input to the plugin track
3. Enable MIDI output
4. Adjust parameters as needed

## Parameters

| Parameter | Range | Description |
|-----------|-------|-------------|
| Source | voice/instrument | Input type - affects frequency detection range |
| Key | auto/C maj...B min | Key detection mode or manual selection |
| Note snap | off/soft/perfect | Pitch correction mode |
| Catch level | low/mid/high | Minimum note amplitude threshold |
| Timing grid | off/1/8/16/32 | Quantize timing to grid |
| Tempo | 40-240 BPM | Project tempo for timing grid |
| **Auto BPM** | off/on | **Automatic tempo detection from audio** |
| Tuning | off/auto | Automatic pitch correction |
| Fine tune | -50 to +50 cents | Manual pitch shift |
| Feel | natural/tight | Preserve pitch slides or straight notes |
| Chord | off/major...power | Chord augmentation |
| Octave | -1/0/+1 | Transpose overall |

## Building from Source

### Prerequisites
- Visual Studio 2019 or 2022
- VST3 SDK from Steinberg (free developer account required)
- CMake 3.15+

### Build Steps
1. Download VST3 SDK from https://www.steinberg.net/vst3sdk
2. Set VST3_SDK_ROOT environment variable
3. Run build.bat or use CMake manually

### Build Output
After successful build: `build/ShivakMax.vst3`

## Usage
1. Load plugin on any track
2. Enable audio input to the track
3. The plugin will process incoming audio and output MIDI events
4. Use Auto BPM to automatically detect tempo from your recording
5. Adjust other parameters to refine the MIDI output

## Version History
- **v0.1** - Initial release with full feature set including Auto BPM detection

## License
Your license here

## Support
For issues and feature requests, please open an issue on the project page.
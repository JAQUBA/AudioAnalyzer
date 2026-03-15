# Audio Signal Generator & Analyzer

Native Windows desktop application for audio signal generation and analysis. Generates waveforms through the sound card output, captures audio from line-in, and displays real-time comparison charts with phase inversion support.

![Platform](https://img.shields.io/badge/platform-Windows%2010+-blue)
![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![License](https://img.shields.io/badge/license-MIT-green)

## Features

- **Signal Generator** — Sine, sawtooth, triangle, square wave, and white noise
- **Frequency Control** — Logarithmic slider: 20 Hz – 20 kHz
- **Amplitude Control** — Linear slider: 0–100%
- **Real-time Charts** — Output, input, and comparison (difference) waveforms
- **Phase Inversion** — 180° inversion for loopback cancellation testing
- **Device Selection** — Choose output and input audio devices independently
- **Dark UI** — Catppuccin Mocha-inspired color theme

## Screenshot

```
┌─ Audio Signal Generator & Analyzer ──────────────────────┐
│ GENERATOR SYGNAŁU                                        │
│ Wyjście: [Select ▼ device] [Start] [Stop]  Status: ...  │
│ Przebieg: [Select ▼ waveform]                            │
│ Częstotliwość: ═══════════╪══════════  440 Hz            │
│ Amplituda:     ═══════════╪══════════  50%               │
│                                                           │
│ ANALIZATOR                                                │
│ Wejście: [Select ▼ device] [Start] [Stop] ☐ Inwersja    │
│                                                           │
│ ┌──────── Sygnał wyjściowy ──────────┐                   │
│ └────────────────────────────────────┘                   │
│ ┌──────── Sygnał wejściowy ──────────┐                   │
│ └────────────────────────────────────┘                   │
│ ┌──────── Porównanie ────────────────┐                   │
│ └────────────────────────────────────┘                   │
└──────────────────────────────────────────────────────────┘
```

## Use Cases

- **Audio Equipment Testing** — Verify signal integrity through amplifiers, mixers, or cables
- **Loopback Testing** — Connect output to input, enable phase inversion → comparison should show near-zero (signal cancellation)
- **Sound Card Characterization** — Measure frequency response and distortion
- **Educational** — Visualize different waveform types and their behavior

## Requirements

- Windows 10 or later
- Sound card with output (speakers/line-out) and input (line-in/microphone)
- [PlatformIO](https://platformio.org/) for building

## Building

```bash
# Build
pio run -e windows_x86

# Build and Run
pio run -e windows_x86 -t upload
```

## Dependencies

| Dependency | Description |
|---|---|
| [JQB_WindowsLib](https://github.com/JAQUBA/JQB_WindowsLib) | C++ Windows UI library (auto-downloaded by PlatformIO) |
| [JQB_MinGW](https://github.com/JAQUBA/JQB_MinGW) | MinGW build platform for PlatformIO |

All dependencies are downloaded automatically during the first build.

## Architecture

```
WaveGen ──► AudioEngine (waveOut) ──► Sound Card Output
                                           │
                                     (loopback cable)
                                           │
Sound Card Input ──► AudioEngine (waveIn) ──► Snapshot
         │
         ▼
   UI Charts (output / input / comparison)
```

### Audio Parameters

| Parameter | Value |
|---|---|
| Sample rate | Auto-negotiated (192k → 96k → 48k → 44.1k Hz) |
| Bit depth | 16-bit PCM |
| Channels | Mono |
| Buffer size | 4096 samples |
| Buffering | Triple-buffering |
| Chart update | ~30 FPS |

## Project Structure

```
AudioAnalyzer/
├── platformio.ini          # Build configuration
├── resources/
│   ├── app.manifest        # Windows Common Controls v6
│   ├── resources.rc        # Application resources (icon, manifest)
│   └── icon.ico            # Application icon
├── LICENSE                 # MIT License
└── src/
    ├── main.cpp            # Entry point (setup/loop)
    ├── AppState.h/.cpp     # Global state and helpers
    ├── AppUI.h/.cpp        # UI component creation
    └── theme.h             # Color palette
```

## License

MIT — see [LICENSE](LICENSE) for details.

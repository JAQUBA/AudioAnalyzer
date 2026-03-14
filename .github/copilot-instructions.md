# Audio Signal Generator & Analyzer — Copilot Instructions

## Project

Native Windows desktop application for audio signal generation (via sound card output) and signal analysis (via line-in input). Generates waveforms, captures input, and displays real-time comparison charts with phase inversion support.

Built with **PlatformIO** using [JQB_WindowsLib](https://github.com/JAQUBA/JQB_WindowsLib) and [JQB_MinGW](https://github.com/JAQUBA/JQB_MinGW) platform.

---

## Architecture & Technology

| Parameter | Value |
|---|---|
| Language | **C++17** |
| Platform | **Windows 10+ (x64)** |
| GUI | **WinAPI** (via JQB_WindowsLib) |
| Audio | **Windows MME** (waveOut / waveIn) |
| Build system | **PlatformIO** (`platform = native` via JQB_MinGW) |
| Compiler | **MinGW GCC** |
| Linking | Static |

---

## Module Responsibilities

| Module | File(s) | Responsibility |
|--------|---------|----------------|
| **main** | `main.cpp` | `setup()` / `loop()` — window creation, polling, chart updates |
| **AppState** | `AppState.h/.cpp` | Global state, variables, helpers (enumDevices, pollTrackbars, updateCharts, start/stop) |
| **AppUI** | `AppUI.h/.cpp` | `createUI(SimpleWindow*)` — all UI components with dark theme |
| **theme** | `theme.h` | Catppuccin Mocha-inspired color palette defines |

### Library Components (JQB_WindowsLib)

| Component | Include | Purpose |
|-----------|---------|---------|
| **AudioEngine** | `<IO/Audio/AudioEngine.h>` | waveOut/waveIn with threaded double-buffering and snapshots |
| **WaveGen** | `<IO/Audio/WaveGen.h>` | Waveform synthesis (sine, sawtooth, triangle, square, white noise) |
| **Chart** | `<UI/Chart/Chart.h>` | Real-time GDI chart with time window and auto-scale |
| **SimpleWindow** | `<UI/SimpleWindow/SimpleWindow.h>` | Main window (singleton) |
| **Label, Button, Select, CheckBox** | `<UI/*/...>` | Standard UI components |

---

## Audio Pipeline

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
| Sample rate | 44100 Hz |
| Bit depth | 16-bit PCM |
| Channels | Mono |
| Buffer size | 2048 samples |
| Buffering | Double-buffering (2 buffers × output + 2 × input) |
| Downsample | 8:1 (256 samples per snapshot) |
| Threading | `CreateThread` + `CALLBACK_EVENT` |

### Waveform Types

| Enum | Name |
|------|------|
| `WAVE_SINE` | Sine wave |
| `WAVE_SAWTOOTH` | Sawtooth wave |
| `WAVE_TRIANGLE` | Triangle wave |
| `WAVE_SQUARE` | Square wave |
| `WAVE_WHITE_NOISE` | White noise |

---

## UI Layout

```
┌─ Audio Signal Generator & Analyzer ─────────────── 900×750 ┐
│ ▶ GENERATOR SYGNAŁU                                        │
│ Wyjście: [Select ▼ device    ] [Start] [Stop] Status: ... │
│ Przebieg: [Select ▼ waveform ]                             │
│ Częstotliwość: ═══════════╪══════════  440 Hz              │
│ Amplituda:     ═══════════╪══════════  50%                 │
│ ──────────────────────────────────────────────────────────  │
│ ▶ ANALIZATOR                                               │
│ Wejście: [Select ▼ device    ] [Start] [Stop] ☐ Inwersja  │
│ ──────────────────────────────────────────────────────────  │
│ Sygnał wyjściowy (generator)                               │
│ ┌──────────── Chart: Output ─────────────┐  130 px         │
│ └────────────────────────────────────────┘                  │
│ Sygnał wejściowy (line-in)                                 │
│ ┌──────────── Chart: Input ──────────────┐  130 px         │
│ └────────────────────────────────────────┘                  │
│ Porównanie (wyjście − wejście)                             │
│ ┌──────────── Chart: Compare ────────────┐  130 px         │
│ └────────────────────────────────────────┘                  │
└────────────────────────────────────────────────────────────┘
```

Sections are separated by etched horizontal lines. Charts are 130 px tall each.

### Dark Theme (Catppuccin Mocha)

Defined in `theme.h`:

| Constant | RGB | Purpose |
|----------|-----|---------|
| `CLR_BG` | (24, 24, 37) | Window background |
| `CLR_SURFACE` | (36, 36, 52) | Surface elements |
| `CLR_TEXT` | (205, 214, 244) | Primary text |
| `CLR_SUBTEXT` | (166, 173, 200) | Secondary text |
| `CLR_ACCENT` | (137, 180, 250) | Section headers |
| `CLR_GREEN` | (166, 227, 161) | Start buttons |
| `CLR_RED` | (243, 139, 168) | Stop buttons |
| `CLR_YELLOW` | (249, 226, 175) | Value labels |
| `CLR_CHART_OUT` | (137, 180, 250) | Output chart line |
| `CLR_CHART_IN` | (166, 227, 161) | Input chart line |
| `CLR_CHART_CMP` | (250, 179, 135) | Comparison chart line |

### Frequency Slider

Logarithmic mapping: position 0–1000 → frequency 20 Hz – 20 kHz

```cpp
double freq = 20.0 * pow(1000.0, pos / 1000.0);
```

### Phase Inversion

When "Inwersja fazy" checkbox is enabled:
- Input chart displays `−sample` (inverted)
- Comparison chart: `output − (−input)` = `output + input`
- Use case: loopback testing — if output = input, comparison shows cancellation (near zero)

---

## Signal Comparison

The comparison chart shows the **difference** between output and displayed input:

| Inversion OFF | `comparison = output - input` |
|---|---|
| Inversion ON | `comparison = output - (-input) = output + input` |

This allows testing signal integrity through loopback cables or audio equipment.

---

## Project Structure

```
AudioAnalyzer/
├── platformio.ini              # PlatformIO config
├── app.manifest                # Windows Common Controls v6
├── resources.rc                # Icon + manifest resource
├── resources/
│   └── icon.ico                # Application icon (sine wave)
├── .github/
│   └── copilot-instructions.md # This file
└── src/
    ├── main.cpp                # setup() / loop() entry points
    ├── AppState.h              # Global state declarations
    ├── AppState.cpp            # Global state + helpers implementation
    ├── AppUI.h                 # createUI() declaration
    ├── AppUI.cpp               # UI component creation
    └── theme.h                 # Color palette defines
```

---

## Building

```bash
# Build
pio run -e windows_x86

# Run
pio run -e windows_x86 -t upload
```

### Dependencies

| Dependency | Source |
|---|---|
| JQB_WindowsLib | `https://github.com/JAQUBA/JQB_WindowsLib.git` |
| JQB_MinGW | `https://github.com/JAQUBA/JQB_MinGW.git` (platform) |

The library automatically links `gdi32`, `comctl32`, and `winmm`.

---

## Copilot Guidelines

1. **C++17** — standard added automatically by library, do not declare manually
2. **Three main functions:** `init()`, `setup()`, `loop()` — global, not in a class
3. **SimpleWindow is singleton** — do not create a second one
4. **Label takes `wchar_t*`** — other components use UTF-8 `char*`
5. **Trackbars (`msctls_trackbar32`)** — raw WinAPI (not in JQB_WindowsLib), created via `CreateWindowExW`
6. **AudioEngine/WaveGen** — from library `<IO/Audio/...>`, not local files
7. **winmm** — linked automatically by library's `compile_resources.py`
8. **MinGW.org compat:** Use `CreateThread` (not `std::thread`), `_snwprintf` (not `swprintf_s`), `jqb_compat::to_wstring` (not `std::to_wstring`)
9. **Explicit Wide WinAPI:** `CreateWindowExW`, `SendMessageW`, `_snwprintf` etc.
10. **Thread safety:** AudioEngine snapshots are protected by `CRITICAL_SECTION` — safe to call `getOutputSnapshot`/`getInputSnapshot` from `loop()`
11. **Do not delete** components added to SimpleWindow — window manages their memory
12. **Dark theme:** Use constants from `theme.h` (CLR_* prefix)
13. **Polling pattern:** `loop()` runs at ~30 FPS (33ms throttle), polls trackbar positions and chart data
14. **Chart batch rendering:** Use `addDataPoints()` for audio buffers — each batch marks `isNewSegment` on first point so Chart breaks the line between non-contiguous batches (no diagonal artifacts)
15. **Data thinning:** Snapshot (256 samples) is thinned 4:1 → 64 points per chart update to reduce rendering load

### Adding New Waveform Types

1. Add enum value in `WaveGen.h` (before `WAVE_COUNT`)
2. Add case in `WaveGen::fillBuffer()` switch
3. Add name to `waveformNames` vector in `AppState.cpp`

### Adding New Chart

1. Declare `extern Chart*` in `AppState.h`, define in `AppState.cpp`
2. Create in `AppUI.cpp` → `createUI()` with `setTimeWindow()`, `setRefreshRate()`, `setColors()`
3. Feed data in `updateCharts()` in `AppState.cpp`

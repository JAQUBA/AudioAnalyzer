// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

// ============================================================================
// AppState — Globalny stan aplikacji, zmienne wspoldzielone, funkcje pomocnicze
// ============================================================================
#ifndef APP_STATE_H
#define APP_STATE_H

#include <windows.h>
#include <cstdint>
#include <vector>
#include <string>

// Forward declarations
class SimpleWindow;
class Label;
class Select;
class Button;
class Chart;
class CheckBox;

#include <IO/Audio/AudioEngine.h>

// ============================================================================
// Komponenty UI
// ============================================================================
extern SimpleWindow*   window;
extern Chart*          chartOutput;
extern Chart*          chartInput;
extern Chart*          chartCompare;
extern Label*          lblFreqValue;
extern Label*          lblAmpValue;
extern Label*          lblStatus;
extern Select*         selOutputDevice;
extern Select*         selInputDevice;
extern Select*         selWaveform;
extern CheckBox*       chkInvertPhase;

// Trackbar — raw WinAPI (brak w JQB_WindowsLib)
extern HWND            hTrackFreq;
extern HWND            hTrackAmp;

// ============================================================================
// Obiekty aplikacji
// ============================================================================
extern AudioEngine     audioEngine;

// ============================================================================
// Stan
// ============================================================================
extern bool            invertPhase;
extern DWORD           lastPollTime;
extern int             lastFreqPos;
extern int             lastAmpPos;
extern double          currentFreq;

extern std::vector<std::string> outputDeviceNames;
extern std::vector<std::string> inputDeviceNames;
extern std::vector<std::string> waveformNames;

// Przechowywanie ostatnich danych do porownania
extern double          lastOutputBuf[AUDIO_SNAPSHOT_SIZE];
extern double          lastInputBuf[AUDIO_SNAPSHOT_SIZE];
extern int             lastOutputCount;
extern int             lastInputCount;
extern bool            hasLastOutput;
extern bool            hasLastInput;

// ============================================================================
// Funkcje
// ============================================================================
void enumDevices();
void pollTrackbars();
void updateCharts();
void updateTimeWindow(double freq);
void startOutput();
void stopOutput();
void startInput();
void stopInput();

#endif // APP_STATE_H

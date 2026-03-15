// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

// ============================================================================
// AppState — Implementacja stanu globalnego
// ============================================================================
#include "AppState.h"
#include "theme.h"

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>
#include <UI/Label/Label.h>
#include <UI/Select/Select.h>
#include <UI/Chart/Chart.h>
#include <UI/CheckBox/CheckBox.h>

#include <cmath>
#include <cstdio>
#include <commctrl.h>

// ============================================================================
// Definicje zmiennych globalnych
// ============================================================================
SimpleWindow*   window          = nullptr;
Chart*          chartOutput     = nullptr;
Chart*          chartInput      = nullptr;
Chart*          chartCompare    = nullptr;
Label*          lblFreqValue    = nullptr;
Label*          lblAmpValue     = nullptr;
Label*          lblStatus       = nullptr;
Select*         selOutputDevice = nullptr;
Select*         selInputDevice  = nullptr;
Select*         selWaveform     = nullptr;
CheckBox*       chkInvertPhase  = nullptr;

HWND            hTrackFreq      = NULL;
HWND            hTrackAmp       = NULL;

AudioEngine     audioEngine;

bool            invertPhase     = false;
DWORD           lastPollTime    = 0;
int             lastFreqPos     = -1;
int             lastAmpPos      = -1;
double          currentFreq     = 440.0;

std::vector<std::string> outputDeviceNames;
std::vector<std::string> inputDeviceNames;
std::vector<std::string> waveformNames = {
    "Sinus", "Pila", "Trojkat", "Prostokat", "Bialy szum"
};

double          lastOutputBuf[AUDIO_SNAPSHOT_SIZE];
double          lastInputBuf[AUDIO_SNAPSHOT_SIZE];
int             lastOutputCount = 0;
int             lastInputCount  = 0;
bool            hasLastOutput   = false;
bool            hasLastInput    = false;

// ============================================================================
// Enumeracja urzadzen audio
// ============================================================================
void enumDevices() {
    outputDeviceNames = audioEngine.enumOutputDevices();
    inputDeviceNames  = audioEngine.enumInputDevices();
    if (selOutputDevice) selOutputDevice->updateItems();
    if (selInputDevice)  selInputDevice->updateItems();
}

// ============================================================================
// Polling trackbarow (wylywany z loop)
// ============================================================================
void pollTrackbars() {
    if (!hTrackFreq || !hTrackAmp) return;

    int freqPos = (int)SendMessageW(hTrackFreq, TBM_GETPOS, 0, 0);
    int ampPos  = (int)SendMessageW(hTrackAmp, TBM_GETPOS, 0, 0);

    if (freqPos != lastFreqPos) {
        lastFreqPos = freqPos;
        double freq = 20.0 * pow(1000.0, freqPos / 1000.0);
        currentFreq = freq;
        audioEngine.getWaveGen().setFrequency(freq);
        updateTimeWindow(freq);

        wchar_t buf[32];
        if (freq >= 1000.0)
            _snwprintf(buf, 31, L"%.1f kHz", freq / 1000.0);
        else
            _snwprintf(buf, 31, L"%.0f Hz", freq);
        buf[31] = 0;
        if (lblFreqValue) lblFreqValue->setText(buf);
    }

    if (ampPos != lastAmpPos) {
        lastAmpPos = ampPos;
        double amp = ampPos / 100.0;
        audioEngine.getWaveGen().setAmplitude(amp);

        wchar_t buf[16];
        _snwprintf(buf, 15, L"%d%%", ampPos);
        buf[15] = 0;
        if (lblAmpValue) lblAmpValue->setText(buf);
    }
}

// ============================================================================
// Skalowanie okna czasowego — liczba cykli rosnie logarytmicznie z freq
// 20Hz→4 cykle, 200Hz→8, 2kHz→12, 20kHz→16
// ============================================================================
void updateTimeWindow(double freq) {
    double cycles = 4.0 + 4.0 * log10(freq / 20.0);
    if (cycles < 3.0) cycles = 3.0;
    if (cycles > 20.0) cycles = 20.0;

    double tw = cycles / freq;
    if (tw > 2.0) tw = 2.0;
    if (chartOutput)  chartOutput->setTimeWindow(tw);
    if (chartInput)   chartInput->setTimeWindow(tw);
    if (chartCompare) chartCompare->setTimeWindow(tw);
}

// ============================================================================
// Aktualizacja wykresow (wolany z loop)
// ============================================================================
void updateCharts() {
    double outBuf[AUDIO_SNAPSHOT_SIZE];
    double inBuf[AUDIO_SNAPSHOT_SIZE];
    int outCount = 0, inCount = 0;

    bool gotOut = audioEngine.getOutputSnapshot(outBuf, AUDIO_SNAPSHOT_SIZE, outCount);
    bool gotIn  = audioEngine.getInputSnapshot(inBuf, AUDIO_SNAPSHOT_SIZE, inCount);

    // Zapamietaj ostatnie dane do porownania
    if (gotOut) {
        memcpy(lastOutputBuf, outBuf, outCount * sizeof(double));
        lastOutputCount = outCount;
        hasLastOutput = true;
    }
    if (gotIn) {
        memcpy(lastInputBuf, inBuf, inCount * sizeof(double));
        lastInputCount = inCount;
        hasLastInput = true;
    }

    // Czas trwania jednego snapshotu audio (based on actual negotiated rate)
    uint32_t rate = audioEngine.getActualSampleRate();
    if (rate == 0) rate = AUDIO_SAMPLE_RATE;
    const double durationMs = (double)AUDIO_BUFFER_SAMPLES / (double)rate * 1000.0;

    // Wykres wyjsciowy — pelna rozdzielczosc (256 probek)
    if (gotOut && chartOutput) {
        chartOutput->addDataPoints(outBuf, outCount, durationMs);
    }

    // Wykres wejsciowy (z opcjonalna inwersja)
    if (gotIn && chartInput) {
        double buf[AUDIO_SNAPSHOT_SIZE];
        double sign = invertPhase ? -1.0 : 1.0;
        for (int i = 0; i < inCount; i++) buf[i] = sign * inBuf[i];
        chartInput->addDataPoints(buf, inCount, durationMs);
    }

    // Wykres porownawczy (roznica: output - display_input)
    if ((gotOut || gotIn) && hasLastOutput && hasLastInput && chartCompare) {
        int count = lastOutputCount < lastInputCount ? lastOutputCount : lastInputCount;
        double buf[AUDIO_SNAPSHOT_SIZE];
        for (int i = 0; i < count; i++) {
            double inVal = invertPhase ? -lastInputBuf[i] : lastInputBuf[i];
            buf[i] = lastOutputBuf[i] - inVal;
        }
        chartCompare->addDataPoints(buf, count, durationMs);
    }
}

// ============================================================================
// Start / Stop audio
// ============================================================================
void startOutput() {
    int sel = 0;
    if (selOutputDevice)
        sel = (int)SendMessageW(selOutputDevice->getHandle(), CB_GETCURSEL, 0, 0);
    if (sel < 0) sel = 0;

    if (audioEngine.startOutput(sel)) {
        wchar_t buf[64];
        _snwprintf(buf, 63, L"Wyj\x015Bcie: %u Hz", audioEngine.getActualSampleRate());
        buf[63] = 0;
        if (lblStatus) lblStatus->setText(buf);
    } else {
        if (lblStatus) lblStatus->setText(L"B\x0142\x0105d otwarcia wyj\x015Bcia audio!");
    }
}

void stopOutput() {
    audioEngine.stopOutput();
    if (lblStatus) lblStatus->setText(L"Wyj\x015Bcie audio: zatrzymane");
}

void startInput() {
    int sel = 0;
    if (selInputDevice)
        sel = (int)SendMessageW(selInputDevice->getHandle(), CB_GETCURSEL, 0, 0);
    if (sel < 0) sel = 0;

    if (audioEngine.startInput(sel)) {
        wchar_t buf[64];
        _snwprintf(buf, 63, L"Wej\x015Bcie: %u Hz", audioEngine.getActualSampleRate());
        buf[63] = 0;
        if (lblStatus) lblStatus->setText(buf);
    } else {
        if (lblStatus) lblStatus->setText(L"B\x0142\x0105d otwarcia wej\x015Bcia audio!");
    }
}

void stopInput() {
    audioEngine.stopInput();
    if (lblStatus) lblStatus->setText(L"Wej\x015Bcie audio: zatrzymane");
}

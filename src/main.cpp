// SPDX-License-Identifier: MIT
// Copyright (C) 2026 JAQUBA (https://github.com/JAQUBA)

// ============================================================================
// Audio Signal Generator & Analyzer
// Bazuje na: https://github.com/JAQUBA/JQB_WindowsLib
// ============================================================================

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>

#include "AppState.h"
#include "AppUI.h"

// ============================================================================
// setup() — Inicjalizacja aplikacji
// ============================================================================
void setup() {
    window = new SimpleWindow(900, 750, "Audio Signal Generator & Analyzer", 101);
    window->init();

    window->onClose([]() {
        audioEngine.stopOutput();
        audioEngine.stopInput();
    });

    createUI(window);
    enumDevices();
    audioEngine.setDownsampleFactor(1);  // Full resolution for high frequencies
    audioEngine.setSampleRate(192000);   // Request max; auto-negotiates to device capability
    updateTimeWindow(currentFreq);
}

// ============================================================================
// loop() — Glowna petla
// ============================================================================
void loop() {
    DWORD now = GetTickCount();
    if (now - lastPollTime < 33) return;
    lastPollTime = now;

    pollTrackbars();
    updateCharts();
}

// ============================================================================
// AppUI — Tworzenie komponentow interfejsu uzytkownika
// ============================================================================
#include "AppUI.h"
#include "AppState.h"
#include "theme.h"

#include <Core.h>
#include <UI/SimpleWindow/SimpleWindow.h>
#include <UI/Label/Label.h>
#include <UI/Button/Button.h>
#include <UI/Select/Select.h>
#include <UI/Chart/Chart.h>
#include <UI/CheckBox/CheckBox.h>

#include <commctrl.h>

// ============================================================================
// Pomocnicze funkcje UI
// ============================================================================
static void styleBtn(SimpleWindow* win, Button* btn,
                     COLORREF bg, COLORREF text, COLORREF hover) {
    btn->setBackColor(bg);
    btn->setTextColor(text);
    btn->setHoverColor(hover);
    win->add(btn);
}

static Label* addSectionHeader(SimpleWindow* win, int x, int y, int w,
                                const wchar_t* text) {
    Label* lbl = new Label(x, y, w, 18, text);
    win->add(lbl);
    lbl->setFont(L"Segoe UI", 11, true);
    lbl->setTextColor(CLR_ACCENT);
    return lbl;
}

static Label* addFieldLabel(SimpleWindow* win, int x, int y, int w,
                             const wchar_t* text) {
    Label* lbl = new Label(x, y, w, 20, text);
    win->add(lbl);
    lbl->setFont(L"Segoe UI", 11, false);
    lbl->setTextColor(CLR_SUBTEXT);
    return lbl;
}

// ============================================================================
// createUI
// ============================================================================
void createUI(SimpleWindow* win) {
    win->setBackgroundColor(CLR_BG);
    HWND parent = win->getHandle();

    const int m  = 10;   // margin
    const int w  = 880;  // content width
    int y = 8;

    // --- Sekcja: GENERATOR ---
    addSectionHeader(win, m, y, w, L"GENERATOR SYGNA\x0141U");
    y += 24;

    // Urzadzenie wyjsciowe
    addFieldLabel(win, m, y + 3, 90, L"Wyj\x015Bcie:");

    selOutputDevice = new Select(m + 95, y, 290, 24, "(brak)", nullptr);
    selOutputDevice->link(&outputDeviceNames);
    win->add(selOutputDevice);

    styleBtn(win, new Button(m + 395, y, 90, 26, "Start",
        [](Button*) { startOutput(); }),
        CLR_GREEN, CLR_BG, RGB(180, 240, 180));

    styleBtn(win, new Button(m + 495, y, 90, 26, "Stop",
        [](Button*) { stopOutput(); }),
        CLR_RED, CLR_BG, RGB(255, 160, 180));

    // Status
    lblStatus = new Label(m + 600, y + 3, w - 600, 20, L"Gotowy");
    win->add(lblStatus);
    lblStatus->setFont(L"Segoe UI", 10, false);
    lblStatus->setTextColor(CLR_TEXT_DIM);
    y += 32;

    // Przebieg
    addFieldLabel(win, m, y + 3, 90, L"Przebieg:");

    selWaveform = new Select(m + 95, y, 290, 24, "Sinus",
        [](Select* sel) {
            int idx = (int)SendMessageW(sel->getHandle(), CB_GETCURSEL, 0, 0);
            if (idx >= 0 && idx < WAVE_COUNT)
                audioEngine.getWaveGen().setWaveform((WaveformType)idx);
        });
    selWaveform->link(&waveformNames);
    win->add(selWaveform);
    y += 32;

    // Czestotliwosc — trackbar
    addFieldLabel(win, m, y + 2, 110, L"Cz\x0119stotliwo\x015B\x0107:");

    hTrackFreq = CreateWindowExW(0, L"msctls_trackbar32", L"",
        WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
        m + 115, y, 560, 26, parent, NULL, _core.hInstance, NULL);
    SendMessageW(hTrackFreq, TBM_SETRANGE, TRUE, MAKELPARAM(0, 1000));
    SendMessageW(hTrackFreq, TBM_SETPOS, TRUE, 447); // ~440 Hz

    lblFreqValue = new Label(m + 685, y + 2, 180, 20, L"440 Hz");
    win->add(lblFreqValue);
    lblFreqValue->setFont(L"Consolas", 12, true);
    lblFreqValue->setTextColor(CLR_YELLOW);
    y += 30;

    // Amplituda — trackbar
    addFieldLabel(win, m, y + 2, 110, L"Amplituda:");

    hTrackAmp = CreateWindowExW(0, L"msctls_trackbar32", L"",
        WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
        m + 115, y, 560, 26, parent, NULL, _core.hInstance, NULL);
    SendMessageW(hTrackAmp, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(hTrackAmp, TBM_SETPOS, TRUE, 50);

    lblAmpValue = new Label(m + 685, y + 2, 180, 20, L"50%");
    win->add(lblAmpValue);
    lblAmpValue->setFont(L"Consolas", 12, true);
    lblAmpValue->setTextColor(CLR_YELLOW);
    y += 34;

    // --- Sekcja: ANALIZATOR ---
    addSectionHeader(win, m, y, w, L"ANALIZATOR");
    y += 24;

    // Urzadzenie wejsciowe
    addFieldLabel(win, m, y + 3, 90, L"Wej\x015Bcie:");

    selInputDevice = new Select(m + 95, y, 290, 24, "(brak)", nullptr);
    selInputDevice->link(&inputDeviceNames);
    win->add(selInputDevice);

    styleBtn(win, new Button(m + 395, y, 90, 26, "Start",
        [](Button*) { startInput(); }),
        CLR_GREEN, CLR_BG, RGB(180, 240, 180));

    styleBtn(win, new Button(m + 495, y, 90, 26, "Stop",
        [](Button*) { stopInput(); }),
        CLR_RED, CLR_BG, RGB(255, 160, 180));

    chkInvertPhase = new CheckBox(m + 600, y + 2, 200, 22, "Inwersja fazy (180)", false,
        [](CheckBox* cb, bool checked) {
            invertPhase = checked;
            if (chartInput) chartInput->clear();
            if (chartCompare) chartCompare->clear();
        });
    win->add(chkInvertPhase);
    y += 34;

    // --- Wykresy ---
    int chartH = 110;
    int chartW = w;

    // Wykres wyjsciowy
    addFieldLabel(win, m, y, 300, L"Sygna\x0142 wyj\x015Bciowy (generator)");
    y += 18;

    chartOutput = new Chart(m, y, chartW, chartH, "Output");
    chartOutput->setTimeWindow(1);
    chartOutput->setRefreshRate(33);
    chartOutput->setColors(CLR_CHART_GRID, CLR_CHART_AXIS, CLR_CHART_OUT);
    chartOutput->setYRange(-1.1, 1.1);
    win->add(chartOutput);
    y += chartH + 4;

    // Wykres wejsciowy
    addFieldLabel(win, m, y, 300, L"Sygna\x0142 wej\x015Bciowy (line-in)");
    y += 18;

    chartInput = new Chart(m, y, chartW, chartH, "Input");
    chartInput->setTimeWindow(1);
    chartInput->setRefreshRate(33);
    chartInput->setColors(CLR_CHART_GRID, CLR_CHART_AXIS, CLR_CHART_IN);
    chartInput->setYRange(-1.1, 1.1);
    win->add(chartInput);
    y += chartH + 4;

    // Wykres porownawczy
    addFieldLabel(win, m, y, 400, L"Por\x00F3wnanie (wyj\x015Bcie \x2212 wej\x015Bcie)");
    y += 18;

    chartCompare = new Chart(m, y, chartW, chartH, "Compare");
    chartCompare->setTimeWindow(1);
    chartCompare->setRefreshRate(33);
    chartCompare->setColors(CLR_CHART_GRID, CLR_CHART_AXIS, CLR_CHART_CMP);
    chartCompare->setYRange(-2.2, 2.2);
    win->add(chartCompare);
}

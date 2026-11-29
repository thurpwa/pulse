#pragma once

#include <windows.h>

#include "../config/Config.h"
#include "../monitor/Monitor.h"

class Overlay {
public:
    explicit Overlay(HINSTANCE instance);
    int run();

private:
    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void paint();
    void setOpacityFromPoint(int x);
    void drawText(HDC dc, const wchar_t* text, int x, int y, COLORREF color, int size, bool bold = false);
    void drawBar(HDC dc, int x, int y, int width, double value, COLORREF color);

    HINSTANCE instance = nullptr;
    HWND window = nullptr;
    SystemMonitor monitor;
    SystemStats stats;
    PulseConfig config;
    bool settingsOpen = false;
};

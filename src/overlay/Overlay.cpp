#include "Overlay.h"

#include <algorithm>
#include <cwchar>
#include <windowsx.h>

namespace {
    constexpr int WINDOW_WIDTH = 300;
    constexpr int WINDOW_HEIGHT = 190;
    constexpr COLORREF BACKGROUND = RGB(17, 21, 29);
    constexpr COLORREF MUTED = RGB(151, 165, 184);
    constexpr COLORREF WHITE = RGB(238, 243, 250);
    constexpr COLORREF BLUE = RGB(85, 186, 255);
    constexpr COLORREF GREEN = RGB(98, 217, 173);
}

Overlay::Overlay(HINSTANCE appInstance) : instance(appInstance), config(loadConfig()) {}

int Overlay::run() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = Overlay::windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(BACKGROUND);
    wc.lpszClassName = L"PulseOverlayWindow";

    if (!RegisterClassExW(&wc)) {
        const DWORD error = GetLastError();
        wchar_t message[160]{};
        swprintf(message, sizeof(message) / sizeof(message[0]),
            L"Não foi possível registrar a janela do Pulse.\nErro do Windows: %lu",
            error);
        MessageBoxW(nullptr, message, L"Pulse - erro ao iniciar",
            MB_OK | MB_ICONERROR);
        DeleteObject(wc.hbrBackground);
        return 1;
    }

    const DWORD extendedStyle = WS_EX_LAYERED | WS_EX_TOOLWINDOW |
        (config.alwaysOnTop ? WS_EX_TOPMOST : 0);

    window = CreateWindowExW(
        extendedStyle,
        wc.lpszClassName,
        L"Pulse",
        WS_POPUP,
        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
        nullptr, nullptr, instance, this
    );

    if (!window) {
        const DWORD error = GetLastError();
        wchar_t message[160]{};
        swprintf(message, sizeof(message) / sizeof(message[0]),
            L"Não foi possível criar a janela do Pulse.\nErro do Windows: %lu",
            error);
        MessageBoxW(nullptr, message, L"Pulse - erro ao iniciar",
            MB_OK | MB_ICONERROR);
        UnregisterClassW(wc.lpszClassName, instance);
        DeleteObject(wc.hbrBackground);
        return 1;
    }

    SetLayeredWindowAttributes(window, 0, config.opacity, LWA_ALPHA);

    HRGN rounded = CreateRoundRectRgn(0, 0, WINDOW_WIDTH + 1,
        WINDOW_HEIGHT + 1, 18, 18);
    SetWindowRgn(window, rounded, TRUE);

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);

    SetWindowPos(window, config.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
        workArea.right - WINDOW_WIDTH - 24,
        workArea.top + 24,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        0);

    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);

    stats = monitor.sample();
    SetTimer(window, 1, config.refreshInterval, nullptr);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}

LRESULT CALLBACK Overlay::windowProc(
    HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam
) {
    Overlay* self = reinterpret_cast<Overlay*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if (message == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Overlay*>(create->lpCreateParams);
        self->window = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return TRUE;
    }

    // WM_CREATE acontece antes de CreateWindowExW devolver o HWND.
    if (message == WM_CREATE) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    if (self) {
        return self->handleMessage(message, wParam, lParam);
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT Overlay::handleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_TIMER:
        stats = monitor.sample();
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_LBUTTONDOWN: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);

        if (y <= 38 && x >= WINDOW_WIDTH - 38) {
            DestroyWindow(window);
            return 0;
        }

        if (y <= 38 && x >= WINDOW_WIDTH - 92 && x < WINDOW_WIDTH - 42) {
            settingsOpen = !settingsOpen;
            InvalidateRect(window, nullptr, TRUE);
            return 0;
        }

        if (settingsOpen && y >= 88 && y <= 122) {
            SetCapture(window);
            setOpacityFromPoint(x);
            return 0;
        }

        ReleaseCapture();
        SendMessageW(window, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        return 0;
    }

    case WM_LBUTTONUP:
        if (GetCapture() == window) ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE:
        if (settingsOpen && (wParam & MK_LBUTTON) && GET_Y_LPARAM(lParam) >= 75 &&
            GET_Y_LPARAM(lParam) <= 135) {
            setOpacityFromPoint(GET_X_LPARAM(lParam));
            return 0;
        }
        break;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        break;

    case WM_PAINT:
        paint();
        return 0;

    case WM_DESTROY:
        KillTimer(window, 1);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

void Overlay::drawText(
    HDC dc, const wchar_t* text, int x, int y,
    COLORREF color, int size, bool bold
) {
    HFONT font = CreateFontW(
        -size, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI"
    );

    HFONT oldFont = static_cast<HFONT>(SelectObject(dc, font));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, text, static_cast<int>(wcslen(text)));
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void Overlay::drawBar(HDC dc, int x, int y, int width, double value, COLORREF color) {
    RECT background{x, y, x + width, y + 5};
    HBRUSH bg = CreateSolidBrush(RGB(43, 53, 67));
    FillRect(dc, &background, bg);
    DeleteObject(bg);

    const int filled = static_cast<int>(
        width * (std::clamp(value, 0.0, 100.0) / 100.0)
    );

    if (filled > 0) {
        RECT foreground{x, y, x + filled, y + 5};
        HBRUSH fg = CreateSolidBrush(color);
        FillRect(dc, &foreground, fg);
        DeleteObject(fg);
    }
}

void Overlay::paint() {
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(window, &ps);

    RECT area{};
    GetClientRect(window, &area);

    HBRUSH background = CreateSolidBrush(BACKGROUND);
    FillRect(dc, &area, background);
    DeleteObject(background);

    drawText(dc, L"PULSE", 20, 16, WHITE, 17, true);
    drawText(dc, L"LIVE SYSTEM MONITOR", 21, 40, MUTED, 9);
    drawText(dc, L"CFG", WINDOW_WIDTH - 76, 19, MUTED, 9, true);
    drawText(dc, L"x", WINDOW_WIDTH - 25, 18, MUTED, 13, true);

    if (settingsOpen) {
        drawText(dc, L"OPACITY", 20, 67, MUTED, 10, true);
        wchar_t opacityText[16]{};
        const int opacityPercent = (static_cast<int>(config.opacity) * 100 + 127) / 255;
        swprintf(opacityText, _countof(opacityText), L"%d%%", opacityPercent);
        drawText(dc, opacityText, 235, 63, BLUE, 17, true);

        RECT track{20, 98, 280, 104};
        HBRUSH trackBrush = CreateSolidBrush(RGB(43, 53, 67));
        FillRect(dc, &track, trackBrush);
        DeleteObject(trackBrush);

        const int knobX = 20 + (260 * (opacityPercent - 20)) / 80;
        RECT fill{20, 98, knobX, 104};
        HBRUSH fillBrush = CreateSolidBrush(BLUE);
        FillRect(dc, &fill, fillBrush);
        DeleteObject(fillBrush);

        RECT knob{knobX - 5, 92, knobX + 5, 110};
        HBRUSH knobBrush = CreateSolidBrush(WHITE);
        FillRect(dc, &knob, knobBrush);
        DeleteObject(knobBrush);

        drawText(dc, L"20%", 20, 119, MUTED, 9);
        drawText(dc, L"100%", 250, 119, MUTED, 9);
        drawText(dc, L"Changes are saved automatically", 20, 157, MUTED, 9);
        drawText(dc, L"Click CFG to go back", 20, 174, MUTED, 9);
        EndPaint(window, &ps);
        return;
    }

    wchar_t cpuText[32]{};
    swprintf(cpuText, _countof(cpuText), L"%.0f%%", stats.cpuUsage);
    drawText(dc, L"CPU", 20, 69, MUTED, 10, true);
    drawText(dc, cpuText, 232, 65, BLUE, 17, true);
    drawBar(dc, 20, 91, 260, stats.cpuUsage, BLUE);

    const double memoryPercent = stats.totalMemory
        ? (static_cast<double>(stats.usedMemory) /
           static_cast<double>(stats.totalMemory)) * 100.0
        : 0.0;

    wchar_t memoryText[48]{};
    const double usedGb = static_cast<double>(stats.usedMemory) / (1024.0 * 1024.0 * 1024.0);
    const double totalGb = static_cast<double>(stats.totalMemory) / (1024.0 * 1024.0 * 1024.0);
    swprintf(memoryText, _countof(memoryText), L"%.1f / %.1f GB", usedGb, totalGb);

    wchar_t memoryPercentText[24]{};
    swprintf(memoryPercentText, _countof(memoryPercentText), L"%.0f%%", memoryPercent);

    drawText(dc, L"RAM", 20, 111, MUTED, 10, true);
    drawText(dc, memoryPercentText, 232, 107, GREEN, 17, true);
    drawBar(dc, 20, 133, 260, memoryPercent, GREEN);
    drawText(dc, memoryText, 20, 148, MUTED, 10);
    drawText(dc, L"ESC to close  |  drag to move", 20, 169, MUTED, 9);

    EndPaint(window, &ps);
}


void Overlay::setOpacityFromPoint(int x) {
    const int boundedX = std::clamp(x, 20, 280);
    const int percent = 20 + ((boundedX - 20) * 80 + 130) / 260;
    config.opacity = static_cast<BYTE>((percent * 255 + 50) / 100);
    SetLayeredWindowAttributes(window, 0, config.opacity, LWA_ALPHA);
    saveConfig(config);
    InvalidateRect(window, nullptr, FALSE);
}

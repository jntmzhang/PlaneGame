#pragma once
#include <windows.h>
#include <string>

inline int WIDTH = 720, HEIGHT = 640;

inline bool key(int code) {
    return (GetAsyncKeyState(code) & 0x8000) != 0;
}

inline void box(HDC dc, int x, int y, int w, int h, COLORREF color) {
    SetDCBrushColor(dc, color);
    RECT rect{x, y, x+w, y+h};
    FillRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
}

inline void label(HDC dc, int x, int y, const std::wstring& text) {
    TextOutW(dc, x, y, text.c_str(), static_cast<int>(text.size()));
}

// 用小矩形画出像素飞机。敌机机头朝下。
inline void plane(HDC dc, int x, int y, bool enemy, bool flash = false) {
    COLORREF body = flash ? RGB(255,255,255) : enemy ? RGB(255,100,91) : RGB(58,211,246);
    int d = enemy ? -1 : 1;
    box(dc, x-3, y+18*d-4, 6, 9, RGB(255,188,72));
    box(dc, x-12, y+13*d-2, 24, 5, body);
    box(dc, x-20, y+4*d-3, 40, 7, body);
    box(dc, x-13, y-4, 26, 8, body);
    box(dc, x-6, y-15, 12, 31, body);
    box(dc, x-3, y-16*d-4, 6, 9, RGB(230,248,255));
    box(dc, x-3, y-6*d-4, 6, 9, RGB(26,49,85));
}

inline void (*resizeGame)(int, int);
inline void (*pressKey)(int);
inline void (*tick)(DWORD);
inline void (*render)(HDC);

// 保存原窗口位置，F11 再按一次即可还原。
inline void toggleFullscreen(HWND hwnd) {
    static RECT saved{};
    static DWORD style;
    DWORD current = GetWindowLongW(hwnd, GWL_STYLE);
    RECT target;
    if (current & WS_CAPTION) {
        MONITORINFO info{};
        info.cbSize = sizeof(info);
        if (!GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info)) return;
        GetWindowRect(hwnd, &saved);
        style = current;
        target = info.rcMonitor;
        SetWindowLongW(hwnd, GWL_STYLE, (current & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
    } else {
        target = saved;
        SetWindowLongW(hwnd, GWL_STYLE, style);
    }
    SetWindowPos(hwnd, HWND_TOP, target.left, target.top,
        target.right-target.left, target.bottom-target.top, SWP_FRAMECHANGED);
}

inline LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED && resizeGame && LOWORD(lp) && HIWORD(lp))
            resizeGame(LOWORD(lp), HIWORD(lp));
        return 0;
    case WM_KEYDOWN:
        if (lp & (1L << 30)) return 0;  // 忽略长按时系统自动重复的按键
        if (wp == VK_F11) {
            toggleFullscreen(hwnd);
            return 0;
        }
        pressKey(static_cast<int>(wp));
        return 0;
    case WM_TIMER: {
        // 每次都更新时间，切到后台时不消耗倒计时。
        static DWORD last = GetTickCount();
        DWORD now = GetTickCount();
        DWORD elapsed = now - last;
        last = now;
        if (GetForegroundWindow() == hwnd) {
            tick(elapsed);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_PAINT: {
        // 先在内存中画完整一帧，再一次性显示，避免闪烁。
        PAINTSTRUCT ps;
        HDC screen = BeginPaint(hwnd, &ps);
        HDC dc = CreateCompatibleDC(screen);
        HBITMAP bitmap = CreateCompatibleBitmap(screen, WIDTH, HEIGHT);
        HGDIOBJ old = SelectObject(dc, bitmap);
        SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(225,242,255));
        render(dc);
        BitBlt(screen, 0, 0, WIDTH, HEIGHT, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old);
        DeleteObject(bitmap);
        DeleteDC(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

inline int runWindow(void (*update)(DWORD), void (*draw)(HDC), void (*resize)(int,int), void (*onKey)(int)) {
    pressKey = onKey;
    resizeGame = resize;
    tick = update;
    render = draw;
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"PlaneGame";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    if (!RegisterClassW(&wc)) return 1;
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r{0, 0, WIDTH, HEIGHT};
    AdjustWindowRect(&r, style, FALSE);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"飞机大战  V3.4", style,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right-r.left, r.bottom-r.top,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd || !SetTimer(hwnd, 1, 16, nullptr)) return 1;
    ShowWindow(hwnd, SW_SHOW);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

#include "WarpCursor.h"
#include "WarpAddresses.h"
#include "WarpLog.h"
#include <windows.h>

// 原版按 M 打开的地图屏没有鼠标指针（游戏把光标藏了，GetCursorInfo flags=0 / hCursor=NULL，
// ShowCursor(TRUE) 也只对本线程有效）→ 自绘一个屏幕置顶、点击穿透的十字准星叠层，
// 只在「地图屏(state==8) 且游戏窗口在前台」时跟随系统光标显示。
static HWND g_hcur = nullptr;
static bool g_shown = false;
static const int CW = 28;

static void Paint(HDC hdc, int w, int h) {
    RECT r = {0, 0, w, h};
    HBRUSH bg = CreateSolidBrush(RGB(255, 0, 255));   // 洋红 = 透明色键
    FillRect(hdc, &r, bg); DeleteObject(bg);
    int cx = w / 2, cy = h / 2;
    for (int pass = 0; pass < 2; ++pass) {
        int width = pass == 0 ? 4 : 2;
        COLORREF col = pass == 0 ? RGB(0, 0, 0) : RGB(255, 255, 255);
        HPEN pen = CreatePen(PS_SOLID, width, col);
        HPEN old = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, cx, 1, nullptr);  LineTo(hdc, cx, cy - 4);
        MoveToEx(hdc, cx, cy + 4, nullptr); LineTo(hdc, cx, h - 2);
        MoveToEx(hdc, 1, cy, nullptr);  LineTo(hdc, cx - 4, cy);
        MoveToEx(hdc, cx + 4, cy, nullptr); LineTo(hdc, w - 2, cy);
        SelectObject(hdc, old); DeleteObject(pen);
    }
    HBRUSH dot = CreateSolidBrush(RGB(255, 255, 255));
    RECT dr = {cx - 2, cy - 2, cx + 2, cy + 2};
    FillRect(hdc, &dr, dot); DeleteObject(dot);
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        Paint(dc, rc.right, rc.bottom);
        EndPaint(h, &ps); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

DWORD WINAPI WarpCursorThread(LPVOID) {
    HINSTANCE hi = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc); wc.lpfnWndProc = WndProc; wc.hInstance = hi;
    wc.lpszClassName = L"AnimalWellWarpCursor";
    RegisterClassExW(&wc);
    g_hcur = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"AnimalWellWarpCursor", L"", WS_POPUP, 0, 0, CW, CW, nullptr, nullptr, hi, nullptr);
    if (g_hcur) {
        SetLayeredWindowAttributes(g_hcur, RGB(255, 0, 255), 0, LWA_COLORKEY);
        WarpLog("[光标] 叠层窗口已创建 hwnd=%p", (void*)g_hcur);
    }
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}

void WarpCursorUpdate() {
    if (!g_hcur || !g_waddrs.slotsGlobal) return;
    uintptr_t app = *(uintptr_t*)g_waddrs.slotsGlobal;
    if (!app) return;
    unsigned char st = *(unsigned char*)(app + WarpOff::Player + WarpOff::PlayerState);
    HWND fg = GetForegroundWindow();
    HWND game = FindWindowW(nullptr, L"ANIMAL WELL");
    bool show = (st == 8 && fg && fg == game);
    if (show) {
        POINT p; GetCursorPos(&p);
        int x = p.x - CW / 2, y = p.y - CW / 2;
        if (!g_shown) {
            SetWindowPos(g_hcur, HWND_TOPMOST, x, y, CW, CW, SWP_NOACTIVATE | SWP_SHOWWINDOW);
            g_shown = true;
        } else {
            SetWindowPos(g_hcur, HWND_TOPMOST, x, y, 0, 0, SWP_NOACTIVATE | SWP_NOSIZE);
        }
    } else if (g_shown) {
        ShowWindow(g_hcur, SW_HIDE);
        g_shown = false;
    }
}

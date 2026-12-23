#include "WarpMapClick.h"
#include "WarpAddresses.h"
#include "WarpLog.h"
#include <windows.h>
#include <cmath>
#include <cstring>

// 原版按 M 打开的地图屏：player_state == 8（实测）。
// 地图以玩家房间为中心：屏幕中心 (W*0.5, H*663.5/1440) <=> ((rx+0.5)*40, (ry+0.5)*22)
// 地图区：x 57..2503, y 72..1255 (2560x1440 实测) → wpp = W*2446/2560/800

static bool  g_wasDown = false;
static DWORD g_firstTick = 0;
static int   g_firstX = 0, g_firstY = 0;

static int CurrentRoomX(uintptr_t pl) { return *(int*)(pl + WarpOff::PlayerRoom); }
static int CurrentRoomY(uintptr_t pl) { return *(int*)(pl + WarpOff::PlayerRoom + 4); }

static void TryClickWarp(HWND hwnd, int sx, int sy) {
    uintptr_t app = *(uintptr_t*)g_waddrs.slotsGlobal;
    if (!app) return;
    uintptr_t pl = app + WarpOff::Player;
    RECT rc; if (!GetClientRect(hwnd, &rc)) return;
    int W = rc.right - rc.left, H = rc.bottom - rc.top;
    if (W <= 0 || H <= 0) return;
    double left = W * (57.0 / 2560.0), right = W * (2503.0 / 2560.0);
    double top  = H * (72.0 / 1440.0), bot = H * (1255.0 / 1440.0);
    if (sx < left || sx > right || sy < top || sy > bot) return;
    double cx = W * 0.5, cy = H * (663.5 / 1440.0);
    double wpp = W * (2446.0 / 2560.0) / 800.0;
    double pxw = (CurrentRoomX(pl) + 0.5) * 40.0;
    double pyw = (CurrentRoomY(pl) + 0.5) * 22.0;
    double wx = pxw + (sx - cx) / wpp;
    double wy = pyw + (sy - cy) / wpp;
    int rx = (int)floor(wx / 40.0), ry = (int)floor(wy / 22.0);
    WarpLog("[click] screen (%d,%d) -> room (%d,%d) (cur %d,%d)", sx, sy, rx, ry, CurrentRoomX(pl), CurrentRoomY(pl));
    if (rx < 0 || rx >= 20 || ry < 0 || ry >= 24) return;
    // 先把原版地图屏（state 8）写回 0 关掉地图；等 1.5s 再 warp（state8 下直接 warp 会崩）。
    *(unsigned char*)(kPlayerBlockShadow + WarpOff::PlayerState) = 0xFF;
    *(unsigned char*)(pl + WarpOff::PlayerState) = 0;
    Sleep(1500);
    // 内联 warp（同 python 成功脚本）：设 warp 字段 + 影子 + patch EB；不写 state18
    app = *(uintptr_t*)g_waddrs.slotsGlobal; pl = app + WarpOff::Player;
    int tt[5] = { rx, ry, 160, 100, 0 };
    unsigned char b[20]; memcpy(b, tt, 20);
    unsigned char* T = (unsigned char*)kPlayerBlockShadow;
    for (int i = 0; i < 20; ++i) T[WarpOff::WarpRoom + i] = (unsigned char)(b[i] ^ 0xFF);
    memcpy((void*)(pl + WarpOff::WarpRoom), b, 20);
    unsigned char* pp = (unsigned char*)g_waddrs.warpPatch;
    DWORD oldp = 0;
    VirtualProtect((void*)pp, 1, PAGE_EXECUTE_READWRITE, &oldp);
    unsigned char oo = *pp; *pp = 0xEB;
    WarpLog("[inl] patch set, waiting room (%d,%d)", rx, ry);
    bool okk = false;
    for (int i = 0; i < 200; ++i) { Sleep(10); if (*(int*)(pl + WarpOff::PlayerRoom) == rx && *(int*)(pl + WarpOff::PlayerRoom + 4) == ry) { okk = true; break; } }
    *pp = oo;
    VirtualProtect((void*)pp, 1, oldp, &oldp);
    WarpLog("[inl] done ok=%d room=(%d,%d) state=%d", (int)okk, *(int*)(pl + WarpOff::PlayerRoom), *(int*)(pl + WarpOff::PlayerRoom + 4), (int)*(unsigned char*)(pl + WarpOff::PlayerState));
}

void WarpMapClickPoll() {
    uintptr_t app = *(uintptr_t*)g_waddrs.slotsGlobal;
    if (!app) return;
    uintptr_t pl = app + WarpOff::Player;
    unsigned char st = *(unsigned char*)(pl + WarpOff::PlayerState);
    bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    if (down && !g_wasDown) {
        HWND fg = FindWindowW(nullptr, L"ANIMAL WELL");
        if (!fg) fg = GetForegroundWindow();
        POINT p; GetCursorPos(&p);
        POINT c = p; if (fg) ScreenToClient(fg, &c);
        DWORD now = GetTickCount();
        if (st == 8 && fg) {
            DWORD dc = GetDoubleClickTime();
            if (g_firstTick && (now - g_firstTick) <= dc && abs(c.x - g_firstX) < 16 && abs(c.y - g_firstY) < 16) {
                g_firstTick = 0;
                WarpLog("[click] double-click at client (%ld,%ld) state=%d", c.x, c.y, (int)st);
                TryClickWarp(fg, (int)c.x, (int)c.y);
            } else {
                g_firstTick = now; g_firstX = c.x; g_firstY = c.y;
            }
        } else {
            g_firstTick = 0;
        }
    }
    g_wasDown = down;
}

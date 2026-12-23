#include "WarpAddresses.h"
#include "PatternScanner.h"
#include "WarpLog.h"
#include <windows.h>
#include <cstring>

WarpAddresses g_waddrs = {0, 0};

// 与 AnimalWellSaveAnywhere 相同：指向 ApplicationState 的全局引用点（0x14005117E）。
static const char* kSlotsPattern =
    "48 8B 05 ?? ?? ?? ?? 48 8B ?? ?? ?? ?? ?? 48 89 8C 1F EC 05 00 00";

// MAXWELL search.cpp 的 "warp" 特征：find_after_inst("41 0f 11 86 88 87 24 00").offset(23)。
// 命中 0x1400504B9，指令长 8 → +8+23 = 0x1400504D8（这里是一条 jne，把首字节改 0xEB 即强制跳 warp 分支）。
static const char* kWarpPattern = "41 0F 11 86 88 87 24 00";

bool ResolveWarpAddresses() {
    HMODULE mod = GetModuleHandleW(nullptr);
    if (!mod) { WarpLog("[地址] GetModuleHandleW(NULL) 失败"); return false; }
    const uint8_t* base = (const uint8_t*)mod;
    const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) { WarpLog("[地址] DOS 头错误"); return false; }
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    const size_t imageSize = nt->OptionalHeader.SizeOfImage;

    const uint8_t* hit = FindPattern(base, imageSize, kSlotsPattern);
    if (!hit) { WarpLog("[地址] 找不到 slots 特征（不是 1.0.0.20？）"); return false; }
    int32_t disp = 0; memcpy(&disp, hit + 3, sizeof(disp));
    uintptr_t slotsGlobal = (uintptr_t)hit + 7 + (intptr_t)disp;

    const uint8_t* w = FindPattern(base, imageSize, kWarpPattern);
    if (!w) { WarpLog("[地址] 找不到 warp 特征（不是 1.0.0.20？）"); return false; }
    uintptr_t warpPatch = (uintptr_t)w + 8 + 23;

    g_waddrs.slotsGlobal = slotsGlobal;
    g_waddrs.warpPatch = warpPatch;
    WarpLog("[地址] slots 全局=%p  warp 补丁点=%p（原字节 %02X）",
            (void*)slotsGlobal, (void*)warpPatch, *(unsigned char*)warpPatch);
    return true;
}

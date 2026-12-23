#include "Config.h"
#include "Log.h"

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

ModConfig g_config = { true, true, true, 0x74 /* VK_F5 */, 400 };

static const char* kDefaultIni =
    "# AnimalWellSaveAnywhere 配置文件（UTF-8）\n"
    "# Enabled: 总开关（1/0）\n"
    "Enabled=1\n"
    "# Hotkey: 随时存档热键，例如 F5、F1、F12、Space；None 关闭\n"
    "Hotkey=F5\n"
    "# SetSpawnToCurrentRoom: 存档时把 save_data.save_position 设为玩家当前房间\n"
    "SetSpawnToCurrentRoom=1\n"
    "# RequireForeground: 只在游戏窗口在前台时响应热键\n"
    "RequireForeground=1\n"
    "# CooldownMs: 两次存档之间的最短间隔（毫秒）\n"
    "CooldownMs=400\n";

static std::wstring ExeDir() {
    wchar_t buf[MAX_PATH * 2] = {0};
    DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
    std::wstring s(buf, n);
    size_t p = s.find_last_of(L"\\/");
    return p == std::wstring::npos ? std::wstring(L".") : s.substr(0, p);
}

static std::wstring ConfigPath() { return ExeDir() + L"\\AnimalWellSaveAnywhere.ini"; }

static char* Trim(char* s) {
    while (*s == ' ' || *s == '\t') ++s;
    char* e = s + strlen(s);
    while (e > s && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t')) --e;
    *e = 0;
    return s;
}

static bool Truthy(const char* v) {
    return !_stricmp(v, "1") || !_stricmp(v, "true") || !_stricmp(v, "yes") || !_stricmp(v, "on");
}

static int ParseHotkey(const char* v) {
    if (!v || !*v || !_stricmp(v, "none") || !_stricmp(v, "off")) return 0;
    if (v[0] == 'F' || v[0] == 'f') {
        int n = atoi(v + 1);
        if (n >= 1 && n <= 24) return 0x70 + n - 1;  // VK_F1..VK_F24
    }
    if (!_stricmp(v, "space")) return 0x20;
    if (!_stricmp(v, "tab")) return 0x09;
    if (!_stricmp(v, "enter")) return 0x0D;
    if (v[0] == '0' && (v[1] == 'x' || v[1] == 'X')) return (int)strtol(v + 2, nullptr, 16);
    if (v[1] == 0) { char c = (char)toupper((unsigned char)v[0]); return (unsigned char)c; }
    return -1;
}

void LoadConfig() {
    std::wstring path = ConfigPath();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        FILE* w = _wfopen(path.c_str(), L"wb");
        if (w) { fputs(kDefaultIni, w); fclose(w); LogLine("[配置] 已生成默认配置：%ls", path.c_str()); }
        return;
    }

    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) { LogLine("[配置] 打开失败，使用默认配置"); return; }
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        char* s = Trim(line);
        if (!*s || *s == '#' || *s == ';') continue;
        char* eq = strchr(s, '=');
        if (!eq) continue;
        *eq = 0;
        char* key = Trim(s);
        char* val = Trim(eq + 1);
        if (!_stricmp(key, "Enabled")) g_config.enabled = Truthy(val);
        else if (!_stricmp(key, "SetSpawnToCurrentRoom")) g_config.setSpawnToCurrentRoom = Truthy(val);
        else if (!_stricmp(key, "RequireForeground")) g_config.requireForeground = Truthy(val);
        else if (!_stricmp(key, "Hotkey")) {
            int vk = ParseHotkey(val);
            if (vk >= 0) g_config.hotkeyVk = vk;
            else LogLine("[配置] 无法识别的 Hotkey=%s，保持默认", val);
        }
        else if (!_stricmp(key, "CooldownMs")) {
            int ms = atoi(val);
            if (ms < 0) ms = 0; if (ms > 60000) ms = 60000;
            g_config.cooldownMs = ms;
        }
    }
    fclose(f);
    LogLine("[配置] Enabled=%d HotkeyVK=0x%02X SetSpawn=%d RequireForeground=%d CooldownMs=%d",
            (int)g_config.enabled, g_config.hotkeyVk, (int)g_config.setSpawnToCurrentRoom,
            (int)g_config.requireForeground, g_config.cooldownMs);
}

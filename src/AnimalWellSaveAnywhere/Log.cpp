#include "Log.h"

#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>

static std::wstring g_logPath;
static FILE* g_logFile = nullptr;

static std::wstring ExeDirectory() {
    wchar_t path[MAX_PATH * 2] = {0};
    DWORD n = GetModuleFileNameW(nullptr, path, (DWORD)(sizeof(path) / sizeof(path[0])));
    if (n == 0) return L".";
    std::wstring s(path, n);
    size_t pos = s.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return L".";
    return s.substr(0, pos);
}

void LogInit() {
    if (!g_logPath.empty()) return;
    g_logPath = ExeDirectory() + L"\\AnimalWellSaveAnywhere.log";
    g_logFile = _wfopen(g_logPath.c_str(), L"a");
}

void LogLine(const char* fmt, ...) {
    char buf[2048];
    SYSTEMTIME st;
    GetLocalTime(&st);
    int n = snprintf(buf, sizeof(buf), "[%04d-%02d-%02d %02d:%02d:%02d] ",
                     st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    if (n < 0) n = 0;
    if (n < (int)sizeof(buf) - 1) {
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf + n, sizeof(buf) - n - 1, fmt, ap);
        va_end(ap);
        buf[sizeof(buf) - 1] = 0;
    }
    if (g_logFile) {
        fputs(buf, g_logFile);
        fputc('\n', g_logFile);
        fflush(g_logFile);
    }
    OutputDebugStringA(buf);
    OutputDebugStringA("\n");
}

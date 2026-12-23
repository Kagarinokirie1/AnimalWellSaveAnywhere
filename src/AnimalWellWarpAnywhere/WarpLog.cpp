#include "WarpLog.h"
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>

static FILE* g_log = nullptr;
static std::wstring ExeDir() {
    wchar_t path[MAX_PATH * 2] = {0};
    DWORD n = GetModuleFileNameW(nullptr, path, (DWORD)(sizeof(path) / sizeof(path[0])));
    std::wstring s(path, n);
    size_t p = s.find_last_of(L"\\/");
    return p == std::wstring::npos ? L"." : s.substr(0, p);
}
void WarpLogInit() {
    if (g_log) return;
    std::wstring f = ExeDir() + L"\\AnimalWellWarpAnywhere.log";
    g_log = _wfopen(f.c_str(), L"a");
}
void WarpLog(const char* fmt, ...) {
    char buf[2048];
    SYSTEMTIME st; GetLocalTime(&st);
    int n = snprintf(buf, sizeof(buf), "[%04d-%02d-%02d %02d:%02d:%02d] ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    if (n < 0) n = 0;
    if (n < (int)sizeof(buf) - 1) { va_list ap; va_start(ap, fmt); vsnprintf(buf + n, sizeof(buf) - n - 1, fmt, ap); va_end(ap); }
    if (g_log) { fputs(buf, g_log); fputc(10, g_log); fflush(g_log); }
    OutputDebugStringA(buf);
}

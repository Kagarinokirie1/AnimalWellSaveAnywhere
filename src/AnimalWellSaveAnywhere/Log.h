#pragma once

// 极简日志：写到 <游戏目录>\AnimalWellSaveAnywhere.log（UTF-8），同时 OutputDebugString。
void LogInit();
void LogLine(const char* fmt, ...);

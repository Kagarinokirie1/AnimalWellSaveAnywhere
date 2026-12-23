#pragma once

struct ModConfig {
    bool enabled;
    bool setSpawnToCurrentRoom;
    bool requireForeground;
    int  hotkeyVk;      // 0 表示关闭热键
    int  cooldownMs;
};

extern ModConfig g_config;

// 读取 <游戏目录>\AnimalWellSaveAnywhere.ini；没有就写一份默认配置并用默认值。
void LoadConfig();

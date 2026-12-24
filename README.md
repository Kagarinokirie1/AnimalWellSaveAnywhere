# AnimalWellSaveAnywhere — 《ANIMAL WELL》随时存档 Mod

《ANIMAL WELL》原版只能在电话处存档；装上这个 Mod 后，**按 F5 就能在任何地方调用游戏自带的存档**。

## 功能

- **F5 随时存档**：任意时刻按 F5，走游戏自身的 `save_game` 存档管线（同样的存档数据拷贝、XOR 校验、写文件），
  游戏会照常弹出「You have saved %d times.」。
- **重生点同步**：存档时把 `save_data.save_position` 设为玩家当前房间（原版电话就是写电话所在房间）；
  读档后会在当前房间重生（非电话房间会在该房间左上附近出现）。可关闭。
- **精确坐标恢复**：存档时另外把玩家像素坐标记到 `AnimalWellSaveAnywhere.pos`；读档进入同一房间后
  **立刻**把玩家放回保存时的精确位置，不会先看到默认出生点（原版存档只存房间坐标，默认出生点只是房间内固定瓦片位）。
- **热键可改**：F1–F24 / 字母 / 空格等都行，也可设为 `None` 关闭热键。
- **只在游戏窗口在前台时响应**（可关闭）。
- 不修改游戏代码、不读内存作弊，只调用游戏自己的函数。

## 环境

| 项 | 要求 |
| --- | --- |
| 游戏 | ANIMAL WELL Steam PC 版 **1.0.0.20**（特征码按该版本制作） |
| 系统 | Windows 10/11 x64 |

## 安装

1. 关掉游戏。
2. 把 `dist\xinput9_1_0.dll` 复制到游戏根目录（`Animal Well.exe` 同目录）。
3. 从 Steam 正常启动游戏。游戏会加载这个同名 DLL（它代理了 XInput 的两个导出并转发给系统原版）。
4. 游戏根目录出现 `AnimalWellSaveAnywhere.log`，里面有一行 `AnimalWellSaveAnywhere v0.2.4 已加载` 即成功。

> 卸载：删除游戏根目录的 `xinput9_1_0.dll` 即可。

## 使用

游戏里按 **F5** → 游戏弹出「You have saved N times.」→ 存档完成。

配置文件 `AnimalWellSaveAnywhere.ini` 在游戏根目录（首次启动自动生成）：

```ini
Enabled=1
Hotkey=F5
SetSpawnToCurrentRoom=1
RequireForeground=1
CooldownMs=400
```

| 键 | 默认 | 说明 |
| --- | --- | --- |
| Enabled | 1 | 总开关 |
| Hotkey | F5 | 热键；F1–F24 / 单字母 / Space / Tab / Enter / 0x74；None = 关闭 |
| SetSpawnToCurrentRoom | 1 | 存档时把重生房间设为玩家当前房间 |
| RequireForeground | 1 | 只在游戏窗口前台时响应 |
| CooldownMs | 400 | 两次存档的最短间隔 |

## 构建

```powershell
pwsh -File scripts/build.ps1
```

默认用 `D:\Dev-Cpp\MinGW64\bin\g++.exe`（TDM64 4.9.2）编译 `src\AnimalWellSaveAnywhere\*.cpp`，
产物 `dist\xinput9_1_0.dll` 并自动复制到游戏根目录。`-GameDir` 可指定其它游戏目录，`-NoCopy` 只编译。

## 原理（一句话）

特征扫描找到 `save_game`（VA 0x140074F60）和 `g_application_state` 全局（VA 0x142D285F8），
把 `slot+0x1D4` 的 `save_position` 写成 `player+0x20` 的当前房间，然后直接调用 `save_game()`。
读档进入游戏（game_state 0x754CC == 4）时，按 `AnimalWellSaveAnywhere.pos` 里记录的 float 坐标，
把 `player+0x00` 的 player_position 写回并用 `player_state=18` 持续 600ms 后再置 0，恢复保存时的精确位置。
详见 [docs/存档系统分析.md](docs/存档系统分析.md) 与 [docs/反编译代码索引文档.md](docs/反编译代码索引文档.md)。

## 附加：AnimalWellWarpAnywhere（原版 M 地图双击传送）

同仓库另有从 MAXWELL 提取的「原版地图双击传送」小工具：按 M 打开原版地图（地图屏会显示一个自绘十字准星光标）→ 左键双击房间 → 传送。
用法与实现见 docs/小地图双击传送.md。源码 src/AnimalWellWarpAnywhere/，构建 scripts/build_warp.ps1。

## 文件

- `src/AnimalWellSaveAnywhere/` — Mod 源码（C++11，多文件分模块）
- `scripts/build.ps1` — 构建并复制到游戏目录
- `scripts/re_scan.py` — 关键地址复现扫描（pefile + capstone）
- `docs/` — 反编译分析文档
- `share/Mod修改内容说明.md` — 功能说明与更新记录

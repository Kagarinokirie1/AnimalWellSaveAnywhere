## 基本规则

- 始终使用中文回答；新增注释、运行日志、配置描述、文档和提交说明默认使用中文。
- PowerShell 读取文件时必须显式使用 UTF-8 编码，例如 `Get-Content -Encoding utf8`，避免脚本末尾中文字符串被按本地编码解成乱码。
- 不直接修改反编译源码或游戏本体程序集；`Decompiled/` 只作为阅读和定位 Hook 点的参考。
- 新增或修改 Mod 代码统一放在 `src/`，辅助脚本放在 `scripts/`，说明文档放在仓库根目录或 `docs/`。
- `.tools/`、`Decompiled/`、游戏本体、BepInEx 安装目录、构建产物、日志和缓存都不得提交。
- 每次修改后检查 `git status --short --ignored`，确认只跟踪本次相关代码、脚本和文档。
- 反编译工具路径在 D:\project\.tools 目录下，如果没有找到有效的反编译相关工具，请让我立刻去下载补充

## 版本与提交

- 每个 Mod 内部的代码按模块拆分到多个 `.cs` 文件（同一工程下的不同文件名），按等语义划分，禁止全部写在一个文件。
- 每个 `.cs` 文件原则上控制在 500 行以内；特殊情况下最多不超过 1000 行，且需要在该文件头部写明拆分原因。
- 每个 Mod 维护自己的版本号，版本文件放在对应 Mod 工程目录内，例如 `src/<ModName>/version.txt`。
- 版本格式使用 `主版本.次版本.补丁版本`，每格最多到 9，补丁超过 9 进位到次版本，次版本超过 9 进位到主版本，例如 `0.1.8 -> 0.1.9 -> 0.2.0`、`0.9.9 -> 1.0.0`。
- 小修小改递增补丁版本；新增功能或兼容性变化递增次版本；大规模重构或存档/配置不兼容变化递增主版本。
- 每次修改运行时插件后，同步更新插件常量、版本文件和必要文档。
- 每次新增、修改或移除 Mod 功能时，必须同步手动维护 `share/Mod修改内容说明.md`：
  - 在“当前包含的 Mod”中更新完整功能说明。
  - 在“更新记录”中追加或补充当日日期条目，说明本次新增、调整、修复或移除的功能。
  - 该文件位于 `share/` 层级并加入 Git 跟踪，不由分享包脚本自动生成。
- 修改完成后提交 Git commit；提交信息使用中文，简短说明本次变化。
- Mod 编译完成后必须同步复制到游戏对应目录下

## Animal Well 项目说明（反编译后补充）

### 游戏与引擎

- 游戏：《ANIMAL WELL》（Steam AppID 813230）PC 版 1.0.0.20，`Animal Well.exe` 34,579,968 字节。
- 引擎：Billy Basso 自研 C++ 引擎，**原生 x64 PE**（不是 Unity，没有 IL2CPP，也没有 Godot）。
  没有官方控制台 / 调试面板，所以本仓库的 Mod 只能走原生 DLL。
- 渲染 D3D12，音频 XAudio2_9，输入 XINPUT9_1_0，Steam 走 `steam_api64.dll`。
- 存档：`%USERPROFILE%\AppData\LocalLow\Billy Basso\Animal Well\AnimalWell.sav`，固定 479,360 字节（0x75080）。
- 详细反编译结论：`docs/反编译代码索引文档.md`（总索引）与 `docs/存档系统分析.md`（存档模块）。

### 项目结构

```
src/<ModName>/                  Mod 源码（C++11，一个模块一对 .cpp/.h）
  version.txt                   版本号（唯一来源，与 Version.h 的常量一致）
  Version.h / Version.cpp       Mod 名称、版本常量
  dllmain.cpp                   DllMain → 启动后台线程
  ModMain.cpp / .h              初始化流程（解析地址 → 读配置 → 热键循环）
  PatternScanner.cpp / .h       字节特征扫描（?? 通配）
  GameAddresses.cpp / .h        save_game / slots 全局地址解析 + 字段偏移常量
  SaveService.cpp / .h          随时存档业务（写 save_position + 调 save_game）
  SavedPoint.cpp / .h           精确坐标记录文件 AnimalWellSaveAnywhere.pos（二进制 AWSP v1）
  ExactPositionRestorer.cpp / .h 读档后恢复保存时精确坐标（player_state=18 burst）
  HotkeyPoller.cpp / .h         热键边沿检测（GetAsyncKeyState）+ 每圈轮询读档恢复
  Config.cpp / .h               读取 AnimalWellSaveAnywhere.ini
  Log.cpp / .h                  写 AnimalWellSaveAnywhere.log
  XInputProxy.cpp / .h          xinput9_1_0.dll 代理导出（XInputGetState / XInputSetState）
scripts/build.ps1               构建（MinGW g++）并复制 xinput9_1_0.dll 到游戏根目录
docs/                           反编译分析文档
share/Mod修改内容说明.md        功能说明与更新记录（手动维护，Git 跟踪）
```

### 构建与装载约定

- 编译器：`D:\Dev-Cpp\MinGW64\bin\g++.exe`（TDM64 4.9.2，x86_64-w64-mingw32）。用 C++11，`-static-libgcc -static-libstdc++`。
- 装载方式：把构建产物重命名为 **`xinput9_1_0.dll`** 放到游戏根目录（与 `Animal Well.exe` 同目录）。
  游戏静态导入 `XINPUT9_1_0.dll`，Windows 先从 exe 目录加载，所以会加载我们的代理 DLL；
  代理导出 `XInputGetState` / `XInputSetState` 并转发到 System32 的同名 DLL。
  （同版本第三方修改器 MAXWELL 的 README 也验证了这条 `xinput9_1_0.dll` 加载路线。）
- 构建命令：`pwsh -File scripts/build.ps1`（可 `-GameDir <游戏根目录>`，默认本仓库根目录）。
- 产物 `dist/xinput9_1_0.dll`、日志 `AnimalWellSaveAnywhere.log`、配置文件 `AnimalWellSaveAnywhere.ini` 均在游戏根目录，均不入库。
- 游戏进程是 64 位；只能用 x64 编译器。

### Animal Well 的关键地址（v1.0.0.20，务必记住）

| 名称 | VA | 说明 |
| --- | --- | --- |
| `save_game` | 0x140074F60 | 无参存档入口，特征 `C7 82 80 54 07 00 01 00 00 00 48 81 C2 00 04 00 00` |
| `g_application_state` | 0x142D285F8 | 8 字节指针，解引用得 ApplicationState；pattern `48 8B 05 ?? ?? ?? ?? 48 8B ?? ?? ?? ?? ?? 48 89 8C 1F EC 05 00 00` @0x14005117E |
| `app + 0x40C` | uint8 | current_slot |
| `app + 0x418 + 0x27010*slot` | Slot | 存档槽 |
| `slot + 0x1D4` | S32Vec2 | save_position（重生房间） |
| `app + 0x93670 + 0x20` | S32Vec2 | 玩家当前房间 |
| `app + 0x75480` | int32 | 保存状态 0/1/2 |
| `app + 0x754CC` | int32 | game_state：1=主菜单，4=游戏中；**只有 ==4 才能调 save_game**（主菜单 player 数据是空的，会把 save_position 写坏导致读档黑屏） |
| `app + 0x93670` | Player | +0=player_position FVec2(float x,y)，+8=velocity，+0x5D=player_state（18=可改坐标的传送态），+0x20=player_room，+0x98=respawn_room，+0xA0=respawn_position(8px瓦片) |

### 代码约定（补充）

- 原生 Mod 的源码不是 C#：按语义拆成多个 `.cpp` / `.h` 文件，文件名用英文 PascalCase。
  （“每个文件 ≤500 行”、按模块拆分、版本文件等规则同样适用。）
- 所有特征扫描都写进 `GameAddresses.cpp`，地址不要散落在业务代码里；特征失效时日志要明确写出。
- 业务代码必须先判空 `ApplicationState` 指针再解引用；不要从 DllMain 里做重活。
- 不修改游戏代码（不打补丁、不注入代码段），只调用游戏自身函数。
- 日志统一走 `Log.cpp`，文件在游戏根目录 `AnimalWellSaveAnywhere.log`。

## 提交

- 每次修改完代码都进行一次提交，提交 commit 标题自定，内容需要包含详细的信息，至少包含： 对应这次修改的用户提出的需求、支持进行这次提交的反编译源码证据位置、每个文件为什么要进行这样的修改;PowerShell 不支持 heredoc 语法，需要用文件形式提交创建.tmp_commit_msg.txt再提交
- 反编译完成后，必须先对反编译的代码进行一次分析，对项目结构、约束、项目约定等做出说明，写入/docs/反编译代码索引文档.md，包含项目文件索引，并对每个重要文件中包含哪些方法，用于实现什么模块等进行详细的说明，后续读取反编译代码了解更多信息后，及时更新这个文档,对于每个模块的详细说明单独写入同级其他文档，且在索引中做好说明
- 如果目前还没看过历史的提交内容，先阅读一遍提交标题以对项目有一个大体了解，按需了解提交正文内容

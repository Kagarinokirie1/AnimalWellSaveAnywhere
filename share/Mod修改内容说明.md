# Mod 修改内容说明

## 当前包含的 Mod

### AnimalWellSaveAnywhere（随时存档） v0.2.4

《ANIMAL WELL》随时存档 Mod。原版只能在电话处存档，装好后按 F5 即可随时存档。

- **F5 随时存档**：调用游戏自身的 `save_game`（0x140074F60），走原版同一条存档管线，
  游戏照常提示「You have saved %d times.」。
- **重生点同步**：存档前把 `save_data.save_position`（slot+0x1D4）设为玩家当前房间（玩家+0x20）；
  读档在所在房间重生（非电话房间在房间左上附近）。`SetSpawnToCurrentRoom=0` 可关闭。
- **精确坐标恢复**：存档时把玩家像素坐标记到 `AnimalWellSaveAnywhere.pos`；读档进入同一房间后自动放回
  保存时的精确位置（原版存档只存房间坐标，默认出生点只是房间内固定瓦片位）。
- **热键可配置**：`AnimalWellSaveAnywhere.ini` 的 `Hotkey`，支持 F1–F24 / 单字母 / Space / Tab / Enter，`None` 关闭。
- **前台限制**：默认只在游戏窗口在前台时响应（`RequireForeground`）；`CooldownMs` 防止连发。
- 安装：把 `xinput9_1_0.dll` 放到游戏根目录（与 `Animal Well.exe` 同目录），正常从 Steam 启动即可。
- 日志：`AnimalWellSaveAnywhere.log`（游戏根目录）。
- 适用版本：ANIMAL WELL PC 1.0.0.20。

## 更新记录

### 2026-12-23

- v0.2.4：彻底去掉 state18 脉冲（不再有半秒无重力穿墙飞行）—— 改为同步「玩家块影子模板」的 pos/vel 字节后直接写 player_position。
- v0.2.3：修复 player_state=18 残留（穿墙+无重力飞行）—— 同步 func 322 的玩家块影子模板 0x142CD83F0 后再写 state=0；并加重试。
- v0.2.2：修复 v0.2.1 读档后人物走得快（player_state 偶发留在 18）；改为等落地动画结束(800ms)再恢复。
- v0.2.1：修复读档后先看到约 1 秒默认位置才跳到存档位置；改为 game_state 变 4 的瞬间立刻写
  player_position + player_state=18（1500ms 覆盖落地动画）。
- v0.2.0：新增「精确坐标恢复」——读档后恢复到随时存档时的精确位置（此前只恢复房间、默认出生点）。
- 新增 AnimalWellSaveAnywhere v0.1.0：F5 随时存档、重生点同步到当前房间、热键/前台限制可配置；
  `xinput9_1_0.dll` 代理加载；附 `docs/反编译代码索引文档.md` 与 `docs/存档系统分析.md`。

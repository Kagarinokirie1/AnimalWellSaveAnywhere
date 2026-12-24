# 更新记录

## AnimalWellWarpAnywhere v0.1.1 — 2026-12-24

- 原版 M 地图屏不显示鼠标指针（游戏把光标隐藏了，GetCursorInfo flags=0 / hCursor=NULL，ShowCursor 也无效），
  新增自绘十字准星叠层窗口（屏幕置顶、点击穿透、色键透明），只在 player_state==8 的地图屏且游戏在前台时
  显示并跟随光标，离开地图自动隐藏。
- 新增 src/AnimalWellWarpAnywhere/WarpCursor.cpp/.h，WarpMain.cpp 起线程并每圈更新；版本 0.1.0 → 0.1.1。

## AnimalWellSaveAnywhere v0.2.4 — 2026-12-23

- 去掉 player_state=18 的 18 脉冲（用户反馈：v0.2.3 后每次读档稳定有约半秒「无碰撞+无重力飞行态」）。
- 新方法：把「玩家块影子模板」(0x142CD83F0) 的 pos/vel 16 字节同步成 ~目标值，再写 player_position
  → 游戏接受（~player == 模板，不再改写）。完全不用 state 18。
- 测试 5/5 成功；高频采样全程只有 state 0/2/3，无 18。

## v0.2.3 — 2026-12-23

- 修复残留的 player_state=18 卡死（用户补充：触发后角色能穿墙+无重力上下飞）：
  游戏 func 322（0x140060a00）用「玩家块影子模板」0x142CD83F0（~player 块的动态副本）比对；
  写 18 后影子也变 ~18=0xED，单写 state=0 会被写回 18。写 0 前把影子 [0x5D] 同步 0xFF(=~0) 即可。
- 偶发被游戏回落默认出生点 (7,104)：加最多 3 轮未到位重试。测试 12/12 成功。

## v0.2.2 — 2026-12-23

- 修复 v0.2.1 的「读档后人物走得快」：v0.2.1 从 game_state 变 4 的瞬间起压 player_state=18 持续 1500ms，
  会打断读档落地动画（state 3→0）的状态机，偶发把 state 留在 18（>8 的速度表分支变快）。
- 改为：game_state 变 4 后等 800ms（落地动画约 0.72s 走完）且 player_state 回到 0 后，再做 600ms 的 18 脉冲 + 250ms 写 0。

## v0.2.1 — 2026-12-23

- 修复 v0.2.0 读档后要先看到约 1 秒默认位置才跳到存档位置：改为 game_state 变 4 的瞬间
  立刻开始写 player_position + player_state=18，持续 1500ms 覆盖整个读档落地动画
  （原来等 1200ms；现在下一圈轮询≈十几毫秒内就生效）。

## v0.2.0 — 2026-12-23

- 新增「精确坐标恢复」：存档时记录玩家像素坐标到 AnimalWellSaveAnywhere.pos，
  读档进入同一房间后把玩家放回保存时的精确位置（原版只存房间坐标；默认出生点只是房间内固定瓦片位）。
- 实现：读档进入游戏瞬间（game_state 0->4）写 player_position=记录值 + player_state=18 持续 600ms，
  再 player_state=0（MAXWELL mouse_warp 同款做法）。

## v0.1.0 — 2026-12-23

- 首个版本：Animal Well 随时存档 Mod。
- F5 随时存档（调用游戏自带 save_game）。
- 存档时把 save_position 设为当前房间。
- 热键 / 前台限制 / 冷却 / 总开关 可配置（AnimalWellSaveAnywhere.ini）。
- xinput9_1_0.dll 代理加载；日志 AnimalWellSaveAnywhere.log。

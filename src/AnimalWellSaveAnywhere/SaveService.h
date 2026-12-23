#pragma once

// 立即执行一次“随时存档”：把 save_position 设为当前房间，然后调用游戏自己的 save_game()。
// 成功返回 true。内部有防重入保护。
bool SaveNow();

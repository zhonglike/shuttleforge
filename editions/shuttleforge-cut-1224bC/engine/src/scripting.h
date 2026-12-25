#pragma once
// Python 脚本层：引擎原生 C++，游戏逻辑/模组可用 Python 写
// 启动时自动执行 scripts/main.py，模块名 shuttleforge-cut
void scripting_init();
void scripting_update(float dt);

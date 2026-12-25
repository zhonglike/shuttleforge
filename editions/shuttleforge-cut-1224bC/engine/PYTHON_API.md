# Python 脚本支持（Shuttleforge-cut-1224bC）

引擎本体原生 C++17，内嵌 CPython 3，游戏逻辑和模组可用 Python 写。

## 用法
- 脚本放 `scripts/main.py`，引擎启动时自动执行
- 定义 `update(dt)` 函数后每帧调用（dt 秒）
- `import shuttleforge-cut` 访问引擎 API

## API
| 函数 | 说明 |
|---|---|
| `shuttleforge-cut.log(msg)` | 打印到引擎日志 |
| `shuttleforge-cut.dig(x, z, depth)` | 世界坐标挖土（负）/填土（正），一铲量级 |
| `shuttleforge-cut.tree_count()` | 实体树数量 |
| `shuttleforge-cut.terrain_h(x, z)` | 地形高度（含挖土偏移） |
| `shuttleforge-cut.set_time(hour)` | 设置游戏时间 0–24 |
| `shuttleforge-cut.get_time()` | 当前游戏时间 |

后续扩展：实体生成/移动、动物 AI、天气、背包物品、事件回调（砍树/钓鱼/做饭）。

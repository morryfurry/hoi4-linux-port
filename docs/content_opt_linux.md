# HOI4 内容层性能优化（Linux）

> 引擎层（LD_PRELOAD 钩子）之外的第二条线：不碰二进制，只改**游戏设置**、**defines 数值**、**Mod 启用清单**。
> 全部改动可由 `./scripts/content_opt.sh apply|revert|status` 一键切换，原始 `settings.txt` 备份在
> `~/.local/share/Paradox Interactive/Hearts of Iron IV/settings.txt.bak_hoi4pa`。

## 1. 做了什么

| 层 | 改什么 | 位置 | 生效方式 |
|---|---|---|---|
| 图形设置 | 关 bloom/sky/citysprawl/3D 模型查看器、剪影头像、关内置浏览器、anisotropy 4→0、shadowSize 2048→512 | `settings.txt` | 下次启动 |
| 存档 | `autosave="YEARLY"`、`save_career_to_cloud=no` | `settings.txt` | 下次启动；游戏内选项界面退出时会回写 settings.txt，可能把 autosave 改回 WEEKLY，需重跑 `content_opt.sh apply` |
| 游戏数值 | AI 更新频率放宽、AI 师史/勋章关掉、地图绘制距离缩短（49 条 define：NAI 15、NMilitary 2、NGraphics 32） | 本地 Mod `hoi4pa_content_opt/common/defines/zz_hoi4pa_perf.lua` | 新开档/读档后全局生效 |
| Mod 清单 | 把本地 Mod 加进 `dlc_load.json` 的 `enabled_mods` | `~/.local/share/Paradox Interactive/Hearts of Iron IV/` | 下次启动 |

### 1.1 settings.txt（脚本 `kv` 精确改键，不动文件其他行）

```
draw_bloom=no           draw_sky=no             draw_citysprawl=no
draw_hires_terrain=no   draw_postfx=no          draw_shadows=no
draw_weather_effects=no draw_water_reflections=no draw_trees=no
disable_3d_model_viewer=yes   use_silhouette_portraits=yes   use_ingame_browser=no
maxanisotropy=0         shadowSize=512
autosave="YEARLY"       autosave_tocloud=no     save_career_to_cloud=no
```

原值备份在 `settings.txt.bak_hoi4pa`；`revert` 直接整文件换回。

### 1.2 本地 Mod `hoi4pa_content_opt`

目录：`~/.local/share/Paradox Interactive/Hearts of Iron IV/mod/hoi4pa_content_opt/`
- `descriptor.mod`（含 `path="mod/hoi4pa_content_opt"`，缺这行游戏会报 `Incorrect MOD descriptor`）
- `common/defines/zz_hoi4pa_perf.lua`：只做 `NDefines.N<表>.<键> = 值` 覆盖，不拷贝原版大文件。

覆盖清单（原值 → 新值）：

**NAI：AI 计算频率放宽**
| 键 | 原值 | 新值 |
|---|---|---|
| RESEARCH_DAYS_BETWEEN_WEIGHT_UPDATE | 7 | 14 |
| EQUIPMENT_MARKET_UPDATE_FREQUENCY_DAYS | 11 | 22 |
| DAYS_BETWEEN_CHECK_BEST_DOCTRINE | 30 | 60 |
| DAYS_BETWEEN_CHECK_BEST_TEMPLATE | 7 | 14 |
| DAYS_BETWEEN_CHECK_BEST_EQUIPMENT | 7 | 14 |
| DAYS_BETWEEN_AIR_PRIORITIES_UPDATE | 4 | 7 |
| AI_UPDATE_ROLES_FREQUENCY_HOURS | 48 | 72 |
| AI_NAVAL_GOALS_UPDATE_FREQUENCY_DAYS | 7 | 14 |
| AI_CONVOY_COUNT_CACHE_REBUILD_INTERVAL_HOURS | 20 | 48 |
| UPDATE_SUPPLY_BOTTLENECKS_FREQUENCY_HOURS | 168 | 336 |
| UPDATE_SUPPLY_MOTORIZATION_FREQUENCY_HOURS | 52 | 104 |
| AIFC_UPDATE_FREQUENCY_DAYS | 5 | 10 |
| AIFC_UNIT_NUDGE_FREQUENCY_DAYS | 15 | 30 |
| RAIDS_CREATE_FREQUENCY_DAYS | 45 | 90 |
| HOURS_BETWEEN_ENCIRCLEMENT_DISCOVERY | 72 | 96 |

**NMilitary：AI 师史/勋章**
- `GENERATE_AI_DIV_COMMAND_HISTORY_ENTRIES = false`（原 true，存档膨胀源）
- `GENERATE_AI_DIV_COMMAND_MEDALS = 0`（原 0.10 概率）

**NGraphics：地图绘制距离（32 条，全部缩短）**
`UNITS_DISTANCE_CUTOFF 120→60`、`UNITS_ICONS_DISTANCE_CUTOFF 900→450`、`SHIPS_DISTANCE_CUTOFF 240→120`、
`UNIT_ARROW_DISTANCE_CUTOFF 875→500`、`DRAW_MAP_OBJECTS_CUTOFF 1100→600`、`MAP_BUILDINGS_SHRINK_DISTANCE 180→120`、
`CITY_SPRAWL_SHRINK_DISTANCE 220→150`、`PROVINCE_NAME_DRAW_DISTANCE 500→300`、`DIRECTION_POINTER_DRAW_DISTANCE 1200→600`、
`DRAW_COUNTRY_NAMES_CUTOFF 260→150`、`DRAW_REFRACTIONS_CUTOFF 250→100`、`DRAW_SHADOWS_CUTOFF 400→200`、
`AIRBASE_ICON_DISTANCE_CUTOFF 900→500`、`NAVALBASE_ICON_DISTANCE_CUTOFF 900→500`、`RADAR_ICON_DISTANCE_CUTOFF 1100→600`、
`RESOURCE_MAP_ICON_TEXT_CUTOFF 800→400`、`RESISTANCE_MAP_ICON_DISTANCE_CUTOFF 1200→600`、`CAPITAL_ICON_CUTOFF 1100→600`、
`FACILITY_DISTANCE_CUTOFF 900→500`、`LAND_COMBAT_DISTANCE_CUTOFF 1500→900`、`ADJACENCY_RULE_DISTANCE_CUTOFF 1700→900`、
`DECISION_MAP_ICON_DISTANCE_CUTOFF 1000→500`、`NAVAL_MISSION_ICONS_DISTANCE_CUTOFF 1600→800`、`WEATHER_DISTANCE_CUTOFF 1500→700`、
`PROVINCE_ANIM_TEXT_DISTANCE_CUTOFF 500→300`、`STATE_CONSTRUCTION_ICON_DISTANCE_CUTOFF 800→400`、`PROV_CONSTRUCTION_ICON_DISTANCE_CUTOFF 400→250`、
`NAVAL_MINES_DISTANCE_CUTOFF 800→400`、`CRYPTOLOGY_MAP_ICON_DISTANCE_CUTOFF 1000→500`、`PEACE_CONFERENCE_MAP_ICON_DISTANCE_CUTOFF 500→250`、
`NAVAL_COMBAT_DISTANCE_CUTOFF 1500→900`、`VICTORY_POINT_MAP_ICON_TEXT_CUTOFF {150,250,500}→{100,150,250}`。

### 1.3 验证办法（已实测）

- 游戏日志 `game.log` 仍为 `4497 defines loaded`（覆盖只改值、不增条目 → 计数不变）。
- `error.log` 中无 `zz_hoi4pa_perf.lua` 的报错。
- 加载验证（把 `zzz_probe.lua` 塞进 `common/defines/`，故意写类型错误）：
  `LUA Error: incorrect lua value: UNITS_DISTANCE_CUTOFF` → 证明 Mod 的 defines 文件确实被执行。
- 启动基准（`HOI4PA_ACCEL=0 ./scripts/bench.sh contentopt preload`）：
  `wall: defines=6.68,province=76.00,resetting=101.84,menu=111.05`
  `cpu_s: defines=3.5,provinces=64.84,resetting=97.31,menu=106.38`
  （与没有内容 Mod 的基线 108.5~111.0s / 106~113 CPU 秒同量级，启动阶段本就不受这批 define 影响；这层收益在**对局中**）。

## 2. 为什么这层有效（原理）

- **NAI 频率旋钮**：AI 的权重刷新（科研选型/装备市场/补给瓶颈/护航缓存等）都在按天数或小时数的定时器上，放宽间隔直接减少每次 tick 的重复计算量；这也是第三方 "Ultimate MP-Safe Optimization" 的主要做法。
- **AI 师史**：`GENERATE_AI_DIV_COMMAND_HISTORY_ENTRIES` 开启时每个 AI 师每次交战都写一条历史条目，后期百万级条目既占内存又拖存档。
- **绘制 cutoff**：`DRAW_MAP_OBJECTS_CUTOFF` / `*_DISTANCE_CUTOFF` 决定远景剔除；缩短后进入屏幕的顶点/文本/图标数量按距离平方级别下降，GPU 和 CPU 提交都少吃。
- **settings.txt**：bloom/sky/citysprawl 是额外全屏 pass；`disable_3d_model_viewer` 和 `use_silhouette_portraits` 免掉 3D 模型/肖像渲染；`shadowSize` 即使 `shadows=no` 也占显卡内存。
- **autosave=YEARLY**：避免每月一次写盘卡顿（月度存档在后期几十 MB）。

## 3. 没做但可做的内容层项

| 项 | 做法 | 备注 |
|---|---|---|
| 禁掉纯外观 DLC（模型/音乐/壁纸包） | 在 `dlc_load.json` 的 `disabled_dlcs` 里加对应 ID | 省内存与加载，不影响玩法；需逐个试 |
| 关 400MB 的音乐 Mod（ugc_3342874838 中华民国军歌） | 从 `enabled_mods` 去掉 | 启动更快，不影响玩法 |
| 游戏内昼夜循环开关 | 快捷键 `N` 或右下角工具栏 | 少一个全屏光照/阴影 pass（`draw_shadows=no` 已关阴影，但光照仍算） |
| 控制台 `nomapicons` | `~` 打开控制台输入 | 少一层地图图标渲染 |
| 启动参数 `-autosave=NEVER` | `./scripts/run_hoi4.sh -autosave=NEVER` | 比 `YEARLY` 更彻底，但崩档无自动存档 |

## 4. 副作用

- AI 反应变慢（数值仍平衡，只是刷新间隔变大），单机可接受；联机需与对局其它玩家用同一套 Mod，否则校验和不一致。
- 打开 Mod 会改变校验和：成就/铁人档可能被标为已修改。
- 所有改动可一键 `./scripts/content_opt.sh revert` 回到 `settings.txt.bak_hoi4pa` + 从 `enabled_mods` 摘掉 Mod 文件已就位但未启用。

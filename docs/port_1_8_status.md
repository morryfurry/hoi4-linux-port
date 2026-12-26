# #1–#8 移植状态与缺口（按 2026-12-26 的实测/源码盘点）

原项目 `~/tmp/hoi4pa`（只读克隆）：`src/games/hoi4/` 下 17 个 `hoi4_*.cpp`、共 59,641 行；17 个文件 include `<windows.h>`；
`hoi4_save_accel.cpp` / `hoi4_kswi_jit.cpp` / `hoi4_collapse_accel.cpp` 含 SEH（`__try/__except`）；
`supply_pwch.cpp` 依赖 `hooks_util.h` / `supply_witness.h` / `mimalloc.h`——这些都在空的子模块 `sdk/{algo_core,clausewitz_kit,engine_core,sig_engine}` 里，
克隆里 0 字节（`du -sh sdk` = 0）。所以原代码**在本机连 Windows 都编不起来**，更不可能直接 `g++` 到 Linux。

## 逐项缺口

| # | 原项目实现（源码/行数） | 需要 hook 的原生函数（Windows 侧依据） | Linux 侧现状 | 缺口 |
|---|---|---|---|---|
| 1 | `hoi4_supply_pwch.cpp` 3,525 行 | 补给 Dijkstra 主循环、`UpdateNavalSupplyZones`、`SupplyNonLocalRoute`、`CSupplySparseMap`、`RH24/RH12` 表 | 锚点 `Naval base province without sea province`、`!_NonLocalNodes.Contains( NodeProvince )`、`Unknown node type` 已解析（26/27） | 需要每个函数的 Linux 入口 + 结构体偏移 + 数据布局；原文件里的 `g_off_gs_tag_to_idx` 等是 `hoi4.exe` 的偏移，Linux 版不通用 |
| 2 | 同文件 + `CFixedPoint::Sqrt` 缓存 | `GetSupplyMotorizationFactor`、`CFixedPoint::Sqrt`、`RH24/RH160` 探针 | 无 | 需要 CMake/gcc 版同语义实现 + 对应 Linux 函数地址 |
| 3 | `hoi4_late_accel.cpp` 7,975 行 | `ApplyTreaty`/`ReturnOccupation`/`SetController`、`CEnemiesArea`、`CTheatreManager::BeginBundle/EndBundle`、`CArea::AddProvince`、`CDiplomacy::HasSpecialRel` 等 | 锚点 `theatremanager.endbundle` 已解析；`PEACE_TREATY_THREAT`、`NewController:` 已解析 | 20+ 个函数需要 Linux 地址与引用计数不变量；原实现依赖 SEH 守卫，Linux 改 `sigsetjmp` 或信号处理 |
| 4 | `hoi4_unit_ai_accel.cpp` 3,859 行 | `CStrategicAirManager`、`AirBaseUpdate`、`COrder::GetRootGroup`、`AccumulateSubUnitStats`、`CEquipmentStockpile`、`HasWarBetweenProvinces` | 锚点 `country.calc_modifier`、`_Priority_AboveNormal` 已解析（与部队/优先级相关） | 需要 SSE2 扫描函数在 Linux 的对位地址；BSR/LZCNT 语义一致但代码生成不同，字节签名不通用 |
| 5 | `hoi4_kswi_jit.cpp` 3,663 行 + `hoi4_jzmc_accel.cpp` 4,332 行 | `CTechnologySharing` 日更新、`StateTradeSync`、`FindWarOverlord/FindAllyOverlord`、`ResourceCalc`、`BuildingHealthRatio`、天气 | 无 | 10+ 函数；`ResourceCalc` 的 `&` 深拷贝 bug 要单独确认 Linux 版是否存在 |
| 6 | `hoi4_jzmc_accel.cpp`、`hoi4_late_accel.cpp` 部分 | `CReinforcementHandler::HourlyUpdate`、`CArmy::ApplyAttrition`、`CNavalMission`、`CTaskForceComposition`、`CGraphics::Render2dTree`、`CLocalisation::FindByHash` | 锚点 `scripted_gui.window`、`countryHourlyUpdate...`、`Decision.UpdateTargetedDecisions`、`country.daily_parallel` 已解析 | 2D UI 树/本地化查找在 Linux GL 后端的对位函数未定位 |
| 7 | `hoi4_kswi_jit.cpp` 3,663 行 | `CScriptedValueFormula::Evaluate`、脚本触发器 AST、`CFlagContainer::Find`、`CHasIdeaTrigger`、`CAddOffsiteBuildingEffect` | 只有 `incorrect header check`（zlib）等 26 条锚点，脚本 AST 相关 0 条 | **Layer-2 W^X 触发器 JIT 需要 64KB 可执行双映射页与 `mmap(PROT_READ|PROT_EXEC)` 双映射**（Linux 可做，但先要 AST 求值函数地址） |
| 8 | `hoi4_jzmc_accel.cpp` 4,332 行 | `CModifier::GetValue`、`CDynamicModifierContainer::AddToModifier`、`TradeEligibleScan`、`CPdxStringHashMap::Find`、`GetTokenString`、`FindByHashedStr`（23 份） | 锚点 `_Priority_AboveNormal`、`country.calc_modifier` 相关 | `CCountry+0x5B8` 的 J-ZMC 8192-ID 位图影子依赖 Linux 结构偏移，必须重新确认；23 处 `FindByHashedStr` 需单独定位 |

## Linux 侧已经能用的零件（#1–#8 会用到）

- `src/hook_x64.*`：Near-5 跳板 + 14 字节绝对跳回退 + W^X（`mprotect` 后只读可执行），可直接用于函数级 detour。
- `src/anchor_scan.*` + `src/anchor_cache.*`：字符串 → 唯一 xref → 函数入口（26/27 条解析，含缓存）。
- `src/fn_bounds.*`：`.eh_frame` 130,506 个函数区间，给函数级采样和 detour 边界用。
- `src/accel_sampler.*`：SIGPROF 200Hz 采样，函数级 top 输出（定位下一个 hook 点的工具）。
- `src/accel_spin.*`：任务队列空表自旋让出补丁（#9 的 Linux 侧补充，本次新增）。

## 建议顺序（按"先拿到收益、再逐项加码"）

1. 用采样器找 #7/#8 涉及的脚本函数（目前 14% 采样在脚本解析/字符串构造），先把 `0x36058b0`、`0x1356b40`、`0x3044db0` 这三个热点函数反汇编清楚——这是 #7、#8 的入口。
2. #2 的 `CFixedPoint::Sqrt` 缓存最小：只需要一个 TLS 1024 槽数组 + 一个 hook，先用采样确认该函数。
3. #1 补给 P-WCH 收益最大但工程最大，需要先把 `Naval base province without sea province`、`Unknown node type` 锚点函数反汇编出数据结构，再决定先做哪一支（海军散射差分最小）。
4. 每个 detour 都要先跑 `HOI4PA_SAMPLER_HZ=200` 前后对比，确认采样占比下降才保留。

## 2026-12-26 进展
- `src/accel_algo.{h,cpp}`：已把 #1 的 4 叉索引堆、#2 的 `CFixedPoint::Sqrt` 1024 槽 TLS 缓存、#8 的 Robin-Hood 24 字节键探针、#4/#8 的 SSE2 扫描内核按原语义写成 Linux 原生 + 单测（`test_accel` 第 9 段全过）。还差的是把内核挂到 Linux 的引擎入口（锚点）上。
- `src/accel_spin.{h,cpp}`：`0x3672760` 的 17 字节 `pause` 自旋环（空表路径）已装跳板补丁，真实进程 6 处、`patched=6 failed=0`，游戏仍加载到 `4497 defines loaded`。

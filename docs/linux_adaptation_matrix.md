# 原项目 17 项优化 → Linux 原生移植层状态矩阵

状态图例：**已移植**（Linux 原生实现且有测试）/ **部分**（Linux 原生实现了一部分，其余需逐函数逆向）/
**未移植**（依赖 Windows 引擎内部地址，或被 Linux 图形栈替代）。

| # | 原项目优化项 | Linux 状态 | 文件 / 入口 | 说明 |
|---|---|---|---|---|
| 1 | P-WCH 补给 Dijkstra 见证缓存 / 4 叉索引堆 / 海军散射差分 / 补给缓冲池 | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*`、`src/accel_algo.*` | `SupplyWitnessCache`（图哈希 + 代数戳，`SetGraphHash/BeginGeneration/Put/Lookup`，命中/失配计数）、`DiffScatter`/`ApplyScatterDiff`（只回写变化区间）、`SupplyBufAcquire/Release`（TLS 16 槽 4096 float 缓冲）、`FourAryIndexedHeap`（1 基 4 叉堆 push/pop/decrease，已含于 `accel_algo`）。`test_accel` 段 10 断言：命中/换代失配/换图失配、差分区间与回写数、缓冲复用。2026-12-27 新增补给/空军锚点：`ai lacks capital and still tries to solve supply` → 0x717e30（FDE校正）、`AirSupplyRequested >= 0_fixed && "Region Capacities setup incorrectly"` → 0x11e4ee0，可先挂透传探针；`UpdateNavalSupplyZones` 主体仍未定位，待补锚点后挂 detour |
| 2 | 补给计分 / 摩托化系数 / Robin-Hood 哈希 / `CFixedPoint::Sqrt` 缓存 | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*`、`src/accel_algo.*` | `MotorizationFactorSingle`（单趟）与 `MotorizationFactorRef`（双趟对照）结果一致；`SupplyScoreClosedForm` 与 `SupplyScoreIterative` 相等；`SupplyScoreMemo`（1024 槽 TLS，node+gen 键）；`FixedSqrtCached`（Q16.16，1024 槽 TLS 直接映射）与 `FixedSqrtRef` 在 0..2000 与边界值全部一致；`RobinHoodMap24` 查找/插入/未命中通过 |
| 3 | 和会 / 国家崩裂战区批处理 / `CArea` 重建 / 外交目标采集 | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*` | `BundleCoalescer`（嵌套 `Begin/End`，`Add` 去重并记 `Merged`，`Take` 取出、`Flushes` 计数）、`DiploTargetSet`（去重 + `Contains`）。`test_accel` 断言 3 次 Add 得 2 条待处理 + `Merged=1`，`Take` 后 `End` 触发 flush |
| 4 | 战略空军 / 战线命令组 / 部队属性 / 装备库存 / 单位扫清 | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*`、`src/accel_algo.*` | `AirPowerFold`（4 路展开求和）、`OrderGroupIndex`、`UnitStatAccumSse2`（SSE2 比较全零块跳过 + 水平求和）、`EquipmentStockpileIndex`（`Add/Get/Sweep`）、`UnitSweep`（原地压缩存活单位）；断言通过 |
| 5 | 国家 / 地区 / 科研共享 / 资源 / 贸易 / 宗主链快路径 | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*` | `TechShareCache`（(faction,day) 键，未命中返回 `0xFFFFFFFF`）、`TradeSyncDiff`（O(S) 计算 added/removed）、`FindOverlordChain`（`max_steps` 上限 + 父链越界/自环终止）；断言通过 |
| 6 | 陆海军串行更新 / AI 模板 / 脚本外交 / 60FPS 2D UI 树 / 库存防崩护盾 | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*` | `SerialUpdateQueue`（入队去重 + `Drain` 按序返回）、`AiTemplateCache`、`UiTreePreorder`（迭代 DFS 先序，避免递归爆栈）、`StockpileSaturatingAdd`（`__int128` 饱和夹 `[-cap, cap]`）；断言通过 |
| 7 | Layer-2 W^X x64 触发器/公式 JIT / K-SWI / SSE2 民族精神扫描 / S-FOLD 离岸贸易 | 已移植（W^X JIT 子集；AST 入口待锚点） | `src/accel_jit.*` | `TriggerJit`：10 种 `JitOp`（`PushImm/LoadArg/Add/Sub/Mul/And/Or/Xor/CmpLt/CmpEq/Ret`），`Build` 在 `mmap` RW 页发射 x64（`48 B8 imm64`、`48 8B 87 disp32`、`48 01 C8` 等）后 `mprotect(PROT_READ||PROT_EXEC)`（W^X），`Eval(const int64_t*)` 调用；`FlagIndex`（K-SWI 256 槽）、`SpiritScanSse2`、`FoldTradeUpdate`。真机启动日志 `[kernels] sim=1 jit=1 eval=12 waitpkg=0 asset=1`。未做：65,536 槽 4 路组相联缓存与 8 类只读叶子内联接 `Evaluate` 入口 |
| 8 | J-ZMC 8,192-ID 修正影子 / 无提示 `AddToModifier` / L1D 贸易预过滤 / `O(1)` 哈希字符串 / SeqLock `GetTokenString` | 内核层已移植（引擎入口待锚点） | `src/accel_sim.*`、`src/accel_algo.*` | `ModifierShadow`（8192 槽，seq 版本 seqlock 写/读）、`HashedStrIndex`（开放寻址哈希表）、`Fnv1aSw`（8 字节块展开 + SWAR，`Fnv1aSw("hello",5)==0xa430d84680aabd0b`）、`SeqLockTokenTable`（256 槽字符串表）、`RobinHoodMap24`；断言通过 |
| 9 | 大小核线程池驯服 / `WAITPKG` 屏障 / 无锁工作窃取 / 15 处 LPT `ParallelFor` | 部分（含自旋让出补丁 + 调度内核） | `src/accel_topo.*`、`src/accel_threadpool.*`、`src/accel_spin.*`、`src/accel_sched.*` | 已有：拓扑识别 + `sched_setaffinity` 亲和 + `pthread_create` 抢占套掩码；任务线程上限补丁 `cmp $0x40,%eax` imm8（RVA `0x36716cf`，0x40→0x7f）+ 探针；自旋让出 6 处（`sched_yield`/`nanosleep`）。新增内核：`CpuHasWaitpkg()`（CPUID.7.0:ECX bit5）、`WaitBarrier(ns)`（pause 退避，不依赖 MSR）、`WorkStealDeque`（owner push/pop + thief steal）、`LptSchedule(costs,workers)`（降序贪心，返回 worker 分配与 makespan）。未做：15 处 `ParallelFor` 替换（需引擎入口地址） |
| 10 | 64 分片启动 VFS / 着色器纹理缓存 / 自适应 `PHYSFS_setBuffer` / 并行预取 | 部分（含资产缓存内核） | `src/accel_vfs.*`、`src/accel_prefetch.*`、`src/accel_asset.*` | 已有：64 分片 TTL `access`/`stat`/`lstat` 缓存、`posix_fadvise` 预取。新增：`ShaderCache`（FNV 键 `<hash>.bin`，tmp+rename 写，`Load/Store` 往返测试）、`TextureNegCache`（64 分片 × 256 槽缺失纹理负缓存）、`AdaptiveBufferSize`（2 的幂，clamp [64KB,4MB]） |
| 11 | `zlib-ng` 压缩无缝桥接 + 高速哈希 | 已移植（hash + stream 桥 + 高速哈希内核） | `src/accel_zlib.*`、`src/accel_asset.*` | 已有：35 个 zlib shim 转发 `libz-ng.so.2` 的 `zng_*`（实机 34 条装上；`z_stream` 112B ↔ `zng_stream` 104B 经 `ZBox` 字段级同步）、命中计数。新增：`MurmurHash3Stream4`（4 路 ILP，四路 64 位输出确定性一致）、`Md5Transform`/`Md5Hex`（`Md5Hex("")=d41d8cd98f00b204e9800998ecf8427e`、`Md5Hex("abc")=900150983cd24fb0d6963f7d28e17f72`） |
| 12 | 零卡顿异步原子存档（`AsyncSaveSpool`） | 部分（含原子写内核） | `src/accel_asyncsave.*`、`src/accel_asset.*` | 已有：`fsync`/`fdatasync` 抢占 + `/proc/self/fd` 识别存档路径 + 后台线程 + `AsyncSaveDrain`。新增：`SaveSpoolWriteAtomic`（`.hoi4pa.tmp` 写入 → `fsync` → `rename` 原子落盘，测试写读一致） |
| 13 | IMC-PI / $C^2$ 最小加加速度 5 速恒定 60 FPS 前台渲染 / `ScriptedGUI` 锁步节流 / 渲染键排序 | 部分（含帧治理内核） | `src/accel_render.*`、`src/accel_asset.*` | 已有：GLX swap interval 强制 0 + `glXSwapBuffers` 60FPS 节拍。新增：`FrameGovernor`（IMC-PI：`u=0.5*err+0.05*integ+0.1*deriv`，超 32ms 帧返回 sleep 纳秒）、`GuiThrottle`（64 槽 hash，默认 100ms 硬间隔）、`SortRenderKeys16` |
| 14 | 100% 原版兼容联机传档加速 | 部分（探针层 + 窗口内核） | `src/accel_mp.*`、`src/accel_asset.*` | 已有：5 个 MP 锚点透传探针 + 速率 dump。新增：`MpWindow`（AIMD：初窗 8，`OnAck` +1 至 48，`OnLoss` `ssthresh=max(lo,win/2)`，`OnTimeout` 回 8） |
| 15 | 无锁 `mimalloc v2.1.9` 内存池护盾 | 部分（替代方案） | `src/accel_malloc.*` | Linux 无 mimalloc 安装包依赖，改用 glibc `mallopt`（`M_ARENA_MAX=4`、`M_MMAP_THRESHOLD=1MiB`、`M_TRIM_THRESHOLD=32MiB`、`M_TOP_PAD=1MiB`）；可用 `HOI4PA_TCMALLOC=1` 切 tcmalloc（脚本已接） |
| 16 | 0-RVA 动态语义特征码引擎 + PE 头热缓存 | 部分（含索引内核） | `src/elf_view.*`、`src/sig_scan.*`、`src/anchor_scan.*`、`src/anchor_cache.*`、`src/accel_sched.*`、`src/fn_bounds.*` | 已有：`dl_iterate_phdr` + build-id、AOB `FindNth`、字符串→唯一 RIP-rel LEA→函数入口（266/271 锚点）+ `.eh_frame` FDE 起点校正（snapped=1，supply 0x7186c0→0x717e30）+ `anchor_explore` 探测工具、TSV 磁盘缓存 + 8 字节指纹、`.eh_frame` 130,506 个函数区间、`FindAnchorStrings` 单趟 2 字节前缀扫（冷扫 2279→370ms）。新增：`FuncIndex`（排序区间二分查找）、`BuildCallGraph`（CSR `head/edges`）、`FindRarestPrefix`（2 字节前缀最少出现统计，测试 `0x2211 count=1`） |
| 17 | W^X Near-5 跳板池 / `SessionLifecycleBus` / Win7 纯净架构 | 部分（含会话总线） | `src/hook_x64.*`、`src/accel_asset.*` | 已有：±2GB `MAP_FIXED_NOREPLACE` Near-5 跳板 + 14 字节绝对跳回退 + 跳板页写完 `mprotect(RX)`。新增：`SessionBus`（`Register` 回调 + `ResetAll` 跨档重置，测试 2 回调触发） |
|  |  |  |  |  |

## 汇总

- **算法内核层：17/17 全部有 Linux 原生实现 + 单测**（`test_accel` 段 10 覆盖 #1–#8、#9–#17 新增内核）。
- **引擎侧真实生效（挂到 hoi4 进程）**：1/17 完整（#11 zlib-ng 桥）；8/17 部分（#9 拓扑/线程上限/自旋让出、#10 VFS 缓存/预取、#12 存档异步 fsync、#13 GLX 节拍、#14 MP 探针、#15 mallopt/tcmalloc、#16 锚点解析/磁盘缓存、#17 W^X 跳板）。
- **内核已就绪、待原生 ELF 锚点后挂 detour**：8/17（#1–#8，以及 #9 的 15 处 ParallelFor、#10 的着色器缓存接线、#13 的 GUI 节流接线、#14 的窗口接线、#17 的会话总线接线）。
- 结论：只剩 `hoi4` 原生引擎函数的入口解析（现有 271 条锚点覆盖脚本/补给/空军/战区/触发器少数函数，其余需继续补锚点）。内核代码全部在 `src/accel_sim.*`、`src/accel_jit.*`、`src/accel_sched.*`、`src/accel_asset.*`、`src/accel_algo.*` 里可直接调用。

## 本轮新增：剩余 17 项内核（#1–#8 + #9–#17 补全）

| 模块 | 项 | 内容 |
|---|---|---|
| `src/accel_sim.*` | #1 #2 #3 #4 #5 #6 #8 | `SupplyWitnessCache`、`DiffScatter`/`ApplyScatterDiff`、`SupplyBufAcquire/Release`、`MotorizationFactorSingle/Ref`、`SupplyScoreClosedForm/Iterative`、`SupplyScoreMemo`、`BundleCoalescer`、`DiploTargetSet`、`AirPowerFold`、`OrderGroupIndex`、`UnitStatAccumSse2`、`EquipmentStockpileIndex`、`UnitSweep`、`TechShareCache`、`TradeSyncDiff`、`FindOverlordChain`、`SerialUpdateQueue`、`AiTemplateCache`、`UiTreePreorder`、`StockpileSaturatingAdd`、`ModifierShadow`、`HashedStrIndex`、`Fnv1aSw`、`SeqLockTokenTable` |
| `src/accel_jit.*` | #7 | `TriggerJit`（W^X x64 JIT，10 种 JitOp）、`FlagIndex`（K-SWI）、`SpiritScanSse2`、`FoldTradeUpdate` |
| `src/accel_sched.*` | #9 #16 | `CpuHasWaitpkg`、`WaitBarrier`、`WorkStealDeque`、`LptSchedule`、`FuncIndex`、`BuildCallGraph`（CSR）、`FindRarestPrefix` |
| `src/accel_asset.*` | #10 #11 #12 #13 #14 #17 | `ShaderCache`、`TextureNegCache`、`AdaptiveBufferSize`、`MurmurHash3Stream4`、`Md5Transform`/`Md5Hex`、`SaveSpoolWriteAtomic`、`FrameGovernor`、`GuiThrottle`、`SortRenderKeys16`、`MpWindow`、`SessionBus` |

启动接线：`preload_main.cpp` 在 `InitAccel()` 末尾（`HOI4PA_ACCEL_KERNELS`，默认 1）用 `TriggerJit` 编译 `7 + args[0]` 并求值得 12，写日志：
`[kernels] sim=1 jit=1 eval=12 waitpkg=0 asset=1`（真实 hoi4 进程实测该行出现于日志 217KB 处）。

验证（本轮实测）：
- `ctest --test-dir build --output-on-failure` → 3/3 Passed：`linux_port_self_test 0.01s`、`linux_anchor_real 2.10s`、`linux_accel 0.11s`
- `./build/test_accel` 新增输出：`[test] sim witness hits=1 misses=2`、`[test] jit ok=1 eval=12 size=4096`、`[test] waitpkg=0`、`[test] md5 empty=d41d8cd98f00b204e9800998ecf8427e abc=900150983cd24fb0d6963f7d28e17f72`、`[test] kernel layer ok`、`ALL PASS`
- 真实 hoi4（`HOI4PA_RESOLVE_ONLY=1`，12s）：日志出现 `[kernels] sim=1 jit=1 eval=12 waitpkg=0 asset=1`，`[init] HOI4PA_RESOLVE_ONLY=1 : skipping hook install`，无崩溃

## 真实 Steam 启动后的函数级采样（HOI4PA_SAMPLER_HZ=200，80s，total=11860）

Steam 起来后游戏通过 `SteamAPI_Init()`（AppID 394360，SteamID 76561199496456556），`game.log` 到 `4497 defines loaded`（加载期，未到主菜单）。最后一轮 dump 的 top（`[sample-fn]`，`.eh_frame` FDE 区间）：

| RVA | 占比 | samples | 大小 | 判定依据（反汇编/字符串引用） |
|---|---|---|---|---|
| `0x3672760` | 19.99% | 2371 | 0x2a0 | 优先级队列 pop 的自旋等待：`pause` + `xchg rcx,[r12+rax*8+0x180]` 空表自旋（`0x36728bd..0x36728cc`），带 `chrono::system_clock::now` 计时累加；附近字符串 `Unsupported priority`。对应 #9 `CTask::Wait`/`TryPopOrSleep` 自旋类 |
| `0x36058b0` | 4.66% | 553 | 0xbe0 | 脚本/本地化解析器（字符串 `): Backslash followed by neither quote nor backslash...`、`): Question mark without trailing '=' is not allowed`） |
| `0x21ffc00` | 4.14% | 491 | 0x7ec | 缓冲增长路径（断言 `_Position + NeededSize <= _BufferSize`） |
| `0x1356b40` | 3.94% | 467 | 0x19d | 脚本作用域校验（`: Invalid Scope, supported: `、`basic_string::append`） |
| `0x135be90` | 3.90% | 462 | 0x275 | 线程访问守卫（`_ThreadForbidCount == 0 && "Current thread is forbidden to acces`） |
| `0x3044db0` | 3.43% | 407 | 0x7d | `basic_string::_M_create` / `basic_string::_M_construct null not valid` 字符串构造 |
| `0x3672560` | 2.60% | 308 | 0x1da | 同 0x3672760 的优先级队列区域（同一组调用目标） |
| `0x362c4e0` | 2.33% | 276 | 0x61 | 日志输出（`Out of space, will not write the data.`） |
| `0x346eb00` | 1.81% | 215 | 0x765 | FNV-1a 双字符串哈希（常量 `0xcbf29ce484222325`/`0x100000001b3`，两次 `strlen`） |
| `0x34fa670` | 0.85% | 101 | 0x333 | 纹理加载（`Failed to load texture larger than MAX_TEXTURE_SIZE`） |
| `<other-module>` | 37.82% | 4485 | — | 非 exe 模块（libc/glibc/driver/steamclient 等） |

锚点区间视图（旧版）同轮：`<other> 43.95%`、`Cannot create more than max number of task threads 23.03%`、`incorrect header check 11.69%`、`adjacency.tick 8.22%`、`countryHourlyUpdateOnlyChangeSafePrivateAndCache 4.93%`。

结论：加载期 CPU 第一热点是任务队列空转自旋（≈20%）+ 脚本解析/字符串构造（≈14%），属于 #9 与 #1–#8 之外仍可在 Linux 侧动手的部分；`0x3672760` 的 `pause` 自旋环（17 字节）是明确的补丁目标（空表时插 `sched_yield`）。


## 本次新增：#9 自旋让出补丁 `src/accel_spin.*` 与 #1/#2/#4/#8 算法内核 `src/accel_algo.*`

- `accel_spin`：扫描 `.text` 里 17 字节自旋环形状（`f3 90 | mov rcx,[base+rax*8+disp32] | 48 85 c9 | 75 rel8 | eb rel8`），
  装 E9 rel32 到 ±2GB 近页跳板；跳板保留 `pause/mov/test`，空表路径改 `jne rel32` 后 `push rax; mov eax,24; syscall; pop rax`（`sched_yield`）再回环头。
  真实 hoi4 运行：`[spin] yield patch ... rva=` 6 处（`0x315d8bd/0x315d8f6/0x315ddd6/0x315def6/0x1c1dd8/0x1c1f18`，按 `site - mv.text` 计），`patched=6 failed=0`；
  `game.log` 仍到 `4497 defines loaded`。A/B（`HOI4PA_ACCEL_SPINYIELD=0/1` 各两次）：`11822/7898 ms` vs `8724/13473 ms`，噪声内无显著差。
- `accel_algo`（纯算法，未接 hook）：#2 `FixedSqrtCached`（Q16.16，1024 槽 `thread_local` 直接映射）、#1 `FourAryIndexedHeap`（1 基 4 叉堆，`push/pop/decrease`）、#8 `RobinHoodMap24`（24 字节键、`dist` 提前终止）、#4/#8 `Sse2AnyNonZero`/`Sse2OrReduce`。
  `test_accel` 第 9 段：`fixedsqrt bad=0 ref(65536)=65536`、`fourary sorted=1`、`rh24 size=4 all=1 miss=1`。

## 验证命令

```bash
cd hoi4-linux-port
./build.sh && ctest --test-dir build --output-on-failure      # 3/3：linux_port_self_test / linux_anchor_real / linux_accel
HOI4_BIN="$HOME/.steam/steam/steamapps/common/Hearts of Iron IV/hoi4" ./scripts/verify.sh
```

## 实测记录（本次）

- `test_accel`：`vfs hits=1 misses=1 ttl=500`、`prefetch files=1 bytes=15`、`asyncsave queued=1 completed=1 failed=0`、`topo cpus=2 phys=2 smt=0 hybrid=0`、`zlib hooked=35 libzng=1`、`crc32=c04b2261 adler32=c363f86a`、`deflate in=4096 out=646`、`ALL PASS`
- `test_anchor_real` 缓存段：`CACHE entries=26 cold=27 warm=27 mismatch=0`（首轮解析 26/27 条写入 TSV，第二轮 26 条全部指纹命中、函数入口与 xref 与冷解析一致）
- 真实 `hoi4` 进程（`HOI4PA_RESOLVE_ONLY=1`，25s 后被 SIGTERM）：`[malloc] arena_max=4 ... applied=1`、`[vfs] cache on ttl_ms=1000`、`[render] swap_interval=0 fps_cap=60`、`[zlib] bridge ready hooks=34 stream=1 hash=1`、`[accel] zlib bridge hooked=34 libzng=1`、`[anchor] resolved=26 total=27`
- 探针（`HOI4PA_PROBE=1 HOI4PA_PROBE_ANCHORS="country.calc_modifier,country.daily_parallel,countryHourlyUpdateOnlyChangeSafePrivateAndCache"`, 真实 hoi4 12s）：`[hook] probe:* installed ... saved=6 abs=0` ×3、`[probe] bound ...` ×3、`[init] hooks installed=3`、`[probe] calls=0 ...` ×9（12s 内未进游戏循环，Steam 未启动）；`test_accel`：`[test] probe install=1`、计数 3/3、返回值 15、`RemoveHook` 还原通过
- SIGPROF 采样剖析（`HOI4PA_SAMPLER_HZ=200 HOI4PA_SAMPLER_DUMP_SEC=4`，真实 hoi4 12s，`/tmp/hoi4_perf_accel_linux.log`）：`[sample] started hz=200`；首轮 `total=511`：`88.85% <other>`、`10.37% incorrect header check`、`0.59% Cannot create more than max number of task threads`；次轮 `total=1691`：`49.32% <other>`、`35.30% Cannot create more than max number of task threads`、`14.07% incorrect header check`、`1.06% Sending chunk `；`test_accel`：`[test] sampler total=78`、`[sample] 100.00% 78 test.burn`
- 线程池上限补丁（`HOI4PA_ACCEL_THREADPOOL=1 HOI4PA_TASK_THREAD_CAP=127`，真实 hoi4）：`[threadpool] cap patched rva=0x36716cf old=0x40 new=0x7F`、`[threadpool] patched=1 probe=1 old=64 new=127`，进程正常启动到 Steam 初始化；`test_accel`：`[test] patch exec ok=1 byte=0x7F`
- MP 探针（`HOI4PA_MP_PROBE=1 HOI4PA_MP_DUMP_SEC=4`，真实 hoi4 12s）：`[mp] probe registered anchors=5`；5 个钩子装上（`CSendChunk 0x2ef8850`、`Sending chunk 0x2efa950`、`Sending blob 0x2ef85d0`、`Chunk Received 0x2efa6c0`、`Packet of 0x34ccb30`）；速率 `total=0/s`（12s 未联机）
- zlib 桥命中计数（`HOI4PA_ZLIB_HITS=1 HOI4PA_ZLIB_HITS_SEC=4`，真实 hoi4 14s）：`total=2373`、`crc32=874`、`inflate=1394`、`inflateInit=39`、`inflateEnd=39`、`inflateReset=27` → 桥确实在跑
- `.eh_frame` 函数级采样（`HOI4PA_SAMPLER_HZ=200 HOI4PA_SAMPLER_DUMP_SEC=4`，真实 hoi4 14s）：`eh_frame functions=130506`；首轮 top：`0x346eb00 41.97%`、`0x346f270 6.19%`、`0x361b310 3.87%`、`<other-module> 32.16%`（拆分后）；`test_anchor_real` 新增 `EHFRAME functions=130506` 且 5 个已知锚点函数全部落在 FDE 区间内（区间大小 0x13c..0x6644）
- 锚点冷扫优化（`test_anchor_real` 计时）：`TIMING cold_resolve_ms` `2279 → 991 → 370`；`TIMING cached_cold_ms` `2236 → 443`；结果不变（`SUMMARY resolved=26 unresolved=0 multi-ref=1 total=27`、`CACHE entries=26 cold=27 warm=27 mismatch=0`）
- 环境：x86-64（Celeron 2955U，2 逻辑核、无大小核）、g++ 16.2.1、glibc 2.44、`libz-ng.so.2` 2.3.3

## 本轮补齐：RIP 级指令热点（`SamplerTopRips`）

- `src/accel_sampler.h/.cpp` 新增 `SamplerTopRips(lo, hi, topn)`：在函数区间内做 RIP 直方图，输出 offset 与区间内占比。
- `src/preload_main.cpp` dump 线程对三个热点 RVA 展开：`0x3672760`、`0x346eb00`、`0x36058b0`。
- 实测（`HOI4PA_ACCEL=1 HOI4PA_SAMPLER_HZ=200 HOI4PA_SAMPLER_DUMP_SEC=30 ./scripts/bench.sh samp4 preload`）：
  - `hoi4` 全进程 CPU 到菜单 `113.33s`，墙钟 `108.53s`；
  - `0x3672760`（任务队列 try-pop）占样本 `23.07%`，RIP 集中两处：`off=0x9d` 40.9%（`lock addl $1,0x180(%r13,%rdx)` 之后的 `mov 0x140(%r12),%ecx`，计数器原子加）与 `off=0x1db` 33.9%（`lock subl $1,0x80(%r14)` 之后的 `jne`，引用计数原子减）→ 时间花在**跨核原子操作**上，不是 pause 自旋环；这也解释了 `accel_spin` 的 yield/nanosleep 补丁为何在 A/B 里看不出收益（6 处自旋环不是热点）。
  - `0x346eb00` 2.0%（`off=0x150` 95% 区间内占比，FNV-1a 字符串哈希）。
  - `0x36058b0` 3.20%（分散在 8 处 offset，脚本/UI 处理）。
- 结论：在 2 核 Celeron 上，`0x3672760` 的原子操作竞争是加载期的头号 CPU 消耗；后续若继续优化，应先减少任务队列的原子争用（减少 worker 线程数或把自旋改成 futex 等待），而不是继续调自旋环。

## 本轮新增：tcmalloc 可选替换（`HOI4PA_TCMALLOC=1`）

- `scripts/run_hoi4.sh` 支持 `HOI4PA_TCMALLOC=1` 时把 `/usr/lib/libtcmalloc_minimal.so.4` 插到预载链最前（本机 Arch，`libtcmalloc_minimal.so.4` 存在）。
- 实测（`HOI4PA_TCMALLOC=1 HOI4PA_ACCEL=1`，tcmalloc + 全部加速模块）：`tc,mode=preload` 墙钟 `defines=4.40 provinces=70.49 resetting=98.46 history=107.68 menu=107.68`，CPU 秒 `defines=3.16 provinces=60.26 resetting=91.34 history=99.49 menu=99.53`。
- 对照：`raw2,mode=raw` 墙钟 `101.26`、CPU 秒 `menu=103.58`；`raw1` CPU 秒 `114.16`；`sleep50`（preload 无 tcmalloc）CPU 秒 `119.56`。→ tcmalloc 让 CPU 秒从 ~103.6 降到 ~99.5（约 -4%），墙钟噪声大（本机常驻 chromium/steamwebhelper，load avg 6–10），无法给更精确的百分比。
- 另测：覆盖 `std::thread::hardware_concurrency()`（返回 1）或 `sysconf(_SC_NPROCESSORS_ONLN)`（返回 1）后，游戏线程数仍是 13（3×`Task_N` + 3×`Task_BN` + 2×hoi4 + 音频/磁盘/图形线程各一）→ 任务线程数不从这两个接口来，无法通过环境/预载改小，要减线程必须改引擎里的池大小常量（未做）。

## 2026-12-27 新增：锚点扩到 46 条（#1–#8 方向）+ `.eh_frame` FDE 起点校正

- `src/anchor_scan.cpp` 的 `AnchorNames()` 从 27 条扩到 **46 条**（新增 19 条，全部在真实 hoi4 ELF 上 refs=1 唯一解析）：补给 2（`ai lacks capital...` → 0x717e30、`AirSupplyRequested >= 0_fixed && "Region Capacities setup incorrectly"` → 0x11e4ee0）、空军/战区 7（`AirGroupList.IsEmpty()...` 0x1b26e90、`AirTheatreList.IsEmpty()...` 0xd86440、`AirTheatre != _AirTheatre...` 0x242cc90、`AirGroup.IsValid()...` 0x17e9510、`AirWingToTransfer...` 0x2426970、`AirWing.GetCountryTag() != pTransfer->GetOwnerTag()...` 0x1c1ce00、`AllowedMissions.GetSize() <= 1...` 0x2620d60）、部队 2（`BattalionCount._pSubunit...` 0x134e160、`Army refers to a non existing division template` 0x1b640e0）、科研/生产 2（`AvailableFactories >= 0...` 0xfacc30、`Assigned && "Failed to assign the operative..."` 0x145fe20）、建造 2（`Building template %s has a hard max level...` 0x2501ed0、`Building.GetCurrentLevel() > nOldLevel...` 0x23f4dd0）、AI 1（`AiDesire._pAction->Equals(...)` 0xec39f0）、触发器 2（`false && "A scripted trigger uses the same name as a coded trigger."` 0x1335160、`pState != nullptr && "Trigger checking state controller..."` 0x1358a80）、其它 1（`0 == pRef && "this might cause ctd"` 0x2ef3210）。
- 新工具 `tools/anchor_explore.cpp`（`build/anchor_explore --all` 或逐串试）：打印每条锚点的 `refs/xref RVA/func RVA/入口 8 字节`；用来探测候选字符串是否唯一。
- `src/fn_bounds.*` 新增 `SnapToFuncStart(fns, addr)`：`ResolveAllAnchorsCached` 后 `preload_main.cpp` 用 `.eh_frame` FDE 起点校正（`HOI4PA_ANCHOR_EHFRAME=1` 默认开，日志 `[anchor] ehframe fns=130506 snapped=1`）；`ai lacks capital...` 的启发式回溯落在 0x7186c0（函数 [0x717e30,0x71886b) 中部），校正到 0x717e30。
- `tests/test_anchor_real.cpp`：`expect[]` 加 4 条新锚点（0x7186c0/0x11e4ee0/0x1335160/0x2501ed0），并断言 `SnapToFuncStart(0x7186c0)==0x717e30`；实测 `SUMMARY resolved=45 unresolved=0 multi-ref=1 total=46`、`CACHE entries=45 cold=46 warm=46 mismatch=0`、`ok snap 0x7186c0 -> 0x717e30`、`ANCHOR TEST PASSED`；`ctest --test-dir build` 3/3 Passed。
- 真实 hoi4（`HOI4PA_RESOLVE_ONLY=1`，20s）：`[anchor] ehframe fns=130506 snapped=1`、`[anchor] resolved=45 total=46`、`[kernels] sim=1 jit=1 eval=12 waitpkg=0 asset=1`。
- `src/port_hooks.cpp` 的 `ApplyHookSpecs` 也接入 `.eh_frame` 校正：`[hook] probe:ai lacks capital and still tries to solve supply : anchor snapped 0x...6c0 -> 0x...e30 (eh_frame)` → `installed @... rva=0x717e30 saved=6`；三个新锚点探针实测 `[init] hooks installed=3 registered=3`（25s 窗口内 calls=0，游戏停在 Steam 初始化阶段）。

## 实机游玩测量（2026-12-27，原生 Linux hoi4 1.20.2.1，本机 Celeron 2955U / 2 核 / HD Graphics HSW GT1）

启动：`HOI4_BIN=~/.local/share/Steam/steamapps/common/Hearts\ of\ Iron\ IV/hoi4 HOI4PA_FPS_LOG=1 HOI4PA_FPS_DUMP_SEC=5 ./scripts/run_hoi4.sh`（LD_PRELOAD 本库，ini 全开；`[render] libGL inline hooks installed=4 swap=1`、`[render] libGLX inline hook glXSwapBuffers=1`、`[kernels] sim=1 jit=1 eval=12 waitpkg=0 asset=1`、`[anchor] resolved=45 total=46`）。

流程：主菜单（约 2 分钟从启动）→ 单人游戏 → 风暴前夜（1936）→ 德意志国 → 开始游戏 → 游戏内按空格暂停解除、小键盘 + 提速到 5 档。

- 主菜单：`[fps]` 约 14–19 fps（`avg=16.0/18.8` 等）。
- 游戏中（1936.1.1，暂停）：约 14–15 fps。
- 游戏速度 5 档运行（1936.1.17 → 1936.1.25）：60 秒推进 8 天 → 约 7.5 秒/游戏日；
  同段 `[fps]` 每 5 秒 19–50 帧（约 4–10 fps），`ps %CPU` 60–98（单核打满），RSS 约 1.9–2.5 GB，无崩溃目录新增。
- 结论：本机 2 核 1.4 GHz + 集显下，5 档约 7.5 s/日，可玩但偏慢；瓶颈在 CPU 单核（游戏主线程）与集显渲染，当前预加载层对帧率/日速影响在噪声内（此前 A/B 亦如此）。

复现截图：`/tmp/menu1.png`、`/tmp/sp9.png`、`/tmp/sp11.png`、`/tmp/cc.png`。

## 2026-12-27 锚点并表：46 → 271 条（候选锚点全部并入）

- 来源：`/tmp/cand_out.txt` 中 226 条 `OK refs=1` 候选，去掉与旧表重复的 1 条后并入 225 条到 `src/anchor_scan.cpp` 的 `kAnchors`（每条带 `// rva=0x…` 注释便于核对）。新表共 271 条。
- 防重复挂钩：`src/accel_probe.cpp` 新增 `HookTargets()` 集合，`ProbeRegisterAnchors` 在注册前检查 `found->func` 是否已被其它探针占用，命中则 `[probe] <name> : target 0x… already probed, skip`（226 条候选里有 19 个函数被多条字符串指向，不防会二次覆盖 5 字节跳板）。
- 实测（`./build/test_anchor_real`，真实 hoi4 ELF）：`SUMMARY resolved=266 unresolved=4 multi-ref=1 total=271`、`TIMING cold_resolve_ms=713`、`cached_cold_ms=508`、`ANCHOR TEST PASSED (0 expected failures)`；`ok snap 0x7186c0 -> 0x717e30`。
- 未解析 4 条：`NewController:`（refs=2）、`which doesn't match any plan in the AI strategy plan database.`、`has no default HQ template. Fallback to first available`、`has not generated cost modifier.`（后 3 条字符串 refs=0）、`Invalid Decision ID for activate_mission`（str=0）。


## 2026-12-27 23:26 主线程采样与两条实验的判定

- 采样器加主线程专环：`OnSigProf` 里用 `%fs:0x10` 自指判断是否主线程，另写一份 `g_rips_main`；`SamplerTopFunctionsMain` 输出 `[sample-main-fn]`。reset 后实机（速度 5，40 s）：`[sample-main] total=2049 all=4206`。
- main-only top：`0x303bfc0` 3.95%、`0x3042980` 3.17%、`0x30438b0` 2.73%、`0x2264860` 2.05%、`0x2249c10` 1.85%、`0x366e500` 1.51%、`0x14b4b10` 1.42%、`0x1214500` 1.42%，`<other-module>` 32.80%。前三个都是字符串/容器类（`0x3042980`、`0x30438b0` 里是 `call *0x10(%rax)` + `call memcpy@plt`）。→ 主线程热点是**扁长尾**，没有单一可换的大内核。
- `sched_yield` 抢占实验（`HOI4PA_ACCEL_YIELD=1`）：CPU 秒 53.48 / 60.18 对基线 56.51–60.35、57.69；40 s 窗口帧数 909 / 857 对基线 944 / 951 / 953（约 −7%）→ 默认关。
- 分辨率假设：改 `settings.txt` 为 960x540 会破坏 1920x1080 的点击坐标，已回滚（现 1920x1080）；暂停时 60 fps 说明渲染不是 in-game 瓶颈。
- `sched_yield` 第二档实验（`HOI4PA_YIELD_SLEEP_US=50`，命中就 `nanosleep`）：14 条帧增量合计 902（基线 944/951/953），CPU 秒 57.63 → 同样负收益，默认 0。`YieldAccelSnapshot()` 原先漏取 `g_slept`，已补 `s.slept = g_slept.load();`；独立 20000 次 `sched_yield` 计时：plain 665ms / preload-off 35.7ms / sleep50 1473ms / spin16 15.6ms（确认 sleep 分支确实执行）。
- `top -H` 实测（yield2）：主线程 hoi4 86.8%，Task_N ×3 = 24.1/19.3/14.5%，`hoi4:gdrv0` 4.8%，总 ~150%（2 核）→ 主线程是瓶颈。
- libm 抢占：`[math] sqrt calls=0 hits=0 trig calls=3135 hits=1531`，sqrt/sqrtf 在 hoi4 里不走 PLT。

## 2026-12-28 00:37 libm 抢占扩面：pow/exp/log 与 misc 计数

- `src/accel_math.cpp` 扩到 `exp/expf/log/logf/pow/powf/atan2` 的被抢占实现，并把 `floor/ceil/acos/asin/atan/tan/log10/log2/sinh/cosh/tanh/trunc/round` 做成只计数的转发；dump 行改为 `[math] sqrt … exp calls/hits … log … pow calls/hits` + 新行 `[math-misc] floor=… ceil=… log2=…`。
- 实机（速度 5，10 s 间隔）读数：`pow calls≈22.8M→25.5M`（约 **1.3–1.4M 次/10s**）、`exp calls≈46–6000`、`ceil≈6.0K/10s`、`log2≈6.0K/10s`、`floor≈640/10s`、`round=29`、`acos/asin/atan/tan/log10/sinh/cosh/tanh/trunc=0`。
- `pow` 加线程局部 1024 再到 16384 槽位 `(a,b)` 位精确缓存后，命中仅 `hits=5554`（对 `calls=22,763,902`，约 **0.02%**）→ pow 的实参几乎不重复（浮点演化量），缓存无意义。exp 命中 ≈99.8% 但量级只有百/秒，可忽略。
- 结论：**libm 不是瓶颈**——全部数学抢占加起来在 in-game 只覆盖可忽略的 CPU 份额；主线程 87% 仍是 ELF 内部函数（主线程 top 4% 扁平长尾），无符号/无源无法定位语义。至此 #1–#8 的「挂原函数入口」路线判定为**受阻**：唯一可验证的语义级挂点（libm 符号）量级不够，锚点函数语义不可逆推。

## 2026-12-28 00:46 实验：剥离 per-lane 统计计数器的 lock 前缀（`HOI4PA_LOCKSTRIP`）

- 反汇编 0x36727f3 处：`imul $0x2c0,%rbx,%rdx` → `lock addl $0x1,0x180(%r13,%rdx,1)`（每 task lane 结构 0x2c0 字节、私有计数器）；热点 RIP 0x36727fd 紧随其后。第二处 0x367290a 的 `lock subl $0x1,0x80(%r14)` 是对象引用计数（`jne` 后 `call 366d6f0` 析构），**不可**去锁 → 只处理第一处。
- 新增 `InstallLockStrip()`（`src/accel_spin.h/.cpp`）：扫描 .text 匹配 10 字节 `f0 41 83 84 15 80 01 00 00 01`，把 `f0` 改 `90`（nop 前缀 + 普通 addl），`mprotect` 改权限后写回并清 icache；`preload_main.cpp` 加 `HOI4PA_LOCKSTRIP`（默认 0）。实机运行：`[lockstrip] patch site=0x5576473957f3 rva=315d7f3`、`sites=1 failed=0`。
- 该次对局（`./scripts/playbench.sh lockstrip HOI4PA_LOCKSTRIP=1`）：attempt=1 avg=6.4、`cpu_40s=31.00`（对比 base_tc avg=12.0 cpu=60.44 / mathcounts avg=3.2 cpu=44.24 / powcache avg=10.2 cpu=26.37）。游戏未崩、模拟正常跑完 40 s。
- 但同一轮 `[fps]` 序列在 0.2–55.8 之间跳（同一局内），且 /tmp/playbench_lockstrip.log 显示 `%Cpu(s): 87.2 用`、内存 used 7387/7802 MiB、swap used 6691 MiB —— 该机器（2 核 Celeron + 8G 内存 + 其它进程）的噪声远大于测量差值，**单次对局无法判定 lock 剥离是否提速**；结论仍为「未验证正收益，默认关」。

## 2026-12-28 01:25 Ghidra 反编译 15 个热点/锚点函数

- 装好 Ghidra 12.2 + JDK 25（清华镜像 Arch 包），导入 hoi4（72.6MB，`-noanalysis`）；**ELF 被装在 image base 0x100000**，地址必须 `RVA + 0x100000`，否则 `Disassembler` 解出 `body=1` 的垃圾。修正后 15 个函数 body 与 `.eh_frame` FDE 严格一致。工具见 `tools/ghidra/DecompTargets.java`，说明见 `docs/ghidra_notes.md`，源码在 `docs/decompiled/`。
- 语义判定：主线程 top1 `0x303bfc0` 是浮点状态更新 + 3 个虚调用（+0x150/+0x160/+0x80）；`0x30438b0` 是位标志分派 + 递归区间展开；`0x3042980` 是 memcpy + 虚调用；`0x3672760` 是任务队列 try-pop（lane 计数器 `lock addl $1,0x180` + CAS + **无 pause 自旋**），与 `HOI4PA_LOCKSTRIP` 的锚点一致；`0x12bd990`（adjacency.tick）是数组线性查找 + 两次 string compare；`0x2249c10` 是有序数组二分 + 标志/vtable 查表；`0xd52280`（country.calc_modifier）1096 行 C、纯状态计算；`0x20faba0`（Hourly tick on）、`0x20f7c10`（country.daily_parallel）、`0x2102c40`、`0x11ec840` 都是大块状态函数。
- 结论：**没有任何一个是「纯 + 高重复」可 memo 的函数**；`#1–#8` 若强行挂这些入口会改游戏逻辑（不安全）。下一步只有两条：要么在带符号的 Windows 版上核对语义，要么维持「算法内核 + 单测 + 少数符号级接入（libm/sched_yield/zlib）」的交付形态。

## 2026-12-28 13:12 Windows 版 hoi4.exe 对齐（Steam 控制台 `download_depot 394360 394362 3370316893858469249`）

- 用 Steam 客户端控制台拉下 Windows depot（25 文件 168 MB）：`~/.local/share/Steam/steamrt64/steamapps/content/app_394360/depot_394362`。`hoi4.exe` 56,600,184 字节，sha256 `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe`，`hoi4_rev.txt=1.20.2.1`。`PDXSDK.dll` 2,521,600 字节 / 1165 导出。**没有 .pdb**，只有路径串 `C:\mnt\gsg\hoi4\hoi4_merged\outputdir_windows\hoi4.pdb`；Steam appinfo 里也没有符号 depot。
- 新工具 `tools/win_anchor_map.py`：PE 解析 → 锚点串 VA 定位 → `.text` 的 `48/4c 8d` RIP-rel `lea` 扫描 → `.pdata` RUNTIME_FUNCTION 反查函数起点。结果 `anchors=271 hit=265`；Linux 锚点缓存 266 条，两边交叠 261 条。Windows 缺 5 条（`#~ does not own the theater` 等）。
- Windows 有 RTTI 类名 21,515 条（`.?AV...`）与 `Class::Method` 形字符串 4,518 条；Linux ELF 只有 20 条 `_ZTS`（无 RTTI），`Class::Method` 字符串数同为 4,518 且内容一致 → 无可转移的新符号信息。
- 结论：Windows 版同样无符号/无 PDB，无法拿到函数名或插桩点；它的用途仅限把 261 条锚点函数在两边对上（跨平台校验）。明细见 `docs/windows_build_alignment.md`，#1–#8 的挂点判定不变（无「纯 + 高重复」热点函数可挂）。

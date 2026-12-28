# HOI4-Perf-Accelerator — Linux 原生移植层（平台层就绪）

原项目是 Windows x64（MSVC、PE、version.dll 代理注入）的 `hoi4.exe` 内联补丁集。
本目录是**平台层**的原生 Linux 重写：保留原项目「0-RVA 特征码 → 校验 → 近跳板安装」的模型，
把 Win32/PE 依赖换成 ELF/`dl_iterate_phdr`/`mprotect`/`LD_PRELOAD`，可编译、可自测、可挂载。

## 结论（原问题：移植到 Linux 上有作用吗）

- **想立刻生效**：用原版 + Steam Proton。原 README 已给出：
  `WINEDLLOVERRIDES="version=n,b" %command%`，Wine/Proton 闪退时 `mimalloc_slab=0`。
  这条路线零移植成本，原项目 298 条钩子/24 项结构体偏移全部可用。
- **原生 Linux 二进制（非 Proton）**：本目录已能**在真实 `hoi4` 进程里解析出 266/271 条字符串锚点**并
  安装内联钩子（见 `docs/anchors_linux_1.20.2.1.md`）。原项目的优化逻辑（detour 本身）仍需逐条移植；
  当前默认不装任何优化钩子，`HOI4PA_DEMO_HOOK=1` 装一个只计数的透传桩验证链路。
- 原因：298 条钩子地址、24 项结构体偏移、`Cantelli`/`MAD` 计时护栏、补给寻路/脚本 JIT 补丁点
  都依赖 `hoi4.exe` 的具体二进制布局；原生 Linux 版是另一套编译产物，地址与指令序列全不相同，
  必须对原生 ELF 用本目录的 `FindNth`/`AnchorIndex` 重新扫描并逐条校验（body contract 思路保留）。

## 已移植（本目录，可编译可测）

| 原项目（Win32/PE） | Linux 替代 | 文件 |
|---|---|---|
| `sig_engine::PeView` 模块基址/段 | `dl_iterate_phdr` + PT_LOAD 可执行段 + build-id | `src/elf_view.*` |
| 0-RVA AOB 扫描 / 锚点索引 | IDA 风格模式解析、`FindNth`、2–4 字节锚点 hash | `src/sig_scan.*` |
| 近跳板上的指令搬运 | 最小 x86-64 长度解码器（未知 opcode fail-closed） | `src/x64_len.*` |
| Near-5 跳板 | 目标 ±2GB `MAP_FIXED_NOREPLACE` 页 + `E9 rel32`；回退 14 字节 `FF25` | `src/hook_x64.*` |
| 原字节保存/恢复 | `RemoveHook` + `mprotect` 恢复页权限 | `src/hook_x64.*` |
| `version.dll` 代理加载器 | `LD_PRELOAD` 构造函数 + `/proc/self/exe` 宿主判定 | `src/preload_main.cpp` |
| ini 配置解析与日志 | `IniFile` + 追加日志 + `CLOCK_MONOTONIC`/`gettid` | `src/proc_guard.*` |
| 298 条钩子表 | `HookSpec { name, pattern, anchor, nth, detour }` 注册框架 | `src/port_hooks.*` |
| `ResolveUniqueStringFn`（PE 字符串锚点→函数） | `FindAnchorString` + RIP-rel LEA 索引 + prologue 回溯 | `src/anchor_scan.*` |

## 加速模块（Linux 原生实现，本次新增）

| 模块 | 作用 | 开关（env，默认值） | 文件 |
|---|---|---|---|
| zlib-ng 桥 | 把宿主已导出的 `crc32`/`adler32` 与 `deflate*`/`inflate*` 全套转发给 `libz-ng.so.2`（`z_stream` 112B ↔ `zng_stream` 104B 经 `ZBox` 字段同步） | `HOI4PA_ACCEL_ZLIB=1`、`HOI4PA_ZLIB_STREAM=1`、`HOI4PA_ZLIB_HASH=1` | `src/accel_zlib.*` |
| 拓扑/亲和 | 读 `/sys/devices/system/cpu/cpu*/topology/*` 与 `cpu_capacity`，按物理核选最高算力逻辑核，`sched_setaffinity` + 抢占 `pthread_create` 给新线程套掩码 | `HOI4PA_ACCEL_TOPO=0`（默认关） | `src/accel_topo.*` |
| VFS 缓存 | 64 分片 TTL 缓存，抢占 `access`/`stat`/`lstat`；`/proc` `/sys` `/dev` 与存档目录直通 | `HOI4PA_ACCEL_VFS=1`、`HOI4PA_VFS_TTL_MS=1000` | `src/accel_vfs.*` |
| GLX 帧率治理 | 抢占 `glXGetProcAddressARB`/`glXGetProcAddress`，强制 swap interval=0，并给 `glXSwapBuffers` 包 60 FPS 节拍器 | `HOI4PA_ACCEL_RENDER=1`、`HOI4PA_SWAP_INTERVAL=0`、`HOI4PA_FPS_CAP=60` | `src/accel_render.*` |
| 页缓存预热 | `posix_fadvise(WILLNEED)` 遍历游戏目录 | `HOI4PA_ACCEL_PREFETCH=0`（默认关） | `src/accel_prefetch.*` |
| 分配器调参 | glibc `mallopt`：`M_ARENA_MAX=4`、`M_MMAP_THRESHOLD=1MiB`、`M_TRIM_THRESHOLD=32MiB`、`M_TOP_PAD=1MiB` | `HOI4PA_ACCEL_MALLOC=1`、`HOI4PA_ARENA_MAX=4` | `src/accel_malloc.*` |
| 存档异步 fsync | 抢占 `fsync`/`fdatasync`：存档路径 `dup(fd)` 后交给后台线程，调用方立即返回 | `HOI4PA_ACCEL_ASYNC_SAVE=1` | `src/accel_asyncsave.*` |
| 锚点磁盘缓存 | `build_id` 键控 TSV，`anchor → func_rva` + 入口 8 字节指纹校验，命中免扫描；冷路径单趟多锚点字符串扫描 + `memchr` 化 LEA 索引（27 锚点冷解析 2279→370ms；现 46 锚点，`.eh_frame` 校正入口 1 条） | `HOI4PA_ANCHOR_CACHE=/path/cache.tsv`（默认 `~/.cache/hoi4pa/anchor_cache.tsv`） | `src/anchor_cache.*` |
| 运行时探针 | 给锚点函数装透传计数桩（不改行为），周期 dump 调用次数，给下一轮移植排序 | `HOI4PA_PROBE=1`、`HOI4PA_PROBE_ANCHORS=all`、`HOI4PA_PROBE_DUMP_SEC=10` | `src/accel_probe.*` |
| SIGPROF 采样剖析 | `ITIMER_PROF` 按 CPU 时间采 RIP（1MiB 样本环），两套归并同时输出：锚点区间版（旧）+ **`.eh_frame` FDE 真实函数边界版**（`SamplerTopFunctions`，`.eh_frame` 解析 130,506 个函数区间，`<gap-in-module>`/`<other-module>` 分桶） | `HOI4PA_SAMPLER_HZ=0`（>0 开，如 200）、`HOI4PA_SAMPLER_DUMP_SEC=10`、`HOI4PA_SAMPLER_FUNCS=1` | `src/accel_sampler.*`、`src/fn_bounds.*` |
| zlib 桥命中计数 | 每条 shim 入口 `atomic` 自增，周期 dump 各 zlib 函数被调用次数，用来判断桥是否真的跑在热路径上 | `HOI4PA_ZLIB_HITS=1`、`HOI4PA_ZLIB_HITS_SEC=10` | `src/accel_zlib.*` |
| 联机传档探针（#14） | 5 个 MP 锚点（`CSendChunk Execute: chunk `/`Sending chunk `/`Sending blob size `/`Chunk Received [`/`Packet of `）调用总数与 /s 速率 | `HOI4PA_MP_PROBE=1`、`HOI4PA_MP_DUMP_SEC=10` | `src/accel_mp.*` |
| 主线程采样 | SIGPROF 采样的主线程专环（`%fs:0x10` 自指比对），输出 `[sample-main]` 与 `[sample-main-fn]`，剥离 3 个 Task_N worker 的噪声 | `HOI4PA_SAMPLER_HZ=200` | `src/accel_sampler.*` |
| `sched_yield` 抢占（实验） | 抢占 `sched_yield`：每 16 次真实让出、其余用 `pause` 自旋顶替。实测 CPU 秒 53–60（基线 56–60）、40s 帧数 857/909（基线 944/951/953）→ fps 略低，默认关 | `HOI4PA_ACCEL_YIELD=0`（默认关）、`HOI4PA_YIELD_DUMP_SEC=10` | `src/accel_yield.*` |
| libm 数学函数抢占（#2） | 抢占 `sqrt/sqrtf/sin/cos`，thread_local 1024 槽位精确缓存 sqrt/sqrtf。实测 hoi4 不经过 PLT 调 sqrtf（calls=0），sin/cos 命中 1531 | `HOI4PA_ACCEL_MATH=1` | `src/accel_math.*` |
| 线程池上限（#9） | 探针统计该函数入口调用次数（含成功创建分支，不等于撞上限次数）；原地补丁 `cmp $0x40,%eax` 的 imm8（RVA `0x36716cf`）改 127，签名校验 + `mprotect` 改写 | `HOI4PA_ACCEL_THREADPOOL=1`、`HOI4PA_TASK_THREAD_CAP=127`、`HOI4PA_TASK_THREAD_PATCH=1` | `src/accel_threadpool.*` |

总开关 `HOI4PA_ACCEL=0` 关掉以上全部。完整 17 项状态见 `docs/linux_adaptation_matrix.md`。

## 算法内核层（#1–#8 + #9–#17 补全，17/17 项均有 Linux 原生实现 + 单测）

| 模块 | 覆盖项 | 内容 | 开关 |
|---|---|---|---|
| `src/accel_sim.*` | #1 #2 #3 #4 #5 #6 #8 | `SupplyWitnessCache`（图哈希+代数戳）、`DiffScatter/ApplyScatterDiff`、`SupplyBufAcquire/Release`、`MotorizationFactorSingle/Ref`、`SupplyScoreClosedForm/Iterative`、`SupplyScoreMemo`、`BundleCoalescer`、`DiploTargetSet`、`AirPowerFold`、`OrderGroupIndex`、`UnitStatAccumSse2`、`EquipmentStockpileIndex`、`UnitSweep`、`TechShareCache`、`TradeSyncDiff`、`FindOverlordChain`、`SerialUpdateQueue`、`AiTemplateCache`、`UiTreePreorder`、`StockpileSaturatingAdd`、`ModifierShadow`、`HashedStrIndex`、`Fnv1aSw`、`SeqLockTokenTable` | `HOI4PA_ACCEL_KERNELS=1` |
| `src/accel_jit.*` | #7 | `TriggerJit`（W^X x64 表达式 JIT，10 种 `JitOp`，`Build` 后 `mprotect RX`）、`FlagIndex`（K-SWI）、`SpiritScanSse2`、`FoldTradeUpdate` | 同上 |
| `src/accel_sched.*` | #9 #16 | `CpuHasWaitpkg`、`WaitBarrier`、`WorkStealDeque`、`LptSchedule`、`FuncIndex`、`BuildCallGraph`（CSR）、`FindRarestPrefix` | 同上 |
| `src/accel_asset.*` | #10 #11 #12 #13 #14 #17 | `ShaderCache`、`TextureNegCache`、`AdaptiveBufferSize`、`MurmurHash3Stream4`、`Md5Transform/Md5Hex`、`SaveSpoolWriteAtomic`、`FrameGovernor`、`GuiThrottle`、`SortRenderKeys16`、`MpWindow`、`SessionBus` | 同上 |

`HOI4PA_ACCEL_KERNELS=1` 时启动会做一次 JIT 就绪自检并写日志 `[kernels] sim=1 jit=1 eval=12 waitpkg=0 asset=1`（真实 hoi4 进程已验证）。内核层为纯算法、可独立单测，引擎侧入口仍未挂 detour（见下）。

## 未挂引擎入口的项（原生 ELF 侧待补锚点）

- 17 项**算法内核全部已有 Linux 原生实现 + 单测**；真实挂进 hoi4 进程生效的为 **#11 完整** + **#9 #10 #12 #13 #14 #15 #16 #17 部分**（详见 `docs/linux_adaptation_matrix.md` 表）。
- #1–#8 的内核（补给/摩托化/批处理/空军/科研/UI 树/JIT/修正影子）已可调用，但 `hoi4` 原生引擎对应函数入口多数不在现有 271 条锚点中（2026-12-27 新增 19 条补给/空军/战区/触发器等锚点，仍有缺口），需要继续解析锚点后写 detour。
- Win32 专属件在 Linux 上的对应物：`D3DCOMPILER_47.dll` 着色器缓存 → OpenGL 路径无对应；
  `ntdll`/`mimalloc` slab → `mallopt` 近似或 `LD_PRELOAD` 换分配器；
  `SetThreadAffinityMask` → `sched_setaffinity`；`WIN32_FILE` 异步 IO → `io_uring`/`open(O_DIRECT)`；
  SEH → `sigaction` 兜底；WAITPKG 运行期探测 → `cpuid`（Linux 下 `umwait` 需 C0.2 且非通用，未启用）。
- 具体挂钩地址：已按锚点解析出 266/271 条（`docs/anchors_linux_1.20.2.1.md`，build-id `4b8afdfd67524b45a4fc1231d1d63377cd506bde`）；
  剩 1 条（`NewController:` 引用 2 处）用签名/调用图消歧。候选字符串可用 `./build/anchor_explore --all` 或逐串试（打印 refs/xref/func RVA/入口 8 字节）。
  锚点入口在 `preload_main.cpp` 与 `port_hooks.cpp` 都用 `.eh_frame` FDE 起点校正（`HOI4PA_ANCHOR_EHFRAME=1`，实测 `snapped=1`：`ai lacks capital...` 0x7186c0→0x717e30）；detour 实现仍按功能逐条移植。

## 构建与自测

```bash
./build.sh
# 产物：build/libhoi4_perf_accel_linux.so
# 自测：ctest --test-dir build --output-on-failure  → 3/3 Passed
```

手动等价命令：

```bash
g++ -std=c++20 -O2 -fno-omit-frame-pointer -fPIC -shared \
  src/elf_view.cpp src/sig_scan.cpp src/x64_len.cpp src/hook_x64.cpp \
  src/proc_guard.cpp src/port_hooks.cpp src/preload_main.cpp -ldl \
  -o libhoi4_perf_accel_linux.so
g++ -std=c++20 -O2 -fno-omit-frame-pointer tests/test_linux_port.cpp \
  src/elf_view.cpp src/sig_scan.cpp src/x64_len.cpp src/hook_x64.cpp \
  src/proc_guard.cpp src/port_hooks.cpp -ldl -o tests/test_linux_port
./tests/test_linux_port
```

自测覆盖：模式解析/掩码、`FindNth` 多命中、锚点索引、push/mov/sub/call/rip-rel/ret 解码、
模块视图与 RVA 换算、近跳板安装 → 调 detour → 调 trampoline → 卸载还原（12 nop 前导目标函数）。

## 挂载方式

```bash
HOI4_BIN=/abs/path/to/hoi4 ./scripts/run_hoi4.sh
# 或手动：
HOI4PA_INI=$PWD/config/hoi4_perf_accel.ini \
LD_PRELOAD=$PWD/build/libhoi4_perf_accel_linux.so \
  /abs/path/to/hoi4
```

宿主判定：`/proc/self/exe` basename 必须是 `hoi4`（或 `hoi4_*` 前缀）；不匹配则静默退出。
调试时 `HOI4PA_SKIP_HOST_CHECK=1` 可跳过。ini 字段：`[general] enabled/host`，`[linux] log/log_path`。

挂载成功后的日志（示例）：

```
[init] version=linux-port-0.1 pid=52071 tid=52071 epoch_ns=11310130121490
[init] exe=hostloop base=0x560a03777000 text=0x560a03778000 size=0x161 build_id=838d4b010e5f...
[init] hooks installed=0 registered=0
[init] 签名表为空：平台层就绪，需按原生 ELF 填充 HookSpec 后再启用加速钩子
```

## 接入一条新钩子

```cpp
// 在 preload_main.cpp 的 InitPlatform() 里，ApplyHookSpecs 之前：
static int MyDetour(int a);
lp::HookSpecs().push_back({
    "example_tick", "", "country.calc_modifier", 0,
    reinterpret_cast<void*>(&MyDetour), nullptr});
```

`HookSpec.anchor` 非空时按字符串锚点解析函数入口（唯一引用才动手）；`pattern` 非空时按 AOB 扫描。
`HookSpec.detour` 非空即作为跳转目标；也可留空并用 `resolve(hit_addr)` 由命中地址计算目标。
校验流程保留原项目的 fail-closed 约定：扫描不到 / 引用不唯一 → 不安装、写日志、不启用该子系统。

## 实测（真实进程）

`HOI4PA_RESOLVE_ONLY=1 LD_PRELOAD=build/libhoi4_perf_accel_linux.so ./hoi4` 日志：

```
[init] exe=hoi4 base=0x562b5d67b000 text=0x562b5db8a000 size=0x317a0ed build_id=4b8afdfd67524b45a4fc1231d1d63377cd506bde
[anchor] country.calc_modifier  xref=0x562b5e3cd297 func=0x562b5e3cd280 rva=0xd52280
...
[anchor] resolved=26 total=27
[init] HOI4PA_RESOLVE_ONLY=1 : skipping hook install
```

`HOI4PA_DEMO_HOOK=1` 时：`[hook] demo.country_calc_modifier : installed @0x562b5e3cd280 rva=0xd52280 saved=6 abs=0`，
`hooks installed=1 registered=1`；计数线程每 5s 打印 `[demo] country.calc_modifier calls=N`。
（无 Steam 运行时进程停在 `SteamAPI_Init` 失败处，所以该计数为 0；计数桩本身的递增与透传由
`tests/test_linux_port` 的 `TestCountDetour` 断言覆盖。）

`HOI4PA_SAMPLER_HZ=200 HOI4PA_SAMPLER_DUMP_SEC=4 HOI4PA_ZLIB_HITS=1 HOI4PA_ZLIB_HITS_SEC=4`（真实 hoi4 14s）新增两类实测输出：

```
[sample] eh_frame functions=130506 path=.../Hearts of Iron IV/hoi4
[sample-fn]  41.97%      217 rva=0x346eb00 size=0x765 -
[sample-fn]   6.19%       32 rva=0x346f270 size=0x565 -
[sample-fn]  34.24%      177 <unmapped>        (拆分后为 <other-module> = 32.16%)
[zlibhits] total=2373
[zlibhits] crc32                    874
[zlibhits] inflate                  1394
[zlibhits] inflateInit                39
[zlibhits] inflateEnd                 39
[zlibhits] inflateReset               27
```

Steam 启动后（`SteamAPI_Init` 通过，`game.log` 到 `4497 defines loaded`）再采 80s，`total=11860`，`.eh_frame` 函数级 top：
`0x3672760 19.99%`（任务队列空表 `pause` 自旋）、`0x36058b0 4.66%`（脚本解析器）、`0x21ffc00 4.14%`（缓冲增长）、
`0x1356b40 3.94%`（脚本作用域校验）、`0x135be90 3.90%`（线程访问守卫）、`0x3044db0 3.43%`（字符串构造）、
`0x3672560 2.60%`、`0x362c4e0 2.33%`（日志）、`0x346eb00 1.81%`（FNV-1a 哈希）、`<other-module> 37.82%`。
逐函数判定依据见 `docs/linux_adaptation_matrix.md`。

新增：`src/accel_spin.*`（任务队列空表自旋让出，`HOI4PA_ACCEL_SPINYIELD`，默认 1）与 `src/accel_algo.*`（#1/#2/#4/#8 纯算法内核，带单测）。

自测命令：

```bash
ctest --test-dir build --output-on-failure     # 3/3：平台层 + 真实 hoi4 锚点解析 + 加速层自测
HOI4_BIN="$HOME/.steam/steam/steamapps/common/Hearts of Iron IV/hoi4" ./build/test_anchor_real
```

## 已知边界

- `x64_len` 只覆盖编译器前导常见编码，未知操作码返回 `len=0`，`InstallHook` 直接拒绝安装（不猜长度）。
- `E9 rel32` 要求跳板在 ±2GB 内；`AllocNear` 逐页向下/向上找空位，找不到时回退 14 字节绝对跳。
- 钩子需常驻：`RemoveHook` 必须在目标函数不再被调用之后执行，否则原字节恢复会造成竞争。
- 本次验证环境：x86-64、g++ 16.2、glibc 2.44、`MAP_FIXED_NOREPLACE` 可用。

## 内容层优化（设置 + defines Mod）

引擎钩子之外的第二条线，不碰二进制：`./scripts/content_opt.sh apply|revert|status`
改 `settings.txt`（关 bloom/sky/citysprawl/3D 模型查看器、剪影头像、禁内置浏览器、anisotropy 0、shadowSize 512、autosave YEARLY），
并在本地 Mod `mod/hoi4pa_content_opt/common/defines/zz_hoi4pa_perf.lua` 里做 49 条 `NDefines` 覆盖（NAI 15 / NMilitary 2 / NGraphics 32）
（NAI 更新频率、NMilitary 师史/勋章、NGraphics 绘制 cutoff）。全部细节与验证记录见 `docs/content_opt_linux.md`。
已实测加载无报错、`4497 defines loaded` 不变、定义文件确被执行（塞探针得到 `LUA Error: incorrect lua value: UNITS_DISTANCE_CUTOFF`）。

- 反编译说明见 docs/ghidra_notes.md

## Windows 版对齐记录

`docs/windows_build_alignment.md`：Steam 控制台下载的 Windows depot 394362（hoi4.exe 56,600,184 字节，无 PDB）与 Linux ELF 的锚点函数对照（271 条锚点里 261 条两边都能解析），工具 `tools/win_anchor_map.py`。Windows 版同样无符号，不提供额外插桩点。

# Ghidra 反编译管线（hoi4 1.20.x Linux ELF）

用于给「无符号、无源码」的 hoi4 热点函数和锚点函数取语义，判断 `#1–#8` 算法内核能否挂到具体函数入口。

## 工具链（已装）

- Ghidra 12.2（Arch 包 `ghidra-12.2-1-x86_64.pkg.tar.zst`）+ OpenJDK 25（Arch 包 `jdk25-openjdk-25.0.5.1.u2-1-x86_64.pkg.tar.zst`），从清华 Arch 镜像取（GitHub 直连 60KB/s，镜像 10MB/s）。
- 解包：`tar --zstd -xf ghidra12.pkg.tar.zst -C ~/tools/gx`，`tar --zstd -xf jdk25.pkg.tar.zst -C ~/tools/jdkx`。
- Arch 的 jdk 包把 `$JAVA_HOME/conf` 做成指向 `/etc/java25-openjdk` 的符号链接（解包后不存在），需要：
  `rm ~/tools/jdkx/usr/lib/jvm/java-25-openjdk/conf && cp -r ~/tools/jdkx/etc/java25-openjdk ~/tools/jdkx/usr/lib/jvm/java-25-openjdk/conf`

## 关键陷阱：Ghidra 的 image base 是 0x100000

Ghidra 的 ELF loader 把 PIE 装在 image base `0x100000`（`Blocks.java` 实测 `.text = 0x6171c0 - 0x378f0dd`），
而运行时 RVA（`dl_iterate_phdr` 的 `dlinfo` 基址相减结果）是相对 0 的。所以：

```
Ghidra 地址 = 运行时 RVA + currentProgram.getImageBase().getOffset()   // 0x100000
```

不加上这个偏移，`Disassembler` 会在另一个函数中间开始解码 → 出现 `body=1`（只解出一条指令）或解出别的函数。
修正后 15 个目标函数的 `body` 与 `.eh_frame` FDE 尺寸完全对上（303bfc0:3d3 → body=979 等）。

## 函数边界：用 .eh_frame FDE

`tools/ghidra/dump_fde.cpp` + `src/fn_bounds.cpp` 导出全部函数区间：

```bash
g++ -O2 -I src tools/ghidra/dump_fde.cpp src/fn_bounds.cpp -o /tmp/dump_fde
/tmp/dump_fde "$HOME/.local/share/Steam/steamapps/common/Hearts of Iron IV/hoi4" > /tmp/fde.txt   # 130506 行 "start size"
```

## 运行（导入一次，-noanalysis，之后 -process 复用）

```bash
export JAVA_HOME=~/tools/jdkx/usr/lib/jvm/java-25-openjdk
export PATH=$JAVA_HOME/bin:$PATH
GHIDRA=~/tools/gx/opt/ghidra
GAME="$HOME/.local/share/Steam/steamapps/common/Hearts of Iron IV/hoi4"

# 首次：导入 + 反编译（参数是 rva:size，脚本内部 +0x100000）
$GHIDRA/support/analyzeHeadless ~/tools/ghidra_proj hoi4c \
  -import "$GAME" -noanalysis -scriptPath ~/tools/ghidra_scripts \
  -postScript DecompTargets.java \
  303bfc0:3d3 3042980:b64 30438b0:2d2 3672760:2a0 d52280:226e 12bd990:13c \
  ee7350:25a 20f7c10:1b58 20faba0:6644 2102c40:2d92 2264860:954 2249c10:df \
  11ec840:1ad9 14b4b10:424 1214500:425 > /tmp/ghidra_run5.log 2>&1

# 之后：对已导入项目再跑（新项目名/新目标都行）
$GHIDRA/support/analyzeHeadless ~/tools/ghidra_proj hoi4c \
  -process hoi4 -noanalysis -scriptPath ~/tools/ghidra_scripts \
  -postScript DecompTargets.java <rva:size> ...
```

输出是 `INFO DecompTargets.java> === FUNC <rva>:<size> ...`，其后的 C 代码是裸行，按 `=== FUNC` 切块提取即可。

## 已反编译函数（`docs/decompiled/*.c`）

| rva | FDE 大小 | 语义 | 结论 |
|---|---|---|---|
| 0x3672760 | 672 | 任务队列 try-pop：lane 计数器 `lock addl $1,0x180(%r13,%rdx)`（lane 步长 0x2c0）、CAS 取号 + 取 slot。 | 每 pop 两次 `LOCK`，热点在 lock 后第一条指令（RIP 0x36727fd）。`HOI4PA_LOCKSTRIP` 实验就改这一条：10 字节 `f0 41 83 84 15 80 01 00 00 01` → 把 `f0` 改 `90` 后普通 add。每 pop 还有一个 slot 自旋 `while (slot==0)`，无 `pause`。 |
| 0x303bfc0 | 979 | 主线程 top1：浮点状态更新 + 三个虚调用（vtable +0x150、+0x160、+0x80），写回 +0x70/+0x74/+0x114 等位置与时间累加。 | 不是纯函数，无法 memo；无字符串锚点。 |
| 0x30438b0 | 722 | 位标志分派（0x2c 附近 byte：bit0/2/8 的 vector 追加 + bit1/4 的 memcpy + bit8 递归区间）。 | 递归调用自身（+0x0 结构），入参是结构指针与索引。 |
| 0x12bd990 | 316 | 锚点 `adjacency.tick`：数组线性查找（+0x10/+0x1c 计数），两次字符串比较（0xf6ee20、0x1c06e80），返回命中指针或 0。 | 有 string 键可比（锚点名字符串该处用的），但线性查找表小、调用量 6 万/40s，收益 < 0.1%。 |
| 0x2249c10 | 223 | 对有序数组二分（`uint*` 步长 4），命中后查 `_DAT_0464ca28+0x68` 标志与 vtable 回调，返回 +2 字段或 0。 | 纯读，可 memo：但调用量 ~2%，且键=param_2（实体 id），命中分布未知。 |
| 0x14b4b10 | 1060 | 省份几何循环：取 `+0x88/+0x8c/+0x90/+0x94` 坐标做浮点计算。 | 归 `#11` 已有的数学路径，无独立可挂点。 |
| 0x1214500 | 1061 | `ushort` 三数组查找（+0x220/+0x238/+0x250）后调后续函数。 | 状态查询函数。 |
| 0x2264860 | 2388 | 容器/对象遍历 + 虚调用（`call *0x10(%rax)`）。 | 待读。 |
| 0xee7350 | 602 | 锚点 `Decision.UpdateTargetedDecisions`。 | 待读。 |
| 0xd52280 | 8814 | 锚点 `country.calc_modifier`（1096 行 C，虚调用 + 全部修正器遍历）。 | 太大且依赖全局状态，不可 memo。 |
| 0x20f7c10 | 6797 | 锚点 `country.daily_parallel`。 | 待读。 |
| 0x20faba0 | 26180 | 锚点 `Hourly tick on `。 | 待读。 |
| 0x2102c40 | 11764 | 锚点 `countryHourlyUpdateOnlyChangeSafePrivateAndCache`。 | 待读。 |
| 0x11ec840 | 6873 | 锚点 `Naval base province without sea province`。 | 待读。 |
| 0x3042980 | 2916 | 主线程 top2：`memcpy` + 虚调用（`call *0x10(%rax)`）。 | 与 30438b0 同族（容器）。 |

## 判定

- **没有任何一个热点函数是「纯 + 高重复」的**：主线程 top 全是状态变更类（写回 + 虚调用 + 容器）；任务队列是原子争用；libm 量级不够（见 matrix 的 00:37 段）。
- 所以 `#1–#8` 的引擎侧挂点不成立：这些内核必须改造成「直接挂到这些状态函数上」的安全性无法成立（会改变游戏逻辑）。后续要么在有符号的 Windows 版上取值，要么维持「算法内核 + 单元测试 + 已可用的少数符号级接入（libm / sched_yield / zlib）」的交付形态。

## 复现失败点

- 若 `analyzeHeadless` 报 `NoSuchFileException: .../conf/security/java.security` → 修 `conf` 符号链接（见上）。
- 若报 `Directory not found: ~/tools/ghidra_proj` → 先 `mkdir -p`。
- 若反编译结果 `body=1` 或函数名对不上 → 地址没加 `0x100000`。
- 反汇编失败时最多只能 `Disassembler.disassemble(start, new AddressSet(start, end))` 循环补洞；已试「用 `DisassembleCommand`」同样可行，但直连 API 更稳。

## 第二批（2026-12-28 05:35）：锚点探针热点 + 加载期热点

| rva | FDE 大小 | C 行数 | 语义 | 能否挂内核 |
|---|---|---|---|---|
| 0xdca910 | 2084 | 297 | 锚点 `RESOURCES_ADDITIONAL_TOOLTIP`，实机 659,649 次/40s 的最高探针：`FUN_00eca910(country, state, out_string)` 拼资源 tooltip 文本串，开头 `FUN_02349c10(param_1+0x538, *(u32*)(state+0xd8))` 查类型表，再看 `param_1+0x1b4` 布尔，往 `param_3` 的 `std::string` 追加行 | 否（写字符串 + 依赖实时状态） |
| 0x27c2e50 | 4784 | 728 | 锚点 `Unknown node type`：脚本/触发器解析器的大块状态函数 | 否 |
| 0x346eb00 | 1893 | 320 | 字符串驻留（interning）函数：`Fnv1a` 哈希 (`0xcbf29ce484222325`/`0x100000001b3`) + 两个 `strlen` + 写两张开放寻址表（0x10 与 0x18 步长） | 否（写表） |
| 0x3044db0 | 125 | 32 | 哈希表查找：`func_0x03757f20(param_2)` 取哈希 → 桶 `±0x104` → 链上比较 `len` + `memcmp`，返回命中指针或 0 | **纯读，可 memo 候选**（调用量小） |
| 0x362c4e0 | 97 | 35 | 流读取器推进一个字节（`+0xc`/`+0xd` 哨兵） | 否（改状态） |
| 0x21ffc00 | 2028 | — | 缓冲 grow 路径（脚本解析） | 否 |
| 0x36058b0 | 3040 | — | 脚本解析器主循环（加载期 4.66%） | 否 |
| 0x1356b40 | 413 | — | 结构体拷贝/作用域状态（加载期 3.94%） | 否 |
| 0x135be90 | 629 | — | vtable 构造/析构（加载期 3.90%） | 否 |
| 0x3672560 | 474 | — | 任务队列的同一族（有无法反编译的 EXTERNAL 跳转，说明是 PLT 调用跳去任务池） | 否 |

结论没变：**有调用量的热点函数全是状态变异型**；纯读候选（0x2249c10、0x12bd990、0x3044db0）每个只占样本 1–2%，memo 命中率未知且收益 < 1%。#1–#8 的内核依然没有可安全挂的入口。

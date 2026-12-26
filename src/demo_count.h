// demo_count.h — 透传计数桩：不改变被钩函数行为，只累加一个 64 位计数器。
// 布局（x86-64）：
//   9C                      pushfq
//   50                      push rax
//   48 B8 <&counter>        movabs rax, &counter
//   48 FF 00                inc qword ptr [rax]
//   58                      pop rax
//   9D                      popfq
//   FF 25 00000000          jmp qword ptr [rip+0]
//   <abs64 tramp>           ← BindCountDetour 回填
#pragma once
#include <cstdint>

namespace lp {

// 生成计数桩（可执行页内），counter 必须常驻。返回桩地址。
void* MakeCountDetour(uint64_t* counter);

// 把 trampoline 地址写进桩尾的绝对跳槽（InstallHook 成功后调用）。
bool BindCountDetour(void* stub, void* tramp);

}  // namespace lp

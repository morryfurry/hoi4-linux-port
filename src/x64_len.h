// x64_len.h — 最小 x86-64 指令长度解码器（hook 搬运前导用）。
// 只覆盖编译器 prologue 常见指令；遇到不确定的编码一律返回 len=0，
// 由调用方 fail-closed 拒绝安装钩子。
#pragma once
#include <cstddef>
#include <cstdint>

namespace lp {

struct DecodedInsn {
    uint8_t len      = 0;
    bool    rel32    = false;  // 末尾 4 字节是 rel32（E8/E9/0F 8x）
    bool    rel8     = false;  // 末尾 1 字节是 rel8（EB/7x/E0-E3）
    bool    rip_rel  = false;  // 含 RIP 相对 disp32
    int8_t  disp_off = 0;      // rip_rel 时 disp32 相对指令首字节的偏移
    bool    ok() const { return len != 0; }
};

DecodedInsn DecodeInsn(const uint8_t* code, size_t avail);

}  // namespace lp

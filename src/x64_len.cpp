// x64_len.cpp
#include "x64_len.h"

namespace lp {

DecodedInsn DecodeInsn(const uint8_t* code, size_t avail) {
    DecodedInsn out;
    if (!code || avail == 0) return out;

    size_t i = 0;
    uint8_t rex = 0;
    bool op16 = false;
    for (;;) {
        if (i >= avail) return out;
        uint8_t b = code[i];
        if (b == 0x66) { op16 = true; ++i; continue; }
        if (b == 0x67 || b == 0xF0 || b == 0xF2 || b == 0xF3) { ++i; continue; }
        if (b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 || b == 0x64 || b == 0x65) { ++i; continue; }
        if (b >= 0x40 && b <= 0x4F) { rex = b; ++i; continue; }
        break;
    }
    if (i >= avail) return out;
    const bool w = (rex & 8) != 0;
    const uint8_t op = code[i++];

    auto need = [&](size_t n) { return i + n <= avail; };
    auto parse_modrm = [&](bool& rip, int8_t& disp_off) -> bool {
        if (i >= avail) return false;
        const uint8_t modrm = code[i];
        const uint8_t mod = modrm >> 6;
        const uint8_t rm = modrm & 7;
        ++i;
        if (mod != 3 && rm == 4) {
            if (!need(1)) return false;
            const uint8_t sib = code[i++];
            if (mod == 0 && (sib & 7) == 5) {
                if (!need(4)) return false;
                i += 4;
            }
        }
        if (mod == 0 && rm == 5) {
            if (!need(4)) return false;
            rip = true;
            disp_off = static_cast<int8_t>(i);
            i += 4;
        } else if (mod == 1) {
            if (!need(1)) return false;
            i += 1;
        } else if (mod == 2) {
            if (!need(4)) return false;
            i += 4;
        }
        return true;
    };

    bool has_modrm = false;
    bool has_imm8 = false;
    size_t imm_bytes = 0;
    bool is_rel32 = false;
    bool is_rel8 = false;

    if (op == 0x0F) {
        if (i >= avail) return out;
        const uint8_t op2 = code[i++];
        if (op2 >= 0x80 && op2 <= 0x8F) { is_rel32 = true; }
        else if (op2 == 0x05 || op2 == 0x0B || op2 == 0xA2 || op2 == 0x31 || op2 == 0xA2) {
            // syscall / ud2 / cpuid / rdtsc —— 无额外字节
        } else if (op2 == 0x1E || op2 == 0x1F ||
                   (op2 >= 0x10 && op2 <= 0x17) ||
                   (op2 >= 0x18 && op2 <= 0x1F) ||
                   (op2 >= 0x28 && op2 <= 0x2F) ||
                   (op2 >= 0x40 && op2 <= 0x4F) ||
                   (op2 >= 0x50 && op2 <= 0x6F) ||
                   (op2 >= 0x74 && op2 <= 0x76) ||
                   op2 == 0x7E || op2 == 0x7F ||
                   (op2 >= 0x90 && op2 <= 0x9F) ||
                   (op2 >= 0xA3 && op2 <= 0xA5) ||
                   (op2 >= 0xAB && op2 <= 0xAF) ||
                   (op2 >= 0xB0 && op2 <= 0xB7) ||
                   (op2 >= 0xB9 && op2 <= 0xBF) ||
                   (op2 >= 0xC0 && op2 <= 0xC1) ||
                   (op2 >= 0xC8 && op2 <= 0xCF)) {
            if (op2 >= 0xC8 && op2 <= 0xCF) {
                // bswap r, 无 modrm
            } else {
                has_modrm = true;
                if (op2 == 0x70 || op2 == 0x71 || op2 == 0x72 || op2 == 0x73) has_imm8 = true;
            }
        } else {
            return out;  // 未知两字节操作码，fail-closed
        }
    } else {
        switch (op) {
            case 0x50: case 0x51: case 0x52: case 0x53:
            case 0x54: case 0x55: case 0x56: case 0x57:
            case 0x58: case 0x59: case 0x5A: case 0x5B:
            case 0x5C: case 0x5D: case 0x5E: case 0x5F:
            case 0x90: case 0x98: case 0x99: case 0xC3: case 0xCC:
            case 0xF4: case 0xF8: case 0xF9: case 0xFA: case 0xFB: case 0xFC: case 0xFD:
            case 0x9C: case 0x9D:
                break;
            case 0xC2: imm_bytes = 2; break;
            case 0xCD: imm_bytes = 1; break;
            case 0x6A: imm_bytes = 1; break;
            case 0x68: imm_bytes = op16 ? 2 : 4; break;
            case 0xB0: case 0xB1: case 0xB2: case 0xB3:
            case 0xB4: case 0xB5: case 0xB6: case 0xB7: imm_bytes = 1; break;
            case 0xB8: case 0xB9: case 0xBA: case 0xBB:
            case 0xBC: case 0xBD: case 0xBE: case 0xBF:
                imm_bytes = w ? 8 : (op16 ? 2 : 4);
                break;
            case 0xE8: case 0xE9: is_rel32 = true; break;
            case 0xEB: case 0xE3: case 0xE0: case 0xE1: case 0xE2: is_rel8 = true; break;
            case 0x70: case 0x71: case 0x72: case 0x73: case 0x74: case 0x75:
            case 0x76: case 0x77: case 0x78: case 0x79: case 0x7A: case 0x7B:
            case 0x7C: case 0x7D: case 0x7E: case 0x7F: is_rel8 = true; break;
            case 0x80: case 0x83: case 0xC0: case 0xC1: case 0xC6: case 0x6B:
                has_modrm = true; has_imm8 = true; break;
            case 0x81: case 0xC7: case 0x69:
                has_modrm = true; imm_bytes = op16 ? 2 : 4; break;
            case 0xA8: imm_bytes = 1; break;
            case 0xA9: imm_bytes = op16 ? 2 : 4; break;
            case 0xF6: has_modrm = true; has_imm8 = true; break;
            case 0xF7: has_modrm = true; imm_bytes = 4; break;
            case 0x63: case 0x89: case 0x8B: case 0x8D: case 0x01: case 0x03: case 0x09: case 0x0B:
            case 0x21: case 0x23: case 0x29: case 0x2B: case 0x31: case 0x33: case 0x39: case 0x3B:
            case 0x84: case 0x85: case 0x86: case 0x87: case 0x88: case 0x8A: case 0x8C: case 0x8E:
            case 0x8F: case 0xFE: case 0xFF: case 0xD0: case 0xD1: case 0xD2: case 0xD3:
            case 0x08: case 0x10: case 0x18: case 0x20: case 0x28: case 0x30: case 0x38:
                has_modrm = true; break;
            default:
                return out;  // 未知单字节操作码，fail-closed
        }
    }

    bool rip = false;
    int8_t disp_off = 0;
    if (has_modrm) {
        if (!parse_modrm(rip, disp_off)) return out;
    }
    if (has_imm8) { if (!need(1)) return out; i += 1; }
    if (imm_bytes) { if (!need(imm_bytes)) return out; i += imm_bytes; }
    if (is_rel32) { if (!need(4)) return out; i += 4; }
    if (is_rel8) { if (!need(1)) return out; i += 1; }

    if (i > 15) return out;  // x86-64 指令上限 15 字节
    out.len = static_cast<uint8_t>(i);
    out.rel32 = is_rel32;
    out.rel8 = is_rel8;
    out.rip_rel = rip;
    out.disp_off = disp_off;
    return out;
}

}  // namespace lp

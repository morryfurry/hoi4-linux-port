#!/usr/bin/env python3
"""win_anchor_map.py — 对 Windows hoi4.exe 做锚点字符串 -> 引用函数映射，与 Linux 锚点并表。
用法: win_anchor_map.py <hoi4.exe> <anchor_scan.cpp> <out.txt>
"""
import re, struct, sys, bisect

def parse_anchors(cpp):
    s = open(cpp, encoding='utf-8', errors='ignore').read()
    i = s.find('kAnchors')
    j = s.find('};', i)
    body = s[i:j]
    out = []
    for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', body):
        lit = m.group(1)
        # C escape decode
        lit = lit.encode('utf-8').decode('unicode_escape')
        out.append(lit)
    return out

def load_pe(path):
    data = open(path,'rb').read()
    e_lfanew = struct.unpack_from('<I', data, 0x3c)[0]
    nsec = struct.unpack_from('<H', data, e_lfanew+6)[0]
    optsz = struct.unpack_from('<H', data, e_lfanew+20)[0]
    opt = e_lfanew+24
    magic = struct.unpack_from('<H', data, opt)[0]
    base = struct.unpack_from('<Q', data, opt+24)[0] if magic==0x20b else struct.unpack_from('<I', data, opt+28)[0]
    secoff = opt + optsz
    secs = []
    for i in range(nsec):
        o = secoff + i*40
        name = data[o:o+8].rstrip(b'\0').decode('latin1')
        vsize, va, rsize, rptr = struct.unpack_from('<IIII', data, o+8)
        secs.append(dict(name=name, va=base+va, vsize=vsize, rptr=rptr, rsize=rsize))
    return data, base, secs

def va_to_off(secs, va):
    for s in secs:
        if s['va'] <= va < s['va'] + max(s['vsize'], s['rsize']):
            return s['rptr'] + (va - s['va'])
    return None

def main():
    exe, cpp, out = sys.argv[1], sys.argv[2], sys.argv[3]
    anchors = parse_anchors(cpp)
    data, base, secs = load_pe(exe)
    text = [s for s in secs if s['name']=='.text'][0]
    pdata = [s for s in secs if s['name']=='.pdata'][0]
    # .pdata RUNTIME_FUNCTION
    rf = []
    raw = data[pdata['rptr']:pdata['rptr']+pdata['rsize']]
    for i in range(0, len(raw)-11, 12):
        b, e, u = struct.unpack_from('<III', raw, i)
        if b: rf.append((b, e))
    rf.sort()
    starts = [b for b,_ in rf]
    def func_of(rva):
        k = bisect.bisect_right(starts, rva) - 1
        if k >= 0 and rf[k][0] <= rva < rf[k][1]: return rf[k][0]
        return 0
    # string VAs: search in raw data for each anchor
    anchor_vas = {}
    for a in anchors:
        b = a.encode('utf-8')
        if not b: continue
        idx = 0
        found = []
        while True:
            idx = data.find(b, idx)
            if idx < 0: break
            # map file offset -> rva via section raw
            for s in secs:
                if s['rptr'] <= idx < s['rptr']+s['rsize']:
                    found.append(s['va'] + (idx - s['rptr']))
                    break
            idx += 1
        anchor_vas[a] = found
    # scan .text for lea reg,[rip+disp32] : (REX.W or 4C) 8D modrm(mod=00,rm=101)
    tb = data[text['rptr']:text['rptr']+text['rsize']]
    tva = text['va']
    refs = {}
    for m in re.finditer(rb'[\x48\x4c][\x8d]', tb):
        i = m.start()
        modrm = tb[i+2]
        if (modrm & 0xC7) != 0x05: continue
        if i+7 > len(tb): continue
        disp = struct.unpack_from('<i', tb, i+3)[0]
        tgt = tva + i + 7 + disp
        refs.setdefault(tgt, []).append(tva + i)
    lines = []
    hit = 0
    for a in anchors:
        vas = anchor_vas.get(a) or []
        for va in vas:
            for r in refs.get(va, []):
                fn = func_of(r - base)
                lines.append(f"{a}\twin_va=0x{va:x}\twin_ref=0x{r:x}\twin_func_rva=0x{fn:x}")
                hit += 1
                break
            break
    with open(out,'w') as f:
        f.write(f"# windows exe={exe}\n# anchors={len(anchors)} hit={hit}\n")
        f.write('\n'.join(lines))
    print(f"anchors={len(anchors)} hit={hit} out={out}")

if __name__ == '__main__':
    main()

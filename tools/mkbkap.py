#!/usr/bin/env python3
"""mkbkap.py app.elf app.c out.bkap  — упаковщик приложений Biko OS (.bkap v1)
Метаданные берутся из первой строки исходника:  // BKAP: name=Snake color=0x2E9F6B glyph=S"""
import sys, re, struct, subprocess, tempfile, os
elf, src, out = sys.argv[1:4]
meta = dict(re.findall(r'(\w+)=(\S+)', open(src).readline()))
name = meta.get('name', os.path.basename(src)[:-2].capitalize()).replace('_', ' '); color = int(meta.get('color', '0x4B8BD9'), 0); glyph = meta.get('glyph', name[0])
syms = {}
for l in subprocess.check_output(['nm', elf]).decode().splitlines():
    p = l.split()
    if len(p) == 3: syms[p[2]] = int(p[0], 16)
tmp = tempfile.mktemp(); subprocess.check_call(['objcopy', '-O', 'binary', elf, tmp]); img = open(tmp, 'rb').read(); os.unlink(tmp)
img += b'\0' * (-len(img) % 4)
bss = syms['__bss_end'] - syms['__bss_start']
relocs = []
for l in subprocess.check_output(['readelf', '-rW', elf]).decode().splitlines():
    m = re.match(r'\s*([0-9a-f]+)\s+[0-9a-f]+\s+(R_386_\w+)', l)
    if not m: continue
    off, typ = int(m.group(1), 16), m.group(2)
    if typ == 'R_386_32': relocs.append(off)
    elif typ in ('R_386_PC32', 'R_386_NONE', 'R_386_PLT32'): pass
    else: sys.exit('unsupported relocation ' + typ)
relocs = sorted(set(relocs))
hdr = struct.pack('<4sIIIIIIc3x32s', b'BKAP', 2, syms['bkap_main'], len(img), bss, len(relocs), color, glyph.encode()[:1], name.encode()[:31])
assert len(hdr) == 64
open(out, 'wb').write(hdr + img + b''.join(struct.pack('<I', r) for r in relocs))
print('bkap: %s -> %s  image=%d B bss=%d B relocs=%d' % (name, out, len(img), bss, len(relocs)))

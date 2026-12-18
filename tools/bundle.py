#!/usr/bin/env python3
"""bundle.py out.c a.bkap b.bkap ... — встраивает приложения в образ ядра (устанавливаются в BKFS при старте)"""
import sys, os
out = sys.argv[1]; files = sys.argv[2:]
with open(out, 'w') as o:
    o.write('#include "pk.h"\n#include "bundle.h"\n')
    for i, f in enumerate(files):
        d = open(f, 'rb').read(); o.write('static const unsigned char b%d[] = {%s};\n' % (i, ','.join(str(x) for x in d)))
    o.write('const struct bundled bundled_apps[] = {\n')
    for i, f in enumerate(files): o.write('  {"%s", b%d, %d},\n' % (os.path.basename(f), i, os.path.getsize(f)))
    o.write('  {0,0,0}};\nconst int bundled_count = %d;\n' % len(files))

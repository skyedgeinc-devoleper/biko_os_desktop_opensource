#!/usr/bin/env python3
"""mkassets.py bootanimation.zip wallpaper.png out.c
Конвертирует Android bootanimation.zip и обои в компактный C-массив для ядра PK:
 - логотип: bbox всех кадров, 4-bit (sqrt-гамма), дельта по времени, raw deflate;
 - part1 (цикл): эталонный кадр + таблица яркости (пульсация);
 - обои: уменьшены, 'sub'-фильтр по строкам, raw deflate."""
import sys, zipfile, io, zlib, re
import numpy as np
from PIL import Image
zp, wp, out = sys.argv[1:4]
z = zipfile.ZipFile(zp)
desc = z.read('desc.txt').decode().split('\n'); fps = int(desc[0].split()[2])
parts = [l.split() for l in desc[1:] if l.strip().startswith('p')]
def frames(d): return [n for n in sorted(z.namelist()) if n.startswith(d + '/') and n.endswith('.png')]
def load(n): return np.asarray(Image.open(io.BytesIO(z.read(n))).convert('L'), dtype=np.float32)
f0 = frames(parts[0][3]); f1 = frames(parts[1][3]) if len(parts) > 1 else []
box = None
for n in f0[::6] + f1[::6]:
    ys, xs = np.where(load(n) > 2)
    if len(xs): b = (xs.min(), ys.min(), xs.max(), ys.max()); box = b if box is None else (min(box[0], b[0]), min(box[1], b[1]), max(box[2], b[2]), max(box[3], b[3]))
pad = 20; crop = (int(box[0]) - pad, int(box[1]) - pad, int(box[2]) + pad, int(box[3]) + pad)
S = 300.0 / (crop[2] - crop[0]); W = int((crop[2] - crop[0]) * S); H = int((crop[3] - crop[1]) * S); STEP = 2   # 30 fps -> 15 fps
def q(n):
    im = Image.fromarray(load(n).astype(np.uint8)).crop(crop).resize((W, H), Image.LANCZOS)
    return np.round(15 * np.sqrt(np.asarray(im, dtype=np.float32) / 255)).astype(np.uint8)
def deflate(b):
    c = zlib.compressobj(9, zlib.DEFLATED, -15); return c.compress(b) + c.flush()
a0 = [q(n) for n in f0[::STEP]]
delta = [a0[0]] + [(a0[i] - a0[i - 1]) % 16 for i in range(1, len(a0))]
z0 = deflate(b''.join(d.astype(np.uint8).tobytes() for d in delta))
ref = q(f1[0]) if f1 else a0[-1]
lut = lambda a: (a.astype(np.float32) ** 2) * 255 / 225
refv = lut(ref); scales = []
for n in f1[::STEP]:
    a = lut(q(n)); m = refv > 8; s = (a[m] * refv[m]).sum() / (refv[m] ** 2).sum(); scales.append(int(round(min(s, 1.0) * 255)))
zr = deflate(ref.astype(np.uint8).tobytes())
w = Image.open(wp).convert('RGB'); w = w.crop((0, 0, w.width - 30, w.height)).resize((252, 144), Image.LANCZOS)
wa = np.asarray(w, dtype=np.int16); sub = np.concatenate([wa[:, :1], (wa[:, 1:] - wa[:, :-1])], axis=1) & 255
zw = deflate(sub.astype(np.uint8).tobytes())
def arr(name, b): return 'const unsigned char %s[] = {%s};\nconst unsigned %s_len = %d;\n' % (name, ','.join(map(str, b)), name, len(b))
with open(out, 'w') as o:
    o.write('#include "assets.h"\n')
    o.write('const struct bootanim_info bootanim = {%d,%d,%d,%d,%d};\n' % (W, H, fps // STEP, len(a0), len(scales)))
    o.write(arr('anim0_z', z0) + arr('anim1_ref_z', zr) + arr('anim1_scale', bytes(scales)))
    o.write('const int wall_w = 252, wall_h = 144;\n' + arr('wall_z', zw))
print('logo %dx%d, part0 %d frames (%d B), pulse %d frames, ref %d B, wallpaper %d B' % (W, H, len(a0), len(z0), len(scales), len(zr), len(zw)))

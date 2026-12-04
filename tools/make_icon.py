#!/usr/bin/env python3
"""Station wheel icon: a 128x128 PNG of the logo (sips -z 128 128 assets/app-icon0.png) -> 128x128 RGBA (rows of
512 B, straight alpha) with rounded corners. Pure Python PNG reader (8-bit RGB / RGBA, non-interlaced).
  make_icon.py <in-128.png> <out.rgba>   then vendor/vipatch/mk_icon_h.py <out.rgba> vendor/vipatch/ri_icon.h"""
import sys, struct, zlib, math
d = open(sys.argv[1], 'rb').read(); p = 8; idat = b''
while p < len(d):
    n, t = struct.unpack('>I4s', d[p:p + 8]); body = d[p + 8:p + 8 + n]; p += 12 + n
    if t == b'IHDR': w, h, depth, ctype, _, _, il = struct.unpack('>IIBBBBB', body)
    elif t == b'IDAT': idat += body
assert (w, h, depth, il) == (128, 128, 8, 0) and ctype in (2, 6), 'need a 128x128 8-bit RGB/RGBA PNG'
bpp = 3 if ctype == 2 else 4; raw = zlib.decompress(idat); stride = w * bpp; rows = []; prev = bytearray(stride); o = 0
for y in range(h):
    f = raw[o]; line = bytearray(raw[o + 1:o + 1 + stride]); o += 1 + stride
    for i in range(stride):
        a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
        if f == 1: line[i] = (line[i] + a) & 255
        elif f == 2: line[i] = (line[i] + b) & 255
        elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
        elif f == 4:
            pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
            line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
    rows.append(line); prev = line
R = 22.0                                                    # corner radius (px)
def cover(x, y):                                            # rounded-square coverage, 4x4 samples
    n = 0
    for sy in range(4):
        for sx in range(4):
            px, py = x + (sx + .5) / 4, y + (sy + .5) / 4
            cx, cy = min(max(px, R), 128 - R), min(max(py, R), 128 - R)
            n += math.hypot(px - cx, py - cy) <= R
    return n / 16
out = bytearray()
for y in range(h):
    for x in range(w):
        px = rows[y][x * bpp:x * bpp + bpp]
        out += bytes(px[:3]) + bytes([round((px[3] if bpp == 4 else 255) * cover(x, y))])
open(sys.argv[2], 'wb').write(out); print(len(out), 'bytes')

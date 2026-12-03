#!/usr/bin/env python3
"""Draw the Custom station's wheel icon (YouTube Music style: red disc, white ring, white play triangle) as a
128x128 RGBA file (rows of 512 B, straight alpha) and a PPM preview. Pure Python, 4x4 supersampling."""
import sys, math
N, SS = 128, 4
RED, WHITE = (255, 0, 0), (255, 255, 255)
def inside_tri(x, y):
    # play triangle pointing right, centred slightly right of centre
    ax, ay, bx, by, cx, cy = -0.20, -0.25, -0.20, 0.25, 0.26, 0.0
    d = lambda px, py, qx, qy, rx, ry: (px - rx) * (qy - ry) - (qx - rx) * (py - ry)
    d1, d2, d3 = d(x, y, ax, ay, bx, by), d(x, y, bx, by, cx, cy), d(x, y, cx, cy, ax, ay)
    return not ((d1 < 0 or d2 < 0 or d3 < 0) and (d1 > 0 or d2 > 0 or d3 > 0))
def sample(x, y):
    r = math.hypot(x, y)
    if r > 1.0: return None
    if 0.52 <= r <= 0.60 or inside_tri(x, y): return WHITE
    return RED
out = bytearray()
for j in range(N):
    for i in range(N):
        acc = [0, 0, 0]; cov = 0
        for sj in range(SS):
            for si in range(SS):
                x = ((i + (si + 0.5) / SS) / N) * 2 - 1; y = ((j + (sj + 0.5) / SS) / N) * 2 - 1
                c = sample(x * 1.02, y * 1.02)
                if c: cov += 1; acc = [a + b for a, b in zip(acc, c)]
        a = cov / (SS * SS)
        col = [round(v / cov) if cov else 0 for v in acc]
        out += bytes(col + [round(a * 255)])
open(sys.argv[1], 'wb').write(out)
with open(sys.argv[2], 'wb') as f:   # preview on dark grey
    f.write(b'P6 128 128 255\n')
    for k in range(0, len(out), 4):
        a = out[k + 3] / 255
        f.write(bytes(round(out[k + c] * a + 40 * (1 - a)) for c in range(3)))

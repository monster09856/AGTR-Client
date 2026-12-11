#!/usr/bin/env python3
"""AGTR efekt sprite'larini sifirdan uretir (tamamen AGTR'ye ait cizimler).
Cikti: gamedir/sprites/agtr/*.spr  (GoldSrc SPR v2, additive)"""
import math, random, struct, sys, os
from PIL import Image

OUT = sys.argv[1] if len(sys.argv) > 1 else 'gamedir/sprites/agtr'
PREVIEW = sys.argv[2] if len(sys.argv) > 2 else None

def fire_palette():
    # siyah -> koyu kirmizi -> AGTR turuncu -> sari -> beyaz (additive: siyah = gorunmez)
    stops = [(0, (0, 0, 0)), (60, (90, 12, 0)), (130, (230, 90, 0)), (190, (255, 150, 20)), (235, (255, 225, 120)), (255, (255, 255, 235))]
    pal = []
    for i in range(256):
        for k in range(len(stops) - 1):
            a, ca = stops[k]; b, cb = stops[k + 1]
            if a <= i <= b:
                t = (i - a) / max(1, b - a)
                pal.append(tuple(int(ca[j] + (cb[j] - ca[j]) * t) for j in range(3)))
                break
    return pal

def write_spr(path, frames, w, h, pal, fmt=1):
    data = bytearray()
    data += struct.pack('<4siiifiiifi', b'IDSP', 2, 2, fmt, math.hypot(w, h) / 2, w, h, len(frames), 0.0, 0)
    data += struct.pack('<h', 256)
    for c in pal: data += bytes(c)
    for fr in frames:
        data += struct.pack('<iiiii', 0, -w // 2, h // 2, w, h)
        data += bytes(fr)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'wb').write(data)

def muzzle(seed, w=64, h=64, rays=6, glow=1.0):
    rnd = random.Random(seed)
    cx, cy = (w - 1) / 2, (h - 1) / 2
    offs = [rnd.uniform(0, math.tau) for _ in range(rays)]
    lens = [rnd.uniform(0.55, 1.0) for _ in range(rays)]
    rot = rnd.uniform(0, math.tau)
    px = []
    for y in range(h):
        for x in range(w):
            dx, dy = (x - cx) / cx, (y - cy) / cy
            r = math.hypot(dx, dy); a = math.atan2(dy, dx)
            core = max(0, 1 - r / 0.35) ** 1.5
            # yildiz (AGTR'nin 6 kollu yildiz isini)
            star = 0
            for i in range(rays):
                ang = rot + i * math.tau / rays + offs[i] * 0.08
                d = abs(math.atan2(math.sin(a - ang), math.cos(a - ang)))
                width = 0.20 * (1 - r)
                if d < width and r < lens[i]:
                    star = max(star, (1 - d / width) * (1 - r / lens[i]))
            halo = max(0, 1 - r / 0.75) ** 3 * 0.5
            v = min(1, (core * 1.2 + star * 0.9 + halo) * glow)
            px.append(int(v * 255))
    return px

def explosion(nframes=15, w=64, h=64, seed=7):
    rnd = random.Random(seed)
    blobs = [(rnd.uniform(-0.22, 0.22), rnd.uniform(-0.22, 0.22), rnd.uniform(0.45, 0.75)) for _ in range(7)]
    noise = [[rnd.random() for _ in range(9)] for _ in range(9)]
    sparks = [(rnd.uniform(0, math.tau), rnd.uniform(0.6, 1.0)) for _ in range(14)]
    frames = []
    cx, cy = (w - 1) / 2, (h - 1) / 2
    for f in range(nframes):
        t = f / (nframes - 1)
        grow = 0.35 + 0.65 * math.sqrt(t)
        heat = (1 - t) ** 1.2
        px = []
        for y in range(h):
            for x in range(w):
                dx, dy = (x - cx) / cx, (y - cy) / cy
                v = 0
                for bx, by, br in blobs:
                    rr = math.hypot(dx - bx * grow, dy - by * grow) / (br * grow)
                    if rr < 1: v += (1 - rr) ** 2 * 0.55
                # yumusak turbulans (deger gurultusu)
                gx = (dx + 1) * 4; gy = (dy + 1) * 4
                ix, iy = min(7, int(gx)), min(7, int(gy)); fx, fy = gx - ix, gy - iy
                n = (noise[iy][ix] * (1 - fx) + noise[iy][ix + 1] * fx) * (1 - fy) + (noise[iy + 1][ix] * (1 - fx) + noise[iy + 1][ix + 1] * fx) * fy
                v = min(1.0, v) * (0.7 + 0.5 * n)
                # sok dalgasi halkasi (turuncu)
                r = math.hypot(dx, dy)
                ring = max(0, 1 - abs(r - grow * 0.95) / 0.08) * (1 - t) * 0.8
                # kivilcim cizgileri
                a = math.atan2(dy, dx); sp = 0
                for ang, ln in sparks:
                    d = abs(math.atan2(math.sin(a - ang), math.cos(a - ang)))
                    pos = grow * ln
                    if d < 0.05 and abs(r - pos) < 0.12: sp = max(sp, (1 - d / 0.05) * (1 - t))
                val = v * (0.35 + 0.65 * heat) + ring + sp * 0.9
                val *= 1.0 if t < 0.8 else (1 - (t - 0.8) / 0.2) * 0.8 + 0.2
                px.append(int(max(0, min(1, val)) * 255))
        frames.append(px)
    return frames

pal = fire_palette()
sets = {
    'muzzleflash1': [muzzle(1, rays=6), muzzle(2, rays=6)],
    'muzzleflash2': [muzzle(3, rays=5, glow=0.9), muzzle(4, rays=5, glow=0.9)],
    'muzzleflash3': [muzzle(5, rays=8, glow=1.1)],
    'zerogxplode': explosion(15),
}
for name, frames in sets.items():
    write_spr(os.path.join(OUT, name + '.spr'), frames, 64, 64, pal)

if PREVIEW:
    tiles = [f for k in ('muzzleflash1', 'muzzleflash2', 'muzzleflash3') for f in sets[k]] + sets['zerogxplode'][::2]
    sheet = Image.new('RGB', (len(tiles) * 66, 66), (20, 20, 24))
    for i, f in enumerate(tiles):
        im = Image.new('RGB', (64, 64)); im.putdata([pal[p] for p in f]); sheet.paste(im, (i * 66 + 1, 1))
    sheet = sheet.resize((sheet.width * 2, sheet.height * 2), Image.NEAREST)
    sheet.save(PREVIEW)
print('ok')

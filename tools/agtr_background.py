#!/usr/bin/env python3
"""AGTR ana menu arka plani uretir.

HL menusu resource/BackgroundLayout.txt'e gore 256x256'lik 12 TGA parcasini
800x600 sanal ekrana dizer (gorunen alan sol ustteki 800x600). Bu betik
kendi cizimimizi uretir ve gamedir/resource/background/800_*_loading.tga
olarak yazar.

Kullanim: python3 tools/agtr_background.py [cikti_klasoru] [--preview out.png]
"""
import math
import os
import random
import struct
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

W, H = 1024, 768  # 4x3 parca
VW, VH = 800, 600  # gorunen alan

ORANGE = (255, 120, 0)
ORANGE_HI = (255, 170, 60)

FONT_DIRS = ["/usr/share/fonts/truetype/liberation", "/usr/share/fonts/truetype/dejavu"]


def font(name, size):
    for d in FONT_DIRS:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def make():
    rnd = random.Random(1907)
    img = Image.new("RGB", (W, H), (12, 12, 15))
    px = img.load()

    # Koyu dikey gecis + sagda turuncu sicak isik
    glow_c = (620, 250)
    for y in range(H):
        base = lerp((22, 22, 27), (8, 8, 10), min(1.0, y / VH))
        for x in range(W):
            dx, dy = (x - glow_c[0]) / 380.0, (y - glow_c[1]) / 300.0
            g = max(0.0, 1.0 - math.sqrt(dx * dx + dy * dy))
            g = g * g * 0.55
            px[x, y] = (
                min(255, int(base[0] + 120 * g)),
                min(255, int(base[1] + 48 * g)),
                min(255, int(base[2] + 6 * g)),
            )

    # Altigen izgara (ince, soluk)
    grid = Image.new("L", (W, H), 0)
    gd = ImageDraw.Draw(grid)
    r = 26
    hx = r * math.sqrt(3)
    row = 0
    y = -r
    while y < H + r:
        off = (hx / 2) if row % 2 else 0
        x = -hx + off
        while x < W + hx:
            pts = [(x + r * math.cos(math.radians(60 * k + 30)), y + r * math.sin(math.radians(60 * k + 30))) for k in range(6)]
            gd.polygon(pts, outline=38)
            x += hx
        y += r * 1.5
        row += 1
    # izgara sagda daha belirgin, solda (menu yazilari) neredeyse yok
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    for x in range(W):
        t = max(0.0, min(1.0, (x - 260) / 420.0))
        md.line([(x, 0), (x, H)], fill=int(255 * t))
    grid = ImageChops.multiply(grid, mask)
    orange_layer = Image.new("RGB", (W, H), ORANGE)
    img = Image.composite(orange_layer, img, grid.point(lambda v: min(255, v * 2)))

    # Sag tarafta buyuk nisangah amblemi
    emb = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ed = ImageDraw.Draw(emb)
    cx, cy = 600, 300
    for rad, wdt, a in ((190, 3, 90), (150, 2, 70), (110, 6, 150)):
        ed.ellipse([cx - rad, cy - rad, cx + rad, cy + rad], outline=ORANGE + (a,), width=wdt)
    # kesik halka parcalari
    for k in range(4):
        st = 45 + k * 90 - 22
        ed.arc([cx - 230, cy - 230, cx + 230, cy + 230], st, st + 44, fill=ORANGE_HI + (170,), width=5)
    for ang in (0, 90, 180, 270):
        a = math.radians(ang)
        x1, y1 = cx + math.cos(a) * 60, cy + math.sin(a) * 60
        x2, y2 = cx + math.cos(a) * 250, cy + math.sin(a) * 250
        ed.line([(x1, y1), (x2, y2)], fill=ORANGE + (120,), width=3)
    ed.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=ORANGE_HI + (230,))
    # olcek cizgileri
    for k in range(72):
        a = math.radians(k * 5)
        l = 16 if k % 6 == 0 else 7
        ed.line([(cx + math.cos(a) * 190, cy + math.sin(a) * 190), (cx + math.cos(a) * (190 + l), cy + math.sin(a) * (190 + l))],
                fill=ORANGE + (110,), width=2)
    blur = emb.filter(ImageFilter.GaussianBlur(9))
    img = Image.alpha_composite(img.convert("RGBA"), blur)
    img = Image.alpha_composite(img, emb)

    # Kivilcimlar
    sp = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sp)
    for _ in range(140):
        x = rnd.uniform(330, VW)
        y = rnd.uniform(0, VH)
        s = rnd.choice((1, 1, 1, 2, 2, 3))
        a = rnd.randint(60, 220)
        sd.ellipse([x - s, y - s, x + s, y + s], fill=(255, rnd.randint(130, 210), 40, a))
    img = Image.alpha_composite(img, sp.filter(ImageFilter.GaussianBlur(0.6)))

    # LOGO: "AGTR" sol ustte (HL logosunun yeri)
    logo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ld = ImageDraw.Draw(logo)
    f_big = font("LiberationSans-BoldItalic.ttf", 118)
    f_sub = font("LiberationSansNarrow-Bold.ttf", 30)
    f_small = font("LiberationSans-Bold.ttf", 16)
    lx, ly = 52, 46
    # golge
    ld.text((lx + 5, ly + 6), "AGTR", font=f_big, fill=(0, 0, 0, 200))
    # dikey gradyanli yazi
    txt_mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(txt_mask).text((lx, ly), "AGTR", font=f_big, fill=255)
    grad = Image.new("RGBA", (W, H))
    gpx = grad.load()
    bbox = txt_mask.getbbox()
    for yy in range(bbox[1], bbox[3] + 1):
        t = (yy - bbox[1]) / max(1, bbox[3] - bbox[1])
        c = lerp((255, 205, 110), (235, 90, 0), t)
        for xx in range(bbox[0], bbox[2] + 1):
            gpx[xx, yy] = c + (255,)
    logo = Image.alpha_composite(logo, Image.composite(grad, Image.new("RGBA", (W, H), (0, 0, 0, 0)), txt_mask))
    # yazinin etrafinda isilti
    glow = Image.new("RGBA", (W, H), ORANGE + (0,))
    glow.putalpha(txt_mask.filter(ImageFilter.GaussianBlur(14)).point(lambda v: int(v * 0.55)))
    img = Image.alpha_composite(img, glow)
    img = Image.alpha_composite(img, logo)

    d = ImageDraw.Draw(img)
    # alt cizgi ve alt baslik
    ux = lx + 4
    uy = bbox[3] + 14
    d.rectangle([ux, uy, ux + 300, uy + 4], fill=ORANGE)
    d.rectangle([ux + 306, uy, ux + 330, uy + 4], fill=ORANGE_HI)
    d.text((ux, uy + 12), "HALF-LIFE  CLIENT", font=f_sub, fill=(235, 235, 240))
    d.text((ux, uy + 50), "agtrmerkezi.com", font=f_small, fill=(255, 150, 50))

    # sol kenarda menu icin hafif karartma (okunurluk)
    dark = Image.new("L", (W, H), 0)
    dd = ImageDraw.Draw(dark)
    dpx = dark.load()
    for y in range(200, VH):
        ty = min(1.0, (y - 200) / 160.0)
        for x in range(0, 320):
            dpx[x, y] = int(110 * ty * (1 - x / 320))
    img = Image.composite(Image.new("RGBA", (W, H), (0, 0, 0, 255)), img, dark)

    # alt serit
    d = ImageDraw.Draw(img)
    d.rectangle([0, VH - 4, VW, VH], fill=ORANGE)

    return img.convert("RGB")


def write_tga(im, path):
    w, h = im.size
    hdr = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 24, 0)
    data = bytearray()
    raw = im.tobytes()
    for y in range(h - 1, -1, -1):  # alttan uste
        rowb = raw[y * w * 3:(y + 1) * w * 3]
        for x in range(w):
            r, g, b = rowb[x * 3:x * 3 + 3]
            data += bytes((b, g, r))
    with open(path, "wb") as f:
        f.write(hdr + data)


def main():
    out = "gamedir/resource/background"
    preview = None
    args = sys.argv[1:]
    if "--preview" in args:
        i = args.index("--preview")
        preview = args[i + 1]
        del args[i:i + 2]
    if args:
        out = args[0]
    os.makedirs(out, exist_ok=True)
    img = make()
    for r in range(3):
        for c in range(4):
            tile = img.crop((c * 256, r * 256, c * 256 + 256, r * 256 + 256))
            write_tga(tile, os.path.join(out, "800_%d_%s_loading.tga" % (r + 1, "abcd"[c])))
    if preview:
        img.crop((0, 0, VW, VH)).save(preview)
    print("ok", out)


if __name__ == "__main__":
    main()

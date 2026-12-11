#!/usr/bin/env python3
"""AGTR ana menu arka plani uretir (sade, profesyonel stil).

HL menusu resource/BackgroundLayout.txt'e gore 256x256'lik 12 TGA parcasini
800x600 sanal ekrana dizer (gorunen alan sol ustteki 800x600). Bu betik
kendi cizimimizi uretir ve gamedir/resource/background/800_*_loading.tga
olarak yazar. Tum sekiller 2x cozunurlukte cizilip kucultulur (keskin kenar).

Kullanim: python3 tools/agtr_background.py [cikti_klasoru] [--preview out.png]
"""
import math
import os
import random
import struct
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

S = 2  # supersampling
W, H = 1024, 768  # 4x3 parca
VW, VH = 800, 600  # gorunen alan

ORANGE = (255, 122, 16)
FONT_DIRS = ["/usr/share/fonts/truetype/liberation", "/usr/share/fonts/truetype/dejavu"]


def font(name, size):
    for d in FONT_DIRS:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def lerp(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(len(a)))


def vgrad(size, stops):
    """Dikey renk gecisi; stops = [(t, (r,g,b)), ...]"""
    w, h = size
    col = Image.new("RGB", (1, h))
    p = col.load()
    for y in range(h):
        t = y / max(1, h - 1)
        for i in range(len(stops) - 1):
            t0, c0 = stops[i]
            t1, c1 = stops[i + 1]
            if t0 <= t <= t1:
                p[0, y] = lerp(c0, c1, (t - t0) / max(1e-6, t1 - t0))
                break
    return col.resize((w, h))


def text_tracked(draw, xy, text, fnt, fill, tracking):
    x, y = xy
    for ch in text:
        draw.text((x, y), ch, font=fnt, fill=fill)
        x += draw.textlength(ch, font=fnt) + tracking
    return x


def tracked_width(draw, text, fnt, tracking):
    return sum(draw.textlength(c, font=fnt) for c in text) + tracking * (len(text) - 1)


def skew(img, k):
    """Yatay egim (italik); k>0 ust kisim saga kayar."""
    w, h = img.size
    return img.transform((w, h), Image.AFFINE, (1, k, -k * h, 0, 1, 0), resample=Image.BICUBIC)


def emblem_mask(size, cx, cy, r, stroke):
    """AGTR amblemi: keskin altigen kalkan + ici ok-A (chevron)."""
    m = Image.new("L", size, 0)
    d = ImageDraw.Draw(m)
    hexp = [(cx + r * math.cos(math.radians(60 * k - 90)), cy + r * math.sin(math.radians(60 * k - 90))) for k in range(6)]
    d.polygon(hexp, fill=255)
    ri = r - stroke
    hexi = [(cx + ri * math.cos(math.radians(60 * k - 90)), cy + ri * math.sin(math.radians(60 * k - 90))) for k in range(6)]
    d.polygon(hexi, fill=0)
    # ic chevron (A formu)
    a = r * 0.62
    t = stroke * 1.15
    outer = [(cx, cy - a), (cx + a * 0.80, cy + a * 0.70), (cx + a * 0.80 - t * 1.25, cy + a * 0.70), (cx, cy - a + t * 1.6),
             (cx - a * 0.80 + t * 1.25, cy + a * 0.70), (cx - a * 0.80, cy + a * 0.70)]
    d.polygon(outer, fill=255)
    # A'nin yatay cizgisi
    by = cy + a * 0.22
    d.polygon([(cx - a * 0.36, by), (cx + a * 0.36, by), (cx + a * 0.30, by + t * 0.8), (cx - a * 0.30, by + t * 0.8)], fill=255)
    return m


def make():
    w, h = W * S, H * S
    rnd = random.Random(1907)

    # --- Zemin: koyu antrasit, sag ustten yumusak sicak isik, vinyet
    base = vgrad((w, h), [(0, (20, 21, 26)), (0.55, (12, 13, 16)), (1, (7, 7, 9))]).convert("RGBA")
    light = Image.new("L", (w, h), 0)
    ImageDraw.Draw(light).ellipse([int(380 * S), int(-260 * S), int(1120 * S), int(520 * S)], fill=255)
    light = light.filter(ImageFilter.GaussianBlur(170 * S))
    warm = Image.new("RGBA", (w, h), (120, 54, 10, 0))
    warm.putalpha(light.point(lambda v: int(v * 0.42)))
    img = Image.alpha_composite(base, warm)

    # --- Buyuk capraz seritler (cok soluk), sag tarafta
    bands = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    bd = ImageDraw.Draw(bands)
    for x0, wd, col in ((470, 120, (255, 255, 255, 7)), (610, 46, (255, 122, 16, 16)), (680, 220, (255, 255, 255, 5))):
        x0 *= S
        wd *= S
        bd.polygon([(x0, 0), (x0 + wd, 0), (x0 + wd - 420 * S, VH * S), (x0 - 420 * S, VH * S)], fill=col)
    img = Image.alpha_composite(img, bands)

    # --- Dev amblem filigrani: sagda, kismen kadraj disinda
    em = emblem_mask((w, h), int(640 * S), int(330 * S), int(300 * S), int(30 * S))
    emc = Image.new("RGBA", (w, h), (255, 255, 255, 0))
    emc.putalpha(em.point(lambda v: int(v * 0.045)))
    edge = ImageChops.subtract(em, em.filter(ImageFilter.MinFilter(5)))
    emo = Image.new("RGBA", (w, h), ORANGE + (0,))
    emo.putalpha(edge.point(lambda v: int(v * 0.22)))
    img = Image.alpha_composite(img, emc)
    img = Image.alpha_composite(img, emo)

    # --- Ince teknik cizgiler (sag ust ve sag alt)
    ln = ImageDraw.Draw(img)
    c = (255, 255, 255, 40)
    ln.line([(560 * S, 44 * S), (770 * S, 44 * S)], fill=c, width=S)
    ln.line([(770 * S, 44 * S), (770 * S, 70 * S)], fill=c, width=S)
    ln.rectangle([(556 * S, 41 * S), (562 * S, 47 * S)], fill=ORANGE + (200,))

    # --- LOGO
    logo_layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    lx, ly = 64 * S, 70 * S

    # kucuk amblem
    er = 44 * S
    ecx, ecy = lx + er, ly + 52 * S
    em_small = emblem_mask((w, h), ecx, ecy, er, int(6.5 * S))
    org = vgrad((w, h), [(0, (255, 170, 70)), (0.12, (255, 128, 20)), (0.20, (220, 84, 0)), (1, (200, 70, 0))]).convert("RGBA")
    # vgrad tum yukseklik icin; amblem bolgesine gore yeniden hesapla
    org = Image.new("RGBA", (w, h))
    og = vgrad((w, 2 * er), [(0, (255, 178, 80)), (0.5, (255, 122, 16)), (1, (205, 72, 0))]).convert("RGBA")
    org.paste(og, (0, ecy - er))
    logo_layer = Image.alpha_composite(logo_layer, Image.composite(org, Image.new("RGBA", (w, h), (0, 0, 0, 0)), em_small))

    # kelime: "AG" krom beyaz + "TR" turuncu, egik, ortadan ince kesik
    f = font("LiberationSans-Bold.ttf", 112 * S)
    tx = ecx + er - 78 * S
    ty = ly - 8 * S
    tm_ag = Image.new("L", (w, h), 0)
    tm_tr = Image.new("L", (w, h), 0)
    dag = ImageDraw.Draw(tm_ag)
    dtr = ImageDraw.Draw(tm_tr)
    trk = -4 * S
    x = text_tracked(dag, (tx, ty), "AG", f, 255, trk)
    text_tracked(dtr, (x + trk + 2 * S, ty), "TR", f, 255, trk)
    k = 0.16
    tm_ag = skew(tm_ag, k)
    tm_tr = skew(tm_tr, k)
    # yatay kesik cizgi (esports tarzi)
    bb = ImageChops.lighter(tm_ag, tm_tr).getbbox()
    cut = Image.new("L", (w, h), 255)
    cy0 = bb[1] + int((bb[3] - bb[1]) * 0.60)
    ImageDraw.Draw(cut).polygon([(0, cy0), (w, cy0 - int(w * 0.035)), (w, cy0 - int(w * 0.035) + 4 * S), (0, cy0 + 4 * S)], fill=0)
    tm_ag = ImageChops.multiply(tm_ag, cut)
    tm_tr = ImageChops.multiply(tm_tr, cut)

    th = bb[3] - bb[1]
    chrome = Image.new("RGBA", (w, h))
    chrome.paste(vgrad((w, th), [(0, (255, 255, 255)), (0.48, (214, 217, 224)), (0.50, (150, 154, 164)), (1, (236, 238, 242))]).convert("RGBA"), (0, bb[1]))
    orng = Image.new("RGBA", (w, h))
    orng.paste(vgrad((w, th), [(0, (255, 190, 100)), (0.48, (255, 132, 24)), (0.50, (214, 82, 0)), (1, (255, 128, 20))]).convert("RGBA"), (0, bb[1]))

    both = ImageChops.lighter(tm_ag, tm_tr)
    # golge
    sh = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    sh.putalpha(both.filter(ImageFilter.GaussianBlur(10 * S)).point(lambda v: int(v * 0.85)))
    sh = ImageChops.offset(sh, 0, 6 * S)
    img = Image.alpha_composite(img, sh)
    img = Image.alpha_composite(img, logo_layer)
    empty = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    img = Image.alpha_composite(img, Image.composite(chrome, empty, tm_ag))
    img = Image.alpha_composite(img, Image.composite(orng, empty, tm_tr))

    # alt bilgi satiri
    d = ImageDraw.Draw(img)
    sub_y = bb[3] + 20 * S
    d.rectangle([(lx, sub_y), (lx + 40 * S, sub_y + 3 * S)], fill=ORANGE + (255,))
    fs = font("LiberationSans-Bold.ttf", 14 * S)
    text_tracked(d, (lx + 54 * S, sub_y - 8 * S), "HALF-LIFE · COMPETITIVE CLIENT", fs, (225, 227, 232, 255), 4 * S)

    # sag alt kose: site
    fw = font("LiberationSans-Bold.ttf", 12 * S)
    site = "AGTRMERKEZI.COM"
    sw = tracked_width(d, site, fw, 5 * S)
    text_tracked(d, (VW * S - 36 * S - sw, VH * S - 46 * S), site, fw, (255, 255, 255, 110), 5 * S)
    d.rectangle([(VW * S - 36 * S - sw, VH * S - 26 * S), (VW * S - 36 * S - sw + 24 * S, VH * S - 24 * S)], fill=ORANGE + (220,))

    # --- vinyet + film grenli doku
    vig = Image.new("L", (w, h), 0)
    ImageDraw.Draw(vig).ellipse([int(-160 * S), int(-160 * S), int((VW + 160) * S), int((VH + 160) * S)], fill=255)
    vig = vig.filter(ImageFilter.GaussianBlur(120 * S))
    black = Image.new("RGBA", (w, h), (0, 0, 0, 255))
    img = Image.composite(img, black, vig.point(lambda v: int(90 + v * 165 / 255)))

    img = img.resize((W, H), Image.LANCZOS).convert("RGB")

    noise = Image.effect_noise((W, H), 9).convert("RGB")
    img = Image.blend(img, ImageChops.add(img, noise, scale=1.0, offset=-128), 0.5)
    return img


def write_tga(im, path):
    w, h = im.size
    hdr = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 24, 0)
    raw = im.transpose(Image.FLIP_TOP_BOTTOM).tobytes("raw", "BGR")  # alttan uste, BGR
    with open(path, "wb") as f:
        f.write(hdr + raw)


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

import os, math, random, hashlib
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT_PNG = os.path.join(ROOT, "res", "atlas.png")
OUT_H = os.path.join(ROOT, "build", "assets_gen.h")

def hx(s, a=255):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16), a)

def shade(c, f):
    return (max(0, min(255, int(c[0] * f))), max(0, min(255, int(c[1] * f))), max(0, min(255, int(c[2] * f))), c[3] if len(c) > 3 else 255)

def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3)) + (255,)

def lift(c, d):
    return (max(0, min(255, c[0] + d)), max(0, min(255, c[1] + d)), max(0, min(255, c[2] + d)), 255)

OUTLINE = hx("1b1424")
CLEAR = (0, 0, 0, 0)
WHITE = (255, 255, 255, 255)
SKIN = hx("f2c6a0"); SKIN_D = hx("d69a78")

def rng_for(key):
    return random.Random(int(hashlib.md5(key.encode()).hexdigest()[:8], 16))

sprites = []
groups = {}
defines = []
extra_h = []

def add(name, img, px=None, py=None):
    if px == "bc": px, py = img.width // 2, img.height - 1
    if px is None: px = img.width // 2
    if py is None: py = img.height // 2
    sprites.append((name, img, px, py))
    return len(sprites) - 1

def group(name, imgs, px=None, py=None):
    base = len(sprites)
    for i, im in enumerate(imgs):
        add(f"{name}_{i}", im, px, py)
    groups[name] = (base, len(imgs))
    return base

def new(w, h, col=CLEAR):
    return Image.new("RGBA", (w, h), col)

def outline(im, col=OUTLINE, diag=False):
    w, h = im.size
    src = im.load()
    out = new(w + 2, h + 2)
    out.paste(im, (1, 1))
    o = out.load()
    for y in range(h + 2):
        for x in range(w + 2):
            if o[x, y][3] > 0: continue
            nb = [(1, 0), (-1, 0), (0, 1), (0, -1)]
            if diag: nb += [(1, 1), (-1, -1), (1, -1), (-1, 1)]
            for dx, dy in nb:
                sx, sy = x + dx - 1, y + dy - 1
                if 0 <= sx < w and 0 <= sy < h and src[sx, sy][3] > 0:
                    o[x, y] = col; break
    return out

def ascii_img(rows, pal):
    h = len(rows); w = max(len(r) for r in rows)
    im = new(w, h); p = im.load()
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch in pal and pal[ch] is not None:
                p[x, y] = pal[ch]
    return im

def flip(im):
    return im.transpose(Image.FLIP_LEFT_RIGHT)

def noise_fill(im, base, key, lo=0.10, hi=0.17, amt=6, box=None):
    r = rng_for(key); p = im.load()
    x0, y0, x1, y1 = box or (0, 0, im.width, im.height)
    for y in range(y0, y1):
        for x in range(x0, x1):
            n = r.random()
            p[x, y] = lift(base, -amt) if n < lo else lift(base, amt) if n < hi else base

def rect(im, x0, y0, x1, y1, c):
    ImageDraw.Draw(im).rectangle([x0, y0, x1, y1], fill=c)

def frame(im, x0, y0, x1, y1, c):
    ImageDraw.Draw(im).rectangle([x0, y0, x1, y1], outline=c)

def ell(im, x0, y0, x1, y1, c, out=None):
    ImageDraw.Draw(im).ellipse([x0, y0, x1, y1], fill=c, outline=out)

def line(im, pts, c, w=1):
    ImageDraw.Draw(im).line(pts, fill=c, width=w)

def poly(im, pts, c, out=None):
    ImageDraw.Draw(im).polygon(pts, fill=c, outline=out)

def paste(dst, src, x, y):
    dst.paste(src, (x, y), src)

def tinted(im, f):
    out = im.copy(); p = out.load()
    for y in range(out.height):
        for x in range(out.width):
            if p[x, y][3]: p[x, y] = shade(p[x, y], f)
    return out

def recolor(im, m):
    out = im.copy(); p = out.load()
    for y in range(out.height):
        for x in range(out.width):
            c = p[x, y]
            if c in m: p[x, y] = m[c]
    return out

FONT35 = {
    "A": "010101111101101", "B": "110101110101110", "C": "011100100100011", "D": "110101101101110", "E": "111100110100111",
    "F": "111100110100100", "G": "011100101101011", "H": "101101111101101", "I": "111010010010111", "J": "001001001101010",
    "K": "101101110101101", "L": "100100100100111", "M": "101111111101101", "N": "110101101101101", "O": "010101101101010",
    "P": "110101110100100", "Q": "010101101110011", "R": "110101110101101", "S": "011100010001110", "T": "111010010010010",
    "U": "101101101101111", "V": "101101101101010", "W": "101101111111101", "X": "101101010101101", "Y": "101101010010010",
    "Z": "111001010100111", " ": "000000000000000", "&": "010101010101011", ".": "000000000000010", "'": "010010000000000",
    "0": "111101101101111", "1": "010110010010111", "2": "110001010100111", "3": "110001010001110", "4": "101101111001001",
    "5": "111100110001110", "6": "011100110101010", "7": "111001010010010", "8": "010101010101010", "9": "010101011001110",
    "$": "011110010011110", "-": "000000111000000", "!": "010010010000010",
}

def text35(im, s, x, y, c, sc=1):
    p = im.load()
    for ch in s:
        g = FONT35.get(ch, FONT35[" "])
        for i, b in enumerate(g):
            if b == "1":
                for dy in range(sc):
                    for dx in range(sc):
                        xx, yy = x + (i % 3) * sc + dx, y + (i // 3) * sc + dy
                        if 0 <= xx < im.width and 0 <= yy < im.height: p[xx, yy] = c
        x += 4 * sc
    return x

def text35_w(s, sc=1):
    return len(s) * 4 * sc - sc

def sheet(names, path, scale=4, cols=12, bg=(60, 110, 60, 255)):
    ims = []
    for n in names:
        if n in groups:
            b, c = groups[n]
            ims += [sprites[b + i][1] for i in range(c)]
        else:
            ims += [s[1] for s in sprites if s[0] == n]
    if not ims: return
    cw = max(i.width for i in ims) + 2; ch = max(i.height for i in ims) + 2
    rows = (len(ims) + cols - 1) // cols
    out = new(cw * min(cols, len(ims)), ch * rows, bg)
    for k, im in enumerate(ims):
        paste(out, im, (k % cols) * cw + 1, (k // cols) * ch + 1)
    out.resize((out.width * scale, out.height * scale), Image.NEAREST).save(path)

def finish():
    order = sorted(range(len(sprites)), key=lambda i: (-sprites[i][1].height, -sprites[i][1].width))
    AW = 1024
    x = y = 0; rowh = 0
    rects = [None] * len(sprites)
    for i in order:
        im = sprites[i][1]
        w, h = im.width + 2, im.height + 2
        if x + w > AW:
            x = 0; y += rowh; rowh = 0
        rects[i] = (x + 1, y + 1, im.width, im.height)
        x += w; rowh = max(rowh, h)
    AH = 1
    while AH < y + rowh: AH *= 2
    atlas = new(AW, AH)
    for i, (nm, im, px, py) in enumerate(sprites):
        atlas.paste(im, (rects[i][0], rects[i][1]))
    os.makedirs(os.path.dirname(OUT_PNG), exist_ok=True)
    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    atlas.save(OUT_PNG)
    with open(OUT_H, "w") as f:
        f.write("// generated by tools/gen_assets.py\n#pragma once\n")
        f.write(f"#define ATLAS_W {AW}\n#define ATLAS_H {AH}\n#define SPR_COUNT {len(sprites)}\n")
        f.write("typedef struct { short x, y, w, h, px, py; } SprRect;\n")
        f.write("static const SprRect SPR[SPR_COUNT] = {\n")
        for i, (nm, im, px, py) in enumerate(sprites):
            r = rects[i]
            f.write(f"  {{{r[0]},{r[1]},{r[2]},{r[3]},{px},{py}}},\n")
        f.write("};\n")
        for k, (base, n) in groups.items():
            f.write(f"#define SP_{k} {base}\n#define SP_{k}_N {n}\n")
        for d in defines: f.write(d + "\n")
        for d in extra_h: f.write(d + "\n")
    print(f"atlas {AW}x{AH}, {len(sprites)} sprites, used rows {y + rowh}")
    return atlas

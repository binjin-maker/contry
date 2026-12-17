from art import *

TERR = ["sand", "dune", "hard", "salt", "rock", "scrub", "dirt", "road", "water"]
PALG = dict(sand="d9b47a", dune="ecd09a", hard="cba27a", salt="ebe6d8", rock="bd6b48", scrub="c2b06a", dirt="c39a68", road="ad8457", water="3f95b5",
            grass="8fa257", pine="7d6e4a", cave="4a4450", gravel="9c978e",
            snow="e6ecf2", deep="f2f6fa", ice="a6d2e6", packed="c6cad2", granite="9896a0")
# 1.13: the North's grass and pine woods, and the floor of the caves under the mountains
TERR2 = ["grass", "pine", "cave", "gravel", "snow", "deep", "ice", "packed", "granite"]   # 1.14.5: the motor roads; 1.16.0: Overland's snow, drifts, ice and packed-snow roads

def ground_tile(key, var):
    r = rng_for(f"g{key}{var}")
    base = hx(PALG[key])
    im = new(16, 16); p = im.load()
    noise_fill(im, base, f"gn{key}{var}", 0.10, 0.18, 5 if key != "salt" else 3)
    def px(x, y, c):
        if 0 <= x < 16 and 0 <= y < 16: p[x, y] = c
    if key == "sand":
        for _ in range(r.randint(0, 2)):
            x, y = r.randint(1, 13), r.randint(1, 13)
            px(x, y, lift(base, -22)); px(x + 1, y, lift(base, 14))
        if var in (3, 6):
            x, y, n = r.randint(1, 8), r.randint(2, 13), r.randint(3, 6)
            for k in range(n): px(x + k, y, lift(base, -11))
            for k in range(n - 1): px(x + k + 1, y - 1, lift(base, 9))
    elif key == "dune":
        for y0 in (3, 11):
            off = r.randint(0, 5)
            for x in range(16):
                if (x + off) % 9 < 6:
                    yy = y0 + (1 if (x + off) % 9 in (0, 5) else 0)
                    px(x, yy, lift(base, 13)); px(x, yy + 1, lift(base, -12))
    elif key == "hard":
        for _ in range(2 if var % 3 else 1):
            x, y = r.randint(0, 15), r.randint(0, 15)
            dx, dy = r.choice([(1, 0), (0, 1), (1, 1), (1, -1)])
            for k in range(r.randint(5, 11)):
                px(x, y, lift(base, -30))
                if r.random() < 0.5: px(x, y + 1 if dx else y, lift(base, 10))
                x += dx if r.random() < 0.8 else 0; y += dy if r.random() < 0.8 else r.choice([-1, 0, 1])
    elif key == "salt":
        crack = lift(base, -24)
        if var % 2 == 0:
            x = r.randint(3, 12)
            for y in range(16):
                px(x, y, crack); x += r.choice([-1, 0, 0, 1])
        if var % 3 == 0:
            y = r.randint(3, 12)
            for x in range(16):
                px(x, y, crack); y += r.choice([-1, 0, 0, 1])
    elif key == "rock":
        for _ in range(3):
            x, y, n = r.randint(0, 11), r.randint(1, 14), r.randint(3, 7)
            c = lift(base, r.choice([-16, -12, 12]))
            for k in range(n): px(x + k, y, c)
        if var in (2, 5):
            x, y = r.randint(3, 12), r.randint(2, 6)
            for k in range(r.randint(4, 8)):
                px(x, y, lift(base, -34)); x += r.choice([-1, 0, 1]); y += 1
    elif key == "scrub":
        g1, g2 = hx("8f9048"), hx("a8a455")
        for _ in range(r.randint(2, 4)):
            x, y = r.randint(1, 13), r.randint(2, 14)
            px(x, y, g1); px(x + 1, y - 1, g1); px(x - 1, y - 1, g2)
            if r.random() < 0.5: px(x, y - 2, g2)
    elif key == "dirt":
        for _ in range(r.randint(1, 3)):
            x, y = r.randint(1, 13), r.randint(1, 13)
            px(x, y, lift(base, -20)); px(x + 1, y + 1, lift(base, 10))
    elif key == "road":
        for _ in range(r.randint(0, 2)):
            x, y = r.randint(1, 13), r.randint(1, 13)
            px(x, y, lift(base, -16)); px(x + 1, y, lift(base, -16))
        if var == 4:
            x, y = r.randint(2, 10), r.randint(3, 12)
            for dx, dy in ((0, 0), (1, 0), (0, 1), (3, 1), (4, 1), (3, 2)): px(x + dx, y + dy, lift(base, -13))
    elif key == "grass":
        g1, g2, g3 = hx("6f8a40"), hx("a8bc68"), hx("7c9446")
        for _ in range(r.randint(5, 9)):
            x, y = r.randint(1, 14), r.randint(2, 14)
            px(x, y, g1); px(x, y - 1, g3); px(x + r.choice([-1, 1]), y - 1, g2)
        if var in (2, 5):
            x, y = r.randint(2, 12), r.randint(3, 12)
            px(x, y, hx("e8d860")); px(x + 1, y + 1, hx("f0f0e0"))
        if var == 7:
            x, y = r.randint(2, 12), r.randint(3, 12)
            px(x, y, hx("c870c8")); px(x + 3, y + 2, hx("e8d860"))
    elif key == "pine":
        nd, nl = hx("5e5034"), hx("9c8a5c")
        for _ in range(r.randint(8, 14)):
            x, y = r.randint(0, 14), r.randint(0, 15)
            px(x, y, nd if r.random() < 0.6 else nl); px(x + 1, y, nd)
        if var in (1, 4):
            x, y = r.randint(2, 11), r.randint(3, 12)
            for dx, dy in ((0, 0), (1, 0), (2, 1), (1, 1)): px(x + dx, y + dy, hx("5a4a30"))
            px(x + 1, y - 1, hx("a89060"))
        if var == 6:
            x, y = r.randint(2, 12), r.randint(3, 12)
            px(x, y, hx("6f8a40")); px(x + 1, y - 1, hx("8fa257"))
    elif key == "cave":
        for _ in range(3):
            x, y, n = r.randint(0, 11), r.randint(1, 14), r.randint(3, 6)
            c = lift(base, r.choice([-10, -7, 9]))
            for k in range(n): px(x + k, y, c)
        if var in (2, 5):
            x, y = r.randint(3, 12), r.randint(2, 6)
            for k in range(r.randint(4, 7)):
                px(x, y, lift(base, -16)); x += r.choice([-1, 0, 1]); y += 1
        if var == 7:
            x, y = r.randint(3, 12), r.randint(3, 12)
            px(x, y, hx("8a8494")); px(x + 1, y, hx("6a6474"))
    elif key == "gravel":
        # crushed stone: light and dark chips everywhere, a darker packed rut now and then
        lt, dk, rk = hx("c4bfb4"), hx("6e6a62"), hx("847f76")
        for _ in range(r.randint(14, 20)):
            x, y = r.randint(0, 15), r.randint(0, 15)
            px(x, y, lt if r.random() < 0.55 else dk)
        for _ in range(r.randint(2, 4)):
            x, y = r.randint(0, 14), r.randint(0, 14)
            px(x, y, dk); px(x + 1, y, lt); px(x, y + 1, rk)
        if var in (1, 5):
            y = r.randint(3, 12)
            for x in range(16):
                if r.random() < 0.7: px(x, y, rk)
    elif key == "snow":
        # crusted snow: blue hollows and bright sparkle, a twig or a grass blade poking through now and then
        sh, br = hx("c8d4e2"), hx("ffffff")
        for _ in range(r.randint(3, 6)):
            x, y = r.randint(0, 14), r.randint(0, 14)
            px(x, y, sh); px(x + 1, y, lift(sh, 8))
        for _ in range(r.randint(2, 4)): px(r.randint(0, 15), r.randint(0, 15), br)
        if var == 3:
            x, y = r.randint(2, 12), r.randint(4, 12)
            px(x, y, hx("6e5a40")); px(x + 1, y - 1, hx("6e5a40")); px(x - 1, y - 1, hx("8a7454"))
        if var == 6:
            x, y = r.randint(2, 12), r.randint(4, 12)
            px(x, y, hx("7a8a56")); px(x, y - 1, hx("9aaa6a"))
    elif key == "deep":
        # wind-packed drifts: long soft ridges with blue shadow on their lee side
        sh, sh2, br = hx("ccd8e6"), hx("dde6f0"), hx("ffffff")
        for y0 in (2 + var % 3, 9 + var % 4):
            off = r.randint(0, 7)
            for x in range(16):
                k = (x + off) % 12
                if k < 9:
                    yy = y0 + (1 if k in (0, 8) else 0)
                    px(x, yy, br); px(x, yy + 1, sh2); px(x, yy + 2, sh if k in (2, 3, 4, 5, 6) else sh2)
        for _ in range(r.randint(1, 3)): px(r.randint(0, 15), r.randint(0, 15), br)
    elif key == "ice":
        # clear lake ice: white streaks, dark cracks, a bubble or two frozen in
        st, ck, bub = hx("d8eef8"), hx("6a9ab4"), hx("e8f6fc")
        for _ in range(2):
            x, y = r.randint(0, 15), r.randint(0, 15)
            for k in range(r.randint(5, 10)):
                px(x, y, st); px(x + 1, y, lift(st, -10)); x += 1; y += r.choice([-1, 0, 0])
        if var % 2 == 0:
            x, y = r.randint(2, 13), r.randint(0, 3)
            for k in range(r.randint(6, 12)):
                px(x, y, ck); x += r.choice([-1, 0, 1]); y += 1
        if var in (1, 5):
            for _ in range(3):
                x, y = r.randint(1, 14), r.randint(1, 14)
                px(x, y, bub)
    elif key == "granite":
        # bare grey rock: cracks, lichen, a frost of snow in the hollows
        for _ in range(3):
            x, y, n = r.randint(0, 11), r.randint(1, 14), r.randint(3, 7)
            c = lift(base, r.choice([-14, -10, 12]))
            for k in range(n): px(x + k, y, c)
        if var in (1, 4):
            x, y = r.randint(3, 12), r.randint(2, 6)
            for k in range(r.randint(4, 8)):
                px(x, y, lift(base, -30)); x += r.choice([-1, 0, 1]); y += 1
        if var in (2, 6):
            x, y = r.randint(2, 12), r.randint(3, 12)
            px(x, y, hx("8a9a5a")); px(x + 1, y, hx("a2b06a")); px(x, y + 1, hx("8a9a5a"))
        if var in (3, 7):
            x, y = r.randint(2, 12), r.randint(3, 12)
            px(x, y, hx("eef2f8")); px(x + 1, y, hx("dde4ee"))
    elif key == "packed":
        # a road of trodden snow: two wheel ruts, hoof dents, a little dirt churned up
        rut, dent, dirt = hx("a4acb8"), hx("b4bac4"), hx("9a8a76")
        for x in range(16):
            for y0 in (4, 11):
                if r.random() < 0.85: px(x, y0, rut)
                if r.random() < 0.35: px(x, y0 + 1, dent)
        for _ in range(r.randint(2, 4)):
            x, y = r.randint(1, 14), r.randint(6, 9)
            px(x, y, dent); px(x + 1, y + 1, dent)
        if var in (2, 6):
            x, y = r.randint(2, 12), r.randint(5, 10)
            px(x, y, dirt); px(x + 1, y, lift(dirt, 12))
    elif key == "water":
        hi, dk = hx("7fc8dc"), hx("2f80a2")
        for y in range(16):
            for x in range(16):
                p[x, y] = base if (x * 3 + y * 5 + var * 4) % 23 else lift(base, 8)
        for k in range(3):
            y = (2 + k * 5 + var * 2) % 16
            x = (k * 7 + var * 3) % 16
            for d in range(4): px((x + d) % 16, y, hi)
            for d in range(3): px((x + d + 5) % 16, (y + 2) % 16, dk)
    return im

GT = {}
for ti, key in enumerate(TERR):
    n = 4 if key == "water" else 8
    GT[key] = [ground_tile(key, v) for v in range(n)]
    group(f"GND{ti}", GT[key], 0, 0)

def plank_tile(base, seam, alt, var, vertical=False):
    r = rng_for(f"plank{base}{alt}{var}")
    base = hx(base); seam = hx(seam)
    im = new(16, 16); p = im.load()
    for pl in range(4):
        pc = lift(base, (-6, 4, -2, 7)[(pl + alt * 2 + var) % 4])
        for yy in range(3):
            for x in range(16):
                p[x, pl * 4 + yy] = lift(pc, 5) if yy == 0 else pc if yy == 1 else lift(pc, -5)
        for x in range(16): p[x, pl * 4 + 3] = seam
        for _ in range(r.randint(1, 2)):
            gx, gy, gl = r.randint(0, 13), pl * 4 + r.randint(0, 2), r.randint(2, 5)
            for k in range(gl):
                if gx + k < 16: p[gx + k, gy] = lift(pc, -13)
        if r.random() < 0.3:
            jx = r.randint(1, 14)
            for yy in range(3): p[jx, pl * 4 + yy] = seam
            p[jx + 1, pl * 4] = lift(pc, 14)
    return im.transpose(Image.ROTATE_90) if vertical else im

def flag_tile(base, seam, var):
    r = rng_for(f"flag{base}{var}")
    base = hx(base); seam = hx(seam)
    im = new(16, 16)
    noise_fill(im, base, f"flagn{var}")
    p = im.load()
    for y in range(16): p[0, y] = lift(base, 10); p[15, y] = seam
    for x in range(16): p[x, 0] = lift(base, 10); p[x, 15] = seam
    off = 7 if var % 2 else 8
    for x in range(1, 15): p[x, off] = seam; p[x, off + 1] = lift(base, 8)
    mx = 5 + var % 5
    for y in range(1, off): p[mx, y] = seam
    for y in range(off + 2, 15): p[(mx + 6) % 14 + 1, y] = seam
    return im

def terracotta(var):
    a, b, g = hx("c8744a"), hx("b9653f"), hx("8a4a30")
    im = new(16, 16); p = im.load()
    r = rng_for(f"terra{var}")
    for y in range(16):
        for x in range(16):
            c = a if ((x // 8) + (y // 8)) % 2 == 0 else b
            if x % 8 == 7 or y % 8 == 7: c = g
            elif x % 8 == 0 or y % 8 == 0: c = lift(c, 12)
            elif r.random() < 0.08: c = lift(c, -8)
            p[x, y] = c
    return im

group("GND9", [plank_tile("9a6a44", "5e3c24", a, v) for a in (0, 1) for v in range(4)], 0, 0)
group("GND10", [plank_tile("b09a7c", "6e5a44", a, v, True) for a in (0, 1) for v in range(4)], 0, 0)
group("GND11", [flag_tile("9a968e", "6a665e", v) for v in range(8)], 0, 0)
group("GND12", [terracotta(v) for v in range(8)], 0, 0)
for ti, key in enumerate(TERR2):
    GT[key] = [ground_tile(key, v) for v in range(8)]
    group(f"GND{13 + ti}", GT[key], 0, 0)

def edge_tile(key, side, var):
    src = GT[key][(var * 3 + side) % len(GT[key])].load()
    r = rng_for(f"edge{key}{side}{var}")
    ph1, ph2 = r.uniform(0, 6.28), r.uniform(0, 6.28)
    im = new(16, 16); p = im.load()
    sand = hx(PALG["sand"]); base = hx(PALG[key])
    for i in range(16):
        d = int(round(3 + 1.5 * math.sin(i * 0.7 + ph1) + 1.0 * math.sin(i * 1.9 + ph2)))
        d = max(1, min(6, d))
        for k in range(d + 1):
            x, y = (i, k) if side == 0 else (15 - k, i) if side == 1 else (i, 15 - k) if side == 2 else (k, i)
            if k < d: p[x, y] = src[x, y]
            elif key == "water": p[x, y] = shade(sand, 0.8)
            elif key in ("rock", "granite"): p[x, y] = shade(base, 0.78)
            elif key in ("road", "dirt", "gravel") and r.random() < 0.5: p[x, y] = src[x, y]
            elif key == "scrub" and r.random() < 0.4: p[x, y] = hx("8f9048")
            elif key == "grass" and r.random() < 0.5: p[x, y] = hx("6f8a40")
            elif key == "pine" and r.random() < 0.4: p[x, y] = hx("5e5034")
            elif key == "cave": p[x, y] = shade(base, 0.7)
            elif key in ("snow", "deep"): p[x, y] = shade(base, 0.9)
            elif key == "ice": p[x, y] = hx("eef8fc")
            elif key == "packed" and r.random() < 0.5: p[x, y] = src[x, y]
    return im

def corner_tile(key, corner):
    src = GT[key][corner % len(GT[key])].load()
    im = new(16, 16); p = im.load()
    cx, cy = [(15.5, -0.5), (15.5, 15.5), (-0.5, 15.5), (-0.5, -0.5)][corner]
    sand = hx(PALG["sand"]); base = hx(PALG[key])
    for y in range(16):
        for x in range(16):
            d = math.hypot(x - cx, y - cy)
            if d < 3.4: p[x, y] = src[x, y]
            elif d < 4.3 and key == "water": p[x, y] = shade(sand, 0.8)
            elif d < 4.3 and key in ("rock", "granite"): p[x, y] = shade(base, 0.78)
            elif d < 4.3 and key == "cave": p[x, y] = shade(base, 0.7)
            elif d < 4.3 and key in ("snow", "deep"): p[x, y] = shade(base, 0.9)
            elif d < 4.3 and key == "ice": p[x, y] = hx("eef8fc")
    return im

for ti, key in enumerate(TERR):
    if ti == 0: continue
    group(f"EDGE{ti}", [edge_tile(key, s, v) for s in range(4) for v in range(2)] + [corner_tile(key, c) for c in range(4)], 0, 0)
for ti, key in enumerate(TERR2):
    group(f"EDGE{13 + ti}", [edge_tile(key, s, v) for s in range(4) for v in range(2)] + [corner_tile(key, c) for c in range(4)], 0, 0)

# ---------------------------------------------------------------- walls: 0 cliff, 1 wood, 2 adobe, 3 stone, 4 log palisade
WALLS = [
    dict(key="cliff", cap="cf7f56", face="b5603f", mortar="7a3a2c"),
    dict(key="wood", cap="7a5232", face="94633c", mortar="5a3a22"),
    dict(key="adobe", cap="e2ccaa", face="d6b98e", mortar="a8845a"),
    dict(key="stone", cap="8e8a92", face="a09ca6", mortar="5e5a66"),
    dict(key="log", cap="6a4a30", face="805a38", mortar="4a321e"),
    dict(key="granite", cap="9a96a2", face="7e7a88", mortar="4a4654"),
    # 1.15.0: the Grand Canyon's walls, every layer of them
    dict(key="strata", cap="cf9a68", face="b5603f", mortar="6a3a2c"),
    # 1.16.0: Overland's mountains, snow on top and blue-grey rock below
    dict(key="snowcap", cap="eef2f8", face="7e8496", mortar="4a4e60"),
]

def wall_cap(b, mask):
    cap = hx(b["cap"])
    im = new(16, 16); p = im.load()
    r = rng_for(f"cap{b['key']}{mask}")
    noise_fill(im, cap, f"capn{b['key']}{mask}", 0.1, 0.18, 6)
    hi = lift(cap, 26); lo = shade(cap, 0.72)
    key = b["key"]
    if key in ("cliff", "granite", "strata"):
        for _ in range(3):
            x, y, n = r.randint(1, 10), r.randint(2, 13), r.randint(2, 5)
            c = lift(cap, r.choice([-14, 12]))
            for k in range(n): p[x + k, y] = c
    if key == "snowcap":
        # snow lying on the rock: blue hollows, and grey stone showing through here and there
        for _ in range(3):
            x, y, n = r.randint(1, 10), r.randint(2, 13), r.randint(2, 5)
            for k in range(n): p[x + k, y] = hx("ccd6e4")
        if mask == 15 and r.random() < 0.5:
            x, y = r.randint(3, 11), r.randint(3, 11)
            p[x, y] = hx("8a8ea0"); p[x + 1, y] = hx("6e7284"); p[x, y + 1] = hx("9a9eb0")
    if key == "strata" and mask == 15 and r.random() < 0.45:
        # a juniper clinging to the rim
        x, y = r.randint(3, 11), r.randint(4, 11)
        for dx, dy in ((0, 0), (1, 0), (0, 1), (1, 1), (-1, 1), (0, -1)): p[x + dx, y + dy] = hx("5e7040") if (dx + dy) % 2 else hx("4a5a32")
    if key == "granite" and mask == 15 and r.random() < 0.5:
        x, y = r.randint(3, 11), r.randint(3, 11)
        p[x, y] = hx("e8ecf0"); p[x + 1, y] = hx("c8ccd4")
    if key in ("wood", "log"):
        for x in range(16):
            for y in (5, 10): p[x, y] = lo
    if not mask & 1:
        for x in range(16): p[x, 0] = OUTLINE; p[x, 1] = hi
    if not mask & 4:
        for x in range(16): p[x, 15] = lo
    if not mask & 8:
        for y in range(16): p[0, y] = OUTLINE; p[1, y] = hi if y > 0 else p[1, y]
    if not mask & 2:
        for y in range(16): p[15, y] = OUTLINE; p[14, y] = lo if y > 1 else p[14, y]
    if key in ("cliff", "granite", "strata", "snowcap"):
        if not mask & 1 and not mask & 8: p[0, 0] = CLEAR; p[1, 0] = CLEAR; p[0, 1] = CLEAR; p[1, 1] = OUTLINE
        if not mask & 1 and not mask & 2: p[15, 0] = CLEAR; p[14, 0] = CLEAR; p[15, 1] = CLEAR; p[14, 1] = OUTLINE
    if key == "log" and not mask & 1:
        for x in range(0, 16, 4):
            p[x, 1] = OUTLINE; p[x + 1, 0] = CLEAR if (x // 4) % 2 else OUTLINE
    return im

def wall_face(b, var):
    r = rng_for(f"face{b['key']}{var}")
    face = hx(b["face"]); mortar = hx(b["mortar"])
    key = b["key"]
    if key in ("cliff", "granite", "strata", "snowcap"):
        im = new(16, 24); p = im.load()
        bands = [("e39a68", 1), ("c9774f", 2), ("b5603f", 4), ("a2523a", 3), ("bd6b48", 4), ("94483a", 3), ("a85a3c", 3), ("7f3d30", 3), ("5e2c26", 1)]
        if key == "granite":
            bands = [("c4c2cc", 1), ("a8a4b2", 2), ("8e8a9a", 4), ("7a7686", 3), ("888494", 4), ("6c6878", 3), ("76727f", 3), ("585464", 3), ("3a3644", 1)]
        if key == "snowcap":
            # a lip of snow hanging over the edge, then cold grey rock darkening to the foot
            bands = [("f4f8fc", 2), ("d8e2ee", 1), ("9ea4b4", 2), ("888e9e", 4), ("7a8092", 3), ("848a9a", 4), ("6c7284", 3), ("5c6274", 3), ("3a3e4e", 2)]
        if key == "strata":
            # cream limestone at the lip, a white sandstone band, then red and orange shale, the deep red wall, brown at the foot
            bands = [("ecd8ac", 2), ("d4a874", 2), ("f2e6cc", 3), ("c0663f", 3), ("d0784a", 3), ("a8452f", 5), ("8e3a2a", 2), ("8a6a56", 2), ("5e3e30", 2)]
        y = 0
        for col, h in bands:
            c = hx(col)
            for yy in range(h):
                for x in range(16):
                    n = r.random()
                    p[x, y] = lift(c, -9) if n < 0.14 else lift(c, 8) if n < 0.22 else c
                y += 1
        for _ in range(1 + var % 2):
            x = r.randint(2, 13)
            for yy in range(r.randint(2, 6), r.randint(14, 22)):
                p[x, yy] = hx("3a3644" if key in ("granite", "snowcap") else "5e2c26"); x = max(1, min(14, x + r.choice([-1, 0, 0, 0, 1])))
        if key == "snowcap":
            # snow caught on the ledges, and icicles under the lip
            for _ in range(2 + var % 2):
                x, y = r.randint(1, 12), r.randint(7, 18)
                for k in range(r.randint(2, 4)): p[x + k, y] = hx("e8eef6")
            for x in range(1, 15, 3 + var % 2):
                for yy in range(3, 3 + r.randint(1, 3)): p[x, yy] = hx("cfe8f4")
        return im
    im = new(16, 8); p = im.load()
    for y in range(8):
        for x in range(16):
            p[x, y] = lift(face, -8) if r.random() < 0.15 else face
    if key in ("wood", "log"):
        step = 4 if key == "wood" else 5
        for x in range(16):
            if (x + var) % step == 0:
                for y in range(8): p[x, y] = mortar
            elif (x + var) % step == 1:
                for y in range(8): p[x, y] = lift(p[x, y], 12)
        for x in range(16): p[x, 0] = lift(face, 22)
    elif key == "adobe":
        for x in range(16): p[x, 0] = lift(face, 20); p[x, 6] = shade(face, 0.86)
        if var == 1:
            x = r.randint(3, 12)
            for y in range(2, 6): p[x, y] = mortar; x += r.choice([-1, 0, 1])
        if var == 3:
            for x in range(5, 9): p[x, 4] = hx("b9653f"); p[x, 5] = hx("b9653f")
    else:
        for ri, y0 in enumerate((0, 4)):
            off = (ri * 4 + var * 3) % 8
            for x in range(16): p[x, y0] = mortar if y0 > 0 else lift(face, 18)
            for x in range(off % 8, 16, 8):
                for y in range(y0 + 1, y0 + 4): p[x, y] = mortar
            for x in range(16):
                if p[x, y0 + 1] != mortar: p[x, y0 + 1] = lift(p[x, y0 + 1], 12)
    for x in range(16): p[x, 7] = shade(face, 0.6)
    return im

for wi, b in enumerate(WALLS):
    group(f"CAP{wi}", [wall_cap(b, m) for m in range(16)], 0, 0)
    group(f"FACE{wi}", [wall_face(b, v) for v in range(4)], 0, 0)

def roost_gate():
    # three tiles of barred double door for the palisade: planks, iron straps, a chain and a padlock you can see from the saddle
    im = new(48, 24); p = im.load()
    post, postl = hx("3e2a1a"), hx("5a3e26")
    plank, plankl, seam = hx("9a6e40"), hx("b08450"), hx("5a3a22")
    iron, rivet = hx("34303c"), hx("7a7684")
    for y in range(24):
        for x in range(48):
            if x < 3 or x > 44: c = postl if x in (1, 46) else post
            elif y < 3: c = postl if y == 1 else post
            else:
                k = (x - 3) % 5
                c = seam if k == 4 else plankl if k == 0 else plank
                if y in (7, 8, 17, 18): c = iron
            p[x, y] = c
    for x in range(5, 44, 5):
        for y in (7, 17): p[x, y] = rivet
    for y in range(3, 24): p[23, y] = p[24, y] = hx("2a1c12")
    for y in range(24): p[0, y] = p[47, y] = OUTLINE
    for x in range(48): p[x, 0] = OUTLINE; p[x, 23] = shade(plank, 0.45)
    # chain
    for x in range(14, 34):
        if x in (23, 24): continue
        p[x, 12 + (1 if (x // 2) % 2 else 0)] = hx("b4b8c4") if x % 2 else hx("6a6e7a")
    # padlock
    brass, brassl, brassd = hx("e8b22a"), hx("ffe27a"), hx("9a6a14")
    for y in range(11, 18):
        for x in range(20, 28): p[x, y] = OUTLINE
    for y in range(12, 17):
        for x in range(21, 27): p[x, y] = brass
    for x in range(21, 27): p[x, 12] = brassl
    for x in range(21, 27): p[x, 16] = brassd
    p[23, 14] = p[24, 14] = hx("1b1424"); p[23, 15] = hx("1b1424")
    for (x, y) in ((21, 10), (26, 10), (21, 9), (26, 9), (22, 8), (23, 8), (24, 8), (25, 8)): p[x, y] = hx("c8ccd8")
    for (x, y) in ((20, 10), (27, 10), (20, 9), (27, 9), (21, 8), (26, 8), (22, 7), (23, 7), (24, 7), (25, 7)):
        if p[x, y] not in (iron, rivet): p[x, y] = OUTLINE
    return im
add("ROOSTGATE", roost_gate(), 0, 0)
defines.append(f"#define SP_ROOSTGATE {len(sprites) - 1}")

def shadow_tile(h, a0):
    im = new(16, 16); p = im.load()
    for y in range(h):
        a = int(a0 * (1 - y / h))
        for x in range(16): p[x, y] = (10, 6, 16, a)
    return im
group("SHADOWN", [shadow_tile(6, 110), shadow_tile(10, 120)], 0, 0)

def rail_tile(var):
    im = new(16, 16); p = im.load()
    tie, tied = hx("6e4a2e"), hx("4e3220")
    steel, sh = hx("9aa0ae"), hx("5a6070")
    grav = hx("a08a6c")
    r = rng_for(f"rail{var}")
    for y in range(2, 14):
        for x in range(16):
            if r.random() < 0.35: p[x, y] = lift(grav, r.choice([-14, 0, 12]))
    for x0 in (1, 6, 11):
        for x in range(x0, x0 + 3):
            for y in range(1, 15): p[x, y] = tie if x != x0 + 2 else tied
    for y0 in (4, 11):
        for x in range(16): p[x, y0] = steel; p[x, y0 + 1] = sh
        for x in range(0, 16, 5): p[x, y0] = lift(steel, 40)
    return im
group("RAIL", [rail_tile(v) for v in range(2)], 0, 0)

def decal(kind):
    T = {
        "tuft1": ([".g.g.", "g.g.G", ".GgG."], {"g": "8f9048", "G": "6f7038"}),
        "tuft2": (["g..g..g", ".g.gg.G", "..GgG.."], {"g": "a8a455", "G": "7a7a3a"}),
        "tuft3": (["..y...", ".g.g.y", "g.gG.g", ".GgGg."], {"g": "8f9048", "G": "6f7038", "y": "e8c84a"}),
        "peb1": (["hd.", ".hd"], {"h": "e6c690", "d": "9a7652"}),
        "peb2": ([".hh..", "hddh.", ".dd.h", "...hd"], {"h": "c8b090", "d": "8a7458"}),
        "bone": (["w...w", ".www.", "w...w"], {"w": "f0e8d8"}),
        "skull": (["w.......w", "ww.www.ww", ".wwwwwww.", "..wewew..", "..wwwww..", "...w.w..."], {"w": "f0e8d8", "e": "3a3040"}),
        "crack": (["d....", ".dd..", "...d.", "...dd", "....d"], {"d": "9a7652"}),
        "flower": ([".y.", "yoy", ".y.", ".g."], {"y": "f0d040", "o": "e08a2a", "g": "6f7038"}),
        "hoof": (["d.d", "...", ".d.d"], {"d": "9a7a52"}),
        "ribs": (["w.w.w.w", "w.w.w.w", "wwwwwww", ".w.w.w."], {"w": "e8dfcc"}),
        "twig": (["b....b", ".bb.b.", "...b.."], {"b": "6e4a2e"}),
    }
    rows, pal = T[kind]
    return ascii_img(rows, {k: hx(v) for k, v in pal.items()})
DECALS = ["tuft1", "tuft2", "tuft3", "peb1", "peb2", "bone", "skull", "crack", "flower", "hoof", "ribs", "twig"]
group("DECAL", [decal(k) for k in DECALS])
defines.append("enum { " + ", ".join(f"DC_{k.upper()}" for k in DECALS) + ", DC_COUNT };")

def rug(main, trim, dark, seed):
    w, h = 44, 28
    im = new(w, h); p = im.load()
    for y in range(h):
        for x in range(w):
            e = min(x, y, w - 1 - x, h - 1 - y)
            c = main if (x + y) % 6 else shade(main, 0.9)
            if e == 0: c = dark
            elif e in (1, 2): c = trim
            elif e == 3: c = dark
            d = abs(x - w / 2 + 0.5) / 2 + abs(y - h / 2 + 0.5)
            if 6 < d <= 7.5: c = trim
            elif d <= 4: c = dark if d > 2.5 else trim
            p[x, y] = c
    return im
group("RUG", [rug(hx("8e2a36"), hx("d8b050"), hx("5a1a24"), 0), rug(hx("2f5a8a"), hx("e8dcc0"), hx("1f3a5a"), 1), rug(hx("3f6a3a"), hx("d8b050"), hx("254026"), 2)])

from art import *

PROPS = []   # (key, base, frames, wt, col, rad, flags)
PF = dict(LIGHT=1, LOOT=2, EXPLO=4, BREAK=8, FLAT=16, USE=32, ROWUP=64)

def prop(key, imgs, col=0, rad=0, wt=1, flags=""):
    if not isinstance(imgs, list): imgs = [imgs]
    base = group(f"P_{key}", imgs, "bc")
    fl = 0
    for t in flags.split("|"):
        if t: fl |= PF[t]
    PROPS.append((key, base, len(imgs), wt, col, rad, fl))

def blob(w, h, col, hi=None, lo=None):
    im = new(w, h); p = im.load()
    cx, cy = (w - 1) / 2, (h - 1) / 2
    for y in range(h):
        for x in range(w):
            d = ((x - cx) / (w / 2)) ** 2 + ((y - cy) / (h / 2)) ** 2
            if d <= 1.0:
                c = col
                if hi and (x - cx) + (y - cy) * 1.4 < -w * 0.22: c = hi
                if lo and (x - cx) + (y - cy) * 1.4 > w * 0.3: c = lo
                p[x, y] = c
    return im

# ---------------------------------------------------------------- nature
def saguaro(h, arms):
    g, d, l = hx("4f9a3e"), hx("3a7a2e"), hx("7cc75a")
    im = new(14, h); p = im.load()
    cx = 5
    def col(x, y0, y1, w=4):
        for y in range(y0, y1):
            for k in range(w):
                if y == y0 and k in (0, w - 1) and w > 2: continue
                p[x + k, y] = l if k == 1 else d if k == w - 1 else g
                if k == 1 and (y - y0) % 3 == 1: p[x + k, y] = hx("b8e890")
    col(cx, 0, h)
    for side, ya, up in arms:
        if side < 0:
            for y in (ya, ya + 1):
                for x in range(cx - 3, cx): p[x, y] = g if y == ya else d
            col(cx - 4, ya - up, ya + 1, 3)
        else:
            for y in (ya, ya + 1):
                for x in range(cx + 4, cx + 7): p[x, y] = g if y == ya else d
            col(cx + 6, ya - up, ya + 1, 3)
    return outline(im)

prop("CACTUS1", saguaro(26, [(-1, 14, 7), (1, 11, 6)]), 1, 4)
prop("CACTUS2", saguaro(22, [(1, 12, 5)]), 1, 4)
prop("CACTUS3", saguaro(14, []), 1, 3)
prop("BARRELCAC", outline(ascii_img([".pp.pp.", ".gGgGg.", "gGlGgGg", "gGlGgGd", "gGlGgGd", ".gGgGd."], {"g": hx("4f9a3e"), "G": hx("3a7a2e"), "l": hx("7cc75a"), "d": hx("2f6426"), "p": hx("f06a9a")})), 1, 3)
prop("PEAR", outline(ascii_img([
    "....gg....r.", "...gllg..gg.", "...glgg.gllg", ".gg.gg..glgg", "gllg.ggg.gg.", "glggglgg....", ".gg.glgg....", "....gggg...."],
    {"g": hx("5aa04a"), "l": hx("86cc66"), "r": hx("e0453a")})), 1, 4)

def shrub(col, hi, lo, seed, w=13, h=8):
    r = rng_for(f"shrub{seed}")
    im = blob(w, h, col, hi, lo); p = im.load()
    for _ in range(9):
        x, y = r.randint(1, w - 2), r.randint(1, h - 2)
        if p[x, y][3]: p[x, y] = r.choice([hi, lo])
    for x in range(2, w - 2, 3):
        if r.random() < 0.6: p[x, 0] = col
    return outline(im)
prop("SHRUB1", shrub(hx("8f9a5a"), hx("b0b874"), hx("6a7444"), 1))
prop("SHRUB2", shrub(hx("a8905a"), hx("c8b078"), hx("7a6640"), 2, 11, 7))
prop("SHRUB3", shrub(hx("6f8a4a"), hx("94b066"), hx("4e6636"), 3, 12, 9))

def tree_dead():
    im = new(20, 26); b, d = hx("7a5a3e"), hx("553a26")
    line(im, [(10, 25), (10, 12)], b, 3); line(im, [(11, 25), (11, 13)], d, 1)
    for pts in ([(10, 14), (5, 9), (3, 4)], [(10, 12), (14, 7), (17, 5)], [(5, 9), (2, 9)], [(14, 7), (14, 2)], [(10, 12), (9, 5), (7, 1)], [(9, 5), (11, 2)]):
        line(im, pts, b, 1)
    return outline(im)
prop("DEADTREE", tree_dead(), 1, 3)

def tree_joshua():
    im = new(20, 26); b, d = hx("8a6a4a"), hx("5e4630")
    g, l, k = hx("6f8f4a"), hx("9ab866"), hx("4e6a36")
    line(im, [(9, 25), (9, 13)], b, 3); line(im, [(10, 25), (10, 14)], d, 1)
    line(im, [(9, 14), (5, 9)], b, 2); line(im, [(9, 13), (14, 8)], b, 2)
    for cx, cy in ((4, 6), (15, 5), (9, 8)):
        ell(im, cx - 4, cy - 4, cx + 4, cy + 3, g)
        p = im.load()
        for dx, dy in ((-3, -2), (-1, -4), (2, -3), (0, -1), (3, 0)): p[cx + dx, cy + dy] = l
        for dx, dy in ((-2, 2), (1, 2), (3, 2), (-4, 0)):
            if 0 <= cx + dx < 20: p[cx + dx, cy + dy] = k
    return outline(im)
prop("JOSHUA", tree_joshua(), 1, 3)

def tree_mesquite():
    im = new(26, 28); b, d = hx("6e4a2e"), hx("4a3020")
    g, l, k = hx("5f8a46"), hx("86b060"), hx("3f6430")
    line(im, [(12, 27), (12, 16)], b, 3); line(im, [(13, 27), (13, 17)], d, 1)
    line(im, [(12, 18), (7, 13)], b, 2); line(im, [(12, 17), (18, 12)], b, 2)
    ell(im, 1, 3, 15, 15, g); ell(im, 9, 1, 24, 13, g); ell(im, 5, 7, 21, 17, g)
    r = rng_for("mesq"); p = im.load()
    for _ in range(46):
        x, y = r.randint(1, 24), r.randint(1, 17)
        if p[x, y] == g: p[x, y] = l if x + y * 1.5 < 22 else k
    return outline(im)
prop("MESQUITE", tree_mesquite(), 1, 3)

def tree_palm():
    im = new(26, 32); b, d = hx("9a7a52"), hx("6e5438")
    g, l, k = hx("4f9a3e"), hx("86cc5a"), hx("2f6a2a")
    pts = [(13, 31), (12, 24), (12, 17), (13, 10)]
    line(im, pts, b, 3)
    p = im.load()
    for y in range(11, 32, 3):
        for x in range(26):
            if p[x, y] == b: p[x, y] = d
    for ang, ln in ((-2.7, 12), (-2.1, 11), (-1.2, 10), (-0.5, 12), (0.2, 11), (2.9, 10)):
        px_, py_ = 13.0, 9.0
        for k2 in range(ln):
            a = ang + (0.09 * k2 if math.cos(ang) > 0 else -0.09 * k2) * (1 if math.sin(ang) < 0.5 else 0.3)
            px_ += math.cos(ang) * 1.0; py_ += math.sin(ang) * 0.8 + k2 * 0.09
            x, y = int(round(px_)), int(round(py_))
            if 0 <= x < 26 and 0 <= y < 32:
                p[x, y] = g
                if y + 1 < 32 and k2 > 1 and p[x, y + 1][3] == 0: p[x, y + 1] = k
                if y - 1 >= 0 and k2 % 2 == 0 and p[x, y - 1][3] == 0: p[x, y - 1] = l
    ell(im, 11, 7, 15, 11, hx("7a5a32"))
    return outline(im)
prop("PALM", tree_palm(), 1, 3)

prop("YUCCA", outline(ascii_img([
    "....w.....", "...www....", "....w.....", "g...b...g.", ".g..b..g..", ".gg.g.gg..", "..gglgg...", "g.gglgg.g.", ".ggglggg..", "..ggggg..."],
    {"g": hx("6f9a4a"), "l": hx("9ac870"), "b": hx("8a7a4a"), "w": hx("f4f0d8")})), 1, 3)

def rock(w, h, col, seed):
    r = rng_for(f"rock{seed}")
    im = blob(w, h, col, lift(col, 26), shade(col, 0.7)); p = im.load()
    for x in range(w // 4, w // 2): p[x, max(1, h // 5)] = lift(col, 42)
    x, y = r.randint(w // 3, w // 2), h // 3
    for _ in range(h // 2):
        if 0 <= x < w and p[x, y][3]: p[x, y] = shade(col, 0.55)
        x += r.choice([-1, 0, 1]); y += 1
        if y >= h: break
    for x in range(w):
        if p[x, h - 1][3]: p[x, h - 1] = shade(col, 0.6)
    return outline(im)
RC = hx("b89270")
prop("ROCK1", rock(16, 13, RC, 1), 2, 6)
prop("ROCK2", rock(11, 8, RC, 2), 1, 4)
prop("ROCK3", rock(14, 11, lift(RC, -14), 3), 2, 5)

def bigrock():
    im = new(30, 26)
    a = rock(20, 20, RC, 11); b = rock(16, 14, lift(RC, -12), 12); c = rock(12, 9, lift(RC, 8), 13)
    paste(im, a, 1, 2); paste(im, b, 13, 10); paste(im, c, 0, 16)
    return im
prop("BIGROCK", bigrock(), 4, 0, 2, "ROWUP")

def spire():
    col = hx("c2714d")
    im = new(14, 36); p = im.load()
    r = rng_for("spire")
    for y in range(36):
        t = y / 35
        hw = 2.2 + 3.6 * t + (1.4 if 6 < y < 11 else 0) + (1.0 if 18 < y < 22 else 0)
        for x in range(14):
            if abs(x - 6.5) <= hw:
                c = col
                if x - 6.5 < -hw * 0.3: c = lift(col, 22)
                if x - 6.5 > hw * 0.35: c = shade(col, 0.72)
                if y % 5 == 0: c = shade(c, 0.88)
                if r.random() < 0.08: c = lift(c, -10)
                p[x, y] = c
    return outline(im)
prop("SPIRE", spire(), 4, 0)

# ---------------------------------------------------------------- outdoors, man-made
WD, WDD, WDL = hx("8a5e3a"), hx("5e3c24"), hx("b08458")

def fence_h():
    im = new(16, 10); p = im.load()
    for x in range(16):
        for y in (2, 6): p[x, y] = WDL; p[x, y + 1] = WD
    for x0 in (0, 14):
        for y in range(10):
            p[x0, y] = WD; p[x0 + 1, y] = WDD
    return outline(im)
def fence_v():
    im = new(4, 22); p = im.load()
    for y in range(22):
        p[1, y] = WDL; p[2, y] = WD
    for y0 in (0, 10, 20):
        for x in range(4): p[x, y0] = WD; p[x, y0 + 1] = WDD
    return outline(im)
prop("FENCE_H", fence_h(), 3)
prop("FENCE_V", fence_v(), 3)

prop("HITCH", outline(ascii_img([
    "LLLLLLLLLLLLLLLLLL", "wwwwwwwwwwwwwwwwww", ".wd............wd.", ".wd............wd.", ".wd............wd.", ".wd............wd.", ".wd............wd.", ".wd............wd."],
    {"w": WD, "d": WDD, "L": WDL})), 3)
prop("TROUGH", outline(ascii_img([
    "wLLLLLLLLLLLLLLLLw", "wbBbbbBbbbbBbbbbbw", "wwwwwwwwwwwwwwwwww", "wdwwwwwwwwwwwwwwdw", "wdwwwwwwwwwwwwwwdw", ".d..............d."],
    {"w": WD, "d": WDD, "L": WDL, "b": hx("4fa0c0"), "B": hx("8fd0e0")})), 3)

def barrel(col, band, sym=None):
    im = new(12, 16); p = im.load()
    for y in range(16):
        for x in range(12):
            edge = min(x, 11 - x)
            if y < 3: c = lift(col, 30) if 2 <= x <= 9 else col
            else:
                c = col if edge > 1 else shade(col, 0.72)
                if 3 <= x <= 4: c = lift(c, 24)
                if x % 3 == 0 and edge > 0: c = shade(c, 0.9)
            p[x, y] = c
    for x in range(12): p[x, 3] = band; p[x, 8] = band; p[x, 13] = band
    if sym:
        for x, y in ((5, 5), (6, 5), (5, 6), (6, 6), (5, 10), (6, 10)): p[x, y] = sym
    return outline(im)
prop("BARREL", barrel(hx("9a6a40"), hx("5a5a66")), 1, 5, 1, "BREAK")
prop("WBARREL", barrel(hx("7a6a5a"), hx("4a4a56"), hx("4fa0c0")), 1, 5)

def crate(top, side, band, label=None):
    im = new(14, 17); p = im.load()
    for y in range(17):
        for x in range(14):
            if y < 5: c = top if (x + y) % 5 else lift(top, -10)
            else: c = side if x % 5 else shade(side, 0.78)
            p[x, y] = c
    for x in range(14): p[x, 4] = shade(side, 0.6); p[x, 5] = lift(side, 20)
    for y in range(5, 17): p[0, y] = shade(side, 0.6); p[13, y] = shade(side, 0.6)
    for k in range(10): p[2 + k, 6 + k] = band if not label else p[2 + k, 6 + k]
    if label:
        rect(im, 2, 8, 11, 14, hx("e8d8b0"))
        text35(im, label, 2, 9, hx("c0302a"))
    return outline(im)
prop("CRATE", crate(hx("b08a58"), hx("8f6a3e"), hx("5e3c24")), 3, 0, 1, "BREAK")
prop("TNT", crate(hx("b85a3a"), hx("9a3f2a"), hx("5e2018"), "TNT"), 3, 0, 1, "EXPLO|BREAK")

def hay():
    im = new(16, 12); p = im.load()
    r = rng_for("hay")
    for y in range(12):
        for x in range(16):
            c = hx("e0c060") if y > 2 else hx("f0d878")
            if r.random() < 0.25: c = hx("c8a444")
            if x in (4, 11): c = hx("8a6a3a")
            p[x, y] = c
    return outline(im)
prop("HAY", hay(), 3)

def wheel(d, spokes=True, col=None, frame=0):
    col = col or WD
    im = new(d, d)
    ell(im, 0, 0, d - 1, d - 1, None, col)
    ell(im, 1, 1, d - 2, d - 2, None, WDD)
    c = (d - 1) / 2
    if spokes:
        n = 4
        for k in range(n):
            a = k * math.pi / n + frame * math.pi / (2 * n)
            line(im, [(c - math.cos(a) * (c - 1), c - math.sin(a) * (c - 1)), (c + math.cos(a) * (c - 1), c + math.sin(a) * (c - 1))], WDL)
    ell(im, c - 1, c - 1, c + 1, c + 1, hx("3a3040"))
    return im

def wagon():
    im = new(36, 26)
    cv, cvd = hx("ece4d0"), hx("c8bca0")
    rect(im, 3, 13, 30, 19, WD); rect(im, 3, 13, 30, 13, WDL); rect(im, 3, 19, 30, 19, WDD)
    for x in range(6, 30, 5): rect(im, x, 14, x, 18, WDD)
    poly(im, [(4, 13), (4, 6), (8, 1), (26, 1), (30, 6), (30, 13)], cv)
    for x in (9, 15, 21, 27): line(im, [(x, 2), (x, 12)], cvd)
    line(im, [(5, 6), (29, 6)], cvd)
    rect(im, 30, 15, 35, 16, WD)
    o = outline(im)
    w1 = outline(wheel(10)); w2 = outline(wheel(8))
    paste(o, w1, 4, 16); paste(o, w2, 23, 18)
    return o
prop("WAGON", wagon(), 3, 0, 2)
prop("WHEEL", outline(wheel(10)))

def well():
    im = new(18, 22)
    st, sd = hx("9a968e"), hx("6a665e")
    rect(im, 2, 12, 15, 21, st)
    for y in (14, 18):
        for x in range(2, 16): im.putpixel((x, y), sd)
    for x in (5, 10, 14): im.putpixel((x, 16), sd); im.putpixel((x - 2, 20), sd)
    ell(im, 2, 9, 15, 15, hx("2a4a5a"), st)
    rect(im, 2, 3, 3, 12, WD); rect(im, 14, 3, 15, 12, WD)
    poly(im, [(0, 4), (8, 0), (9, 0), (17, 4)], hx("8a4a30"))
    line(im, [(4, 6), (13, 6)], WDD); line(im, [(9, 6), (9, 10)], hx("d8c8a0"))
    return outline(im)
prop("WELL", well(), 3)

def windmill(f):
    im = new(24, 48)
    for (x0, x1) in ((6, 10), (17, 13)):
        line(im, [(x0, 47), (x1, 14)], WD, 1)
    for y in (22, 30, 38):
        k = (y - 14) / 33
        xa, xb = 10 - 4 * k, 13 + 4 * k
        line(im, [(xa, y), (xb, y)], WDD)
        line(im, [(xa, y), (xb + 1, y + 8)], WDD)
    cx, cy = 11.5, 10
    st = hx("a8aeb8")
    for k in range(8):
        a = k * math.pi / 4 + f * math.pi / 12
        x1, y1 = cx + math.cos(a) * 10, cy + math.sin(a) * 10
        a2 = a + 0.28
        x2, y2 = cx + math.cos(a2) * 10, cy + math.sin(a2) * 10
        poly(im, [(cx, cy), (x1, y1), (x2, y2)], st if k % 2 else hx("8a909c"))
    ell(im, cx - 2, cy - 2, cx + 2, cy + 2, hx("5a6070"))
    poly(im, [(13, 9), (22, 6), (22, 13), (13, 11)], hx("b04a3a"))
    return outline(im)
prop("WINDMILL", [windmill(f) for f in range(3)], 4, 0)

def watertower():
    im = new(28, 46)
    for x in (4, 23): rect(im, x, 20, x + 1, 45, WD)
    for x in (10, 17): rect(im, x, 20, x, 45, WDD)
    line(im, [(4, 44), (23, 26)], WDD); line(im, [(23, 44), (4, 26)], WDD)
    rect(im, 3, 30, 24, 31, WD)
    rect(im, 2, 6, 25, 22, hx("9a6a40"))
    for x in range(2, 26, 3): rect(im, x, 6, x, 22, hx("7a5232"))
    rect(im, 2, 10, 25, 10, hx("5a5a66")); rect(im, 2, 18, 25, 18, hx("5a5a66"))
    rect(im, 3, 7, 4, 21, hx("b88a58"))
    poly(im, [(0, 6), (13, 0), (14, 0), (27, 6)], hx("8a4a30"))
    line(im, [(3, 5), (24, 5)], hx("6a3424"))
    return outline(im)
prop("WATERTOWER", watertower(), 4, 0, 2)

prop("SIGNPOST", outline(ascii_img([
    "LLLLLLLLLL.", "wwwwwwwwwww", "wdwdwwdwdw.", "wwwwwwwwww.", "....wd.....", "....wd.....", "..wwwwwww..", "..wdwdwdw..", "....wd.....", "....wd.....", "....wd.....", "....wd....."],
    {"w": WD, "d": WDD, "L": WDL})), 1, 2)

def telepole():
    im = new(12, 36)
    rect(im, 5, 2, 6, 35, WD); rect(im, 6, 2, 6, 35, WDD)
    rect(im, 0, 5, 11, 6, WD); rect(im, 2, 10, 9, 11, WD)
    for x in (0, 3, 8, 11): im.putpixel((x, 4), hx("9fd0e0")); im.putpixel((x, 3), hx("d0f0ff"))
    return outline(im)
prop("TELEPOLE", telepole(), 1, 2)

def lamp(lit):
    im = new(8, 24)
    rect(im, 3, 6, 4, 23, hx("3a3440")); rect(im, 2, 22, 5, 23, hx("3a3440"))
    rect(im, 1, 1, 6, 6, hx("4a4450")); rect(im, 2, 2, 5, 5, hx("ffe08a") if lit else hx("9a9488"))
    if lit: rect(im, 3, 3, 4, 4, hx("fffbe0"))
    rect(im, 2, 0, 5, 0, hx("3a3440"))
    return outline(im)
prop("LAMP", [lamp(0), lamp(1)], 1, 2, 1, "LIGHT")

def campfire(f):
    im = new(14, 13)
    for a in range(8):
        x, y = 6.5 + math.cos(a * 0.785) * 5.5, 9 + math.sin(a * 0.785) * 3
        rect(im, int(x), int(y), int(x) + 1, int(y) + 1, hx("8a8680") if a % 2 else hx("6a665e"))
    line(im, [(3, 10), (10, 8)], WDD, 2); line(im, [(3, 8), (10, 10)], WD, 2)
    if f >= 0:
        p = im.load()
        shp = [[(6, 2), (5, 4), (7, 4), (4, 6), (9, 5)], [(7, 1), (6, 3), (8, 3), (5, 5), (9, 6)], [(5, 2), (7, 3), (6, 4), (4, 5), (8, 6)]][f]
        for y in range(3, 9):
            for x in range(4, 10):
                if abs(x - 6.5) < (y - 1) * 0.55: p[x, y] = hx("ff8a24") if y < 7 else hx("e0501a")
        for y in range(5, 9):
            for x in range(5, 9):
                if abs(x - 6.5) < (y - 3) * 0.45: p[x, y] = hx("ffd84a")
        for (x, y) in shp: p[x, y] = hx("ff8a24")
        p[6, 7] = hx("fffbe0"); p[7, 7] = hx("fffbe0")
    return outline(im)
prop("CAMPFIRE", [campfire(f) for f in range(3)], 1, 4, 1, "LIGHT|USE")
prop("FIREPIT", campfire(-1), 1, 4)

def tent(col, dk):
    im = new(30, 22)
    poly(im, [(1, 21), (15, 1), (29, 21)], col)
    poly(im, [(15, 1), (29, 21), (20, 21)], dk)
    poly(im, [(11, 21), (15, 8), (19, 21)], hx("2a2030"))
    line(im, [(15, 0), (15, 3)], WD)
    for k in range(4, 14, 3): line(im, [(1 + k, 21 - int(k * 1.43) + 3), (1 + k + 2, 21 - int(k * 1.43) + 3)], dk)
    return outline(im)
prop("TENT", tent(hx("d8ccb0"), hx("b0a488")), 3, 0, 2)
prop("TENT2", tent(hx("9a8a6a"), hx("766a50")), 3, 0, 2)
prop("BEDROLL", outline(ascii_img(["rrrrrrrrrrrrtt", "rRrrRrrRrrrrtt", "rrrrrrrrrrrrtt", "RRRRRRRRRRRRtt"], {"r": hx("b04a3a"), "R": hx("7a2e26"), "t": hx("d8ccb0")})), 0, 0, 1, "FLAT")

def gallows():
    im = new(30, 38)
    rect(im, 0, 26, 29, 29, WD); rect(im, 0, 26, 29, 26, WDL)
    for x in (1, 9, 19, 27): rect(im, x, 30, x + 1, 37, WDD)
    rect(im, 22, 2, 24, 26, WD); rect(im, 24, 2, 24, 26, WDD)
    rect(im, 8, 2, 24, 4, WD); line(im, [(22, 9), (17, 4)], WDD)
    line(im, [(11, 5), (11, 12)], hx("d8c8a0"))
    ell(im, 9, 12, 13, 17, None, hx("d8c8a0"))
    for x in range(3, 8): rect(im, x, 30 + (x - 3), x + 2, 30 + (x - 3), WD)
    return outline(im)
prop("GALLOWS", gallows(), 3, 0, 2)

prop("TOMB1", outline(ascii_img([
    "..ssss..", ".sSsssd.", "sSssssdd", "sS.rr.sd", "sSssssdd", "sS.rr.sd", "sSssssdd", "sSssssdd", "sSssssdd", "ggsssdgg"],
    {"s": hx("a09ca6"), "S": hx("c0bcc8"), "d": hx("76727e"), "r": hx("5e5a66"), "g": hx("8f9048")})), 1, 3)
prop("TOMB2", outline(ascii_img([
    "...wd...", "...wd...", "wwwwwddd", "wLLwdddd", "...wd...", "...wd...", "...wd...", "...wd...", "...wd...", "..bwdb.."],
    {"w": WD, "d": WDD, "L": WDL, "b": hx("a8905a")})), 1, 2)

def board():
    im = new(26, 24)
    rect(im, 2, 6, 3, 23, WD); rect(im, 22, 6, 23, 23, WD)
    rect(im, 0, 2, 25, 16, hx("9a6a40")); frame(im, 0, 2, 25, 16, WDD)
    poly(im, [(0, 2), (13, 0), (25, 2)], hx("8a4a30"))
    pp = hx("ead9b0")
    for (x, y, w, h) in ((2, 4, 6, 8), (10, 5, 6, 8), (18, 4, 6, 9)):
        rect(im, x, y, x + w - 1, y + h - 1, pp)
        rect(im, x + 1, y + 1, x + w - 2, y + 1, hx("7a2e26"))
        rect(im, x + 2, y + 3, x + w - 3, y + 5, hx("8a7a5a"))
        im.putpixel((x + w // 2, y), hx("5a5a66"))
    return outline(im)
prop("BOARD", board(), 3, 0, 2, "USE")

def mine():
    im = new(36, 30)
    rect(im, 4, 6, 31, 29, hx("2a1c20"))
    rect(im, 8, 12, 27, 29, hx("120c12"))
    rect(im, 2, 4, 5, 29, WD); rect(im, 30, 4, 33, 29, WD); rect(im, 0, 1, 35, 5, WD)
    rect(im, 0, 1, 35, 1, WDL); rect(im, 5, 4, 5, 29, WDD); rect(im, 33, 4, 33, 29, WDD); rect(im, 0, 5, 35, 5, WDD)
    line(im, [(6, 12), (11, 6)], WDD); line(im, [(29, 12), (24, 6)], WDD)
    for x in (12, 22): rect(im, x, 24, x, 29, hx("6a6a76"))
    for y in (25, 28): rect(im, 12, y, 22, y, WDD)
    return outline(im)
prop("MINE", mine(), 4, 0, 2)

def minecart():
    im = new(16, 13)
    poly(im, [(1, 2), (14, 2), (12, 9), (3, 9)], hx("6a6a76"))
    rect(im, 1, 2, 14, 3, hx("8a8a96"))
    for x in (4, 8, 11): im.putpixel((x, 6), hx("4a4a56"))
    for x, c in ((3, "c8a040"), (6, "8a8a96"), (9, "c8a040"), (11, "707078")): rect(im, x, 0, x + 2, 1, hx(c))
    ell(im, 2, 8, 6, 12, hx("3a3440")); ell(im, 9, 8, 13, 12, hx("3a3440"))
    return outline(im)
prop("MINECART", minecart(), 3)
prop("MANNEQUIN", outline(ascii_img([
    "...hhhh...", "..hhhhhh..", ".HHHHHHHH.", "....ww....", "..aaaaaa..", ".aaAaaAaa.", ".aaAyyAaa.", ".aaAaaAaa.", "..aaaaaa..", "....dd....", "....dd....", "..dddddd.."],
    {"h": hx("3a3040"), "H": hx("26202c"), "w": hx("c8a070"), "a": hx("7a3a6a"), "A": hx("5a2a4e"), "y": hx("d8a830"), "d": hx("6b4a32")})), 1, 4)
prop("ARMORSTAND", outline(ascii_img([
    "....ww....", "..mmmmmm..", ".mMmmmmMm.", ".mmMMMMmm.", ".mmmMMmmm.", "..mmmmmm..", "...mmmm...", "....dd....", "....dd....", "..dddddd.."],
    {"w": hx("c8a070"), "m": hx("a8acb8"), "M": hx("e0e4f0"), "d": hx("6b4a32")})), 1, 4)
prop("ANVIL", outline(ascii_img(["ssssssssss..", ".SSSSSSSSSss", "..sSSSSSs...", "...sSSs.....", "...sSSs.....", "..ssSSss....", ".wwwwwwww...", ".wdwwwwdw..."], {"s": hx("5a5a66"), "S": hx("7a7a88"), "w": WD, "d": WDD})), 1, 4)
prop("ORE", outline(ascii_img(["....ss.gg...", "..ssSs.gGg..", ".sSssssggs..", "sSsgGssssSs.", "ssssggsSssss"], {"s": hx("76727e"), "S": hx("9a96a2"), "g": hx("d8a830"), "G": hx("ffe070")})), 1, 4)
def ore_node(fleck, hi, rock="807c88", rock2="a4a0ac", dark="5c5864"):
    # a knee-high outcrop with the mineral running through it in two seams
    rows = ["......ss........",
            "....ssSSs.ff....",
            "...sSSsssfFFf...",
            "..sSsssffsFfss..",
            ".sSssfFfsssssSs.",
            ".sssffFsssSSsss.",
            "sSsssfsssSsssfs.",
            "sdsssssSSssffFs.",
            "ddSsssssssfFfsdd",
            "dddsssddsssfdddd"]
    return outline(ascii_img(rows, {"s": hx(rock), "S": hx(rock2), "d": hx(dark), "f": hx(fleck), "F": hx(hi)}))
prop("ORE_COAL", ore_node("1c1a22", "3a3642", "6a6672", "86828e", "4c4854"), 1, 5)
prop("ORE_COPPER", ore_node("d07a3a", "58c8a0"), 1, 5)
prop("ORE_IRON", ore_node("a8442e", "d8765a"), 1, 5)
prop("ORE_SILVER", ore_node("dfe8f6", "ffffff"), 1, 5)
prop("ORE_GOLD", ore_node("e0aa28", "fff08a"), 1, 5)
prop("RUBBLE", outline(ascii_img(["...s.......s..", ".sSs..ss..sSs.", "sssss.sSs.sss.", ".ddd..ddd..d.."], {"s": hx("807c88"), "S": hx("a4a0ac"), "d": hx("5c5864")})), 0, 0)
prop("STUMP", outline(ascii_img([".rrrrr.", "rRrRrRr", "bbrrrbb", "bBbbbBb", "bbbbbbb"], {"b": hx("6e4a2e"), "B": hx("8a6240"), "r": hx("c8a070"), "R": hx("a88050")})), 1, 3)
prop("CACTSTUMP", outline(ascii_img([".glg.", "gGgGg", "ggggg"], {"g": hx("4f9a3e"), "G": hx("3a7a2e"), "l": hx("9adc78")})), 0, 0)
prop("PUMP", outline(ascii_img(["..sss...", ".sSssss.", ".sS..ss.", ".sS...s.", ".sS.....", "ssSs....", ".sS.....", ".sS.....", ".sS.....", ".sS.....", "ssSss..."], {"s": hx("4a6a5a"), "S": hx("6a9a80")})), 1, 2)

def flagpole(f):
    im = new(18, 42)
    rect(im, 2, 1, 3, 41, hx("c8c8d0")); rect(im, 3, 1, 3, 41, hx("8a8a96"))
    ell(im, 1, 0, 4, 2, hx("e8c84a"))
    p = im.load()
    for x in range(13):
        dy = int(round(math.sin(x * 0.6 + f * 2.0) * 1.2))
        for y in range(8):
            c = hx("c0302a") if y % 2 == 0 else hx("f0ece0")
            if x < 6 and y < 4: c = hx("2a3a8a")
            p[4 + x, 3 + y + dy + 1] = c
    return outline(im)
prop("FLAG", [flagpole(0), flagpole(1)], 1, 2)

prop("OUTHOUSE", outline(ascii_img([
    "rrrrrrrrrrrr", "rRRRRRRRRRRr", "wwwwwwwwwwww", "wdwwLLLLwwdw", "wdwLLLLLLwdw", "wdwLLmLLLwdw", "wdwLLLLLLwdw", "wdwLLLLLLwdw", "wdwLLLLhLwdw", "wdwLLLLLLwdw", "wdwLLLLLLwdw", "wdwLLLLLLwdw", "wdwLLLLLLwdw", "wwwwwwwwwwww"],
    {"w": WD, "d": WDD, "L": WDL, "r": hx("8a4a30"), "R": hx("6a3424"), "m": hx("2a2030"), "h": hx("d8b050")})), 3)

def strongbox(open_):
    im = new(14, 11)
    rect(im, 0, 3, 13, 10, hx("4a5a4a")); rect(im, 0, 3, 13, 3, hx("6a7a6a"))
    rect(im, 0, 6, 13, 6, hx("c8a040")); rect(im, 2, 3, 2, 10, hx("c8a040")); rect(im, 11, 3, 11, 10, hx("c8a040"))
    if open_:
        rect(im, 0, 0, 13, 2, hx("3a4a3a")); rect(im, 1, 2, 12, 4, hx("1a1420"))
        for x in (3, 6, 9): rect(im, x, 3, x + 1, 4, hx("ffd84a"))
    else:
        rect(im, 0, 1, 13, 3, hx("5a6a5a")); rect(im, 6, 5, 7, 7, hx("ffd84a"))
    return outline(im)
prop("STRONGBOX", [strongbox(0), strongbox(1)], 3, 0, 1, "LOOT")

def loco():
    im = new(64, 30)
    bk, bkl, rd, br = hx("2e2a36"), hx("4a4656"), hx("9a2a26"), hx("d8a830")
    rect(im, 14, 10, 50, 20, bk); rect(im, 14, 10, 50, 11, bkl)
    for x in (24, 34, 44): rect(im, x, 10, x, 20, br)
    rect(im, 0, 4, 15, 21, rd); rect(im, 0, 2, 17, 4, bk); rect(im, 3, 7, 11, 13, hx("9fd0e0")); rect(im, 3, 7, 11, 7, hx("d0f0ff"))
    rect(im, 44, 2, 48, 10, bk); poly(im, [(42, 2), (50, 2), (48, 0), (44, 0)], bkl)
    ell(im, 32, 5, 37, 10, br); rect(im, 22, 6, 26, 10, bk)
    rect(im, 50, 13, 54, 20, bk); poly(im, [(54, 21), (63, 25), (54, 25)], rd)
    rect(im, 0, 21, 56, 22, rd)
    ell(im, 52, 9, 55, 12, hx("ffe08a"))
    o = outline(im)
    for x in (4, 16, 28): paste(o, outline(wheel(10, True, hx("9a2a26"))), x, 19)
    for x in (42, 50): paste(o, outline(wheel(7, True, hx("9a2a26"))), x, 22)
    line(o, [(9, 25), (33, 25)], hx("a8aeb8"))
    return o
prop("LOCO", loco(), 4, 0, 4)

def boxcar(col, kind):
    im = new(50, 26)
    c = hx(col)
    rect(im, 1, 3, 48, 19, c); rect(im, 0, 1, 49, 3, shade(c, 0.6)); rect(im, 1, 19, 48, 20, shade(c, 0.5))
    for x in range(1, 49, 4): rect(im, x, 4, x, 18, shade(c, 0.82))
    if kind == 0:
        rect(im, 19, 5, 30, 18, shade(c, 0.7)); frame(im, 19, 5, 30, 18, shade(c, 0.5))
    else:
        for x in (5, 15, 25, 35): rect(im, x, 7, x + 6, 12, hx("9fd0e0")); rect(im, x, 7, x + 6, 7, hx("d0f0ff"))
        rect(im, 1, 14, 48, 15, hx("d8a830"))
    o = outline(im)
    for x in (5, 13, 31, 39): paste(o, outline(wheel(7, True, hx("3a3440"))), x, 18)
    return o
prop("BOXCAR", boxcar("8a3a2a", 0), 4, 0, 3)
prop("PASSCAR", boxcar("3a5a3a", 1), 4, 0, 3)

# ---------------------------------------------------------------- furniture
CT, CTD, CTL = hx("9a6238"), hx("6a4024"), hx("c08850")
def counter(reg):
    im = new(16, 14 + (4 if reg else 0))
    oy = 4 if reg else 0
    rect(im, 0, oy, 15, oy + 4, CTL); rect(im, 0, oy + 4, 15, oy + 4, CTD)
    rect(im, 0, oy + 5, 15, oy + 13, CT)
    for x in (0, 5, 10, 15): rect(im, x, oy + 6, x, oy + 13, CTD)
    rect(im, 0, oy + 13, 15, oy + 13, CTD)
    if reg:
        rect(im, 4, 1, 11, 6, hx("c8a040")); rect(im, 5, 0, 10, 1, hx("3a3440")); rect(im, 5, 3, 10, 4, hx("8a6a20"))
        for x in (5, 7, 9): im.putpixel((x, 5), hx("f0f0f0"))
    return im
prop("COUNTER", counter(False), 3)
prop("REGISTER", counter(True), 3, 0, 1, "LOOT")

def teller():
    im = counter(False).copy()
    big = new(16, 24); paste(big, im, 0, 10)
    for x in range(1, 16, 3): rect(big, x, 0, x, 10, hx("d8a830"))
    rect(big, 0, 0, 15, 1, hx("d8a830")); rect(big, 0, 0, 15, 0, hx("f0d060"))
    return big
prop("TELLER", teller(), 3, 0, 1, "LOOT")

def shelf(kind):
    im = new(16, 24)
    rect(im, 0, 0, 15, 23, CTD); rect(im, 1, 1, 14, 22, hx("4a2e1c"))
    for y in (7, 14, 21): rect(im, 1, y, 14, y + 1, CT)
    r = rng_for(f"shelf{kind}")
    for row in range(3):
        y1 = 6 + row * 7
        if kind == 0:
            for x in range(2, 14, 3):
                c = hx(r.choice(["c0302a", "3a8a4a", "d8a830", "4a6ac8", "e8e4d8"]))
                rect(im, x, y1 - 3, x + 1, y1, c); im.putpixel((x, y1 - 3), lift(c, 40))
        elif kind == 1:
            for x in range(2, 14, 2):
                c = hx(r.choice(["6a9a4a", "9a5a2a", "c8c8a0", "3a6a8a"]))
                h = r.randint(3, 4)
                rect(im, x, y1 - h, x, y1, c); im.putpixel((x, y1 - h - 1 if h < 4 else y1 - h), hx("d8c8a0"))
        elif kind == 2:
            for x in range(2, 13, 5):
                line(im, [(x, y1), (x + 4, y1 - 4)], hx("6a4a2e"), 1); line(im, [(x + 2, y1 - 2), (x + 4, y1 - 4)], hx("8a8a96"), 1)
        else:
            for x in range(2, 14, 3):
                c = hx(r.choice(["e8e4d8", "9fd0e0", "c0302a", "b08ad0"]))
                rect(im, x, y1 - 2, x + 1, y1, c); im.putpixel((x, y1 - 3), hx("8a6a3a"))
    return im
for i, k in enumerate(("GOODS", "BOTTLES", "GUNS", "MEDS")):
    prop(f"SHELF_{k}", shelf(i), 3)

def table():
    im = new(16, 13)
    ell(im, 0, 0, 15, 8, CTL, CTD); ell(im, 2, 1, 13, 6, hx("c89458"))
    rect(im, 7, 8, 8, 12, CTD); rect(im, 5, 12, 10, 12, CTD)
    return outline(im)
prop("TABLE", table(), 1, 6)
def table_set():
    im = table().copy()
    rect(im, 4, 3, 5, 5, hx("9a5a2a")); rect(im, 10, 2, 11, 4, hx("6a9a4a"))
    rect(im, 7, 4, 8, 5, hx("f0f0f0")); im.putpixel((12, 6), hx("e0453a"))
    return im
prop("TABLE2", table_set(), 1, 6)
prop("STOOL", outline(ascii_img(["LLLLLL", "wwwwww", ".d..d.", ".d..d."], {"w": CT, "d": CTD, "L": CTL})))

def piano():
    im = new(26, 20)
    rect(im, 0, 0, 25, 19, hx("4a2e1c")); rect(im, 0, 0, 25, 1, hx("6a4428")); rect(im, 1, 3, 24, 9, hx("5e3a22"))
    rect(im, 1, 11, 24, 13, hx("f0ece0"))
    for x in range(2, 24, 2): im.putpixel((x, 11), hx("2a2030")); im.putpixel((x, 12), hx("2a2030") if x % 6 else hx("f0ece0"))
    rect(im, 1, 14, 24, 14, hx("2a1810")); rect(im, 3, 16, 5, 19, hx("3a2416")); rect(im, 20, 16, 22, 19, hx("3a2416"))
    rect(im, 9, 4, 16, 7, hx("ead9b0"))
    return outline(im)
prop("PIANO", piano(), 3, 0, 2)

def bed():
    im = new(28, 14)
    rect(im, 0, 2, 27, 13, CTD); rect(im, 1, 3, 26, 11, hx("ece4d0"))
    rect(im, 9, 3, 26, 11, hx("b04a3a")); rect(im, 9, 3, 26, 4, hx("d06a52")); rect(im, 9, 7, 26, 7, hx("7a2e26"))
    rect(im, 2, 4, 6, 10, hx("ffffff")); rect(im, 0, 0, 1, 13, CT); rect(im, 26, 4, 27, 13, CT)
    return outline(im)
prop("BED", bed(), 3, 0, 2, "USE")

def desk():
    im = new(26, 15)
    rect(im, 0, 2, 25, 6, CTL); rect(im, 0, 6, 25, 6, CTD); rect(im, 1, 7, 24, 14, CT)
    rect(im, 2, 8, 10, 13, CTD); rect(im, 3, 9, 9, 12, CT); rect(im, 5, 10, 7, 10, hx("d8a830"))
    rect(im, 12, 7, 24, 14, hx("3a2416"))
    rect(im, 4, 1, 10, 3, hx("ead9b0")); rect(im, 15, 0, 16, 3, hx("3a3440")); rect(im, 19, 1, 22, 3, hx("9a2a26"))
    return outline(im)
prop("DESK", desk(), 3, 0, 2)

def stove(f):
    im = new(12, 20)
    rect(im, 4, 0, 6, 8, hx("3a3440")); rect(im, 0, 8, 11, 19, hx("3a3440")); rect(im, 0, 8, 11, 9, hx("5a5466"))
    rect(im, 3, 12, 8, 16, hx("1a1420")); rect(im, 4, 13, 7, 15, hx("ff8a24") if f else hx("e0501a")); rect(im, 5, 14, 6, 15, hx("ffd84a"))
    rect(im, 1, 19, 2, 19, hx("1a1420")); rect(im, 9, 19, 10, 19, hx("1a1420"))
    return outline(im)
prop("STOVE", [stove(0), stove(1)], 3, 0, 1, "LIGHT")

def bars(door):
    im = new(16, 22)
    st, hi = hx("5a5a66"), hx("8a8a96")
    for x in range(1, 16, 3): rect(im, x, 0, x, 21, st); rect(im, x, 0, x, 2, hi)
    rect(im, 0, 0, 15, 1, st); rect(im, 0, 11, 15, 11, st); rect(im, 0, 20, 15, 21, st)
    if door: rect(im, 11, 9, 14, 13, hx("3a3440")); im.putpixel((12, 11), hx("d8a830"))
    return im
prop("BARS", bars(0), 3)
prop("CELLDOOR", bars(1), 3)

def vault(open_):
    im = new(16, 24)
    st, hi, dk = hx("6a6e7a"), hx("9aa0ae"), hx("3a3c48")
    if open_:
        rect(im, 0, 0, 15, 23, hx("120c12")); rect(im, 0, 0, 2, 23, dk); rect(im, 13, 0, 15, 23, dk)
        return im
    rect(im, 0, 0, 15, 23, st); frame(im, 0, 0, 15, 23, dk); rect(im, 1, 1, 14, 1, hi)
    ell(im, 3, 7, 12, 16, dk); ell(im, 4, 8, 11, 15, hi); ell(im, 6, 10, 9, 13, dk)
    line(im, [(7, 6), (8, 17)], hx("c8a040")); line(im, [(2, 11), (13, 12)], hx("c8a040"))
    for (x, y) in ((2, 3), (13, 3), (2, 20), (13, 20)): im.putpixel((x, y), hi)
    return im
prop("VAULT", [vault(0), vault(1)], 4)

def safe(open_):
    im = new(14, 16)
    st, hi, dk = hx("4a5466"), hx("7a8498"), hx("2a2e3a")
    rect(im, 0, 0, 13, 15, st); frame(im, 0, 0, 13, 15, dk); rect(im, 1, 1, 12, 1, hi)
    if open_:
        rect(im, 2, 3, 11, 13, hx("120c12"))
        rect(im, 3, 10, 10, 12, hx("ffd84a")); rect(im, 4, 8, 8, 9, hx("6aa84a"))
    else:
        ell(im, 4, 5, 9, 10, hi, dk); im.putpixel((6, 7), dk); im.putpixel((7, 8), dk)
        rect(im, 11, 6, 11, 9, hx("c8a040"))
    return outline(im)
prop("SAFE", [safe(0), safe(1)], 3, 0, 1, "LOOT")

prop("PEW", outline(ascii_img(["LLLLLLLLLLLLLLLL", "wwwwwwwwwwwwwwww", "wdddddddddddddww", "wwwwwwwwwwwwwwww", "d..............d"], {"w": CT, "d": CTD, "L": CTL})), 3)
def altar():
    im = new(22, 20)
    rect(im, 0, 8, 21, 19, hx("ece4d0")); rect(im, 0, 8, 21, 9, hx("ffffff")); rect(im, 0, 12, 21, 12, hx("d8a830"))
    rect(im, 10, 0, 11, 8, hx("d8a830")); rect(im, 7, 2, 14, 3, hx("d8a830"))
    for x in (3, 18): rect(im, x, 4, x, 8, hx("f0ece0")); im.putpixel((x, 3), hx("ffb030"))
    return outline(im)
prop("ALTAR", altar(), 3, 0, 2)

def chest_drawers():
    im = new(14, 16)
    rect(im, 0, 0, 13, 15, CT); rect(im, 0, 0, 13, 1, CTL)
    for y in (3, 8, 12): rect(im, 1, y, 12, y + 3, CTD); rect(im, 2, y + 1, 11, y + 2, CT); rect(im, 6, y + 1, 7, y + 1, hx("d8a830"))
    return outline(im)
prop("DRAWERS", chest_drawers(), 3, 0, 1, "LOOT")
prop("POSTER", ascii_img(["pppppp", "prrrrp", "pp..pp", "p.kk.p", "p.kk.p", "pprrpp", "pppppp"], {"p": hx("ead9b0"), "r": hx("7a2e26"), "k": hx("5a4a3a")}))
prop("BLOCK", new(1, 1), 4)
prop("BLOCKLOW", new(1, 1), 3)

# ---------------------------------------------------------------- the railroad (added after everything else so no older prop changes number)
def depot_hut():
    im = new(46, 40)
    wd, wdd, wdl = hx("b07848"), hx("7e5030"), hx("d09a68")
    roof, roofd = hx("5a4e4a"), hx("3e3634")
    rect(im, 3, 14, 42, 39, wd)
    for x in range(3, 43, 3): rect(im, x, 15, x, 39, wdd)
    rect(im, 3, 14, 42, 14, wdl)
    poly(im, [(0, 15), (45, 15), (41, 2), (4, 2)], roof)
    for y in range(5, 15, 3): rect(im, 1 + (15 - y) // 3, y, 44 - (15 - y) // 3, y, roofd)
    rect(im, 0, 14, 45, 15, hx("2a2226"))
    rect(im, 9, 17, 36, 22, hx("efe6d0")); frame(im, 9, 17, 36, 22, hx("4a3424"))
    for x in range(11, 35, 3): rect(im, x, 19, x + 1, 20, hx("2a2030"))
    rect(im, 28, 25, 35, 39, hx("4a3424")); rect(im, 29, 26, 34, 30, hx("9fd0e0")); rect(im, 29, 26, 34, 26, hx("d0f0ff"))
    rect(im, 8, 25, 17, 31, hx("9fd0e0")); frame(im, 8, 25, 17, 31, hx("4a3424")); rect(im, 12, 25, 12, 31, hx("4a3424"))
    rect(im, 5, 34, 22, 35, hx("6e4a2e")); rect(im, 6, 36, 7, 39, hx("4e3220")); rect(im, 20, 36, 21, 39, hx("4e3220"))
    return outline(im)
prop("DEPOTHUT", depot_hut(), 4, 0, 3)

def crossbuck():
    im = new(15, 26)
    rect(im, 6, 5, 8, 25, hx("6e4a2e")); rect(im, 6, 5, 6, 25, hx("8a6040"))
    for a, b in (((0, 1), (14, 10)), ((14, 1), (0, 10))):
        line(im, [a, b], hx("2a2030"), 4)
        line(im, [a, b], hx("efe6d0"), 2)
    return outline(im)
prop("CROSSBUCK", crossbuck(), 1, 2)

# ---------------------------------------------------------------- 1.13: the North's woods, the caves
def pine(h, w, seed, dark=False):
    r = rng_for(f"pine{seed}")
    im = new(w, h); p = im.load()
    g, gl, gd = (hx("2f5a3a"), hx("4a7a4a"), hx("1e3e2a")) if dark else (hx("3a6a3e"), hx("5a8a4e"), hx("264a2e"))
    trunk, trunkd = hx("6a4a30"), hx("4a3220")
    cx = w // 2
    for y in range(h - 5, h):
        for x in (cx - 1, cx): p[x, y] = trunk if x == cx - 1 else trunkd
    tiers = 4 if h > 30 else 3
    top, bot = 1, h - 5
    for t in range(tiers):
        y0 = top + (bot - top) * t // tiers - (2 if t else 0)
        y1 = top + (bot - top) * (t + 1) // tiers + 1
        for y in range(y0, min(y1, h - 4)):
            half = 1 + (y - y0) * (w // 2 - 1 - (tiers - 1 - t)) // max(1, (y1 - y0))
            for x in range(cx - half, cx + half):
                if 0 <= x < w:
                    c = gl if x < cx - half // 2 and r.random() < 0.7 else gd if x > cx + half // 3 else g
                    if y == y1 - 1 and r.random() < 0.3: continue
                    p[x, y] = c
    p[cx - 1, 0] = gl; p[cx, 0] = g
    return outline(im)
prop("PINE", pine(34, 18, 1), 1, 3)
prop("SPRUCE", pine(26, 14, 2, True), 1, 3)

prop("BUSH", shrub(hx("4e7a3e"), hx("6f9a4e"), hx("355a2e"), 7, 13, 9))

def stalagmite(seed):
    r = rng_for(f"stal{seed}")
    im = new(12, 18); p = im.load()
    s1, s2, s3 = hx("8a8494"), hx("a8a2b2"), hx("5a5464")
    for y in range(18):
        half = 1 + y * 5 // 18
        for x in range(6 - half, 6 + half):
            p[x, y] = s2 if x < 6 - half // 2 else s3 if x > 6 + half // 3 else s1
            if r.random() < 0.08: p[x, y] = s3
    return outline(im)
prop("STALAG", stalagmite(1), 1, 3)

def crystal(f):
    im = new(14, 14); p = im.load()
    c1, c2, c3 = hx("6ad8e8"), hx("b8f4ff"), hx("3a90b8")
    if f: c1, c2 = hx("8ae8f4"), hx("e0fcff")
    for (x0, h, w) in ((3, 10, 3), (7, 13, 3), (10, 8, 2)):
        for y in range(14 - h, 14):
            for x in range(x0, x0 + w):
                p[x, y] = c2 if x == x0 else c3 if x == x0 + w - 1 else c1
        p[x0 + w // 2, 14 - h - 1] = c2
    return outline(im)
prop("CRYSTAL", [crystal(0), crystal(1)], 1, 4, 1, "LIGHT")

def chest(open_):
    im = new(16, 12); p = im.load()
    wd, wdd, iron, gold = hx("8a5a32"), hx("5a3a20"), hx("3a3640"), hx("e8b22a")
    rect(im, 1, 4, 14, 11, wd)
    for x in range(1, 15, 4): rect(im, x, 4, x, 11, wdd)
    rect(im, 1, 7, 14, 7, iron)
    if open_:
        rect(im, 1, 0, 14, 3, wdd)
        rect(im, 2, 3, 13, 4, hx("1a1218"))
    else:
        rect(im, 1, 1, 14, 4, wd); rect(im, 1, 1, 14, 1, hx("a87448"))
        rect(im, 7, 5, 8, 8, gold)
    return outline(im)
prop("CHEST", [chest(0), chest(1)], 3, 0, 1, "LOOT")

def cave_mouth():
    # a black hole in the rock, propped with old timbers
    im = new(36, 30)
    rect(im, 5, 7, 30, 29, hx("0c080e"))
    for y in range(7, 13):
        for x in range(5, 31):
            if (x - 18) ** 2 / 169 + (y - 13) ** 2 / 36 > 1: im.putpixel((x, y), (0, 0, 0, 0))
    rect(im, 4, 9, 6, 29, WD); rect(im, 29, 9, 31, 29, WD); rect(im, 3, 7, 32, 9, WD)
    rect(im, 3, 7, 32, 7, WDL); rect(im, 6, 9, 6, 29, WDD); rect(im, 31, 9, 31, 29, WDD)
    return outline(im)
prop("CAVEMOUTH", cave_mouth(), 4, 0, 2)


def freight(kind):
    # a sealed freight crate: planks, iron straps, nailed lid, a shipping mark (red for blasting powder)
    im = new(12, 11)
    wd, wdd, wdl, iron = hx("a87848"), hx("6e4a2a"), hx("c89a64"), hx("4a4650")
    rect(im, 0, 1, 11, 10, wd); rect(im, 0, 1, 11, 1, wdl)
    for y in (4, 7): rect(im, 0, y, 11, y, wdd)
    rect(im, 1, 1, 1, 10, iron); rect(im, 10, 1, 10, 10, iron)
    mark = hx("c03028") if kind else hx("2a2028")
    rect(im, 4, 5, 7, 6, mark)
    if kind: im.putpixel((5, 3), mark); im.putpixel((6, 3), mark)
    rect(im, 0, 10, 11, 10, wdd)
    return outline(im)
group("FREIGHT", [freight(0), freight(1)], "bc")

def drift(size, var):
    # a wind-heaped drift across a road: a lumpy mound, lit from the north-west, blue in its lee
    import math, random
    r = random.Random(size * 31 + var * 7 + 5)
    w, h = 16 + size * 3, 6 + size * 3
    rx, ry, H = w / 2 - 1, 2.6 + size * 0.7, 2.4 + size * 2.2
    lumps = [(0.0, 0.1, 0.95, 0.72)] + [(r.uniform(-0.5, 0.5), r.uniform(-0.35, 0.2), r.uniform(0.4, 0.6), r.uniform(0.7, 1.0)) for _ in range(3)]
    def ht(gx, gy):
        s = 0
        for ox, oy, rr, hh in lumps:
            d = ((gx / rx - ox) / rr) ** 2 + ((gy / ry - oy) / rr) ** 2
            if d < 1: s = max(s, H * hh * (1 - d) ** 0.8)
        return s
    im = new(w, h); p = im.load()
    zb = [[-1e9] * w for _ in range(h)]
    L = (-0.5, 0.3, 0.81)
    cols = [hx("b4c2d8"), hx("cad6e6"), hx("dfe7f1"), hx("eef3f9"), hx("fcfdff")]
    steps = 4
    for iy in range(int(-ry * steps) - 1, int(ry * steps) + 2):
        gy = iy / steps
        for ix in range(int(-rx * steps) - 1, int(rx * steps) + 2):
            gx = ix / steps
            z = ht(gx, gy)
            if z <= 0.05: continue
            dx = (ht(gx + 0.5, gy) - ht(gx - 0.5, gy)); dy = (ht(gx, gy + 0.5) - ht(gx, gy - 0.5))
            nx, ny, nz = -dx, -dy, 1.0
            ln = math.sqrt(nx * nx + ny * ny + nz * nz)
            lit = (nx * L[0] + ny * L[1] + nz * L[2]) / ln
            k = 0 if lit < 0.3 else 1 if lit < 0.5 else 2 if lit < 0.66 else 3 if lit < 0.84 else 4
            sx = int(round(w / 2 - 0.5 + gx)); sy = int(round(h - 1 - (ry - gy) * 0.9 - z * 0.85))
            for yy in range(sy, min(h, sy + 2)):
                if 0 <= sx < w and 0 <= yy < h and gy >= zb[yy][sx]:
                    zb[yy][sx] = gy; p[sx, yy] = cols[k]
    # sparkle along the crest
    for _ in range(2 + size):
        x, y = r.randint(2, w - 3), r.randint(1, h - 3)
        if p[x, y][3] and p[x, y] in (cols[3], cols[4]): p[x, y] = hx("ffffff")
    return outline(im, hx("7d8aa2"))
group("DRIFT", [drift(s, v) for s in (1, 2, 3) for v in (0, 1)], "bc")


# ---- 1.15.0: the Grand Canyon's things
def olla(v):
    # a painted clay pot from the cliff houses: white slip, black bands, red at the neck
    im = new(10, 11); p = im.load()
    body, sh, blk, red = hx("e8dcc4"), hx("b8a88c"), hx("2a2028"), hx("b8503a")
    ell(im, 0, 3, 9, 10, body)
    for x in range(1, 9): p[x, 9] = sh
    rect(im, 3, 0, 6, 3, body); rect(im, 3, 0, 6, 0, red)
    for x in range(1, 9):
        if (x + v) % 2: p[x, 6] = blk
    rect(im, 2, 4, 7, 4, blk)
    if v: rect(im, 4, 7, 5, 8, red)
    return outline(im)
prop("POT", [olla(0), olla(1)], 1, 3, 1, "LOOT")

def ladder():
    im = new(9, 26); p = im.load()
    rail, rung = hx("8a5e3a"), hx("b08458")
    rect(im, 1, 0, 2, 25, rail); rect(im, 6, 0, 7, 25, rail)
    for y in range(2, 25, 4): rect(im, 1, y, 7, y, rung)
    return outline(im)
prop("LADDER", ladder())

def scope():
    # a brass telescope on a tripod, pointed out over the canyon
    im = new(16, 20)
    brass, bd, leg = hx("d8a830"), hx("9a7420"), hx("5e3c24")
    line(im, [(8, 9), (3, 19)], leg); line(im, [(8, 9), (13, 19)], leg); line(im, [(8, 9), (8, 19)], leg)
    rect(im, 2, 5, 13, 7, brass); rect(im, 2, 7, 13, 7, bd); rect(im, 12, 4, 15, 8, brass); rect(im, 15, 5, 15, 7, bd)
    rect(im, 0, 5, 1, 7, hx("3a3640"))
    return outline(im)
prop("SCOPE", scope(), 1, 3)

def falls(f):
    # a ribbon of white water off the lip of the rock, spray at the foot
    im = new(18, 40); p = im.load()
    r = rng_for(f"falls{f}")
    w1, w2, w3 = hx("f4fcff"), hx("a8e4f0"), hx("62c4d8")
    for y in range(0, 34):
        for x in range(4, 14):
            n = r.random()
            p[x, y] = w1 if (x + y * 2 + f * 3) % 7 < 2 else w2 if n < 0.6 else w3
    for k in range(14):
        x, y = r.randint(0, 17), r.randint(30, 39)
        p[x, y] = w1
    for x in range(2, 16):
        p[x, 34 + (x % 3)] = w1
    return im
prop("FALLS", [falls(0), falls(1)], 0, 0, 1, "FLAT")

def cairn():
    im = new(12, 13)
    s1, s2, s3 = hx("a8a090"), hx("c8c0b0"), hx("7a7468")
    ell(im, 0, 7, 11, 12, s1); ell(im, 2, 3, 9, 8, s2); ell(im, 4, 0, 8, 4, s1)
    for x, y in ((3, 10), (7, 6), (5, 2)): im.putpixel((x, y), s3)
    return outline(im)
prop("CAIRN", cairn(), 1, 3)


# ---- 1.16.0: Overland Country's things
SNOW, SNOWS, SNOWD = hx("f4f8fc"), hx("d6e2ee"), hx("b4c4d6")

def add_snow(im, seed, cap=True, dots=6):
    # snow settles on every edge that faces the sky, then a few clumps on the boughs
    r = rng_for(f"snow{seed}")
    p = im.load()
    w, h = im.size
    top = [[False] * h for _ in range(w)]
    for x in range(w):
        for y in range(h):
            if p[x, y][3] and (y == 0 or not p[x, y - 1][3]):
                top[x][y] = True
    for x in range(w):
        for y in range(h):
            if top[x][y]:
                p[x, y] = SNOW
                if cap and y + 1 < h and p[x, y + 1][3] and r.random() < 0.7: p[x, y + 1] = SNOWS
    for _ in range(dots):
        x, y = r.randint(0, w - 1), r.randint(0, h - 1)
        if p[x, y][3] and p[x, y] not in (SNOW, SNOWS): p[x, y] = SNOWS if r.random() < 0.5 else SNOW
    return im

def pine_raw(h, w, seed, dark=False):
    r = rng_for(f"pine{seed}")
    im = new(w, h); p = im.load()
    g, gl, gd = (hx("2a5038"), hx("3e6a48"), hx("1a3828")) if dark else (hx("33603e"), hx("4a7a4e"), hx("22442e"))
    trunk, trunkd = hx("6a4a30"), hx("4a3220")
    cx = w // 2
    for y in range(h - 5, h):
        for x in (cx - 1, cx): p[x, y] = trunk if x == cx - 1 else trunkd
    tiers = 4 if h > 30 else 3
    top, bot = 1, h - 5
    for t in range(tiers):
        y0 = top + (bot - top) * t // tiers - (2 if t else 0)
        y1 = top + (bot - top) * (t + 1) // tiers + 1
        for y in range(y0, min(y1, h - 4)):
            half = 1 + (y - y0) * (w // 2 - 1 - (tiers - 1 - t)) // max(1, (y1 - y0))
            for x in range(cx - half, cx + half):
                if 0 <= x < w:
                    c = gl if x < cx - half // 2 and r.random() < 0.7 else gd if x > cx + half // 3 else g
                    if y == y1 - 1 and r.random() < 0.3: continue
                    p[x, y] = c
    p[cx - 1, 0] = gl; p[cx, 0] = g
    return im

prop("SNOWPINE", outline(add_snow(pine_raw(34, 18, 11), "sp1", True, 8)), 1, 3)
prop("SNOWSPRUCE", outline(add_snow(pine_raw(26, 14, 12, True), "sp2", True, 6)), 1, 3)

def birch(seed):
    # a white-barked birch in its summer leaves
    r = rng_for(f"birch{seed}")
    im = new(16, 30); p = im.load()
    bark, barkd, mark = hx("eeeae0"), hx("c8c2b4"), hx("2a2630")
    for y in range(14, 30):
        p[7, y] = bark; p[8, y] = barkd
        if r.random() < 0.3: p[7 + r.randint(0, 1), y] = mark
    leaf, leafl, leafd = hx("8aaa48"), hx("b4cc68"), hx("5e7a34")
    for (cx, cy, rr) in ((8, 8, 7), (5, 12, 4), (11, 12, 4), (8, 3, 4)):
        for y in range(cy - rr, cy + rr + 1):
            for x in range(cx - rr, cx + rr + 1):
                if 0 <= x < 16 and 0 <= y < 30 and (x - cx) ** 2 + (y - cy) ** 2 <= rr * rr:
                    n = r.random()
                    p[x, y] = leafl if (x - cx) + (y - cy) < -rr * 0.5 and n < 0.8 else leafd if (x - cx) + (y - cy) > rr * 0.5 else leaf
                    if n < 0.06: p[x, y] = hx("d8c848")
    return outline(im)
prop("BIRCH", [birch(1), birch(2)], 1, 3)

def snow_rock(seed, w, h):
    r = rng_for(f"srock{seed}")
    im = blob(w, h, hx("8a8ea0"), hx("a8acbc"), hx("5e6274")); p = im.load()
    for x in range(w):
        for y in range(h):
            if p[x, y][3] and y < h * 0.45 + r.randint(-1, 1): p[x, y] = SNOW if y < h * 0.3 else SNOWS
    return outline(im)
prop("SNOWROCK", [snow_rock(1, 12, 9), snow_rock(2, 15, 10)], 1, 4)

def log(seed):
    im = new(26, 9); p = im.load()
    bark, barkd, barkl, endc, ring = hx("6e4a2e"), hx("4a3220"), hx("8a6040"), hx("c8a070"), hx("8a6040")
    for x in range(3, 25):
        for y in range(1, 8):
            p[x, y] = barkl if y == 2 else barkd if y >= 6 else bark
    for y in range(1, 8):
        for x in range(0, 4):
            if (x - 3) ** 2 / 9 + (y - 4) ** 2 / 12 <= 1: p[x, y] = endc
    p[2, 4] = ring; p[1, 3] = ring
    for x in range(4, 25, 3): p[x, 1] = SNOW; p[x + 1, 1] = SNOW
    for x in range(5, 24, 5): p[x, 2] = SNOWS
    return outline(im)
prop("LOG", log(1), 1, 6)

def drift(seed, w, h):
    r = rng_for(f"drift{seed}")
    im = new(w, h); p = im.load()
    for x in range(w):
        top = int(h - 1 - (h - 1) * math.sin(math.pi * (x + 0.5) / w) ** 0.8)
        for y in range(top, h):
            p[x, y] = SNOW if y < top + 2 else SNOWS if x < w * 0.6 else SNOWD
    for _ in range(3):
        x = r.randint(1, w - 2); y = r.randint(h // 2, h - 1)
        if p[x, y][3]: p[x, y] = SNOW
    return im
prop("DRIFT", [drift(1, 20, 6), drift(2, 14, 5)], 0, 0, 1, "FLAT")

def ice_spike(seed):
    r = rng_for(f"ice{seed}")
    im = new(16, 22); p = im.load()
    c1, c2, c3 = hx("a8dcf0"), hx("e4f6fc"), hx("5e9cc0")
    for (x0, hh, ww) in ((2, 12, 4), (6, 21, 4), (10, 15, 4)):
        for y in range(22 - hh, 22):
            k = (y - (22 - hh)) * ww // max(1, hh) + 1
            for x in range(x0 + (ww - k) // 2, x0 + (ww - k) // 2 + k):
                if 0 <= x < 16: p[x, y] = c2 if x == x0 + (ww - k) // 2 else c3 if x == x0 + (ww - k) // 2 + k - 1 else c1
    return outline(im)
prop("ICESPIKE", ice_spike(1), 1, 4)

def snowman():
    im = new(14, 22); p = im.load()
    ell(im, 1, 11, 12, 21, SNOW); ell(im, 3, 4, 10, 12, SNOW)
    for x in range(1, 13):
        for y in range(15, 22):
            if p[x, y][3] and x > 8: p[x, y] = SNOWS
    rect(im, 4, 0, 9, 3, hx("2a2630")); rect(im, 3, 3, 10, 3, hx("2a2630"))
    p[5, 7] = hx("2a2630"); p[8, 7] = hx("2a2630"); p[7, 9] = hx("e07830"); p[8, 9] = hx("e07830")
    rect(im, 3, 11, 10, 12, hx("b83a3a"))
    p[6, 14] = hx("2a2630"); p[6, 17] = hx("2a2630")
    line(im, [(1, 13), (-1, 9)], hx("6e4a2e")); line(im, [(12, 13), (14, 10)], hx("6e4a2e"))
    return outline(im)
prop("SNOWMAN", snowman(), 1, 4)

def woodpile():
    im = new(20, 12); p = im.load()
    endc, ring, bark = hx("c8a070"), hx("8a6040"), hx("5a3e26")
    for row, (n, y0) in enumerate(((4, 7), (3, 3), (2, 0))):
        for k in range(n):
            cx = 3 + k * 4 + row * 2
            ell(im, cx - 2, y0, cx + 2, y0 + 4, endc, bark)
            p[cx, y0 + 2] = ring
    for x in range(4, 16): 
        if p[x, 0][3]: p[x, 0] = SNOW
    return outline(im)
prop("WOODPILE", woodpile(), 1, 5)

def fish_hole():
    im = new(14, 9); p = im.load()
    ell(im, 1, 2, 12, 8, hx("e8f4fa")); ell(im, 3, 3, 10, 7, hx("1e4a64")); ell(im, 4, 4, 8, 6, hx("2e6a88"))
    line(im, [(11, 0), (8, 5)], hx("6e4a2e"))
    return im
prop("FISHHOLE", fish_hole(), 0, 0, 1, "FLAT")

def igloo():
    im = new(30, 20); p = im.load()
    for y in range(20):
        for x in range(30):
            d = ((x - 14.5) / 14.5) ** 2 + ((y - 19.5) / 19) ** 2
            if d <= 1:
                c = SNOW if (x + y) % 9 else SNOWS
                if y % 5 == 0 or (x + (y // 5) * 3) % 7 == 0: c = SNOWD
                if x > 20: c = SNOWS if c == SNOW else SNOWD
                p[x, y] = c
    rect(im, 11, 12, 18, 19, hx("1a1a24")); rect(im, 10, 11, 19, 11, SNOWD)
    return outline(im)
prop("IGLOO", igloo(), 1, 10)

def snow_shrub(seed):
    im = shrub(hx("4e6a3e"), hx("6a8a50"), hx("34502e"), 40 + seed, 13, 9)
    return add_snow(im, f"ss{seed}", False, 4)
prop("SNOWBUSH", snow_shrub(1))

def tunnel_portal(north):
    # the Overland Tunnel: a timbered arch in the rock, the way through dark beyond it, a board with the name over the top
    w, h = 52, 46
    im = new(w, h); p = im.load()
    stone, stoned, stonel = hx("8a8694"), hx("5e5a6a"), hx("a8a4b4")
    tim, timd, timl = hx("7a5232"), hx("4e3420"), hx("9a6e44")
    for y in range(8, h):
        for x in range(2, w - 2):
            p[x, y] = stoned if (x + y * 3) % 11 == 0 else stone if (x // 6 + y // 5) % 2 else stonel
    for y in range(14, h):
        for x in range(12, w - 12):
            if (x - (w - 1) / 2) ** 2 / 196 + (y - 22) ** 2 / 64 <= 1 or y >= 22:
                p[x, y] = hx("0a0810")
    for y in range(13, h): 
        for x in (10, 11, w - 12, w - 11): p[x, y] = timl if x in (10, w - 12) else timd
    for x in range(8, w - 8):
        for y in (11, 12, 13): p[x, y] = timl if y == 11 else tim if y == 12 else timd
    for x in range(2, w - 2): p[x, 8] = SNOW if north else hx("8a9a5a")
    rect(im, 7, 1, w - 8, 9, hx("c8a874")); frame(im, 7, 1, w - 8, 9, timd)
    word = "MEERWOOD" if north else "OVERLAND"
    text35(im, word, (w - text35_w(word)) // 2, 3, hx("3a2418"))
    return outline(im)
prop("TUNNEL", tunnel_portal(False), 4, 0, 3)
prop("TUNNELN", tunnel_portal(True), 4, 0, 3)

defines.append("enum { PR_NONE, " + ", ".join(f"PR_{p[0]}" for p in PROPS) + ", PR_COUNT };")
for k, v in PF.items(): defines.append(f"#define PF_{k} {v}")
extra_h.append("typedef struct { short spr; unsigned char frames, wt, col, rad, flags; } PropDef;")
extra_h.append("static const PropDef PROPDEF[PR_COUNT] = {\n  {0,0,0,0,0,0},\n" + "".join(f"  {{{b},{n},{wt},{col},{rad},{fl}}},\n" for (k, b, n, wt, col, rad, fl) in PROPS) + "};")

from art import *

BRASS = hx("d8a830")
GLASS, GLASSL = hx("6a9ab8"), hx("9fd0e0")

SNOWROOF = False   # 1.16.0: paint the roofs under Overland's snow
def snowpack(im, x0, y0, x1, y1, key, flat=False):
    # a thick white blanket: bright on top, blue in the shadow along the eave, a drift on the ridge, icicles under it
    r = rng_for("snow" + key); p = im.load()
    snow, sh, sh2, ice = hx("f4f8fc"), hx("dde6f0"), hx("bccadc"), hx("cfe8f4")
    H = max(1, y1 - y0)
    for y in range(y0, y1):
        for x in range(x0, x1):
            k = (y - y0) / H
            c = snow if k < 0.62 else sh if k < 0.86 else sh2
            if flat and (x - x0 < 2 or x1 - 1 - x < 2): c = sh
            if r.random() < 0.035: c = sh
            p[x, y] = c
    for x in range(x0, x1):
        p[x, y1 - 1] = shade(sh2, 0.82)
        if r.random() < 0.3 and y1 < im.height:
            for yy in range(y1, min(im.height, y1 + r.randint(1, 3))): p[x, yy] = ice
    for y in range(y0, y1):
        p[x0, y] = shade(p[x0, y], 0.8); p[x1 - 1, y] = shade(p[x1 - 1, y], 0.7)

def shingles(im, x0, y0, x1, y1, col, key, ridge=0.36, kind="shingle"):
    if SNOWROOF: return snowpack(im, x0, y0, x1, y1, key)
    r = rng_for(key); p = im.load()
    H = y1 - y0
    ry = y0 + int(H * ridge)
    for y in range(y0, y1):
        row = (y - y0) // 4
        for x in range(x0, x1):
            c = shade(col, 0.76) if y < ry else col
            k = (y - y0) % 4
            if kind == "shingle":
                if k == 3: c = shade(c, 0.76)
                elif (x + row * 3) % 6 == 0: c = shade(c, 0.87)
                elif k == 0: c = lift(c, 10)
            elif kind == "plank":
                if x % 5 == 0: c = shade(c, 0.74)
                elif x % 5 == 1: c = lift(c, 9)
            elif kind == "clay":
                c = lift(c, 14) if x % 4 == 0 else shade(c, 0.8) if x % 4 == 3 else c
                if k == 3: c = shade(c, 0.8)
            elif kind == "tin":
                c = lift(c, 16) if x % 3 == 0 else shade(c, 0.85) if x % 3 == 2 else c
            if r.random() < 0.05: c = lift(c, -9)
            p[x, y] = c
    for x in range(x0, x1):
        p[x, ry] = lift(col, 34); p[x, ry + 1] = lift(col, 14)
        p[x, y1 - 1] = shade(col, 0.5); p[x, y1 - 2] = shade(col, 0.66)
    for y in range(y0, y1):
        p[x0, y] = shade(p[x0, y], 0.7); p[x0 + 1, y] = shade(p[x0 + 1, y], 0.85)
        p[x1 - 1, y] = shade(p[x1 - 1, y], 0.62); p[x1 - 2, y] = shade(p[x1 - 2, y], 0.8)

def flatroof(im, x0, y0, x1, y1, col, key):
    if SNOWROOF: return snowpack(im, x0, y0, x1, y1, key, True)
    noise_fill(im, col, key, 0.08, 0.14, 5, (x0, y0, x1, y1))
    rim = lift(col, 16)
    for k in range(3):
        frame(im, x0 + k, y0 + k, x1 - 1 - k, y1 - 1, rim if k < 2 else shade(col, 0.82))
    rect(im, x0, y1 - 2, x1 - 1, y1 - 1, shade(col, 0.7))

def siding(im, x0, y0, x1, y1, side, vertical=False, rough=False, key="s"):
    p = im.load(); r = rng_for(key)
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            k = (x - x0) % 5 if vertical else (y - y0) % 4
            n = 5 if vertical else 4
            c = lift(side, 8) if k == 0 else shade(side, 0.72) if k == n - 1 else side
            if rough and r.random() < 0.08: c = shade(c, 0.85)
            p[x, y] = c
    rect(im, x0, y0, x0 + 1, y1, shade(side, 0.78)); rect(im, x1 - 1, y0, x1, y1, shade(side, 0.78))
    rect(im, x0, y1 - 1, x1, y1, shade(side, 0.58))

def stonework(im, x0, y0, x1, y1, col, key, brick=False):
    p = im.load(); r = rng_for(key)
    bh, bw = (4, 8) if brick else (6, 12)
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            row = (y - y0) // bh
            c = col
            if (y - y0) % bh == bh - 1 or (x - x0 + (bw // 2 if row % 2 else 0)) % bw == 0: c = shade(col, 0.68)
            elif (y - y0) % bh == 0: c = lift(col, 12)
            elif r.random() < 0.08: c = lift(c, -8)
            p[x, y] = c
    rect(im, x0, y1 - 1, x1, y1, shade(col, 0.55))

def door(im, cx, yb, w=12, h=18, kind="open", fr=None):
    fr = fr or hx("5e3c24")
    x0 = cx - w // 2; x1 = x0 + w - 1; y0 = yb - h + 1
    rect(im, x0 - 1, y0 - 1, x1 + 1, yb, fr)
    rect(im, x0, y0, x1, yb, hx("1e1420")); rect(im, x0, yb - 2, x1, yb, hx("4a3020"))
    if kind == "arch":
        im.putpixel((x0, y0), fr); im.putpixel((x1, y0), fr); im.putpixel((x0 - 1, y0 - 1), CLEAR if False else fr)
        rect(im, x0, y0, x0 + 1, y0, fr); rect(im, x1 - 1, y0, x1, y0, fr); im.putpixel((x0, y0 + 1), fr); im.putpixel((x1, y0 + 1), fr)
    if kind == "bat":
        for (a, b) in ((x0, x0 + w // 2 - 2), (x1 - w // 2 + 2, x1)):
            rect(im, a, y0 + 6, b, y0 + 12, hx("c89a60"))
            for yy in (y0 + 8, y0 + 10): rect(im, a, yy, b, yy, hx("8a6238"))
    if kind == "wood":
        rect(im, x0, y0, x0 + 3, yb, hx("7a5232")); rect(im, x0 + 3, y0, x0 + 3, yb, hx("4e3220")); im.putpixel((x0 + 2, y0 + 9), BRASS)
    if kind == "barn":
        for (a, b) in ((x0 - 7, x0 - 1), (x1 + 1, x1 + 7)):
            rect(im, a, y0, b, yb, hx("b85a48")); frame(im, a, y0, b, yb, hx("f0ece0"))
            line(im, [(a, y0), (b, yb)], hx("f0ece0")); line(im, [(b, y0), (a, yb)], hx("f0ece0"))
    if kind == "bank":
        rect(im, x0, y0, x1, yb, hx("4a2e1c")); rect(im, cx, y0, cx, yb, hx("2a1810"))
        for xx in (x0 + 1, cx + 1):
            frame(im, xx, y0 + 2, xx + w // 2 - 3, y0 + 8, hx("6a4428")); frame(im, xx, y0 + 10, xx + w // 2 - 3, yb - 2, hx("6a4428"))
        im.putpixel((cx - 2, y0 + 9), BRASS); im.putpixel((cx + 2, y0 + 9), BRASS)
        rect(im, cx - 2, yb - 10, cx + 1, yb, hx("1e1420"))

WINCOLS = set()   # 1.16.0: which front-wall columns got a window, so the game can see through them
def window(im, cx, y0, w=10, h=10, fr=None, curtain=None, bars=False):
    WINCOLS.add(cx // 16)
    fr = fr or hx("5e3c24")
    x0 = cx - w // 2
    rect(im, x0, y0, x0 + w - 1, y0 + h - 1, fr)
    rect(im, x0 + 1, y0 + 1, x0 + w - 2, y0 + h - 2, GLASS); rect(im, x0 + 1, y0 + 1, x0 + w - 2, y0 + 2, GLASSL)
    line(im, [(x0 + 2, y0 + h - 3), (x0 + 4, y0 + h - 5)], hx("d0f0ff"))
    rect(im, cx, y0 + 1, cx, y0 + h - 2, fr); rect(im, x0 + 1, y0 + h // 2, x0 + w - 2, y0 + h // 2, fr)
    rect(im, x0 - 1, y0 + h, x0 + w, y0 + h, lift(fr, 44))
    if curtain:
        rect(im, x0 + 1, y0 + 1, x0 + 2, y0 + h - 2, curtain); rect(im, x0 + w - 3, y0 + 1, x0 + w - 2, y0 + h - 2, curtain)
    if bars:
        for x in range(x0 + 2, x0 + w - 1, 2): rect(im, x, y0 + 1, x, y0 + h - 2, hx("3a3440"))

def signboard(im, cx, y0, txt, bg, fg, bd, maxw):
    lines = [txt]
    if text35_w(txt) + 6 > maxw and " " in txt:
        a, b = txt.rsplit(" ", 1) if txt.count(" ") == 1 else txt.split(" ", 1)
        lines = [a, b]
    w = max(text35_w(l) for l in lines) + 6
    hgt = 3 + 6 * len(lines)
    x0 = cx - w // 2
    y0 -= (len(lines) - 1) * 6
    rect(im, x0, y0, x0 + w - 1, y0 + hgt - 1, bd); rect(im, x0 + 1, y0 + 1, x0 + w - 2, y0 + hgt - 2, bg)
    for i, l in enumerate(lines):
        text35(im, l, cx - text35_w(l) // 2, y0 + 2 + i * 6, fg)

def roof_sprite(b):
    rows = b["rows"]; W, H = len(rows[0]), len(rows)
    doors = [i for i, ch in enumerate(rows[-1]) if ch == "D"]
    dcx = (doors[0] * 16 + doors[-1] * 16 + 16) // 2
    st = b["style"]; sign = b.get("sign")
    top = 40 if st == "church" else 16 if st in ("bank", "barn") else 10
    FH = 28 if st in ("house", "shack") else 32
    w, h = W * 16, H * 16 + top
    im = new(w, h)
    fy = h - FH
    yb = h - 1
    rc = hx(b.get("roof", "7a4a36")); sc = hx(b.get("side", "b08a5c")); tr = hx(b.get("trim", "ece0c4"))
    key = b["key"]
    wins = [i for i in range(1, W - 1) if all(abs(i - d) >= 2 for d in doors) and (i - doors[0]) % 2 == 0]
    if st in ("front", "house", "shack", "station", "barn", "garage"):
        kind = "plank" if st in ("shack", "barn") else "tin" if st == "garage" else "shingle"
        shingles(im, 0, top - 10 if st != "church" else 0, w, fy, rc, key, 0.36, kind)
        if top > 10: pass
    if st == "front":
        siding(im, 0, fy, w - 1, yb, sc, key=key)
        px0, px1 = 5, w - 6
        siding(im, px0, fy - 8, px1, fy + 2, sc, key=key + "p")
        cx0, cx1 = w // 2 - max(24, w // 4), w // 2 + max(24, w // 4)
        siding(im, cx0, fy - 13, cx1, fy - 6, sc, key=key + "q")
        for (a, c, y) in ((px0, px1, fy - 8), (cx0, cx1, fy - 13)):
            rect(im, a, y, c, y + 1, tr); rect(im, a, y + 2, c, y + 2, shade(sc, 0.6))
        rect(im, 0, fy + 3, w - 1, fy + 3, shade(sc, 0.6))
        if sign: signboard(im, w // 2, fy - 9, sign, hx(b.get("sbg", "ece0c4")), hx(b.get("sfg", "3a2416")), hx("3a2416"), w - 14)
        rect(im, w - 15, top - 7, w - 12, top + 2, hx("3a3440")); rect(im, w - 16, top - 8, w - 11, top - 7, hx("2a2430"))
        if b.get("awning"):
            a1, a2 = hx(b["awning"]), hx("f0ece0")
            for x in range(3, w - 3):
                c = a1 if (x // 4) % 2 else a2
                rect(im, x, yb - 23, x, yb - 20, c)
                im.putpixel((x, yb - 19), shade(c, 0.7) if (x // 2) % 2 else c)
            rect(im, 3, yb - 24, w - 4, yb - 24, shade(a1, 0.6))
        for i in wins: window(im, i * 16 + 8, yb - 16)
        door(im, dcx, yb, 12 + (len(doors) - 1) * 16, 18, b.get("door", "open"))
    elif st == "barn":
        siding(im, 0, fy, w - 1, yb, sc, True, key=key)
        poly(im, [(1, fy), (w // 2 - 1, fy - 15), (w // 2, fy - 15), (w - 2, fy)], sc)
        p = im.load()
        for y in range(fy - 15, fy):
            for x in range(w):
                if p[x, y] == sc and x % 5 == 0: p[x, y] = shade(sc, 0.74)
        line(im, [(1, fy), (w // 2 - 1, fy - 15)], tr); line(im, [(w - 2, fy), (w // 2, fy - 15)], tr)
        rect(im, 0, fy, w - 1, fy + 1, tr)
        rect(im, w // 2 - 5, fy - 10, w // 2 + 4, fy - 3, hx("1e1420")); frame(im, w // 2 - 6, fy - 11, w // 2 + 5, fy - 2, tr)
        if sign: signboard(im, w // 2, fy + 3, sign, tr, hx("7a2018"), hx("3a2416"), w - 14)
        door(im, dcx, yb, 26, 18, "barn", tr)
    elif st in ("house", "shack"):
        siding(im, 0, fy, w - 1, yb, sc, st == "shack", st == "shack", key)
        rect(im, 0, fy, w - 1, fy + 1, tr if st == "house" else shade(sc, 0.7))
        if st == "house":
            rect(im, w - 19, top - 8, w - 12, top + 3, hx("9a4a3a")); rect(im, w - 20, top - 9, w - 11, top - 8, hx("5e2c26"))
            for y in range(top - 6, top + 3, 3): rect(im, w - 19, y, w - 12, y, hx("6e3428"))
            for i in wins: window(im, i * 16 + 8, yb - 15, 10, 10, None, hx(b.get("curtain", "c0302a")))
            door(im, dcx, yb, 12, 17, "wood")
        else:
            r = rng_for(key + "patch")
            for _ in range(4):
                x, y = r.randint(4, w - 14), r.randint(top - 6, fy - 8)
                rect(im, x, y, x + r.randint(5, 9), y + r.randint(3, 5), lift(rc, r.choice([-22, 18])))
            rect(im, 9, top - 9, 11, top + 1, hx("3a3440")); rect(im, 8, top - 10, 13, top - 9, hx("2a2430"))
            for i in wins[:1]: window(im, i * 16 + 8, yb - 14, 8, 8)
            door(im, dcx, yb, 11, 16, "open")
    elif st == "station":
        siding(im, 0, fy, w - 1, yb, sc, key=key)
        rect(im, 0, fy, w - 1, fy + 2, hx("5e3c24")); rect(im, 0, yb - 7, w - 1, yb - 6, hx("5e3c24"))
        if sign: signboard(im, w // 2, fy - 8, sign, hx("f0ece0"), hx("1e1420"), hx("1e1420"), w - 14)
        for i in wins: window(im, i * 16 + 8, yb - 18, 10, 9, None, None, i < doors[0])
        ell(im, dcx - 3, fy + 4, dcx + 3, fy + 10, hx("f0ece0"), hx("3a2416")); line(im, [(dcx, fy + 7), (dcx, fy + 5)], hx("1e1420")); line(im, [(dcx, fy + 7), (dcx + 2, fy + 7)], hx("1e1420"))
        door(im, dcx, yb, 26, 17, "open")
    elif st == "garage":
        stonework(im, 0, fy, w - 1, yb, sc, key, True)
        rect(im, 0, fy, w - 1, fy + 2, hx("3a3440"))
        if sign: signboard(im, w // 2, fy - 8, sign, hx("1e1420"), hx("f0ece0"), hx("f0ece0"), w - 10)
        for i in wins: window(im, i * 16 + 8, yb - 17, 10, 9, hx("3a3440"))
        door(im, dcx, yb, 26, 19, "open", hx("3a3440"))
        ell(im, dcx - 9, yb - 9, dcx - 3, yb - 3, None, hx("5a5a66")); rect(im, dcx + 3, yb - 6, dcx + 8, yb - 3, hx("5a3a26"))
    elif st in ("adobe", "church"):
        ac = sc
        if b.get("clay"): shingles(im, 0, top - 10 if st == "adobe" else 30, w, fy, hx("b9653f"), key, 0.36, "clay")
        else: flatroof(im, 0, top - 10, w, fy + 1, lift(ac, -10), key)
        p = im.load()
        for y in range(fy, yb + 1):
            for x in range(w):
                t = (y - fy) / FH
                p[x, y] = lift(ac, int(10 - 22 * t))
        noise = rng_for(key + "ad")
        for _ in range(w // 3):
            x, y = noise.randint(1, w - 2), noise.randint(fy + 1, yb - 1)
            p[x, y] = shade(p[x, y], 0.93)
        rect(im, 0, fy, w - 1, fy + 1, lift(ac, 24)); rect(im, 0, yb - 1, w - 1, yb, shade(ac, 0.62))
        for x in range(5, w - 4, 9):
            rect(im, x, fy + 3, x + 1, fy + 4, hx("5e3c24")); rect(im, x, fy + 5, x + 1, fy + 5, shade(ac, 0.7))
        if st == "church":
            tx0, tx1 = w // 2 - 15, w // 2 + 14
            for y in range(8, fy + 1):
                for x in range(tx0, tx1 + 1): p[x, y] = lift(ac, 6) if x < tx0 + 3 else shade(ac, 0.86) if x > tx1 - 3 else ac
            rect(im, tx0 - 2, 8, tx1 + 2, 10, lift(ac, 24)); rect(im, tx0 - 2, 11, tx1 + 2, 11, shade(ac, 0.7))
            rect(im, w // 2 - 6, 14, w // 2 + 5, 28, hx("1e1420")); rect(im, w // 2 - 6, 14, w // 2 - 5, 14, ac); rect(im, w // 2 + 4, 14, w // 2 + 5, 14, ac)
            rect(im, w // 2 - 3, 18, w // 2 + 2, 24, BRASS); rect(im, w // 2 - 4, 24, w // 2 + 3, 25, hx("9a7420")); im.putpixel((w // 2, 26), hx("3a3440"))
            rect(im, w // 2 - 1, 0, w // 2, 8, hx("6e4a2e")); rect(im, w // 2 - 4, 2, w // 2 + 3, 3, hx("6e4a2e"))
            ell(im, w // 2 - 5, fy + 8 - 22, w // 2 + 4, fy + 8 - 13, hx("6a9ab8"), hx("5e3c24"))
            door(im, dcx, yb, 14, 20, "arch", hx("5e3c24"))
            rect(im, dcx - 7, yb - 19, dcx - 1, yb, hx("7a5232")); rect(im, dcx - 1, yb - 19, dcx - 1, yb, hx("4e3220"))
        else:
            if sign:
                text35(im, sign, w // 2 - text35_w(sign) // 2, fy + 7, hx(b.get("sfg", "8a2e26")))
            for i in wins: window(im, i * 16 + 8, yb - 14, 8, 8, hx("3aa0a0"))
            door(im, dcx, yb, 12 + (len(doors) - 1) * 16, 17, b.get("door", "arch"))
            for dx_ in (-9, 8):
                rect(im, dcx + dx_, yb - 14, dcx + dx_ + 1, yb - 8, hx("c0302a")); im.putpixel((dcx + dx_, yb - 15), hx("3a6a3a"))
        im.putpixel((0, fy), CLEAR) if b.get("clay") else None
    elif st in ("bank", "stone"):
        flatroof(im, 0, top - 10 if st == "stone" else 6, w, fy + 1, hx(b.get("roof", "7e7a86")), key)
        stonework(im, 0, fy, w - 1, yb, sc, key)
        rect(im, 0, fy, w - 1, fy + 9, lift(sc, 18)); rect(im, 0, fy + 10, w - 1, fy + 10, shade(sc, 0.6)); rect(im, 0, fy, w - 1, fy, lift(sc, 40))
        if st == "bank":
            poly(im, [(w // 2 - 34, fy), (w // 2 - 1, fy - 13), (w // 2, fy - 13), (w // 2 + 33, fy)], lift(sc, 10))
            line(im, [(w // 2 - 34, fy), (w // 2 - 1, fy - 13)], lift(sc, 44)); line(im, [(w // 2 + 33, fy), (w // 2, fy - 13)], shade(sc, 0.7))
            ell(im, w // 2 - 4, fy - 9, w // 2 + 3, fy - 2, BRASS, hx("9a7420")); text35(im, "$", w // 2 - 1, fy - 8, hx("5a3a10"))
            for x in (4, dcx - 16, dcx + 13, w - 8):
                rect(im, x, fy + 11, x + 3, yb - 2, lift(sc, 34)); rect(im, x + 3, fy + 11, x + 3, yb - 2, shade(sc, 0.74))
                rect(im, x - 1, fy + 11, x + 4, fy + 12, lift(sc, 44)); rect(im, x - 1, yb - 2, x + 4, yb - 1, lift(sc, 20))
            if sign:
                tw = text35_w(sign, 1)
                text35(im, sign, w // 2 - tw // 2, fy + 3, hx("3a3440"))
            for i in wins: window(im, i * 16 + 8, yb - 16, 10, 11, hx("3a3440"), None, True)
            door(im, dcx, yb, 14, 18, "bank", hx("3a3440"))
        else:
            if sign: signboard(im, w // 2, fy + 1, sign, hx("2f3a5a"), hx("f0d060"), hx("1e1420"), w - 12)
            for i in wins: window(im, i * 16 + 8, yb - 15, 10, 9, hx("3a3440"), None, True)
            door(im, dcx, yb, 12, 17, "wood", hx("3a3440"))
    o = outline(im)
    return o, 1, h + 1

def B(key, style, sign, rows, **kw):
    d = dict(key=key, style=style, sign=sign, rows=rows); d.update(kw); return d

SALOON_R = ["###########", "#uuuuuu.p_#", "#..K......#", "#ccccrc.N.#", "#.o.o...t.#", "#.t..N..o.#", "#.o....y..#", "#####D#####"]
STORE_R = ["########", "#sss.ss#", "#..K...#", "#crcc.x#", "#.....q#", "#x.....#", "###D####"]
GUN_R = ["########", "#ggg.gg#", "#..K...#", "#ccrc.v#", "#......#", "#x....q#", "####D###"]
SHERIFF_R = ["#########", "#J.Bg.K.#", "#..C.d_.#", "#BBB....#", "#......f#", "#.......#", "####D####"]
BANK_R = ["##########", "#.K..#SS.#", "#....#...#", "#TTcT#V###", "#........#", "#.G....G.#", "#........#", "####D#####"]
HOUSEA_R = ["######", "#b_.w#", "#...f#", "#N.t.#", "##D###"]
HOUSEB_R = ["#######", "#w.b_.#", "#....f#", "#t.N..#", "#o...x#", "###D###"]
BUILDINGS = [
    B("SHERIFF", "front", "SHERIFF", SHERIFF_R, roof="6a4a3a", side="a08058", sbg="2f3a5a", sfg="f0d060", door="wood", wall=1, floor=9),
    B("MARSHAL", "stone", "U.S. MARSHAL", SHERIFF_R, side="a8a4ac", wall=3, floor=11),
    B("SALOON", "front", "SALOON", SALOON_R, roof="7a3a30", side="b8904a", sbg="7a2018", sfg="f0d060", door="bat", awning="b0302a", wall=1, floor=9),
    B("CANTINA", "adobe", "CANTINA", SALOON_R, side="e2c8a0", clay=1, door="open", wall=2, floor=12),
    B("STORE", "front", "GENERAL STORE", STORE_R, roof="5a5a66", side="c0a070", awning="3a6a9a", wall=1, floor=9),
    B("TIENDA", "adobe", "TIENDA", STORE_R, side="e8d0a8", wall=2, floor=12),
    B("GUNSMITH", "front", "GUNSMITH", GUN_R, roof="4a3a32", side="8a6a4a", sbg="1e1420", sfg="f0ece0", wall=1, floor=9),
    B("BANK", "bank", "BANK", BANK_R, side="b8b4bc", wall=3, floor=11),
    B("DOCTOR", "front", "DOCTOR", ["#######", "#mm.b_#", "#.K...#", "#cc...#", "#.....#", "###D###"], roof="6a6a70", side="e0dcd0", sbg="f0ece0", sfg="b0302a", door="wood", wall=1, floor=9),
    B("STABLE", "barn", "LIVERY", ["##########", "#h.Fh.Fh.#", "#..F..F..#", "#........#", "#K.....qx#", "#........#", "####DD####"], roof="6a3a30", side="a8463a", trim="f0ece0", wall=1, floor=10),
    B("HOUSEA", "house", None, HOUSEA_R, roof="6a4a3a", side="b8a078", wall=1, floor=9),
    B("HOUSEB", "house", None, HOUSEB_R, roof="5a5a66", side="9ab0b8", curtain="e8c84a", wall=1, floor=9),
    B("HOUSEC", "house", None, HOUSEA_R, roof="7a3a30", side="d8c8a0", curtain="3a6a9a", wall=1, floor=9),
    B("ADOBEA", "adobe", None, HOUSEA_R, side="e2c8a0", wall=2, floor=12),
    B("ADOBEB", "adobe", None, HOUSEB_R, side="d8b890", clay=1, wall=2, floor=12),
    B("DEPOT", "front", "STAGE LINE", ["#######", "#s..d_#", "#.K...#", "#ccrc.#", "#.....#", "###D###"], roof="5a4a3a", side="c8b888", sbg="2a4a2a", sfg="f0d060", wall=1, floor=9),
    B("CHURCH", "church", None, ["#########", "#...a_..#", "#.......#", "#.......#", "#.ee.ee.#", "#.......#", "#.ee.ee.#", "#.......#", "#.ee.ee.#", "####D####"], side="ecdcc0", clay=1, wall=2, floor=12),
    B("GARAGE", "garage", "MOTOR WORKS", ["##########", "#v.x.....#", "#........#", "#K.......#", "#cc......#", "#.......q#", "####DD####"], roof="8a8e9a", side="9a4a3a", wall=3, floor=11),
    B("PAWN", "front", "TRADING POST", ["#######", "#sgs.w#", "#..K..#", "#crc..#", "#....x#", "###D###"], roof="4a4450", side="7a6a5a", sbg="3a3040", sfg="c8a040", wall=1, floor=9),
    B("CABIN", "shack", None, ["######", "#b_.l#", "#...f#", "#G.x.#", "##D###"], roof="6a5a4a", side="8a6a48", wall=4, floor=10),
    B("STATION", "station", "COPPERHEAD", ["############", "#s..d_...xx#", "#.K........#", "#ccrc..o.o.#", "#..........#", "#####DD#####"], roof="4a5a4a", side="d8c088", wall=1, floor=10),
    B("BARRACKS", "stone", "BARRACKS", ["#########", "#b_.b_.g#", "#.......#", "#b_.t..x#", "#....L..#", "####D####"], side="a8a4ac", wall=3, floor=11),
    B("HOTEL", "front", "HOTEL", ["#########", "#b_.b_.w#", "#.......#", "#K..t.b_#", "#cr.o...#", "#.......#", "####D####"], roof="5a3a4a", side="c8a0a0", sbg="f0ece0", sfg="5a2a4a", door="wood", awning="7a3a6a", wall=1, floor=9),
    B("BIGBANK", "bank", "FIRST NATIONAL", ["############", "#.K.K.#SSS.#", "#.....#....#", "#TTcTT#S..S#", "#.....##V###", "#..........#", "#.G..G...G.#", "#..........#", "#####D######"], side="c8c0b0", wall=3, floor=11),
    B("TAILOR", "front", "TAILOR", ["#######", "#ss.Mw#", "#..K..#", "#crc.M#", "#.....#", "###D###"], roof="3a5a5a", side="d8c8a8", sbg="f0ece0", sfg="2a5a5a", door="wood", awning="2a8a7a", wall=1, floor=9),
    B("SASTRE", "adobe", "SASTRE", ["#######", "#ss.Mw#", "#..K..#", "#crc.M#", "#.....#", "###D###"], side="e6d2ac", wall=2, floor=12),
    B("ARMORY", "front", "ARMORER", ["########", "#gU.U.v#", "#..K...#", "#ccrc.f#", "#......#", "#x....q#", "####D###"], roof="3a3a42", side="7a6a5a", sbg="1e1420", sfg="d8a830", wall=1, floor=9),
    B("ARMERIA", "adobe", "ARMERIA", ["########", "#gU.U.v#", "#..K...#", "#ccrc.f#", "#......#", "#x....q#", "####D###"], side="dcc49c", clay=1, wall=2, floor=12),
]
ROOFIMG = []
BLDWIN = []
for b in BUILDINGS:
    WINCOLS.clear()
    im, px, py = roof_sprite(b)
    add(f"ROOF_{b['key']}", im, px, py)
    ROOFIMG.append((b, im, px, py))
    BLDWIN.append(sum(1 << c for c in WINCOLS if 0 < c < 15))
extra_h.append("static const unsigned short BLDWIN[] = {" + ",".join(str(m) for m in BLDWIN) + "};   // the front-wall columns with a window in them")
groups["ROOF"] = (len(sprites) - len(BUILDINGS), len(BUILDINGS))

# 1.16.0: the same buildings with Overland's snow on their roofs, painted over again with the roof painters switched to snow
SNOWROOF = True
for b, im, px, py in ROOFIMG:
    im2, px2, py2 = roof_sprite(b)
    add(f"ROOFS_{b['key']}", im2, px2, py2)
SNOWROOF = False
groups["ROOFS"] = (len(sprites) - len(BUILDINGS), len(BUILDINGS))
defines.append("enum { " + ", ".join(f"BK_{b['key']}" for b in BUILDINGS) + ", BK_COUNT };")
extra_h.append("typedef struct { const char *name; unsigned char w, h, wall, floor; const char *rows[12]; } BldDef;")
extra_h.append("static const BldDef BLD[BK_COUNT] = {\n" + "".join(
    f'  {{"{b["sign"] or ""}", {len(b["rows"][0])}, {len(b["rows"])}, {b["wall"]}, {b["floor"]}, {{' + ",".join(f'"{r}"' for r in b["rows"]) + "}},\n" for b in BUILDINGS) + "};")

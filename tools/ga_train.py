from art import *
from ga_tiles import rail_tile
from ga_props import wheel

BK, BKL, BKD = hx("2e2a36"), hx("4a4656"), hx("1e1a24")
RD, RDD = hx("9a2a26"), hx("6a1c1a")
BR = hx("d8a830")
GLASS, GLASSL = hx("9fd0e0"), hx("d0f0ff")
IRON = hx("3a3440")

# straight track running north-south
group("RAILV", [rail_tile(v).transpose(Image.TRANSPOSE) for v in range(2)], 0, 0)


def under(im, y0, w):
    rect(im, 0, y0, w - 1, y0 + 3, IRON)
    for x0 in (0, w - 4):
        rect(im, x0, y0 + 1, x0 + 3, y0 + 4, hx("241e2c"))
        rect(im, x0 + 1, y0 + 1, x0 + 2, y0 + 1, hx("5a5466"))
    rect(im, w // 2 - 2, y0 - 1, w // 2 + 1, y0 + 2, hx("5a5466"))


def car_v(kind):
    # a car running north or south: its roof, then the end that faces you
    w, L, fh = 20, 50, 16
    im = new(w, L + fh)
    if kind == 0:     # boxcar
        c = hx("8a3a2a")
        rect(im, 0, 0, w - 1, L - 1, shade(c, 0.72))
        for y in range(2, L, 5): rect(im, 1, y, w - 2, y, shade(c, 0.6))
        rect(im, 8, 0, 11, L - 1, hx("6e4a2e"))
        for y in range(0, L, 2): rect(im, 8, y, 11, y, hx("5a3c26"))
        rect(im, 8, 0, 8, L - 1, hx("8a6040"))
        rect(im, 0, 0, 0, L - 1, shade(c, 0.5)); rect(im, w - 1, 0, w - 1, L - 1, shade(c, 0.5))
        rect(im, 0, L, w - 1, L + fh - 1, c)
        for x in range(2, w, 3): rect(im, x, L + 1, x, L + fh - 5, shade(c, 0.84))
        rect(im, 0, L, w - 1, L, lift(c, 24))
        for y in range(L + 2, L + fh - 5, 3): rect(im, 2, y, 4, y, hx("c8b8a0"))
        rect(im, 2, L + 1, 2, L + fh - 5, hx("a89880")); rect(im, 4, L + 1, 4, L + fh - 5, hx("a89880"))
    elif kind == 1:   # passenger car
        c = hx("3a5a3a")
        rect(im, 0, 0, w - 1, L - 1, hx("3a3a40"))
        rect(im, 0, 0, 0, L - 1, hx("2a2a30")); rect(im, w - 1, 0, w - 1, L - 1, hx("2a2a30"))
        rect(im, 5, 1, 14, L - 2, hx("4e4e56"))
        rect(im, 5, 1, 5, L - 2, hx("62626c"))
        for y in range(4, L - 4, 6):
            rect(im, 5, y, 5, y + 2, GLASS); rect(im, 14, y, 14, y + 2, GLASS)
        rect(im, 0, L, w - 1, L + fh - 1, c)
        rect(im, 0, L, w - 1, L, lift(c, 24))
        rect(im, 7, L + 2, 12, L + fh - 5, hx("4a3424"))
        rect(im, 8, L + 3, 11, L + 6, GLASS); rect(im, 8, L + 3, 11, L + 3, GLASSL)
        rect(im, 0, L + fh - 7, w - 1, L + fh - 7, BR)
        for x in (1, 4, 15, 18): rect(im, x, L + fh - 9, x, L + fh - 7, BR)
    else:             # express car: the one with the strongbox in it
        c = hx("2e3a30")
        rect(im, 0, 0, w - 1, L - 1, hx("2a2226"))
        for y in range(3, L, 6): rect(im, 1, y, w - 2, y, hx("1e181c"))
        rect(im, 0, 0, 0, L - 1, hx("1a1418")); rect(im, w - 1, 0, w - 1, L - 1, hx("1a1418"))
        rect(im, 0, L, w - 1, L + fh - 1, c)
        rect(im, 0, L, w - 1, L, lift(c, 24))
        rect(im, 0, L + 3, w - 1, L + 3, BR); rect(im, 0, L + fh - 7, w - 1, L + fh - 7, BR)
        rect(im, 7, L + 5, 12, L + 8, hx("1a1420"))
        for x in (8, 10, 12): rect(im, x, L + 5, x, L + 8, hx("8a8a96"))
    under(im, L + fh - 4, w)
    return outline(im)


def loco_v(south):
    # the engine running toward you (smokebox, lamp and cowcatcher at the bottom) or away (the back of the cab)
    w, L, fh = 22, 64, 18
    im = new(w, L + fh)
    def boiler(y0, y1):
        cols = [BKD, BKD, BK, BK, BKL, hx("6a6676"), hx("6a6676"), BKL, BK, BK, BKD, BKD]
        for i, c in enumerate(cols): rect(im, 5 + i, y0, 5 + i, y1, c)
        rect(im, 1, y0, 4, y1, RD); rect(im, 17, y0, 20, y1, RD)
        rect(im, 1, y0, 1, y1, RDD); rect(im, 20, y0, 20, y1, RDD)
        for y in range(y0 + 3, y1, 7): rect(im, 5, y, 16, y, BKD)
    def stack(y):
        ell(im, 6, y, 15, y + 8, BK); ell(im, 7, y + 1, 14, y + 7, BKL); ell(im, 8, y + 2, 13, y + 6, hx("120e16"))
    def dome(y, c, s):
        ell(im, 11 - s, y, 10 + s, y + 2 * s - 1, c); rect(im, 10, y + 1, 10, y + s - 1, lift(c, 40))
    if south:
        rect(im, 0, 0, w - 1, 15, BKD); rect(im, 1, 1, w - 2, 14, BK); rect(im, 0, 15, w - 1, 15, BKL)
        rect(im, 7, 4, 14, 9, BKL)
        boiler(16, L - 1)
        dome(26, BR, 4); dome(38, RD, 3); stack(50)
        rect(im, 8, L - 4, 13, L - 1, BK); rect(im, 9, L - 3, 12, L - 2, hx("ffe08a"))
        ell(im, 3, L, 18, L + 12, hx("3a3640")); ell(im, 5, L + 2, 16, L + 11, hx("4e4a58"))
        rect(im, 10, L + 6, 11, L + 7, BR)
        rect(im, 1, L, 3, L + 2, RD); rect(im, 18, L, 20, L + 2, RD)
        rect(im, 0, L + 11, w - 1, L + 13, RD); rect(im, 0, L + 11, w - 1, L + 11, lift(RD, 30))
        poly(im, [(1, L + 14), (20, L + 14), (14, L + 17), (7, L + 17)], RDD)
        for x in range(3, 19, 3): rect(im, x, L + 14, x, L + 16 - (1 if x < 6 or x > 15 else 0), hx("b84a3a"))
    else:
        poly(im, [(5, 6), (16, 6), (13, 1), (8, 1)], RDD)
        rect(im, 1, 5, 20, 7, RD)
        boiler(8, 47)
        stack(10); dome(24, BR, 4); dome(34, RD, 3)
        rect(im, 0, 48, w - 1, L - 1, BKD); rect(im, 1, 49, w - 2, L - 2, BK); rect(im, 0, 48, w - 1, 48, BKL)
        rect(im, 7, 52, 14, 58, BKL)
        rect(im, 0, L, w - 1, L + fh - 1, RD); rect(im, 0, L, w - 1, L, lift(RD, 30))
        rect(im, 2, L + 3, 6, L + 7, GLASS); rect(im, 15, L + 3, 19, L + 7, GLASS)
        rect(im, 2, L + 3, 6, L + 3, GLASSL); rect(im, 15, L + 3, 19, L + 3, GLASSL)
        rect(im, 8, L + 2, 13, L + fh - 5, hx("1a1420"))
        rect(im, 9, L + 4, 12, L + 7, hx("3a2a1a"))
    under(im, L + fh - 4, w)
    return outline(im)


def express_h():
    # side view of the express car, same size as the boxcar
    im = new(50, 26)
    c = hx("2e3a30")
    rect(im, 1, 3, 48, 19, c); rect(im, 0, 1, 49, 3, hx("2a2226")); rect(im, 1, 19, 48, 20, shade(c, 0.5))
    rect(im, 1, 5, 48, 5, BR); rect(im, 1, 16, 48, 16, BR)
    rect(im, 18, 6, 31, 15, shade(c, 0.75)); frame(im, 18, 6, 31, 15, shade(c, 0.5))
    for x in (6, 40):
        rect(im, x, 8, x + 4, 11, hx("1a1420"))
        for xx in range(x + 1, x + 5, 2): rect(im, xx, 8, xx, 11, hx("8a8a96"))
    o = outline(im)
    for x in (5, 13, 31, 39): paste(o, outline(wheel(7, True, hx("3a3440"))), x, 18)
    return o


group("TRAINV", [loco_v(True), loco_v(False), car_v(0), car_v(1), car_v(2)], "bc")
group("TRAINX", [express_h()], "bc")


def portal():
    # a cut-stone tunnel mouth set into a south-facing cliff
    W_, H_ = 64, 58
    im = new(W_, H_)
    r = rng_for("portal")
    st, std, stl, mort = hx("a89880"), hx("7a6a58"), hx("c8b8a0"), hx("5e5040")
    rect(im, 4, 8, W_ - 5, H_ - 1, mort)
    y = 8
    row = 0
    while y < H_:
        h = 5 if row % 2 == 0 else 4
        x = -(row % 2) * 4
        while x < W_:
            bw = r.choice([7, 8, 9])
            x0, x1 = max(4, x + 1), min(W_ - 5, x + bw - 1)
            if x1 > x0:
                cc = lift(st, r.choice([-10, -4, 0, 6]))
                rect(im, x0, y + 1, x1, min(H_ - 1, y + h - 1), cc)
                rect(im, x0, y + 1, x1, y + 1, lift(cc, 18))
            x += bw
        y += h; row += 1
    rect(im, 2, 5, W_ - 3, 9, std); rect(im, 2, 5, W_ - 3, 5, stl); rect(im, 2, 9, W_ - 3, 9, hx("4e4234"))
    cx, top, bot, hw = 32, 22, H_ - 1, 15
    # voussoirs round the arch
    for a in range(0, 181, 12):
        ang = math.radians(a)
        for rr in range(hw + 1, hw + 5):
            px_, py_ = cx + math.cos(ang) * rr, top + hw - math.sin(ang) * rr
            if 0 <= px_ < W_ and 0 <= py_ < H_: im.putpixel((int(px_), int(py_)), std if (a // 12) % 2 else hx("8e7e6a"))
    for yy in range(top + hw, bot + 1):
        for xx in (cx - hw - 4, cx - hw - 3, cx - hw - 2, cx - hw - 1, cx + hw, cx + hw + 1, cx + hw + 2, cx + hw + 3):
            im.putpixel((xx, yy), std if (yy // 4) % 2 else hx("8e7e6a"))
    # the dark inside
    for yy in range(top, bot + 1):
        t = (yy - top) / (bot - top)
        c = mix(hx("06040a"), hx("3a2418"), t ** 2.2)
        for xx in range(cx - hw, cx + hw):
            dx = (xx + 0.5 - cx) / hw
            if yy < top + hw and (dx * dx + ((top + hw - yy) / hw) ** 2) > 1: continue
            im.putpixel((xx, yy), c)
    for yy in range(bot - 9, bot + 1):
        t = (yy - (bot - 9)) / 9
        rc = mix(hx("1a1418"), hx("8a8e9a"), t)
        for xx in (cx - 4, cx + 3): im.putpixel((xx, yy), rc)
    ks = [(cx - 2, top - 5), (cx + 1, top - 1)]
    rect(im, ks[0][0], ks[0][1], ks[1][0], ks[1][1], stl); frame(im, ks[0][0], ks[0][1], ks[1][0], ks[1][1], std)
    return outline(im)


add("PORTAL", portal(), "bc")
defines.append(f"#define SP_PORTAL {len(sprites) - 1}")


# ---------------------------------------------------------------- the Gold Rush Special
GOLD, GOLDL, GOLDD = hx("f2c23a"), hx("ffe89a"), hx("b07e1a")


def bars(im, x0, x1, ytop, ybot, r):
    # a heap of gold bars, row on row, each a little brick with a bright top edge
    for y in range(ybot, ytop - 1, -3):
        x = x0 + (r.randint(0, 2) if y != ybot else 0)
        while x + 4 <= x1:
            w = r.choice([4, 5])
            rect(im, x, y - 2, min(x1, x + w - 1), y, GOLD)
            rect(im, x, y - 2, min(x1, x + w - 1), y - 2, GOLDL)
            rect(im, min(x1, x + w - 1), y - 1, min(x1, x + w - 1), y, GOLDD)
            x += w + r.choice([0, 1])


def gondola_h(fill):
    im = new(50, 26)
    r = rng_for(f"gondola{fill}")
    wood, woodd = hx("6e4a2e"), hx("4e3220")
    if fill:
        top = 3 if fill == 2 else 8
        # the heap is higher in the middle
        for i, (a, b) in enumerate(((4, 45), (8, 41), (14, 35))):
            yt = top + i * 2 if fill == 2 else top + i
            if yt < 12: bars(im, a, b, yt, 11, r)
    rect(im, 1, 11, 48, 19, wood)
    for x in range(1, 49, 6): rect(im, x, 11, x, 19, woodd)
    rect(im, 1, 11, 48, 11, hx("8a6040")); rect(im, 1, 19, 48, 20, hx("3a2418"))
    rect(im, 0, 10, 2, 20, IRON); rect(im, 47, 10, 49, 20, IRON)
    o = outline(im)
    for x in (5, 13, 31, 39): paste(o, outline(wheel(7, True, hx("3a3440"))), x, 18)
    return o


def gondola_v(fill):
    w, L, fh = 20, 50, 16
    im = new(w, L + fh)
    r = rng_for(f"gondolav{fill}")
    wood, woodd = hx("6e4a2e"), hx("4e3220")
    rect(im, 0, 0, w - 1, L - 1, wood)
    rect(im, 2, 2, w - 3, L - 3, hx("3a2418"))
    for y in range(4, L - 3, 6): rect(im, 2, y, w - 3, y, hx("2e1c12"))
    if fill:
        rows = range(4, L - 4, 3) if fill == 2 else range(L // 2 - 8, L // 2 + 10, 3)
        for y in rows:
            x = 3 + r.randint(0, 2)
            while x + 3 <= w - 4:
                bw = r.choice([3, 4])
                rect(im, x, y, min(w - 4, x + bw - 1), y + 1, GOLD)
                rect(im, x, y, min(w - 4, x + bw - 1), y, GOLDL)
                x += bw + 1
    rect(im, 0, 0, w - 1, 0, hx("8a6040")); rect(im, 0, 0, 0, L - 1, woodd); rect(im, w - 1, 0, w - 1, L - 1, woodd)
    rect(im, 0, L, w - 1, L + fh - 1, wood)
    for x in range(2, w, 4): rect(im, x, L + 1, x, L + fh - 5, woodd)
    rect(im, 0, L, w - 1, L, hx("8a6040"))
    if fill == 2:
        bars(im, 3, w - 4, L - 4, L - 1, r)
    under(im, L + fh - 4, w)
    return outline(im)


def vault_h():
    im = new(50, 26)
    c, cd, cl = hx("3e3a46"), hx("2a2630"), hx("5a5666")
    rect(im, 1, 3, 48, 19, c); rect(im, 0, 1, 49, 3, cd); rect(im, 1, 19, 48, 20, cd)
    rect(im, 1, 5, 48, 5, GOLD); rect(im, 1, 17, 48, 17, GOLD)
    for x in range(3, 48, 5):
        for y in (7, 15): im.putpixel((x, y), cl)
    ell(im, 17, 6, 32, 16, hx("6a6676")); ell(im, 19, 7, 30, 15, hx("8a8696")); ell(im, 22, 9, 27, 13, hx("4a4656"))
    rect(im, 24, 6, 25, 16, hx("6a6676")); rect(im, 18, 10, 31, 12, hx("6a6676"))
    ell(im, 23, 10, 26, 12, GOLD)
    for x in (5, 40):
        rect(im, x, 8, x + 4, 12, hx("1a1420"))
        for xx in range(x + 1, x + 5, 2): rect(im, xx, 8, xx, 12, hx("8a8a96"))
    o = outline(im)
    for x in (5, 13, 31, 39): paste(o, outline(wheel(7, True, hx("3a3440"))), x, 18)
    return o


def vault_v():
    w, L, fh = 20, 50, 16
    im = new(w, L + fh)
    c, cd, cl = hx("3e3a46"), hx("2a2630"), hx("5a5666")
    rect(im, 0, 0, w - 1, L - 1, cd)
    rect(im, 2, 1, w - 3, L - 2, c)
    for y in range(3, L - 2, 5):
        for x in (3, w - 4): im.putpixel((x, y), cl)
    rect(im, 9, 0, 10, L - 1, GOLD)
    rect(im, 0, L, w - 1, L + fh - 1, c); rect(im, 0, L, w - 1, L, cl)
    rect(im, 0, L + 3, w - 1, L + 3, GOLD)
    rect(im, 6, L + 5, 13, L + 10, hx("1a1420"))
    for x in (7, 9, 11, 13): rect(im, x, L + 5, x, L + 10, hx("8a8a96"))
    under(im, L + fh - 4, w)
    return outline(im)


def caboose_h():
    im = new(50, 32)
    c, cd = hx("b8382a"), hx("7a2418")
    rect(im, 16, 0, 33, 8, cd); rect(im, 17, 1, 32, 7, c)
    for x in (19, 26): rect(im, x, 3, x + 4, 6, GLASS)
    rect(im, 14, 7, 35, 8, hx("3a2a2a"))
    rect(im, 5, 9, 44, 25, c); rect(im, 4, 8, 45, 9, hx("3a2a2a")); rect(im, 5, 25, 44, 26, cd)
    for x in (10, 21, 32): rect(im, x, 12, x + 5, 17, GLASS); rect(im, x, 12, x + 5, 12, GLASSL)
    rect(im, 1, 13, 4, 25, hx("4a3424")); rect(im, 45, 13, 48, 25, hx("4a3424"))
    for x in (1, 48): rect(im, x, 13, x, 25, BR)
    rect(im, 0, 13, 4, 13, BR); rect(im, 45, 13, 49, 13, BR)
    o = outline(im)
    for x in (8, 34): paste(o, outline(wheel(7, True, hx("3a3440"))), x, 24)
    return o


def caboose_v():
    w, L, fh = 20, 50, 18
    im = new(w, L + fh)
    c, cd = hx("b8382a"), hx("7a2418")
    rect(im, 0, 0, w - 1, L - 1, hx("5a2a26"))
    for y in range(3, L, 5): rect(im, 1, y, w - 2, y, hx("4a201c"))
    rect(im, 3, 16, w - 4, 33, cd); rect(im, 4, 17, w - 5, 32, c)
    rect(im, 5, 19, w - 6, 21, GLASS); rect(im, 5, 28, w - 6, 30, GLASS)
    rect(im, 0, L, w - 1, L + fh - 1, c); rect(im, 0, L, w - 1, L, lift(c, 30))
    rect(im, 7, L + 3, 12, L + fh - 5, hx("4a3424")); rect(im, 8, L + 4, 11, L + 7, GLASS)
    rect(im, 0, L + fh - 8, w - 1, L + fh - 8, BR)
    for x in (1, 4, 15, 18): rect(im, x, L + fh - 10, x, L + fh - 8, BR)
    under(im, L + fh - 4, w)
    return outline(im)


group("GOLDH", [gondola_h(2), gondola_h(1), gondola_h(0), vault_h(), caboose_h()], "bc")
group("GOLDV", [gondola_v(2), gondola_v(1), gondola_v(0), vault_v(), caboose_v()], "bc")


# ---------------------------------------------------------------- inside the cars, seen from above, front to the right
def wall_frame(im, w, h, c, cd, doors=True, windows=True):
    rect(im, 0, 0, w - 1, 1, cd); rect(im, 0, h - 2, w - 1, h - 1, cd)
    rect(im, 0, 0, 1, h - 1, cd); rect(im, w - 2, 0, w - 1, h - 1, cd)
    rect(im, 0, 0, w - 1, 0, c); rect(im, 0, h - 1, w - 1, h - 1, shade(c, 0.6))
    if windows:
        for x in range(6, w - 6, 8):
            rect(im, x, 0, x + 3, 1, GLASS); rect(im, x, h - 2, x + 3, h - 1, GLASS)
    if doors:
        rect(im, 0, h // 2 - 3, 1, h // 2 + 2, hx("8a6040")); rect(im, w - 2, h // 2 - 3, w - 1, h // 2 + 2, hx("8a6040"))


def in_floor(w, h, c, plank=True):
    im = new(w, h)
    rect(im, 0, 0, w - 1, h - 1, c)
    if plank:
        for y in range(3, h - 2, 3): rect(im, 2, y, w - 3, y, shade(c, 0.85))
    return im


def in_pass():
    w, h = 52, 20
    im = in_floor(w, h, hx("7a5a3a"))
    rect(im, 2, 8, w - 3, 11, hx("8a2a2a")); rect(im, 2, 9, w - 3, 9, hx("a83a32"))
    for x in range(5, w - 6, 7):
        for y0 in (2, 12):
            rect(im, x, y0, x + 4, y0 + 5, hx("3a5a3a")); rect(im, x, y0, x + 4, y0, hx("5a7a52")); rect(im, x + 4, y0, x + 4, y0 + 5, hx("2a3a2a"))
    wall_frame(im, w, h, hx("3a5a3a"), hx("22321e"))
    return outline(im)


def in_box():
    w, h = 52, 20
    im = in_floor(w, h, hx("8a6a44"))
    r = rng_for("inbox")
    for (x, y, bw, bh) in ((4, 3, 7, 6), (4, 11, 6, 6), (13, 3, 6, 5), (36, 11, 8, 6), (40, 3, 8, 6), (28, 3, 5, 5)):
        c = r.choice([hx("a07a4a"), hx("8a6038"), hx("b48a56")])
        rect(im, x, y, x + bw - 1, y + bh - 1, c); rect(im, x, y, x + bw - 1, y, lift(c, 24)); frame(im, x, y, x + bw - 1, y + bh - 1, shade(c, 0.6))
    for (x, y) in ((22, 12), (26, 13), (30, 12)): ell(im, x, y, x + 4, y + 4, hx("d8c8a0")); rect(im, x + 1, y + 1, x + 2, y + 1, hx("f0e6c8"))
    wall_frame(im, w, h, hx("8a3a2a"), hx("5a2418"), windows=False)
    return outline(im)


def in_express():
    w, h = 52, 20
    im = in_floor(w, h, hx("6a5038"))
    for x in range(4, 30, 3): rect(im, x, 2, x + 1, 4, hx("d8c8a0"))
    rect(im, 3, 2, 31, 2, hx("4a3424")); rect(im, 3, 5, 31, 5, hx("4a3424"))
    for (x, y) in ((6, 11), (11, 12), (16, 11)): ell(im, x, y, x + 5, y + 5, hx("c8b48a")); rect(im, x + 2, y + 1, x + 3, y + 1, hx("e8dcc0"))
    rect(im, 38, 9, 47, 16, hx("2a2226")); rect(im, 38, 9, 47, 9, hx("4a4246")); rect(im, 38, 12, 47, 12, GOLD); rect(im, 42, 11, 43, 13, GOLDL)
    wall_frame(im, w, h, hx("2e3a30"), hx("1a221c"), windows=False)
    return outline(im)


def in_gold(fill):
    w, h = 52, 20
    im = in_floor(w, h, hx("3a2418"))
    r = rng_for(f"ingold{fill}")
    if fill:
        x0, x1 = (4, w - 5) if fill == 2 else (14, w - 15)
        for y in range(3, h - 3, 3):
            x = x0 + r.randint(0, 2)
            while x + 3 <= x1:
                bw = r.choice([3, 4])
                rect(im, x, y, min(x1, x + bw - 1), y + 1, GOLD); rect(im, x, y, min(x1, x + bw - 1), y, GOLDL)
                x += bw + 1
    wall_frame(im, w, h, hx("6e4a2e"), hx("4e3220"), doors=False, windows=False)
    return outline(im)


def in_vault():
    w, h = 52, 20
    im = in_floor(w, h, hx("4a4656"), plank=False)
    for x in range(4, w - 4, 6):
        for y in (4, 15): im.putpixel((x, y), hx("6a6676"))
    for (x, y) in ((5, 4), (5, 11), (11, 4)):
        for k in range(3): rect(im, x, y + k * 2, x + 4, y + k * 2, GOLD); rect(im, x, y + k * 2, x + 4, y + k * 2, GOLDL if k == 0 else GOLD)
    ell(im, 33, 4, 46, 16, hx("6a6676")); ell(im, 35, 6, 44, 14, hx("8a8696")); ell(im, 38, 8, 41, 12, GOLD)
    rect(im, 39, 4, 40, 16, hx("6a6676")); rect(im, 33, 9, 46, 11, hx("6a6676"))
    wall_frame(im, w, h, hx("3e3a46"), hx("221e28"), windows=False)
    return outline(im)


def in_caboose():
    w, h = 52, 20
    im = in_floor(w, h, hx("7a5a3a"))
    rect(im, 4, 3, 9, 8, hx("2a2226")); rect(im, 5, 4, 8, 7, hx("3a3236")); rect(im, 6, 5, 7, 6, hx("e8902a"))
    rect(im, 4, 11, 17, 16, hx("8a4a3a")); rect(im, 4, 11, 17, 11, hx("b06a52"))
    rect(im, 34, 11, 47, 16, hx("8a4a3a")); rect(im, 34, 11, 47, 11, hx("b06a52"))
    rect(im, 22, 3, 30, 7, hx("6e4a2e")); rect(im, 23, 4, 26, 5, hx("efe6d0"))
    for y in range(9, 18, 2): rect(im, 22, y, 29, y, hx("a89880"))
    wall_frame(im, w, h, hx("b8382a"), hx("7a2418"))
    return outline(im)


def in_loco():
    w, h = 66, 22
    im = new(w, h)
    rect(im, 0, 0, 17, h - 1, hx("3a3236"))
    rect(im, 2, 2, 15, h - 3, hx("5a4a3a"))
    for y in range(4, h - 4, 3): rect(im, 3, y, 14, y, hx("4a3a2c"))
    rect(im, 13, 7, 16, 14, hx("2a2226")); rect(im, 14, 9, 15, 12, hx("e8902a")); rect(im, 14, 10, 15, 11, hx("ffd070"))
    rect(im, 5, 4, 6, 8, hx("8a8696")); rect(im, 9, 13, 10, 17, hx("8a8696"))
    cols = [BKD, BK, BK, BKL, hx("6a6676"), hx("6a6676"), BKL, BK, BK, BKD, BKD, BKD]
    for i, c in enumerate(cols): rect(im, 18, 5 + i, w - 9, 5 + i, c)
    rect(im, 18, 1, w - 9, 4, RD); rect(im, 18, h - 5, w - 9, h - 2, RD)
    ell(im, 26, 6, 33, 15, BR); ell(im, 38, 7, 43, 14, RD)
    ell(im, 48, 6, 56, 15, BK); ell(im, 50, 8, 54, 13, hx("120e16"))
    poly(im, [(w - 9, 2), (w - 9, h - 3), (w - 1, h // 2 + 2), (w - 1, h // 2 - 2)], RDD)
    rect(im, w - 11, 8, w - 9, 13, hx("ffe08a"))
    return outline(im)


group("TRAININ", [in_loco(), in_box(), in_pass(), in_express(), in_gold(2), in_gold(1), in_gold(0), in_vault(), in_caboose()], 0, 0)

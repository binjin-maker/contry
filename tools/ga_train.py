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

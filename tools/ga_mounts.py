from art import *
from ga_props import wheel

HB = [
    "...................oo.o...",
    "..................ohhoho..",
    ".................ommhhhoo.",
    "................ommhhhhhho",
    "................omhhhhehho",
    "...............ommhhhhhhno",
    "..............ommhhhhoooo.",
    "..ooooooooooooommhhhho....",
    ".omhhhhhhhhhhhhhhhhhho....",
    "ommhhhhhhhhhhhhhhhhhho....",
    "omohhhhhhhhhhhhhhhhho.....",
    "omohhhhhhhhhhhhhhhhho.....",
    "omo.oHHHHHHHHHHHHHho......",
]
SADDLE = [
    "...oooo...",
    "..oSSSSoo.",
    ".oSssSSSSo",
    ".obbbbbbbo",
    ".oyyyyyyyo",
    ".obbbbbbbo",
    "..ooosooo.",
    "....oso...",
    "....ooo...",
]
COATS = [
    ("NAG", dict(h="9a8a78", H="7a6a5a", m="5a5048", n="6a5a4e"), None),
    ("BAY", dict(h="8a5a36", H="6a4228", m="2a2028", n="5a3a26"), None),
    ("PINTO", dict(h="8a5a36", H="6a4228", m="f0ece0", n="5a3a26"), [(4, 8, 4, 3), (11, 9, 5, 3), (17, 3, 3, 2), (8, 11, 3, 2)]),
    ("APPA", dict(h="b8b0a4", H="8e867c", m="4a4440", n="7a6e66"), "spots"),
    ("PALO", dict(h="e0b860", H="b8904a", m="f8f0d8", n="b08848"), None),
    ("CHEST", dict(h="b0603a", H="8a4628", m="7a3a22", n="6a3a26"), None),
    ("BLACK", dict(h="3a3440", H="2a2430", m="15101c", n="2a2430"), None),
    ("WHITE", dict(h="f0ece4", H="c8c4bc", m="d8d4cc", n="d8b0a8"), None),
]
POSES = [
    ((5, 17), (7, 17), (16, 17), (18, 17), 0),
    ((1, 16), (3, 17), (22, 15), (20, 16), 0),
    ((5, 17), (8, 15), (19, 17), (15, 16), -1),
    ((9, 16), (7, 17), (13, 16), (15, 17), -1),
    ((3, 17), (6, 16), (20, 16), (17, 17), 0),
]

def horse(pal, marks, pose, saddle):
    P = {"o": OUTLINE, "e": hx("1b1424")}
    P.update({k: hx(v) for k, v in pal.items()})
    nh, fh, nf, ff, bob = POSES[pose]
    legs = new(26, 19)
    hoof = hx("2a2028")
    for hip, ft, col in (((6, 12), fh, P["H"]), ((18, 12), ff, P["H"]), ((5, 12), nh, P["h"]), ((16, 12), nf, P["h"])):
        line(legs, [hip, ft], col, 2)
        rect(legs, ft[0], ft[1], ft[0] + 1, ft[1] + 1, hoof)
    out = outline(legs)
    body = ascii_img(HB, P)
    bp = body.load()
    if marks == "spots":
        for (x, y) in ((3, 9), (5, 8), (6, 10), (4, 11), (8, 9), (7, 11), (2, 10)):
            if bp[x, y] == P["h"]: bp[x, y] = hx("4a4440")
    elif marks:
        for (x0, y0, w, h) in marks:
            for y in range(y0, y0 + h):
                for x in range(x0, x0 + w):
                    if bp[x, y] in (P["h"], P["H"]) and (x + y * 2) % 7: bp[x, y] = hx("f0ece0")
    if saddle:
        paste(body, ascii_img(SADDLE, {"o": OUTLINE, "S": hx("7a4a2a"), "s": hx("9a6a3e"), "b": hx("b04a3a"), "B": hx("e8c84a")}), 7, 4)
    paste(out, body, 1, 1 + bob)
    return out

HORSES = []
for key, pal, marks in COATS:
    group(f"H_{key}", [horse(pal, marks, p, s) for s in (0, 1) for p in range(5)], 14, 19)
    HORSES.append(key)
defines.append("enum { " + ", ".join(f"HC_{k}" for k in HORSES) + ", HC_COUNT };")
extra_h.append("static const short HORSESPR[HC_COUNT] = {" + ",".join(f"SP_H_{k}" for k in HORSES) + "};")

# ---------------------------------------------------------------- vehicles (side view, facing right)
BRASS, BRD = hx("d8a830"), hx("9a7420")
def lampf(im, x, y):
    rect(im, x, y, x + 2, y + 2, BRASS); im.putpixel((x + 2, y + 1), hx("fff4c0"))

def veh_buggy(f):
    im = new(32, 24)
    bd, bdd = hx("5a3a26"), hx("3a2416")
    rect(im, 6, 10, 24, 15, bd); rect(im, 6, 10, 24, 10, hx("7a5236")); rect(im, 6, 15, 24, 15, bdd)
    rect(im, 4, 4, 10, 12, hx("3a3440")); rect(im, 5, 1, 7, 4, hx("4a4450")); rect(im, 4, 0, 8, 1, hx("2a2430"))
    rect(im, 5, 6, 9, 6, BRASS); rect(im, 5, 10, 9, 10, BRASS)
    rect(im, 12, 6, 18, 10, hx("7a2e26")); rect(im, 12, 4, 13, 9, hx("7a2e26"))
    line(im, [(22, 10), (24, 4)], hx("3a3440")); rect(im, 23, 3, 26, 4, hx("3a3440"))
    rect(im, 24, 11, 27, 13, bd); lampf(im, 27, 9)
    o = outline(im)
    paste(o, outline(wheel(13, True, hx("8a2a26"), f)), 3, 11)
    paste(o, outline(wheel(10, True, hx("8a2a26"), f)), 20, 14)
    return o

def veh_motor(f):
    im = new(34, 24)
    g, gd, gl = hx("2f5a3a"), hx("1f3e28"), hx("4a7a52")
    rect(im, 5, 11, 28, 16, g); rect(im, 5, 11, 28, 11, gl); rect(im, 5, 16, 28, 16, gd)
    rect(im, 5, 13, 28, 13, BRASS)
    rect(im, 3, 6, 11, 12, g); rect(im, 3, 6, 11, 6, gl); rect(im, 4, 8, 10, 8, gd); rect(im, 4, 10, 10, 10, gd)
    rect(im, 13, 7, 20, 11, hx("3a2416")); rect(im, 13, 4, 14, 10, hx("3a2416")); rect(im, 13, 4, 14, 4, hx("5a3a26"))
    line(im, [(24, 11), (22, 5)], hx("3a3440")); ell(im, 19, 3, 24, 6, None, hx("3a3440"))
    poly(im, [(28, 11), (31, 13), (31, 16), (28, 16)], g); lampf(im, 30, 9)
    rect(im, 1, 14, 3, 15, hx("5a5a66"))
    o = outline(im)
    paste(o, outline(wheel(12, True, hx("d8c088"), f)), 4, 12)
    paste(o, outline(wheel(11, True, hx("d8c088"), f)), 21, 13)
    return o

def veh_runabout(f):
    im = new(34, 22)
    r_, rd, rl = hx("b0302a"), hx("7a2018"), hx("d8503a")
    rect(im, 6, 10, 26, 15, r_); rect(im, 6, 10, 26, 10, rl); rect(im, 6, 15, 26, 15, rd)
    poly(im, [(26, 15), (30, 15), (31, 9), (29, 5), (27, 5), (28, 9), (26, 10)], r_)
    line(im, [(29, 5), (31, 9)], rl)
    rect(im, 10, 5, 17, 10, hx("2a2430")); rect(im, 10, 2, 11, 9, hx("2a2430")); rect(im, 10, 2, 11, 2, hx("4a4450"))
    line(im, [(24, 10), (21, 4)], hx("3a3440")); ell(im, 18, 2, 23, 5, None, hx("3a3440"))
    rect(im, 6, 12, 26, 12, BRASS); lampf(im, 30, 11)
    rect(im, 3, 11, 5, 14, rd)
    poly(im, [(2, 16), (8, 13), (14, 16)], hx("1a1420")); poly(im, [(19, 16), (25, 13), (31, 16)], hx("1a1420"))
    o = outline(im)
    paste(o, outline(wheel(11, True, hx("e8e0c8"), f)), 3, 11)
    paste(o, outline(wheel(11, True, hx("e8e0c8"), f)), 21, 11)
    return o

def veh_war(f):
    im = new(44, 30)
    st, sd, sl = hx("6a6e7a"), hx("4a4e5a"), hx("8a8e9a")
    rect(im, 3, 8, 38, 22, st); rect(im, 3, 8, 38, 9, sl); rect(im, 3, 21, 38, 22, sd)
    for x in range(5, 38, 4):
        im.putpixel((x, 11), sl); im.putpixel((x, 19), sd)
    for x in (12, 22, 32): rect(im, x, 8, x, 22, sd)
    rect(im, 26, 12, 34, 14, hx("1a1420")); rect(im, 14, 12, 19, 14, hx("1a1420"))
    poly(im, [(38, 10), (43, 16), (43, 22), (38, 22)], st); line(im, [(38, 10), (43, 16)], sl)
    rect(im, 6, 2, 9, 8, hx("3a3440")); rect(im, 5, 1, 10, 2, hx("2a2430"))
    rect(im, 18, 4, 26, 8, sd); rect(im, 26, 5, 36, 6, hx("3a3440")); rect(im, 26, 4, 36, 4, hx("8a8a96")); rect(im, 26, 7, 36, 7, hx("8a8a96"))
    rect(im, 3, 15, 38, 15, hx("9a2a26"))
    o = outline(im)
    for x in (5, 17, 29): paste(o, outline(wheel(11, True, hx("5a5a66"), f)), x, 19)
    return o

def veh_coach(f):
    im = new(42, 30)
    r_, rd, yl = hx("9a2a26"), hx("6a1a18"), hx("e8c040")
    poly(im, [(8, 8), (32, 8), (33, 20), (30, 23), (10, 23), (7, 20)], r_)
    rect(im, 8, 8, 32, 9, hx("c04a3a")); line(im, [(7, 20), (10, 23), (30, 23), (33, 20)], rd)
    rect(im, 6, 6, 34, 8, hx("3a2416")); rect(im, 8, 3, 20, 6, hx("7a5a3a")); rect(im, 22, 4, 30, 6, hx("5a4a3a"))
    rect(im, 11, 11, 16, 16, hx("9fd0e0")); rect(im, 11, 11, 16, 11, hx("d0f0ff")); rect(im, 24, 11, 29, 16, hx("9fd0e0")); rect(im, 24, 11, 29, 11, hx("d0f0ff"))
    rect(im, 18, 10, 22, 21, rd); im.putpixel((21, 16), yl)
    rect(im, 8, 18, 32, 18, yl)
    rect(im, 33, 12, 38, 14, hx("3a2416")); rect(im, 33, 8, 34, 12, hx("3a2416")); rect(im, 37, 14, 40, 16, hx("5a3a26"))
    rect(im, 2, 14, 7, 20, hx("5a3a26")); rect(im, 2, 14, 7, 14, hx("7a5236"))
    o = outline(im)
    paste(o, outline(wheel(14, True, yl, f)), 5, 16)
    paste(o, outline(wheel(11, True, yl, f)), 27, 19)
    return o

def sandwheel(d, f):
    # a wagon wheel shod with a broad iron tyre for the sand
    im = new(d, d)
    ell(im, 0, 0, d - 1, d - 1, hx("3a3440"))
    ell(im, 2, 2, d - 3, d - 3, hx("6a4a2e"))
    ell(im, 3, 3, d - 4, d - 4, CLEAR)
    c = (d - 1) / 2
    for k in range(3):
        a = k * math.pi / 3 + f * math.pi / 6
        line(im, [(c - math.cos(a) * (c - 2.5), c - math.sin(a) * (c - 2.5)), (c + math.cos(a) * (c - 2.5), c + math.sin(a) * (c - 2.5))], hx("8a6440"))
    ell(im, c - 1.5, c - 1.5, c + 1.5, c + 1.5, BRASS)
    p = im.load()
    for k in range(8):
        a = k * math.pi / 4 + f * math.pi / 8
        x, y = int(round(c + math.cos(a) * c)), int(round(c + math.sin(a) * c))
        if 0 <= x < d and 0 <= y < d: p[x, y] = hx("6a6e7a")
    return im

def veh_dune(f):
    im = new(36, 26)
    wd, wdd, wdl = hx("7a5236"), hx("4e3220"), hx("a0744a")
    # plank bed and side boards
    rect(im, 7, 15, 29, 18, wd); rect(im, 7, 15, 29, 15, wdl); rect(im, 7, 18, 29, 18, wdd)
    for x in (12, 18, 24): rect(im, x, 15, x, 18, wdd)
    # bench seat with a leather back
    rect(im, 13, 11, 19, 14, hx("5a3a26")); rect(im, 13, 7, 15, 13, hx("6a2e24")); rect(im, 13, 7, 15, 7, hx("8a4a36"))
    # the engine at the back: cylinder, flywheel, stovepipe
    rect(im, 3, 12, 8, 17, hx("4a4a56")); rect(im, 3, 12, 8, 12, hx("8a8a96")); rect(im, 4, 14, 7, 14, BRASS)
    ell(im, 0, 12, 5, 17, hx("2a2430")); ell(im, 1, 13, 4, 16, hx("5a5a66"))
    rect(im, 5, 2, 6, 11, hx("2a2430")); rect(im, 4, 1, 7, 2, hx("3a3440"))
    # a ragged canvas shade on two poles
    line(im, [(11, 15), (11, 4)], wdd); line(im, [(26, 15), (26, 5)], wdd)
    poly(im, [(9, 4), (28, 4), (28, 6), (25, 7), (21, 6), (16, 7), (12, 6), (9, 6)], hx("d8ccaa")); line(im, [(9, 4), (28, 4)], hx("f0e8cc"))
    # tiller and a brass lamp up front, a steer's skull for luck
    line(im, [(24, 14), (21, 9)], hx("3a3440")); rect(im, 20, 8, 22, 9, hx("3a3440"))
    rect(im, 29, 14, 33, 16, wd); lampf(im, 31, 11)
    for (x, y) in ((30, 17), (32, 17), (31, 18)): im.putpixel((x, y), hx("f0ece0"))
    o = outline(im)
    paste(o, outline(sandwheel(14, f)), 1, 12)
    paste(o, outline(sandwheel(12, f)), 23, 14)
    return o

# ---- 1.13.0: the North's motors, and a carriage for the livery
def veh_touring(f):
    # a long open tourer: dark blue lacquer, brass trim and radiator, two leather benches, the top folded back
    im = new(42, 24)
    b, bd, bl = hx("23345e"), hx("16223e"), hx("3a5288")
    rect(im, 5, 11, 34, 16, b); rect(im, 5, 11, 34, 11, bl); rect(im, 5, 16, 34, 16, bd)
    rect(im, 5, 13, 34, 13, BRASS)
    rect(im, 8, 7, 14, 11, hx("6a2e24")); rect(im, 8, 7, 14, 7, hx("8a4a36"))
    rect(im, 18, 8, 23, 11, hx("6a2e24")); rect(im, 18, 8, 23, 8, hx("8a4a36"))
    rect(im, 3, 6, 8, 9, hx("2a2430")); rect(im, 3, 6, 8, 6, hx("4a4450"))
    line(im, [(27, 11), (28, 4)], BRASS); line(im, [(26, 10), (24, 6)], hx("3a3440")); ell(im, 22, 4, 26, 7, None, hx("3a3440"))
    rect(im, 28, 10, 36, 16, b); rect(im, 28, 10, 36, 10, bl); rect(im, 30, 12, 35, 12, bd)
    rect(im, 37, 9, 39, 16, BRASS); rect(im, 38, 10, 38, 15, BRD)
    lampf(im, 37, 6)
    rect(im, 13, 17, 27, 17, hx("2a2430"))
    o = outline(im)
    paste(o, outline(wheel(12, True, hx("e8dcb0"), f)), 4, 12)
    paste(o, outline(wheel(12, True, hx("e8dcb0"), f)), 27, 12)
    return o

def veh_landau(f):
    # a steam landau: a gentleman's closed carriage with a little boiler where the horses should be
    im = new(42, 28)
    k, kd, kl, gold = hx("2a2028"), hx("1a1420"), hx("4a3e4a"), hx("d8a830")
    poly(im, [(8, 6), (27, 6), (29, 19), (26, 22), (10, 22), (7, 19)], k)
    rect(im, 8, 6, 27, 7, kl); line(im, [(7, 19), (10, 22), (26, 22), (29, 19)], kd)
    rect(im, 6, 4, 29, 6, hx("3a3440")); rect(im, 7, 3, 28, 3, gold)
    rect(im, 10, 9, 15, 14, hx("9fd0e0")); rect(im, 10, 9, 15, 9, hx("d0f0ff")); rect(im, 20, 9, 25, 14, hx("9fd0e0")); rect(im, 20, 9, 25, 9, hx("d0f0ff"))
    rect(im, 17, 9, 18, 21, kd); im.putpixel((18, 16), gold)
    rect(im, 7, 17, 29, 17, gold)
    rect(im, 29, 12, 34, 20, hx("6a6e7a")); rect(im, 29, 12, 34, 12, hx("9a9eaa")); rect(im, 30, 15, 33, 15, BRASS)
    rect(im, 32, 4, 33, 12, hx("2a2430")); rect(im, 31, 3, 34, 4, hx("3a3440"))
    rect(im, 30, 9, 32, 11, hx("6a2e24"))
    line(im, [(31, 11), (35, 8)], hx("3a3440"))
    rect(im, 35, 17, 39, 19, hx("3a3440")); lampf(im, 38, 14)
    o = outline(im)
    paste(o, outline(wheel(14, True, gold, f)), 5, 14)
    paste(o, outline(wheel(11, True, gold, f)), 28, 17)
    return o

def veh_speedster(f):
    # all hood and wheels: a long red bonnet, two bucket seats at the back, a monocle windscreen
    im = new(42, 20)
    r_, rd, rl = hx("c0302a"), hx("7a1e18"), hx("e8604a")
    poly(im, [(5, 10), (34, 9), (39, 11), (39, 14), (5, 14)], r_)
    line(im, [(5, 10), (34, 9)], rl); rect(im, 5, 14, 39, 14, rd)
    for x in (18, 22, 26, 30): rect(im, x, 11, x, 13, rd)
    rect(im, 3, 9, 11, 13, hx("2a2430")); rect(im, 4, 5, 6, 10, hx("2a2430")); rect(im, 9, 6, 11, 10, hx("2a2430"))
    line(im, [(13, 9), (14, 5)], BRASS); ell(im, 13, 4, 16, 7, None, hx("6a6e7a"))
    rect(im, 39, 10, 40, 14, BRASS); lampf(im, 37, 6)
    rect(im, 1, 11, 3, 12, hx("5a5a66"))
    o = outline(im)
    paste(o, outline(wheel(12, True, hx("e8e0c8"), f)), 2, 8)
    paste(o, outline(wheel(12, True, hx("e8e0c8"), f)), 28, 8)
    return o

def veh_armored(f):
    # the express company's armoured wagon: a riveted steel strongroom on wheels, a gold stripe, gun slits
    im = new(44, 28)
    st, sd, sl = hx("4a5a4e"), hx("2e3a32"), hx("6a7a6e")
    rect(im, 4, 6, 33, 21, st); rect(im, 4, 6, 33, 7, sl); rect(im, 4, 20, 33, 21, sd)
    for x in range(6, 33, 3):
        im.putpixel((x, 9), sl); im.putpixel((x, 18), sd)
    rect(im, 4, 13, 33, 14, hx("d8a830"))
    for x in (9, 16, 23): rect(im, x, 10, x + 3, 11, hx("1a1420"))
    rect(im, 33, 10, 40, 21, st); rect(im, 33, 10, 40, 10, sl); rect(im, 35, 12, 38, 14, hx("9fd0e0"))
    rect(im, 39, 17, 42, 21, sd); lampf(im, 40, 14)
    rect(im, 2, 17, 4, 20, sd)
    o = outline(im)
    for x in (4, 26): paste(o, outline(wheel(12, True, hx("3a3e4a"), f)), x, 16)
    return o

def veh_carriage(f):
    # a black phaeton with a folding hood and yellow wheels; the horses are put to in the game
    im = new(34, 26)
    k, kd, kl, yl = hx("2a2028"), hx("1a1420"), hx("4a3e4a"), hx("e8c040")
    poly(im, [(6, 12), (24, 12), (26, 17), (8, 18), (5, 15)], k)
    line(im, [(6, 12), (24, 12)], kl); line(im, [(8, 18), (26, 17)], kd)
    rect(im, 8, 9, 15, 12, hx("6a2e24")); rect(im, 8, 9, 15, 9, hx("8a4a36"))
    poly(im, [(4, 4), (11, 3), (14, 6), (13, 11), (6, 11), (3, 8)], hx("3a3440")); line(im, [(4, 4), (11, 3)], hx("5a5466"))
    rect(im, 18, 9, 22, 12, hx("6a2e24")); rect(im, 18, 9, 22, 9, hx("8a4a36"))
    rect(im, 24, 13, 30, 14, hx("5a3a26")); rect(im, 29, 10, 33, 11, hx("5a3a26"))
    rect(im, 7, 16, 25, 16, yl)
    o = outline(im)
    paste(o, outline(wheel(13, True, yl, f)), 3, 13)
    paste(o, outline(wheel(10, True, yl, f)), 20, 16)
    return o

def veh_wagon(f):
    # a freighter's covered wagon: canvas hoops over a plank box, barrels lashed on the side
    im = new(40, 30)
    wd, wdd, wdl = hx("7a5236"), hx("4e3220"), hx("a0744a")
    rect(im, 6, 15, 32, 21, wd); rect(im, 6, 15, 32, 15, wdl); rect(im, 6, 21, 32, 21, wdd)
    for x in (12, 19, 26): rect(im, x, 15, x, 21, wdd)
    poly(im, [(6, 15), (5, 8), (8, 4), (30, 4), (33, 8), (32, 15)], hx("e8dcbc"))
    line(im, [(8, 4), (30, 4)], hx("fff4dc")); line(im, [(5, 8), (6, 15)], hx("c8bc9c")); line(im, [(33, 8), (32, 15)], hx("c8bc9c"))
    for x in (12, 19, 26): line(im, [(x, 4), (x, 15)], hx("c8bc9c"))
    ell(im, 3, 6, 8, 14, hx("4a3a2a"))
    rect(im, 9, 17, 11, 20, hx("8a5a32")); rect(im, 22, 17, 24, 20, hx("8a5a32"))
    rect(im, 32, 15, 38, 16, wdd); rect(im, 33, 11, 34, 15, wdd)
    o = outline(im)
    paste(o, outline(wheel(13, True, hx("8a6440"), f)), 5, 17)
    paste(o, outline(wheel(11, True, hx("8a6440"), f)), 24, 19)
    return o

def balloon(d, f):
    # a fat balloon tyre for the sand: thick rubber, a steel hub, its bolts turning
    im = new(d, d)
    ell(im, 0, 0, d - 1, d - 1, hx("1e1a22"))
    ell(im, 1, 1, d - 2, d - 2, hx("34303a"))
    ell(im, 4, 4, d - 5, d - 5, hx("9a9eaa"))
    ell(im, 5, 5, d - 6, d - 6, hx("5a5e6a"))
    c = (d - 1) / 2
    p = im.load()
    for k in range(10):
        a = k * math.pi / 5 + f * math.pi / 10
        x, y = int(round(c + math.cos(a) * (c - 0.6))), int(round(c + math.sin(a) * (c - 0.6)))
        if 0 <= x < d and 0 <= y < d: p[x, y] = hx("4e4a58")
    for k in range(3):
        a = k * 2 * math.pi / 3 + f * math.pi / 3
        x, y = int(round(c + math.cos(a) * 1.6)), int(round(c + math.sin(a) * 1.6))
        p[x, y] = hx("e8ecf4")
    return im

def veh_sand(f):
    # the law's sand buggy: a light tub in desert green on balloon tyres, a striped sun top, a petrol engine behind
    im = new(40, 26)
    gr, grd, grl = hx("3a7a6a"), hx("265446"), hx("5aa08a")
    rect(im, 8, 14, 31, 18, gr); rect(im, 8, 14, 31, 14, grl); rect(im, 8, 18, 31, 18, grd)
    rect(im, 10, 16, 29, 16, BRASS)
    # the engine at the back, its exhaust out behind, a spare can strapped on
    rect(im, 2, 11, 8, 17, hx("4a4a56")); rect(im, 2, 11, 8, 11, hx("8a8a96"))
    for y in (13, 15): rect(im, 3, y, 7, y, hx("2a2a34"))
    rect(im, 0, 15, 2, 16, hx("3a3440"))
    rect(im, 4, 7, 7, 10, hx("8a2a22")); rect(im, 4, 7, 7, 7, hx("b04030"))
    # two leather seats, the wheel on its column
    rect(im, 11, 10, 15, 13, hx("6a2e24")); rect(im, 11, 6, 12, 12, hx("6a2e24")); rect(im, 11, 6, 12, 6, hx("8a4a36"))
    rect(im, 17, 10, 21, 13, hx("6a2e24")); rect(im, 17, 7, 18, 12, hx("6a2e24")); rect(im, 17, 7, 18, 7, hx("8a4a36"))
    line(im, [(26, 14), (24, 8)], hx("3a3440")); line(im, [(22, 7), (26, 9)], hx("2a2430"))
    # the hood, a brass radiator and a lamp
    poly(im, [(31, 18), (35, 18), (36, 13), (31, 12)], gr); line(im, [(31, 12), (36, 13)], grl)
    rect(im, 36, 12, 37, 18, BRASS); rect(im, 37, 13, 37, 17, BRD); lampf(im, 34, 9)
    # the sun top: red and cream stripes on four poles
    line(im, [(9, 14), (9, 3)], grd); line(im, [(28, 14), (28, 3)], grd)
    for x in range(7, 31):
        c = hx("ece0c4") if (x // 3) % 2 == 0 else hx("c0402e")
        im.putpixel((x, 2), c); im.putpixel((x, 3), c)
    rect(im, 7, 4, 30, 4, hx("8a2a22"))
    o = outline(im)
    paste(o, outline(balloon(13, f)), 1, 13)
    paste(o, outline(balloon(13, f)), 26, 13)
    return o

# ---- 1.16.0: Overland's snow machines and the dog sled
def track(w, f):
    # a rubber track round its bogie wheels, the cleats moving with the frame
    im = new(w, 7); p = im.load()
    rub, rubd, cleat = hx("2a2830"), hx("1a181e"), hx("4a4854")
    rect(im, 1, 0, w - 2, 6, rub); rect(im, 0, 1, w - 1, 5, rub)
    for x in range(1 + f, w - 1, 3): p[x, 0] = cleat; p[x, 6] = cleat
    for cx in range(3, w - 2, 5):
        ell(im, cx - 2, 1, cx + 2, 5, hx("6a6a76")); p[cx, 3] = hx("9a9aa6")
    rect(im, 0, 6, w - 1, 6, rubd)
    return im

def veh_snowmo(f):
    # a snowmobile: red cowl and windscreen over the engine, a long seat, a ski in front, a track under the back
    im = new(38, 22)
    rd, rdd, rdl = hx("c03a2a"), hx("8a2418"), hx("e86a4a")
    # the ski and its strut
    line(im, [(27, 20), (36, 20)], hx("3a3440")); line(im, [(36, 20), (37, 18)], hx("3a3440")); line(im, [(37, 18), (37, 17)], hx("6a6a76"))
    line(im, [(30, 19), (31, 14)], hx("4a4854"))
    # the body: a long tub with the cowl up front
    poly(im, [(6, 15), (30, 15), (34, 12), (30, 9), (22, 9), (20, 12), (6, 12)], rd)
    line(im, [(6, 12), (20, 12)], rdl); line(im, [(22, 9), (30, 9)], rdl); line(im, [(6, 15), (30, 15)], rdd)
    rect(im, 24, 11, 29, 12, hx("f0d040"))
    # the windscreen, the handlebars, the seat
    poly(im, [(21, 9), (24, 4), (25, 4), (23, 9)], hx("b8dcec")); line(im, [(24, 4), (25, 4)], hx("e8f6ff"))
    line(im, [(20, 9), (19, 6)], hx("3a3440")); rect(im, 18, 5, 20, 6, hx("2a2430"))
    rect(im, 7, 10, 18, 12, hx("2a2a34")); rect(im, 7, 10, 18, 10, hx("4a4a56"))
    rect(im, 3, 11, 6, 14, hx("4a4a56")); rect(im, 1, 12, 3, 13, hx("2a2430"))
    lampf(im, 33, 10)
    o = outline(im)
    paste(o, outline(track(22, f)), 3, 14)
    return o

def veh_snowbug(f):
    # a snow buggy: a half-track, skis under the nose, tracks behind, a canvas cab, a stovepipe for the engine
    im = new(46, 30)
    gr, grd, grl = hx("4a5a3a"), hx("303c26"), hx("6a7e50")
    rect(im, 6, 15, 38, 21, gr); rect(im, 6, 15, 38, 15, grl); rect(im, 6, 21, 38, 21, grd)
    for x in (14, 24, 32): rect(im, x, 16, x, 20, grd)
    # canvas cab with a window
    poly(im, [(8, 15), (8, 5), (24, 4), (27, 15)], hx("c8bc98")); line(im, [(8, 5), (24, 4)], hx("e8dcb8"))
    rect(im, 13, 7, 21, 11, hx("2a3440")); rect(im, 13, 7, 21, 7, hx("5a6a78"))
    # the hood and radiator, a lamp
    poly(im, [(27, 15), (27, 10), (38, 11), (40, 15)], gr); line(im, [(27, 10), (38, 11)], grl)
    rect(im, 39, 11, 41, 17, BRASS); lampf(im, 37, 8)
    # stovepipe
    rect(im, 4, 3, 5, 14, hx("2a2430")); rect(im, 3, 2, 6, 3, hx("3a3440"))
    # the ski
    line(im, [(32, 27), (44, 27)], hx("3a3440")); line(im, [(44, 27), (45, 25)], hx("3a3440")); line(im, [(36, 26), (37, 21)], hx("4a4854"))
    o = outline(im)
    paste(o, outline(track(28, f)), 4, 21)
    return o

def veh_sled(f):
    # a dog sled: a basket on long runners, a backrest and the handlebar the musher stands behind
    im = new(34, 20)
    wd, wdd, wdl = hx("8a5e36"), hx("5a3c22"), hx("b08458")
    # runners, curling up at the front
    line(im, [(0, 18), (30, 18)], hx("3a3440")); line(im, [(30, 18), (33, 15)], hx("3a3440")); line(im, [(33, 15), (33, 13)], hx("3a3440"))
    for x in (4, 12, 20, 27): line(im, [(x, 17), (x, 14)], wdd)
    # the basket: slats, a hide laid in it, a bundle lashed down
    rect(im, 6, 11, 30, 14, wd); rect(im, 6, 11, 30, 11, wdl); rect(im, 6, 14, 30, 14, wdd)
    for x in range(8, 30, 4): rect(im, x, 12, x, 13, wdd)
    rect(im, 14, 9, 24, 11, hx("8a6a4a")); rect(im, 14, 9, 24, 9, hx("a88a62"))
    rect(im, 22, 7, 27, 10, hx("6e4a6e")); line(im, [(22, 8), (27, 8)], hx("e0c080"))
    # the stanchions and the handlebar at the back
    line(im, [(6, 14), (3, 4)], wdd); line(im, [(9, 14), (6, 5)], wdd); line(im, [(2, 4), (7, 4)], wdl)
    # the gangline out to the dogs
    line(im, [(31, 13), (33, 13)], hx("c8b890"))
    return outline(im)

def veh_plow(f):
    # a plow engine: a steel plate at the back to stand on, the engine on short tracks, controls on a post, a blade in front
    im = new(40, 24)
    yl, yd, yh = hx("e0a028"), hx("a8701a"), hx("f8cc58")
    st, sd, sl = hx("7a7e8a"), hx("4a4e58"), hx("a8acb8")
    # the platform you stand on, diamond plate, and its rail
    rect(im, 1, 16, 12, 18, st); rect(im, 1, 16, 12, 16, sl); rect(im, 1, 18, 12, 18, sd)
    for x in range(2, 12, 3): im.putpixel((x, 17), sl)
    line(im, [(1, 16), (1, 10)], sd); line(im, [(1, 10), (4, 10)], sl)
    # the engine block and its cowl
    rect(im, 12, 9, 27, 17, yl); rect(im, 12, 9, 27, 9, yh); rect(im, 12, 17, 27, 17, yd)
    for x in (15, 18, 21): rect(im, x, 11, x, 14, yd)
    rect(im, 23, 6, 25, 9, hx("3a3440")); rect(im, 22, 5, 26, 6, hx("2a2430"))
    # the control post with its wheel, up where the driver's hands are
    line(im, [(12, 12), (9, 6)], sd); rect(im, 7, 5, 11, 6, hx("2a2430"))
    # the blade: tall, curved, steel with a yellow edge
    poly(im, [(28, 6), (33, 4), (36, 6), (37, 20), (34, 21), (28, 19)], st); line(im, [(33, 4), (36, 6)], sl)
    line(im, [(36, 6), (37, 20)], yh); line(im, [(28, 19), (34, 21)], sd)
    line(im, [(27, 12), (29, 12)], sd); line(im, [(27, 15), (29, 15)], sd)
    lampf(im, 26, 7)
    o = outline(im)
    paste(o, outline(track(16, f)), 11, 17)
    return o

def veh_plowtruck(f):
    # a plow truck: a closed steel cab, a long hood, big wheels, a wide angled blade on its push frame
    im = new(58, 34)
    rd, rdd, rdl = hx("c8642a"), hx("8a3e18"), hx("e88a4a")
    st, sd, sl = hx("7a7e8a"), hx("4a4e58"), hx("a8acb8")
    # the bed and frame
    rect(im, 2, 16, 40, 25, rd); rect(im, 2, 16, 40, 16, rdl); rect(im, 2, 25, 40, 25, rdd)
    rect(im, 2, 19, 14, 20, rdd)
    # the cab, closed, glass all round
    rect(im, 15, 5, 30, 16, rd); rect(im, 15, 5, 30, 5, rdl); rect(im, 15, 16, 30, 16, rdd)
    rect(im, 17, 7, 22, 11, hx("2a3440")); rect(im, 24, 7, 28, 11, hx("2a3440")); line(im, [(17, 7), (22, 7)], hx("5a6a78")); line(im, [(24, 7), (28, 7)], hx("5a6a78"))
    rect(im, 13, 3, 32, 4, rdd)
    # the hood and grille
    rect(im, 31, 10, 42, 16, rd); rect(im, 31, 10, 42, 10, rdl); rect(im, 41, 11, 43, 21, hx("2a2430"))
    for y in (12, 15, 18): line(im, [(41, y), (43, y)], hx("6a6a76"))
    # exhaust stack and the amber beacon on the roof
    rect(im, 12, 0, 13, 15, hx("2a2430")); rect(im, 22, 1, 23, 2, hx("ffb030")); im.putpixel((22, 1), hx("ffe070"))
    # push frame and the blade, wide and angled, black and yellow stripes along its edge
    line(im, [(43, 20), (47, 20)], sd); line(im, [(43, 24), (47, 24)], sd)
    poly(im, [(46, 8), (52, 5), (56, 8), (57, 30), (53, 32), (46, 28)], st); line(im, [(52, 5), (56, 8)], sl); line(im, [(46, 28), (53, 32)], sd)
    for i, y in enumerate(range(8, 30, 3)): line(im, [(56, y), (57, y + 2)], hx("f0c030") if i % 2 == 0 else hx("2a2430"))
    lampf(im, 40, 8)
    o = outline(im)
    for x in (4, 27): paste(o, outline(wheel(13, True, hx("3a3e4a"), f)), x, 21)
    return o

def dog(pose, coat):
    # a husky, side view, facing right: grey back, white belly and face, curled tail; pose 0 stands, 1-4 run
    im = new(16, 11); p = im.load()
    back, side, belly, dark = (hx("6e6a74"), hx("9a96a0"), hx("eeeae4"), hx("3a3640")) if coat == 0 else (hx("7a5a3a"), hx("a8845a"), hx("eee2cc"), hx("3e2c1c"))
    legs = [((4, 6), (3, 10), (6, 10)), ((11, 6), (10, 10), (13, 10))] 
    off = [(0, 0, 0, 0), (-2, 2, 2, -2), (-1, 1, 1, -1), (2, -2, -2, 2), (1, -1, -1, 1)][pose]
    for i, (hip, a, b) in enumerate(legs):
        line(im, [hip, (a[0] + off[i * 2], a[1])], dark if i == 0 else side)
        line(im, [(hip[0] + 1, hip[1]), (b[0] + off[i * 2 + 1], b[1])], side)
    bob = 1 if pose in (2, 4) else 0
    rect(im, 3, 3 - bob, 12, 6 - bob, side); rect(im, 3, 3 - bob, 12, 3 - bob, back); rect(im, 4, 6 - bob, 11, 6 - bob, belly)
    # head: ears up, a pale mask, dark nose
    rect(im, 12, 1 - bob, 14, 4 - bob, side); p[12, 0 - bob if bob == 0 else 0] = back; p[13, 0] = back
    p[14, 3 - bob] = belly; p[15, 3 - bob] = dark; p[13, 2 - bob] = hx("1b1424")
    # tail curled over the back
    line(im, [(3, 3 - bob), (1, 1 - bob)], back); p[2, 0] = back
    return outline(im)
group("DOG", [dog(k, 0) for k in range(5)] + [dog(k, 1) for k in range(5)], "bc")

VEH = [("BUGGY", veh_buggy, (-1, -14)), ("MOTOR", veh_motor, (1, -14)), ("RUNABOUT", veh_runabout, (-2, -13)), ("WAR", veh_war, (2, -22)), ("COACH", veh_coach, (17, -18)), ("DUNE", veh_dune, (-4, -13)),
       ("TOURING", veh_touring, (1, -14)), ("LANDAU", veh_landau, (2, -15)), ("SPEEDSTER", veh_speedster, (-11, -9)), ("ARMORED", veh_armored, (15, -16)), ("CARRIAGE", veh_carriage, (-1, -13)),
       ("WAGON", veh_wagon, (14, -15)), ("SAND", veh_sand, (-4, -12)),
       ("SNOWMO", veh_snowmo, (-4, -9)), ("SNOWBUG", veh_snowbug, (-4, -16)), ("SLED", veh_sled, (-11, -11)),
       ("PLOW", veh_plow, (-13, -10)), ("PLOWTRUCK", veh_plowtruck, (-6, -24))]
for key, fn, seat in VEH:
    group(f"V_{key}", [fn(0), fn(1)], "bc")
defines.append("enum { " + ", ".join(f"VK_{k}" for k, _, _ in VEH) + ", VK_COUNT };")
extra_h.append("static const short VEHSPR[VK_COUNT] = {" + ",".join(f"SP_V_{k}" for k, _, _ in VEH) + "};")
extra_h.append("static const signed char VEHSEAT[VK_COUNT][2] = {" + ",".join(f"{{{s[0]},{s[1]}}}" for _, _, s in VEH) + "};")

# ---------------------------------------------------------------- trailers (side view, tongue to the right)
def trailer_cart(f):
    im = new(30, 20)
    wd, wl, wk = hx("8a623c"), hx("a87c4c"), hx("5a3a22")
    rect(im, 2, 9, 21, 12, wd); rect(im, 2, 9, 21, 9, wl); rect(im, 2, 12, 21, 12, wk)
    for x in (2, 8, 14, 20): rect(im, x, 5, x + 1, 9, wk)
    rect(im, 2, 5, 21, 5, wl); rect(im, 2, 7, 21, 7, wd)
    rect(im, 21, 11, 28, 11, wk); rect(im, 27, 10, 28, 12, hx("3a3440"))
    o = outline(im)
    paste(o, outline(wheel(12, True, hx("c8a868"), f)), 7, 10)
    return o

def trailer_wagon(f):
    im = new(40, 22)
    wd, wl, wk = hx("7a5632"), hx("9a7244"), hx("4e3220")
    rect(im, 2, 5, 30, 13, wd)
    for y in (7, 10): rect(im, 2, y, 30, y, wk)
    rect(im, 2, 5, 30, 5, wl); rect(im, 2, 13, 30, 13, wk)
    for x in (2, 11, 21, 30): rect(im, x, 3, x, 13, wk)
    rect(im, 4, 14, 28, 14, hx("3a3440"))
    rect(im, 30, 12, 38, 12, wk); rect(im, 37, 11, 38, 13, hx("3a3440"))
    o = outline(im)
    paste(o, outline(wheel(11, True, hx("c8a868"), f)), 4, 12)
    paste(o, outline(wheel(11, True, hx("c8a868"), f)), 20, 12)
    return o

group("TRAILER", [trailer_cart(0), trailer_cart(1), trailer_wagon(0), trailer_wagon(1)], "bc")

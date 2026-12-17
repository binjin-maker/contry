from art import *

HEADS = {
"cowboy": [
    "......oooooo....",
    ".....ohhhhhho...",
    ".....ohhHHhho...",
    ".oooooBBBBBBoooo",
    "ohhhhhhhhhhhhhho",
    ".oHHHHHHHHHHHHo.",
    "..oiisssesesso..",
    "..oiisssesesso..",
    "...osssssssso...",
    "....oooooooo....",
],
"bowler": [
    "................",
    "......oooooo....",
    ".....ohhhhhho...",
    "....ohhhhhhhho..",
    "....oBBBBBBBBo..",
    ".oHHHHHHHHHHHHo.",
    "..oiisssesesso..",
    "..oiisssesesso..",
    "...osssssssso...",
    "....oooooooo....",
],
"bare": [
    "................",
    "................",
    ".....oooooo.....",
    "....oiiiiiioo...",
    "...oiiiiiiiiio..",
    "..oiiIIsssssso..",
    "..oiIsssesesso..",
    "..oiIsssesesso..",
    "...oIssssssso...",
    "....oooooooo....",
],
"bald": [
    "................",
    "................",
    ".....oooooo.....",
    "....osssssso....",
    "...osssssssso...",
    "..osssssssssso..",
    "..oiisssesesso..",
    "..oiisssesesso..",
    "...ossmmmmmmo...",
    "....oooooooo....",
],
"bun": [
    "................",
    "..oo............",
    ".oiioooooooo....",
    ".oiiiiiiiiiio...",
    "..oiiiiiiiiiio..",
    "..oiiiIsssssso..",
    "..oiiIssesesso..",
    "..oiiIssesesso..",
    "..oiIssssssso...",
    "...ooooooooo....",
],
"bonnet": [
    "................",
    ".....oooooo.....",
    "...oobbbbbboo...",
    "..obbbbbbbbbbo..",
    "..obbBBBBBBBBo..",
    "..obBwwwwwwwwo..",
    "..obBsssesesso..",
    "..obBsssesesso..",
    "...obssssssso...",
    "....oooooooo....",
],
"sombrero": [
    ".......oo.......",
    "......ohho......",
    ".....ohhhho.....",
    ".....oBBBBo.....",
    ".oooohhhhhhoooo.",
    "ohBhhBhhhhBhhBho",
    ".ooiisssesessoo.",
    "..oiisssesesso..",
    "...osssmmmmmo...",
    "....oooooooo....",
],
"tophat": [
    ".....oooooooo...",
    ".....ohhhhhho...",
    ".....ohhhhhho...",
    ".....ohhhhhho...",
    ".....oBBBBBBo...",
    ".oHHHHHHHHHHHHo.",
    "..oiisssesesso..",
    "..oiisssesesso..",
    "...osssssssso...",
    "....oooooooo....",
],
"iron": [
    "................",
    "....oooooooo....",
    "...ommmmmmmmo...",
    "...omMMMMMMMo...",
    "...ommmmmmmmo...",
    "...omeeeweweo...",
    "...ommmmmmmmo...",
    "...omMmmmmMmo...",
    "...ommmmmmmmo...",
    "....oooooooo....",
],
"visor": [
    "................",
    "................",
    ".....oooooo.....",
    "....oiiiiiio....",
    "...oiiiiiiiio...",
    "..oiivvvvvvvvoo.",
    "..oiisssesesso..",
    "..oiisssesesso..",
    "...osssssssso...",
    "....oooooooo....",
],
"gambler": [
    "................",
    ".....oooooooo...",
    ".....ohhhhhho...",
    ".oooooBBBBBBoooo",
    "ohhhhhhhhhhhhhho",
    ".oHHHHHHHHHHHHo.",
    "..oiisssesesso..",
    "..oiisssesesso..",
    "...osssssssso...",
    "....oooooooo....",
],
"kepi": [
    "................",
    "................",
    "....oooooooo....",
    "...ohhhhhhhho...",
    "...ohhhhhhhhooo.",
    "...oBBBBBBBBHHHo",
    "..oiisssesessoo.",
    "..oiisssesesso..",
    "...osssssssso...",
    "....oooooooo....",
],
"coonskin": [
    "................",
    "................",
    ".....oooooo.....",
    "...oohhhhhhoo...",
    "..ohhhHhhHhhho..",
    ".ohHhhhhhhhhHo..",
    "oHoiisssesesso..",
    "oBoiisssesesso..",
    ".o.osssssssso...",
    "....oooooooo....",
],
"sack": [
    "................",
    "....oooooooo....",
    "...occcccccco...",
    "...ocCccccCco...",
    "...occcccccco...",
    "...occeeceeco...",
    "...occcccccco...",
    "...ocCcccccco...",
    "...occcCcccco...",
    "....oooooooo....",
],
}

BODIES = {
"std": [".....oaaaaao....", "....oaAaaaaAo...", "....oAAbbbbAo...", ".....oaaaaao...."],
"vest": [".....oAaaAAo....", "....oaAayaAAo...", "....oaAbbbbAo...", ".....oAaaAAo...."],
"dress": [".....oaaaaao....", "....oaAaaaaAo...", "....oadddddAo...", "....oddddddddo.."],
"poncho": ["....oppppppo....", "...oppPppPppo...", "...opPppppPpo...", "....oppppppo...."],
"coat": [".....oAaaAAo....", "....oAAayaAAo...", "....oAAbbbAAo...", "....oAAllAAAo..."],
"apron": [".....oawwwao....", "....oaAwwwaAo...", "....oAAwwwwAo...", ".....owwwwwo...."],
"big": ["....oaaaaaaao...", "...oaAaaaaaaAo..", "...oAAbbbbbbAo..", "....oaaaaaaao..."],
}
LEGS = {
    "idle": [".....olo.olo....", ".....oko.oko...."],
    "w1":   ["....olo..olo....", "....oko...oko..."],
    "w2":   [".....oloolo.....", ".....okooko....."],
    "w3":   ["......olo.olo...", ".....oko..oko..."],
}
SKIRT = {
    "idle": ["....oddddddddo..", ".....okooooko..."],
    "w1":   ["....oddddddddo..", "....okoooooko..."],
    "w2":   ["....oddddddddo..", "......okooko...."],
    "w3":   ["....oddddddddo..", ".....okoooooko.."],
}
SK = [SKIN, hx("e0b088"), hx("c08a5c"), hx("8a5a3a")]
CHARS = []

def person(key, head, pal, body="std", skin=0, mask=None, edit=None):
    rows = list(HEADS[head])
    if edit: rows = edit(rows)
    if mask:
        rows[7] = "".join("r" if c == "s" else c for c in rows[7])
        rows[8] = "".join("r" if c in "sm" else c for c in rows[8])
    P = {"o": OUTLINE, "s": SK[skin], "S": shade(SK[skin], 0.85), "I": shade(SK[skin], 0.85), "e": hx("1b1424"), "w": hx("ffffff"), "y": hx("ffd84a"), "m": hx("5a4030")}
    P.update({k: hx(v) for k, v in pal.items()})
    if mask: P["r"] = hx(mask)
    if "H" not in P and "h" in P: P["H"] = shade(P["h"], 0.72)
    if "A" not in P and "a" in P: P["A"] = shade(P["a"], 0.72)
    if "B" not in P and "b" in P: P["B"] = shade(P["b"], 0.75)
    if "P" not in P and "p" in P: P["P"] = shade(P["p"], 0.7)
    b = BODIES[body]
    legs = SKIRT if body == "dress" else LEGS
    frames = []
    for fk in ("idle", "idle2", "w1", "w2", "w3", "w2b"):
        lk = {"idle": "idle", "idle2": "idle", "w1": "w1", "w2": "w2", "w3": "w3", "w2b": "w2"}[fk]
        if fk in ("idle2", "w1", "w3"): r = ["................"] + rows + b[:3] + legs[lk]
        else: r = rows + b + legs[lk]
        frames.append(ascii_img(r, P))
    group(f"C_{key}", frames, 8, 15)
    leg = P.get("d" if body == "dress" else "l", hx("3a3a4a"))
    CHARS.append((key, leg))

def ed(*subs):
    def f(rows):
        rows = list(rows)
        for (i, s) in subs: rows[i] = s
        return rows
    return f

TAN = dict(h="c9a06a", B="7a2e26", i="5a3a22", a="5a7ab0", A="6b4a32", b="d8a830", l="3a3a4a", k="2a2028")
def _player(key, mask):
    pal = dict(TAN); pal["r"] = "c0302a"
    person(key, "cowboy", pal, "vest", 0, "c0302a" if mask else None, ed((9, "....orrrrrro....")))
_player("PLAYER", False)
_player("PLAYERM", True)

# law
person("SHERIFF", "cowboy", dict(h="8a5a36", B="d8a830", i="a8502a", a="c8b890", A="5a3a26", b="3a3040", l="4a4a5a", k="2a2028"), "vest", 0, None,
       ed((6, "..oiisssesesso.."), (7, "..oiisssesesso.."), (8, "..oiissssssso...")))
person("DEPUTY", "cowboy", dict(h="9a9488", B="3a3040", i="3a2a20", a="4a6ab0", A="3a3a4a", b="3a3040", l="5a5046", k="2a2028"), "vest", 1)
person("MARSHAL", "cowboy", dict(h="2f3a5a", B="d8a830", i="6a6a70", a="e8e4d8", A="2f3a5a", b="d8a830", l="2f3a5a", k="1a1a24"), "coat", 0, None, ed((8, "...ossmmmmmmo...")))
person("GUARD", "bowler", dict(h="3a3a46", B="1a1a24", i="3a2a20", a="e8e4d8", A="4a4a56", b="1a1a24", l="4a4a56", k="1a1a24"), "vest", 2)
person("SOLDIER", "cowboy", dict(h="3a4a7a", B="e8c84a", i="5a3a22", a="3a4a7a", A="2a3458", b="e8c84a", l="7a9ac8", k="1a1a24"), "std", 0)
# townsfolk
person("MAN1", "bowler", dict(h="6a4a32", B="3a2a20", i="3a2a20", a="e8e4d8", A="7a5a3e", b="3a2a20", l="4a4a56", k="2a2028"), "vest", 0)
person("MAN2", "bare", dict(i="d8b050", a="b04a3a", A="8a3428", b="6b4a32", l="5a6a8a", k="3a2a20"), "std", 0)
person("MAN3", "cowboy", dict(h="b8a078", B="5a3a22", i="2a2028", a="6a8a5a", A="4a6240", b="6b4a32", l="5a4a3a", k="2a2028"), "std", 2)
person("MAN4", "bald", dict(i="d8d4cc", m="d8d4cc", a="8a7a6a", A="5a4e42", b="3a2a20", l="4a4a56", k="2a2028"), "vest", 0)
person("MAN5", "bare", dict(i="2a2028", a="c8a040", A="9a7a2a", b="3a2a20", l="3a3a4a", k="1a1a24"), "std", 3)
person("MINER", "bowler", dict(h="7a7a70", B="e8c84a", i="5a3a22", a="8a8a7a", A="5a5a50", b="3a2a20", l="6a5a4a", k="2a2028"), "std", 1)
person("RICH", "tophat", dict(h="2a2a34", B="7a2e26", i="6a6a70", a="2a2a34", A="1a1a24", b="d8a830", l="2a2a34", k="1a1a24", y="ffd84a"), "coat", 0, None, ed((8, "...ossmmmmmmo...")))
person("WOMAN1", "bun", dict(i="6a4428", a="5a7ab0", d="4a64a0", k="2a2028"), "dress", 0)
person("WOMAN2", "bonnet", dict(b="e8e4d8", B="c8c4b8", a="5a9a6a", d="4a8258", k="2a2028"), "dress", 1)
person("WOMAN3", "bun", dict(i="1a1a24", a="c0304a", d="9a2038", k="1a1a24"), "dress", 2)
person("WOMAN4", "bun", dict(i="d8b050", a="b08ad0", d="8a6ab0", k="2a2028"), "dress", 0)
person("VAQUERO", "sombrero", dict(h="d8c088", B="c0302a", i="1a1a24", m="1a1a24", p="c0603a", P="e8d8a0", l="3a3040", k="2a2028"), "poncho", 2)
person("SENORA", "bun", dict(i="1a1a24", a="f0ece0", d="c0302a", k="1a1a24"), "dress", 2)
# trades
person("SHOPKEEP", "bald", dict(i="5a4030", a="5a7ab0", A="3a5a8a", b="3a2a20", l="4a4a56", k="2a2028"), "apron", 0)
person("BARTENDER", "bald", dict(i="1a1a24", m="1a1a24", a="e8e4d8", A="2a2a34", b="7a2e26", l="2a2a34", k="1a1a24", y="c0302a"), "vest", 1)
person("DOC", "bare", dict(i="b8b4ac", a="f0ece0", A="c8c4b8", b="5a5a66", l="4a4a56", k="2a2028"), "coat", 0, None, ed((6, "..oiIssweweso.."), (8, "...oIsmmmmmso...")))
person("BANKER", "visor", dict(i="5a3a22", v="3a8a4a", a="e8e4d8", A="3a3a46", b="1a1a24", l="3a3a46", k="1a1a24"), "vest", 0)
person("SMITH", "bald", dict(i="3a2a20", m="3a2a20", a="8a6a4a", A="5a4030", b="3a2a20", l="5a5046", k="2a2028"), "apron", 2)
person("GUNSMITH", "cowboy", dict(h="3a3040", B="9a9488", i="6a6a70", a="7a2e26", A="3a3040", b="d8a830", l="3a3a46", k="1a1a24"), "vest", 0, None, ed((8, "...ossmmmmmmo...")))
person("FENCE", "bowler", dict(h="2a2a34", B="5a2a4a", i="1a1a24", a="5a2a4a", A="2a2a34", b="d8a830", l="2a2a34", k="1a1a24"), "coat", 1, "3a3040")
# outlaws
person("BANDIT1", "cowboy", dict(h="3a3040", B="7a2e26", i="2a2028", a="7a3a2e", A="3a3040", b="6b4a32", l="3a3a46", k="1a1a24"), "vest", 0, "c0302a")
person("BANDIT2", "cowboy", dict(h="6a4a32", B="2a2028", i="5a3a22", a="5a6a4a", A="4a3a2a", b="3a2a20", l="5a4a3a", k="2a2028"), "std", 1, "3a6a4a")
person("BANDIT3", "sombrero", dict(h="8a7a5a", B="3a3040", i="1a1a24", m="1a1a24", a="9a8a6a", A="6b4a32", b="d8a830", l="4a3a2a", k="2a2028"), "vest", 2)
person("BRUTE", "bald", dict(i="2a2028", m="2a2028", a="6a4a3a", A="4a3226", b="8a8a96", l="3a3a46", k="1a1a24"), "big", 2)
person("KNIFER", "bare", dict(i="7a2e26", a="4a4a56", A="2a2a34", b="6b4a32", l="5a4a3a", k="2a2028"), "std", 1, "2a2a34")
person("DYNAMITER", "bowler", dict(h="6a5a4a", B="e0602a", i="5a3a22", a="e0802a", A="9a5a1a", b="3a2a20", l="5a5046", k="2a2028"), "vest", 0, "3a3040")
person("SHARP", "cowboy", dict(h="5a5a66", B="1a1a24", i="d8d4cc", a="8a8a96", A="4a4a56", b="1a1a24", l="4a4a56", k="1a1a24"), "coat", 0, "8a8a96")
person("BHUNTER", "cowboy", dict(h="1a1a24", B="8a8a96", i="1a1a24", a="5a5a66", A="1a1a24", b="d8a830", l="1a1a24", k="0e0e16"), "coat", 3, "5a5a66")
# story targets
person("PETE", "bowler", dict(h="8a7a4a", B="4a3a2a", i="c8a040", a="a89868", A="6a5a3a", b="3a2a20", l="6a6a5a", k="2a2028"), "std", 0, None,
       ed((6, "..oiissseseso..."), (7, "..oiisssesessoo."), (8, "...ossssswwso...")))
person("DOLORES", "bun", dict(i="e0502a", a="e0802a", d="6a4a32", k="2a2028", G="8ad0e0"), "dress", 0, None, ed((4, "..oiiGGiiGGiio..")))
person("MADDOG", "bare", dict(i="1a1a24", a="7a2e26", A="2a2028", b="8a8a96", l="3a3a46", k="1a1a24"), "big", 1, None,
       ed((2, "...o.oooooo.o..."), (3, "..oioiiiiiioio.."), (5, "..oiiIIsoosssso."), (6, "..oiIsssooesso.."), (7, "..oiIsssesesso.."), (8, "...oIswswswso...")))
person("PREACHER", "cowboy", dict(h="1a1a24", H="0e0e16", B="e8e4d8", i="d8d4cc", a="1a1a24", A="0e0e16", b="e8e4d8", l="1a1a24", k="0e0e16", y="e8e4d8"), "coat", 0, None,
       ed((0, "................"), (1, "......oooooo...."), (2, ".....ohhhhhho..."), (8, "...ossmmmmmmo...")))
person("IKE", "iron", dict(m="8a8e9a", M="5a5e6a", e="1a1420", w="ff6a2a", a="6a6e7a", A="4a4e5a", b="c8a040", l="3a3a46", k="1a1a24"), "big", 0)
person("ROSA", "cowboy", dict(h="2a2028", B="c0302a", i="1a1a24", a="c0302a", A="2a2028", b="d8a830", l="2a2028", k="1a1a24"), "vest", 2, None,
       ed((6, "..oiiissesesso.."), (7, "..oiiissesesso.."), (8, "..oiiisssrrso..."), (9, "..oioooooooo....")))
person("CRANE", "cowboy", dict(h="6a6e7a", B="d8a830", i="e8e4d8", m="e8e4d8", a="6a6e7a", A="3a3e4a", b="d8a830", l="4a4e5a", k="1a1a24", y="d8a830"), "coat", 0, None,
       ed((6, "..oiissseseso..."), (7, "..oiissoesesso.."), (8, "...ommmmmmmmo..."), (9, "....ommmmmmo....")))

# the new trades
person("TAILOR", "visor", dict(i="6a6a70", v="7a3a6a", a="e8e4d8", A="5a3a5a", b="d8a830", l="3a3a46", k="1a1a24", y="d8a830"), "vest", 0, None, ed((8, "...ossmmmmmmo...")))
person("ARMORER", "bald", dict(i="2a2028", m="2a2028", a="8a8e9a", A="5a5e6a", w="7a5232", b="3a2a20", l="4a4038", k="1a1a24"), "apron", 1)

# 1.13.0: the North's story targets
person("SAL", "cowboy", dict(h="c8b088", B="3a6a3a", i="e8c870", a="6a8a4a", A="3a5a2e", b="d8a830", l="5a4a3a", k="2a2028"), "vest", 1, "3a6a3a",
       ed((6, "..oiiissesessoi."), (7, "..oiiissesessoi."), (8, ".oiiisssssssoi..")))
person("LANTERN", "bowler", dict(h="3a3a3a", B="ffb030", i="3a2a20", a="4a4038", A="2e2a24", b="ffb030", l="3a3a46", k="1a1a24"), "big", 2, None,
       ed((8, "...ommmmmmmmo..."),))
person("CORLISS", "coonskin", dict(h="8a6a46", H="5a4228", B="e8e4d8", i="d8d4cc", m="d8d4cc", a="b08a5a", A="7a5a36", b="5a3a22", l="6a5a42", k="2a2028"), "coat", 0, None,
       ed((8, "...ommmmmmmmo..."), (9, "....ommmmmmo....")))
person("HOLLISTER", "bald", dict(i="1a1a24", m="1a1a24", a="8a2a26", A="5a1a18", b="1a1a24", l="2a2a34", k="1a1a24"), "big", 3, None,
       ed((7, "..oiIsssssssso.."), (8, "...oIsmmmmmso...")))
person("ASHBY", "tophat", dict(h="1a1a24", B="d8a830", i="8a8a96", a="3a2a20", A="2a1a14", b="d8a830", l="2a2a34", k="1a1a24", y="ffd84a"), "coat", 0, None,
       ed((8, "...ossmmmmmmo..."), (9, "..ooaaaaaaaaoo..")))

# ---------------------------------------------------------------- the player's wardrobe
# The same head, body and leg art as everyone else, handed to the game as text so that it can put the
# player together at run time from whatever hat, clothes, bandana and armour he has on.
# 1.16.0: Overland's winter wear. A fur trapper's cap with its flaps down over the ears, a knit toque with a bobble,
# a parka's hood up with a fur ruff round the face; a long parka with fur at the collar and hem, and a plaid mackinaw.
HEADS["trapper"] = ["................", "....oooooooo....", "...ohhhhhhhho...", "..ohhHhhhhHhho..", "..oHHHHHHHHHHo..",
                    "..oBBBBBBBBBBo..", "..oBisssesessBo.", "..oBisssesessBo.", "..oBBosssssoBBo.", "....oooooooo...."]
HEADS["toque"] = ["......oo........", ".....oBBo.......", ".....oooooo.....", "....ohhhhhho....", "...ohHhHhHhho...",
                  "...oBBBBBBBBo...", "..oiisssesesso..", "..oiisssesesso..", "...osssssssso...", "....oooooooo...."]
HEADS["hood"] = ["................", ".....oooooo.....", "....ohhhhhho....", "...ohhhhhhhho...", "..ohhhhhhhhhho..",
                 "..ohBBBBBBBBho..", "..ohBssesesBho..", "..ohBssesesBho..", "..ohhBssssBhho..", "...oooooooooo..."]
BODIES["parka"] = [".....oPPPPPo....", "....oaAaaaAao...", "....oaAbbbAao...", "....oPPPPPPPo..."]
BODIES["mack"] = [".....oaAaAao....", "....oAaAaAaAo...", "....oaAbbbAao...", ".....oAaAaAo...."]
WHEAD = ["cowboy", "gambler", "bowler", "tophat", "sombrero", "kepi", "coonskin", "bare", "sack", "trapper", "toque", "hood"]
WBODY = ["std", "vest", "coat", "poncho", "parka", "mack"]
for k in WBODY:
    assert len(BODIES[k]) == 4 and all(len(r) == 16 for r in BODIES[k]), k
for k in WHEAD:
    assert len(HEADS[k]) == 10 and all(len(r) == 16 for r in HEADS[k]), k
group("C_PREVIEW", [new(16, 16), new(16, 16)], 8, 15)
extra_h.append("enum { " + ", ".join(f"WH_{k.upper()}" for k in WHEAD) + ", WH_COUNT };")
extra_h.append("static const char *const WHEAD[WH_COUNT][10] = {\n" + "".join("  {" + ",".join(f'"{r}"' for r in HEADS[k]) + "},\n" for k in WHEAD) + "};")
extra_h.append("enum { " + ", ".join(f"WB_{k.upper()}" for k in WBODY) + ", WB_COUNT };")
extra_h.append("static const char *const WBODY[WB_COUNT][4] = {\n" + "".join("  {" + ",".join(f'"{r}"' for r in BODIES[k]) + "},\n" for k in WBODY) + "};")
extra_h.append("static const char *const WLEGS[4][2] = {\n" + "".join("  {" + ",".join(f'"{r}"' for r in LEGS[k]) + "},\n" for k in ("idle", "w1", "w2", "w3")) + "};")

defines.append("enum { " + ", ".join(f"CH_{k}" for k, _ in CHARS) + ", CH_COUNT };")
extra_h.append("static const short CHSPR[CH_COUNT] = {" + ",".join(f"SP_C_{k}" for k, _ in CHARS) + "};")
extra_h.append("static const unsigned CHLEG[CH_COUNT] = {" + ",".join("0x%02x%02x%02x" % c[:3] for _, c in CHARS) + "};")

group("HAND", [ascii_img([".oo.", "osso", "osso", ".oo."], {"o": OUTLINE, "s": SKIN})])

# ---------------------------------------------------------------- animals
def animal(key, frames, pal, px=None, py=None):
    P = {"o": OUTLINE, "e": hx("1b1424"), "w": hx("ffffff")}
    P.update({k: hx(v) for k, v in pal.items()})
    imgs = [ascii_img(r, P) for r in frames]
    group(f"A_{key}", imgs, imgs[0].width // 2 if px is None else px, imgs[0].height - 1 if py is None else py)

animal("SNAKE", [[
    "............oo..",
    "...........oggo.",
    "..oo...oo.ogego.",
    ".oggo.oggooggor.",
    "oggggoggggoggo..",
    "oyggggyggggyo...",
    ".oooooooooooo..."], [
    "...........oo...",
    "..........oggo..",
    ".oo...oo..ogego.",
    "oggo.oggo.oggor.",
    "ogggoggggoggo...",
    ".oygggyggggyo...",
    "..ooooooooooo..."]], dict(g="7a9a3a", y="d8c860", r="e0302a"))
COY_B = [
    ".............o..o.",
    "............ocoocco",
    "............occcceo",
    ".oo.........occccno",
    "occoooooooooocccoo.",
    "oCccccccccccccco...",
    ".occccccccccccco...",
    ".occcCCCCCCCccco...",
]
COY_L = [[
    ".oco.oco..oco.oco..",
    ".oco.oco..oco.oco..",
    ".oo..oo...oo..oo..."], [
    "oco..oco...oco..oco",
    "oo....oco..oco...oo",
    "......oo...oo......"], [
    "..oco.oco.oco.oco..",
    "...ocooco.ocooco...",
    "....oooo...oooo...."]]
animal("COYOTE", [COY_B + l for l in COY_L], dict(c="b08a5a", C="e0d0b0", n="2a2028"))
animal("COUGAR", [COY_B + l for l in COY_L], dict(c="c8a060", C="ecdcb8", n="5a3a2a"))
animal("WOLF", [COY_B + l for l in COY_L], dict(c="7a7a80", C="c8c8cc", n="1a1a24"))
COW_B = [
    "..................o...o.",
    ".................owoooow",
    "..ooooooooooooooobbbbbo.",
    ".obbbbWWbbbbbbWWbbbebbo.",
    "obbbbWWWWbbbbbbWbbbbbbno",
    "obbbbbWWbbbbbbbbbbbbnnno",
    "obbbbbbbbbbWWbbbbooooo..",
    "tobbbbbbbbWWWWbbo.......",
    "t.obbbBBBBBWWBbbo.......",
]
COW_L = [[
    "..obo.obo...obo.obo.....",
    "..obo.obo...obo.obo.....",
    "..oko.oko...oko.oko....."], [
    "..obo..obo.obo..obo.....",
    ".obo...obo.obo...obo....",
    ".oko...oko.oko...oko...."]]
animal("COW", [COW_B + l for l in COW_L], dict(b="8a5a3a", B="6a4228", W="f0ece0", n="e0a8a0", k="2a2028", t="3a2a20"))
animal("VULTURE", [[
    "oo.........oo",
    "okko.ooo.okko",
    ".okkokrkokko.",
    "..okkkkkkko..",
    "...ookkkoo...",
    ".....ooo....."], [
    ".............",
    "....ooooo....",
    "oooookrkooooo",
    "okkkkkkkkkkko",
    ".oooookoooo..",
    "......o......"]], dict(k="3a3040", r="c0503a"), 6, 3)
animal("CHICKEN", [[
    "..or...",
    ".owwo..",
    ".owey..",
    "owwwwo.",
    "owwwwo.",
    ".oyoyo."], [
    "..or...",
    ".owwo..",
    ".owey..",
    "owwwwo.",
    "owwwwo.",
    "..oyo.."]], dict(r="e0302a", y="e8a030"))

# ---- 1.4.0: game to hunt
RAB = [[
    "......o.o..",
    ".....ocoo..",
    ".....ocoo..",
    "....oocco..",
    ".oooocccceo",
    "occccccccco",
    "owccccccoo.",
    ".occoooco..",
    ".oo...oo..."], [
    "......o.o..",
    ".....ocoo..",
    ".....ocoo..",
    "....oocco..",
    ".oooocccceo",
    "occccccccco",
    "owcccccooo.",
    "oco....oco.",
    "oo......oo."]]
animal("RABBIT", RAB, dict(c="b8a080"))
LEG4 = [".oco.oco..oco.oco.."]
PRONG_B = [
    "..............o.o..",
    "..............oko..",
    ".............occo..",
    ".............occeo.",
    ".oo..........occcno",
    "owcoooooooooooccoo.",
    "oCccccccccccccco...",
    ".occccccccccccco...",
    ".occcCCCCCCCccco...",
]
animal("PRONGHORN", [PRONG_B + LEG4 + l for l in COY_L], dict(c="c8905a", C="f4ecd8", k="3a3040", n="2a2028"))
BOAR_B = [
    "............oo.oo..",
    ".oooooooooooccocco.",
    "occcccCcccccccccceo",
    "occcCcccccCccccccno",
    "occccccccccccccwwo.",
    ".occccccccccccooo..",
]
animal("BOAR", [BOAR_B + l for l in COY_L], dict(c="5a4a44", C="766660", n="e0a8a0"))
BISON_B = [
    "................oooo......",
    "..............oobbbboo....",
    "............oobbbbbbbbo...",
    ".....ooooooobbbbbbbbbbbo.w",
    "...oobbbbbbbbbbbbbbbbbbbow",
    "..obbbbbbbbbbbbbbbBBBBBBo.",
    ".obbbbbbbbbbbbbbbBBBBeBBo.",
    "tobbbbbbbbbbbbbbbBBBBBBBno",
    "t.obbbbbbbbbbbbbBBBBBBBno.",
    "..obbbbbbbbbbbbbBBBBBBo...",
    "...obbbbbbbbbbbooBBBBo....",
]
BISON_L = [[
    "...obo.obo....obo.obo.....",
    "...obo.obo....obo.obo.....",
    "...oko.oko....oko.oko....."], [
    "...obo..obo..obo..obo.....",
    "..obo...obo..obo...obo....",
    "..oko...oko..oko...oko...."]]
animal("BISON", [BISON_B + l for l in BISON_L], dict(b="5a3e2a", B="3a2618", n="2a2028", k="1a1420", t="3a2618"))
BEAR_B = [
    "................oo..oo",
    "...............obbooboo",
    "....oooooooooooobbbbbbo",
    "..oobbbbbbbbbbbbbbbbebo",
    ".obbbbbbbbbbbbbbbbbbbbno",
    "obbbbbbbbbbbbbbbbbbbBBo",
    "obbbbbbbbbbbbbbbbbbboo.",
    "obbbbbbbbbbbbbbbbbbo...",
    ".obbbbbbbbbbbbbbbbo....",
]
BEAR_B = [r.ljust(23, ".") for r in BEAR_B]
BEAR_L = [[
    "..obbo.obbo...obbo.obbo",
    "..obbo.obbo...obbo.obbo",
    "..oooo.oooo...oooo.oooo"], [
    ".obbo..obbo..obbo..obbo",
    ".obbo...obbo.obbo...obb",
    ".oooo...oooo.oooo...ooo"]]
animal("BEAR", [BEAR_B + l for l in BEAR_L], dict(b="4a3428", B="6a4a38", n="1a1420"))

def tumble(f):
    im = new(13, 13); r = rng_for("tumble")
    c1, c2 = hx("b89a62"), hx("8a7042")
    for k in range(9):
        a = k * 0.7 + f * 0.6
        ell(im, 6 - 5 * abs(math.cos(a)), 6 - 5 * abs(math.sin(a + 1)), 6 + 5 * abs(math.cos(a)), 6 + 5 * abs(math.sin(a + 1)), None, c1 if k % 2 else c2)
    return outline(im)
group("TUMBLE", [tumble(f) for f in range(4)], 6, 12)

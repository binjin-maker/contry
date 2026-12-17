from art import *

def P(d): return {k: hx(v) for k, v in d.items()}

# ---------------------------------------------------------------- weapons (pointing right): name, rows, palette, grip, muzzle
WS = []
def wpn(key, rows, pal, grip, muz):
    im = outline(ascii_img(rows, P(pal)))
    add(f"W_{key}", im, grip[0] + 1, grip[1] + 1)
    WS.append((key, muz[0] - grip[0], muz[1] - grip[1]))

ST = dict(m="8a8e9a", M="5a5e6a", C="3a3e4a", g="6e4a2e", G="4e3220", t="3a3040", h="b0b4c0")
wpn("REV1", ["..hmmmmm", ".gMCCMMM", "ggmCC...", "gg.t....", "gg......"], dict(ST, m="8a6e5a", M="6a4e3e", h="a88a72"), (1, 3), (8, 1))
wpn("REV2", ["..hmmmmmm", ".gMCCMMMM", "ggmCC....", "gg.t.....", "gg......."], ST, (1, 3), (9, 1))
wpn("REV3", ["..hmmmmmmmm", ".gMCCMMMMMM", "ggmCC......", "gg.t.......", "gg........."], dict(ST, m="c8ccd8", M="9a9eaa", h="f0f4ff", g="e8e0d0", G="b8b0a0"), (1, 3), (11, 1))
wpn("REV4", ["..hmmmmmmm", ".gMCCMMMMM", "ggmCC.....", "gg.t......", "gg........"], dict(ST, m="3a3e4a", M="2a2e3a", C="d8a830", h="5a5e6a", g="f0ece0", G="c8c4b8"), (1, 3), (10, 1))
wpn("REVGOLD", ["..hmmmmmmm", ".gMCCMMMMM", "ggmCC.....", "gg.t......", "gg........"], dict(ST, m="e8c040", M="b08a20", C="fff0a0", h="fff8d0", g="2a2028", G="1a1420"), (1, 3), (10, 1))
wpn("MAUSER", ["...hmmmmmmm", "MMMMMMMMMmm", ".gCCMM.....", "ggCC.t.....", "gg.C.......", "gg........."], ST, (1, 4), (11, 0))
wpn("VARMINT", ["......hmmmmmmmmmm", "gggggMMMMgg......", "ggGgg.t..........", "gG..............."], ST, (6, 2), (17, 0))
wpn("REPEATER", ["......hmmmmmmmmmmm", "ggggyMMMMMmmmmmmm.", "ggGgyyt.gggg......", "gGg..tt..........."], dict(ST, y="d8a830"), (6, 2), (18, 0))
wpn("BOLT", [".......c..........", "......hmmmmmmmmmmmm", "gggggMMMMgggggggg..", "ggGgg.t............", "gG................."], dict(ST, c="3a3e4a"), (6, 3), (19, 1))
wpn("BUFFALO", ["......hmmmmmmmmmmmmmm", "gggggMMMMMMMMMMMMMMMM", "ggGggMtgggggg........", "gGg...t.............."], dict(ST, m="5a5e6a", M="3a3e4a"), (6, 2), (21, 0))
wpn("SCOPED", ["......CCCCCCCC......", "......hc....ch......", "......hmmmmmmmmmmmmm", "gggggMMMMgggggggg...", "ggGgg.t.............", "gG.................."], dict(ST, c="3a3e4a"), (6, 4), (20, 2))
wpn("DOUBLE", ["......hmmmmmmmmm", "gggggMMMMMMMMMMM", "ggGggMtggggg....", "gGg............."], ST, (6, 2), (16, 0))
wpn("SAWED", ["...hmmmmm", ".gMMMMMMM", "ggGtgg...", "gg......."], ST, (1, 2), (9, 0))
wpn("PUMP", ["......hmmmmmmmmmm", "gggggMMMMMMMMMMMM", "ggGgg.t.gggg.....", "gGg.............."], dict(ST, m="4a4e5a", M="2a2e3a"), (6, 2), (17, 0))
wpn("GATLING", ["....mmmmmmmmmmmmm", "CCCChhhhhhhhhhhhM", "CyyCmmmmmmmmmmmmm", "CCCCMMMMMMMMMMMMM", ".gg..t..........."], dict(ST, y="d8a830"), (5, 3), (17, 1))
wpn("KNIFE", ["g..hhhhhh.", "ggGmmmmmmm", "g........."], ST, (1, 1), (10, 1))
wpn("DYNAMITE", ["......f", "rrrrrrw", "rRrrRr.", "rrrrrr."], dict(r="c0302a", R="8a1e1a", w="d8c8a0", f="ffd84a"), (2, 2), (6, 0))
wpn("BOTTLE", [".....ww", "gggGgg.", "gGggGg.", "ggggg.."], dict(g="5a8a4a", G="8ab870", w="e8e0d0"), (2, 2), (6, 0))
wpn("LASSO", [".rrrr..", "r....r.", "r....rr", ".rrrr.r", "......r"], dict(r="c8a868"), (5, 3), (3, 0))
# ---- 1.2.0: more guns
BR = dict(ST, y="d8a830", Y="9a7420")
wpn("DERRINGER", ["..hmmm", ".gMMMM", "ggt...", "gg...."], dict(ST, m="c8ccd8", M="9a9eaa", h="f0f4ff", g="e8e0d0", G="b8b0a0"), (1, 2), (6, 1))
wpn("PEPPERBOX", ["..hmmmmm", ".gMMMMMM", "ggmmmmmm", "gg.t....", "gg......"], dict(ST, m="b89a5a", M="8a6e3a", h="e0c888"), (1, 3), (8, 1))
wpn("NAVY", ["..hmmmmmmmmm", ".gMCCMMMMMMM", "ggyCC.......", "gg.y........", "gg.........."], dict(BR, g="8a5a3a", G="5e3a22"), (1, 3), (12, 1))
wpn("VOLCANIC", ["..hmmmmmmmmm", ".yyyyMMMMMMM", "ggYy.t......", "gg.tt.......", "gg.........."], BR, (1, 3), (12, 1))
wpn("DRAGOON", ["..hmmmmmmmmmm", ".gMCCCMMMMMMM", "ggmCCCmmmmm..", "gg.t.........", "gg..........."], dict(ST, m="6a6e7a", M="4a4e5a", h="8a8e9a"), (1, 3), (13, 1))
wpn("MARESLEG", ["....hmmmmmmmmm", "gggyMMMMMmmmm.", "gGgyyt.ggg....", "gG..tt........"], BR, (4, 2), (14, 0))
wpn("LEMAT", ["..hmmmmmmmm", ".gMCCMMMMMM", "ggmCCmmmm..", "gg.t.......", "gg........."], dict(ST, m="9a9eaa", M="6a6e7a"), (1, 3), (11, 1))
wpn("HANDCANNON", ["..hmmmmmmm", ".gMMMMMMMM", "ggCMMMMMMM", "ggGt......", "gg........"], dict(ST, m="5a5e6a", M="3a3e4a", h="7a7e8a"), (1, 3), (10, 1))
wpn("TWIN", ["..hmmmmmmm", ".gMCCMMMMM", "ggmCC.....", "gg.t......", "gg........"], dict(ST, m="d8dce8", M="a8acb8", h="ffffff", g="2a2028", G="1a1420"), (1, 3), (10, 1))
wpn("LUGER", ["....hmmmmmm", ".MMMMMM....", ".gCCt......", "gg.C.......", "gg........."], dict(ST, m="4a4e5a", M="2e323e", h="6a6e7a"), (1, 3), (11, 0))
wpn("SQUIRREL", ["......hmmmmmmmmmmmmmm", "gggggyMMggggggggggg..", "ggGgg.t..............", "gG..................."], BR, (6, 2), (21, 0))
wpn("TRAPDOOR", ["......hmmmmmmmmmmmm", "gggggMMMggggggggg..", "ggGgg.t............", "gG................."], ST, (6, 2), (19, 0))
wpn("CARBINE", ["......hmmmmmmmm", "ggggMMMMMMmmmm.", "ggGgMyt.ggg....", "gGg..tt........"], BR, (6, 2), (15, 0))
wpn("HENRY", ["......hmmmmmmmmmmmm", "ggggyyyyMMMMMMMMMMM", "ggGgyYt............", "gGg..tt............"], BR, (6, 2), (19, 0))
wpn("SHARPS", ["......hmmmmmmmmmmmmm", "gggggMMMMMMMMMMMMMMM", "ggGggCtggggg........", "gGg...t............."], dict(ST, m="6a6e7a", M="4a4e5a"), (6, 2), (20, 0))
wpn("EVANS", ["......hmmmmmmmmmmm", "MMMMMMMMMMmmmmmmm.", "MCMCMyt.gggg......", "gGg..tt..........."], BR, (6, 2), (18, 0))
wpn("AUTOLOADER", ["......hmmmmmmmmmmm", "gggggMMMMMMMMMMMMm", "ggGggMtCCggggg....", "gGg....CC........."], dict(ST, m="5a5e6a", M="3a3e4a"), (6, 2), (18, 0))
wpn("ELEPHANT", ["......hmmmmmmmmmmmmm", "gggggMMMMMMMMMMMMMMM", "ggGggyMMMMMMMMMMMMMM", "gGg..ytgggggg.......", "gG.................."], dict(BR, g="7a3a22", G="4e2214"), (6, 3), (20, 1))
wpn("MG", [".....CCCC...........", "....hmmmmmmmmmmmmmmm", "gggMMMMMMMMMMMCMCMCM", "ggGMMMMMM...........", ".g.yyt.............."], BR, (4, 3), (20, 1))
wpn("BLUNDERBUSS", ["..............mm", "......hmmmmmmmmm", "gggggMMMMMMMMMMM", "ggGgg.t.......MM", "gG.............."], dict(ST, m="c8a040", M="8a6a20", h="f0d070"), (6, 3), (16, 2))
wpn("LEVERSG", ["......hmmmmmmmmmm", "gggggMMMMMMMMMMMM", "ggGggCCt.ggg.....", "gGg...tt........."], dict(ST, m="5a5e6a", M="3a3e4a"), (6, 2), (17, 0))
wpn("GOOSE", ["......hmmmmmmmmmmmmmmmm", "gggggMMMMMMMMMMMMMMMMMM", "ggGggMtggggggg.........", "gGg...................."], ST, (6, 2), (23, 0))
wpn("HUMPBACK", [".....MM...........", "gggggMMhmmmmmmmmmm", "ggGggMMMMMMMMMMMMM", "gGg...t.gggggg...."], dict(ST, m="4a4e5a", M="2e323e"), (6, 2), (18, 1))
# taken off the bounties: the same irons in fancier dress
wpn("WEASEL", ["..hmmmm", ".gMMMMM", "ggmmmmm", "gg.t...", "gg....."], dict(ST, m="c8ccd8", M="9a9eaa", h="ffffff", g="3a8a5a", G="246a3e"), (1, 3), (7, 1))
wpn("TORMENTA", ["..hmmmmmmmmmm", ".gMyCCMMyMMMM", "ggmCCCmmmmm..", "gg.t.........", "gg..........."], dict(BR, m="c8ccd8", M="9a9eaa", h="ffffff", g="b0302a", G="7a1e1a"), (1, 3), (13, 1))
wpn("HOWLER", ["...hmmmmm", ".gMMMMMMM", ".gMMMMMMM", "ggGtgg...", "gg......."], dict(ST, m="3a3e4a", M="22252e", h="5a5e6a", g="e8e0d0", G="b8b0a0"), (1, 3), (9, 1))
wpn("GOODWORD", ["......CCCCCCCC......", "......hc....ch......", "......hmmmmmmmmmmmmm", "gggggMMyMgggggggg...", "ggGgg.t.............", "gG.................."], dict(BR, c="3a3e4a", m="3a3e4a", M="22252e", h="5a5e6a", g="2a2028", G="1a1420"), (6, 4), (20, 2))
wpn("SWEEPER", ["......hmmmmmmmmmm", "gggggMCMCMCMMMMMM", "ggGgg.t.CCCC.....", "gGg.............."], dict(ST, m="6a6e7a", M="4a4e5a", g="4a4e5a", G="2e323e"), (6, 2), (17, 0))
wpn("GEMELAS", ["..hmmmmmmm", ".gMyyMMMMM", "ggmCC.....", "gg.t......", "gg........"], dict(BR, m="e8ecf8", M="b8bcc8", h="ffffff", g="2aa0a0", G="1a7070"), (1, 3), (10, 1))
wpn("COLONEL", ["......hmmmmmmmmmmm", "gggggMyMyMMMMMMMMm", "ggGggMtCCggggg....", "gGg....CC........."], dict(BR, m="e8c040", M="b08a20", h="fff8d0", g="2a2028", G="1a1420", C="3a3e4a"), (6, 2), (18, 0))
# ---- 1.7.0: full auto
DK = dict(ST, m="5a5e6a", M="3a3e4a", C="22252e", h="7a7e8a")
wpn("GATPISTOL", ["...hmmmmmmm", "..gMCMCMCMM", "..gmmmmmmmm", "ggg.t.y....", "gg....Y....", "gg........."], BR, (1, 4), (11, 1))
wpn("SCHNELL", ["...hmmmmmmmm", "MMMMMMMMMMmm", ".gCCMM......", "ggCC.t......", "gg.C........", "gg.C........", "...C........"], DK, (1, 4), (12, 0))
wpn("BERGMANN", ["......hmmmmmmmmmm", "gggggMMMMMMMMmmmm", "ggGgg.tCC........", "gG....CCCC.......", ".......CC........"], DK, (6, 2), (17, 0))
wpn("TYPEWRITER", [".......hmmmmmmmmmm", "gggggMMMMMMMMmmmmm", "ggGgg.tCCCC.g.....", "gG.....CCCC.g.....", "........CC........"], DK, (6, 2), (18, 0))
wpn("PEROSA", [".....yy...yy......", ".....hmmmmmmmmmmm.", "..MMMMMMMMMMMMMMMM", ".....hmmmmmmmmmmm.", ".gg.tMM...........", ".gg..............."], dict(DK, y="d8a830"), (2, 4), (18, 2))
wpn("GARDNER", ["....hmmmmmmmmmmmm", "CCCCMMMMMMMMMMMMM", "CyyChmmmmmmmmmmmm", "CCCCMMMMMMMMMMMMM", "y.gg.t...........", "yy..............."], BR, (5, 3), (17, 1))
wpn("MADSEN", ["........CC........", ".......CC.........", "......hmmmmmmmmmmm", "gggggMMMMMMMMMMmmm", "ggGgg.t.....C.C...", "gG..........C.C..."], DK, (6, 4), (18, 2))
wpn("LEWIS", [".....CCCCCC.........", "......hmmmmmmmmmmmm.", "gggggMMMMMMMMMMMMMMm", "ggGgg.t..MMMMMMMMM..", "gG.................."], DK, (6, 3), (20, 2))
wpn("MAXIM", ["....CCCC............", "...hyyyyyyyyyyyyyhm.", "ggMYYYYYYYYYYYYYYYmm", "ggMYYYYYYYYYYYYYYY..", ".yyt.....C..........", ".yy......C.........."], dict(BR, Y="b08a20"), (2, 3), (20, 2))
wpn("CAMEL", ["....mmmmmmmmmmmmmmm", "CCCChhhhhhhhhhhhhhM", "CyyCmmmmmmmmmmmmmmm", "CCCCMMMMMMMMMMMMMMM", "y.gg.t.............", "yy................."], dict(BR, m="9a9eaa", M="6a6e7a"), (5, 3), (19, 1))
wpn("DRUMSG", ["......hmmmmmmmmmmm", "gggggMMMMMMMMMMMMM", "ggGgg.tCCCC.......", "gG....CCCCCC......", ".......CCCC......."], DK, (6, 2), (18, 0))
wpn("BRIMSTONE", ["..RRRR..............", "CRRRRRmmmmmmmmmmmmmmm", "CRhhRRhhhhhhhhhhhhhhM", "CRRRRRmmmmmmmmmmmmmmm", "CCCCCCMMMMMMMMMMMMMMM", "y.gg.t...............", "yy..................."], dict(DK, R="9a2a1e", y="d8a830"), (5, 4), (21, 2))
# ---- 1.11.0
wpn("MINIGUN", ["..CCCC..............", "CMMMMMmmmmmmmmmmmmmmm", "CMhhMMhhhhhhhhhhhhhhM", "CMMMMMmmmmmmmmmmmmmmm", "CCCCCCMMMMMMMMMMMMMMM", "y.gg.tyy.............", "yy....yy............."], dict(DK, y="b08a20"), (5, 4), (21, 2))
PIPE = dict(ST, m="9a6a44", M="6e4a30", h="c08a5e", C="4a4a4e", g="7e7458", G="5a523e", t="3a3040")
wpn("PIPEREV", ["..hmmmmm", ".gCCMMMM", "ggCC.M..", "gg.t....", "gg......"], PIPE, (1, 3), (8, 1))
wpn("PIPERIFLE", ["......hmmmmmmmmm", "gggggCCMMMMmmmmm", "ggGgg.tCC.......", "gG.....CC.......", ".......CC......."], PIPE, (6, 2), (16, 0))
# ---- 1.13.0: the North's guns, the Back Country's odd ones, and the new story guns
wpn("OFFICER", ["..hmmmmmmmm", ".gMCCMMMMMM", "ggmCCm.....", "gg.t.......", "gg........."], dict(ST, m="4a4e5a", M="2e323e", h="6a6e7a", g="3a2a20", G="2a1a14"), (1, 3), (11, 1))
wpn("M95", [".......hmmmmmmmmmmm", "ggggggMMMMMMMMMMMMm", "ggGgggCCt.ggggg....", "gGg...CC.t........."], dict(ST, m="3a3e4a", M="22252e", h="6a6e7a"), (6, 2), (19, 0))
wpn("EXPRESSRIF", ["......hmmmmmmmmmmmmmm", "......hmmmmmmmmmmmmmm", "gggggMMMMMMMMMMMMMMMM", "ggGggMtggggggg.......", "gGg.................."], dict(BR, g="7a4a2a", G="4e2c16"), (6, 3), (21, 1))
wpn("TRENCH", ["......hcmcmcmcmmmm", "gggggMMMMMMMMMMMMM", "ggGgg.t.gggg......", "gGg..............."], dict(ST, m="4a4e5a", M="2e323e", c="1a1a24"), (6, 2), (18, 0))
wpn("HUNTER", ["......CCCCCCCCCC......", "......hc......ch......", "......hmmmmmmmmmmmmmmm", "gggggMMMMgggggggggg...", "ggGgg.t...............", "gG...................."], dict(BR, c="3a3e4a"), (6, 4), (22, 2))
wpn("KENTUCKY", ["......hmmmmmmmmmmmmmmmmm", "gggggyMggggggggggggggggy", "ggGgg.t.................", "gG......................"], dict(BR, g="9a5a2e", G="6a3a1a"), (6, 2), (24, 0))
wpn("PUNT", [".......................MM", "......hmmmmmmmmmmmmmmmmMM", "gggggMMMMMMMMMMMMMMMMMMMM", "ggGgg.t................MM", "gG......................."], dict(ST, m="6a5e4a", M="4a3e2e", h="8a7e6a"), (6, 2), (25, 1))
wpn("CROSSBOW", ["............l...", "............l...", "......hmmmmmlmmw", "ggggggMMMMMMlMM.", "ggGgg.t.....l...", "gG..........l..."], dict(BR, l="6a4024", w="c8ccd8"), (6, 3), (15, 2))
wpn("DUCKFOOT", ["......m.", "..hmmm.m", ".gMMMMm.", "ggMMMM.m", "gg.t....", "gg......"], dict(ST, m="9a9488", M="6a645a"), (1, 4), (8, 2))
wpn("HOWDAH", ["..hmmmmmmmm", "..hmmmmmmmm", ".gMMMMMMMMM", "ggGt.......", "gg........."], dict(ST, m="6a6e7a", M="4a4e5a"), (1, 3), (11, 1))
wpn("SIDEWINDER", ["......hmmmmmmmm", "ggggMMMMMMmmmm.", "ggGgMyt.ggg....", "gGg..tt........"], dict(ST, m="d8dce8", M="a8acb8", h="ffffff", g="5a8a4a", G="3a6a2e", y="d8a830"), (6, 2), (15, 0))
wpn("LAMPLIGHTER", ["...hmmmmmm", ".gMMMMMMMM", ".gMMMMMMMM", "ggGtyy....", "gg..yy...."], dict(ST, m="8a3a2a", M="5a2218", h="d8a830", y="ffb030"), (1, 3), (10, 1))
wpn("CORLISS", ["......CCCCCCCCCC......", "......hc......ch......", "......hmmmmmmmmmmmmmmm", "gggggMMyMMgggggggggg..", "ggGgg.t...............", "gG...................."], dict(BR, c="3a3e4a", g="7a4a2a", G="4e2c16"), (6, 4), (22, 2))
wpn("HAMMER", ["..hmmmmmmmmm", ".gMCCMMMMMMM", "ggmCCMMMMMMM", "gg.t........", "gg.........."], dict(ST, m="3a3e4a", M="22252e", h="9a2a1e", g="9a2a1e", G="6a1a12"), (1, 3), (12, 1))
wpn("BARON", ["......hmmmmmmmmmmmmm", "ggggyyyyMMMMMMMMMMMM", "ggGgyYt.............", "gGg..tt............."], dict(BR, m="e8c040", M="b08a20", h="fff8d0", g="2a2028", G="1a1420"), (6, 2), (20, 0))
# ---- 1.15.2: the law's Thompson: walnut stock and grips, a stick magazine, the finned barrel and the compensator
wpn("THOMPSON", [".....hmmmmmmmmmmmhhh.", "gggggMMMMMMMcMcMcMMMh", "ggGgg.tg.CC.gggg.....", "gG....gg.CC..........", ".........CC.........."],
    dict(ST, m="9aa0b0", M="5a6070", h="e8ecf8", c="2a2e3a", C="2a2e3a", t="3a3040", g="9a5a2e", G="6a3a1a"), (6, 2), (21, 0))
# the Degreaser: silver barrel and receiver with gold bands, a black stock and grip
wpn("DEGREASER", ["......hmmmmmmmmmmmmmmmmh", "gggggYMMyMMMMYMMMMyMMMMm", "ggGgYYMtCCYggggggggY....", "gGg...g.CC..............", "........CC.............."],
    dict(ST, m="dfe3eb", M="9aa0ae", h="ffffff", Y="a8842a", y="d8b450", t="a8842a", C="2a2630", g="1e1a22", G="3a3640"), (6, 2), (24, 1))
# 1.16.0: Overland's guns, sold only up there: winter rifles with their stocks wrapped against the cold, a heavy revolver
# with a trigger guard big enough for a mitten, a ten-gauge for wolves, a white machine gun, and two fancy pieces
WN = dict(ST, w="e8ecf0", W="b8c0cc", y="9a7a4a", Y="6e5432")
wpn("FROSTBITE", ["......hmmmmmmmmmmmmm", "wwwwwyMMMMMMMMMMMMMM", "wwWwwyYt.wwwww......", "wWw..tt............."], dict(WN, m="6a7080", M="3e4452", h="aab0c0"), (6, 2), (20, 0))
wpn("KLONDIKE", ["......hmmmmmmmmm", "ggggyyyyMMMMMMMM", "ggGgyYt.ggg.....", "gGg..tt........."], dict(BR, g="8a5a34", G="5a3a20"), (6, 2), (16, 0))
wpn("WHITEOUT", [".......CCCCCCCCCC.......", ".......hc......ch.......", "......hmmmmmmmmmmmmmmmmm", "wwwwwwMMMMwwwwwwwwww....", "wwWwww.t................", "wW......................"], dict(WN, m="9aa0ae", M="6a7080", h="d8dce4", C="3a3e4a", c="2a2e3a"), (6, 4), (24, 2))
wpn("MUSHER", ["..hmmmmmmmmm", ".gMCCCMMMMMM", "ggmCCCmmmm..", "ggTTTt......", "gg.TT......."], dict(ST, m="7a7e8a", M="4e525e", h="b0b4c0", g="e0d8c4", G="b0a890", T="3a3e4a"), (1, 3), (12, 1))
wpn("TRAPPER", ["......hmmmmmmmmmmm", "......hmmmmmmmmmmm", "gggggMMMMffMMMMMMM", "ggGggMtgffgggg....", "gGg..............."], dict(ST, g="7a5230", G="4e3420", f="a8845a"), (6, 3), (18, 1))
wpn("AVALANCHE", ["....CCCC.............", "...hwwwwwwwwwwwwwwhm.", "wwMWWWWWWWWWWWWWWWmmm", "wwMWWWWWWWWWWWWWWW...", ".bbt.....C...........", ".bb......C..........."], dict(WN, m="8a909e", M="5a6070", b="3a3e4a"), (2, 3), (21, 2))
wpn("AURORA", ["......hmmmmmmmmmmmmmmmh", "gggggyMMeMMMyMMMeMMMMMm", "ggGgyyMtCCyggggggggy...", "gGg...g.CC.............", "........CC............."], dict(ST, m="3e5a8a", M="243a62", h="9ac8f0", e="4ad8a0", y="d8b450", t="d8b450", C="1e1a22", g="22202a", G="3a3640"), (6, 2), (23, 1))
wpn("POLARBEAR", ["......hmmmmmmmmmmmmmmm", "......hmmmmmmmmmmmmmmm", "gggggMMMMMMMMMMMMMMMMM", "ggGggyMtgggggggg......", "gGg..y................"], dict(BR, g="6a4028", G="3e2418"), (6, 3), (22, 1))
# the miniguns' barrels turning: the shine rolls round the barrel bundle
def spin_frames(rows, pal, x0=6, r0=1, r1=4):
    out = []
    for k in range(4):
        rr = list(rows)
        band = [rows[r][x0:] for r in range(r0, r1 + 1)]
        for n in range(len(band)):
            rr[r0 + n] = rows[r0 + n][:x0] + band[(n + k) % len(band)]
        out.append(outline(ascii_img(rr, P(pal))))
    return out
group("MGSPIN", spin_frames(["..RRRR..............", "CRRRRRmmmmmmmmmmmmmmm", "CRhhRRhhhhhhhhhhhhhhM", "CRRRRRmmmmmmmmmmmmmmm", "CCCCCCMMMMMMMMMMMMMMM", "y.gg.t...............", "yy..................."], dict(DK, R="9a2a1e", y="d8a830"))
        + spin_frames(["..CCCC..............", "CMMMMMmmmmmmmmmmmmmmm", "CMhhMMhhhhhhhhhhhhhhM", "CMMMMMmmmmmmmmmmmmmmm", "CCCCCCMMMMMMMMMMMMMMM", "y.gg.tyy.............", "yy....yy............."], dict(DK, y="b08a20")), 6, 5)
defines.append("enum { " + ", ".join(f"WS_{k}" for k, _, _ in WS) + ", WS_COUNT };")
extra_h.append("static const short WSPR[WS_COUNT] = {" + ",".join(f"SP_W_{k}" for k, _, _ in WS) + "};")
extra_h.append("static const signed char WMUZ[WS_COUNT][2] = {" + ",".join(f"{{{mx},{my}}}" for _, mx, my in WS) + "};")
for i, (k, _, _) in enumerate(WS):
    groups[f"W_{k}"] = ([j for j, s in enumerate(sprites) if s[0] == f"W_{k}"][0], 1)

# ---------------------------------------------------------------- pickups, projectiles
def coin(f):
    w = [5, 4, 2, 4][f]
    im = new(6, 6); p = im.load()
    for y in range(6):
        for x in range(6):
            dx = (x - 2.5) / (w / 2 + 0.01); dy = (y - 2.5) / 3
            if dx * dx + dy * dy <= 1.05: p[x, y] = hx("ffd84a") if dx < 0.2 else hx("d8a020")
    if w >= 4: p[2, 1] = hx("fff6c0")
    return outline(im)
group("COIN", [coin(i) for i in range(4)])
group("PICK", [
    outline(ascii_img(["gGGGGGg", "gGwGwGg", "gGGGGGg", "ggggggg"], P(dict(g="4a8a4a", G="7ac070", w="e8f8d8")))),
    outline(ascii_img(["...tt...", "..tTTt..", ".bbbbbb.", "bbBybbbb", "bbyyybbb", "bbbybBbb", ".bbbbbb."], P(dict(b="c8a868", B="e8d098", t="8a6a3a", T="6a4a2a", y="3a6a3a")))),
    outline(ascii_img(["yyyyyyy", "yrrrrry", "yrwrwry", "yrrrrry"], P(dict(y="d8a830", r="9a3a2a", w="f0d060")))),
    outline(ascii_img(["yyyyyyy", "ybbbbby", "ybwbwby", "ybbbbby"], P(dict(y="d8a830", b="3a5a8a", w="f0d060")))),
    outline(ascii_img(["yyyyyyy", "yggggGy", "ygrgrgy", "yggggGy"], P(dict(y="d8a830", g="3a6a3a", G="5a8a5a", r="c0302a")))),
    ascii_img(["..ooo..", "..oKo..", ".occco.", "ocCCCco", "ocCwCco", "ocCCCco", ".ooooo."], {"o": OUTLINE, "K": hx("c8a070"), "c": hx("b0283a"), "C": hx("ff3a4a"), "w": WHITE}),
    outline(ascii_img([".yyyyyy.", "yYYYYYYy", "ydddddyy"], P(dict(y="e8c040", Y="fff0a0", d="b08a20")))),
    outline(ascii_img(["......f", "rrrrrrw", "rRrrRr.", "rrrrrr."], P(dict(r="c0302a", R="8a1e1a", w="d8c8a0", f="ffd84a")))),
    outline(ascii_img(["pppppp", "prrrrp", "pp..pp", "p.kk.p", "p.kk.p", "pprrpp", "pppppp"], P(dict(p="ead9b0", r="7a2e26", k="5a4a3a")))),
])
defines.append("enum { PK_COIN, PK_CASH, PK_BAG, PK_AMMO_P, PK_AMMO_R, PK_AMMO_S, PK_TONIC, PK_GOLD, PK_DYN, PK_PROOF, PK_ITEM, PK_COUNT };")
# ---- 1.4.0: things you carry
def pelt(c, C, spots=None):
    rows = [".pp..pp.", "pppppppp", ".pPPPPp.", ".pPPPPp.", ".pPPPPp.", "pppppppp", ".pp..pp."]
    pal = dict(p=c, P=C)
    if spots: rows = [".pp..pp.", "ppsppppp", ".pPPsPp.", ".pPPPPp.", ".psPPPp.", "pppppspp", ".pp..pp."]; pal["s"] = spots
    return outline(ascii_img(rows, P(pal)))
def lump(s, S, f):
    return outline(ascii_img(["..ssss..", ".sSsfss.", "ssfsssfs", "sSsssfss", ".ssfsss.", "..ssss.."], P(dict(s=s, S=S, f=f))))
def log(b, B, r, R):
    return outline(ascii_img([".bbbbbbb", "bBbbbbbr", "bbbbbbrR", "bBbbbbrR", "bbbbbbbr", ".bbbbbbb"], P(dict(b=b, B=B, r=r, R=R))))
ITEMS = [
    ("MEAT", outline(ascii_img(["..rrrr..", ".rRRrrr.", "rRRrrrrr", "rrrrrwwr", ".rrrrww.", "..rrr..."], P(dict(r="c0404a", R="e8787e", w="f4e4d4"))))),
    ("COOKED", outline(ascii_img(["..rrrr..", ".rRRrrr.", "rRRrrrrr", "rrrrrwwr", ".rrrrww.", "..rrr..."], P(dict(r="8a4a2a", R="b8743e", w="f0e0c0"))))),
    ("BONES", outline(ascii_img(["ww.....", "www....", ".wWw...", "..wWw..", "...wWw.", "....www", ".....ww"], P(dict(w="ece4d4", W="c8c0b0"))))),
    ("FEATHER", outline(ascii_img(["....ww.", "...wWw.", "..wWww.", ".wWww..", "wWww...", "kww....", "k......"], P(dict(w="e8e8f0", W="b0b0c4", k="6a5a4a"))))),
    ("SNAKESKIN", outline(ascii_img(["gg....gg", "gygg.gyg", ".gyggyg.", "..gyyg..", ".gyggyg.", "gyg..gyg"], P(dict(g="7a9a3a", y="d8c860"))))),
    ("ANTLER", outline(ascii_img(["w..w..w", "w..w.w.", ".w.ww..", ".www...", "..w....", "..w...."], P(dict(w="e0d4b8"))))),
    ("PELT_RABBIT", pelt("b8a080", "dccdb0")),
    ("PELT_COYOTE", pelt("b08a5a", "d4b484")),
    ("PELT_DEER", pelt("c8905a", "e4b47c", "f4ecd8")),
    ("PELT_BOAR", pelt("5a4a44", "7a6a62")),
    ("PELT_WOLF", pelt("7a7a80", "a8a8b0")),
    ("PELT_COUGAR", pelt("c8a060", "e8c888")),
    ("PELT_BEAR", pelt("4a3428", "6a4a38")),
    ("PELT_BISON", pelt("3e2c20", "5a4030")),
    ("HIDE", pelt("f0ece0", "f0ece0", "8a5a3a")),
    ("PELT_POOR", outline(ascii_img([".pp..pp.", "pp.ppppp", ".pPP.Pp.", ".p.PPPp.", ".pPPP.p.", "ppp.pppp", ".pp..pp."], P(dict(p="8a7a6a", P="a89888"))))),
    ("COAL", lump("2e2a34", "4a4654", "5e5a68")),
    ("COPPER", lump("76727e", "9a96a2", "e0803a")),
    ("IRON", lump("76727e", "9a96a2", "b0503a")),
    ("SILVER", lump("8a8a96", "b0b0bc", "f4f8ff")),
    ("GOLDNUG", lump("d8a830", "ffe070", "fff6c0")),
    ("WOOD", log("8a5a3a", "a87850", "d8b888", "b89060")),
    ("MESQUITE", log("6a3226", "8a4a36", "e0a878", "b87850")),
    ("CACTUS", outline(ascii_img([".gggg.", "gGgwgg", "ggGggg", "gwggGg", ".gggg."], P(dict(g="4f9a3e", G="7cc75a", w="f4f0d8"))))),
    ("PEAR", outline(ascii_img(["..g...", ".mmm..", "mMmmm.", "mmmwm.", ".mmm.."], P(dict(g="4f9a3e", m="c0306a", M="e8609a", w="f4c0d8"))))),
    ("PICKAXE", outline(ascii_img(["..sssss.", ".s...bs.", "....b..s", "...b....", "..b.....", ".b......", "b......."], P(dict(s="9a9eaa", b="8a5a3a"))))),
    ("AXE", outline(ascii_img(["...ss...", "..sSSb..", "..sSb...", "...b....", "..b.....", ".b......", "b......."], P(dict(s="9a9eaa", S="d0d4e0", b="8a5a3a"))))),
    ("SATCHEL", outline(ascii_img(["..tttt..", ".t....t.", "bbbbbbbb", "bBbyybBb", "bbbbbbbb", ".bbbbbb."], P(dict(b="8a5a3a", B="a87850", t="5e3a22", y="d8a830"))))),
    ("BACKPACK", outline(ascii_img([".tt..tt.", ".bbbbbb.", "bBbbbbBb", "bbyyyybb", "bBbbbbBb", "bbbbbbbb", ".bbbbbb."], P(dict(b="5a6a4a", B="7a8a62", t="3a4630", y="d8a830"))))),
]
group("ITEM", [im for _, im in ITEMS])
defines.append("enum { IT_NONE, " + ", ".join(f"IT_{k}" for k, _ in ITEMS) + ", IT_COUNT };")
group("PROJ", [
    ascii_img(["yyww"], P(dict(y="ffd84a", w="fffbe8"))),
    outline(ascii_img(["rrrrrw", "rRrrRf"], P(dict(r="c0302a", R="8a1e1a", w="d8c8a0", f="ffd84a")))),
    outline(ascii_img(["g.hhhh", "ggmmmm"], P(dict(g="6e4a2e", h="e0e4f0", m="b0b4c0")))),
    outline(ascii_img(["...ww", "ggGg.", "gggg."], P(dict(g="5a8a4a", G="8ab870", w="ffb030")))),
])

# ---------------------------------------------------------------- fx
def glow(sz, pw):
    im = new(sz, sz); p = im.load(); c = (sz - 1) / 2
    for y in range(sz):
        for x in range(sz):
            d = math.hypot(x - c, y - c) / (sz / 2)
            a = max(0.0, 1 - d)
            a = a ** pw if pw else a * a * (3 - 2 * a)
            p[x, y] = (255, 255, 255, int(255 * a))
    return im
group("GLOW", [glow(32, 1.8), glow(64, 1.8)])
group("LIGHT", [glow(128, 0)])

def shadow(w, h):
    im = new(w, h); p = im.load()
    for y in range(h):
        for x in range(w):
            if ((x - (w - 1) / 2) / (w / 2)) ** 2 + ((y - (h - 1) / 2) / (h / 2)) ** 2 <= 1: p[x, y] = (0, 0, 0, 255)
    return im
group("SHADOW", [shadow(10, 4), shadow(14, 5), shadow(24, 7), shadow(34, 9), shadow(44, 11)])

def flash_sprite(L, S, A, seed, wide=False):
    r = rng_for(f"flash{L}{S}{seed}")
    H = 2 * S + 3; W = L + 2
    im = new(W, H); d = ImageDraw.Draw(im); oy = H // 2
    tris = [[(0, oy - A), (0, oy + A), (L, oy + r.choice([-0.5, 0, 0.5]))]]
    for sgn in (-1, 1):
        ang = sgn * r.uniform(0.62, 0.85); ln = S * r.uniform(1.05, 1.3)
        tris.append([(0, oy - 1), (0, oy + 1), (math.cos(ang) * ln, oy + math.sin(ang) * ln)])
        if wide:
            ang2 = sgn * r.uniform(1.15, 1.35)
            tris.append([(0, oy - 1), (0, oy + 1), (math.cos(ang2) * ln * 0.7, oy + math.sin(ang2) * ln * 0.7)])
    for sc, col in ((1.0, hx("d8401a")), (0.84, hx("ff8a24")), (0.62, hx("ffe060")), (0.36, hx("fffbe8"))):
        for t in tris: d.polygon([(x * sc, oy + (y - oy) * sc) for x, y in t], fill=col)
    d.rectangle([0, oy - 1, 1, oy + 1], fill=hx("fffbe8"))
    return im
base = group("MUZZLE", [flash_sprite(7, 4, 2, 0), flash_sprite(7, 4, 2, 1), flash_sprite(11, 5, 2, 0), flash_sprite(11, 5, 2, 1), flash_sprite(13, 7, 3, 0, True), flash_sprite(13, 7, 3, 1, True)])
for i in range(6):
    nm, im, px, py = sprites[base + i]; sprites[base + i] = (nm, im, 0, im.height // 2)

def fire(f):
    im = new(10, 14); p = im.load()
    r = rng_for(f"fire{f}")
    for y in range(14):
        for x in range(10):
            w = (y + 1) * 0.42 + (0.8 if (y + f) % 3 == 0 else 0)
            if abs(x - 4.5 + math.sin(y * 0.9 + f * 2.1) * 0.9) < w and y > r.randint(0, 2):
                p[x, y] = hx("e0501a") if abs(x - 4.5) > w * 0.6 else hx("ff8a24") if y < 9 else hx("ffd84a")
    for x in range(3, 7): p[x, 13] = hx("fffbe0"); p[x, 12] = hx("ffd84a")
    return im
group("FIRE", [fire(f) for f in range(3)], "bc")

# ---------------------------------------------------------------- hud icons
def crosshair():
    rows = ["...www...", "..w...w..", ".w.....w.", "w...w...w", "w..www..w", "w...w...w", ".w.....w.", "..w...w..", "...www..."]
    return outline(ascii_img(rows, {"w": WHITE}))
group("CURSOR", [crosshair(), outline(ascii_img(["w....", "ww...", "www..", "wwww.", "wwwww", "www..", "w.ww.", "..ww."], {"w": WHITE}), ), ], 0, 0)
nm, im, _, _ = sprites[groups["CURSOR"][0]]; sprites[groups["CURSOR"][0]] = (nm, im, 5, 5)
group("ICON", [
    outline(ascii_img([".rr.rr.", "rwrrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r..."], P(dict(r="ff3a4a", w="ffd0d0")))),
    outline(ascii_img(["..yyy..", ".ywwwy.", "ywwkwwy", ".ywwwy.", "..yyy.."], P(dict(y="ffb030", w="fff4d0", k="3a2010")))),
    outline(ascii_img([".ggggg.", "gg...gg", "gg...gg", "gg...gg", "gg...gg", "g.....g"], P(dict(g="6fd070")))),
    outline(ascii_img(["..y..", ".yyyy", "yy...", ".yyy.", "...yy", "yyyy.", "..y.."], P(dict(y="7ad060")))),
    outline(ascii_img([".www.", "wwwww", "wewew", "wwwww", ".w.w."], P(dict(w="f0e8e0", e="1b1424")))),
    outline(ascii_img(["mmmMmmm", "mmmMmmm", "mmMMMmm", "mmmMmmm", ".mmMmm.", "..mmm..", "...m..."], P(dict(m="9aa6c0", M="e0e8f8")))),
], 0, 0)
def star(col, col2, n=9):
    im = new(n, n); c = (n - 1) / 2
    pts = []
    for k in range(10):
        a = -math.pi / 2 + k * math.pi / 5
        r = c + 0.4 if k % 2 == 0 else c * 0.45
        pts.append((c + math.cos(a) * r, c + math.sin(a) * r))
    poly(im, pts, col)
    im.putpixel((int(c), int(c)), col2)
    return outline(im)
group("WSTAR", [star(hx("ffd84a"), hx("fff6c0")), star(hx("4a4458"), hx("4a4458")), star(hx("ff5a4a"), hx("ffd0c0"))], 0, 0)
group("BADGE", [star(hx("ffd84a"), hx("b08a20"), 11)])
group("AMMOI", [
    outline(ascii_img([".y.", "yyy", "bbb", "bbb", "bbb"], P(dict(y="d8a060", b="d8a830")))),
    outline(ascii_img([".y.", ".y.", "yyy", "bbb", "bbb", "bbb", "bbb"], P(dict(y="d8a060", b="d8a830")))),
    outline(ascii_img(["rrr", "rrr", "rrr", "rrr", "bbb", "bbb"], P(dict(r="c0302a", b="d8a830")))),
    outline(ascii_img(["..f", "rrr", "rrr"], P(dict(r="c0302a", f="ffd84a")))),
], 0, 0)
group("SKY", [
    outline(ascii_img(["..yyy..", ".yYYYy.", "yYYYYYy", "yYYYYYy", "yYYYYYy", ".yYYYy.", "..yyy.."], P(dict(y="ffb030", Y="ffe070")))),
    outline(ascii_img(["..www..", ".wwW...", "wwW....", "wwW....", "wwW....", ".wwW...", "..www.."], P(dict(w="e8f0ff", W="b8c8e8")))),
], 0, 0)
MI = [
    ("TOWN", [".rrr.", "rrrrr", "bbbbb", "bdbbb", "bdbbb"], dict(r="b04a3a", b="e8dcc0", d="5a3a26")),
    ("LAW", ["..y..", "yyyyy", ".yyy.", "yy.yy", "y...y"], dict(y="ffd84a")),
    ("BANK", ["ggggg", "g.g.g", "ggggg", "g.g.g", "ggggg"], dict(g="6fd070")),
    ("STORE", [".bbb.", "b...b", "bbbbb", "bbbbb", "bbbbb"], dict(b="c8a868")),
    ("GUN", ["mmmmm", "mmm..", "gg...", "gg..."], dict(m="c8ccd8", g="8a5e3a")),
    ("STABLE", [".ggg.", "g...g", "g...g", "g...g", "g...g"], dict(g="c8a868")),
    ("DOC", [".rr.", "rrrr", "rrrr", ".rr."], dict(r="ff5a5a")),
    ("SALOON", ["bbbb.", "bwwbb", "bbbbb", "bbbb.", ".bb.."], dict(b="e8a030", w="fff4d0")),
    ("STAGE", [".yyy.", "y.y.y", "yyyyy", "y.y.y", ".yyy."], dict(y="e8c040")),
    ("TARGET", ["r...r", ".r.r.", "..r..", ".r.r.", "r...r"], dict(r="ff3a3a")),
    ("STORY", ["..y..", "..y..", "..y..", ".....", "..y.."], dict(y="ffd84a")),
    ("CAMP", ["..t..", ".ttt.", ".tdt.", "ttdtt"], dict(t="d8ccb0", d="3a3040")),
    ("HORSE", ["...hh", "hhhh.", "hhhh.", "h..h."], dict(h="f0ece0")),
    ("FENCE", ["..p..", ".ppp.", "ppppp", ".ppp.", "..p.."], dict(p="c080e0")),
    ("CAR", [".rrr.", "rrrrr", "k.k.k"], dict(r="e05a4a", k="e8e0c8")),
    ("FORT", ["b.b.b", "bbbbb", "bbbbb", "bdbdb"], dict(b="8ab0e0", d="2f3a5a")),
    ("LOOT", ["yyyyy", "ybbby", "yyyyy", "bbbbb"], dict(y="ffd84a", b="9a5a2e")),
    ("TAILOR", [".ppp.", ".ppp.", "ppppp", ".....", ".ttt."], dict(p="d080c0", t="e8dcc0")),
    ("ARMOR", ["mmmmm", "mmMmm", "mmMmm", ".mmm.", "..m.."], dict(m="a8b4d0", M="f0f4ff")),
    ("CART", ["wwww.", "wwwww", "wwww.", ".k.k."], dict(w="d8a868", k="f0e8d0")),
    ("CAVE", [".sss.", "ssdss", "sddds", "sddds"], dict(s="b8b0a0", d="2a2030")),
    ("VIEW", ["..w..", ".wkw.", "wkkkw", ".wkw.", "..w.."], dict(w="f0e8d0", k="3a6aa0")),
    ("RUIN", ["s.s.s", "sssss", "s.d.s", "s.d.s"], dict(s="e0b080", d="3a2a20")),
    ("TUNNEL", ["..yyy..", ".yykyy.", "yykkkyy", "ykkkkky", "ykkkkky"], dict(y="ffd84a", k="141018")),
]
group("MINI", [outline(ascii_img(r, P(p))) for _, r, p in MI])
defines.append("enum { " + ", ".join(f"MI_{k}" for k, _, _ in MI) + ", MI_COUNT };")
group("BANG", [outline(ascii_img(["yy", "yy", "yy", "..", "yy"], P(dict(y="ffd84a")))), outline(ascii_img(["rr", "rr", "rr", "..", "rr"], P(dict(r="ff4a3a")))),
               outline(ascii_img([".www.", "w...w", "..ww.", "..w..", ".....", "..w.."], P(dict(w="f0ece0")))),
               outline(ascii_img(["w.w.w"], P(dict(w="f0ece0")))), outline(ascii_img(["g.g", "ggg", ".g.", "ggg", ".g."], P(dict(g="6fd070"))))], "bc")

def poster():
    w, h = 62, 86
    im = new(w, h); p = im.load()
    r = rng_for("poster")
    pc = hx("ead9b0")
    for y in range(h):
        for x in range(w):
            edge = min(x, y, w - 1 - x, h - 1 - y)
            if edge == 0 and r.random() < 0.35: continue
            c = pc
            n = r.random()
            if n < 0.08: c = lift(pc, -10)
            elif n < 0.14: c = lift(pc, 8)
            if edge < 2: c = shade(c, 0.86)
            p[x, y] = c
    for (x, y) in ((3, 80), (57, 4), (4, 5)): p[x, y] = shade(pc, 0.7)
    ink = hx("3a2a20")
    tw = text35_w("WANTED", 2)
    text35(im, "WANTED", (w - tw) // 2, 5, hx("7a2018"), 2)
    rect(im, 5, 17, w - 6, 17, ink); rect(im, 5, 19, w - 6, 19, ink)
    frame(im, 14, 23, w - 15, 54, ink); rect(im, 15, 24, w - 16, 53, hx("d8c498"))
    t2 = "DEAD OR ALIVE"; text35(im, t2, (w - text35_w(t2)) // 2, 57, ink)
    rect(im, w // 2 - 1, 1, w // 2, 2, hx("5a5a66"))
    return outline(im, hx("3a2a20"))
group("POSTERBIG", [poster()], 0, 0)

FONT5 = {
    "A": [".xxx.", "x...x", "xxxxx", "x...x", "x...x"], "C": [".xxxx", "x....", "x....", "x....", ".xxxx"], "D": ["xxxx.", "x...x", "x...x", "x...x", "xxxx."],
    "G": [".xxxx", "x....", "x..xx", "x...x", ".xxx."], "H": ["x...x", "x...x", "xxxxx", "x...x", "x...x"], "L": ["x....", "x....", "x....", "x....", "xxxxx"],
    "R": ["xxxx.", "x...x", "xxxx.", "x..x.", "x...x"], "U": ["x...x", "x...x", "x...x", "x...x", ".xxx."], "Y": ["x...x", ".x.x.", "..x..", "..x..", "..x.."],
    "E": ["xxxxx", "x....", "xxxx.", "x....", "xxxxx"], "T": ["xxxxx", "..x..", "..x..", "..x..", "..x.."], "S": [".xxxx", "x....", ".xxx.", "....x", "xxxx."], " ": ["..", "..", "..", "..", ".."],
}
def logo(text, scale=3):
    w = sum(len(FONT5[c][0]) + 1 for c in text) - 1
    base = new(w, 5); p = base.load(); x0 = 0
    for c in text:
        g = FONT5[c]
        for y, row in enumerate(g):
            for x, ch in enumerate(row):
                if ch == "x": p[x0 + x, y] = WHITE
        x0 += len(g[0]) + 1
    big = base.resize((w * scale, 5 * scale), Image.NEAREST); q = big.load()
    top, bot = hx("ffe9a8"), hx("d8602a")
    for y in range(big.height):
        for x in range(big.width):
            if q[x, y][3]:
                t = y / (big.height - 1)
                q[x, y] = mix(top, bot, t)
                if y % scale == 0 and t < 0.2: q[x, y] = hx("fffbe8")
    o = outline(big, hx("4a1a14"), diag=True)
    o2 = outline(o, hx("1b1424"))
    sh = new(o2.width, o2.height + 3)
    sp = o2.copy(); spp = sp.load()
    for y in range(sp.height):
        for x in range(sp.width):
            if spp[x, y][3]: spp[x, y] = (20, 10, 30, 255)
    sh.paste(sp, (0, 3), sp); sh.paste(o2, (0, 0), o2)
    return sh
group("LOGO", [logo("DRYGULCH", 4)])

# window / exe icon from the player sprite
_hb = groups["C_PLAYER"][0]
_ic = sprites[_hb][1]
_sq = new(16, 16); _sq.paste(_ic, (0, 0), _ic)
_big = _sq.resize((256, 256), Image.NEAREST)
_big.save(os.path.join(ROOT, "res", "drygulch.ico"), sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
_big.resize((48, 48), Image.NEAREST).save(os.path.join(ROOT, "res", "icon48.png"))
with open(os.path.join(ROOT, "res", "app.rc"), "w") as _f:
    _f.write('1 ICON "drygulch.ico"\n')

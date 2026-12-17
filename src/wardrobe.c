// What the player has on. His frames are built here from the shared head, body and leg art
// and written over his sprites in the atlas, so every place that draws him shows it.
#include "game.h"

// Append only: the numbers are written into saves.
const WearDef WEAR[WEAR_COUNT] = {
    // hats: a = head art, c0 = hat, c1 = band
    {"Trail Hat", "The one you rode in with.", 0, WR_HAT, ST_ALL, WH_COWBOY, {0xc9a06a, 0x7a2e26}},
    {"Black Hat", "Says what you are before you do.", 30, WR_HAT, ST_G | ST_P, WH_COWBOY, {0x2a2630, 0x9a9488}},
    {"White Hat", "For a man with nothing to hide.", 40, WR_HAT, ST_G | ST_L, WH_COWBOY, {0xece4d0, 0xb08a4a}},
    {"Gambler", "Flat crown, wide brim, silver band.", 45, WR_HAT, ST_C | ST_P, WH_GAMBLER, {0x3a3640, 0xc8ccd8}},
    {"Bowler", "Town manners. Stays on in a wind.", 25, WR_HAT, ST_G | ST_C, WH_BOWLER, {0x6a4a32, 0x3a2a20}},
    {"Top Hat", "Silk. Nobody will mistake you for a cowhand.", 70, WR_HAT, ST_C | ST_L, WH_TOPHAT, {0x2a2a34, 0x7a2e5a}},
    {"Sombrero", "A roof of your own for the noon sun.", 35, WR_HAT, ST_L, WH_SOMBRERO, {0xd8c088, 0xc0302a}},
    {"Cavalry Kepi", "Army blue, gold cord. Left behind by its owner.", 40, WR_HAT, ST_C, WH_KEPI, {0x3a4a7a, 0xe8c84a}},
    {"Coonskin Cap", "Tail and all.", 30, WR_HAT, ST_G | ST_P, WH_COONSKIN, {0x8a7460, 0x3a3038}},
    {"No Hat", "Hang it on the horn. Costs nothing.", 0, WR_HAT, ST_ALL, WH_BARE, {0, 0}},
    // clothes: a = body art, c0 = shirt, c1 = vest / coat / poncho (0: shirt in shadow), c2 = belt, c3 = legs, c4 = boots, c5 = stripe
    {"Trail Clothes", "Blue shirt, hide vest. Yours since Abilene.", 0, WR_OUTFIT, ST_ALL, WB_VEST, {0x5a7ab0, 0x6b4a32, 0xd8a830, 0x3a3a4a, 0x2a2028}},
    {"Work Shirt", "Plain, honest, and nobody looks twice.", 12, WR_OUTFIT, ST_G | ST_C | ST_P, WB_STD, {0x9a9480, 0, 0x6b4a32, 0x5a6a8a, 0x3a2a20}},
    {"Red Shirt, Black Vest", "Loud where it counts.", 28, WR_OUTFIT, ST_G | ST_P, WB_VEST, {0xb8382e, 0x26222c, 0x9a9488, 0x3a3a46, 0x1a1a24}},
    {"Buckskins", "Fringed, smoked and soft as a glove.", 50, WR_OUTFIT, ST_G | ST_P, WB_STD, {0xc89a5a, 0xa87a40, 0x6b4a32, 0xb08a50, 0x6b4a32}},
    {"Tan Duster", "Keeps the trail off you, knee to collar.", 60, WR_OUTFIT, ST_G | ST_C, WB_COAT, {0xe8e4d8, 0xb89868, 0x6b4a32, 0x5a4a3a, 0x2a2028}},
    {"Black Duster", "The kind of coat that empties a street.", 85, WR_OUTFIT, ST_C | ST_P, WB_COAT, {0x7a2e26, 0x2a2a34, 0xd8a830, 0x2a2a34, 0x1a1a24}},
    {"Green Poncho", "Wool, and room under it for both hands.", 40, WR_OUTFIT, ST_L | ST_P, WB_PONCHO, {0, 0x5a7a52, 0, 0x5a4a3a, 0x2a2028, 0xe8d8a0}},
    {"Red Serape", "Woven in San Lazaro, bright as a rooster.", 45, WR_OUTFIT, ST_L, WB_PONCHO, {0, 0xb0402a, 0, 0x3a3040, 0x2a2028, 0xe8c84a}},
    {"Sunday Suit", "Charcoal, with a gold chain. For funerals, mostly.", 95, WR_OUTFIT, ST_C | ST_L, WB_COAT, {0xf0ece0, 0x3a3a46, 0x1a1a24, 0x3a3a46, 0x1a1a24}},
    {"Cavalry Blues", "Army issue. The stripe down the leg is extra.", 70, WR_OUTFIT, ST_C, WB_STD, {0x3a4a7a, 0x2a3458, 0xe8c84a, 0x7a9ac8, 0x1a1a24}},
    {"Gambler's Vest", "Plum brocade over a boiled shirt.", 55, WR_OUTFIT, ST_C | ST_L | ST_P, WB_VEST, {0xf0ece0, 0x7a2e5a, 0xd8a830, 0x2a2a34, 0x1a1a24}},
    // bandanas and masks: a = kind, c0 = colour
    {"Red Bandana", "B pulls it up. It has seen some banks.", 0, WR_MASK, ST_ALL, MK_BANDANA, {0xc0302a}},
    {"Black Bandana", "Hard to describe to a sheriff.", 8, WR_MASK, ST_ALL, MK_BANDANA, {0x2a2a34}},
    {"Blue Bandana", "Indigo, sun-faded.", 8, WR_MASK, ST_ALL, MK_BANDANA, {0x3a5a9a}},
    {"Green Bandana", "The colour of money.", 8, WR_MASK, ST_ALL, MK_BANDANA, {0x3a7a4a}},
    {"Yellow Bandana", "Cavalry scarf, more or less.", 8, WR_MASK, ST_ALL, MK_BANDANA, {0xd8a830}},
    {"Skull Bandana", "Black, with a grin painted on.", 35, WR_MASK, ST_P, MK_SKULL, {0x221e28}},
    {"Flour-Sack Hood", "Two holes and a drawstring. B pulls it over hat and all.", 25, WR_MASK, ST_G | ST_P, MK_SACK, {0xc8b890}},
    // extras: a = kind
    {"Clean Shave", "Bay rum and a hot towel.", 0, WR_FACE, ST_ALL, FK_NONE, {0}},
    {"Moustache", "Waxed. A man could hang his hat on it.", 6, WR_FACE, ST_ALL, FK_STACHE, {0}},
    {"Beard", "Saves on shaving soap.", 6, WR_FACE, ST_ALL, FK_BEARD, {0}},
    {"Eyepatch", "Nobody asks, and you don't say.", 15, WR_FACE, ST_C | ST_P, FK_PATCH, {0}},
    {"Cigar", "Cuban, by way of Galveston. Never goes out.", 12, WR_FACE, ST_C | ST_L | ST_P, FK_CIGAR, {0}},
    // 1.11.0
    {"Gas Mask", "One wide goggle, black rubber and a hose to the mouthpiece, off a mine rescue crew. Covers your whole face and takes the edge off a hit.", 60, WR_MASK, ST_C | ST_P, MK_GAS, {0x1e2026}},
    // 1.16.0: Overland's winter wear, sold only by its own tailors
    {"Trapper's Cap", "Beaver fur with the flaps down over your ears. The north's own hat.", 40, WR_HAT, 0, WH_TRAPPER, {0x7a5a3a, 0x5a4028}},
    {"Wolf-Fur Cap", "Grey wolf, flaps and all. Warm as a stove and twice as fierce.", 65, WR_HAT, 0, WH_TRAPPER, {0x9a96a0, 0xd8d4dc}},
    {"Red Toque", "Knit wool with a bobble on top. Every logger owns one.", 15, WR_HAT, 0, WH_TOQUE, {0xb83a2e, 0xf0ece0}},
    {"Blue Toque", "Knit wool, navy, with a white bobble.", 15, WR_HAT, 0, WH_TOQUE, {0x2e4a8a, 0xf0ece0}},
    {"Parka Hood", "Up, with a ruff of wolverine round your face. Frost won't stick to it.", 55, WR_HAT, 0, WH_HOOD, {0x8a6a3a, 0xeae2d4}},
    {"Fur Parka", "Caribou hide, the fur out at the collar and the hem. Made for the icefields.", 120, WR_OUTFIT, 0, WB_PARKA, {0x8a6a48, 0x6a5038, 0x3a2a20, 0x3a3440, 0x2a2028, 0xeae2d4}},
    {"Snow Parka", "Bleached canvas over goose down, white as the drifts. Nobody sees you coming in the snow.", 140, WR_OUTFIT, 0, WB_PARKA, {0xe8ecf2, 0xc4ccd8, 0x6a6e7a, 0xc8ced8, 0x4a4e5a, 0xffffff}},
    {"Point Blanket Coat", "Cream wool with the green stripe. The trading posts' best.", 90, WR_OUTFIT, 0, WB_PARKA, {0xece4d0, 0xd4ccb8, 0x6b4a32, 0x4a4a56, 0x2a2028, 0x3a7a4a}},
    {"Red Mackinaw", "Red and black plaid, thick enough to stop a nail. A logger's jacket.", 45, WR_OUTFIT, 0, WB_MACK, {0xb8382e, 0x2a2026, 0x3a2a20, 0x4a4a56, 0x2a2028}},
    {"Green Mackinaw", "Green and black plaid wool, for the deep woods.", 45, WR_OUTFIT, 0, WB_MACK, {0x3a6a3a, 0x1e2a1e, 0x3a2a20, 0x4a4a56, 0x2a2028}},
    {"Knit Scarf", "Red and white, long enough to wind twice. B pulls it up over your face.", 12, WR_MASK, 0, MK_SCARF, {0xb83a2e, 0xf0ece0}},
    {"Wool Muffler", "Grey wool, wound up to the eyes when the wind comes.", 12, WR_MASK, 0, MK_SCARF, {0x6a6a74, 0x4a4a54}},
    {"Ski Goggles", "Smoked glass in a leather band. The snow can't blind you, and nobody sees your eyes.", 30, WR_FACE, 0, FK_GOGGLES, {0x3a5a90}},
    {"Amber Goggles", "Yellow glass. Makes a grey day look like a gold one.", 35, WR_FACE, 0, FK_GOGGLES, {0xd89a30}},
};
const unsigned char WEAR_DEFAULT[WR_COUNT] = {0, 10, 21, 28};
const char *const WEAR_SLOT[WR_COUNT] = {"Hat", "Clothes", "Bandana", "Extra"};

const ArmorDef ARMORS[ARMOR_COUNT] = {
    {"None", "", 0, 0, AL_NONE, 0, 0},
    {"Leather Vest", "Boiled cowhide, laced at the sides.", 35, 40, AL_LEATHER, ST_G | ST_C | ST_P, 0},
    {"Bison-Hide Coat", "Winter robe, hair side in. Turns a knife and slows a ball.", 80, 70, AL_BISON, ST_G | ST_F, 0},
    {"Silk Vest", "Thirty layers of Chicago silk under your shirt. Nobody sees it.", 190, 100, AL_NONE, ST_L | ST_C, 0},
    {"Steel Breastplate", "Cavalry cuirass, beaten back into shape.", 380, 150, AL_STEEL, ST_C | ST_F | ST_L, 0},
    {"Boiler-Plate Armor", "Riveted out of a dead locomotive. Heavy: it slows you.", 800, 240, AL_BOILER, ST_P | ST_C, 0.12f},
    // 1.16.0: Overland's, sold only by its armorers
    {"Moose-Hide Coat", "Smoked moose hide, double thick at the chest. Turns a knife and a wolf's teeth.", 110, 85, AL_MOOSE, 0, 0},
    {"Whalebone Corselet", "Baleen stays under a sealskin cover, off a whaler wintered in on the coast. Light, and it gives a little.", 260, 120, AL_WHALE, 0, 0},
    {"Wolf-Fur Brigandine", "Steel plates riveted inside a grey wolf coat. The White Wolves wear them; now you can.", 460, 170, AL_WOLF, 0, 0.03f},
    {"Iceplate", "White-enameled steel over a quilted coat, the fort's own winter armor. Heavy: it slows you.", 950, 260, AL_ICE, 0, 0.1f},
};

// ---------------------------------------------------------------- putting him together
static Color hex(unsigned v) { return (Color){(unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v, 255}; }
static Color shd(Color c, float f) { return (Color){(unsigned char)(c.r * f), (unsigned char)(c.g * f), (unsigned char)(c.b * f), 255}; }

// frame order as in every character sheet: idle, idle bobbed, walk 1, 2, 3, 2
static void compose(Color out[6][256], const unsigned char wear[WR_COUNT], int armor, bool masked) {
    const WearDef *H = &WEAR[wear[WR_HAT]], *O = &WEAR[wear[WR_OUTFIT]], *M = &WEAR[wear[WR_MASK]], *F = &WEAR[wear[WR_FACE]];
    const ArmorDef *A = &ARMORS[armor];
    char head[10][17], body[4][17];
    bool hood = masked && M->a == MK_SACK;
    int hk = hood ? WH_SACK : H->a;
    for (int r = 0; r < 10; r++) { memcpy(head[r], WHEAD[hk][r], 16); head[r][16] = 0; }
    int hoseX = -1;
    if (!hood) {
        if (F->a == FK_STACHE) for (int x = 6; x <= 11; x++) { if (head[8][x] == 's') head[8][x] = 'm'; }
        if (F->a == FK_BEARD) for (int x = 0; x < 16; x++) { if (head[8][x] == 's') head[8][x] = 'm'; }
        if (F->a == FK_PATCH) for (int r = 6; r <= 7; r++) for (int x = 9; x <= 11; x++) if (head[r][x] == 's' || head[r][x] == 'e') head[r][x] = 'x';
        if (F->a == FK_GOGGLES && !(masked && M->a == MK_GAS)) {
            // two round lenses on a strap across the eyes
            for (int r = 6; r <= 7; r++) {
                int fa = -1, fb = -1;
                for (int x = 0; x < 16; x++) { char c = head[r][x]; if (c == 's' || c == 'S' || c == 'e' || c == 'I') { if (fa < 0) fa = x; fb = x; } }
                for (int x = fa; fa >= 0 && x <= fb; x++) head[r][x] = (x == fa || x == fb) ? 'q' : r == 6 ? 'u' : 'U';
            }
        }
        if (masked && M->a == MK_GAS) {
            // a scuba-style mask: one wide goggle across the eyes, black rubber below, a hose off the mouthpiece
            int fa = -1, fb = -1;
            for (int r = 6; r <= 8; r++)
                for (int x = 0; x < 16; x++) {
                    char c = head[r][x];
                    if (c == 's' || c == 'S' || c == 'm' || c == 'I' || c == 'e') { if (fa < 0 || x < fa) fa = x; if (x > fb) fb = x; }
                }
            if (fa >= 0) {
                for (int r = 6; r <= 8; r++)
                    for (int x = fa; x <= fb; x++) {
                        char c = head[r][x];
                        if (c != 's' && c != 'S' && c != 'm' && c != 'I' && c != 'e' && c != 'i') continue;
                        if (r == 8) head[r][x] = 'q';
                        else if (x == fa || x == fb) head[r][x] = 'q';
                        else head[r][x] = r == 6 ? 'v' : 'V';
                    }
                int mp = fb - 1 > fa ? fb - 1 : fb;
                head[8][mp] = 'Q';
                hoseX = mp;
            }
        } else if (masked) {
            for (int x = 0; x < 16; x++) if (head[7][x] == 's' || head[7][x] == 'm') head[7][x] = 'r';
            for (int x = 0; x < 16; x++) if (head[8][x] == 's' || head[8][x] == 'm') head[8][x] = 'r';
            if (M->a == MK_SKULL) for (int x = 0; x < 16; x++) if (head[8][x] == 'r' && (x & 1)) head[8][x] = 'w';
            if (M->a == MK_SCARF) for (int r = 7; r <= 8; r++) for (int x = 0; x < 16; x++) if (head[r][x] == 'r' && ((x + r) % 3 == 0)) head[r][x] = 'R';
        } else if (F->a == FK_CIGAR && head[8][12] == 'o' && head[8][13] == '.') { head[8][12] = 'g'; head[8][13] = 'g'; head[8][14] = 'G'; }
    }
    memcpy(head[9], M->a == MK_SCARF ? "...orRrRrRro...." : "....orrrrrro....", 16);   // neckerchief, or a scarf wound at the neck
    for (int r = 0; r < 4; r++) { memcpy(body[r], WBODY[O->a][r], 16); body[r][16] = 0; }
    for (int r = 0; r < 4 && A->look != AL_NONE; r++)
        for (int x = 4; x <= 12; x++) {
            char c = body[r][x];
            if (c != 'a' && c != 'A' && c != 'y' && c != 'p' && c != 'P') continue;
            bool chest = x >= 6 && x <= 10;
            switch (A->look) {
            case AL_LEATHER: if (chest && r != 2) body[r][x] = x == 6 || x == 10 ? 'D' : (r == 1 && x == 8) ? 'N' : 'M'; break;
            case AL_BISON: body[r][x] = r == 0 ? 'N' : (x <= 5 || x >= 11) ? 'D' : 'M'; break;
            case AL_STEEL: if (chest && r < 2) body[r][x] = x == 10 ? 'D' : (r == 0 && (x == 7 || x == 8)) || (r == 1 && x == 7) ? 'N' : 'M'; break;
            case AL_BOILER: if (r != 2) body[r][x] = (r != 1 && (x == 6 || x == 10)) ? 'N' : (r == 1 && x == 8) ? 'D' : 'M'; break;
            case AL_MOOSE: body[r][x] = r == 0 ? 'N' : (x <= 5 || x >= 11) ? 'D' : (r == 2 && x == 8) ? 'D' : 'M'; break;
            case AL_WHALE: if (chest && r != 2) body[r][x] = x == 6 || x == 10 ? 'D' : (x & 1) ? 'N' : 'M'; break;
            case AL_WOLF: body[r][x] = r == 0 ? 'N' : (x <= 5 || x >= 11) ? 'D' : ((x + r) % 3 == 0 ? 'N' : 'M'); break;
            case AL_ICE: if (r != 2) body[r][x] = (r == 0 && chest) || (r == 1 && x == 7) ? 'N' : (x == 6 || x == 10) ? 'D' : 'M'; break;
            }
        }
    // the gas mask's hose runs from the mouthpiece down across the chest
    if (hoseX >= 1) { body[0][hoseX] = 'q'; body[1][hoseX - 1] = 'q'; }
    Color pal[128];
    memset(pal, 0, sizeof pal);
    Color skin = hex(0xf2c6a0), shirt = hex(O->c[0]), over = O->c[1] ? hex(O->c[1]) : shd(shirt, 0.72f), hat = hex(H->c[0]);
    pal['o'] = hex(0x1b1424); pal['s'] = skin; pal['S'] = pal['I'] = shd(skin, 0.85f); pal['e'] = hex(0x1b1424); pal['x'] = hex(0x1b1424);
    pal['w'] = hex(0xffffff); pal['y'] = hex(0xffd84a); pal['m'] = hex(0x5a4030); pal['i'] = hex(0x5a3a22);
    pal['h'] = hat; pal['H'] = shd(hat, 0.72f); pal['B'] = hex(H->c[1]);
    pal['a'] = shirt; pal['A'] = over; pal['b'] = hex(O->c[2]); pal['l'] = hex(O->c[3]); pal['k'] = hex(O->c[4]);
    pal['p'] = over; pal['P'] = hex(O->c[5]);
    pal['r'] = hex(M->c[0]); pal['c'] = hex(0xc8b890); pal['C'] = hex(0xa89868);
    pal['g'] = hex(0x7a4a26); pal['G'] = hex(0xff7a30);
    pal['q'] = hex(0x1e2026); pal['Q'] = hex(0x6a6e78); pal['v'] = hex(0xb0dce4); pal['V'] = hex(0x5a96a6);
    pal['R'] = M->c[1] ? hex(M->c[1]) : shd(hex(M->c[0]), 0.7f);
    { Color lens = hex(F->c[0]); pal['U'] = lens; pal['u'] = (Color){(unsigned char)fminf(255, lens.r + 70), (unsigned char)fminf(255, lens.g + 70), (unsigned char)fminf(255, lens.b + 70), 255}; }
    static const unsigned AC[9][3] = {{0, 0, 0}, {0x8a5a34, 0xc89a5a, 0x6a4426}, {0x5a3e2a, 0x7a5a40, 0x3a2618}, {0xa8acb8, 0xe8ecf8, 0x6a6e7a}, {0x5a5e6a, 0xa8acb8, 0x3a3e4a},
                                      {0x7a5a3a, 0xa07a50, 0x4e3420}, {0xe8e0cc, 0xfffaf0, 0xa89c84}, {0x8a8894, 0xd8d6de, 0x4a4854}, {0xc8d4e4, 0xf4f8ff, 0x7a8aa0}};
    pal['M'] = hex(AC[A->look][0]); pal['N'] = hex(AC[A->look][1]); pal['D'] = hex(AC[A->look][2]);
    if (hood) { pal['c'] = hex(M->c[0]); pal['C'] = shd(pal['c'], 0.84f); }
    static const struct { unsigned char blank, leg; } FR[6] = {{0, 0}, {1, 0}, {1, 1}, {0, 2}, {1, 3}, {0, 2}};
    for (int f = 0; f < 6; f++) {
        const char *rows[16];
        int n = 0;
        if (FR[f].blank) rows[n++] = "................";
        for (int r = 0; r < 10; r++) rows[n++] = head[r];
        for (int r = 0; r < (FR[f].blank ? 3 : 4); r++) rows[n++] = body[r];
        rows[n++] = WLEGS[FR[f].leg][0]; rows[n++] = WLEGS[FR[f].leg][1];
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                unsigned char c = (unsigned char)rows[y][x];
                out[f][y * 16 + x] = c < 128 ? pal[c] : (Color){0, 0, 0, 0};
            }
    }
}

static Color frames[6][256];

void wardrobe_frames(const unsigned char wear[WR_COUNT], int armor, bool masked, Color out[6][256]) { compose(out, wear, armor, masked); }

void wardrobe_apply(void) {
    for (int s = 0; s < WR_COUNT; s++) if (P.wear[s] >= WEAR_COUNT || WEAR[P.wear[s]].slot != s) P.wear[s] = WEAR_DEFAULT[s];
    if (P.armor >= ARMOR_COUNT) P.armor = 0;
    for (int m = 0; m < 2; m++) {
        compose(frames, P.wear, P.armorHp > 0 ? P.armor : 0, m);
        for (int f = 0; f < 6; f++) gfx_patch(CHSPR[m ? CH_PLAYERM : CH_PLAYER] + f, frames[f]);
    }
}

// shop window figure: bandana down, bandana up
void wardrobe_preview(const unsigned char wear[WR_COUNT], int armor) {
    static unsigned char last[WR_COUNT + 1];
    static bool have;
    if (have && !memcmp(last, wear, WR_COUNT) && last[WR_COUNT] == armor) return;
    memcpy(last, wear, WR_COUNT); last[WR_COUNT] = (unsigned char)armor; have = true;
    for (int m = 0; m < 2; m++) {
        compose(frames, wear, armor, m);
        gfx_patch(SP_C_PREVIEW + m, frames[0]);
    }
}

bool wear_owned(int id) { return id >= 0 && id < WEAR_COUNT && (P.ownWear >> id & 1); }
void wear_give(int id) { if (id >= 0 && id < WEAR_COUNT) P.ownWear |= 1ull << id; }
void wear_put_on(int id) {
    if (id < 0 || id >= WEAR_COUNT) return;
    wear_give(id);
    P.wear[WEAR[id].slot] = (unsigned char)id;
    wardrobe_apply();
}

void wardrobe_new(void) {
    P.ownWear = 0;
    for (int s = 0; s < WR_COUNT; s++) { P.wear[s] = WEAR_DEFAULT[s]; wear_give(WEAR_DEFAULT[s]); }
    for (int i = 0; i < WEAR_COUNT; i++) if (WEAR[i].price == 0 && WEAR[i].stock == ST_ALL) wear_give(i);   // "No Hat" and the like are nobody's to sell
    P.armor = 0; P.armorHp = 0;
}

// ---------------------------------------------------------------- armour
void armor_put_on(int id) {
    if (id <= 0 || id >= ARMOR_COUNT) { P.armor = 0; P.armorHp = 0; }
    else { P.armor = (unsigned char)id; P.armorHp = ARMORS[id].hp; }
    wardrobe_apply();
}

float armor_slow(void) { return P.armor && P.armorHp > 0 ? ARMORS[P.armor].slow : 0; }

int armor_mend_cost(void) {
    if (!P.armor || P.armorHp <= 0) return 0;
    const ArmorDef *a = &ARMORS[P.armor];
    float miss = 1 - P.armorHp / a->hp;
    if (miss < 0.01f) return 0;
    int c = (int)ceilf(a->price * 0.3f * miss);
    return c < 1 ? 1 : c;
}

// returns what gets through
float armor_absorb(float dmg) {
    if (!P.armor || P.armorHp <= 0 || dmg <= 0) return dmg;
    const ArmorDef *a = &ARMORS[P.armor];
    float take = fminf(dmg, P.armorHp);
    P.armorHp -= take;
    dmg -= take;
    P.armorFlash = 0.3f;
    Vector2 c = {P.pos.x, P.pos.y - 7};
    bool metal = a->look == AL_STEEL || a->look == AL_BOILER;
    part_burst(c, metal ? 7 : 5, metal ? 110 : 70, 0.3f, 1.4f, metal ? rgba(255, 236, 170, 255) : rgba(150, 110, 70, 255), metal ? PA_SPARK : PA_SQUARE);
    sfx(SFX_wall, metal ? 0.55f : 0.4f, metal ? 1.7f : 1.1f);
    if (P.armorHp <= 0.01f) {
        P.armorHp = 0;
        ui_msg(TextFormat("Your %s is done for.", a->name));
        part_burst(c, 14, 120, 0.7f, 2.2f, metal ? rgba(170, 176, 190, 255) : rgba(120, 84, 50, 255), PA_SQUARE);
        sfx(SFX_wall, 0.8f, 0.6f);
        shake_add(4);
        P.armor = 0;
        wardrobe_apply();
        ui_hint(14, "Armor takes the hits before you do, until it breaks. An armorer can mend it while it still holds together.");
    }
    return dmg;
}

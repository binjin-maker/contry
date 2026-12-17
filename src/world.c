#include "game.h"

unsigned char ter[MAP_H][MAP_W], tvar[MAP_H][MAP_W], wal[MAP_H][MAP_W], obj[MAP_H][MAP_W], ost[MAP_H][MAP_W], dec[MAP_H][MAP_W], tfl[MAP_H][MAP_W];
unsigned short bldAt[MAP_H][MAP_W];
Building bld[MAX_BLD];
int nbld;
Poi pois[MAX_POI];
int npoi;
Spawn spawns[MAX_SPAWN];
int nspawn;
Vector2 rpts[MAX_RP];
int nrpts;
short coachPath[2][MAX_CP];
int coachPathN[2];
Vector2 coachPt[2][MAX_CPT];
int coachPtN[2];

int roostGateX, roostGateY;
int worldCountry;

Town towns[NTOWN] = {
    {"Dry Gulch", TX_GULCH, TY_GULCH, 34, 1, 0}, {"Copperhead", TX_COPPER, TY_COPPER, 34, 2, 0}, {"San Lazaro", TX_LAZARO, TY_LAZARO, 34, 3, 0},
    {"Perdition", TX_PERDITION, TY_PERDITION, 30, 3, 1}, {"Fort Caldwell", TX_FORT, TY_FORT, 24, 2, 0}, {"Hole in the Wall", TX_HOLE, TY_HOLE, 30, 3, 1},
    {"Calavera", TX_CALAVERA, TY_CALAVERA, 30, 3, 1},
    // 1.13.0: Runner's Canyon, the North and the Back Country (the first two are placed by the canyon's shape)
    {"Runner's Rest", 0, 0, 30, 3, 0}, {"Bonanza City", 0, 0, 46, 5, 0}, {"Elk Creek", WX(190), 370, 34, 4, 0}, {"Timberline", WX(700), 196, 36, 5, 0},
    {"Hellgate", WX(380), 116, 32, 5, 1}, {"Rimrock", 210, WY(300), 34, 4, 0}, {"Coldwater", 120, WY(520), 28, 4, 0},
    // 1.15.0: the Grand Canyon's south rim, its blue-green springs and its north rim lodge, and the dunes' one town
    {"Vermilion", 372, 1728, 34, 5, 0}, {"Havasu Springs", 66, 1070, 26, 5, 0}, {"Kaibab Lodge", 344, 262, 30, 5, 0}, {"Mirage", 1236, 1478, 30, 4, 0},
    // 1.16.0: Overland Country, through the tunnel at the top of the North
    {"Tamarack", 620, 2300, 34, 4, 0}, {"Kettle Creek", 240, 1990, 30, 4, 0}, {"Ironwood", 340, 1430, 34, 4, 0}, {"Whitecap", 980, 1500, 40, 5, 0},
    {"Black Ice", 1170, 990, 32, 5, 1}, {"Fort Ermine", 380, 830, 24, 5, 0}, {"Northstar", 760, 320, 34, 5, 0},
    {"Snowshoe", 510, 1600, 28, 4, 0}, {"Hoarfrost", 320, 1160, 32, 5, 0}, {"Caribou Crossing", 700, 1060, 32, 5, 0},
    {"Last Chance", 1000, 615, 40, 5, 0}, {"Coldfoot", 210, 175, 28, 5, 1}, {"Ptarmigan", 950, 2110, 28, 4, 0},
};

static const struct { const char *name; short x, y; unsigned char kind, tier, story; } POIDEF[] = {
    {"Rustler's Gulch", WX(WSC(154)), WY(WSC(264)), PO_CAMP, 1, 0},
    {"Silver Lode Mine", WX(WSC(250)), WY(WSC(56)), PO_MINE, 2, 1},
    {"Whistle Stop", TX_WHISTLE, RAIL_Y - 6, PO_DEPOT, 2, 2},
    {"Mission San Miguel", WX(WSC(226)), WY(WSC(322)), PO_MISSION, 3, 3},
    {"Ike's Salt Camp", WX(WSC(432)), WY(WSC(338)), PO_SALT, 3, 4},
    {"Vulture's Roost", WX(WSC(506)), WY(WSC(66)), PO_ROOST, 4, 6},
    {"Coyote Rock", WX(WSC(66)), WY(WSC(168)), PO_CAMP, 1, 255},
    {"Dead Man's Wash", WX(WSC(196)), WY(WSC(190)), PO_CAMP, 1, 255},
    {"Lone Pine Camp", WX(WSC(84)), WY(WSC(286)), PO_CAMP, 1, 255},
    {"Hangman's Tree", WX(WSC(178)), WY(WSC(116)), PO_CAMP, 1, 255},
    {"Buzzard Gulch", WX(WSC(236)), WY(WSC(132)), PO_CAMP, 2, 255},
    {"Bone Canyon", WX(WSC(356)), WY(WSC(58)), PO_BIGCAMP, 2, 255},
    {"Broken Wheel", WX(WSC(262)), WY(WSC(240)), PO_CAMP, 2, 255},
    {"Cutthroat Camp", WX(WSC(300)), WY(WSC(266)), PO_CAMP, 2, 255},
    {"Sorrow", WX(WSC(334)), WY(WSC(188)), PO_GHOST, 3, 255},
    {"Scorpion Flats", WX(WSC(384)), WY(WSC(250)), PO_BIGCAMP, 3, 255},
    {"Widow's Peak", WX(WSC(446)), WY(WSC(150)), PO_BIGCAMP, 3, 255},
    {"Smuggler's Hole", WX(WSC(474)), WY(WSC(302)), PO_BIGCAMP, 3, 255},
    {"Red Rock Arch", WX(WSC(424)), WY(WSC(58)), PO_CAMP, 3, 255},
    {"Snake Den", WX(WSC(522)), WY(WSC(182)), PO_BIGCAMP, 4, 255},
    {"Bar-T Ranch", WX(WSC(66)), WY(WSC(240)), PO_RANCH, 1, 255},
    {"Mustang Valley", WX(WSC(52)), WY(WSC(338)), PO_HORSES, 1, 255},
    {"Mirage Oasis", WX(WSC(252)), WY(WSC(204)), PO_OASIS, 2, 255},
    {"Drifter's Rest", WX(WSC(208)), WY(WSC(246)), PO_REST, 1, 255},
    {"Halfway Camp", WX(WSC(244)), WY(WSC(112)), PO_REST, 2, 255},
    {"Trail's End", WX(WSC(428)), WY(WSC(262)), PO_REST, 3, 255},
    // 1.12.0: filling the country the spread left empty
    {"Lost Wagon", WX(90), WY(112), PO_CAMP, 1, 255},
    {"Eagle's Nest", WX(330), WY(62), PO_BIGCAMP, 2, 255},
    {"Hellfire Pass", WX(856), WY(300), PO_BIGCAMP, 4, 255},
    {"Cottonwood Rest", WX(64), WY(470), PO_REST, 1, 255},
    {"Rattlesnake Flats", WX(420), WY(602), PO_CAMP, 2, 255},
    {"Dead Horse Springs", WX(846), WY(572), PO_OASIS, 3, 255},
};
#define NPOIDEF ((int)(sizeof POIDEF / sizeof POIDEF[0]))

static const struct { const char *name; short x, y; unsigned char tier; } REG[] = {
    {"Dry Gulch Basin", WX(WSC(118)), WY(WSC(214)), 1}, {"Bar-T Prairie", WX(WSC(60)), WY(WSC(310)), 1}, {"Fort Road", WX(WSC(150)), WY(WSC(110)), 1}, {"Copper Hills", WX(WSC(300)), WY(WSC(70)), 2},
    {"The Devil's Anvil", WX(WSC(290)), WY(WSC(205)), 2}, {"Rio Lazaro", WX(WSC(300)), WY(WSC(330)), 2}, {"Whistle Flats", WX(WSC(400)), WY(WSC(120)), 2}, {"The Salt Sea", WX(WSC(430)), WY(WSC(335)), 3},
    {"The Badlands", WX(WSC(470)), WY(WSC(215)), 3}, {"Vulture Mesa", WX(WSC(510)), WY(WSC(80)), 4}, {"La Frontera", WX(WSC(150)), WY(WSC(352)), 3},
    {"Runner's Canyon", 830, 1720, 3}, {"The Sandsea", 960, 1260, 4}, {"Runner's Canyon", 900, 820, 4}, {"Goldmine Pass", 580, 1300, 4},
    {"Bonanza Valley", 900, 480, 4}, {"Elk Creek Country", 640, 380, 4}, {"The Timberlands", 1150, 200, 5}, {"Hellgate Hills", 820, 110, 5}, {"Black Lake", 760, 290, 4},
    {"Rimrock Valley", 210, 2220, 4}, {"Coldwater Flats", 130, 2440, 3}, {"The Crags", 310, 2030, 5},
    // 1.15.0: the Grand Canyon, north to south, and the dunes
    {"Kaibab Plateau", 360, 280, 5}, {"Thunder River", 140, 200, 5}, {"Marble Canyon", 270, 600, 5}, {"The Inner Gorge", 190, 900, 5},
    {"Havasu Canyon", 70, 1060, 5}, {"Granite Rapids", 200, 1250, 5}, {"Bright Angel", 290, 1460, 5}, {"The South Rim", 370, 1690, 5}, {"Hermit Basin", 130, 1800, 5},
    {"The Mirage Dunes", 1220, 1450, 4}, {"Glass Flats", 1220, 1780, 4},
};
_Static_assert(sizeof REG / sizeof REG[0] == NREG, "one entry per region");

static const unsigned char BLD_ROLE[BK_COUNT] = {
    [BK_SHERIFF] = RO_SHERIFF, [BK_MARSHAL] = RO_SHERIFF, [BK_SALOON] = RO_SALOON, [BK_CANTINA] = RO_SALOON, [BK_STORE] = RO_STORE, [BK_TIENDA] = RO_STORE,
    [BK_GUNSMITH] = RO_GUNS, [BK_BANK] = RO_BANK, [BK_BIGBANK] = RO_BANK, [BK_DOCTOR] = RO_DOC, [BK_STABLE] = RO_STABLE, [BK_DEPOT] = RO_STAGE,
    [BK_GARAGE] = RO_GARAGE, [BK_PAWN] = RO_FENCE, [BK_STATION] = RO_STAGE, [BK_HOTEL] = RO_HOTEL,
    [BK_TAILOR] = RO_TAILOR, [BK_SASTRE] = RO_TAILOR, [BK_ARMORY] = RO_ARMOR, [BK_ARMERIA] = RO_ARMOR,
};

// ---------------------------------------------------------------- noise
static unsigned ws;
static unsigned wr(void) { ws = ws * 1664525u + 1013904223u; return ws >> 8; }
static float wrf(void) { return (wr() & 0xffff) / 65536.f; }
static int wri(int a, int b) { return a + (int)(wr() % (unsigned)(b - a + 1)); }
static float h2(int x, int y, unsigned s) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xffffff) / 16777216.f;
}
static float vnoise(float x, float y, unsigned s) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = h2(xi, yi, s), b = h2(xi + 1, yi, s), c = h2(xi, yi + 1, s), d = h2(xi + 1, yi + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float fbm(float x, float y, unsigned s) { return vnoise(x, y, s) * 0.55f + vnoise(x * 2.1f, y * 2.1f, s + 7) * 0.3f + vnoise(x * 4.3f, y * 4.3f, s + 13) * 0.15f; }
// The mountains along every county's edge wander in and out instead of running in even bands: this is how far, here,
// the edge counts as nearer (+) or further (-). The edge itself always keeps two tiles of rock.
static float edge_wob(int x, int y) { return (vnoise(x / 85.f, y / 85.f, 7011) - 0.5f) * 36 + (fbm(x / 24.f, y / 24.f, 7001) - 0.5f) * 40 + (vnoise(x / 6.f, y / 6.f, 7003) - 0.5f) * 5; }
static bool edge_solid(int e, int x, int y, float band) { return e < 2 || e - edge_wob(x, y) * 0.6f < band; }
// near a county's edge the rock takes over, strongly at the edge and fading inward over a distance that wanders;
// a town's or a landmark's own clearing still wins
static float edge_push(int e, int x, int y, float band) { float ee = e - edge_wob(x, y); return ee < band ? (band - ee) * 0.09f : 0; }
static bool inb(int x, int y) { return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H; }
#define LX(x) ((x) - WEST_X)
#define LY(y) ((y) - WEST_Y)
static bool in_west(int x, int y) { return x >= WEST_X && y >= WEST_Y; }
static float ell(int x, int y, float cx, float cy, float rx, float ry) { float a = (x - cx) / rx, b = (y - cy) / ry; return a * a + b * b; }

int add_spawn(int type, int tx, int ty, int bldi, int town, int poi, int role, int flags) {
    if (nspawn >= MAX_SPAWN) return -1;
    spawns[nspawn] = (Spawn){(short)type, (short)tx, (short)ty, (short)bldi, -1, (unsigned char)town, (unsigned char)poi, (unsigned char)role, (unsigned char)flags, 0, 0, -1};
    return nspawn++;
}

static bool tile_free(int x, int y) { return inb(x, y) && !wal[y][x] && !obj[y][x] && ter[y][x] != T_WATER && !bldAt[y][x]; }

static bool put(int x, int y, int kind) {
    int wt = PROPDEF[kind].wt;
    for (int k = 0; k < wt; k++)
        if (!inb(x + k, y) || wal[y][x + k] || obj[y][x + k] || (tfl[y][x + k] & TF_DOOR)) return false;
    obj[y][x] = (unsigned char)kind;
    ost[y][x] = 0;
    for (int k = 1; k < wt; k++) obj[y][x + k] = PROPDEF[kind].col == 4 ? PR_BLOCK : PR_BLOCKLOW;
    if ((PROPDEF[kind].flags & PF_ROWUP) && y > 0)
        for (int k = 0; k < wt; k++) if (!obj[y - 1][x + k] && !wal[y - 1][x + k]) obj[y - 1][x + k] = PR_BLOCK;
    return true;
}

static void clear_rect(int x0, int y0, int x1, int y1, int t, int flag) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            if (!inb(x, y)) continue;
            wal[y][x] = 0; obj[y][x] = 0; dec[y][x] = 0;
            if (t >= 0 && !(tfl[y][x] & TF_ROAD)) ter[y][x] = (unsigned char)t;
            tfl[y][x] |= flag;
        }
}

static void disc(int cx, int cy, float r, int t, int flag, unsigned seed) {
    for (int y = cy - (int)r - 3; y <= cy + (int)r + 3; y++)
        for (int x = cx - (int)r - 3; x <= cx + (int)r + 3; x++) {
            if (!inb(x, y)) continue;
            float d = hypotf(x - cx, (y - cy) * 1.15f) + (vnoise(LX(x) / 4.f, LY(y) / 4.f, seed) - 0.5f) * 5;
            if (d > r) continue;
            wal[y][x] = 0;
            if (flag & TF_KEEP) { obj[y][x] = 0; dec[y][x] = 0; }
            if (t >= 0 && !(tfl[y][x] & TF_ROAD) && ter[y][x] != T_WATER) ter[y][x] = (unsigned char)t;
            tfl[y][x] |= flag;
        }
}

static int prop_for(char ch) {
    switch (ch) {
    case 'c': return PR_COUNTER; case 'r': return PR_REGISTER; case 'T': return PR_TELLER;
    case 's': return PR_SHELF_GOODS; case 'u': return PR_SHELF_BOTTLES; case 'g': return PR_SHELF_GUNS; case 'm': return PR_SHELF_MEDS;
    case 't': return PR_TABLE; case 'y': return PR_TABLE2; case 'o': return PR_STOOL; case 'p': return PR_PIANO; case 'b': return PR_BED; case 'd': return PR_DESK;
    case 'f': return PR_STOVE; case 'B': return PR_BARS; case 'C': return PR_CELLDOOR; case 'V': return PR_VAULT; case 'S': return PR_SAFE;
    case 'x': return PR_CRATE; case 'q': return PR_BARREL; case 'h': return PR_HAY; case 'w': return PR_DRAWERS; case 'e': return PR_PEW; case 'a': return PR_ALTAR;
    case 'v': return PR_ANVIL; case 'F': return PR_FENCE_V; case 'l': return PR_STRONGBOX; case '_': return PR_BLOCKLOW;
    case 'M': return PR_MANNEQUIN; case 'U': return PR_ARMORSTAND;
    }
    return 0;
}

static int civ_type(int town) {
    static const unsigned char A[] = {AT_MAN1, AT_MAN2, AT_MAN3, AT_MAN4, AT_MAN5, AT_WOMAN1, AT_WOMAN2, AT_WOMAN4, AT_MINER, AT_RICH};
    static const unsigned char L[] = {AT_VAQUERO, AT_SENORA, AT_VAQUERO, AT_SENORA, AT_MAN3, AT_MAN5, AT_WOMAN3, AT_RICH};
    static const unsigned char Pd[] = {AT_MAN3, AT_MINER, AT_VAQUERO, AT_WOMAN3, AT_MAN5, AT_MAN2};
    if (town == TN_LAZARO) return L[wr() % 8];
    if (town == TN_PERDITION || town == TN_HOLE || town == TN_HELLGATE) return Pd[wr() % 6];
    if (town == TN_RIMROCK || town == TN_COLDWATER) { static const unsigned char B[] = {AT_MAN3, AT_MAN1, AT_WOMAN2, AT_MINER, AT_MAN4, AT_WOMAN1, AT_VAQUERO}; return B[wr() % 7]; }
    if (town == TN_VERMILION || town == TN_HAVASU || town == TN_KAIBAB) { static const unsigned char G[] = {AT_MINER, AT_MAN3, AT_MAN1, AT_WOMAN2, AT_MINER, AT_MAN4, AT_WOMAN1, AT_RICH}; return G[wr() % 8]; }
    if (town == TN_MIRAGE) { static const unsigned char D[] = {AT_VAQUERO, AT_SENORA, AT_MAN5, AT_MINER, AT_MAN3, AT_WOMAN3}; return D[wr() % 6]; }
    if (town == TN_CALAVERA) return wr() % 2 ? L[wr() % 8] : Pd[wr() % 6];
    if (town == TN_COPPER && wr() % 3 == 0) return AT_MINER;
    return A[wr() % 10];
}

static bool rect_free(int x, int y, int w, int h, int margin) {
    for (int yy = y - margin; yy < y + h + margin; yy++)
        for (int xx = x - margin; xx < x + w + margin; xx++)
            if (!inb(xx, yy) || bldAt[yy][xx] || wal[yy][xx] || (tfl[yy][xx] & (TF_ROAD | TF_RAIL)) || ter[yy][xx] == T_WATER || ter[yy][xx] == T_BOARD) return false;
    return true;
}

static int place_building(int kind, int x, int y, int town, int tint, bool people) {
    if (nbld >= MAX_BLD) return -1;
    const BldDef *d = &BLD[kind];
    Building *b = &bld[nbld];
    *b = (Building){(short)x, (short)y, (unsigned char)kind, d->w, d->h, (unsigned char)town, (unsigned char)tint, BLD_ROLE[kind], 1.f, -1, -1, -100, 0, false};
    int role = b->role;
    for (int r = 0; r < d->h; r++)
        for (int c = 0; c < d->w; c++) {
            int tx = x + c, ty = y + r;
            if (!inb(tx, ty)) continue;
            char ch = d->rows[r][c];
            wal[ty][tx] = 0; obj[ty][tx] = 0; dec[ty][tx] = 0; ost[ty][tx] = 0;
            ter[ty][tx] = d->floor;
            tfl[ty][tx] = (tfl[ty][tx] & TF_TOWN) | TF_INSIDE | TF_KEEP;
            bldAt[ty][tx] = (unsigned short)(nbld + 1);
            if (ch == '#') { wal[ty][tx] = d->wall + 1; if (r == d->h - 1 && (BLDWIN[kind] >> c) & 1) tfl[ty][tx] |= TF_WINDOW; continue; }
            if (ch == 'D') { tfl[ty][tx] |= TF_DOOR; if (b->doorX < 0) b->doorX = (short)tx; continue; }
            int pr = prop_for(ch);
            if (pr) { obj[ty][tx] = (unsigned char)pr; continue; }
            if (!people && ch != 'J') continue;
            if (ch == 'K') {
                int t = AT_SHOPKEEP;
                switch (role) {
                case RO_GUNS: t = AT_GUNSMITH; break; case RO_SALOON: t = AT_BARTENDER; break; case RO_DOC: t = AT_DOC; break;
                case RO_BANK: t = AT_BANKER; break; case RO_STABLE: case RO_GARAGE: t = AT_SMITH; break;
                case RO_SHERIFF: t = kind == BK_MARSHAL ? AT_MARSHAL : AT_SHERIFF; break;
                case RO_STAGE: case RO_HOTEL: t = AT_CLERK; break; case RO_FENCE: t = AT_FENCE; break;
                case RO_TAILOR: t = AT_TAILOR; break; case RO_ARMOR: t = AT_ARMORER; break;
                }
                int si = add_spawn(t, tx, ty, nbld, town, 255, role, SF_INSIDE);
                if (b->keeper < 0) b->keeper = (short)si;
            } else if (ch == 'N') add_spawn(civ_type(town), tx, ty, nbld, town, 255, 0, SF_INSIDE | (wr() % 2 ? SF_SIT : 0));
            else if (ch == 'G') add_spawn(role == RO_BANK ? AT_GUARD : AT_BANDIT, tx, ty, nbld, town, 255, 0, SF_INSIDE | (role == RO_BANK ? 0 : SF_GANG));
            else if (ch == 'L') add_spawn(AT_SOLDIER, tx, ty, nbld, town, 255, 0, SF_INSIDE);
            else if (ch == 'J' && town < NTOWN && role == RO_SHERIFF) { towns[town].jailX = (short)tx; towns[town].jailY = (short)ty; }
        }
    if (town < NTOWN) {
        Town *t = &towns[town];
        int fx = b->doorX, fy = y + d->h;
        if (role == RO_SHERIFF) t->sheriff = (short)nbld;
        if (role == RO_BANK) t->bank = (short)nbld;
        if (role == RO_DOC) { t->docX = (short)fx; t->docY = (short)(fy + 1); }
    }
    return nbld++;
}

// ---------------------------------------------------------------- roads
static bool carveGravel, carveStraight;
static int carve(Vector2 a, Vector2 b, int halfw, unsigned seed, bool record) {
    float len = vdist(a, b);
    Vector2 dir = {(b.x - a.x) / len, (b.y - a.y) / len}, nrm = {-dir.y, dir.x};
    int first = nrpts;
    float lastRec = -100;
    for (float s = 0; s <= len; s += 0.5f) {
        float t = s / len;
        float w = carveStraight ? 0 : (vnoise(s / 13.f, seed * 0.37f, seed) - 0.5f) * 7.f * sinf(PI * t);
        float px = a.x + dir.x * s + nrm.x * w, py = a.y + dir.y * s + nrm.y * w;
        int cx = (int)roundf(px), cy = (int)roundf(py);
        for (int dy = -4; dy <= 4; dy++)
            for (int dx = -4; dx <= 4; dx++) {
                int x = cx + dx, y = cy + dy;
                if (!inb(x, y) || x < 3 || y < 3 || x > MAP_W - 4 || y > MAP_H - 4 || bldAt[y][x]) continue;
                float d = hypotf((float)dx, (float)dy);
                if (d <= 3.6f && wal[y][x] == W_CLIFF) { wal[y][x] = 0; ter[y][x] = T_ROCK; }
                if (d <= halfw + 0.3f) {
                    ter[y][x] = ter[y][x] == T_WATER || (carveGravel && ter[y][x] == T_BOARD) ? T_BOARD : carveGravel ? T_GRAVEL : T_ROAD;
                    tfl[y][x] |= TF_ROAD;
                    obj[y][x] = 0; dec[y][x] = 0;
                }
            }
        if (record && s - lastRec >= 5 && nrpts < MAX_RP) { rpts[nrpts++] = (Vector2){px * TILE + 8, py * TILE + 8}; lastRec = s; }
    }
    if (record && nrpts - first >= 2 && nRoadSeg < MAX_SEG) roadSeg[nRoadSeg++] = (RoadSeg){(short)first, (short)nrpts};
    return first;
}

static void coach_add(int r, int a, int b) {
    for (int i = a; i < b && coachPathN[r] < MAX_CP; i++) coachPath[r][coachPathN[r]++] = (short)i;
}

// ---------------------------------------------------------------- towns
static void street_furniture(int ti, int x0, int x1, int cy, int by, bool lamps) {
    Town *t = &towns[ti];
    for (int x = x0 - 1; x <= x1 + 1; x++) {
        if (!bldAt[cy - 2][x < 0 ? 0 : x]) continue;
        Building *b = &bld[bldAt[cy - 2][x] - 1];
        if (lamps && (x - x0) % 7 == 3 && abs(x - b->doorX) > 1) put(x, cy - 1, PR_LAMP);
    }
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        if (b->town != ti) continue;
        int fy = b->y + b->h;
        if (b->role == RO_SHERIFF) { put(b->doorX - 3, fy, PR_BOARD); put(b->doorX + 2, fy, PR_BARREL); }
        if (b->role == RO_SALOON) { put(b->doorX - 3, fy + 1, PR_HITCH); put(b->doorX + 3, fy + 1, PR_HITCH); put(b->doorX + 4, fy, PR_BARREL); put(b->doorX - 5, fy + 1, PR_TROUGH); }
        if (b->role == RO_STORE) { put(b->doorX + 2, fy, PR_CRATE); put(b->doorX + 3, fy, PR_BARREL); put(b->doorX - 2, fy, PR_CRATE); }
        if (b->role == RO_GUNS) put(b->doorX + 2, fy, PR_CRATE);
        if (b->role == RO_BANK) { put(b->doorX - 3, fy + 1, PR_HITCH); if (lamps) { put(b->doorX - 2, fy, PR_LAMP); put(b->doorX + 2, fy, PR_LAMP); } }
        if (b->role == RO_STAGE) { put(b->doorX + 3, fy + 1, PR_WAGON); put(b->doorX - 2, fy, PR_CRATE); }
        if (b->role == RO_DOC && lamps) put(b->doorX + 2, fy, PR_LAMP);
        if (b->role == RO_GARAGE) { put(b->doorX - 3, fy, PR_BARREL); put(b->doorX + 3, fy, PR_WHEEL); put(b->doorX + 4, fy, PR_CRATE); }
        if (b->role == RO_STABLE) {
            int cx0 = b->x + b->w + 1, cy0 = b->y + 1, cw = 8, chh = b->h - 1;
            for (int x = cx0; x < cx0 + cw; x++) { put(x, cy0, PR_FENCE_H); if (x != cx0 + 3 && x != cx0 + 4) put(x, cy0 + chh, PR_FENCE_H); }
            for (int y = cy0 + 1; y < cy0 + chh; y++) { put(cx0, y, PR_FENCE_V); put(cx0 + cw - 1, y, PR_FENCE_V); }
            for (int y = cy0 + 1; y < cy0 + chh; y++)
                for (int x = cx0 + 1; x < cx0 + cw - 1; x++) { ter[y][x] = T_SCRUB; tfl[y][x] |= TF_KEEP; }
            put(cx0 + 1, cy0 + 1, PR_HAY); put(cx0 + cw - 2, cy0 + 1, PR_TROUGH - 0);
            t->stableX = (short)(cx0 + cw / 2); t->stableY = (short)(cy0 + chh + 1);
            put(b->doorX - 3, fy, PR_HAY);
        }
    }
    (void)by;
}

static short townHalf[NTOWN], townRowA[NTOWN];
static bool townDoor[NTOWN][2];
// Where a road leaves a town built before it: out along the main street, past the last house and boot hill, on the side
// it is headed. Coming in over the rooftops cut the roads through the buildings.
static Vector2 town_door_ex(int ti, Vector2 toward, bool inbound) {
    Town *t = &towns[ti];
    int s = toward.x >= t->x ? 1 : 0;
    float h = townHalf[ti] ? townHalf[ti] : t->r;
    Vector2 end = {t->x + (s ? 1 : -1) * (h + 6), t->y + 1.f}, door = {t->x + (s ? 1 : -1) * (h + 15), t->y + 1.f};
    if (!townDoor[ti][s]) { townDoor[ti][s] = true; if (inbound) carve(door, end, 1, 900 + ti * 2 + s, true); else carve(end, door, 1, 900 + ti * 2 + s, true); }
    return door;
}
static Vector2 town_door(int ti, Vector2 toward) { return town_door_ex(ti, toward, false); }
// how wide a town's rows come out, worked out before it is built (the same sums gen_town does)
static int rows_half(const int *rowA, int nA, const int *rowB, int nB, int gap) {
    int wA = 0, wB = 0;
    for (int i = 0; i < nA; i++) wA += BLD[rowA[i]].w + gap;
    for (int i = 0; i < nB; i++) wB += BLD[rowB[i]].w + gap + (rowB[i] == BK_STABLE ? 9 : 0);
    wA -= gap; wB -= gap;
    return (wA > wB ? wA : wB) / 2 + 4;
}

static void gen_town(int ti, const int *rowA, int nA, const int *rowB, int nB, int tint, int gap) {
    Town *t = &towns[ti];
    int cx = t->x, cy = t->y;
    int wA = 0, wB = 0, hB = 0, hA = 0;
    for (int i = 0; i < nA; i++) { wA += BLD[rowA[i]].w + gap; if (BLD[rowA[i]].h > hA) hA = BLD[rowA[i]].h; }
    for (int i = 0; i < nB; i++) { wB += BLD[rowB[i]].w + gap + (rowB[i] == BK_STABLE ? 9 : 0); if (BLD[rowB[i]].h > hB) hB = BLD[rowB[i]].h; }
    wA -= gap; wB -= gap;
    int half = (wA > wB ? wA : wB) / 2 + 4;
    townHalf[ti] = (short)half; townRowA[ti] = (short)hA;
    int by = cy + 4 + hB - 1;
    for (int y = cy - hA - 10; y <= by + 12; y++)
        for (int x = cx - half - 12; x <= cx + half + 12; x++) {
            if (!inb(x, y)) continue;
            float d = ell(x, y, (float)cx, (cy + by) / 2.f - 1, half + 9.f, (by - cy + hA) / 2.f + 9.f) + (vnoise(LX(x) / 5.f, LY(y) / 5.f, 77 + ti) - 0.5f) * 0.35f;
            if (d > 1) continue;
            wal[y][x] = 0; obj[y][x] = 0; dec[y][x] = 0;
            tfl[y][x] |= TF_TOWN;
            if (!(tfl[y][x] & TF_ROAD) && ter[y][x] != T_WATER) ter[y][x] = T_DIRT;
        }
    for (int x = cx - half - 6; x <= cx + half + 6; x++) {
        for (int y = cy; y <= cy + 2; y++) { ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD | TF_TOWN; obj[y][x] = 0; wal[y][x] = 0; }
        for (int y = by + 2; y <= by + 3; y++) if (abs(x - cx) <= half) { ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD | TF_TOWN; obj[y][x] = 0; wal[y][x] = 0; }
    }
    for (int s = -1; s <= 1; s += 2)
        for (int y = cy; y <= by + 3; y++)
            for (int x = cx + s * (half + 1) - 1; x <= cx + s * (half + 1) + 1; x++) { ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD | TF_TOWN; obj[y][x] = 0; wal[y][x] = 0; }
    int x = cx - wA / 2, x0 = x;
    for (int i = 0; i < nA; i++) {
        const BldDef *d = &BLD[rowA[i]];
        place_building(rowA[i], x, cy - 1 - d->h, ti, tint, true);
        for (int k = -1; k <= d->w; k++) if (ter[cy - 1][x + k] != T_ROAD) ter[cy - 1][x + k] = T_BOARD;
        x += d->w + gap;
    }
    int x1 = x - gap;
    x = cx - wB / 2;
    for (int i = 0; i < nB; i++) {
        const BldDef *d = &BLD[rowB[i]];
        place_building(rowB[i], x, by - d->h + 1, ti, tint, true);
        for (int k = -1; k <= d->w; k++) ter[by + 1][x + k] = T_BOARD;
        x += d->w + gap + (rowB[i] == BK_STABLE ? 9 : 0);
    }
    street_furniture(ti, x0, x1, cy, by, !t->lawless);
    // houses in a loose ring
    static const int HK[3][3] = {{BK_HOUSEA, BK_HOUSEB, BK_HOUSEC}, {BK_ADOBEA, BK_ADOBEB, BK_ADOBEA}, {BK_CABIN, BK_HOUSEA, BK_CABIN}};
    int set = ti == TN_LAZARO || ti == TN_CALAVERA || ti == TN_MIRAGE || ti == TN_HAVASU ? 1 : (ti == TN_PERDITION || ti == TN_HOLE || ti == TN_HELLGATE || ti == TN_KAIBAB || ti >= NTOWN_MW) ? 2 : 0, placed = 0;
    for (int tries = 0; tries < 200 && placed < 6; tries++) {
        int k = HK[set][wr() % 3];
        const BldDef *d = &BLD[k];
        int hx = cx + wri(-half - 4, half + 4 - d->w);
        int hy = (wr() & 1) ? cy - hA - 6 - d->h - wri(0, 3) : by + 6 + wri(0, 3);
        if (!rect_free(hx, hy, d->w, d->h + 1, 2)) continue;
        bool people = k != BK_CABIN;
        int bi = place_building(k, hx, hy, ti, tint, people);
        if (bi >= 0 && k == BK_CABIN) add_spawn(civ_type(ti), hx + 1, hy + 3, bi, ti, 255, 0, SF_INSIDE);
        placed++;
    }
    // landmarks
    int lx = cx - half - 3;
    put(lx, cy - 3, PR_WATERTOWER); put(lx - 3, cy - 2, PR_WINDMILL); put(lx + 1, cy + 5, PR_WELL);
    put(cx + half + 4, cy - 1, PR_SIGNPOST);
    if (ti == TN_GULCH || ti == TN_PERDITION || ti == TN_CALAVERA) put(cx - half + 1, cy + 4, PR_GALLOWS);
    // boot hill
    int gx = cx + half + 6, gy = cy - 9;
    for (int i = 0; i < 8; i++) {
        int px = gx + (i % 4) * 2, py = gy + (i / 4) * 2;
        if (tile_free(px, py) && !(tfl[py][px] & TF_ROAD)) put(px, py, (wr() & 1) ? PR_TOMB1 : PR_TOMB2);
    }
    // people on the street
    int nciv = ti == TN_PERDITION || ti == TN_CALAVERA || ti == TN_HELLGATE ? 9 : ti == TN_BONANZA ? 16 : 10;
    for (int i = 0; i < nciv; i++) add_spawn(civ_type(ti), cx + wri(-half, half), cy + wri(0, 2), -1, ti, 255, 0, SF_WANDER);
    // a few more faces (placed without touching the world's dice, so the map stays as it was)
    static const short MORE[NTOWN][4] = {{AT_MAN2, AT_WOMAN1, AT_MAN4, AT_WOMAN3}, {AT_MINER, AT_MAN1, AT_WOMAN2, AT_MINER}, {AT_VAQUERO, AT_SENORA, AT_MAN3, AT_SENORA}, {AT_MAN5, AT_MAN3, AT_MAN1, AT_WOMAN4}, {AT_MAN2, AT_WOMAN1, AT_MAN4, AT_MAN5}, {AT_MAN5, AT_MAN3, AT_VAQUERO, AT_MAN2}, {AT_VAQUERO, AT_SENORA, AT_MAN5, AT_VAQUERO},
                                         {AT_MINER, AT_MAN3, AT_WOMAN2, AT_MAN5}, {AT_RICH, AT_WOMAN1, AT_RICH, AT_WOMAN4}, {AT_MAN1, AT_WOMAN2, AT_MAN2, AT_WOMAN1}, {AT_MAN3, AT_MAN4, AT_MINER, AT_WOMAN3}, {AT_MAN5, AT_MAN3, AT_MINER, AT_MAN2}, {AT_MAN3, AT_WOMAN2, AT_MINER, AT_WOMAN4}, {AT_MAN1, AT_WOMAN3, AT_MAN4, AT_WOMAN2},
                                         {AT_MINER, AT_RICH, AT_WOMAN2, AT_MAN3}, {AT_MAN1, AT_WOMAN4, AT_MINER, AT_WOMAN1}, {AT_MAN4, AT_MAN3, AT_MINER, AT_WOMAN2}, {AT_VAQUERO, AT_SENORA, AT_MAN5, AT_WOMAN3},
                                         {AT_MAN3, AT_WOMAN1, AT_MINER, AT_WOMAN2}, {AT_MAN1, AT_WOMAN3, AT_MAN4, AT_WOMAN1}, {AT_MINER, AT_MINER, AT_MAN5, AT_WOMAN4}, {AT_RICH, AT_WOMAN2, AT_MAN2, AT_WOMAN1},
                                         {AT_MAN5, AT_MAN3, AT_MAN2, AT_WOMAN4}, {AT_MAN3, AT_MAN4, AT_WOMAN2, AT_MAN1}, {AT_MINER, AT_MAN3, AT_WOMAN3, AT_RICH},
                                         {AT_MAN3, AT_WOMAN2, AT_MAN5, AT_WOMAN1}, {AT_MAN4, AT_MAN1, AT_WOMAN3, AT_MAN3}, {AT_MAN2, AT_WOMAN4, AT_MAN5, AT_WOMAN2},
                                         {AT_MINER, AT_RICH, AT_MINER, AT_WOMAN1}, {AT_MINER, AT_MAN5, AT_MINER, AT_MAN3}, {AT_MAN1, AT_WOMAN2, AT_MAN4, AT_WOMAN3}};
    for (int i = 0; i < 4; i++) {
        unsigned hv = (unsigned)(ti * 7919 + i * 104729 + 12345) * 2654435761u;
        add_spawn(MORE[ti][i], cx - half + (int)((hv >> 8) % (unsigned)(2 * half + 1)), cy + (int)((hv >> 20) % 3), -1, ti, 255, 0, SF_WANDER);
    }
    if (!t->lawless) {
        add_spawn(AT_DEPUTY, cx - 6, cy + 1, -1, ti, 255, 0, SF_WANDER);
        add_spawn(AT_DEPUTY, cx + 8, cy + 1, -1, ti, 255, 0, SF_WANDER);
        if (t->tier >= 2) add_spawn(AT_DEPUTY, cx, by + 2, -1, ti, 255, 0, SF_WANDER);
    }
    t->r = (short)(half + 12);
}

static void palisade(int x0, int y0, int x1, int y1, int gateX, int gateW) {
    for (int x = x0; x <= x1; x++) { wal[y0][x] = W_LOG; if (x < gateX || x >= gateX + gateW) wal[y1][x] = W_LOG; }
    for (int y = y0; y <= y1; y++) { wal[y][x0] = W_LOG; wal[y][x1] = W_LOG; }
}

static void gen_fort(void) {
    Town *t = &towns[TN_FORT];
    int cx = t->x, cy = t->y;
    int x0 = cx - 17, x1 = cx + 17, y0 = cy - 12, y1 = cy + 10;
    clear_rect(x0 - 3, y0 - 3, x1 + 3, y1 + 6, T_DIRT, TF_TOWN | TF_KEEP);
    palisade(x0, y0, x1, y1, cx - 1, 3);
    for (int y = y1 - 2; y <= y1 + 6; y++) for (int x = cx - 1; x <= cx + 1; x++) { ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD; }
    place_building(BK_MARSHAL, cx - 4, y0 + 2, TN_FORT, 0, true);
    place_building(BK_BARRACKS, x0 + 2, y0 + 3, TN_FORT, 0, true);
    place_building(BK_BARRACKS, x1 - 10, y0 + 3, TN_FORT, 0, true);
    place_building(BK_STORE, x0 + 3, y1 - 9, TN_FORT, 0, true);
    place_building(BK_DOCTOR, x1 - 9, y1 - 8, TN_FORT, 0, true);
    Building *m = &bld[t->sheriff];
    put(m->doorX - 3, m->y + m->h, PR_BOARD);
    put(cx, cy + 3, PR_FLAG);
    put(cx - 8, cy + 3, PR_HITCH); put(cx + 7, cy + 3, PR_HITCH); put(cx + 9, cy + 3, PR_TROUGH);
    put(x1 - 3, y1 - 2, PR_CRATE); put(x1 - 4, y1 - 2, PR_CRATE); put(x1 - 3, y1 - 3, PR_BARREL); put(x0 + 2, y1 - 1, PR_HAY);
    for (int i = 0; i < 2; i++) put(cx - 3 + i * 6, y1 + 1, PR_LAMP);
    add_spawn(AT_SOLDIER, cx - 2, y1 + 2, -1, TN_FORT, 255, 0, 0);
    add_spawn(AT_SOLDIER, cx + 2, y1 + 2, -1, TN_FORT, 255, 0, 0);
    for (int i = 0; i < 4; i++) add_spawn(AT_SOLDIER, cx + wri(-10, 10), cy + wri(2, 6), -1, TN_FORT, 255, 0, SF_WANDER);
    add_spawn(AT_MAN3, cx + 4, cy + 5, -1, TN_FORT, 255, 0, SF_WANDER);
    t->stableX = (short)(cx + 7); t->stableY = (short)(cy + 5);
    t->r = 26;
}

// ---------------------------------------------------------------- points of interest
static void gang(int pi, int cx, int cy, int tier, bool big, int r) {
    static const unsigned char T[5][8] = {
        {AT_BANDIT, AT_BANDIT, AT_KNIFER, AT_BANDIT, AT_KNIFER, AT_BANDIT, AT_BANDIT, AT_KNIFER},
        {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_KNIFER, AT_BANDIT, AT_RIFLEMAN, AT_BANDIT, AT_SHOTGUNNER},
        {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_DYNAMITER, AT_BRUTE, AT_RIFLEMAN, AT_BANDIT, AT_SHOTGUNNER},
        {AT_RIFLEMAN, AT_SHARP, AT_BRUTE, AT_DYNAMITER, AT_SHOTGUNNER, AT_SHARP, AT_BRUTE, AT_RIFLEMAN},
        {AT_SHARP, AT_BRUTE, AT_SHARP, AT_DYNAMITER, AT_RIFLEMAN, AT_BRUTE, AT_SHOTGUNNER, AT_SHARP},
    };
    if (tier > 5) tier = 5;
    int n = (big ? 6 : 3) + (tier > 1) + (tier > 2) + (tier > 4) * 2;
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 20; k++) {
            int x = cx + wri(-r, r), y = cy + wri(-r, r);
            if (!tile_free(x, y)) continue;
            add_spawn(T[tier - 1][i % 8], x, y, -1, 255, pi, 0, SF_GANG | SF_WANDER);
            break;
        }
    }
}

static void camp_props(int cx, int cy, int tier, bool big) {
    put(cx, cy, PR_CAMPFIRE);
    put(cx - 4, cy - 2, PR_TENT); put(cx + 3, cy - 3, tier > 2 ? PR_TENT2 : PR_TENT);
    put(cx - 2, cy + 2, PR_BEDROLL); put(cx + 2, cy + 1, PR_BEDROLL);
    put(cx + 5, cy, PR_CRATE); put(cx + 5, cy + 1, PR_BARREL);
    put(cx - 5, cy + 2, PR_HITCH);
    put(cx - 1, cy - 4, PR_STRONGBOX);
    if (big) {
        put(cx - 8, cy - 3, PR_TENT2); put(cx + 7, cy + 3, PR_TENT); put(cx - 7, cy + 4, PR_WAGON);
        put(cx + 6, cy - 5, PR_CAMPFIRE); put(cx + 8, cy - 1, PR_TNT); put(cx + 4, cy + 5, PR_CRATE); put(cx - 3, cy + 5, PR_HAY);
        put(cx + 9, cy - 4, PR_STRONGBOX);
    }
    if (tier > 2) put(cx - 6, cy - 5, PR_TNT);
}

static void cave_disc(float cx, float cy, float rx, float ry, unsigned seed);

static void build_poi(Poi *p, int pi, int i) {
        int cx = p->x, cy = p->y;
        switch (p->kind) {
        case PO_CAMP: disc(cx, cy, 8, -1, TF_KEEP, 300 + i); camp_props(cx, cy, p->tier, false); gang(pi, cx, cy, p->tier, false, 5); break;
        case PO_BIGCAMP: {
            disc(cx, cy, 12, -1, TF_KEEP, 300 + i); camp_props(cx, cy, p->tier, true);
            int bi = rect_free(cx - 12, cy + 1, 6, 5, 0) ? place_building(BK_CABIN, cx - 12, cy + 1, 255, 1, true) : -1;
            if (bi >= 0) spawns[nspawn - 1].poi = (unsigned char)pi;
            gang(pi, cx, cy, p->tier, true, 8);
        } break;
        case PO_RANCH: {
            disc(cx, cy, 13, T_SCRUB, TF_KEEP, 300 + i);
            int bi = place_building(BK_HOUSEB, cx - 3, cy - 7, 255, 0, true);
            (void)bi;
            for (int x = cx - 9; x <= cx + 8; x++) { put(x, cy + 2, PR_FENCE_H); if (abs(x - cx) > 1) put(x, cy + 9, PR_FENCE_H); }
            for (int y = cy + 3; y < cy + 9; y++) { put(cx - 9, y, PR_FENCE_V); put(cx + 8, y, PR_FENCE_V); }
            put(cx + 7, cy - 5, PR_WINDMILL); put(cx + 5, cy - 3, PR_WELL); put(cx - 7, cy - 3, PR_HAY); put(cx - 8, cy - 3, PR_HAY); put(cx - 6, cy - 1, PR_WAGON);
            for (int k = 0; k < 6; k++) add_spawn(AT_COW, cx + wri(-7, 6), cy + wri(4, 7), -1, 255, pi, 0, SF_WANDER);
            for (int k = 0; k < 4; k++) add_spawn(AT_CHICKEN, cx + wri(-5, 5), cy + wri(-1, 1), -1, 255, pi, 0, SF_WANDER);
            add_spawn(AT_MAN3, cx + 1, cy, -1, 255, pi, 0, SF_WANDER);
            add_spawn(AT_WOMAN2, cx - 2, cy + 1, -1, 255, pi, 0, SF_WANDER);
        } break;
        case PO_GHOST: {
            disc(cx, cy, 14, T_DIRT, TF_KEEP, 300 + i);
            place_building(BK_HOUSEA, cx - 11, cy - 6, 255, 1, false); place_building(BK_CABIN, cx - 2, cy - 7, 255, 1, false);
            place_building(BK_HOUSEC, cx + 6, cy - 6, 255, 1, false); place_building(BK_CABIN, cx - 9, cy + 4, 255, 1, false);
            put(cx + 2, cy + 3, PR_WELL); put(cx + 8, cy + 4, PR_DEADTREE); put(cx - 3, cy + 5, PR_WAGON); put(cx + 5, cy + 6, PR_GALLOWS);
            for (int k = 0; k < 6; k++) put(cx + 9 + (k % 3) * 2, cy + 1 + (k / 3) * 2, (k & 1) ? PR_TOMB1 : PR_TOMB2);
            put(cx, cy + 1, PR_FIREPIT); put(cx - 5, cy - 1, PR_STRONGBOX);
            gang(pi, cx, cy, p->tier, true, 7);
        } break;
        case PO_MISSION: {
            disc(cx, cy, 15, T_DIRT, TF_KEEP, 300 + i);
            place_building(BK_CHURCH, cx - 4, cy - 11, 255, 1, false);
            for (int x = cx - 11; x <= cx + 11; x++) { if (abs(x - cx) > 5) wal[cy - 9][x] = W_ADOBE; if (abs(x - cx) > 2) wal[cy + 7][x] = W_ADOBE; }
            for (int y = cy - 9; y <= cy + 7; y++) { wal[y][cx - 11] = W_ADOBE; wal[y][cx + 11] = W_ADOBE; }
            put(cx - 7, cy + 2, PR_WELL); put(cx + 6, cy + 3, PR_MESQUITE); put(cx - 8, cy - 3, PR_YUCCA);
            for (int k = 0; k < 6; k++) put(cx + 5 + (k % 3) * 2, cy - 6 + (k / 3) * 2, PR_TOMB2);
            put(cx - 6, cy - 6, PR_CRATE); put(cx - 7, cy - 6, PR_TNT); put(cx + 8, cy + 5, PR_WAGON); put(cx - 9, cy + 5, PR_STRONGBOX);
            put(cx - 3, cy + 4, PR_CAMPFIRE);
            gang(pi, cx, cy + 2, 3, true, 6);
        } break;
        case PO_DEPOT: {
            disc(cx, cy, 11, T_DIRT, TF_KEEP, 300 + i);
            place_building(BK_DEPOT, cx - 3, cy - 5, 255, 1, false);
            put(cx + 6, cy - 2, PR_WATERTOWER); put(cx - 8, cy, PR_CRATE); put(cx - 7, cy, PR_CRATE); put(cx - 8, cy + 1, PR_TNT); put(cx + 4, cy + 2, PR_BARREL);
            for (int x = cx - 8; x <= cx + 8; x++) for (int y = RAIL_Y - 2; y <= RAIL_Y - 1; y++) if (!bldAt[y][x]) ter[y][x] = T_BOARD;
            put(cx - 7, RAIL_Y, PR_BOXCAR); put(cx + 2, RAIL_Y, PR_BOXCAR);
            put(cx + 9, cy + 1, PR_HITCH); put(cx, cy + 3, PR_STRONGBOX);
            gang(pi, cx, cy + 2, 2, true, 6);
        } break;
        case PO_MINE: {
            disc(cx, cy, 10, T_ROCK, TF_KEEP, 300 + i);
            for (int y = cy - 12; y <= cy - 7; y++) for (int x = cx - 10; x <= cx + 10; x++) if (inb(x, y) && !bldAt[y][x]) { wal[y][x] = W_CLIFF; obj[y][x] = 0; }
            put(cx - 1, cy - 6, PR_MINE);
            put(cx + 3, cy - 4, PR_MINECART); put(cx + 5, cy - 2, PR_ORE); put(cx - 5, cy - 3, PR_ORE); put(cx - 6, cy, PR_TNT); put(cx - 7, cy, PR_TNT);
            put(cx + 6, cy + 2, PR_CRATE); put(cx - 3, cy + 3, PR_CAMPFIRE); put(cx + 2, cy + 4, PR_TENT2); put(cx - 8, cy + 4, PR_WAGON);
            put(cx + 7, cy - 4, PR_STRONGBOX); put(cx + 1, cy + 1, PR_BARREL);
            gang(pi, cx, cy + 1, 2, true, 6);
        } break;
        case PO_SALT: {
            disc(cx, cy, 12, -1, TF_KEEP, 300 + i);
            put(cx - 7, cy - 3, PR_WAGON); put(cx + 5, cy - 4, PR_WAGON); put(cx - 6, cy + 4, PR_WAGON); put(cx + 6, cy + 3, PR_TENT2);
            put(cx, cy, PR_CAMPFIRE); put(cx - 2, cy - 4, PR_TNT); put(cx + 2, cy + 4, PR_CRATE); put(cx + 3, cy + 4, PR_BARREL); put(cx - 3, cy + 2, PR_STRONGBOX);
            gang(pi, cx, cy, 3, true, 7);
        } break;
        case PO_OASIS: {
            for (int y = cy - 5; y <= cy + 5; y++)
                for (int x = cx - 7; x <= cx + 7; x++) {
                    float d = ell(x, y, (float)cx, (float)cy, 5.5f, 3.4f) + (vnoise(LX(x) / 3.f, LY(y) / 3.f, 91) - 0.5f) * 0.4f;
                    if (d < 1) { ter[y][x] = T_WATER; obj[y][x] = 0; } else if (d < 3.2f) { ter[y][x] = T_SCRUB; obj[y][x] = 0; }
                    tfl[y][x] |= TF_KEEP;
                }
            static const signed char PP[8][2] = {{-7, -2}, {-6, 3}, {6, -3}, {7, 2}, {0, -5}, {-3, 5}, {4, 5}, {-8, 0}};
            for (int k = 0; k < 8; k++) put(cx + PP[k][0], cy + PP[k][1], k % 3 == 2 ? PR_SHRUB3 : PR_PALM);
            put(cx + 9, cy + 1, PR_CAMPFIRE); put(cx + 10, cy - 1, PR_BEDROLL); put(cx + 8, cy + 3, PR_STRONGBOX);
        } break;
        case PO_REST: {
            disc(cx, cy, 5, -1, TF_KEEP, 300 + i);
            put(cx, cy, PR_CAMPFIRE); put(cx - 3, cy - 1, PR_TENT); put(cx + 2, cy + 1, PR_BEDROLL); put(cx + 3, cy - 1, PR_WAGON); put(cx - 3, cy + 2, PR_HITCH);
            add_spawn(wr() % 2 ? AT_MAN3 : AT_MINER, cx + 1, cy - 1, -1, 255, pi, 0, SF_SIT);
        } break;
        case PO_HORSES: disc(cx, cy, 16, T_SCRUB, 0, 300 + i); break;
        case PO_ROOST: {
            int x0 = cx - 15, x1 = cx + 15, y0 = cy - 11, y1 = cy + 10;
            clear_rect(x0 - 2, y0 - 2, x1 + 2, y1 + 6, T_ROCK, TF_KEEP);
            palisade(x0, y0, x1, y1, cx - 1, 3);
            roostGateX = cx - 1; roostGateY = y1;
            for (int y = y1 - 1; y <= y1 + 6; y++) for (int x = cx - 1; x <= cx + 1; x++) { ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD; }
            place_building(BK_CABIN, x0 + 2, y0 + 2, 255, 1, true); spawns[nspawn - 1].poi = (unsigned char)pi;
            place_building(BK_CABIN, x1 - 7, y0 + 2, 255, 1, true); spawns[nspawn - 1].poi = (unsigned char)pi;
            place_building(BK_CABIN, x0 + 2, y1 - 8, 255, 1, true); spawns[nspawn - 1].poi = (unsigned char)pi;
            put(cx - 2, y0 + 3, PR_TENT2); put(cx + 1, y0 + 3, PR_TENT2); put(cx, y0 + 6, PR_FLAG);
            put(cx - 5, cy, PR_CAMPFIRE); put(cx + 5, cy + 1, PR_CAMPFIRE);
            put(cx - 4, y1 - 2, PR_CRATE); put(cx - 5, y1 - 2, PR_CRATE); put(cx + 4, y1 - 2, PR_CRATE); put(cx + 5, y1 - 2, PR_CRATE);
            put(cx + 9, cy - 2, PR_TNT); put(cx - 9, cy + 2, PR_TNT); put(x1 - 3, y1 - 2, PR_WAGON);
            put(cx - 3, y0 + 1, PR_STRONGBOX); put(cx + 3, y0 + 1, PR_STRONGBOX); put(x1 - 2, cy, PR_STRONGBOX);
            add_spawn(AT_GATLING, cx - 4, y1 - 3, -1, 255, pi, 0, SF_GANG);
            add_spawn(AT_GATLING, cx + 4, y1 - 3, -1, 255, pi, 0, SF_GANG);
            gang(pi, cx, cy, 4, true, 9);
            gang(pi, cx, cy - 4, 4, false, 6);
            add_spawn(AT_SHARP, cx - 3, y1 + 4, -1, 255, pi, 0, SF_GANG);
            add_spawn(AT_SHARP, cx + 3, y1 + 4, -1, 255, pi, 0, SF_GANG);
        } break;
        case PO_HIDEOUT: {
            cave_disc((float)cx, (float)cy, 15, 10, 500 + i);
            for (int y = cy - 12; y <= cy + 12; y++) for (int x = cx - 17; x <= cx + 17; x++) if (inb(x, y) && !wal[y][x]) tfl[y][x] |= TF_KEEP;
            camp_props(cx, cy, p->tier > 4 ? 4 : p->tier, true);
            gang(pi, cx, cy, p->tier, true, 9);
        } break;
        case PO_CAVE: break;
        case PO_RUINS: {
            // stone houses built in under an overhang a thousand years ago, a round kiva out front; outlaws sleep in them now
            disc(cx, cy, 14, T_DIRT, TF_KEEP, 300 + i);
            for (int y = cy - 17; y <= cy - 9; y++) for (int x = cx - 17; x <= cx + 17; x++) if (inb(x, y) && !bldAt[y][x]) { wal[y][x] = W_CLIFF; obj[y][x] = 0; ter[y][x] = T_ROCK; }
            for (int r = 0; r < 4; r++) {
                int rx0 = cx - 15 + r * 8, ry0 = cy - 8, rx1 = rx0 + 6, ry1 = cy - 3;
                for (int y = ry0; y <= ry1; y++) for (int x = rx0; x <= rx1; x++) { wal[y][x] = 0; obj[y][x] = 0; ter[y][x] = T_DIRT; tfl[y][x] |= TF_KEEP; }
                for (int x = rx0; x <= rx1; x++) if (x != rx0 + 3) wal[ry1][x] = W_ADOBE;
                for (int y = ry0; y <= ry1; y++) { wal[y][rx0] = W_ADOBE; wal[y][rx1] = W_ADOBE; }
                put(rx0 + 1, ry0 + 1, PR_POT); put(rx1 - 1, ry0 + 2, r & 1 ? PR_POT : PR_BEDROLL);
                if (r == 1) put(rx0 + 3, ry0 + 1, PR_CHEST);
                if (r == 3) put(rx0 + 3, ry0 + 1, PR_STRONGBOX);
            }
            // the kiva: a ring of stone with its ladder sticking out of the roof hole
            for (int y = cy + 1; y <= cy + 9; y++)
                for (int x = cx - 5; x <= cx + 5; x++) {
                    float d = hypotf((float)(x - cx), (y - (cy + 5)) * 1.2f);
                    if (d > 3.6f && d < 4.7f && !(y > cy + 7 && abs(x - cx) < 2)) wal[y][x] = W_ADOBE;
                }
            put(cx, cy + 5, PR_FIREPIT); put(cx + 1, cy + 4, PR_LADDER);
            put(cx - 9, cy - 1, PR_LADDER); put(cx + 7, cy - 1, PR_LADDER);
            put(cx - 12, cy + 2, PR_POT); put(cx + 11, cy + 3, PR_POT); put(cx + 9, cy + 6, PR_CAMPFIRE); put(cx - 9, cy + 6, PR_BEDROLL);
            gang(pi, cx, cy + 3, p->tier, true, 9);
        } break;
        case PO_LOOKOUT: {
            // a point on the rim: a low stone wall along the edge, a surveyor's telescope looking out, and a cairn
            disc(cx, cy, 6, T_ROCK, TF_KEEP, 300 + i);
            int sd = zone_of(cx, cy) == Z_GRAND ? (cx > grand_river_x((float)cy) ? -1 : 1) : 0;   // which way the canyon lies
            if (sd) for (int y = cy - 5; y <= cy + 5; y++) { int x = cx + sd * 6; if (inb(x, y) && !bldAt[y][x] && !wal[y][x]) { obj[y][x] = 0; put(x, y, PR_FENCE_V); } }
            else for (int x = cx - 6; x <= cx + 6; x++) { obj[cy - 5][x] = 0; put(x, cy - 5, PR_FENCE_H); }
            put(cx + sd * 4, cy - 1, PR_SCOPE); put(cx - sd * 2, cy - 3, PR_CAIRN); put(cx - sd * 3, cy + 3, PR_FLAG); put(cx - sd * 4, cy, PR_SIGNPOST);
        } break;
        }
}

static void gen_pois(void) {
    for (int i = 0; i < NPOIDEF && npoi < MAX_POI; i++) {
        Poi *p = &pois[npoi];
        *p = (Poi){POIDEF[i].name, POIDEF[i].x, POIDEF[i].y, POIDEF[i].kind, POIDEF[i].tier, POIDEF[i].story, false, -100, POIDEF[i].x, POIDEF[i].y};
        int pi = npoi++;
        build_poi(p, pi, i);
    }
}


// ---------------------------------------------------------------- terrain
static float mesa_bias(int x, int y, int e) {
    float b = 0;
    int lx = LX(x), ly = LY(y);
    b += edge_push(e, x, y, 9);
    if (ly < WSC(56)) b += 0.09f;
    if (lx > WSC(396) && ly < WSC(292)) b += 0.13f;
    if (lx > WSC(440) && ly < WSC(130)) b += 0.08f;
    if (ell(lx, ly, WSC(290), WSC(205), WSC(100), WSC(60)) < 1) b -= 0.7f;
    if (ell(lx, ly, WSC(430), WSC(336), WSC(64), WSC(38)) < 1) b -= 0.7f;
    if (lx < WSC(120) && ly > WSC(250)) b -= 0.5f;
    if (ly > WSC(300) && lx > WSC(220) && lx < WSC(420)) b -= 0.3f;
    for (int i = 0; i < NTOWN_MW; i++) {
        float d = hypotf((float)(x - towns[i].x), (y - towns[i].y) * 1.3f) / (towns[i].r + 8.f);
        if (d < 1) b -= 2; else if (d < 1.5f) b -= (1.5f - d) * 1.2f;
    }
    for (int i = 0; i < NPOIDEF; i++) {
        float r = POIDEF[i].kind == PO_ROOST ? 20 : POIDEF[i].kind == PO_CAMP || POIDEF[i].kind == PO_REST ? 10 : 15;
        float d = hypotf((float)(x - POIDEF[i].x), (float)(y - POIDEF[i].y)) / r;
        if (d < 1) b -= 2; else if (d < 1.4f) b -= (1.4f - d) * 1.2f;
    }
    return b;
}

static void borders_build(void);
static int tzone(int x, int y, int *e);
static int tzE;   // the edge distance tzone() gave the tile being laid
static void zone_terrain(int x, int y, int z, unsigned char *solid);

static unsigned char gtM[MAP_H][MAP_W], gtM2[MAP_H][MAP_W];
static void gen_terrain_rows(int y0, int y1) {
    unsigned char (*m)[MAP_W] = gtM;
    for (int y = y0; y < y1 && y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            int e, z = tzone(x, y, &e);
            if (z != Z_WEST) { tzE = e; zone_terrain(x, y, z, &m[y][x]); continue; }
            int lx = LX(x), ly = LY(y);
            m[y][x] = e < 2 || fbm(lx / 26.f, ly / 26.f, 11) + mesa_bias(x, y, e) > 0.665f;
            int t = T_SAND;
            float n1 = fbm(lx / 34.f, ly / 34.f, 23), n2 = fbm(lx / 18.f, ly / 18.f, 41), n3 = vnoise(lx / 6.f, ly / 6.f, 57);
            if (n2 > 0.63f) t = T_HARD;
            if (n1 > 0.60f && n3 > 0.35f) t = T_SCRUB;
            if (lx > WSC(396) && ly < WSC(292) && n2 > 0.42f) t = T_ROCK;
            if (ell(lx, ly, WSC(290), WSC(205), WSC(96), WSC(56)) + (n3 - 0.5f) * 0.35f < 1) t = n2 > 0.68f ? T_SAND : T_DUNE;
            if (ell(lx, ly, WSC(430), WSC(336), WSC(60), WSC(34)) + (n3 - 0.5f) * 0.3f < 1) t = T_SALT;
            if (lx < WSC(116) + (int)(n3 * 22) && ly > WSC(252) - (int)(n3 * 16)) t = n2 > 0.66f ? T_SAND : T_SCRUB;
            // the border country round Calavera: hard red ground and scrub
            if (ell(x, y, TX_CALAVERA, TY_CALAVERA, 70, 46) + (n3 - 0.5f) * 0.3f < 1) t = n2 > 0.55f ? T_HARD : n1 > 0.5f ? T_SCRUB : T_DIRT;
            ter[y][x] = (unsigned char)t;
            tvar[y][x] = (unsigned char)(h2(lx, ly, 5) * 255);
        }
}
static void gen_terrain_finish(void) {
    unsigned char (*m)[MAP_W] = gtM, (*m2)[MAP_W] = gtM2;
    for (int it = 0; it < 2; it++) {
        for (int y = 0; y < MAP_H; y++)
            for (int x = 0; x < MAP_W; x++) {
                int c = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) c += !inb(x + dx, y + dy) || m[y + dy][x + dx];
                m2[y][x] = c >= 5;
            }
        memcpy(gtM, gtM2, sizeof gtM);
    }
    // box canyon around the Roost
    {
        int rcx = WX(WSC(506)), rcy = WY(WSC(66));
        for (int y = rcy - 36; y < rcy + 44; y++)
            for (int x = rcx - 36; x < WX(WEST_W - 2); x++) {
                if (!inb(x, y)) continue;
                float d = hypotf(x - (float)rcx, (y - (float)rcy) * 1.15f);
                if (d > 21 && d < 27) m[y][x] = 1;
            }
    }
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            if (m[y][x]) { wal[y][x] = W_CLIFF; if (in_west(x, y) || ter[y][x] != T_CAVE) ter[y][x] = T_ROCK; }
    // talus at the foot of cliffs
    for (int y = 2; y < MAP_H - 2; y++)
        for (int x = 2; x < MAP_W - 2; x++) {
            if (wal[y][x]) continue;
            int c = 0;
            for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) c += wal[y + dy][x + dx] == W_CLIFF;
            if (c >= 3 && ter[y][x] != T_SALT && ter[y][x] != T_WATER && ter[y][x] != T_CAVE) ter[y][x] = T_ROCK;
        }
    // Rio Lazaro
    for (int lx = WSC(232); lx < WSC(420); lx++) {
        float yc = WSC(342) + 7 * sinf(lx / 26.f) + 3 * sinf(lx / 7.f);
        int hw = 1 + (int)(vnoise(lx / 9.f, 3, 5) * 2.2f);
        if (lx < WSC(240) || lx > WSC(412)) hw = 0;
        int x = WX(lx);
        for (int ly = (int)yc - 6; ly <= (int)yc + 6; ly++) {
            int y = WY(ly);
            if (!inb(x, y)) continue;
            float d = fabsf(ly - yc);
            wal[y][x] = 0;
            if (d <= hw) ter[y][x] = T_WATER;
            else if (d <= hw + 3.5f) ter[y][x] = T_SCRUB;
        }
    }
}

static void scatter_zone(int x, int y);

static void scatter(int x0, int y0, int x1, int y1) {
    for (int y = y0 < 3 ? 3 : y0; y < y1 && y < MAP_H - 3; y++)
        for (int x = x0 < 3 ? 3 : x0; x < x1 && x < MAP_W - 3; x++) {
            if (wal[y][x] || obj[y][x] || (tfl[y][x] & (TF_KEEP | TF_ROAD | TF_RAIL | TF_INSIDE)) || bldAt[y][x]) continue;
            int t = ter[y][x];
            int zn = zone_land(x, y);
            if (t >= T_GRASS || zn == Z_NORTH || zn == Z_BACK || zn == Z_GRAND || zn == Z_DUNES) { scatter_zone(x, y); continue; }
            if (t > T_ROAD) continue;
            float r = h2(LX(x), LY(y), 101), r2 = h2(LX(x), LY(y), 202);
            float dens = 0.35f + 1.5f * vnoise(LX(x) / 13.f, LY(y) / 13.f, 303);
            if (tfl[y][x] & TF_TOWN) dens *= 0.12f;
            r /= dens;
            int k = 0;
            bool nearWater = false;
            for (int dy = -3; dy <= 3 && !nearWater; dy++) for (int dx = -3; dx <= 3; dx++) if (inb(x + dx, y + dy) && ter[y + dy][x + dx] == T_WATER) { nearWater = true; break; }
            if (nearWater) { if (r < 0.05f) k = PR_PALM; else if (r < 0.12f) k = PR_SHRUB3; else if (r < 0.15f) k = PR_MESQUITE; }
            else switch (t) {
            case T_SAND:
                if (r < 0.006f) k = PR_CACTUS1; else if (r < 0.012f) k = PR_CACTUS2; else if (r < 0.016f) k = PR_CACTUS3; else if (r < 0.020f) k = PR_BARRELCAC;
                else if (r < 0.025f) k = PR_PEAR; else if (r < 0.037f) k = PR_SHRUB1; else if (r < 0.046f) k = PR_SHRUB2; else if (r < 0.051f) k = PR_ROCK2;
                else if (r < 0.055f) k = PR_ROCK1; else if (r < 0.0575f) k = PR_DEADTREE; else if (r < 0.060f) k = PR_JOSHUA; else if (r < 0.063f) k = PR_YUCCA;
                break;
            case T_DUNE: if (r < 0.0012f) k = PR_ROCK2; else if (r < 0.002f) k = PR_DEADTREE; break;
            case T_HARD:
                if (r < 0.006f) k = PR_ROCK1; else if (r < 0.012f) k = PR_ROCK3; else if (r < 0.018f) k = PR_ROCK2; else if (r < 0.022f) k = PR_DEADTREE;
                else if (r < 0.030f) k = PR_SHRUB2; else if (r < 0.033f) k = PR_CACTUS3;
                break;
            case T_ROCK:
                if (r < 0.012f) k = PR_ROCK1; else if (r < 0.022f) k = PR_ROCK3; else if (r < 0.027f) k = PR_BIGROCK; else if (r < 0.031f) k = PR_SPIRE;
                else if (r < 0.040f) k = PR_SHRUB2; else if (r < 0.045f) k = PR_CACTUS2; else if (r < 0.049f) k = PR_ROCK2;
                break;
            case T_SCRUB:
                if (r < 0.035f) k = PR_SHRUB1; else if (r < 0.06f) k = PR_SHRUB3; else if (r < 0.068f) k = PR_MESQUITE; else if (r < 0.075f) k = PR_YUCCA;
                else if (r < 0.079f) k = PR_ROCK2; else if (r < 0.082f) k = PR_PEAR;
                break;
            case T_DIRT: if (r < 0.004f) k = PR_SHRUB2; else if (r < 0.006f) k = PR_ROCK2; break;
            }
            if (k == PR_BIGROCK && (!tile_free(x + 1, y) || !tile_free(x, y - 1) || !tile_free(x + 1, y - 1) || (tfl[y][x + 1] & (TF_ROAD | TF_KEEP)))) k = PR_ROCK1;
            if (k) { put(x, y, k); continue; }
            int d = 0;
            switch (t) {
            case T_SAND: if (r2 < 0.02f) d = 1 + DC_TUFT1; else if (r2 < 0.035f) d = 1 + DC_PEB1; else if (r2 < 0.045f) d = 1 + DC_PEB2; else if (r2 < 0.049f) d = 1 + DC_BONE; else if (r2 < 0.051f) d = 1 + DC_SKULL; else if (r2 < 0.058f) d = 1 + DC_TWIG; break;
            case T_DUNE: if (r2 < 0.002f) d = 1 + DC_RIBS; else if (r2 < 0.004f) d = 1 + DC_SKULL; else if (r2 < 0.007f) d = 1 + DC_BONE; break;
            case T_HARD: if (r2 < 0.05f) d = 1 + DC_CRACK; else if (r2 < 0.08f) d = 1 + DC_PEB2; else if (r2 < 0.085f) d = 1 + DC_SKULL; break;
            case T_ROCK: if (r2 < 0.05f) d = 1 + DC_PEB2; else if (r2 < 0.07f) d = 1 + DC_CRACK; break;
            case T_SCRUB: if (r2 < 0.14f) d = 1 + DC_TUFT1; else if (r2 < 0.26f) d = 1 + DC_TUFT2; else if (r2 < 0.31f) d = 1 + DC_TUFT3; else if (r2 < 0.34f) d = 1 + DC_FLOWER; break;
            case T_SALT: if (r2 < 0.004f) d = 1 + DC_BONE; break;
            case T_DIRT: if (r2 < 0.03f) d = 1 + DC_PEB1; else if (r2 < 0.05f) d = 1 + DC_TUFT1; break;
            case T_ROAD: if (r2 < 0.03f) d = 1 + DC_HOOF; else if (r2 < 0.045f) d = 1 + DC_PEB1; break;
            }
            dec[y][x] = (unsigned char)d;
        }
    // telegraph poles along the main road and rail
    if (x0 != WEST_X) return;
    for (int i = 0; i < nrpts; i += 3) {
        int x = (int)(rpts[i].x / TILE) + 2, y = (int)(rpts[i].y / TILE) - 2;
        if (tile_free(x, y) && !(tfl[y][x] & (TF_ROAD | TF_TOWN | TF_KEEP))) put(x, y, PR_TELEPOLE);
    }
}

// inside the Hole's wall: rock on both sides along the row
static bool hole_inside(int x, int y) {
    bool l = false, r = false;
    for (int k = 1; k < 45 && !(l && r); k++) {
        if (!l && x - k >= 0 && wal[y][x - k] == W_CLIFF) l = true;
        if (!r && x + k < MAP_W && wal[y][x + k] == W_CLIFF) r = true;
    }
    return l && r;
}

// The map draws the rock as mountains: higher the further it is from open ground, with a little noise for ridges,
// lit from the north-west. The rock's colour drifts from red to grey and back across the territory instead of
// changing at the counties' edges. The heights are worked out once, when the world is made.
static unsigned char *reliefH;
static unsigned char reliefPal[MAP_H / 16 + 2][MAP_W / 16 + 2][3];
static void relief_build(void) {
    if (!reliefH) reliefH = malloc((size_t)MAP_W * MAP_H);
    unsigned short *d = malloc(sizeof(unsigned short) * MAP_W * MAP_H);
    if (!reliefH || !d) { free(d); return; }
    // how far into the rock: a chamfer distance, two passes
    for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) d[y * MAP_W + x] = wal[y][x] == W_CLIFF ? 60000 : 0;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            unsigned short *c = &d[y * MAP_W + x];
            if (!*c) continue;
            int v = *c;
            if (x > 0 && d[y * MAP_W + x - 1] + 2 < v) v = d[y * MAP_W + x - 1] + 2;
            if (y > 0) {
                if (d[(y - 1) * MAP_W + x] + 2 < v) v = d[(y - 1) * MAP_W + x] + 2;
                if (x > 0 && d[(y - 1) * MAP_W + x - 1] + 3 < v) v = d[(y - 1) * MAP_W + x - 1] + 3;
                if (x < MAP_W - 1 && d[(y - 1) * MAP_W + x + 1] + 3 < v) v = d[(y - 1) * MAP_W + x + 1] + 3;
            }
            *c = (unsigned short)v;
        }
    for (int y = MAP_H - 1; y >= 0; y--)
        for (int x = MAP_W - 1; x >= 0; x--) {
            unsigned short *c = &d[y * MAP_W + x];
            if (!*c) continue;
            int v = *c;
            if (x < MAP_W - 1 && d[y * MAP_W + x + 1] + 2 < v) v = d[y * MAP_W + x + 1] + 2;
            if (y < MAP_H - 1) {
                if (d[(y + 1) * MAP_W + x] + 2 < v) v = d[(y + 1) * MAP_W + x] + 2;
                if (x < MAP_W - 1 && d[(y + 1) * MAP_W + x + 1] + 3 < v) v = d[(y + 1) * MAP_W + x + 1] + 3;
                if (x > 0 && d[(y + 1) * MAP_W + x - 1] + 3 < v) v = d[(y + 1) * MAP_W + x - 1] + 3;
            }
            *c = (unsigned short)v;
        }
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            int v = d[y * MAP_W + x];
            if (!v) { reliefH[y * MAP_W + x] = 0; continue; }
            float dd = fminf(v * 0.5f, 30);
            float h = 6 + dd * 2.6f + vnoise(x / 41.f, y / 41.f, 7101) * 70 + vnoise(x / 13.f, y / 13.f, 7103) * 26 + vnoise(x / 4.f, y / 4.f, 7107) * 6;
            reliefH[y * MAP_W + x] = (unsigned char)clampf(h, 1, 255);
        }
    free(d);
    // the rock's colour, cell by cell, then smoothed so it drifts rather than switches
    static float pal[MAP_H / 16 + 2][MAP_W / 16 + 2][3], tmp[MAP_H / 16 + 2][MAP_W / 16 + 2][3];
    int CW = MAP_W / 16 + 2, CH = MAP_H / 16 + 2;
    for (int cy = 0; cy < CH; cy++)
        for (int cx = 0; cx < CW; cx++) {
            int x = cx * 16 + 8 < MAP_W ? cx * 16 + 8 : MAP_W - 1, y = cy * 16 + 8 < MAP_H ? cy * 16 + 8 : MAP_H - 1;
            int z = zone_land(x, y);
            const float *c;
            static const float RK_RED[3] = {178, 104, 76}, RK_STRATA[3] = {190, 102, 66}, RK_GRANITE[3] = {128, 124, 140};
            c = z == Z_GRAND ? RK_STRATA : (z == Z_BAND || z == Z_NORTH) ? RK_GRANITE : RK_RED;
            for (int k = 0; k < 3; k++) pal[cy][cx][k] = c[k];
            if (worldCountry) {
                static const float RK_SNOW[3] = {232, 238, 246};
                float s = clampf((ov_snow(x, y) - 0.25f) / 0.4f, 0, 1);
                for (int k = 0; k < 3; k++) pal[cy][cx][k] = RK_GRANITE[k] + (RK_SNOW[k] - RK_GRANITE[k]) * s;
            }
        }
    for (int it = 0; it < 3; it++) {
        for (int cy = 0; cy < CH; cy++)
            for (int cx = 0; cx < CW; cx++)
                for (int k = 0; k < 3; k++) {
                    float s = 0; int n = 0;
                    for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int ax = cx + dx, ay = cy + dy; if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) continue; s += pal[ay][ax][k]; n++; }
                    tmp[cy][cx][k] = s / n;
                }
        memcpy(pal, tmp, sizeof pal);
    }
    for (int cy = 0; cy < CH; cy++) for (int cx = 0; cx < CW; cx++) for (int k = 0; k < 3; k++) reliefPal[cy][cx][k] = (unsigned char)clampf(pal[cy][cx][k], 0, 255);
}
static Color rock_col(int x, int y) {
    float fx = x / 16.f - 0.5f, fy = y / 16.f - 0.5f;
    int cx = (int)floorf(fx), cy = (int)floorf(fy);
    float tx = fx - cx, ty = fy - cy;
    if (cx < 0) { cx = 0; tx = 0; }
    if (cy < 0) { cy = 0; ty = 0; }
    int CW = MAP_W / 16 + 2, CH = MAP_H / 16 + 2;
    if (cx > CW - 2) { cx = CW - 2; tx = 1; }
    if (cy > CH - 2) { cy = CH - 2; ty = 1; }
    float c[3];
    for (int k = 0; k < 3; k++) {
        float a = reliefPal[cy][cx][k] * (1 - tx) + reliefPal[cy][cx + 1][k] * tx, b = reliefPal[cy + 1][cx][k] * (1 - tx) + reliefPal[cy + 1][cx + 1][k] * tx;
        c[k] = a * (1 - ty) + b * ty;
    }
    return (Color){(unsigned char)c[0], (unsigned char)c[1], (unsigned char)c[2], 255};
}

// one tile of the map: its ground, or the rock, the building, the wall, the rails or the trees on it
static Color map_px(int x, int y) {
    static const Color TC[T_COUNT] = {{217, 180, 122, 255}, {236, 208, 154, 255}, {203, 162, 122, 255}, {235, 230, 216, 255}, {189, 107, 72, 255}, {176, 164, 96, 255},
                                      {195, 154, 104, 255}, {150, 112, 72, 255}, {63, 149, 181, 255}, {122, 82, 50, 255}, {160, 140, 110, 255}, {140, 136, 130, 255}, {170, 100, 66, 255},
                                      {143, 162, 87, 255}, {104, 112, 72, 255}, {74, 68, 80, 255}, {168, 164, 156, 255}, {230, 236, 243, 255}, {244, 247, 251, 255},
                                      {166, 210, 230, 255}, {198, 202, 210, 255}, {150, 148, 160, 255}};
    Color c = TC[ter[y][x]];
    if (wal[y][x] == W_CLIFF && reliefH) {
        // mountains: the rock's own colour, lit from the north-west; cliff faces dark, rims light
        bool edge = y + 1 < MAP_H && wal[y + 1][x] != W_CLIFF, rim = y > 0 && wal[y - 1][x] != W_CLIFF;
        Color b = rock_col(x, y);
        int i0 = y * MAP_W + x;
        float hn = reliefH[(y > 1 ? y - 2 : y) * MAP_W + (x > 1 ? x - 2 : x)], hs = reliefH[(y < MAP_H - 2 ? y + 2 : y) * MAP_W + (x < MAP_W - 2 ? x + 2 : x)];
        float sh = clampf(1.0f + (hn - hs) * 0.011f, 0.62f, 1.3f);
        if (zone_land(x, y) == Z_GRAND && ((reliefH[i0] / 9) & 1)) sh *= 0.93f;   // the canyon's rock lies in bands
        if (edge) sh *= 0.62f;
        else if (rim) sh = fmaxf(sh, 1.18f);
        c = rgba((int)clampf(b.r * sh, 0, 255), (int)clampf(b.g * sh, 0, 255), (int)clampf(b.b * sh, 0, 255), 255);
    } else if (wal[y][x] == W_CLIFF) {
        c = rgba(160, 110, 84, 255);
    } else if (bldAt[y][x]) c = rgba(96, 60, 44, 255);
    else if (wal[y][x] && y == roostGateY && x >= roostGateX && x < roostGateX + 3) c = rgba(232, 178, 42, 255);   // the barred gate
    else if (wal[y][x]) c = rgba(84, 60, 44, 255);
    else if (tfl[y][x] & TF_RAIL) c = (x & 1) ? rgba(90, 90, 100, 255) : rgba(70, 60, 56, 255);
    else if (obj[y][x] && PROPDEF[obj[y][x]].col == 4) c = rgba(150, 112, 86, 255);
    else if (obj[y][x] >= PR_CACTUS1 && obj[y][x] <= PR_PEAR) c = rgba(120, 160, 90, 255);
    else if (obj[y][x] == PR_PINE || obj[y][x] == PR_SPRUCE || obj[y][x] == PR_BIRCH) c = rgba(52, 92, 58, 255);
    else if (obj[y][x] == PR_SNOWPINE || obj[y][x] == PR_SNOWSPRUCE) c = rgba(70, 104, 84, 255);
    else if ((x + y) & 1) { c.r = (unsigned char)(c.r * 0.97f); c.g = (unsigned char)(c.g * 0.97f); c.b = (unsigned char)(c.b * 0.97f); }
    // until you have ridden into the Hole, the map shows only a mesa where it stands
    if (!worldCountry && !towns[TN_HOLE].found && wal[y][x] != W_CLIFF && abs(x - towns[TN_HOLE].x) < 40 && y > towns[TN_HOLE].y - 23 && y < towns[TN_HOLE].y + 31 && (tfl[y][x] & TF_TOWN || bldAt[y][x] || hole_inside(x, y)))
        c = rgba(178, 104, 76, 255);
    if (drift && (drift[y * MAP_W + x] & 3)) c = rgba(252, 253, 255, 255);
    return c;
}
// 1.16.5: a tile that changed under a plow, or under a drift, without drawing the whole map again
void map_tile_refresh(int x, int y) {
    if (!mapTex.id || !inb(x, y)) return;
    Color c = map_px(x, y);
    UpdateTextureRec(mapTex, (Rectangle){(float)x, (float)y, 1, 1}, &c);
}
static void gen_map_texture(void) {
    Image im = GenImageColor(MAP_W, MAP_H, BLACK);
    Color *px = (Color *)im.data;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) px[y * MAP_W + x] = map_px(x, y);
    if (getenv("DG_CATDUMP")) {
        FILE *cf = fopen(getenv("DG_CATDUMP"), "wb");
        if (cf) {
            for (int y = 0; y < MAP_H; y++)
                for (int x = 0; x < MAP_W; x++) {
                    unsigned char m = (wal[y][x] == W_CLIFF) | (wal[y][x] && wal[y][x] != W_CLIFF) << 1 | (bldAt[y][x] != 0) << 2 | (ter[y][x] == T_WATER) << 3 |
                                      ((tfl[y][x] & TF_ROAD) != 0) << 4 | ((tfl[y][x] & TF_TOWN) != 0) << 5 | ((tfl[y][x] & TF_KEEP) != 0) << 6 | ((tfl[y][x] & TF_RAIL) != 0) << 7;
                    unsigned char o = obj[y][x] ? (unsigned char)(1 + PROPDEF[obj[y][x]].col) : 0;
                    fputc(m, cf); fputc(o, cf); fputc(ter[y][x], cf);
                }
            fclose(cf);
        }
    }
    if (getenv("DG_PASSDUMP")) {
        Image pm = GenImageColor(MAP_W, MAP_H, BLACK);
        Color *q = (Color *)pm.data;
        for (int y = 0; y < MAP_H; y++)
            for (int x = 0; x < MAP_W; x++) {
                Color c = rgba(230, 215, 180, 255);
                if (ter[y][x] == T_WATER) c = rgba(60, 120, 220, 255);
                if (tfl[y][x] & TF_TOWN) c = rgba(250, 235, 150, 255);
                if (tfl[y][x] & TF_ROAD) c = rgba(170, 120, 70, 255);
                if (tfl[y][x] & TF_KEEP) c = rgba(200, 160, 240, 255);
                if (obj[y][x] && PROPDEF[obj[y][x]].col) c = rgba(120, 160, 90, 255);
                if (wal[y][x] == W_CLIFF) c = rgba(150, 60, 40, 255);
                else if (wal[y][x]) c = rgba(60, 40, 30, 255);
                if (bldAt[y][x]) c = rgba(20, 20, 20, 255);
                if (tfl[y][x] & TF_RAIL) c = rgba(255, 0, 0, 255);
                q[y * MAP_W + x] = c;
            }
        for (int i = 0; i < npoi; i++) for (int d = -2; d <= 2; d++) { q[pois[i].y * MAP_W + pois[i].x + d] = rgba(255, 0, 255, 255); q[(pois[i].y + d) * MAP_W + pois[i].x] = rgba(255, 0, 255, 255); }
        ExportImage(pm, getenv("DG_PASSDUMP"));
        UnloadImage(pm);
    }
    if (getenv("DG_MAPDUMP")) {
        for (int i = 0; i < npoi; i++) for (int d = -2; d <= 2; d++) { int x = pois[i].x + d, y = pois[i].y; if (x >= 0 && x < MAP_W) px[y * MAP_W + x] = rgba(255, 0, 255, 255); x = pois[i].x; y = pois[i].y + d; if (y >= 0 && y < MAP_H) px[y * MAP_W + x] = rgba(255, 0, 255, 255); }
        for (int i = TOWN_LO; i < TOWN_HI; i++) for (int d = -3; d <= 3; d++) { px[towns[i].y * MAP_W + towns[i].x + d] = rgba(0, 255, 0, 255); px[(towns[i].y + d) * MAP_W + towns[i].x] = rgba(0, 255, 0, 255); }
        ExportImage(im, getenv("DG_MAPDUMP"));
    }
    if (mapTex.id) UnloadTexture(mapTex);
    mapTex = LoadTextureFromImage(im);
    SetTextureFilter(mapTex, TEXTURE_FILTER_POINT);
    UnloadImage(im);
}

// ---------------------------------------------------------------- the tailor and the armourer
// They came to town after the map was drawn. Each is set down last, on a plot nothing else wanted, without one
// throw of the world's dice, so every older save finds its world just as it left it, plus two new shopfronts.
static bool plot_ok(int x, int y, int w, int h, int ti) {
    if (!rect_free(x, y, w, h + 1, 2)) return false;
    for (int yy = y - 1; yy <= y + h + 1; yy++)
        for (int xx = x - 1; xx <= x + w; xx++) {
            if (!inb(xx, yy)) return false;
            int o = obj[yy][xx];
            if (o && !(o >= PR_CACTUS1 && o <= PR_ROCK3)) return false;   // only brush and small rock may be cleared
        }
    (void)ti;
    return true;
}

static void gen_trades(void) {
    static const short KIND[NWEST_TOWN][2] = {{BK_TAILOR, BK_ARMORY}, {BK_TAILOR, BK_ARMORY}, {BK_SASTRE, BK_ARMERIA}, {BK_TAILOR, BK_ARMORY}, {-1, -1}, {-1, -1}, {BK_SASTRE, BK_ARMERIA}};
    for (int ti = 0; ti < NWEST_TOWN; ti++)
        for (int k = 0; k < 2; k++) {
            int kind = KIND[ti][k];
            if (kind < 0) continue;
            const BldDef *d = &BLD[kind];
            Town *t = &towns[ti];
            int bx = -1, by = -1; float best = 1e9f;
            for (int y = t->y - t->r; y <= t->y + t->r; y++)
                for (int x = t->x - t->r; x <= t->x + t->r - d->w; x++) {
                    if (!plot_ok(x, y, d->w, d->h, ti)) continue;
                    // near the middle of town, and the two of them on opposite sides of it
                    float dx = x + d->w / 2.f - (t->x + (k ? 7 : -7)), dy = y + d->h - (t->y + 1);
                    float sc = fabsf(dx) + fabsf(dy) * 1.4f;
                    if (sc < best) { best = sc; bx = x; by = y; }
                }
            if (bx < 0) { TraceLog(LOG_WARNING, "TRADES: no plot for kind %d in town %d", kind, ti); continue; }
            for (int yy = by - 1; yy <= by + d->h + 1; yy++) for (int xx = bx - 1; xx <= bx + d->w; xx++) obj[yy][xx] = 0;
            int bi = place_building(kind, bx, by, ti, ti == TN_COPPER ? 2 : (ti == TN_PERDITION || ti == TN_HOLE) ? 1 : 0, true);
            if (bi < 0) continue;
            // a doorstep of boards, as the other shops have
            int dxs = bld[bi].doorX, dys = by + d->h;
            for (int xx = dxs - 1; xx <= dxs + 1; xx++) if (inb(xx, dys) && !bldAt[dys][xx] && ter[dys][xx] != T_ROAD) ter[dys][xx] = T_BOARD;
            TraceLog(LOG_INFO, "TRADES: %s in %s at %d,%d", d->name, t->name, bx, by);
        }
}

bool worldReady;
void world_map_refresh(void) { if (worldReady) gen_map_texture(); }

// ---------------------------------------------------------------- Hole in the Wall
// The outlaw town. It is set down after everything else in the world, so its own throws of the dice come last
// and every older save finds the rest of the map as it left it: a ring of red rock with one gap in it, and a
// trail from the gap up to the Copperhead road.
static void gen_hole(void) {
    static const int HA[] = {BK_CANTINA, BK_PAWN, BK_GUNSMITH, BK_TAILOR}, HB[] = {BK_SALOON, BK_STABLE, BK_DOCTOR, BK_ARMORY};
    Town *t = &towns[TN_HOLE];
    int cx = t->x, cy = t->y;
    enum { R = 70 };
    // the trail in: which tiles it adds to the roads is what the wall leaves open
    static unsigned char trail[2 * R + 1][2 * R + 1];
    memset(trail, 0, sizeof trail);
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) if (inb(cx + x, cy + y) && (tfl[cy + y][cx + x] & TF_ROAD)) trail[y + R][x + R] = 2;
    carve((Vector2){cx - 31.f, cy + 1.f}, (Vector2){cx - 25.f, (float)(RAIL_Y - 7)}, 1, 41, false);
    for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) if (inb(cx + x, cy + y) && (tfl[cy + y][cx + x] & TF_ROAD) && !trail[y + R][x + R]) trail[y + R][x + R] = 1;
    gen_town(TN_HOLE, HA, 4, HB, 4, 1, 2);
    // the wall: a band of rock a few paces outside everything the town built, open only where the trail runs out
    static unsigned char dist[2 * R + 1][2 * R + 1];
    memset(dist, 255, sizeof dist);
    for (int y = -R; y <= R; y++)
        for (int x = -R; x <= R; x++) {
            int wx = cx + x, wy = cy + y;
            if (!inb(wx, wy)) continue;
            bool ours = (tfl[wy][wx] & TF_TOWN) || (bldAt[wy][wx] && bld[bldAt[wy][wx] - 1].town == TN_HOLE);
            if (ours) dist[y + R][x + R] = 0;
        }
    // how far each tile is from the town, a ring at a time
    static short q[(2 * R + 1) * (2 * R + 1)];
    int qh = 0, qt = 0;
    for (int i = 0; i < (2 * R + 1) * (2 * R + 1); i++) if (dist[i / (2 * R + 1)][i % (2 * R + 1)] == 0) q[qt++] = (short)i;
    while (qh < qt) {
        int i = q[qh++], y = i / (2 * R + 1), x = i % (2 * R + 1), d = dist[y][x];
        if (d >= 20) continue;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int yy = y + dy, xx = x + dx;
                if (yy < 0 || xx < 0 || yy > 2 * R || xx > 2 * R || dist[yy][xx] <= d + 1) continue;
                dist[yy][xx] = (unsigned char)(d + 1);
                q[qt++] = (short)(yy * (2 * R + 1) + xx);
            }
    }
    for (int y = -R; y <= R; y++)
        for (int x = -R; x <= R; x++) {
            int wx = cx + x, wy = cy + y, d = dist[y + R][x + R];
            if (!inb(wx, wy) || d < 3) continue;
            int thick = 4 + (int)(vnoise(LX(wx) / 5.f, LY(wy) / 5.f, 913) * 4);
            if (d > 3 + thick) continue;
            if ((tfl[wy][wx] & (TF_TOWN | TF_RAIL | TF_KEEP)) || bldAt[wy][wx] || ter[wy][wx] == T_WATER) continue;
            bool gap = (tfl[wy][wx] & TF_ROAD) != 0;
            for (int dy = -3; dy <= 3 && !gap; dy++)
                for (int dx = -3; dx <= 3; dx++) {
                    int yy = y + dy + R, xx = x + dx + R;
                    if (yy >= 0 && xx >= 0 && yy <= 2 * R && xx <= 2 * R && trail[yy][xx] == 1) { gap = true; break; }
                }
            if (gap) continue;
            obj[wy][wx] = 0; dec[wy][wx] = 0;
            wal[wy][wx] = W_CLIFF; ter[wy][wx] = T_ROCK;
        }
    // the ones who live here keep the peace inside the wall, mostly
    static const short OUT[] = {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_KNIFER, AT_SHARP, AT_BANDIT, AT_RIFLEMAN, AT_BRUTE, AT_BANDIT, AT_SHOTGUNNER};
    int half = 26;
    for (int i = 0; i < 10; i++) add_spawn(OUT[i], cx + wri(-half, half), cy + wri(0, 2), -1, TN_HOLE, 255, 0, SF_WANDER);
}

// ---------------------------------------------------------------- the railroad
// Laid after the last throw of the world's dice, so an older save finds its world as it left it, plus the track.
static unsigned rhash2(int x, int y) { unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ 0x7a11u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }

static void unput(int x, int y) {
    if (!inb(x, y) || !obj[y][x]) return;
    int ox = x;
    while (ox > 0 && x - ox < 4 && (obj[y][ox] == PR_BLOCK || obj[y][ox] == PR_BLOCKLOW)) ox--;
    int o = obj[y][ox];
    if (o == PR_BLOCK || o == PR_BLOCKLOW || ox + PROPDEF[o].wt - 1 < x) { obj[y][x] = 0; return; }
    for (int k = 0; k < PROPDEF[o].wt; k++) {
        if (!inb(ox + k, y)) continue;
        obj[y][ox + k] = 0;
        if ((PROPDEF[o].flags & PF_ROWUP) && y > 0 && obj[y - 1][ox + k] == PR_BLOCK) obj[y - 1][ox + k] = 0;
    }
}

static bool rail_spot_free(int x, int y) {
    return inb(x, y) && !wal[y][x] && !obj[y][x] && !bldAt[y][x] && !rkind[y][x] && ter[y][x] != T_WATER && !(tfl[y][x] & (TF_ROAD | TF_TOWN | TF_DOOR | TF_INSIDE));
}

// a hill for the line to run into at the edge of the map, with a stone mouth in its south face
static void tunnel_mountain(int px, int py, int x0, int x1) {
    for (int x = x0; x <= x1; x++) {
        int top = py - 15 - (int)(rhash2(LX(x), 7) % 4);
        int bot = abs(x - px) <= 4 ? py : py - (int)(rhash2(LX(x), 11) % 3) - (x == x0 || x == x1);
        for (int y = top; y <= bot; y++) {
            if (!inb(x, y) || bldAt[y][x]) continue;
            unput(x, y);
            wal[y][x] = W_CLIFF; dec[y][x] = 0; ter[y][x] = T_ROCK;
            tfl[y][x] &= (unsigned char)~TF_ROAD;
        }
    }
}

static void rail_station_vert(const RailStation *st) {
    int c0 = st->y + st->side, c1 = st->y + st->side * 2;
    for (int y = st->x0; y <= st->x1; y++)
        for (int x = (c0 < c1 ? c0 : c1); x <= (c0 > c1 ? c0 : c1); x++) {
            if (!inb(x, y) || bldAt[y][x]) continue;
            unput(x, y);
            if (wal[y][x]) wal[y][x] = 0;
            ter[y][x] = T_BOARD; dec[y][x] = 0;
            tfl[y][x] |= TF_KEEP;
        }
    int hx = st->side > 0 ? st->y + 3 : st->y - 5, mid = (st->x0 + st->x1) / 2;
    for (int k = 0; k < 7; k++) {
        int hy = mid + (k & 1 ? 1 : -1) * ((k + 1) / 2) * 2;
        bool ok = true;
        for (int dx = 0; dx < 3; dx++) if (!inb(hx + dx, hy) || bldAt[hy][hx + dx] || wal[hy][hx + dx] || (tfl[hy][hx + dx] & (TF_ROAD | TF_DOOR | TF_RAIL)) || ter[hy][hx + dx] == T_WATER) ok = false;
        if (!ok) continue;
        for (int dx = 0; dx < 3; dx++) unput(hx + dx, hy);
        put(hx, hy, PR_DEPOTHUT);
        break;
    }
    put(c1, st->x0 + 1, PR_LAMP);
    put(c1, st->x1 - 1, PR_LAMP);
    put(c1, st->x0 + 4, PR_CRATE); put(c1, st->x0 + 5, PR_BARREL);
}

static void rail_station(const RailStation *st) {
    if (st->line > 2) return;
    if (st->vert) { rail_station_vert(st); return; }
    int y0 = st->y + st->side, y1 = st->y + st->side * 2;
    for (int x = st->x0; x <= st->x1; x++)
        for (int y = (y0 < y1 ? y0 : y1); y <= (y0 > y1 ? y0 : y1); y++) {
            if (!inb(x, y) || bldAt[y][x]) continue;
            unput(x, y);
            if (wal[y][x]) wal[y][x] = 0;
            ter[y][x] = T_BOARD; dec[y][x] = 0;
            tfl[y][x] |= TF_KEEP;
        }
    int back = st->y + st->side * 3, mid = (st->x0 + st->x1) / 2 - 1;
    for (int k = 0; k < 9; k++) {
        int hx = mid + (k & 1 ? 1 : -1) * ((k + 1) / 2) * 3;
        bool ok = true;
        for (int dx = 0; dx < 3; dx++) {
            int xx = hx + dx;
            if (!inb(xx, back) || bldAt[back][xx] || wal[back][xx] || (tfl[back][xx] & (TF_ROAD | TF_DOOR)) || ter[back][xx] == T_WATER) ok = false;
        }
        if (!ok) continue;
        for (int dx = 0; dx < 3; dx++) unput(hx + dx, back);
        put(hx, back, PR_DEPOTHUT);
        break;
    }
    put(st->x0 + 1, y1, PR_LAMP);
    put(st->x1 - 1, y1, PR_LAMP);
    put(st->x0 + 3, y1, PR_CRATE); put(st->x0 + 4, y1, PR_BARREL);
    for (int dx = 2; dx <= 6; dx++)
        if (rail_spot_free(st->x1 + dx, back) && rail_spot_free(st->x1 + dx + 1, back)) { put(st->x1 + dx, back, PR_WATERTOWER); break; }
}

// crossing signs where the line meets a road, and telegraph poles along it
static void rail_trimmings(int L) {
    bool onRoad = false;
    int lastPole = -99;
    for (int i = 0; i + 8 < rlN[L]; i += 2) {
        Vector2 p = rlPt[L][i];
        int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
        if (!inb(tx, ty)) continue;
        Vector2 d = Vector2Normalize(Vector2Subtract(rlPt[L][i + 8], p));
        int nx = (int)roundf(-d.y), ny = (int)roundf(d.x);
        bool road = (tfl[ty][tx] & TF_ROAD) != 0;
        if (road != onRoad && !(tfl[ty][tx] & TF_TOWN) && !rlBend[L][i]) {
            Vector2 q = road ? Vector2Subtract(p, Vector2Scale(d, 16)) : p;
            int qx = (int)floorf(q.x / TILE), qy = (int)floorf(q.y / TILE);
            int sg = road ? 1 : -1;
            if (rail_spot_free(qx + nx * 2 * sg, qy + ny * 2 * sg)) put(qx + nx * 2 * sg, qy + ny * 2 * sg, PR_CROSSBUCK);
        }
        onRoad = road;
        if (i - lastPole >= 7 * 16 / (int)RL_STEP && !rlBend[L][i]) {
            int sx = tx - nx * 3, sy = ty - ny * 3;
            if (rail_spot_free(sx, sy) && !(tfl[sy][sx] & TF_KEEP)) { put(sx, sy, PR_TELEPOLE); lastPole = i; }
        }
    }
}

static void rail_build(void) {
    rail_geometry();
    // the old line ran straight off both edges of the map; now it ends in a tunnel at each
    for (int x = 0; x < MAP_W; x++) if ((tfl[RAIL_Y][x] & TF_RAIL) && !rkind[RAIL_Y][x]) tfl[RAIL_Y][x] &= (unsigned char)~TF_RAIL;
    // the loop lines' ground was only spoken for; the rails themselves are where the lines actually run
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            if ((tfl[y][x] & TF_RAIL) && !rkind[y][x]) tfl[y][x] &= (unsigned char)~TF_RAIL;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            if (!rkind[y][x]) continue;
            for (int dy = -2; dy <= 2; dy++)
                for (int dx = -2; dx <= 2; dx++) {
                    int xx = x + dx, yy = y + dy;
                    if (inb(xx, yy) && wal[yy][xx] == W_CLIFF && !bldAt[yy][xx]) { wal[yy][xx] = 0; ter[yy][xx] = T_ROCK; }
                }
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) unput(x + dx, y + dy);
            tfl[y][x] |= TF_RAIL | TF_KEEP;
            dec[y][x] = 0;
            if (!(tfl[y][x] & TF_ROAD)) ter[y][x] = ter[y][x] == T_WATER ? T_BOARD : T_HARD;
        }
    for (int y = RAIL_Y - 4; y <= RAIL_Y + 4; y++) {
        for (int x = WX(0); x < WX(12); x++) { unput(x, y); wal[y][x] = W_CLIFF; }
        for (int x = WX(WEST_W - 12); x < WX(WEST_W); x++) { unput(x, y); wal[y][x] = W_CLIFF; }
    }
    tunnel_mountain(rportal[0].x, rportal[0].y, WX(0), rportal[0].x + 16);
    tunnel_mountain(rportal[1].x, rportal[1].y, rportal[1].x - 16, WX(WEST_W - 1));
    // a siding at Whistle Stop for the cars that used to stand on the main line
    for (int x = TX_WHISTLE - 11; x <= TX_WHISTLE + 7; x++) {
        int y = RAIL_Y + 2;
        unput(x, y);
        if (wal[y][x] || bldAt[y][x]) continue;
        rkind[y][x] = RK_H; tfl[y][x] |= TF_RAIL | TF_KEEP; dec[y][x] = 0;
        if (!(tfl[y][x] & TF_ROAD)) ter[y][x] = T_HARD;
    }
    put(TX_WHISTLE - 9, RAIL_Y + 2, PR_BOXCAR); put(TX_WHISTLE, RAIL_Y + 2, PR_BOXCAR);
    for (int k = 2; k < NRSTA; k++) rail_station(&RSTA[k]);
    rail_trimmings(0);
    rail_trimmings(1);
    rail_trimmings(2);
    // nobody waits for trouble standing on the track
    for (int i = 0; i < nspawn; i++) {
        Spawn *s = &spawns[i];
        bool near = false;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (inb(s->tx + dx, s->ty + dy) && rkind[s->ty + dy][s->tx + dx]) near = true;
        if (!near) continue;
        for (int r = 2; r <= 7 && near; r++)
            for (int k = 0; k < 8 * r && near; k++) {
                int dx = k < 2 * r ? -r + k : k < 4 * r ? r : k < 6 * r ? r - (k - 4 * r) : -r;
                int dy = k < 2 * r ? -r : k < 4 * r ? -r + (k - 2 * r) : k < 6 * r ? r : r - (k - 6 * r);
                int nx = s->tx + dx, ny = s->ty + dy;
                if (!inb(nx, ny) || wal[ny][nx] || obj[ny][nx] || bldAt[ny][nx] || ter[ny][nx] == T_WATER) continue;
                bool clear = true;
                for (int ey = -1; ey <= 1; ey++) for (int ex = -1; ex <= 1; ex++) if (inb(nx + ex, ny + ey) && rkind[ny + ey][nx + ex]) clear = false;
                if (!clear) continue;
                s->tx = (short)nx; s->ty = (short)ny;
                near = false;
            }
    }
}

// a spot out in the open where a stage can stand: not in a wall, a prop or anybody's house
static bool coach_spot_ok(Vector2 p) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    return inb(tx, ty) && !bldAt[ty][tx] && !blocked_at(p, 6.5f);
}

static bool coach_line_ok(Vector2 a, Vector2 b) {
    if (!walk_clear_r(a, b, 6.5f)) return false;
    int n = (int)(vdist(a, b) / 6) + 1;
    for (int i = 1; i < n; i++) {
        Vector2 q = Vector2Lerp(a, b, (float)i / n);
        if (bldAt[(int)floorf(q.y / TILE)][(int)floorf(q.x / TILE)]) return false;
    }
    return true;
}

// the stage's road after the towns went up on it: off anything standing on a point, around anything between two
// every road again, the same way: points moved off whatever stands on them, detours round whatever is between
Vector2 roadPts[MAX_ROADPT];
int nRoadPts;
static void road_routes(void) {
    nRoadPts = 0;
    for (int s = 0; s < nRoadSeg; s++) {
        int start = nRoadPts;
        Vector2 prev = {0};
        bool have = false;
        for (int k = roadSeg[s].a; k < roadSeg[s].b && nRoadPts < MAX_ROADPT - 70; k++) {
            Vector2 p = rpts[k];
            if (!coach_spot_ok(p)) {
                bool found = false;
                for (float rad = 8; rad <= 56 && !found; rad += 8)
                    for (int a = 0; a < 16 && !found; a++) {
                        Vector2 q = {p.x + cosf(a * 0.3927f) * rad, p.y + sinf(a * 0.3927f) * rad};
                        if (coach_spot_ok(q)) { p = q; found = true; }
                    }
                if (!found) continue;
            }
            if (have && !coach_line_ok(prev, p)) {
                short px[64], py[64];
                navThin = 6.5f; navOutside = true;
                int m = nav_find(prev, p, px, py, 64);
                navThin = 4.4f; navOutside = false;
                if (!m) continue;
                for (int j = 0; j + 1 < m && nRoadPts < MAX_ROADPT - 1; j++) roadPts[nRoadPts++] = (Vector2){px[j] * TILE + 8.f, py[j] * TILE + 8.f};
            }
            roadPts[nRoadPts++] = p;
            prev = p; have = true;
        }
        roadSeg[s].ca = (short)start; roadSeg[s].cb = (short)nRoadPts;
    }
}

static void coach_routes(void) {
    for (int r = 0; r < 2; r++) {
        int n = 0;
        Vector2 prev = {0};
        for (int k = 0; k < coachPathN[r] && n < MAX_CPT - 1; k++) {
            Vector2 p = rpts[coachPath[r][k]];
            if (!coach_spot_ok(p)) {
                bool found = false;
                for (float rad = 8; rad <= 72 && !found; rad += 8)
                    for (int a = 0; a < 16 && !found; a++) {
                        Vector2 q = {p.x + cosf(a * 0.3927f) * rad, p.y + sinf(a * 0.3927f) * rad};
                        if (coach_spot_ok(q)) { p = q; found = true; }
                    }
                if (!found) continue;
            }
            if (n && !coach_line_ok(prev, p)) {
                short px[64], py[64];
                navThin = 6.5f; navOutside = true;
                int m = nav_find(prev, p, px, py, 64);
                navThin = 4.4f; navOutside = false;
                if (!m) continue;
                for (int j = 0; j + 1 < m && n < MAX_CPT - 1; j++) coachPt[r][n++] = (Vector2){px[j] * TILE + 8.f, py[j] * TILE + 8.f};
            }
            coachPt[r][n++] = p;
            prev = p;
        }
        coachPtN[r] = n;
    }
}

// ================================================================ 1.13.0: beyond the West
// The mountain wall north of the West, Runner's Canyon running up through it, the caves of Goldmine Pass inside it,
// the North on the far side, and the Back Country past the mountains to the West's west. Everything here is laid
// after the West is finished, with its own dice, so the West comes out exactly as it always did.
int zone_of(int x, int y) {
    if (worldCountry) return ov_zone(x, y);
    if (y >= WEST_Y) return x >= WEST_X ? Z_WEST : Z_BACK;
    if (x < WEST_X) return Z_WILD;
    if (y >= DUNE_Y0 && y < DUNE_Y1 && x >= DUNE_X0) return Z_DUNES;
    return y >= BAND_Y ? Z_BAND : Z_NORTH;
}

// the canyon: its middle and its half-width, row by row (it runs from the West's north rim to the North's south rim)
#define CAN_Y0 (BAND_Y - 70)
#define CAN_Y1 (WEST_Y + 26)
float canyon_cx(float y) { float t = y - BAND_Y; return 960 + 110 * sinf(t / 230.f) + 40 * sinf(t / 71.f + 1.3f); }
static float canyon_hw(float y) {
    float t = y - BAND_Y;
    float hw = 80 + 30 * sinf(t / 150.f + 0.7f) + 14 * sinf(t / 53.f);
    float top = t < 90 ? 0.42f + 0.58f * clampf(t / 90.f, 0, 1) : 1;
    float bot = (WEST_Y - 70) - y < 0 ? 0.36f : (WEST_Y - y) < 160 ? 0.36f + 0.64f * clampf(((WEST_Y - 70) - y) / 90.f, 0, 1) : 1;
    return hw * fminf(top, bot);
}
static bool canyon_open(int x, int y, float *edge) {
    if (y < CAN_Y0 || y > CAN_Y1) return false;
    float d = fabsf(x - canyon_cx((float)y)), hw = canyon_hw((float)y) + (fbm(x / 20.f, y / 20.f, 931) - 0.5f) * 26;
    if (edge) *edge = hw - d;
    return d < hw;
}

// ---------------------------------------------------------------- the canyon line
// Double track: north up the canyon's west side, round a loop at Bonanza City, back down the east side, round a loop
// at Runner's Gate. Straight runs and square jogs, like the rest of the territory's track, and the jogs are staggered
// so the two tracks never cross.
#define L2_Y0 (WEST_Y + 40)     // the south loop
#define L2_STEP 160
#define L2_RUNS 9               // runs of track from the south loop to the north loop
#define L2_GAP 6                // each track's distance from the middle
static int l2x(int k) { return 4 * (int)roundf(canyon_cx((float)(L2_Y0 - L2_STEP * k)) / 4.f); }
static int l2y(int k) { return L2_Y0 - L2_STEP * k; }

int canyon_line_corners(short (*c)[2], int max) {
    int n = 0;
#define PUT(X, Y) do { if (n < max) { c[n][0] = (short)(X); c[n][1] = (short)(Y); n++; } } while (0)
    int yN = l2y(L2_RUNS) - 8, yS = L2_Y0 + 8;
    // start halfway up the first run of the west track, so the end of the loop meets it in a straight line
    PUT(l2x(0) - L2_GAP, L2_Y0 - 40);
    for (int k = 0; k < L2_RUNS; k++) {
        int xa = l2x(k), xb = l2x(k + 1), jr = l2y(k) - L2_STEP / 2;
        if (xa == xb) continue;
        int r = xb > xa ? jr : jr + 12;   // the side it jogs toward goes first
        PUT(xa - L2_GAP, r); PUT(xb - L2_GAP, r);
    }
    PUT(l2x(L2_RUNS) - L2_GAP, yN); PUT(l2x(L2_RUNS) + L2_GAP, yN);
    for (int k = L2_RUNS - 1; k >= 0; k--) {
        int xa = l2x(k), xb = l2x(k + 1), jr = l2y(k) - L2_STEP / 2;
        if (xa == xb) continue;
        int r = xb > xa ? jr + 12 : jr;
        PUT(xb + L2_GAP, r); PUT(xa + L2_GAP, r);
    }
    PUT(l2x(0) + L2_GAP, yS); PUT(l2x(0) - L2_GAP, yS);
    PUT(l2x(0) - L2_GAP, L2_Y0 - 40);
#undef PUT
    return n;
}

// the North loop: round the valley, past Elk Creek in the west, Timberline in the north and Bonanza City in the south
#define NL_X0 WX(150)
#define NL_X1 WX(777)
#define NL_Y0 238
#define NL_Y1 496
int north_line_corners(short (*c)[2], int max) {
    int n = 0;
#define PUT(X, Y) do { if (n < max) { c[n][0] = (short)(X); c[n][1] = (short)(Y); n++; } } while (0)
    // start partway along the south side, so the end of the loop meets it on a straight
    PUT(NL_X0 + 120, NL_Y1); PUT(NL_X1, NL_Y1); PUT(NL_X1, NL_Y0); PUT(NL_X0, NL_Y0); PUT(NL_X0, NL_Y1); PUT(NL_X0 + 120, NL_Y1);
#undef PUT
    return n;
}

void north_stations(RailStation *st) {
    st[0] = (RailStation){"Bonanza City", 3, (short)(towns[TN_BONANZA].x - 26), (short)(towns[TN_BONANZA].x - 6), NL_Y1, 1, 0};
    st[1] = (RailStation){"Elk Creek", 3, (short)(towns[TN_ELK].y - 9), (short)(towns[TN_ELK].y + 9), NL_X0, 1, 1};
    st[2] = (RailStation){"Timberline", 3, (short)(towns[TN_TIMBER].x - 10), (short)(towns[TN_TIMBER].x + 10), NL_Y0, -1, 0};
}

// the canyon line's stations: each stop has a platform beside both tracks, so the train stops going up and coming down
void canyon_stations(RailStation *st) {
    static const char *NM[3] = {"Runner's Gate", "Runner's Rest", "Bonanza City"};
    static const int RUN[3] = {0, 4, L2_RUNS};
    for (int s = 0; s < 3; s++) {
        int k = RUN[s], x = l2x(k);
        int y0 = s == 2 ? l2y(k) + 8 : s == 0 ? L2_Y0 - 30 : l2y(k) - 10, y1 = y0 + 18;
        for (int side = 0; side < 2; side++) {
            RailStation *r = &st[s * 2 + side];
            r->name = NM[s]; r->line = 2; r->vert = 1;
            r->x0 = (short)y0; r->x1 = (short)y1;
            r->y = (short)(side ? x + L2_GAP : x - L2_GAP);
            r->side = (signed char)(side ? 1 : -1);
            // the two ends of the loop get one platform, on the town side: a train only stops there once a lap
            if (s != 1 && !side) { r->line = 255; r->x0 = r->x1 = -1; }
        }
    }
}

// where the new towns and landmarks stand: worked out once from the canyon's shape
typedef struct { const char *name; short x, y; unsigned char kind, tier, story; } PoiDef2;
static PoiDef2 POIDEF2[40];
static int NPOIDEF2;

// ---------------------------------------------------------------- 1.15.2: the counties' borders
// The lines between the counties don't run ruler-straight. Each swings back and forth across its line, so the land on
// one side bulges into the rock of the other and the rock into the land. zone_of() keeps the straight lines (the law,
// the towns and the story go by those); the land is laid by these. Where two counties' open country meets, a wall of
// rock stands along the swung line, and the passes are cut through it afterwards just the same. The swing dies away
// near a town or a landmark, and the canyon's lake and the dune gap's end stay where they were.
static short bdWX[MAP_H], bdD0[MAP_H], bdWY[MAP_W], bdNY[MAP_W], bdDY0[MAP_W], bdDY1[MAP_W], bdOut[4][MAP_H];
static float swing(float s, unsigned seed) {
    float p1 = h2((int)seed, 1, 977) * 6.283f, p2 = h2((int)seed, 2, 977) * 6.283f, p3 = h2((int)seed, 3, 977) * 6.283f;
    float v = 0.52f * sinf(s / 118.f + p1) + 0.27f * sinf(s / 51.f + p2) + 0.11f * sinf(s / 21.f + p3) + (vnoise(s / 73.f, 0.37f, seed) - 0.5f) * 0.6f;
    return clampf(v * 1.15f, -1, 1);
}
static float sstep(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static float border_calm(float x, float y) {
    float d = 1;
    for (int i = 0; i < NTOWN_MW; i++) d = fminf(d, (hypotf(x - towns[i].x, y - towns[i].y) - towns[i].r - 18) / 55);
    for (int i = 0; i < NPOIDEF; i++) d = fminf(d, (hypotf(x - POIDEF[i].x, y - POIDEF[i].y) - 18) / 40);
    for (int i = 0; i < NPOIDEF2; i++) d = fminf(d, (hypotf(x - POIDEF2[i].x, y - POIDEF2[i].y) - 18) / 40);
    const Town *rr = &towns[TN_RUNNERS];
    d = fminf(d, (hypotf(x - (DUNE_X0 + 32), y - (rr->y + 14)) - 30) / 60);
    return sstep(d);
}
static void borders_build(void) {
    if (getenv("DG_FLATBORDERS")) {
        for (int y = 0; y < MAP_H; y++) { bdWX[y] = WEST_X; bdD0[y] = DUNE_X0; bdOut[0][y] = bdOut[1][y] = 0; }
        for (int x = 0; x < MAP_W; x++) { bdWY[x] = WEST_Y; bdNY[x] = BAND_Y; bdDY0[x] = DUNE_Y0; bdDY1[x] = DUNE_Y1; if (x < MAP_H) bdOut[2][x] = bdOut[3][x] = 0; }
        return;
    }
    for (int y = 0; y < MAP_H; y++) {
        // the far west's east line: held in where the canyon meets the North, kept short of Goldmine Pass's caves
        float a = 16 + 34 * sstep((y - (BAND_Y - 40)) / 80.f) - 16 * sstep((y - (WEST_Y - 40)) / 80.f);
        float s = swing((float)y, 101) * a * border_calm(WEST_X, (float)y);
        if (y >= BAND_Y - 40 && y < WEST_Y + 40) s = fminf(s, 10);
        if (y >= WEST_Y + 40) s = clampf(s, -34, 24);   // the passes to the Back Country still reach across
        bdWX[y] = (short)roundf(WEST_X + s);
        // the dunes' west line, never nearer the canyon than it was
        float d0 = DUNE_X0 + swing((float)y, 103) * 36 * border_calm(DUNE_X0, (float)y);
        float lim = canyon_cx((float)y) + canyon_hw((float)y) + 44;
        if (lim > d0 && border_calm(DUNE_X0, (float)y) > 0.5f) d0 = fminf(lim, DUNE_X0 + 26.f);
        bdD0[y] = (short)roundf(d0);
        // and the map's own west and east edges: the open land stops two to fourteen tiles short of them
        bdOut[0][y] = (short)roundf(15 + 14 * swing((float)y, 141));
        bdOut[1][y] = (short)roundf(15 + 14 * swing((float)y, 143));
    }
    for (int x = 0; x < MAP_W; x++) {
        // the line under the canyon and Runner's Canyon: the canyon country only ever bulges south, so its lake stays
        float sw = swing((float)x, 107) * 52, sg = (0.5f + 0.5f * swing((float)x, 109)) * 46, k = sstep((x - (WEST_X - 30)) / 60.f);
        bdWY[x] = (short)roundf(WEST_Y + (sg * (1 - k) + sw * k) * border_calm((float)x, WEST_Y));
        bdNY[x] = (short)roundf(BAND_Y + swing((float)x, 113) * 56 * border_calm((float)x, BAND_Y));
        bdDY0[x] = (short)roundf(DUNE_Y0 + swing((float)x, 127) * 44 * border_calm((float)x, DUNE_Y0));
        bdDY1[x] = (short)roundf(fminf(DUNE_Y1 + swing((float)x, 131) * 34 * border_calm((float)x, DUNE_Y1), bdWY[x] - 30.f));
        if (x < MAP_H) { bdOut[2][x] = (short)roundf(15 + 14 * swing((float)x, 147)); bdOut[3][x] = (short)roundf(15 + 14 * swing((float)x, 149)); }
    }
}
static int min4(int a, int b, int c, int d) { int m = a < b ? a : b; if (c < m) m = c; return d < m ? d : m; }
// which county's land this tile is, by the swung borders, and how far it lies inside that county's edge. Where two
// counties' open country meet, the edge counts three tiles nearer, so the wall between them is never thin.
static int tzone(int x, int y, int *e) {
    int xw = bdWX[y], yw = bdWY[x];
    int ow = x - bdOut[0][y], oe = MAP_W - 1 - x - bdOut[1][y], on = y - bdOut[2][x], os = MAP_H - 1 - y - bdOut[3][x];
    if (y >= yw) {
        if (x >= xw) { *e = min4(y - yw, x - xw - 3, oe, os); return Z_WEST; }
        *e = min4(y - yw - 3, xw - 1 - x - 3, ow, os); return Z_BACK;
    }
    if (x < xw) { *e = min4(ow, on, xw - 1 - x - (y < BAND_Y ? 3 : 0), yw - 1 - y - 3); return Z_GRAND; }
    int d0 = bdD0[y], dy0 = bdDY0[x], dy1 = bdDY1[x];
    if (x >= d0 && y >= dy0 && y < dy1) { *e = min4(x - d0, y - dy0, dy1 - 1 - y, oe); return Z_DUNES; }
    int yn = bdNY[x];
    if (y >= yn) { *e = 0; return Z_BAND; }
    *e = min4(x - xw - 3, on, oe, yn - 1 - y);
    return Z_NORTH;
}
void borders_debug(void) {
    fprintf(stderr, "BORDER WY:");
    for (int x = 0; x < MAP_W; x += 32) fprintf(stderr, " %d", bdWY[x] - WEST_Y);
    fprintf(stderr, "\nBORDER NY:");
    for (int x = 0; x < MAP_W; x += 32) fprintf(stderr, " %d", bdNY[x] - BAND_Y);
    fprintf(stderr, "\nBORDER WX:");
    for (int y = 0; y < MAP_H; y += 64) fprintf(stderr, " %d", bdWX[y] - WEST_X);
    fprintf(stderr, "\nBORDER calm WY:");
    for (int x = 0; x < MAP_W; x += 32) fprintf(stderr, " %.1f", border_calm((float)x, WEST_Y));
    fprintf(stderr, "\n");
}
int zone_land(int x, int y) { int e; if (worldCountry) return ov_zone(x, y); return tzone(x < 0 ? 0 : x >= MAP_W ? MAP_W - 1 : x, y < 0 ? 0 : y >= MAP_H ? MAP_H - 1 : y, &e); }

static Vector2 runnersGate;   // the canyon line's south end, just inside the canyon mouth
static Vector2 caveIn, caveOut;   // Goldmine Pass: the mine mouth in the West, and the way out into the North
// how far a tile is from the nearest railroad, in tiles (sampled, good to a tile or so)
static float rail_dist(float x, float y) {
    float bd = 1e18f;
    for (int L = 0; L < NRL; L++)
        for (int i = 0; i < rlN[L]; i += 6) {
            float dx = rlPt[L][i].x / TILE - x, dy = rlPt[L][i].y / TILE - y, d = dx * dx + dy * dy;
            if (d < bd) bd = d;
        }
    return sqrtf(bd);
}
// open ground all round a spot
static bool spot_open(int cx, int cy, int r) {
    int open = 0, tot = 0;
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++) {
            if (!inb(x, y)) return false;
            tot++;
            if (!wal[y][x] && ter[y][x] != T_WATER && !bldAt[y][x] && !(tfl[y][x] & (TF_ROAD | TF_TOWN | TF_RAIL))) open++;
        }
    return open * 10 >= tot * 9;
}
// The canyon's and the North's landmarks keep clear of the railroad and the caravan trail: a camp with a train
// through the middle of it is no camp.
static void pois2_off_rails(void) {
    for (int i = 0; i < NPOIDEF2; i++) {
        PoiDef2 *d = &POIDEF2[i];
        float need = d->kind == PO_BIGCAMP || d->kind == PO_GHOST || d->kind == PO_RANCH ? 26 : 18;
        if (rail_dist(d->x, d->y) >= need) continue;
        int z = zone_of(d->x, d->y);
        bool done = false;
        for (int r = 4; r <= 120 && !done; r += 3)
            for (int k = 0; k < 24 && !done; k++) {
                float a = k * PI / 12;
                int x = d->x + (int)roundf(cosf(a) * r), y = d->y + (int)roundf(sinf(a) * r * 0.5f);
                if (zone_of(x, y) != z || !spot_open(x, y, 7) || rail_dist((float)x, (float)y) < need) continue;
                if (z == Z_BAND && fabsf(x - (canyon_cx((float)y) + L2_GAP + 16)) < 14) continue;
                d->x = (short)x; d->y = (short)y; done = true;
            }
    }
}
static Vector2 poi2_at(const char *name, Vector2 fallback) {
    for (int i = 0; i < NPOIDEF2; i++) if (!strcmp(POIDEF2[i].name, name)) return (Vector2){POIDEF2[i].x, POIDEF2[i].y + 6.f};
    return fallback;
}
static void add_poi2(const char *name, int x, int y, int kind, int tier) {
    if (NPOIDEF2 >= 40) return;
    POIDEF2[NPOIDEF2++] = (PoiDef2){name, (short)x, (short)y, (unsigned char)kind, (unsigned char)tier, 255};
}

static void expansion_layout(void) {
    towns[TN_RUNNERS].x = (short)(l2x(4) + L2_GAP + 42); towns[TN_RUNNERS].y = (short)(l2y(4) + 2);
    towns[TN_BONANZA].x = (short)(l2x(L2_RUNS) + L2_GAP + 62); towns[TN_BONANZA].y = (short)(l2y(L2_RUNS) + 28);
    runnersGate = (Vector2){canyon_cx(WEST_Y + 4), WEST_Y + 4};
    caveIn = (Vector2){WX(150), WY(22)};
    caveOut = (Vector2){WX(168), BAND_Y - 18};
    NPOIDEF2 = 0;
    // Runner's Canyon
    add_poi2("Bleached Bones", (int)canyon_cx(1560) - 40, 1560, PO_CAMP, 3);
    add_poi2("Sandsea Camp", (int)canyon_cx(1040) + 44, 1040, PO_BIGCAMP, 4);
    add_poi2("Windbreak", (int)canyon_cx(1700) + 36, 1700, PO_REST, 3);
    add_poi2("Dry Lake Wells", (int)canyon_cx(800) - 46, 800, PO_OASIS, 3);
    add_poi2("Drifting Sands", (int)canyon_cx(1420) + 52, 1420, PO_CAMP, 3);
    add_poi2("Caravan Graves", (int)canyon_cx(930) - 30, 930, PO_GHOST, 4); POIDEF2[NPOIDEF2 - 1].story = 7;
    add_poi2("Rattler Wash", (int)canyon_cx(1650) - 62, 1650, PO_CAMP, 3);
    add_poi2("Buzzard Flats", (int)canyon_cx(1360) - 46, 1360, PO_CAMP, 3);
    add_poi2("Dead Man's Dune", (int)canyon_cx(720) + 60, 720, PO_BIGCAMP, 4);
    // the North
    add_poi2("Elk Meadow Ranch", WX(110), 470, PO_RANCH, 4);
    add_poi2("Timber Camp", WX(780), 330, PO_BIGCAMP, 5);
    add_poi2("Black Lake", WX(300), 330, PO_REST, 4);
    add_poi2("Old Fort Ashby", WX(560), 70, PO_GHOST, 5); POIDEF2[NPOIDEF2 - 1].story = 11;
    add_poi2("Wolf Ridge", WX(80), 140, PO_BIGCAMP, 5);
    add_poi2("Thunder Falls", WX(840), 90, PO_CAMP, 5);
    add_poi2("Bonanza Mine", WX(620), 420, PO_MINE, 5);
    add_poi2("Grizzly Pass", WX(470), 285, PO_CAMP, 5);
    add_poi2("Hunter's Lodge", WX(240), 560, PO_REST, 4);
    add_poi2("Wild Horse Meadows", WX(640), 600, PO_HORSES, 4);
    add_poi2("Silver Spur Ranch", WX(860), 470, PO_RANCH, 4);
    add_poi2("Cutthroat Hollow", WX(60), 300, PO_CAMP, 4);
    add_poi2("Bear Creek Camp", WX(420), 440, PO_CAMP, 4);
    add_poi2("Rustlers' Meadow", WX(330), 575, PO_BIGCAMP, 4);
    add_poi2("Lone Pine Camp", WX(830), 580, PO_CAMP, 5);
    // the Back Country
    add_poi2("Painted Rock", 330, WY(150), PO_CAMP, 4);
    add_poi2("Eagle Crag", 110, WY(240), PO_BIGCAMP, 4); POIDEF2[NPOIDEF2 - 1].story = 9;
    add_poi2("Hermit's Shack", 350, WY(440), PO_REST, 3);
    add_poi2("Juniper Ranch", 250, WY(560), PO_RANCH, 3);
    add_poi2("Bone Arch", 60, WY(400), PO_CAMP, 4);
    add_poi2("Lost Mission", 290, WY(60), PO_MISSION, 4);
    add_poi2("Snake Ridge", 300, WY(420), PO_CAMP, 3);
    add_poi2("Owlhoot Notch", 74, WY(150), PO_CAMP, 3);
    add_poi2("Coyote Gulch", 380, WY(560), PO_CAMP, 4);
}

// what the land does where the zones meet: towns and landmarks get open ground around them
static float zone_bias(int x, int y) {
    float b = 0;
    for (int i = TN_RUNNERS; i < NTOWN_MW; i++) {
        float d = hypotf((float)(x - towns[i].x), (y - towns[i].y) * 1.3f) / (towns[i].r + 10.f);
        if (d < 1) b -= 2; else if (d < 1.6f) b -= (1.6f - d) * 1.2f;
    }
    for (int i = 0; i < NPOIDEF2; i++) {
        float r = POIDEF2[i].kind == PO_CAMP || POIDEF2[i].kind == PO_REST ? 11 : 16;
        float d = hypotf((float)(x - POIDEF2[i].x), (float)(y - POIDEF2[i].y)) / r;
        if (d < 1) b -= 2; else if (d < 1.4f) b -= (1.4f - d) * 1.2f;
    }
    return b;
}

static void north_tile(int x, int y, unsigned char *solid) {
    int nx = x - WEST_X, ny = y;
    int e = tzE;
    float b = edge_push(e, x, y, 9);
    b += zone_bias(x, y);
    float edge;
    bool open = canyon_open(x, y, &edge);
    *solid = !open && (e < 2 || fbm(nx / 30.f, ny / 30.f, 611) + b > 0.71f);
    if (ell(nx, ny, 0, 215, 31, 36) + (vnoise(nx / 5.f, ny / 5.f, 613) - 0.5f) * 0.3f < 1) *solid = 1;
    float n1 = fbm(nx / 34.f, ny / 34.f, 623), n2 = fbm(nx / 18.f, ny / 18.f, 641), n3 = vnoise(nx / 6.f, ny / 6.f, 657), n4 = fbm(nx / 70.f, ny / 70.f, 671);
    int t = T_GRASS;
    if (n4 > 0.55f && n2 > 0.38f) t = T_PINE;
    if (n2 > 0.68f) t = T_ROCK;
    else if (n1 < 0.33f && n3 > 0.45f) t = T_DIRT;
    else if (n1 > 0.64f && n3 < 0.42f) t = T_SCRUB;
    // drier toward the canyon: the south of the North is sage and sand
    float dry = (ny - 470) / 150.f + (n3 - 0.5f) * 0.5f;
    if (dry > 0.25f && t != T_ROCK) t = n2 > 0.55f ? T_HARD : n1 > 0.48f ? T_SCRUB : t == T_PINE ? T_GRASS : t;
    if (dry > 0.8f && t != T_ROCK) t = n1 > 0.5f ? T_SAND : T_HARD;
    if (open) t = edge > 18 ? (n2 > 0.55f ? T_DUNE : T_SAND) : T_HARD;
    // Black Lake, Elk River and the falls country
    if (ell(nx, ny, 300, 296, 40, 22) + (n3 - 0.5f) * 0.4f < 1) { t = T_WATER; *solid = 0; }
    if (ell(nx, ny, 650, 410, 26, 15) + (n3 - 0.5f) * 0.4f < 1) { t = T_WATER; *solid = 0; }
    float rv = 120 + 60 * sinf(ny / 90.f) + 18 * sinf(ny / 23.f);
    if (ny < 290 && fabsf(nx - (rv + (300 - rv) * clampf((ny - 200) / 90.f, 0, 1))) < 1.6f + n3 * 1.6f) { t = T_WATER; *solid = 0; }
    float rv2 = 400 + 250 * clampf((nx - 330) / 300.f, 0, 1) - 0 * ny;
    if (nx > 330 && nx < 640 && fabsf(ny - (300 + (rv2 - 400) * 0.36f + 10 * sinf(nx / 31.f))) < 1.5f + n3 * 1.4f) { t = T_WATER; *solid = 0; }
    ter[y][x] = (unsigned char)t;
}

static void back_tile(int x, int y, unsigned char *solid) {
    int bx = x, by = y - WEST_Y;
    int e = tzE;
    float b = edge_push(e, x, y, 11);
    b += zone_bias(x, y);
    // broad valleys where the folk live, and the trails between them
    if (ell(bx, by, 210, 300, 120, 70) < 1) b -= 0.35f;
    if (ell(bx, by, 130, 520, 110, 60) < 1) b -= 0.3f;
    if (ell(bx, by, 300, 120, 90, 60) < 1) b -= 0.2f;
    *solid = e < 2 || fbm(bx / 22.f, by / 22.f, 811) + b > 0.56f;
    float n1 = fbm(bx / 30.f, by / 30.f, 823), n2 = fbm(bx / 16.f, by / 16.f, 841), n3 = vnoise(bx / 6.f, by / 6.f, 857);
    int t = T_HARD;
    if (n2 > 0.56f) t = T_ROCK;
    else if (n1 < 0.38f) t = T_DIRT;
    else if (n1 > 0.6f && n3 > 0.4f) t = T_SCRUB;
    if (ell(bx, by, 210, 300, 100, 56) + (n3 - 0.5f) * 0.4f < 1 && t != T_ROCK) t = n1 > 0.5f ? T_GRASS : T_SCRUB;
    if (ell(bx, by, 130, 520, 90, 46) + (n3 - 0.5f) * 0.4f < 1 && t != T_ROCK) t = n2 > 0.5f ? T_SCRUB : T_DIRT;
    ter[y][x] = (unsigned char)t;
}


// ---------------------------------------------------------------- 1.15.0: the Grand Canyon
// A river winds down the middle of the far west, deep in an inner gorge. Above it the canyon climbs in steps: a broad
// terrace, the red wall, the upper canyon full of buttes and temples, and the rim, each step a band of cliff with gaps
// where the trails go down. Side canyons cut through every band from the river to the rim. Pine forest on the north
// rim, juniper and scrub on the south.
static const short GRV[][2] = {{150, -80}, {150, 40}, {165, 170}, {215, 320}, {280, 470}, {290, 610}, {240, 770}, {175, 940}, {150, 1110},
                               {195, 1280}, {270, 1440}, {285, 1600}, {225, 1750}, {185, 1860}, {180, 2000}};
#define NGRV (int)(sizeof GRV / sizeof GRV[0])
float grand_river_x(float y) {
    int i = 1;
    while (i < NGRV - 3 && GRV[i + 1][1] <= y) i++;
    float y1 = GRV[i][1], y2 = GRV[i + 1][1];
    float t = clampf((y - y1) / (y2 - y1), 0, 1), t2 = t * t, t3 = t2 * t;
    float p0 = GRV[i - 1][0], p1 = GRV[i][0], p2 = GRV[i + 1][0], p3 = GRV[i + 2][0];
    float x = 0.5f * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3);
    return x + 5 * sinf(y / 23.f);
}
// side canyons: where on the river they start, which side they climb, how far
static const short GSC[][3] = {{120, 1, 150}, {240, -1, 150}, {390, 1, 140}, {520, -1, 80}, {660, 1, 150}, {820, -1, 150}, {980, 1, 90},
                               {1060, -1, 160}, {1180, 1, 150}, {1330, -1, 150}, {1480, 1, 85}, {1620, -1, 150}, {1760, 1, 150}, {1850, -1, 90}};
#define NGSC (int)(sizeof GSC / sizeof GSC[0])
static bool grand_side(int x, int y, float rx, float *depth) {
    float s = x - rx, d = fabsf(s);
    for (int k = 0; k < NGSC; k++) {
        if ((s > 0) != (GSC[k][1] > 0) || d > GSC[k][2]) continue;
        float cy = GSC[k][0] + 16 * sinf(d / 23.f + k) + 8 * sinf(d / 9.f + k * 2);
        float w = 4.5f + 3.5f * vnoise(d / 14.f, k * 3.1f, 3301) - (d > GSC[k][2] - 20 ? (d - (GSC[k][2] - 20)) * 0.18f : 0);
        if (fabsf(y - cy) < w) { if (depth) *depth = d; return true; }
    }
    return false;
}
// Havasu: a side-canyon basin of blue-green pools under a waterfall
#define HAV_X 66
#define HAV_Y 1066
static bool grand_havasu(int x, int y) { return ell(x, y, HAV_X, HAV_Y, 46, 32) + (vnoise(x / 6.f, y / 6.f, 3311) - 0.5f) * 0.3f < 1; }
static bool grand_pool(int x, int y) {
    return ell(x, y, HAV_X - 22, HAV_Y - 14, 9, 5) + (vnoise(x / 3.f, y / 3.f, 3313) - 0.5f) * 0.4f < 1 ||
           ell(x, y, HAV_X + 20, HAV_Y - 18, 8, 4.5f) + (vnoise(x / 3.f, y / 3.f, 3317) - 0.5f) * 0.4f < 1 ||
           ell(x, y, HAV_X - 30, HAV_Y + 12, 7, 4) + (vnoise(x / 3.f, y / 3.f, 3319) - 0.5f) * 0.4f < 1;
}

// where the steps fall on a row, on one side: the inner gorge's wall, the red wall, the rim
static void grand_steps(float y, int side, float *g1, float *r1, float *rim) {
    *g1 = 9 + 5 * vnoise(y / 40.f, side * 17 + 3, 3061);
    *r1 = *g1 + 4 + 22 + 18 * vnoise(y / 60.f, side * 31 + 5, 3071);
    *rim = *r1 + 5 + 40 + 30 * vnoise(y / 80.f, side * 41 + 7, 3081);
}
#define GRAND_LAKE_Y 1890
static void grand_tile(int x, int y, unsigned char *solid) {
    int e = tzE;
    float rx = grand_river_x((float)y), s = x - rx, d = fabsf(s);
    int side = s > 0 ? 1 : 0;
    float n1 = fbm(x / 30.f, y / 30.f, 3021), n2 = fbm(x / 14.f, y / 14.f, 3031), n3 = vnoise(x / 5.f, y / 5.f, 3041);
    float rw = 2.2f + 1.4f * vnoise(y / 9.f, 11, 3051);
    float g1, r1, rim;
    grand_steps((float)y, side, &g1, &r1, &rim);
    bool sideC = grand_side(x, y, rx, NULL);
    int t = T_HARD;
    bool wall = false;
    if (d < rw) t = T_WATER;
    else if (d < rw + 3) t = T_SAND;
    else if (d < g1) t = d < rw + 6 && n3 > 0.45f ? T_SCRUB : n2 > 0.6f ? T_ROCK : T_HARD;
    else if (d < g1 + 4) { wall = vnoise(y / 26.f, side * 7 + 1, 3091) < 0.74f; t = T_ROCK; }
    else if (d < r1) { t = n1 > 0.56f ? T_ROCK : n3 > 0.62f ? T_SCRUB : T_HARD; wall = fbm(x / 12.f, y / 12.f, 3101) > 0.72f; }
    else if (d < r1 + 5) { wall = vnoise(y / 26.f, side * 7 + 2, 3091) < 0.74f; t = T_ROCK; }
    else if (d < rim) { t = n2 > 0.48f ? T_ROCK : T_HARD; wall = fbm(x / 18.f, y / 18.f, 3111) > 0.56f; }
    else if (d < rim + 5) { wall = vnoise(y / 26.f, side * 7 + 3, 3091) < 0.76f; t = T_ROCK; }
    else {
        // the rims: pine on the north, juniper and scrub in the middle, desert in the south
        float north = clampf((700 - y) / 250.f, 0, 1) + (n1 - 0.5f) * 0.3f;
        if (north > 0.5f) t = n2 > 0.55f ? T_PINE : n3 > 0.3f ? T_GRASS : T_DIRT;
        else if (y < 1500) t = n1 > 0.52f ? T_SCRUB : n2 > 0.6f ? T_ROCK : T_DIRT;
        else t = n1 > 0.58f ? T_SCRUB : n2 > 0.55f ? T_SAND : T_HARD;
        wall = fbm(x / 24.f, y / 24.f, 3121) > 0.74f;
    }
    // the fords: sandbars where the river runs shallow
    static const short FORD[] = {300, 700, 1100, 1500, 1800};
    if (t == T_WATER) for (int k = 0; k < 5; k++) if (fabsf((float)(y - FORD[k])) < 2.6f) t = T_SAND;
    if (sideC && t != T_WATER) {
        wall = false;
        t = n3 > 0.55f ? T_SAND : T_HARD;
        if (d > rim) t = n1 > 0.5f ? T_SCRUB : T_HARD;
    }
    if (grand_havasu(x, y)) { wall = false; t = n3 > 0.4f ? T_GRASS : T_SCRUB; if (grand_pool(x, y)) t = T_WATER; }
    // the river ends in a lake under the south wall and sinks into the rock
    float lk = ell(x, y, grand_river_x(GRAND_LAKE_Y), GRAND_LAKE_Y, 22, 13) + (n3 - 0.5f) * 0.3f;
    if (lk < 1) { t = T_WATER; wall = false; }
    else if (lk < 1.5f && !wall) t = n3 > 0.5f ? T_SAND : T_SCRUB;
    else if (t == T_WATER && y > GRAND_LAKE_Y) { t = T_ROCK; wall = true; }
    // the Kaibab's mountain: a ridge of rock along the east side of the north rim, the caverns inside it
    if (ell(x, y, 426, 212, 34, 122) + (vnoise(x / 9.f, y / 9.f, 3123) - 0.5f) * 0.35f < 1) wall = true;
    if (edge_solid(e, x, y, 7)) wall = true;
    *solid = wall && t != T_WATER;
    ter[y][x] = (unsigned char)(*solid ? T_ROCK : t);
}

// ---------------------------------------------------------------- 1.15.0: the dunes east of Runner's Rest
// A little sea of sand behind the canyon's east wall: big dunes, rock islands, a few wells. Camps, mostly.
static void dune_tile(int x, int y, unsigned char *solid) {
    int e = tzE;
    float n1 = fbm(x / 22.f, y / 22.f, 3501), n2 = fbm(x / 11.f, y / 11.f, 3511), n3 = vnoise(x / 5.f, y / 5.f, 3521);
    float e2 = e + (fbm(x / 10.f, y / 10.f, 3541) - 0.5f) * 18 + (fbm(x / 46.f, y / 46.f, 3551) - 0.5f) * 90;
    float b = e2 < 24 ? (24 - e2) * 0.07f : 0;
    b += zone_bias(x, y);
    *solid = e < 2 || fbm(x / 18.f, y / 18.f, 3531) + b > 0.68f;
    int t = n1 > 0.44f ? T_DUNE : n2 > 0.62f ? T_HARD : T_SAND;
    if (ell(x, y, 1190, 1600, 40, 26) + (n3 - 0.5f) * 0.3f < 1) t = T_SALT;
    if (*solid) t = T_ROCK;
    ter[y][x] = (unsigned char)t;
}

static void zone_terrain(int x, int y, int z, unsigned char *solid) {
    tvar[y][x] = (unsigned char)(h2(x + 7777, y + 3333, 5) * 255);
    if (z == Z_NORTH) { north_tile(x, y, solid); return; }
    if (z == Z_BACK) { back_tile(x, y, solid); return; }
    if (z == Z_GRAND) { grand_tile(x, y, solid); return; }
    if (z == Z_DUNES) { dune_tile(x, y, solid); return; }
    *solid = 1;
    ter[y][x] = T_ROCK;
    float edge;
    if (z == Z_BAND && hypotf((float)(x - towns[TN_RUNNERS].x), (y - towns[TN_RUNNERS].y) * 1.3f) < towns[TN_RUNNERS].r + 16) { *solid = 0; ter[y][x] = T_HARD; return; }
    if (z == Z_BAND && canyon_open(x, y, &edge)) {
        float n1 = fbm(x / 30.f, y / 30.f, 951), n3 = vnoise(x / 6.f, y / 6.f, 957);
        // rock islands stand up out of the sand here and there, never in the middle where the line and the trail run
        bool island = fbm(x / 16.f, y / 16.f, 941) > 0.73f && fabsf(x - canyon_cx((float)y)) > 30;
        *solid = island;
        int t = n1 > 0.53f ? T_DUNE : n1 > 0.4f ? T_SAND : T_HARD;
        if (edge < 14) t = T_HARD;
        if (ell(x, y, canyon_cx(800) - 40, 800, 46, 30) + (n3 - 0.5f) * 0.3f < 1) t = T_SALT;
        if (ell(x, y, canyon_cx(1500) + 20, 1500, 40, 24) + (n3 - 0.5f) * 0.3f < 1) t = T_SALT;
        ter[y][x] = (unsigned char)t;
    }
}

// ---------------------------------------------------------------- caves
static void cave_disc(float cx, float cy, float rx, float ry, unsigned seed) {
    for (int y = (int)(cy - ry - 3); y <= (int)(cy + ry + 3); y++)
        for (int x = (int)(cx - rx - 3); x <= (int)(cx + rx + 3); x++) {
            if (!inb(x, y) || x < 4 || y < 4 || x > MAP_W - 5 || y > MAP_H - 5) continue;
            float d = ell(x, y, cx, cy, rx, ry) + (vnoise(x / 3.f, y / 3.f, seed) - 0.5f) * 0.5f;
            if (d > 1) continue;
            if (bldAt[y][x] || (tfl[y][x] & (TF_TOWN | TF_RAIL))) continue;
            bool was = wal[y][x] != 0;
            wal[y][x] = 0; obj[y][x] = 0; dec[y][x] = 0;
            if (was) ter[y][x] = T_CAVE;
        }
}

// a winding passage between two points, wide enough to ride
static void cave_tunnel(Vector2 a, Vector2 b, float w, unsigned seed) {
    float len = vdist(a, b);
    if (len < 1) return;
    Vector2 dir = {(b.x - a.x) / len, (b.y - a.y) / len}, nrm = {-dir.y, dir.x};
    for (float s = 0; s <= len; s += 1) {
        float t = s / len;
        float wob = (vnoise(s / 17.f, seed * 0.31f, seed) - 0.5f) * 16.f * sinf(PI * t);
        float hw = w * (0.85f + 0.4f * vnoise(s / 9.f, seed * 0.7f, seed + 3));
        cave_disc(a.x + dir.x * s + nrm.x * wob, a.y + dir.y * s + nrm.y * wob, hw, hw, seed + 11);
    }
}

typedef struct { float x, y, rx, ry; unsigned char kind; } Chamber;   // kind: 0 plain, 1 lake, 2 hideout, 3 crystal hall, 4 treasure
#define MAX_CH 96
static void cave_dress(int i0, int i1);
static Chamber cham[MAX_CH];
static int ncham;

static bool in_cave_region(float x, float y) {
    if (y < BAND_Y + 30 || y > WEST_Y - 30 || x < WEST_X + 26) return false;
    float cl = canyon_cx(y) - canyon_hw(y) - 40;
    return x < cl;
}

static void gen_caves(void) {
    ncham = 0;
    // a spine of chambers from the mine mouth up to the North, then side halls off it
    Vector2 prev = {caveIn.x, caveIn.y - 34};
    cave_tunnel(caveIn, prev, 3.0f, 1201);
    int spine = 0;
    for (int k = 0; k < 15; k++) {
        float y = WEST_Y - 70 - k * (WEST_Y - BAND_Y - 120) / 14.f;
        float cl = canyon_cx(y) - canyon_hw(y) - 60;
        float x = WEST_X + 60 + wrf() * fmaxf(40, cl - WEST_X - 120);
        Chamber c = {x, y, 9 + wrf() * 10, 7 + wrf() * 7, 0};
        if (k % 5 == 3) { c.rx += 12; c.ry += 8; c.kind = 1; }
        cham[ncham++] = c;
        cave_disc(c.x, c.y, c.rx, c.ry, 1300 + k);
        cave_tunnel(prev, (Vector2){c.x, c.y}, 2.6f + wrf() * 1.2f, 1400 + k);
        prev = (Vector2){c.x, c.y};
        spine++;
    }
    cave_tunnel(prev, caveOut, 2.8f, 1499);
    cave_tunnel(caveOut, (Vector2){caveOut.x, BAND_Y - 4}, 2.6f, 1498);
    // side halls: some dead ends, some loops
    for (int k = 0; k < 34 && ncham < MAX_CH; k++) {
        float y = BAND_Y + 60 + wrf() * (WEST_Y - BAND_Y - 140);
        float cl = canyon_cx(y) - canyon_hw(y) - 60;
        float x = WEST_X + 50 + wrf() * fmaxf(40, cl - WEST_X - 100);
        if (!in_cave_region(x, y)) continue;
        Chamber c = {x, y, 6 + wrf() * 9, 5 + wrf() * 6, 0};
        int r = wri(0, 99);
        c.kind = r < 14 ? 1 : r < 30 ? 2 : r < 44 ? 3 : r < 58 ? 4 : 0;
        if (c.kind == 2) { c.rx += 8; c.ry += 5; }
        // join it to the nearest chamber already dug
        int best = 0; float bd = 1e9f;
        for (int i = 0; i < ncham; i++) { float d = hypotf(cham[i].x - x, cham[i].y - y); if (d < bd) { bd = d; best = i; } }
        if (bd < 28) continue;
        cham[ncham++] = c;
        cave_disc(c.x, c.y, c.rx, c.ry, 1600 + k);
        cave_tunnel((Vector2){cham[best].x, cham[best].y}, (Vector2){c.x, c.y}, 2.4f + wrf() * 1.0f, 1700 + k);
        if (wri(0, 2) == 0 && ncham > 3) {
            int o = wri(0, ncham - 2);
            if (hypotf(cham[o].x - x, cham[o].y - y) < 160) cave_tunnel((Vector2){cham[o].x, cham[o].y}, (Vector2){c.x, c.y}, 2.4f, 1800 + k);
        }
    }
    cave_dress(0, ncham);
}

// underground lakes, crystals, stalagmites and the odd chest
static void cave_dress(int i0, int i1) {
    for (int i = i0; i < i1; i++) {
        Chamber *c = &cham[i];
        if (c->kind == 1)
            for (int y = (int)(c->y - c->ry); y <= (int)(c->y + c->ry); y++)
                for (int x = (int)(c->x - c->rx); x <= (int)(c->x + c->rx); x++)
                    if (inb(x, y) && ter[y][x] == T_CAVE && ell(x, y, c->x, c->y, c->rx * 0.55f, c->ry * 0.5f) + (vnoise(x / 3.f, y / 3.f, 1900 + i) - 0.5f) * 0.4f < 1) ter[y][x] = T_WATER;
        int nc = c->kind == 3 ? 10 : 2, ns = (int)(c->rx * c->ry / 14);
        for (int k = 0; k < nc + ns; k++) {
            int x = (int)(c->x + (wrf() - 0.5f) * c->rx * 1.7f), y = (int)(c->y + (wrf() - 0.5f) * c->ry * 1.7f);
            if (!inb(x, y) || ter[y][x] != T_CAVE || obj[y][x] || wal[y][x]) continue;
            int nb = 0;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) nb += wal[y + dy][x + dx] != 0 || obj[y + dy][x + dx] != 0;
            if (nb > 1) continue;
            put(x, y, k < nc ? PR_CRYSTAL : PR_STALAG);
        }
        if (c->kind == 4 || (c->kind == 3 && wri(0, 1))) {
            for (int k = 0; k < 20; k++) {
                int x = (int)(c->x + (wrf() - 0.5f) * c->rx), y = (int)(c->y + (wrf() - 0.5f) * c->ry);
                if (inb(x, y) && ter[y][x] == T_CAVE && !obj[y][x] && !wal[y][x]) { put(x, y, PR_CHEST); break; }
            }
        }
    }
}

// a hole through the mountains between the West and the Back Country
static void cave_pass(Vector2 a, Vector2 b, unsigned seed) {
    Vector2 m = {(a.x + b.x) / 2, (a.y + b.y) / 2 + (wrf() - 0.5f) * 30};
    cave_tunnel(a, m, 2.8f, seed);
    cave_tunnel(m, b, 2.8f, seed + 1);
    cave_disc(m.x, m.y, 8, 6, seed + 2);
}

// a dry wash between the cliffs, open to the sky
static void sand_canyon(Vector2 a, Vector2 b, unsigned seed) {
    float len = vdist(a, b);
    Vector2 dir = {(b.x - a.x) / len, (b.y - a.y) / len}, nrm = {-dir.y, dir.x};
    for (float s = 0; s <= len; s += 1) {
        float t = s / len;
        float wob = (vnoise(s / 21.f, seed * 0.29f, seed) - 0.5f) * 30.f * sinf(PI * t);
        float hw = 6 + 4 * vnoise(s / 11.f, seed * 0.5f, seed + 5);
        float cx = a.x + dir.x * s + nrm.x * wob, cy = a.y + dir.y * s + nrm.y * wob;
        for (int y = (int)(cy - hw - 2); y <= (int)(cy + hw + 2); y++)
            for (int x = (int)(cx - hw - 2); x <= (int)(cx + hw + 2); x++) {
                if (!inb(x, y) || hypotf(x - cx, y - cy) > hw || bldAt[y][x]) continue;
                wal[y][x] = 0; obj[y][x] = 0;
                ter[y][x] = hypotf(x - cx, y - cy) > hw - 2 ? T_ROCK : vnoise(x / 5.f, y / 5.f, seed + 9) > 0.5f ? T_SAND : T_HARD;
            }
    }
}

// the West's doors: the canyon mouth is broken through its north rim
static void canyon_mouth(void) {
    for (int y = WEST_Y - 10; y < WEST_Y + 70; y++) {
        float cx = canyon_cx(fminf((float)y, (float)CAN_Y1)), hw = 30 + (y - WEST_Y) * 0.4f;
        if (hw < 30) hw = 30;
        for (int x = (int)(cx - hw - 4); x <= (int)(cx + hw + 4); x++) {
            if (!inb(x, y) || bldAt[y][x] || (tfl[y][x] & TF_TOWN)) continue;
            float d = fabsf(x - cx) + (vnoise(x / 4.f, y / 4.f, 2101) - 0.5f) * 8;
            if (d > hw) continue;
            if (wal[y][x] == W_CLIFF) { wal[y][x] = 0; ter[y][x] = T_HARD; }
        }
    }
}

// ---------------------------------------------------------------- the new counties' furniture
static void scatter_zone(int x, int y) {
    int z = zone_land(x, y), t = ter[y][x];
    float r = h2(x + 911, y + 433, 101), r2 = h2(x + 911, y + 433, 202);
    float dens = 0.35f + 1.5f * vnoise(x / 13.f, y / 13.f, 1303);
    if (tfl[y][x] & TF_TOWN) dens *= 0.12f;
    r /= dens;
    int k = 0, d = 0;
    if (t == T_CAVE) {
        if (r2 < 0.04f) d = 1 + DC_PEB2; else if (r2 < 0.06f) d = 1 + DC_PEB1; else if (r2 < 0.064f) d = 1 + DC_BONE; else if (r2 < 0.066f) d = 1 + DC_SKULL;
        dec[y][x] = (unsigned char)d;
        return;
    }
    if (z == Z_NORTH) {
        switch (t) {
        case T_GRASS: if (r < 0.012f) k = PR_PINE; else if (r < 0.018f) k = PR_SPRUCE; else if (r < 0.034f) k = PR_BUSH; else if (r < 0.039f) k = PR_ROCK2; else if (r < 0.049f) k = PR_SHRUB3; break;
        case T_PINE: if (r < 0.09f) k = PR_PINE; else if (r < 0.15f) k = PR_SPRUCE; else if (r < 0.17f) k = PR_BUSH; else if (r < 0.175f) k = PR_DEADTREE; else if (r < 0.18f) k = PR_ROCK1; break;
        case T_SCRUB: if (r < 0.04f) k = PR_SHRUB1; else if (r < 0.06f) k = PR_SHRUB3; else if (r < 0.07f) k = PR_BUSH; else if (r < 0.075f) k = PR_ROCK2; break;
        case T_DIRT: if (r < 0.004f) k = PR_ROCK2; else if (r < 0.008f) k = PR_SHRUB2; break;
        case T_ROCK: if (r < 0.012f) k = PR_ROCK1; else if (r < 0.022f) k = PR_ROCK3; else if (r < 0.027f) k = PR_BIGROCK; else if (r < 0.037f) k = PR_PINE; else if (r < 0.047f) k = PR_SPRUCE; break;
        case T_HARD: if (r < 0.006f) k = PR_ROCK1; else if (r < 0.016f) k = PR_SHRUB2; else if (r < 0.02f) k = PR_DEADTREE; else if (r < 0.024f) k = PR_SHRUB1; break;
        case T_SAND: if (r < 0.01f) k = PR_SHRUB1; else if (r < 0.015f) k = PR_ROCK2; else if (r < 0.018f) k = PR_YUCCA; break;
        }
        switch (t) {
        case T_GRASS: if (r2 < 0.16f) d = 1 + DC_TUFT1; else if (r2 < 0.26f) d = 1 + DC_TUFT2; else if (r2 < 0.3f) d = 1 + DC_TUFT3; else if (r2 < 0.36f) d = 1 + DC_FLOWER; break;
        case T_PINE: if (r2 < 0.05f) d = 1 + DC_TWIG; else if (r2 < 0.08f) d = 1 + DC_TUFT1; break;
        case T_SCRUB: if (r2 < 0.14f) d = 1 + DC_TUFT1; else if (r2 < 0.22f) d = 1 + DC_TUFT2; else if (r2 < 0.25f) d = 1 + DC_FLOWER; break;
        case T_ROCK: if (r2 < 0.05f) d = 1 + DC_PEB2; break;
        case T_HARD: case T_DIRT: if (r2 < 0.04f) d = 1 + DC_PEB1; else if (r2 < 0.06f) d = 1 + DC_TUFT1; break;
        case T_ROAD: if (r2 < 0.03f) d = 1 + DC_HOOF; break;
        }
    } else if (z == Z_GRAND) {
        // the canyon: hoodoos and boulders on the red rock, agave and barrel cactus on the terraces, cottonwood and
        // tamarisk by the water, juniper and pinyon on the south rim, ponderosa pine on the north
        bool hav = grand_havasu(x, y);
        switch (t) {
        case T_HARD: if (r < 0.008f) k = PR_ROCK1; else if (r < 0.016f) k = PR_ROCK3; else if (r < 0.022f) k = PR_ROCK2; else if (r < 0.026f) k = PR_YUCCA; else if (r < 0.029f) k = PR_BARRELCAC; else if (r < 0.033f) k = PR_PEAR; else if (r < 0.04f) k = PR_SHRUB2; else if (r < 0.042f) k = PR_DEADTREE; break;
        case T_ROCK: if (r < 0.012f) k = PR_ROCK1; else if (r < 0.022f) k = PR_ROCK3; else if (r < 0.028f) k = PR_BIGROCK; else if (r < 0.034f) k = PR_SPIRE; else if (r < 0.038f) k = PR_YUCCA; else if (r < 0.041f) k = PR_PEAR; break;
        case T_SAND: if (r < 0.012f) k = PR_SHRUB1; else if (r < 0.02f) k = PR_SHRUB3; else if (r < 0.024f) k = PR_ROCK2; break;
        case T_SCRUB: if (r < 0.03f) k = PR_SHRUB1; else if (r < 0.048f) k = PR_SHRUB3; else if (r < 0.06f) k = PR_MESQUITE; else if (r < 0.066f) k = PR_SPRUCE; else if (r < 0.072f) k = PR_YUCCA; else if (r < 0.075f) k = PR_PEAR; break;
        case T_DIRT: if (r < 0.006f) k = PR_ROCK2; else if (r < 0.012f) k = PR_SHRUB2; else if (r < 0.016f) k = PR_MESQUITE; break;
        case T_GRASS:
            if (hav) { if (r < 0.03f) k = PR_BUSH; else if (r < 0.045f) k = PR_MESQUITE; else if (r < 0.06f) k = PR_SHRUB3; }
            else if (r < 0.014f) k = PR_PINE; else if (r < 0.02f) k = PR_SPRUCE; else if (r < 0.032f) k = PR_BUSH; else if (r < 0.036f) k = PR_ROCK2;
            break;
        case T_PINE: if (r < 0.08f) k = PR_PINE; else if (r < 0.12f) k = PR_SPRUCE; else if (r < 0.14f) k = PR_BUSH; else if (r < 0.145f) k = PR_DEADTREE; break;
        }
        switch (t) {
        case T_HARD: case T_ROCK: if (r2 < 0.05f) d = 1 + DC_PEB2; else if (r2 < 0.07f) d = 1 + DC_CRACK; else if (r2 < 0.073f) d = 1 + DC_SKULL; break;
        case T_SAND: if (r2 < 0.03f) d = 1 + DC_PEB1; else if (r2 < 0.05f) d = 1 + DC_TUFT1; break;
        case T_SCRUB: case T_GRASS: if (r2 < 0.14f) d = 1 + DC_TUFT1; else if (r2 < 0.24f) d = 1 + DC_TUFT2; else if (r2 < 0.28f) d = 1 + DC_FLOWER; break;
        case T_PINE: if (r2 < 0.05f) d = 1 + DC_TWIG; else if (r2 < 0.08f) d = 1 + DC_TUFT1; break;
        case T_DIRT: if (r2 < 0.03f) d = 1 + DC_PEB1; break;
        case T_ROAD: if (r2 < 0.03f) d = 1 + DC_HOOF; break;
        }
    } else if (z == Z_DUNES) {
        // the dunes: next to nothing grows; bones and the odd dead tree
        switch (t) {
        case T_DUNE: if (r < 0.0015f) k = PR_DEADTREE; else if (r < 0.0025f) k = PR_ROCK2; break;
        case T_SAND: if (r < 0.006f) k = PR_SHRUB1; else if (r < 0.009f) k = PR_YUCCA; else if (r < 0.011f) k = PR_CACTUS3; else if (r < 0.014f) k = PR_ROCK2; else if (r < 0.016f) k = PR_DEADTREE; break;
        case T_HARD: if (r < 0.008f) k = PR_ROCK1; else if (r < 0.014f) k = PR_ROCK3; else if (r < 0.018f) k = PR_DEADTREE; else if (r < 0.022f) k = PR_SHRUB2; break;
        case T_ROCK: if (r < 0.014f) k = PR_ROCK1; else if (r < 0.024f) k = PR_ROCK3; else if (r < 0.03f) k = PR_BIGROCK; else if (r < 0.036f) k = PR_SPIRE; break;
        }
        switch (t) {
        case T_DUNE: if (r2 < 0.002f) d = 1 + DC_RIBS; else if (r2 < 0.004f) d = 1 + DC_SKULL; else if (r2 < 0.008f) d = 1 + DC_BONE; break;
        case T_SAND: if (r2 < 0.015f) d = 1 + DC_TUFT1; else if (r2 < 0.03f) d = 1 + DC_PEB1; else if (r2 < 0.034f) d = 1 + DC_BONE; break;
        case T_HARD: case T_ROCK: if (r2 < 0.04f) d = 1 + DC_PEB2; else if (r2 < 0.06f) d = 1 + DC_CRACK; break;
        case T_ROAD: if (r2 < 0.03f) d = 1 + DC_HOOF; break;
        }
    } else {
        // the Back Country: juniper, rock and yucca
        switch (t) {
        case T_HARD: if (r < 0.01f) k = PR_ROCK1; else if (r < 0.02f) k = PR_ROCK3; else if (r < 0.028f) k = PR_ROCK2; else if (r < 0.034f) k = PR_MESQUITE; else if (r < 0.038f) k = PR_YUCCA; else if (r < 0.048f) k = PR_SHRUB2; else if (r < 0.051f) k = PR_DEADTREE; break;
        case T_ROCK: if (r < 0.014f) k = PR_ROCK1; else if (r < 0.026f) k = PR_ROCK3; else if (r < 0.032f) k = PR_BIGROCK; else if (r < 0.036f) k = PR_SPIRE; else if (r < 0.042f) k = PR_SHRUB2; else if (r < 0.046f) k = PR_SPRUCE; break;
        case T_DIRT: if (r < 0.006f) k = PR_ROCK2; else if (r < 0.012f) k = PR_SHRUB2; break;
        case T_SCRUB: if (r < 0.03f) k = PR_SHRUB1; else if (r < 0.05f) k = PR_SHRUB3; else if (r < 0.06f) k = PR_MESQUITE; else if (r < 0.07f) k = PR_YUCCA; else if (r < 0.075f) k = PR_PEAR; break;
        case T_GRASS: if (r < 0.02f) k = PR_BUSH; else if (r < 0.03f) k = PR_MESQUITE; else if (r < 0.036f) k = PR_SPRUCE; else if (r < 0.046f) k = PR_SHRUB3; break;
        case T_SAND: if (r < 0.008f) k = PR_SHRUB1; else if (r < 0.012f) k = PR_YUCCA; else if (r < 0.015f) k = PR_CACTUS3; break;
        }
        switch (t) {
        case T_HARD: case T_ROCK: if (r2 < 0.05f) d = 1 + DC_PEB2; else if (r2 < 0.07f) d = 1 + DC_CRACK; else if (r2 < 0.075f) d = 1 + DC_SKULL; break;
        case T_SCRUB: case T_GRASS: if (r2 < 0.14f) d = 1 + DC_TUFT1; else if (r2 < 0.24f) d = 1 + DC_TUFT2; else if (r2 < 0.28f) d = 1 + DC_FLOWER; break;
        case T_DIRT: if (r2 < 0.03f) d = 1 + DC_PEB1; break;
        case T_ROAD: if (r2 < 0.03f) d = 1 + DC_HOOF; break;
        }
    }
    bool nearWater = false;
    for (int dy = -3; dy <= 3 && !nearWater; dy++) for (int dx = -3; dx <= 3; dx++) if (inb(x + dx, y + dy) && ter[y + dy][x + dx] == T_WATER) { nearWater = true; break; }
    if (nearWater && t != T_ROAD) k = r < 0.05f ? PR_BUSH : r < 0.1f ? PR_SHRUB3 : r < 0.12f ? (z == Z_GRAND || z == Z_DUNES ? PR_MESQUITE : PR_SPRUCE) : 0;
    if (k == PR_BIGROCK && (!tile_free(x + 1, y) || !tile_free(x, y - 1) || !tile_free(x + 1, y - 1) || (tfl[y][x + 1] & (TF_ROAD | TF_KEEP)))) k = PR_ROCK1;
    if (t == T_ROAD || t == T_WATER || t == T_BOARD) k = 0;
    if (k) { put(x, y, k); return; }
    dec[y][x] = (unsigned char)d;
}

// ---------------------------------------------------------------- putting it together
int caravanRP0, caravanRP1;   // the canyon trail's road points, south to north, for the caravans to walk
Vector2 carRoute[2][MAX_CROUTE];   // the caravans' roads: Copperhead to Bonanza City, and the West into the Back Country
int carRouteN[2];
static void route_add(int r, int a, int b, bool rev) {
    for (int k = 0; k < b - a && carRouteN[r] < MAX_CROUTE; k++) carRoute[r][carRouteN[r]++] = rpts[rev ? b - 1 - k : a + k];
}

static void mark_line(int L) {
    // the new line's ground is spoken for before any town goes up beside it
    for (int i = 0; i < rlN[L]; i += 4) {
        int tx = (int)floorf(rlPt[L][i].x / TILE), ty = (int)floorf(rlPt[L][i].y / TILE);
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
            int x = tx + dx, y = ty + dy;
            if (!inb(x, y)) continue;
            if (wal[y][x] == W_CLIFF) { wal[y][x] = 0; ter[y][x] = T_HARD; }
            if (abs(dx) <= 1 && abs(dy) <= 1) tfl[y][x] |= TF_RAIL | TF_KEEP;
        }
    }
}

static void cave_landmark(const char *name, int cx, int cy, int tier) {
    if (npoi >= MAX_POI) return;
    Poi *p = &pois[npoi++];
    *p = (Poi){name, (short)cx, (short)cy, PO_CAVE, (unsigned char)tier, 255, false, -100, (short)cx, (short)cy};
    put(cx - 3, cy + 1, PR_LAMP); put(cx + 3, cy + 1, PR_LAMP); put(cx + 5, cy + 2, PR_MINECART); put(cx - 5, cy + 2, PR_SIGNPOST);
}

static void build_poi(Poi *p, int pi, int i);

// valleys the cliffs closed off get a gorge cut to the nearest open ground in the same county
static void open_pockets(void) {
    // big scratch tables, only needed while the map is made
    unsigned char (*pkSeen)[MAP_W] = calloc(MAP_H, MAP_W);
    int *pkQ = malloc(sizeof(int) * MAP_W * MAP_H), *pkPar = malloc(sizeof(int) * MAP_W * MAP_H);
    int (*idx)[MAP_W] = calloc(MAP_H, sizeof(int) * MAP_W);
    if (!pkSeen || !pkQ || !pkPar || !idx) { free(pkSeen); free(pkQ); free(pkPar); free(idx); return; }
    int h = 0, t = 0, sx = towns[0].x, sy = towns[0].y + 1;
    pkSeen[sy][sx] = 1; pkQ[t++] = sy * MAP_W + sx;
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    while (h < t) {
        int x = pkQ[h] % MAP_W, y = pkQ[h] / MAP_W; h++;
        for (int k = 0; k < 4; k++) {
            int nx = x + DX[k], ny = y + DY[k];
            if (nx < 1 || ny < 1 || nx >= MAP_W - 1 || ny >= MAP_H - 1 || pkSeen[ny][nx] || !nav_pass(nx, ny)) continue;
            pkSeen[ny][nx] = 1; pkQ[t++] = ny * MAP_W + nx;
        }
    }
    int cut = 0;
    for (int y0 = 4; y0 < MAP_H - 4; y0++)
        for (int x0 = 4; x0 < MAP_W - 4; x0++) {
            if (pkSeen[y0][x0] || !nav_pass(x0, y0)) continue;
            int z = zone_land(x0, y0);
            if (z == Z_WEST) continue;
            // gather the pocket (marked 2)
            h = 0; t = 0; pkSeen[y0][x0] = 2; pkQ[t++] = y0 * MAP_W + x0;
            while (h < t) {
                int x = pkQ[h] % MAP_W, y = pkQ[h] / MAP_W; h++;
                for (int k = 0; k < 4; k++) {
                    int nx = x + DX[k], ny = y + DY[k];
                    if (nx < 1 || ny < 1 || nx >= MAP_W - 1 || ny >= MAP_H - 1 || pkSeen[ny][nx] || !nav_pass(nx, ny)) continue;
                    pkSeen[ny][nx] = 2; pkQ[t++] = ny * MAP_W + nx;
                }
            }
            int n = t;
            if (n < 30) continue;
            // dig outward through rock (not water, towns or rails) until open, reachable ground turns up
            for (int i = 0; i < n; i++) pkPar[i] = -1;
            for (int i = 0; i < n; i++) { int x = pkQ[i] % MAP_W, y = pkQ[i] / MAP_W; idx[y][x] = i + 1; }
            int hit = -1; h = 0;
            while (h < t && hit < 0 && t < MAP_W * MAP_H - 4) {
                int x = pkQ[h] % MAP_W, y = pkQ[h] / MAP_W, me = h; h++;
                for (int k = 0; k < 4 && hit < 0; k++) {
                    int nx = x + DX[k], ny = y + DY[k];
                    if (nx < 4 || ny < 4 || nx >= MAP_W - 4 || ny >= MAP_H - 4 || idx[ny][nx]) continue;
                    if (zone_land(nx, ny) != z || ter[ny][nx] == T_WATER || bldAt[ny][nx] || (tfl[ny][nx] & (TF_TOWN | TF_RAIL))) continue;
                    idx[ny][nx] = t + 1; pkPar[t] = me; pkQ[t++] = ny * MAP_W + nx;
                    if (pkSeen[ny][nx] == 1) hit = t - 1;
                }
            }
            for (int i = 0; i < t; i++) { int x = pkQ[i] % MAP_W, y = pkQ[i] / MAP_W; idx[y][x] = 0; }
            if (hit < 0) continue;
            for (int i = hit; i >= 0 && pkPar[i] >= 0; i = pkPar[i]) {
                int x = pkQ[i] % MAP_W, y = pkQ[i] / MAP_W;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        int ax = x + dx, ay = y + dy;
                        if (!inb(ax, ay) || bldAt[ay][ax] || ter[ay][ax] == T_WATER || (tfl[ay][ax] & (TF_TOWN | TF_RAIL))) continue;
                        if (wal[ay][ax]) { wal[ay][ax] = 0; ter[ay][ax] = ter[ay][ax] == T_CAVE ? T_CAVE : T_ROCK; }
                        if (obj[ay][ax] && PROPDEF[obj[ay][ax]].col) obj[ay][ax] = 0;
                    }
            }
            // the pocket and the cut are reachable now
            for (int i = 0; i < n; i++) { int x = pkQ[i] % MAP_W, y = pkQ[i] / MAP_W; pkSeen[y][x] = 1; }
            cut++;
        }
    if (cut) TraceLog(LOG_INFO, "WORLD: cut %d gorges into closed valleys", cut);
    free(pkSeen); free(pkQ); free(pkPar); free(idx);
}


// ---------------------------------------------------------------- gravel: the motor roads
// The big towns keep their motors off the main street: a gravel lane runs behind the front row of buildings, and gravel
// highways run between the big towns, apart from the ordinary roads the walkers, riders, carriages and caravans use.
static void gravel(Vector2 a, Vector2 b, unsigned seed, bool straight) {
    int n0 = nRoadSeg;
    carveGravel = true; carveStraight = straight;
    carve(a, b, 1, seed, true);
    carveGravel = false; carveStraight = false;
    for (int s = n0; s < nRoadSeg; s++) roadSeg[s].gravel = 1;
}

// the lane behind a town's front row, clear of every building, or false if there's no room
static bool city_lane(int ti, Vector2 *w, Vector2 *e) {
    Town *t = &towns[ti];
    int h = townHalf[ti], top = t->y - 1 - townRowA[ti];
    int x0 = t->x - h - 16, x1 = t->x + h + 16;
    for (int y = top - 3; y >= top - 40; y--) {
        bool ok = true;
        for (int x = x0; x <= x1 && ok; x++)
            for (int dy = -1; dy <= 1 && ok; dy++) if (!inb(x, y + dy) || bldAt[y + dy][x] || (tfl[y + dy][x] & TF_RAIL) || ter[y + dy][x] == T_WATER) ok = false;
        if (!ok) continue;
        *w = (Vector2){(float)x0, y + 0.5f}; *e = (Vector2){(float)x1, y + 0.5f};
        return true;
    }
    return false;
}

// a waypoint for a highway: off the railroad, out of the towns and well clear of every landmark
static Vector2 road_spot(Vector2 p) {
    int z = zone_of((int)p.x, (int)p.y);
    for (int r = 0; r <= 64; r += 4)
        for (int k = 0; k < (r ? 16 : 1); k++) {
            float a = k * PI / 8;
            int x = (int)roundf(p.x + cosf(a) * r), y = (int)roundf(p.y + sinf(a) * r);
            if (!inb(x, y) || zone_of(x, y) != z || wal[y][x] || ter[y][x] == T_WATER || bldAt[y][x] || (tfl[y][x] & TF_TOWN)) continue;
            bool ok = rail_dist((float)x, (float)y) >= 7;
            for (int i = 0; i < npoi && ok; i++) if (hypotf(pois[i].x - x, pois[i].y - y) < 26) ok = false;
            for (int i = 0; i < NTOWN_MW && ok; i++) if (hypotf(towns[i].x - x, (towns[i].y - y) * 1.3f) < towns[i].r + 12) ok = false;
            if (ok) return (Vector2){(float)x, (float)y};
        }
    return p;
}

void lane_debug(int ti) {
    Town *t = &towns[ti];
    int h = townHalf[ti], top = t->y - 1 - townRowA[ti];
    int x0 = t->x - h - 16, x1 = t->x + h + 16;
    fprintf(stderr, "LANE %s half %d rowA %d top %d x %d..%d\n", t->name, h, townRowA[ti], top, x0, x1);
    for (int y = top - 3; y >= top - 12; y--) {
        int bx = -1, by = -1, why = 0;
        for (int x = x0; x <= x1 && bx < 0; x++)
            for (int dy = -1; dy <= 1 && bx < 0; dy++) {
                int yy = y + dy;
                if (bldAt[yy][x]) { bx = x; by = yy; why = 1; } else if (tfl[yy][x] & TF_RAIL) { bx = x; by = yy; why = 2; } else if (ter[yy][x] == T_WATER) { bx = x; by = yy; why = 3; }
            }
        fprintf(stderr, "LANE y %d blocked at %d,%d why %d bld %d\n", y, bx, by, why, bx >= 0 && why == 1 ? bld[bldAt[by][bx] - 1].kind : -1);
    }
}
static void gen_gravel(void) {
    static const int CITY[4] = {TN_COPPER, TN_LAZARO, TN_BONANZA, TN_TIMBER};
    Vector2 lw[4], le[4];
    bool have[4];
    for (int c = 0; c < 4; c++) {
        have[c] = city_lane(CITY[c], &lw[c], &le[c]);
        if (have[c]) gravel(lw[c], le[c], 950 + c, true);
        else if (getenv("DG_LANEDBG")) lane_debug(CITY[c]);
        else { Town *t = &towns[CITY[c]]; lw[c] = (Vector2){t->x - townHalf[CITY[c]] - 16.f, t->y - 20.f}; le[c] = (Vector2){t->x + townHalf[CITY[c]] + 16.f, t->y - 20.f}; }
    }
    // the West: San Lazaro up past the Devil's Anvil to Copperhead
    Vector2 w1 = road_spot((Vector2){lw[1].x - 6, lw[1].y - 140}), w2 = road_spot((Vector2){lw[0].x - 2, lw[0].y + 80});
    gravel(lw[1], w1, 960, false); gravel(w1, w2, 961, false); gravel(w2, lw[0], 962, false);
    // up Runner's Canyon on the far side of the tracks from the caravan trail
    Vector2 prev = le[0];
    Vector2 m = road_spot((Vector2){canyon_cx(WEST_Y + 6) - 28, WEST_Y + 6});
    gravel(prev, m, 963, false);
    prev = m;
    unsigned sd = 964;
    for (int y = WEST_Y - 70; y > BAND_Y + 30; y -= 90) {
        Vector2 q = road_spot((Vector2){canyon_cx((float)y) - 30, (float)y});
        gravel(prev, q, sd++, false);
        prev = q;
    }
    Vector2 top = road_spot((Vector2){le[2].x + 14, le[2].y + 70});
    gravel(prev, top, sd++, false);
    gravel(top, le[2], sd++, false);
    // the North: Bonanza City to Timberline
    Vector2 n1 = road_spot((Vector2){le[2].x - 8, le[2].y - 110});
    gravel(le[2], n1, sd++, false);
    gravel(n1, lw[3], sd++, false);
    TraceLog(LOG_INFO, "GRAVEL: lanes %d%d%d%d, %d road segments in all", have[0], have[1], have[2], have[3], nRoadSeg);
}

// ---------------------------------------------------------------- 1.15.0: the Grand Canyon and the dunes, built
// The canyon's ways in: Hermit's Trail and the Bat Cave from the Back Country, the Kaibab Caverns from the North.
// The dunes' one way in is a gap in the canyon's east wall behind Runner's Rest.
static void rock_mass(float cx, float cy, float rx, float ry, unsigned seed) {
    for (int y = (int)(cy - ry - 3); y <= (int)(cy + ry + 3); y++)
        for (int x = (int)(cx - rx - 3); x <= (int)(cx + rx + 3); x++) {
            if (!inb(x, y) || x < 2 || y < 2 || x > MAP_W - 3 || y > MAP_H - 3) continue;
            if (bldAt[y][x] || (tfl[y][x] & (TF_TOWN | TF_ROAD | TF_RAIL | TF_KEEP)) || ter[y][x] == T_WATER) continue;
            if (ell(x, y, cx, cy, rx, ry) + (vnoise(x / 6.f, y / 6.f, seed) - 0.5f) * 0.45f > 1) continue;
            wal[y][x] = W_CLIFF; ter[y][x] = T_ROCK; obj[y][x] = 0; dec[y][x] = 0;
        }
}
// a spot on the canyon's steps, by the row and the side (east > 0): 0 by the river, 1 the terrace, 2 the upper
// canyon, 3 out on the rim, 4 right at the rim's edge
static Vector2 grand_spot(float y, int side, int band) {
    float g1, r1, rim;
    grand_steps(y, side > 0 ? 1 : 0, &g1, &r1, &rim);
    float d = band == 0 ? 6 : band == 1 ? (g1 + 4 + r1) / 2 : band == 2 ? (r1 + 5 + rim) / 2 : band == 3 ? rim + 24 : rim + 12;
    float x = grand_river_x(y) + (side > 0 ? d : -d);
    return (Vector2){clampf(x, 14, fminf(y >= 600 ? 420.f : 436.f, bdWX[(int)clampf(y, 0, MAP_H - 1)] - 16.f)), y};
}
// a point down the middle of a side canyon, d tiles from the river
static Vector2 side_pt(int k, float d) {
    float cy = GSC[k][0] + 16 * sinf(d / 23.f + k) + 8 * sinf(d / 9.f + k * 2);
    return (Vector2){grand_river_x(cy) + GSC[k][1] * d, cy};
}
static Vector2 open_near(Vector2 p, int r, int reach) {
    int z = zone_of((int)p.x, (int)p.y);
    for (int rr = 0; rr <= reach; rr += 2)
        for (int k = 0; k < (rr ? 16 : 1); k++) {
            float a = k * PI / 8;
            int x = (int)p.x + (int)roundf(cosf(a) * rr), y = (int)p.y + (int)roundf(sinf(a) * rr);
            if (zone_of(x, y) == z && spot_open(x, y, r)) return (Vector2){(float)x, (float)y};
        }
    return p;
}
static int new_poi(const char *name, Vector2 p, int kind, int tier, int story, int seed) {
    if (npoi >= MAX_POI) return -1;
    Poi *q = &pois[npoi];
    *q = (Poi){name, (short)p.x, (short)p.y, (unsigned char)kind, (unsigned char)tier, (unsigned char)story, false, -100, (short)p.x, (short)p.y};
    int pi = npoi++;
    build_poi(q, pi, seed);
    return pi;
}
static void trail(const Vector2 *pts, int n, int halfw, unsigned seed, bool record) {
    for (int i = 0; i + 1 < n; i++) if (vdist(pts[i], pts[i + 1]) > 1) carve(pts[i], pts[i + 1], halfw, seed + (unsigned)i, record);
}
// the middle of a dry wash, as sand_canyon digs it
static Vector2 wash_pt(Vector2 a, Vector2 b, unsigned seed, float t) {
    float len = vdist(a, b), s = t * len;
    Vector2 dir = {(b.x - a.x) / len, (b.y - a.y) / len}, nrm = {-dir.y, dir.x};
    float wob = (vnoise(s / 21.f, seed * 0.29f, seed) - 0.5f) * 30.f * sinf(PI * t);
    return (Vector2){a.x + dir.x * s + nrm.x * wob, a.y + dir.y * s + nrm.y * wob};
}
static int wash_pts(Vector2 *out, int n, Vector2 a, Vector2 b, unsigned seed) {
    for (int k = 0; k <= 6; k++) out[n++] = wash_pt(a, b, seed, k / 6.f);
    return n;
}
// along a terrace from one row to another, every so often
static int terrace_pts(Vector2 *out, int n, float y0, float y1, int side, int max) {
    float step = y1 < y0 ? -26.f : 26.f;
    for (float y = y0; (step < 0 ? y >= y1 : y <= y1) && n < max; y += step) out[n++] = grand_spot(y, side, 1);
    return n;
}
// a butte top with cliffs all round and one way up
static void mesa_ring(int cx, int cy, float r, float gapAng, unsigned seed) {
    for (int y = cy - (int)r - 5; y <= cy + (int)r + 5; y++)
        for (int x = cx - (int)r - 5; x <= cx + (int)r + 5; x++) {
            if (!inb(x, y) || bldAt[y][x]) continue;
            float d = hypotf((float)(x - cx), (y - cy) * 1.15f) + (vnoise(x / 4.f, y / 4.f, seed) - 0.5f) * 3;
            if (d < r || d > r + 4) continue;
            if (fabsf(wrap_pi(atan2f((float)(y - cy), (float)(x - cx)) - gapAng)) < 0.2f) continue;
            wal[y][x] = W_CLIFF; ter[y][x] = T_ROCK; obj[y][x] = 0; dec[y][x] = 0; tfl[y][x] &= ~TF_ROAD;
        }
}

static void gen_grand(void) {
    unsigned saved = ws;
    ws = 0x6CA4D0E5u;
    int c0 = ncham;
    // ---- the doors
    // Hermit's Trail: a dry wash out of the Lost Mission's back gate, up through the wall into the canyon
    int mx = 290, my = WY(60);
    for (int i = 0; i < NPOIDEF2; i++) if (!strcmp(POIDEF2[i].name, "Lost Mission")) { mx = POIDEF2[i].x; my = POIDEF2[i].y; }
    Vector2 hermBot = {(float)mx, my - 15.f}, hermTop = {mx + 8.f, WEST_Y - 46.f};
    sand_canyon(hermBot, hermTop, 3601);
    // the Bat Cave: under a knob of rock in the Back Country's north-west corner and up onto the canyon's west rim
    Vector2 batS = {70, WEST_Y + 84.f}, batN = {96, WEST_Y - 70.f};
    rock_mass(80, WEST_Y + 6.f, 36, 72, 3621);
    cave_pass(batS, batN, 3631);
    // the Kaibab Caverns: halls under the north rim's mountain, and a long tunnel out into the North
    static const float KC[6][5] = {{414, 292, 10, 7, 0}, {431, 262, 10, 8, 1}, {412, 232, 9, 7, 3}, {430, 198, 14, 9, 2}, {414, 160, 9, 7, 4}, {433, 131, 8, 6, 3}};
    Vector2 kMouth = {384, 292}, kExit = {485, 214}, prevk = kMouth;
    for (int k = 0; k < 6 && ncham < MAX_CH; k++) {
        Chamber c = {KC[k][0], KC[k][1], KC[k][2], KC[k][3], (unsigned char)KC[k][4]};
        cham[ncham++] = c;
        cave_disc(c.x, c.y, c.rx, c.ry, 3700 + k);
        cave_tunnel(prevk, (Vector2){c.x, c.y}, 2.7f, 3710 + k);
        prevk = (Vector2){c.x, c.y};
    }
    cave_tunnel((Vector2){KC[3][0], KC[3][1]}, kExit, 2.8f, 3720);
    cave_dress(c0, ncham);
    // the gap behind Runner's Rest into the dunes
    Town *rr = &towns[TN_RUNNERS];
    Vector2 dgW = {rr->x + townHalf[TN_RUNNERS] + 16.f, rr->y + 1.f}, dgE = {DUNE_X0 + 32.f, rr->y + 14.f};
    sand_canyon(dgW, dgE, 3641);
    // ---- the towns
    static const int VA[] = {BK_SHERIFF, BK_HOTEL, BK_SALOON, BK_STORE, BK_BANK}, VB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_TAILOR, BK_GARAGE};
    static const int HA[] = {BK_STORE, BK_SALOON, BK_HOTEL}, HB[] = {BK_STABLE, BK_DOCTOR, BK_CABIN};
    static const int KA[] = {BK_HOTEL, BK_STORE, BK_SALOON, BK_SHERIFF}, KB[] = {BK_STABLE, BK_DOCTOR, BK_GUNSMITH, BK_ARMORY};
    static const int MA[] = {BK_CANTINA, BK_TIENDA, BK_SHERIFF, BK_HOTEL}, MB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_ARMERIA};
    gen_town(TN_VERMILION, VA, 5, VB, 5, 2, 2);
    gen_town(TN_HAVASU, HA, 3, HB, 3, 0, 3);
    gen_town(TN_KAIBAB, KA, 4, KB, 4, 1, 2);
    gen_town(TN_MIRAGE, MA, 4, MB, 4, 0, 2);
    // Havasu's falls, down the red wall into the pools
    for (int k = 0; k < 2; k++) {
        int fx = HAV_X - 20 + k * 40, fy = HAV_Y - 30;
        for (int y = fy - 1; y >= fy - 12 && inb(fx, y); y--) if (wal[y][fx]) { put(fx, y + 1, PR_FALLS); break; }
    }
    // ---- the landmarks
    // down in the canyon
    Vector2 ph = side_pt(12, 24);
    new_poi("Phantom Ranch", open_near(ph, 8, 14), PO_RANCH, 4, 255, 400);
    new_poi("Hermit's Rest", (Vector2){hermTop.x, hermTop.y - 5}, PO_REST, 4, 255, 401);
    new_poi("Bright Angel Camp", open_near(grand_spot(1440, 1, 1), 6, 18), PO_CAMP, 4, 255, 402);
    new_poi("Hance Camp", open_near(grand_spot(1650, -1, 1), 6, 18), PO_CAMP, 4, 255, 403);
    new_poi("Deer Creek Camp", open_near(grand_spot(560, -1, 1), 6, 18), PO_CAMP, 5, 255, 404);
    new_poi("Thunder River Camp", open_near(grand_spot(205, -1, 2), 8, 20), PO_BIGCAMP, 5, 255, 405);
    new_poi("Horsethief Bench", open_near(grand_spot(1350, -1, 2), 8, 20), PO_BIGCAMP, 5, 255, 406);
    new_poi("Cliff Palace", open_near(grand_spot(1560, -1, 2), 8, 20), PO_RUINS, 5, 101, 407);
    new_poi("Kiva Ruins", open_near(grand_spot(1190, 1, 2), 8, 20), PO_RUINS, 4, 255, 408);
    new_poi("Moon House", open_near(grand_spot(830, -1, 2), 8, 20), PO_RUINS, 5, 255, 409);
    new_poi("Grandview", open_near(grand_spot(1010, 1, 3), 8, 20), PO_GHOST, 4, 255, 410);
    // the Lost Dutchman: a mine with a seam of gold behind it, back in the rock
    {
        Vector2 dp = open_near(grand_spot(975, 1, 2), 7, 18);
        rock_mass(dp.x, dp.y - 26, 17, 13, 3651);
        new_poi("Lost Dutchman Mine", dp, PO_MINE, 5, 100, 411);
        if (ncham < MAX_CH) {
            Chamber c = {dp.x + 2, dp.y - 30, 8, 6, 4};
            cham[ncham++] = c;
            cave_disc(c.x, c.y, c.rx, c.ry, 3652);
            cave_tunnel((Vector2){dp.x - 1, dp.y - 7}, (Vector2){c.x, c.y}, 2.2f, 3653);
            for (int k = 0; k < 7; k++) { int x = (int)c.x + wri(-6, 6), y = (int)c.y + wri(-4, 4); if (inb(x, y) && ter[y][x] == T_CAVE && !obj[y][x] && !wal[y][x]) put(x, y, PR_ORE_GOLD); }
            cave_dress(ncham - 1, ncham);
        }
    }
    // Shiva Temple: a butte in the middle of the canyon with the Condor's camp on top
    {
        Vector2 sp = grand_spot(1250, -1, 2);
        disc((int)sp.x, (int)sp.y, 17, T_HARD, TF_KEEP, 3661);
        new_poi("Shiva Temple", sp, PO_BIGCAMP, 5, 102, 412);
        float toRiver = grand_river_x(sp.y) > sp.x ? 0.f : PI;
        mesa_ring((int)sp.x, (int)sp.y, 18, toRiver, 3662);
    }
    // the rim's lookouts
    Vector2 mather = grand_spot(1690, 1, 4), desert = grand_spot(1795, 1, 4), toroweap = grand_spot(1300, -1, 4), cape = grand_spot(470, 1, 4);
    new_poi("Mather Point", mather, PO_LOOKOUT, 4, 255, 413);
    new_poi("Desert View", desert, PO_LOOKOUT, 4, 255, 414);
    new_poi("Toroweap Point", toroweap, PO_LOOKOUT, 4, 255, 415);
    new_poi("Cape Royal", cape, PO_LOOKOUT, 5, 255, 416);
    // the caves' mouths, and the gang that sleeps in the Kaibab's biggest hall
    cave_landmark("Bat Cave", (int)batS.x, (int)batS.y + 3, 4);
    cave_landmark("Bat Cave (canyon end)", (int)batN.x, (int)batN.y - 10, 5);
    cave_landmark("Kaibab Caverns", (int)kMouth.x - 4, (int)kMouth.y + 3, 5);
    cave_landmark("Kaibab Caverns (north end)", (int)kExit.x + 4, (int)kExit.y + 4, 5);
    new_poi("The Bat Roost", (Vector2){KC[3][0], KC[3][1]}, PO_HIDEOUT, 5, 255, 417);
    // the dunes: camps, mostly
    new_poi("Viper Wells", open_near((Vector2){1290, 1345}, 6, 20), PO_CAMP, 4, 103, 420);
    new_poi("Bone Dunes", open_near((Vector2){1112, 1455}, 6, 20), PO_CAMP, 3, 255, 421);
    new_poi("Glass Flats", open_near((Vector2){1282, 1765}, 8, 20), PO_SALT, 4, 255, 422);
    new_poi("Sandstorm Camp", open_near((Vector2){1114, 1830}, 8, 20), PO_BIGCAMP, 4, 255, 423);
    Vector2 nomad = open_near((Vector2){1176, 1690}, 8, 20), prosp = open_near((Vector2){1150, 1352}, 5, 20);
    new_poi("Nomad Wells", nomad, PO_OASIS, 3, 255, 424);
    new_poi("Dust Devil Camp", open_near((Vector2){1312, 1600}, 6, 20), PO_CAMP, 4, 104, 425);
    new_poi("Prospectors' Rest", prosp, PO_REST, 3, 255, 426);
    new_poi("Scorpion Camp", open_near((Vector2){1300, 1858}, 6, 20), PO_CAMP, 4, 255, 427);
    // ---- the trails
    Vector2 R[160];
    int n;
    // Hermit's Trail, out the mission's back gate and up the wash, then the South Rim road on to Vermilion
    n = 0; R[n++] = (Vector2){(float)mx, my - 8.f}; n = wash_pts(R, n, hermBot, hermTop, 3601);
    trail(R, n, 0, 3800, false);
    Vector2 vW = town_door(TN_VERMILION, (Vector2){0, towns[TN_VERMILION].y});
    Vector2 srMid = {(hermTop.x + vW.x) / 2 + 6, (hermTop.y + vW.y) / 2};
    n = 0; R[n++] = hermTop; R[n++] = srMid; R[n++] = vW;
    trail(R, n, 1, 3810, true);
    // trails out to the lookouts on the rim
    n = 0; R[n++] = vW; R[n++] = mather; trail(R, n, 0, 3815, false);
    n = 0; R[n++] = srMid; R[n++] = desert; trail(R, n, 0, 3817, false);
    // the Bright Angel Trail: from the end of Vermilion's street down the side canyon to Phantom Ranch
    n = 0; R[n++] = vW;
    for (float d = 150; d >= 30; d -= 12) {
        Vector2 q = side_pt(12, d);
        int qx = (int)q.x, qy = (int)q.y;
        if (inb(qx, qy) && (tfl[qy][qx] & TF_TOWN)) continue;
        if (n == 1 && hypotf(q.x - towns[TN_VERMILION].x, (q.y - towns[TN_VERMILION].y) * 1.3f) < towns[TN_VERMILION].r + 8) continue;
        R[n++] = q;
    }
    for (int i = 0; i < npoi; i++) if (!strcmp(pois[i].name, "Phantom Ranch")) R[n++] = (Vector2){pois[i].x, pois[i].y + 9.f};
    trail(R, n, 0, 3820, false);
    Vector2 ranch = R[n - 1];
    // the River Trail: up the terraces, over the fords, past the Havasu canyon's mouth, and up the side canyon to Kaibab
    n = 0; R[n++] = ranch;
    n = terrace_pts(R, n, ranch.y - 24, 1512, 1, 150);
    R[n++] = (Vector2){grand_river_x(1500), 1500};
    n = terrace_pts(R, n, 1488, 1076, -1, 150);
    Vector2 havMouth = side_pt(7, 16);
    R[n++] = havMouth;
    n = terrace_pts(R, n, 1040, 712, -1, 150);
    R[n++] = (Vector2){grand_river_x(700), 700};
    n = terrace_pts(R, n, 688, 420, 1, 150);
    for (float d = 16; d <= 136 && n < 158; d += 15) R[n++] = side_pt(2, d);
    Vector2 kTop = R[n - 1];
    Vector2 kE = town_door(TN_KAIBAB, (Vector2){WEST_X, towns[TN_KAIBAB].y});
    R[n++] = kE;
    trail(R, n, 0, 3830, false);
    // into Havasu Springs up its own canyon
    n = 0;
    for (float d = 16; d <= 120 && n < 20; d += 14) {
        Vector2 q = side_pt(7, d);
        int qx = (int)q.x, qy = (int)q.y;
        if (inb(qx, qy) && (tfl[qy][qx] & TF_TOWN)) break;
        R[n++] = q;
    }
    R[n++] = town_door(TN_HAVASU, (Vector2){WEST_X, towns[TN_HAVASU].y});
    trail(R, n, 0, 3900, false);
    // Kaibab Lodge to the caverns, and a spur to Cape Royal
    n = 0; R[n++] = kE; R[n++] = (Vector2){kMouth.x - 2, kMouth.y}; trail(R, n, 0, 3910, false);
    n = 0; R[n++] = kTop; R[n++] = cape; trail(R, n, 0, 3912, false);
    // out of the caverns' north end to Elk Creek
    n = 0; R[n++] = (Vector2){kExit.x + 2, kExit.y + 1}; R[n++] = town_door(TN_ELK, kExit); trail(R, n, 0, 3914, false);
    // the West Rim road: up out of the Bat Cave and north along the rim to Havasu Springs, with a spur to Toroweap
    n = 0; R[n++] = (Vector2){batN.x, batN.y - 4};
    for (float y = 1790; y >= 1130; y -= 60) R[n++] = grand_spot(y, -1, 3);
    Vector2 hW = town_door(TN_HAVASU, (Vector2){0, towns[TN_HAVASU].y});
    R[n++] = (Vector2){hW.x - 2, hW.y + 34}; R[n++] = hW;
    trail(R, n, 1, 3920, true);
    n = 0; R[n++] = grand_spot(1300, -1, 3); R[n++] = toroweap; trail(R, n, 0, 3940, false);
    // the Back Country's side of the Bat Cave
    n = 0; R[n++] = town_door(TN_RIMROCK, batS); R[n++] = (Vector2){batS.x + 4, batS.y + 12}; trail(R, n, 0, 3942, false);
    // the dunes: Runner's Rest out through the gap to Mirage, and Mirage's trails to the wells and the rest camp
    Vector2 rrE = town_door(TN_RUNNERS, dgE);
    n = 0; R[n++] = rrE; n = wash_pts(R, n, dgW, dgE, 3641);
    Vector2 mW = town_door(TN_MIRAGE, dgE);
    R[n++] = mW;
    trail(R, n, 1, 3950, true);
    n = 0; R[n++] = town_door(TN_MIRAGE, nomad); R[n++] = (Vector2){nomad.x, nomad.y + 8}; trail(R, n, 0, 3970, false);
    n = 0; R[n++] = mW; R[n++] = (Vector2){prosp.x + 4, prosp.y + 6}; trail(R, n, 0, 3972, false);
    ws = saved;
}

static void gen_expansion(void) {
    unsigned saved = ws;
    ws = 0xB1A5E113u;
    int nb0 = nbld;
    rail_geometry();
    mark_line(2);
    mark_line(3);
    canyon_mouth();
    // Goldmine Pass, and the two cave passes and the dry wash through to the Back Country
    gen_caves();
    cave_pass((Vector2){WX(40), WY(112)}, (Vector2){BACK_W - 50, WY(112)}, 2201);
    cave_pass((Vector2){WX(40), WY(330)}, (Vector2){BACK_W - 50, WY(330)}, 2301);
    sand_canyon((Vector2){WX(46), WY(520)}, (Vector2){BACK_W - 60, WY(520)}, 2401);
    // the towns
    static const int RA[] = {BK_SALOON, BK_STORE, BK_HOTEL}, RB[] = {BK_STABLE, BK_DOCTOR, BK_GUNSMITH};
    static const int BA[] = {BK_SHERIFF, BK_HOTEL, BK_BIGBANK, BK_SALOON, BK_STORE}, BB[] = {BK_GARAGE, BK_GUNSMITH, BK_DOCTOR, BK_TAILOR, BK_ARMORY, BK_STABLE};
    static const int EA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK}, EB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_TAILOR};
    static const int TA[] = {BK_SALOON, BK_STORE, BK_HOTEL, BK_SHERIFF}, TB[] = {BK_GARAGE, BK_GUNSMITH, BK_DOCTOR, BK_ARMORY, BK_STABLE};
    static const int HA[] = {BK_SALOON, BK_PAWN, BK_GUNSMITH, BK_HOTEL}, HB[] = {BK_STABLE, BK_DOCTOR, BK_ARMORY, BK_CABIN};
    static const int KA[] = {BK_SALOON, BK_STORE, BK_GUNSMITH, BK_SHERIFF}, KB[] = {BK_STABLE, BK_DOCTOR, BK_CABIN, BK_TAILOR};
    static const int CA[] = {BK_STORE, BK_SALOON, BK_GUNSMITH}, CB[] = {BK_CABIN, BK_STABLE, BK_DOCTOR};
    gen_town(TN_RUNNERS, RA, 3, RB, 3, 1, 2);
    gen_town(TN_BONANZA, BA, 5, BB, 6, 2, 2);
    gen_town(TN_ELK, EA, 4, EB, 4, 0, 2);
    gen_town(TN_TIMBER, TA, 4, TB, 5, 1, 2);
    gen_town(TN_HELLGATE, HA, 4, HB, 4, 1, 3);
    gen_town(TN_RIMROCK, KA, 4, KB, 4, 1, 2);
    gen_town(TN_COLDWATER, CA, 3, CB, 3, 1, 3);
    pois2_off_rails();
    {   // Bonanza City has a church on the hill
        Town *t = &towns[TN_BONANZA];
        int x = t->x - 6, y = t->y - 30;
        if (rect_free(x, y, 9, 11, 1)) place_building(BK_CHURCH, x, y, TN_BONANZA, 2, false);
    }
    // roads: Copperhead to the canyon, up the canyon by the trail the caravans walk, then the North's and the Back Country's
    Vector2 mouth = {canyon_cx(WEST_Y + 10) + 22, WEST_Y + 10};
    caravanRP0 = nrpts;
    Vector2 co = town_door(TN_COPPER, mouth);
    carve(co, mouth, 1, 31, true);
    Vector2 prev = mouth;
    for (int y = WEST_Y - 80; y > BAND_Y - 60; y -= 110) {
        Vector2 q = {canyon_cx((float)y) + L2_GAP + 16, (float)y};
        if (abs(y - towns[TN_RUNNERS].y) < 60) {
            // the trail goes by Runner's Rest on its west side, between the houses and the railroad, past the end of the street
            Town *rt = &towns[TN_RUNNERS];
            float wx = rt->x - townHalf[TN_RUNNERS] - 10.f;
            Vector2 q1 = {wx, rt->y + 34.f}, q2 = {wx, rt->y - 36.f};
            carve(prev, q1, 1, 32 + (unsigned)(y / 110), true);
            carve(q1, q2, 1, 59, true);
            carve((Vector2){rt->x - townHalf[TN_RUNNERS] - 6.f, rt->y + 1.f}, (Vector2){wx, rt->y + 1.f}, 1, 58, true);
            prev = q2;
            continue;
        }
        carve(prev, q, 1, 32 + (unsigned)(y / 110), true);
        prev = q;
    }
    Vector2 bz = town_door(TN_BONANZA, prev);
    carve(prev, bz, 1, 60, true);
    caravanRP1 = nrpts;
    Vector2 ekc = {towns[TN_ELK].x, towns[TN_ELK].y + 1.f}, tmc = {towns[TN_TIMBER].x, towns[TN_TIMBER].y + 1.f}, hgc = {towns[TN_HELLGATE].x, towns[TN_HELLGATE].y + 1.f};
    Vector2 bzc = {towns[TN_BONANZA].x, towns[TN_BONANZA].y + 1.f};
    carve(town_door(TN_BONANZA, ekc), town_door(TN_ELK, bzc), 1, 61, true);
    carve(town_door(TN_BONANZA, tmc), town_door(TN_TIMBER, bzc), 1, 62, true);
    carve(town_door(TN_ELK, hgc), town_door(TN_HELLGATE, ekc), 1, 63, true);
    carve(town_door(TN_TIMBER, hgc), town_door(TN_HELLGATE, tmc), 1, 64, true);
    carve(town_door(TN_ELK, caveOut), caveOut, 0, 65, false);
    Vector2 bmine = {WX(620), 428}, eranch = {WX(110), 476}, tcamp = poi2_at("Timber Camp", (Vector2){WX(780), 336});
    carve(town_door(TN_BONANZA, bmine), bmine, 0, 66, false);
    carve(town_door(TN_ELK, eranch), eranch, 0, 67, false);
    carve(town_door(TN_TIMBER, tcamp), tcamp, 0, 68, false);
    Vector2 rkc = {towns[TN_RIMROCK].x, towns[TN_RIMROCK].y + 1.f}, cwc = {towns[TN_COLDWATER].x, towns[TN_COLDWATER].y + 1.f};
    Vector2 p71 = {BACK_W - 50, WY(112)}, p72 = {BACK_W - 50, WY(330)}, p74 = {BACK_W - 60, WY(520)}, p75 = {290, WY(70)}, p76 = {250, WY(566)};
    carve(p71, town_door(TN_RIMROCK, p71), 1, 71, true);
    carve(p72, town_door(TN_RIMROCK, p72), 1, 72, true);
    Vector2 rkd = town_door(TN_RIMROCK, cwc), cwd = town_door(TN_COLDWATER, rkc), cwd74 = town_door(TN_COLDWATER, p74);
    int a73 = nrpts; carve(rkd, cwd, 1, 73, true); int b73 = nrpts;
    int a74 = nrpts; carve(p74, cwd74, 1, 74, true); int b74 = nrpts;
    carve(town_door(TN_RIMROCK, p75), p75, 0, 75, false);
    carve(town_door(TN_COLDWATER, p76), p76, 0, 76, false);
    // and the West's side of each door
    carve((Vector2){WX(WSC(190)), WY(WSC(152))}, (Vector2){WX(46), WY(112)}, 0, 77, false);
    carve((Vector2){WX(WSC(66)) + 4, WY(WSC(240)) + 6}, (Vector2){WX(46), WY(330)}, 0, 78, false);
    int a79 = nrpts; carve((Vector2){WX(WSC(52)) + 4, WY(WSC(338)) - 16}, (Vector2){WX(52), WY(520)}, 0, 79, true); int b79 = nrpts;
    carRouteN[0] = carRouteN[1] = 0;
    route_add(0, caravanRP0, caravanRP1, false);
    route_add(1, a79, b79, false); route_add(1, a74, b74, false); route_add(1, a73, b73, true);
    carve((Vector2){TX_FORT, TY_FORT - 14}, (Vector2){caveIn.x, caveIn.y + 6}, 0, 80, false);
    // the landmarks
    for (int i = 0; i < NPOIDEF2 && npoi < MAX_POI; i++) {
        Poi *p = &pois[npoi];
        *p = (Poi){POIDEF2[i].name, POIDEF2[i].x, POIDEF2[i].y, POIDEF2[i].kind, POIDEF2[i].tier, POIDEF2[i].story, false, -100, POIDEF2[i].x, POIDEF2[i].y};
        int pi = npoi++;
        build_poi(p, pi, 100 + i);
    }
    cave_landmark("Goldmine Pass", (int)caveIn.x, (int)caveIn.y + 3, 4);
    cave_landmark("Goldmine Pass (north end)", (int)caveOut.x, (int)caveOut.y + 3, 4);
    cave_landmark("Wind Cave", WX(40), WY(112) + 3, 3);
    cave_landmark("Smuggler's Tunnel", WX(40), WY(330) + 3, 3);
    // hideouts in the biggest side halls
    static const char *HIDE[] = {"Robbers' Grotto", "The Dark Hall", "Blind Man's Den", "Ghost Miners' Camp", "Bat Hollow", "The Strongroom"};
    for (int i = 0, h = 0; i < ncham && h < 6 && npoi < MAX_POI; i++) {
        if (cham[i].kind != 2) continue;
        Poi *p = &pois[npoi];
        *p = (Poi){HIDE[h], (short)cham[i].x, (short)cham[i].y, PO_HIDEOUT, (unsigned char)(4 + (h & 1)), (unsigned char)(h == 0 ? 8 : 255), false, -100, (short)cham[i].x, (short)cham[i].y};
        int pi = npoi++;
        build_poi(p, pi, 200 + h);
        h++;
    }
    // Lantern Jack's den is the first hideout; a cave with none gets him at the mine mouth instead
    {
        bool have = false;
        for (int i = 0; i < npoi; i++) if (pois[i].story == 8) have = true;
        for (int i = 0; i < npoi && !have; i++) if (!strcmp(pois[i].name, "Goldmine Pass")) { pois[i].story = 8; have = true; }
    }
    gen_grand();
    gen_gravel();
    // the new country's plants and rocks
    scatter(0, 0, MAP_W, WEST_Y);
    scatter(0, WEST_Y, WEST_X, MAP_H);
    for (int i = nb0; i < nbld; i++) {
        Building *bb = &bld[i];
        int fy = bb->y + bb->h;
        for (int x = bb->doorX; x <= bb->doorX + 1; x++)
            for (int y = fy; y <= fy + 1; y++)
                if (inb(x, y) && !bldAt[y][x]) { if (obj[y][x] && PROPDEF[obj[y][x]].col) obj[y][x] = 0; if (wal[y][x] == W_CLIFF) wal[y][x] = 0; }
    }
    open_pockets();
    for (int i = 0; i < 30; i++) { int vy = wri(BAND_Y + 40, WEST_Y - 40); add_spawn(AT_VULTURE, (int)canyon_cx((float)vy) + wri(-40, 40), vy, -1, 255, 255, 0, SF_WANDER); }
    ws = saved;
}

static void gen_west(void) {
    // roads (tile coords)
    // the West's towns, laid out first so the roads can be brought in by the ends of their streets
    static const int GA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK}, GB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_DEPOT};
    static const int CA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK, BK_HOTEL}, CB[] = {BK_GARAGE, BK_GUNSMITH, BK_DOCTOR, BK_STABLE};
    static const int LA[] = {BK_CANTINA, BK_TIENDA, BK_BIGBANK, BK_SHERIFF}, LB[] = {BK_GUNSMITH, BK_DOCTOR, BK_DEPOT, BK_GARAGE, BK_STABLE};
    static const int PA[] = {BK_SALOON, BK_PAWN, BK_GUNSMITH, BK_HOTEL}, PB[] = {BK_STABLE, BK_DOCTOR, BK_CABIN};
    static const int KA[] = {BK_CANTINA, BK_PAWN, BK_GUNSMITH, BK_HOTEL}, KB[] = {BK_STABLE, BK_DOCTOR, BK_CABIN};
    townHalf[TN_GULCH] = (short)rows_half(GA, 4, GB, 4, 2); townHalf[TN_COPPER] = (short)rows_half(CA, 5, CB, 4, 2); townHalf[TN_LAZARO] = (short)rows_half(LA, 4, LB, 5, 2);
    townHalf[TN_PERDITION] = (short)rows_half(PA, 4, PB, 3, 3); townHalf[TN_CALAVERA] = (short)rows_half(KA, 4, KB, 3, 3);
    // roads (tile coords): every one comes into a town along its main street, never over the rooftops
    Vector2 fo = {TX_FORT, TY_FORT + 14};
    Vector2 j1 = {WX(WSC(190)), WY(WSC(152))}, j2 = {WX(WSC(204)), WY(WSC(288))}, wsp = {TX_WHISTLE, RAIL_Y + 4}, j3 = {WX(WSC(440)), WY(WSC(162))}, j4 = {WX(WSC(452)), WY(WSC(282))}, sr = {WX(WSC(398)), WY(WSC(330))}, rr = {WX(WSC(500)), WY(WSC(150))}, ro = {WX(WSC(506)), WY(WSC(66)) + 18};
    int s0 = nrpts;
    Vector2 gE = town_door(TN_GULCH, j1);
    int s1 = nrpts;
    int a = nrpts;
    carve(gE, j1, 1, 1, true);
    carve(j1, town_door_ex(TN_COPPER, j1, true), 1, 2, true);
    coach_add(0, s0, s1); coach_add(0, a, nrpts);
    carve(j1, fo, 1, 3, true);
    a = nrpts;
    carve(gE, j2, 1, 4, true);
    carve(j2, town_door_ex(TN_LAZARO, j2, true), 1, 5, true);
    coach_add(1, s0, s1); coach_add(1, a, nrpts);
    carve(town_door(TN_COPPER, wsp), wsp, 1, 6, true); carve(wsp, j3, 1, 7, true); carve(j3, town_door(TN_PERDITION, j3), 1, 8, true);
    carve(town_door(TN_LAZARO, sr), sr, 1, 9, true); carve(sr, j4, 1, 10, true); carve(j4, town_door(TN_PERDITION, j4), 1, 11, true);
    carve(town_door(TN_PERDITION, rr), rr, 1, 12, true); carve(rr, ro, 1, 13, true);
    Vector2 silver = {WX(WSC(250)) + 2, WY(WSC(56)) + 8}, rustler = {WX(WSC(154)) - 2, WY(WSC(264)) - 6}, mission = {WX(WSC(226)), WY(WSC(322)) + 11}, west1 = {WX(WSC(66)) + 4, WY(WSC(240)) + 6};
    carve(town_door(TN_COPPER, silver), silver, 0, 14, false);
    carve(town_door(TN_GULCH, rustler), rustler, 0, 15, false);
    carve(town_door(TN_LAZARO, mission), mission, 0, 16, false);
    carve(town_door(TN_GULCH, west1), west1, 0, 17, false);
    carve((Vector2){WX(WSC(66)) + 4, WY(WSC(240)) + 10}, (Vector2){WX(WSC(52)) + 4, WY(WSC(338)) - 16}, 0, 18, false);
    // the border road down to Calavera, and a trail west to the wild horses
    carve(j2, town_door(TN_CALAVERA, j2), 1, 19, true);
    Vector2 horses = {WX(WSC(52)) + 12, WY(WSC(338)) + 2};
    carve(town_door(TN_CALAVERA, horses), horses, 0, 20, false);
    // railroad
    for (int x = WX(4); x < WX(WEST_W - 4); x++) {
        for (int y = RAIL_Y - 3; y <= RAIL_Y + 3; y++)
            if (wal[y][x] == W_CLIFF) { wal[y][x] = 0; ter[y][x] = T_ROCK; }
        tfl[RAIL_Y][x] |= TF_RAIL | TF_KEEP;
        obj[RAIL_Y][x] = 0;
        if (!(tfl[RAIL_Y][x] & TF_ROAD)) ter[RAIL_Y][x] = T_HARD;
    }
    gen_town(TN_GULCH, GA, 4, GB, 4, 0, 2);
    gen_town(TN_COPPER, CA, 5, CB, 4, 2, 2);
    gen_town(TN_LAZARO, LA, 4, LB, 5, 0, 2);
    gen_town(TN_PERDITION, PA, 4, PB, 3, 1, 3);
    gen_town(TN_CALAVERA, KA, 4, KB, 3, 0, 3);
    gen_fort();
    // Copperhead station and its train
    {
        int cx = towns[TN_COPPER].x;
        clear_rect(cx - 12, RAIL_Y - 9, cx + 14, RAIL_Y + 2, -1, TF_TOWN | TF_KEEP);
        place_building(BK_STATION, cx - 6, RAIL_Y - 8, TN_COPPER, 2, true);
        for (int x = cx - 10; x <= cx + 12; x++) for (int y = RAIL_Y - 2; y <= RAIL_Y - 1; y++) ter[y][x] = T_BOARD;
        put(cx - 9, RAIL_Y, PR_LOCO); put(cx - 4, RAIL_Y, PR_BOXCAR); put(cx, RAIL_Y, PR_PASSCAR); put(cx + 4, RAIL_Y, PR_PASSCAR);
        put(cx + 9, RAIL_Y - 2, PR_CRATE); put(cx + 10, RAIL_Y - 2, PR_CRATE); put(cx + 11, RAIL_Y - 2, PR_BARREL); put(cx - 10, RAIL_Y - 2, PR_LAMP);
        for (int y = towns[TN_COPPER].y + 2; y < RAIL_Y - 2; y++) for (int x = cx - 1; x <= cx; x++) if (!bldAt[y][x] && !obj[y][x]) { ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD; }
    }
    // San Lazaro plaza church
    {
        Town *t = &towns[TN_LAZARO];
        int x = t->x + 30, y = t->y - 14;
        if (rect_free(x, y, 9, 11, 1)) place_building(BK_CHURCH, x, y, TN_LAZARO, 0, false);
        put(t->x - 2, t->y + 4, PR_PALM); put(t->x + 6, t->y + 4, PR_PALM);
    }
    gen_pois();
    scatter(WEST_X, WEST_Y, MAP_W, MAP_H);
    // clear doorsteps
    for (int i = 0; i < nbld; i++) {
        Building *bb = &bld[i];
        int fy = bb->y + bb->h;
        for (int x = bb->doorX; x <= bb->doorX + 1; x++)
            for (int y = fy; y <= fy + 1; y++)
                if (inb(x, y) && !bldAt[y][x] && (x == bb->doorX || (tfl[bb->y + bb->h - 1][x] & TF_DOOR))) { if (obj[y][x] && PROPDEF[obj[y][x]].col) obj[y][x] = 0; if (wal[y][x] == W_CLIFF) wal[y][x] = 0; }
    }
    for (int i = 0; i < 40; i++) add_spawn(AT_VULTURE, wri(WX(40), WX(WEST_W - 40)), wri(WY(40), WY(WEST_H - 40)), -1, 255, 255, 0, SF_WANDER);
    gen_trades();
    gen_hole();
}

// ---------------------------------------------------------------- making the world, a slice at a time
// world_gen() makes it all at once; world_gen_begin() and world_gen_step() make it a slice at a time, so the loading
// screen can show how far along it is in between.
#define WG_BAND 128
static int wgStage, wgRow;
void world_gen_begin(void) { wgStage = 0; wgRow = 0; worldReady = false; worldCountry = G.country; }
static float ov_gen_step(const char **next);
static void mw_tunnel(void);
// does the next slice; says how far along the whole job is (1 when it's done) and what comes next
float world_gen_step(const char **next) {
    if (worldCountry) return ov_gen_step(next);
    static const char *LBL[] = {"Surveying the country", "Raising the mesas", "Cutting the canyons", "Building the towns", "Opening the North and the Back Country",
                                "Laying the railroad", "Seeding the ore veins", "Shading the mountains", "Drawing the map", "Saddling up"};
    static const float AT[] = {0.01f, 0.63f, 0.66f, 0.68f, 0.79f, 0.80f, 0.83f, 0.86f, 1.0f};
    switch (wgStage) {
    case 0:
        expansion_layout();
        ws = 0xD17C01D;
        memset(wal, 0, sizeof wal); memset(obj, 0, sizeof obj); memset(ost, 0, sizeof ost); memset(dec, 0, sizeof dec);
        memset(tfl, 0, sizeof tfl); memset(bldAt, 0, sizeof bldAt);
        nbld = 0; npoi = 0; nspawn = 0; nrpts = 0; nRoadSeg = 0; coachPathN[0] = coachPathN[1] = 0;
        memset(townHalf, 0, sizeof townHalf); memset(townRowA, 0, sizeof townRowA); memset(townDoor, 0, sizeof townDoor);
        for (int i = 0; i < NTOWN; i++) { towns[i].sheriff = towns[i].bank = -1; towns[i].found = false; towns[i].alarmT = 0; }
        borders_build();
        break;
    case 1:
        gen_terrain_rows(wgRow, wgRow + WG_BAND);
        wgRow += WG_BAND;
        if (wgRow < MAP_H) { if (next) *next = LBL[1]; return AT[0] + (AT[1] - AT[0]) * wgRow / MAP_H; }
        break;
    case 2: gen_terrain_finish(); break;
    case 3: gen_west(); break;
    case 4: gen_expansion(); break;
    case 5: rail_build(); coach_routes(); road_routes(); caravans_init(); worldReady = true; break;
    case 6: resources_place(); break;
    case 7: mw_tunnel(); relief_build(); break;
    case 8: gen_map_texture(); break;
    default: if (next) *next = LBL[9]; return 1;
    }
    float done = AT[wgStage];
    wgStage++;
    if (next) *next = LBL[wgStage < 9 ? wgStage : 9];
    return wgStage >= 9 ? 1 : done;
}
void world_gen(void) {
    world_gen_begin();
    while (world_gen_step(NULL) < 1) {}
}

int town_at(Vector2 p) {
    if (!worldCountry && p.y / TILE > RAIL_Y + 1 && p.x / TILE > WX(WSC(318)) && p.x / TILE < WX(WSC(420)) && p.y / TILE < WY(WSC(180))) return fabsf(p.x / TILE - towns[TN_HOLE].x) < towns[TN_HOLE].r && fabsf(p.y / TILE - towns[TN_HOLE].y - 3) < towns[TN_HOLE].r * 0.72f ? TN_HOLE : -1;   // south of the tracks is the Hole's country, not Copperhead's
    for (int i = TOWN_LO; i < TOWN_HI; i++)
        if (fabsf(p.x / TILE - towns[i].x) < towns[i].r && fabsf(p.y / TILE - towns[i].y - 3) < towns[i].r * 0.72f) return i;
    return -1;
}

int nearest_town(Vector2 p, bool lawful) {
    int best = TOWN_LO;
    float bd = 1e9f;
    for (int i = TOWN_LO; i < TOWN_HI; i++) {
        if (lawful && towns[i].lawless) continue;
        float d = hypotf(p.x / TILE - towns[i].x, p.y / TILE - towns[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static int ov_region(Vector2 p);
static int region_of(Vector2 p) {
    static signed char rz[NREG];
    static bool rzSet;
    if (worldCountry) return ov_region(p);
    if (!rzSet) { for (int i = 0; i < NREG; i++) rz[i] = (signed char)zone_of(REG[i].x, REG[i].y); rzSet = true; }
    int z = zone_of((int)(p.x / TILE), (int)(p.y / TILE));
    bool newCountry = z == Z_GRAND || z == Z_DUNES;
    int best = 0;
    float bd = 1e9f;
    for (int i = 0; i < NREG; i++) {
        bool rNew = rz[i] == Z_GRAND || rz[i] == Z_DUNES;
        if (newCountry ? rz[i] != z : rNew) continue;
        float d = hypotf(p.x / TILE - REG[i].x, p.y / TILE - REG[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
int region_tier(Vector2 p);
int region_index(Vector2 p) { return region_of(p); }
const char *region_name(Vector2 p);

int road_point_near(Vector2 p, float mind, float maxd) {
    int best = -1, n = 0;
    for (int i = 0; i < nrpts; i++) {
        float d = vdist(p, rpts[i]);
        if (d < mind || d > maxd) continue;
        if (town_at(rpts[i]) >= 0) continue;
        n++;
        if (rand() % n == 0) best = i;
    }
    return best;
}

#include "overland.inc"

int region_tier(Vector2 p) { return worldCountry ? OVREG[ov_region(p)].tier : REG[region_of(p)].tier; }
const char *region_name(Vector2 p) { return worldCountry ? OVREG[ov_region(p)].name : REG[region_of(p)].name; }

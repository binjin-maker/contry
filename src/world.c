#include "game.h"

unsigned char ter[MAP_H][MAP_W], tvar[MAP_H][MAP_W], wal[MAP_H][MAP_W], obj[MAP_H][MAP_W], ost[MAP_H][MAP_W], dec[MAP_H][MAP_W], tfl[MAP_H][MAP_W], bldAt[MAP_H][MAP_W];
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

Town towns[NTOWN] = {
    {"Dry Gulch", TX_GULCH, TY_GULCH, 34, 1, 0}, {"Copperhead", TX_COPPER, TY_COPPER, 34, 2, 0}, {"San Lazaro", TX_LAZARO, TY_LAZARO, 34, 3, 0},
    {"Perdition", TX_PERDITION, TY_PERDITION, 30, 3, 1}, {"Fort Caldwell", TX_FORT, TY_FORT, 24, 2, 0}, {"Hole in the Wall", TX_HOLE, TY_HOLE, 30, 3, 1},
    {"Calavera", TX_CALAVERA, TY_CALAVERA, 30, 3, 1},
};

static const struct { const char *name; short x, y; unsigned char kind, tier, story; } POIDEF[] = {
    {"Rustler's Gulch", WSC(154), WSC(264), PO_CAMP, 1, 0},
    {"Silver Lode Mine", WSC(250), WSC(56), PO_MINE, 2, 1},
    {"Whistle Stop", TX_WHISTLE, RAIL_Y - 6, PO_DEPOT, 2, 2},
    {"Mission San Miguel", WSC(226), WSC(322), PO_MISSION, 3, 3},
    {"Ike's Salt Camp", WSC(432), WSC(338), PO_SALT, 3, 4},
    {"Vulture's Roost", WSC(506), WSC(66), PO_ROOST, 4, 6},
    {"Coyote Rock", WSC(66), WSC(168), PO_CAMP, 1, 255},
    {"Dead Man's Wash", WSC(196), WSC(190), PO_CAMP, 1, 255},
    {"Lone Pine Camp", WSC(84), WSC(286), PO_CAMP, 1, 255},
    {"Hangman's Tree", WSC(178), WSC(116), PO_CAMP, 1, 255},
    {"Buzzard Gulch", WSC(236), WSC(132), PO_CAMP, 2, 255},
    {"Bone Canyon", WSC(356), WSC(58), PO_BIGCAMP, 2, 255},
    {"Broken Wheel", WSC(262), WSC(240), PO_CAMP, 2, 255},
    {"Cutthroat Camp", WSC(300), WSC(266), PO_CAMP, 2, 255},
    {"Sorrow", WSC(334), WSC(188), PO_GHOST, 3, 255},
    {"Scorpion Flats", WSC(384), WSC(250), PO_BIGCAMP, 3, 255},
    {"Widow's Peak", WSC(446), WSC(150), PO_BIGCAMP, 3, 255},
    {"Smuggler's Hole", WSC(474), WSC(302), PO_BIGCAMP, 3, 255},
    {"Red Rock Arch", WSC(424), WSC(58), PO_CAMP, 3, 255},
    {"Snake Den", WSC(522), WSC(182), PO_BIGCAMP, 4, 255},
    {"Bar-T Ranch", WSC(66), WSC(240), PO_RANCH, 1, 255},
    {"Mustang Valley", WSC(52), WSC(338), PO_HORSES, 1, 255},
    {"Mirage Oasis", WSC(252), WSC(204), PO_OASIS, 2, 255},
    {"Drifter's Rest", WSC(208), WSC(246), PO_REST, 1, 255},
    {"Halfway Camp", WSC(244), WSC(112), PO_REST, 2, 255},
    {"Trail's End", WSC(428), WSC(262), PO_REST, 3, 255},
    // 1.12.0: filling the country the spread left empty
    {"Lost Wagon", 90, 112, PO_CAMP, 1, 255},
    {"Eagle's Nest", 330, 62, PO_BIGCAMP, 2, 255},
    {"Hellfire Pass", 856, 300, PO_BIGCAMP, 4, 255},
    {"Cottonwood Rest", 64, 470, PO_REST, 1, 255},
    {"Rattlesnake Flats", 420, 602, PO_CAMP, 2, 255},
    {"Dead Horse Springs", 846, 572, PO_OASIS, 3, 255},
};
#define NPOIDEF ((int)(sizeof POIDEF / sizeof POIDEF[0]))

static const struct { const char *name; short x, y; unsigned char tier; } REG[] = {
    {"Dry Gulch Basin", WSC(118), WSC(214), 1}, {"Bar-T Prairie", WSC(60), WSC(310), 1}, {"Fort Road", WSC(150), WSC(110), 1}, {"Copper Hills", WSC(300), WSC(70), 2},
    {"The Devil's Anvil", WSC(290), WSC(205), 2}, {"Rio Lazaro", WSC(300), WSC(330), 2}, {"Whistle Flats", WSC(400), WSC(120), 2}, {"The Salt Sea", WSC(430), WSC(335), 3},
    {"The Badlands", WSC(470), WSC(215), 3}, {"Vulture Mesa", WSC(510), WSC(80), 4}, {"La Frontera", WSC(150), WSC(352), 3},
};
#define NREG ((int)(sizeof REG / sizeof REG[0]))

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
static bool inb(int x, int y) { return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H; }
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
            float d = hypotf(x - cx, (y - cy) * 1.15f) + (vnoise(x / 4.f, y / 4.f, seed) - 0.5f) * 5;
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
    if (town == TN_PERDITION || town == TN_HOLE) return Pd[wr() % 6];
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
            bldAt[ty][tx] = (unsigned char)(nbld + 1);
            if (ch == '#') { wal[ty][tx] = d->wall + 1; continue; }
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
static int carve(Vector2 a, Vector2 b, int halfw, unsigned seed, bool record) {
    float len = vdist(a, b);
    Vector2 dir = {(b.x - a.x) / len, (b.y - a.y) / len}, nrm = {-dir.y, dir.x};
    int first = nrpts;
    float lastRec = -100;
    for (float s = 0; s <= len; s += 0.5f) {
        float t = s / len;
        float w = (vnoise(s / 13.f, seed * 0.37f, seed) - 0.5f) * 7.f * sinf(PI * t);
        float px = a.x + dir.x * s + nrm.x * w, py = a.y + dir.y * s + nrm.y * w;
        int cx = (int)roundf(px), cy = (int)roundf(py);
        for (int dy = -4; dy <= 4; dy++)
            for (int dx = -4; dx <= 4; dx++) {
                int x = cx + dx, y = cy + dy;
                if (!inb(x, y) || x < 3 || y < 3 || x > MAP_W - 4 || y > MAP_H - 4) continue;
                float d = hypotf((float)dx, (float)dy);
                if (d <= 3.6f && wal[y][x] == W_CLIFF) { wal[y][x] = 0; ter[y][x] = T_ROCK; }
                if (d <= halfw + 0.3f) {
                    ter[y][x] = ter[y][x] == T_WATER ? T_BOARD : T_ROAD;
                    tfl[y][x] |= TF_ROAD;
                    obj[y][x] = 0; dec[y][x] = 0;
                }
            }
        if (record && s - lastRec >= 5 && nrpts < MAX_RP) { rpts[nrpts++] = (Vector2){px * TILE + 8, py * TILE + 8}; lastRec = s; }
    }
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

static void gen_town(int ti, const int *rowA, int nA, const int *rowB, int nB, int tint, int gap) {
    Town *t = &towns[ti];
    int cx = t->x, cy = t->y;
    int wA = 0, wB = 0, hB = 0, hA = 0;
    for (int i = 0; i < nA; i++) { wA += BLD[rowA[i]].w + gap; if (BLD[rowA[i]].h > hA) hA = BLD[rowA[i]].h; }
    for (int i = 0; i < nB; i++) { wB += BLD[rowB[i]].w + gap + (rowB[i] == BK_STABLE ? 9 : 0); if (BLD[rowB[i]].h > hB) hB = BLD[rowB[i]].h; }
    wA -= gap; wB -= gap;
    int half = (wA > wB ? wA : wB) / 2 + 4;
    int by = cy + 4 + hB - 1;
    for (int y = cy - hA - 10; y <= by + 12; y++)
        for (int x = cx - half - 12; x <= cx + half + 12; x++) {
            if (!inb(x, y)) continue;
            float d = ell(x, y, (float)cx, (cy + by) / 2.f - 1, half + 9.f, (by - cy + hA) / 2.f + 9.f) + (vnoise(x / 5.f, y / 5.f, 77 + ti) - 0.5f) * 0.35f;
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
    int set = ti == TN_LAZARO || ti == TN_CALAVERA ? 1 : (ti == TN_PERDITION || ti == TN_HOLE) ? 2 : 0, placed = 0;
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
    int nciv = ti == TN_PERDITION || ti == TN_CALAVERA ? 9 : 10;
    for (int i = 0; i < nciv; i++) add_spawn(civ_type(ti), cx + wri(-half, half), cy + wri(0, 2), -1, ti, 255, 0, SF_WANDER);
    // a few more faces (placed without touching the world's dice, so the map stays as it was)
    static const short MORE[NTOWN][4] = {{AT_MAN2, AT_WOMAN1, AT_MAN4, AT_WOMAN3}, {AT_MINER, AT_MAN1, AT_WOMAN2, AT_MINER}, {AT_VAQUERO, AT_SENORA, AT_MAN3, AT_SENORA}, {AT_MAN5, AT_MAN3, AT_MAN1, AT_WOMAN4}, {AT_MAN2, AT_WOMAN1, AT_MAN4, AT_MAN5}, {AT_MAN5, AT_MAN3, AT_VAQUERO, AT_MAN2}, {AT_VAQUERO, AT_SENORA, AT_MAN5, AT_VAQUERO}};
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
    static const unsigned char T[4][8] = {
        {AT_BANDIT, AT_BANDIT, AT_KNIFER, AT_BANDIT, AT_KNIFER, AT_BANDIT, AT_BANDIT, AT_KNIFER},
        {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_KNIFER, AT_BANDIT, AT_RIFLEMAN, AT_BANDIT, AT_SHOTGUNNER},
        {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_DYNAMITER, AT_BRUTE, AT_RIFLEMAN, AT_BANDIT, AT_SHOTGUNNER},
        {AT_RIFLEMAN, AT_SHARP, AT_BRUTE, AT_DYNAMITER, AT_SHOTGUNNER, AT_SHARP, AT_BRUTE, AT_RIFLEMAN},
    };
    int n = (big ? 6 : 3) + (tier > 1) + (tier > 2);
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

static void gen_pois(void) {
    for (int i = 0; i < NPOIDEF && npoi < MAX_POI; i++) {
        Poi *p = &pois[npoi];
        *p = (Poi){POIDEF[i].name, POIDEF[i].x, POIDEF[i].y, POIDEF[i].kind, POIDEF[i].tier, POIDEF[i].story, false, -100, POIDEF[i].x, POIDEF[i].y};
        int cx = p->x, cy = p->y, pi = npoi;
        npoi++;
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
                    float d = ell(x, y, (float)cx, (float)cy, 5.5f, 3.4f) + (vnoise(x / 3.f, y / 3.f, 91) - 0.5f) * 0.4f;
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
        }
    }
}

// ---------------------------------------------------------------- terrain
static float mesa_bias(int x, int y) {
    float b = 0;
    int e = x < y ? x : y;
    if (MAP_W - 1 - x < e) e = MAP_W - 1 - x;
    if (MAP_H - 1 - y < e) e = MAP_H - 1 - y;
    if (e < 13) b += (13 - e) * 0.07f;
    if (y < WSC(56)) b += 0.09f;
    if (x > WSC(396) && y < WSC(292)) b += 0.13f;
    if (x > WSC(440) && y < WSC(130)) b += 0.08f;
    if (ell(x, y, WSC(290), WSC(205), WSC(100), WSC(60)) < 1) b -= 0.7f;
    if (ell(x, y, WSC(430), WSC(336), WSC(64), WSC(38)) < 1) b -= 0.7f;
    if (x < WSC(120) && y > WSC(250)) b -= 0.5f;
    if (y > WSC(300) && x > WSC(220) && x < WSC(420)) b -= 0.3f;
    for (int i = 0; i < NTOWN; i++) {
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

static void gen_terrain(void) {
    static unsigned char m[MAP_H][MAP_W], m2[MAP_H][MAP_W];
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            int e = x < y ? x : y;
            if (MAP_W - 1 - x < e) e = MAP_W - 1 - x;
            if (MAP_H - 1 - y < e) e = MAP_H - 1 - y;
            m[y][x] = e < 4 || fbm(x / 26.f, y / 26.f, 11) + mesa_bias(x, y) > 0.665f;
            int t = T_SAND;
            float n1 = fbm(x / 34.f, y / 34.f, 23), n2 = fbm(x / 18.f, y / 18.f, 41), n3 = vnoise(x / 6.f, y / 6.f, 57);
            if (n2 > 0.63f) t = T_HARD;
            if (n1 > 0.60f && n3 > 0.35f) t = T_SCRUB;
            if (x > WSC(396) && y < WSC(292) && n2 > 0.42f) t = T_ROCK;
            if (ell(x, y, WSC(290), WSC(205), WSC(96), WSC(56)) + (n3 - 0.5f) * 0.35f < 1) t = n2 > 0.68f ? T_SAND : T_DUNE;
            if (ell(x, y, WSC(430), WSC(336), WSC(60), WSC(34)) + (n3 - 0.5f) * 0.3f < 1) t = T_SALT;
            if (x < WSC(116) + (int)(n3 * 22) && y > WSC(252) - (int)(n3 * 16)) t = n2 > 0.66f ? T_SAND : T_SCRUB;
            // the border country round Calavera: hard red ground and scrub
            if (ell(x, y, TX_CALAVERA, TY_CALAVERA, 70, 46) + (n3 - 0.5f) * 0.3f < 1) t = n2 > 0.55f ? T_HARD : n1 > 0.5f ? T_SCRUB : T_DIRT;
            ter[y][x] = (unsigned char)t;
            tvar[y][x] = (unsigned char)(h2(x, y, 5) * 255);
        }
    for (int it = 0; it < 2; it++) {
        for (int y = 0; y < MAP_H; y++)
            for (int x = 0; x < MAP_W; x++) {
                int c = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) c += !inb(x + dx, y + dy) || m[y + dy][x + dx];
                m2[y][x] = c >= 5;
            }
        memcpy(m, m2, sizeof m);
    }
    // box canyon around the Roost
    {
        int rcx = WSC(506), rcy = WSC(66);
        for (int y = rcy - 36; y < rcy + 44; y++)
            for (int x = rcx - 36; x < MAP_W - 2; x++) {
                if (!inb(x, y)) continue;
                float d = hypotf(x - (float)rcx, (y - (float)rcy) * 1.15f);
                if (d > 21 && d < 27) m[y][x] = 1;
            }
    }
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            if (m[y][x]) { wal[y][x] = W_CLIFF; ter[y][x] = T_ROCK; }
    // talus at the foot of cliffs
    for (int y = 2; y < MAP_H - 2; y++)
        for (int x = 2; x < MAP_W - 2; x++) {
            if (wal[y][x]) continue;
            int c = 0;
            for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) c += wal[y + dy][x + dx] == W_CLIFF;
            if (c >= 3 && ter[y][x] != T_SALT) ter[y][x] = T_ROCK;
        }
    // Rio Lazaro
    for (int x = WSC(232); x < WSC(420); x++) {
        float yc = WSC(342) + 7 * sinf(x / 26.f) + 3 * sinf(x / 7.f);
        int hw = 1 + (int)(vnoise(x / 9.f, 3, 5) * 2.2f);
        if (x < WSC(240) || x > WSC(412)) hw = 0;
        for (int y = (int)yc - 6; y <= (int)yc + 6; y++) {
            if (!inb(x, y)) continue;
            float d = fabsf(y - yc);
            wal[y][x] = 0;
            if (d <= hw) ter[y][x] = T_WATER;
            else if (d <= hw + 3.5f) ter[y][x] = T_SCRUB;
        }
    }
}

static void scatter(void) {
    for (int y = 3; y < MAP_H - 3; y++)
        for (int x = 3; x < MAP_W - 3; x++) {
            if (wal[y][x] || obj[y][x] || (tfl[y][x] & (TF_KEEP | TF_ROAD | TF_RAIL | TF_INSIDE)) || bldAt[y][x]) continue;
            int t = ter[y][x];
            if (t > T_ROAD) continue;
            float r = h2(x, y, 101), r2 = h2(x, y, 202);
            float dens = 0.35f + 1.5f * vnoise(x / 13.f, y / 13.f, 303);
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

static void gen_map_texture(void) {
    static const Color TC[T_COUNT] = {{217, 180, 122, 255}, {236, 208, 154, 255}, {203, 162, 122, 255}, {235, 230, 216, 255}, {189, 107, 72, 255}, {176, 164, 96, 255},
                                      {195, 154, 104, 255}, {150, 112, 72, 255}, {63, 149, 181, 255}, {122, 82, 50, 255}, {160, 140, 110, 255}, {140, 136, 130, 255}, {170, 100, 66, 255}};
    Image im = GenImageColor(MAP_W, MAP_H, BLACK);
    Color *px = (Color *)im.data;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            Color c = TC[ter[y][x]];
            if (wal[y][x] == W_CLIFF) {
                bool edge = y + 1 < MAP_H && wal[y + 1][x] != W_CLIFF;
                c = edge ? rgba(108, 54, 44, 255) : (y > 0 && wal[y - 1][x] != W_CLIFF) ? rgba(226, 150, 108, 255) : rgba(178, 104, 76, 255);
            } else if (bldAt[y][x]) c = rgba(96, 60, 44, 255);
            else if (wal[y][x] && y == roostGateY && x >= roostGateX && x < roostGateX + 3) c = rgba(232, 178, 42, 255);   // the barred gate
            else if (wal[y][x]) c = rgba(84, 60, 44, 255);
            else if (tfl[y][x] & TF_RAIL) c = (x & 1) ? rgba(90, 90, 100, 255) : rgba(70, 60, 56, 255);
            else if (obj[y][x] && PROPDEF[obj[y][x]].col == 4) c = rgba(150, 112, 86, 255);
            else if (obj[y][x] >= PR_CACTUS1 && obj[y][x] <= PR_PEAR) c = rgba(120, 160, 90, 255);
            else if ((x + y) & 1) { c.r = (unsigned char)(c.r * 0.97f); c.g = (unsigned char)(c.g * 0.97f); c.b = (unsigned char)(c.b * 0.97f); }
            // until you have ridden into the Hole, the map shows only a mesa where it stands
            if (!towns[TN_HOLE].found && wal[y][x] != W_CLIFF && abs(x - towns[TN_HOLE].x) < 40 && y > towns[TN_HOLE].y - 23 && y < towns[TN_HOLE].y + 31 && (tfl[y][x] & TF_TOWN || bldAt[y][x] || hole_inside(x, y)))
                c = rgba(178, 104, 76, 255);
            px[y * MAP_W + x] = c;
        }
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
        for (int i = 0; i < NTOWN; i++) for (int d = -3; d <= 3; d++) { px[towns[i].y * MAP_W + towns[i].x + d] = rgba(0, 255, 0, 255); px[(towns[i].y + d) * MAP_W + towns[i].x] = rgba(0, 255, 0, 255); }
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
    static const short KIND[NTOWN][2] = {{BK_TAILOR, BK_ARMORY}, {BK_TAILOR, BK_ARMORY}, {BK_SASTRE, BK_ARMERIA}, {BK_TAILOR, BK_ARMORY}, {-1, -1}, {-1, -1}, {BK_SASTRE, BK_ARMERIA}};
    for (int ti = 0; ti < NTOWN; ti++)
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
            int thick = 4 + (int)(vnoise(wx / 5.f, wy / 5.f, 913) * 4);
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
        int top = py - 15 - (int)(rhash2(x, 7) % 4);
        int bot = abs(x - px) <= 4 ? py : py - (int)(rhash2(x, 11) % 3) - (x == x0 || x == x1);
        for (int y = top; y <= bot; y++) {
            if (!inb(x, y) || bldAt[y][x]) continue;
            unput(x, y);
            wal[y][x] = W_CLIFF; dec[y][x] = 0; ter[y][x] = T_ROCK;
            tfl[y][x] &= (unsigned char)~TF_ROAD;
        }
    }
}

static void rail_station(const RailStation *st) {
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
        for (int x = 0; x < 12; x++) { unput(x, y); wal[y][x] = W_CLIFF; }
        for (int x = MAP_W - 12; x < MAP_W; x++) { unput(x, y); wal[y][x] = W_CLIFF; }
    }
    tunnel_mountain(rportal[0].x, rportal[0].y, 0, rportal[0].x + 16);
    tunnel_mountain(rportal[1].x, rportal[1].y, rportal[1].x - 16, MAP_W - 1);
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

void world_gen(void) {
    worldReady = false;
    ws = 0xD17C01D;
    memset(wal, 0, sizeof wal); memset(obj, 0, sizeof obj); memset(ost, 0, sizeof ost); memset(dec, 0, sizeof dec);
    memset(tfl, 0, sizeof tfl); memset(bldAt, 0, sizeof bldAt);
    nbld = 0; npoi = 0; nspawn = 0; nrpts = 0; coachPathN[0] = coachPathN[1] = 0;
    for (int i = 0; i < NTOWN; i++) { towns[i].sheriff = towns[i].bank = -1; towns[i].found = false; towns[i].alarmT = 0; }
    gen_terrain();
    // roads (tile coords)
    Vector2 gu = {TX_GULCH, TY_GULCH + 1}, co = {TX_COPPER, TY_COPPER + 1}, la = {TX_LAZARO, TY_LAZARO + 1}, pe = {TX_PERDITION, TY_PERDITION + 1}, fo = {TX_FORT, TY_FORT + 14};
    Vector2 j1 = {WSC(190), WSC(152)}, j2 = {WSC(204), WSC(288)}, wsp = {TX_WHISTLE, RAIL_Y + 4}, j3 = {WSC(440), WSC(162)}, j4 = {WSC(452), WSC(282)}, sr = {WSC(398), WSC(330)}, rr = {WSC(500), WSC(150)}, ro = {WSC(506), WSC(66) + 18};
    Vector2 ka = {TX_CALAVERA, TY_CALAVERA + 1};
    int a = carve(gu, j1, 1, 1, true), b = carve(j1, co, 1, 2, true), c = nrpts;
    coach_add(0, a, c);
    carve(j1, fo, 1, 3, true);
    a = nrpts; carve(gu, j2, 1, 4, true); carve(j2, la, 1, 5, true); coach_add(1, a, nrpts);
    carve(co, wsp, 1, 6, true); carve(wsp, j3, 1, 7, true); carve(j3, pe, 1, 8, true);
    carve(la, sr, 1, 9, true); carve(sr, j4, 1, 10, true); carve(j4, pe, 1, 11, true);
    carve(pe, rr, 1, 12, true); carve(rr, ro, 1, 13, true);
    carve((Vector2){TX_COPPER - 14, TY_COPPER + 2}, (Vector2){WSC(250) + 2, WSC(56) + 8}, 0, 14, false);
    carve(gu, (Vector2){WSC(154) - 2, WSC(264) - 6}, 0, 15, false);
    carve((Vector2){TX_LAZARO - 18, TY_LAZARO + 2}, (Vector2){WSC(226) + 6, WSC(322) + 4}, 0, 16, false);
    carve((Vector2){TX_GULCH - 18, TY_GULCH + 2}, (Vector2){WSC(66) + 4, WSC(240) + 6}, 0, 17, false);
    carve((Vector2){WSC(66) + 4, WSC(240) + 10}, (Vector2){WSC(52) + 4, WSC(338) - 16}, 0, 18, false);
    // the border road down to Calavera, and a trail west to the wild horses
    carve(j2, ka, 1, 19, true);
    carve((Vector2){TX_CALAVERA - 22, TY_CALAVERA + 2}, (Vector2){WSC(52) + 12, WSC(338) + 2}, 0, 20, false);
    (void)b;
    // railroad
    for (int x = 4; x < MAP_W - 4; x++) {
        for (int y = RAIL_Y - 3; y <= RAIL_Y + 3; y++)
            if (wal[y][x] == W_CLIFF) { wal[y][x] = 0; ter[y][x] = T_ROCK; }
        tfl[RAIL_Y][x] |= TF_RAIL | TF_KEEP;
        obj[RAIL_Y][x] = 0;
        if (!(tfl[RAIL_Y][x] & TF_ROAD)) ter[RAIL_Y][x] = T_HARD;
    }
    static const int GA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK}, GB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_DEPOT};
    static const int CA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK, BK_HOTEL}, CB[] = {BK_GARAGE, BK_GUNSMITH, BK_DOCTOR, BK_STABLE};
    static const int LA[] = {BK_CANTINA, BK_TIENDA, BK_BIGBANK, BK_SHERIFF}, LB[] = {BK_GUNSMITH, BK_DOCTOR, BK_DEPOT, BK_GARAGE, BK_STABLE};
    static const int PA[] = {BK_SALOON, BK_PAWN, BK_GUNSMITH, BK_HOTEL}, PB[] = {BK_STABLE, BK_DOCTOR, BK_CABIN};
    static const int KA[] = {BK_CANTINA, BK_PAWN, BK_GUNSMITH, BK_HOTEL}, KB[] = {BK_STABLE, BK_DOCTOR, BK_CABIN};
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
    scatter();
    // clear doorsteps
    for (int i = 0; i < nbld; i++) {
        Building *bb = &bld[i];
        int fy = bb->y + bb->h;
        for (int x = bb->doorX; x <= bb->doorX + 1; x++)
            for (int y = fy; y <= fy + 1; y++)
                if (inb(x, y) && !bldAt[y][x] && (x == bb->doorX || (tfl[bb->y + bb->h - 1][x] & TF_DOOR))) { if (obj[y][x] && PROPDEF[obj[y][x]].col) obj[y][x] = 0; if (wal[y][x] == W_CLIFF) wal[y][x] = 0; }
    }
    for (int i = 0; i < 40; i++) add_spawn(AT_VULTURE, wri(40, MAP_W - 40), wri(40, MAP_H - 40), -1, 255, 255, 0, SF_WANDER);
    gen_trades();
    gen_hole();
    rail_build();
    coach_routes();
    worldReady = true;
    gen_map_texture();
    resources_place();
}

int town_at(Vector2 p) {
    if (p.y / TILE > RAIL_Y + 1 && p.x / TILE > WSC(318) && p.x / TILE < WSC(420) && p.y / TILE < WSC(180)) return fabsf(p.x / TILE - towns[TN_HOLE].x) < towns[TN_HOLE].r && fabsf(p.y / TILE - towns[TN_HOLE].y - 3) < towns[TN_HOLE].r * 0.72f ? TN_HOLE : -1;   // south of the tracks is the Hole's country, not Copperhead's
    for (int i = 0; i < NTOWN; i++)
        if (fabsf(p.x / TILE - towns[i].x) < towns[i].r && fabsf(p.y / TILE - towns[i].y - 3) < towns[i].r * 0.72f) return i;
    return -1;
}

int nearest_town(Vector2 p, bool lawful) {
    int best = 0;
    float bd = 1e9f;
    for (int i = 0; i < NTOWN; i++) {
        if (lawful && towns[i].lawless) continue;
        float d = hypotf(p.x / TILE - towns[i].x, p.y / TILE - towns[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static int region_of(Vector2 p) {
    int best = 0;
    float bd = 1e9f;
    for (int i = 0; i < NREG; i++) {
        float d = hypotf(p.x / TILE - REG[i].x, p.y / TILE - REG[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
int region_tier(Vector2 p) { return REG[region_of(p)].tier; }
int region_index(Vector2 p) { return region_of(p); }
const char *region_name(Vector2 p) { return REG[region_of(p)].name; }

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

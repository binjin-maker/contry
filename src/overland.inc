// ---------------------------------------------------------------- 1.16.0: Overland Country
// Included at the foot of world.c, so it shares that file's dice, noise and builders.
// Through the tunnel at the top of Meerwood's North lies a country of its own, the same size as Meerwood. Along its
// bottom edge, round the tunnel's mouth, it is green: larch valleys and meadows. Snow lies under the pines from there
// up to the Sawtooth, and past it over everything, drifts and frozen lakes, and in the far north the icefields.
// ov_snow() says how far into the winter a spot lies; the ground, the trees, the roofs, the roads all follow it.

#define OV_TUN_X 600   // the tunnel's mouth on Overland's south edge
#define MW_TUN_X 1062  // and on Meerwood's north edge

static unsigned char ovS[MAP_H / 16 + 2][MAP_W / 16 + 2];

// u: how far north (0 at the bottom edge, 1 at the top), and a little more in the east
static float ov_snow_curve(float u) {
    if (u < 0.1f) return 0.28f * fmaxf(u, 0) / 0.1f;
    if (u < 0.3f) return 0.28f + 0.32f * (u - 0.1f) / 0.2f;
    if (u < 0.72f) return 0.6f + 0.26f * (u - 0.3f) / 0.42f;
    return fminf(1, 0.86f + 0.14f * (u - 0.72f) / 0.2f);
}

static void ov_snow_build(void) {
    for (int cy = 0; cy < MAP_H / 16 + 2; cy++)
        for (int cx = 0; cx < MAP_W / 16 + 2; cx++) {
            float x = cx * 16.f, y = cy * 16.f;
            float u = (MAP_H - y) / (float)MAP_H + x / (float)MAP_W * 0.12f;
            float n = fbm(x / 170.f, y / 170.f, 9101) - 0.5f;
            ovS[cy][cx] = (unsigned char)(clampf(ov_snow_curve(u + n * 0.12f), 0, 1) * 255);
        }
}

float ov_snow(int x, int y) {
    float fx = x / 16.f, fy = y / 16.f;
    int cx = (int)fx, cy = (int)fy;
    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > MAP_W / 16) cx = MAP_W / 16;
    if (cy > MAP_H / 16) cy = MAP_H / 16;
    float tx = clampf(fx - cx, 0, 1), ty = clampf(fy - cy, 0, 1);
    float a = ovS[cy][cx] * (1 - tx) + ovS[cy][cx + 1] * tx, b = ovS[cy + 1][cx] * (1 - tx) + ovS[cy + 1][cx + 1] * tx;
    return (a * (1 - ty) + b * ty) / 255.f;
}

int ov_zone(int x, int y) {
    float s = ov_snow(x, y);
    return s < 0.28f ? Z_GREEN : s < 0.6f ? Z_TAIGA : s < 0.86f ? Z_SNOW : Z_ICE;
}

// Overland's places: camps and hideouts, lodges, ranches, mines, lookouts
static const struct { const char *name; short x, y; unsigned char kind, tier, story; } OVPOI[] = {
    // the green valleys
    {"Larch Hollow Camp", 470, 2420, PO_CAMP, 4, 255},
    {"Beaver Dam", 170, 2290, PO_REST, 4, 255},
    {"Sawmill Ruins", 860, 2390, PO_GHOST, 4, 255},
    {"Moose Meadows", 1010, 2250, PO_HORSES, 4, 255},
    {"Cedar Ranch", 180, 2450, PO_RANCH, 4, 255},
    {"Gorge Mine", 1180, 2150, PO_MINE, 4, 255},
    {"Raven Rock", 1110, 1990, PO_BIGCAMP, 5, 255},
    {"Hunter's Rest", 720, 2060, PO_REST, 4, 255},
    // the taiga
    {"Wolf Pine Camp", 150, 1660, PO_CAMP, 4, 255},
    {"Ironwood Mine", 480, 1330, PO_MINE, 4, 255},
    {"Splitrock Pass", 600, 1790, PO_LOOKOUT, 4, 255},
    {"Birch Creek Ranch", 790, 1650, PO_RANCH, 4, 255},
    {"Frostbite Camp", 1200, 1700, PO_BIGCAMP, 5, 255},
    {"Old Trading Post", 560, 1150, PO_GHOST, 5, 255},
    {"Elkhorn Lodge", 1160, 1400, PO_REST, 4, 255},
    {"Timber Wolf Den", 720, 1250, PO_CAMP, 5, 255},
    {"Copper Kettle Mine", 150, 1250, PO_MINE, 5, 255},
    {"Stag Ridge", 900, 1200, PO_LOOKOUT, 4, 255},
    // the winter
    {"Avalanche Camp", 200, 1000, PO_BIGCAMP, 5, 255},
    {"Frozen Falls", 600, 900, PO_CAMP, 5, 255},
    {"Frost Lake Ice Camp", 850, 975, PO_REST, 5, 255},
    {"Whiteout Hideout", 1010, 800, PO_HIDEOUT, 5, 255},
    {"Hollow Pines Camp", 1280, 1250, PO_CAMP, 5, 255},
    {"Snowblind Mine", 1250, 780, PO_MINE, 5, 255},
    {"Fort Lynx", 150, 600, PO_GHOST, 5, 255},
    {"Wendigo Hollow", 300, 380, PO_HIDEOUT, 5, 255},
    {"Iceline Camp", 600, 520, PO_CAMP, 5, 255},
    // the icefields
    {"Glacier Lookout", 1000, 180, PO_LOOKOUT, 5, 255},
    {"Polar Camp", 1200, 570, PO_BIGCAMP, 5, 255},
    {"Northern Lights Rest", 500, 200, PO_REST, 5, 255},
    {"Iceboat Camp", 920, 470, PO_CAMP, 5, 255},
    {"Caribou Flats", 1150, 320, PO_HORSES, 5, 255},
};
#define NOVPOI (int)(sizeof OVPOI / sizeof OVPOI[0])

static const struct { const char *name; short x, y; unsigned char tier; } OVREG[] = {
    {"Larch Valley", 600, 2360, 4}, {"The Greenwood", 240, 2300, 4}, {"Kettle Lake", 280, 2060, 4}, {"Moose Meadows", 1000, 2250, 4},
    {"Raven Gorge", 1160, 2050, 5}, {"The Sawtooth", 620, 1820, 4}, {"Birch Flats", 820, 1640, 4}, {"Wolf Hills", 230, 1620, 4},
    {"Ironwood Hills", 380, 1360, 4}, {"The Taiga", 700, 1330, 5}, {"Whitecap Basin", 1000, 1460, 5}, {"Elkhorn Woods", 1220, 1500, 5},
    {"Frost Lake", 850, 920, 5}, {"The Whiteout", 1060, 760, 5}, {"Black Ice Country", 1230, 1060, 5}, {"Ermine Pass", 380, 920, 5},
    {"Lynx Barrens", 170, 650, 5}, {"Wendigo Woods", 300, 380, 5}, {"Northern Reach", 700, 300, 5}, {"The Icefields", 1160, 250, 5},
    {"Glass Lake", 1100, 460, 5},
    {"Snowshoe Woods", 510, 1580, 4}, {"Hoarfrost Valley", 300, 1150, 5}, {"Caribou Plain", 690, 1060, 5}, {"Goldstrike Hills", 990, 600, 5},
    {"The Far North", 220, 170, 5}, {"Ptarmigan Ridge", 940, 2100, 4},
};
#define NOVREG (int)(sizeof OVREG / sizeof OVREG[0])

// the roads, as runs of waypoints from town to town (the first starts at the tunnel)
static const short OVROAD[][8][2] = {
    {{OV_TUN_X, MAP_H - 8}, {OV_TUN_X + 4, MAP_H - 90}, {-1, TN_TAMARACK}},
    {{-1, TN_TAMARACK}, {440, 2170}, {-1, TN_KETTLE}},
    {{-1, TN_TAMARACK}, {560, 1990}, {600, 1790}, {-1, TN_SNOWSHOE}},
    {{-1, TN_SNOWSHOE}, {420, 1520}, {-1, TN_IRONWOOD}},
    {{-1, TN_TAMARACK}, {800, 2180}, {-1, TN_PTARMIGAN}},
    {{-1, TN_PTARMIGAN}, {940, 1950}, {930, 1780}, {-1, TN_WHITECAP}},
    {{-1, TN_IRONWOOD}, {650, 1470}, {820, 1520}, {-1, TN_WHITECAP}},
    {{-1, TN_IRONWOOD}, {330, 1300}, {-1, TN_HOARFROST}},
    {{-1, TN_HOARFROST}, {360, 990}, {-1, TN_ERMINE}},
    {{-1, TN_HOARFROST}, {520, 1110}, {-1, TN_CARIBOU}},
    {{-1, TN_CARIBOU}, {820, 1240}, {900, 1380}, {-1, TN_WHITECAP}},
    {{-1, TN_WHITECAP}, {1100, 1260}, {-1, TN_BLACKICE}},
    {{-1, TN_ERMINE}, {520, 600}, {-1, TN_NORTHSTAR}},
    {{-1, TN_BLACKICE}, {1110, 800}, {-1, TN_LASTCHANCE}},
    {{-1, TN_LASTCHANCE}, {880, 420}, {-1, TN_NORTHSTAR}},
    {{-1, TN_KETTLE}, {200, 1760}, {270, 1560}, {-1, TN_IRONWOOD}},
    {{-1, TN_NORTHSTAR}, {520, 260}, {-1, TN_COLDFOOT}},
    {{-1, TN_COLDFOOT}, {170, 430}, {250, 680}, {-1, TN_ERMINE}},
};
#define NOVROAD (int)(sizeof OVROAD / sizeof OVROAD[0])

static Vector2 ov_wp(const short *w) { return w[0] < 0 ? (Vector2){towns[w[1]].x, towns[w[1]].y + 1.f} : (Vector2){w[0], w[1]}; }
static int ov_road_n(int r) { int n = 0; while (n < 8 && (OVROAD[r][n][0] || OVROAD[r][n][1])) n++; return n; }

// lakes: open water down in the valleys, ice where the winter has them
static const struct { short x, y, rx, ry; } OVLAKE[] = {
    {300, 2090, 62, 30}, {700, 2170, 40, 22}, {1060, 2360, 34, 18}, {850, 900, 70, 40}, {1130, 440, 84, 48}, {500, 640, 50, 28},
    {240, 1480, 30, 18}, {1000, 1680, 36, 20}, {760, 140, 60, 30},
};
#define NOVLAKE (int)(sizeof OVLAKE / sizeof OVLAKE[0])
// the Silverrun, from the glaciers in the north-east down to Kettle Lake
static const short OVRIV[][2] = {{1250, 120}, {1180, 440}, {1080, 700}, {940, 980}, {880, 1260}, {760, 1560}, {640, 1860}, {470, 2010}, {330, 2080}};
#define NOVRIV (int)(sizeof OVRIV / sizeof OVRIV[0])

static float seg_dist(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, L = dx * dx + dy * dy;
    float t = L > 0 ? clampf(((px - ax) * dx + (py - ay) * dy) / L, 0, 1) : 0;
    return hypotf(px - ax - dx * t, py - ay - dy * t);
}

// how far a spot is from the river's middle: the spot is pushed about a little first, so the river meanders but never breaks
static float ov_river_d(int x, int y) {
    float px = x + (vnoise(x / 60.f, y / 60.f, 9401) - 0.5f) * 44 + (vnoise(x / 17.f, y / 17.f, 9403) - 0.5f) * 8;
    float py = y + (vnoise(x / 60.f, y / 60.f, 9407) - 0.5f) * 44;
    float d = 1e9f;
    for (int i = 0; i + 1 < NOVRIV; i++) d = fminf(d, seg_dist(px, py, OVRIV[i][0], OVRIV[i][1], OVRIV[i + 1][0], OVRIV[i + 1][1]));
    return d;
}

// the valleys round the towns, the places and the roads stay open; elsewhere the mountains crowd in
static float ovBias[MAP_H / 4 + 2][MAP_W / 4 + 2];
static void ov_bias_build(void) {
    for (int cy = 0; cy < MAP_H / 4 + 2; cy++)
        for (int cx = 0; cx < MAP_W / 4 + 2; cx++) {
            float x = cx * 4.f, y = cy * 4.f, b = 0;
            for (int i = NTOWN_MW; i < NTOWN; i++) {
                float d = hypotf(x - towns[i].x, (y - towns[i].y) * 1.3f) / (towns[i].r + 16.f);
                if (d < 1) b -= 2; else if (d < 1.7f) b -= (1.7f - d) * 1.2f;
            }
            for (int i = 0; i < NOVPOI; i++) {
                float r = OVPOI[i].kind == PO_CAMP || OVPOI[i].kind == PO_REST || OVPOI[i].kind == PO_LOOKOUT ? 13 : 19;
                float d = hypotf(x - OVPOI[i].x, y - OVPOI[i].y) / r;
                if (d < 1) b -= 2; else if (d < 1.5f) b -= (1.5f - d) * 1.2f;
            }
            for (int r = 0; r < NOVROAD; r++) {
                int n = ov_road_n(r);
                for (int k = 0; k + 1 < n; k++) {
                    Vector2 a = ov_wp(OVROAD[r][k]), c = ov_wp(OVROAD[r][k + 1]);
                    float d = seg_dist(x, y, a.x, a.y, c.x, c.y);
                    if (d < 7) b -= 1.2f; else if (d < 22) b -= (22 - d) / 15 * 0.5f;
                }
            }
            ovBias[cy][cx] = b;
        }
}
static float ov_bias(int x, int y) {
    float fx = x / 4.f, fy = y / 4.f;
    int cx = (int)fx, cy = (int)fy;
    float tx = fx - cx, ty = fy - cy;
    float a = ovBias[cy][cx] * (1 - tx) + ovBias[cy][cx + 1] * tx, b = ovBias[cy + 1][cx] * (1 - tx) + ovBias[cy + 1][cx + 1] * tx;
    return a * (1 - ty) + b * ty;
}

static unsigned char ovM[MAP_H][MAP_W];
static void ov_tile(int x, int y) {
    int e = x < y ? x : y;
    if (MAP_W - 1 - x < e) e = MAP_W - 1 - x;
    if (MAP_H - 1 - y < e) e = MAP_H - 1 - y;
    float s = ov_snow(x, y);
    float b = edge_push(e, x, y, 11) + ov_bias(x, y);
    // the Sawtooth: a long ridge across the south of the country, broken only where the roads go over
    float sy = 1825 + 38 * sinf(x / 140.f) + 16 * sinf(x / 37.f);
    float saw = 1 - fabsf(y - sy) / 30.f;
    // mountain ranges: long sharp ridges laid over broad massifs, rougher the further north
    float rg = 1 - fabsf(fbm(x / 64.f, y / 64.f, 9311) * 2 - 1);
    float m = fbm(x / 46.f, y / 46.f, 9301) * 0.55f + rg * rg * 0.42f + fbm(x / 12.f, y / 12.f, 9305) * 0.1f + 0.1f * s + (saw > 0 && x < 1150 ? saw * 0.3f : 0) + b;
    bool solid = e < 2 || m > 0.775f;
    float n1 = fbm(x / 34.f, y / 34.f, 9321), n2 = fbm(x / 18.f, y / 18.f, 9341), n3 = vnoise(x / 6.f, y / 6.f, 9357), n4 = fbm(x / 70.f, y / 70.f, 9371);
    float ss = s + (n3 - 0.5f) * 0.12f + (n1 - 0.5f) * 0.18f;   // the snow line wanders
    int t;
    if (ss < 0.28f) {
        t = T_GRASS;
        if (n4 > 0.52f && n2 > 0.36f) t = T_PINE;
        if (n2 > 0.71f) t = T_GRANITE;
        else if (n1 < 0.32f && n3 > 0.5f) t = T_DIRT;
    } else if (ss < 0.62f) {
        // the taiga: the woods go on, and the snow comes in, first in the open, then under the trees as well
        float k = (ss - 0.28f) / 0.34f;
        bool wood = n4 > 0.47f && n2 > 0.32f;
        t = wood ? T_PINE : T_GRASS;
        // snow over a good part of the ground from the start, and nearly all of it by the end
        float q = clampf((fbm(x / 26.f, y / 26.f, 9361) * 0.7f + n3 * 0.3f - 0.5f) * 3.2f + 0.5f, 0, 1);
        if (q < (0.12f + 0.95f * k) * (wood ? 0.9f : 1.1f)) t = T_SNOW;
        if (k > 0.55f && n1 > 0.66f && n3 > 0.4f) t = T_DEEP;
        if (n2 > 0.74f) t = T_GRANITE;
    } else if (ss < 0.86f) {
        t = T_SNOW;
        if (n1 > 0.58f && n3 > 0.3f) t = T_DEEP;
        if (n2 > 0.76f) t = T_GRANITE;
    } else {
        t = n1 > 0.42f ? T_DEEP : T_SNOW;
        if (n2 < 0.32f && n3 > 0.42f) t = T_ICE;
    }
    // the lakes, the river and their shores
    float wob = (n3 - 0.5f) * 0.35f;
    bool water = false;
    for (int i = 0; i < NOVLAKE; i++)
        if (ell(x, y, OVLAKE[i].x, OVLAKE[i].y, OVLAKE[i].rx, OVLAKE[i].ry) + wob < 1) { water = true; break; }
    float rd = ov_river_d(x, y), rw = 2.2f + 1.6f * n3 + (1 - s) * 1.5f;
    if (rd < rw) water = true;
    if (water) { solid = false; t = s > 0.55f ? T_ICE : T_WATER; }
    else if (rd < rw + 3 && t != T_GRANITE && s < 0.55f) t = s < 0.35f ? T_GRASS : T_SNOW;
    ovM[y][x] = solid;
    ter[y][x] = (unsigned char)t;
    tvar[y][x] = (unsigned char)(h2(x, y, 5) * 255);
}

static void ov_terrain_rows(int y0, int y1) {
    for (int y = y0; y < y1 && y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) ov_tile(x, y);
}

static void ov_terrain_finish(void) {
    static unsigned char m2[MAP_H][MAP_W];
    for (int it = 0; it < 2; it++) {
        for (int y = 0; y < MAP_H; y++)
            for (int x = 0; x < MAP_W; x++) {
                int c = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) c += !inb(x + dx, y + dy) || ovM[y + dy][x + dx];
                m2[y][x] = ter[y][x] == T_WATER || ter[y][x] == T_ICE ? 0 : c >= 5;
            }
        memcpy(ovM, m2, sizeof ovM);
    }
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            if (ovM[y][x]) wal[y][x] = W_CLIFF;
}

// a town's ground and street, once it's built: trodden snow up in the winter, dirt and road down in the valleys
static void ov_town_ground(int ti) {
    Town *t = &towns[ti];
    float s = ov_snow(t->x, t->y);
    if (s < 0.45f) return;
    for (int y = t->y - t->r - 14; y <= t->y + t->r + 10; y++)
        for (int x = t->x - t->r - 20; x <= t->x + t->r + 20; x++) {
            if (!inb(x, y) || !(tfl[y][x] & TF_TOWN) || (tfl[y][x] & TF_INSIDE)) continue;
            if (ter[y][x] == T_DIRT || ter[y][x] == T_GRASS) ter[y][x] = T_SNOW;
            else if (ter[y][x] == T_SCRUB) ter[y][x] = T_PACKED;   // the corral, trodden down
            else if (ter[y][x] == T_ROAD) ter[y][x] = T_PACKED;
        }
}

static void ov_fort(void) {
    Town *t = &towns[TN_ERMINE];
    int cx = t->x, cy = t->y;
    int x0 = cx - 18, x1 = cx + 18, y0 = cy - 13, y1 = cy + 11;
    clear_rect(x0 - 3, y0 - 3, x1 + 3, y1 + 6, T_SNOW, TF_TOWN | TF_KEEP);
    palisade(x0, y0, x1, y1, cx - 1, 3);
    for (int y = y1 - 2; y <= y1 + 6; y++) for (int x = cx - 1; x <= cx + 1; x++) { ter[y][x] = T_PACKED; tfl[y][x] |= TF_ROAD; }
    place_building(BK_MARSHAL, cx - 4, y0 + 2, TN_ERMINE, 1, true);
    place_building(BK_BARRACKS, x0 + 2, y0 + 3, TN_ERMINE, 1, true);
    place_building(BK_BARRACKS, x1 - 10, y0 + 3, TN_ERMINE, 1, true);
    place_building(BK_STORE, x0 + 3, y1 - 9, TN_ERMINE, 1, true);
    place_building(BK_DOCTOR, x1 - 9, y1 - 8, TN_ERMINE, 1, true);
    if (t->sheriff >= 0) { Building *m = &bld[t->sheriff]; put(m->doorX - 3, m->y + m->h, PR_BOARD); }
    put(cx, cy + 3, PR_FLAG);
    put(cx - 8, cy + 3, PR_HITCH); put(cx + 7, cy + 3, PR_HITCH); put(cx + 9, cy + 3, PR_TROUGH);
    put(x1 - 3, y1 - 2, PR_WOODPILE); put(x1 - 5, y1 - 2, PR_CRATE); put(x1 - 3, y1 - 4, PR_BARREL); put(x0 + 2, y1 - 1, PR_HAY); put(x0 + 4, y1 - 1, PR_WOODPILE);
    for (int i = 0; i < 2; i++) put(cx - 3 + i * 6, y1 + 1, PR_LAMP);
    add_spawn(AT_SOLDIER, cx - 2, y1 + 2, -1, TN_ERMINE, 255, 0, 0);
    add_spawn(AT_SOLDIER, cx + 2, y1 + 2, -1, TN_ERMINE, 255, 0, 0);
    for (int i = 0; i < 4; i++) add_spawn(AT_SOLDIER, cx + wri(-10, 10), cy + wri(2, 6), -1, TN_ERMINE, 255, 0, SF_WANDER);
    add_spawn(AT_MAN3, cx + 4, cy + 5, -1, TN_ERMINE, 255, 0, SF_WANDER);
    t->stableX = (short)(cx + 7); t->stableY = (short)(cy + 5);
    t->r = 27;
}

static void ov_towns(void) {
    static const int TA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK}, TB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_TAILOR, BK_GARAGE};
    static const int KA[] = {BK_SALOON, BK_STORE, BK_HOTEL, BK_SHERIFF}, KB[] = {BK_STABLE, BK_DOCTOR, BK_GUNSMITH, BK_ARMORY};
    static const int IA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK}, IB[] = {BK_GARAGE, BK_GUNSMITH, BK_DOCTOR, BK_STABLE};
    static const int WA[] = {BK_SHERIFF, BK_HOTEL, BK_BIGBANK, BK_SALOON, BK_STORE}, WB[] = {BK_GARAGE, BK_GUNSMITH, BK_DOCTOR, BK_TAILOR, BK_ARMORY, BK_STABLE};
    static const int BA[] = {BK_SALOON, BK_PAWN, BK_GUNSMITH, BK_HOTEL}, BB[] = {BK_STABLE, BK_DOCTOR, BK_ARMORY, BK_CABIN};
    static const int NA[] = {BK_SALOON, BK_STORE, BK_HOTEL, BK_SHERIFF}, NB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR, BK_TAILOR, BK_ARMORY};
    static const int SA[] = {BK_SALOON, BK_STORE, BK_SHERIFF}, SB[] = {BK_STABLE, BK_TAILOR, BK_DOCTOR};
    static const int HA[] = {BK_SHERIFF, BK_SALOON, BK_STORE, BK_BANK}, HB[] = {BK_STABLE, BK_GUNSMITH, BK_ARMORY, BK_DOCTOR};
    static const int CA[] = {BK_SALOON, BK_HOTEL, BK_STORE, BK_SHERIFF}, CB[] = {BK_STABLE, BK_GARAGE, BK_TAILOR, BK_DOCTOR};
    static const int LA[] = {BK_SHERIFF, BK_HOTEL, BK_BIGBANK, BK_SALOON, BK_STORE}, LB[] = {BK_GARAGE, BK_GUNSMITH, BK_PAWN, BK_DOCTOR, BK_ARMORY, BK_STABLE};
    static const int FA[] = {BK_SALOON, BK_PAWN, BK_STORE}, FB[] = {BK_STABLE, BK_DOCTOR, BK_GUNSMITH, BK_CABIN};
    static const int PA[] = {BK_HOTEL, BK_SALOON, BK_STORE, BK_SHERIFF}, PB[] = {BK_STABLE, BK_GUNSMITH, BK_DOCTOR};
    for (int i = NTOWN_MW; i < NTOWN; i++) townHalf[i] = 0;
    townHalf[TN_TAMARACK] = (short)rows_half(TA, 4, TB, 5, 2); townHalf[TN_KETTLE] = (short)rows_half(KA, 4, KB, 4, 2);
    townHalf[TN_IRONWOOD] = (short)rows_half(IA, 4, IB, 4, 2); townHalf[TN_WHITECAP] = (short)rows_half(WA, 5, WB, 6, 2);
    townHalf[TN_BLACKICE] = (short)rows_half(BA, 4, BB, 4, 3); townHalf[TN_NORTHSTAR] = (short)rows_half(NA, 4, NB, 5, 2);
    townHalf[TN_SNOWSHOE] = (short)rows_half(SA, 3, SB, 3, 2); townHalf[TN_HOARFROST] = (short)rows_half(HA, 4, HB, 4, 2);
    townHalf[TN_CARIBOU] = (short)rows_half(CA, 4, CB, 4, 2); townHalf[TN_LASTCHANCE] = (short)rows_half(LA, 5, LB, 6, 2);
    townHalf[TN_COLDFOOT] = (short)rows_half(FA, 3, FB, 4, 3); townHalf[TN_PTARMIGAN] = (short)rows_half(PA, 4, PB, 3, 2);
    gen_town(TN_TAMARACK, TA, 4, TB, 5, 0, 2);
    gen_town(TN_KETTLE, KA, 4, KB, 4, 0, 2);
    gen_town(TN_IRONWOOD, IA, 4, IB, 4, 1, 2);
    gen_town(TN_WHITECAP, WA, 5, WB, 6, 2, 2);
    gen_town(TN_BLACKICE, BA, 4, BB, 4, 1, 3);
    gen_town(TN_NORTHSTAR, NA, 4, NB, 5, 1, 2);
    gen_town(TN_SNOWSHOE, SA, 3, SB, 3, 0, 2);
    gen_town(TN_HOARFROST, HA, 4, HB, 4, 1, 2);
    gen_town(TN_CARIBOU, CA, 4, CB, 4, 2, 2);
    gen_town(TN_LASTCHANCE, LA, 5, LB, 6, 0, 2);
    gen_town(TN_COLDFOOT, FA, 3, FB, 4, 1, 3);
    gen_town(TN_PTARMIGAN, PA, 4, PB, 3, 2, 2);
    ov_fort();
    for (int i = NTOWN_MW; i < NTOWN; i++) ov_town_ground(i);
    {   // Whitecap's church
        Town *t = &towns[TN_WHITECAP];
        int x = t->x - 6, y = t->y - 30;
        if (rect_free(x, y, 9, 11, 1)) place_building(BK_CHURCH, x, y, TN_WHITECAP, 2, false);
    }
}

// a road that runs through the winter is trodden snow, not dirt
static void ov_road_snow(void) {
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            if (ter[y][x] == T_ROAD && ov_snow(x, y) > 0.45f) ter[y][x] = T_PACKED;
}

static void ov_roads(void) {
    for (int r = 0; r < NOVROAD; r++) {
        int n = ov_road_n(r);
        Vector2 prev = {0, 0};
        for (int k = 0; k + 1 < n; k++) {
            Vector2 a = ov_wp(OVROAD[r][k]), b = ov_wp(OVROAD[r][k + 1]);
            if (OVROAD[r][k][0] < 0) a = town_door(OVROAD[r][k][1], b);
            else if (k) a = prev;
            if (OVROAD[r][k + 1][0] < 0) b = town_door(OVROAD[r][k + 1][1], a);
            carve(a, b, 1, 7000 + r * 16 + k, true);
            prev = b;
        }
    }
}

// the way through: a passage cut into the mountains along the map's edge, and the portal at the end of it
static void ov_tunnel_mouth(int tx, int ty0, int ty1, int portalY, int kind, int dir) {
    for (int y = ty0; y != ty1 + dir; y += dir)
        for (int x = tx - 2; x <= tx + 2; x++) {
            if (!inb(x, y)) continue;
            bool side = abs(x - tx) == 2;
            obj[y][x] = 0; dec[y][x] = 0;
            tfl[y][x] |= TF_KEEP;
            if (side) { wal[y][x] = W_CLIFF; continue; }
            wal[y][x] = 0;
            ter[y][x] = worldCountry && ov_snow(x, y) > 0.45f ? T_PACKED : T_ROAD;
            tfl[y][x] |= TF_ROAD;
        }
    // the rock behind the portal
    for (int y = portalY - 1; y >= 0 && y > portalY - 4; y--)
        for (int x = tx - 2; x <= tx + 2; x++) if (inb(x, y)) { wal[y][x] = W_CLIFF; obj[y][x] = 0; }
    put(tx - 1, portalY, kind);
}

// Overland's end: the portal stands in the mountains on the south edge, with a cut down to it from open country
static void ov_tunnel(void) {
    int y0 = MAP_H - 4;   // the last row you can stand on: step in here and you're through
    for (int y = y0 + 1; y < MAP_H; y++) for (int x = OV_TUN_X - 2; x <= OV_TUN_X + 2; x++) { wal[y][x] = W_CLIFF; obj[y][x] = 0; }
    // the cut through the edge mountains, from the portal up to open country
    int top = y0 - 4;
    while (top > y0 - 70 && (wal[top][OV_TUN_X] || wal[top][OV_TUN_X - 1] || wal[top][OV_TUN_X + 1])) top--;
    for (int y = top - 3; y <= y0; y++)
        for (int x = OV_TUN_X - 2; x <= OV_TUN_X + 2; x++) {
            if (!inb(x, y)) continue;
            obj[y][x] = 0; dec[y][x] = 0;
            tfl[y][x] |= TF_KEEP;
            if (abs(x - OV_TUN_X) == 2 && y > top) { wal[y][x] = W_CLIFF; continue; }
            wal[y][x] = 0; ter[y][x] = T_ROAD; tfl[y][x] |= TF_ROAD;
        }
    for (int x = OV_TUN_X - 1; x <= OV_TUN_X + 1; x++) { wal[y0 + 1][x] = 0; ter[y0 + 1][x] = T_ROAD; }
    put(OV_TUN_X - 1, y0 + 1, PR_TUNNELN);
    put(OV_TUN_X + 3, top - 2, PR_SIGNPOST);
}

static void ov_pois(void) {
    for (int i = 0; i < NOVPOI && npoi < MAX_POI; i++) {
        Poi *p = &pois[npoi];
        *p = (Poi){OVPOI[i].name, OVPOI[i].x, OVPOI[i].y, OVPOI[i].kind, OVPOI[i].tier, OVPOI[i].story, false, -100, OVPOI[i].x, OVPOI[i].y};
        int pi = npoi++;
        float s = ov_snow(p->x, p->y);
        int cx = p->x, cy = p->y;
        build_poi(p, pi, 600 + i);
        // dress it for the cold
        if (s > 0.4f) {
            for (int y = cy - 16; y <= cy + 16; y++)
                for (int x = cx - 18; x <= cx + 18; x++) {
                    if (!inb(x, y) || !(tfl[y][x] & TF_KEEP) || bldAt[y][x] || wal[y][x]) continue;
                    if (ter[y][x] == T_DIRT || ter[y][x] == T_SCRUB || ter[y][x] == T_GRASS) ter[y][x] = T_SNOW;
                    if (ter[y][x] == T_ROCK) ter[y][x] = T_GRANITE;
                    if (obj[y][x] == PR_DEADTREE || obj[y][x] == PR_MESQUITE || obj[y][x] == PR_YUCCA || obj[y][x] == PR_PALM) obj[y][x] = PR_SNOWSPRUCE;
                    if (obj[y][x] == PR_SHRUB3 || obj[y][x] == PR_SHRUB1) obj[y][x] = PR_SNOWBUSH;
                }
            if (p->kind == PO_CAMP || p->kind == PO_BIGCAMP) { put(cx + 7, cy - 4, PR_WOODPILE); if (s > 0.75f) put(cx - 9, cy - 6, PR_IGLOO); }
            if (p->kind == PO_REST) put(cx + 4, cy + 3, PR_WOODPILE);
        } else {
            for (int y = cy - 16; y <= cy + 16; y++)
                for (int x = cx - 18; x <= cx + 18; x++) {
                    if (!inb(x, y) || !(tfl[y][x] & TF_KEEP) || bldAt[y][x]) continue;
                    if (ter[y][x] == T_SCRUB) ter[y][x] = T_GRASS;
                    if (ter[y][x] == T_ROCK) ter[y][x] = T_GRANITE;
                    if (obj[y][x] == PR_MESQUITE || obj[y][x] == PR_YUCCA || obj[y][x] == PR_PALM) obj[y][x] = PR_BIRCH;
                }
        }
        // the ice camp: fishing holes cut in the lake
        if (!strcmp(p->name, "Frost Lake Ice Camp"))
            for (int k = 0; k < 5; k++) { int x = cx - 8 + k * 4, y = cy - 18 - (k & 1) * 3; if (inb(x, y) && ter[y][x] == T_ICE && !obj[y][x]) put(x, y, PR_FISHHOLE); }
    }
}

// trees, rocks, drifts and the rest, by how deep in the winter it lies
static void ov_scatter(void) {
    for (int y = 3; y < MAP_H - 3; y++)
        for (int x = 3; x < MAP_W - 3; x++) {
            if (wal[y][x] || obj[y][x] || (tfl[y][x] & (TF_KEEP | TF_ROAD | TF_RAIL | TF_INSIDE)) || bldAt[y][x]) continue;
            int t = ter[y][x];
            float s = ov_snow(x, y);
            float r = h2(x + 1311, y + 733, 111), r2 = h2(x + 1311, y + 733, 222);
            float dens = 0.35f + 1.5f * vnoise(x / 13.f, y / 13.f, 1403);
            if (tfl[y][x] & TF_TOWN) dens *= 0.12f;
            r /= dens;
            bool snowy = s > 0.5f || t == T_SNOW || t == T_DEEP;
            int pine = snowy ? PR_SNOWPINE : PR_PINE, spruce = snowy ? PR_SNOWSPRUCE : PR_SPRUCE;
            int k = 0, d = 0;
            float wood = fbm(x / 70.f, y / 70.f, 9371);
            if ((t == T_SNOW || t == T_DEEP) && wood > 0.5f && s < 0.9f) {   // the snowbound woods
                float f = (wood - 0.5f) * 8;
                if (r < 0.06f * f) k = PR_SNOWPINE; else if (r < 0.1f * f) k = PR_SNOWSPRUCE; else if (r < 0.105f * f) k = PR_SNOWBUSH;
                if (k) { put(x, y, k); continue; }
            }
            switch (t) {
            case T_GRASS:
                if (r < 0.010f) k = pine; else if (r < 0.016f) k = PR_BIRCH; else if (r < 0.020f) k = spruce; else if (r < 0.034f) k = PR_BUSH;
                else if (r < 0.038f) k = PR_ROCK2; else if (r < 0.046f) k = PR_SHRUB3; else if (r < 0.047f) k = PR_LOG;
                else if (r2 < 0.06f) d = 1 + (r2 < 0.02f ? DC_FLOWER : DC_TUFT1);
                break;
            case T_PINE:
                if (r < 0.085f) k = pine; else if (r < 0.15f) k = spruce; else if (r < 0.162f) k = PR_BIRCH; else if (r < 0.172f) k = snowy ? PR_SNOWBUSH : PR_BUSH;
                else if (r < 0.176f) k = PR_LOG; else if (r < 0.179f) k = PR_STUMP; else if (r < 0.182f) k = PR_ROCK1;
                else if (r2 < 0.05f) d = 1 + DC_TWIG;
                break;
            case T_DIRT: if (r < 0.004f) k = PR_ROCK2; else if (r < 0.007f) k = PR_STUMP; break;
            case T_GRANITE:
                if (r < 0.012f) k = snowy ? PR_SNOWROCK : PR_ROCK1; else if (r < 0.02f) k = PR_ROCK3; else if (r < 0.026f) k = snowy ? PR_SNOWROCK : PR_BIGROCK;
                else if (r < 0.03f) k = spruce;
                break;
            case T_SNOW:
                if (r < 0.026f) k = PR_SNOWPINE; else if (r < 0.044f) k = PR_SNOWSPRUCE; else if (r < 0.052f) k = PR_SNOWBUSH; else if (r < 0.058f) k = PR_SNOWROCK;
                else if (r < 0.064f) k = PR_DRIFT; else if (r < 0.066f) k = PR_LOG; else if (r < 0.0675f) k = PR_DEADTREE;
                break;
            case T_DEEP:
                if (r < 0.006f) k = PR_SNOWSPRUCE; else if (r < 0.016f) k = PR_DRIFT; else if (r < 0.019f) k = PR_SNOWROCK; else if (r < 0.0205f && s > 0.75f) k = PR_ICESPIKE;
                break;
            case T_ICE: if (r < 0.004f && s > 0.75f) k = PR_ICESPIKE; break;
            }
            if (k == PR_BIGROCK && (!tile_free(x + 1, y) || !tile_free(x, y - 1) || !tile_free(x + 1, y - 1) || (tfl[y][x + 1] & (TF_ROAD | TF_KEEP)))) k = PR_ROCK1;
            if (k) put(x, y, k);
            else if (d) dec[y][x] = (unsigned char)d;
        }
    // a snowman in every snowy town, for luck
    for (int i = NTOWN_MW; i < NTOWN; i++) {
        Town *tw = &towns[i];
        if (ov_snow(tw->x, tw->y) < 0.4f) continue;
        for (int k = 0; k < 30; k++) {
            int x = tw->x + (int)((h2(i, k, 77) - 0.5f) * tw->r * 1.6f), y = tw->y + 6 + (int)(h2(i, k, 78) * 6);
            if (tile_free(x, y) && !(tfl[y][x] & (TF_ROAD | TF_INSIDE)) && !bldAt[y - 1][x]) { put(x, y, PR_SNOWMAN); break; }
        }
    }
}

// Meerwood's end of the tunnel: up the mountains north of Timberline. Laid down after everything else, without a throw
// of the world's dice, so the rest of Meerwood stays just as it was.
static void mw_tunnel(void) {
    int y0 = 4;
    int bot = 8;
    while (bot < 120 && (wal[bot][MW_TUN_X] || wal[bot][MW_TUN_X - 1] || wal[bot][MW_TUN_X + 1])) bot++;
    ov_tunnel_mouth(MW_TUN_X, bot + 3, y0, y0, PR_TUNNEL, -1);
    put(MW_TUN_X + 3, bot + 2, PR_SIGNPOST);
    // the road up from Timberline
    Vector2 foot = {(float)MW_TUN_X, bot + 4.f};
    Vector2 door = town_door(TN_TIMBER, foot);
    carve(door, foot, 1, 7771, false);
    // and a post where it leaves town, so you know which road
    for (int r = 3; r < 9; r++) {
        int sx = (int)door.x - r, sy = (int)door.y - r;
        if (sx > 0 && sy > 0 && !wal[sy][sx] && !obj[sy][sx] && !bldAt[sy][sx] && ter[sy][sx] != T_ROAD && ter[sy][sx] != T_WATER) { put(sx, sy, PR_SIGNPOST); break; }
    }
}

Vector2 tunnel_exit(int country) {
    return country ? (Vector2){OV_TUN_X * TILE + 8.f, (MAP_H - 10) * TILE + 8.f} : (Vector2){MW_TUN_X * TILE + 8.f, 9 * TILE + 8.f};
}
// the dark of the portal itself: walk in there and you're on your way
bool tunnel_at(Vector2 p) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    if (worldCountry) return abs(tx - OV_TUN_X) <= 1 && ty >= MAP_H - 4;
    return abs(tx - MW_TUN_X) <= 1 && ty <= 5;
}
Vector2 tunnel_mouth_pos(void) { return worldCountry ? (Vector2){OV_TUN_X * TILE + 8.f, (MAP_H - 4) * TILE} : (Vector2){MW_TUN_X * TILE + 8.f, 5 * TILE}; }

static int ov_region(Vector2 p) {
    int best = 0;
    float bd = 1e9f;
    for (int i = 0; i < NOVREG; i++) {
        float d = hypotf(p.x / TILE - OVREG[i].x, p.y / TILE - OVREG[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static float ov_gen_step(const char **next) {
    static const char *LBL[] = {"Crossing under the mountains", "Laying down the snow", "Freezing the lakes", "Raising the towns", "Breaking the trail",
                                "Pitching the camps", "Planting the pines", "Shading the mountains", "Drawing the map", "Saddling up"};
    switch (wgStage) {
    case 0:
        ws = 0x0E71A4D5u;
        memset(wal, 0, sizeof wal); memset(obj, 0, sizeof obj); memset(ost, 0, sizeof ost); memset(dec, 0, sizeof dec);
        memset(tfl, 0, sizeof tfl); memset(bldAt, 0, sizeof bldAt);
        nbld = 0; npoi = 0; nspawn = 0; nrpts = 0; nRoadSeg = 0; coachPathN[0] = coachPathN[1] = 0;
        memset(townHalf, 0, sizeof townHalf); memset(townRowA, 0, sizeof townRowA); memset(townDoor, 0, sizeof townDoor);
        for (int i = 0; i < NTOWN; i++) { towns[i].sheriff = towns[i].bank = -1; towns[i].found = false; towns[i].alarmT = 0; }
        roostGateX = roostGateY = -100;
        ov_snow_build();
        ov_bias_build();
        if (next) *next = LBL[1];
        wgStage = 1;
        return 0.02f;
    case 1:
        ov_terrain_rows(wgRow, wgRow + WG_BAND);
        wgRow += WG_BAND;
        if (next) *next = LBL[1];
        if (wgRow < MAP_H) return 0.02f + 0.6f * wgRow / MAP_H;
        wgStage = 2;
        if (next) *next = LBL[2];
        return 0.62f;
    case 2: ov_terrain_finish(); wgStage = 3; if (next) *next = LBL[3]; return 0.66f;
    case 3: ov_towns(); wgStage = 4; if (next) *next = LBL[4]; return 0.69f;
    case 4: ov_roads(); ov_tunnel(); ov_road_snow(); wgStage = 5; if (next) *next = LBL[5]; return 0.72f;
    case 5: ov_pois(); wgStage = 6; if (next) *next = LBL[6]; return 0.74f;
    case 6: ov_scatter(); road_routes(); worldReady = true; wgStage = 7; if (next) *next = LBL[6]; return 0.78f;
    case 7: resources_place(); wgStage = 8; if (next) *next = LBL[7]; return 0.84f;
    case 8: relief_build(); wgStage = 9; if (next) *next = LBL[8]; return 0.9f;
    case 9: gen_map_texture(); wgStage = 10; if (next) *next = LBL[9]; return 1;
    default: if (next) *next = LBL[9]; return 1;
    }
}

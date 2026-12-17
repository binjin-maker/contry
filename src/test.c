#include "game.h"

extern Vector2 testMove;
Vector2 testAimW;
bool testAimOn;
void ui_test_pick(int i);
void ui_test_list(void);
void ui_test_pick_name(const char *s);

static unsigned char tk[400], tm[3];
bool testMouseVOn;
Vector2 testMouseV;
bool testPlowAuto;
bool kdown(int k) { return IsKeyDown(k) || (k >= 0 && k < 400 && tk[k]); }
bool kpress(int k) { return IsKeyPressed(k) || (k >= 0 && k < 400 && (tk[k] & 2)); }
bool mdown(int b) { return IsMouseButtonDown(b) || (b >= 0 && b < 3 && tm[b]); }
bool mpress(int b) { return IsMouseButtonPressed(b) || (b >= 0 && b < 3 && (tm[b] & 2)); }
static char tType[32];
int kchar(void) {
    int k = GetCharPressed();
    if (k > 0) return k;
    if (tType[0]) { k = tType[0]; memmove(tType, tType + 1, strlen(tType)); return k; }
    return 0;
}
static int tTrack = -1, tBal = 0;
static int navN, navId[64];
static Vector2 navFrom[64];
static float navBest[64];
static float balHist[16];
void test_input_end(void) {
    if (tBal) {
        memmove(balHist + 1, balHist, sizeof(float) * 15);
        balHist[0] = P.balPush;
        float seen = balHist[tBal > 15 ? 15 : tBal];
        tk[KEY_A] = P.horse >= 0 && horses[P.horse].spook > 0 && seen < 0 ? 1 : 0;
        tk[KEY_D] = P.horse >= 0 && horses[P.horse].spook > 0 && seen > 0 ? 1 : 0;
    }
    for (int k = 0; k < navN; k++) if (act[navId[k]].on) navBest[k] = fminf(navBest[k], vdist(act[navId[k]].pos, P.pos));
    if (tTrack >= 0) { if (act[tTrack].on) { testAimOn = true; testAimW = (Vector2){act[tTrack].pos.x, act[tTrack].pos.y - 6}; } else tTrack = -1; }
    for (int i = 0; i < 400; i++) tk[i] = (tk[i] & 4) ? 0 : (tk[i] & 1);
    for (int i = 0; i < 3; i++) tm[i] = (tm[i] & 4) ? 0 : (tm[i] & 1);
}
static int key_code(const char *n) {
    static const struct { const char *n; int k; } K[] = {{"SPACE", KEY_SPACE}, {"ESC", KEY_ESCAPE}, {"ENTER", KEY_ENTER}, {"TAB", KEY_TAB}, {"SHIFT", KEY_LEFT_SHIFT}, {"UP", KEY_UP}, {"DOWN", KEY_DOWN}, {"LEFT", KEY_LEFT}, {"RIGHT", KEY_RIGHT}, {"F1", KEY_F1}};
    if (n[0] && !n[1]) return n[0];
    for (int i = 0; i < (int)(sizeof K / sizeof K[0]); i++) if (!strcmp(n, K[i].n)) return K[i].k;
    return 0;
}

void actors_clear_far(void) {
    for (int i = 0; i < MAX_ACT; i++) {
        bool keep = i == P.carry;
        for (int k = 0; k < TR_CAP; k++) keep |= TRL.cap[k] == i;   // the men tied on your cart ride along
        if (act[i].on && !keep) act[i].on = false;
    }
    for (int i = 0; i < MAX_HORSE; i++) if (horses[i].on && i != P.myHorse) horses[i].on = false;
    for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && i != P.myVeh && veh[i].kind != VK_COACH) veh[i].on = false;
    for (int i = 0; i < nspawn; i++) spawns[i].actor = -1;
    for (int i = 0; i < MAX_BOUNTY; i++) bounties[i].actor = -1;
    memset(bul, 0, sizeof bul);
    ai_reset();
    G.heat = 0;
}

void test_cmd(const char *c) {
    float a = 0, b = 0;
    int n = 0, t = town_at(P.pos);
    char kn[16];
    if (sscanf(c, "key:%15s", kn) == 1) { int k = key_code(kn); if (k) tk[k] = 6; }
    else if (sscanf(c, "hold:%15s", kn) == 1) { int k = key_code(kn); if (k) tk[k] = 3; }
    else if (sscanf(c, "rel:%15s", kn) == 1) { int k = key_code(kn); if (k) tk[k] = 0; }
    else if (sscanf(c, "type:%15s", kn) == 1) snprintf(tType, sizeof tType, "%s", kn);
    else if (!strcmp(c, "click")) tm[0] = 6;
    else if (!strcmp(c, "lmb")) tm[0] = 3;
    else if (!strcmp(c, "nolmb")) tm[0] = 0;
    else if (!strcmp(c, "rclick")) tm[1] = 6;
    else if (sscanf(c, "mousev:%f,%f", &a, &b) == 2) { testMouseVOn = true; testMouseV = (Vector2){a, b}; }
    else if (!strcmp(c, "mlines")) fprintf(stderr, "MLINES %d hover %d busy %d\n", mapline_count(), mapline_hover(), mapline_busy());
    else if (!strcmp(c, "rmb")) tm[1] = 3;
    else if (!strcmp(c, "normb")) tm[1] = 0;
    else if (sscanf(c, "aim:%f,%f", &a, &b) == 2) { testAimOn = true; testAimW = (Vector2){a * TILE + 8, b * TILE + 8}; }
    else if (!strcmp(c, "noaim")) { testAimOn = false; tTrack = -1; }
    else if (!strcmp(c, "trackfoe")) {
        float bd = 500; tTrack = -1;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].alive && actor_hostile(&act[i]) && act[i].state != AS_TIED && act[i].state != AS_DOWN && vdist(act[i].pos, P.pos) < bd) { bd = vdist(act[i].pos, P.pos); tTrack = i; }
        fprintf(stderr, "TRACKFOE %d %s d %.0f\n", tTrack, tTrack >= 0 ? ADEF[act[tTrack].type].name : "-", bd);
    }
    else if (!strcmp(c, "gofoe")) { if (tTrack >= 0) { P.pos = find_free((Vector2){act[tTrack].pos.x - 60, act[tTrack].pos.y + 4}, 40); update_camera(0, true); } }
    else if (!strcmp(c, "tofoe")) { if (tTrack >= 0) { P.pos = (Vector2){act[tTrack].pos.x - 11, act[tTrack].pos.y + 2}; } }
    else if (!strncmp(c, "track", 5)) {
        int want = c[5] == ':' ? atoi(c + 6) : -1;
        float bd = 400; tTrack = -1;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *q = &act[i];
            if (!q->on || !q->alive || q->state == AS_TIED) continue;
            if (want >= 0 ? q->role != want : (q->faction != FA_CIV || q->role != RO_NONE || q->type == AT_COW)) continue;
            float d = vdist(q->pos, P.pos);
            if (d < bd && line_clear((Vector2){P.pos.x, P.pos.y - 6}, (Vector2){q->pos.x, q->pos.y - 6})) { bd = d; tTrack = i; }
        }
        if (tTrack >= 0) fprintf(stderr, "TRACK %d %s d %.0f cash %d\n", tTrack, ADEF[act[tTrack].type].name, bd, act[tTrack].cash);
        else fprintf(stderr, "TRACK none\n");
    }
    else if (sscanf(c, "money:%d", &n) == 1) P.money = n;
    else if (sscanf(c, "clock:%f", &a) == 1) { G.day = floorf(G.day) + a / 24.f; G.clock = a; }
    else if (sscanf(c, "dayset:%f", &a) == 1) { G.day = a; G.clock = fmodf(a, 1) * 24; }
    else if (sscanf(c, "move:%f,%f", &a, &b) == 2) testMove = (Vector2){a, b};
    else if (sscanf(c, "tp:%f,%f", &a, &b) == 2) { P.pos = (Vector2){a * TILE + 8, b * TILE + 8}; if (P.horse >= 0) horses[P.horse].pos = P.pos; if (P.veh >= 0) veh[P.veh].pos = P.pos; update_camera(0, true); spawnNow = true; }
    else if (!strcmp(c, "fire")) testFire = true;
    else if (!strcmp(c, "nofire")) testFire = false;
    else if (sscanf(c, "slot:%d", &n) == 1) P.wcur = n;
    else if (sscanf(c, "ui:%d", &n) == 1) {
        for (int i = 0; i < nbld; i++) if (bld[i].town == t && bld[i].role == n) { ui_open(n, i); break; }
    }
    else if (!strcmp(c, "board")) { G.uiTown = t; ui_open(-1, -1); }
    else if (!strcmp(c, "rest")) ui_open(-2, -1);
    else if (!strcmp(c, "map")) { G.ui = UI_MAP; bigmap_open(); }
    else if (!strncmp(c, "mapz:", 5)) { float z = 1, x = -1, y = -1; sscanf(c + 5, "%f,%f,%f", &z, &x, &y); bigmap_test(z, x, y); }
    else if (!strcmp(c, "pause")) G.paused = true;
    else if (!strcmp(c, "dev")) G.devOpen = 1;
    else if (!strcmp(c, "die")) { G.devGod = 0; P.invT = 0; damage_player(999, P.pos); }
    else if (sscanf(c, "heat:%d", &n) == 1) { G.heat = n; G.bounty += 120; G.seenT = 0; G.lawSpawnT = 0; }
    else if (!strcmp(c, "dlg")) { if (G.ui == UI_DIALOG) { G.dlgI++; if (G.dlgI >= G.dlgN) { void (*f)(void) = G.dlgDone; G.dlgDone = NULL; G.ui = UI_NONE; if (f) f(); } } }
    else if (!strcmp(c, "close")) ui_close();
    else if (sscanf(c, "pick:%d", &n) == 1) ui_test_pick(n);
    else if (!strcmp(c, "borders")) { extern void borders_debug(void); borders_debug(); }
    else if (!strcmp(c, "gates")) {
        // the North should only be reachable up the canyon or through Goldmine Pass, the Back Country only through its passes
        static unsigned char seen[MAP_H][MAP_W];
        static int qx[MAP_W * MAP_H], qy[MAP_W * MAP_H];
        for (int mode = 0; mode < 9; mode++) {
            memset(seen, 0, sizeof seen);
            int qh = 0, qt = 0, sx = towns[0].x, sy = towns[0].y + 1;
            seen[sy][sx] = 1; qx[qt] = sx; qy[qt++] = sy;
            while (qh < qt) {
                int x = qx[qh], y = qy[qh++];
                static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
                for (int k = 0; k < 4; k++) {
                    int nx = x + DX[k], ny = y + DY[k];
                    if (nx < 1 || ny < 1 || nx >= MAP_W - 1 || ny >= MAP_H - 1 || seen[ny][nx] || !nav_pass(nx, ny)) continue;
                    int z = zone_of(nx, ny);
                    bool cave = ter[ny][nx] == T_CAVE;
                    if ((mode == 1 || mode == 3) && cave) continue;
                    if ((mode == 2 || mode == 3) && z == Z_BAND && !cave && fabsf(nx - canyon_cx(ny)) < 200) continue;
                    if (mode == 4 && nx >= WEST_X - 12 && nx <= WEST_X + 12) continue;
                    // the canyon from the North only through the Kaibab Caverns; from the West only through the Back Country
                    if ((mode == 5 || mode == 6) && z == Z_BACK) continue;
                    if (mode == 6 && cave) continue;
                    if (mode == 7 && nx >= 1000 && nx <= 1062 && ny >= 1290 && ny <= 1370) continue;
                    // no Back Country and no Kaibab Caverns: nothing else may lead into the canyon
                    if (mode == 8 && (z == Z_BACK || (cave && nx < 520 && ny < 600))) continue;
                    seen[ny][nx] = 1; qx[qt] = nx; qy[qt++] = ny;
                }
            }
            static const char *MN[9] = {"all open", "no caves", "no canyon", "neither", "BC seam", "no BC", "no BC/cave", "no dune gap", "no BC/Kaibab"};
            fprintf(stderr, "GATES %-9s:", MN[mode]);
            for (int i = 0; i < NTOWN; i++) fprintf(stderr, " %s=%d", towns[i].name, seen[towns[i].y + 1][towns[i].x]);
            fprintf(stderr, "\n");
        }
    }
    else if (!strcmp(c, "railbld")) {
        // buildings and rock that a passing train would run through: a car is about two tiles across
        static short hitB[MAX_BLD];
        memset(hitB, 0, sizeof hitB);
        int rock = 0;
        for (int L = 0; L < NRL; L++)
            for (int i = 1; i < rlN[L]; i += 2) {
                Vector2 a = rlPt[L][i - 1], b = rlPt[L][i];
                Vector2 t = Vector2Normalize(Vector2Subtract(b, a)), n = {-t.y, t.x};
                for (int o = -18; o <= 18; o += 6) {
                    Vector2 q = Vector2Add(b, Vector2Scale(n, (float)o));
                    int x = (int)floorf(q.x / TILE), y = (int)floorf(q.y / TILE);
                    if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) continue;
                    if (bldAt[y][x]) { int bi = bldAt[y][x] - 1; if (!hitB[bi]++) fprintf(stderr, "RAILBLD line %d sample %d tile %d,%d hits building %d kind %d town %d at %d,%d size %dx%d\n", L, i, x, y, bi, bld[bi].kind, bld[bi].town, bld[bi].x, bld[bi].y, bld[bi].w, bld[bi].h); }
                    else if (wal[y][x] && abs(o) <= 12) { if (rock < 20) fprintf(stderr, "RAILBLD line %d sample %d tile %d,%d runs through wall %d\n", L, i, x, y, wal[y][x]); rock++; }
                }
            }
        // and by the pictures: a building's roof stands a few tiles above its footprint
        for (int bi = 0; bi < nbld; bi++) {
            Building *bb = &bld[bi];
            float x0 = bb->x * TILE - 26.f, x1 = (bb->x + bb->w) * TILE + 26.f, y0 = (bb->y - 2) * TILE - 10.f, y1 = (bb->y + bb->h) * TILE + 30.f;
            for (int L = 0; L < NRL; L++) {
                int hit = -1;
                for (int i = 0; i < rlN[L] && hit < 0; i += 3) { Vector2 q = rlPt[L][i]; if (q.x > x0 && q.x < x1 && q.y > y0 && q.y < y1) hit = i; }
                if (hit >= 0) fprintf(stderr, "RAILVIS line %d sample %d at %.0f,%.0f passes building %d kind %d town %d (%s) at %d,%d size %dx%d\n", L, hit, rlPt[L][hit].x / TILE, rlPt[L][hit].y / TILE, bi, bb->kind, bb->town, bb->town < NTOWN ? towns[bb->town].name : "-", bb->x, bb->y, bb->w, bb->h);
            }
        }
        for (int pi = 0; pi < npoi; pi++) {
            float bd = 1e9f; int bl = -1;
            for (int L = 0; L < NRL; L++) for (int i = 0; i < rlN[L]; i += 4) { float d = hypotf(rlPt[L][i].x / TILE - pois[pi].x, rlPt[L][i].y / TILE - pois[pi].y); if (d < bd) { bd = d; bl = L; } }
            if (bd < 18) fprintf(stderr, "RAILPOI '%s' kind %d at %d,%d is %.1f tiles from line %d\n", pois[pi].name, pois[pi].kind, pois[pi].x, pois[pi].y, bd, bl);
        }
        fprintf(stderr, "RAILBLD done, %d wall tiles under the cars\n", rock);
    }
    else if (!strcmp(c, "reach")) {
        // which places can a man on foot get to from the main street of Dry Gulch?
        static unsigned char seen[MAP_H][MAP_W];
        static int qx[MAP_W * MAP_H], qy[MAP_W * MAP_H];
        memset(seen, 0, sizeof seen);
        int qh = 0, qt = 0, sx = towns[0].x, sy = towns[0].y + 1;
        seen[sy][sx] = 1; qx[qt] = sx; qy[qt++] = sy;
        while (qh < qt) {
            int x = qx[qh], y = qy[qh++];
            static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; k++) {
                int nx = x + DX[k], ny = y + DY[k];
                if (nx < 1 || ny < 1 || nx >= MAP_W - 1 || ny >= MAP_H - 1 || seen[ny][nx] || !nav_pass(nx, ny)) continue;
                seen[ny][nx] = 1; qx[qt] = nx; qy[qt++] = ny;
            }
        }
        int open = 0; for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) open += nav_pass(x, y) && !seen[y][x];
        fprintf(stderr, "REACH %d tiles reached, %d open tiles cut off\n", qt, open);
        {
            // the biggest pockets nobody can walk into
            static unsigned char lab[MAP_H][MAP_W];
            memset(lab, 0, sizeof lab);
            int top[8][6] = {{0}};
            for (int y0 = 1; y0 < MAP_H - 1; y0++) for (int x0 = 1; x0 < MAP_W - 1; x0++) {
                if (seen[y0][x0] || lab[y0][x0] || !nav_pass(x0, y0)) continue;
                int h = 0, tl = 0, n = 0, bx0 = x0, by0 = y0, bx1 = x0, by1 = y0;
                lab[y0][x0] = 1; qx[tl] = x0; qy[tl++] = y0;
                while (h < tl) {
                    int x = qx[h], y = qy[h++]; n++;
                    bx0 = x < bx0 ? x : bx0; bx1 = x > bx1 ? x : bx1; by0 = y < by0 ? y : by0; by1 = y > by1 ? y : by1;
                    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
                    for (int k = 0; k < 4; k++) {
                        int nx = x + DX[k], ny = y + DY[k];
                        if (nx < 1 || ny < 1 || nx >= MAP_W - 1 || ny >= MAP_H - 1 || seen[ny][nx] || lab[ny][nx] || !nav_pass(nx, ny)) continue;
                        lab[ny][nx] = 1; qx[tl] = nx; qy[tl++] = ny;
                    }
                }
                for (int k = 0; k < 8; k++) if (n > top[k][0]) {
                    for (int j = 7; j > k; j--) memcpy(top[j], top[j - 1], sizeof top[0]);
                    top[k][0] = n; top[k][1] = bx0; top[k][2] = by0; top[k][3] = bx1; top[k][4] = by1; top[k][5] = zone_of(x0, y0);
                    break;
                }
            }
            for (int k = 0; k < 8 && top[k][0]; k++) fprintf(stderr, "REACH pocket %d tiles x %d-%d y %d-%d zone %d\n", top[k][0], top[k][1], top[k][3], top[k][2], top[k][4], top[k][5]);
        }
        for (int i = 0; i < npoi; i++) {
            int got = 0, tot = 0;
            for (int dy = -4; dy <= 4; dy++) for (int dx = -4; dx <= 4; dx++) { int x = pois[i].x + dx, y = pois[i].y + dy; if (x < 1 || y < 1 || x >= MAP_W - 1 || y >= MAP_H - 1 || !nav_pass(x, y)) continue; tot++; got += seen[y][x]; }
            if (got < tot) fprintf(stderr, "REACH poi %d '%s' kind %d at %d,%d: %d of %d open tiles near it reached\n", i, pois[i].name, pois[i].kind, pois[i].x, pois[i].y, got, tot);
        }
        int badSp = 0;
        for (int i = 0; i < nspawn; i++) { int x = spawns[i].tx, y = spawns[i].ty; if (x > 0 && y > 0 && x < MAP_W && y < MAP_H && nav_pass(x, y) && !seen[y][x]) { badSp++; if (badSp <= 30) fprintf(stderr, "REACH spawn %d type %s at %d,%d poi %d town %d bld %d cut off\n", i, ADEF[spawns[i].type].name, x, y, spawns[i].poi, spawns[i].town, spawns[i].bld); } }
        int badB = 0;
        for (int i = 0; i < nbld; i++) { int x = bld[i].doorX, y = bld[i].y + bld[i].h; if (x >= 0 && !seen[y][x] && !seen[y - 1][x]) { badB++; fprintf(stderr, "REACH building %d kind %d town %d door at %d,%d cut off\n", i, bld[i].kind, bld[i].town, x, y); } }
        int badL = 0;
        for (int y = 1; y < MAP_H - 1; y++) for (int x = 1; x < MAP_W - 1; x++) {
            int o = obj[y][x];
            if (o != PR_STRONGBOX && o != PR_SAFE && o != PR_CAMPFIRE && o != PR_CHEST && !(o >= PR_ORE_COAL && o <= PR_ORE_GOLD)) continue;
            if (seen[y][x + 1] || seen[y][x - 1] || seen[y + 1][x] || seen[y - 1][x]) continue;
            badL++; if (badL <= 40) fprintf(stderr, "REACH prop %d at %d,%d cut off\n", o, x, y);
        }
        fprintf(stderr, "REACH totals: spawns %d buildings %d props %d\n", badSp, badB, badL);
    }
    else if (!strncmp(c, "boom:", 5)) { int dx = 0, dy = 0; sscanf(c + 5, "%d,%d", &dx, &dy); explode((Vector2){P.pos.x + dx, P.pos.y + dy}, 48, 130, true); }
    else if (!strcmp(c, "tpgate")) { P.pos = (Vector2){(roostGateX + 1.5f) * TILE, (roostGateY + 2) * TILE + 8.f}; P.inside = false; update_camera(0, true); fprintf(stderr, "GATE open %d at %d,%d\n", roost_gate_open(), roostGateX, roostGateY); }
    else if (!strcmp(c, "gate")) fprintf(stderr, "GATE open %d blown %d\n", roost_gate_open(), G.gateBlown);
    else if (!strcmp(c, "wardrobetest")) {
        // the default outfit, put together at run time, must match the art baked into the atlas pixel for pixel
        Image im = LoadImage("res/atlas.png");
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color *px = (Color *)im.data;
        static Color fr[6][256];
        int bad = 0;
        for (int m = 0; m < 2; m++) {
            wardrobe_frames(WEAR_DEFAULT, 0, m, fr);
            for (int f = 0; f < 6; f++) {
                const SprRect *s = &SPR[CHSPR[m ? CH_PLAYERM : CH_PLAYER] + f];
                for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                    Color a = px[(s->y + y) * im.width + s->x + x], b = fr[f][y * 16 + x];
                    if (a.a != b.a || (a.a && (a.r != b.r || a.g != b.g || a.b != b.b))) { if (bad < 6) fprintf(stderr, "WARDROBE differs m%d f%d at %d,%d: atlas %d,%d,%d,%d made %d,%d,%d,%d\n", m, f, x, y, a.r, a.g, a.b, a.a, b.r, b.g, b.b, b.a); bad++; }
                }
            }
        }
        UnloadImage(im);
        fprintf(stderr, "WARDROBE default look: %d pixels differ from the baked sprites\n", bad);
    }
    else if (!strcmp(c, "lookbook")) {
        // every piece on the default man, bandana down and up, then the armours, as one picture
        int n = WEAR_COUNT + ARMOR_COUNT - 1, cols = 11, sc = 5, cw = 16 * sc + 6, chh = 2 * 16 * sc + 10;
        Image im = GenImageColor(cols * cw, ((n + cols - 1) / cols) * chh, (Color){74, 96, 70, 255});
        static Color fr[6][256];
        for (int k = 0; k < n; k++) {
            unsigned char w[WR_COUNT];
            memcpy(w, WEAR_DEFAULT, sizeof w);
            int arm = 0;
            if (k < WEAR_COUNT) w[WEAR[k].slot] = (unsigned char)k; else arm = k - WEAR_COUNT + 1;
            for (int m = 0; m < 2; m++) {
                wardrobe_frames(w, arm, m, fr);
                for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                    Color c2 = fr[0][y * 16 + x];
                    if (c2.a) ImageDrawRectangle(&im, (k % cols) * cw + 3 + x * sc, (k / cols) * chh + 3 + m * (16 * sc + 2) + y * sc, sc, sc, c2);
                }
            }
        }
        ExportImage(im, "shots/lookbook.png");
        UnloadImage(im);
    }
    else if (!strncmp(c, "wear:", 5)) wear_put_on(atoi(c + 5));
    else if (!strncmp(c, "armor:", 6)) armor_put_on(atoi(c + 6));
    else if (!strncmp(c, "hitme:", 6)) damage_player((float)atof(c + 6), P.pos);
    else if (!strcmp(c, "look")) fprintf(stderr, "LOOK hat %d outfit %d mask %d face %d armor %d %.0f hp %.0f own %llx\n", P.wear[0], P.wear[1], P.wear[2], P.wear[3], P.armor, P.armorHp, P.hp, P.ownWear);
    else if (sscanf(c, "townmap:%d", &n) == 1 && n >= 0 && n < NTOWN) {
        Town *t = &towns[n];
        for (int y = t->y - 30; y <= t->y + 30; y++) {
            char row[160]; int k = 0;
            for (int x = t->x - 50; x <= t->x + 50 && k < 150; x++) {
                char ch = '.';
                if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) ch = ' ';
                else if (bldAt[y][x]) { Building *b = &bld[bldAt[y][x] - 1]; ch = b->role == RO_TAILOR ? 'T' : b->role == RO_ARMOR ? 'A' : b->role == RO_NONE ? 'h' : (char)('0' + b->role % 10); if (tfl[y][x] & TF_DOOR) ch = 'D'; }
                else if (wal[y][x] == W_CLIFF) ch = '^';
                else if (wal[y][x]) ch = '#';
                else if (ter[y][x] == T_WATER) ch = '~';
                else if (obj[y][x]) ch = PROPDEF[obj[y][x]].col ? 'o' : ',';
                else if (ter[y][x] == T_BOARD) ch = '+';
                else if (tfl[y][x] & TF_ROAD) ch = '=';
                else if (tfl[y][x] & TF_TOWN) ch = ' ';
                row[k++] = ch;
            }
            row[k] = 0;
            fprintf(stderr, "TM %s\n", row);
        }
    }
    else if (!strncmp(c, "cart:", 5)) { trailer_buy(atoi(c + 5), (Vector2){P.pos.x + 30, P.pos.y + 6}); }
    else if (!strcmp(c, "cartinfo")) {
        fprintf(stderr, "CART on %d kind %d hitch %d at %.0f,%.0f dist %.0f men %d goods %d/%d:", TRL.on, TRL.kind, TRL.hitch, TRL.pos.x, TRL.pos.y, vdist(TRL.pos, P.pos), trailer_captives(), cart_used(), cart_cap());
        for (int i = 0; i < TR_SLOTS; i++) if (TRL.inv[i].item) fprintf(stderr, " %s x%d", ITEM[TRL.inv[i].item].name, TRL.inv[i].n);
        fprintf(stderr, " | drag horse %.2f motor %.2f\n", trailer_drag(1), trailer_drag(2));
    }
    else if (!strcmp(c, "tocart")) { P.pos = (Vector2){TRL.pos.x - 14, TRL.pos.y + 4}; }
    else if (!strcmp(c, "opencart")) ui_open(-5, -1);
    else if (!strcmp(c, "tiefoe")) { if (tTrack >= 0 && act[tTrack].on) { act[tTrack].state = AS_TIED; act[tTrack].hp = 10; fprintf(stderr, "TIED %s\n", ADEF[act[tTrack].type].name); } }
    else if (!strcmp(c, "carryfoe")) { if (tTrack >= 0 && act[tTrack].on && P.carry < 0) { act[tTrack].state = AS_CARRIED; P.carry = tTrack; } }
    else if (!strcmp(c, "speed")) fprintf(stderr, "SPEED %.0f (horse %d veh %d)\n", P.horse >= 0 ? Vector2Length(horses[P.horse].vel) : P.veh >= 0 ? fabsf(veh[P.veh].spd) : Vector2Length(P.vel), P.horse, P.veh);
    else if (!strcmp(c, "shoplist")) ui_test_list();
    else if (!strncmp(c, "objat:", 6)) { int x = 0, y = 0; sscanf(c + 6, "%d,%d", &x, &y); fprintf(stderr, "OBJAT %d,%d = %d (rubble %d stump %d cactstump %d)\n", x, y, obj[y][x], PR_RUBBLE, PR_STUMP, PR_CACTSTUMP); }
    else if (!strncmp(c, "days:", 5)) { G.day += (float)atof(c + 5); }
    else if (!strncmp(c, "buy:", 4)) ui_test_pick_name(c + 4);
    else if (sscanf(c, "accept:%d", &n) == 1) bounty_accept(bslot(t < 0 ? 0 : t, n));
    else if (!strcmp(c, "dyn")) throw_dynamite(player_hand(), mouseW, true);
    else if (!strcmp(c, "end")) game_win();
    else if (!strcmp(c, "mask")) P.masked = true;
    else if (!strcmp(c, "unmask")) P.masked = false;
    else if (!strcmp(c, "god")) G.devGod = 1;
    else if (!strcmp(c, "duel")) { int ai = actor_spawn(AT_BHUNTER, find_free((Vector2){P.pos.x + 70, P.pos.y}, 40)); if (ai >= 0) { act[ai].faction = FA_CIV; duel_start(ai); } }
    else if (sscanf(c, "duelset:%d", &n) == 1) { G.duel = n; G.duelT = 0.1f; }
    else if (!strcmp(c, "holdup")) {
        float bd = 200; int bi = -1;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].faction == FA_CIV && act[i].alive && vdist(act[i].pos, P.pos) < bd) { bd = vdist(act[i].pos, P.pos); bi = i; }
        if (bi >= 0) { act[bi].state = AS_COWER; act[bi].stT = 5; P.holdupTgt = bi; P.holdupT = 0; P.aim = angle_to(P.pos, act[bi].pos); }
    }
    else if (!strcmp(c, "sheriff")) story_talk_sheriff(TN_GULCH);
    else if (!strcmp(c, "save")) save_write();
    else if (!strcmp(c, "skip")) { G.devOpen = 1; G.devSel = 7; if (G.chapter < NCHAPTER) { if (bounties[0].spawn0 >= 0) spawns[bounties[0].spawn0].deadUntil = 2e9f; if (bounties[0].actor >= 0) act[bounties[0].actor].on = false; bounties[0].state = BS_DEAD; bounties[0].story = (unsigned char)G.chapter; G.devOpen = 0; bounty_turn_in(TN_GULCH); } }
    else if (!strcmp(c, "knock")) P.dodgeT = 0.25f;
    else if (!strcmp(c, "towns")) { for (int k = 0; k < NTOWN; k++) fprintf(stderr, "TOWN %d %s at %d,%d r %d tier %d lawless %d\n", k, towns[k].name, towns[k].x, towns[k].y, towns[k].r, towns[k].tier, towns[k].lawless); }
    else if (!strcmp(c, "taxi")) taxi_debug();
    else if (!strcmp(c, "rideask")) {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && taxi_can_offer(i) && taxi_offer_dest(i) >= 0 && vdist(act[i].pos, P.pos) < bd) { bd = vdist(act[i].pos, P.pos); best = i; }
        fprintf(stderr, "RIDEASK actor %d dist %.0f dest %d\n", best, bd, best >= 0 ? taxi_offer_dest(best) : -1);
        if (best >= 0) { talk_start(best); talk_test(-1); }
    }
    else if (!strcmp(c, "freight")) freight_debug();
    else if (sscanf(c, "plowjob:%d", &n) == 1) {
        int best = -1; float bd = 1e9f;
        for (int i = TOWN_LO; i < TOWN_HI; i++) { float d = hypotf(P.pos.x / TILE - towns[i].x, P.pos.y / TILE - towns[i].y); if (!towns[i].lawless && d < bd) { bd = d; best = i; } }
        int tw[3], pp[3], yd[3], k = best >= 0 ? plow_offers(best, tw, pp, yd, 3) : 0;
        for (int i = 0; i < k; i++) fprintf(stderr, "PLOWOFFER %s %d: toward %s $%d %d yd out\n", towns[best].name, i, towns[tw[i]].name, pp[i], yd[i]);
        bool ok = best >= 0 && plow_accept(best, n);
        fprintf(stderr, "PLOWJOB town %s slot %d -> %d\n", best >= 0 ? towns[best].name : "-", n, ok);
        plow_debug();
    }
    else if (!strcmp(c, "plowstat")) plow_debug();
    else if (!strcmp(c, "tpplow")) { plow_test_tp(); update_camera(0, true); spawnNow = true; }
    else if (sscanf(c, "plowauto:%d", &n) == 1) { extern bool testPlowAuto; testPlowAuto = n != 0; if (!n) testMove = (Vector2){0, 0}; }
    else if (!strncmp(c, "sayedge=", 8)) {
        int best = -1; float bx = -1e9f;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].alive && ADEF[act[i].type].ch >= 0 && on_screen(act[i].pos, -10) && act[i].pos.x > bx) { bx = act[i].pos.x; best = i; }
        if (best >= 0) { actor_say(&act[best], c + 8); act[best].barkT = 30; }
    }
    else if (!strncmp(c, "hint=", 5)) { snprintf(G.hint, sizeof G.hint, "%s", c + 5); G.hintT = 30; }
    else if (!strncmp(c, "msg=", 4)) { ui_msg(c + 4); G.msgT = 30; }
    else if (!strncmp(c, "banner=", 7)) { char tb[200]; snprintf(tb, sizeof tb, "%s", c + 7); char *bar = strchr(tb, '|'); if (bar) *bar = 0; ui_banner(tb, bar ? bar + 1 : ""); G.bannerT = 3.1f; }
    else if (sscanf(c, "uisel:%d", &n) == 1) G.uiSel = n;
    else if (!strncmp(c, "tw=", 3)) fprintf(stderr, "TW %d '%s' (VW %d UW %d)\n", text_w(c + 3, 10), c + 3, VW, UW);
    else if (!strcmp(c, "raid")) train_raid_force();
    else if (!strcmp(c, "cinfo")) for (int k = 0; k < NCHAIN; k++) { Bounty *b = &bounties[CSLOT(k)]; fprintf(stderr, "CONTRACT %d step %d state %d name '%s' poi %d '%s' reward %d actor %d hp %.0f\n", k, G.contract[k], b->state, b->name, b->poi, b->poi < npoi ? pois[b->poi].name : "-", b->reward, b->actor, b->actor >= 0 ? act[b->actor].hp : -1.f); }
    else if (!strcmp(c, "tpproof")) { for (int i = 0; i < MAX_PICK; i++) if (pick[i].on && pick[i].kind == PK_PROOF) { P.pos = pick[i].pos; update_camera(0, true); break; } }
    else if (sscanf(c, "ckill:%d", &n) == 1) { Bounty *b = &bounties[CSLOT(n)]; if (b->actor >= 0) { act[b->actor].hp = 1; actor_die(&act[b->actor], true); } }
    else if (!strcmp(c, "raidinfo")) train_raid_debug();
    else if (sscanf(c, "tpcrate:%d", &n) == 1) { freight_test_tp(n); update_camera(0, true); }
    else if (!strcmp(c, "vehhere")) { if (P.myVeh >= 0) { veh[P.myVeh].pos = (Vector2){P.pos.x + 22, P.pos.y}; veh[P.myVeh].spd = 0; } }
    else if (!strcmp(c, "horsehere")) { if (P.myHorse >= 0) { horses[P.myHorse].pos = (Vector2){P.pos.x + 16, P.pos.y}; horses[P.myHorse].vel = (Vector2){0, 0}; } }
    else if (!strcmp(c, "irondbg")) iron_debug();
    else if (!strcmp(c, "ironout")) fprintf(stderr, "IRON out %d holster %d heat %d bounty %.0f money %d\n", iron_out(), P.holster, G.heat, G.bounty, P.money);
    else if (!strcmp(c, "taxiforce")) taxi_force();
    else if (!strcmp(c, "taxiboard")) { int h = taxi_hailer(); if (h >= 0 && P.veh >= 0) { act[h].pos = (Vector2){veh[P.veh].pos.x + 20, veh[P.veh].pos.y}; taxi_board(); } }
    else if (sscanf(c, "lanedbg:%d", &n) == 1) {
        extern void lane_debug(int ti); lane_debug(n);
    }
    else if (!strcmp(c, "pstate")) { extern void player_debug(void); player_debug(); }
    else if (!strcmp(c, "prompt")) fprintf(stderr, "PROMPT '%s'\n", interact_prompt());
    else if (!strncmp(c, "horseat:", 8)) { int dx = 0, dy = 0; sscanf(c + 8, "%d,%d", &dx, &dy); if (P.myHorse >= 0) { horses[P.myHorse].pos = (Vector2){P.pos.x + dx, P.pos.y + dy}; horses[P.myHorse].vel = (Vector2){0, 0}; } }
    else if (!strcmp(c, "mount")) { if (P.myHorse >= 0) { horses[P.myHorse].pos = P.pos; player_mount(P.myHorse); } }
    else if (!strcmp(c, "dismount")) player_dismount();
    else if (sscanf(c, "hitch:%d", &n) == 1) { trailer_hitch(n); fprintf(stderr, "HITCH %d on %d\n", n, TRL.hitch); }
    else if (!strcmp(c, "gat")) { int n2 = 0, hp = 0; for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].faction == FA_OUTLAW && act[i].alive) { n2++; hp += (int)act[i].hp; } fprintf(stderr, "GAT t%.2f wpn %d %s heat %.2f over %d spin %.2f cd %.3f outlaws %d hp %d kills %d\n", gtime, cur_wpn(), WDEF[cur_wpn()].name, P.gheat, P.gover, P.spin, P.fireCd, n2, hp, G.kills); }
    else if (!strncmp(c, "aimrel:", 7)) { sscanf(c + 7, "%f,%f", &a, &b); testAimOn = true; testAimW = (Vector2){P.pos.x + a, P.pos.y + b}; }
    else if (sscanf(c, "loot:%d", &n) == 1) G.loot = n;
    else if (!strcmp(c, "notor")) {
        int o = 0, oh = 0, l = 0, lh = 0, cl = 0;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *q = &act[i];
            if (!q->on || !q->alive || vdist(q->pos, P.pos) > 420) continue;
            if (q->faction == FA_OUTLAW) { o++; oh += actor_hostile(q); if (q->state == AS_FIGHT) cl++; }
            if (q->faction == FA_LAW) { l++; lh += actor_hostile(q); }
        }
        fprintf(stderr, "NOTOR t%.1f notorious %d loot %d pardon %d heat %d recog %.2f outlaws %d hostile %d fighting %d law %d hostile %d hp %.0f money %d\n", gtime, notorious(), G.loot, G.pardonLoot, G.heat, G.recogT, o, oh, cl, l, lh, P.hp, P.money);
    }
    else if (!strncmp(c, "track:", 6)) { tTrack = atoi(c + 6); }
    else if (!strcmp(c, "feudinfo")) {
        char b[700]; int k = 0; b[0] = 0;
        for (int i = 0; i < MAX_ACT && k < 640; i++) { Actor *q = &act[i]; if (!q->on || (q->faction != FA_LAW && q->faction != FA_OUTLAW) || vdist(q->pos, P.pos) > 900) continue; k += snprintf(b + k, sizeof b - k, "%s%d:%s hp%.0f st%d foe%d d%.0f | ", q->faction == FA_LAW ? "L" : "O", i, ADEF[q->type].name, q->hp, q->state, q->foe1 - 1, vdist(q->pos, P.pos)); }
        fprintf(stderr, "FEUD t%.1f heat %d bounty %.0f honor %d | %s\n", gtime, G.heat, G.bounty, G.honor, b);
    }
    else if (!strcmp(c, "bstat")) {
        Bounty *q = &bounties[0];
        fprintf(stderr, "BSTAT st %d actor %d", q->state, q->actor);
        if (q->actor >= 0) { Actor *t = &act[q->actor]; fprintf(stderr, " | %s on %d st %d hp %.0f at %.0f,%.0f d %.0f tgt %.0f,%.0f foe %d ph %d fl %x seeT %.1f", ADEF[t->type].name, t->on, t->state, t->hp, t->pos.x / TILE, t->pos.y / TILE, vdist(t->pos, P.pos), t->tgt.x / TILE, t->tgt.y / TILE, t->foe1, t->phase, t->flags, t->seeT); }
        for (int i = 0; i < MAX_PICK; i++) if (pick[i].on && pick[i].kind == PK_PROOF) fprintf(stderr, " | PROOF at %.0f,%.0f d %.0f", pick[i].pos.x / TILE, pick[i].pos.y / TILE, vdist(pick[i].pos, P.pos));
        fprintf(stderr, " | player %.0f,%.0f move %.2f,%.2f fire %d\n", P.pos.x / TILE, P.pos.y / TILE, testMove.x, testMove.y, testFire);
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *a = &act[i];
            if (!a->on || !actor_hostile(a) || vdist(a->pos, P.pos) > 240) continue;
            fprintf(stderr, "   HOSTILE %d %s fa %d st %d hp %.0f at %.1f,%.1f d %.0f los %d flags %x\n", i, ADEF[a->type].name, a->faction, a->state, a->hp, a->pos.x / TILE, a->pos.y / TILE, vdist(a->pos, P.pos), line_clear((Vector2){P.pos.x, P.pos.y - 6}, (Vector2){a->pos.x, a->pos.y - 6}), a->flags);
        }
    }
    else if (!strncmp(c, "croute:", 7)) {
        int r = atoi(c + 7) & 1;
        for (int i = 0; i + 1 < coachPtN[r]; i++)
        {
            bool ok = walk_clear_r(coachPt[r][i], coachPt[r][i + 1], 6);
            fprintf(stderr, "CR %d %.1f,%.1f -> %.1f,%.1f clear6 %d\n", i, coachPt[r][i].x / TILE, coachPt[r][i].y / TILE, coachPt[r][i + 1].x / TILE, coachPt[r][i + 1].y / TILE, ok);
            if (!ok) {
                short px[48], py[48];
                navThin = 6.5f;
                int m = nav_find(coachPt[r][i], coachPt[r][i + 1], px, py, 48);
                navThin = 4.4f;
                fprintf(stderr, "   nav %d:", m);
                for (int j = 0; j < m; j++) fprintf(stderr, " %d,%d", px[j], py[j]);
                fprintf(stderr, "\n   tiles:");
                for (int y = 203; y <= 212; y++) { fprintf(stderr, "\n   %d ", y); for (int x = 120; x <= 138; x++) fprintf(stderr, "%c", !nav_pass(x, y) ? '#' : blocked_at((Vector2){x * TILE + 8.f, y * TILE + 8.f}, 6) ? '+' : '.'); }
                fprintf(stderr, "\n");
            }
        }
    }
    else if (!strcmp(c, "trl")) {
        int tx = (int)floorf(TRL.pos.x / TILE), ty = (int)floorf(TRL.pos.y / TILE);
        fprintf(stderr, "TRL t%.2f on %d hitch %d at %.2f,%.2f wall %d house %d | player %.2f,%.2f\n", gtime, TRL.on, TRL.hitch, TRL.pos.x / TILE, TRL.pos.y / TILE, blocked_at(TRL.pos, 4), tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && bldAt[ty][tx], P.pos.x / TILE, P.pos.y / TILE);
    }
    else if (!strncmp(c, "tpcoach:", 8)) {
        int want = atoi(c + 8);
        for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && veh[i].kind == VK_COACH && veh[i].route == want) {
            veh[i].t = 30;
            P.pos = find_free((Vector2){veh[i].pos.x + 10, veh[i].pos.y + 70}, 60);
            testAimOn = true; testAimW = (Vector2){veh[i].pos.x, veh[i].pos.y - 10};
            update_camera(0, true);
            fprintf(stderr, "TPCOACH %d at %.0f,%.0f\n", i, veh[i].pos.x / TILE, veh[i].pos.y / TILE);
        }
    }
    else if (!strcmp(c, "trains")) trains_debug();
    else if (!strcmp(c, "goldtrain")) gold_force_start();
    else if (!strcmp(c, "posse")) posse_force();
    else if (!strcmp(c, "convoy")) convoy_force();
    else if (sscanf(c, "traindmg:%d,%f", &n, &a) == 2) train_test_damage(n, a);
    else if (!strcmp(c, "takectl")) train_take_controls();
    else if (!strcmp(c, "letgo")) train_release_controls();
    else if (!strcmp(c, "convoyinfo")) {
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && (act[i].flags & AF_CONVOY)) fprintf(stderr, "CONVOY %d %s st %d drive %d ride %d at %.1f,%.1f hp %.0f convT %.1f d %.0f\n", i, ADEF[act[i].type].name, act[i].state, act[i].drive, act[i].ride, act[i].pos.x / TILE, act[i].pos.y / TILE, act[i].hp, act[i].convT, vdist(act[i].pos, P.pos));
    }
    else if (!strcmp(c, "stealpark")) { for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && veh[i].park > 0) { P.pos = veh[i].pos; player_enter_veh(i); fprintf(stderr, "STOLE %d park cleared %d until %.2f\n", i, veh[i].park, bld[0].parkUntil); break; } }
    else if (!strncmp(c, "spawndrv:", 9)) {
        int ty = AT_DEPUTY, vk = VK_MOTOR, dx = 200, dy = 0;
        sscanf(c + 9, "%d,%d,%d,%d", &ty, &vk, &dx, &dy);
        int ai = actor_spawn(ty, find_free((Vector2){P.pos.x + dx, P.pos.y + dy}, 60));
        if (ai >= 0 && veh_seat(ai, vk, act[ai].pos) >= 0) { act[ai].flags |= AF_AMBUSH; actor_alert(&act[ai], P.pos); act[ai].state = AS_HUNT; tTrack = ai; fprintf(stderr, "SPAWNDRV %d %s in veh %d\n", ai, ADEF[ty].name, act[ai].drive); }
    }
    else if (!strcmp(c, "drvinfo")) {
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].drive >= 0) { Vehicle *v = &veh[act[i].drive]; fprintf(stderr, "DRV %d %s st %d at %.1f,%.1f spd %.0f hp %.0f stuck %.1f los %d d %.0f\n", i, ADEF[act[i].type].name, act[i].state, v->pos.x / TILE, v->pos.y / TILE, v->spd, v->hp, v->stuckT, act[i].sees, vdist(v->pos, P.pos)); }
    }
    else if (!strcmp(c, "searchers")) {
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *s = &act[i];
            if (!s->on || !s->alive || s->faction != FA_LAW || (s->state != AS_FIGHT && s->state != AS_HUNT)) continue;
            fprintf(stderr, "SRCH %d st %d at %.2f,%.2f last %.1f,%.1f los %d seeT %.1f look %.1f arrived %d tgt %.1f,%.1f\n", i, s->state, s->pos.x / TILE, s->pos.y / TILE, s->lastSeen.x / TILE, s->lastSeen.y / TILE, s->sees, s->seeT, s->lookT,
                    vdist(s->searched, s->lastSeen) < 2, s->tgt.x / TILE, s->tgt.y / TILE);
        }
    }
    else if (!strcmp(c, "goldinfo")) gold_debug();
    else if (sscanf(c, "tpgold:%d", &n) == 1) gold_tp(n);
    else if (!strncmp(c, "tpcar:", 6)) { int q1 = 0, q2 = 0, q3 = 0; sscanf(c + 6, "%d,%d,%d", &q1, &q2, &q3); train_tp_beside(q1, q2, q3); }
    else if (!strcmp(c, "ridein")) fprintf(stderr, "RIDE train %d car %d lx %.1f ly %.1f pos %.1f,%.1f prompt '%s'\n", P.train, P.tcar, P.tlx, P.tly, P.pos.x / TILE, P.pos.y / TILE, interact_prompt());
    else if (!strcmp(c, "holeres")) {
        int n = 0, hostile = 0;
        Actor *near = NULL; float nd = 1e9f;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *a = &act[i];
            if (!a->on || a->town != TN_HOLE || a->faction != FA_OUTLAW) continue;
            n++; hostile += actor_hostile(a);
            float d = vdist(a->pos, P.pos);
            if (a->alive && d < nd) { nd = d; near = a; }
        }
        if (near) { testAimOn = true; testAimW = (Vector2){near->pos.x, near->pos.y - 6}; }
        fprintf(stderr, "HOLERES outlaws %d hostile %d nearest %.0f\n", n, hostile, nd);
    }
    else if (!strcmp(c, "tat")) fprintf(stderr, "TAT pos %.2f,%.2f town_at %d cur %d hole %d,%d r %d\n", P.pos.x / TILE, P.pos.y / TILE, town_at(P.pos), G.curTown, towns[TN_HOLE].x, towns[TN_HOLE].y, towns[TN_HOLE].r);
    else if (!strcmp(c, "spawnchk")) {
        int bad = 0, rail = 0;
        for (int i = 0; i < nspawn; i++) {
            int x = spawns[i].tx, y = spawns[i].ty;
            if (wal[y][x] && !bldAt[y][x]) { bad++; if (bad < 6) fprintf(stderr, "SPAWN IN WALL %d at %d,%d type %d\n", i, x, y, spawns[i].type); }
            if (rkind[y][x]) { rail++; fprintf(stderr, "SPAWN ON TRACK %d at %d,%d type %d flags %x\n", i, x, y, spawns[i].type, spawns[i].flags); }
        }
        int poiBad = 0;
        for (int i = 0; i < npoi; i++) if (wal[pois[i].y][pois[i].x] == W_CLIFF) poiBad++;
        fprintf(stderr, "SPAWNCHK spawns %d in walls %d on track %d | pois in cliffs %d\n", nspawn, bad, rail, poiBad);
    }
    else if (!strcmp(c, "tgap")) { static float mn = 1e9f; float g = trains_gap(); if (g < mn) mn = g; fprintf(stderr, "TGAP %.0f min %.0f\n", g, mn); }
    else if (sscanf(c, "tptrain:%d,%f", &n, &a) == 2) trains_tp(n, a);
    else if (sscanf(c, "tpst:%d", &n) == 1 && n >= 0 && n < NRSTA) {
        const RailStation *st = &RSTA[n];
        P.pos = st->vert ? find_free((Vector2){(st->y + st->side * 1.5f) * TILE + 8.f, (st->x0 + st->x1) * 0.5f * TILE + 8.f}, 40)
                         : find_free((Vector2){(st->x0 + st->x1) * 0.5f * TILE + 8.f, (st->y + st->side * 1.5f) * TILE + 8.f}, 40);
        update_camera(0, true); spawnNow = true;
        fprintf(stderr, "TPST %s\n", st->name);
    }
    else if (!strncmp(c, "stopat:", 7)) {   // put train n at its stop k, just arrived
        int tn = 0, sk = 0;
        if (sscanf(c + 7, "%d,%d", &tn, &sk) == 2) {
            float u = train_stop_u(tn, 1, sk);
            if (u >= 0) { trains_tp(tn, u); trains[tn].wait = 14; trains[tn].atStop = sk; fprintf(stderr, "STOPAT %d %d u %.0f\n", tn, sk, u); }
        }
    }
    else if (sscanf(c, "twalk:%f", &a) == 1) { extern float trainTestWalk; trainTestWalk = a; }
    else if (sscanf(c, "smoke:%d", &n) == 1) { extern void train_smoke_debug(int ti); train_smoke_debug(n); }
    else if (sscanf(c, "tshoot:%d", &n) == 1) { extern void train_test_shoot(int ti); train_test_shoot(n); }
    else if (sscanf(c, "actpos:%d", &n) == 1 && n >= 0 && n < MAX_ACT) { extern void ai_debug(Actor *a, char *out, int n); Actor *q = &act[n]; char dbg[400]; ai_debug(q, dbg, sizeof dbg); fprintf(stderr, "ACTPOS %d %s on %d st %d at tile %.0f,%.0f mount %d hp %.0f player tile %.0f,%.0f | %s\n", n, q->name, q->on, q->state, q->pos.x / TILE, q->pos.y / TILE, q->mount, q->hp, P.pos.x / TILE, P.pos.y / TILE, dbg); }
    else if (!strcmp(c, "tride")) { extern void train_ride_debug(void); train_ride_debug(); }
    else if (!strcmp(c, "tboard")) { int ti, ck; if (train_board_spot(&ti, &ck)) { train_board(ti, ck); fprintf(stderr, "BOARD %d %d\n", ti, ck); } else fprintf(stderr, "BOARD none\n"); }
    else if (!strcmp(c, "talight")) train_alight();
    else if (!strcmp(c, "coaches")) {
        for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && veh[i].kind == VK_COACH) fprintf(stderr, "COACH %d t%.0f at %.0f,%.0f wp %d spd %.0f stuck %.1f wait %.0f\n", i, gtime, veh[i].pos.x / TILE, veh[i].pos.y / TILE, veh[i].wp, veh[i].spd, veh[i].stuckT, veh[i].t);
    }
    else if (!strcmp(c, "loops")) { void loops_debug(char *, int); char b[600]; loops_debug(b, sizeof b); fprintf(stderr, "LOOPS t%.1f spd %.0f | %s\n", gtime, P.veh >= 0 ? veh[P.veh].spd : P.horse >= 0 ? Vector2Length(horses[P.horse].vel) : 0.f, b); }
    else if (sscanf(c, "veh:%d", &n) == 1) { int v = veh_spawn(n, find_free((Vector2){P.pos.x + 30, P.pos.y}, 60), 1); if (v >= 0) player_enter_veh(v); }
    else if (sscanf(c, "veh:%d", &n) == 1) { int v = veh_spawn(n, find_free((Vector2){P.pos.x + 30, P.pos.y}, 60), 1); if (v >= 0) { P.myVeh = v; player_enter_veh(v); } }
    else if (sscanf(c, "tpterr:%d", &n) == 1) {
        // the middle of the nearest 9x9 patch that's all one ground
        int bx = -1, by = -1; float bd = 1e9f, px = P.pos.x / TILE, py = P.pos.y / TILE;
        for (int y = 5; y < MAP_H - 5; y += 2) for (int x = 5; x < MAP_W - 5; x += 2) {
            if (ter[y][x] != n) continue;
            float d = (x - px) * (x - px) + (y - py) * (y - py);
            if (d >= bd) continue;
            bool ok = true;
            for (int yy = -4; yy <= 4 && ok; yy++) for (int xx = -4; xx <= 4; xx++) if (ter[y + yy][x + xx] != n || tsolid(x + xx, y + yy)) { ok = false; break; }
            for (int yy = -1; yy <= 1 && ok; yy++) for (int xx = 0; xx <= 40 && x + xx < MAP_W; xx++) if (tsolid(x + xx, y + yy) || bldAt[y + yy][x + xx] || ter[y + yy][x + xx] == T_WATER) { ok = false; break; }
            if (ok) { bd = d; bx = x; by = y; }
        }
        if (bx >= 0) { P.pos = (Vector2){bx * TILE + 8.f, by * TILE + 8.f}; update_camera(0, true); spawnNow = true; }
        fprintf(stderr, "TPTERR %d -> %d,%d\n", n, bx, by);
    }
    else if (!strncmp(c, "snow:", 5)) {
        float v = (float)atof(c + 5);
        P.snow = v;
        for (int i = 0; i < MAX_ACT; i++) act[i].snow = v;
        for (int i = 0; i < MAX_HORSE; i++) horses[i].snow = v;
        for (int i = 0; i < MAX_VEH; i++) veh[i].snow = v;
    }
    else if (!strcmp(c, "snowstat")) fprintf(stderr, "SNOWSTAT player %.2f vel %.0f fall %.2f\n", P.snow, Vector2Length(P.vel), weather_amount());
    else if (!strncmp(c, "updfake:", 8)) upd_fake((float)atof(c + 8));
    else if (!strncmp(c, "northwx:", 8)) weather_north(atoi(c + 8));
    else if (!strcmp(c, "pass") && P.veh >= 0) { int ai = actor_spawn(AT_WOMAN2, P.pos); if (ai >= 0) passenger_seat(ai, P.veh); }
    else if (!strcmp(c, "terstats")) {
        static const char *TN[T_COUNT] = {"sand", "dune", "hard", "salt", "rock", "scrub", "dirt", "road", "water", "wood", "board", "stone", "tile", "grass", "pine", "cave", "gravel", "snow", "deep", "ice", "packed", "granite"};
        long cnt[T_COUNT] = {0}, tot = 0;
        for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) if (!tsolid(x, y)) { cnt[ter[y][x]]++; tot++; }
        fprintf(stderr, "TERSTATS open %ld:", tot);
        for (int i = 0; i < T_COUNT; i++) if (cnt[i] * 1000 / (tot ? tot : 1) >= 2) fprintf(stderr, " %s %.1f%%", TN[i], cnt[i] * 100.0 / tot);
        long white = cnt[T_SNOW] + cnt[T_DEEP] + cnt[T_ICE] + cnt[T_PACKED];
        fprintf(stderr, " | white %.1f%%\n", white * 100.0 / (tot ? tot : 1));
    }
    else if (!strcmp(c, "vstat")) {
        int tx = (int)(P.pos.x / TILE), ty = (int)(P.pos.y / TILE);
        if (P.veh >= 0) { Vehicle *v = &veh[P.veh]; float va = atan2f(v->vel.y, v->vel.x), da = atan2f(v->dir.y, v->dir.x), sk = fabsf(remainderf(va - da, 2 * PI)) * RAD2DEG;
            fprintf(stderr, "VSTAT kind %d spd %.0f vel %.0f skid %.0f bog %.2f ter %d ground %.2f grip %.1f at %d,%d\n", v->kind, v->spd, Vector2Length(v->vel), Vector2Length(v->vel) > 5 ? sk : 0, v->bogT, ter[ty][tx], veh_ground(v->kind, v->pos), veh_grip(v->kind, v->pos), tx, ty); }
        else if (P.horse >= 0) fprintf(stderr, "VSTAT horse spd %.0f ter %d at %d,%d\n", Vector2Length(horses[P.horse].vel), ter[ty][tx], tx, ty);
        else fprintf(stderr, "VSTAT foot spd %.0f ter %d at %d,%d\n", Vector2Length(P.vel), ter[ty][tx], tx, ty);
    }
    else if (!strcmp(c, "car")) { int v = veh_spawn(VK_MOTOR, find_free((Vector2){P.pos.x + 30, P.pos.y}, 60), 1); if (v >= 0) player_enter_veh(v); }
    else if (sscanf(c, "hp:%d", &n) == 1) P.hp = (float)n;
    else if (!strcmp(c, "hurt")) { G.devGod = 0; P.invT = 0; damage_player(40, P.pos); }
    else if (!strcmp(c, "nogod")) G.devGod = 0;
    else if (sscanf(c, "chapter:%d", &n) == 1) { G.chapter = n; memset(&bounties[0], 0, sizeof bounties[0]); bounties[0].actor = bounties[0].spawn0 = -1; bounties[0].story = 255; }
    else if (!strcmp(c, "sheriff")) { story_talk_sheriff(TN_GULCH); fprintf(stderr, "SHERIFF ui %d chapter %d b0 state %d story %d name '%s' poi %d obj '%s'\n", G.ui, G.chapter, bounties[0].state, bounties[0].story, bounties[0].name, bounties[0].poi, objective_text()); }
    else if (!strcmp(c, "storypost")) story_post_now();
    else if (!strcmp(c, "b0")) fprintf(stderr, "B0 ui %d chapter %d state %d story %d name '%s' poi %d '%s' actor %d obj '%s'\n", G.ui, G.chapter, bounties[0].state, bounties[0].story, bounties[0].name, bounties[0].poi, bounties[0].poi < npoi ? pois[bounties[0].poi].name : "-", bounties[0].actor, objective_text());
    else if (!strcmp(c, "tpobj")) { Vector2 o; if (objective_pos(&o)) { P.pos = find_free((Vector2){o.x, o.y + 70}, 120); update_camera(0, true); spawnNow = true; } }
    else if (!strcmp(c, "downtgt")) {
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && (act[i].flags & AF_TARGET) && act[i].alive) { damage_actor(&act[i], act[i].hp + 1, (Vector2){1, 0}, false, true); act[i].knock = (Vector2){0, 0}; P.pos = (Vector2){act[i].pos.x - 10, act[i].pos.y + 2}; fprintf(stderr, "DOWNED %s state %d\n", act[i].name, act[i].state); }
    }
    else if (!strcmp(c, "tie")) {
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *q = &act[i];
            if (!q->on || (q->state != AS_DOWN && q->state != AS_SURRENDER) || vdist(q->pos, P.pos) > 400) continue;
            q->state = AS_TIED; if (q->flags & AF_TARGET) bounty_target_down(q, false);
            fprintf(stderr, "TIED %s\n", q->name[0] ? q->name : ADEF[q->type].name);
        }
    }
    else if (!strcmp(c, "carinfo")) caravans_debug(-1);
    else if (!strcmp(c, "traffic")) traffic_debug();
    else if (sscanf(c, "tpcaravan:%d", &n) == 1) caravans_debug(n);
    else if (!strcmp(c, "tienear")) {
        int bi = -1; float bd = 300;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].alive && act[i].faction != FA_ANIMAL && act[i].state != AS_DEAD && vdist(act[i].pos, P.pos) < bd) { bd = vdist(act[i].pos, P.pos); bi = i; }
        if (bi >= 0) { act[bi].state = AS_TIED; P.pos = find_free((Vector2){act[bi].pos.x - 10, act[bi].pos.y + 2}, 20); fprintf(stderr, "TIENEAR %d %s\n", bi, act[bi].name[0] ? act[bi].name : ADEF[act[bi].type].name); }
    }
    else if (sscanf(c, "actst:%d", &n) == 1 && n >= 0 && n < MAX_ACT) fprintf(stderr, "ACTST %d st %d prompt '%s' carry %d\n", n, act[n].state, interact_prompt(), P.carry);
    else if (!strcmp(c, "carry")) {
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].state == AS_TIED && (act[i].flags & AF_TARGET)) { act[i].state = AS_CARRIED; P.carry = i; fprintf(stderr, "CARRY %s\n", act[i].name); break; }
    }
    else if (!strcmp(c, "turnin")) bounty_turn_in(nearest_town(P.pos, true));
    else if (!strcmp(c, "acts")) {
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && vdist(act[i].pos, P.pos) < 400) fprintf(stderr, "ACT %d %s st %d hp %.0f/%.0f fl %x d %.0f sees %d\n", i, act[i].name[0] ? act[i].name : ADEF[act[i].type].name, act[i].state, act[i].hp, act[i].hpMax, act[i].flags, vdist(act[i].pos, P.pos), act[i].sees);
    }
    else if (!strcmp(c, "blds")) {
        int nt = nearest_town(P.pos, false);
        for (int i = 0; i < nbld; i++) if (bld[i].town == nt) fprintf(stderr, "BLD %d kind %d role %d at %d,%d size %dx%d door %d,%d\n", i, bld[i].kind, bld[i].role, bld[i].x, bld[i].y, bld[i].w, bld[i].h, bld[i].doorX, bld[i].y + bld[i].h - 1);
        fprintf(stderr, "TOWN %s stable %d,%d doc %d,%d jail %d,%d\n", towns[nt].name, towns[nt].stableX, towns[nt].stableY, towns[nt].docX, towns[nt].docY, towns[nt].jailX, towns[nt].jailY);
    }
    else if (!strcmp(c, "vehs")) {
        for (int i = 0; i < MAX_VEH; i++) if (veh[i].on) fprintf(stderr, "VEH %d kind %d at tile %.0f,%.0f spd %.0f driver %d fireCd %.1f t %.1f wp %d owner %d park %d\n", i, veh[i].kind, veh[i].pos.x / TILE, veh[i].pos.y / TILE, veh[i].spd, veh[i].driver, veh[i].fireCd, veh[i].t, veh[i].wp, veh[i].owner, veh[i].park);
        for (int i = 0; i < MAX_HORSE; i++) if (horses[i].on) fprintf(stderr, "HORSE %d breed %d owner %d at tile %.0f,%.0f rider %d\n", i, horses[i].breed, horses[i].owner, horses[i].pos.x / TILE, horses[i].pos.y / TILE, horses[i].rider);
    }
    else if (sscanf(c, "balbot:%d", &n) == 1) tBal = n;
    else if (!strcmp(c, "tpcliff")) {
        int px = (int)(P.pos.x / TILE), py = (int)(P.pos.y / TILE);
        for (int r = 1; r < 60; r++)
            for (int y = py - r; y <= py + r; y++)
                for (int x = px - r; x <= px + r; x++) {
                    if (x < 2 || y < 2 || x >= MAP_W - 2 || y >= MAP_H - 3) continue;
                    if (wal[y + 1][x] == W_CLIFF && wal[y + 1][x + 1] == W_CLIFF && wal[y + 1][x - 1] == W_CLIFF && !tsolid(x, y) && !tsolid(x, y - 1) && !obj[y][x]) { P.pos = (Vector2){x * TILE + 8, y * TILE + 11}; update_camera(0, true); fprintf(stderr, "CLIFF %d,%d\n", x, y); return; }
                }
    }
    else if (!strcmp(c, "neartgt")) {
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && (act[i].flags & AF_TARGET) && act[i].alive) { P.pos = find_free((Vector2){act[i].pos.x - 80, act[i].pos.y + 6}, 30); update_camera(0, true); fprintf(stderr, "NEAR %s at %.0f,%.0f bld %d\n", act[i].name, act[i].pos.x / TILE, act[i].pos.y / TILE, act[i].bld); }
    }
    else if (!strcmp(c, "event")) G.eventT = 0;
    else if (sscanf(c, "bounty:%d", &n) == 1) G.bounty = (float)n;
    else if (!strcmp(c, "aimduel")) { if (G.duel) { testAimOn = true; testAimW = (Vector2){act[G.duelFoe].pos.x, act[G.duelFoe].pos.y - 7}; } }
    else if (!strcmp(c, "tpwild")) {
        for (int i = 0; i < MAX_HORSE; i++) if (horses[i].on && horses[i].owner == HO_WILD) { P.pos = (Vector2){horses[i].pos.x - 14, horses[i].pos.y + 2}; update_camera(0, true); fprintf(stderr, "WILD %d breed %d\n", i, horses[i].breed); break; }
    }
    else if (!strcmp(c, "tpcoach")) {
        for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && veh[i].kind == VK_COACH) { P.pos = find_free((Vector2){veh[i].pos.x - 20, veh[i].pos.y + 46}, 60); update_camera(0, true); spawnNow = true; testAimOn = true; testAimW = (Vector2){veh[i].pos.x, veh[i].pos.y - 10}; break; }
    }
    else if (!strcmp(c, "mus")) { char b[200]; music_debug(b, sizeof b); fprintf(stderr, "MUSDBG t%.1f clock %.1f region %s town %d inside %d heat %d combat %.1f boss %.1f | %s\n", gtime, G.clock, region_name(P.pos), G.curTown, (int)P.inside, G.heat, G.combatT, G.bossT, b); }
    else if (!strcmp(c, "sting")) music_sting(MU_ST_WIN);
    else if (!strcmp(c, "nosticky")) music_sticky(-1);
    else if (!strcmp(c, "win")) game_win();
    else if (!strncmp(c, "heatset:", 8)) { G.heat = atoi(c + 8); G.seenT = 0; }
    else if (!strcmp(c, "combat")) G.combatT = 6;
    else if (!strncmp(c, "bossmus:", 8)) { G.bossT = 4; G.bossType = atoi(c + 8); }
    else if (!strcmp(c, "pois")) { for (int k = 0; k < npoi; k++) fprintf(stderr, "POI %d %s kind %d tier %d story %d at %d,%d\n", k, pois[k].name, pois[k].kind, pois[k].tier, pois[k].story, pois[k].x, pois[k].y); }
    else if (!strncmp(c, "tppoi:", 6)) { int k = atoi(c + 6); if (k >= 0 && k < npoi) { P.pos = find_free((Vector2){pois[k].x * TILE + 8.f, (pois[k].y + 3) * TILE + 8.f}, 80); P.inside = false; fprintf(stderr, "TPPOI %s\n", pois[k].name); } }
    else if (!strncmp(c, "tptown:", 7)) { int k = atoi(c + 7); if (k >= 0 && k < NTOWN) { P.pos = find_free((Vector2){towns[k].x * TILE + 8.f, towns[k].y * TILE + 8.f}, 120); P.inside = false; update_camera(0, true); spawnNow = true; } }
    else if (!strncmp(c, "tpbld:", 6)) {
        // tpbld:<town>,<role> or tpbld:-1,<kind> for the first building of that kind anywhere
        int tw = 0, ro = 0, skip = 0;
        sscanf(c + 6, "%d,%d,%d", &tw, &ro, &skip);
        for (int i = 0; i < nbld; i++) {
            if (tw >= 0 ? (bld[i].town != tw || bld[i].role != ro) : bld[i].kind != ro) continue;
            if (skip-- > 0) continue;
            P.pos = (Vector2){(bld[i].x + bld[i].w / 2) * TILE + 8.f, (bld[i].y + bld[i].h / 2) * TILE + 8.f};
            fprintf(stderr, "TPBLD %d kind %d role %d town %d\n", i, bld[i].kind, bld[i].role, bld[i].town);
            break;
        }
    }
    else if (!strcmp(c, "quiet")) { actors_clear_far(); G.eventT = 1e9f; }
    else if (!strcmp(c, "tracklast")) { for (int i = MAX_ACT - 1; i >= 0; i--) if (act[i].on && act[i].faction == FA_ANIMAL) { tTrack = i; break; } }
    else if (!strncmp(c, "item:", 5)) { int it = 0, n = 1; sscanf(c + 5, "%d,%d", &it, &n); int left = inv_add(it, n); fprintf(stderr, "ITEM %s x%d left %d used %d/%d\n", ITEM[it].name, n, left, inv_used(), inv_cap()); }
    else if (!strcmp(c, "inv")) { fprintf(stderr, "INV %d/%d:", inv_used(), inv_cap()); for (int i = 0; i < MAX_INV; i++) if (P.inv[i].item) fprintf(stderr, " %s x%d", ITEM[P.inv[i].item].name, P.inv[i].n); fprintf(stderr, " | money %d hp %.0f\n", P.money, P.hp); }
    else if (!strcmp(c, "openinv")) inv_open();
    else if (!strcmp(c, "bags")) P.satchel = P.backpack = true;
    else if (!strncmp(c, "tpore", 5)) {
        // nearest ore vein (or tree with tpore:t) to the player
        int want = c[5] == ':' && c[6] == 't';
        int px = (int)(P.pos.x / TILE), py = (int)(P.pos.y / TILE), bx = -1, by = -1; float bd = 1e9f;
        for (int y = 4; y < MAP_H - 5; y++) for (int x = 4; x < MAP_W - 4; x++) {
            int o = obj[y][x];
            bool hit = want ? (o == PR_MESQUITE || o == PR_CACTUS1 || o == PR_JOSHUA) && !(tfl[y][x] & TF_TOWN) : (o >= PR_ORE_COAL && o <= PR_ORE_GOLD);
            if (!hit) continue;
            float d = hypotf((float)(x - px), (float)(y - py));
            if (d < bd && !blocked_at((Vector2){(x - 1) * TILE + 6.f, y * TILE + 12.f}, 4)) { bd = d; bx = x; by = y; }
        }
        if (bx >= 0) { P.pos = (Vector2){(bx - 1) * TILE + 6.f, by * TILE + 12.f}; update_camera(0, true); fprintf(stderr, "TPORE prop %d at %d,%d dist %.0f\n", obj[by][bx], bx, by, bd); }
    }
    else if (!strcmp(c, "orecount")) { int n[8] = {0}; for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) { int o = obj[y][x]; if (o >= PR_ORE_COAL && o <= PR_ORE_GOLD) n[o - PR_ORE_COAL]++; } fprintf(stderr, "ORECOUNT coal %d copper %d iron %d silver %d gold %d\n", n[0], n[1], n[2], n[3], n[4]); }
    else if (sscanf(c, "tpreg:%d", &n) == 1) {
        // open ground well inside a region
        for (unsigned k = 0; k < 20000; k++) {
            unsigned h = k * 7919u + (unsigned)n * 104729u; h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16;
            int x = 8 + (int)(h % (MAP_W - 16)), y = 8 + (int)((h >> 12) % (MAP_H - 16));
            Vector2 p = {x * TILE + 8.f, y * TILE + 8.f};
            if (region_index(p) != n || town_at(p) >= 0 || !nav_pass(x, y) || ter[y][x] == T_WATER) continue;
            bool ok = true;
            for (int i = 0; i < NTOWN && ok; i++) ok = hypotf(towns[i].x - x, towns[i].y - y) > towns[i].r + 40;
            for (int i = 0; i < npoi && ok; i++) ok = hypotf(pois[i].x - x, pois[i].y - y) > 30;
            if (!ok) continue;
            P.pos = find_free(p, 30); P.inside = false;
            fprintf(stderr, "TPREG %d %s at %d,%d\n", n, region_name(P.pos), x, y);
            break;
        }
    }
    else if (!strcmp(c, "wildsum")) {
        int cnt[AT_COUNT] = {0}, tot = 0;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].wild && act[i].state != AS_DEAD) { cnt[act[i].type]++; tot++; }
        fprintf(stderr, "WILDSUM %s: %d =", region_name(P.pos), tot);
        for (int k = 0; k < AT_COUNT; k++) if (cnt[k]) fprintf(stderr, " %s %d", ADEF[k].name, cnt[k]);
        int used = 0; for (int i = 0; i < MAX_ACT; i++) used += act[i].on;
        fprintf(stderr, " | actors in use %d\n", used);
    }
    else if (!strcmp(c, "wild")) { int n = 0; for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].wild) { n++; fprintf(stderr, "  WILD %s st %d d %.0f hp %.0f\n", ADEF[act[i].type].name, act[i].state, vdist(act[i].pos, P.pos), act[i].hp); } fprintf(stderr, "WILDCOUNT %d\n", n); }
    else if (!strcmp(c, "townstat")) {
        int n = 0, walking = 0, inside = 0, late = 0, noroute = 0;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *q = &act[i];
            if (!q->on || !town_stroller(q)) continue;
            n++;
            bool in = bldAt[(int)(q->pos.y / TILE)][(int)(q->pos.x / TILE)] != 0;
            walking += q->state == AS_WANDER; inside += in; late += q->state == AS_WANDER && q->lingerT > 30; noroute += q->state == AS_WANDER && q->pathState == 2;
            if (getenv("DG_TOWNV")) fprintf(stderr, "  STROLL %-20s %-18s st %d spot %3d path %d/%d ps %d at %d,%d -> %d,%d linger %.0f stT %.0f %s\n", q->name, actor_job(q), q->state, q->spot, q->pathI, q->pathN, q->pathState,
                                            (int)(q->pos.x / TILE), (int)(q->pos.y / TILE), (int)(q->tgt.x / TILE), (int)(q->tgt.y / TILE), q->lingerT, q->stT, in ? "indoors" : "");
        }
        fprintf(stderr, "TOWNSTAT clock %.1f strollers %d walking %d indoors %d overdue %d noroute %d\n", G.clock, n, walking, inside, late, noroute);
    }
    else if (sscanf(c, "tpick:%d", &n) == 1) talk_test(n);
    else if (!strncmp(c, "treerun", 7)) {
        // a runabout at full tilt into the nearest tree with a clear run-up to its west
        int kind = c[7] == ':' ? atoi(c + 8) : VK_RUNABOUT;
        int px = (int)(P.pos.x / TILE), py = (int)(P.pos.y / TILE), bx = -1, by = -1;
        float bd = 1e9f;
        for (int y = py - 60; y <= py + 60; y++)
            for (int x = px - 60; x <= px + 60; x++) {
                if (x < 12 || y < 4 || x >= MAP_W - 4 || y >= MAP_H - 4) continue;
                int o = obj[y][x];
                if (o != PR_DEADTREE && o != PR_JOSHUA && o != PR_MESQUITE && o != PR_PALM && o != PR_CACTUS1 && o != PR_CACTUS2) continue;
                bool clear = true;
                for (int k = 1; k <= 10 && clear; k++) for (int dy = -1; dy <= 1; dy++) { int q = obj[y + dy][x - k]; if (tsolid(x - k, y + dy) || bldAt[y + dy][x - k] || (q && PROPDEF[q].col >= 1 && q != PR_ROCK1 && q != PR_ROCK2 && q != PR_ROCK3 && q != PR_YUCCA && q != PR_BARRELCAC && q != PR_PEAR)) clear = false; }
                float d = hypotf(x - px, y - py);
                if (clear && d < bd) { bd = d; bx = x; by = y; }
            }
        if (bx >= 0) {
            Vector2 at = {bx * TILE + 8.f - 150, by * TILE + 11.f};
            int v = veh_spawn(kind, at, 1);
            if (v >= 0) {
                P.pos = at; player_enter_veh(v);
                veh[v].dir = (Vector2){1, 0}; veh[v].spd = VDEF[kind].top; veh[v].face = 1;
                testMove = (Vector2){1, 0};
                update_camera(0, true);
            }
            fprintf(stderr, "TREERUN kind %d tree %d at %d,%d\n", kind, obj[by][bx], bx, by);
        } else fprintf(stderr, "TREERUN none\n");
    }
    else if (!strcmp(c, "tline")) talk_test(-1);
    else if (!strcmp(c, "talk")) {
        float bd = 400; int bi = -1;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on && talk_ok(&act[i]) && vdist(act[i].pos, P.pos) < bd && !bldAt[(int)(act[i].pos.y / TILE)][(int)(act[i].pos.x / TILE)]) { bd = vdist(act[i].pos, P.pos); bi = i; }
        if (bi >= 0) { P.pos = find_free((Vector2){act[bi].pos.x - 18, act[bi].pos.y + 2}, 30); update_camera(0, true); talk_start(bi); fprintf(stderr, "TALK %s (%s)\n", act[bi].name, actor_job(&act[bi])); }
    }
    else if (!strncmp(c, "gun:", 4)) {
        int w = atoi(c + 4);
        if (wpn_is_gun(w)) { give_gun(w, true); P.wcur = WDEF[w].slot; P.mag[w] = WDEF[w].mag; P.ammo[0] = P.ammo[1] = P.ammo[2] = P.ammo[3] = 500; P.reloadT = 0; P.fireCd = 0; fprintf(stderr, "GUN %d %s\n", w, WDEF[w].name); }
    }
    else if (sscanf(c, "setammo:%d", &n) == 1) { for (int k = 0; k < 4; k++) P.ammo[k] = n; }
    else if (!strcmp(c, "worldhash")) {
        unsigned h = 2166136261u;
        const unsigned char *arr[] = {(const unsigned char *)ter, (const unsigned char *)wal, (const unsigned char *)obj, (const unsigned char *)tfl, (const unsigned char *)bldAt};
        size_t sz[] = {sizeof ter, sizeof wal, sizeof obj, sizeof tfl, sizeof bldAt};
        for (int a = 0; a < 5; a++) { unsigned ha = 2166136261u; for (size_t i = 0; i < sz[a]; i++) ha = (ha ^ arr[a][i]) * 16777619u; fprintf(stderr, "WHASH %d %08x\n", a, ha); h ^= ha; }
        fprintf(stderr, "WHASH all %08x nbld %d npoi %d nspawn %d\n", h, nbld, npoi, nspawn);
    }
    else if (!strcmp(c, "gamenew")) game_new();
    else if (!strcmp(c, "cross")) country_cross();
    else if (sscanf(c, "weather:%d", &n) == 1) { weather_force(n); fprintf(stderr, "WEATHER %d\n", n); }
    else if (!strcmp(c, "wx")) fprintf(stderr, "WX %s amt %.2f storm %.2f vis %.0f ai %.2f\n", weather_name(), weather_amount(), weather_storm(), weather_vis(), weather_ai_sight());
    else if (!strcmp(c, "tunnel")) { Vector2 m = tunnel_mouth_pos(); P.pos = find_free((Vector2){m.x, m.y + (worldCountry ? -60 : 60)}, 40); update_camera(0, true); fprintf(stderr, "TUNNEL at %.0f,%.0f\n", P.pos.x / TILE, P.pos.y / TILE); }
    else if (!strcmp(c, "gamecont")) game_continue();
    else if (!strcmp(c, "allguns")) { for (int k = 0; k < GUN_ORDER_N; k++) P.owned[GUN_ORDER[k]] = true; fprintf(stderr, "ALLGUNS %d\n", GUN_ORDER_N); }
    else if (!strcmp(c, "guntable")) {
        for (int k = 0; k < GUN_ORDER_N; k++) {
            const WeaponDef *d = &WDEF[GUN_ORDER[k]];
            float burst = d->mag / d->rate, cyc = burst + d->reload;
            fprintf(stderr, "GT %-18s slot %d $%-5d dmg %3dx%-2d rate %4.1f mag %2d  dps %5.0f  sustained %5.0f  range %3.0f stock %2d %s\n", d->name, d->slot, d->price, d->dmg, d->pellets, d->rate, d->mag,
                    d->dmg * d->pellets * d->rate, d->dmg * d->pellets * d->mag / cyc, d->range, d->stock, (d->flags & WF_UNIQUE) ? "unique" : "");
        }
    }
    else if (!strncmp(c, "spawnat:", 8)) {
        int ty = AT_BANDIT, dx = 80, dy = 0;
        sscanf(c + 8, "%d,%d,%d", &ty, &dx, &dy);
        int ai = actor_spawn(ty, find_free((Vector2){P.pos.x + dx, P.pos.y + dy}, 40));
        if (ai >= 0) { actor_alert(&act[ai], P.pos); tTrack = ai; fprintf(stderr, "SPAWNAT %d %s hp %.0f\n", ai, ADEF[ty].name, act[ai].hp); }
    }
    else if (!strncmp(c, "ropefoe:", 8)) { if (tTrack >= 0) { act[tTrack].roped = act[tTrack].stun = (float)atof(c + 8); fprintf(stderr, "ROPED %s\n", ADEF[act[tTrack].type].name); } }
    else if (!strncmp(c, "foehp:", 6)) { if (tTrack >= 0) act[tTrack].hp = act[tTrack].hpMax * (float)atof(c + 6); }
    else if (!strcmp(c, "dyncount")) { extern int dbgEnemyDyn; fprintf(stderr, "DYNCOUNT %d t %.1f\n", dbgEnemyDyn, gtime); }
    else if (!strncmp(c, "navtest:", 8)) {
        // navtest:<count>,<actor type>,<min r>,<max r>: ring of chasers around the player, see navres
        int cnt = 12, ty = AT_KNIFER, r0 = 120, r1 = 280;
        sscanf(c + 8, "%d,%d,%d,%d", &cnt, &ty, &r0, &r1);
        actors_clear_far();
        G.devGod = 1;
        navN = 0;
        for (int k = 0; k < cnt && navN < 64; k++) {
            float ang = k * 6.2832f / cnt + 0.2f, r = r0 + (r1 - r0) * ((k * 7) % cnt) / (float)cnt;
            Vector2 q = find_free((Vector2){P.pos.x + cosf(ang) * r * 1.3f, P.pos.y + sinf(ang) * r}, 60);
            int ai = actor_spawn(ty, q);
            if (ai < 0) continue;
            act[ai].flags |= AF_PURSUER;
            actor_alert(&act[ai], P.pos);
            navId[navN] = ai; navFrom[navN] = q; navBest[navN] = 1e9f; navN++;
        }
        fprintf(stderr, "NAVTEST spawned %d of type %d around tile %d,%d\n", navN, ty, (int)(P.pos.x / TILE), (int)(P.pos.y / TILE));
    }
    else if (!strcmp(c, "navres")) {
        int ok = 0;
        for (int k = 0; k < navN; k++) {
            Actor *q = &act[navId[k]];
            if (navBest[k] < 30) { ok++; continue; }
            int tx = (int)(q->pos.x / TILE), ty = (int)(q->pos.y / TILE);
            fprintf(stderr, "  NAVFAIL from tile %d,%d now %d,%d (%.0f,%.0f) on %d st %d dist %.0f best %.0f obj here %d around:", (int)(navFrom[k].x / TILE), (int)(navFrom[k].y / TILE), tx, ty, q->pos.x, q->pos.y, q->on, q->state, vdist(q->pos, P.pos), navBest[k], obj[ty][tx]);
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) fprintf(stderr, " %d%s", obj[ty + dy][tx + dx], tsolid(tx + dx, ty + dy) ? "#" : "");
            fprintf(stderr, "\n");
            if (getenv("DG_NAVMAP")) {
                extern int flow_dist_at(int tx, int ty);
                extern void ai_debug(Actor *a, char *out, int n);
                char dbg[400]; ai_debug(q, dbg, sizeof dbg); fprintf(stderr, "    %s\n", dbg);
                int ptx = (int)(P.pos.x / TILE), pty = (int)(P.pos.y / TILE);
                for (int yy = ty - 9; yy <= ty + 9; yy++) {
                    fprintf(stderr, "    ");
                    for (int xx = tx - 16; xx <= tx + 16; xx++) {
                        int fd = flow_dist_at(xx, yy);
                        char ch = xx == tx && yy == ty ? 'A' : xx == ptx && yy == pty ? 'P' : tsolid(xx, yy) ? (wal[yy][xx] ? '#' : 'o') : obj[yy][xx] && PROPDEF[obj[yy][xx]].col ? 'c' : fd > 20000 ? '?' : (tfl[yy][xx] & TF_DOOR) ? 'D' : bldAt[yy][xx] ? ',' : '.';
                        fputc(ch, stderr);
                    }
                    fprintf(stderr, "\n");
                }
            }
        }
        fprintf(stderr, "NAVRES reached %d of %d\n", ok, navN);
    }
    else if (!strcmp(c, "info")) {
        int na = 0, nf = 0, nh = 0, nv = 0, np = 0;
        for (int i = 0; i < MAX_ACT; i++) if (act[i].on) { na++; nf += act[i].state == AS_FIGHT || act[i].state == AS_HUNT; }
        for (int i = 0; i < MAX_HORSE; i++) nh += horses[i].on;
        for (int i = 0; i < MAX_VEH; i++) nv += veh[i].on;
        for (int i = 0; i < MAX_PICK; i++) np += pick[i].on;
        fprintf(stderr, "INFO pos %.0f,%.0f (tile %d,%d) hp %.0f money %d heat %d bounty %.0f actors %d fighting %d horses %d veh %d picks %d town %d ch %d st0 %d kills %d ui %d clock %.1f carry %d horse %d veh %d inside %d loot %d honor %d bank %d gold %d dyn %d duel %d/%.2f state %d paused %d msgT %.1f deaths %d tonics %d mag %d\n",
                P.pos.x, P.pos.y, (int)(P.pos.x / TILE), (int)(P.pos.y / TILE), P.hp, P.money, G.heat, G.bounty, na, nf, nh, nv, np, t, G.chapter, bounties[0].state, G.kills, G.ui, G.clock, P.carry, P.horse, P.veh, (int)P.inside, G.loot, (int)G.honor, G.bank, P.gold, P.dynamite, G.duel, G.duelT, G.state, (int)G.paused, G.msgT, G.deaths, P.tonics, P.mag[cur_wpn()]);
    }
}

void test_bot(void) {
    Actor *best = NULL;
    float bd = 240;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !actor_hostile(a)) continue;
        float d = vdist(a->pos, P.pos);
        if (d < bd && line_clear((Vector2){P.pos.x, P.pos.y - 6}, (Vector2){a->pos.x, a->pos.y - 6})) { bd = d; best = a; }
    }
    testAimOn = true;
    if (G.duel) { testAimW = (Vector2){act[G.duelFoe].pos.x, act[G.duelFoe].pos.y - 7}; testFire = false; testMove = (Vector2){0, 0}; return; }   // DG_DUELBOT does the clicking
    static int botDodgeCd;
    if (botDodgeCd > 0) botDodgeCd--;
    if (P.hp < P.hpMax * 0.4f && P.tonics > 0) tk[KEY_T] = 6;
    if (best) {
        testAimW = (Vector2){best->pos.x, best->pos.y - 6};
        testFire = true;
        // long gun at range, sidearm up close; dynamite on armour
        int want = P.slot[1] >= 0 && bd > 120 && (P.mag[P.slot[1]] > 0 || P.ammo[WDEF[P.slot[1]].ammo] > 0) ? 1 : 0;
        if (best->type == AT_IKE && P.dynamite > 0 && bd < 170) want = 2;
        for (int v = 0; v < MAX_VEH; v++) if (veh[v].on && veh[v].kind == VK_WAR && veh[v].driver >= 0 && P.dynamite > 0 && vdist(veh[v].pos, P.pos) < 180) { want = 2; testAimW = veh[v].pos; }
        if (P.wcur != want && P.reloadT <= 0) P.wcur = want;
        float rng = WDEF[cur_wpn()].range * 0.7f;
        testMove = bd < 50 ? Vector2Normalize(Vector2Subtract(P.pos, best->pos)) : bd > rng ? Vector2Normalize(Vector2Subtract(best->pos, P.pos)) : (Vector2){0, 0};
    } else {
        testFire = false;
        Vector2 o;
        if (objective_pos(&o) && vdist(o, P.pos) > 24) {
            Vector2 d = Vector2Normalize(Vector2Subtract(o, P.pos));
            static short bpx[40], bpy[40];
            static int bpn, bpi, bpCd;
            static Vector2 bpGoal;
            if (bpCd > 0) bpCd--;
            if (!walk_clear_r(P.pos, o, 4.5f) && vdist(o, P.pos) < 900) {
                if (bpCd <= 0 || vdist(bpGoal, o) > 24 || bpi >= bpn) { bpn = nav_find(P.pos, o, bpx, bpy, 40); bpi = 0; bpGoal = o; bpCd = 90; }
                while (bpi < bpn && vdist((Vector2){bpx[bpi] * TILE + 8.f, bpy[bpi] * TILE + 8.f}, P.pos) < 8) bpi++;
                if (bpi < bpn) d = Vector2Normalize(Vector2Subtract((Vector2){bpx[bpi] * TILE + 8.f, bpy[bpi] * TILE + 8.f}, P.pos));
            } else bpn = 0;
            Vector2 probe = {P.pos.x + d.x * 14, P.pos.y + d.y * 14};
            if (solid_at(probe.x, probe.y)) d = (Vector2){-d.y, d.x};
            testMove = d;
            testAimW = Vector2Add(P.pos, Vector2Scale(d, 40));
        } else testMove = (Vector2){0, 0};
    }
    // step out of blast circles like anybody would
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on || b->kind != BU_DYNAMITE) continue;
        Vector2 land = b->life > 0 ? b->start : b->pos;
        float d = vdist(land, P.pos);
        if (d < 62) { testMove = d < 1 ? (Vector2){1, 0} : Vector2Normalize(Vector2Subtract(P.pos, land)); break; }
    }
    if (G.ui == UI_DIALOG) test_cmd("dlg");
    if (G.state == ST_DEAD && G.deathT > 2) player_respawn();
}

#include "game.h"

Texture2D mapTex;
static const short GNDS[T_COUNT] = {SP_GND0, SP_GND1, SP_GND2, SP_GND3, SP_GND4, SP_GND5, SP_GND6, SP_GND7, SP_GND8, SP_GND9, SP_GND10, SP_GND11, SP_GND12, SP_GND13, SP_GND14, SP_GND15, SP_GND16, SP_GND17, SP_GND18, SP_GND19, SP_GND20, SP_GND21};
static const unsigned char GNDN[T_COUNT] = {SP_GND0_N, SP_GND1_N, SP_GND2_N, SP_GND3_N, SP_GND4_N, SP_GND5_N, SP_GND6_N, SP_GND7_N, SP_GND8_N, SP_GND9_N, SP_GND10_N, SP_GND11_N, SP_GND12_N, SP_GND13_N, SP_GND14_N, SP_GND15_N, SP_GND16_N, SP_GND17_N, SP_GND18_N, SP_GND19_N, SP_GND20_N, SP_GND21_N};
static const short EDGE[T_COUNT] = {0, SP_EDGE1, SP_EDGE2, SP_EDGE3, SP_EDGE4, SP_EDGE5, SP_EDGE6, SP_EDGE7, SP_EDGE8, 0, 0, 0, 0, SP_EDGE13, SP_EDGE14, SP_EDGE15, SP_EDGE16, SP_EDGE17, SP_EDGE18, SP_EDGE19, SP_EDGE20, SP_EDGE21};
// which natural ground laps over which at a border (higher over lower); -1 for floors, which never blend
static const signed char ERANK[T_COUNT] = {0, 10, 20, 30, 40, 50, 60, 70, 80, -1, -1, -1, -1, 5, 45, 42, 72, 64, 66, 78, 69, 41};
static const short CAPS[5] = {SP_CAP0, SP_CAP1, SP_CAP2, SP_CAP3, SP_CAP4}, FACES[5] = {SP_FACE0, SP_FACE1, SP_FACE2, SP_FACE3, SP_FACE4};

static inline bool inb(int x, int y) { return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H; }

bool tsolid(int tx, int ty) {
    if (!inb(tx, ty)) return true;
    if (wal[ty][tx] || ter[ty][tx] == T_WATER) return true;
    int o = obj[ty][tx];
    if (o) {
        int c = PROPDEF[o].col;
        if (c >= 3 && !(o == PR_VAULT && ost[ty][tx])) return true;
    }
    return false;
}

bool thigh(int tx, int ty) {
    if (!inb(tx, ty)) return true;
    if (wal[ty][tx]) return true;
    int o = obj[ty][tx];
    return o && PROPDEF[o].col == 4 && !(o == PR_VAULT && ost[ty][tx]);
}

bool solid_at(float x, float y) { return tsolid((int)floorf(x / TILE), (int)floorf(y / TILE)); }

static inline Vector2 prop_center(int tx, int ty) { return (Vector2){tx * TILE + PROPDEF[obj[ty][tx]].wt * 8.f, ty * TILE + 11.f}; }

// Hooves and wheels go over rocks, yuccas and the low cactus; trees and the tall saguaros stop them,
// unless a motor or a war wagon hits one fast enough to put it on the ground.
static int passMode;   // 0 on foot; 1 hooves and wheels; 2 wheels that could knock a tree down
static int treeX = -1, treeY = -1;
static bool rides_over(int o) { return o == PR_ROCK1 || o == PR_ROCK2 || o == PR_ROCK3 || o == PR_YUCCA || o == PR_BARRELCAC || o == PR_PEAR || o == PR_STUMP || o == PR_CACTSTUMP; }
static bool tree_like(int o) { return o == PR_DEADTREE || o == PR_JOSHUA || o == PR_MESQUITE || o == PR_PALM || o == PR_CACTUS1 || o == PR_CACTUS2 || o == PR_CACTUS3; }

static bool blocked(float x, float y, float r) {
    int x0 = (int)floorf((x - r) / TILE), x1 = (int)floorf((x + r) / TILE), y0 = (int)floorf((y - r) / TILE), y1 = (int)floorf((y + r) / TILE);
    for (int ty = y0; ty <= y1; ty++)
        for (int tx = x0; tx <= x1; tx++)
            if (tsolid(tx, ty)) return true;
    for (int ty = y0 - 1; ty <= y1 + 1; ty++)
        for (int tx = x0 - 1; tx <= x1 + 1; tx++) {
            if (!inb(tx, ty)) continue;
            int o = obj[ty][tx];
            if (!o) continue;
            int c = PROPDEF[o].col;
            if (c != 1 && c != 2) continue;
            if (passMode && rides_over(o)) continue;
            Vector2 pc = prop_center(tx, ty);
            float rr = r * 0.8f + PROPDEF[o].rad;
            if ((x - pc.x) * (x - pc.x) + (y - pc.y) * (y - pc.y) < rr * rr) {
                if (passMode == 2 && tree_like(o)) { treeX = tx; treeY = ty; }
                return true;
            }
        }
    return false;
}

bool move_ride(Vector2 *p, Vector2 d, float r) { passMode = 1; bool h = move_circle(p, d, r); passMode = 0; return h; }
bool slide_ride(Vector2 *p, Vector2 d, float r) { passMode = 1; bool h = move_slide(p, d, r); passMode = 0; return h; }

// 0 clear, 1 stopped by something, 2 ran a tree down and kept going
int move_wheels(Vector2 *p, Vector2 d, float r, float spd, int kind) {
    bool motor = !veh_horsed(kind);
    float need = kind == VK_WAR ? 110.f : 165.f;   // flat out: a heavy war wagon needs less of it
    passMode = motor && fabsf(spd) >= need ? 2 : 1;
    treeX = -1;
    Vector2 start = *p;
    bool h = move_circle(p, d, r);
    int res = h ? 1 : 0;
    if (h && passMode == 2 && treeX >= 0) {
        prop_knockdown(treeX, treeY, d);
        *p = start;
        passMode = 1;
        move_circle(p, d, r);
        res = 2;
    }
    passMode = 0;
    return res;
}

bool move_circle(Vector2 *p, Vector2 d, float r) {
    bool hit = false;
    float len = hypotf(d.x, d.y);
    int steps = (int)(len / 5.f) + 1;
    Vector2 st = {d.x / steps, d.y / steps};
    for (int i = 0; i < steps; i++) {
        if (!blocked(p->x + st.x, p->y, r)) p->x += st.x; else hit = true;
        if (!blocked(p->x, p->y + st.y, r)) p->y += st.y; else hit = true;
    }
    return hit;
}

// like move_circle, but when walking straight into a corner it eases sideways toward the nearest gap
bool move_slide(Vector2 *p, Vector2 d, float r) {
    Vector2 b = *p;
    bool hit = move_circle(p, d, r);
    float len = hypotf(d.x, d.y);
    if (!hit || len < 0.001f || vdist(b, *p) > len * 0.5f) return hit;
    bool vert = fabsf(d.y) > fabsf(d.x) * 2, horz = fabsf(d.x) > fabsf(d.y) * 2;
    if (!vert && !horz) return hit;
    for (int k = 2; k <= 10; k++)
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            float ox = vert ? sgn * k : (d.x > 0 ? 3.f : -3.f), oy = vert ? (d.y > 0 ? 3.f : -3.f) : sgn * k;
            if (blocked(p->x + ox, p->y + oy, r)) continue;
            Vector2 side = vert ? (Vector2){sgn * len, 0} : (Vector2){0, sgn * len};
            if (!blocked(p->x + side.x, p->y + side.y, r)) { p->x += side.x; p->y += side.y; }
            return hit;
        }
    return hit;
}

bool line_clear(Vector2 a, Vector2 b) {
    float len = vdist(a, b);
    int n = (int)(len / 5.f) + 1;
    for (int i = 1; i < n; i++) {
        float t = (float)i / n;
        float x = a.x + (b.x - a.x) * t, y = a.y + (b.y - a.y) * t;
        int tx = (int)floorf(x / TILE), ty = (int)floorf(y / TILE);
        if (thigh(tx, ty)) return false;
        if (inb(tx, ty) && obj[ty][tx] && PROPDEF[obj[ty][tx]].col == 2) {
            Vector2 pc = prop_center(tx, ty);
            if (hypotf(x - pc.x, y - pc.y) < PROPDEF[obj[ty][tx]].rad) return false;
        }
    }
    return true;
}

bool walk_clear(Vector2 a, Vector2 b) {
    float len = vdist(a, b);
    int n = (int)(len / 6.f) + 1;
    for (int i = 1; i <= n; i++) {
        float t = (float)i / n;
        if (blocked(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, 3.5f)) return false;
    }
    return true;
}

bool walk_clear_r(Vector2 a, Vector2 b, float r) {
    float len = vdist(a, b);
    int n = (int)(len / 4.f) + 1;
    for (int i = 1; i <= n; i++) {
        float t = (float)i / n;
        if (blocked(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, r)) return false;
    }
    return true;
}

bool blocked_at(Vector2 p, float r) { return blocked(p.x, p.y, r); }

float ray_wall(Vector2 a, float ang, float maxd) {
    float dx = cosf(ang), dy = sinf(ang);
    for (float d = 0; d < maxd; d += 4)
        if (thigh((int)floorf((a.x + dx * d) / TILE), (int)floorf((a.y + dy * d) / TILE))) return d;
    return maxd;
}

Vector2 find_free(Vector2 p, float maxr) {
    if (!blocked(p.x, p.y, 5)) return p;
    for (float r = 10; r <= maxr; r += 8)
        for (int k = 0; k < 12; k++) {
            float a = k * 0.5236f + r;
            Vector2 q = {p.x + cosf(a) * r, p.y + sinf(a) * r};
            if (!blocked(q.x, q.y, 5)) return q;
        }
    return p;
}

float terrain_speed(Vector2 p, int mode) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    if (!inb(tx, ty)) return 1;
    static const float FOOT[T_COUNT] = {0.95f, 0.85f, 1, 1, 0.95f, 0.92f, 1, 1.05f, 0.5f, 1, 1, 1, 1, 1, 0.95f, 0.95f, 1, 0.84f, 0.6f, 1, 1, 0.95f};
    static const float HORSE[T_COUNT] = {0.95f, 0.8f, 1, 1.05f, 0.85f, 0.92f, 1, 1.12f, 0.5f, 0.8f, 0.9f, 0.9f, 0.8f, 1, 0.88f, 0.85f, 1.04f, 0.84f, 0.6f, 0.96f, 1.06f, 0.88f};
    static const float CAR[T_COUNT] = {0.55f, 0.38f, 0.82f, 1.08f, 0.6f, 0.6f, 0.92f, 1.1f, 0.3f, 0.7f, 0.85f, 0.85f, 0.7f, 0.78f, 0.6f, 0.72f, 1.2f, 0.58f, 0.3f, 1, 0.95f, 0.62f};
    int t = ter[ty][tx];
    return mode == 0 ? FOOT[t] : mode == 1 ? HORSE[t] : CAR[t];
}

// ---------------------------------------------------------------- flow field toward the player
#define FW 100
#define FH 76
static short fdist[FH][FW];
static int fox, foy;
static float flowT;

static bool fpass(int tx, int ty) {
    if (tsolid(tx, ty)) return false;
    int o = obj[ty][tx];
    return !(o && (PROPDEF[o].col == 1 || PROPDEF[o].col == 2));
}

void flow_update(float dt) {
    flowT -= dt;
    if (flowT > 0) return;
    flowT = 0.3f;
    int ptx = (int)floorf(P.pos.x / TILE), pty = (int)floorf(P.pos.y / TILE);
    fox = ptx - FW / 2; foy = pty - FH / 2;
    memset(fdist, 0x7f, sizeof fdist);
    static short qx[FW * FH], qy[FW * FH];
    int qh = 0, qt = 0;
    fdist[FH / 2][FW / 2] = 0;
    qx[qt] = FW / 2; qy[qt++] = FH / 2;
    while (qh < qt) {
        int x = qx[qh], y = qy[qh++];
        int d = fdist[y][x] + 1;
        static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; k++) {
            int nx = x + DX[k], ny = y + DY[k];
            if (nx < 0 || ny < 0 || nx >= FW || ny >= FH || fdist[ny][nx] <= d) continue;
            if (!fpass(nx + fox, ny + foy)) continue;
            fdist[ny][nx] = (short)d;
            qx[qt] = (short)nx; qy[qt++] = (short)ny;
        }
    }
}

int flow_dist_at(int tx, int ty) {
    int x = tx - fox, y = ty - foy;
    return x < 0 || y < 0 || x >= FW || y >= FH ? -1 : fdist[y][x];
}

// one step down the field from a cell; diagonal steps never squeeze between two blocked cells
static bool flow_next(int x, int y, int *ox, int *oy) {
    if (x < 1 || y < 1 || x >= FW - 1 || y >= FH - 1) return false;
    int best = fdist[y][x], bx = 0, by = 0;
    if (best > 20000) {
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (fdist[y + dy][x + dx] < best) { best = fdist[y + dy][x + dx]; bx = dx; by = dy; }
        if (best > 20000) return false;
    } else {
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                if (!dx && !dy) continue;
                if (dx && dy && (fdist[y][x + dx] > 20000 || fdist[y + dy][x] > 20000)) continue;
                int v = fdist[y + dy][x + dx];
                if (v < best) { best = v; bx = dx; by = dy; }
            }
    }
    if (!bx && !by) return false;
    *ox = x + bx; *oy = y + by;
    return true;
}

// Which way a body of radius r should walk to reach the player round whatever is in between.
bool flow_dir_r(Vector2 from, float r, Vector2 *out) {
    int x = (int)floorf(from.x / TILE) - fox, y = (int)floorf(from.y / TILE) - foy;
    int nx, ny;
    if (!flow_next(x, y, &nx, &ny)) return false;
    Vector2 tgt = {(nx + fox) * TILE + 8.f, (ny + foy) * TILE + 8.f};
    if (fdist[y][x] < 20000 && !walk_clear_r(from, tgt, r)) {
        // cutting the corner from here would snag: square up on this tile first
        Vector2 own = {(x + fox) * TILE + 8.f, (y + foy) * TILE + 8.f};
        if (vdist(from, own) > 1.2f) tgt = own;
    } else {
        // aim further along while the line stays open, so the walk is not a staircase
        for (int k = 0; k < 4; k++) {
            int fx, fy;
            if (!flow_next(nx, ny, &fx, &fy)) break;
            Vector2 far = {(fx + fox) * TILE + 8.f, (fy + foy) * TILE + 8.f};
            if (!walk_clear_r(from, far, r)) break;
            tgt = far; nx = fx; ny = fy;
        }
    }
    float len = vdist(from, tgt);
    if (len < 0.01f) return false;
    *out = (Vector2){(tgt.x - from.x) / len, (tgt.y - from.y) / len};
    return true;
}

bool flow_dir(Vector2 from, Vector2 *out) { return flow_dir_r(from, 4.3f, out); }

bool propByNpc;   // a stray shot from somebody else: nobody's crime

// ---------------------------------------------------------------- props that react
static void prop_break(int tx, int ty) {
    int o = obj[ty][tx];
    Vector2 c = {tx * TILE + 8.f, ty * TILE + 8.f};
    obj[ty][tx] = 0;
    part_burst(c, 10, 70, 0.5f, 2.2f, o == PR_BARREL ? rgba(154, 106, 64, 255) : rgba(176, 138, 88, 255), PA_SQUARE);
    part_burst(c, 5, 40, 0.4f, 3, rgba(120, 90, 60, 255), PA_SHARD);
    sfx_at(SFX_wall, c, 0.5f, frange(0.9f, 1.1f));
    if (o != PR_TNT) {
        int r = rand() % 10;
        if (r < 3) cash_burst(c, irange(1, 4));
        else if (r < 5) pickup_add(PK_AMMO_P + rand() % 3, c, 0);
        else if (r == 5) pickup_add(PK_TONIC, c, 0);
        if (bldAt[ty][tx] && on_screen(c, 0) && !propByNpc) crime(CR_VANDAL, c);
    }
}

// props that are snow already, or too hot to keep it
static bool prop_snowed(int o) {
    switch (o) {
    case PR_SNOWROCK: case PR_DRIFT: case PR_ICESPIKE: case PR_SNOWMAN: case PR_IGLOO:
    case PR_TUNNEL: case PR_TUNNELN: case PR_FISHHOLE: case PR_CAMPFIRE: case PR_FIREPIT: case PR_STOVE: case PR_FALLS: case PR_CAVEMOUTH: return true;
    }
    return false;
}

bool prop_hit(int tx, int ty, float dmg, bool explosive) {
    if (!inb(tx, ty)) return false;
    int o = obj[ty][tx];
    if (!o) return false;
    int fl = PROPDEF[o].flags;
    if (fl & PF_EXPLO) {
        Vector2 c = {tx * TILE + 8.f, ty * TILE + 8.f};
        obj[ty][tx] = 0;
        explode(c, 52, 110, !propByNpc);
        return true;
    }
    if (fl & PF_BREAK) {
        ost[ty][tx] += dmg >= 30 || explosive ? 3 : 1;
        if (ost[ty][tx] >= 3) { ost[ty][tx] = 0; prop_break(tx, ty); }
        else part_burst((Vector2){tx * TILE + 8.f, ty * TILE + 8.f}, 3, 40, 0.3f, 1.5f, rgba(176, 138, 88, 255), PA_SQUARE);
        return true;
    }
    return false;
}

void explode_tiles(Vector2 p, float r) {
    int x0 = (int)floorf((p.x - r) / TILE), x1 = (int)floorf((p.x + r) / TILE), y0 = (int)floorf((p.y - r) / TILE), y1 = (int)floorf((p.y + r) / TILE);
    for (int ty = y0; ty <= y1; ty++)
        for (int tx = x0; tx <= x1; tx++) {
            if (!inb(tx, ty) || !obj[ty][tx]) continue;
            if (hypotf(tx * TILE + 8 - p.x, ty * TILE + 8 - p.y) > r + 6) continue;
            int o = obj[ty][tx];
            if (o == PR_VAULT && !ost[ty][tx]) {
                ost[ty][tx] = 1;
                part_burst((Vector2){tx * TILE + 8.f, ty * TILE + 8.f}, 16, 90, 0.7f, 2.5f, rgba(120, 124, 136, 255), PA_SQUARE);
                if (bldAt[ty][tx]) bld[bldAt[ty][tx] - 1].vaultOpen = true;
                ui_msg("The vault is open!");
            } else prop_hit(tx, ty, 100, true);
        }
}

// ---------------------------------------------------------------- day / night
float day_light(Color *amb) {
    float h = G.clock, a = 1;
    Color night = {150, 170, 255, 255}, dusk = {255, 190, 140, 255}, day = {255, 255, 255, 255};
    Color c = day;
    float nightA = 0.44f;
    if (h < 5) { a = nightA; c = night; }
    else if (h < 7) { float t = (h - 5) / 2; a = nightA + (1 - nightA) * t; c = ColorLerp(night, t < 0.5f ? dusk : day, t < 0.5f ? t * 2 : (t - 0.5f) * 2); if (t >= 0.5f) c = ColorLerp(dusk, day, (t - 0.5f) * 2); }
    else if (h < 17.5f) { a = 1; c = day; }
    else if (h < 20) { float t = (h - 17.5f) / 2.5f; a = 1 - (1 - nightA) * t; c = t < 0.5f ? ColorLerp(day, dusk, t * 2) : ColorLerp(dusk, night, (t - 0.5f) * 2); }
    else { a = nightA; c = night; }
    // grey skies: snow and rain take the colour and some of the light out of the day
    float oc = weather_overcast();
    if (oc > 0.01f) { a *= 1 - 0.3f * oc; c = ColorLerp(c, weather_snow() ? rgba(206, 216, 236, 255) : rgba(170, 180, 200, 255), 0.45f * oc); }
    if (P.inside) { a = fmaxf(a, 0.78f); c = ColorLerp(c, rgba(255, 236, 200, 255), 0.6f); }
    // under the mountain it's dark whatever the hour; your lantern and the crystals are all the light there is
    float ck = cave_dark();
    if (ck > 0) { a = a + (0.13f - a) * ck; c = ColorLerp(c, rgba(150, 160, 210, 255), ck); }
    *amb = c;
    return a;
}

static float caveK;
bool in_cave(Vector2 p) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE), n = 0;
    for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
            int x = tx + dx, y = ty + dy;
            if (inb(x, y) && (ter[y][x] == T_CAVE || (wal[y][x] && y < WEST_Y && (zone_of(x, y) == Z_BAND || zone_of(x, y) == Z_GRAND)))) n++;
        }
    return inb(tx, ty) && (ter[ty][tx] == T_CAVE || (ter[ty][tx] == T_WATER && n >= 12)) && n >= 10;
}
void cave_dark_update(float dt) {
    float want = G.state == ST_PLAY && in_cave(P.pos) ? 1.f : 0.f;
    caveK += clampf(want - caveK, -dt * 1.4f, dt * 1.4f);
}
float cave_dark(void) { return caveK; }

static bool is_dark(void) { return G.clock < 6.2f || G.clock > 18.6f; }

void world_lights(void) {
    bool dark = is_dark();
    int tx0 = (int)floorf(cam.x / TILE) - 6, ty0 = (int)floorf(cam.y / TILE) - 6;
    int tx1 = tx0 + VW / TILE + 13, ty1 = ty0 + VH / TILE + 13;
    for (int y = ty0 < 0 ? 0 : ty0; y <= ty1 && y < MAP_H; y++)
        for (int x = tx0 < 0 ? 0 : tx0; x <= tx1 && x < MAP_W; x++) {
            int o = obj[y][x];
            if (!o || !(PROPDEF[o].flags & PF_LIGHT)) continue;
            float fx = x * TILE + 8.f, fy = y * TILE + 8.f;
            if (o == PR_CRYSTAL) {
                float fl = 0.88f + 0.12f * sinf(gtime * 2.3f + x * 1.7f + y);
                glow_add(fx, fy - 4, 10 * fl, rgba(120, 220, 255, 110));
                light_add(fx, fy - 2, 92 * fl, rgba(150, 230, 255, 255));
                continue;
            }
            if (o == PR_LAMP) {
                if (!dark && caveK < 0.3f) continue;
                glow_add(fx, fy - 12, 9, rgba(255, 220, 130, 120));
                light_add(fx, fy - 6, 78, rgba(255, 214, 150, 255));
            } else {
                float fl = 0.85f + 0.15f * sinf(gtime * 13 + x);
                glow_add(fx, fy + 2, 11 * fl, rgba(255, 150, 60, 110));
                light_add(fx, fy, (o == PR_STOVE ? 60 : 96) * fl, rgba(255, 190, 120, 255));
            }
        }
    if (!dark) return;
    light_add(P.pos.x, P.pos.y - 6, 74 * (1 + 0.6f * P.lampUp), rgba(255, 226, 180, 150 + 35 * P.lampUp));
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        if (b->kind == BK_CABIN && b->town == 255) continue;
        float dx = b->doorX * TILE + 8.f, dy = (b->y + b->h) * TILE - 4.f;
        if (!on_screen((Vector2){dx, dy}, 120)) continue;
        if (b->alpha > 0.5f) {
            light_add(dx, dy, 46, rgba(255, 210, 140, 255));
            glow_add(dx, dy - 6, 9, rgba(255, 200, 110, 70));
        } else light_add(b->x * TILE + b->w * 8.f, b->y * TILE + b->h * 8.f, b->w * 15.f, rgba(255, 226, 180, 255));
    }
}

// ---------------------------------------------------------------- draw queue
typedef struct { float y; short kind, idx; } DQ;
static DQ dq[900];
static int ndq, dqi;
void dq_add(int kind, int idx, float y) { if (ndq < 900) dq[ndq++] = (DQ){y, (short)kind, (short)idx}; }
static int dq_cmp(const void *a, const void *b) {
    const DQ *p = a, *q = b;
    float d = floorf(p->y) - floorf(q->y);   // whole pixels, then a fixed tie-break, so overlapping sprites never swap order frame to frame
    if (d != 0) return d < 0 ? -1 : 1;
    if (p->kind != q->kind) return p->kind - q->kind;
    return p->idx - q->idx;
}
static void dq_flush(float lim) {
    while (dqi < ndq && dq[dqi].y < lim) { draw_entity(dq[dqi].kind, dq[dqi].idx); dqi++; }
}

static inline int tt(int x, int y) {
    if (!inb(x, y)) return T_ROCK;
    if (wal[y][x] == W_CLIFF) return T_ROCK;
    return ter[y][x];
}
static inline int cap_mask(int x, int y) {
    int k = wal[y][x], m = 0;
    if (y > 0 && wal[y - 1][x] == k) m |= 1;
    if (x < MAP_W - 1 && wal[y][x + 1] == k) m |= 2;
    if (y < MAP_H - 1 && wal[y + 1][x] == k) m |= 4;
    if (x > 0 && wal[y][x - 1] == k) m |= 8;
    return m;
}

void roof_draw(int i) {
    Building *b = &bld[i];
    if (b->alpha <= 0.02f) return;
    static const Color TINT[3] = {{255, 255, 255, 255}, {206, 198, 200, 255}, {255, 232, 216, 255}};
    Color c = TINT[b->tint % 3];
    c.a = (unsigned char)(255 * b->alpha);
    // Overland's roofs carry the snow, from the taiga on north
    if (worldCountry && ov_snow(b->x, b->y) > 0.42f) { spr(SP_ROOFS + b->kind, b->x * TILE, (b->y + b->h) * TILE, false, rgba(255, 255, 255, c.a)); return; }
    spr(SP_ROOF + b->kind, b->x * TILE, (b->y + b->h) * TILE, false, c);
}

void world_draw(void) {
    int tx0 = (int)floorf(cam.x / TILE) - 2, ty0 = (int)floorf(cam.y / TILE) - 2;
    int tx1 = tx0 + VW / TILE + 5, ty1 = ty0 + VH / TILE + 7;
    if (tx0 < 0) tx0 = 0;
    if (ty0 < 0) ty0 = 0;
    if (tx1 > MAP_W - 1) tx1 = MAP_W - 1;
    if (ty1 > MAP_H - 1) ty1 = MAP_H - 1;
    bool dark = is_dark();
    int wf = ((int)(gtime * 3)) & 3;
    for (int y = ty0; y <= ty1; y++)
        for (int x = tx0; x <= tx1; x++) {
            if (wal[y][x]) continue;
            int t = ter[y][x];
            int v = t == T_WATER ? (wf + x + y * 3) % GNDN[t] : (t >= T_WOOD && t <= T_TILE) ? ((x + y) & 1) * (GNDN[t] / 2) + tvar[y][x] % (GNDN[t] / 2) : tvar[y][x] % GNDN[t];
            spr(GNDS[t] + v, x * TILE, y * TILE, false, WHITE);
            int rk = ERANK[t];
            if (rk >= 0) {
                int n = tt(x, y - 1), e = tt(x + 1, y), s = tt(x, y + 1), w = tt(x - 1, y);
                int rn = ERANK[n], re = ERANK[e], rs = ERANK[s], rw = ERANK[w];
                int vv = tvar[y][x] & 1;
                if (rn > rk) spr(EDGE[n] + vv, x * TILE, y * TILE, false, WHITE);
                if (re > rk) spr(EDGE[e] + 2 + vv, x * TILE, y * TILE, false, WHITE);
                if (rs > rk) spr(EDGE[s] + 4 + vv, x * TILE, y * TILE, false, WHITE);
                if (rw > rk) spr(EDGE[w] + 6 + vv, x * TILE, y * TILE, false, WHITE);
                int ne = tt(x + 1, y - 1), se = tt(x + 1, y + 1), sw = tt(x - 1, y + 1), nw = tt(x - 1, y - 1);
                int rne = ERANK[ne], rse = ERANK[se], rsw = ERANK[sw], rnw = ERANK[nw];
                if (rne > rk && rn < rne && re < rne) spr(EDGE[ne] + 8, x * TILE, y * TILE, false, WHITE);
                if (rse > rk && rs < rse && re < rse) spr(EDGE[se] + 9, x * TILE, y * TILE, false, WHITE);
                if (rsw > rk && rs < rsw && rw < rsw) spr(EDGE[sw] + 10, x * TILE, y * TILE, false, WHITE);
                if (rnw > rk && rn < rnw && rw < rnw) spr(EDGE[nw] + 11, x * TILE, y * TILE, false, WHITE);
            }
            if (tfl[y][x] & TF_RAIL) {
                int rk = rkind[y][x];
                if (rk == RK_V) spr(SP_RAILV + (y & 1), x * TILE, y * TILE, false, WHITE);
                else if (rk && rk != RK_BEND) spr(SP_RAIL + (x & 1), x * TILE, y * TILE, false, WHITE);
            }
            if (dec[y][x]) spr(SP_DECAL + dec[y][x] - 1, x * TILE + 8 + ((x * 7 + y * 3) % 5) - 2, y * TILE + 8 + ((x * 3 + y * 5) % 5) - 2, (x + y) % 2, WHITE);
            if (y > 0 && wal[y - 1][x]) spr(SP_SHADOWN + (wal[y - 1][x] == W_CLIFF), x * TILE, y * TILE, false, WHITE);
            int o = obj[y][x];
            if (o && (PROPDEF[o].flags & PF_FLAT)) spr(PROPDEF[o].spr, x * TILE + 8, y * TILE + 13, false, WHITE);
        }
    plow_draw_drifts(tx0, ty0, tx1, ty1);
    rail_draw_bends(tx0 * TILE, ty0 * TILE, (tx1 + 1) * TILE, (ty1 + 1) * TILE);
    mapline_world();
    train_draw_interiors();
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        if (b->alpha > 0.98f) continue;
        int rug = b->role == RO_SALOON ? 0 : b->role == RO_BANK ? 1 : b->role == RO_HOTEL ? 2 : -1;
        if (rug >= 0) spr(SP_RUG + rug, b->x * TILE + b->w * 8, (b->y + b->h - 2) * TILE - 2, false, WHITE);
    }
    pickups_draw();
    sight_shadows();
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        float bx = b->x * TILE, by = b->y * TILE;
        if (bx > cam.x + VW + 16 || by - 48 > cam.y + VH || bx + b->w * TILE < cam.x - 16 || by + b->h * TILE < cam.y - 16) continue;
        dq_add(DK_ROOF, i, (b->y + b->h) * TILE - 0.5f);
    }
    qsort(dq, ndq, sizeof(DQ), dq_cmp);
    dqi = 0;
    for (int y = ty0; y <= ty1; y++) {
        dq_flush(y * TILE + 8.f);
        for (int x = tx0; x <= tx1; x++) {
            int k = wal[y][x];
            if (k) {
                bool open = y + 1 < MAP_H && wal[y + 1][x] != k;
                if (k == W_CLIFF) {
                    int zz = zone_of(x, y);
                    bool gr = y < WEST_Y && zz != Z_GRAND && zz != Z_DUNES;
                    int capS = zz == Z_GRAND ? SP_CAP6 : gr ? SP_CAP5 : CAPS[0], faceS = zz == Z_GRAND ? SP_FACE6 : gr ? SP_FACE5 : FACES[0];
                    if (worldCountry) { bool sn = ov_snow(x, y) > 0.4f; capS = sn ? SP_CAP7 : SP_CAP5; faceS = sn ? SP_FACE7 : SP_FACE5; }
                    spr(capS + cap_mask(x, y), x * TILE, y * TILE - 24, false, WHITE);
                    int pt = open ? rail_portal_at(x, y) : -1;
                    if (pt >= 0 && abs(x - rportal[pt].x) <= 1) continue;
                    if (open) {
                        spr(faceS + (tvar[y][x] & 3), x * TILE, y * TILE - 8, false, WHITE);
                        if (x > 0 && wal[y][x - 1] != k) DrawRectangle((int)(x * TILE - icam.x), (int)(y * TILE - 8 - icam.y), 1, 24, rgba(27, 20, 36, 255));
                        if (x < MAP_W - 1 && wal[y][x + 1] != k) DrawRectangle((int)(x * TILE + 15 - icam.x), (int)(y * TILE - 8 - icam.y), 1, 24, rgba(27, 20, 36, 255));
                        if (pt >= 0 && x == rportal[pt].x + 2) rail_draw_portal(pt);
                    }
                } else {
                    spr(CAPS[k - 1] + cap_mask(x, y), x * TILE, y * TILE - 8, false, WHITE);
                    if (open) spr(FACES[k - 1] + (tvar[y][x] & 3), x * TILE, y * TILE + 8, false, WHITE);
                    if (y == roostGateY && x == roostGateX + 2 && !roost_gate_open()) spr(SP_ROOSTGATE, roostGateX * TILE, y * TILE - 8, false, WHITE);
                }
                continue;
            }
            int o = obj[y][x];
            if (!o || o == PR_BLOCK || o == PR_BLOCKLOW) continue;
            const PropDef *d = &PROPDEF[o];
            if (d->flags & PF_FLAT) continue;
            int f = 0;
            if (d->frames > 1) {
                if (o == PR_CAMPFIRE || o == PR_STOVE) f = ((int)(gtime * 8) + x) % d->frames;
                else if (o == PR_WINDMILL) f = ((int)(gtime * 5) + x) % d->frames;
                else if (o == PR_FLAG) f = ((int)(gtime * 3)) % d->frames;
                else if (o == PR_LAMP) f = dark ? 1 : 0;
                else f = ost[y][x] ? 1 : 0;
            }
            float px = x * TILE + d->wt * 8.f, py = y * TILE + 15.f;
            if (d->col && o != PR_VAULT && o != PR_BARS && o != PR_CELLDOOR && !(tfl[y][x] & TF_INSIDE))
                spr(SP_SHADOW + (d->wt > 1 ? 3 : d->rad >= 5 || d->col >= 3 ? 1 : 0), px, py, false, rgba(255, 255, 255, 60));
            Color sh = d->col == 4 ? WHITE : sight_shade(x, y);
            spr(d->spr + f, px, py, false, sh);
            if (worldCountry && !prop_snowed(o)) spr_snow(d->spr + f, px, py, false, snow_coat(x, y), sh.r);
        }
    }
    dq_flush(1e9f);
    ndq = 0;
}

void world_update(float dt) {
    int inb_ = 0;
    int ptx = (int)floorf(P.pos.x / TILE), pty = (int)floorf(P.pos.y / TILE);
    if (inb(ptx, pty)) inb_ = bldAt[pty][ptx];
    P.curBld = inb_ - 1;
    P.inside = inb_ > 0;
    // step up to a window and the roof thins enough to see who's inside
    int peek = -1;
    if (!P.inside && ptx > 0 && pty > 0 && inb(ptx, pty)) {
        for (int dy = -2; dy <= 0 && peek < 0; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int x = ptx + dx, y = pty + dy;
                if (inb(x, y) && (tfl[y][x] & TF_WINDOW) && bldAt[y][x] && y < pty) { peek = bldAt[y][x] - 1; break; }
            }
    }
    for (int i = 0; i < nbld; i++) {
        float tgt = i == P.curBld ? 0.f : i == peek ? 0.4f : 1.f;
        bld[i].alpha += (tgt - bld[i].alpha) * clampf(dt * 9, 0, 1);
        if (bld[i].alarmT > 0) bld[i].alarmT -= dt;
    }
    for (int i = 0; i < NTOWN; i++) if (towns[i].alarmT > 0) towns[i].alarmT -= dt;
}

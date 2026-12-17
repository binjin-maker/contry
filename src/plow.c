// Plowing. A plow's blade turns the snow ahead of it into packed road. What it shoves rides up on the blade and holds
// the machine back, the deeper the snow the more, until it spills off the ends into a bank beside the lane. Up in
// Overland the motor works pay to have drifted roads pushed open.
#include "game.h"

extern Vector2 testMove;
unsigned char *drift;   // snow heaped on a tile: the low bits 0 none, 1-3 how high; DR_DIRT, a dirt road under it
#define DR_DIRT 0x80

#define PL_MAX 1200
static struct {
    bool on;
    int town, toward, pay, slot, n, left;
    float checkT;
    short tx[PL_MAX], ty[PL_MAX];
} PL;
typedef struct { int i0, len, toward, pay, slot, yards, out; } Offer;
static unsigned doneDay;
static unsigned char doneMask[NTOWN];

static unsigned phash(unsigned x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static bool tin(int x, int y) { return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H; }

bool veh_plow(int kind) { return kind == VK_PLOW || kind == VK_PLOWTRUCK; }

void plow_reset(void) {
    memset(&PL, 0, sizeof PL);
    doneDay = ~0u;
    memset(doneMask, 0, sizeof doneMask);
    if (!drift) drift = calloc((size_t)MAP_W * MAP_H, 1);
    else memset(drift, 0, (size_t)MAP_W * MAP_H);
}

// ---------------------------------------------------------------- the blade
// how far ahead of the wheels it rides, how wide it is, and how much it shoves before it near stalls
static float blade_front(int k) { return k == VK_PLOWTRUCK ? 25.f : 14.f; }
static float blade_hw(int k) { return k == VK_PLOWTRUCK ? 26.f : 12.f; }
static float blade_cap(int k) { return k == VK_PLOWTRUCK ? 64.f : 5.3f; }

float plow_strain(const Vehicle *v) { return v && veh_plow(v->kind) ? 1 - 1 / (1 + v->plowLoad / blade_cap(v->kind)) : 0; }

static bool plowable(int x, int y) {
    if (!tin(x, y) || wal[y][x] || bldAt[y][x]) return false;
    if (drift[y * MAP_W + x] & 3) return true;
    if (ter[y][x] != T_SNOW && ter[y][x] != T_DEEP) return false;
    int o = obj[y][x];
    return !(o && PROPDEF[o].col);   // trees and posts keep the snow round their feet
}

// a tile scraped down to packed snow; how much snow came off it
static float scrape(int x, int y) {
    int i = y * MAP_W + x, d = drift[i] & 3;
    float amt = d ? 1.5f + 1.2f * d : ter[y][x] == T_DEEP ? 1.5f : 0.25f;
    ter[y][x] = drift[i] & DR_DIRT ? T_ROAD : T_PACKED;
    drift[i] = 0;
    dec[y][x] = 0;
    map_tile_refresh(x, y);
    return amt;
}

// what spills off a blade's end lands beside the lane in a bank that grows, never back on ground already plowed
static void bank(Vector2 c, Vector2 nrm, float hw, int side) {
    float s = side ? 1.f : -1.f;
    for (int k = 0; k < 4; k++) {
        Vector2 p = Vector2Add(c, Vector2Scale(nrm, s * (hw + 14 + k * 14)));
        int x = (int)floorf(p.x / TILE), y = (int)floorf(p.y / TILE);
        if (!tin(x, y) || wal[y][x] || bldAt[y][x] || (tfl[y][x] & (TF_ROAD | TF_RAIL | TF_TOWN | TF_DOOR))) continue;
        int t = ter[y][x], o = obj[y][x], i = y * MAP_W + x;
        if ((o && PROPDEF[o].col) || (drift[i] & 3) >= 3) continue;
        if (t != T_SNOW && t != T_DEEP && t != T_GRASS && t != T_PINE && t != T_DIRT && t != T_SCRUB && t != T_GRAVEL && t != T_GRANITE && t != T_ROCK && t != T_HARD) continue;
        ter[y][x] = T_DEEP;
        drift[i]++;
        dec[y][x] = 0;
        map_tile_refresh(x, y);
        return;
    }
}

// one frame of a plow going along; how much the snow on the blade lets it go (1 = all the way)
float plow_blade(Vehicle *v, float dt) {
    int k = v->kind;
    if (!drift || !veh_plow(k)) return 1;
    float hw = blade_hw(k), cap = blade_cap(k);
    Vector2 nrm = {-v->dir.y, v->dir.x};
    Vector2 c = Vector2Add(v->pos, Vector2Scale(v->dir, blade_front(k)));
    float side = v->plowSide ? 1.f : -1.f;
    float got = 0;
    if (v->spd > 3) {
        for (int row = 0; row < 2; row++) {
            Vector2 cc = Vector2Add(c, Vector2Scale(v->dir, -7.f * row));
            for (float s = -hw; s <= hw + 0.1f; s += 4) {
                Vector2 p = Vector2Add(cc, Vector2Scale(nrm, s));
                int x = (int)floorf(p.x / TILE), y = (int)floorf(p.y / TILE);
                if (!plowable(x, y)) continue;
                float a = scrape(x, y);
                got += a;
                // it comes off the blade's face in a spray
                for (int q = 0; q < (a > 1 ? 2 : 1); q++)
                    part_fall((Vector2){x * TILE + 8.f + frange(-5, 5), y * TILE + 9.f + frange(-3, 3)},
                              (Vector2){nrm.x * side * frange(25, 75) + v->dir.x * v->spd * 0.5f, nrm.y * side * frange(25, 75) + v->dir.y * v->spd * 0.5f - frange(45, 95)},
                              frange(0.35f, 0.6f), frange(1.2f, 2.4f), rgba(240, 246, 252, 255));
            }
        }
    }
    v->plowLoad += got;
    float spill = v->plowLoad * fminf(1, dt / 0.8f);
    v->plowLoad -= spill;
    v->plowSpill += spill;
    while (v->plowSpill >= 1.2f) {
        v->plowSpill -= 1.2f;
        bank(c, nrm, hw, v->plowSide);
        v->plowSide ^= 1;
    }
    if (v->plowLoad < 0.01f) v->plowLoad = 0;
    float strain = 1 - 1 / (1 + v->plowLoad / cap);
    if (v->plowLoad > 0.25f && v->spd > 3) {
        // the snow curling off the end of the blade
        if (frand() < dt * (8 + 40 * strain)) {
            Vector2 e = Vector2Add(c, Vector2Scale(nrm, side * (hw + 2)));
            part_fall(e, (Vector2){nrm.x * side * frange(30, 80), nrm.y * side * frange(30, 80) - frange(50, 110)}, frange(0.4f, 0.7f), frange(1.5f, 2.8f), rgba(232, 240, 250, 255));
        }
        loop_at(LP_plow, 9000 + (int)(v - veh), v->pos, 0.16f + 0.5f * clampf(strain * 1.8f, 0, 1), 0.82f + 0.3f * clampf(v->spd / VDEF[k].top, 0, 1));
    }
    if (got >= 3) shake_add(fminf(2.5f, got * 0.18f));
    return 1 / (1 + v->plowLoad / cap);
}

// ---------------------------------------------------------------- the road jobs
// a stretch of winter road out of a town that drifted shut in the night, the same all day
static bool rp_ok(int i) {
    int x = (int)(rpts[i].x / TILE), y = (int)(rpts[i].y / TILE);
    return tin(x, y) && (tfl[y][x] & TF_ROAD) && !(tfl[y][x] & (TF_TOWN | TF_RAIL)) && ter[y][x] == T_PACKED && !bldAt[y][x] && ov_snow(x, y) > 0.52f;
}
static bool run_ok(int i, int n) { for (int j = 0; j < n; j++) if (!rp_ok(i + j)) return false; return true; }

static int find_offers(int town, Offer *o, int max) {
    if (!worldCountry || !drift || town < NTOWN_MW || town >= NTOWN || towns[town].lawless) return 0;
    unsigned day = (unsigned)floorf(G.day);
    if (doneDay != day) { doneDay = day; memset(doneMask, 0, sizeof doneMask); }
    static int cand[MAX_RP], candB[MAX_RP];
    int nc = 0;
    const Town *T = &towns[town];
    for (int s = 0; s < nRoadSeg; s++)
        for (int i = roadSeg[s].a; i + 8 <= roadSeg[s].b; i++) {
            float d = hypotf(rpts[i].x / TILE - T->x, rpts[i].y / TILE - T->y);
            if (d < 28 || d > 240 || !run_ok(i, 8)) continue;
            cand[nc] = i; candB[nc] = roadSeg[s].b; nc++;
        }
    if (!nc) return 0;
    int k = 0;
    for (int j = 0; j < 6 && k < max; j++) {
        if (doneMask[town] & (1u << j)) continue;
        unsigned h = phash((unsigned)town * 7919u + day * 104729u + (unsigned)j * 977u + 31u);
        int c = (int)(h % (unsigned)nc), i0 = cand[c], b = candB[c];
        int len = 12 + (int)((h >> 11) % 9);
        while (len > 8 && (i0 + len > b || !run_ok(i0, len))) len--;
        bool dup = false;
        for (int q = 0; q < k; q++) if (i0 < o[q].i0 + o[q].len + 3 && o[q].i0 < i0 + len + 3) dup = true;
        if (dup) continue;
        // named for the town the far end points at
        Vector2 e0 = rpts[i0], e1 = rpts[i0 + len - 1];
        float d0 = hypotf(e0.x / TILE - T->x, e0.y / TILE - T->y), d1 = hypotf(e1.x / TILE - T->x, e1.y / TILE - T->y);
        Vector2 far = d1 > d0 ? e1 : e0;
        int tw = town;
        float bd = 1e9f;
        for (int t = TOWN_LO; t < TOWN_HI; t++) {
            if (t == town) continue;
            float dd = hypotf(far.x / TILE - towns[t].x, far.y / TILE - towns[t].y);
            if (dd < bd) { bd = dd; tw = t; }
        }
        for (int q = 0; q < k; q++) if (o[q].toward == tw) dup = true;
        if (dup) continue;
        o[k] = (Offer){i0, len, tw, (40 + len * 18) / 5 * 5, j, len * 10, (int)(fminf(d0, d1) * 2)};
        k++;
    }
    return k;
}

int plow_offers(int town, int *toward, int *pay, int *yards, int max) {
    Offer o[3];
    int k = find_offers(town, o, max < 3 ? max : 3);
    for (int i = 0; i < k; i++) { toward[i] = o[i].toward; pay[i] = o[i].pay; yards[i] = o[i].out; }
    return k;
}

bool plow_active(void) { return PL.on; }

bool plow_accept(int town, int slot) {
    Offer o[3];
    int k = find_offers(town, o, 3);
    if (PL.on || slot < 0 || slot >= k) return false;
    Offer *of = &o[slot];
    memset(&PL, 0, sizeof PL);
    // lay the drifts across the road, heaped in banks the way the wind leaves them
    float phase = (float)(phash((unsigned)of->i0 * 31u + 7u) % 628u) / 100.f;
    for (int q = of->i0; q + 1 < of->i0 + of->len; q++) {
        Vector2 a = rpts[q], b = rpts[q + 1];
        float L = vdist(a, b) / TILE;
        if (L < 0.01f) continue;
        for (float s = 0; s <= L; s += 0.5f) {
            float t = s / L, px = (a.x + (b.x - a.x) * t) / TILE - 0.5f, py = (a.y + (b.y - a.y) * t) / TILE - 0.5f;
            float along = (q - of->i0) * 5 + s;
            for (int dy = -2; dy <= 2; dy++)
                for (int dx = -2; dx <= 2; dx++) {
                    int x = (int)roundf(px) + dx, y = (int)roundf(py) + dy;
                    if (hypotf(x - px, y - py) > 2.2f || !tin(x, y) || PL.n >= PL_MAX) continue;
                    if (!(tfl[y][x] & TF_ROAD) || (tfl[y][x] & (TF_TOWN | TF_RAIL)) || wal[y][x] || bldAt[y][x]) continue;
                    int tt = ter[y][x], i = y * MAP_W + x;
                    if (tt == T_WATER || tt == T_BOARD || tt == T_ICE || drift[i]) continue;
                    float bk = 0.5f + 0.5f * sinf(along * 0.42f + phase) * sinf(along * 0.13f + phase * 2) + ((phash((unsigned)i * 2654435761u) & 255) / 255.f - 0.5f) * 0.5f;
                    drift[i] = (unsigned char)((bk > 0.72f ? 3 : bk > 0.36f ? 2 : 1) | (tt == T_ROAD ? DR_DIRT : 0));
                    ter[y][x] = T_DEEP;
                    dec[y][x] = 0;
                    PL.tx[PL.n] = (short)x; PL.ty[PL.n] = (short)y; PL.n++;
                    map_tile_refresh(x, y);
                }
        }
    }
    if (PL.n < 20) {
        for (int i = 0; i < PL.n; i++) { int j = PL.ty[i] * MAP_W + PL.tx[i]; ter[PL.ty[i]][PL.tx[i]] = drift[j] & DR_DIRT ? T_ROAD : T_PACKED; drift[j] = 0; map_tile_refresh(PL.tx[i], PL.ty[i]); }
        memset(&PL, 0, sizeof PL);
        return false;
    }
    PL.on = true; PL.town = town; PL.toward = of->toward; PL.pay = of->pay; PL.slot = of->slot; PL.left = PL.n;
    ui_msg(TextFormat("The road toward %s is drifted shut. Push it open: $%d when it's clear.", towns[PL.toward].name, PL.pay));
    ui_hint(29, "Road job: take your plow to the drifts (the marker) and shove them off the road. Big drifts load the blade and slow you right down; let it spill and keep pushing. You're paid when the road's open.");
    return true;
}

void plow_abandon(void) {
    if (!PL.on) return;
    PL.on = false;
    ui_msg("You gave up the road job. The drifts can wait for the next fool with a plow.");
}

void plow_update(float dt) {
    if (!PL.on || G.state != ST_PLAY) return;
    if ((PL.checkT -= dt) > 0) return;
    PL.checkT = 0.25f;
    int left = 0;
    for (int i = 0; i < PL.n; i++) if (drift[PL.ty[i] * MAP_W + PL.tx[i]] & 3) left++;
    PL.left = left;
    if (left > PL.n * 8 / 100) return;
    // the town's men shovel the last of it out of the ruts
    for (int i = 0; i < PL.n; i++) {
        int x = PL.tx[i], y = PL.ty[i], j = y * MAP_W + x;
        if (!(drift[j] & 3)) continue;
        ter[y][x] = drift[j] & DR_DIRT ? T_ROAD : T_PACKED;
        drift[j] = 0;
        map_tile_refresh(x, y);
    }
    P.money += PL.pay;
    dnum_text((Vector2){P.pos.x, P.pos.y - 20}, TextFormat("+$%d", PL.pay), rgba(140, 240, 140, 255));
    sfx(SFX_coins, 0.7f, 1);
    honor_add(1);
    ui_banner("ROAD OPEN", TextFormat("The road toward %s is clear. +$%d", towns[PL.toward].name, PL.pay));
    if (doneDay == (unsigned)floorf(G.day) && PL.town >= 0 && PL.town < NTOWN) doneMask[PL.town] |= (unsigned char)(1u << PL.slot);
    PL.on = false;
}

bool plow_objective(char *buf, int n, Vector2 *pos) {
    if (!PL.on) return false;
    int pct = PL.n ? (PL.n - PL.left) * 100 / PL.n : 0;
    snprintf(buf, (size_t)n, pct > 0 ? "Plow the road toward %s (%d%% clear)" : "Plow the road toward %s ($%d)", towns[PL.toward].name, pct > 0 ? pct : PL.pay);
    if (pos) {
        // the nearest drift still standing
        float bd = 1e18f;
        int bi = 0;
        for (int i = 0; i < PL.n; i++) {
            if (!(drift[PL.ty[i] * MAP_W + PL.tx[i]] & 3)) continue;
            float dx = PL.tx[i] * TILE + 8.f - P.pos.x, dy = PL.ty[i] * TILE + 8.f - P.pos.y, d = dx * dx + dy * dy;
            if (d < bd) { bd = d; bi = i; }
        }
        *pos = (Vector2){PL.tx[bi] * TILE + 8.f, PL.ty[bi] * TILE + 8.f};
    }
    return true;
}

// ---------------------------------------------------------------- drawing
void plow_draw_drifts(int tx0, int ty0, int tx1, int ty1) {
    if (!drift) return;
    for (int y = ty0; y <= ty1; y++)
        for (int x = tx0; x <= tx1; x++) {
            int d = drift[y * MAP_W + x] & 3;
            if (!d || wal[y][x]) continue;
            unsigned h = (unsigned)(x * 7 + y * 13);
            spr(SP_DRIFT + (d - 1) * 2 + (int)(h & 1), x * TILE + 8 + (int)(h % 3) - 1, y * TILE + 15, false, WHITE);
        }
}

// ---------------------------------------------------------------- tests
void plow_debug(void) {
    Vehicle *v = P.veh >= 0 ? &veh[P.veh] : NULL;
    fprintf(stderr, "PLOW job %d n %d left %d town %d toward %s pay %d | veh %d spd %.0f load %.2f strain %.2f | at %d,%d ter %d drift %d | money %d\n", PL.on, PL.n, PL.left, PL.town,
            PL.toward >= 0 && PL.toward < NTOWN ? towns[PL.toward].name : "-", PL.pay, v ? v->kind : -1, v ? v->spd : 0, v ? v->plowLoad : 0, plow_strain(v),
            (int)(P.pos.x / TILE), (int)(P.pos.y / TILE), ter[(int)(P.pos.y / TILE)][(int)(P.pos.x / TILE)], drift ? drift[(int)(P.pos.y / TILE) * MAP_W + (int)(P.pos.x / TILE)] : 0, P.money);
}

// steer for the nearest drift ahead, so a test can plow a whole job
void plow_autodrive(void) {
    testMove = (Vector2){0, 0};
    if (!PL.on || P.veh < 0) return;
    Vehicle *v = &veh[P.veh];
    float best = 1e18f;
    Vector2 tgt = P.pos;
    for (int i = 0; i < PL.n; i++) {
        if (!(drift[PL.ty[i] * MAP_W + PL.tx[i]] & 3)) continue;
        Vector2 q = {PL.tx[i] * TILE + 8.f, PL.ty[i] * TILE + 8.f};
        Vector2 d = Vector2Subtract(q, v->pos);
        float L = Vector2Length(d) + 0.01f, ahead = (d.x * v->dir.x + d.y * v->dir.y) / L;
        float score = L + 90 * (1 - ahead);
        if (score < best) { best = score; tgt = q; }
    }
    Vector2 d = Vector2Subtract(tgt, v->pos);
    float L = Vector2Length(d);
    if (L > 1) testMove = Vector2Scale(d, 1 / L);
}

void plow_test_tp(void) {
    if (!PL.on || PL.n < 2) return;
    Vector2 a = {PL.tx[0] * TILE + 8.f, PL.ty[0] * TILE + 8.f}, b = {PL.tx[PL.n / 6] * TILE + 8.f, PL.ty[PL.n / 6] * TILE + 8.f};
    Vector2 dir = Vector2Normalize(Vector2Subtract(b, a));
    Vector2 at = Vector2Subtract(a, Vector2Scale(dir, 56));
    if (P.veh >= 0) { Vehicle *v = &veh[P.veh]; v->pos = at; v->dir = dir; v->vel = (Vector2){0, 0}; v->spd = 0; if (fabsf(dir.x) > 0.25f) v->face = dir.x > 0 ? 1 : -1; }
    P.pos = at;
}

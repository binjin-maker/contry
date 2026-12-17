// The railroad: the main line from tunnel to tunnel, the territory loop through Perdition, San Lazaro and
// Dry Gulch, their stations, and the two trains. The loop shares the main line between its two junctions,
// and that stretch is single track: whoever is on it holds it, and the other waits at the signal.
#include "game.h"

Vector2 rlPt[NRL][RLN_MAX];
unsigned char rlBend[NRL][RLN_MAX];
int rlN[NRL];
float rlLen[NRL];
RailArc rarc[MAX_RARC];
int nrarc;
RailPortal rportal[2] = {{22, 100}, {537, 100}};
unsigned char rkind[MAP_H][MAP_W];
Train trains[NTRAIN];

static const short L0C[][2] = {{22, 97}, {22, 108}, {537, 108}, {537, 97}};
static const short L1C[][2] = {{477, 108}, {480, 108}, {480, 196}, {515, 196}, {515, 252}, {406, 252}, {406, 274}, {316, 274}, {316, 283}, {169, 283}, {169, 187}, {100, 187}, {100, 108}, {103, 108}};
#define BEND_R 40.f

const RailStation RSTA[NRSTA] = {
    {"Copperhead", 0, 290, 312, 108, -1},
    {"Whistle Stop", 0, 396, 412, 108, -1},
    {"Perdition", 1, 471, 492, 252, -1},
    {"San Lazaro", 1, 289, 310, 283, 1},
    {"Dry Gulch", 1, 107, 128, 187, 1},
};

static const unsigned char CARS[NTRAIN][8] = {{CK_LOCO, CK_BOX, CK_PASS, CK_PASS}, {CK_LOCO, CK_EXPRESS, CK_PASS, CK_PASS, CK_PASS},
                                              {CK_LOCO, CK_PASS, CK_GOLD, CK_GOLD, CK_VAULT, CK_GOLD, CK_CABOOSE}};
static const int NCARS[NTRAIN] = {4, 5, 7};
static const char *TNAME[NTRAIN] = {"the Territory local", "the Overland Express", "the Gold Rush Special"};
#define GOLD_LAPS 3
#define GAP 3.f
#define FARE 2

static float clen(int k) { return k == CK_LOCO ? 66.f : 52.f; }
static float train_len(int ti) { float s = 0; for (int k = 0; k < NCARS[ti]; k++) s += clen(CARS[ti][k]) + (k ? GAP : 0); return s; }

// ---------------------------------------------------------------- the track
static float walkAcc;

static void add_sample(int L, Vector2 p, bool bend) {
    if (rlN[L] >= RLN_MAX) return;
    rlPt[L][rlN[L]] = p;
    rlBend[L][rlN[L]] = bend;
    rlN[L]++;
}

static void walk_piece(int L, Vector2 a, Vector2 b, const RailArc *arc) {
    float len = arc ? fabsf(arc->sw) * arc->r : vdist(a, b);
    if (len < 0.01f) return;
    float d = RL_STEP - walkAcc;
    while (d <= len + 1e-4f) {
        Vector2 p;
        if (arc) { float ang = arc->a0 + arc->sw * (d / len); p = (Vector2){arc->c.x + cosf(ang) * arc->r, arc->c.y + sinf(ang) * arc->r}; }
        else p = Vector2Lerp(a, b, d / len);
        add_sample(L, p, arc != NULL);
        d += RL_STEP;
    }
    walkAcc = len - (d - RL_STEP);
}

static void mark(int tx, int ty, int kind) {
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return;
    if (!rkind[ty][tx] || (rkind[ty][tx] == RK_BEND && kind != RK_BEND)) rkind[ty][tx] = (unsigned char)kind;
}

static void build_line(int L, const short (*c)[2], int n) {
    Vector2 P[24], A[24], B[24];
    int arcOf[24];
    for (int i = 0; i < n; i++) { P[i] = (Vector2){c[i][0] * TILE + 8.f, c[i][1] * TILE + 8.f}; A[i] = B[i] = P[i]; arcOf[i] = -1; }
    for (int i = 1; i < n - 1; i++) {
        Vector2 u = Vector2Normalize(Vector2Subtract(P[i], P[i - 1])), v = Vector2Normalize(Vector2Subtract(P[i + 1], P[i]));
        float r = fminf(BEND_R, fminf(vdist(P[i], P[i - 1]) * (i == 1 ? 1.f : 0.5f), vdist(P[i + 1], P[i]) * (i == n - 2 ? 1.f : 0.5f)));
        A[i] = Vector2Subtract(P[i], Vector2Scale(u, r));
        B[i] = Vector2Add(P[i], Vector2Scale(v, r));
        if (nrarc >= MAX_RARC) continue;
        RailArc *a = &rarc[nrarc];
        a->c = Vector2Add(A[i], Vector2Scale(v, r));
        a->r = r;
        a->a0 = atan2f(A[i].y - a->c.y, A[i].x - a->c.x);
        float sw = atan2f(B[i].y - a->c.y, B[i].x - a->c.x) - a->a0;
        while (sw > PI) sw -= 2 * PI;
        while (sw < -PI) sw += 2 * PI;
        a->sw = sw;
        arcOf[i] = nrarc++;
    }
    rlN[L] = 0;
    walkAcc = 0;
    add_sample(L, P[0], false);
    for (int i = 0; i < n - 1; i++) {
        Vector2 from = B[i], to = A[i + 1];
        walk_piece(L, from, to, NULL);
        // straight track under this piece, a pixel short of each end so a bend's own tiles stay a bend
        float len = vdist(from, to);
        bool horiz = fabsf(to.x - from.x) >= fabsf(to.y - from.y);
        for (float d = 1; d <= len - 1; d += 4) {
            Vector2 p = Vector2Lerp(from, to, d / len);
            mark((int)floorf(p.x / TILE), (int)floorf(p.y / TILE), horiz ? RK_H : RK_V);
        }
        if (i + 1 < n - 1 && arcOf[i + 1] >= 0) {
            const RailArc *a = &rarc[arcOf[i + 1]];
            walk_piece(L, (Vector2){0}, (Vector2){0}, a);
            for (float t = 0; t <= 1; t += 1.f / 80)
                for (int o = -6; o <= 6; o += 3) {
                    float ang = a->a0 + a->sw * t, rr = a->r + o;
                    mark((int)floorf((a->c.x + cosf(ang) * rr) / TILE), (int)floorf((a->c.y + sinf(ang) * rr) / TILE), RK_BEND);
                }
        }
    }
    rlLen[L] = (rlN[L] - 1) * RL_STEP;
}

void rail_geometry(void) {
    memset(rkind, 0, sizeof rkind);
    nrarc = 0;
    build_line(0, L0C, (int)(sizeof L0C / sizeof L0C[0]));
    build_line(1, L1C, (int)(sizeof L1C / sizeof L1C[0]));
}

// a point on a line, running on past either end along the last straight (into a tunnel)
static Vector2 rl_pos(int L, float s, Vector2 *tan) {
    int n = rlN[L];
    if (n < 2) { if (tan) *tan = (Vector2){1, 0}; return (Vector2){0, 0}; }
    if (s <= 0) {
        Vector2 t = Vector2Normalize(Vector2Subtract(rlPt[L][1], rlPt[L][0]));
        if (tan) *tan = t;
        return Vector2Add(rlPt[L][0], Vector2Scale(t, s));
    }
    if (s >= rlLen[L]) {
        Vector2 t = Vector2Normalize(Vector2Subtract(rlPt[L][n - 1], rlPt[L][n - 2]));
        if (tan) *tan = t;
        return Vector2Add(rlPt[L][n - 1], Vector2Scale(t, s - rlLen[L]));
    }
    float f = s / RL_STEP;
    int i = (int)f;
    if (i >= n - 1) i = n - 2;
    if (tan) *tan = Vector2Normalize(Vector2Subtract(rlPt[L][i + 1], rlPt[L][i]));
    return Vector2Lerp(rlPt[L][i], rlPt[L][i + 1], f - i);
}

static float rl_nearest(int L, Vector2 p) {
    int best = 0;
    float bd = 1e18f;
    for (int i = 0; i < rlN[L]; i++) {
        float dx = rlPt[L][i].x - p.x, dy = rlPt[L][i].y - p.y, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = i; }
    }
    return best * RL_STEP;
}

// ---------------------------------------------------------------- routes
// The local goes round and round: the main line from the west junction to the east one, then the whole loop.
// The express runs the main line one way, goes off into the hills, and some while later comes back the other way.
static float sA0, sA1, routeA, routeLocal;
static float zoneS0, zoneS1, sigEast, sigWest, sigLocal, relLocal;
static int trackTok = -1;
static float stopU[NTRAIN][2][NRSTA];
static signed char stopSta[NTRAIN][2][NRSTA];
static int nstop[NTRAIN][2];
static bool routesReady;

// The Gold Rush Special comes in from the west tunnel, goes round the loop three times without stopping,
// and runs out along the main line into the east tunnel.
static float gold_len(void) { return sA1 + GOLD_LAPS * rlLen[1] + (GOLD_LAPS - 1) * routeA + (rlLen[0] - sA0); }

static void route_ls(const Train *t, float u, int *line, float *s) {
    if (t->kind == 0) {
        u = fmodf(u, routeLocal);
        if (u < 0) u += routeLocal;
        if (u < routeA) { *line = 0; *s = sA0 + u; } else { *line = 1; *s = u - routeA; }
        return;
    }
    if (t->kind == 2) {
        if (u < sA1) { *line = 0; *s = u; return; }
        float v = u - sA1;
        for (int lap = 0; lap < GOLD_LAPS; lap++) {
            if (v < rlLen[1]) { *line = 1; *s = v; return; }
            v -= rlLen[1];
            if (lap == GOLD_LAPS - 1 || v < routeA) { *line = 0; *s = sA0 + v; return; }
            v -= routeA;
        }
        *line = 0; *s = sA0 + v;
        return;
    }
    *line = 0;
    *s = t->dir > 0 ? u : rlLen[0] - u;
}

static Vector2 route_pos(const Train *t, float u, Vector2 *tan, int *line) {
    int L;
    float s;
    route_ls(t, u, &L, &s);
    if (line) *line = L;
    Vector2 p = rl_pos(L, s, tan);
    if (tan && t->kind == 1 && t->dir < 0) *tan = Vector2Negate(*tan);
    return p;
}

static float u_of(int ti, int dir, int line, float s) {
    if (ti == 0) return line == 0 ? s - sA0 : routeA + s;
    return dir > 0 ? s : rlLen[0] - s;
}

static void routes_init(void) {
    if (rlN[0] < 2 || rlN[1] < 2) return;
    sA0 = rl_nearest(0, rlPt[1][rlN[1] - 1]);
    sA1 = rl_nearest(0, rlPt[1][0]);
    routeA = sA1 - sA0;
    routeLocal = routeA + rlLen[1];
    zoneS0 = rl_nearest(0, (Vector2){92 * TILE + 8.f, RAIL_Y * TILE + 8.f});
    zoneS1 = rl_nearest(0, (Vector2){488 * TILE + 8.f, RAIL_Y * TILE + 8.f});
    sigEast = rl_nearest(0, (Vector2){88 * TILE + 8.f, RAIL_Y * TILE + 8.f});
    sigWest = rl_nearest(0, (Vector2){492 * TILE + 8.f, RAIL_Y * TILE + 8.f});
    sigLocal = routeA + rl_nearest(1, (Vector2){100 * TILE + 8.f, 120 * TILE + 8.f});
    relLocal = routeA + rl_nearest(1, (Vector2){480 * TILE + 8.f, 118 * TILE + 8.f});
    memset(nstop, 0, sizeof nstop);
    for (int ti = 0; ti < NTRAIN; ti++)
        for (int di = 0; di < 2; di++) {
            int dir = di ? -1 : 1;
            if (ti == 0 && di) continue;
            float len = train_len(ti);
            for (int k = 0; k < NRSTA; k++) {
                const RailStation *st = &RSTA[k];
                if (ti == 1 && k != 0) continue;   // the express only stops in Copperhead
                if (ti == 1 && st->line != 0) continue;
                Vector2 c = {(st->x0 + st->x1) * 0.5f * TILE + 8.f, st->y * TILE + 8.f};
                float u = u_of(ti, dir, st->line, rl_nearest(st->line, c)) + len * 0.5f;
                int n = nstop[ti][di]++;
                stopU[ti][di][n] = u;
                stopSta[ti][di][n] = (signed char)k;
            }
            // in running order
            for (int a = 0; a < nstop[ti][di]; a++)
                for (int b = a + 1; b < nstop[ti][di]; b++)
                    if (stopU[ti][di][b] < stopU[ti][di][a]) {
                        float tu = stopU[ti][di][a]; stopU[ti][di][a] = stopU[ti][di][b]; stopU[ti][di][b] = tu;
                        signed char ts = stopSta[ti][di][a]; stopSta[ti][di][a] = stopSta[ti][di][b]; stopSta[ti][di][b] = ts;
                    }
        }
    routesReady = true;
}

static void gold_reset(void);

void trains_reset(void) {
    routesReady = false;
    trackTok = -1;
    memset(trains, 0, sizeof trains);
    if (P.train >= 0) P.train = -1;
    gold_reset();
}

static void trains_spawn(void) {
    routes_init();
    if (!routesReady) return;
    Train *l = &trains[0];
    memset(l, 0, sizeof *l);
    l->on = true; l->kind = 0; l->dir = 1;
    l->u = routeA + 1300;
    l->atStop = l->leftStop = -1;
    Train *e = &trains[1];
    memset(e, 0, sizeof *e);
    e->on = true; e->kind = 1; e->dir = 1;
    e->u = -train_len(1) - 40;
    e->offT = 25;
    e->atStop = e->leftStop = -1;
    Train *g = &trains[2];
    memset(g, 0, sizeof *g);
    g->kind = 2; g->dir = 1;
    g->atStop = g->leftStop = -1;
}

// ---------------------------------------------------------------- the cars
// A car sits on the track by its two ends: it points from its rear to its front and turns as the track turns.
typedef struct { Vector2 f, r, c, dir, perp; float ang, hl, hw, key; bool vert, south, east; } CarPos;
#define CAR_HW 9.f

static float car_front_u(int ti, int k) {
    float u = trains[ti].u;
    for (int j = 0; j < k; j++) u -= clen(CARS[ti][j]) + GAP;
    return u;
}

static CarPos car_pos(int ti, int k) {
    CarPos p;
    float u = car_front_u(ti, k), L = clen(CARS[ti][k]);
    p.f = route_pos(&trains[ti], u, NULL, NULL);
    p.r = route_pos(&trains[ti], u - L, NULL, NULL);
    p.c = Vector2Scale(Vector2Add(p.f, p.r), 0.5f);
    Vector2 d = Vector2Subtract(p.f, p.r);
    float dl = Vector2Length(d);
    p.dir = dl > 0.01f ? Vector2Scale(d, 1 / dl) : (Vector2){1, 0};
    p.perp = (Vector2){-p.dir.y, p.dir.x};
    p.ang = atan2f(p.dir.y, p.dir.x);
    p.hl = L * 0.5f;
    p.hw = CAR_HW;
    p.vert = fabsf(p.dir.y) > fabsf(p.dir.x);
    p.south = p.dir.y > 0;
    p.east = p.dir.x > 0;
    p.key = p.c.y + fabsf(p.dir.y) * p.hl + fabsf(p.perp.y) * p.hw - (p.vert ? 0 : 1);
    return p;
}

static void car_local(const CarPos *cp, Vector2 p, float *lx, float *ly) {
    Vector2 d = Vector2Subtract(p, cp->c);
    *lx = Vector2DotProduct(d, cp->dir);
    *ly = Vector2DotProduct(d, cp->perp);
}

static Vector2 car_world(const CarPos *cp, float lx, float ly) {
    return Vector2Add(cp->c, Vector2Add(Vector2Scale(cp->dir, lx), Vector2Scale(cp->perp, ly)));
}

// is this spot under the hill, past a tunnel mouth?
static bool in_tunnel(Vector2 p) {
    for (int i = 0; i < 2; i++) {
        float x = rportal[i].x * TILE + 8.f, yc = (rportal[i].y + 1) * TILE;
        if (fabsf(p.x - x) < 14 && p.y < yc) return true;
    }
    return false;
}

static bool car_hidden(const CarPos *p) { return in_tunnel(p->f) && in_tunnel(p->r); }

static bool train_out(int ti) { return trains[ti].on && trains[ti].offT <= 0; }

// push a circle out of every car; true if it was touching one
static bool push_out(Vector2 *pos, float r, int skipTrain) {
    bool hit = false;
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!train_out(ti) || ti == skipTrain) continue;
        for (int k = 0; k < NCARS[ti]; k++) {
            CarPos cp = car_pos(ti, k);
            if (car_hidden(&cp)) continue;
            float lx, ly;
            car_local(&cp, *pos, &lx, &ly);
            float ex = cp.hl + r - fabsf(lx), ey = cp.hw + r - fabsf(ly);
            if (ex <= 0 || ey <= 0) continue;
            float nlx = lx, nly = ly;
            if (ey <= ex) nly = (ly >= 0 ? 1 : -1) * (cp.hw + r);
            else nlx = (lx >= 0 ? 1 : -1) * (cp.hl + r);
            Vector2 to = car_world(&cp, nlx, nly);
            move_circle(pos, Vector2Subtract(to, *pos), r);
            if (vdist(*pos, to) > 2) *pos = to;   // a wall behind: the train wins
            hit = true;
        }
    }
    return hit;
}

bool train_near(Vector2 p, float r) {
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!train_out(ti)) continue;
        for (int k = 0; k < NCARS[ti]; k++) {
            CarPos cp = car_pos(ti, k);
            if (car_hidden(&cp)) continue;
            float lx, ly;
            car_local(&cp, p, &lx, &ly);
            float dx = fmaxf(fabsf(lx) - cp.hl, 0), dy = fmaxf(fabsf(ly) - cp.hw, 0);
            if (dx * dx + dy * dy < r * r) return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- the Gold Rush Special: state
static unsigned char goldLeft[8];
static bool vaultDone, boxDone;
static int goldRanDay = -1, goldToldDay = -1;
static bool localHeld;
typedef struct { short a, car; float lx, ly; } TrainGuard;
#define MAX_TG 6
static TrainGuard tg[MAX_TG];
static int ntg;

static void gold_reset(void) {
    memset(goldLeft, 0, sizeof goldLeft);
    vaultDone = boxDone = false;
    goldRanDay = goldToldDay = -1;
    localHeld = false;
    ntg = 0;
}

bool train_actor_hidden(int ai) {
    for (int i = 0; i < ntg; i++) if (tg[i].a == ai) return P.train != 2;
    return false;
}

// ---------------------------------------------------------------- running
static float bend_limit(const Train *t, float u, float spd) {
    // the tightest speed the bends ahead allow, given how hard the brakes are
    float lim = spd;
    for (float d = 0; d < 260; d += 8) {
        int line = 0;
        float s;
        route_ls(t, u + d, &line, &s);
        int i = (int)(s / RL_STEP);
        if (i < 0 || i >= rlN[line] || !rlBend[line][i]) continue;
        lim = fminf(lim, sqrtf(58 * 58 + 2 * 70 * d));
    }
    return lim;
}

static void whistle(Train *t, Vector2 at, float vol) {
    if (t->whistleCd > 0) return;
    t->whistleCd = 7;
    sfx_at(SFX_train_whistle, at, vol, t->kind == 2 ? 0.84f : t->kind ? 0.92f : 1.04f);
}

static void hit_things(int ti, float dt) {
    Train *t = &trains[ti];
    if (t->hitCd > 0) t->hitCd -= dt;
    if (t->spd < 25) return;
    CarPos lp = car_pos(ti, 0);
    if (car_hidden(&lp)) return;
    Vector2 nose = Vector2Add(lp.f, Vector2Scale(lp.dir, -6));
    float hitDmg = 26 + t->spd * 0.25f;
    if (P.train < 0 && !P.dead && t->hitCd <= 0 && vdist(P.pos, nose) < 15) {
        float sgn = Vector2DotProduct(Vector2Subtract(P.pos, lp.c), lp.perp) >= 0 ? 1.f : -1.f;
        Vector2 kick = Vector2Scale(lp.perp, sgn * 30);
        if (P.horse >= 0) { horses[P.horse].hp -= hitDmg * 0.8f; move_circle(&horses[P.horse].pos, kick, 6); }
        else if (P.veh >= 0) { veh_damage(&veh[P.veh], hitDmg); move_circle(&veh[P.veh].pos, kick, 8); }
        move_circle(&P.pos, kick, 4);
        damage_player(hitDmg, lp.c);
        sfx_at(SFX_thud, P.pos, 0.9f, 0.6f);
        shake_add(8);
        ui_msg("Hit by the train!");
        t->hitCd = 1;
    }
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !a->alive || a->state == AS_CARRIED || vdist(a->pos, nose) > 14 || train_actor_hidden(i)) continue;
        bool rider = false;
        for (int g = 0; g < ntg; g++) if (tg[g].a == i) rider = true;
        if (rider) continue;
        float sgn = Vector2DotProduct(Vector2Subtract(a->pos, lp.c), lp.perp) >= 0 ? 1.f : -1.f;
        damage_actor(a, 70, Vector2Scale(lp.perp, sgn), true, false);
        move_circle(&a->pos, Vector2Scale(lp.perp, sgn * 26), 4);
    }
    for (int i = 0; i < MAX_HORSE; i++) {
        Horse *h = &horses[i];
        if (!h->on || h->rider != -1 || vdist(h->pos, nose) > 16) continue;
        float sgn = Vector2DotProduct(Vector2Subtract(h->pos, lp.c), lp.perp) >= 0 ? 1.f : -1.f;
        h->hp -= 30;
        move_circle(&h->pos, Vector2Scale(lp.perp, sgn * 28), 6);
    }
}

static void gold_end(void);

static void step(int ti, float dt) {
    Train *t = &trains[ti];
    if (t->whistleCd > 0) t->whistleCd -= dt;
    if (t->offT > 0) {
        t->offT -= dt;
        if (t->offT <= 0) t->spd = 40;
        return;
    }
    float len = train_len(ti);
    // the gold train never stops: it only eases off for the bends
    if (ti == 2) {
        float target = fminf(150, bend_limit(t, t->u, 150));
        if (t->spd < target) t->spd = fminf(target, t->spd + 38 * dt);
        else t->spd = fmaxf(target, t->spd - 85 * dt);
        t->u += t->spd * dt;
        if (t->u > gold_len() + len + 30) gold_end();
        return;
    }
    int di = t->dir > 0 ? 0 : 1;
    // the next stop in running order
    float dStop = 1e9f;
    int sta = -1;
    for (int k = 0; k < nstop[ti][di]; k++) {
        float d = stopU[ti][di][k] - t->u;
        if (ti == 0) { if (d < -1) d += routeLocal; }
        else if (d < -1) continue;
        if (d < dStop) { dStop = d; sta = k; }
    }
    // the single track between the junctions
    float dSig = 1e9f;
    bool needTok = false;
    if (ti == 0) {
        float u = fmodf(t->u, routeLocal), tail = fmodf(t->u - len + routeLocal * 2, routeLocal);
        if (u < 0) u += routeLocal;
        bool headIn = u >= sigLocal - 1 || u < relLocal;
        bool tailOut = tail > relLocal && tail < sigLocal;
        if (trackTok == ti && headIn) t->inZone = true;
        if (trackTok == ti && t->inZone && tailOut && !headIn) { trackTok = -1; t->inZone = false; }
        float d = sigLocal - u;
        if (d < -1) d += routeLocal;
        if (trackTok != ti && d < 700 && d > -1) { needTok = true; dSig = d; }
    } else {
        float sHead = t->dir > 0 ? t->u : rlLen[0] - t->u;
        float sTail = t->dir > 0 ? t->u - len : rlLen[0] - (t->u - len);
        if (trackTok == ti && (t->dir > 0 ? sTail > zoneS1 : sTail < zoneS0)) trackTok = -1;
        float d = t->dir > 0 ? sigEast - sHead : sHead - sigWest;
        bool before = t->dir > 0 ? sHead < zoneS0 : sHead > zoneS1;
        if (trackTok != ti && before && d < 700) { needTok = true; dSig = fmaxf(d, 0); }
    }
    if (needTok && trackTok < 0) { trackTok = ti; needTok = false; dSig = 1e9f; }
    if (!needTok) dSig = 1e9f;
    // standing at a platform
    if (t->wait > 0) {
        t->wait -= dt;
        t->spd = 0;
        if (t->wait < 2.2f && t->wait + dt >= 2.2f) { CarPos lp = car_pos(ti, 0); whistle(t, lp.f, 0.75f); }
        if (t->wait <= 0) { t->wait = 0; t->leftStop = t->atStop; t->atStop = -1; }
        return;
    }
    float vmax = ti == 0 ? 100 : 128;
    float target = vmax;
    float dHold = fminf(dSig, (sta >= 0 && stopSta[ti][di][sta] != t->leftStop) ? dStop : 1e9f);
    if (sta >= 0 && stopSta[ti][di][sta] == t->leftStop && dStop > 120) t->leftStop = -1;
    if (dHold < 1e8f) target = fminf(target, sqrtf(2 * 55 * fmaxf(0, dHold - 0.5f)));
    target = fminf(target, bend_limit(t, t->u, vmax));
    if (t->spd < target) t->spd = fminf(target, t->spd + 32 * dt);
    else t->spd = fmaxf(target, t->spd - 85 * dt);
    if (dHold < 1.2f && t->spd < 6) {
        t->spd = 0;
        if (dHold == dStop && sta >= 0) {
            t->u += dStop;
            t->wait = ti == 0 ? 14 : 10;
            t->atStop = stopSta[ti][di][sta];
            sfx_at(SFX_steam_start, car_pos(ti, 0).f, 0.45f, 0.7f);
        }
        return;
    }
    t->u += t->spd * dt;
    if (dStop < 420 && dStop > 300 && t->spd > 40) whistle(t, car_pos(ti, 0).f, 0.7f);
    // the express leaves the territory into a tunnel and comes back later the other way
    if (ti == 1 && t->u > rlLen[0] + len + 30) {
        t->dir = -t->dir;
        t->u = -len - 40;
        t->spd = 0;
        t->offT = 70 + (float)(rand() % 60);
        t->leftStop = -1;
        boxDone = false;
        if (trackTok == ti) trackTok = -1;
    }
}

static void effects(int ti, float dt) {
    Train *t = &trains[ti];
    if (t->offT > 0) return;
    CarPos lp = car_pos(ti, 0);
    if (car_hidden(&lp) && vdist(lp.f, P.pos) > 200) return;
    float sp = clampf(t->spd / 128.f, 0, 1);
    Vector2 stack = Vector2Add(car_world(&lp, lp.hl * 0.45f, 0), (Vector2){0, lp.vert ? -12.f : -26.f});
    t->puffT -= dt * (t->spd > 3 ? 1.5f + t->spd / 14.f : 0.7f);
    if (t->puffT <= 0 && !in_tunnel(stack)) {
        t->puffT = 1;
        part_add(PA_SMOKE, stack, (Vector2){-lp.dir.x * t->spd * 0.25f + frange(-6, 6), -26 + frange(-6, 4)}, 1.7f, frange(3.5f, 5.5f), rgba(66, 62, 72, 255));
    }
    if ((t->spd < 1 && frand() < dt * 2.5f) || (t->spd > 1 && t->spd < 30 && frand() < dt * 6))
        part_add(PA_SMOKE, (Vector2){lp.c.x + frange(-14, 14), lp.c.y + 4}, (Vector2){frange(-14, 14), -10}, 0.9f, 3, rgba(236, 236, 240, 200));
    if (car_hidden(&lp)) return;
    int id = 7000 + ti * 8;
    if (t->spd > 2) {
        loop_at(LP_eng_steam, id, lp.f, 0.5f + 0.35f * sp, (ti == 2 ? 0.5f : 0.55f) + 0.6f * sp);
        CarPos mp = car_pos(ti, NCARS[ti] / 2);
        loop_at(LP_wheels, id + 1, mp.c, 0.28f * clampf(t->spd / 60.f, 0.2f, 1.2f), 0.55f + 0.5f * sp);
    } else loop_at(LP_simmer, id + 2, lp.f, 0.35f, 0.85f);
}

// ---------------------------------------------------------------- riding
// Aboard, you are inside a car: where you stand is kept in the car's own terms (along it, across it), so the
// car carries you round the bends while you walk its floor, and through the end doors into the next car.
static bool at_platform(int ti) { return trains[ti].wait > 0 && trains[ti].atStop >= 0; }

bool train_board_spot(int *ti, int *k) {
    if (P.train >= 0 || P.carry >= 0 || P.dead) return false;
    float best = 1e9f;
    for (int i = 0; i < NTRAIN; i++) {
        if (!train_out(i)) continue;
        for (int c = 0; c < NCARS[i]; c++) {
            CarPos cp = car_pos(i, c);
            if (car_hidden(&cp) || in_tunnel(cp.c)) continue;
            float lx, ly;
            car_local(&cp, P.pos, &lx, &ly);
            if (fabsf(lx) > cp.hl + 2) continue;
            float side = fabsf(ly) - cp.hw;
            if (side < -3 || side > 20 || side >= best) continue;
            best = side; *ti = i; *k = c;
        }
    }
    return best < 1e8f;
}

bool train_express_near(void) { return false; }

int train_fare(void) { return FARE; }
bool train_paying(int ti) { return ti == 0 && at_platform(ti); }

static void gold_alarm(void) {
    for (int i = 0; i < ntg; i++) if (tg[i].a >= 0 && act[tg[i].a].on && act[tg[i].a].alive) { act[tg[i].a].flags |= AF_ANGRY; actor_alert(&act[tg[i].a], P.pos); }
}

void train_board(int ti, int k) {
    bool paying = train_paying(ti);
    if (paying && P.money < FARE) { ui_msg(TextFormat("The fare is $%d. You can't make it.", FARE)); return; }
    bool moving = trains[ti].spd > 12;
    if (P.horse >= 0) player_dismount();
    if (P.veh >= 0) player_exit_veh();
    if (paying) { P.money -= FARE; sfx(SFX_coin, 0.4f, 1); }
    CarPos cp = car_pos(ti, k);
    float lx, ly;
    car_local(&cp, P.pos, &lx, &ly);
    P.train = (short)ti;
    P.tcar = (short)k;
    P.tlx = clampf(lx, -cp.hl + 5, cp.hl - 5);
    if (k == 0) P.tlx = clampf(P.tlx, -cp.hl + 3, -cp.hl + 15);
    P.tly = (ly >= 0 ? 1.f : -1.f) * (cp.hw - 4);
    P.holdupTgt = -1;
    P.lassoOut = false;
    P.vel = (Vector2){0, 0};
    P.pos = car_world(&cp, P.tlx, P.tly);
    if (moving) dust_puff(P.pos, 4, 30);
    if (ti == 2) {
        crime(CR_TRAIN, P.pos);
        gold_alarm();
        ui_msg("You're aboard the Gold Rush Special! Grab the gold and jump before she leaves.");
        ui_hint(21, "The gold train: hold E in a gold car to grab bars, or in the vault car to crack the vault. The guards ride inside. Space jumps off.");
    } else if (paying) ui_msg(TextFormat("All aboard %s. E gets you off at the next stop.", TNAME[ti]));
    else ui_msg(TextFormat(moving ? "You swing aboard %s." : "You climb aboard %s.", TNAME[ti]));
    ui_hint(20, "Aboard a train: walk through the cars with WASD, out through the end doors. Space jumps off, which hurts if she's moving. E gets you off at a station.");
}

void train_alight(void) {
    if (P.train < 0) return;
    int ti = P.train;
    Train *t = &trains[ti];
    CarPos cp = car_pos(ti, P.tcar);
    float pref = P.tly >= 0 ? 1.f : -1.f;
    Vector2 best = car_world(&cp, P.tlx, pref * (cp.hw + 11));
    float bs = -1;
    for (int k = 0; k < 2; k++) {
        float sg = k ? -pref : pref;
        Vector2 q = car_world(&cp, P.tlx, sg * (cp.hw + 11));
        int tx = (int)floorf(q.x / TILE), ty = (int)floorf(q.y / TILE);
        float sc = (tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && ter[ty][tx] == T_BOARD) ? 3 : 2 - k;
        if (blocked_at(q, 4)) sc = 0;
        if (sc > bs) { bs = sc; best = q; }
    }
    P.train = -1;
    P.pos = find_free(best, 40);
    P.vel = (Vector2){0, 0};
    if (t->spd > 12) {
        Vector2 out = Vector2Normalize(Vector2Subtract(P.pos, cp.c));
        P.dodgeT = 0.3f; P.dodgeDir = out; P.invT = 0;
        damage_player(6 + t->spd * 0.08f, cp.c);
        dust_puff(P.pos, 6, 40);
        ui_msg("You jump and hit the dirt rolling.");
    } else sfx(SFX_thud, 0.25f, 1.3f);
}

void train_drop_rider(void) {
    if (P.train < 0) return;
    CarPos cp = car_pos(P.train, P.tcar);
    P.train = -1;
    P.pos = find_free(car_world(&cp, P.tlx, (P.tly >= 0 ? 1 : -1) * (cp.hw + 12)), 60);
}

bool train_riding_moving(void) { return P.train >= 0 && trains[P.train].spd > 12; }

float train_rider_key(void) { return P.pos.y; }

void train_ride_input(Vector2 in, float dt) {
    if (P.train < 0) return;
    if (kpress(KEY_SPACE)) { train_alight(); return; }
    int ti = P.train;
    CarPos cp = car_pos(ti, P.tcar);
    if (Vector2Length(in) > 1) in = Vector2Normalize(in);
    float spd = 48;
    P.tlx += Vector2DotProduct(in, cp.dir) * spd * dt;
    P.tly += Vector2DotProduct(in, cp.perp) * spd * dt;
    P.tly = clampf(P.tly, -(cp.hw - 4), cp.hw - 4);
    float front = P.tcar == 0 ? -cp.hl + 16 : cp.hl - 3;
    if (P.tlx > front) {
        if (P.tcar > 0 && P.tcar - 1 != 0) { P.tcar--; CarPos np = car_pos(ti, P.tcar); P.tlx = -np.hl + 4; }
        else if (P.tcar == 1) { P.tcar = 0; CarPos np = car_pos(ti, 0); P.tlx = -np.hl + 4; }
        else P.tlx = front;
    } else if (P.tlx < -cp.hl + 3) {
        if (P.tcar < NCARS[ti] - 1) { P.tcar++; CarPos np = car_pos(ti, P.tcar); P.tlx = (P.tcar == 0 ? -np.hl + 15 : np.hl - 4); }
        else P.tlx = -cp.hl + 3;
    }
    P.vel = Vector2Scale(in, spd);
}

// ---------------------------------------------------------------- the Gold Rush Special
static void gold_guards(void) {
    static const struct { short type, car; float lx, ly; const char *name; } GD[] = {
        {AT_GUARD, 1, -12, 3, "Railroad guard"}, {AT_DEPUTY, 1, 13, -3, "Railroad guard"}, {AT_GUARD, 4, -6, 2, "Vault guard"}, {AT_MARSHAL, 6, 5, 0, "Railroad detective"},
    };
    ntg = 0;
    for (int i = 0; i < 4; i++) {
        CarPos cp = car_pos(2, GD[i].car);
        int ai = actor_spawn(GD[i].type, car_world(&cp, GD[i].lx, GD[i].ly));
        if (ai < 0) continue;
        snprintf(act[ai].name, sizeof act[ai].name, "%s", GD[i].name);
        tg[ntg++] = (TrainGuard){(short)ai, GD[i].car, GD[i].lx, GD[i].ly};
    }
}

static void gold_start(void) {
    Train *g = &trains[2];
    memset(g, 0, sizeof *g);
    g->on = true; g->kind = 2; g->dir = 1;
    g->u = -train_len(2) - 40;
    g->spd = 70;
    g->atStop = g->leftStop = -1;
    for (int k = 0; k < NCARS[2]; k++) goldLeft[k] = CARS[2][k] == CK_GOLD ? 6 : 0;
    vaultDone = false;
    // the line is cleared for her: the local waits in the yard, the express up in the hills
    if (trains[0].on) { localHeld = true; trains[0].on = false; trains[0].inZone = false; }
    trains[1].offT = 1e8f;
    trackTok = -1;
    gold_guards();
    ui_banner("THE GOLD RUSH SPECIAL", "Three laps of the railroad, then she's gone east. She won't stop for anybody.");
    sfx(SFX_train_whistle, 0.5f, 0.84f);
}

static void gold_end(void) {
    if (P.train == 2) train_alight();
    trains[2].on = false;
    for (int i = 0; i < ntg; i++) if (tg[i].a >= 0 && act[tg[i].a].on && act[tg[i].a].alive) act[tg[i].a].on = false;
    ntg = 0;
    if (localHeld) { trains[0].on = true; trains[0].spd = 0; trains[0].wait = 4; trains[0].atStop = -1; localHeld = false; }
    trains[1].offT = 20 + (float)(rand() % 40);
    ui_msg("The Gold Rush Special is gone east.");
}

static bool gold_can_start(void) {
    if (trains[1].on && trains[1].offT <= 0) return false;
    if (P.train == 0 || P.train == 1) return false;
    if (trains[0].on)
        for (int k = 0; k < NCARS[0]; k++) { CarPos cp = car_pos(0, k); if (on_screen(cp.c, 120)) return false; }
    return true;
}

static void gold_schedule(void) {
    int day = (int)G.day;
    if (day % 2 != 1) return;
    if (G.clock >= 6 && G.clock < 13 && goldToldDay != day) {
        goldToldDay = day;
        ui_msg("Word on the wire: the Gold Rush Special runs today at one o'clock. Three laps of the railroad, then she's gone.");
    }
    // from noon the express is kept up in the hills once it's off the line, so the line is clear for her
    if (!trains[2].on && goldRanDay != day && G.clock >= 12 && G.clock < 16 && trains[1].on && trains[1].offT > 0) trains[1].offT = fmaxf(trains[1].offT, 20);
    if (!trains[2].on && G.clock >= 13 && G.clock < 16 && goldRanDay != day && gold_can_start()) { goldRanDay = day; gold_start(); }
}

void gold_force_start(void) {
    if (!routesReady) trains_spawn();
    if (trains[2].on) return;
    if (P.train == 0 || P.train == 1) train_drop_rider();
    if (trains[1].on && trains[1].offT <= 0) { trains[1].u = -train_len(1) - 40; trains[1].spd = 0; }
    goldRanDay = (int)G.day;
    gold_start();
}

// the guards ride inside: they move about their car, and the car carries them
static void guards_before(void) {
    for (int i = 0; i < ntg; i++) {
        if (tg[i].a < 0) continue;
        Actor *a = &act[tg[i].a];
        if (!a->on || !a->alive || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_DOWN || a->state == AS_DEAD) { tg[i].a = -1; continue; }
        CarPos cp = car_pos(2, tg[i].car);
        float lx, ly;
        car_local(&cp, a->pos, &lx, &ly);
        tg[i].lx = clampf(lx, -cp.hl + 4, cp.hl - 4);
        tg[i].ly = clampf(ly, -(cp.hw - 4), cp.hw - 4);
    }
}

static void guards_after(void) {
    for (int i = 0; i < ntg; i++) {
        if (tg[i].a < 0) continue;
        CarPos cp = car_pos(2, tg[i].car);
        act[tg[i].a].pos = car_world(&cp, tg[i].lx, tg[i].ly);
        act[tg[i].a].knock = (Vector2){0, 0};
    }
}

int train_loot_kind(int *left) {
    if (P.train < 0) return 0;
    int kind = CARS[P.train][P.tcar];
    if (P.train == 2 && kind == CK_GOLD && goldLeft[P.tcar] > 0) { if (left) *left = goldLeft[P.tcar]; return 1; }
    if (P.train == 2 && kind == CK_VAULT && !vaultDone) return 2;
    if (P.train == 1 && kind == CK_EXPRESS && !boxDone) return 3;
    return 0;
}

void train_grab_gold(void) {
    int left;
    if (train_loot_kind(&left) != 1) return;
    goldLeft[P.tcar]--;
    P.gold++;
    loot_add(120);
    dnum_text(P.pos, "Gold bar", rgba(255, 226, 90, 255));
    sfx(SFX_coins, 0.5f, 0.8f);
    if (goldLeft[P.tcar] == 0) ui_msg("That car's picked clean.");
}

void train_crack_vault(void) {
    int k = train_loot_kind(NULL);
    float m = 1 + 0.05f * outlaw_rank_i();
    if (k == 2) {
        vaultDone = true;
        int amt = (int)(irange(520, 820) * m);
        P.money += amt; P.gold += 3;
        loot_add(amt + 360);
        dnum_text(P.pos, TextFormat("+$%d and 3 gold bars", amt), rgba(255, 226, 90, 255));
        sfx(SFX_coins, 0.7f, 0.7f);
        heist_done(5);
    } else if (k == 3) {
        boxDone = true;
        int amt = (int)(irange(180, 320) * m);
        P.money += amt;
        loot_add(amt);
        crime(CR_TRAIN, P.pos);
        dnum_text(P.pos, TextFormat("+$%d", amt), rgba(255, 226, 90, 255));
        sfx(SFX_coins, 0.6f, 0.8f);
        ui_msg("The express strongbox breaks open.");
    }
}

const char *gold_hud(void) {
    if (trains[2].on) {
        Train *g = &trains[2];
        if (g->u < 0) return "THE GOLD RUSH SPECIAL - coming out of the west tunnel";
        if (g->u > sA1 + GOLD_LAPS * rlLen[1] + (GOLD_LAPS - 1) * routeA) return "THE GOLD RUSH SPECIAL - heading east out of the territory";
        int lap = g->u < sA1 ? 1 : 1 + (int)((g->u - sA1) / (rlLen[1] + routeA));
        if (lap > GOLD_LAPS) lap = GOLD_LAPS;
        return TextFormat("THE GOLD RUSH SPECIAL - lap %d of %d", lap, GOLD_LAPS);
    }
    int day = (int)G.day;
    if (day % 2 == 1 && G.clock >= 6 && G.clock < 13) return "Gold Rush Special due at one o'clock";
    return NULL;
}

void gold_debug(void) {
    Train *g = &trains[2];
    int alive = 0;
    for (int i = 0; i < ntg; i++) alive += tg[i].a >= 0 && act[tg[i].a].on && act[tg[i].a].alive;
    CarPos lp = car_pos(2, 0);
    fprintf(stderr, "GOLD on %d u %.0f of %.0f spd %.0f at %.1f,%.1f guards %d gold %d,%d,%d vault %d local %d express off %.0f rider %d car %d day %.3f clock %.2f ran %d can %d hud '%s'\n", g->on, g->u, gold_len(), g->spd,
            lp.f.x / TILE, lp.f.y / TILE, alive, goldLeft[2], goldLeft[3], goldLeft[5], vaultDone, trains[0].on, trains[1].offT, P.train, P.tcar, G.day, G.clock, goldRanDay, gold_can_start(), gold_hud() ? gold_hud() : "");
}

void train_tp_beside(int ti, int k, int side) {
    if (ti < 0 || ti >= NTRAIN || k < 0 || k >= NCARS[ti] || !trains[ti].on) return;
    CarPos cp = car_pos(ti, k);
    P.pos = find_free(car_world(&cp, 0, (side ? -1 : 1) * (cp.hw + 12)), 30);
    update_camera(0, true);
}

void gold_tp(int car) {
    if (!trains[2].on || car < 0 || car >= NCARS[2]) return;
    CarPos cp = car_pos(2, car);
    P.pos = find_free(car_world(&cp, 0, cp.hw + 13), 30);
    update_camera(0, true);
}

// ---------------------------------------------------------------- the frame
void trains_update(float dt) {
    if (!worldReady || G.state != ST_PLAY) return;
    if (!routesReady) { trains_spawn(); if (!routesReady) return; }
    gold_schedule();
    guards_before();
    for (int i = 0; i < NTRAIN; i++) if (trains[i].on) { step(i, dt); if (trains[i].on) { hit_things(i, dt); effects(i, dt); } }
    guards_after();
    // whoever stands in the way gets shouldered aside, and the engineer leans on the whistle
    for (int i = 0; i < NTRAIN; i++) {
        Train *t = &trains[i];
        if (!train_out(i) || t->spd < 20) continue;
        Vector2 ahead = route_pos(t, t->u + 140, NULL, NULL);
        if (P.train < 0 && vdist(ahead, P.pos) < 100 && !in_tunnel(ahead)) whistle(t, car_pos(i, 0).f, 0.85f);
        int tx = (int)floorf(ahead.x / TILE), ty = (int)floorf(ahead.y / TILE);
        if (tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && (tfl[ty][tx] & TF_ROAD) && !(tfl[ty][tx] & TF_TOWN)) whistle(t, car_pos(i, 0).f, 0.6f);
    }
    if (P.train >= 0) {
        if (!trains[P.train].on) P.train = -1;
        else {
            Train *t = &trains[P.train];
            CarPos cp = car_pos(P.train, P.tcar);
            P.pos = car_world(&cp, P.tlx, P.tly);
            // nobody rides into the hills: off before the tunnel
            if (in_tunnel(route_pos(t, car_front_u(P.train, P.tcar) + 75, NULL, NULL))) { train_alight(); ui_msg("You jump clear before the tunnel."); }
            else if (t->wait > 0 && t->atStop >= 0 && t->wait > 13.5f - dt) ui_msg(TextFormat("%s. Press E to get off.", RSTA[t->atStop].name));
        }
    } else if (!P.dead) {
        if (P.horse >= 0) { if (push_out(&horses[P.horse].pos, 6, -1)) P.pos = horses[P.horse].pos; }
        else if (P.veh >= 0) { if (push_out(&veh[P.veh].pos, 9, -1)) P.pos = veh[P.veh].pos; }
        else push_out(&P.pos, 4, -1);
    }
    for (int i = 0; i < MAX_ACT; i++) {
        if (!act[i].on || act[i].state == AS_CARRIED || !on_screen(act[i].pos, 200)) continue;
        bool rider = false;
        for (int g = 0; g < ntg; g++) if (tg[g].a == i) rider = true;
        if (!rider) push_out(&act[i].pos, 4, -1);
    }
    for (int i = 0; i < MAX_HORSE; i++) if (horses[i].on && horses[i].rider == -1 && on_screen(horses[i].pos, 200)) push_out(&horses[i].pos, 6, -1);
    for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && i != P.veh && on_screen(veh[i].pos, 300)) push_out(&veh[i].pos, 9, -1);
    if (TRL.on && on_screen(TRL.pos, 200)) push_out(&TRL.pos, 5, -1);
}

// ---------------------------------------------------------------- drawing
void trains_queue(void) {
    if (!routesReady) return;
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!train_out(ti) || ti == P.train) continue;
        for (int k = 0; k < NCARS[ti]; k++) {
            CarPos cp = car_pos(ti, k);
            if (car_hidden(&cp) || !on_screen(cp.c, 90)) continue;
            dq_add(DK_TRAIN, ti * 8 + k, cp.key);
        }
    }
}

static int gold_fill(int ti, int k) { int n = ti == 2 ? goldLeft[k] : 6; return n >= 4 ? 0 : n >= 1 ? 1 : 2; }

void train_car_draw(int idx) {
    int ti = idx / 8, k = idx % 8;
    if (ti >= NTRAIN || k >= NCARS[ti]) return;
    CarPos cp = car_pos(ti, k);
    int kind = CARS[ti][k];
    if (!cp.vert) {
        int id = kind == CK_LOCO ? SP_P_LOCO : kind == CK_PASS ? SP_P_PASSCAR : kind == CK_EXPRESS ? SP_TRAINX : kind == CK_GOLD ? SP_GOLDH + gold_fill(ti, k)
               : kind == CK_VAULT ? SP_GOLDH + 3 : kind == CK_CABOOSE ? SP_GOLDH + 4 : SP_P_BOXCAR;
        float rot = cp.east ? cp.ang : cp.ang - PI;
        while (rot > PI) rot -= 2 * PI;
        while (rot < -PI) rot += 2 * PI;
        const SprRect *s = &SPR[id];
        if (fabsf(rot) < 0.03f) spr(SP_SHADOW + 3, cp.c.x, cp.c.y + 8, false, rgba(255, 255, 255, 70));
        spr_turn(id, cp.c.x, cp.c.y, !cp.east, (float)s->px, (float)(s->h - 1 - 7), rot * RAD2DEG, WHITE);
        return;
    }
    int id = kind == CK_LOCO ? SP_TRAINV + (cp.south ? 0 : 1) : kind == CK_GOLD ? SP_GOLDV + gold_fill(ti, k) : kind == CK_VAULT ? SP_GOLDV + 3 : kind == CK_CABOOSE ? SP_GOLDV + 4
           : SP_TRAINV + (kind == CK_BOX ? 2 : kind == CK_PASS ? 3 : 4);
    const SprRect *s = &SPR[id];
    float foot = clen(kind) - 2;
    // half into a tunnel: only what is still outside the hill shows
    for (int i = 0; i < 2; i++) {
        float x = rportal[i].x * TILE + 8.f, yc = (rportal[i].y + 1) * TILE;
        if (fabsf(cp.c.x - x) < 14 && fminf(cp.f.y, cp.r.y) < yc) {
            float by = fmaxf(cp.f.y, cp.r.y) + 1, top = by - s->py;
            int skip = (int)(yc - (kind == CK_LOCO ? 19 : 17) - top);
            if (skip >= s->h) return;
            spr_crop_top(id, cp.c.x, by, false, skip, WHITE);
            return;
        }
    }
    float rot = cp.south ? cp.ang - PI / 2 : cp.ang + PI / 2;
    while (rot > PI) rot -= 2 * PI;
    while (rot < -PI) rot += 2 * PI;
    spr_turn(id, cp.c.x, cp.c.y, false, (float)s->px, (float)(s->h - 1) - foot / 2, rot * RAD2DEG, WHITE);
}

// the train you ride shows its insides: floor plans that turn with the cars
void train_draw_interiors(void) {
    if (P.train < 0 || !trains[P.train].on) return;
    int ti = P.train;
    for (int k = 0; k < NCARS[ti]; k++) {
        CarPos cp = car_pos(ti, k);
        if (car_hidden(&cp) || !on_screen(cp.c, 90)) continue;
        int kind = CARS[ti][k];
        int id = SP_TRAININ + (kind == CK_LOCO ? 0 : kind == CK_BOX ? 1 : kind == CK_PASS ? 2 : kind == CK_EXPRESS ? 3 : kind == CK_GOLD ? 4 + gold_fill(ti, k) : kind == CK_VAULT ? 7 : 8);
        const SprRect *s = &SPR[id];
        spr_turn(id, cp.c.x, cp.c.y, false, s->w * 0.5f, s->h * 0.5f, cp.ang * RAD2DEG, WHITE);
        if (k + 1 < NCARS[ti]) {
            CarPos np = car_pos(ti, k + 1);
            Vector2 a = car_world(&cp, -cp.hl - 1, 0), b = car_world(&np, np.hl + 1, 0);
            Vector2 m = Vector2Lerp(a, b, 0.5f);
            DrawRectanglePro((Rectangle){roundf(m.x - icam.x), roundf(m.y - icam.y), 6, 8}, (Vector2){3, 4}, cp.ang * RAD2DEG, rgba(60, 44, 30, 255));
        }
    }
}

// the bends are drawn, not tiled: gravel, ties, then the two rails
void rail_draw_bends(float x0, float y0, float x1, float y1) {
    static const Color TIE = {110, 74, 46, 255}, TIED = {78, 50, 32, 255}, STEEL = {154, 160, 174, 255}, SH = {90, 96, 112, 255};
    for (int i = 0; i < nrarc; i++) {
        RailArc *a = &rarc[i];
        if (a->c.x + a->r + 10 < x0 || a->c.x - a->r - 10 > x1 || a->c.y + a->r + 10 < y0 || a->c.y - a->r - 10 > y1) continue;
        float len = fabsf(a->sw) * a->r;
        for (float d = 0; d <= len; d += 1.5f) {
            float ang = a->a0 + a->sw * d / len;
            unsigned h = (unsigned)(i * 977 + (int)(d * 13)) * 2654435761u;
            for (int o = -6; o <= 5; o += 3) {
                if (((h >> (o + 8)) & 3) != 0) continue;
                float rr = a->r + o + ((h >> 3) & 1);
                int px = (int)roundf(a->c.x + cosf(ang) * rr - icam.x), py = (int)roundf(a->c.y + sinf(ang) * rr - icam.y);
                DrawRectangle(px, py, 1, 1, (h >> 5) & 1 ? (Color){160, 138, 108, 255} : (Color){140, 120, 94, 255});
            }
        }
        for (float d = 2; d <= len; d += 5) {
            float ang = a->a0 + a->sw * d / len;
            Vector2 in = {a->c.x + cosf(ang) * (a->r - 7) - icam.x, a->c.y + sinf(ang) * (a->r - 7) - icam.y};
            Vector2 out = {a->c.x + cosf(ang) * (a->r + 7) - icam.x, a->c.y + sinf(ang) * (a->r + 7) - icam.y};
            DrawLineEx(in, out, 3, TIE);
            Vector2 sh = {cosf(ang + PI / 2) * 1.2f * (a->sw > 0 ? 1 : -1), sinf(ang + PI / 2) * 1.2f * (a->sw > 0 ? 1 : -1)};
            DrawLineEx(Vector2Add(in, sh), Vector2Add(out, sh), 1, TIED);
        }
        for (int side = -1; side <= 1; side += 2) {
            float rr = a->r + side * 3.5f;
            int lx = -9999, ly = -9999;
            for (float d = 0; d <= len; d += 0.5f) {
                float ang = a->a0 + a->sw * d / len;
                int px = (int)roundf(a->c.x + cosf(ang) * rr - icam.x), py = (int)roundf(a->c.y + sinf(ang) * rr - icam.y);
                if (px == lx && py == ly) continue;
                lx = px; ly = py;
                DrawRectangle(px, py + 1, 1, 1, SH);
                DrawRectangle(px, py, 1, 1, STEEL);
            }
        }
    }
}

void rail_draw_portal(int i) {
    spr(SP_PORTAL, rportal[i].x * TILE + 8.f, (rportal[i].y + 1) * TILE - 1.f, false, WHITE);
}

int rail_portal_at(int tx, int ty) {
    for (int i = 0; i < 2; i++) if (ty == rportal[i].y && abs(tx - rportal[i].x) <= 2) return i;
    return -1;
}

// ---------------------------------------------------------------- maps and debugging
void trains_map(float mx, float my, float sc) {
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!train_out(ti) || ti == 2) continue;
        CarPos cp = car_pos(ti, 0);
        if (car_hidden(&cp)) continue;
        int x = (int)(mx + cp.c.x / TILE * sc), y = (int)(my + cp.c.y / TILE * sc);
        DrawRectangle(x - 2, y - 2, 5, 4, rgba(20, 12, 28, 255));
        DrawRectangle(x - 1, y - 1, 3, 2, ti ? rgba(240, 180, 120, 255) : rgba(240, 240, 240, 255));
    }
}

// the Gold Rush Special stands out on the maps: a gold engine with its name on the big map,
// a beacon on the minimap, and an arrow on the minimap's rim pointing the way when she's off it
void gold_map(float mx, float my, float sc, bool big, float cx0, float cy0, float cw, float ch) {
    if (!trains[2].on) return;
    CarPos cp = car_pos(2, 0);
    Vector2 at = cp.c;
    if (car_hidden(&cp)) at = (Vector2){rportal[trains[2].u < 1000 ? 0 : 1].x * TILE + 8.f, (rportal[trains[2].u < 1000 ? 0 : 1].y + 1) * TILE + 0.f};
    float x = mx + at.x / TILE * sc, y = my + at.y / TILE * sc;
    Color gold = rgba(255, 214, 60, 255), dark = rgba(20, 12, 28, 255);
    float pulse = 0.5f + 0.5f * sinf(gtime * 5);
    bool inside = x >= cx0 + 3 && y >= cy0 + 3 && x <= cx0 + cw - 3 && y <= cy0 + ch - 3;
    if (inside) {
        DrawCircleLines((int)x, (int)y, 4 + 3 * pulse, cfade(gold, 0.9f - 0.5f * pulse));
        // a little engine: boiler, cab, smokestack
        DrawRectangle((int)x - 5, (int)y - 2, 11, 6, dark);
        DrawRectangle((int)x - 4, (int)y - 1, 6, 4, gold);
        DrawRectangle((int)x + 2, (int)y - 3, 3, 6, dark);
        DrawRectangle((int)x + 3, (int)y - 2, 1, 4, rgba(200, 150, 30, 255));
        DrawRectangle((int)x - 3, (int)y - 4, 2, 3, dark);
        if (big) text_sh("GOLD TRAIN", x + 8, y - 5, 10, gold);
        return;
    }
    if (big) return;
    // off the minimap: an arrow on its rim
    float ccx = cx0 + cw / 2, ccy = cy0 + ch / 2, dx = x - ccx, dy = y - ccy;
    float k = fminf((cw / 2 - 7) / fmaxf(fabsf(dx), 0.01f), (ch / 2 - 7) / fmaxf(fabsf(dy), 0.01f));
    float ax = ccx + dx * k, ay = ccy + dy * k, ang = atan2f(dy, dx);
    Vector2 tip = {ax + cosf(ang) * 6.5f, ay + sinf(ang) * 6.5f}, l = {ax + cosf(ang + 2.4f) * 5.5f, ay + sinf(ang + 2.4f) * 5.5f}, r = {ax + cosf(ang - 2.4f) * 5.5f, ay + sinf(ang - 2.4f) * 5.5f};
    DrawTriangle(tip, r, l, dark);
    DrawTriangle(tip, l, r, dark);
    Vector2 t2 = {ax + cosf(ang) * 4.5f, ay + sinf(ang) * 4.5f}, l2 = {ax + cosf(ang + 2.4f) * 3.4f, ay + sinf(ang + 2.4f) * 3.4f}, r2 = {ax + cosf(ang - 2.4f) * 3.4f, ay + sinf(ang - 2.4f) * 3.4f};
    Color fill = {(unsigned char)(255), (unsigned char)(214 + 41 * pulse), (unsigned char)(60 + 150 * pulse), 255};
    DrawTriangle(t2, r2, l2, fill);
    DrawTriangle(t2, l2, r2, fill);
}

// closest the trains' cars come to each other, out in the open
float trains_gap(void) {
    float best = 1e9f;
    for (int ta = 0; ta < NTRAIN; ta++)
        for (int tb = ta + 1; tb < NTRAIN; tb++) {
            if (!train_out(ta) || !train_out(tb)) continue;
            for (int a = 0; a < NCARS[ta]; a++) {
                CarPos pa = car_pos(ta, a);
                if (car_hidden(&pa)) continue;
                for (int b = 0; b < NCARS[tb]; b++) {
                    CarPos pb = car_pos(tb, b);
                    if (car_hidden(&pb)) continue;
                    best = fminf(best, vdist(pa.c, pb.c));
                }
            }
        }
    return best;
}

void trains_debug(void) {
    for (int i = 0; i < NTRAIN; i++) {
        Train *t = &trains[i];
        CarPos cp = car_pos(i, 0);
        fprintf(stderr, "TRAIN %d on %d u %.0f spd %.0f wait %.1f off %.0f dir %d at %.1f,%.1f stop %d tok %d hidden %d\n", i, t->on, t->u, t->spd, t->wait, t->offT, t->dir, cp.f.x / TILE, cp.f.y / TILE, t->atStop, trackTok, car_hidden(&cp));
    }
}

void trains_tp(int ti, float u) {
    if (!routesReady) trains_spawn();
    if (ti < 0 || ti >= NTRAIN) return;
    trains[ti].u = u;
    trains[ti].offT = 0;
    trains[ti].spd = 0;
    trains[ti].wait = 0;
}

float train_route_len(int ti) { return ti == 0 ? routeLocal : ti == 2 ? gold_len() : rlLen[0]; }
float train_stop_u(int ti, int dir, int k) { int di = dir > 0 ? 0 : 1; return k < nstop[ti][di] ? stopU[ti][di][k] : -1; }

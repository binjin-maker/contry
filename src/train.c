// The railroad: the main line from tunnel to tunnel, the territory loop through Perdition, San Lazaro and
// Dry Gulch, their stations, and the two trains. The loop shares the main line between its two junctions,
// and that stretch is single track: whoever is on it holds it, and the other waits at the signal.
#include "game.h"
#include <ctype.h>

Vector2 rlPt[NRL][RLN_MAX];
unsigned char rlBend[NRL][RLN_MAX];
int rlN[NRL];
float rlLen[NRL];
RailArc rarc[MAX_RARC];
int nrarc;
#define PORT_W WX(22)
#define PORT_E WX(WEST_W - 23)
RailPortal rportal[2] = {{PORT_W, RAIL_Y - 8}, {PORT_E, RAIL_Y - 8}};
unsigned char rkind[MAP_H][MAP_W];
Train trains[NTRAIN];

static const short L0C[][2] = {{PORT_W, RAIL_Y - 11}, {PORT_W, RAIL_Y}, {PORT_E, RAIL_Y}, {PORT_E, RAIL_Y - 11}};
// the loop: off the main line at the east junction, down past Perdition, west past San Lazaro, up past Dry Gulch,
// and back onto the main line at the west junction. Each station sits a short walk from its town.
#define JN_E WX(WSC(480))
#define JN_W WX(WSC(100))
#define LY_PERD (TY_PERDITION + 26)
#define LY_LAZ (TY_LAZARO - 29)
#define LY_GULCH (TY_GULCH - 27)
#define LY_MID (LY_PERD + (LY_LAZ - LY_PERD) * 22 / 31)
static const short L1C[][2] = {{JN_E - 3, RAIL_Y}, {JN_E, RAIL_Y}, {JN_E, WY(WSC(196))}, {WX(WSC(515)), WY(WSC(196))}, {WX(WSC(515)), LY_PERD}, {WX(WSC(406)), LY_PERD}, {WX(WSC(406)), LY_MID}, {WX(WSC(316)), LY_MID},
                               {WX(WSC(316)), LY_LAZ}, {WX(WSC(169)), LY_LAZ}, {WX(WSC(169)), LY_GULCH}, {JN_W, LY_GULCH}, {JN_W, RAIL_Y}, {JN_W + 3, RAIL_Y}};
#define BEND_R 40.f

RailStation RSTA[NRSTA] = {
    {"Copperhead", 0, TX_COPPER - 10, TX_COPPER + 12, RAIL_Y, -1},
    {"Whistle Stop", 0, TX_WHISTLE - 8, TX_WHISTLE + 8, RAIL_Y, -1},
    {"Perdition", 1, TX_PERDITION - 7, TX_PERDITION + 14, LY_PERD, -1},
    {"San Lazaro", 1, TX_LAZARO - 29, TX_LAZARO - 8, LY_LAZ, 1},
    {"Dry Gulch", 1, TX_GULCH - 11, TX_GULCH + 10, LY_GULCH, 1},
};

static const unsigned char CARS[NTRAIN][8] = {{CK_LOCO, CK_BOX, CK_PASS, CK_PASS}, {CK_LOCO, CK_EXPRESS, CK_PASS, CK_PASS, CK_PASS},
                                              {CK_LOCO, CK_PASS, CK_GOLD, CK_GOLD, CK_VAULT, CK_GOLD, CK_CABOOSE}, {CK_LOCO, CK_PASS, CK_PASS},
                                              {CK_LOCO, CK_BOX, CK_PASS, CK_PASS, CK_BOX}, {CK_LOCO, CK_PASS, CK_PASS, CK_BOX, CK_BOX},
                                              {CK_LOCO, CK_EXPRESS, CK_PASS, CK_PASS}, {CK_LOCO, CK_PASS, CK_PASS, CK_PASS, CK_EXPRESS},
                                              {CK_LOCO, CK_BOX, CK_BOX, CK_BOX, CK_BOX, CK_CABOOSE}};
static const int NCARS[NTRAIN] = {4, 5, 7, 3, 5, 5, 4, 5, 6};
static const char *TNAME[NTRAIN] = {"the Territory local", "the Overland Express", "the Gold Rush Special", "the posse special", "the Canyon Limited", "the Northern Mail",
                                    "the Timberline Flyer", "the Bonanza Belle", "the Sandsea Freight"};
static const float HPMAX[NTRAIN] = {700, 900, 1400, 800, 900, 900, 900, 950, 1100};
// trains 4 and up run round a loop of their own: the canyon line (2), or the North loop (3)
#define LOOPT(ti) ((ti) >= 4)
#define FREIGHT 8
static int tline(int ti) { return ti == 6 || ti == 7 ? 3 : 2; }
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
    Vector2 P[128], A[128], B[128];
    int arcOf[128];
    if (n > 128) n = 128;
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
    static short L2C[128][2];
    int n2 = canyon_line_corners(L2C, 128);
    build_line(2, (const short (*)[2])L2C, n2);
    canyon_stations(&RSTA[5]);
    static short L3C[64][2];
    int n3 = north_line_corners(L3C, 64);
    build_line(3, (const short (*)[2])L3C, n3);
    north_stations(&RSTA[11]);
    for (int L = 0; L < NRL; L++) TraceLog(LOG_INFO, "RAIL: line %d, %d samples, %.0f tiles%s", L, rlN[L], rlLen[L] / TILE, rlN[L] >= RLN_MAX ? " (FULL)" : "");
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
    if (t->kind == 4 || t->kind == 5) {
        int ln = t->kind == 4 ? 2 : 3;
        float L = rlLen[ln] > 1 ? rlLen[ln] : 1;
        u = fmodf(u, L);
        if (u < 0) u += L;
        *line = ln; *s = u;
        return;
    }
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
    if (LOOPT(ti)) return s;
    if (ti == 0) return line == 0 ? s - sA0 : routeA + s;
    return dir > 0 ? s : rlLen[0] - s;
}

static void routes_init(void) {
    if (rlN[0] < 2 || rlN[1] < 2) return;
    sA0 = rl_nearest(0, rlPt[1][rlN[1] - 1]);
    sA1 = rl_nearest(0, rlPt[1][0]);
    routeA = sA1 - sA0;
    routeLocal = routeA + rlLen[1];
    zoneS0 = rl_nearest(0, (Vector2){(JN_W - 8) * TILE + 8.f, RAIL_Y * TILE + 8.f});
    zoneS1 = rl_nearest(0, (Vector2){(JN_E + 8) * TILE + 8.f, RAIL_Y * TILE + 8.f});
    sigEast = rl_nearest(0, (Vector2){(JN_W - 12) * TILE + 8.f, RAIL_Y * TILE + 8.f});
    sigWest = rl_nearest(0, (Vector2){(JN_E + 12) * TILE + 8.f, RAIL_Y * TILE + 8.f});
    sigLocal = routeA + rl_nearest(1, (Vector2){JN_W * TILE + 8.f, (RAIL_Y + 12) * TILE + 8.f});
    relLocal = routeA + rl_nearest(1, (Vector2){JN_E * TILE + 8.f, (RAIL_Y + 10) * TILE + 8.f});
    memset(nstop, 0, sizeof nstop);
    for (int ti = 0; ti < NTRAIN; ti++)
        for (int di = 0; di < 2; di++) {
            int dir = di ? -1 : 1;
            if ((ti == 0 || LOOPT(ti)) && di) continue;
            float len = train_len(ti);
            for (int k = 0; k < NRSTA; k++) {
                const RailStation *st = &RSTA[k];
                if (LOOPT(ti) ? st->line != tline(ti) : st->line > 1) continue;
                if (ti == 2 || ti == 3 || ti == FREIGHT) continue;   // the gold train, the posse and the freight don't keep the timetable
                if (ti == 1 && k != 0) continue;   // the express only stops in Copperhead
                if (ti == 1 && st->line != 0) continue;
                Vector2 c = st->vert ? (Vector2){st->y * TILE + 8.f, (st->x0 + st->x1) * 0.5f * TILE + 8.f} : (Vector2){(st->x0 + st->x1) * 0.5f * TILE + 8.f, st->y * TILE + 8.f};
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
    Train *p = &trains[3];
    memset(p, 0, sizeof *p);
    p->kind = 3; p->dir = 1;
    p->atStop = p->leftStop = -1;
    for (int k = 4; k < NTRAIN; k++) {
        Train *c = &trains[k];
        int ln = tline(k);
        memset(c, 0, sizeof *c);
        c->on = rlN[ln] > 2; c->kind = ln == 2 ? 4 : 5; c->dir = 1;
        // two passenger trains half a lap apart on each loop; the freight a quarter lap behind the first
        float at = k == 5 || k == 7 ? 0.5f : k == FREIGHT ? 0.75f : 0;
        c->u = at * rlLen[ln] + train_len(k) + 60;
        c->atStop = c->leftStop = -1;
    }
    for (int i = 0; i < NTRAIN; i++) trains[i].hp = trains[i].hpMax = HPMAX[i];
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
        if (fabsf(p.x - x) < 14 && p.y < yc && p.y > yc - 40 * TILE) return true;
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
static bool vaultDone, boxDone[NTRAIN];
static int goldRanDay = -1, goldToldDay = -1;
static bool localHeld, goldRobbed;
// everybody riding inside a train who isn't you: the gold train's guards, and the folks in the coaches
// role: 0 guard, 1 passenger, 2 conductor. gcar, gx, gy: where they're walking to, when walk is set; wT: until they get up again
typedef struct { short a, car, gcar; float lx, ly, gx, gy, wT; signed char ti, role; bool walk; } TrainGuard;
#define MAX_TG 80
static TrainGuard tg[MAX_TG];
static int ntg;
static signed char rideTrain[MAX_ACT];   // which train each actor rides, +1
static bool paxOn[NTRAIN];

static void rider_add(int ai, int ti, int car, float lx, float ly, int role) {
    if (ai < 0 || ntg >= MAX_TG) return;
    tg[ntg++] = (TrainGuard){(short)ai, (short)car, (short)car, lx, ly, lx, ly, frange(4, role == 1 ? 30.f : 10.f), (signed char)ti, (signed char)role, false};
    rideTrain[ai] = (signed char)(ti + 1);
}
static void riders_drop(int ti, int how) {   // how: 0 gone with the train, 1 out and running, 2 out and fighting
    int n = 0;
    for (int i = 0; i < ntg; i++) {
        if (tg[i].ti != ti) { tg[n++] = tg[i]; continue; }
        int ai = tg[i].a;
        if (ai < 0) continue;
        rideTrain[ai] = 0;
        Actor *a = &act[ai];
        if (!a->on || !a->alive) continue;
        if (how == 0) a->on = false;
        else if (how == 2 || tg[i].role == 0) { a->flags |= AF_ANGRY; actor_alert(a, P.pos); }
        else { a->state = AS_FLEE; a->stT = 10; a->lastSeen = P.pos; }
    }
    ntg = n;
}
static float goldT[8];
static int goldLap;
#define MAX_RAID 12
#define MAX_ESC 8
static short raider[MAX_RAID], escort[MAX_ESC];
static bool raidHeld[MAX_RAID], raidOn, escOn, escHeld[MAX_ESC], raidToldAboard;
static int nraid, raidKills, raidWave, nesc;
static float raidNextT, guardCd[4], boardT[MAX_RAID], escCd[MAX_ESC], lootT, escSide[MAX_ESC], escOff[MAX_ESC];
static signed char escCar[MAX_ESC];
static int tbCar, tbHit;   // for the tests: bullets stopped by a car, and those that found somebody inside
static void raid_reset(void);
static void raid_end(bool trainGone);
static float backT[NTRAIN], posseCd = 90;
static bool expressHeldByPosse;

static void gold_reset(void) {
    memset(goldLeft, 0, sizeof goldLeft);
    memset(goldT, 0, sizeof goldT);
    vaultDone = false;
    memset(boxDone, 0, sizeof boxDone);
    goldRanDay = goldToldDay = -1;
    localHeld = false;
    ntg = 0;
    memset(rideTrain, 0, sizeof rideTrain);
    memset(paxOn, 0, sizeof paxOn);
    goldLap = 0;
    memset(backT, 0, sizeof backT);
    posseCd = 90;
    expressHeldByPosse = false;
}

bool train_actor_hidden(int ai) {
    if (ai < 0 || ai >= MAX_ACT || !rideTrain[ai]) return false;
    return P.train != rideTrain[ai] - 1;
}

// ---------------------------------------------------------------- running
static float bend_limit(const Train *t, float u, float spd) {
    // the tightest speed the bends ahead allow, given how hard the brakes are
    float lim = spd, look = fmaxf(260, (spd * spd - 58 * 58) / 140 + 50);
    for (float d = 0; d < look; d += 8) {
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
        if (rideTrain[i]) continue;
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
static void gold_finish(bool wrecked);

// how far ahead along her own way the nearest car of another train stands (1e9: nothing within reach)
static float obstacle_ahead(int ti, float reach) {
    Train *t = &trains[ti];
    float best = 1e9f;
    CarPos a0 = car_pos(ti, 0);
    for (int o = 0; o < NTRAIN; o++) {
        if (o == ti || !train_out(o)) continue;
        CarPos b0 = car_pos(o, 0);
        if (vdist(a0.c, b0.c) > reach + 900) continue;
        for (float d = 20; d <= reach && d < best; d += 20) {
            Vector2 q = route_pos(t, t->u + d, NULL, NULL);
            for (int k = 0; k < NCARS[o]; k++) {
                CarPos cp = car_pos(o, k);
                if (car_hidden(&cp)) continue;
                float lx, ly;
                car_local(&cp, q, &lx, &ly);
                if (fabsf(lx) < cp.hl + 8 && fabsf(ly) < cp.hw + 3) { best = d; break; }
            }
        }
    }
    return best;
}

static void posse_deploy(int ti);
static void posse_done(void);

static void step(int ti, float dt) {
    Train *t = &trains[ti];
    if (t->whistleCd > 0) t->whistleCd -= dt;
    if (t->wrecked) { t->spd = 0; return; }
    if (t->offT > 0) {
        t->offT -= dt;
        if (t->offT <= 0) t->spd = 40;
        return;
    }
    float len = train_len(ti);
    // somebody's hand on the throttle: no timetable, no signals
    if (t->driven) {
        float vmax = ti == 2 ? 210 : ti == 0 ? 110 : LOOPT(ti) && tline(ti) == 2 ? 235 : 140;
        float target = t->throttle * vmax;
        if (LOOPT(ti)) { t->spd += clampf(target - t->spd, -70 * dt, 34 * dt); t->u += t->spd * dt; return; }
        float acc = fabsf(target) > fabsf(t->spd) ? 34 : 70;
        t->spd += clampf(target - t->spd, -acc * dt, acc * dt);
        t->u += t->spd * dt;
        if (ti != 0 && t->u < -len - 30) { t->u = -len - 30; t->spd = 0; }
        if (ti == 2 && t->u > gold_len() + len + 30) gold_end();
        return;
    }
    // the gold train never stops: it only eases off for the bends, and for whatever is on the line. With her escort
    // out, or a fight on, she runs at a pace the horses can hold.
    if (ti == 2) {
        float top = raidOn || escOn ? 172 : 210;
        float target = fminf(top, bend_limit(t, t->u, top));
        float dObs = obstacle_ahead(ti, 560);
        if (dObs < 1e8f) target = fminf(target, sqrtf(2 * 70 * fmaxf(0, dObs - 50)));
        if (t->spd < target) t->spd = fminf(target, t->spd + 40 * dt);
        else t->spd = fmaxf(target, t->spd - 95 * dt);
        if (t->spd < 0) t->spd = 0;
        t->u += t->spd * dt;
        if (t->u > gold_len() + len + 30) gold_end();
        return;
    }
    int di = t->dir > 0 ? 0 : 1;
    // the next stop in running order
    float dStop = 1e9f;
    int sta = -1;
    if (ti == 3) {
        if (!t->deployed) { dStop = t->stopU - t->u; sta = 0; if (dStop < -1) dStop = 1e9f; }
    } else
        for (int k = 0; k < nstop[ti][di]; k++) {
            float d = stopU[ti][di][k] - t->u;
            if (ti == 0) { if (d < -1) d += routeLocal; }
            else if (LOOPT(ti)) { float L = rlLen[tline(ti)]; d = fmodf(d, L); if (d < -1) d += L; }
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
    } else if (!LOOPT(ti)) {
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
    float vmax = ti == 0 ? 100 : ti == 3 ? 150 : ti == FREIGHT ? (tline(ti) == 2 ? 185 : 120) : LOOPT(ti) ? (tline(ti) == 2 ? 235 : 150) : 128;
    float target = vmax;
    bool stopHere = sta >= 0 && (ti == 3 || stopSta[ti][di][sta] != t->leftStop);
    float dHold = fminf(dSig, stopHere ? dStop : 1e9f);
    if (ti != 3 && sta >= 0 && stopSta[ti][di][sta] == t->leftStop && dStop > 120) t->leftStop = -1;
    // nobody runs into another train or a wreck on the line
    float dObs = obstacle_ahead(ti, fmaxf(520, vmax * vmax / 110 + 90));
    bool obs = dObs - 40 < dHold;
    if (obs) dHold = fmaxf(0, dObs - 40);
    if (obs && t->spd < 2) t->stuckT += dt; else t->stuckT = 0;
    if (t->stuckT > 45 && !on_screen(car_pos(ti, 0).c, 220) && P.train != ti) {
        t->stuckT = 0;
        if (trackTok == ti) trackTok = -1;
        if (ti == 0 || LOOPT(ti)) { t->on = false; backT[ti] = 30; }
        else if (ti == 1) { t->dir = 1; t->u = -len - 40; t->spd = 0; t->offT = 60; t->leftStop = -1; boxDone[1] = false; }
        else posse_done();
        return;
    }
    if (dHold < 1e8f) target = fminf(target, sqrtf(2 * 55 * fmaxf(0, dHold - 0.5f)));
    target = fminf(target, bend_limit(t, t->u, vmax));
    if (t->spd < target) t->spd = fminf(target, t->spd + 32 * dt);
    else t->spd = fmaxf(target, t->spd - 85 * dt);
    if (dHold < 1.2f && t->spd < 6) {
        t->spd = 0;
        if (!obs && dHold == dStop && sta >= 0) {
            t->u += dStop;
            t->wait = ti == 0 || LOOPT(ti) ? 14 : ti == 3 ? 22 : 10;
            t->atStop = ti == 3 ? -1 : stopSta[ti][di][sta];
            sfx_at(SFX_steam_start, car_pos(ti, 0).f, 0.45f, 0.7f);
            if (ti == 3) posse_deploy(ti);
        }
        return;
    }
    t->u += t->spd * dt;
    if (dStop < 420 && dStop > 300 && t->spd > 40) whistle(t, car_pos(ti, 0).f, 0.7f);
    if (LOOPT(ti) && t->u > 3 * rlLen[tline(ti)]) t->u -= rlLen[tline(ti)];
    // the express leaves the territory into a tunnel and comes back later the other way; the posse just goes
    if ((ti == 1 || ti == 3) && t->u > rlLen[0] + len + 30) {
        if (trackTok == ti) trackTok = -1;
        if (ti == 3) { posse_done(); return; }
        t->dir = -t->dir;
        t->u = -len - 40;
        t->spd = 0;
        t->offT = 70 + (float)(rand() % 60);
        t->leftStop = -1;
        boxDone[1] = false;
    }
}

// the top of the engine's stack, wherever the picture of her puts it: the side view turned to her heading (mirrored
// running west), or the end views running north and south, turned a little on the bends, as train_car_draw draws them
static Vector2 loco_stack(const CarPos *cp) {
    float sx, sy, ox, oy, rot;
    bool flip = false;
    if (!cp->vert) {
        const SprRect *s = &SPR[SP_P_LOCO];
        sx = 47; sy = 1; ox = s->px; oy = s->h - 1 - 7;
        flip = !cp->east;
        rot = cp->east ? cp->ang : cp->ang - PI;
    } else {
        const SprRect *s = &SPR[SP_TRAINV + (cp->south ? 0 : 1)];
        sx = 11.5f; sy = cp->south ? 53 : 13; ox = s->px; oy = (s->h - 1) - (clen(CK_LOCO) - 2) / 2;
        rot = cp->south ? cp->ang - PI / 2 : cp->ang + PI / 2;
    }
    while (rot > PI) rot -= 2 * PI;
    while (rot < -PI) rot += 2 * PI;
    float rx = flip ? ox - sx : sx - ox, ry = sy - oy, c = cosf(rot), s = sinf(rot);
    return (Vector2){cp->c.x + rx * c - ry * s, cp->c.y + rx * s + ry * c};
}

static void effects(int ti, float dt) {
    Train *t = &trains[ti];
    if (t->offT > 0) return;
    CarPos lp = car_pos(ti, 0);
    if (t->wrecked) {
        float heat = clampf(t->wreckT / 30.f, 0.25f, 1);
        for (int k = 0; k < NCARS[ti]; k++) {
            CarPos cp = car_pos(ti, k);
            if (car_hidden(&cp) || !on_screen(cp.c, 160)) continue;
            Vector2 at = car_world(&cp, frange(-cp.hl * 0.7f, cp.hl * 0.7f), frange(-4, 4));
            if (frand() < dt * 9 * heat) part_add(PA_EMBER, (Vector2){at.x, at.y - 6}, (Vector2){frange(-10, 10), frange(-40, -18)}, frange(0.5f, 1.1f), frange(1.5f, 2.6f), frand() < 0.5f ? rgba(255, 170, 60, 255) : rgba(255, 110, 40, 255));
            if (frand() < dt * 3.5f) part_add(PA_SMOKE, (Vector2){at.x, at.y - 10}, (Vector2){frange(-6, 6) + 4, -22 + frange(-6, 4)}, 2.2f, frange(4, 6.5f), rgba(44, 40, 46, 255));
        }
        if (!car_hidden(&lp)) loop_at(LP_fire, 7000 + ti * 8 + 3, car_pos(ti, NCARS[ti] / 2).c, 0.55f * heat, 1);
        return;
    }
    if (car_hidden(&lp) && vdist(lp.f, P.pos) > 200) return;
    float sp = clampf(t->spd / 128.f, 0, 1);
    Vector2 stack = loco_stack(&lp);
    t->puffT -= dt * (t->spd > 3 ? 1.5f + t->spd / 14.f : 0.7f);
    if (t->puffT <= 0 && !in_tunnel(stack)) {
        t->puffT = 1;
        // a shade lighter than the engine, so it shows streaming back over her black boiler and the car roofs too
        part_add(PA_SMOKE, stack, (Vector2){-lp.dir.x * t->spd * 0.25f + frange(-6, 6), -26 - lp.dir.y * t->spd * 0.25f + frange(-6, 4)}, 1.7f, frange(3.5f, 5.5f), rgba(108, 104, 114, 255));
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

// ---------------------------------------------------------------- walking the cars
// One rule for everybody aboard: along a car and across it, out through the end door in the middle of each end,
// across the coupling (floor too, so nobody jumps) and in at the next car's door. Where you stand is kept in your
// car's own terms; at the middle of the coupling you change cars, so the step is the same either side of it.
// Only the cab at the back of the engine is somewhere to stand in her.
#define DOOR_HW 2.6f
static float car_end_front(int ti, int k, const CarPos *cp) { return k == 0 ? -cp->hl + 16 : k > 0 ? cp->hl + GAP * 0.5f + 0.01f : cp->hl - 3; }
static void car_walk(int ti, short *car, float *lx, float *ly, float mx, float my, bool slide) {
    CarPos cp = car_pos(ti, *car);
    float lim = cp.hw - 4;
    bool backOk = *car + 1 < NCARS[ti];
    float front = car_end_front(ti, *car, &cp), back = backOk ? -cp.hl - GAP * 0.5f - 0.01f : -cp.hl + 3;
    float wallF = *car == 0 ? front : cp.hl - 3, wallB = -cp.hl + 3;
    // heading for a door off the line of it: you slide along the end wall into the doorway
    if (slide && fabsf(*ly) > DOOR_HW && ((mx > 0 && *lx + mx > wallF - 6 && front > wallF) || (mx < 0 && *lx + mx < wallB + 6 && backOk))) {
        float s = fmaxf(fabsf(mx), fabsf(my)) + 0.01f;
        if (fabsf(my) < s * 0.5f) my = (*ly > 0 ? -1 : 1) * fminf(s, fabsf(*ly) - DOOR_HW + 0.01f);
    }
    *ly = clampf(*ly + my, -lim, lim);
    float nx = *lx + mx;
    bool inDoor = fabsf(*ly) <= DOOR_HW;
    float f = inDoor ? front : fminf(front, wallF), b = inDoor ? back : fmaxf(back, wallB);
    if (!inDoor && (*lx > wallF || *lx < wallB)) { *ly = clampf(*ly, -DOOR_HW, DOOR_HW); f = front; b = back; }
    nx = clampf(nx, b, f);
    if (nx > cp.hl + GAP * 0.5f && *car > 0) {
        CarPos np = car_pos(ti, *car - 1);
        nx = nx - cp.hl - GAP - np.hl;
        (*car)--;
    } else if (nx < -cp.hl - GAP * 0.5f && backOk) {
        CarPos np = car_pos(ti, *car + 1);
        nx = nx + cp.hl + GAP + np.hl;
        (*car)++;
    }
    // between the cars you keep to the doorway
    CarPos cq = car_pos(ti, *car);
    if (nx > cq.hl - 3 || nx < -cq.hl + 3) *ly = clampf(*ly, -DOOR_HW, DOOR_HW);
    *lx = nx;
}

// ---------------------------------------------------------------- riding
// Aboard, you are inside a car: where you stand is kept in the car's own terms (along it, across it), so the
// car carries you round the bends while you walk its floor, and through the end doors into the next car.
static bool at_platform(int ti) { return trains[ti].wait > 0 && trains[ti].atStop >= 0; }

bool train_board_spot(int *ti, int *k) {
    if (P.train >= 0 || P.carry >= 0 || P.dead) return false;
    float best = 1e9f;
    for (int i = 0; i < NTRAIN; i++) {
        if (!train_out(i) || trains[i].wrecked) continue;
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
bool train_paying(int ti) { return (ti == 0 || (LOOPT(ti) && ti != FREIGHT)) && at_platform(ti); }

static void gold_alarm(void) {
    for (int i = 0; i < ntg; i++) if (tg[i].ti == 2 && tg[i].a >= 0 && act[tg[i].a].on && act[tg[i].a].alive) { act[tg[i].a].flags |= AF_ANGRY; actor_alert(&act[tg[i].a], P.pos); }
}
// the first hand on her gold is the robbery: the law hears of it and every guard aboard comes for you
static void gold_robbed(void) {
    if (!goldRobbed) { goldRobbed = true; crime(CR_TRAIN, P.pos); }
    gold_alarm();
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
        ui_msg(goldRobbed ? "You're back aboard the Gold Rush Special, and the guards remember you." : "You're aboard the Gold Rush Special. Leave her gold be and the guards leave you be.");
        if (goldRobbed) gold_alarm();
        ui_hint(21, "The gold train: riding her is no crime, and you can help her guards fight off raiders. Hold E in a gold car to grab bars, or in the vault car to crack the vault: that's train robbery, and the guards ride inside. Space jumps off.");
    } else if (paying) ui_msg(TextFormat("All aboard %s. E gets you off at the next stop.", TNAME[ti]));
    else ui_msg(TextFormat(moving ? "You swing aboard %s." : "You climb aboard %s.", TNAME[ti]));
    ui_hint(20, "Aboard a train: walk through the cars with WASD, out through the end doors. Space jumps off, which hurts if she's moving. E gets you off at a station.");
}

void train_alight(void) {
    if (P.train < 0) return;
    int ti = P.train;
    Train *t = &trains[ti];
    if (t->driven) { t->driven = false; t->throttle = 0; }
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
    if (t->spd < 0) t->spd = 0;
    if (fabsf(t->spd) > 12) {
        Vector2 out = Vector2Normalize(Vector2Subtract(P.pos, cp.c));
        P.dodgeT = 0.3f; P.dodgeDir = out; P.invT = 0;
        damage_player(6 + fabsf(t->spd) * 0.08f, cp.c);
        dust_puff(P.pos, 6, 40);
        ui_msg("You jump and hit the dirt rolling.");
    } else sfx(SFX_thud, 0.25f, 1.3f);
}

void train_drop_rider(void) {
    if (P.train < 0) return;
    if (trains[P.train].driven) { trains[P.train].driven = false; trains[P.train].throttle = 0; if (trains[P.train].spd < 0) trains[P.train].spd = 0; }
    CarPos cp = car_pos(P.train, P.tcar);
    P.train = -1;
    P.pos = find_free(car_world(&cp, P.tlx, (P.tly >= 0 ? 1 : -1) * (cp.hw + 12)), 60);
}

bool train_riding_moving(void) { return P.train >= 0 && fabsf(trains[P.train].spd) > 12; }

float train_rider_key(void) { return P.pos.y; }

float trainTestWalk;   // tests: walk along the train, toward the engine (+) or the back (-)
void train_ride_debug(void) {
    if (P.train < 0) { fprintf(stderr, "TRIDE off\n"); return; }
    CarPos cp = car_pos(P.train, P.tcar);
    float u = car_front_u(P.train, P.tcar) - cp.hl + P.tlx;
    fprintf(stderr, "TRIDE car %d lx %.2f ly %.2f u %.2f pos %.1f,%.1f spd %.1f\n", P.tcar, P.tlx, P.tly, u, P.pos.x, P.pos.y, trains[P.train].spd);
}
void train_ride_input(Vector2 in, float dt) {
    if (P.train < 0) return;
    if (trainTestWalk != 0) in = Vector2Scale(car_pos(P.train, P.tcar).dir, trainTestWalk);
    if (kpress(KEY_SPACE)) { train_alight(); return; }
    int ti = P.train;
    if (trains[ti].driven) {
        trains[ti].throttle = clampf(trains[ti].throttle - in.y * 0.55f * dt, -0.35f, 1);
        if (fabsf(trains[ti].throttle) < 0.03f && in.y == 0) trains[ti].throttle = 0;
        P.vel = (Vector2){0, 0};
        return;
    }
    CarPos cp = car_pos(ti, P.tcar);
    if (Vector2Length(in) > 1) in = Vector2Normalize(in);
    float spd = 48;
    float mx = Vector2DotProduct(in, cp.dir) * spd * dt, my = Vector2DotProduct(in, cp.perp) * spd * dt;
    car_walk(ti, &P.tcar, &P.tlx, &P.tly, mx, my, true);
    P.vel = Vector2Scale(in, spd);
}

// ---------------------------------------------------------------- the Gold Rush Special
static void gold_guards(void) {
    static const struct { short type, car; float lx, ly; const char *name; } GD[] = {
        {AT_GUARD, 1, -12, 3, "Railroad guard"}, {AT_DEPUTY, 1, 13, -3, "Railroad guard"}, {AT_GUARD, 4, -6, 2, "Vault guard"}, {AT_MARSHAL, 6, 5, 0, "Railroad detective"},
    };
    riders_drop(2, 0);
    for (int i = 0; i < 4; i++) {
        CarPos cp = car_pos(2, GD[i].car);
        int ai = actor_spawn(GD[i].type, car_world(&cp, GD[i].lx, GD[i].ly));
        if (ai < 0) continue;
        snprintf(act[ai].name, sizeof act[ai].name, "%s", GD[i].name);
        rider_add(ai, 2, GD[i].car, GD[i].lx, GD[i].ly, 0);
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
    memset(goldT, 0, sizeof goldT);
    goldLap = 0;
    raid_reset();
    goldRobbed = false;
    g->hp = g->hpMax = HPMAX[2];
    vaultDone = false;
    // the line is cleared for her: the local waits in the yard, the express up in the hills
    if (trains[0].on) { localHeld = true; trains[0].on = false; trains[0].inZone = false; }
    trains[1].offT = 1e8f;
    trackTok = -1;
    gold_guards();
    ui_banner("THE GOLD RUSH SPECIAL", "Three laps of the railroad, then she's gone east. She won't stop for anybody.");
    sfx(SFX_train_whistle, 0.5f, 0.84f);
}

static void gold_finish(bool wrecked) {
    if (P.train == 2) { if (wrecked) train_drop_rider(); else train_alight(); }
    trains[2].on = false; trains[2].wrecked = false; trains[2].driven = false;
    riders_drop(2, 0);
    raid_end(true);
    if (trackTok == 2) trackTok = -1;
    if (localHeld) { trains[0].on = true; trains[0].spd = 0; trains[0].wait = 4; trains[0].atStop = -1; trains[0].wrecked = false; trains[0].hp = trains[0].hpMax; localHeld = false; }
    trains[1].offT = 20 + (float)(rand() % 40);
    ui_msg(wrecked ? "The railroad has hauled the gold train's wreck away." : "The Gold Rush Special is gone east.");
}

static void gold_end(void) { gold_finish(false); }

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


// ---------------------------------------------------------------- 1.15.2: the gold run's fight
// The Gold Rush Special runs with an escort of lawmen, two motor cars and four riders, who keep pace beside her and
// run off anybody who comes for her. And somebody always comes: while you're near her, gangs ride and drive down on
// her in waves, each bigger than the last, and nobody replaces the lawmen they kill. They shoot into the cars, the
// guards shoot back out of the windows, and a rider who gets alongside climbs aboard and goes for the gold. Lend a
// hand and the law hears of it: unless you're wanted, or already fighting the law, every raider you drop counts for
// you, and the railroad pays after every wave.
static void raid_reset(void) {
    nraid = nesc = 0;
    raidOn = escOn = raidToldAboard = false;
    raidKills = raidWave = 0;
    raidNextT = frange(8, 14);
    lootT = 0;
    memset(guardCd, 0, sizeof guardCd); memset(boardT, 0, sizeof boardT); memset(escCd, 0, sizeof escCd);
}
bool train_raid_holds(int ai) {
    if (raidOn) for (int k = 0; k < nraid; k++) if (raider[k] == ai && raidHeld[k]) return true;
    if (escOn) for (int k = 0; k < nesc; k++) if (escort[k] == ai && escHeld[k]) return true;
    return false;
}
static bool clean_hand(void) { return G.heat <= 0 && G.bounty < 1 && !notorious(); }
void train_raid_kill(Actor *a) {
    if (!(a->flags & AF_RAIDER)) return;
    raidKills++;
    if (clean_hand()) { honor_add(3); law_goodwill(60); }
}
static bool up_and_about(const Actor *a) { return a->on && a->alive && a->state != AS_DOWN && a->state != AS_TIED && a->state != AS_DEAD && a->state != AS_CARRIED; }
// the nearest raider still out in the open, and the nearest of the escort
static int raider_near(Vector2 p, float r) {
    int best = -1;
    for (int k = 0; k < nraid; k++) {
        int ai = raider[k];
        if (!up_and_about(&act[ai]) || rideTrain[ai] || !(act[ai].flags & AF_RAIDER)) continue;
        float d = vdist(act[ai].pos, p);
        if (d < r) { r = d; best = ai; }
    }
    return best;
}
static int escort_near(Vector2 p, float r) {
    int best = -1;
    for (int k = 0; k < nesc; k++) {
        int ai = escort[k];
        if (!up_and_about(&act[ai]) || !escHeld[k]) continue;
        float d = vdist(act[ai].pos, p);
        if (d < r) { r = d; best = ai; }
    }
    return best;
}
static int car_nearest(Vector2 p, float *dist) {
    int best = 0;
    float bd = 1e9f;
    for (int c = 0; c < NCARS[2]; c++) { float d = vdist(car_pos(2, c).c, p); if (d < bd) { bd = d; best = c; } }
    if (dist) *dist = bd;
    return best;
}
static void shoot_from(int ai, Vector2 at, bool atYou, float mul, float spread) {
    Actor *a = &act[ai];
    int wp = ADEF[a->type].wpn;
    if (!wpn_is_gun(wp)) wp = WP_REPEATER;
    a->aim = angle_to(a->pos, at);
    a->face = cosf(a->aim) >= 0 ? 1 : -1;
    fire_weapon(wp, actor_hand(a), a->aim + frange(-spread, spread), ai, atYou, mul);
}

// the escort: four riders beside the gold cars, and two of the law's sand buggies further out, a gun riding in each
static void escort_spawn(void) {
    escOn = true;
    nesc = 0;
    static const short RT[] = {AT_DEPUTY, AT_MARSHAL, AT_DEPUTY, AT_GUARD};
    for (int k = 0; k < 4 && nesc < MAX_ESC; k++) {
        CarPos cp = car_pos(2, 2 + k);
        float side = k & 1 ? 1.f : -1.f;
        Vector2 p = find_free(car_world(&cp, 0, side * (cp.hw + 26)), 70);
        int ai = actor_spawn(RT[k], p);
        if (ai < 0) break;
        snprintf(act[ai].name, sizeof act[ai].name, k == 1 ? "Express marshal" : "Railroad deputy");
        act[ai].flags |= AF_GOLDESC | AF_NOFLEE;
        int h = horse_spawn(5, p, HO_NPC);   // thoroughbreds: the railroad pays for horses that keep up with her
        if (h >= 0) { act[ai].mount = (short)h; horses[h].rider = ai; }
        escCar[nesc] = (signed char)(2 + k); escSide[nesc] = side; escOff[nesc] = cp.hw + 24;
        escort[nesc] = (short)ai; escHeld[nesc] = true; escCd[nesc] = frange(0.5f, 1.5f); nesc++;
    }
    for (int k = 0; k < 2 && nesc + 2 <= MAX_ESC; k++) {
        int car = k ? 5 : 2;
        CarPos cp = car_pos(2, car);
        float side = k ? 1.f : -1.f;
        Vector2 p = find_free(car_world(&cp, 0, side * (cp.hw + 62)), 90);
        int ai = actor_spawn(AT_DEPUTY, p);
        if (ai < 0) break;
        int v = veh_seat(ai, VK_SAND, p);
        if (v < 0) { act[ai].on = false; break; }
        snprintf(act[ai].name, sizeof act[ai].name, "Express driver");
        act[ai].flags |= AF_GOLDESC | AF_NOFLEE;
        escCar[nesc] = (signed char)car; escSide[nesc] = side; escOff[nesc] = cp.hw + 60;
        escort[nesc] = (short)ai; escHeld[nesc] = true; escCd[nesc] = 9; nesc++;
        int pa = actor_spawn(k ? AT_MARSHAL : AT_GUARD, veh[v].pos);
        if (pa < 0) continue;
        passenger_seat(pa, v);
        snprintf(act[pa].name, sizeof act[pa].name, "Shotgun messenger");
        act[pa].flags |= AF_GOLDESC | AF_NOFLEE;
        escCar[nesc] = (signed char)car; escSide[nesc] = side; escOff[nesc] = 0;
        escort[nesc] = (short)pa; escHeld[nesc] = true; escCd[nesc] = frange(0.5f, 1.5f); nesc++;
    }
    ui_hint(34, "The gold train runs with an escort of railroad lawmen. They see off the gangs, until there are too many gangs.");
}
// the escort goes back to being ordinary lawmen: the run's over, or you've turned on them
static void escort_release(void) {
    for (int k = 0; k < nesc; k++) {
        if (!escHeld[k]) continue;
        escHeld[k] = false;
        Actor *a = &act[escort[k]];
        if (!a->on || !a->alive || a->ride >= 0) continue;
        a->state = AS_RETURN;
        a->home = find_free(Vector2Add(a->pos, (Vector2){frange(-260, 260), frange(-200, 200)}), 80);
    }
}
static void escort_update(float dt) {
    Train *g = &trains[2];
    for (int k = 0; k < nesc; k++) {
        Actor *a = &act[escort[k]];
        if (!up_and_about(a)) { escHeld[k] = false; continue; }
        if (!escHeld[k]) continue;
        // a lawman who's after you is the law again, not the railroad's
        if ((a->flags & AF_ANGRY) || actor_hostile(a) || a->state == AS_FIGHT || a->state == AS_HUNT) { escHeld[k] = false; continue; }
        if (a->ride < 0) {
            // ride down a raider who comes close; otherwise keep his place beside her
            int r = a->mount >= 0 ? raider_near(a->pos, 150) : -1;
            Vector2 want;
            if (r >= 0) want = Vector2Add(act[r].pos, Vector2Scale(Vector2Normalize(Vector2Subtract(a->pos, act[r].pos)), 44));
            else { CarPos cp = car_pos(2, escCar[k]); want = car_world(&cp, g->spd * 0.45f, escSide[k] * escOff[k]); }
            float spd = a->mount >= 0 ? BREED[horses[a->mount].breed].gallop : a->drive >= 0 ? VDEF[veh[a->drive].kind].top * 0.95f : ADEF[a->type].speed;
            ai_ride_to(a, want, spd, dt);
            if (r < 0 && vdist(a->pos, want) > 420 && !on_screen(a->pos, 60)) {
                Vector2 q = find_free(want, 60);
                if (!on_screen(q, 20)) {
                    if (a->drive >= 0) { veh[a->drive].pos = q; veh[a->drive].spd = g->spd; veh[a->drive].stuckT = 0; }
                    else if (a->mount >= 0) horses[a->mount].pos = q;
                    a->pos = q;
                }
            }
        }
        int r = raider_near(a->pos, 250);
        if (r < 0) continue;
        a->aim = angle_to(a->pos, act[r].pos);
        a->face = cosf(a->aim) >= 0 ? 1 : -1;
        if ((escCd[k] -= dt) <= 0 && on_screen(a->pos, 160) && a->drive < 0) {
            shoot_from(escort[k], act[r].pos, false, 0.7f, 0.1f);
            escCd[k] = frange(1.0f, 1.9f);
            if (a->barkT <= 0 && rand() % 5 == 0) { static const char *EB[] = {"Keep off her!", "Drive 'em off!", "Stay with the train!", "Here they come!"}; actor_say(a, EB[rand() % 4]); }
        }
    }
}

// the guards fire out of the windows: at any raider riding with her, and at you, once you've turned on them
static void guards_fire(float dt) {
    int gi = 0;
    for (int i = 0; i < ntg && gi < 4; i++) {
        if (tg[i].ti != 2 || tg[i].role != 0) continue;
        int ga = tg[i].a;
        if (ga < 0 || !up_and_about(&act[ga])) continue;
        if ((guardCd[gi] -= dt) > 0) { gi++; continue; }
        CarPos cp = car_pos(2, tg[i].car);
        Vector2 from = car_world(&cp, tg[i].lx, tg[i].ly);
        from.y -= 8;
        int r = raider_near(cp.c, 260);
        Actor *gd = &act[ga];
        bool you = P.train != 2 && !P.dead && ((gd->flags & AF_ANGRY) || actor_hostile(gd)) && vdist(cp.c, P.pos) < 280 &&
                   line_clear(from, (Vector2){P.pos.x, P.pos.y - 6});
        if (you && r >= 0 && vdist(act[r].pos, cp.c) < vdist(P.pos, cp.c)) you = false;
        if (r >= 0 || you) {
            Vector2 at = you ? P.pos : act[r].pos;
            float ang = angle_to(from, at) + frange(-0.1f, 0.1f);
            fire_weapon(WP_REPEATER, from, ang, ga, you, you ? 0.6f : 0.9f);
            guardCd[gi] = frange(0.9f, 1.8f);
        }
        gi++;
    }
}

static void raider_board(int k, int car, float lx, float ly) {
    int ai = raider[k];
    Actor *a = &act[ai];
    CarPos cp = car_pos(2, car);
    if (a->mount >= 0) { horses[a->mount].rider = -1; a->mount = -1; }
    raidHeld[k] = false;
    a->vel = (Vector2){0, 0};
    rider_add(ai, 2, car, clampf(lx, -cp.hl + 6, cp.hl - 6), (ly >= 0 ? 1.f : -1.f) * (cp.hw - 4), 3);
    if (P.train == 2 && actor_hostile(a)) { a->state = AS_FIGHT; actor_alert(a, P.pos); }
    else a->state = AS_IDLE;
    if (!raidToldAboard) { raidToldAboard = true; ui_msg(P.train == 2 ? "Raiders are climbing aboard!" : "Raiders are climbing aboard the gold train!"); }
    if (a->barkT <= 0) { actor_say(a, "I'm on her!"); a->barkT = 6; }
}

// raiders who got aboard: with you there it's a real fight, shot for shot. Out of your sight it goes by the dice, and
// once no guard is left standing the gold goes over the side a bar at a time.
static void aboard_update(float dt) {
    if ((lootT -= dt) > 0) return;
    lootT = 1.0f;
    int gs[8], ng = 0, rs[MAX_TG], nr = 0;
    for (int i = 0; i < ntg; i++) {
        if (tg[i].ti != 2 || tg[i].a < 0 || !up_and_about(&act[tg[i].a])) continue;
        if (tg[i].role == 0 && ng < 8) gs[ng++] = i;
        else if (tg[i].role == 3) rs[nr++] = i;
    }
    for (int j = 0; j < nr; j++) {
        TrainGuard *r = &tg[rs[j]];
        Actor *ra = &act[r->a];
        int gq = -1;
        float gd = 1e9f;
        for (int q = 0; q < ng; q++) {
            float d = abs(tg[gs[q]].car - r->car) * 60.f + fabsf(tg[gs[q]].lx - r->lx);
            if (d < gd) { gd = d; gq = gs[q]; }
        }
        if (P.train == 2) {
            if (gq < 0 || gd > 130) continue;
            Actor *ga = &act[tg[gq].a];
            if (frand() < 0.55f) shoot_from(r->a, ga->pos, false, 0.5f, 0.08f);
            if (frand() < 0.55f) shoot_from(tg[gq].a, ra->pos, false, 0.5f, 0.08f);
            continue;
        }
        if (gq >= 0) {
            if (frand() < 0.08f) damage_actor(&act[tg[gq].a], 45, (Vector2){0, 1}, true, false);
            if (frand() < 0.12f) damage_actor(ra, 45, (Vector2){0, 1}, true, false);
        } else if (frand() < 0.22f) {
            for (int c = 0; c < NCARS[2]; c++) if (CARS[2][c] == CK_GOLD && goldLeft[c] > 0) { goldLeft[c]--; break; }
        }
    }
}

static void raid_spawn(void) {
    Train *g = &trains[2];
    if (!g->on || g->wrecked) return;
    CarPos last = car_pos(2, NCARS[2] - 1);
    static const short TY[] = {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_SHARP, AT_BRUTE, AT_RIFLEMAN, AT_BANDIT};
    int riders = 3 + (raidWave < 4 ? raidWave : 4) + rand() % 2, cars = raidWave >= 1 ? 1 + (raidWave >= 3) : 0;
    nraid = 0; raidKills = 0;
    for (int k = 0; k < riders && nraid < MAX_RAID - 2 * cars; k++) {
        // out of the brush on either flank, a little ahead of where she'll be, or strung out behind her
        float side = (k & 1) ? 1.f : -1.f;
        CarPos cp = car_pos(2, 1 + rand() % (NCARS[2] - 1));
        Vector2 p = k % 3 == 2 ? Vector2Add(Vector2Add(last.c, Vector2Scale(last.dir, -150 - k * 20.f)), Vector2Scale(last.perp, side * 40))
                               : car_world(&cp, g->spd * 0.6f, side * (150 + rand() % 90));
        p = find_free(p, 80);
        int ai = actor_spawn(TY[k % 7], p);
        if (ai < 0) break;
        Actor *a = &act[ai];
        a->flags |= AF_RAIDER | AF_AMBUSH | AF_NOFLEE;
        a->chaseH = 0;
        int h = horse_spawn(3 + rand() % 3, p, HO_NPC);
        if (h >= 0) { a->mount = (short)h; horses[h].rider = ai; }
        boardT[nraid] = 0;
        raider[nraid] = (short)ai; raidHeld[nraid] = true; nraid++;
    }
    // and from the second wave on, the gangs bring their motors: a driver and a gun on the bench behind him
    for (int c = 0; c < cars && nraid + 2 <= MAX_RAID; c++) {
        float side = c & 1 ? -1.f : 1.f;
        CarPos cp = car_pos(2, 2 + rand() % (NCARS[2] - 2));
        Vector2 p = find_free(car_world(&cp, g->spd * 0.4f, side * (210 + rand() % 60)), 90);
        int ai = actor_spawn(c ? AT_RIFLEMAN : AT_BANDIT, p);
        if (ai < 0) break;
        int v = veh_seat(ai, rand() % 3 ? VK_DUNE : VK_MOTOR, p);
        if (v < 0) { act[ai].on = false; break; }
        act[ai].flags |= AF_RAIDER | AF_AMBUSH | AF_NOFLEE;
        boardT[nraid] = 0;
        raider[nraid] = (short)ai; raidHeld[nraid] = true; nraid++;
        int pa = actor_spawn(rand() % 2 ? AT_SHOTGUNNER : AT_SHARP, veh[v].pos);
        if (pa < 0) continue;
        passenger_seat(pa, v);
        act[pa].flags |= AF_RAIDER | AF_AMBUSH | AF_NOFLEE;
        boardT[nraid] = 0;
        raider[nraid] = (short)pa; raidHeld[nraid] = true; nraid++;
    }
    if (!nraid) return;
    raidOn = true;
    raidToldAboard = false;
    if (raidWave == 0) {
        ui_banner("RAIDERS!", "A gang is riding down on the Gold Rush Special");
        ui_hint(33, clean_hand() ? "Raiders after the gold train. The guards and the escort fight with you: every raider you drop is good for your name, and the railroad pays." : "Raiders after the gold train. The law won't thank a wanted man for helping, but the gold is still the gold.");
    } else ui_msg(cars ? "More raiders coming up behind her, motors with them!" : "More raiders coming up behind her!");
    sfx(SFX_alarm, 0.4f, 0.9f);
}
static void raid_end(bool trainGone) {
    if (trainGone) escort_release();
    if (!raidOn) return;
    for (int k = 0; k < nraid; k++) {
        Actor *a = &act[raider[k]];
        if (!a->on || !a->alive) continue;
        if (raidHeld[k] && a->ride < 0) { a->state = AS_RETURN; a->home = find_free(Vector2Add(a->pos, (Vector2){frange(-300, 300), frange(-200, 200)}), 80); }
        raidHeld[k] = false;
    }
    raidOn = false;
    if (raidKills > 0 && clean_hand()) {
        int pay = 60 * raidKills;
        P.money += pay;
        honor_add(4);
        ui_banner("THE RAILROAD THANKS YOU", TextFormat("%d raider%s down. +$%d and the law's good word", raidKills, raidKills > 1 ? "s" : "", pay));
        sfx(SFX_coins, 0.7f, 1);
    } else if (!trainGone) ui_msg("That wave's beaten off.");
    raidKills = 0;
    nraid = 0;
    raidWave++;
    raidNextT = frange(12, 22);
}
static void raid_update(float dt) {
    Train *g = &trains[2];
    if (!g->on || g->wrecked) { raid_end(true); return; }
    float best = 0;
    if (P.train != 2) car_nearest(P.pos, &best);
    bool near = best < 900 && !P.dead;
    if (!escOn && near) escort_spawn();
    if (escOn) escort_update(dt);
    guards_fire(dt);
    aboard_update(dt);
    if (!raidOn) {
        if (near && (raidNextT -= dt) <= 0) raid_spawn();
        return;
    }
    int active = 0;
    for (int k = 0; k < nraid; k++) {
        int ai = raider[k];
        Actor *a = &act[ai];
        if (!a->on || !a->alive || !(a->flags & AF_RAIDER)) { raidHeld[k] = false; continue; }
        if (rideTrain[ai]) { active++; continue; }
        if (!raidHeld[k]) { if (vdist(a->pos, P.pos) < 700 && up_and_about(a)) active++; continue; }
        float cd;
        int ci = car_nearest(a->pos, &cd);
        if (cd > 1300) { raidHeld[k] = false; continue; }   // left behind for good
        active++;
        bool hostile = actor_hostile(a);
        // off the train, a man who's after you turns on you once you're close, or once you've shot at him
        if (P.train != 2 && hostile && a->ride < 0 && ((vdist(a->pos, P.pos) < 210 && line_clear((Vector2){a->pos.x, a->pos.y - 10}, (Vector2){P.pos.x, P.pos.y - 6})) || a->state == AS_FIGHT || a->state == AS_HUNT)) {
            raidHeld[k] = false;
            a->state = AS_FIGHT; actor_alert(a, P.pos);
            continue;
        }
        CarPos cp = car_pos(2, ci);
        int esc = escOn ? escort_near(a->pos, 230) : -1;
        float side = (k & 1) ? 1.f : -1.f;
        bool rider = a->mount >= 0 && a->drive < 0 && a->ride < 0;
        // with no lawman close by, a rider closes in on her to climb aboard; the motors hang off and shoot
        bool closeIn = rider && esc < 0;
        float lat = closeIn ? cp.hw + 7 : a->drive >= 0 ? 66 + (k >> 1) * 10.f : 36 + (k >> 1) * 14.f;
        if (a->ride < 0) {
            Vector2 want = car_world(&cp, g->spd * 0.5f, side * lat);
            float spd = a->mount >= 0 ? BREED[horses[a->mount].breed].gallop * 0.95f : a->drive >= 0 ? VDEF[veh[a->drive].kind].top * 0.95f : ADEF[a->type].speed;
            ai_ride_to(a, want, spd, dt);
            if (closeIn && CARS[2][ci] != CK_LOCO) {
                float lx, ly;
                car_local(&cp, a->pos, &lx, &ly);
                if (fabsf(lx) < cp.hl - 6 && fabsf(ly) < cp.hw + 15) boardT[k] += dt; else boardT[k] = 0;
                if (boardT[k] > 0.7f) { raider_board(k, ci, lx, ly); continue; }
            }
        }
        // the escort gets it first; then you, if you're aboard and fair game; then whoever is in the cars
        bool atYou = P.train == 2 && hostile && esc < 0;
        Vector2 at = esc >= 0 ? act[esc].pos : atYou ? P.pos : cp.c;
        a->aim = angle_to(a->pos, at);
        a->face = cosf(a->aim) >= 0 ? 1 : -1;
        a->fireCd -= dt;
        if (a->fireCd <= 0 && vdist(a->pos, at) < 270 && on_screen(a->pos, 120) && a->drive < 0) {
            shoot_from(ai, at, atYou, esc >= 0 ? 0.6f : atYou ? 0.5f : 0.4f, 0.12f);
            a->fireCd = frange(1.0f, 2.2f);
            if (a->barkT <= 0 && rand() % 4 == 0) { static const char *RB[] = {"Get that gold!", "Shoot the guards!", "Keep up, boys!", "She's ours!", "Get alongside her!"}; actor_say(a, RB[rand() % 5]); a->barkT = 5; }
        }
    }
    if (!active) raid_end(false);
}
// tests: a shot of yours from outside straight in at whoever rides train ti first
void train_smoke_debug(int ti) {
    CarPos lp = car_pos(ti, 0);
    Vector2 s = loco_stack(&lp);
    int n = 0, live = 0;
    for (int i = 0; i < MAX_PART; i++) { if (part[i].life <= 0) continue; live++; if (part[i].kind == PA_SMOKE && vdist(part[i].pos, s) < 160) n++; }
    fprintf(stderr, "SMOKE ti %d c %.0f,%.0f dir %.2f,%.2f vert %d south %d stack %.0f,%.0f rel %.1f,%.1f spd %.0f puff %.2f hidden %d tunnel %d smoke near %d live %d\n", ti, lp.c.x, lp.c.y, lp.dir.x, lp.dir.y, lp.vert, lp.south,
            s.x, s.y, s.x - lp.c.x, s.y - lp.c.y, trains[ti].spd, trains[ti].puffT, car_hidden(&lp), in_tunnel(s), n, live);
}
void train_test_shoot(int ti) {
    for (int i = 0; i < ntg; i++) {
        if (tg[i].ti != ti || tg[i].a < 0 || !act[tg[i].a].alive) continue;
        CarPos cp = car_pos(ti, tg[i].car);
        Vector2 at = car_world(&cp, tg[i].lx, tg[i].ly), from = car_world(&cp, tg[i].lx, tg[i].ly + 30);
        fire_weapon(WP_REPEATER, from, angle_to(from, at), -1, false, 1);
        fprintf(stderr, "TSHOOT at rider %d (act %d hp %.0f) car %d\n", i, tg[i].a, act[tg[i].a].hp, tg[i].car);
        return;
    }
}
void train_raid_force(void) { if (trains[2].on) { if (!escOn) escort_spawn(); if (!raidOn) raid_spawn(); } }
void train_raid_debug(void) {
    fprintf(stderr, "RAID on %d wave %d next %.1f n %d kills %d esc %d/%d\n", raidOn, raidWave, raidNextT, nraid, raidKills, escOn, nesc);
    for (int k = 0; k < nraid; k++) { Actor *a = &act[raider[k]]; fprintf(stderr, "  raider %d act %d on %d alive %d held %d aboard %d hp %.0f state %d drive %d ride %d at %.0f,%.0f d %.0f\n", k, raider[k], a->on, a->alive, raidHeld[k], rideTrain[raider[k]], a->hp, a->state, a->drive, a->ride, a->pos.x, a->pos.y, vdist(a->pos, P.pos)); }
    for (int k = 0; k < nesc; k++) { Actor *a = &act[escort[k]]; fprintf(stderr, "  escort %d act %d on %d alive %d held %d hp %.0f state %d drive %d ride %d at %.0f,%.0f\n", k, escort[k], a->on, a->alive, escHeld[k], a->hp, a->state, a->drive, a->ride, a->pos.x, a->pos.y); }
    int ng = 0, nr = 0;
    for (int i = 0; i < ntg; i++) if (tg[i].ti == 2 && tg[i].a >= 0 && act[tg[i].a].alive) { if (tg[i].role == 0) ng++; else if (tg[i].role == 3) nr++; }
    fprintf(stderr, "  bullets into cars %d, into people aboard %d\n", tbCar, tbHit);
    fprintf(stderr, "  aboard: %d guards %d raiders, gold", ng, nr);
    for (int c = 0; c < NCARS[2]; c++) fprintf(stderr, " %d", goldLeft[c]);
    fprintf(stderr, "\n");
}

// the guards ride inside: they move about their car, and the car carries them
// where the folks aboard may go: passengers keep to the coaches, nobody but the crew climbs into the engine
static bool rider_car_ok(int ti, int k, int role) {
    if (k <= 0 || k >= NCARS[ti]) return false;
    return role != 1 || CARS[ti][k] == CK_PASS || CARS[ti][k] == CK_CABOOSE;
}
static bool seat_taken(int self, int ti, int k, float x, float y) {
    for (int j = 0; j < ntg; j++) {
        if (j == self || tg[j].ti != ti || tg[j].a < 0) continue;
        if (tg[j].car == k && fabsf(tg[j].lx - x) < 6 && fabsf(tg[j].ly - y) < 4) return true;
        if (tg[j].walk && tg[j].gcar == k && fabsf(tg[j].gx - x) < 6 && fabsf(tg[j].gy - y) < 4) return true;
    }
    return false;
}
// somewhere new: another seat, the next coach along, the conductor's round, the guard's beat
static void rider_plan(int i) {
    TrainGuard *g = &tg[i];
    int ti = g->ti;
    for (int tries = 0; tries < 8; tries++) {
        int k = g->car;
        if (g->role != 1 || frand() < 0.45f) {
            int s = frand() < 0.5f ? -1 : 1;
            if (rider_car_ok(ti, k + s, g->role)) k += s;
            else if (rider_car_ok(ti, k - s, g->role)) k -= s;
        }
        if (!rider_car_ok(ti, k, g->role)) k = g->car;
        CarPos cp = car_pos(ti, k);
        float x, y;
        if (g->role == 3) {
            // a raider aboard heads for the nearest car with gold in it
            int best = k, bd = 99;
            for (int c = 1; c < NCARS[ti]; c++) if (ti == 2 && CARS[ti][c] == CK_GOLD && goldLeft[c] > 0 && abs(c - g->car) < bd) { bd = abs(c - g->car); best = c; }
            if (best != k) { k = best > g->car ? g->car + 1 : best < g->car ? g->car - 1 : g->car; cp = car_pos(ti, k); }
        }
        if (g->role == 1) { x = -cp.hl + 9 + (rand() % 4) * (2 * cp.hl - 18) / 3.f; y = rand() & 1 ? 4.f : -4.f; }
        else { x = frange(-cp.hl + 7, cp.hl - 7); y = g->role == 2 ? frange(-1, 1) : frange(-3, 3); }
        if (seat_taken(i, ti, k, x, y)) continue;
        g->gcar = (short)k; g->gx = x; g->gy = y; g->walk = true;
        return;
    }
    g->wT = frange(3, 8);
}
// a step toward it: into the aisle, along the train through the doors, and over to the seat
static void rider_walk(int i, Actor *a, float dt) {
    TrainGuard *g = &tg[i];
    int ti = g->ti;
    CarPos cp = car_pos(ti, g->car);
    float spd = g->role == 1 ? 21.f : g->role == 2 ? 25.f : 29.f;
    float tx = g->gcar < g->car ? cp.hl + GAP + 2 : g->gcar > g->car ? -cp.hl - GAP - 2 : g->gx;
    float ty = g->gcar != g->car ? 0.f : g->gy;
    float dx = tx - g->lx, aisle = fabsf(dx) > 5 ? 0.f : ty;
    float my = clampf(aisle - g->ly, -spd * dt, spd * dt);
    float mx = fabsf(g->ly - aisle) < 1.2f || fabsf(dx) <= 5 ? clampf(dx, -spd * dt, spd * dt) : 0;
    short car = g->car;
    car_walk(ti, &car, &g->lx, &g->ly, mx, my, false);
    g->car = car;
    if (dt > 0) {
        a->vel = Vector2Add(Vector2Scale(cp.dir, mx / dt), Vector2Scale(cp.perp, my / dt));
        a->animT += dt;
        if (fabsf(a->vel.x) > 3) a->face = a->vel.x > 0 ? 1 : -1;
    }
    if (g->car == g->gcar && fabsf(g->gx - g->lx) < 0.5f && fabsf(g->gy - g->ly) < 0.5f) {
        g->walk = false;
        g->wT = g->role == 1 ? frange(14, 45) : g->role == 2 ? frange(3, 7) : frange(2, 6);
        a->vel = (Vector2){0, 0};
        if (g->role == 1) a->face = g->ly > 0 ? -1 : 1;
    }
}

static void guards_before(void) {
    float dt = frameDt;
    for (int i = 0; i < ntg; i++) {
        if (tg[i].a < 0) continue;
        Actor *a = &act[tg[i].a];
        if (!a->on || !a->alive || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_DOWN || a->state == AS_DEAD) { rideTrain[tg[i].a] = 0; tg[i].a = -1; continue; }
        TrainGuard *g = &tg[i];
        // nobody walks about where you can't see them; they keep their places till you're aboard
        bool calm = !(a->flags & AF_ANGRY) && (a->state == AS_IDLE || a->state == AS_SIT || a->state == AS_WANDER || a->state == AS_RETURN);
        if (calm) {
            if (P.train == g->ti) {
                if (g->walk) rider_walk(i, a, dt);
                else if ((g->wT -= dt) <= 0) {
                    if (g->role == 1 && frand() < 0.55f) g->wT = frange(10, 30);
                    else rider_plan(i);
                }
            }
            // on the move their legs keep going (the idle mind is told to wait); sat or standing, they chat as ever
            if (!g->walk) { a->vel = (Vector2){0, 0}; a->extT = 0; }
            else a->extT = 0.2f;
            a->state = g->role == 1 && !g->walk ? AS_SIT : AS_IDLE;
            a->stT = 5;
            continue;
        }
        // frightened or fighting: their own legs take them, the train keeps them in, and the doors let them through
        g->walk = false;
        CarPos cp = car_pos(g->ti, g->car);
        float lx, ly;
        car_local(&cp, a->pos, &lx, &ly);
        short car = g->car;
        float ox = g->lx, oy = g->ly;
        car_walk(g->ti, &car, &ox, &oy, lx - g->lx, ly - g->ly, true);
        if (!rider_car_ok(g->ti, car, 0) && car != g->car) { ox = g->lx; oy = g->ly; car = g->car; }
        g->car = car; g->lx = ox; g->ly = oy;
    }
}

static void guards_after(void) {
    for (int i = 0; i < ntg; i++) {
        if (tg[i].a < 0) continue;
        CarPos cp = car_pos(tg[i].ti, tg[i].car);
        act[tg[i].a].pos = car_world(&cp, tg[i].lx, tg[i].ly);
        act[tg[i].a].knock = (Vector2){0, 0};
    }
}

int train_loot_kind(int *left) {
    if (P.train < 0) return 0;
    int kind = CARS[P.train][P.tcar];
    if (P.train == 2 && kind == CK_GOLD && goldLeft[P.tcar] > 0) { if (left) *left = goldLeft[P.tcar]; return 1; }
    if (P.train == 2 && kind == CK_VAULT && !vaultDone) return 2;
    if ((P.train == 1 || P.train == 6 || P.train == 7) && kind == CK_EXPRESS && !boxDone[P.train]) return 3;
    return 0;
}

void train_grab_gold(void) {
    int left;
    if (train_loot_kind(&left) != 1) return;
    gold_robbed();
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
        gold_robbed();
        vaultDone = true;
        int amt = (int)(irange(520, 820) * m);
        P.money += amt; P.gold += 3;
        loot_add(amt + 360);
        dnum_text(P.pos, TextFormat("+$%d and 3 gold bars", amt), rgba(255, 226, 90, 255));
        sfx(SFX_coins, 0.7f, 0.7f);
        heist_done(5);
    } else if (k == 3) {
        boxDone[P.train] = true;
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
    if (worldCountry) return NULL;   // the gold train is Meerwood's business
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
    for (int i = 0; i < ntg; i++) alive += tg[i].ti == 2 && tg[i].a >= 0 && act[tg[i].a].on && act[tg[i].a].alive;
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

// ---------------------------------------------------------------- wrecks
// Enough dynamite, enough lead, or another train at speed, and she comes off the rails and burns.
static bool blastGuard;

static void train_wreck(int ti, bool byPlayer) {
    Train *t = &trains[ti];
    if (!t->on || t->wrecked) return;
    t->wrecked = true; t->driven = false; t->spd = 0; t->hp = 0; t->wait = 0; t->wreckT = 45;
    if (trackTok == ti) trackTok = -1;
    CarPos lp = car_pos(ti, 0);
    blastGuard = true;
    explode(lp.c, 72, 140, byPlayer);
    blastGuard = false;
    for (int k = 0; k < NCARS[ti]; k++) {
        CarPos cp = car_pos(ti, k);
        part_burst(cp.c, 16, 90, 0.9f, 3, rgba(255, 150, 60, 255), PA_SPARK);
        part_burst(cp.c, 10, 40, 1.4f, 6, rgba(50, 46, 52, 255), PA_SMOKE);
    }
    shake_add(10);
    if (P.train == ti) { train_alight(); damage_player(25, lp.c); }
    if (byPlayer) crime(CR_TRAIN, lp.c);
    if (ti == 2) {
        // the gold goes everywhere; the guards come out fighting
        for (int k = 0; k < NCARS[2]; k++) {
            CarPos cp = car_pos(2, k);
            for (int n = 0; n < goldLeft[k]; n++) pickup_add(PK_GOLD, (Vector2){cp.c.x + frange(-30, 30), cp.c.y + frange(-18, 18)}, 0);
            goldLeft[k] = 0;
            if (CARS[2][k] == CK_VAULT && !vaultDone) {
                vaultDone = true;
                cash_burst(cp.c, 500);
                for (int n = 0; n < 3; n++) pickup_add(PK_GOLD, (Vector2){cp.c.x + frange(-20, 20), cp.c.y + frange(-14, 14)}, 0);
            }
        }
        riders_drop(2, 2);
        ui_banner("THE GOLD TRAIN IS DOWN", "Her gold is all over the ground.");
    } else {
        riders_drop(ti, 1);
        ui_msg(TextFormat("%c%s is wrecked!", toupper((unsigned char)TNAME[ti][0]), TNAME[ti] + 1));
    }
}

static void wreck_clear(int ti) {
    Train *t = &trains[ti];
    t->wrecked = false; t->hp = t->hpMax; t->spd = 0; t->wait = 0; t->atStop = t->leftStop = -1;
    if (P.train == ti) train_drop_rider();
    if (ti == 0 || LOOPT(ti)) { t->on = false; backT[ti] = 120; }
    else if (ti == 1) { t->dir = 1; t->u = -train_len(1) - 40; t->offT = 150; boxDone[1] = false; }
    else if (ti == 2) gold_finish(true);
    else posse_done();
}

static void train_damage(int ti, float d, bool byPlayer) {
    Train *t = &trains[ti];
    if (!t->on || t->wrecked || d <= 0) return;
    t->hp -= d;
    if (t->hp <= 0) train_wreck(ti, byPlayer);
}

// where each car stands this frame, for the bullets
static CarPos cpc[NTRAIN][8];
static Rectangle cpcBox[NTRAIN];
static bool cpcOn[NTRAIN];

static void cars_cache(void) {
    for (int ti = 0; ti < NTRAIN; ti++) {
        cpcOn[ti] = train_out(ti);
        if (!cpcOn[ti]) continue;
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (int k = 0; k < NCARS[ti]; k++) {
            cpc[ti][k] = car_pos(ti, k);
            x0 = fminf(x0, cpc[ti][k].c.x - 40); x1 = fmaxf(x1, cpc[ti][k].c.x + 40);
            y0 = fminf(y0, cpc[ti][k].c.y - 40); y1 = fmaxf(y1, cpc[ti][k].c.y + 40);
        }
        cpcBox[ti] = (Rectangle){x0, y0, x1 - x0, y1 - y0};
    }
}

void trains_blast(Vector2 p, float r, float dmg, bool byPlayer) {
    if (blastGuard || !routesReady) return;
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!cpcOn[ti] || trains[ti].wrecked) continue;
        float best = 1e9f;
        for (int k = 0; k < NCARS[ti]; k++) {
            CarPos *cp = &cpc[ti][k];
            if (car_hidden(cp)) continue;
            float lx, ly;
            car_local(cp, p, &lx, &ly);
            best = fminf(best, hypotf(fmaxf(fabsf(lx) - cp->hl, 0), fmaxf(fabsf(ly) - cp->hw, 0)));
        }
        if (best > r) continue;
        train_damage(ti, dmg * 1.3f * (1 - 0.6f * clampf(best / r, 0, 1)), byPlayer);
    }
}

// a bullet that meets a car stops in its planks and does it a little harm
static bool in_car_box(int ti, Vector2 p, float pad) {
    for (int k = 0; k < NCARS[ti]; k++) {
        CarPos *cp = &cpc[ti][k];
        if (car_hidden(cp)) continue;
        float lx, ly;
        car_local(cp, p, &lx, &ly);
        if (fabsf(lx) < cp->hl + pad && fabsf(ly) < cp->hw + 2 + pad) return true;
    }
    return false;
}

// A bullet that reaches a car from outside goes in through the windows and the planking: it finds whoever stands in
// its way inside, or stops in the far wall. 0: missed the trains, 1: hit a car, 2: hit somebody aboard.
int train_bullet(Bullet *b) {
    if (!routesReady) return 0;
    Vector2 p = b->pos;
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!cpcOn[ti] || ti == P.train || !CheckCollisionPointRec(p, cpcBox[ti])) continue;
        int k = -1;
        for (int c = 0; c < NCARS[ti] && k < 0; c++) {
            CarPos *cp = &cpc[ti][c];
            if (car_hidden(cp)) continue;
            float lx, ly;
            car_local(cp, p, &lx, &ly);
            if (fabsf(lx) < cp->hl && fabsf(ly) < cp->hw + 2) k = c;
        }
        if (k < 0) continue;
        // fired from aboard: it goes out through a window
        bool aboard = b->owner >= 0 ? rideTrain[b->owner] == ti + 1 : (!b->enemy && P.train == ti);
        if (aboard) continue;
        // a muzzle held right up against her: only a shot going into her counts, not one going away
        {
            CarPos *cq = &cpc[ti][k];
            float sx, sy, lx, ly;
            car_local(cq, b->start, &sx, &sy);
            car_local(cq, p, &lx, &ly);
            if (fabsf(sx) < cq->hl + 2 && fabsf(sy) < cq->hw + 2 && fabsf(ly) >= fabsf(sy) - 0.5f && fabsf(lx) >= fabsf(sx) - 0.5f) continue;
        }
        bool byPlayer = !b->enemy && b->owner < 0;
        if (!b->enemy) {
            CarPos *cp = &cpc[ti][k];
            Vector2 dir = Vector2Normalize(b->vel);
            int hit = -1;
            float hd = 1e9f;
            for (int i = 0; i < ntg; i++) {
                if (tg[i].ti != ti || tg[i].car != k || tg[i].a < 0) continue;
                Actor *a = &act[tg[i].a];
                if (!a->on || !a->alive || a->state == AS_DEAD || a->state == AS_CARRIED) continue;
                // a lawman's or an outlaw's shot only finds the other side, as out in the open
                if (b->owner >= 0 && (tg[i].a == b->owner || a->faction == act[b->owner].faction || a->faction == FA_CIV)) continue;
                Vector2 rel = Vector2Subtract(car_world(cp, tg[i].lx, tg[i].ly), p);
                float along = Vector2DotProduct(rel, dir), off = fabsf(dir.x * rel.y - dir.y * rel.x);
                if (along < -5 || along > 2 * cp->hw + 30 || off > 5.5f || along >= hd) continue;
                hd = along; hit = tg[i].a;
            }
            if (hit >= 0) {
                Actor *a = &act[hit];
                float dmg = b->dmg;
                if (WDEF[b->wpn].cls == WC_SHOTGUN && vdist(b->start, b->pos) > b->range * 0.55f) dmg *= 0.6f;
                a->hitBy = WDEF[b->wpn].cls == WC_SHOTGUN ? 2 : 1;
                damage_actor(a, dmg, dir, b->lethal, byPlayer);
                tbHit++;
                return 2;
            }
        }
        train_damage(ti, b->dmg * 0.06f, byPlayer);
        tbCar++;
        return 1;
    }
    return 0;
}

// two trains meeting at speed: both come off the rails. Meeting slow, they just buffer up.
static void trains_collide(void) {
    for (int a = 0; a < NTRAIN; a++)
        for (int b = a + 1; b < NTRAIN; b++) {
            if (!train_out(a) || !train_out(b)) continue;
            CarPos a0 = car_pos(a, 0), b0 = car_pos(b, 0);
            if (vdist(a0.c, b0.c) > 600) continue;
            bool touch = false;
            for (int i = 0; i < NCARS[a] && !touch; i++) {
                CarPos ca = car_pos(a, i);
                if (car_hidden(&ca)) continue;
                for (int j = 0; j < NCARS[b] && !touch; j++) {
                    CarPos cb = car_pos(b, j);
                    if (car_hidden(&cb) || vdist(ca.c, cb.c) > ca.hl + cb.hl + 4) continue;
                    Vector2 pts[4] = {cb.f, cb.r, ca.f, ca.r};
                    for (int q = 0; q < 4 && !touch; q++) {
                        const CarPos *box = q < 2 ? &ca : &cb;
                        float lx, ly;
                        car_local(box, pts[q], &lx, &ly);
                        if (fabsf(lx) < box->hl - 1 && fabsf(ly) < box->hw) touch = true;
                    }
                }
            }
            if (!touch) continue;
            float rel = fabsf(trains[a].spd) + fabsf(trains[b].spd);
            bool byP = trains[a].driven || trains[b].driven;
            if (rel > 25 && !(trains[a].wrecked && trains[b].wrecked)) { train_wreck(a, byP); train_wreck(b, byP); }
            else { if (!trains[a].wrecked) trains[a].spd = 0; if (!trains[b].wrecked) trains[b].spd = 0; }
        }
}

// ---------------------------------------------------------------- the driver's seat
// From the engine's cab you can take the throttle: W opens it, S closes it and runs her backwards.
int train_controls(void) {
    if (P.train < 0 || P.dead) return 0;
    Train *t = &trains[P.train];
    if (t->wrecked) return 0;
    if (t->driven) return 2;
    return P.tcar == 0 ? 1 : 0;
}

void train_take_controls(void) {
    if (train_controls() != 1) return;
    Train *t = &trains[P.train];
    float vmax = P.train == 2 ? 210 : P.train == 0 ? 110 : 140;
    t->driven = true;
    t->throttle = clampf(t->spd / vmax, 0, 1);
    t->wait = 0; t->atStop = -1;
    if (trackTok == P.train) trackTok = -1;
    t->inZone = false;
    crime(CR_TRAIN, P.pos);
    ui_msg(TextFormat("You've got the throttle of %s.", TNAME[P.train]));
    ui_hint(22, "Driving a train: W opens the throttle, S closes it and then runs her backwards. She won't stop for stations or signals, and running into another train wrecks you both. E lets go.");
}

void train_release_controls(void) {
    if (P.train < 0) return;
    Train *t = &trains[P.train];
    if (!t->driven) return;
    t->driven = false;
    t->throttle = 0;
    if (t->spd < 0) t->spd = 0;
    ui_msg("You let go of the throttle. The railroad will take her from here.");
}

const char *train_drive_hud(void) {
    if (P.train < 0 || !trains[P.train].driven) return NULL;
    Train *t = &trains[P.train];
    return TextFormat("THROTTLE %+d%%    %d MPH    W / S", (int)roundf(t->throttle * 100), (int)fabsf(t->spd * 0.32f));
}

// ---------------------------------------------------------------- the posse special
// Wanted badly enough near the main line, and the law sends a train: in out of the nearer tunnel,
// stops alongside you, lets out a posse, and goes on into the hills.
static void posse_start(float s) {
    Train *p = &trains[3];
    float len = train_len(3);
    memset(p, 0, sizeof *p);
    p->on = true; p->kind = 3; p->hp = p->hpMax = HPMAX[3];
    p->atStop = p->leftStop = -1;
    p->dir = s < rlLen[0] / 2 ? 1 : -1;
    p->u = -len - 40;
    p->spd = 100;
    float sd = p->dir > 0 ? s : rlLen[0] - s;
    p->stopU = sd + len * 0.55f;
    if (trains[1].on && trains[1].offT > 0) { trains[1].offT = 1e8f; expressHeldByPosse = true; }
    posseCd = 240;
    ui_banner("POSSE SPECIAL", "A trainload of lawmen is coming down the line for you.");
    sfx(SFX_train_whistle, 0.5f, 0.9f);
}

static void posse_deploy(int ti) {
    Train *t = &trains[ti];
    if (t->deployed) return;
    t->deployed = 1;
    CarPos mid = car_pos(ti, 1);
    float side = Vector2DotProduct(Vector2Subtract(P.pos, mid.c), mid.perp) >= 0 ? 1.f : -1.f;
    int n = 0;
    for (int k = 1; k < NCARS[ti]; k++) {
        CarPos cp = car_pos(ti, k);
        for (int j = 0; j < 3; j++) {
            int type = (n % 3 == 2) ? AT_MARSHAL : AT_DEPUTY;
            Vector2 at = car_world(&cp, -14.f + j * 14.f, side * (cp.hw + 10));
            int ai = actor_spawn(type, find_free(at, 30));
            if (ai < 0) continue;
            act[ai].flags |= AF_PURSUER;
            actor_alert(&act[ai], P.pos);
            act[ai].state = AS_HUNT;
            n++;
        }
    }
    ui_msg("The posse piles off the train!");
}

static void posse_done(void) {
    Train *p = &trains[3];
    if (P.train == 3) train_drop_rider();
    p->on = false; p->wrecked = false; p->driven = false;
    if (trackTok == 3) trackTok = -1;
    if (expressHeldByPosse) { trains[1].offT = 20 + (float)(rand() % 30); expressHeldByPosse = false; }
}

static void posse_think(float dt) {
    if (posseCd > 0) posseCd -= dt;
    if (trains[3].on || posseCd > 0 || G.heat < 4 || P.dead || P.train >= 0 || trains[2].on) return;
    if (trains[1].on && trains[1].offT <= 0) return;   // the express has the line; next time
    float s = rl_nearest(0, P.pos);
    Vector2 q = rl_pos(0, s, NULL);
    if (vdist(q, P.pos) > 420 || s < 600 || s > rlLen[0] - 600) return;
    posse_start(s);
}

void posse_force(void) {
    if (!routesReady) trains_spawn();
    posseCd = 0;
    if (trains[1].on && trains[1].offT <= 0) { trains[1].u = -train_len(1) - 40; trains[1].offT = 30; }
    float s = rl_nearest(0, P.pos);
    if (s < 600) s = 600;
    if (s > rlLen[0] - 600) s = rlLen[0] - 600;
    posse_start(s);
}

// ---------------------------------------------------------------- passengers
// The coaches carry people: two to four a coach, a conductor, and a messenger riding with the strongbox.
// They only exist while you're near enough to see them.
static void passengers_board(int ti) {
    static const short PAX[] = {AT_MAN1, AT_MAN2, AT_MAN3, AT_MAN4, AT_MAN5, AT_MINER, AT_RICH, AT_WOMAN1, AT_WOMAN2, AT_WOMAN3, AT_WOMAN4, AT_VAQUERO, AT_SENORA};
    bool rich = ti == 6 || ti == 7 || ti == 1;
    bool conductor = false;
    for (int k = 0; k < NCARS[ti]; k++) {
        int kind = CARS[ti][k];
        CarPos cp = car_pos(ti, k);
        if (kind == CK_PASS) {
            int n = 2 + rand() % 3;
            for (int j = 0; j < n; j++) {
                float lx = -cp.hl + 9 + j * (2 * cp.hl - 18) / 3.f + frange(-1.5f, 1.5f), ly = (j & 1) ? 4.f : -4.f;
                int type = rich && rand() % 3 == 0 ? AT_RICH : PAX[rand() % 13];
                int ai = actor_spawn(type, car_world(&cp, lx, ly));
                if (ai < 0) return;
                act[ai].cash = irange(8, rich ? 70 : 35);
                act[ai].state = AS_SIT; act[ai].stT = 5;
                act[ai].face = (j & 1) ? -1 : 1;
                rider_add(ai, ti, k, lx, ly, 1);
            }
            if (!conductor) {
                int ai = actor_spawn(AT_CLERK, car_world(&cp, cp.hl - 6, 0));
                if (ai >= 0) { snprintf(act[ai].name, sizeof act[ai].name, "Conductor"); act[ai].state = AS_SIT; act[ai].stT = 5; act[ai].face = -1; rider_add(ai, ti, k, cp.hl - 6, 0, 2); }
                conductor = true;
            }
        } else if (kind == CK_EXPRESS && !boxDone[ti]) {
            int ai = actor_spawn(AT_GUARD, car_world(&cp, -cp.hl + 10, 2));
            if (ai >= 0) { snprintf(act[ai].name, sizeof act[ai].name, "Express messenger"); rider_add(ai, ti, k, -cp.hl + 10, 2, 0); }
        } else if (kind == CK_CABOOSE && ti == FREIGHT) {
            int ai = actor_spawn(AT_MAN3, car_world(&cp, 4, -3));
            if (ai >= 0) { snprintf(act[ai].name, sizeof act[ai].name, "Brakeman"); act[ai].state = AS_SIT; act[ai].stT = 5; rider_add(ai, ti, k, 4, -3, 1); }
        }
    }
}

static void passengers_think(float dt) {
    static float t0;
    if ((t0 -= dt) > 0) return;
    t0 = 0.5f;
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (ti == 2 || ti == 3) continue;   // the gold train carries guards, the posse carries the law
        Train *t = &trains[ti];
        bool near = false;
        if (train_out(ti) && !t->wrecked)
            for (int k = 0; k < NCARS[ti] && !near; k++) { CarPos cp = car_pos(ti, k); if (!car_hidden(&cp) && vdist(cp.c, P.pos) < 900) near = true; }
        if (near && !paxOn[ti]) { passengers_board(ti); paxOn[ti] = true; }
        else if (!near && paxOn[ti] && P.train != ti) {
            bool far = true;
            for (int k = 0; k < NCARS[ti] && far && train_out(ti); k++) if (vdist(car_pos(ti, k).c, P.pos) < 1300) far = false;
            if (far || !train_out(ti)) { riders_drop(ti, 0); paxOn[ti] = false; }
        }
    }
}

// ---------------------------------------------------------------- the frame
void trains_update(float dt) {
    if (!worldReady || G.state != ST_PLAY || worldCountry) return;   // no railroad in Overland (yet)
    if (!routesReady) { trains_spawn(); if (!routesReady) return; }
    gold_schedule();
    posse_think(dt);
    // the local comes back on the line a while after a wreck
    for (int i = 0; i < NTRAIN; i++) {
        if (i != 0 && !LOOPT(i)) continue;
        if (trains[i].on || backT[i] <= 0 || (i == 0 && trains[2].on)) continue;
        if ((backT[i] -= dt) > 0) continue;
        Train *l = &trains[i];
        l->on = true; l->wrecked = false; l->hp = l->hpMax; l->spd = 0; l->driven = false;
        l->u = nstop[i][0] > 0 ? stopU[i][0][rand() % nstop[i][0]] : (i == 0 ? routeA : train_len(i) + 60);
        if (LOOPT(i) && obstacle_ahead(i, 300) < 1e8f) { backT[i] = 20; l->on = false; continue; }
        l->wait = 10; l->atStop = -1; l->leftStop = -1;
    }
    // the gold cars and the vault fill back up as she runs
    if (trains[2].on && !trains[2].wrecked) {
        for (int k = 0; k < NCARS[2]; k++) {
            if (CARS[2][k] != CK_GOLD || goldLeft[k] >= 6) { goldT[k] = 0; continue; }
            if ((goldT[k] += dt) > 40) { goldT[k] = 0; goldLeft[k]++; }
        }
        Train *g = &trains[2];
        int lap = g->u < sA1 ? 0 : 1 + (int)((g->u - sA1) / (rlLen[1] + routeA));
        if (lap != goldLap) { goldLap = lap; vaultDone = false; }
    }
    passengers_think(dt);
    if (trains[2].on || raidOn) raid_update(dt);
    guards_before();
    for (int i = 0; i < NTRAIN; i++) if (trains[i].on) { step(i, dt); if (trains[i].on) { hit_things(i, dt); effects(i, dt); } }
    guards_after();
    trains_collide();
    for (int i = 0; i < NTRAIN; i++) {
        Train *t = &trains[i];
        if (!t->on || !t->wrecked) continue;
        if ((t->wreckT -= dt) <= 0) wreck_clear(i);
    }
    cars_cache();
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
            // nobody rides into the hills: off before the tunnel, whichever way she's going
            float ahead = t->spd >= 0 ? car_front_u(P.train, P.tcar) + 75 : car_front_u(P.train, P.tcar) - clen(CARS[P.train][P.tcar]) - 75;
            if (in_tunnel(route_pos(t, ahead, NULL, NULL))) { train_alight(); ui_msg("You jump clear before the tunnel."); }
            else if (t->wait > 0 && t->atStop >= 0 && t->wait > 13.5f - dt) ui_msg(TextFormat("%s. Press E to get off.", RSTA[t->atStop].name));
        }
    } else if (!P.dead) {
        if (P.horse >= 0) { if (push_out(&horses[P.horse].pos, 6, -1)) P.pos = horses[P.horse].pos; }
        else if (P.veh >= 0) { if (push_out(&veh[P.veh].pos, 9, -1)) P.pos = veh[P.veh].pos; }
        else push_out(&P.pos, 4, -1);
    }
    for (int i = 0; i < MAX_ACT; i++) {
        if (!act[i].on || act[i].state == AS_CARRIED || !on_screen(act[i].pos, 200)) continue;
        if (!rideTrain[i]) push_out(&act[i].pos, 4, -1);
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
    Color tint = ti == 3 ? rgba(176, 196, 255, 255) : WHITE;
    float tilt = 0;
    if (trains[ti].wrecked) {
        float heat = clampf(trains[ti].wreckT / 30.f, 0.25f, 1), fl = 0.8f + 0.2f * sinf(gtime * 11 + k * 1.7f);
        glow_add(cp.c.x, cp.c.y - 6, 14 * fl * heat, rgba(255, 140, 60, 110));
        light_add(cp.c.x, cp.c.y - 4, 110 * fl * heat, rgba(255, 180, 110, 255));
        tint = rgba(104, 92, 88, 255);
        tilt = (k & 1 ? 0.32f : -0.22f) * (k == 0 ? 0.6f : 1);
        float off = (k & 1 ? 5.f : -3.f);
        cp.c = Vector2Add(cp.c, Vector2Scale(cp.perp, off));
        cp.vert = false;
        cp.east = cp.dir.x >= 0;
    }
    if (!cp.vert) {
        int id = kind == CK_LOCO ? SP_P_LOCO : kind == CK_PASS ? SP_P_PASSCAR : kind == CK_EXPRESS ? SP_TRAINX : kind == CK_GOLD ? SP_GOLDH + gold_fill(ti, k)
               : kind == CK_VAULT ? SP_GOLDH + 3 : kind == CK_CABOOSE ? SP_GOLDH + 4 : SP_P_BOXCAR;
        float rot = (cp.east ? cp.ang : cp.ang - PI) + tilt;
        while (rot > PI) rot -= 2 * PI;
        while (rot < -PI) rot += 2 * PI;
        const SprRect *s = &SPR[id];
        if (fabsf(rot) < 0.03f) spr(SP_SHADOW + 3, cp.c.x, cp.c.y + 8, false, rgba(255, 255, 255, 70));
        spr_turn(id, cp.c.x, cp.c.y, !cp.east, (float)s->px, (float)(s->h - 1 - 7), rot * RAD2DEG, tint);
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
    spr_turn(id, cp.c.x, cp.c.y, false, (float)s->px, (float)(s->h - 1) - foot / 2, rot * RAD2DEG, tint);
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
    if (worldCountry) return;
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
    if (worldCountry) return -1;
    for (int i = 0; i < 2; i++) if (ty == rportal[i].y && abs(tx - rportal[i].x) <= 2) return i;
    return -1;
}

// ---------------------------------------------------------------- maps and debugging
void trains_map(float mx, float my, float sc, bool big) {
    if (worldCountry) return;
    for (int ti = 0; ti < NTRAIN; ti++) {
        if (!train_out(ti) || (ti == 2 && !trains[ti].wrecked)) continue;
        CarPos cp = car_pos(ti, 0);
        if (car_hidden(&cp)) continue;
        int x = (int)(mx + cp.c.x / TILE * sc), y = (int)(my + cp.c.y / TILE * sc);
        Color c = trains[ti].wrecked ? rgba(255, 90, 50, 255) : ti == 3 ? rgba(110, 170, 255, 255) : ti == FREIGHT ? rgba(200, 160, 110, 255) : LOOPT(ti) ? rgba(170, 240, 170, 255) : ti ? rgba(240, 180, 120, 255) : rgba(240, 240, 240, 255);
        DrawRectangle(x - 2, y - 2, 5, 4, rgba(20, 12, 28, 255));
        DrawRectangle(x - 1, y - 1, 3, 2, c);
        if (big && (trains[ti].wrecked || ti == 3)) text_sh(trains[ti].wrecked ? "WRECK" : "POSSE", x + 5.f, y - 5.f, 10, c);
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
    if (trains[2].wrecked) return;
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
        fprintf(stderr, "TRAIN %d on %d u %.0f spd %.0f wait %.1f off %.0f dir %d at %.1f,%.1f stop %d tok %d hidden %d hp %.0f wreck %d (%.0f) driven %d thr %.2f stuck %.1f dep %d\n", i, t->on, t->u, t->spd, t->wait, t->offT, t->dir, cp.f.x / TILE, cp.f.y / TILE, t->atStop, trackTok, car_hidden(&cp), t->hp, t->wrecked, t->wreckT, t->driven, t->throttle, t->stuckT, t->deployed);
    }
}

void train_test_damage(int ti, float d) { if (ti >= 0 && ti < NTRAIN) train_damage(ti, d, true); }

void trains_tp(int ti, float u) {
    if (!routesReady) trains_spawn();
    if (ti < 0 || ti >= NTRAIN) return;
    trains[ti].u = u;
    trains[ti].offT = 0;
    trains[ti].spd = 0;
    trains[ti].wait = 0;
}

float train_route_len(int ti) { return ti == 0 ? routeLocal : ti == 2 ? gold_len() : LOOPT(ti) ? rlLen[tline(ti)] : rlLen[0]; }
float train_stop_u(int ti, int dir, int k) { int di = dir > 0 ? 0 : 1; return k < nstop[ti][di] ? stopU[ti][di][k] : -1; }

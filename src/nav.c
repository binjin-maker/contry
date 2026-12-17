// Finding a way on foot: A* over the tile map for anyone going somewhere that is not the player
// (the chase after the player has its own shared flow field in wdraw.c).
#include "game.h"

#define NW 128
#define NH 128
#define NMAX (NW * NH)

static unsigned short gval[NMAX], stampv[NMAX];
static unsigned char from[NMAX], closed[NMAX];
static unsigned short stamp;
typedef struct { unsigned short f; unsigned short i; } HeapN;
static HeapN heap[NMAX * 2];
static int hn;
int navBudget;
float navThin = 4.4f;
bool navOutside;

static inline bool inmap(int x, int y) { return x >= 1 && y >= 1 && x < MAP_W - 1 && y < MAP_H - 1; }

bool nav_pass(int tx, int ty) {
    if (!inmap(tx, ty) || tsolid(tx, ty)) return false;
    int o = obj[ty][tx];
    return !(o && (PROPDEF[o].col == 1 || PROPDEF[o].col == 2));
}

static void hpush(unsigned short f, unsigned short i) {
    if (hn >= NMAX * 2) return;
    int k = hn++;
    while (k > 0) {
        int p = (k - 1) / 2;
        if (heap[p].f <= f) break;
        heap[k] = heap[p]; k = p;
    }
    heap[k] = (HeapN){f, i};
}

static HeapN hpop(void) {
    HeapN top = heap[0], last = heap[--hn];
    int k = 0;
    for (;;) {
        int c = k * 2 + 1;
        if (c >= hn) break;
        if (c + 1 < hn && heap[c + 1].f < heap[c].f) c++;
        if (heap[c].f >= last.f) break;
        heap[k] = heap[c]; k = c;
    }
    heap[k] = last;
    return top;
}

// what a step onto this tile costs: streets and boardwalks are where people walk
static int step_cost(int tx, int ty) {
    int c = ter[ty][tx] == T_GRAVEL ? 26 : (tfl[ty][tx] & TF_ROAD) || ter[ty][tx] == T_BOARD || ter[ty][tx] == T_ROAD ? 10 : bldAt[ty][tx] ? 12 : 17;
    if (!nav_pass(tx + 1, ty) || !nav_pass(tx - 1, ty) || !nav_pass(tx, ty + 1) || !nav_pass(tx, ty - 1)) c += 5;
    return c;
}

// Route from one spot to another as tile waypoints (not including the start). 0 if there is none inside the search window.
int nav_find(Vector2 a, Vector2 b, short *px, short *py, int max) {
    int sx = (int)floorf(a.x / TILE), sy = (int)floorf(a.y / TILE), tx = (int)floorf(b.x / TILE), ty = (int)floorf(b.y / TILE);
    if (!inmap(sx, sy) || !inmap(tx, ty)) return 0;
    if (!nav_pass(tx, ty)) {
        // aim for the nearest free tile to a blocked goal
        int bx = -1, by = -1, bd = 99;
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
            int d = abs(dx) + abs(dy);
            if (d < bd && nav_pass(tx + dx, ty + dy)) { bd = d; bx = tx + dx; by = ty + dy; }
        }
        if (bx < 0) return 0;
        tx = bx; ty = by;
    }
    int ox = (sx < tx ? sx : tx) - 22, oy = (sy < ty ? sy : ty) - 22;
    int w = abs(sx - tx) + 45, h = abs(sy - ty) + 45;
    if (w > NW || h > NH) return 0;
    if (++stamp == 0) { memset(stampv, 0, sizeof stampv); stamp = 1; }
#define IDX(x, y) (((y) - oy) * NW + ((x) - ox))
    hn = 0;
    int si = IDX(sx, sy), ti = IDX(tx, ty);
    stampv[si] = stamp; gval[si] = 0; closed[si] = 0; from[si] = 255;
    hpush(0, (unsigned short)si);
    static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    int expanded = 0;
    bool found = false;
    while (hn > 0 && expanded < 7000) {
        HeapN n = hpop();
        int i = n.i;
        if (closed[i]) continue;
        closed[i] = 1; expanded++;
        if (i == ti) { found = true; break; }
        int x = i % NW + ox, y = i / NW + oy;
        for (int k = 0; k < 8; k++) {
            int nx = x + DX[k], ny = y + DY[k];
            if (nx < ox || ny < oy || nx >= ox + w || ny >= oy + h || !nav_pass(nx, ny) || (navOutside && bldAt[ny][nx])) continue;
            if (k >= 4 && (!nav_pass(x + DX[k], y) || !nav_pass(x, y + DY[k]))) continue;
            int j = IDX(nx, ny);
            int g = gval[i] + step_cost(nx, ny) * (k >= 4 ? 14 : 10) / 10;
            if (g > 60000) continue;
            if (stampv[j] == stamp && (closed[j] || gval[j] <= g)) continue;
            stampv[j] = stamp; gval[j] = (unsigned short)g; closed[j] = 0; from[j] = (unsigned char)k;
            int ddx = abs(nx - tx), ddy = abs(ny - ty);
            int hh = 10 * (ddx > ddy ? ddx : ddy) + 4 * (ddx < ddy ? ddx : ddy);
            hpush((unsigned short)(g + hh > 65000 ? 65000 : g + hh), (unsigned short)j);
        }
    }
    if (!found) return 0;
    // walk back from the goal, then thin the chain: keep a point only where the straight line to the next one would snag
    static short rx[NMAX / 8], ry[NMAX / 8];
    int n = 0, i = ti;
    while (i != si && n < (int)(sizeof rx / sizeof rx[0])) {
        int x = i % NW + ox, y = i / NW + oy;
        rx[n] = (short)x; ry[n] = (short)y; n++;
        int k = from[i];
        i = IDX(x - DX[k], y - DY[k]);
    }
    int out = 0;
    Vector2 anchor = a;
    int k = n - 1;
    while (k >= 0 && out < max) {
        int far = k;
        for (int j = k - 1; j >= 0 && j >= k - 7; j--) {
            Vector2 q = {rx[j] * TILE + 8.f, ry[j] * TILE + 8.f};
            if (!walk_clear_r(anchor, q, navThin)) break;
            far = j;
        }
        px[out] = rx[far]; py[out] = ry[far]; out++;
        anchor = (Vector2){rx[far] * TILE + 8.f, ry[far] * TILE + 8.f};
        k = far - 1;
    }
#undef IDX
    return out;
}

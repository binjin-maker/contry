#include "game.h"

// What you can see from where you stand: anything tall (walls, cliffs, big rocks) blocks the view,
// and what lies behind it is shaded and kept out of sight.

bool sightOn;
static Vector2 L;
static int gx0, gy0, gx1, gy1;
#define SG_W 96
#define SG_H 64
static unsigned char seen[SG_H][SG_W];
typedef struct { float x0, y0, x1, y1; } Occ;
#define MAX_OCC 1200
static Occ occ[MAX_OCC];
static int nocc;
static unsigned char used[SG_H][SG_W];

// a window lets the eye through, both ways
static inline bool tall(int tx, int ty) { return thigh(tx, ty) && !(tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && (tfl[ty][tx] & TF_WINDOW)); }

// walk the tiles the segment crosses; the last tile (where the target stands) doesn't count
static bool clear_to(Vector2 q) {
    float x = L.x / TILE, y = L.y / TILE, ex = q.x / TILE, ey = q.y / TILE;
    int tx = (int)floorf(x), ty = (int)floorf(y), etx = (int)floorf(ex), ety = (int)floorf(ey);
    float dx = ex - x, dy = ey - y;
    int sx = dx > 0 ? 1 : -1, sy = dy > 0 ? 1 : -1;
    float tdx = dx != 0 ? fabsf(1 / dx) : 1e30f, tdy = dy != 0 ? fabsf(1 / dy) : 1e30f;
    float tmx = dx != 0 ? (dx > 0 ? (tx + 1 - x) : (x - tx)) * tdx : 1e30f;
    float tmy = dy != 0 ? (dy > 0 ? (ty + 1 - y) : (y - ty)) * tdy : 1e30f;
    for (int n = 0; n < 400; n++) {
        if (tx == etx && ty == ety) return true;
        if (tmx < tmy) { tmx += tdx; tx += sx; }
        else { tmy += tdy; ty += sy; }
        if (tmx > 1 && tmy > 1 && !(tx == etx && ty == ety)) {
            // stepped past the end without landing on its tile (float edge): done
            if (fminf(tmx - tdx, tmy - tdy) > 1) return true;
        }
        if (tx == etx && ty == ety) return true;
        if (tall(tx, ty)) return false;
    }
    return true;
}

bool sight_point(Vector2 q) {
    if (!sightOn) return true;
    return clear_to(q);
}

bool sight_body(Vector2 p, float hw) {
    float wv = weather_vis();   // nobody shows through a blizzard past arm's length or so
    if (wv < 5000 && vdist(p, P.pos) > wv && G.state == ST_PLAY) return false;
    if (!sightOn) return true;
    if (vdist(p, L) < 12) return true;
    return clear_to((Vector2){p.x, p.y - 2}) || clear_to((Vector2){p.x - hw, p.y - 2}) || clear_to((Vector2){p.x + hw, p.y - 2});
}

bool sight_actor(int i) {
    const Actor *a = &act[i];
    return sight_body(a->pos, a->mount >= 0 ? 7 : 4);
}

void sight_update(void) {
    sightOn = SV.blind && G.state == ST_PLAY && !P.dead && worldReady;
    if (!sightOn) return;
    L = (Vector2){P.pos.x, P.pos.y - 1};
    gx0 = (int)floorf(icam.x / TILE) - 1; gy0 = (int)floorf(icam.y / TILE) - 1;
    gx1 = (int)floorf((icam.x + VW) / TILE) + 1; gy1 = (int)floorf((icam.y + VH) / TILE) + 2;
    if (gx1 - gx0 >= SG_W) gx1 = gx0 + SG_W - 1;
    if (gy1 - gy0 >= SG_H) gy1 = gy0 + SG_H - 1;
    // the tall tiles on screen, merged into rectangles
    nocc = 0;
    memset(used, 0, sizeof used);
    for (int y = gy0; y <= gy1; y++)
        for (int x = gx0; x <= gx1; x++) {
            if (used[y - gy0][x - gx0] || !tall(x, y)) continue;
            int x1 = x;
            while (x1 + 1 <= gx1 && !used[y - gy0][x1 + 1 - gx0] && tall(x1 + 1, y)) x1++;
            int y1 = y;
            for (;;) {
                if (y1 + 1 > gy1) break;
                bool ok = true;
                for (int k = x; k <= x1 && ok; k++) ok = !used[y1 + 1 - gy0][k - gx0] && tall(k, y1 + 1);
                if (!ok) break;
                y1++;
            }
            for (int yy = y; yy <= y1; yy++) for (int k = x; k <= x1; k++) used[yy - gy0][k - gx0] = 1;
            if (nocc < MAX_OCC) occ[nocc++] = (Occ){x * (float)TILE, y * (float)TILE, (x1 + 1) * (float)TILE, (y1 + 1) * (float)TILE};
        }
    for (int y = gy0; y <= gy1; y++)
        for (int x = gx0; x <= gx1; x++) seen[y - gy0][x - gx0] = clear_to((Vector2){x * TILE + 8.f, y * TILE + 11.f});
}

bool sight_tile(int tx, int ty) {
    if (!sightOn) return true;
    if (tx < gx0 || ty < gy0 || tx > gx1 || ty > gy1) return true;
    return seen[ty - gy0][tx - gx0];
}

// shade what is out of sight: each tall block throws a shadow away from you, out past the screen
void sight_shadows(void) {
    if (!sightOn || nocc == 0) return;
    gfx_mask_begin();
    for (int i = 0; i < nocc; i++) {
        Occ *o = &occ[i];
        if (L.x > o->x0 && L.x < o->x1 && L.y > o->y0 && L.y < o->y1) continue;
        Vector2 c[4] = {{o->x0, o->y0}, {o->x1, o->y0}, {o->x1, o->y1}, {o->x0, o->y1}};
        int bi = 0, bj = 1;
        float best = -1;
        for (int a = 0; a < 4; a++)
            for (int b = a + 1; b < 4; b++) {
                Vector2 da = Vector2Subtract(c[a], L), db = Vector2Subtract(c[b], L);
                float ang = fabsf(atan2f(da.x * db.y - da.y * db.x, da.x * db.x + da.y * db.y));
                if (ang > best) { best = ang; bi = a; bj = b; }
            }
        Vector2 p1 = c[bi], p2 = c[bj];
        Vector2 f1 = Vector2Add(p1, Vector2Scale(Vector2Normalize(Vector2Subtract(p1, L)), 2000));
        Vector2 f2 = Vector2Add(p2, Vector2Scale(Vector2Normalize(Vector2Subtract(p2, L)), 2000));
        Vector2 s1 = {p1.x - icam.x, p1.y - icam.y}, s2 = {p2.x - icam.x, p2.y - icam.y};
        Vector2 g1 = {f1.x - icam.x, f1.y - icam.y}, g2 = {f2.x - icam.x, f2.y - icam.y};
        DrawTriangle(s1, s2, g2, WHITE);
        DrawTriangle(s1, g2, g1, WHITE);
    }
    gfx_mask_end(rgba(12, 8, 22, 120));
}

// things in shadow are drawn darker
Color sight_shade(int tx, int ty) { return sight_tile(tx, ty) ? WHITE : rgba(134, 130, 144, 255); }

// Lines you draw on the big map: hold the right button and drag. They're red, on the big map, on the minimap and
// on the ground itself, for marking a road or the way you mean to go. X over one on the big map rubs it out.
#include "game.h"

#define ML_MAX 64
#define ML_PTS 400
typedef struct { int n; unsigned char c; short x[ML_PTS], y[ML_PTS]; } MLine;   // in half tiles; c: the country it's drawn on
static MLine ml[ML_MAX];
static int nml, drawing = -1, hoverL = -1;

void mapline_reset(void) { nml = 0; drawing = -1; hoverL = -1; }

static Vector2 mp(const MLine *l, int i) { return (Vector2){l->x[i] * 0.5f, l->y[i] * 0.5f}; }   // a point, in tiles

static void add_pt(MLine *l, Vector2 t) {
    if (l->n >= ML_PTS) return;
    l->x[l->n] = (short)roundf(clampf(t.x, 0, MAP_W) * 2); l->y[l->n] = (short)roundf(clampf(t.y, 0, MAP_H) * 2); l->n++;
}

// how far a point is from a segment
static float seg_d(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float L = Vector2LengthSqr(ab), t = L > 0 ? clampf(Vector2DotProduct(Vector2Subtract(p, a), ab) / L, 0, 1) : 0;
    return vdist(p, Vector2Add(a, Vector2Scale(ab, t)));
}

// the big map hands over the mouse in tiles, and how many screen pixels a tile is at this zoom
void mapline_input(Vector2 mouseT, bool inside, float bs) {
    // which line is under the cursor (within a few screen pixels)
    hoverL = -1;
    float best = 6 / fmaxf(bs, 0.01f);
    for (int k = 0; k < nml && drawing < 0; k++)
        for (int i = 0; i + 1 < ml[k].n && ml[k].c == worldCountry; i++) { float d = seg_d(mouseT, mp(&ml[k], i), mp(&ml[k], i + 1)); if (d < best) { best = d; hoverL = k; } }
    if (hoverL >= 0 && kpress(KEY_X)) {
        ml[hoverL] = ml[nml - 1];
        nml--;
        hoverL = -1;
        sfx(SFX_menu_move, 0.35f, 0.8f);
        return;
    }
    if (mpress(MOUSE_BUTTON_RIGHT) && inside) {
        if (nml >= ML_MAX) { ui_msg("That's as many lines as the map will hold. Rub one out with X."); sfx(SFX_error, 0.4f, 1); return; }
        drawing = nml++;
        ml[drawing].n = 0; ml[drawing].c = (unsigned char)worldCountry;
        add_pt(&ml[drawing], mouseT);
    }
    if (drawing >= 0) {
        MLine *l = &ml[drawing];
        if (mdown(MOUSE_BUTTON_RIGHT)) {
            Vector2 last = mp(l, l->n - 1);
            float step = fmaxf(1.0f, 3 / fmaxf(bs, 0.01f));   // about three screen pixels, at least a tile
            if (vdist(last, mouseT) >= step) {
                if (l->n >= ML_PTS && nml < ML_MAX) {   // a very long line carries on as a new one
                    int nx = nml++;
                    ml[nx].n = 0; ml[nx].c = (unsigned char)worldCountry; add_pt(&ml[nx], last);
                    drawing = nx; l = &ml[nx];
                }
                add_pt(l, mouseT);
            }
        } else {
            if (l->n < 2) nml--;   // a click, not a line
            drawing = -1;
        }
    }
}
bool mapline_busy(void) { return drawing >= 0; }
int mapline_hover(void) { return hoverL; }

// on the big map and the minimap: ox, oy is where tile 0,0 would sit, s the pixels per tile
void mapline_map(float ox, float oy, float s, float thick) {
    for (int k = 0; k < nml; k++) {
        MLine *l = &ml[k];
        if (l->c != worldCountry) continue;
        bool hl = k == hoverL;
        Color c = hl ? rgba(255, 120, 100, 255) : rgba(220, 40, 36, 235);
        float th = hl ? thick + 1.5f : thick;
        for (int i = 0; i + 1 < l->n; i++) {
            Vector2 a = mp(l, i), b = mp(l, i + 1);
            DrawLineEx((Vector2){ox + a.x * s, oy + a.y * s}, (Vector2){ox + b.x * s, oy + b.y * s}, th, c);
        }
        if (l->n == 1) DrawCircleV((Vector2){ox + l->x[0] * 0.5f * s, oy + l->y[0] * 0.5f * s}, th, c);
    }
}

// on the ground in the world: under people, horses, wagons and walls
void mapline_world(void) {
    if (!nml) return;
    float x0 = cam.x - 40, y0 = cam.y - 40, x1 = cam.x + VW + 40, y1 = cam.y + VH + 40;
    for (int k = 0; k < nml; k++) {
        MLine *l = &ml[k];
        if (l->c != worldCountry) continue;
        for (int i = 0; i + 1 < l->n; i++) {
            Vector2 a = Vector2Add(Vector2Scale(mp(l, i), TILE), (Vector2){8, 8}), b = Vector2Add(Vector2Scale(mp(l, i + 1), TILE), (Vector2){8, 8});
            if (fmaxf(a.x, b.x) < x0 || fminf(a.x, b.x) > x1 || fmaxf(a.y, b.y) < y0 || fminf(a.y, b.y) > y1) continue;
            Vector2 sa = {a.x - icam.x, a.y - icam.y}, sb = {b.x - icam.x, b.y - icam.y};
            DrawLineEx(sa, sb, 3, rgba(90, 10, 12, 110));
            DrawLineEx(sa, sb, 2, rgba(230, 40, 36, 190));
            DrawCircleV(sb, 1.4f, rgba(230, 40, 36, 190));
        }
    }
}

void mapline_save(FILE *f) {
    for (int k = 0; k < nml; k++) {
        MLine *l = &ml[k];
        if (l->n < 2 || k == drawing) continue;
        fprintf(f, "mline=%d,%d\n", l->n, l->c);
        for (int i = 0; i < l->n; i += 24) {
            fprintf(f, "mlp=");
            for (int j = i; j < l->n && j < i + 24; j++) fprintf(f, "%s%d,%d", j > i ? ";" : "", l->x[j], l->y[j]);
            fprintf(f, "\n");
        }
    }
}
// one save line at a time: "mline" starts a line, "mlp" adds points to it
void mapline_load(const char *key, const char *v) {
    if (!strcmp(key, "mline")) { if (nml < ML_MAX) { int n = 0, c = 0; sscanf(v, "%d,%d", &n, &c); ml[nml].n = 0; ml[nml].c = (unsigned char)(c == 1); nml++; } return; }
    if (strcmp(key, "mlp") || !nml) return;
    MLine *l = &ml[nml - 1];
    for (const char *p = v; *p && l->n < ML_PTS;) {
        int x = 0, y = 0;
        if (sscanf(p, "%d,%d", &x, &y) != 2) break;
        if (x >= 0 && y >= 0 && x <= MAP_W * 2 && y <= MAP_H * 2) { l->x[l->n] = (short)x; l->y[l->n] = (short)y; l->n++; }
        const char *s = strchr(p, ';');
        if (!s) break;
        p = s + 1;
    }
}
void mapline_tidy(void) {
    int k = 0;
    for (int i = 0; i < nml; i++) if (ml[i].n >= 2) ml[k++] = ml[i];
    nml = k;
}
int mapline_count(void) { return nml; }

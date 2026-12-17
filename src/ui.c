#include "game.h"
#include "rlgl.h"

static const Color UI_BG = {30, 22, 26, 225};
static const Color UI_BD = {134, 98, 62, 255};
static const Color UI_TXT = {244, 232, 208, 255};
static const Color UI_DIM = {170, 150, 128, 255};
static const Color UI_GOLD = {255, 214, 90, 255};
extern bool quitReq;
int cur_wpn(void);

void ui_banner(const char *a, const char *b) {
    snprintf(G.banner, sizeof G.banner, "%s", a);
    snprintf(G.banner2, sizeof G.banner2, "%s", b ? b : "");
    G.bannerT = 3.2f;
}

void ui_msg(const char *m) {
    snprintf(G.msg, sizeof G.msg, "%s", m);
    G.msgT = 3.4f;
}

void ui_hint(int id, const char *m) {
    if (id >= 0 && id < 32) { if (G.hints & (1u << id)) return; G.hints |= 1u << id; }
    snprintf(G.hint, sizeof G.hint, "%s", m);
    G.hintT = 9;
}

// a line cut down to fit a width, with dots where it was cut
static const char *fit_line(const char *s, int w) {
    static char buf[200];
    if (text_w(s, 10) <= w) return s;
    int n = (int)strlen(s);
    if (n > (int)sizeof buf - 4) n = (int)sizeof buf - 4;
    while (n > 0) {
        snprintf(buf, sizeof buf, "%.*s...", n, s);
        if (text_w(buf, 10) <= w) return buf;
        n--;
    }
    return "";
}

static bool hover(float x, float y, float w, float h) { return mouseV.x >= x && mouseV.x < x + w && mouseV.y >= y && mouseV.y < y + h; }
static bool clicked(float x, float y, float w, float h) { return hover(x, y, w, h) && mpress(MOUSE_BUTTON_LEFT); }

static void bar(float x, float y, float w, float h, float frac, Color c, Color bg) {
    DrawRectangle((int)x, (int)y, (int)w, (int)h, rgba(20, 12, 28, 255));
    DrawRectangle((int)x + 1, (int)y + 1, (int)w - 2, (int)h - 2, bg);
    int fw = (int)((w - 2) * clampf(frac, 0, 1));
    if (fw > 0) {
        DrawRectangle((int)x + 1, (int)y + 1, fw, (int)h - 2, c);
        DrawRectangle((int)x + 1, (int)y + 1, fw, 1, rgba(255, 255, 255, 90));
    }
}

static void stat_bar(float x, float y, int icon, float cur, float max, Color c, bool num) {
    spr_ui(SP_ICON + icon, x, y, WHITE);
    float bw = 70;
    bar(x + 11, y, bw, 9, max > 0 ? cur / max : 0, c, rgba(54, 40, 44, 255));
    if (!num) return;
    char b[24];
    snprintf(b, sizeof b, "%d/%d", (int)ceilf(cur), (int)max);
    tiny_num(b, (int)(x + 11 + bw / 2 - tiny_w(b, 1) / 2), (int)y + 2, WHITE, 1);
}

static const char *clock_text(void) {
    int h = (int)G.clock, m = (int)((G.clock - h) * 60) / 10 * 10;
    return TextFormat("%d:%02d %s", h % 12 == 0 ? 12 : h % 12, m, h < 12 ? "AM" : "PM");
}

static void map_icon(int mi, float x, float y) {
    const SprRect *s = &SPR[SP_MINI + mi];
    spr_ui(SP_MINI + mi, x - s->w / 2.f, y - s->h / 2.f, WHITE);
}

static int role_icon(int role) {
    switch (role) {
    case RO_SHERIFF: return MI_LAW; case RO_BANK: return MI_BANK; case RO_STORE: return MI_STORE; case RO_GUNS: return MI_GUN; case RO_STABLE: return MI_STABLE;
    case RO_DOC: return MI_DOC; case RO_SALOON: case RO_HOTEL: return MI_SALOON; case RO_STAGE: return MI_STAGE; case RO_GARAGE: return MI_CAR; case RO_FENCE: return MI_FENCE;
    case RO_TAILOR: return MI_TAILOR; case RO_ARMOR: return MI_ARMOR;
    }
    return -1;
}

void minimap_draw(float x, float y, int size) {
    panel(x - 2, y - 2, size + 4.f, size + 4.f, rgba(20, 14, 18, 255), UI_BD);
    float ptx = P.pos.x / TILE, pty = P.pos.y / TILE;
    float sx = floorf(ptx - size / 2.f), sy = floorf(pty - size / 2.f);
    // only the part that's on the map: past its edge is mountain, not the far side of the country come round again
    float s0x = fmaxf(0, sx), s0y = fmaxf(0, sy), s1x = fminf((float)MAP_W, sx + size), s1y = fminf((float)MAP_H, sy + size);
    DrawRectangle((int)x, (int)y, size, size, worldCountry ? rgba(190, 196, 210, 255) : rgba(150, 104, 84, 255));
    if (s1x > s0x && s1y > s0y) DrawTexturePro(mapTex, (Rectangle){s0x, s0y, s1x - s0x, s1y - s0y}, (Rectangle){x + (s0x - sx), y + (s0y - sy), s1x - s0x, s1y - s0y}, (Vector2){0, 0}, 0, WHITE);
    BeginScissorMode((int)x, (int)y, size, size);   // in the virtual screen's own pixels: this is drawn into the render target
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        int ic = role_icon(b->role);
        if (ic < 0) continue;
        float bx = b->doorX - sx, by = b->y + b->h - 1 - sy;
        if (bx < 2 || by < 2 || bx > size - 2 || by > size - 2) continue;
        map_icon(ic, x + bx, y + by - 3);
    }
    {
        Vector2 tp = tunnel_mouth_pos();
        float tx = tp.x / TILE - sx, ty = tp.y / TILE - sy + (worldCountry ? -2 : 2);
        float d = hypotf(tp.x / TILE - ptx, tp.y / TILE - pty);
        if (tx >= 3 && ty >= 3 && tx <= size - 3 && ty <= size - 3) map_icon(MI_TUNNEL, x + tx, y + ty);
        else if (d < 420) {
            float c = size / 2.f, k = (c - 4) / fmaxf(fabsf(tx - c), fabsf(ty - c));
            map_icon(MI_TUNNEL, x + c + (tx - c) * k, y + c + (ty - c) * k);
        }
    }
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !a->alive) continue;
        float ax = a->pos.x / TILE - sx, ay = a->pos.y / TILE - sy;
        if (ax < 1 || ay < 1 || ax > size - 1 || ay > size - 1) continue;
        if (a->flags & AF_TARGET) map_icon(MI_TARGET, x + ax, y + ay);
        else if (actor_hostile(a) && (a->state == AS_FIGHT || a->state == AS_HUNT) && vdist(a->pos, P.pos) < 330 && sight_actor(i)) DrawRectangle((int)(x + ax) - 1, (int)(y + ay) - 1, 2, 2, a->faction == FA_LAW ? rgba(110, 170, 255, 255) : rgba(255, 70, 60, 255));
    }
    if (P.myHorse >= 0 && horses[P.myHorse].on && P.horse < 0) {
        float hx = horses[P.myHorse].pos.x / TILE - sx, hy = horses[P.myHorse].pos.y / TILE - sy;
        if (hx > 2 && hy > 2 && hx < size - 2 && hy < size - 2) map_icon(MI_HORSE, x + hx, y + hy);
    }
    if (P.myVeh >= 0 && veh[P.myVeh].on && P.veh < 0) {
        float hx = veh[P.myVeh].pos.x / TILE - sx, hy = veh[P.myVeh].pos.y / TILE - sy;
        if (hx > 2 && hy > 2 && hx < size - 2 && hy < size - 2) map_icon(MI_CAR, x + hx, y + hy);
    }
    if (TRL.on && !TRL.hitch) {
        float hx = TRL.pos.x / TILE - sx, hy = TRL.pos.y / TILE - sy;
        if (hx > 2 && hy > 2 && hx < size - 2 && hy < size - 2) map_icon(MI_CART, x + hx, y + hy);
    }
    mapline_map(x - sx, y - sy, 1, 1);
    trains_map(x - sx, y - sy, 1, false);
    caravans_map(x - sx, y - sy, 1);
    gold_map(x - sx, y - sy, 1, false, x, y, (float)size, (float)size);
    EndScissorMode();
    Vector2 o;
    if (objective_pos(&o)) {
        float ox = o.x / TILE - sx, oy = o.y / TILE - sy;
        bool in = ox > 3 && oy > 3 && ox < size - 3 && oy < size - 3;
        ox = clampf(ox, 3, size - 3.f); oy = clampf(oy, 3, size - 3.f);
        if (in || ((int)(gtime * 3) & 1)) map_icon(G.chapter < NCHAPTER && bounties[0].state != BS_NONE ? MI_STORY : MI_TARGET, x + ox, y + oy);
    }
    float cx = x + size / 2.f, cy = y + size / 2.f;
    DrawRectangle((int)cx - 2, (int)cy - 2, 4, 4, rgba(20, 12, 28, 255));
    DrawRectangle((int)cx - 1, (int)cy - 1, 2, 2, WHITE);
}

// ---------------------------------------------------------------- the journal's job boxes
#define MAX_JROW 24
static struct { int id; Rectangle r; } jrow[MAX_JROW];
static int njrow;
static bool job_tracked(int id) { return id == -2 ? !(trackOff & TRK_TAXI) : id == -3 ? !(trackOff & TRK_FREIGHT) : id >= 0 ? !bounties[id].hide : false; }
static void job_toggle(int id) {
    if (id == -2) trackOff ^= TRK_TAXI;
    else if (id == -3) trackOff ^= TRK_FREIGHT;
    else if (id >= 0) bounties[id].hide = !bounties[id].hide;
    sfx(SFX_menu_sel, 0.4f, job_tracked(id) ? 1.1f : 0.9f);
}
// one job: its box, its line (wrapped), and where it is underneath; how tall it came out
static float job_row(int id, const char *line, const char *where, float x, float y, int w) {
    bool on = job_tracked(id);
    float y0 = y;
    int tw = 0;
    float h = (float)text_wrap_ex(line, 0, 0, w - 11, 10, WHITE, false, &tw, false);
    if (where) h += 12;
    bool hover = mouseV.x >= x - 2 && mouseV.x < x + w && mouseV.y >= y0 - 1 && mouseV.y < y0 + h;
    if (hover) DrawRectangle((int)x - 2, (int)y0 - 1, w + 2, (int)h + 1, rgba(255, 255, 255, 18));
    Color bc = hover ? rgba(255, 226, 150, 255) : on ? UI_GOLD : rgba(130, 114, 104, 255);
    DrawRectangleLines((int)x, (int)y0 + 1, 7, 7, bc);
    if (on) DrawRectangle((int)x + 2, (int)y0 + 3, 3, 3, bc);
    Color tc = id == 0 ? rgba(255, 190, 150, 255) : UI_TXT;
    if (!on) tc = rgba(140, 126, 116, 255);
    text_wrap(line, x + 11, y0, w - 11, 10, tc, true);
    if (where) text(where, x + 15, y0 + h - 12, 10, on ? UI_DIM : rgba(120, 108, 100, 255));
    if (njrow < MAX_JROW) { jrow[njrow].id = id; jrow[njrow].r = (Rectangle){x - 2, y0 - 1, (float)w + 2, h + 1}; njrow++; }
    return h + (where ? 0 : 3);
}

// The big map follows you by default; the wheel zooms from close in out to the whole territory,
// dragging pans it, and Space brings it back to you.
static float bmZoom = 1.0f;
static Vector2 bmC;
static bool bmFollow = true, bmDrag;
static Vector2 bmDragM, bmDragC;

static void bigmap_frame(float *mx, float *my, float *pw, float *ph, bool *side) {
    *side = VW >= 420;
    *pw = *side ? VW - 150.f : VW - 16.f;
    *ph = *side ? VH - 50.f : VH - 120.f;
    *mx = *side ? 8 : (VW - *pw) / 2;
    *my = *side ? 22 : (VH - *ph) / 2 + 4;
}

static float bigmap_fit(float pw, float ph) { return fminf(pw / MAP_W, ph / MAP_H); }

void bigmap_open(void) { bmFollow = true; bmDrag = false; }
// the window, the zoom and the tile at the window's top-left corner
static void bigmap_view(float *mx, float *my, float *mw, float *mh, float *bs, float *sx, float *sy) {
    bool side;
    bigmap_frame(mx, my, mw, mh, &side);
    float fit = bigmap_fit(*mw, *mh);
    if (bmZoom < fit) bmZoom = fit;
    if (bmFollow) bmC = (Vector2){P.pos.x / TILE, P.pos.y / TILE};
    *bs = bmZoom;
    float vw = *mw / *bs, vh = *mh / *bs;
    float cx = vw >= MAP_W ? MAP_W / 2.f : clampf(bmC.x, vw / 2, MAP_W - vw / 2);
    float cy = vh >= MAP_H ? MAP_H / 2.f : clampf(bmC.y, vh / 2, MAP_H - vh / 2);
    *sx = cx - vw / 2; *sy = cy - vh / 2;
}
void bigmap_test(float z, float cx, float cy) { bmZoom = z; if (cx >= 0) { bmFollow = false; bmC = (Vector2){cx, cy}; } else bmFollow = true; }

void bigmap_input(void) {
    float mx, my, pw, ph;
    bool side;
    bigmap_frame(&mx, &my, &pw, &ph, &side);
    float fit = bigmap_fit(pw, ph), zmax = 3.0f;
    if (bmZoom < fit) bmZoom = fit;
    if (bmFollow) bmC = (Vector2){P.pos.x / TILE, P.pos.y / TILE};
    float wh = GetMouseWheelMove();
    float zk = (kpress(KEY_EQUAL) || kpress(KEY_KP_ADD)) ? 1.f : (kpress(KEY_MINUS) || kpress(KEY_KP_SUBTRACT)) ? -1.f : 0;
    float steps = wh + zk;
    if (steps != 0) {
        bool over = mouseV.x >= mx && mouseV.y >= my && mouseV.x < mx + pw && mouseV.y < my + ph && wh != 0 && !bmFollow;
        Vector2 anchor = over ? (Vector2){bmC.x + (mouseV.x - (mx + pw / 2)) / bmZoom, bmC.y + (mouseV.y - (my + ph / 2)) / bmZoom} : bmC;
        float nz = clampf(bmZoom * powf(1.3f, steps), fit, zmax);
        if (over) bmC = (Vector2){anchor.x - (mouseV.x - (mx + pw / 2)) / nz, anchor.y - (mouseV.y - (my + ph / 2)) / nz};
        bmZoom = nz;
    }
    if (mpress(MOUSE_BUTTON_LEFT) && mouseV.x >= mx && mouseV.y >= my && mouseV.x < mx + pw && mouseV.y < my + ph) { bmDrag = true; bmDragM = mouseV; bmDragC = bmC; }
    else if (mpress(MOUSE_BUTTON_LEFT) && side)
        for (int i = 0; i < njrow; i++) if (CheckCollisionPointRec(mouseV, jrow[i].r)) { job_toggle(jrow[i].id); break; }
    if (bmDrag) {
        if (!mdown(MOUSE_BUTTON_LEFT)) bmDrag = false;
        else if (vdist(mouseV, bmDragM) > 2 || !bmFollow) {
            bmFollow = false;
            bmC = (Vector2){bmDragC.x - (mouseV.x - bmDragM.x) / bmZoom, bmDragC.y - (mouseV.y - bmDragM.y) / bmZoom};
        }
    }
    float pan = 260 * frameDt / bmZoom;
    Vector2 kp = {(float)(kdown(KEY_D) || kdown(KEY_RIGHT)) - (float)(kdown(KEY_A) || kdown(KEY_LEFT)), (float)(kdown(KEY_S) || kdown(KEY_DOWN)) - (float)(kdown(KEY_W) || kdown(KEY_UP))};
    if (kp.x || kp.y) { bmFollow = false; bmC.x += kp.x * pan; bmC.y += kp.y * pan; }
    if (kpress(KEY_SPACE) || kpress(KEY_C)) bmFollow = true;
    bmC.x = clampf(bmC.x, 0, MAP_W);
    bmC.y = clampf(bmC.y, 0, MAP_H);
    // lines: the right button draws, X rubs out the one under the cursor; a right click off the map closes it
    {
        float vx, vy, vw, vh, bs, sx, sy;
        bigmap_view(&vx, &vy, &vw, &vh, &bs, &sx, &sy);
        bool inside = mouseV.x >= vx && mouseV.y >= vy && mouseV.x < vx + vw && mouseV.y < vy + vh;
        if (mpress(MOUSE_BUTTON_RIGHT) && !inside && !mapline_busy()) { ui_close(); return; }
        mapline_input((Vector2){sx + (mouseV.x - vx) / bs, sy + (mouseV.y - vy) / bs}, inside, bs);
    }
}

void bigmap_draw(void) {
    DrawRectangle(0, 0, VW, VH, rgba(10, 6, 12, 200));
    float mx, my, mw, mh;
    bool side;
    bigmap_frame(&mx, &my, &mw, &mh, &side);
    // what part of the territory is in the window; a view wider than the map just centers it
    float bs, sx, sy;
    bigmap_view(&mx, &my, &mw, &mh, &bs, &sx, &sy);
    float vw = mw / bs, vh = mh / bs;
    text_sh(worldCountry ? "OVERLAND COUNTRY" : "MEERWOOD COUNTRY", mx, my - 14, 10, UI_GOLD);
    panel(mx - 2, my - 2, mw + 4, mh + 4, rgba(20, 14, 18, 255), UI_BD);
    {
        float x0 = fmaxf(sx, 0), y0 = fmaxf(sy, 0), x1 = fminf(sx + vw, MAP_W), y1 = fminf(sy + vh, MAP_H);
        SetTextureFilter(mapTex, bs < 1.5f ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
        DrawTexturePro(mapTex, (Rectangle){x0, y0, x1 - x0, y1 - y0}, (Rectangle){mx + (x0 - sx) * bs, my + (y0 - sy) * bs, (x1 - x0) * bs, (y1 - y0) * bs}, (Vector2){0, 0}, 0, WHITE);
        rlDrawRenderBatchActive();
        SetTextureFilter(mapTex, TEXTURE_FILTER_POINT);
    }
    BeginScissorMode((int)mx, (int)my, (int)mw, (int)mh);
    mapline_map(mx - sx * bs, my - sy * bs, bs, 2);
#define TXX(tx) (mx + ((tx) - sx) * bs)
#define TYY(ty) (my + ((ty) - sy) * bs)
#define MX(wx) TXX((wx) / TILE)
#define MY(wy) TYY((wy) / TILE)
    float lab = bs >= 0.9f ? 1 : 0;
    for (int i = 0; i < npoi; i++) {
        Poi *p = &pois[i];
        if (!p->found) continue;
        map_icon(p->kind == PO_CAVE ? MI_CAVE : p->kind == PO_LOOKOUT ? MI_VIEW : p->kind == PO_RUINS ? MI_RUIN : p->kind == PO_REST || p->kind == PO_OASIS || p->kind == PO_RANCH || p->kind == PO_HORSES ? MI_CAMP : MI_LOOT, TXX(p->x), TYY(p->y));
        if (lab && bs >= 1.6f) { int w = text_w(p->name, 10); text_sh(p->name, TXX(p->x) - w / 2, TYY(p->y) + 5, 10, rgba(200, 190, 170, 255)); }
    }
    {
        // the way through the mountains, always on the map
        Vector2 tp = tunnel_mouth_pos();
        float ix = MX(tp.x), iy = MY(tp.y) + (worldCountry ? -4 : 4);
        // off the edge of what the map shows, it waits at the edge on the way to it
        bool off = ix < mx + 8 || ix > mx + mw - 8 || iy < my + 8 || iy > my + mh - 8;
        ix = clampf(ix, mx + 8, mx + mw - 8);
        iy = clampf(iy, my + 8, my + mh - 8);
        map_icon(MI_TUNNEL, ix, iy);
        const char *nm = worldCountry ? (off ? "Tunnel to Meerwood" : "TUNNEL TO MEERWOOD") : (off ? "Tunnel to Overland" : "TUNNEL TO OVERLAND");
        int w = text_w(nm, 10);
        bool below = iy < my + mh / 2;
        text_sh(nm, clampf(ix - w / 2, mx + 2, mx + mw - w - 2), below ? iy + 5 : iy - 16, 10, UI_GOLD);
    }
    for (int i = TOWN_LO; i < TOWN_HI; i++) {
        Town *t = &towns[i];
        if (i == TN_HOLE && !t->found) continue;
        map_icon(i == TN_FORT ? MI_FORT : MI_TOWN, TXX(t->x), TYY(t->y));
        const char *nm = t->name;
        int w = text_w(nm, 10);
        text_sh(nm, TXX(t->x) - w / 2, TYY(t->y) + 5, 10, !t->found ? rgba(170, 160, 150, 255) : t->lawless ? rgba(220, 150, 255, 255) : UI_TXT);
    }
    {
        Vector2 fp;
        char fb[8];
        if (taxi_objective(fb, sizeof fb, &fp) && !(trackOff & TRK_TAXI)) map_icon(MI_TARGET, MX(fp.x), MY(fp.y));
        if (freight_objective(fb, sizeof fb, &fp) && !(trackOff & TRK_FREIGHT)) map_icon(MI_TARGET, MX(fp.x), MY(fp.y));
    }
    for (int i = 0; i < MAX_BOUNTY; i++) {
        Bounty *b = &bounties[i];
        if (b->state != BS_ACTIVE || b->hide || !bounty_here(i)) continue;
        float bx = b->poi < npoi ? pois[b->poi].x : towns[TN_PERDITION].x, by = b->poi < npoi ? pois[b->poi].y : towns[TN_PERDITION].y;
        map_icon(i == 0 ? MI_STORY : MI_TARGET, TXX(bx), TYY(by) - (i == 0 ? 6 : 0));
        if (i == 0) map_icon(MI_TARGET, TXX(bx), TYY(by));
    }
    if (P.myHorse >= 0 && horses[P.myHorse].on && P.horse < 0) map_icon(MI_HORSE, MX(horses[P.myHorse].pos.x), MY(horses[P.myHorse].pos.y));
    if (P.myVeh >= 0 && veh[P.myVeh].on && P.veh < 0) map_icon(MI_CAR, MX(veh[P.myVeh].pos.x), MY(veh[P.myVeh].pos.y));
    if (TRL.on && !TRL.hitch) map_icon(MI_CART, MX(TRL.pos.x), MY(TRL.pos.y));
    trains_map(mx - sx * bs, my - sy * bs, bs, true);
    caravans_map(mx - sx * bs, my - sy * bs, bs);
    gold_map(mx - sx * bs, my - sy * bs, bs, true, mx, my, mw, mh);
    float px = MX(P.pos.x), py = MY(P.pos.y);
    if ((int)(gtime * 4) & 1) DrawCircleLines((int)px, (int)py, 5, WHITE);
    DrawRectangle((int)px - 2, (int)py - 2, 4, 4, rgba(20, 12, 28, 255));
    DrawRectangle((int)px - 1, (int)py - 1, 2, 2, rgba(255, 90, 80, 255));
    EndScissorMode();
    // journal
    float jx = side ? mx + mw + 10 : 6, jy = side ? my - 2 : my + mh + 6, jw = side ? VW - jx - 6 : VW - 12;
    if (side) panel(jx, jy, jw, mh + 4, UI_BG, UI_BD);
    float y = jy + (side ? 5 : 0);
    float tx = jx + 5;
    int ww = (int)jw - 10;
    text(TextFormat("Day %d  %s", (int)G.day + 1, clock_text()), tx, y, 10, UI_DIM); y += 12;
    text(fit_line(region_name(P.pos), ww), tx, y, 10, UI_TXT); y += 14;
    if (!side) return;
    text("BOUNTY HUNTER", tx, y, 10, UI_GOLD); y += 11;
    y += text_wrap(TextFormat("%s  $%d", law_rank(), G.lawEarned), tx, y, ww, 10, UI_TXT, true) - 1;
    if (worldCountry) { }   // Meerwood's story stays in Meerwood
    else if (G.chapter < NCHAPTER) y += text_wrap(TextFormat("Ch.%d %s", G.chapter + 1, CHAPTER_NAME[G.chapter]), tx, y, ww, 10, UI_TXT, true) - 1;
    else { text("The Vultures are finished.", tx, y, 10, rgba(160, 255, 160, 255)); y += 11; }
    // the jobs, each with a box: uncheck one and it keeps out of the way (no line on the screen, no marker on the maps)
    // everything below keeps above the honor line at the bottom: the jobs come first (those that don't fit say how
    // many more there are), then your outlaw standing, then its note and the heists if there's room left
    float bottom = jy + mh - 12;
    const char *note = notorious() ? "Notorious: gangs let you be, the law shoots on sight." : G.pardonLoot > 0 ? "Pardoned." : NULL;
    char orank[80];
    snprintf(orank, sizeof orank, "%s  $%d", outlaw_rank(), G.loot);
    float outH = 4 + 11 + text_wrap(orank, 0, 0, ww, 10, WHITE, false) - 1;
    njrow = 0;
    {
        char jb[120];
        int total = 0, shown = 0;
        float limit = bottom - outH;
        for (int i = 1; i < MAX_BOUNTY; i++) total += bounty_live(i);
        if (taxi_objective(jb, sizeof jb, NULL)) y += job_row(-2, jb, NULL, tx, y, ww);
        if (freight_objective(jb, sizeof jb, NULL)) y += job_row(-3, jb, NULL, tx, y, ww);
        if (G.chapter < NCHAPTER && !worldCountry) y += job_row(0, objective_line(0), NULL, tx, y, ww);
        for (int i = 1; i < MAX_BOUNTY; i++) {
            Bounty *b = &bounties[i];
            if (!bounty_live(i)) continue;
            // a row needs its own height and room for the "more" line under it
            if (y + 25 + 11 > limit) break;
            y += job_row(i, TextFormat("$%d %s", b->reward, b->name), b->state == BS_ACTIVE ? pois[b->poi].name : "Deliver to a sheriff", tx, y, ww);
            shown++;
        }
        if (shown < total) { text(fit_line(TextFormat("+%d more job%s", total - shown, total - shown > 1 ? "s" : ""), ww), tx, y, 10, UI_DIM); y += 11; }
        else if (njrow && y + 11 <= limit) { text(fit_line("Click a box to hide", ww), tx, y, 10, rgba(150, 132, 120, 255)); y += 11; }
    }
    y += 4;
    text("OUTLAW", tx, y, 10, rgba(255, 120, 100, 255)); y += 11;
    y += text_wrap(orank, tx, y, ww, 10, UI_TXT, true) - 1;
    if (note && y + text_wrap(note, 0, 0, ww, 10, WHITE, false) <= bottom) y += text_wrap(note, tx, y, ww, 10, notorious() ? rgba(255, 150, 120, 255) : UI_DIM, true);
    for (int i = 0; i < NHEIST && y + 11 <= bottom && !worldCountry; i++) {   // Meerwood's banks: up here there's nothing on the list yet
        text(fit_line(TextFormat("%s %s", G.heistDone[i] ? "[x]" : "[ ]", HEIST_NAME[i]), ww), tx, y, 10, G.heistDone[i] ? rgba(160, 255, 160, 255) : UI_DIM); y += 11;
    }
    const char *hn = G.honor >= 60 ? "Honor: Legend" : G.honor >= 25 ? "Honor: Respected" : G.honor > -25 ? "Honor: Drifter" : G.honor > -60 ? "Honor: Feared" : "Honor: Notorious";
    text(hn, tx, jy + mh - 9, 10, G.honor >= 25 ? rgba(160, 255, 160, 255) : G.honor > -25 ? UI_DIM : rgba(255, 120, 100, 255));
    {
        // the controls along the bottom, as many as fit under the map
        const char *part[5] = {mapline_hover() >= 0 ? "[X] Rub out line" : "[Right-drag] Draw", "[Wheel] Zoom", "[Drag] Pan", bmFollow ? "" : "[Space] Back to you", "[M] Close"};
        char hb[160] = "";
        for (int k = 0; k < 5; k++) {
            if (!part[k][0]) continue;
            char tb[160];
            snprintf(tb, sizeof tb, "%s%s%s", hb, hb[0] ? "  " : "", part[k]);
            if (text_w(tb, 10) > mw) continue;
            snprintf(hb, sizeof hb, "%s", tb);
        }
        text_c(hb, mx + mw / 2, my + mh + 6, 10, mapline_hover() >= 0 ? rgba(255, 150, 130, 255) : UI_DIM);
    }
#undef TXX
#undef TYY
}

void ui_hud(void) {
    if (G.state != ST_PLAY || G.ui == UI_MAP) return;
    bool mounted = P.horse >= 0;
    if (G.duel) {
        int bh = VH / 6;
        DrawRectangle(0, 0, VW, bh, rgba(10, 6, 10, 255));
        DrawRectangle(0, VH - bh, VW, bh, rgba(10, 6, 10, 255));
        Actor *a = &act[G.duelFoe];
        Vector2 fa = ui_at((Vector2){a->pos.x, a->pos.y - 7});
        int ax = (int)fa.x, ay = (int)fa.y;
        if (G.duel == 1) {
            text_csh(G.duelT < 1.2f ? "HIGH NOON" : "STEADY...", VW / 2.f, bh / 2.f - 9, 20, UI_TXT);
            // where to rest your aim while you wait
            DrawCircleLines(ax, ay, 17, rgba(255, 236, 200, 90));
            text_c(TextFormat("Put your cursor on %s, but DON'T click until the bell rings", act[G.duelFoe].type == AT_ROSA ? "her" : "him"), VW / 2.f, VH - bh / 2.f - 5, 10, UI_TXT);
        } else if (G.duel == 2) {
            Color fl = ((int)(gtime * 16) & 1) ? rgba(255, 80, 60, 255) : UI_GOLD;
            text_csh("DRAW!", VW / 2.f, bh / 2.f - 9, 20, fl);
            text_csh("DRAW!", (float)ax, (float)ay - 34, 20, fl);
            float r = 22 * (1 - G.duelT / G.duelFoeT) + 17;
            DrawCircleLines(ax, ay, r, rgba(255, 80, 60, 255));
            DrawCircleLines(ax, ay, 17, rgba(255, 236, 150, 255));
            bool her = act[G.duelFoe].type == AT_ROSA;
            text_c(G.duelMissT > 0 ? (her ? "Missed! Click right on her!" : "Missed! Click right on him!") : her ? "NOW! Click her!" : "NOW! Click him!", VW / 2.f, VH - bh / 2.f - 5, 10, UI_GOLD);
        } else if (G.duel == 4) text_csh("DEAD CENTER", VW / 2.f, bh / 2.f - 9, 20, UI_GOLD);
        else text_c("He was faster. Again...", VW / 2.f, VH - bh / 2.f - 5, 10, UI_DIM);
        return;
    }
    if (P.deadeye) {
        DrawRectangle(0, 0, VW, VH, rgba(255, 190, 110, 26));
        for (int i = 0; i < 5; i++) DrawRectangleLines(i, i, VW - i * 2, VH - i * 2, rgba(255, 170, 70, 90 - i * 16));
    }
    // armour, when there is any, sits over the health it is saving
    bool arm = P.armor && P.armorHp > 0;
    float oy = arm ? 12 : 0;
    panel(4, 4, 92, 40 + oy, UI_BG, UI_BD);
    if (arm) stat_bar(8, 8, 5, P.armorHp, ARMORS[P.armor].hp, P.armorFlash > 0 ? WHITE : rgba(150, 172, 210, 255), true);
    stat_bar(8, 8 + oy, 0, P.hp, P.hpMax, rgba(230, 60, 70, 255), true);
    stat_bar(8, 20 + oy, 1, P.eye, P.eyeMax, rgba(255, 176, 48, 255), false);
    stat_bar(8, 32 + oy, 2, P.stam < 0 ? 0 : P.stam, 100, rgba(110, 208, 112, 255), false);
    // money and law
    bool wanted = G.heat > 0 || G.bounty >= 1;
    // how the law sees you right now
    const char *ls; Color lc;
    if (G.heat > 0) { ls = "HUNTED"; lc = rgba(255, 90, 70, 255); }
    else if (masked_safe() && (G.bounty >= 1 || notorious())) { ls = "UNRECOGNIZED"; lc = rgba(150, 180, 230, 255); }
    else if (notorious()) { ls = "NOTORIOUS"; lc = rgba(240, 96, 60, 255); }
    else if (G.bounty >= 1) { ls = "WANTED"; lc = rgba(255, 160, 80, 255); }
    else if (G.honor <= -30) { ls = "UNFRIENDLY"; lc = rgba(232, 200, 90, 255); }
    else if (G.honor >= 35) { ls = "RESPECTED"; lc = rgba(140, 232, 140, 255); }
    else { ls = "NEUTRAL"; lc = rgba(206, 200, 190, 255); }
    int lawX = 8 + text_w("LAW", 10) + 6;
    float pw = fmaxf(92, lawX + text_w(ls, 10) + 6 - 4);
    if (P.tonics > 0) pw = fmaxf(pw, 71 + text_w(TextFormat("%d", P.tonics), 10) + 6 - 4);
    if (G.bounty >= 1) pw = fmaxf(pw, 56 + text_w(TextFormat("$%d", (int)G.bounty), 10) + 6 - 4);
    pw = fmaxf(pw, 18 + text_w(TextFormat("%d", P.money), 10) + 40);
    panel(4, 47 + oy, pw, wanted ? 43 : 29, UI_BG, G.heat > 0 ? rgba(230, 70, 60, 255) : UI_BD);
    spr_ui(SP_ICON + 3, 8, 51 + oy, WHITE);
    text(TextFormat("%d", P.money), 18, 50 + oy, 10, rgba(140, 240, 140, 255));
    if (P.tonics > 0) { float tx = fmaxf(62, 18 + text_w(TextFormat("%d", P.money), 10) + 8); spr_ui(SP_PICK + PK_TONIC - 1, tx, 50 + oy, WHITE); text(TextFormat("%d", P.tonics), tx + 9, 50 + oy, 10, UI_TXT); }
    if (wanted) {
        for (int i = 0; i < 5; i++) spr_ui(SP_WSTAR + (i < G.heat ? (((int)(gtime * 4) & 1) && G.seenT < 1 ? 2 : 0) : 1), 7 + i * 9, 63 + oy, WHITE);
        if (G.bounty >= 1) text(TextFormat("$%d", (int)G.bounty), 56, 63 + oy, 10, rgba(255, 110, 90, 255));
    }
    {
        float ly = (wanted ? 76 : 62) + oy;
        text("LAW", 8, ly, 10, UI_DIM);
        text(ls, (float)lawX, ly, 10, lc);
    }
    if (P.masked) text(hooded() ? (WEAR[P.wear[WR_MASK]].a == MK_GAS ? "GAS MASK" : "HOODED") : masked_safe() ? "MASKED" : "MASKED - SEEN", 8, (wanted ? 93 : 79) + oy, 10, rgba(255, 120, 100, 255));
    if (surrendering()) text_csh("HANDS UP - THE LAW IS COMING", VW / 2.f, 26, 10, rgba(255, 230, 160, 255));
    { const char *gh = gold_hud(); if (gh) text_csh(gh, VW / 2.f, surrendering() ? 38 : 26, 10, rgba(255, 214, 80, 255)); }
    { const char *dh = train_drive_hud(); if (dh) text_csh(dh, VW / 2.f, VH - 46.f, 10, rgba(255, 230, 190, 255)); }
    if (G.heat > 0 && G.seenT > 2) {
        float esc = law_escape_time();
        bar(VW / 2.f - 40, 6, 80, 6, 1 - G.seenT / esc, rgba(230, 70, 60, 255), rgba(54, 40, 44, 255));
        text_csh("LOSING THEM", VW / 2.f, 14, 10, rgba(255, 190, 170, 255));
    }
    // minimap, clock
    int ms = 60;
    minimap_draw(VW - ms - 6.f, 6, ms);
    panel(VW - ms - 8.f, ms + 10.f, ms + 4.f, 15, UI_BG, UI_BD);
    bool night = G.clock < 6 || G.clock > 19;
    float wa = weather_amount();
    if (wa > 0.12f) {   // a little cloud, with snow or rain coming out of it
        float ix = VW - ms - 5.f, iy = ms + 12.f;
        Color cl = weather_storm() > 0.5f ? rgba(150, 156, 176, 255) : rgba(210, 216, 230, 255);
        DrawRectangle((int)ix + 1, (int)iy + 2, 9, 3, cl); DrawRectangle((int)ix + 3, (int)iy, 4, 2, cl);
        Color dc = weather_snow() ? WHITE : rgba(120, 180, 255, 255);
        for (int k = 0; k < 3; k++) DrawRectangle((int)ix + 2 + k * 3, (int)iy + 6 + (int)(fmodf(gtime * 4 + k * 0.7f, 1.f) * 3), 1, weather_snow() ? 1 : 2, dc);
    } else spr_ui(SP_SKY + (night ? 1 : 0), VW - ms - 5.f, ms + 12.f, WHITE);
    text(clock_text(), VW - ms + 6.f, ms + 13.f, 10, UI_TXT);
    {
        // key reminders under the clock
        float kx = VW - ms - 8.f, ky = ms + 27.f;
        panel(kx, ky, ms + 4.f, 13, UI_BG, UI_BD);
        text_c("[M] Map", kx + (ms + 4) / 2.f, ky + 2, 10, UI_TXT);
        ky += 15;
        bool full = inv_used() >= inv_cap();
        panel(kx, ky, ms + 4.f, 13, UI_BG, full ? rgba(230, 110, 90, 255) : UI_BD);
        text_c(full ? "[I] Full" : "[I] Pack", kx + (ms + 4) / 2.f, ky + 2, 10, full ? rgba(255, 150, 130, 255) : UI_TXT);
        bool canCall = P.horse < 0 && P.veh < 0 && !P.inside && P.myHorse >= 0 && horses[P.myHorse].on && vdist(horses[P.myHorse].pos, P.pos) > 70;
        if (canCall) {
            bool coming = horses[P.myHorse].callT > 0;
            panel(kx, ky + 15, ms + 4.f, 13, UI_BG, coming ? rgba(120, 220, 120, 255) : UI_BD);
            text_c(coming ? "Coming..." : "[H] Horse", kx + (ms + 4) / 2.f, ky + 17, 10, coming ? rgba(160, 255, 160, 255) : UI_TXT);
        }
    }
    // weapon
    int w = cur_wpn();
    if (P.veh >= 0 && veh[P.veh].kind == VK_WAR) w = WP_GATLING;
    const WeaponDef *d = &WDEF[w];
    float wx = VW - 110, wy = VH - 38;
    panel(wx, wy, 106, 34, UI_BG, UI_BD);
    const SprRect *s = &SPR[WSPR[d->ws]];
    float sc = s->w <= 24 ? 2.f : 1.f;
    spr_ui_scaled(WSPR[d->ws], wx + 28 - s->w * sc / 2, wy + 11 - s->h * sc / 2, sc, WHITE);
    text(P.holster && w != WP_GATLING ? "Holstered  [X]" : d->name, wx + 4, wy + 23, 10, P.holster && w != WP_GATLING ? UI_DIM : UI_TXT);
    char ab[24];
    if (d->ammo != AM_NONE && w != WP_GATLING) {
        spr_ui(SP_AMMOI + d->ammo, wx + 58, wy + 4, WHITE);
        // the loaded count big and the spare count small after it; a long belt and a big stock both have to
        // fit inside the panel, so the loaded count drops to small type when they wouldn't
        char rb[16];
        snprintf(ab, sizeof ab, "%d", P.mag[w]);
        if (P.ammo[d->ammo] > 9999) snprintf(rb, sizeof rb, "/9999+"); else snprintf(rb, sizeof rb, "/%d", P.ammo[d->ammo]);
        int rw = tiny_w(rb, 1), right = (int)wx + 104;
        int msc = 66 + tiny_w(ab, 2) + 2 + rw <= 104 ? 2 : 1;
        int mwid = tiny_w(ab, msc);
        tiny_num(ab, (int)wx + 66, (int)wy + (msc == 2 ? 4 : 8), P.mag[w] == 0 ? rgba(255, 110, 90, 255) : UI_GOLD, msc);
        int rx = (int)wx + 68 + mwid;
        if (rx + rw > right) rx = right - rw;
        tiny_num(rb, rx, (int)wy + 9, UI_DIM, 1);
        for (int i = 0; i < d->mag && i < 12; i++) DrawRectangle((int)wx + 58 + i * 3, (int)wy + 17, 2, 3, i < P.mag[w] ? UI_GOLD : rgba(70, 56, 50, 255));
    } else if (w == WP_DYNAMITE || w == WP_KNIFE) {
        snprintf(ab, sizeof ab, "%d", w == WP_DYNAMITE ? P.dynamite : P.knives);
        tiny_num(ab, (int)wx + 66, (int)wy + 5, UI_GOLD, 2);
    } else if (w == WP_GATLING) {
        // no ammunition to count: the barrels' heat instead
        bool hot = P.gover, blink = hot && ((int)(gtime * 6) & 1);
        Color c = hot ? (blink ? rgba(255, 90, 70, 255) : rgba(200, 60, 50, 255)) : P.gheat > 0.7f ? rgba(255, 150, 60, 255) : rgba(230, 200, 110, 255);
        text(hot ? "HOT!" : "HEAT", wx + 58, wy + 3, 10, c);
        bar(wx + 58, wy + 15, 44, 5, P.gheat, c, rgba(54, 40, 44, 255));
    }
    if (P.reloadT > 0) { bar(wx + 2, wy - 6, 102, 5, 1 - P.reloadT / d->reload, UI_GOLD, rgba(54, 40, 44, 255)); }
    for (int i = 0; i < 5; i++) {
        bool have = i == 0 || i == 4 || (i == 1 && P.slot[1] >= 0) || (i == 2 && P.dynamite > 0) || (i == 3 && P.knives > 0);
        Color c = i == P.wcur ? UI_GOLD : have ? rgba(150, 130, 110, 255) : rgba(98, 84, 76, 255);
        char nb[2] = {(char)('1' + i), 0};
        tiny_num(nb, (int)wx + 4 + i * 8, (int)wy - 15, c, 1);
    }
    // your mount's health sits on its own row above the slot numbers
    if (mounted) { Horse *h = &horses[P.horse]; bar(wx, wy - 25, 40, 5, h->hp / h->hpMax, rgba(200, 120, 90, 255), rgba(54, 40, 44, 255)); }
    if (P.veh >= 0) { Vehicle *v = &veh[P.veh]; bar(wx, wy - 26, 60, 6, v->hp / v->hpMax, rgba(150, 170, 200, 255), rgba(54, 40, 44, 255)); }
    if (G.ui == UI_NONE) ui_update_bar(4, VH - 58, 150, true);
    // objective
    const char *ob = objective_text();
    Vector2 o;
    if (ob[0] && G.ui == UI_NONE) {
        bool has = objective_pos(&o);
        const char *line = has ? TextFormat("%s  (%d yd)", ob, (int)(vdist(o, P.pos) / 8)) : ob;
        int tw = text_w(line, 10), room = VW - 124;
        if (tw > room) { line = ob; tw = text_w(line, 10); }
        int lh = 12;
        if (tw > room) lh = text_wrap_ex(line, 0, 0, room, 10, WHITE, false, &tw, false);
        DrawRectangle(4, VH - 5 - lh, tw + 16, lh + 1, rgba(20, 14, 18, 170));
        spr_ui(SP_MINI + MI_TARGET, 6, VH - 14, WHITE);
        text_wrap(line, 15, VH - 3 - lh, room, 10, rgba(244, 226, 200, 240), true);
        if (has && !on_screen(o, -20)) {
            float a = angle_to(P.pos, o);
            float ex = VW / 2.f + cosf(a) * (VW / 2.f - 26), ey = VH / 2.f + sinf(a) * (VH / 2.f - 26);
            // keep it off the panels in the corners
            if (ex > VW - 78 && ey < 138) ex = VW - 78;
            if (ex < 104 && ey < 94) ex = 104;
            if (ex > VW - 118 && ey > VH - 46) ey = VH - 46;
            Vector2 t0 = {ex + cosf(a) * 6, ey + sinf(a) * 6}, t1 = {ex + cosf(a + 2.5f) * 5, ey + sinf(a + 2.5f) * 5}, t2 = {ex + cosf(a - 2.5f) * 5, ey + sinf(a - 2.5f) * 5};
            DrawTriangle(t0, t2, t1, rgba(255, 90, 70, 230));
            DrawTriangleLines(t0, t1, t2, rgba(20, 12, 28, 255));
        }
    }
    const char *pr = interact_prompt();
    if (pr[0] && !ui_blocking()) {
        int tw = text_w(pr, 10);
        Vector2 pp = ui_at(P.pos);
        float x = pp.x - tw / 2.f, y = pp.y + 8;
        DrawRectangle((int)x - 3, (int)y - 1, tw + 6, 12, rgba(20, 14, 18, 190));
        text(pr, x, y, 10, UI_GOLD);
    }
    if (P.holdupTgt >= 0) {
        Actor *a = &act[P.holdupTgt];
        float need = a->role != RO_NONE ? 2.4f : 1.2f;
        Vector2 hp = ui_at((Vector2){a->pos.x, a->pos.y - 30});
        bar(hp.x - 12, hp.y, 24, 5, P.holdupT / need, UI_GOLD, rgba(54, 40, 44, 255));
    }
    if (P.hp <= P.hpMax * 0.25f && !P.dead) {
        float p = 0.35f + 0.25f * sinf(gtime * 5);
        for (int i = 0; i < 6; i++) DrawRectangleLines(i, i, VW - i * 2, VH - i * 2, rgba(200, 20, 30, (int)(p * 255 * (6 - i) / 12)));
    }
    if (G.curTown >= 0 && towns[G.curTown].alarmT > 0 && ((int)(gtime * 2) & 1)) text_csh("ALARM", VW / 2.f, 24, 10, rgba(255, 110, 90, 255));
}

void ui_overlay(void) {
    float dt = frameDt;
    if (G.flashT > 0) DrawRectangle(0, 0, VW, VH, cfade(G.flashCol, G.flashT / 0.12f));
    if (G.state == ST_PLAY && G.ui != UI_MAP) {
        if (G.bannerT > 0) G.bannerT -= dt;
        if (G.bannerT > 0 && G.ui == UI_NONE && !G.paused && !G.duel && !G.devOpen) {
            float a = fminf(1, fminf(G.bannerT * 2, (3.2f - G.bannerT) * 4));
            int by = VH * 34 / 100;
            // a title too wide for the screen comes down a size; the line under it wraps
            int ts = text_w(G.banner, 20) <= VW - 16 ? 20 : 10;
            int sw = (int)fminf(VW - 24, 380), sh = G.banner2[0] ? text_wrap(G.banner2, 0, 0, sw, 10, WHITE, false) : 0;
            DrawRectangle(0, by - 5, VW, (ts == 20 ? 24 : 14) + sh + 7, rgba(14, 9, 12, (int)(96 * a)));
            text_csh(G.banner, VW / 2.f, (float)by, ts, cfade(UI_GOLD, a));
            if (sh) {
                text_wrap_ex(G.banner2, VW / 2.f + 1, by + (ts == 20 ? 24.f : 14.f) + 1, sw, 10, cfade(rgba(20, 12, 28, 255), a), true, NULL, true);
                text_wrap_ex(G.banner2, VW / 2.f, by + (ts == 20 ? 24.f : 14.f), sw, 10, cfade(UI_TXT, a), true, NULL, true);
            }
        }
        if (G.msgT > 0 && !G.paused && !G.devOpen) {
            G.msgT -= dt;
            float a = fminf(1, G.msgT * 2);
            // long messages wrap onto more rows, growing upward, instead of running off the sides
            int w = 0, mw = (int)fminf(VW - 24, 400);
            int h = text_wrap_ex(G.msg, 0, 0, mw, 10, WHITE, false, &w, false);
            int my = G.ui == UI_SHOP ? 0 : G.ui == UI_BOARD ? VH - 30 : G.ui == UI_DIALOG ? VH - 92 : VH - 62;
            if (G.ui != UI_SHOP) my -= h - 12;
            DrawRectangle(VW / 2 - w / 2 - 5, my, w + 10, h + 2, rgba(20, 14, 18, (int)(G.ui == UI_NONE ? 190 * a : 255 * a)));
            text_wrap_ex(G.msg, VW / 2.f, my + 2.f, mw, 10, cfade(UI_TXT, a), true, NULL, true);
        }
        if (G.hintT > 0 && G.ui == UI_NONE && !G.paused && !G.duel) {
            G.hintT -= dt;
            float a = fminf(1, G.hintT);
            int w = (int)fminf(250, VW - 220);
            int h = text_wrap(G.hint, 0, 0, w - 12, 10, WHITE, false);
            float x = VW / 2.f - w / 2.f, y = 30;
            panel(x, y, (float)w, h + 8.f, rgba(30, 22, 26, (int)(215 * a)), cfade(UI_GOLD, a));
            text_wrap(G.hint, x + 6, y + 4, w - 12, 10, cfade(UI_TXT, a), true);
        }
    }
    if (G.fade > 0.01f) DrawRectangle(0, 0, VW, VH, rgba(10, 6, 10, (int)(255 * G.fade)));
}

void ui_cursor(void) {
    bool menu = G.state != ST_PLAY || G.paused || (G.ui != UI_NONE && G.ui != UI_DIALOG) || G.devOpen;
    spr_ui(SP_CURSOR + (menu ? 1 : 0), mouseV.x - (menu ? 0 : 5), mouseV.y - (menu ? 0 : 5), WHITE);
}

static const char *SETN[NSETTINGS] = {"Music", "Sound", "Screen shake", "Fullscreen", "Auto reload", "Blind spots"};
void ui_settings_draw(float x, float y, int sel) {
    for (int i = 0; i < NSETTINGS; i++) {
        Color c = i == sel ? UI_GOLD : UI_TXT;
        text_sh(SETN[i], x, y + i * 16, 10, c);
        if (i < 2) {
            float v = i == 0 ? SV.volMusic : SV.volSfx;
            bar(x + 100, y + i * 16, 80, 9, v, rgba(230, 170, 70, 255), rgba(54, 40, 44, 255));
        } else {
            int v = i == 2 ? SV.shake : i == 3 ? SV.fullscreen : i == 4 ? SV.autoReload : SV.blind;
            text_sh(v ? "ON" : "OFF", x + 100, y + i * 16, 10, v ? rgba(160, 255, 160, 255) : UI_DIM);
        }
    }
    text_sh("Back", x, y + NSETTINGS * 16 + 4, 10, sel == NSETTINGS ? UI_GOLD : UI_TXT);
}

int ui_settings_input(float x, float y, int sel) {
    int n = NSETTINGS + 1;
    static bool drag;
    if (kpress(KEY_W) || kpress(KEY_UP)) sel = (sel + n - 1) % n;
    if (kpress(KEY_S) || kpress(KEY_DOWN)) sel = (sel + 1) % n;
    int dir = (kpress(KEY_D) || kpress(KEY_RIGHT)) - (kpress(KEY_A) || kpress(KEY_LEFT));
    bool ok = kpress(KEY_ENTER) || kpress(KEY_SPACE), click = mpress(MOUSE_BUTTON_LEFT);
    bool moved = GetMouseDelta().x != 0 || GetMouseDelta().y != 0;
    for (int i = 0; i < n; i++) {
        if (!hover(x - 4, y + i * 16 + (i == NSETTINGS ? 4 : 0) - 3, 200, 15)) continue;
        if (moved || click) sel = i;
        if (i < 2) {
            if (mdown(MOUSE_BUTTON_LEFT) && mouseV.x >= x + 94) {
                float *v = i == 0 ? &SV.volMusic : &SV.volSfx;
                *v = clampf((mouseV.x - (x + 100)) / 80, 0, 1);
                drag = true;
            }
        } else if (click) ok = true;
    }
    if (drag && !mdown(MOUSE_BUTTON_LEFT)) { drag = false; settings_write(); sfx(SFX_menu_move, 0.5f, 1); }
    if (sel < 2 && dir) {
        float *v = sel == 0 ? &SV.volMusic : &SV.volSfx;
        *v = clampf(*v + dir * 0.1f, 0, 1);
        sfx(SFX_menu_move, 0.5f, 1);
        settings_write();
    } else if (sel >= 2 && sel < NSETTINGS && (dir || ok)) {
        int *v = sel == 2 ? &SV.shake : sel == 3 ? &SV.fullscreen : sel == 4 ? &SV.autoReload : &SV.blind;
        *v = !*v;
        settings_apply();
        settings_write();
        sfx(SFX_menu_sel, 0.5f, 1);
    } else if (sel == NSETTINGS && ok) return -1;
    return sel;
}

static float mesa_h(float x, unsigned seed) {
    float h = 0;
    int xi = (int)floorf(x);
    float f = x - xi;
    unsigned a = (unsigned)(xi * 7919u + seed * 104729u), b = (unsigned)((xi + 1) * 7919u + seed * 104729u);
    a = (a ^ (a >> 13)) * 1274126177u; b = (b ^ (b >> 13)) * 1274126177u;
    float ha = ((a >> 8) & 255) / 255.f, hb = ((b >> 8) & 255) / 255.f;
    h = ha > 0.55f ? 1 : ha * 0.3f;
    float h2 = hb > 0.55f ? 1 : hb * 0.3f;
    return f < 0.85f ? h : h + (h2 - h) * (f - 0.85f) / 0.15f;
}

// who wrote what you are hearing
static float credScroll, credHold;
static void ui_credits(float dt) {
    float px = 12, py = 8, pw = VW - 24, ph = VH - 16;
    panel(px, py, pw, ph, UI_BG, UI_BD);
    text_sh("MUSIC", px + 10, py + 7, 20, UI_GOLD);
    text_sh("[Esc] back", px + pw - 10 - text_w("[Esc] back", 10), py + 12, 10, UI_GOLD);
    int hh = text_wrap("All free to share - cut and levelled for the game.", px + 10, py + 30, (int)pw - 20, 10, UI_DIM, true);
    static const char *FOOT = "CC BY 4.0 and 3.0: creativecommons.org/licenses/by\nFull credits: github.com/binjin-maker/contry";
    int fh = text_wrap(FOOT, px + 10, 0, (int)pw - 20, 10, UI_DIM, false);
    text_wrap(FOOT, px + 10, py + ph - 6 - fh, (int)pw - 20, 10, UI_DIM, true);
    static const char *XT[][3] = {{"Horse Gallop Loop (sound)", "AntumDeluge, from Alan McKinney's recordings", "CC BY 3.0"}};
    int nm = music_track_count(), n = nm + (int)(sizeof XT / sizeof XT[0]);
    float rowH = 11, ly = py + 34 + hh, lh = ph - 34 - hh - fh - 14;
    float maxSc = fmaxf(0, n * rowH - lh);
    float mv = (kdown(KEY_S) || kdown(KEY_DOWN) ? 110.f : 0) - (kdown(KEY_W) || kdown(KEY_UP) ? 110.f : 0);
    float wh = GetMouseWheelMove();
    if (mv != 0 || wh != 0) credHold = 4;
    credHold -= dt;
    credScroll = clampf(credScroll + mv * dt - wh * 24 + (credHold <= 0 ? 7 * dt : 0), 0, maxSc);
    const char *nowT = music_now(NULL);
    for (int i = 0; i < n; i++) {
        float y = ly + i * rowH - credScroll;
        if (y < ly - 1 || y > ly + lh - rowH + 1) continue;
        float a = clampf(fminf(y - (ly - 1), ly + lh - rowH + 1 - y) / 6.f, 0, 1);
        const char *t, *ar, *lic;
        if (i < nm) music_track_info(i, &t, &ar, &lic);
        else { t = XT[i - nm][0]; ar = XT[i - nm][1]; lic = XT[i - nm][2]; }
        text(t, px + 12, y, 10, cfade(nowT == t ? UI_GOLD : UI_TXT, a));
        text(TextFormat("- %s", ar), px + 12 + text_w(t, 10) + 6, y, 10, cfade(UI_DIM, a));
        text(lic, px + pw - 14 - text_w(lic, 10), y, 10, cfade(UI_DIM, a));
    }
    if (maxSc > 0) {
        float bh = lh * lh / (n * rowH), by = ly + (lh - bh) * credScroll / maxSc;
        DrawRectangle((int)(px + pw - 6), (int)by, 2, (int)bh, cfade(UI_BD, 0.9f));
    }
    bool back = kpress(KEY_ESCAPE) || kpress(KEY_ENTER) || kpress(KEY_SPACE) || (mpress(MOUSE_BUTTON_LEFT) && hover(px + pw - 90, py + 6, 86, 20));
    if (back && G.fade < 0.5f) { G.menuPage = 0; G.menuSel = 0; sfx(SFX_menu_move, 0.4f, 1); }
}

static int slotMode, pendSlot;   // the slot screen: 0 picks a slot for a new game, 1 one to load
// the sunset over the mesas behind the title, with a rider going by on the skyline
static void title_scene(float dt, bool rider) {
    G.titleT += dt;
    static const Color SKY[7] = {{44, 30, 66, 255}, {88, 44, 84, 255}, {150, 62, 84, 255}, {212, 92, 70, 255}, {240, 136, 70, 255}, {250, 184, 96, 255}, {255, 222, 150, 255}};
    int hz = VH * 62 / 100;
    for (int i = 0; i < 7; i++) DrawRectangle(0, hz * i / 7, VW, hz / 7 + 2, SKY[i]);
    for (int i = 0; i < 6; i++) for (int x = (i & 1) * 2; x < VW; x += 4) DrawRectangle(x, hz * (i + 1) / 7 - 1, 2, 1, SKY[i + 1]);
    float sunx = VW * 0.68f, suny = hz - 14.f;
    DrawCircle((int)sunx, (int)suny, 30, rgba(255, 236, 170, 60));
    DrawCircle((int)sunx, (int)suny, 22, rgba(255, 240, 190, 255));
    for (int layer = 0; layer < 2; layer++) {
        Color c = layer ? rgba(74, 34, 52, 255) : rgba(128, 56, 66, 255);
        float sc = layer ? 34.f : 52.f, off = G.titleT * (layer ? 5.f : 2.f);
        for (int x = 0; x < VW; x++) {
            float h = mesa_h((x + off) / sc, 11 + layer * 7) * (layer ? 30 : 46) + 4;
            DrawRectangle(x, hz - (int)h + layer * 6, 1, (int)h + 4, c);
        }
    }
    DrawRectangle(0, hz + 6, VW, VH - hz, rgba(52, 26, 40, 255));
    DrawRectangle(0, hz + 6, VW, 2, rgba(110, 50, 56, 255));
    for (int i = 0; i < 7 && rider; i++) {
        float x = fmodf(i * 97.f - G.titleT * 14 + 4000, VW + 60.f) - 30;
        float y = hz + 16 + (i * 37 % 50);
        spr_ui(PROPDEF[i % 3 == 0 ? PR_CACTUS1 : i % 3 == 1 ? PR_CACTUS2 : PR_ROCK1].spr, x, y - 20, rgba(30, 14, 26, 255));
    }
    if (!rider) return;
    float rx = fmodf(G.titleT * 46, VW + 120.f) - 60;
    int fr = 1 + ((int)(G.titleT * 11)) % 4;
    spr_ui(HORSESPR[HC_BLACK] + 5 + fr, rx, hz - 8.f, rgba(26, 12, 22, 255));
    const SprRect *ps = &SPR[SP_C_PLAYER];
    DrawTexturePro(atlas, (Rectangle){ps->x, ps->y, ps->w, 13}, (Rectangle){rx + 6, hz - 16.f, 16, 13}, (Vector2){0, 0}, 0, rgba(26, 12, 22, 255));
}

static const char *LOAD_TIPS[] = {
    "Hold SHIFT to gallop. H whistles for your horse.",
    "M opens the map and journal. Hold the right mouse button on the map to draw a line, and press X over one to rub it out.",
    "Untick a job in the journal to hide its marker until you want it back.",
    "Your lasso takes a bounty alive. Get close and hold E to hogtie them.",
    "Press E next to anyone to talk. Folks know where things are, and who is hiding where.",
    "Wanted? Get out of the law's sight to lose them. The price on your head stays until you pay it off.",
    "Lawmen on you? Holster your gun with X, get down and stand still to give yourself up.",
    "Gold bars sell at the Trading Post in Perdition.",
    "Buckshot and dynamite ruin a hide. A pistol, a rifle or throwing knives leave a clean pelt.",
    "A satchel or backpack from a general store carries more.",
    "Armor takes the hits before you do. An armorer can mend it while it still holds together.",
    "Motors fly on roads and salt, and crawl through sand.",
    "Riding the gold train is no crime, and her guards are glad of a hand when the raiders come.",
    "Right mouse is Dead Eye: the world slows down while you line up your shots.",
    "Somebody waving you down? Pull up next to them and press E. They pay when you get them there.",
    "A cart hitches to your horse or your motor. It hauls tied men and goods.",
};

static const char *LOAD_TIPS_OV[] = {
    "Ice is slippery: horses slide on it, motors skid, and so do your boots.",
    "Deep snow bogs down an ordinary motor. Keep it moving, or buy a snowmobile or a snow buggy.",
    "A dog sled runs over snow and ice where a horse flounders.",
    "Winter coats, goggles and winter rifles are sold only in Overland's own towns.",
    "The tunnel in the mountains south of Tamarack takes you back to Meerwood.",
    "Snow slows everyone down. The trodden roads are quickest.",
    "Press E next to anyone to talk. Folks know where things are, and who is hiding where.",
    "Your lasso takes a bounty alive. Get close and hold E to hogtie them.",
};

// Overland's sky: a long winter dusk, the northern lights over snowy peaks, and snow coming down
static void title_scene_ov(float dt) {
    G.titleT += dt;
    static const Color SKY[7] = {{14, 18, 42, 255}, {22, 30, 64, 255}, {30, 46, 86, 255}, {44, 70, 110, 255}, {70, 104, 140, 255}, {120, 150, 182, 255}, {186, 206, 226, 255}};
    int hz = VH * 62 / 100;
    for (int i = 0; i < 7; i++) DrawRectangle(0, hz * i / 7, VW, hz / 7 + 2, SKY[i]);
    for (int i = 0; i < 6; i++) for (int x = (i & 1) * 2; x < VW; x += 4) DrawRectangle(x, hz * (i + 1) / 7 - 1, 2, 1, SKY[i + 1]);
    // the northern lights: two curtains rippling across the top of the sky
    for (int band = 0; band < 2; band++)
        for (int x = 0; x < VW; x += 2) {
            float w = sinf(x / 38.f + G.titleT * (0.4f + band * 0.25f) + band * 2) * 10 + sinf(x / 13.f - G.titleT * 0.7f) * 3;
            int y = 18 + band * 22 + (int)w, h = 10 + (int)(6 * sinf(x / 21.f + G.titleT + band));
            Color c = band ? rgba(120, 90, 200, 70) : rgba(80, 230, 170, 80);
            DrawRectangle(x, y, 2, h, c);
            DrawRectangle(x, y + h, 2, h / 2, cfade(c, 0.5f));
        }
    for (int layer = 0; layer < 2; layer++) {
        Color c = layer ? rgba(52, 66, 96, 255) : rgba(96, 112, 146, 255), cap = layer ? rgba(196, 210, 228, 255) : rgba(232, 240, 250, 255);
        float sc = layer ? 30.f : 46.f, off = G.titleT * (layer ? 5.f : 2.f);
        for (int x = 0; x < VW; x++) {
            float u = (x + off) / sc;
            float h = (fabsf(fmodf(u, 2.f) - 1) * 0.7f + mesa_h(u * 0.7f, 31 + layer * 7) * 0.5f) * (layer ? 34 : 54) + 6;
            int top = hz - (int)h + layer * 6;
            DrawRectangle(x, top, 1, (int)h + 4, c);
            DrawRectangle(x, top, 1, 3 + (int)(h * 0.18f), cap);
        }
    }
    DrawRectangle(0, hz + 6, VW, VH - hz, rgba(222, 230, 240, 255));
    DrawRectangle(0, hz + 6, VW, 2, rgba(168, 184, 208, 255));
    for (int i = 0; i < 9; i++) {
        float x = fmodf(i * 83.f - G.titleT * 14 + 4000, VW + 60.f) - 30;
        float y = hz + 12 + (i * 37 % 40);
        spr_ui(PROPDEF[i % 3 == 0 ? PR_SNOWPINE : i % 3 == 1 ? PR_SNOWSPRUCE : PR_SNOWROCK].spr, x, y - 26, rgba(60, 74, 100, 255));
    }
    // snow falling
    for (int i = 0; i < 90; i++) {
        float sp = 18 + (i % 7) * 5;
        float x = fmodf(i * 53.7f + sinf(G.titleT * 0.8f + i) * 12 + G.titleT * 9, (float)VW);
        float y = fmodf(i * 31.3f + G.titleT * sp, (float)VH);
        DrawRectangle((int)x, (int)y, 1 + (i % 5 == 0), 1 + (i % 5 == 0), rgba(240, 246, 255, 200));
    }
}

void ui_loading(float dt, float p, const char *lbl, int tip, int country) {
    if (country) title_scene_ov(dt); else title_scene(dt, false);
    const SprRect *lg = &SPR[SP_LOGO];
    spr_ui(SP_LOGO, VW / 2.f - lg->w / 2.f, 26 + sinf(G.titleT * 1.4f) * 2, WHITE);
    text_csh(country ? "Overland Country, 1899" : "Meerwood Country, 1899", VW / 2.f, 62, 10, country ? rgba(220, 236, 255, 255) : rgba(255, 226, 190, 255));
    int hz = VH * 62 / 100;
    int bw = (int)fminf(VW - 48.f, 240), bx = VW / 2 - bw / 2, by = hz + 36;
    p = clampf(p, 0, 1);
    int fw = (int)roundf(bw * p);
    DrawRectangle(bx - 2, by - 2, bw + 4, 11, rgba(20, 10, 18, 255));
    DrawRectangle(bx - 1, by - 1, bw + 2, 9, rgba(110, 50, 56, 255));
    DrawRectangle(bx, by, bw, 7, rgba(40, 20, 32, 255));
    DrawRectangle(bx, by + 5, bw, 2, rgba(30, 14, 26, 255));
    DrawRectangle(bx, by, fw, 7, rgba(232, 160, 64, 255));
    DrawRectangle(bx, by, fw, 2, rgba(255, 220, 130, 255));
    DrawRectangle(bx, by + 5, fw, 2, rgba(176, 102, 42, 255));
    for (int i = 1; i < 10; i++) DrawRectangle(bx + bw * i / 10, by + 2, 1, 3, rgba(20, 10, 18, 90));
    // a rider gallops along the bar, kicking up dust behind
    Vector2 ic = icam;
    icam = (Vector2){0, 0};
    float hx = bx + fw, hy = by - 1;
    int fr = 1 + ((int)(G.titleT * 11)) % 4;
    float bob = fr == 2 || fr == 3 ? -1 : 0;
    for (int i = 0; i < 4; i++) {
        float k = fmodf(G.titleT * 3.1f + i * 0.25f, 1.f);
        float dx = hx - 12 - k * 22, dy = hy - 2 - k * 5 - (i & 1) * 2;
        if (dx > bx - 4) DrawRectangle((int)dx, (int)dy, 2 + (int)(k * 2), 2, rgba(214, 170, 120, (int)(150 * (1 - k))));
    }
    spr_crop(SP_C_PLAYER, hx - 1, hy - 13 + bob, false, 14, WHITE);
    spr(HORSESPR[HC_PALO] + 5 + fr, hx, hy, false, WHITE);
    DrawRectangle((int)(hx - 2), (int)(hy - 13 + bob), 3, 7, rgba(27, 20, 36, 255));
    DrawRectangle((int)(hx - 1), (int)(hy - 13 + bob), 2, 6, rgba(78, 62, 92, 255));
    icam = ic;
    const char *l = lbl ? lbl : country ? "Crossing under the mountains" : "Surveying the country";
    int dots = ((int)(G.titleT * 2.5f)) % 4;
    char lb[96];
    snprintf(lb, sizeof lb, "%s%.*s", l, dots, "...");
    if (country) {   // dark letters on the snow
        text(lb, bx, by + 13, 10, rgba(36, 48, 78, 255));
        const char *pc = TextFormat("%d%%", (int)(p * 100 + 0.5f));
        text(pc, bx + bw - text_w(pc, 10), by + 13, 10, rgba(150, 96, 20, 255));
    } else {
        text_sh(lb, bx, by + 13, 10, rgba(255, 226, 190, 255));
        const char *pc = TextFormat("%d%%", (int)(p * 100 + 0.5f));
        text_sh(pc, bx + bw - text_w(pc, 10), by + 13, 10, UI_GOLD);
    }
    int nt = country ? (int)(sizeof LOAD_TIPS_OV / sizeof LOAD_TIPS_OV[0]) : (int)(sizeof LOAD_TIPS / sizeof LOAD_TIPS[0]);
    const char *t = (country ? LOAD_TIPS_OV : LOAD_TIPS)[(unsigned)tip % (unsigned)nt];
    int tw = (int)fminf(VW - 24.f, 300);
    if (country) text_wrap_ex(t, VW / 2.f, by + 30.f, tw, 10, rgba(70, 84, 112, 255), true, NULL, true);
    else {
        text_wrap_ex(t, VW / 2.f + 1, by + 31.f, tw, 10, rgba(20, 10, 18, 255), true, NULL, true);
        text_wrap_ex(t, VW / 2.f, by + 30.f, tw, 10, rgba(206, 178, 160, 255), true, NULL, true);
    }
}

// a new version coming down: how far along it is and how long it'll be, then that it's in
void ui_update_bar(float x, float y, float w, bool box) {
    int st = upd_state();
    if (st != 3 && st != 4) return;   // downloading, or ready
    double got, tot, rate;
    upd_bytes(&got, &tot, &rate);
    bool ready = st == 4;
    float f = ready ? 1.f : upd_progress();
    if (box) panel(x, y, w, 34, UI_BG, ready ? rgba(120, 220, 120, 255) : UI_BD);
    float ix = x + (box ? 5 : 0), iw = w - (box ? 10 : 0), iy = y + (box ? 3 : 0);
    Color hi = ready ? rgba(120, 220, 120, 255) : UI_GOLD;
    text_sh(ready ? TextFormat("Update v%s is in", upd_remote()) : TextFormat("Updating to v%s", upd_remote()), ix, iy, 10, hi);
    if (f >= 0) { const char *pc = TextFormat("%d%%", (int)(fminf(f, 1) * 100)); text_sh(pc, ix + iw - text_w(pc, 10), iy, 10, UI_TXT); }
    float by = iy + 12;
    DrawRectangle((int)ix - 1, (int)by - 1, (int)iw + 2, 6, UI_BD);
    DrawRectangle((int)ix, (int)by, (int)iw, 4, rgba(20, 14, 18, 255));
    if (f >= 0) DrawRectangle((int)ix, (int)by, (int)(iw * fminf(f, 1)), 4, hi);
    else {
        // no size to go by: a block sliding back and forth
        float t = fmodf(gtime * 0.7f, 2.f);
        DrawRectangle((int)(ix + (t < 1 ? t : 2 - t) * (iw - 24)), (int)by, 24, 4, hi);
    }
    const char *dl;
    if (ready) dl = G.state == ST_PLAY && !G.paused ? "Pause (Esc) to install it" : "Restarting to install...";
    else if (tot > 0 && rate > 1000) {
        int left = (int)((tot - got) / rate) + 1;
        dl = TextFormat("%.1f of %.1f MB, %s left", got / 1048576.0, tot / 1048576.0, left >= 60 ? TextFormat("%d:%02d", left / 60, left % 60) : TextFormat("%ds", left));
    }
    else if (tot > 0) dl = TextFormat("%.1f of %.1f MB", got / 1048576.0, tot / 1048576.0);
    else dl = TextFormat("%.1f MB", got / 1048576.0);
    text(dl, ix, by + 7, 10, UI_DIM);
}

void ui_title(float dt) {
    title_scene(dt, true);
    const SprRect *lg = &SPR[SP_LOGO];
    spr_ui(SP_LOGO, VW / 2.f - lg->w / 2.f, 26 + sinf(G.titleT * 1.4f) * 2, WHITE);
    text_csh("bounty hunter or outlaw - your call", VW / 2.f, 62, 10, rgba(255, 226, 190, 255));
    Color uc;
    const char *us = upd_status_text(&uc);
    if (upd_state() == 3 || upd_state() == 4) {
        text_sh(TextFormat("v%s", GAME_VERSION), 6, VH - 46, 10, rgba(190, 160, 150, 255));
        ui_update_bar(6, VH - 33, fminf(176, VW / 2.f - 66), false);   // clear of the menu in the middle
    } else {
        text_sh(TextFormat("v%s", GAME_VERSION), 6, VH - 24, 10, rgba(190, 160, 150, 255));
        text_sh(us, 6, VH - 13, 10, uc);
    }
    bool has = save_exists();
    float my = VH * 0.62f + 14;
    if (G.menuPage == 1) {
        panel(VW / 2.f - 110, my - 46, 220, 132, UI_BG, UI_BD);
        ui_settings_draw(VW / 2.f - 96, my - 38, G.menuSel);
        int r = ui_settings_input(VW / 2.f - 96, my - 38, G.menuSel);
        if (r < 0 || kpress(KEY_ESCAPE)) { G.menuPage = 0; G.menuSel = 0; } else G.menuSel = r;
        return;
    }
    if (G.menuPage == 4) {
        // the save slots: pick one to start a new game in, or one to load
        panel(VW / 2.f - 150, my - 40, 300, 112, UI_BG, UI_BD);
        text_csh(slotMode ? "LOAD WHICH GAME?" : "START A NEW GAME IN...", VW / 2.f, my - 32, 10, UI_GOLD);
        if (kpress(KEY_W) || kpress(KEY_UP)) { G.menuSel = (G.menuSel + NSLOT) % (NSLOT + 1); sfx(SFX_menu_move, 0.4f, 1); }
        if (kpress(KEY_S) || kpress(KEY_DOWN)) { G.menuSel = (G.menuSel + 1) % (NSLOT + 1); sfx(SFX_menu_move, 0.4f, 1); }
        int pick = -1;
        for (int i = 0; i <= NSLOT; i++) {
            float y = my - 14 + i * 20;
            char sum[96] = "";
            bool have = i < NSLOT && slot_summary(i, sum, sizeof sum);
            bool ok = i == NSLOT || !slotMode || have;
            if (hover(VW / 2.f - 140, y - 2, 280, 18)) { if (GetMouseDelta().x || GetMouseDelta().y) G.menuSel = i; if (mpress(MOUSE_BUTTON_LEFT) && ok) pick = i; }
            bool sel = i == G.menuSel;
            if (sel) DrawRectangle((int)(VW / 2.f - 142), (int)y - 3, 284, 19, rgba(134, 98, 62, 110));
            if (i == NSLOT) { text_csh("BACK", VW / 2.f, y + 2, 10, sel ? UI_GOLD : UI_TXT); continue; }
            text(TextFormat("Slot %d", i + 1), VW / 2.f - 136, y, 10, sel ? UI_GOLD : ok ? UI_TXT : UI_DIM);
            text(have ? sum : "Empty", VW / 2.f - 90, y, 10, have ? (sel ? WHITE : UI_TXT) : UI_DIM);
        }
        if ((kpress(KEY_ENTER) || kpress(KEY_SPACE)) && (G.menuSel == NSLOT || !slotMode || slot_exists(G.menuSel))) pick = G.menuSel;
        if (kpress(KEY_ESCAPE)) pick = NSLOT;
        if (G.fade > 0.5f) pick = -1;
        if (pick == NSLOT) { G.menuPage = 0; G.menuSel = 0; }
        else if (pick >= 0) {
            sfx(SFX_menu_sel, 0.6f, 1);
            if (slotMode) { saveSlot = pick; G.menuPage = 0; G.menuSel = 0; game_continue(); }
            else if (slot_exists(pick)) { pendSlot = pick; G.menuPage = 2; G.menuSel = 0; }
            else { saveSlot = pick; G.menuPage = 0; G.menuSel = 0; game_new(); }
        }
        return;
    }
    if (G.menuPage == 2) {
        // that slot has a game in it, so starting over asks first
        static const char *YN[2] = {"NO, GO BACK", "YES, START OVER"};
        panel(VW / 2.f - 120, my - 30, 240, 84, UI_BG, UI_BD);
        text_csh("Start a new game?", VW / 2.f, my - 22, 10, UI_GOLD);
        text_c(TextFormat("The game in slot %d will be overwritten.", pendSlot + 1), VW / 2.f, my - 8, 10, UI_DIM);
        if (kpress(KEY_W) || kpress(KEY_UP) || kpress(KEY_S) || kpress(KEY_DOWN)) { G.menuSel ^= 1; sfx(SFX_menu_move, 0.4f, 1); }
        int pick = -1;
        for (int i = 0; i < 2; i++) {
            float y = my + 12 + i * 16;
            if (hover(VW / 2.f - 80, y - 2, 160, 15)) { if (GetMouseDelta().x || GetMouseDelta().y) G.menuSel = i; if (mpress(MOUSE_BUTTON_LEFT)) pick = i; }
            text_csh(i == G.menuSel ? TextFormat("> %s <", YN[i]) : YN[i], VW / 2.f, y, 10, i == G.menuSel ? UI_GOLD : UI_TXT);
        }
        if (kpress(KEY_ENTER) || kpress(KEY_SPACE)) pick = G.menuSel;
        if (kpress(KEY_ESCAPE)) pick = 0;
        if (G.fade > 0.5f) pick = -1;
        if (pick == 0) { G.menuPage = 4; G.menuSel = pendSlot; }
        else if (pick == 1) { G.menuPage = 0; G.menuSel = 0; sfx(SFX_menu_sel, 0.6f, 1); saveSlot = pendSlot; game_new(); }
        return;
    }
    if (G.menuPage == 3) { ui_credits(dt); return; }
    const char *opts[6];
    int n = 0, ids[6];
    if (has) { opts[n] = "CONTINUE"; ids[n++] = 0; }
    opts[n] = "NEW GAME"; ids[n++] = 1;
    if (has) { opts[n] = "LOAD GAME"; ids[n++] = 5; }
    opts[n] = "SETTINGS"; ids[n++] = 2;
    opts[n] = "MUSIC CREDITS"; ids[n++] = 4;
    opts[n] = "QUIT"; ids[n++] = 3;
    if (n >= 5) my -= 10 * (n - 4);
    if (G.menuSel >= n) G.menuSel = 0;
    if (kpress(KEY_W) || kpress(KEY_UP)) { G.menuSel = (G.menuSel + n - 1) % n; sfx(SFX_menu_move, 0.4f, 1); }
    if (kpress(KEY_S) || kpress(KEY_DOWN)) { G.menuSel = (G.menuSel + 1) % n; sfx(SFX_menu_move, 0.4f, 1); }
    int act_ = -1;
    for (int i = 0; i < n; i++) {
        float y = my + i * (n >= 5 ? 15 : 18);
        int w = text_w(opts[i], 10) * 2;
        if (hover(VW / 2.f - 70, y - 2, 140, n >= 5 ? 14 : 17)) { if (G.menuSel != i && (GetMouseDelta().x || GetMouseDelta().y)) G.menuSel = i; if (mpress(MOUSE_BUTTON_LEFT)) act_ = ids[i]; }
        bool sel = i == G.menuSel;
        (void)w;
        text_csh(sel ? TextFormat("> %s <", opts[i]) : opts[i], VW / 2.f, y, 10, sel ? UI_GOLD : UI_TXT);
    }
    if (kpress(KEY_ENTER) || kpress(KEY_SPACE)) act_ = ids[G.menuSel];
    if (G.fade > 0.5f) act_ = -1;
    if (act_ == 0) { sfx(SFX_menu_sel, 0.6f, 1); saveSlot = slot_last(); game_continue(); }
    else if (act_ == 1) { sfx(SFX_menu_sel, 0.6f, 1); if (has) { slotMode = 0; G.menuPage = 4; G.menuSel = 0; for (int s = 0; s < NSLOT; s++) if (!slot_exists(s)) { G.menuSel = s; break; } } else { saveSlot = 0; game_new(); } }
    else if (act_ == 5) { sfx(SFX_menu_sel, 0.6f, 1); slotMode = 1; G.menuPage = 4; G.menuSel = slot_last(); }
    else if (act_ == 2) { G.menuPage = 1; G.menuSel = 0; }
    else if (act_ == 4) { sfx(SFX_menu_sel, 0.6f, 1); G.menuPage = 3; credScroll = 0; credHold = 2.5f; }
    else if (act_ == 3) quitReq = true;
}


void ui_pause(void) {
    DrawRectangle(0, 0, VW, VH, rgba(10, 6, 12, 170));
    if (G.devOpen) return;
    // the controls: two to a line where the panel has room, one to a line where it hasn't
    static const char *K[][2] = {{"WASD  move / ride / steer", NULL}, {"SHIFT  sprint / gallop", NULL}, {"SPACE  dodge roll", NULL}, {"LMB  shoot", "RMB  Dead Eye"},
                                 {"R  reload", "X  holster"}, {"1-5 / Q  weapons", NULL}, {"E  talk / mount / hogtie", NULL}, {"F  stick 'em up", NULL}, {"G  dynamite", "T  tonic"},
                                 {"H  whistle", "B  bandana"}, {"C (hold)  make camp", NULL}, {"M  map and journal", "I  pack"}};
    const int NK = (int)(sizeof K / sizeof K[0]), GAP = 14;
    static const char *O[4] = {"Resume", "Settings", "Save and quit to title", "Save and quit game"};
    char r1[80], r2[80], s1[80], s2[80];
    snprintf(r1, sizeof r1, "Lawman: %s", law_rank());
    snprintf(r2, sizeof r2, "Outlaw: %s", outlaw_rank());
    snprintf(s1, sizeof s1, "Bank $%d   Gold bars %d", G.bank, P.gold);
    snprintf(s2, sizeof s2, "Kills %d   Captures %d", G.kills, G.captures);
    int lw = 0;
    for (int i = 0; i < 4; i++) lw = imax(lw, text_w(O[i], 10));
    lw = imax(lw, imax(imax(text_w(r1, 10), text_w(r2, 10)), imax(text_w(s1, 10), text_w(s2, 10))));
    int rwPair = 0, rwOne = 0;
    for (int i = 0; i < NK; i++) {
        int a = text_w(K[i][0], 10), b = K[i][1] ? text_w(K[i][1], 10) : 0;
        rwOne = imax(rwOne, imax(a, b));
        rwPair = imax(rwPair, K[i][1] ? a + GAP + b : a);
    }
    float maxW = VW - 12.f;
    bool split = 14 + lw + 20 + rwPair + 14 > maxW;
    int rw = split ? rwOne : rwPair, rows = 0;
    for (int i = 0; i < NK; i++) rows += split && K[i][1] ? 2 : 1;
    float pw = fminf(maxW, fmaxf(336, 14 + lw + 20 + rw + 14));
    float body = fmaxf(4 * 14 + 10 + 4 * 12, rows * 12.f);
    float ph = fminf(VH - 8.f, fmaxf(206, 36 + body + 44));
    float px = roundf(VW / 2.f - pw / 2), py = roundf(VH / 2.f - ph / 2);
    panel(px, py, pw, ph, UI_BG, UI_BD);
    text_sh("PAUSED", px + 10, py + 8, 20, UI_GOLD);
    const char *mar = NULL, *mti = music_now(&mar);
    if (mti) text(fit_line(TextFormat("Playing: %s - %s", mti, mar), (int)pw - 28), px + 14, py + ph - 30, 10, UI_DIM);
    if (G.menuPage == 1) {
        ui_settings_draw(px + 14, py + 40, G.menuSel);
        int r = ui_settings_input(px + 14, py + 40, G.menuSel);
        if (r < 0) { G.menuPage = 0; G.menuSel = 0; } else G.menuSel = r;
        return;
    }
    if (kpress(KEY_W) || kpress(KEY_UP)) G.menuSel = (G.menuSel + 3) % 4;
    if (kpress(KEY_S) || kpress(KEY_DOWN)) G.menuSel = (G.menuSel + 1) % 4;
    int go = -1;
    for (int i = 0; i < 4; i++) {
        float y = py + 36 + i * 14;
        if (hover(px + 8, y - 2, lw + 12, 13)) { G.menuSel = i; if (mpress(MOUSE_BUTTON_LEFT)) go = i; }
        text_sh(O[i], px + 14, y, 10, i == G.menuSel ? UI_GOLD : UI_TXT);
    }
    if (kpress(KEY_ENTER) || kpress(KEY_SPACE)) go = G.menuSel;
    float kx = px + pw - 14 - rw, ky = py + 36;
    for (int i = 0; i < NK; i++) {
        if (!K[i][1]) { text(K[i][0], kx, ky, 10, UI_DIM); ky += 12; continue; }
        if (split) { text(K[i][0], kx, ky, 10, UI_DIM); text(K[i][1], kx, ky + 12, 10, UI_DIM); ky += 24; continue; }
        text(K[i][0], kx, ky, 10, UI_DIM);
        text(K[i][1], kx + text_w(K[i][0], 10) + GAP, ky, 10, UI_DIM);
        ky += 12;
    }
    float sy = py + 36 + 4 * 14 + 10;
    text(r1, px + 14, sy, 10, UI_TXT);
    text(r2, px + 14, sy + 12, 10, UI_TXT);
    text(s1, px + 14, sy + 24, 10, UI_DIM);
    text(s2, px + 14, sy + 36, 10, UI_DIM);
    text("Type " DEV_CODE " for the dev menu", px + 14, py + ph - 16, 10, rgba(110, 96, 90, 255));
    if (go == 0) G.paused = false;
    else if (go == 1) { G.menuPage = 1; G.menuSel = 0; }
    else if (go == 2) { save_write(); G.paused = false; G.state = ST_TITLE; G.menuSel = 0; G.fade = 1; G.fadeDir = -1; }
    else if (go == 3) { save_write(); quitReq = true; }
}

void ui_dead(void) {
    G.deathT += frameDt;
    float a = clampf(G.deathT / 1.2f, 0, 1);
    DrawRectangle(0, 0, VW, VH, rgba(30, 6, 10, (int)(190 * a)));
    bool law = G.heat > 0 || G.bounty >= 1;
    text_csh(law ? "THE LAW GOT YOU" : "YOU DIED", VW / 2.f, VH / 2.f - 34, 20, cfade(rgba(255, 90, 80, 255), a));
    text_csh(law ? "They'll take the price on your head out of your pockets." : "Somebody will drag you to the nearest doctor.", VW / 2.f, VH / 2.f - 6, 10, cfade(UI_TXT, a));
    if (G.deathT > 1.5f) {
        text_csh("[Enter] or [Click] to get back up", VW / 2.f, VH / 2.f + 20, 10, UI_GOLD);
        if (kpress(KEY_ENTER) || kpress(KEY_SPACE) || mpress(MOUSE_BUTTON_LEFT)) player_respawn();
    }
}

void ui_end(void) {
    G.deathT += frameDt;
    DrawRectangle(0, 0, VW, VH, rgba(14, 8, 12, 230));
    const SprRect *lg = &SPR[SP_LOGO];
    spr_ui(SP_LOGO, VW / 2.f - lg->w / 2.f, 20, WHITE);
    bool two = G.chapter >= NCHAPTER;
    text_csh(two ? "The Baron is finished." : "The Vulture Gang is finished.", VW / 2.f, 62, 10, UI_GOLD);
    static const char *L[] = {"Seven names, seven lines through them.", "Dry Gulch buried its sheriff and kept its town.", "", "Word is the money behind Crane came down from the North.", "A sheriff's office will have a telegram waiting."};
    static const char *L2[] = {"Sal, Jack, Corliss, Big Jim, and the Baron himself.", "The syndicate's ledgers are on a train to Washington.", "", "The territory is still out there. Posters still go up.", "Banks still have vaults."};
    for (int i = 0; i < 5; i++) text_c(two ? L2[i] : L[i], VW / 2.f, 84 + i * 12, 10, UI_TXT);
    int mins = (int)(G.playTime / 60);
    text_c(TextFormat("Time %dh %02dm    Captures %d    Kills %d    Deaths %d", mins / 60, mins % 60, G.captures, G.kills, G.deaths), VW / 2.f, 160, 10, UI_DIM);
    text_c(TextFormat("%s  -  %s", law_rank(), outlaw_rank()), VW / 2.f, 174, 10, UI_DIM);
    if (G.deathT > 2) {
        text_csh("[Enter] Keep riding", VW / 2.f, VH - 30, 10, UI_GOLD);
        if (kpress(KEY_ENTER) || mpress(MOUSE_BUTTON_LEFT)) { G.state = ST_PLAY; G.fade = 1; G.fadeDir = -1; }
    }
}

void actors_clear_far(void);
_Static_assert(sizeof(DEV_CODE) <= sizeof(((Game *)0)->devBuf), "dev code too long");
void ui_dev(void) {
    if (G.state != ST_PLAY) return;
    if (!G.devOpen) {
        int k = kchar();
        while (k > 0) {
            if (k >= '0' && k <= '9' && G.ui == UI_NONE) {
                size_t n = strlen(G.devBuf), L = sizeof(DEV_CODE) - 1;
                if (n >= L) { memmove(G.devBuf, G.devBuf + 1, L - 1); n = L - 1; }
                G.devBuf[n] = (char)k; G.devBuf[n + 1] = 0;
                if (!strcmp(G.devBuf, DEV_CODE)) { G.devOpen = 1; G.devBuf[0] = 0; G.devSel = 0; }
            }
            k = kchar();
        }
        return;
    }
    static const char *O[] = {"+$1000", "Heal, fill ammo", "All weapons", "God mode", "Clear wanted + bounty", "Wanted +1", "Time +3 hours", "Next story chapter",
                              "Spawn Runabout", "Spawn Black Stallion", "Go: Dry Gulch", "Go: Copperhead", "Go: San Lazaro", "Go: Perdition", "Go: Fort Caldwell", "Go: objective", "Honor +25", "Honor -25", "Close"};
    int n = (int)(sizeof O / sizeof O[0]);
    float px = VW / 2.f - 90, py = 8;
    panel(px, py, 180, 16 + n * 11.f, rgba(20, 14, 18, 240), rgba(120, 220, 120, 255));
    text("DEV", px + 6, py + 4, 10, rgba(120, 220, 120, 255));
    if (kpress(KEY_W) || kpress(KEY_UP)) G.devSel = (G.devSel + n - 1) % n;
    if (kpress(KEY_S) || kpress(KEY_DOWN)) G.devSel = (G.devSel + 1) % n;
    int go = -1;
    for (int i = 0; i < n; i++) {
        float y = py + 15 + i * 11;
        if (hover(px, y, 180, 11)) { G.devSel = i; if (mpress(MOUSE_BUTTON_LEFT)) go = i; }
        text(i == 3 ? TextFormat("God mode: %s", G.devGod ? "ON" : "OFF") : O[i], px + 8, y, 10, i == G.devSel ? UI_GOLD : UI_TXT);
    }
    if (kpress(KEY_ENTER)) go = G.devSel;
    if (kpress(KEY_ESCAPE)) go = n - 1;
    if (go < 0) return;
    Vector2 tp = {-1, -1};
    switch (go) {
    case 0: P.money += 1000; break;
    case 1: P.hp = P.hpMax; P.eye = P.eyeMax; P.ammo[0] = P.ammo[1] = P.ammo[2] = P.ammo[3] = 200; P.dynamite += 6; P.knives += 6; P.tonics += 3; break;
    case 2: for (int i = 0; i < WP_COUNT; i++) if (wpn_is_gun(i)) give_gun(i, false); P.slot[0] = WP_GOLDEN; P.slot[1] = WP_REPEATER; ui_msg("Every gun is in your bedroll. Pick at a gunsmith or your camp."); break;
    case 3: G.devGod = !G.devGod; break;
    case 4: law_clear(); G.bounty = 0; break;
    case 5: if (G.heat < 5) G.heat++; G.seenT = 0; break;
    case 6: G.day += 3 / 24.f; break;
    case 7:
        if (G.chapter < NCHAPTER) {
            if (bounties[0].spawn0 >= 0) spawns[bounties[0].spawn0].deadUntil = 2e9f;
            if (bounties[0].actor >= 0) act[bounties[0].actor].on = false;
            bounties[0].state = BS_DEAD; bounties[0].story = (unsigned char)G.chapter;
            if (!bounties[0].name[0]) snprintf(bounties[0].name, sizeof bounties[0].name, "dev");
            G.devOpen = 0;
            bounty_turn_in(TN_GULCH);
        }
        break;
    case 8: veh_spawn(VK_RUNABOUT, find_free((Vector2){P.pos.x + 30, P.pos.y + 10}, 60), 1); break;
    case 9: { int h = horse_spawn(6, find_free((Vector2){P.pos.x + 24, P.pos.y + 8}, 60), HO_NPC); (void)h; } break;
    case 10: case 11: case 12: case 13: case 14: tp = (Vector2){(towns[go - 10].x - 4) * TILE, (towns[go - 10].y + (go == 14 ? 13 : 1)) * TILE + 8.f}; break;
    case 15: if (objective_pos(&tp)) tp.y += 60; break;
    case 16: honor_add(25); break;
    case 17: honor_add(-25); break;
    default: G.devOpen = 0; break;
    }
    if (tp.x >= 0) {
        if (P.horse >= 0) player_dismount();
        if (P.veh >= 0) player_exit_veh();
        P.pos = find_free(tp, 120);
        if (P.myHorse >= 0 && horses[P.myHorse].on) horses[P.myHorse].pos = find_free((Vector2){P.pos.x + 24, P.pos.y + 6}, 60);
        update_camera(0, true);
        spawnNow = true;
        G.devOpen = 0;
    }
}

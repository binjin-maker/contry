// The cart: hitches to your horse or your motor, hauls tied men and goods, and slows whatever pulls it.
#include "game.h"
#include <string.h>

Trailer TRL;
const TrailerDef TRDEF[TR_KINDS] = {
    {"Buckboard Cart", "Two tied men and eight loads of goods.", 140, 2, 8, 0.20f, 19},
    {"Freight Wagon", "Four tied men and sixteen loads. Pulls like an anchor.", 420, 4, 16, 0.32f, 25},
};

void trailer_reset(void) {
    memset(&TRL, 0, sizeof TRL);
    for (int i = 0; i < TR_CAP; i++) TRL.cap[i] = -1;
    TRL.face = 1;
    TRL.puller = -1;
}

static bool horse_ok(void) { return P.myHorse >= 0 && horses[P.myHorse].on; }
static bool veh_ok(void) { return P.myVeh >= 0 && veh[P.myVeh].on && veh[P.myVeh].dieT <= 0; }

// where the tongue is tied: the tail end of whatever pulls
static bool hitch_point(Vector2 *hit, int *face) {
    if (TRL.hitch == 1 && horse_ok()) { Horse *h = &horses[P.myHorse]; *face = h->face; *hit = (Vector2){h->pos.x - h->face * 12, h->pos.y}; return true; }
    if (TRL.hitch == 2 && veh_ok()) { Vehicle *v = &veh[P.myVeh]; *face = v->face; *hit = (Vector2){v->pos.x - v->face * 17, v->pos.y}; return true; }
    return false;
}

void trailer_place(Vector2 p) { TRL.pos = find_free(p, 70); }

void trailer_buy(int kind, Vector2 p) {
    if (!TRL.on) { trailer_reset(); TRL.on = true; trailer_place(p); }
    TRL.kind = (unsigned char)kind;
}

int trailer_captives(void) { int n = 0; for (int i = 0; i < TR_CAP; i++) n += TRL.cap[i] >= 0; return n; }
int trailer_men(void) { return TRL.on ? trailer_captives() : 0; }
// through the tunnel: the cart comes out beside you
void trailer_carry_to(Vector2 p) { if (TRL.on) TRL.pos = p; }
bool trailer_reach(float r) { return TRL.on && vdist(TRL.pos, P.pos) < r; }

// What the load costs the puller: 1 is free running. what: 1 horse, 2 motor.
float trailer_drag(int what) {
    if (!TRL.on || TRL.hitch != what) return 1;
    return 1 - TRDEF[TRL.kind].slow - 0.03f * trailer_captives();
}

bool trailer_can_hitch(int *what) {
    if (!TRL.on) return false;
    float dh = horse_ok() ? vdist(horses[P.myHorse].pos, TRL.pos) : 1e9f, dv = veh_ok() ? vdist(veh[P.myVeh].pos, TRL.pos) : 1e9f;
    if (dh > 110 && dv > 110) return false;
    *what = dh <= dv ? 1 : 2;
    return true;
}

void trailer_hitch(int what) {
    TRL.hitch = (signed char)what;
    TRL.puller = what == 1 ? P.myHorse : P.myVeh;
    Vector2 hit; int face;
    if (!hitch_point(&hit, &face)) { TRL.hitch = 0; return; }
    TRL.pos = (Vector2){hit.x - face * TRDEF[TRL.kind].len, hit.y};
    TRL.face = face;
    sfx(SFX_swap, 0.5f, 0.7f);
}

bool trailer_load(int ai) {
    if (!TRL.on || ai < 0) return false;
    for (int i = 0; i < TRDEF[TRL.kind].men; i++) if (TRL.cap[i] < 0) { TRL.cap[i] = (short)ai; act[ai].state = AS_CARRIED; return true; }
    return false;
}

int trailer_unload(int slot) {
    if (slot < 0 || slot >= TR_CAP || TRL.cap[slot] < 0) return -1;
    int ai = TRL.cap[slot];
    TRL.cap[slot] = -1;
    return ai;
}

// the actors are gone (a death, a long journey): nobody is on the cart any more
void trailer_forget_men(void) { for (int i = 0; i < TR_CAP; i++) TRL.cap[i] = -1; }

// the hitch point's road so far, newest last: the cart follows it instead of cutting the corner
#define CRUMBS 64
static Vector2 crumb[CRUMBS];
static int ncrumb;

static Vector2 trail_back(Vector2 from, float L, bool *ok) {
    Vector2 prev = from;
    for (int i = ncrumb - 1; i >= 0; i--) {
        float seg = vdist(prev, crumb[i]);
        if (seg >= L && seg > 0.01f) { *ok = true; return Vector2Lerp(prev, crumb[i], L / seg); }
        L -= seg;
        prev = crumb[i];
    }
    *ok = false;
    return from;
}

void trailer_update(float dt) {
    if (!TRL.on) return;
    Vector2 hit; int face;
    if (TRL.hitch && !hitch_point(&hit, &face)) TRL.hitch = 0;
    if (TRL.hitch) {
        // it is tied to one animal or one motor: take up another and the cart stays where it was
        int now = TRL.hitch == 1 ? P.myHorse : P.myVeh;
        if (TRL.puller < 0) TRL.puller = now;
        if (TRL.puller != now) TRL.hitch = 0;
    }
    if (TRL.hitch) {
        float L = TRDEF[TRL.kind].len;
        Vector2 d = Vector2Subtract(TRL.pos, hit);
        float dl = Vector2Length(d);
        Vector2 was = TRL.pos;
        if (dl > 220 || dl < 0.01f) { TRL.pos = (Vector2){hit.x - face * L, hit.y}; ncrumb = 0; }   // the puller was moved somewhere else
        else {
            if (!ncrumb || vdist(crumb[ncrumb - 1], hit) > 3) {
                if (ncrumb == CRUMBS) { memmove(crumb, crumb + 1, sizeof crumb[0] * (CRUMBS - 1)); ncrumb--; }
                crumb[ncrumb++] = hit;
            }
            bool ok;
            Vector2 want = trail_back(hit, L, &ok);
            if (!ok) want = dl > L ? Vector2Add(hit, Vector2Scale(d, L / dl)) : TRL.pos;
            if (dl < L * 0.6f) { want = Vector2Add(hit, Vector2Scale(d, L * 0.6f / dl)); ncrumb = 0; }   // backed into it: pushed straight back
            slide_ride(&TRL.pos, Vector2Subtract(want, TRL.pos), 5);
        }
        if (fabsf(hit.x - TRL.pos.x) > 4) TRL.face = hit.x > TRL.pos.x ? 1 : -1;
        TRL.animT += vdist(was, TRL.pos) * 0.12f;
        static float tsp;
        float sp = dl > 220 || dt <= 0 ? 0 : fminf(300, vdist(was, TRL.pos) / dt);
        tsp += (sp - tsp) * clampf(dt * 8, 0, 1);
        if (tsp > 12) loop_at(LP_wheels, 5000, TRL.pos, (TRL.kind ? 0.18f : 0.13f) * clampf(tsp / 100.f, 0.25f, 1), 0.7f + 0.6f * clampf(tsp / 180.f, 0, 1.2f));
        if (vdist(was, TRL.pos) > 40 * dt && rand() % 5 == 0) dust_puff((Vector2){TRL.pos.x, TRL.pos.y + 1}, 1, 16);
    }
    for (int i = 0; i < TR_CAP; i++) {
        int ai = TRL.cap[i];
        if (ai < 0) continue;
        if (!act[ai].on || act[ai].state != AS_CARRIED || ai == P.carry) { TRL.cap[i] = -1; continue; }
        act[ai].pos = TRL.pos;
    }
}

void trailer_draw(void) {
    if (!TRL.on) return;
    const TrailerDef *d = &TRDEF[TRL.kind];
    bool flip = TRL.face < 0;
    int fr = ((int)TRL.animT) & 1;
    spr(SP_SHADOW + 3, TRL.pos.x, TRL.pos.y + 1, false, rgba(255, 255, 255, 80));
    float bed = TRL.kind ? -13 : -11;
    // tied men lie across the bed, goods sit behind them
    int men = 0;
    for (int i = 0; i < d->men; i++) {
        if (TRL.cap[i] < 0) continue;
        float ox = (TRL.kind ? -9 + men * 6 : -6 + men * 7) * TRL.face - TRL.face * 3;
        spr_rot_piv(CHSPR[ADEF[act[TRL.cap[i]].type].ch], TRL.pos.x + ox, TRL.pos.y + bed - 1 - (men & 1), 8, 8, 1.5708f, false, rgba(230, 230, 230, 255));
        men++;
    }
    spr(SP_TRAILER + TRL.kind * 2 + fr, TRL.pos.x, TRL.pos.y, flip, WHITE);
    freight_draw_on(FC_CART, 0, TRL.pos, TRL.face, bed + 1);
    int shown = 0;
    for (int i = 0; i < d->slots && shown < (TRL.kind ? 4 : 3); i++) {
        if (TRL.inv[i].item == IT_NONE) continue;
        const SprRect *r = &SPR[SP_ITEM + TRL.inv[i].item - 1];
        float ox = (TRL.kind ? 8 - shown * 7 : 4 - shown * 6) * TRL.face - TRL.face * 3;
        spr(SP_ITEM + TRL.inv[i].item - 1, TRL.pos.x + ox - r->w / 2.f + r->px, TRL.pos.y + bed + 1 - r->h + r->py, false, WHITE);
        shown++;
    }
}

void trailer_save(FILE *f) {
    if (!TRL.on) return;
    fprintf(f, "trailer=%d,%.1f,%.1f,%d\n", TRL.kind, TRL.pos.x, TRL.pos.y, TRL.hitch);
    for (int i = 0; i < TR_SLOTS; i++) if (TRL.inv[i].item) fprintf(f, "tinv=%d,%d,%d\n", i, TRL.inv[i].item, TRL.inv[i].n);
}

void trailer_read(const char *key, const char *v) {
    if (!strcmp(key, "trailer")) {
        int k = 0, h = 0; float x = 0, y = 0;
        if (sscanf(v, "%d,%f,%f,%d", &k, &x, &y, &h) == 4 && k >= 0 && k < TR_KINDS) {
            trailer_reset();
            TRL.on = true; TRL.kind = (unsigned char)k; TRL.pos = save_pt((Vector2){x, y}); TRL.hitch = (signed char)(h == 1 || h == 2 ? h : 0);
        }
    } else if (!strcmp(key, "tinv")) {
        int i = 0, it = 0, n = 0;
        if (sscanf(v, "%d,%d,%d", &i, &it, &n) == 3 && i >= 0 && i < TR_SLOTS && it > 0 && it < IT_COUNT && n > 0) { TRL.inv[i].item = (unsigned char)it; TRL.inv[i].n = (unsigned char)(n > ITEM[it].stack ? ITEM[it].stack : n); }
    }
}

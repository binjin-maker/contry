// Freight. A storekeeper with goods for another town hands you sealed crates to haul there. You can't open them,
// and they don't forgive: drop one, wreck what it rides on, leave the load out of reach too long, or get yourself
// killed, and the whole load is gone with no pay.
#include "game.h"

#define NCRATE 4
typedef struct { bool on; int where, idx; Vector2 pos; } Crate;
static struct {
    bool on, warned;
    int from, dest, n, goods, pay;
    float lostT;
    Crate c[NCRATE];
} FR;

static const char *GOODS[] = {"dry goods", "canned peaches", "coffee", "nails", "patent medicine", "whiskey", "telegraph wire", "blasting powder"};
#define GOODS_N 8
#define POWDER 7

static unsigned fhash(unsigned x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }

void freight_reset(void) { memset(&FR, 0, sizeof FR); }
bool freight_active(void) { return FR.on; }
bool freight_carrying(void) {
    if (!FR.on) return false;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on && FR.c[i].where == FC_HANDS) return true;
    return false;
}

// how many crates a ride can take
static int room_veh(int vi) {
    if (vi < 0 || !veh[vi].on || veh[vi].dieT > 0) return 0;
    int k = veh[vi].kind;
    if (k == VK_COACH || k == VK_WAGON) return 0;
    int cap = k == VK_MOTOR || k == VK_TOURING || k == VK_LANDAU || k == VK_ARMORED || k == VK_WAR ? 4 : 2;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on && FR.c[i].where == FC_VEH && FR.c[i].idx == vi) cap--;
    return cap;
}
static int room_horse(int h) {
    if (h < 0 || !horses[h].on || horses[h].hp <= 0) return 0;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on && FR.c[i].where == FC_HORSE && FR.c[i].idx == h) return 0;
    return 1;
}
static int room_cart(void) {
    if (!TRL.on) return 0;
    int cap = TRL.kind ? 4 : 3;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on && FR.c[i].where == FC_CART) cap--;
    return cap;
}

// where a crate is right now, whatever it rides on
static Vector2 crate_pos(const Crate *c) {
    switch (c->where) {
    case FC_HANDS: return P.pos;
    case FC_VEH: return veh[c->idx].pos;
    case FC_HORSE: return horses[c->idx].pos;
    case FC_CART: return TRL.pos;
    }
    return c->pos;
}

static void smash_fx(Vector2 p) {
    sfx_at(SFX_wall, p, 0.6f, 0.8f);
    for (int k = 0; k < 10; k++) part_add(PA_SMOKE, (Vector2){p.x + frange(-6, 6), p.y - 4}, (Vector2){frange(-40, 40), frange(-60, -10)}, 0.5f, 1.6f, rgba(168, 120, 72, 255));
    dust_puff(p, 4, 14);
}

void freight_fail(const char *why) {
    if (!FR.on) return;
    bool boom = FR.goods == POWDER;
    for (int i = 0; i < FR.n; i++) {
        if (!FR.c[i].on) continue;
        Vector2 p = crate_pos(&FR.c[i]);
        smash_fx(p);
        if (boom && why && strstr(why, "drop")) { explode(p, 46, 40, false); boom = false; }
        FR.c[i].on = false;
    }
    ui_banner("FREIGHT LOST", why ? why : "The load is gone. No pay.");
    ui_msg(TextFormat("The %s for %s is gone. No pay for this one.", GOODS[FR.goods], towns[FR.dest].name));
    sfx(SFX_error, 0.5f, 0.8f);
    memset(&FR, 0, sizeof FR);
}

// a hit while your arms are full: down it goes
void freight_jolt(void) { if (freight_carrying()) freight_fail("You dropped a crate. It's matchwood now."); }

typedef struct { int dest, n, goods, pay; } FreightOffer;
static bool has_store(int t) {
    for (int i = 0; i < nbld; i++) if (bld[i].town == t && bld[i].role == RO_STORE) return true;
    return false;
}
// what a store has going out today, the same all day
int freight_offers(int town, int *dest, int *n, int *goods, int *pay, int max) {
    if (town < 0 || town >= NTOWN || towns[town].lawless) return 0;
    int cand[NTOWN], nc = 0;
    for (int t = TOWN_LO; t < TOWN_HI; t++) {
        if (t == town || towns[t].lawless || !has_store(t)) continue;
        float d = hypotf((float)(towns[t].x - towns[town].x), (float)(towns[t].y - towns[town].y));
        if (d >= 90 && d <= 1150) cand[nc++] = t;
    }
    if (!nc) return 0;
    int k = 0;
    unsigned day = (unsigned)floorf(G.day);
    for (int j = 0; j < 3 && k < max; j++) {
        unsigned h = fhash((unsigned)town * 977u + day * 7919u + (unsigned)j * 104729u + 13u);
        int t = cand[h % (unsigned)nc];
        bool dup = false;
        for (int q = 0; q < k; q++) if (dest[q] == t) dup = true;
        if (dup) continue;
        dest[k] = t;
        n[k] = 1 + (int)((h >> 9) % 3);
        goods[k] = (int)((h >> 13) % GOODS_N);
        float d = hypotf((float)(towns[t].x - towns[town].x), (float)(towns[t].y - towns[town].y));
        float per = 14 + d * 0.22f;
        if (goods[k] == POWDER) per *= 1.7f;
        pay[k] = (int)(per * n[k]) / 5 * 5;
        k++;
    }
    return k;
}
const char *freight_goods_name(int g) { return g >= 0 && g < GOODS_N ? GOODS[g] : "goods"; }

bool freight_accept(int town, int dest, int n, int goods, int pay, Vector2 at) {
    if (FR.on) return false;
    memset(&FR, 0, sizeof FR);
    FR.on = true; FR.from = town; FR.dest = dest; FR.n = n < NCRATE ? n : NCRATE; FR.goods = goods; FR.pay = pay;
    for (int i = 0; i < FR.n; i++) {
        FR.c[i].on = true; FR.c[i].where = FC_GROUND;
        FR.c[i].pos = find_free((Vector2){at.x + (i - (FR.n - 1) / 2.f) * 14, at.y + 4}, 40);
    }
    ui_msg(TextFormat("%d crate%s of %s for %s. Pick them up with E.", FR.n, FR.n > 1 ? "s" : "", GOODS[goods], towns[dest].name));
    ui_hint(32, "Freight: carry a crate with E and load it on your horse (one), your motor or carriage (two to four) or your cart. Don't get hit with it in your arms, don't wreck what it rides on, and don't leave it behind.");
    return true;
}
void freight_abandon(void) {
    if (!FR.on) return;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on) smash_fx(crate_pos(&FR.c[i]));
    ui_msg("You gave up the freight. The crates go back on the shelf.");
    memset(&FR, 0, sizeof FR);
}

// ---- what E does with a crate
static int carrier_near(int *kind, const char **name) {
    if (P.myVeh >= 0 && room_veh(P.myVeh) > 0 && vdist(veh[P.myVeh].pos, P.pos) < 40) { *kind = FC_VEH; *name = VDEF[veh[P.myVeh].kind].name; return P.myVeh; }
    if (P.myHorse >= 0 && horses[P.myHorse].rider < 0 && room_horse(P.myHorse) > 0 && vdist(horses[P.myHorse].pos, P.pos) < 30) { *kind = FC_HORSE; *name = "horse"; return P.myHorse; }
    if (TRL.on && room_cart() > 0 && vdist(TRL.pos, P.pos) < 34) { *kind = FC_CART; *name = TRL.kind ? "wagon" : "cart"; return 0; }
    return -1;
}
bool freight_prompt(char *buf, int n) {
    if (!FR.on || P.veh >= 0 || P.horse >= 0 || P.train >= 0 || P.dead) return false;
    if (freight_carrying()) {
        int kind; const char *name;
        if (carrier_near(&kind, &name) >= 0) snprintf(buf, (size_t)n, "[E] Load the crate on the %s", name);
        else snprintf(buf, (size_t)n, "[E] Set the crate down");
        return true;
    }
    if (P.carry >= 0) return false;
    for (int i = 0; i < FR.n; i++)
        if (FR.c[i].on && FR.c[i].where == FC_GROUND && vdist(FR.c[i].pos, P.pos) < 20) { snprintf(buf, (size_t)n, "[E] Pick up the crate"); return true; }
    return false;
}
void freight_use(void) {
    if (!FR.on) return;
    for (int i = 0; i < FR.n; i++) {
        Crate *c = &FR.c[i];
        if (!c->on || c->where != FC_HANDS) continue;
        int kind; const char *name;
        int who = carrier_near(&kind, &name);
        if (who >= 0) { c->where = kind; c->idx = who; sfx(SFX_thud, 0.5f, 0.9f); ui_msg(TextFormat("Crate loaded on the %s.", name)); }
        else { c->where = FC_GROUND; c->pos = find_free((Vector2){P.pos.x + P.face * 10, P.pos.y + 3}, 24); sfx(SFX_thud, 0.4f, 1); }
        return;
    }
    for (int i = 0; i < FR.n; i++) {
        Crate *c = &FR.c[i];
        if (!c->on || c->where != FC_GROUND || vdist(c->pos, P.pos) >= 20) continue;
        c->where = FC_HANDS;
        P.holster = true; P.reloadT = 0;
        sfx(SFX_pickup, 0.5f, 0.7f);
        return;
    }
}

// ---- every frame
void freight_update(float dt) {
    if (!FR.on || G.state != ST_PLAY) return;
    if (P.dead) { freight_fail("Dead men don't deliver."); return; }
    float far = 0;
    int left = 0;
    for (int i = 0; i < FR.n; i++) {
        Crate *c = &FR.c[i];
        if (!c->on) continue;
        left++;
        // what it rides on is gone or wrecked
        if (c->where == FC_VEH && (!veh[c->idx].on || veh[c->idx].dieT > 0)) { freight_fail("The crates went up with the wreck."); return; }
        if (c->where == FC_HORSE && (!horses[c->idx].on || horses[c->idx].hp <= 0)) { freight_fail("Your horse went down, and the crate with it."); return; }
        if (c->where == FC_CART && !TRL.on) { freight_fail("The crates went with the cart."); return; }
        if (c->where == FC_HANDS && (P.horse >= 0 || P.veh >= 0 || P.train >= 0)) c->where = FC_GROUND, c->pos = P.pos;
        float d = vdist(crate_pos(c), P.pos);
        if (d > far) far = d;
    }
    if (!left) { memset(&FR, 0, sizeof FR); return; }
    // left behind
    if (far > 900) {
        if (!FR.warned) { FR.warned = true; ui_msg("You're leaving your freight behind. Go back for it or lose it."); sfx(SFX_error, 0.4f, 1.2f); }
        FR.lostT += dt;
        if (FR.lostT > 22) { freight_fail("You left the freight behind. Somebody helped themselves."); return; }
    } else { FR.lostT = 0; FR.warned = false; }
    // there, and stopped, with every crate close by
    float spd = P.veh >= 0 ? fabsf(veh[P.veh].spd) : P.horse >= 0 ? Vector2Length(horses[P.horse].vel) : 0;
    if (town_at(P.pos) == FR.dest && far < 170 && spd < 30) {
        int pay = FR.pay;
        P.money += pay;
        dnum_text((Vector2){P.pos.x, P.pos.y - 20}, TextFormat("+$%d", pay), rgba(140, 240, 140, 255));
        sfx(SFX_coins, 0.7f, 1);
        honor_add(1);
        ui_banner("FREIGHT DELIVERED", TextFormat("%d crate%s of %s. +$%d", FR.n, FR.n > 1 ? "s" : "", GOODS[FR.goods], pay));
        for (int i = 0; i < FR.n; i++) if (FR.c[i].on) dust_puff(crate_pos(&FR.c[i]), 2, 10);
        memset(&FR, 0, sizeof FR);
    }
}

bool freight_objective(char *buf, int n, Vector2 *pos) {
    if (!FR.on) return false;
    int behind = 0;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on && vdist(crate_pos(&FR.c[i]), P.pos) > 200) behind++;
    if (behind) snprintf(buf, (size_t)n, "Freight: %d crate%s waiting for you", behind, behind > 1 ? "s" : "");
    else snprintf(buf, (size_t)n, "Freight: %s to %s ($%d)", GOODS[FR.goods], towns[FR.dest].name, FR.pay);
    if (pos) {
        *pos = (Vector2){towns[FR.dest].x * TILE + 8.f, (towns[FR.dest].y + 1) * TILE + 8.f};
        for (int i = 0; i < FR.n; i++) if (FR.c[i].on && vdist(crate_pos(&FR.c[i]), P.pos) > 200) { *pos = crate_pos(&FR.c[i]); break; }
    }
    return true;
}

// ---- drawing
void freight_queue(void) {
    if (!FR.on) return;
    for (int i = 0; i < FR.n; i++) if (FR.c[i].on && FR.c[i].where == FC_GROUND && on_screen(FR.c[i].pos, 30)) dq_add(DK_FREIGHT, i, FR.c[i].pos.y);
}
void freight_draw_ground(int i) {
    if (i < 0 || i >= NCRATE || !FR.c[i].on) return;
    spr(SP_SHADOW, FR.c[i].pos.x, FR.c[i].pos.y + 1, false, rgba(255, 255, 255, 70));
    spr(SP_FREIGHT + (FR.goods == POWDER), FR.c[i].pos.x, FR.c[i].pos.y + 2, false, WHITE);
}
// stacked on whatever carries them: behind the saddle, on a motor's back, on the cart's bed
void freight_draw_on(int where, int idx, Vector2 p, int face, float bed) {
    if (!FR.on) return;
    int k = 0;
    for (int i = 0; i < FR.n; i++) {
        if (!FR.c[i].on || FR.c[i].where != where || (where != FC_CART && FR.c[i].idx != idx)) continue;
        float ox = where == FC_HORSE ? -face * 8.f : -face * (6.f + (k & 1) * 9.f), oy = bed - (where == FC_HORSE ? 0 : (k >> 1) * 7.f);
        spr(SP_FREIGHT + (FR.goods == POWDER), p.x + ox, p.y + oy, false, WHITE);
        k++;
    }
}
void freight_draw_held(void) {
    if (!freight_carrying()) return;
    spr(SP_FREIGHT + (FR.goods == POWDER), P.pos.x + P.face * 3, P.pos.y - 7, false, WHITE);
}

void freight_test_tp(int i) { if (FR.on && i >= 0 && i < FR.n && FR.c[i].on) { P.pos = crate_pos(&FR.c[i]); P.pos.y -= 2; } }
void freight_debug(void) {
    fprintf(stderr, "FREIGHT on %d from %d dest %d (%s) n %d goods %d pay %d lost %.1f carrying %d\n", FR.on, FR.from, FR.dest, FR.on ? towns[FR.dest].name : "-", FR.n, FR.goods, FR.pay, FR.lostT, freight_carrying());
    for (int i = 0; i < FR.n; i++) { Vector2 p = crate_pos(&FR.c[i]); fprintf(stderr, "  crate %d on %d where %d idx %d at %.0f,%.0f d %.0f\n", i, FR.c[i].on, FR.c[i].where, FR.c[i].idx, p.x, p.y, vdist(p, P.pos)); }
}

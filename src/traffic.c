// Townsfolk at the wheel. Folks drive the roads between towns at an easy pace, put their foot down and run
// when the shooting starts, and now and then somebody walks out to a motor parked in town and drives off in it.
#include "game.h"

#define NTRAF 5
typedef struct {
    bool on, walking;
    short a, v, seg;
    signed char dir;
    int k;
    float panicT, t, honkT, bestD, stuckT, waitT;
    int skips;
    bool waiting;
} Traffic;
static Traffic tr[NTRAF];
static signed char trOf[MAX_ACT];   // which traffic slot an actor belongs to, +1
static float spawnT = 4, pickT = 12;

RoadSeg roadSeg[MAX_SEG];
int nRoadSeg;

bool traffic_holds(int ai) { return ai >= 0 && ai < MAX_ACT && trOf[ai]; }

void traffic_reset(void) {
    for (int i = 0; i < NTRAF; i++) if (tr[i].on && tr[i].a >= 0) trOf[tr[i].a] = 0;
    memset(tr, 0, sizeof tr);
    memset(trOf, 0, sizeof trOf);
    spawnT = 4; pickT = 12;
}

static int tr_clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static Vector2 seg_pt(int s, int k) { return roadPts[roadSeg[s].ca + k]; }
static int seg_n(int s) { return roadSeg[s].cb - roadSeg[s].ca; }

static void release(Traffic *t, bool keepCar) {
    if (t->a >= 0) trOf[t->a] = 0;
    if (!keepCar && t->v >= 0 && veh[t->v].on && veh[t->v].driver == t->a && t->v != P.veh) {
        veh[t->v].on = false;
        if (t->a >= 0) act[t->a].on = false;
    }
    t->on = false;
}

// the road point nearest p, within reach (and if asked, one you can drive straight to)
static bool nearest_road_ex2(Vector2 p, float reach, int *seg, int *k, bool straight, int want) {
    float best = reach;
    bool got = false;
    for (int s = 0; s < nRoadSeg; s++) {
        if (want >= 0 && roadSeg[s].gravel != want) continue;
        for (int j = 0; j < seg_n(s); j++) {
            float d = vdist(seg_pt(s, j), p);
            if (d < best && (!straight || walk_clear_r(p, seg_pt(s, j), 6))) { best = d; *seg = s; *k = j; got = true; }
        }
    }
    return got;
}
static bool nearest_road_ex(Vector2 p, float reach, int *seg, int *k, bool straight) { return nearest_road_ex2(p, reach, seg, k, straight, -1); }
static bool nearest_road(Vector2 p, float reach, int *seg, int *k) { return nearest_road_ex(p, reach, seg, k, false); }

// the big towns keep motors and horses apart: motors on the gravel, carriages on the streets
static bool near_city(Vector2 p) {
    static const int CITY[4] = {TN_COPPER, TN_LAZARO, TN_BONANZA, TN_TIMBER};
    for (int c = 0; c < 4; c++) { const Town *t = &towns[CITY[c]]; if (hypotf(p.x / TILE - t->x, p.y / TILE - t->y) < t->r + 50) return true; }
    return false;
}

// what folks drive here: on gravel only motors, on a big town's streets only carriages
static int car_kind(Vector2 p, bool gravelRoad) {
    int z = zone_of((int)(p.x / TILE), (int)(p.y / TILE));
    bool city = !gravelRoad && near_city(p);
    for (int tries = 0; tries < 12; tries++) {
        int k;
        if (z == Z_NORTH) { static const unsigned char K[] = {VK_TOURING, VK_LANDAU, VK_MOTOR, VK_CARRIAGE, VK_SPEEDSTER, VK_CARRIAGE}; k = K[rand() % 6]; }
        else if (z == Z_BACK) k = rand() % 2 ? VK_BUGGY : VK_CARRIAGE;
        else if (z == Z_GRAND) { static const unsigned char K[] = {VK_CARRIAGE, VK_BUGGY, VK_CARRIAGE, VK_MOTOR}; k = K[rand() % 4]; }
        else if (z == Z_DUNES) { static const unsigned char K[] = {VK_DUNE, VK_SAND, VK_BUGGY, VK_SAND, VK_CARRIAGE}; k = K[rand() % 5]; }
        else { static const unsigned char K[] = {VK_MOTOR, VK_BUGGY, VK_MOTOR, VK_RUNABOUT, VK_BUGGY, VK_CARRIAGE}; k = K[rand() % 6]; }
        if (gravelRoad && veh_horsed(k)) continue;
        if (city && !veh_horsed(k)) continue;
        return k;
    }
    return gravelRoad ? VK_MOTOR : VK_CARRIAGE;
}

static void start_drive(Traffic *t, int seg, int k, int dir) {
    t->seg = (short)seg; t->k = k; t->dir = (signed char)dir;
    t->walking = false;
    t->t = 0;
    Vehicle *v = &veh[t->v];
    Vector2 nx = seg_pt(seg, k + dir < 0 || k + dir >= seg_n(seg) ? k : k + dir);
    Vector2 d = Vector2Subtract(nx, v->pos);
    if (Vector2LengthSqr(d) > 1) v->dir = Vector2Normalize(d);
    if (fabsf(v->dir.x) > 0.2f) v->face = v->dir.x > 0 ? 1 : -1;
}

// somebody new on the road, out past the edge of the screen
static void spawn_on_road(void) {
    int slot = -1, n = 0;
    for (int i = 0; i < NTRAF; i++) { if (!tr[i].on && slot < 0) slot = i; n += tr[i].on; }
    if (slot < 0 || n >= 3 || nRoadSeg == 0) return;
    int ps, pk;
    if (!nearest_road(P.pos, 640, &ps, &pk)) return;   // only where there is a road close by
    for (int tries = 0; tries < 60; tries++) {
        int s = rand() % nRoadSeg;
        if (seg_n(s) < 3) continue;
        int k = rand() % seg_n(s);
        Vector2 p = seg_pt(s, k);
        float d = vdist(p, P.pos);
        if (d < 480 || d > 780 || on_screen(p, 40) || blocked_at(p, 6)) continue;
        int kind = car_kind(p, roadSeg[s].gravel);
        int vi = veh_spawn(kind, p, 2);
        if (vi < 0) return;
        static const short WHO[] = {AT_MAN1, AT_MAN3, AT_RICH, AT_WOMAN4, AT_MINER, AT_MAN5, AT_WOMAN2, AT_VAQUERO};
        int ai = actor_spawn(WHO[rand() % 8], p);
        if (ai < 0) { veh[vi].on = false; return; }
        veh[vi].driver = ai; act[ai].drive = (short)vi;
        Traffic *t = &tr[slot];
        memset(t, 0, sizeof *t);
        t->on = true; t->a = (short)ai; t->v = (short)vi;
        trOf[ai] = (signed char)(slot + 1);
        // heading somewhere: toward the player's end of the road as often as away from it
        int dir = rand() & 1 ? 1 : -1;
        if (k == 0) dir = 1;
        if (k == seg_n(s) - 1) dir = -1;
        start_drive(t, s, k, dir);
        return;
    }
}

// a townsman walks out to a motor parked in town, gets in and drives off
static void pick_parked(void) {
    int slot = -1, n = 0;
    for (int i = 0; i < NTRAF; i++) { if (!tr[i].on && slot < 0) slot = i; n += tr[i].on; }
    if (slot < 0 || n >= 4) return;
    for (int vi = 0; vi < MAX_VEH; vi++) {
        Vehicle *v = &veh[vi];
        if (!v->on || v->owner != 2 || v->park <= 0 || v->driver != -1 || vi == P.myVeh || vi == P.veh || v->kind == VK_COACH || v->kind == VK_WAR) continue;
        float dp = vdist(v->pos, P.pos);
        if (dp > 520 || dp < 60) continue;
        int best = -1;
        float bd = 320;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *a = &act[i];
            if (!a->on || !a->alive || a->faction != FA_CIV || a->role != RO_NONE || (a->flags & (AF_KEEPER | AF_ROBBED | AF_TARGET)) || a->drive >= 0 || a->ride >= 0 || a->mount >= 0) continue;
            if (a->state != AS_IDLE && a->state != AS_WANDER && a->state != AS_RETURN) continue;
            if (a->type < AT_MAN1 || a->type > AT_SENORA || trOf[i] || caravan_holds(i) || train_actor_hidden(i) || a->bld >= 0) continue;
            float d = vdist(a->pos, v->pos);
            if (d < bd) { bd = d; best = i; }
        }
        if (best < 0) continue;
        int s, k;
        // a motor leaves by the gravel if there's any to be had; a carriage by the street
        if (!(!veh_horsed(v->kind) && nearest_road_ex2(v->pos, 260, &s, &k, true, 1)) && !nearest_road_ex2(v->pos, 260, &s, &k, true, 0)) continue;
        Traffic *t = &tr[slot];
        memset(t, 0, sizeof *t);
        t->on = true; t->walking = true; t->a = (short)best; t->v = (short)vi; t->seg = (short)s; t->k = k;
        trOf[best] = (signed char)(slot + 1);
        return;
    }
}

void traffic_noise(Vector2 p, float r) {
    for (int i = 0; i < NTRAF; i++) {
        Traffic *t = &tr[i];
        if (!t->on || t->walking || t->v < 0) continue;
        Vehicle *v = &veh[t->v];
        if (vdist(v->pos, p) > fmaxf(r, 300)) continue;
        if (t->panicT <= 0) {
            // turn for whichever end of the road is further from the shooting
            int n = seg_n(t->seg);
            Vector2 a = seg_pt(t->seg, 0), b = seg_pt(t->seg, n - 1);
            int want = vdist(b, p) > vdist(a, p) ? 1 : -1;
            if (want != t->dir) { t->dir = (signed char)want; t->k = tr_clampi(t->k + want, 0, n - 1); }
        }
        t->panicT = 12;
    }
}

void traffic_update(float dt) {
    if (!worldReady || G.state != ST_PLAY || worldCountry) return;
    if ((spawnT -= dt) <= 0) { spawnT = frange(7, 13); spawn_on_road(); }
    if ((pickT -= dt) <= 0) { pickT = frange(18, 34); pick_parked(); }
    for (int i = 0; i < NTRAF; i++) {
        Traffic *t = &tr[i];
        if (!t->on) continue;
        if (t->a < 0 || !act[t->a].on || t->v < 0 || !veh[t->v].on) { release(t, true); continue; }
        Actor *a = &act[t->a];
        Vehicle *v = &veh[t->v];
        // hurt, held up, roped or robbed: let the ordinary fright take over
        if (!a->alive || a->state == AS_DEAD || a->state == AS_DOWN || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_SURRENDER || a->state == AS_COWER || a->state == AS_FLEE || (a->flags & AF_ROBBED) || a->roped > 0) {
            release(t, true);
            continue;
        }
        if (t->walking) {
            // out to the motor
            if (v->driver != -1 || t->v == P.veh || t->v == P.myVeh || (t->t += dt) > 30) { release(t, true); continue; }
            Vector2 door = {v->pos.x - v->face * 8, v->pos.y + 8};
            if (vdist(a->pos, door) > 12) { actor_walk_to(a, door, dt); continue; }
            v->driver = t->a; a->drive = t->v; a->pos = v->pos;
            if (v->park > 0) { bld[v->park - 1].parkUntil = G.day + 0.5f; v->park = 0; }
            sfx_at(SFX_door, v->pos, 0.4f, 1);
            start_drive(t, t->seg, t->k, rand() & 1 ? 1 : -1);
            continue;
        }
        if (a->drive != t->v || v->driver != t->a) { release(t, true); continue; }
        float dp = vdist(v->pos, P.pos);
        if (dp > 1150) { release(t, false); continue; }
        // shot at, rammed, or somebody hurt nearby: panic
        if (v->hp < v->hpMax - 1 || a->hp < a->hpMax - 0.5f) { if (t->panicT <= 0) traffic_noise(P.pos, 300); t->panicT = 12; }
        if (t->panicT > 0) t->panicT -= dt;
        int n = seg_n(t->seg);
        t->k = tr_clampi(t->k, 0, n - 1);
        Vector2 tgt = seg_pt(t->seg, t->k);
        // a road point under a building or a wagon is no use: aim past it. No headway for a while: give up on it.
        float dg = vdist(v->pos, tgt);
        if (dg < t->bestD - 2) { t->bestD = dg; t->stuckT = 0; } else if (!t->waiting) t->stuckT += dt;
        bool skip = blocked_at(tgt, 6) || t->stuckT > 3.5f;
        if (t->stuckT > 3.5f && ++t->skips > 4) {
            if (!on_screen(v->pos, 60)) { release(t, false); continue; }
            t->dir = (signed char)-t->dir; t->skips = 0;
        }
        if (skip) t->stuckT = 0;
        if (dg < 20 || skip) {
            t->bestD = 1e9f;
            if (!skip) t->skips = 0;
            t->k += t->dir;
            if (t->k < 0 || t->k >= n) {
                // the end of this road: carry on along another that starts here, or turn round
                Vector2 end = seg_pt(t->seg, t->k < 0 ? 0 : n - 1);
                int cand[16], nc = 0, cdir[16], ck[16];
                bool horsed = veh_horsed(v->kind), onGravel = roadSeg[t->seg].gravel;
                for (int pass = 0; pass < 2 && nc == 0; pass++)
                for (int s = 0; s < nRoadSeg && nc < 16; s++) {
                    if (s == t->seg || seg_n(s) < 2) continue;
                    if (horsed && roadSeg[s].gravel) continue;   // no carriages on the gravel
                    if (!horsed && onGravel && pass == 0 && !roadSeg[s].gravel) continue;   // a motor stays on the gravel if it can
                    if (vdist(seg_pt(s, 0), end) < 48) { cand[nc] = s; cdir[nc] = 1; ck[nc++] = 0; }
                    else if (vdist(seg_pt(s, seg_n(s) - 1), end) < 48 && nc < 16) { cand[nc] = s; cdir[nc] = -1; ck[nc++] = seg_n(s) - 1; }
                }
                if (nc) { int c = rand() % nc; t->seg = (short)cand[c]; t->dir = (signed char)cdir[c]; t->k = ck[c]; }
                else { t->dir = (signed char)-t->dir; t->k = t->k < 0 ? 1 : n - 2; if (t->k < 0) t->k = 0; }
                n = seg_n(t->seg);
            }
            tgt = seg_pt(t->seg, tr_clampi(t->k, 0, n - 1));
        }
        // an easy pace, slower in town; flat out when there's shooting
        const VehDef *d = &VDEF[v->kind];
        int tx = (int)(v->pos.x / TILE), ty = (int)(v->pos.y / TILE);
        bool town = tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && (tfl[ty][tx] & TF_TOWN);
        bool grv = roadSeg[t->seg].gravel;
        float want = t->panicT > 0 ? d->top * 0.95f : town ? fminf(grv ? 62 : 52, d->top * (grv ? 0.46f : 0.4f)) : d->top * (grv ? 0.54f : 0.45f);
        // wait for anybody standing in the road ahead (unless running for your life); townsfolk get a few
        // seconds to shift before the driver eases on past them
        Vector2 ahead = Vector2Add(v->pos, Vector2Scale(v->dir, 30));
        bool you = t->panicT <= 0 && P.veh < 0 && P.horse < 0 && vdist(P.pos, ahead) < 26;
        bool folk = false;
        for (int j = 0; j < MAX_ACT && !you && !folk && t->panicT <= 0 && t->waitT < 3; j++) {
            Actor *o = &act[j];
            if (j == t->a || !o->on || o->drive >= 0 || o->ride >= 0 || train_actor_hidden(j)) continue;
            if (fabsf(o->pos.x - ahead.x) < 22 && fabsf(o->pos.y - ahead.y) < 22) folk = true;
        }
        t->waiting = you || folk;
        if (folk) t->waitT += dt; else if (!you && t->waitT >= 3) { t->waitT += dt; if (t->waitT > 7) t->waitT = 0; } else t->waitT = 0;
        if (t->waiting) {
            want = 0;
            if ((t->honkT -= dt) <= 0 && dp < 160) { t->honkT = frange(3, 6); actor_say(a, veh_horsed(v->kind) ? "Whoa there! Mind the horses!" : "Out of the road!"); }
        } else if (t->waitT >= 3) want = fminf(want, 28);
        Vector2 dir = Vector2Normalize(Vector2Subtract(tgt, v->pos));
        drive_move(a, dir, want, dt);
        a->pos = v->pos;
        if (fabsf(v->dir.x) > 0.25f) v->face = v->dir.x > 0 ? 1 : -1;
    }
}

void traffic_debug(void) {
    fprintf(stderr, "ROADS %d segments, %d drivable points:", nRoadSeg, nRoadPts);
    for (int s = 0; s < nRoadSeg; s++) fprintf(stderr, " %d/%d", seg_n(s), roadSeg[s].b - roadSeg[s].a);
    fprintf(stderr, "\n");
    for (int i = 0; i < NTRAF; i++) {
        Traffic *t = &tr[i];
        if (!t->on) continue;
        Vehicle *v = &veh[t->v];
        int tx = (int)(v->pos.x / TILE), ty = (int)(v->pos.y / TILE);
        fprintf(stderr, "TRAF %d walking %d veh %d %s at %.0f,%.0f spd %.0f seg %d%s k %d/%d dir %d panic %.1f driver %s state %d dist %.0f ter %d\n", i, t->walking, t->v, VDEF[v->kind].name,
                v->pos.x / TILE, v->pos.y / TILE, v->spd, t->seg, roadSeg[t->seg].gravel ? "G" : "", t->k, roadSeg[t->seg].b - roadSeg[t->seg].a, t->dir, t->panicT, ADEF[act[t->a].type].name, act[t->a].state, vdist(v->pos, P.pos), ter[ty][tx]);
    }
}

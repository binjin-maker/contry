// Caravans: long strings of traders on foot, riders and covered wagons that walk the canyon road between
// Copperhead and Bonanza City, and now and then one that goes into the Back Country. Ride up friendly and the
// caravan master will trade. Start shooting and the column breaks: the guards fight and the rest run.
#include "game.h"

#define NCAR 3
#define CAR_MEM 14
#define CAR_SPD 30.f
enum { CM_MASTER, CM_GUARD, CM_WALK, CM_RIDE, CM_WAGON };
typedef struct { short a, v; unsigned char kind; float off, lat; bool looted; } CarMem;
typedef struct {
    bool on, spawned, broken;
    signed char route, dir;
    float s, wait, t;
    int n;
    CarMem m[CAR_MEM];
} Caravan;
static Caravan cars[NCAR];
static float cum[2][MAX_CROUTE], rlen[2];
static signed char holdOf[MAX_ACT];   // which caravan has each actor walking in its column, +1

static void routes_measure(void) {
    for (int r = 0; r < 2; r++) {
        cum[r][0] = 0;
        for (int i = 1; i < carRouteN[r]; i++) cum[r][i] = cum[r][i - 1] + vdist(carRoute[r][i - 1], carRoute[r][i]);
        rlen[r] = carRouteN[r] > 1 ? cum[r][carRouteN[r] - 1] : 0;
    }
}

static Vector2 route_at(int r, float s, Vector2 *tan) {
    int n = carRouteN[r];
    if (n < 2) { if (tan) *tan = (Vector2){1, 0}; return n ? carRoute[r][0] : (Vector2){0, 0}; }
    s = clampf(s, 0, rlen[r]);
    int lo = 0, hi = n - 1;
    while (hi - lo > 1) { int mid = (lo + hi) / 2; if (cum[r][mid] <= s) lo = mid; else hi = mid; }
    float seg = cum[r][hi] - cum[r][lo], t = seg > 0 ? (s - cum[r][lo]) / seg : 0;
    if (tan) *tan = Vector2Normalize(Vector2Subtract(carRoute[r][hi], carRoute[r][lo]));
    return Vector2Lerp(carRoute[r][lo], carRoute[r][hi], t);
}

// who walks where in the column, front to back
static void car_layout(Caravan *c) {
    static const unsigned char BIG[] = {CM_MASTER, CM_GUARD, CM_WALK, CM_WALK, CM_WAGON, CM_WALK, CM_RIDE, CM_WALK, CM_WAGON, CM_WALK, CM_WALK, CM_RIDE, CM_GUARD};
    static const unsigned char SMALL[] = {CM_MASTER, CM_GUARD, CM_WALK, CM_WAGON, CM_WALK, CM_RIDE, CM_WALK};
    const unsigned char *L = c->route == 0 ? BIG : SMALL;
    int n = c->route == 0 ? (int)sizeof BIG : (int)sizeof SMALL;
    float off = 0;
    c->n = n;
    for (int k = 0; k < n; k++) {
        CarMem *m = &c->m[k];
        if (k) off += L[k] == CM_WAGON || L[k - 1] == CM_WAGON ? 34 : L[k] == CM_RIDE || L[k] == CM_GUARD ? 26 : 20;
        *m = (CarMem){-1, -1, L[k], off, L[k] == CM_WAGON ? 0 : (k % 3 == 0 ? -5.f : k % 3 == 1 ? 5.f : 0), false};
    }
}

static float car_len(const Caravan *c) { return c->n ? c->m[c->n - 1].off : 0; }

static void car_start(Caravan *c, int route, float at, int dir) {
    memset(c, 0, sizeof *c);
    for (int k = 0; k < CAR_MEM; k++) c->m[k].a = c->m[k].v = -1;
    c->on = rlen[route] > 200;
    c->route = (signed char)route;
    c->dir = (signed char)dir;
    c->s = at;
    car_layout(c);
}

void caravans_init(void) {
    memset(holdOf, 0, sizeof holdOf);
    routes_measure();
    car_start(&cars[0], 0, rlen[0] * 0.3f, 1);
    car_start(&cars[1], 0, rlen[0] * 0.75f, -1);
    car_start(&cars[2], 1, rlen[1] * 0.5f, 1);
    cars[2].on = false; cars[2].t = 200;   // the back country sees one only now and then
}

bool caravan_holds(int ai) { return ai >= 0 && ai < MAX_ACT && holdOf[ai]; }
bool caravan_master(int ai) {
    if (!caravan_holds(ai)) return false;
    Caravan *c = &cars[holdOf[ai] - 1];
    return !c->broken && c->m[0].a == ai;
}

static Vector2 mem_pos(const Caravan *c, int k, Vector2 *tan) {
    float s = c->s - c->dir * c->m[k].off;
    Vector2 t;
    Vector2 p = route_at(c->route, s, &t);
    if (c->dir < 0) t = Vector2Negate(t);
    if (tan) *tan = t;
    return Vector2Add(p, (Vector2){-t.y * c->m[k].lat, t.x * c->m[k].lat});
}

static void mem_spawn(Caravan *c, int k) {
    static const short WALK[] = {AT_MAN1, AT_MAN2, AT_MINER, AT_WOMAN1, AT_WOMAN2, AT_SENORA, AT_MAN5, AT_MAN4};
    CarMem *m = &c->m[k];
    Vector2 p = mem_pos(c, k, NULL);
    int type = m->kind == CM_MASTER ? AT_RICH : m->kind == CM_GUARD ? (k & 1 ? AT_VAQUERO : AT_MAN3) : m->kind == CM_RIDE ? AT_MAN3 : m->kind == CM_WAGON ? AT_MAN2 : WALK[rand() % 8];
    int ai = actor_spawn(type, p);
    if (ai < 0) return;
    Actor *a = &act[ai];
    a->cash = irange(10, m->kind == CM_MASTER ? 160 : 45);
    if (m->kind == CM_MASTER) snprintf(a->name, sizeof a->name, "Caravan master");
    else if (m->kind == CM_GUARD) snprintf(a->name, sizeof a->name, "Caravan guard");
    else if (m->kind == CM_WAGON) snprintf(a->name, sizeof a->name, "Teamster");
    else snprintf(a->name, sizeof a->name, "Trader");
    if (m->kind == CM_GUARD || m->kind == CM_RIDE) {
        int h = horse_spawn(1 + rand() % 4, p, HO_NPC);
        if (h >= 0) { a->mount = (short)h; horses[h].rider = ai; }
    }
    if (m->kind == CM_WAGON) {
        int v = veh_spawn(VK_WAGON, p, 3);
        if (v >= 0) { veh[v].driver = ai; a->drive = (short)v; m->v = (short)v; }
    }
    m->a = (short)ai;
    holdOf[ai] = (signed char)(c - cars + 1);
}

static void mem_free(Caravan *c, int k, bool remove) {
    CarMem *m = &c->m[k];
    if (m->a >= 0) {
        Actor *a = &act[m->a];
        holdOf[m->a] = 0;
        if (remove && a->on && a->state != AS_TIED && a->state != AS_CARRIED && a->state != AS_JAILED) {
            if (a->mount >= 0) { horses[a->mount].on = false; a->mount = -1; }
            a->on = false;
        }
    }
    if (m->v >= 0 && remove && veh[m->v].on && m->v != P.veh && m->v != P.myVeh) veh[m->v].on = false;
    m->a = -1;
    if (remove) m->v = -1;
}

static void car_despawn(Caravan *c) {
    for (int k = 0; k < c->n; k++) mem_free(c, k, true);
    c->spawned = false;
}

// the column breaks: whoever has a gun turns on whoever started it, the rest run for it
static void car_break(Caravan *c, bool byPlayer) {
    if (c->broken) return;
    c->broken = true;
    for (int k = 0; k < c->n; k++) {
        CarMem *m = &c->m[k];
        if (m->a < 0) continue;
        Actor *a = &act[m->a];
        holdOf[m->a] = 0;
        if (m->v >= 0 && veh[m->v].on) {
            Vehicle *v = &veh[m->v];
            v->spd = 0;
            if (v->driver == m->a) { v->driver = -1; a->drive = -1; a->pos = find_free((Vector2){v->pos.x - 14, v->pos.y + 6}, 30); }
        }
        if (!a->on || !a->alive) continue;
        if (m->kind == CM_GUARD) {
            if (byPlayer) { a->flags |= AF_ANGRY; actor_alert(a, P.pos); }
            else { a->state = AS_IDLE; a->stT = 3; }   // the guards hold their ground and watch
        } else { a->state = AS_FLEE; a->stT = frange(8, 14); a->lastSeen = P.pos; }
    }
    if (byPlayer) ui_msg("The caravan scatters!");
}

void caravan_noise(Vector2 p, float r) {
    for (int i = 0; i < NCAR; i++) {
        Caravan *c = &cars[i];
        if (!c->on || !c->spawned || c->broken) continue;
        for (int k = 0; k < c->n; k++) {
            int ai = c->m[k].a;
            if (ai >= 0 && vdist(act[ai].pos, p) < fminf(r, 240)) { car_break(c, false); break; }
        }
    }
}

int caravan_wagon_near(Vector2 p) {
    for (int i = 0; i < NCAR; i++) {
        Caravan *c = &cars[i];
        if (!c->on || !c->spawned || !c->broken) continue;
        for (int k = 0; k < c->n; k++) {
            CarMem *m = &c->m[k];
            if (m->kind != CM_WAGON || m->looted || m->v < 0 || !veh[m->v].on || veh[m->v].driver != -1) continue;
            if (vdist(veh[m->v].pos, p) < 34) return m->v;
        }
    }
    return -1;
}

void caravan_loot(int vi) {
    for (int i = 0; i < NCAR; i++)
        for (int k = 0; k < cars[i].n; k++) {
            CarMem *m = &cars[i].m[k];
            if (m->v != vi || m->looted) continue;
            m->looted = true;
            Vector2 at = veh[vi].pos;
            int amt = (int)(irange(110, 220) * region_tier(at) * (1 + 0.05f * outlaw_rank_i()));
            cash_burst((Vector2){P.pos.x, P.pos.y + 4}, amt);
            loot_add(amt);
            pickup_add(PK_AMMO_P + rand() % 3, (Vector2){P.pos.x - 8, P.pos.y + 6}, 0);
            if (rand() % 2) pickup_add(PK_TONIC, (Vector2){P.pos.x + 8, P.pos.y + 6}, 0);
            if (rand() % 3 == 0) pickup_add(PK_GOLD, (Vector2){P.pos.x, P.pos.y + 10}, 0);
            crime(CR_COACH, at);
            sfx(SFX_chest, 0.6f, 0.9f);
            part_burst((Vector2){at.x, at.y - 10}, 10, 60, 0.4f, 1.5f, rgba(220, 210, 180, 255), PA_DOT);
            return;
        }
}

// how close the player is to any part of the column
static float car_dist(const Caravan *c) {
    float best = 1e9f, L = car_len(c);
    for (float o = 0; o <= L + 1; o += 40) {
        Vector2 p = route_at(c->route, c->s - c->dir * o, NULL);
        best = fminf(best, vdist(p, P.pos));
    }
    return best;
}

static void car_place(Caravan *c, float dt, bool moving) {
    for (int k = 0; k < c->n; k++) {
        CarMem *m = &c->m[k];
        if (m->a < 0) continue;
        Actor *a = &act[m->a];
        if (!a->on || !a->alive || a->hp < a->hpMax - 0.5f || a->state == AS_TIED || a->state == AS_DOWN || a->state == AS_CARRIED) {
            // somebody in the column got hurt: that's a fight
            car_break(c, true);
            return;
        }
        if (a->state == AS_SURRENDER || a->state == AS_COWER || a->state == AS_FLEE || (a->flags & AF_ANGRY)) {
            // a gun in somebody's face: everybody else scatters
            car_break(c, false);
            return;
        }
        Vector2 tan, p = mem_pos(c, k, &tan);
        // the wagons pull the team, the riders their horses: everybody moves along the road at a walk
        Vector2 vel = moving ? Vector2Scale(tan, CAR_SPD) : (Vector2){0, 0};
        if (m->v >= 0 && veh[m->v].on) {
            Vehicle *v = &veh[m->v];
            v->pos = p; v->dir = tan; v->spd = moving ? CAR_SPD : 0; v->drvT = 0;
            if (fabsf(tan.x) > 0.2f) v->face = tan.x > 0 ? 1 : -1;
            a->pos = p;
        } else {
            a->pos = p;
            a->vel = vel;
            if (fabsf(tan.x) > 0.2f && moving) a->face = tan.x > 0 ? 1 : -1;
            if (moving) a->animT += dt;
            if (a->mount >= 0) { Horse *h = &horses[a->mount]; h->pos = p; h->vel = vel; if (moving) h->animT += dt * CAR_SPD * 0.075f; if (fabsf(tan.x) > 0.2f) h->face = a->face; }
            a->state = AS_IDLE; a->stT = 5;
        }
    }
}

void caravans_update(float dt) {
    if (!worldReady || G.state != ST_PLAY || worldCountry) return;   // Overland has no caravans
    for (int i = 0; i < NCAR; i++) {
        Caravan *c = &cars[i];
        if (!c->on) {
            // a new caravan sets out from one end of the road after a while
            if (c->t > 0 && (c->t -= dt) > 0) continue;
            int r = i == 2 ? 1 : 0;
            if (rlen[r] < 200) continue;
            int dir = rand() & 1 ? 1 : -1;
            car_start(c, r, dir > 0 ? 0 : rlen[r], dir);
            continue;
        }
        float d = car_dist(c);
        if (c->broken) {
            if (d > 1150) { car_despawn(c); c->on = false; c->t = frange(240, 420); }
            continue;
        }
        // walk on, or rest at the end of the road and turn round; the column stops while you deal with the master
        int ta = talk_actor();
        bool dealing = (ta >= 0 && holdOf[ta] == i + 1) || (ui_caravan_open() && c->spawned && car_dist(c) < 200);
        bool moving = c->wait <= 0 && !dealing;
        if (dealing) {
        } else if (c->wait > 0) {
            if ((c->wait -= dt) <= 0) { c->dir = (signed char)-c->dir; c->s = c->dir > 0 ? 0 : rlen[c->route]; }
        } else {
            c->s += c->dir * CAR_SPD * dt;
            float end = c->dir > 0 ? rlen[c->route] + car_len(c) : -car_len(c);
            if (c->dir > 0 ? c->s >= end : c->s <= end) { c->s = end; c->wait = frange(70, 130); moving = false; }
        }
        if (!c->spawned && d < 760) {
            for (int k = 0; k < c->n; k++) mem_spawn(c, k);
            c->spawned = true;
        } else if (c->spawned && d > 1150) car_despawn(c);
        if (c->spawned) car_place(c, dt, moving);
        // the back country caravan goes home after one trip
        if (i == 2 && !c->spawned && c->wait > 0) { c->on = false; c->t = frange(500, 900); }
    }
}

void caravans_map(float mx, float my, float sc) {
    if (worldCountry) return;
    for (int i = 0; i < NCAR; i++) {
        const Caravan *c = &cars[i];
        if (!c->on || c->broken) continue;
        Vector2 p = route_at(c->route, c->s - c->dir * car_len(c) * 0.5f, NULL);
        int x = (int)(mx + p.x / TILE * sc), y = (int)(my + p.y / TILE * sc);
        DrawRectangle(x - 2, y - 2, 5, 5, rgba(20, 12, 28, 255));
        DrawRectangle(x - 1, y - 1, 3, 3, rgba(232, 220, 188, 255));
    }
}

void caravans_debug(int tp) {
    if (tp >= 100) {   // stand by caravan tp-100's first wagon
        Caravan *c = &cars[tp - 100];
        for (int k = 0; k < c->n; k++) if (c->m[k].v >= 0 && veh[c->m[k].v].on) { P.pos = find_free((Vector2){veh[c->m[k].v].pos.x + 4, veh[c->m[k].v].pos.y + 12}, 30); update_camera(0, true); break; }
        return;
    }
    for (int i = 0; i < NCAR; i++) {
        Caravan *c = &cars[i];
        Vector2 p = route_at(c->route, c->s, NULL);
        int alive = 0;
        for (int k = 0; k < c->n; k++) alive += c->m[k].a >= 0 && act[c->m[k].a].on;
        fprintf(stderr, "CARAVAN %d on %d route %d dir %d s %.0f/%.0f at %.0f,%.0f spawned %d broken %d wait %.0f t %.0f members %d/%d dist %.0f\n",
                i, c->on, c->route, c->dir, c->s, rlen[c->route], p.x / TILE, p.y / TILE, c->spawned, c->broken, c->wait, c->t, alive, c->n, car_dist(c));
        if (tp == i && c->on) {
            Vector2 tan, q = route_at(c->route, c->s + c->dir * 90, &tan);
            P.pos = find_free((Vector2){q.x + tan.y * 30, q.y - tan.x * 30}, 60);
            update_camera(0, true);
        }
    }
}

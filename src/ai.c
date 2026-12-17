#include "game.h"

static bool townHorses[NTOWN], poiOn[MAX_POI];
bool spawnNow = true;
static const char *HOWDY[] = {"Howdy.", "Howdy, stranger.", "Fine day.", "Stranger.", "Hot one today.", "Dust gets in everything.", "Watch for rattlers.", "Stay out of trouble."};
static const char *HOWDY_OV[] = {"Howdy.", "Cold enough for you?", "Stranger.", "Mind the ice.", "Snow's coming in again.", "Keep your feet dry.", "Wolves about tonight.", "Stay warm, mister."};
static const char *HOWDY_RAIN[] = {"Howdy.", "Wet one today.", "Rain at last.", "Stranger.", "Good for the grass, anyhow.", "Mind the mud."};
static const char *COLD[] = {"Keep walking.", "I don't want trouble.", "You're that outlaw...", "Leave me be.", "Sheriff's watching you."};
static const char *WARM[] = {"That's the bounty hunter!", "Thank you kindly.", "Town's safer with you around.", "Good to see you, friend."};
static const char *TAUNT[] = {"Get 'em!", "You're dead, stranger!", "Fill 'em with lead!", "Over there!", "Wrong camp, friend!", "Smoke 'em out!"};
static const char *LAWBARK[] = {"Drop it!", "Hands where I can see 'em!", "Stop right there!", "In the name of the law!", "Give it up!"};

static inline Vector2 eye(Actor *a) { return (Vector2){a->pos.x, a->pos.y - (a->mount >= 0 ? 14 : a->drive >= 0 || a->ride >= 0 ? 12 : 6)}; }
static inline Vector2 peye(void) { return (Vector2){P.pos.x, P.pos.y - (P.horse >= 0 ? 14 : 6)}; }

void actor_alert(Actor *a, Vector2 at) {
    if (a->state == AS_DEAD || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_DOWN || a->state == AS_SURRENDER || a->state == AS_JAILED) return;
    a->lastSeen = at;
    if (a->state != AS_FIGHT) {
        a->state = AS_FIGHT;
        a->reactT = ADEF[a->type].react * frange(0.7f, 1.2f);
        a->seeT = 0;
        a->stT = 0;
    }
}

void noise_at(Vector2 p, float r, bool gun) {
    if (gun) { caravan_noise(p, r); traffic_noise(p, r); }
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || a->state == AS_DEAD || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_DOWN || a->state == AS_JAILED) continue;
        float d = vdist(a->pos, p);
        if (d > r) continue;
        if (a->faction == FA_ANIMAL) {
            if (gun && (a->type == AT_COW || a->type == AT_CHICKEN || a->type == AT_COYOTE || a->type == AT_RABBIT || a->type == AT_PRONGHORN) && d < r * 0.6f) { a->state = AS_FLEE; a->stT = frange(5, 8); a->lastSeen = p; }
            continue;
        }
        if (actor_hostile(a)) {
            if (a->state != AS_FIGHT && a->state != AS_HUNT) { a->state = AS_HUNT; a->lastSeen = p; a->stT = 12; a->reactT = ADEF[a->type].react; }
            continue;
        }
        if (a->faction == FA_CIV && d < r * 0.55f && a->state != AS_COWER) {
            a->lastSeen = p;
            bool inside = a->bld >= 0 && bldAt[(int)(a->pos.y / TILE)][(int)(a->pos.x / TILE)];
            if (inside) { if (P.curBld == a->bld) { a->state = AS_COWER; a->stT = 5; a->vel = (Vector2){0, 0}; } }
            else { a->state = AS_FLEE; a->stT = frange(5, 8); if (a->barkT <= 0 && rand() % 3 == 0) actor_say(a, gun ? "Gunfire!" : "Help!"); }
        }
    }
    for (int i = 0; i < MAX_HORSE; i++) {
        Horse *h = &horses[i];
        if (gun && h->on && h->rider == -1 && h->owner == HO_WILD && vdist(h->pos, p) < r * 0.6f) h->spook = 3;
    }
}

void actor_down(Actor *a) {
    if (a->mount >= 0) rider_dismount(a);
    if (a->drive >= 0) driver_exit(a);
    if (a->ride >= 0) passenger_exit(a);
    a->state = AS_DOWN;
    a->stT = a->koed ? 18 : 16;
    a->vel = (Vector2){0, 0};
    a->roped = 0;
    if (!a->koed) actor_say(a, "Don't shoot! I'm done!");
    if (a->flags & AF_TARGET) ui_hint(4, "Your bounty is down. Hold E to hogtie and bring them in alive - or finish it for half the reward.");
}

void actor_die(Actor *a, bool byPlayer) {
    if (a->state == AS_DEAD) return;
    int idx = (int)(a - act);
    bool wasTarget = (a->flags & AF_TARGET) != 0;
    if (a->mount >= 0) rider_dismount(a);
    if (a->drive >= 0) driver_exit(a);
    if (a->ride >= 0) passenger_exit(a);
    if (P.carry == idx) P.carry = -1;
    if (P.holdupTgt == idx) P.holdupTgt = -1;
    a->state = AS_DEAD;
    a->t = a->faction == FA_ANIMAL ? 100 : 45;
    a->vel = (Vector2){0, 0};
    a->alive = false;
    a->roped = 0;
    const ActorDef *d = &ADEF[a->type];
    sfx_at(a->faction == FA_ANIMAL ? SFX_die_mon : SFX_die_hum, a->pos, 0.5f, frange(0.9f, 1.1f));
    if (a->spawn >= 0) spawns[a->spawn].deadUntil = G.day + (a->faction == FA_OUTLAW ? 3.0f : a->faction == FA_LAW ? 1.5f : 2.0f);
    if (a->faction != FA_ANIMAL && !(a->flags & AF_NOLOOT)) {
        if (a->cash > 0) cash_burst(a->pos, a->cash);
        if ((d->flags & AF_ARMED) && rand() % 100 < 50) pickup_add(PK_AMMO_P + WDEF[d->wpn].ammo % 3, a->pos, 0);
        if (rand() % 100 < 5 + (wasTarget ? 60 : 0)) pickup_add(PK_TONIC, a->pos, 0);
        if (a->type == AT_DYNAMITER && rand() % 2) pickup_add(PK_DYN, a->pos, 0);
    }
    if (byPlayer) {
        if (a->faction != FA_ANIMAL) G.kills++;   // the tally in the journal is men, not game
        P.eye = fminf(P.eyeMax, P.eye + (a->faction != FA_ANIMAL ? 12 : animal_prey(a->type) ? 3 : 8));
        if (a->faction == FA_OUTLAW && a->town != TN_PERDITION) honor_add(1);
        if (a->flags & AF_RAIDER) train_raid_kill(a);
    }
    if (wasTarget) bounty_target_down(a, true);
}

static bool body_blocked(const Actor *a, Vector2 p) {
    if (a->mount < 0) return blocked_at(p, 4);
    return blocked_at(p, 6) || bldAt[(int)floorf(p.y / TILE)][(int)floorf(p.x / TILE)];
}

static bool way_open(const Actor *a, float ang) {
    Vector2 d = {cosf(ang), sinf(ang)};
    return !body_blocked(a, (Vector2){a->pos.x + d.x * 5, a->pos.y + d.y * 5}) && !body_blocked(a, (Vector2){a->pos.x + d.x * 10, a->pos.y + d.y * 10});
}

// Something in the way: swing round it on one side and stay on that side until past it.
static Vector2 steer(Actor *a, Vector2 dir, float dt) {
    if (!dir.x && !dir.y) return dir;
    float base = atan2f(dir.y, dir.x);
    if (a->avoidT > 0) a->avoidT -= dt;
    if (a->avoidT <= 0) a->avoidSide = 0;
    if (way_open(a, base)) return dir;
    if (!a->avoidSide) {
        int pick = 0;
        for (int k = 1; k <= 5 && !pick; k++) {
            bool l = way_open(a, base - k * 0.55f), r = way_open(a, base + k * 0.55f);
            if (l && r) pick = a->strafeDir >= 0 ? 1 : -1;
            else if (l) pick = -1;
            else if (r) pick = 1;
        }
        if (!pick) return dir;
        a->avoidSide = (signed char)pick;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int k = 1; k <= 5; k++) {
            float ang = base + a->avoidSide * k * 0.55f;
            if (way_open(a, ang)) { a->avoidT = 0.6f; return (Vector2){cosf(ang), sinf(ang)}; }
        }
        a->avoidSide = (signed char)-a->avoidSide;
    }
    return dir;
}

static void move_actor(Actor *a, Vector2 dir, float spd, float dt) {
    if (a->drive >= 0) { drive_move(a, dir, spd, dt); return; }
    if (a->ride >= 0) { a->vel = (Vector2){0, 0}; return; }
    float r = a->mount >= 0 ? 6 : 4;
    if (a->roped > 0) { a->vel = (Vector2){0, 0}; return; }   // on the end of a rope: going nowhere
    if (spd > 1) dir = steer(a, dir, dt);
    Vector2 want = Vector2Scale(dir, spd);
    a->vel = Vector2Lerp(a->vel, want, clampf(dt * (a->mount >= 0 ? 4 : 10), 0, 1));
    Vector2 before = a->pos;
    if (a->mount >= 0) move_ride(&a->pos, Vector2Scale(a->vel, dt), r);
    else move_circle(&a->pos, Vector2Scale(a->vel, dt), r);
    if (a->mount >= 0 && bldAt[(int)floorf(a->pos.y / TILE)][(int)floorf(a->pos.x / TILE)]) a->pos = before;
    if (Vector2Length(a->vel) > 8) a->animT += dt;
}

static Vector2 path_to(Actor *a, Vector2 dst, bool toPlayer);
// walk somewhere on your own two feet, round whatever is in the way
void actor_walk_to(Actor *a, Vector2 dst, float dt) { move_actor(a, path_to(a, dst, false), ADEF[a->type].speed * 0.9f, dt); }

static Vector2 path_to(Actor *a, Vector2 dst, bool toPlayer) {
    Vector2 d;
    float r = a->mount >= 0 ? 6.3f : 4.3f;
    if (toPlayer && !walk_clear_r(a->pos, dst, r) && flow_dir_r(a->pos, r, &d)) return d;
    float len = vdist(a->pos, dst);
    if (len < 0.5f) return (Vector2){0, 0};
    return (Vector2){(dst.x - a->pos.x) / len, (dst.y - a->pos.y) / len};
}

// Walk to a spot by a planned route, re-planning now and then and when the way turns out shut. True once there.
bool ai_walk_to(Actor *a, Vector2 dst, float spd, float dt) {
    if (vdist(a->pos, dst) < 6) { a->pathState = 0; return true; }
    a->pathT -= dt;
    bool stale = a->pathState == 0 || vdist(a->pathDst, dst) > 10 || a->pathT <= 0;
    if (stale && navBudget > 0) {
        navBudget--;
        a->pathN = (unsigned char)nav_find(a->pos, dst, a->pathX, a->pathY, NAV_MAX);
        a->pathI = 0; a->pathDst = dst;
        a->pathState = a->pathN ? 1 : 2;
        a->pathT = a->pathN ? frange(7, 11) : frange(2, 4);
    }
    Vector2 tgt = dst;
    if (a->pathState == 1 && a->pathI < a->pathN) {
        tgt = (Vector2){a->pathX[a->pathI] * TILE + 8.f, a->pathY[a->pathI] * TILE + 8.f};
        if (vdist(a->pos, tgt) < 5) {
            a->pathI++;
            if (a->pathI >= a->pathN) { a->pathState = 0; tgt = dst; }   // end of what was planned: plan the rest, or it is the last few steps
            else tgt = (Vector2){a->pathX[a->pathI] * TILE + 8.f, a->pathY[a->pathI] * TILE + 8.f};
        }
    }
    float len = vdist(a->pos, tgt);
    Vector2 before = a->pos;
    move_actor(a, len > 0.5f ? (Vector2){(tgt.x - a->pos.x) / len, (tgt.y - a->pos.y) / len} : (Vector2){0, 0}, spd, dt);
    if (vdist(before, a->pos) < spd * dt * 0.25f) { a->pathT -= dt * 4; }   // leaning on something: look again sooner
    return false;
}

// ride or run somewhere that keeps moving: straight at it while the way is clear, round by a planned route when not
void ai_ride_to(Actor *a, Vector2 dst, float spd, float dt) {
    float r = a->mount >= 0 ? 6.3f : 4.3f, d = vdist(a->pos, dst);
    if (d < 4) { a->vel = (Vector2){0, 0}; return; }
    if (walk_clear_r(a->pos, dst, r)) { a->pathState = 0; move_actor(a, (Vector2){(dst.x - a->pos.x) / d, (dst.y - a->pos.y) / d}, fminf(spd, d * 3), dt); return; }
    Vector2 q = a->pathState ? a->pathDst : dst;
    if (vdist(q, dst) > 40) q = dst;   // only plan again once the target has moved off a fair way
    ai_walk_to(a, q, spd, dt);
}

void ai_debug(Actor *a, char *out, int n) {
    extern int flow_dist_at(int tx, int ty);
    Vector2 d = {0, 0};
    bool wc = walk_clear_r(a->pos, P.pos, a->mount >= 0 ? 6.3f : 4.3f), fl = flow_dir(a->pos, &d);
    Vector2 p = path_to(a, P.pos, true);
    snprintf(out, n, "walkclear %d flow %d (%.2f,%.2f) path (%.2f,%.2f) fdist %d open %d avoid %d/%.2f vel %.1f,%.1f seeT %.1f stT %.1f lastSeen d %.0f los %d stun %.1f roped %.1f blockedHere %d", wc, fl, d.x, d.y, p.x, p.y,
             flow_dist_at((int)(a->pos.x / TILE), (int)(a->pos.y / TILE)), way_open(a, atan2f(p.y, p.x)), a->avoidSide, a->avoidT, a->vel.x, a->vel.y, a->seeT, a->stT, vdist(a->pos, a->lastSeen), a->sees, a->stun, a->roped, body_blocked(a, a->pos));
}

static void ai_civ(Actor *a, float dt) {
    const ActorDef *d = &ADEF[a->type];
    Spawn *s = a->spawn >= 0 ? &spawns[a->spawn] : NULL;
    bool stay = a->role != RO_NONE || (s && (s->flags & (SF_INSIDE | SF_SIT)));
    switch (a->state) {
    case AS_IDLE: case AS_SIT: {
        if (a->extT > 0) { a->extT -= dt; break; }
        a->vel = (Vector2){0, 0};
        a->stT -= dt;
        float dp = vdist(a->pos, P.pos);
        // somebody sitting in a vehicle (yours or anyone's) isn't out on the street saying howdy
        if (a->ride >= 0 || a->drive >= 0) dp = 1e9f;
        if (a->role != RO_NONE && dp < 60) a->face = P.pos.x >= a->pos.x ? 1 : -1;
        if (dp < 40 && a->barkT <= 0 && a->faction == FA_OUTLAW && a->town == TN_HOLE && frand() < dt * 0.3f) {
            static const char *HOLE[] = {"Keep that iron holstered, friend.", "Nobody draws inside the wall.", "Law can't touch you in here. Remember that's true of everybody.", "Welcome to the Hole.", "Running from something? Everybody here is.", "Drinks are on whoever's richest. Looks like you."};
            static const char *HOLEK[] = {"Heard what you did. Drinks are on you.", "The famous one. Don't let it go to your head in here.", "You're welcome in the Hole any time."};
            if (notorious() && rand() % 2) actor_say(a, HOLEK[rand() % 3]); else actor_say(a, HOLE[rand() % 6]);
            a->barkT = 12;
        }
        if (dp < 40 && a->barkT <= 0 && a->faction == FA_OUTLAW && !outlaw_town(a->town) && notorious() && frand() < dt * 0.3f) {
            static const char *KNOWN[] = {"Didn't think we'd see you out here.", "That's the one did the bank job.", "You're welcome at our fire.", "Heard you're worth more than all of us put together.", "Keep that iron holstered, friend.", "Easy, boys. That's the %s."};
            int k = rand() % 6;
            actor_say(a, k == 5 ? TextFormat(KNOWN[5], outlaw_rank()) : KNOWN[k]);
            a->barkT = 10;
        }
        if (dp < 34 && a->barkT <= 0 && a->faction == FA_CIV && a->type != AT_COW && a->type != AT_CHICKEN && frand() < dt * 0.25f && G.heat == 0) {
            if (P.masked && a->town < NTOWN && !towns[a->town].lawless) actor_say(a, "Why the mask, mister?");
            else if (!P.masked && (G.honor <= -30 || G.bounty > 100 || notorious())) actor_say(a, COLD[rand() % 5]);
            else if (G.honor >= 35 && rand() % 2) actor_say(a, WARM[rand() % 4]);
            else actor_say(a, worldCountry ? HOWDY_OV[rand() % 8] : weather_amount() > 0.12f ? HOWDY_RAIN[rand() % 6] : HOWDY[rand() % 8]);
            a->barkT = 9;
        }
        if (taxi_holds((int)(a - act))) break;   // waiting on a ride, or walking over to one
        if (town_stroller(a)) { town_routine(a, dt); break; }
        if (a->stT <= 0) {
            if (stay) {
                a->stT = frange(2, 5);
                if (a->role == RO_NONE && rand() % 3 == 0) a->face = -a->face;
                if (vdist(a->pos, a->home) > 7) a->state = AS_RETURN;
            } else {
                a->state = AS_WANDER;
                float rx = a->town < NTOWN ? 70 : 34, ry = a->town < NTOWN ? 20 : 26;
                a->tgt = (Vector2){a->home.x + frange(-rx, rx), a->home.y + frange(-ry, ry)};
                a->stT = frange(3, 7);
            }
        }
    } break;
    case AS_WANDER: {
        if (town_stroller(a)) { town_routine(a, dt); break; }
        a->stT -= dt;
        Vector2 before = a->pos;
        move_actor(a, path_to(a, a->tgt, false), d->speed * 0.45f, dt);
        if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
        if (vdist(a->pos, a->tgt) < 5 || a->stT <= 0 || vdist(before, a->pos) < d->speed * 0.1f * dt) { a->state = AS_IDLE; a->stT = frange(1, 4); }
    } break;
    case AS_FLEE: {
        a->stT -= dt;
        Vector2 away = Vector2Subtract(a->pos, a->lastSeen);
        float len = Vector2Length(away);
        away = len > 1 ? Vector2Scale(away, 1 / len) : (Vector2){1, 0};
        Vector2 before = a->pos;
        move_actor(a, away, d->speed * 1.35f, dt);
        if (vdist(before, a->pos) < 4 * dt) { float ang = atan2f(away.y, away.x) + (a->strafeDir > 0 ? 1.3f : -1.3f); move_actor(a, vpolar(ang, 1), d->speed * 1.35f, dt); }
        if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
        if (a->stT <= 0) { a->state = a->faction == FA_ANIMAL ? AS_IDLE : AS_RETURN; a->stT = a->faction == FA_ANIMAL ? frange(1, 3) : 0; if (a->faction == FA_ANIMAL) a->home = a->pos; }
    } break;
    case AS_COWER:
        a->vel = (Vector2){0, 0};
        a->stT -= dt;
        if (a->stT <= 0) { a->state = AS_IDLE; a->stT = 2; }
        break;
    case AS_RETURN: {
        if (town_stroller(a)) { town_routine(a, dt); break; }
        a->stT += dt;
        if (ai_walk_to(a, a->home, d->speed * 0.7f, dt)) { a->state = AS_IDLE; a->stT = 2; break; }
        if (0) move_actor(a, path_to(a, a->home, false), d->speed * 0.7f, dt);
        if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
        if (vdist(a->pos, a->home) < 6) { a->state = AS_IDLE; a->stT = 2; }
        else if (a->stT > 9 && !on_screen(a->pos, 10) && !on_screen(a->home, 10)) { a->pos = a->home; a->state = AS_IDLE; a->stT = 1; }
    } break;
    default: a->state = AS_IDLE; break;
    }
}

static void shoot(Actor *a, float ang, float mul) {
    const ActorDef *d = &ADEF[a->type];
    Vector2 h = actor_hand(a);
    const WeaponDef *w = &WDEF[d->wpn];
    Vector2 m = Vector2Add(h, vpolar(ang, WMUZ[w->ws][0] + 1.f));
    if (!line_clear(eye(a), m)) m = h;
    fire_weapon(d->wpn, m, ang, (int)(a - act), true, mul);
    a->recoil = 1;
    a->mag--;
}

static void boss_logic(Actor *a, float dt, float dist, bool los) {
    int idx = (int)(a - act);
    float hpf = a->hp / a->hpMax;
    G.bossT = 4;
    G.bossType = a->type;
    a->abT -= dt;
    if (los && !a->introd) {
        a->introd = true;
        const Bounty *b = a->bounty >= 0 && a->bounty < MAX_BOUNTY ? &bounties[a->bounty] : NULL;
        if (b && b->crime) ui_banner(a->name, TextFormat("%s  -  $%d", b->crime, b->reward));
    }
    if (a->stun > 0 || a->roped > 0) return; // no tricks while roped or reeling
    switch (a->type) {
    case AT_PETE:
        a->speedMul = hpf < 0.25f ? 0.85f : hpf < 0.55f ? 1.1f : 1;
        if (hpf < 0.55f && a->phase == 0) { a->phase = 1; actor_say(a, "I ain't hangin' for this!"); }
        break;
    case AT_DOLORES:
        if (los && a->abT <= 0 && dist < 210) {
            int n = hpf < 0.5f ? 3 : 1;
            for (int k = 0; k < n; k++) throw_dynamite(actor_hand(a), (Vector2){P.pos.x + P.vel.x * 0.5f + (k - n / 2) * 34.f, P.pos.y + P.vel.y * 0.5f + frange(-14, 14)}, false);
            a->abT = hpf < 0.5f ? 2.0f : 1.7f;
            a->recoil = 1;
            if (rand() % 3 == 0) actor_say(a, "Catch!");
        }
        break;
    case AT_MADDOG:
        if (hpf < 0.6f && a->phase == 0) {
            a->phase = 1;
            actor_say(a, "You'll never take me!");
            int h = horse_spawn(5, find_free((Vector2){a->pos.x + 14, a->pos.y}, 40), HO_NPC);
            if (h >= 0) { a->mount = (short)h; horses[h].rider = idx; a->pos = horses[h].pos; }
        }
        break;
    case AT_PREACHER:
        if (hpf < 0.5f && a->phase == 0) {
            a->phase = 1;
            actor_say(a, "Brothers! Deliver me!");
            for (int k = 0; k < 3; k++) { int ai = actor_spawn(AT_RIFLEMAN, find_free((Vector2){a->pos.x + (k - 1) * 40.f, a->pos.y + 50}, 60)); if (ai >= 0) { act[ai].flags |= AF_ANGRY; actor_alert(&act[ai], P.pos); } }
        }
        break;
    case AT_ROSA:
        if (a->abT <= 0 && los && dist < 150 && a->stun <= 0) { a->abT = 2.6f; a->knock = vpolar(angle_to(a->pos, P.pos) + (a->strafeDir > 0 ? 1.57f : -1.57f), 260); a->flash = 0.1f; a->stT = 0.3f; }
        break;
    case AT_CRANE:
        if (hpf < 0.66f && a->phase == 0) {
            a->phase = 1;
            actor_say(a, "Vultures! To me!");
            ui_banner("REINFORCEMENTS", "Riders at the gate");
            for (int k = 0; k < 4; k++) {
                Vector2 p = find_free((Vector2){(roostGateX + 1) * TILE + (k - 1.5f) * 22, (roostGateY + 4) * TILE}, 60);
                int ai = actor_spawn(k & 1 ? AT_RIFLEMAN : AT_BANDIT, p);
                if (ai < 0) continue;
                int h = horse_spawn(1 + k % 3, p, HO_NPC);
                if (h >= 0) { act[ai].mount = (short)h; horses[h].rider = ai; }
                act[ai].flags |= AF_ANGRY;
                actor_alert(&act[ai], P.pos);
            }
        }
        if (hpf < 0.33f && a->phase == 1) { a->phase = 2; actor_say(a, "I built this territory!"); a->speedMul = 1.3f; }
        if (los && a->abT <= 0 && dist < 230) {
            int n = a->phase == 2 ? 4 : 2;
            for (int k = 0; k < n; k++) throw_dynamite(actor_hand(a), (Vector2){P.pos.x + frange(-40, 40), P.pos.y + frange(-34, 34)}, false);
            a->abT = a->phase == 2 ? 2.8f : 4.2f;
        }
        break;
    }
}

static void ai_gun(Actor *a, float dt) {
    const ActorDef *d = &ADEF[a->type];
    bool mounted = a->mount >= 0 || a->drive >= 0 || a->ride >= 0, law = a->faction == FA_LAW;
    float dist = vdist(a->pos, P.pos);
    if (law && surrendering()) {
        if (a->ride >= 0) passenger_exit(a);
        if (a->barkT <= 0) { static const char *H[] = {"Keep 'em where I can see 'em!", "Easy now. Don't you move.", "Smart choice, partner."}; actor_say(a, H[rand() % 3]); a->barkT = 6; }
        a->state = AS_HUNT;
        a->aim += wrap_pi(angle_to(a->pos, P.pos) - a->aim) * clampf(dt * 6, 0, 1);
        a->face = cosf(a->aim) >= 0 ? 1 : -1;
        if (dist < 16) { player_arrest(); return; }
        move_actor(a, path_to(a, P.pos, true), (a->drive >= 0 ? drive_speed(a) * 0.4f : a->mount >= 0 ? BREED[horses[a->mount].breed].speed : d->speed) * 0.7f, dt);
        return;
    }
    // an outlaw after somebody on a horse or in a motor: some of them run for a horse and give chase
    if (a->faction == FA_OUTLAW && !mounted && (a->state == AS_FIGHT || a->state == AS_HUNT) && (P.horse >= 0 || P.veh >= 0) && actor_hostile(a) && !(d->flags & AF_STATIC) && a->bld < 0 && a->roped <= 0 && a->stun <= 0) {
        int idx = (int)(a - act);
        if (!(a->flags & AF_CHASER) && dist > 110) {
            a->flags |= AF_CHASER;
            if (rand() % 100 < 45) {
                int hb = -1; float hd = 230;
                for (int h = 0; h < MAX_HORSE; h++) {
                    Horse *q = &horses[h];
                    if (!q->on || q->rider != -1 || q->hp <= 0 || q->owner == HO_PLAYER || q->owner == HO_SALE) continue;
                    float dh = vdist(q->pos, a->pos);
                    if (dh < hd) { hd = dh; hb = h; }
                }
                if (hb < 0) {   // his own, tied up out of sight
                    Vector2 away = Vector2Normalize(Vector2Subtract(a->pos, P.pos));
                    hb = horse_spawn(1 + rand() % 4, find_free(Vector2Add(a->pos, Vector2Scale(away, 46)), 60), HO_NPC);
                }
                if (hb >= 0) { a->chaseH = (short)(hb + 1); if (a->barkT <= 0) { actor_say(a, rand() % 2 ? "Get the horses!" : "He's getting away! Mount up!"); a->barkT = 5; } }
            }
        }
        if (a->chaseH > 0) {
            Horse *q = &horses[a->chaseH - 1];
            if (!q->on || q->rider != -1 || q->hp <= 0) a->chaseH = 0;
            else if (vdist(a->pos, q->pos) < 15) { a->mount = (short)(a->chaseH - 1); q->rider = idx; q->owner = HO_NPC; a->chaseH = 0; sfx_at(SFX_swing, a->pos, 0.3f, 0.8f); }
            else {
                move_actor(a, path_to(a, q->pos, false), d->speed * a->speedMul * 1.1f, dt);
                if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
                return;
            }
        }
    }
    bool dark = G.clock < 5.5f || G.clock > 19.5f;
    float sight = ((dark ? 190 : 270) + (a->state == AS_FIGHT ? 90 : 0) + (d->wpn == WP_BOLT ? 60 : 0)) * weather_ai_sight();
    bool los = !P.dead && dist < sight && line_clear(eye(a), peye());
    a->sees = los;
    if (los) {
        if (a->state != AS_FIGHT) {
            a->state = AS_FIGHT;
            a->reactT = d->react * frange(0.8f, 1.3f);
            if (a->barkT <= 0 && rand() % 3 == 0) actor_say(a, law ? LAWBARK[rand() % 5] : TAUNT[rand() % 6]);
            noise_at(a->pos, 150, false);
        }
        a->lastSeen = P.pos;
        a->seeT = 0;
        G.combatT = 5;
        if (law || (a->flags & AF_PURSUER)) { G.seenT = 0; G.lawSaw = P.pos; }
    } else a->seeT += dt;
    if (a->flags & AF_BOSS) boss_logic(a, dt, dist, los);
    if (los && (a->flags & AF_TARGET) && !a->rallied && a->faction == FA_OUTLAW) { a->rallied = true; outlaws_rally(a->pos, 300); }

    float spd = d->speed * a->speedMul * terrain_speed(a->pos, mounted ? 1 : 0);
    if (a->drive >= 0) spd = drive_speed(a);
    else if (a->mount >= 0) spd = BREED[horses[a->mount].breed].gallop * 0.82f;
    if (d->flags & AF_STATIC) spd = 0;
    Vector2 mv = {0, 0};
    float mvs = 1;
    bool looking = false;
    float lookAng = 0;
    bool melee = d->wpn == WP_KNIFE;
    bool runner = (a->type == AT_PETE && a->phase == 1) || (a->type == AT_MADDOG && a->phase == 1 && mounted);
    if (runner && mounted && P.horse >= 0) spd = fminf(spd, BREED[horses[P.horse].breed].gallop * terrain_speed(P.pos, 1) * 0.9f);
    if (runner) {
        Vector2 away = Vector2Normalize(Vector2Subtract(a->pos, P.pos));
        float ang = atan2f(away.y, away.x) + sinf(gtime * 0.7f + a->animT) * 0.5f;
        mv = vpolar(ang, 1);
        Vector2 probe = Vector2Add(a->pos, Vector2Scale(mv, 26));
        if (solid_at(probe.x, probe.y)) mv = vpolar(ang + a->strafeDir * 1.4f, 1);
        if (dist > 330) mvs = 0.45f;
    } else if (!los) {
        float dl = vdist(a->pos, a->lastSeen);
        bool chase = (a->flags & AF_PURSUER) || law;
        bool story = (a->flags & (AF_BOSS | AF_TARGET)) != 0;
        bool arrived = vdist(a->searched, a->lastSeen) < 2;
        if (!arrived && dl <= 14) {
            a->searched = a->lastSeen; arrived = true;
            a->tgt = a->pos; a->strafeT = 0;
            a->lookT = frange(1.0f, 1.8f); a->lookA = a->aim;
        }
        if (chase && story) mv = path_to(a, P.pos, true);
        else if (!arrived) mv = path_to(a, a->lastSeen, true);
        else if (chase && G.heat > 0) {
            // beat the brush around where he was last seen: walk to a likely spot, stop, look about, move on
            if (a->lookT > 0) {
                a->lookT -= dt;
                looking = true;
                lookAng = a->lookA + sinf(a->lookT * 2.2f) * 1.1f;
            } else {
                a->strafeT -= dt;
                bool there = vdist(a->pos, a->tgt) < 8;
                if (there && a->strafeT > 0) { a->lookT = frange(0.9f, 2.0f); a->lookA = a->aim; a->strafeT = 0; looking = true; lookAng = a->aim; }
                else {
                    if (a->strafeT <= 0) {
                        for (int k = 0; k < 10; k++) {
                            Vector2 c = {a->lastSeen.x + frange(-120, 120), a->lastSeen.y + frange(-90, 90)};
                            if (vdist(c, a->pos) > 30 && !blocked_at(c, 5)) { a->tgt = c; break; }
                        }
                        a->strafeT = frange(4.5f, 7.5f);
                    }
                    mv = path_to(a, a->tgt, true);
                    mvs = 0.55f;
                }
            }
        }
        if (a->seeT > (chase ? (story ? 30 : 14) : 9) && !(a->flags & AF_BOSS)) {
            a->state = AS_RETURN; a->stT = 0;
            if ((a->flags & (AF_PURSUER | AF_AMBUSH)) && !on_screen(a->pos, 0)) {
                if (a->mount >= 0) horses[a->mount].on = false;
                if (a->drive >= 0) {
                    int pv = veh[a->drive].pass;
                    if (pv >= 0) { act[pv].on = false; act[pv].ride = -1; }
                    veh[a->drive].pass = -1;
                    veh[a->drive].on = false; a->drive = -1;
                }
                if (a->ride >= 0) { veh[a->ride].pass = -1; a->ride = -1; }
                a->on = false;
            }
            return;
        }
        if (a->state == AS_FIGHT && a->seeT > 2.5f) a->state = AS_HUNT;
    } else {
        float R = d->range;
        Vector2 to = Vector2Scale(Vector2Subtract(P.pos, a->pos), 1 / fmaxf(dist, 0.1f));
        Vector2 perp = {-to.y * a->strafeDir, to.x * a->strafeDir};
        a->strafeT -= dt;
        if (a->strafeT <= 0) { a->strafeT = frange(1.1f, 2.6f); if (rand() % 3) a->strafeDir = -a->strafeDir; }
        if (melee) mv = path_to(a, P.pos, true);
        else if (mounted) { float k = clampf((dist - R * 1.2f) / 60, -1, 1); mv = Vector2Normalize((Vector2){perp.x + to.x * k, perp.y + to.y * k}); }
        else if (dist > R * 1.3f) mv = path_to(a, P.pos, true);
        else if (dist < R * 0.5f) { mv = (Vector2){-to.x, -to.y}; mvs = 0.8f; if (body_blocked(a, (Vector2){a->pos.x + mv.x * 9, a->pos.y + mv.y * 9})) { mv = perp; mvs = 0.6f; } }
        else { mv = perp; mvs = 0.5f; }
        if (mv.x == perp.x && mv.y == perp.y && !mounted && body_blocked(a, (Vector2){a->pos.x + perp.x * 9, a->pos.y + perp.y * 9})) { a->strafeDir = -a->strafeDir; a->strafeT = frange(1.1f, 2.6f); mv = (Vector2){-perp.x, -perp.y}; }
        // a convoy whips around you close, all one way, with the men in back shooting; then they pile out
        if ((a->flags & AF_CONVOY) && a->drive >= 0) {
            Vector2 orbit = {-to.y, to.x};
            float k = clampf((dist - 95) / 50, -1, 1);
            mv = Vector2Normalize((Vector2){orbit.x + to.x * k, orbit.y + to.y * k});
            mvs = 1;
            a->convT += dt;
            bool slowTarget = P.veh < 0 || veh[P.veh].spd < 70;
            if (a->convT > 6 + (float)((a - act) % 4) && dist < 210 && slowTarget) {
                Vehicle *cv = &veh[a->drive];
                cv->spd *= 0.3f;
                if (cv->pass >= 0) { Actor *pa = &act[cv->pass]; passenger_exit(pa); pa->state = AS_FIGHT; pa->reactT = 0.4f; }
                driver_exit(a);
                a->state = AS_FIGHT; a->reactT = 0.4f;
                static float toldT;
                if (gtime - toldT > 20) { toldT = gtime; ui_msg("The lawmen pile out of their motors!"); }
                return;
            }
        }
    }
    if (a->stun > 0 || a->roped > 0) mv = (Vector2){0, 0};
    Vector2 before = a->pos;
    move_actor(a, mv, spd * mvs, dt);
    if (mounted && (mv.x || mv.y) && vdist(before, a->pos) < spd * mvs * dt * 0.3f) a->strafeDir = -a->strafeDir;
    float want = los ? angle_to(eye(a), peye()) : looking ? lookAng : (mv.x || mv.y) ? atan2f(mv.y, mv.x) : a->aim;
    a->aim += wrap_pi(want - a->aim) * clampf(dt * (a->type == AT_GATLING ? 2.6f : 9), 0, 1);
    a->face = cosf(a->aim) >= 0 ? 1 : -1;
    if (a->stun > 0 || a->roped > 0) return;
    if (a->state == AS_FIGHT && a->seeT < 0.5f && a->reactT > 0) { a->reactT -= dt; return; }
    if (!los) { a->abT2 = 0; return; }
    int idx = (int)(a - act);
    const WeaponDef *w = &WDEF[d->wpn];
    float tmul = 0.34f + 0.05f * a->tier;
    if (melee) {
        a->fireCd -= dt;
        if (dist < 15 && a->fireCd <= 0) { a->fireCd = 0.75f; a->recoil = 1; damage_player(9 + a->tier * 3.f, a->pos); sfx_at(SFX_stab, a->pos, 0.5f, 1); }
        return;
    }
    if (d->wpn == WP_DYNAMITE) {
        if (a->flags & AF_BOSS) return;
        a->fireCd -= dt;
        if (a->fireCd <= 0 && dist > 44 && dist < 200) {
            a->fireCd = frange(2.4f, 3.2f); a->recoil = 1;
            throw_dynamite(actor_hand(a), (Vector2){P.pos.x + P.vel.x * 0.6f, P.pos.y + P.vel.y * 0.6f}, false);
            if (rand() % 3 == 0) actor_say(a, "Fire in the hole!");
        }
        return;
    }
    if (a->reloadT > 0) { a->reloadT -= dt; if (a->reloadT <= 0) a->mag = w->mag; return; }
    if (a->mag <= 0) { a->reloadT = w->reload * 1.4f; return; }
    if (d->wpn == WP_BOLT || a->type == AT_GATLING) {
        // telegraphed: a sight line, then the shot or the burst
        if (a->fireCd > 0) { a->fireCd -= dt; return; }
        a->abT2 += dt;
        float wind = a->type == AT_GATLING ? 0.8f : a->type == AT_PREACHER ? 0.85f : 1.0f;
        if (a->abT2 < wind) return;
        if (a->type == AT_GATLING) {
            a->burn -= dt;
            if (a->burn <= 0) { a->burn = 0.09f; shoot(a, a->aim + frange(-0.13f, 0.13f), 0.38f); a->mag = 99; a->phase++; }
            if (a->phase >= 14) { a->phase = 0; a->abT2 = 0; a->fireCd = 2.0f; }
        } else {
            shoot(a, a->aim + frange(-d->aimErr, d->aimErr), tmul * 1.2f);
            a->abT2 = 0;
            a->fireCd = a->type == AT_PREACHER ? (a->phase ? 0.7f : 1.1f) : 1.5f;
        }
        return;
    }
    a->fireCd -= dt;
    if (a->fireCd > 0 || dist > w->range * 0.85f) return;
    float err = d->aimErr * (Vector2Length(P.vel) > 95 ? 1.7f : 1) * (mounted ? 1.5f : 1) * (P.deadeye ? 1.4f : 1);
    shoot(a, a->aim + frange(-err, err), tmul);
    (void)idx;
    a->burn -= 1;
    float base = 1.f / w->rate;
    if (a->burn <= 0) { a->burn = (float)irange(1, w->cls == WC_PISTOL ? 3 : 2); a->fireCd = base + frange(0.7f, 1.4f) - 0.06f * a->tier; }
    else a->fireCd = base * 1.25f;
    if (a->type == AT_ROSA) a->fireCd *= 0.55f;
}

// ---------------------------------------------------------------- the law and the outlaws, when they meet
static bool feud_ok(const Actor *a, const Actor *b) {
    if (!b->on || !b->alive || b->state == AS_DEAD || b->state == AS_TIED || b->state == AS_CARRIED || b->state == AS_JAILED || b->state == AS_DOWN || b->state == AS_SURRENDER) return false;
    return (a->faction == FA_LAW && b->faction == FA_OUTLAW) || (a->faction == FA_OUTLAW && b->faction == FA_LAW);
}

// fights a lawman or an outlaw on the other side; false when there is nobody to fight, or the player comes first
static bool feud(Actor *a, float dt) {
    const ActorDef *d = &ADEF[a->type];
    if ((a->faction != FA_LAW && a->faction != FA_OUTLAW) || !(d->flags & AF_ARMED) || (d->flags & AF_STATIC)) return false;
    if (d->wpn == WP_KNIFE || d->wpn == WP_DYNAMITE || a->state == AS_FLEE || G.duel) return false;
    int idx = (int)(a - act);
    a->foeT -= dt;
    if (a->foeT <= 0) {
        a->foeT = frange(0.4f, 0.7f);
        a->foe1 = 0;
        float best = 240;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *b = &act[i];
            if (i == idx || !feud_ok(a, b)) continue;
            float dd = vdist(a->pos, b->pos);
            if (dd < best && line_clear(eye(a), eye(b))) { best = dd; a->foe1 = (short)(i + 1); }
        }
    }
    if (!a->foe1) return false;
    Actor *f = &act[a->foe1 - 1];
    if (!feud_ok(a, f)) { a->foe1 = 0; return false; }
    // whoever is after the player and can see him goes for the player
    if (actor_hostile(a) && !P.dead && vdist(a->pos, P.pos) < 260 && line_clear(eye(a), peye())) return false;
    bool mounted = a->mount >= 0;
    float spd = a->drive >= 0 ? drive_speed(a) : mounted ? BREED[horses[a->mount].breed].gallop * 0.82f : d->speed * a->speedMul * terrain_speed(a->pos, 0);
    float dist = vdist(a->pos, f->pos), R = d->range;
    Vector2 to = Vector2Scale(Vector2Subtract(f->pos, a->pos), 1 / fmaxf(dist, 0.1f));
    Vector2 perp = {-to.y * a->strafeDir, to.x * a->strafeDir};
    a->strafeT -= dt;
    if (a->strafeT <= 0) { a->strafeT = frange(1.1f, 2.6f); if (rand() % 3) a->strafeDir = -a->strafeDir; }
    Vector2 mv = perp;
    float mvs = 0.5f;
    if (dist > R * 1.2f) { mv = path_to(a, f->pos, true); mvs = 1; }
    else if (dist < R * 0.45f) { mv = (Vector2){-to.x, -to.y}; mvs = 0.7f; }
    if (body_blocked(a, (Vector2){a->pos.x + mv.x * 9, a->pos.y + mv.y * 9})) { a->strafeDir = -a->strafeDir; mv = (Vector2){-perp.x, -perp.y}; }
    if (a->stun > 0 || a->roped > 0) mv = (Vector2){0, 0};
    move_actor(a, mv, spd * mvs, dt);
    a->aim += wrap_pi(angle_to(eye(a), eye(f)) - a->aim) * clampf(dt * 9, 0, 1);
    a->face = cosf(a->aim) >= 0 ? 1 : -1;
    if (a->stun > 0 || a->roped > 0) return true;
    const WeaponDef *w = &WDEF[d->wpn];
    if (a->reloadT > 0) { a->reloadT -= dt; if (a->reloadT <= 0) a->mag = w->mag; return true; }
    if (a->mag <= 0) { a->reloadT = w->reload * 1.4f; return true; }
    a->fireCd -= dt;
    if (a->fireCd > 0 || dist > w->range * 0.85f) return true;
    Vector2 h = actor_hand(a), m = Vector2Add(h, vpolar(a->aim, WMUZ[w->ws][0] + 1.f));
    if (!line_clear(eye(a), m)) m = h;
    fire_weapon(d->wpn, m, a->aim + frange(-d->aimErr, d->aimErr) * 1.3f, idx, false, 0.6f);
    a->recoil = 1;
    a->mag--;
    a->burn -= 1;
    if (a->burn <= 0) { a->burn = (float)irange(1, 3); a->fireCd = 1.f / w->rate + frange(0.8f, 1.6f); }
    else a->fireCd = 1.25f / w->rate;
    if (a->barkT <= 0 && rand() % 4 == 0) { static const char *LB[] = {"Drop it, you mangy dog!", "In the name of the law!", "You're under arrest!"}, *OB[] = {"Tin star!", "Get the badge!", "Law dogs!"}; actor_say(a, a->faction == FA_LAW ? LB[rand() % 3] : OB[rand() % 3]); a->barkT = 8; }
    return true;
}

static void ai_animal(Actor *a, float dt) {
    const ActorDef *d = &ADEF[a->type];
    float dist = vdist(a->pos, P.pos);
    if (a->type == AT_VULTURE) {
        a->t += dt * 0.4f;
        Vector2 c = {a->home.x + cosf(a->t + a->animT) * 70, a->home.y + sinf(a->t + a->animT) * 34};
        a->vel = Vector2Subtract(c, a->pos);
        a->pos = c;
        a->face = a->vel.x > 0 ? 1 : -1;
        a->animT += dt * 0.02f;
        return;
    }
    if (a->type == AT_COW || a->type == AT_CHICKEN) { ai_civ(a, dt); return; }
    if (a->type == AT_RABBIT || a->type == AT_PRONGHORN) {
        // game: grazes until you come too close or one of them is hit, then the whole bunch runs
        if (a->state != AS_FLEE && !P.dead) {
            bool loud = Vector2Length(P.vel) > 90 || P.horse >= 0 || P.veh >= 0;
            float scare = (a->type == AT_RABBIT ? 52 : 92) * (loud ? 1.5f : 1);
            if (dist < scare || (a->hp < a->hpMax && dist < 300)) {
                for (int i = 0; i < MAX_ACT; i++) {
                    Actor *o = &act[i];
                    if (!o->on || o->state == AS_DEAD || o->type != a->type || vdist(o->pos, a->pos) > 150) continue;
                    o->state = AS_FLEE; o->stT = frange(5, 8); o->lastSeen = P.pos;
                }
            }
        }
        ai_civ(a, dt);
        return;
    }
    if (a->state == AS_FLEE) { ai_civ(a, dt); return; }
    if (a->type == AT_SNAKE) {
        a->vel = (Vector2){0, 0};
        a->fireCd -= dt;
        if (dist < 40 && !P.dead && P.veh < 0) {
            a->face = P.pos.x > a->pos.x ? 1 : -1;
            a->animT += dt;
            if (a->barkT <= 0) { actor_say(a, "*rattle*"); a->barkT = 3; sfx_at(SFX_blip, a->pos, 0.3f, 2); }
            if (dist < 15 && a->fireCd <= 0) { a->fireCd = 1.4f; damage_player(12, a->pos); a->recoil = 1; }
        }
        return;
    }
    bool night = G.clock < 5.5f || G.clock > 19.5f;
    bool hunt = true, hurt = a->hp < a->hpMax;
    switch (a->type) {
    case AT_COYOTE: hunt = (a->flags & AF_ANGRY) || night || hurt; break;
    case AT_BOAR: hunt = (a->flags & AF_ANGRY) || dist < 76 || hurt; break;
    case AT_BEAR: hunt = (a->flags & AF_ANGRY) || dist < 100 || hurt; break;
    case AT_BISON:
        hunt = (a->flags & AF_ANGRY) || hurt;
        // hurt one and the herd comes for you
        if (hurt && !(a->phase & 1)) { a->phase |= 1; for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].type == AT_BISON && vdist(act[i].pos, a->pos) < 170) act[i].flags |= AF_ANGRY; }
        break;
    }
    if (hunt && a->type >= AT_BOAR) {
        // a bear rears up and lets you know before it comes
        if (!(a->flags & AF_ANGRY) && a->type == AT_BEAR && !hurt) { actor_say(a, "*ROAR*"); a->stun = 1.1f; a->face = P.pos.x >= a->pos.x ? 1 : -1; }
        a->flags |= AF_ANGRY;
    }
    if (!hunt || P.dead || dist > (a->type == AT_BISON ? 420 : 320)) { if (dist > 420) a->flags &= ~AF_ANGRY; ai_civ(a, dt); return; }
    if (a->type == AT_COYOTE && a->hp < a->hpMax * 0.4f) { a->state = AS_FLEE; a->stT = 8; a->lastSeen = P.pos; return; }
    G.combatT = 3;
    a->fireCd -= dt;
    float spd = d->speed;
    if (a->type == AT_COUGAR && dist < 80 && a->abT <= 0) { a->abT = 2.4f; a->abT2 = 0.45f; }
    if (a->abT > 0) a->abT -= dt;
    if (a->abT2 > 0) { a->abT2 -= dt; spd *= 2.1f; }
    Vector2 mv = path_to(a, P.pos, true);
    if (dist < 11) mv = (Vector2){0, 0};
    if (a->stun > 0 || a->roped > 0) mv = (Vector2){0, 0};
    move_actor(a, mv, spd, dt);
    if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
    bool big = a->type == AT_BISON || a->type == AT_BEAR;
    if (dist < (big ? 19 : 14) && a->fireCd <= 0 && a->stun <= 0) {
        a->fireCd = big ? 1.2f : 0.9f;
        damage_player(a->type == AT_BEAR ? 24 : a->type == AT_BISON ? 18 : a->type == AT_COUGAR ? 18 : a->type == AT_WOLF ? 10 : a->type == AT_BOAR ? 9 : 7, a->pos);
        sfx_at(SFX_stab, a->pos, 0.4f, 0.8f);
    }
}

void actors_update(float dt) {
    navBudget = 3;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || train_actor_hidden(i) || caravan_holds(i) || traffic_holds(i)) continue;
        if (a->flash > 0) a->flash -= dt;
        if (train_raid_holds(i)) { if (a->barkT > 0) a->barkT -= dt; continue; }
        if (a->stun > 0) a->stun -= dt;
        if (a->barkT > 0) a->barkT -= dt;
        if (a->recoil > 0) a->recoil -= dt * 6;
        if (a->roped > 0) { a->roped -= dt; if (a->roped <= 0 && P.lassoHit == i) P.lassoOut = false; }
        if (Vector2LengthSqr(a->knock) > 4) {
            move_circle(&a->pos, Vector2Scale(a->knock, dt), 4);
            a->knock = Vector2Scale(a->knock, powf(0.002f, dt));
        }
        switch (a->state) {
        case AS_DEAD:
            a->t -= dt;
            if (a->t <= 0 || vdist(a->pos, P.pos) > 900) a->on = false;
            continue;
        case AS_CARRIED: case AS_JAILED: continue;
        case AS_TIED:
            a->vel = (Vector2){0, 0};
            if (vdist(a->pos, P.pos) > 1000) a->on = false;
            continue;
        case AS_DOWN:
            a->vel = (Vector2){0, 0};
            a->stT -= dt;
            if (a->stT <= 0) {
                a->koed = false;
                a->hp = fmaxf(a->hp, a->hpMax * 0.28f);
                a->phase |= 0x100;
                if ((a->flags & AF_NOFLEE) || (a->flags & AF_TARGET)) { a->state = AS_FIGHT; a->reactT = 0.5f; actor_say(a, "Not today!"); }
                else { a->state = AS_FLEE; a->stT = 10; a->lastSeen = P.pos; }
            }
            continue;
        case AS_SURRENDER:
            a->vel = (Vector2){0, 0};
            a->stT -= dt;
            if (a->stT <= 0 || vdist(a->pos, P.pos) > 260) { a->state = AS_FLEE; a->stT = 12; a->lastSeen = P.pos; a->flags &= ~AF_ANGRY; a->faction = FA_CIV; }
            continue;
        }
        if (a->faction == FA_ANIMAL) { ai_animal(a, dt); continue; }
        const ActorDef *d = &ADEF[a->type];
        if (feud(a, dt)) continue;
        bool hostile = actor_hostile(a) && ((d->flags & AF_ARMED) || d->wpn == WP_KNIFE);
        if (hostile) {
            if (a->state == AS_FIGHT || a->state == AS_HUNT) ai_gun(a, dt);
            else {
                float dist = vdist(a->pos, P.pos);
                bool dark = G.clock < 5.5f || G.clock > 19.5f;
                float sight = (dark ? 150 : 230) * (P.horse >= 0 || P.veh >= 0 ? 1.2f : 1) * weather_ai_sight();
                if (!P.dead && dist < sight && line_clear(eye(a), peye())) {
                    a->seeT += dt * (dist < 90 ? 4 : 1.6f);
                    if (a->seeT > 99) a->seeT = 0;
                    if (a->seeT > 1) ai_gun(a, dt);
                } else { if (a->seeT < 90) a->seeT = fmaxf(0, a->seeT - dt); }
                if (a->state != AS_FIGHT) { if (a->seeT > 90) a->seeT = 0; ai_civ(a, dt); }
            }
            // morale
            if (a->state == AS_FIGHT && !(d->flags & AF_NOFLEE) && a->hp < a->hpMax * 0.3f && a->faction == FA_OUTLAW && a->mount < 0 && a->abT <= 0) {
                a->abT = 99;
                int r = rand() % 100;
                if (r < 22) { a->state = AS_SURRENDER; a->stT = 14; actor_say(a, "I give up!"); }
                else if (r < 50) { a->state = AS_FLEE; a->stT = 9; a->lastSeen = P.pos; actor_say(a, "I'm out!"); }
            }
        } else {
            if (a->state == AS_FIGHT || a->state == AS_HUNT) { a->state = AS_RETURN; a->stT = 0; }
            ai_civ(a, dt);
        }
    }
}

// ---------------------------------------------------------------- population
static void spawn_town_horses(int ti) {
    Town *t = &towns[ti];
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        if (b->town != ti || (b->role != RO_SALOON && b->role != RO_BANK)) continue;
        if (G.day < b->horseUntil) continue;
        int n = b->role == RO_SALOON ? 2 : 1;
        for (int k = 0; k < MAX_HORSE; k++) if (horses[k].on && horses[k].park == i + 1) n--;
        for (int k = 0; k < n; k++) {
            int h = horse_spawn(1 + rand() % 3, (Vector2){(b->doorX - 3 + k * 6) * TILE + 8.f, (b->y + b->h + 2) * TILE + 6.f}, HO_TOWN);
            if (h >= 0) { horses[h].town = (short)ti; horses[h].park = (short)(i + 1); horses[h].snow = frange(0.3f, 1) * fminf(1, snow_coat(b->doorX, b->y + b->h + 2) / 0.67f); }
        }
    }
    // somebody's motor parked outside the works, the hotel and the big bank
    for (int i = 0; i < nbld && t->tier >= 2; i++) {
        Building *b = &bld[i];
        if (b->town != ti) continue;
        int kind = b->role == RO_GARAGE ? (t->tier >= 3 ? VK_MOTOR : VK_BUGGY) : b->role == RO_HOTEL ? VK_MOTOR : b->kind == BK_BIGBANK ? VK_RUNABOUT : (b->role == RO_SALOON && t->lawless) ? VK_DUNE : -1;
        // up north the money parks something better; in Overland, whatever gets through the snow
        if (worldCountry) kind = b->role == RO_GARAGE || (b->role == RO_SALOON && t->lawless) ? VK_SNOWMO : b->role == RO_HOTEL || b->kind == BK_BIGBANK ? VK_SNOWBUG : b->role == RO_STABLE ? VK_SLED : -1;
        if (worldCountry && b->role == RO_GARAGE && !t->lawless) kind = (i + ti) % 3 == 0 ? VK_SNOWMO : (i + ti) % 3 == 1 ? VK_PLOW : VK_PLOWTRUCK;   // 1.16.5: the works' own plow
        else if (kind >= 0 && zone_of(t->x, t->y) == Z_NORTH && !t->lawless) {
            static const unsigned char NV[] = {VK_TOURING, VK_LANDAU, VK_SPEEDSTER, VK_MOTOR};
            kind = b->kind == BK_BIGBANK ? VK_ARMORED : b->role == RO_STABLE ? VK_CARRIAGE : NV[(i * 7 + ti) % 4];
        }
        if (kind < 0 || G.day < b->parkUntil) continue;
        bool have = false;
        Vector2 p = {(b->role == RO_GARAGE ? b->x + 1 : b->doorX + 4) * TILE + 8.f, (b->y + b->h + 2) * TILE + 6.f};
        for (int k = 0; k < MAX_VEH; k++) if (veh[k].on && veh[k].owner == 2 && vdist(veh[k].pos, p) < 60) have = true;
        for (int k = 0; k < MAX_VEH; k++) if (veh[k].on && veh[k].park == i + 1) have = true;
        if (!have) { int v = veh_spawn(kind, find_free(p, 40), 2); if (v >= 0) { veh[v].park = (short)(i + 1); veh[v].snow = frange(0.4f, 1) * fminf(1, snow_coat(b->doorX, b->y + b->h + 2) / 0.67f); } }
    }
    if (!t->stableX) return;
    int n = 0;
    for (int br = 1; br < NBREED && n < 4; br++) {
        if (!BREED[br].price || BREED[br].tier > t->tier + (ti == TN_PERDITION || ti == TN_CALAVERA || ti == TN_HELLGATE)) continue;
        if (BREED[br].tier < t->tier - 1) continue;
        int h = horse_spawn(br, (Vector2){(t->stableX - 2 + n * 2 - 1) * TILE + 8.f, (t->stableY - 3 - (n & 1)) * TILE + 8.f}, HO_SALE);
        if (h >= 0) horses[h].town = (short)ti;
        n++;
    }
}

void spawns_update(void) {
    static float tmr;
    tmr -= frameDt;
    if (tmr > 0 && !spawnNow) return;
    tmr = 0.25f;
    bool force = spawnNow;
    spawnNow = false;
    // people come out of their spawn points just past the edge of what you can see, however wide your view
    float spawnR = fmaxf(660, hypotf((float)VW, (float)VH) * 0.5f + 110);
    for (int i = 0; i < nspawn; i++) {
        Spawn *s = &spawns[i];
        Vector2 sp = {s->tx * TILE + 8.f, s->ty * TILE + 8.f};
        float d = vdist(sp, P.pos);
        if (s->actor >= 0) {
            Actor *a = &act[s->actor];
            if (!a->on || a->spawn != i) { s->actor = -1; continue; }
            if (d > spawnR + 340 && vdist(a->pos, P.pos) > spawnR + 240 && a->state != AS_CARRIED && a->ride < 0) {
                // somebody you knocked down, tied up, ran off or robbed doesn't come straight back as good as new
                bool spent = a->state == AS_DOWN || a->state == AS_TIED || a->state == AS_SURRENDER || a->state == AS_FLEE || a->state == AS_COWER || a->koed || (a->flags & AF_ROBBED) || a->hp < a->hpMax * 0.6f;
                if (spent && !(a->flags & AF_TARGET)) s->deadUntil = G.day + 1.0f;
                a->on = false; s->actor = -1;
            }
            continue;
        }
        if (G.day < s->deadUntil || d > spawnR) continue;
        if (s->type == AT_VULTURE && d > 400) continue;
        if (!force && on_screen(sp, 8) && !(bldAt[s->ty][s->tx] && bld[bldAt[s->ty][s->tx] - 1].alpha > 0.5f)) continue;
        int ai = actor_spawn(s->type, sp);
        if (ai < 0) break;
        Actor *a = &act[ai];
        a->spawn = (short)i; a->bld = s->bld; a->town = s->town; a->role = s->role;
        s->actor = (short)ai;
        if (s->flags & SF_SIT) a->state = AS_SIT;
        if (s->type == AT_SHERIFF) snprintf(a->name, sizeof a->name, "%s", s->town == TN_GULCH ? "Sheriff Holt" : "Sheriff");
        if ((s->town == TN_PERDITION || s->town == TN_CALAVERA || s->town == TN_HELLGATE) && a->faction == FA_CIV) a->flags |= AF_ARMED;
        if (s->bounty >= 0) {
            Bounty *b = &bounties[s->bounty];
            if (b->spawn0 == i) {
                a->flags |= AF_TARGET | AF_NOFLEE;
                a->bounty = s->bounty;
                snprintf(a->name, sizeof a->name, "%s", b->name);
                b->actor = (short)ai;
                if (b->story == 255) { a->hp = a->hpMax = 90 + b->tier * 70.f; a->tint = 1 + b->tier % 4; a->tier = b->tier; }
                // a contract man is tougher than any poster, and the further down the chain the tougher
                if (s->bounty >= CSLOT(0)) { int c = s->bounty - CSLOT(0); a->hp = a->hpMax = 560 + 160 * G.contract[c] + (c == 0 ? 80 : 0); a->tint = 2 + G.contract[c]; a->speedMul = fmaxf(a->speedMul, 1.1f); }
            }
        }
        if (s->mounted) {
            int h = horse_spawn(1 + rand() % 3, sp, HO_NPC);
            if (h >= 0) { a->mount = (short)h; horses[h].rider = ai; }
        }
        town_on_spawn(a, i);
    }
    for (int i = TOWN_LO; i < TOWN_HI; i++) {
        float d = hypotf(P.pos.x / TILE - towns[i].x, P.pos.y / TILE - towns[i].y);
        if (!townHorses[i] && d < 46) { townHorses[i] = true; spawn_town_horses(i); }
        else if (townHorses[i] && d > 86) townHorses[i] = false;
    }
    for (int i = 0; i < npoi; i++) {
        Poi *p = &pois[i];
        float d = hypotf(P.pos.x / TILE - p->x, P.pos.y / TILE - p->y);
        if (d < 14 && !p->found && p->kind != PO_HORSES) {
            p->found = true;
            if (p->kind == PO_LOOKOUT) {
                // from the rim you can see every camp and ruin for miles: they go on the map
                int seen = 0;
                for (int k = 0; k < npoi; k++) {
                    Poi *q = &pois[k];
                    if (q->found || q->kind == PO_HORSES || zone_of(q->x, q->y) != zone_of(p->x, p->y) || hypotf((float)(q->x - p->x), (float)(q->y - p->y)) > 300) continue;
                    q->found = true; seen++;
                }
                ui_banner(p->name, seen ? TextFormat("You can see for miles. %d place%s marked on your map.", seen, seen > 1 ? "s" : "") : "You can see for miles.");
                sfx(SFX_fanfare, 0.3f, 1.2f);
            }
            else if (p->kind == PO_REST || p->kind == PO_OASIS || p->kind == PO_RANCH) ui_msg(TextFormat("Discovered %s", p->name));
            else ui_banner(p->name, p->kind == PO_ROOST ? "Colonel Crane's fortress" : p->kind == PO_RUINS ? "Old cliff houses. Outlaws sleep in them now" : p->kind == PO_CAVE ? "Dark the whole way through. Bring a light" : "Outlaw territory");
        }
        if (!poiOn[i] && d < 44) {
            poiOn[i] = true;
            if (p->kind == PO_HORSES) {
                for (int k = 0; k < 7; k++) {
                    int br = k == 0 ? 6 : 1 + rand() % 5;
                    horse_spawn(br, find_free((Vector2){(p->x + irange(-9, 9)) * TILE, (p->y + irange(-7, 7)) * TILE}, 60), HO_WILD);
                }
            } else if (p->kind == PO_CAMP || p->kind == PO_BIGCAMP || p->kind == PO_SALT || p->kind == PO_DEPOT) {
                for (int k = 0; k < (p->kind == PO_CAMP ? 1 : 2); k++) horse_spawn(1 + rand() % 3, find_free((Vector2){(p->x - 5 + k * 2) * TILE, (p->y + 3) * TILE + 6}, 40), HO_NPC);
            }
        } else if (poiOn[i] && d > 90) poiOn[i] = false;
    }
    // stagecoaches
    for (int r = 0; r < 2; r++) {
        int *slot = r == 0 ? &G.coachA : &G.coachB;
        if (*slot >= 0 && veh[*slot].on && veh[*slot].kind == VK_COACH) continue;
        if (coachPtN[r] < 2) continue;
        int v = veh_spawn(VK_COACH, coachPt[r][0], 0);
        if (v < 0) continue;
        veh[v].route = r;
        veh[v].wp = r * 7;
        veh[v].pos = coachPt[r][(r * 7) % coachPtN[r]];
        *slot = v;
    }
}

void ai_reset(void) {
    spawnNow = true;
    town_life_reset();
    memset(townHorses, 0, sizeof townHorses);
    memset(poiOn, 0, sizeof poiOn);
}

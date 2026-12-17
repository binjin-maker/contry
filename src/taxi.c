// Fares. Now and then somebody waves down a motor or a carriage with a seat to spare and asks to be taken to another
// town. Get them there in one piece and they pay by the mile; only the knocks they take come off the fare, and a
// passenger who gets badly hurt climbs out and pays nothing.
#include "game.h"

enum { FS_NONE, FS_HAIL, FS_RIDE, FS_BOARD };
static struct {
    int state, a, dest, fights, veh;
    float hailT, base, hp0, hpLow, lastHp, sayT, awayT, nextT;
    bool fighting;
} F;

void taxi_reset(void) { memset(&F, 0, sizeof F); F.a = -1; F.nextT = 20; }

static bool seat_free(int vi) {
    if (vi < 0 || !veh[vi].on) return false;
    int k = veh[vi].kind;
    return k != VK_WAR && k != VK_COACH && k != VK_WAGON && k != VK_PLOW && veh[vi].pass < 0 && veh[vi].dieT <= 0;
}

static bool fare_ok_ex(const Actor *a, bool talking) {
    if (!a->on || !a->alive || a->faction != FA_CIV || a->role != RO_NONE || (a->flags & (AF_KEEPER | AF_ROBBED | AF_TARGET))) return false;
    if (a->drive >= 0 || a->ride >= 0 || a->mount >= 0 || a->bld >= 0 || a->roped > 0) return false;
    if (a->state != AS_IDLE && a->state != AS_WANDER && a->state != AS_RETURN) return false;
    if (a->type < AT_MAN1 || a->type > AT_SENORA) return false;
    int i = (int)(a - act);
    return !traffic_holds(i) && !caravan_holds(i) && !train_actor_hidden(i) && (talking || talk_actor() != i);
}
static bool fare_ok(const Actor *a) { return fare_ok_ex(a, false); }

// somewhere worth the trip: another lawful town, not next door and not the far end of the territory
static int pick_dest(Vector2 from) {
    int cand[NTOWN], n = 0;
    int here = town_at(from);
    for (int t = TOWN_LO; t < TOWN_HI; t++) {
        if (t == here || towns[t].lawless) continue;
        float d = hypotf(towns[t].x - from.x / TILE, towns[t].y - from.y / TILE);
        if (d < 120 || d > 1300) continue;
        cand[n++] = t;
    }
    return n ? cand[rand() % n] : -1;
}

static void hail_try(void) {
    if (P.veh < 0 || !seat_free(P.veh) || G.heat > 0 || G.combatT > 0 || P.dead) return;
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!fare_ok(a)) continue;
        float d = vdist(a->pos, P.pos);
        if (d < 120 || d > 420 || !on_screen(a->pos, -10)) continue;
        if (d + frange(0, 120) < bd) { bd = d; best = i; }
    }
    if (best < 0) return;
    int dest = pick_dest(act[best].pos);
    if (dest < 0) return;
    F.state = FS_HAIL; F.a = best; F.dest = dest; F.hailT = 50; F.sayT = 0;
    Actor *a = &act[best];
    a->state = AS_IDLE; a->stT = 60; a->vel = (Vector2){0, 0};
    static const char *H[] = {"Hey! Over here! I need a ride!", "You there! Room for one more?", "Mister! A ride? I can pay!", "Hold up! Can you take me to %s?"};
    int k = rand() % 4;
    actor_say(a, k == 3 ? TextFormat(H[3], towns[dest].name) : H[k]);
    ui_hint(25, "Somebody's waving you down for a ride. Pull up next to them and press E. They pay when you get them there; every knock they take comes off the fare.");
}

int taxi_hailer(void) { return F.state == FS_HAIL || F.state == FS_BOARD ? F.a : -1; }
bool taxi_holds(int ai) { return ai >= 0 && ai == F.a && (F.state == FS_HAIL || F.state == FS_BOARD); }
int taxi_rider(void) { return F.state == FS_RIDE ? F.a : -1; }

// what they'll pay at the far end if nothing goes wrong
static float fare_base(Vector2 from, int dest, int type) {
    float d = hypotf(towns[dest].x - from.x / TILE, towns[dest].y - from.y / TILE);
    float b = 20 + d * 0.24f;
    if (type == AT_RICH) b *= 1.8f;
    return b;
}

bool taxi_prompt(char *buf, int n) {
    if (F.state != FS_HAIL || P.veh < 0 || !seat_free(P.veh)) return false;
    Actor *a = &act[F.a];
    if (!a->on || vdist(a->pos, veh[P.veh].pos) > 44) return false;
    snprintf(buf, (size_t)n, "[E] Take %.14s to %s ($%d)", a->name[0] ? a->name : ADEF[a->type].name, towns[F.dest].name, (int)fare_base(a->pos, F.dest, a->type));
    return true;
}

static void start_ride(int vi, bool hailed) {
    Actor *a = &act[F.a];
    F.base = fare_base(a->pos, F.dest, a->type);
    passenger_seat(F.a, vi);
    F.state = FS_RIDE;
    F.hp0 = F.lastHp = a->hp; F.hpLow = a->hp;
    F.fights = 0; F.fighting = G.combatT > 0; F.awayT = 0; F.sayT = frange(18, 30);
    sfx_at(SFX_door, a->pos, 0.4f, 1.1f);
    if (hailed) actor_say(a, TextFormat("%s, and mind the bumps. $%d when we get there.", towns[F.dest].name, (int)F.base));
    else actor_say(a, P.veh == vi ? "All set. Let's go." : "I'm in. Ready when you are.");
    ui_msg(TextFormat("Fare: %s to %s.", a->name[0] ? a->name : ADEF[a->type].name, towns[F.dest].name));
}

void taxi_board(void) {
    if (F.state != FS_HAIL || P.veh < 0 || !seat_free(P.veh)) return;
    Actor *a = &act[F.a];
    if (!a->on || vdist(a->pos, veh[P.veh].pos) > 44) return;
    start_ride(P.veh, true);
}

static unsigned hash32(unsigned x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
// Asked in conversation. Somebody who wants a ride today has one place in mind, the same however often you ask.
static unsigned offer_hash(const Actor *a) { return hash32(a->seed * 2654435761u + (unsigned)floorf(G.day) * 40503u + 911u); }
bool taxi_can_offer(int ai) {
    if (F.state != FS_NONE || ai < 0 || !fare_ok_ex(&act[ai], true) || P.veh >= 0) return false;
    int vi = P.myVeh;
    return vi >= 0 && seat_free(vi) && vdist(veh[vi].pos, act[ai].pos) < 380;
}
int taxi_offer_dest(int ai) {
    Actor *a = &act[ai];
    unsigned h = offer_hash(a);
    if (h % 100 >= 55) return -1;
    int cand[NTOWN], n = 0, here = town_at(a->pos);
    for (int t = TOWN_LO; t < TOWN_HI; t++) {
        if (t == here || towns[t].lawless) continue;
        float d = hypotf(towns[t].x - a->pos.x / TILE, towns[t].y - a->pos.y / TILE);
        if (d >= 120 && d <= 1300) cand[n++] = t;
    }
    return n ? cand[(h >> 8) % (unsigned)n] : -1;
}
int taxi_offer_price(int ai, int dest) { return (int)fare_base(act[ai].pos, dest, act[ai].type); }
void taxi_offer_accept(int ai, int dest) {
    if (!taxi_can_offer(ai) || dest < 0) return;
    Actor *a = &act[ai];
    F.state = FS_BOARD; F.a = ai; F.dest = dest; F.veh = P.myVeh; F.hailT = 45; F.sayT = 0;
    a->state = AS_IDLE; a->stT = 60; a->vel = (Vector2){0, 0};
    actor_say(a, "Let me grab my hat.");
    ui_msg(TextFormat("%s is climbing into your %s.", a->name[0] ? a->name : ADEF[a->type].name, VDEF[veh[F.veh].kind].name));
}

// what the fare stands at now: only the hurt they've taken comes off it
static int fare_now(void) {
    Actor *a = &act[F.a];
    float hurt = clampf((F.hp0 - F.hpLow) / fmaxf(1, a->hpMax), 0, 1);
    float p = F.base * (1 - hurt * 1.6f);
    return p < 0 ? 0 : (int)roundf(p);
}

static void end_ride(bool walk) {
    Actor *a = &act[F.a];
    if (a->on && a->ride >= 0) passenger_exit(a);
    if (a->on && walk) { a->state = AS_WANDER; a->stT = 2; a->home = a->pos; }
    F.state = FS_NONE; F.a = -1; F.nextT = frange(25, 45);
}

void taxi_update(float dt) {
    if (!worldReady || G.state != ST_PLAY) return;
    if (F.state == FS_NONE) {
        if ((F.nextT -= dt) <= 0) { F.nextT = frange(14, 26); if (rand() % 2 == 0) hail_try(); }
        return;
    }
    Actor *a = &act[F.a];
    if (F.state == FS_BOARD) {
        // walking over to the motor you said they could ride in
        bool gone = !a->on || !a->alive || a->state == AS_DEAD || a->state == AS_DOWN || a->state == AS_FLEE || a->state == AS_COWER || a->ride >= 0 || a->drive >= 0;
        Vehicle *v = F.veh >= 0 ? &veh[F.veh] : NULL;
        bool lost = !v || !v->on || v->dieT > 0 || !seat_free(F.veh) || vdist(v->pos, a->pos) > 520;
        if (gone || lost || (F.hailT -= dt) <= 0 || G.heat > 0) {
            if (!gone && a->on) { actor_say(a, lost ? "Never mind, then." : "I'll find another way."); a->state = AS_WANDER; a->stT = 1; }
            F.state = FS_NONE; F.a = -1; F.nextT = frange(20, 40); return;
        }
        if (vdist(a->pos, v->pos) < 24) { start_ride(F.veh, false); return; }
        a->state = AS_IDLE; a->stT = 30; a->extT = 0.25f;
        ai_walk_to(a, v->pos, ADEF[a->type].speed * 1.15f, dt);
        if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
        return;
    }
    if (F.state == FS_HAIL) {
        // waving you down until you come, or give up and go about their business
        bool gone = !a->on || !a->alive || a->state == AS_DEAD || a->state == AS_DOWN || a->state == AS_FLEE || a->state == AS_COWER || a->ride >= 0 || a->drive >= 0;
        if (gone || (F.hailT -= dt) <= 0 || G.heat > 0 || vdist(a->pos, P.pos) > 900) { if (!gone && a->on) { a->state = AS_WANDER; a->stT = 1; } F.state = FS_NONE; F.a = -1; F.nextT = frange(20, 40); return; }
        a->vel = (Vector2){0, 0};
        if (a->state == AS_WANDER || a->state == AS_RETURN) { a->state = AS_IDLE; a->stT = 30; }
        a->face = P.pos.x >= a->pos.x ? 1 : -1;
        if ((F.sayT -= dt) <= 0) { F.sayT = frange(6, 9); if (vdist(a->pos, P.pos) < 500) actor_say(a, rand() % 2 ? "Over here!" : "Ride! I'll pay!"); }
        return;
    }
    // aboard
    if (!a->on || !a->alive || a->state == AS_DEAD) { ui_msg("You've lost your fare."); F.state = FS_NONE; F.a = -1; F.nextT = 40; return; }
    if (a->ride < 0) {
        // knocked out of the seat, or got out themselves
        ui_msg(TextFormat("%s won't be riding with you again.", a->name[0] ? a->name : ADEF[a->type].name));
        F.state = FS_NONE; F.a = -1; F.nextT = 40; return;
    }
    if (a->hp < F.hpLow) F.hpLow = a->hp;
    if (a->hp < F.lastHp - 0.5f) {
        static const char *OW[] = {"Watch it! I'm hit!", "You call this a ride?", "That's coming off your fare!", "Get us out of here!"};
        actor_say(a, OW[rand() % 4]);
    }
    F.lastHp = a->hp;
    // small talk on the way, now and then, when nobody's shooting
    if (P.veh == a->ride && G.combatT <= 0 && (F.sayT -= dt) <= 0) {
        F.sayT = frange(28, 55);
        Vehicle *rv = &veh[a->ride];
        float left = hypotf(towns[F.dest].x - rv->pos.x / TILE, towns[F.dest].y - rv->pos.y / TILE);
        bool fast = fabsf(rv->spd) > VDEF[rv->kind].top * 0.85f, horsed = veh_horsed(rv->kind), road = (tfl[(int)(rv->pos.y / TILE)][(int)(rv->pos.x / TILE)] & TF_ROAD) != 0;
        static const char *CHAT[] = {"Never rode in one of these before.", "Nice day for it.", "My sister's in %s. She won't believe I came in style.", "You do this often? Carry folks around?",
                                     "I'd have walked, but my feet gave out two towns back.", "Is it far now?", "Pretty country out this way.", "Don't mind me. I'll just hold on."};
        const char *s;
        char b[96];
        if (fast) s = horsed ? "Easy on the horses! I'd like to get there in one piece!" : "Easy! I'd like to get there alive!";
        else if (!road && rand() % 3 == 0) s = "Is this even a road?";
        else if (left < 90 && rand() % 2) { snprintf(b, sizeof b, "%s's just up ahead, isn't it?", towns[F.dest].name); s = b; }
        else {
            int k = rand() % 8;
            if (k == 0 && horsed) s = "Good horses you've got.";
            else if (k == 2) { snprintf(b, sizeof b, CHAT[2], towns[F.dest].name); s = b; }
            else s = CHAT[k];
        }
        actor_say(a, s);
    }
    bool fight = G.combatT > 0 || G.heat > 0;
    if (fight && !F.fighting) {
        F.fights++;
        if (F.fights == 1) actor_say(a, "Lord, they're shooting at us!");
        else actor_say(a, "Again?! You said this was a quiet road!");
    }
    F.fighting = fight;
    // hurt bad: they want out, now, and they don't pay
    if (a->hp < a->hpMax * 0.35f) {
        actor_say(a, "Stop! Let me out! I'll walk!");
        ui_msg("Your fare got out. No pay for a ride like that.");
        end_ride(true);
        return;
    }
    // left sitting in the motor while you wander off
    Vehicle *v = &veh[a->ride];
    if (P.veh != a->ride) {
        F.awayT += dt;
        if (F.awayT > 90 || vdist(v->pos, P.pos) > 600) { actor_say(a, "Forget it. I'll find my own way."); ui_msg("Your fare gave up on you."); end_ride(true); return; }
    } else F.awayT = 0;
    // there: pull up in town and they pay
    if (P.veh == a->ride && town_at(v->pos) == F.dest && fabsf(v->spd) < 30) {
        int pay = fare_now();
        const char *nm = a->name[0] ? a->name : ADEF[a->type].name;
        if (pay > 0) {
            P.money += pay;
            dnum_text((Vector2){P.pos.x, P.pos.y - 20}, TextFormat("+$%d", pay), rgba(140, 240, 140, 255));
            sfx(SFX_coins, 0.7f, 1);
            bool clean = F.hpLow >= F.hp0 - 0.5f;
            actor_say(a, clean ? "Smooth as silk. Here, and something extra for you." : pay < F.base * 0.5f ? "Here. You're lucky I'm paying at all." : "We made it. Here's your money.");
            if (clean) { int tip = (int)(F.base * 0.15f) + 2; P.money += tip; pay += tip; }
            ui_msg(TextFormat("%s paid $%d for the ride.", nm, pay));
            honor_add(1);
        } else { actor_say(a, "I'm not paying for that."); ui_msg(TextFormat("%s won't pay a cent.", nm)); }
        end_ride(true);
    }
}

// the journal line and the compass, while somebody is riding with you or waving you down
bool taxi_objective(char *buf, int n, Vector2 *pos) {
    if (F.state == FS_RIDE) {
        Actor *a = &act[F.a];
        snprintf(buf, (size_t)n, "Fare: %s to %s ($%d)", a->name[0] ? a->name : ADEF[a->type].name, towns[F.dest].name, fare_now());
        if (pos) *pos = (Vector2){towns[F.dest].x * TILE + 8.f, (towns[F.dest].y + 1) * TILE + 8.f};
        return true;
    }
    return false;
}

void taxi_debug(void) {
    if (F.a >= 0) { Actor *a = &act[F.a]; fprintf(stderr, "TAXI actor at %.0f,%.0f vel %.1f,%.1f state %d ext %.2f veh %d at %.0f,%.0f d %.0f\n", a->pos.x, a->pos.y, a->vel.x, a->vel.y, a->state, a->extT, F.veh, F.veh >= 0 ? veh[F.veh].pos.x : 0, F.veh >= 0 ? veh[F.veh].pos.y : 0, F.veh >= 0 ? vdist(a->pos, veh[F.veh].pos) : 0); }
    fprintf(stderr, "TAXI state %d actor %d dest %d (%s) base %.0f now %d fights %d hail %.1f next %.1f\n", F.state, F.a, F.dest, F.dest >= 0 && F.dest < NTOWN ? towns[F.dest].name : "-", F.base, F.state == FS_RIDE ? fare_now() : 0, F.fights, F.hailT, F.nextT);
}
void taxi_force(void) { F.nextT = 0; hail_try(); }

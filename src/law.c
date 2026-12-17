#include "game.h"

static const struct { int heat, fine; const char *name; } CR[] = {
    [CR_ASSAULT] = {1, 10, "Assault"}, [CR_MURDER] = {2, 60, "Murder"}, [CR_LAWKILL] = {3, 150, "Killing a lawman"}, [CR_ROB] = {1, 15, "Robbery"},
    [CR_STORE] = {2, 40, "Armed robbery"}, [CR_BANK] = {3, 200, "Bank robbery"}, [CR_HORSE] = {1, 20, "Horse theft"}, [CR_COACH] = {3, 120, "Stage robbery"},
    [CR_VANDAL] = {1, 5, "Disturbing the peace"}, [CR_BURGLE] = {1, 10, "Burglary"}, [CR_SUSPECT] = {1, 0, "Suspicious character"}, [CR_MOTOR] = {2, 120, "Motor theft"},
    [CR_TRAIN] = {4, 300, "Train robbery"},
};
static float crimeCd[16];
static const int LAWT[] = {0, 300, 1200, 3500, 8000}, OUTT[] = {0, 200, 1000, 3500, 9000, 20000};
static const char *LAWN[] = {"Greenhorn", "Deputy", "Regulator", "Marshal", "Legend of the Law"};
static const char *OUTN[] = {"Drifter", "Thief", "Bandit", "Desperado", "Most Wanted", "Legend of the Badlands"};

int law_rank_i(void) { int r = 0; for (int i = 1; i < 5; i++) if (G.lawEarned >= LAWT[i]) r = i; return r; }
int outlaw_rank_i(void) { int r = 0; for (int i = 1; i < 6; i++) if (G.loot >= OUTT[i]) r = i; return r; }
const char *law_rank(void) { return LAWN[law_rank_i()]; }
const char *outlaw_rank(void) { return OUTN[outlaw_rank_i()]; }
// Steal enough and every gang in the territory knows your name: they let you be, and every lawman draws on sight.
bool notorious(void) { return G.loot - G.pardonLoot >= OUTT[3]; }
// A hood hides who you are, whatever you do in it. Any other mask hides you from the law until you shoot where they can see, break the law, or are wanted.
bool hooded(void) { return P.masked && (WEAR[P.wear[WR_MASK]].a == MK_SACK || WEAR[P.wear[WR_MASK]].a == MK_GAS); }
bool masked_safe(void) { return P.masked && (hooded() || P.exposeT <= 0); }
// what you steal in a hood is never put to your name
void loot_add(int amt) { G.loot += amt; if (hooded()) G.pardonLoot += amt; }
void law_saw_shot(void) {
    if (G.heat > 0 && !G.shotLaw)
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *a = &act[i];
            if (a->on && a->faction == FA_LAW && a->alive && vdist(a->pos, P.pos) < 220 && fabsf(wrap_pi(angle_to(P.pos, a->pos) - P.aim)) < 0.5f) { G.shotLaw = true; break; }
        }
    if (!P.masked || hooded() || P.exposeT > 25) return;
    int t = town_at(P.pos);
    if (t >= 0 && towns[t].lawless) return;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || a->faction != FA_LAW || !a->alive || a->state == AS_DOWN || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_JAILED) continue;
        if (vdist(a->pos, P.pos) < 260 && line_clear((Vector2){a->pos.x, a->pos.y - 6}, (Vector2){P.pos.x, P.pos.y - 6})) { P.exposeT = 30; return; }
    }
}
// what it costs to square your name, whatever state it's in
int pardon_price(void) {
    int p = 0;
    if (notorious()) p += 1000 + (G.loot - G.pardonLoot) / 4;
    if (G.bounty >= 1) p += 150 + (int)(G.bounty * 1.2f);
    if (G.honor <= -30) p += 120 - G.honor * 4;
    return p;
}
bool pardon_needed(void) { return notorious() || G.bounty >= 1 || G.honor <= -30; }

// bringing in the wanted works off a bad name: what you hand the law counts against what you took from folks
void law_goodwill(int amt) {
    if (amt <= 0) return;
    bool was = notorious();
    int unp = G.loot - G.pardonLoot;
    if (unp > 0) G.pardonLoot += amt * 3 < unp ? amt * 3 : unp;
    if (was && !notorious()) ui_msg("The law has stopped counting you among the worst of them.");
}

// hauling somebody in: the law lets a bounty hunter at work be, so long as he isn't wanted right now
bool hauling_bounty(void) {
    if (G.heat > 0 || P.exposeT > 25) return false;
    if (P.carry >= 0 && act[P.carry].on && (act[P.carry].faction == FA_OUTLAW || (act[P.carry].flags & AF_TARGET))) return true;
    if (TRL.on && TRL.hitch)
        for (int i = 0; i < TR_CAP; i++) if (TRL.cap[i] >= 0 && act[TRL.cap[i]].on && act[TRL.cap[i]].faction == FA_OUTLAW) return true;
    return false;
}
bool surrendering(void) { return G.heat > 0 && G.surrT >= 1 && !G.shotLaw; }
float law_escape_time(void) { return G.curTown >= 0 && towns[G.curTown].lawless ? 5 : 8 + 2.5f * G.heat; }
// shoot at one of them and the rest of the bunch remembers what you are
// draw on anybody inside the Hole and the whole town draws on you
void hole_breach(void) {
    bool news = false;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !a->alive || a->town != TN_HOLE || a->faction != FA_OUTLAW || (a->flags & AF_ANGRY)) continue;
        a->flags |= AF_ANGRY;
        actor_alert(a, P.pos);
        news = true;
    }
    if (news) { ui_msg("You broke the peace of the Hole. Every gun in town is on you."); sfx(SFX_alarm, 0.5f, 0.8f); }
}

void outlaws_rally(Vector2 p, float r) {
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !a->alive || a->faction != FA_OUTLAW || (a->flags & AF_ANGRY) || a->town == TN_PERDITION) continue;
        if (a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_DOWN || a->state == AS_SURRENDER || vdist(a->pos, p) > r) continue;
        a->flags |= AF_ANGRY;
        actor_alert(a, P.pos);
    }
}
void honor_add(int d) { G.honor += d; if (G.honor > 100) G.honor = 100; if (G.honor < -100) G.honor = -100; }

float price_mul(int town) {
    float m = 1;
    if (town >= 0 && town < NTOWN && towns[town].lawless) { m -= 0.04f * outlaw_rank_i(); if (G.honor > 40) m += 0.15f; }
    else { m -= 0.04f * law_rank_i(); if (G.honor < -30) m += 0.2f; }
    return m;
}

static bool witnessed(Vector2 at) {
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || a->faction == FA_ANIMAL || a->faction == FA_OUTLAW) continue;
        if (a->state == AS_DEAD || a->state == AS_TIED || a->state == AS_DOWN || a->state == AS_CARRIED || a->hp <= 0) continue;
        float d = vdist(a->pos, at);
        if (d > 230) continue;
        if (d < 60 || line_clear((Vector2){a->pos.x, a->pos.y - 6}, (Vector2){at.x, at.y - 6}) || line_clear((Vector2){a->pos.x, a->pos.y - 6}, (Vector2){P.pos.x, P.pos.y - 6})) return true;
    }
    return false;
}

void crime(int kind, Vector2 at) {
    int town = town_at(at);
    if (town >= 0 && towns[town].lawless && kind != CR_LAWKILL && kind != CR_TRAIN) return;
    if (crimeCd[kind] > 0 && kind != CR_BANK) return;
    bool seen = witnessed(at);
    if (!seen && kind != CR_BANK && kind != CR_COACH && kind != CR_TRAIN) return;
    crimeCd[kind] = kind == CR_ASSAULT || kind == CR_VANDAL ? 3 : 0.4f;
    G.bounty += CR[kind].fine * (hooded() ? 0 : P.masked ? 0.35f : 1);
    if (P.masked && !hooded()) P.exposeT = 30;
    int h = CR[kind].heat;
    bool lawNear = town >= 0;
    for (int i = 0; i < MAX_ACT && !lawNear; i++) lawNear = act[i].on && act[i].faction == FA_LAW && act[i].alive && vdist(act[i].pos, P.pos) < 520;
    if (lawNear || kind == CR_BANK || kind == CR_COACH || kind == CR_LAWKILL || kind == CR_TRAIN) {
        if (G.heat < h) G.heat = h;
        else if (h >= 2 && G.heat < 5) G.heat++;
        G.seenT = 0;
        G.lawSpawnT = fminf(G.lawSpawnT, 2.5f);
    }
    if (town >= 0) {
        towns[town].alarmT = 20;
        if (kind == CR_BANK && P.curBld >= 0) bld[P.curBld].alarmT = 30;
        if (kind == CR_BANK || kind == CR_STORE) sfx(SFX_alarm, 0.6f, 0.8f);
    }
    ui_msg(TextFormat("WANTED: %s%s", CR[kind].name, hooded() ? " (face covered - nobody knows who)" : P.masked ? " (masked)" : ""));
    ui_hint(8, "You're wanted. Get out of their sight to lose them. The price on your head stays until you pay it off.");
}

void law_clear(void) {
    G.heat = 0;
    G.seenT = G.recogT = 0;
    G.surrT = 0;
    G.shotLaw = false;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !(a->flags & AF_PURSUER)) continue;
        a->state = AS_RETURN;
        a->flags |= AF_AMBUSH;
    }
}

void law_pay(void) {
    int b = (int)ceilf(G.bounty);
    if (P.money < b) return;
    P.money -= b;
    G.bounty = 0;
    sfx(SFX_buy, 0.6f, 1);
}

static Vector2 ring_spot(float r0, float r1) {
    for (int k = 0; k < 30; k++) {
        float a = frange(0, 6.283f), r = frange(r0, r1);
        Vector2 q = {P.pos.x + cosf(a) * r, P.pos.y + sinf(a) * r * 0.7f};
        int tx = (int)(q.x / TILE), ty = (int)(q.y / TILE);
        if (tx < 4 || ty < 4 || tx >= MAP_W - 4 || ty >= MAP_H - 4 || tsolid(tx, ty) || bldAt[ty][tx] || on_screen(q, 20)) continue;
        Vector2 d;
        if (!walk_clear(q, (Vector2){q.x + 2, q.y}) || (!walk_clear(q, P.pos) && !flow_dir(q, &d))) continue;
        return q;
    }
    return (Vector2){-1, -1};
}

// vk >= 0: comes driving that kind of motor instead of riding
static int spawn_driver(int type, Vector2 p, int vk, unsigned flags) {
    int ai = actor_spawn(type, p);
    if (ai < 0) return -1;
    act[ai].flags |= flags;
    if (veh_seat(ai, vk, p) < 0) {
        int h = horse_spawn(1 + rand() % 4, p, HO_NPC);
        if (h >= 0) { act[ai].mount = (short)h; horses[h].rider = ai; }
    }
    return ai;
}

static int spawn_rider(int type, Vector2 p, bool mounted, unsigned flags) {
    int ai = actor_spawn(type, p);
    if (ai < 0) return -1;
    act[ai].flags |= flags;
    if (mounted) {
        int h = horse_spawn(1 + rand() % 4, p, HO_NPC);
        if (h >= 0) { act[ai].mount = (short)h; horses[h].rider = ai; }
    }
    return ai;
}

static void spawn_law(void) {
    int t = nearest_town(P.pos, true);
    float td = hypotf(P.pos.x / TILE - towns[t].x, P.pos.y / TILE - towns[t].y);
    Vector2 p = {-1, -1};
    bool mounted = P.horse >= 0 || P.veh >= 0 || td > towns[t].r;
    if (td < towns[t].r + 10 && towns[t].sheriff >= 0) {
        Building *b = &bld[towns[t].sheriff];
        p = (Vector2){b->doorX * TILE + 8.f, (b->y + b->h) * TILE + 10.f};
        if (on_screen(p, 10)) p = (Vector2){-1, -1};
    }
    if (p.x < 0) p = ring_spot(300, 400);
    if (p.x < 0) return;
    int type = AT_DEPUTY;
    int r = rand() % 100;
    if (G.heat >= 5) type = r < 50 ? AT_MARSHAL : r < 80 ? AT_SOLDIER : AT_DEPUTY;
    else if (G.heat >= 4) type = r < 45 ? AT_MARSHAL : AT_DEPUTY;
    else if (G.heat >= 3) type = r < 22 ? AT_MARSHAL : AT_DEPUTY;
    // out on the open road some of them come in a motor wagon, more so when you're in one
    bool motor = mounted && rand() % 100 < (P.veh >= 0 ? 45 : 20);
    int ai = motor ? spawn_driver(type, p, VK_MOTOR, AF_PURSUER) : spawn_rider(type, p, mounted, AF_PURSUER);
    if (ai >= 0) { actor_alert(&act[ai], G.seenT < 1 ? P.pos : G.lawSaw); act[ai].state = AS_HUNT; act[ai].seeT = 0; }
}

// Wanted bad enough out on the open road, and the law comes in a column of motor wagons, two men to a motor.
static float convoyT = 60;
static void spawn_convoy(void) {
    int rp = road_point_near(P.pos, 340, 520);
    Vector2 p = rp >= 0 ? rpts[rp] : ring_spot(340, 460);
    if (p.x < 0 || on_screen(p, 30)) return;
    Vector2 back = Vector2Normalize(Vector2Subtract(p, P.pos));
    int n = 2 + (G.heat >= 4) + (G.heat >= 5 && rand() % 2);
    int made = 0;
    for (int k = 0; k < n; k++) {
        Vector2 at = find_free(Vector2Add(p, Vector2Scale(back, 38.f * k)), 40);
        int dt_ = G.heat >= 5 && k == 0 ? AT_MARSHAL : AT_DEPUTY;
        int ai = spawn_driver(dt_, at, VK_MOTOR, AF_PURSUER | AF_CONVOY);
        if (ai < 0) continue;
        if (act[ai].drive < 0) { act[ai].on = false; if (act[ai].mount >= 0) { horses[act[ai].mount].on = false; act[ai].mount = -1; } continue; }
        veh[act[ai].drive].dir = Vector2Scale(back, -1);
        act[ai].strafeDir = 1;
        actor_alert(&act[ai], P.pos); act[ai].state = AS_HUNT; act[ai].seeT = 0;
        int pt = G.heat >= 5 ? (rand() % 2 ? AT_SOLDIER : AT_MARSHAL) : G.heat >= 4 && rand() % 2 ? AT_MARSHAL : AT_DEPUTY;
        int pi = actor_spawn(pt, at);
        if (pi >= 0) {
            act[pi].flags |= AF_PURSUER | AF_CONVOY;
            passenger_seat(pi, act[ai].drive);
            actor_alert(&act[pi], P.pos); act[pi].state = AS_HUNT; act[pi].seeT = 0;
        }
        made++;
    }
    if (made) { ui_banner("LAW CONVOY", "A column of motor wagons full of lawmen is coming for you."); sfx(SFX_engine_start, 0.45f, 0.9f); }
}

void convoy_force(void) { spawn_convoy(); }

static void events(float dt) {
    if (G.curTown >= 0 || G.heat > 0 || G.combatT > 0 || P.inside || P.dead) return;
    G.eventT -= dt;
    if (G.eventT > 0) return;
    G.eventT = frange(40, 80);
    for (int i = 0; i < npoi; i++) if (hypotf(P.pos.x / TILE - pois[i].x, P.pos.y / TILE - pois[i].y) < 34) return;
    int tier = region_tier(P.pos);
    bool night = G.clock < 5.5f || G.clock > 19.5f;
    int r = rand() % 100;
    if (G.bounty >= 150 && r < 32) {
        int n = 2 + (G.bounty > 600);
        for (int k = 0; k < n; k++) {
            Vector2 p = ring_spot(300, 380);
            if (p.x < 0) continue;
            int ai = k == 0 && rand() % 100 < 35 ? spawn_driver(AT_BHUNTER, p, VK_RUNABOUT, AF_PURSUER | AF_AMBUSH) : spawn_rider(AT_BHUNTER, p, true, AF_PURSUER | AF_AMBUSH);
            if (ai >= 0) { actor_alert(&act[ai], P.pos); act[ai].state = AS_HUNT; }
        }
        ui_banner("BOUNTY HUNTERS", TextFormat("They want the $%d on your head", (int)G.bounty));
        return;
    }
    int rp = road_point_near(P.pos, 320, 520);
    if (rp >= 0 && r < 55) {
        Vector2 p = rpts[rp];
        if (on_screen(p, 30)) return;
        int k = rand() % 100;
        if (k < 42 && notorious()) k = 60;   // riders who know your name tip their hats and ride on
        if (k < 42) {
            static const unsigned char T[4][3] = {{AT_BANDIT, AT_BANDIT, AT_KNIFER}, {AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER}, {AT_RIFLEMAN, AT_SHOTGUNNER, AT_DYNAMITER}, {AT_SHARP, AT_BRUTE, AT_RIFLEMAN}};
            int n = 2 + tier / 2 + rand() % 2;
            bool buggy = rand() % 100 < (tier >= 2 ? 45 : 25);
            for (int j = 0; j < n; j++) {
                Vector2 q = find_free((Vector2){p.x + frange(-30, 30), p.y + frange(-20, 20)}, 40);
                int ai = j == 0 && buggy ? spawn_driver(T[tier - 1][1], q, tier >= 2 ? VK_DUNE : VK_BUGGY, AF_AMBUSH)
                                          : spawn_rider(T[tier - 1][j % 3], q, j % 2 == 0 && T[tier - 1][j % 3] != AT_KNIFER, AF_AMBUSH);
                if (ai >= 0) { actor_alert(&act[ai], P.pos); act[ai].state = AS_HUNT; act[ai].seeT = 0; }
            }
            ui_msg("Riders coming up fast...");
        } else if (k < 82) {
            static const unsigned char C[] = {AT_MAN3, AT_MAN5, AT_RICH, AT_VAQUERO, AT_WOMAN2, AT_MINER};
            int ai = spawn_rider(C[rand() % 6], p, true, AF_TRAVELER | AF_AMBUSH);
            if (ai >= 0) { int to = rp + (rand() & 1 ? 14 : -14); if (to < 0) to = 0; if (to >= nrpts) to = nrpts - 1; act[ai].home = rpts[to]; act[ai].state = AS_RETURN; }
        } else {
            for (int j = 0; j < 2; j++) {
                int ai = spawn_rider(AT_DEPUTY, find_free((Vector2){p.x + j * 22.f, p.y}, 40), true, AF_AMBUSH);
                if (ai >= 0) { int to = rp + 16 < nrpts ? rp + 16 : rp - 16; act[ai].home = rpts[to < 0 ? 0 : to]; act[ai].state = AS_RETURN; }
            }
        }
        return;
    }
    if (night && r < 80) {
        int type = tier >= 3 && rand() % 3 == 0 ? AT_COUGAR : tier >= 2 ? AT_WOLF : AT_COYOTE;
        int n = type == AT_COUGAR ? 1 : irange(2, 4);
        Vector2 c = ring_spot(300, 360);
        if (c.x < 0) return;
        for (int j = 0; j < n; j++) {
            int ai = actor_spawn(type, find_free((Vector2){c.x + frange(-24, 24), c.y + frange(-24, 24)}, 40));
            if (ai >= 0) act[ai].flags |= AF_AMBUSH | (type != AT_COYOTE ? AF_ANGRY : 0);
        }
        return;
    }
    if (r > 82) {
        Vector2 dir = Vector2Length(P.vel) > 10 ? Vector2Normalize(P.vel) : vpolar(frange(0, 6.283f), 1);
        Vector2 q = {P.pos.x + dir.x * 300 + frange(-40, 40), P.pos.y + dir.y * 210 + frange(-40, 40)};
        int tx = (int)(q.x / TILE), ty = (int)(q.y / TILE);
        if (tx > 4 && ty > 4 && tx < MAP_W - 4 && ty < MAP_H - 4 && !tsolid(tx, ty) && !on_screen(q, 10) && (ter[ty][tx] == T_ROCK || ter[ty][tx] == T_HARD || ter[ty][tx] == T_SAND)) {
            int ai = actor_spawn(AT_SNAKE, q);
            if (ai >= 0) act[ai].flags |= AF_AMBUSH;
        }
    }
}

void law_update(float dt) {
    for (int i = 0; i < 12; i++) if (crimeCd[i] > 0) crimeCd[i] -= dt;
    bool lawlessHere = G.curTown >= 0 && towns[G.curTown].lawless;
    if (G.curTown == TN_HOLE && G.heat > 0) {
        law_clear();
        ui_msg("The law won't follow you into the Hole.");
    }
    if (G.graceT > 0) G.graceT -= dt;
    if (G.heat > 0 && (G.hints & (1u << 8)) && G.hintT <= 0 && G.seenT < 1) ui_hint(18, "Lawmen on you? Holster your gun (X), get down and stand still to give yourself up. It costs half the price on your head instead of all of it.");
    if (G.heat > 0) {
        // hands empty, feet still: the law comes to take you in instead of shooting
        bool still = P.holster && P.horse < 0 && P.veh < 0 && P.train < 0 && !P.dead && Vector2Length(P.vel) < 4 && P.dodgeT <= 0;
        if (still) {
            if (G.shotLaw && G.surrT < 1 && G.surrT + dt >= 1) ui_msg("You shot at them. They aren't taking you alive.");
            G.surrT += dt;
            if (G.surrT >= 1 && G.surrT - dt < 1 && !G.shotLaw) { ui_msg("Hands up. The law is coming to take you in."); sfx(SFX_swap, 0.4f, 0.7f); }
        } else G.surrT = 0;
        G.seenT += dt;
        int n = 0;
        for (int i = 0; i < MAX_ACT; i++) n += act[i].on && act[i].alive && act[i].faction == FA_LAW && (act[i].state == AS_FIGHT || act[i].state == AS_HUNT);
        G.lawSpawnT -= dt;
        if (G.lawSpawnT <= 0 && n < 1 + G.heat + G.heat / 2 && !lawlessHere && G.seenT < 5) { spawn_law(); G.lawSpawnT = fmaxf(5, 12 - G.heat * 1.5f); }
        convoyT -= dt;
        if (convoyT <= 0 && G.heat >= 3 && G.curTown < 0 && !P.inside && P.train < 0 && G.seenT < 6 && n < 3 + G.heat * 2) { spawn_convoy(); convoyT = frange(110, 170) - G.heat * 10; }
        float esc = law_escape_time();
        if (G.seenT > esc) {
            law_clear();
            ui_msg(G.bounty >= 1 ? TextFormat("You lost them. There's still $%d on your head.", (int)G.bounty) : "You lost them.");
            sfx(SFX_clear, 0.5f, 1);
        }
    } else if (!lawlessHere && !P.dead && notorious() && !masked_safe() && G.graceT <= 0 && !hauling_bounty()) {
        // a famous face: any lawman who gets a look at it opens fire
        bool seen = false;
        for (int i = 0; i < MAX_ACT && !seen; i++) {
            Actor *a = &act[i];
            if (!a->on || a->faction != FA_LAW || !a->alive || a->state == AS_DOWN || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_JAILED) continue;
            if (vdist(a->pos, P.pos) > (P.masked ? 110 : 210) || !line_clear((Vector2){a->pos.x, a->pos.y - 6}, (Vector2){P.pos.x, P.pos.y - 6})) continue;
            seen = true;
            if (G.recogT > 0.25f && a->barkT <= 0) { static const char *B[] = {"That's %s!", "It's the %s! Take him!", "Draw! That's the %s!"}; actor_say(a, TextFormat(B[rand() % 3], outlaw_rank())); }
        }
        if (seen) G.recogT += dt * (P.masked ? 0.7f : 1.6f);
        else G.recogT = fmaxf(0, G.recogT - dt * 0.7f);
        if (G.recogT > 1.0f) {
            G.recogT = 0;
            int h = 2 + outlaw_rank_i() - 3;
            G.heat = h < 2 ? 2 : h > 4 ? 4 : h;
            G.seenT = 0; G.lawSpawnT = 2.5f;
            ui_msg("The law knows your face. They shoot on sight.");
            ui_hint(17, "You're notorious. Gangs let you ride through their camps, but every lawman in the territory draws on sight. Whisper in Perdition can sell you a pardon.");
            sfx(SFX_alarm, 0.5f, 1);
        }
    } else if (!lawlessHere && !P.dead) {
        bool seen = false;
        float need = 40;
        if (G.bounty >= need && !masked_safe() && G.graceT <= 0 && !hauling_bounty()) {
            for (int i = 0; i < MAX_ACT && !seen; i++) {
                Actor *a = &act[i];
                if (!a->on || a->faction != FA_LAW || !a->alive || a->state == AS_DOWN || a->state == AS_TIED) continue;
                if (vdist(a->pos, P.pos) > 95 || !line_clear((Vector2){a->pos.x, a->pos.y - 6}, (Vector2){P.pos.x, P.pos.y - 6})) continue;
                seen = true;
                if (G.recogT > 0.4f && a->barkT <= 0) actor_say(a, P.masked ? "That mask don't fool me." : "Don't I know your face?");
            }
        }
        if (seen) G.recogT += dt * (P.inside ? 0.5f : 1);
        else G.recogT = fmaxf(0, G.recogT - dt * 0.7f);
        if (G.recogT > 2.6f) {
            G.recogT = 0;
            G.heat = (int)clampf(1 + G.bounty / 220, 1, 4);
            ui_msg("You've been recognized!");
            G.seenT = 0; G.lawSpawnT = 3;
            sfx(SFX_alarm, 0.5f, 1);
        }
    }
    if (P.exposeT > 0) P.exposeT -= dt;
    // crossing the line, either way
    static int was = -1;
    int now = notorious();
    if (was == 0 && now) { ui_banner("NOTORIOUS", "Outlaws know your name. Lawmen shoot on sight."); sfx(SFX_fanfare, 0.45f, 0.8f); ui_hint(17, "You're notorious. Gangs let you ride through their camps, but every lawman in the territory draws on sight. Whisper in Perdition can sell you a pardon."); }
    was = now;
    events(dt);
}

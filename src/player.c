#include "game.h"

Player P;
extern Vector2 testMove;
enum { IN_NONE, IN_TALK, IN_MOUNT, IN_VEH, IN_TIE, IN_PICKUP, IN_DROP, IN_LOOT, IN_BOARD, IN_REST, IN_EXIT, IN_COACH, IN_CHAT, IN_HARVEST, IN_CART, IN_CARTLOAD, IN_TRAIN, IN_TRAINOFF, IN_EXPRESS, IN_GOLDGRAB, IN_VAULT, IN_TRAINDRIVE, IN_FARE, IN_FREIGHT };
void coach_loot(Vehicle *v);
static void minigun_think(float dt);
static struct { int kind, idx, tx, ty, sub; char text[96]; } IT;

int cur_wpn(void) {
    if (P.veh >= 0 && veh[P.veh].kind == VK_WAR) return WP_GATLING;
    switch (P.wcur) {
    case 0: return P.slot[0];
    case 1: return P.slot[1] >= 0 ? P.slot[1] : P.slot[0];
    case 2: return WP_DYNAMITE;
    case 3: return WP_KNIFE;
    default: return WP_LASSO;
    }
}

static bool slot_ok(int s) {
    return s == 0 || s == 4 || (s == 1 && P.slot[1] >= 0) || (s == 2 && P.dynamite > 0) || (s == 3 && P.knives > 0);
}

void give_gun(int w, bool equip) {
    if (!wpn_is_gun(w)) return;
    if (!P.owned[w]) P.mag[w] = WDEF[w].mag;
    P.owned[w] = true;
    if (equip || P.slot[WDEF[w].slot] < 0) P.slot[WDEF[w].slot] = w;
}

void give_weapon(int w) {
    if (w == WP_KNIFE) { P.knives += 3; return; }
    if (w == WP_DYNAMITE) { P.dynamite += 2; return; }
    if (w == WP_LASSO || w == WP_GATLING) return;
    give_gun(w, true);
}

bool has_ammo(int w) { return WDEF[w].ammo == AM_NONE || P.mag[w] > 0 || P.ammo[WDEF[w].ammo] > 0; }

void player_new(void) {
    memset(&P, 0, sizeof P);
    P.train = P.tcar = -1;
    P.hpMax = P.hp = 100;
    P.eyeMax = P.eye = 100;
    P.stam = 100;
    P.money = 12;
    P.slot[0] = WP_RUSTY; P.slot[1] = -1;
    P.owned[WP_RUSTY] = true;
    P.mag[WP_RUSTY] = 6;
    P.ammo[AM_PISTOL] = 48;
    P.tonics = 1;
    P.face = 1;
    P.horse = P.veh = P.myVeh = P.carry = -1;
    P.holdupTgt = P.tieTgt = -1;
    P.curBld = -1;
    P.holster = true;   // the law doesn't care for a man who walks into town with his gun in his hand
    wardrobe_new();
    wardrobe_apply();
    P.pos = (Vector2){(towns[TN_GULCH].x - 40) * TILE, (towns[TN_GULCH].y + 1) * TILE + 8};
    P.myHorse = horse_spawn(0, (Vector2){P.pos.x - 26, P.pos.y + 4}, HO_PLAYER);
}

Vector2 player_hand(void) {
    float oy = P.horse >= 0 ? -18 : P.veh >= 0 ? VEHSEAT[veh[P.veh].kind][1] + (veh_closed(veh[P.veh].kind) ? 1 : -3) : -5;
    float ox = P.veh >= 0 ? VEHSEAT[veh[P.veh].kind][0] * veh[P.veh].face : 0;
    return (Vector2){P.pos.x + ox + cosf(P.aim) * 4, P.pos.y + oy + sinf(P.aim) * 3};
}

float player_speed(void) {
    float s = P.sprint ? 106 : 76;
    if (P.carry >= 0) s *= 0.68f;
    if (freight_carrying()) s *= 0.75f;
    if (WDEF[cur_wpn()].flags & WF_HEAVY) s *= 0.78f;
    s *= 1 - armor_slow();
    return s * terrain_speed(P.pos, 0);
}

void player_mount(int hi) {
    Horse *h = &horses[hi];
    if (h->rider != -1) return;
    if (h->owner == HO_SALE) { ui_msg("That one's for sale. Talk to the stablemaster."); return; }
    if (h->owner == HO_TOWN) crime(CR_HORSE, h->pos);
    if (h->park > 0) { bld[h->park - 1].horseUntil = G.day + 2; h->park = 0; }
    if (hi != P.myHorse) {
        if (P.myHorse >= 0 && horses[P.myHorse].on) horses[P.myHorse].owner = HO_WILD;
        if (h->owner == HO_WILD && h->breed != BREED[0].coat) { h->spook = 4.2f; P.bal = 1; P.balT = 0.7f; P.balPush = 0; ui_msg("Hold on! Lean the way the arrow shows - A or D!"); }
        else if (h->owner != HO_PLAYER) ui_msg(TextFormat("%s is yours now.", BREED[h->breed].name));
        P.myHorse = hi;
    }
    h->owner = HO_PLAYER;
    h->saddled = 1;
    h->rider = -2;
    P.horse = hi;
    P.pos = h->pos;
    P.dodgeT = 0;
    sfx(SFX_swap, 0.4f, 0.8f);
    if (h->spook <= 0) ui_hint(1, "Hold SHIFT to gallop. E to dismount. H whistles for your horse.");
}

void player_dismount(void) {
    if (P.horse < 0) return;
    Horse *h = &horses[P.horse];
    h->rider = -1;
    h->vel = (Vector2){0, 0};
    if (h->spook > 0) { h->owner = HO_WILD; if (P.myHorse == P.horse) P.myHorse = -1; }
    P.horse = -1;
    P.pos = find_free((Vector2){h->pos.x + (P.face > 0 ? -12 : 12), h->pos.y + 2}, 40);
}

void player_enter_veh(int vi) {
    Vehicle *v = &veh[vi];
    if (v->driver != -1 || v->dieT > 0) return;
    if (v->owner == 2) { crime(CR_MOTOR, v->pos); honor_add(-4); }
    if (v->park > 0) { bld[v->park - 1].parkUntil = G.day + 2; v->park = 0; }
    if (P.myVeh != vi) {
        if (P.myVeh >= 0 && veh[P.myVeh].on) veh[P.myVeh].owner = 0;
        if (v->owner != 1) ui_msg(TextFormat("The %s is yours now.", VDEF[v->kind].name));
    }
    v->owner = 1;
    P.myVeh = vi;
    v->driver = -2;
    P.veh = vi;
    v->vel = Vector2Scale(v->dir, v->spd); v->bogT = 0;
    P.pos = v->pos;
    sfx(SFX_door, 0.5f, 1);
    P.reloadT = 0;
    v->engT = 0;
    if (v->kind == VK_CARRIAGE) sfx(SFX_swing, 0.45f, 0.7f);   // a flick of the reins
    else if (v->kind == VK_MOTOR || v->kind == VK_RUNABOUT || v->kind == VK_DUNE || v->kind == VK_TOURING || v->kind == VK_SPEEDSTER || v->kind == VK_ARMORED || v->kind == VK_SAND || v->kind == VK_SNOWMO || v->kind == VK_SNOWBUG || veh_plow(v->kind))
        sfx(SFX_engine_start, 0.7f, v->kind == VK_SNOWMO ? 1.5f : v->kind == VK_SNOWBUG ? 0.8f : v->kind == VK_PLOW ? 1.2f : v->kind == VK_PLOWTRUCK ? 0.66f : v->kind == VK_RUNABOUT ? 1.1f : v->kind == VK_DUNE ? 1.28f : v->kind == VK_SAND ? 1.16f : v->kind == VK_SPEEDSTER ? 1.22f : v->kind == VK_ARMORED ? 0.72f : 0.92f);
    else sfx(SFX_steam_start, 0.55f, v->kind == VK_WAR ? 0.8f : 1.f);
    if (veh_snowkind(v->kind)) ui_hint(26, "WASD steers. Snow machines and sleds fly over snow and ice, and drag on bare ground.");
    if (veh_plow(v->kind)) ui_hint(28, "A plow scrapes the snow ahead of it down to packed road. What it shoves rides on the blade (the white bar) and slows you, a lot in deep drifts, until it spills off the ends. The motor works pay to have drifted roads pushed open.");
    else if (worldCountry) ui_hint(23, "WASD steers. Up here an ordinary motor crawls in snow, sticks in drifts and slides on ice.");
    else ui_hint(2, "WASD steers. Motors fly on roads and salt, and crawl through sand.");
}

void player_exit_veh(void) {
    if (P.veh < 0) return;
    Vehicle *v = &veh[P.veh];
    v->driver = -1;
    P.veh = -1;
    P.pos = find_free((Vector2){v->pos.x, v->pos.y + 14}, 50);
}

static void start_reload(void) {
    int w = cur_wpn();
    const WeaponDef *d = &WDEF[w];
    if (d->ammo >= AM_NONE || P.reloadT > 0 || P.mag[w] >= d->mag || P.ammo[d->ammo] <= 0) return;
    P.reloadT = d->reload;
    sfx(SFX_reload, 0.7f, frange(0.96f, 1.04f));
}

static void lasso_throw(void) {
    Vector2 h = player_hand();
    Vector2 d = Vector2Subtract(mouseW, h);
    float len = Vector2Length(d);
    if (len > 118) d = Vector2Scale(d, 118 / len);
    P.lassoOut = true;
    P.lassoT = 0;
    P.lassoHit = -1;
    P.lassoPos = Vector2Add(h, d);
    P.fireCd = 0.9f;
    sfx(SFX_swing2, 0.5f, 0.8f);
}

static bool roped_ok(Actor *a) { return a->state != AS_DEAD && a->state != AS_TIED && a->state != AS_CARRIED && a->type != AT_GATLING && a->type != AT_VULTURE; }

static void lasso_update(float dt) {
    if (!P.lassoOut) return;
    P.lassoT += dt;
    if (P.lassoT >= 0.2f && P.lassoHit == -1) {
        P.lassoHit = -2;
        Actor *a = actor_near(P.lassoPos, 15, roped_ok);
        if (a && line_clear(player_hand(), a->pos)) {
            bool tough = ((a->flags & (AF_BOSS | AF_TARGET)) && a->hp > a->hpMax * 0.4f && a->state != AS_DOWN) || a->type == AT_BISON || a->type == AT_BEAR;
            if (tough) { dnum_text(a->pos, "BREAKS FREE", rgba(255, 200, 120, 255)); a->stun = 0.5f; }
            else {
                P.lassoHit = (int)(a - act);
                if (a->mount >= 0) rider_dismount(a);
                if (a->drive >= 0) driver_exit(a);
                if (a->ride >= 0) passenger_exit(a);
                a->roped = 3.2f;
                a->stun = 3.2f;
                sfx(SFX_stab, 0.5f, 0.7f);
                if (a->faction == FA_CIV || a->faction == FA_LAW) crime(CR_ASSAULT, a->pos);
                if (a->faction == FA_OUTLAW && notorious() && a->town != TN_PERDITION) { a->flags |= AF_ANGRY; outlaws_rally(a->pos, 300); }
                actor_alert(a, P.pos);
                if (a->faction != FA_ANIMAL) ui_hint(5, "Roped! Get close and hold E to hogtie.");
            }
        } else {
            for (int i = 0; i < MAX_HORSE; i++) {
                Horse *h = &horses[i];
                if (!h->on || h->rider != -1 || h->owner != HO_WILD || vdist(h->pos, P.lassoPos) > 18) continue;
                h->spook = 0; h->vel = (Vector2){0, 0}; h->owner = HO_NPC;
                dnum_text(h->pos, "CALMED", rgba(160, 255, 160, 255));
                P.lassoHit = -3;
                break;
            }
        }
    }
    bool hold = P.lassoHit >= 0 && act[P.lassoHit].on && act[P.lassoHit].roped > 0 && vdist(P.pos, act[P.lassoHit].pos) < 170;
    if (hold) P.lassoPos = (Vector2){act[P.lassoHit].pos.x, act[P.lassoHit].pos.y - 7};
    if (P.lassoT > 0.5f && !hold) P.lassoOut = false;
}

// the off hand of a pair of pistols: a little behind and below the gun hand
static Vector2 dual_hand(Vector2 h) { return (Vector2){h.x - cosf(P.aim) * 3 - sinf(P.aim) * 1.5f, h.y - sinf(P.aim) * 3 + 3}; }

static void fire(float dt) {
    (void)dt;
    int w = cur_wpn();
    const WeaponDef *d = &WDEF[w];
    bool down = mdown(MOUSE_BUTTON_LEFT) || testFire || P.lmbBuf > 0, press = mpress(MOUSE_BUTTON_LEFT) || testFire || P.lmbBuf > 0;
    if (inputLock && !testFire) return;
    bool boom = d->flags & WF_BOOM, motor = boom || w == WP_MINIGUN;
    if (P.holster) { if (down && (mpress(MOUSE_BUTTON_LEFT) || testFire) && !freight_carrying()) { P.holster = false; P.lmbBuf = 0; P.fireCd = fmaxf(P.fireCd, 0.2f); sfx(SFX_cock, 0.35f, 1.25f); } if (!motor) P.spin = 0; return; }
    // the miniguns' motors run on their own (see minigun_think); a hand crank turns while the trigger is held
    if ((d->flags & WF_CRANK) && !motor) P.spin = down ? fminf(1, P.spin + dt / 0.6f) : fmaxf(0, P.spin - dt * 1.5f);
    else if (!motor) P.spin = 0;
    if (!down || P.fireCd > 0) return;
    if (motor && P.spin < 0.35f) return;   // the barrels must be turning before it feeds
    P.lmbBuf = 0;
    float rate = d->rate * (P.deadeye ? 1.3f : 1) * (motor ? 0.25f + 0.75f * P.spin : d->flags & WF_CRANK ? 0.55f + 0.45f * P.spin : 1);
    if (d->cls == WC_GATLING) {
        if (P.gover || P.veh < 0) return;
        Vehicle *v = &veh[P.veh];
        Vector2 m = {v->pos.x, v->pos.y - 22};
        fire_weapon(w, Vector2Add(m, vpolar(P.aim, 14)), P.aim, -1, false, 1.4f);
        law_saw_shot();
        P.fireCd = fmaxf(P.fireCd, -0.05f) + 1.f / rate;
        P.gfireT = 0;
        P.gheat += 1 / 70.f;
        if (P.gheat >= 1) { P.gheat = 1; P.gover = true; sfx(SFX_steam_start, 0.6f, 1.3f); ui_msg("The barrels are glowing. Let them cool!"); }
        P.recoil = 1;
        shake_add(1.3f);
        noise_at(P.pos, 460, true);
        return;
    }
    Vector2 hand = player_hand();
    if (d->cls == WC_LASSO) { if (press && !P.lassoOut) lasso_throw(); return; }
    if (d->cls == WC_THROW) {
        if (!press) return;
        if (w == WP_DYNAMITE) {
            if (P.dynamite <= 0) return;
            P.dynamite--;
            throw_dynamite(hand, mouseW, true);
            P.fireCd = 0.7f;
        } else {
            if (P.knives <= 0) return;
            P.knives--;
            Bullet *b = bullet_add(-1, WP_KNIFE, hand, P.aim, false);
            if (b) b->kind = BU_KNIFE;
            P.fireCd = 0.45f;
            sfx(SFX_swing, 0.5f, 1.3f);
        }
        if (!slot_ok(P.wcur)) P.wcur = 0;
        return;
    }
    // pistol whip when someone is in your face
    if (press && P.horse < 0 && P.veh < 0) {
        Actor *a = actor_near((Vector2){P.pos.x + cosf(P.aim) * 9, P.pos.y - 4 + sinf(P.aim) * 9}, 13, roped_ok);
        if (a && a->state != AS_DOWN && a->faction != FA_ANIMAL) {
            P.meleeT = 0.22f; P.meleeAng = P.aim; P.fireCd = 0.34f;
            damage_actor(a, 24, vpolar(P.aim, 1), false, true);
            a->stun = fmaxf(a->stun, 0.7f);
            sfx(SFX_bonk, 0.6f, frange(0.9f, 1.1f));
            shake_add(2);
            return;
        }
    }
    if (P.mag[w] <= 0) {
        if (press) { if (P.ammo[d->ammo] > 0) start_reload(); else { sfx(SFX_noammo, 0.9f, 1); ui_msg("Out of ammo!"); } }
        P.fireCd = 0.2f;
        return;
    }
    P.reloadT = 0;
    P.mag[w]--;
    if (d->flags & WF_DUAL) { P.dualSide ^= 1; if (P.dualSide) hand = dual_hand(hand); }
    Vector2 muz = {hand.x + cosf(P.aim) * (WMUZ[d->ws][0] + 1), hand.y + sinf(P.aim) * (WMUZ[d->ws][0] + 1)};
    if (!line_clear((Vector2){P.pos.x, P.pos.y - 5}, muz)) muz = hand;
    fire_weapon(w, muz, P.aim, -1, false, 1);
    law_saw_shot();
    P.fireCd = fmaxf(P.fireCd, -0.05f) + 1.f / rate;   // keep the part of a frame left over, so a fast gun keeps its rate
    P.recoil = 1;
    float kick = d->cls == WC_SHOTGUN ? 2.4f + d->pellets * d->dmg * 0.012f : 1.0f + d->dmg * 0.03f;
    shake_add(kick > 5.5f ? 5.5f : kick);
    noise_at(P.pos, (d->flags & WF_QUIET) ? 50 : 460, !(d->flags & WF_QUIET));
    if ((d->flags & WF_JAM) && P.mag[w] > 0 && frand() < (d->rate > 5 ? 0.025f : 0.05f)) {
        P.fireCd = 0.85f;
        sfx(SFX_noammo, 0.7f, 0.8f);
        dnum_text((Vector2){P.pos.x, P.pos.y - 14}, "JAMMED", rgba(255, 200, 120, 255));
        return;
    }
    if (P.mag[w] <= 0 && SV.autoReload) start_reload();
}

static bool keeper_ok(Actor *a) { return a->role != RO_NONE && a->state != AS_DEAD && a->state != AS_FLEE && a->state != AS_COWER && a->state != AS_FIGHT; }
static bool tie_ok(Actor *a) { if (a->faction == FA_ANIMAL) return false; return a->state == AS_DOWN || a->state == AS_SURRENDER || (a->roped > 0 && a->state != AS_DEAD && a->state != AS_TIED && a->state != AS_CARRIED); }
static bool tied_ok(Actor *a) { return a->state == AS_TIED; }
static bool holdup_ok(Actor *a) {
    return a->faction != FA_ANIMAL && a->faction != FA_OUTLAW && a->state != AS_DEAD && a->state != AS_TIED && a->state != AS_CARRIED && a->state != AS_FIGHT && a->state != AS_JAILED && !(a->flags & AF_ROBBED);
}

static void find_interact(void) {
    IT.kind = IN_NONE;
    IT.text[0] = 0;
    if (P.train >= 0) {
        int left = 0, lk = train_loot_kind(&left);
        if (lk == 1) { IT.kind = IN_GOLDGRAB; snprintf(IT.text, sizeof IT.text, "[Hold E] Grab gold (%d left)", left); return; }
        if (lk == 2) { IT.kind = IN_VAULT; snprintf(IT.text, sizeof IT.text, "[Hold E] Crack the vault"); return; }
        if (lk == 3) { IT.kind = IN_VAULT; snprintf(IT.text, sizeof IT.text, "[Hold E] Break the strongbox"); return; }
        int tc = train_controls();
        if (tc) { IT.kind = IN_TRAINDRIVE; snprintf(IT.text, sizeof IT.text, tc == 2 ? "[E] Let go of the controls" : "[E] Take the controls"); return; }
        IT.kind = IN_TRAINOFF;
        snprintf(IT.text, sizeof IT.text, train_riding_moving() ? "[Space] Jump off" : "[E] Get off");
        return;
    }
    {
        int ti, ck;
        if (train_board_spot(&ti, &ck)) {
            IT.kind = IN_TRAIN; IT.idx = ti; IT.sub = ck;
            if (train_paying(ti)) snprintf(IT.text, sizeof IT.text, "[E] Board the train ($%d)", train_fare());
            else snprintf(IT.text, sizeof IT.text, P.horse >= 0 || P.veh >= 0 ? "[E] Jump aboard" : trains[ti].spd > 12 ? "[E] Hop on" : "[E] Climb aboard");
            return;
        }
    }
    if (freight_prompt(IT.text, sizeof IT.text)) { IT.kind = IN_FREIGHT; return; }
    if (P.horse >= 0) { IT.kind = IN_EXIT; snprintf(IT.text, sizeof IT.text, "[E] Dismount"); return; }
    if (P.veh >= 0 && taxi_prompt(IT.text, sizeof IT.text)) { IT.kind = IN_FARE; return; }
    if (P.veh >= 0) { IT.kind = IN_EXIT; snprintf(IT.text, sizeof IT.text, "[E] Get out"); return; }
    Actor *a = actor_near(P.pos, 17, tie_ok);
    if (a && P.carry < 0) { IT.kind = IN_TIE; IT.idx = (int)(a - act); snprintf(IT.text, sizeof IT.text, "[Hold E] Hogtie"); return; }
    a = actor_near(P.pos, 16, tied_ok);
    if (a && TRL.on && vdist(TRL.pos, P.pos) < 24 && vdist(TRL.pos, P.pos) < vdist(a->pos, P.pos)) a = NULL;   // the cart is the nearer thing
    if (a && P.carry < 0) { IT.kind = IN_PICKUP; IT.idx = (int)(a - act); snprintf(IT.text, sizeof IT.text, "[E] Pick up %.20s   [Hold E] Untie", a->name[0] ? a->name : ADEF[a->type].name); return; }
    a = actor_near(P.pos, 40, keeper_ok);
    if (P.carry >= 0 && P.curBld >= 0 && bld[P.curBld].role == RO_SHERIFF && bld[P.curBld].keeper >= 0 && spawns[bld[P.curBld].keeper].actor >= 0 && keeper_ok(&act[spawns[bld[P.curBld].keeper].actor]))
        a = &act[spawns[bld[P.curBld].keeper].actor];
    // carrying somebody, the only keeper E talks to is a sheriff who will take an outlaw off your hands
    if (a && P.carry >= 0 && !(a->role == RO_SHERIFF && act[P.carry].faction == FA_OUTLAW && bounty_can_turn_in())) a = NULL;
    if (a && (a->role == RO_SHERIFF || vdist(a->pos, P.pos) < 24 || line_clear((Vector2){P.pos.x, P.pos.y - 6}, (Vector2){a->pos.x, a->pos.y - 6}))) {
        static const char *RN[] = {"", "Shop", "Gunsmith", "Bartender", "Doctor", "Teller", "Stablemaster", "Sheriff", "Stage line", "Mechanic", "Fence", "Hotel", "Ticket clerk", "Tailor", "Armorer"};
        IT.kind = IN_TALK; IT.idx = (int)(a - act);
        snprintf(IT.text, sizeof IT.text, "[E] %s", a->role == RO_SHERIFF && bounty_can_turn_in() ? "Turn in bounty" : RN[a->role]);
        return;
    }
    {
        int cw = P.carry < 0 ? caravan_wagon_near(P.pos) : -1;
        if (cw >= 0) { IT.kind = IN_COACH; IT.idx = cw; snprintf(IT.text, sizeof IT.text, "[Hold E] Go through the wagon"); return; }
    }
    for (int i = 0; i < MAX_VEH && P.carry < 0; i++)
        if (veh[i].on && veh[i].kind == VK_COACH && veh[i].fireCd > 0 && veh[i].smokeT <= 0 && vdist(veh[i].pos, P.pos) < 32) {
            IT.kind = IN_COACH; IT.idx = i; snprintf(IT.text, sizeof IT.text, "[Hold E] Break open the strongbox"); return;
        }
    // A carcass to skin, a vein to dig, a tree to cut. Looked for now so that it can win over a horse or motor standing further off.
    char htext[sizeof IT.text];
    int htx = 0, hty = 0, hidx = -1;
    int hk = P.carry >= 0 ? -1 : harvest_find(htext, sizeof htext, &htx, &hty, &hidx);
    float hd = hk == 1 ? vdist(act[hidx].pos, P.pos) : hk > 1 ? vdist((Vector2){htx * TILE + 8.f, hty * TILE + 10.f}, P.pos) : 1e9f;
    float cd = TRL.on ? vdist(TRL.pos, P.pos) : 1e9f;
    if (cd < 26 && P.carry >= 0 && trailer_captives() < TRDEF[TRL.kind].men) {
        IT.kind = IN_CARTLOAD;
        snprintf(IT.text, sizeof IT.text, "[E] Load %.20s on the cart", act[P.carry].name[0] ? act[P.carry].name : ADEF[act[P.carry].type].name);
        return;
    }
    for (int i = 0; i < MAX_VEH; i++)
        if (veh[i].on && veh[i].driver == -1 && veh[i].dieT <= 0 && veh[i].kind != VK_COACH && vdist(veh[i].pos, P.pos) < 24 && vdist(veh[i].pos, P.pos) <= hd && vdist(veh[i].pos, P.pos) <= cd) {
            IT.kind = IN_VEH; IT.idx = i; snprintf(IT.text, sizeof IT.text, veh[i].owner == 2 ? "[E] Steal %s" : "[E] Drive %s", VDEF[veh[i].kind].name); return;
        }
    float bd = 22; int bh = -1;
    for (int i = 0; i < MAX_HORSE; i++)
        if (horses[i].on && horses[i].rider == -1 && vdist(horses[i].pos, P.pos) < bd) { bd = vdist(horses[i].pos, P.pos); bh = i; }
    if (cd < 24 && P.carry < 0 && cd <= hd && (bh < 0 || cd < bd)) {
        IT.kind = IN_CART;
        snprintf(IT.text, sizeof IT.text, TRL.kind ? "[E] Freight wagon" : "[E] Cart");
        return;
    }
    if (bh >= 0 && bd <= hd) {
        IT.kind = IN_MOUNT; IT.idx = bh;
        Horse *h = &horses[bh];
        snprintf(IT.text, sizeof IT.text, h->owner == HO_TOWN ? "[E] Steal horse" : h->owner == HO_SALE ? "%s - for sale" : "[E] Mount %s", BREED[h->breed].name);
        return;
    }
    int ptx = (int)floorf(P.pos.x / TILE), pty = (int)floorf(P.pos.y / TILE);
    float best = 30;
    for (int ty = pty - 2; ty <= pty + 1 && P.carry < 0; ty++)
        for (int tx = ptx - 2; tx <= ptx + 2; tx++) {
            if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) continue;
            int o = obj[ty][tx];
            if (!o) continue;
            int fl = PROPDEF[o].flags;
            Vector2 c = {tx * TILE + PROPDEF[o].wt * 8.f, ty * TILE + 8.f};
            float d = vdist(c, P.pos);
            if (d > best) continue;
            if ((fl & PF_LOOT) && !ost[ty][tx]) {
                if (o == PR_REGISTER || o == PR_TELLER) {
                    Building *b = bldAt[ty][tx] ? &bld[bldAt[ty][tx] - 1] : NULL;
                    if (!b || (b->keeper >= 0 && spawns[b->keeper].actor >= 0 && act[spawns[b->keeper].actor].state != AS_DEAD && act[spawns[b->keeper].actor].state != AS_COWER && act[spawns[b->keeper].actor].state != AS_FLEE)) continue;
                }
                best = d; IT.kind = IN_LOOT; IT.tx = tx; IT.ty = ty;
                snprintf(IT.text, sizeof IT.text, o == PR_SAFE ? "[Hold E] Crack safe" : o == PR_DRAWERS ? "[Hold E] Search" : o == PR_CHEST ? "[Hold E] Open the chest" : "[Hold E] Loot");
            } else if (o == PR_BOARD) { best = d; IT.kind = IN_BOARD; IT.tx = tx; IT.ty = ty; snprintf(IT.text, sizeof IT.text, "[E] Bounty board"); }
            else if (o == PR_CAMPFIRE && d < 26) { best = d; IT.kind = IN_REST; IT.tx = tx; IT.ty = ty; snprintf(IT.text, sizeof IT.text, "[E] Rest by the fire"); }
        }
    if (IT.kind != IN_NONE) return;
    if (P.carry >= 0) { IT.kind = IN_DROP; snprintf(IT.text, sizeof IT.text, "[E] Put down"); return; }
    if (hk > 0) { IT.kind = IN_HARVEST; IT.sub = hk; IT.tx = htx; IT.ty = hty; IT.idx = hidx; snprintf(IT.text, sizeof IT.text, "%s", htext); return; }
    if (hk == 0) { snprintf(IT.text, sizeof IT.text, "%s", htext); return; }
    // anybody close enough to pass the time of day with
    if (G.heat == 0 && P.holdupTgt < 0) {
        float cd = 26; int ci = -1;
        for (int i = 0; i < MAX_ACT; i++) {
            Actor *q = &act[i];
            if (!q->on || !talk_ok(q)) continue;
            float d = vdist(q->pos, P.pos);
            if (d < cd && line_clear((Vector2){P.pos.x, P.pos.y - 6}, (Vector2){q->pos.x, q->pos.y - 6})) { cd = d; ci = i; }
        }
        if (ci >= 0) {
            IT.kind = IN_CHAT; IT.idx = ci; snprintf(IT.text, sizeof IT.text, "[E] Talk to %s", act[ci].name[0] ? act[ci].name : ADEF[act[ci].type].name);
            ui_hint(9, "Press E next to anyone to talk. Folks know where things are, and who is hiding where.");
        }
    }
    // the barred gate of the Roost says why it will not open
    if (IT.kind == IN_NONE && !IT.text[0] && !roost_gate_open()) {
        Vector2 gc = {(roostGateX + 1.5f) * TILE, (roostGateY + 1) * TILE};
        if (fabsf(P.pos.x - gc.x) < 46 && P.pos.y > gc.y - 4 && P.pos.y < gc.y + 44) {
            snprintf(IT.text, sizeof IT.text, "Chained shut. Needs the key, or dynamite.");
            ui_hint(13, G.chapter >= 5 ? "Vulture's Roost is barred from inside. Rosa Delgado in Perdition carries the key. Three sticks of dynamite would open it too."
                                       : "Vulture's Roost is barred from inside. Crane's right hand carries the key. Three sticks of dynamite would open it too.");
        }
    }
}

static bool can_stick_up(void) {
    if (P.holster || cur_wpn() == WP_LASSO || (P.veh >= 0 && veh[P.veh].kind == VK_WAR)) return false;
    float sp = P.horse >= 0 ? Vector2Length(horses[P.horse].vel) : P.veh >= 0 ? fabsf(veh[P.veh].spd) : 0;
    return sp < 90;
}
static int stage_under_aim(void) {
    for (int i = 0; i < MAX_VEH; i++) {
        Vehicle *v = &veh[i];
        if (!v->on || v->kind != VK_COACH || v->fireCd > 0 || v->smokeT > 0 || v->dieT > 0) continue;
        if (vdist((Vector2){v->pos.x, v->pos.y - 10}, mouseW) < 26 && vdist(v->pos, P.pos) < 140) return i;
    }
    return -1;
}

const char *interact_prompt(void) {
    if (P.dead || ui_blocking()) return "";
    bool mounted = P.horse >= 0 || P.veh >= 0;
    if (P.holdupTgt < 0 && (IT.kind == IN_NONE || mounted) && can_stick_up()) {
        Actor *a = actor_near(mouseW, 20, holdup_ok);
        if (a && vdist(a->pos, P.pos) < 110 && a->faction == FA_CIV && a->type != AT_COW) return "[F] Stick 'em up";
        if (stage_under_aim() >= 0) return "[F] Stick up the stage";
    }
    if (P.horse >= 0 && Vector2Length(horses[P.horse].vel) > 12) return "";
    if (P.veh >= 0 && fabsf(veh[P.veh].spd) > 12) return "";
    return IT.text;
}

static void loot_prop(int tx, int ty) {
    int o = obj[ty][tx];
    Vector2 c = {tx * TILE + 8.f, ty * TILE + 14.f};
    ost[ty][tx] = 1;
    int tier = region_tier(c), amt = 0;
    Building *b = bldAt[ty][tx] ? &bld[bldAt[ty][tx] - 1] : NULL;
    int town = b ? b->town : 255;
    if (b && b->town < NTOWN) tier = towns[b->town].tier;
    float lm = 1 + 0.05f * outlaw_rank_i();
    switch (o) {
    case PR_STRONGBOX: if (notorious()) outlaws_rally(c, 360); amt = irange(18, 40) * tier; if (rand() % 3 == 0) pickup_add(PK_GOLD, c, 0); pickup_add(PK_AMMO_P + rand() % 3, c, 0); if (rand() % 3 == 0) pickup_add(PK_DYN, c, 0); break;
    case PR_SAFE: amt = b && b->kind == BK_BIGBANK ? irange(900, 1250) : irange(260, 420) * tier; pickup_add(PK_GOLD, c, 0); if (b) { b->robbedDay = G.day; crime(CR_BANK, c); } break;
    case PR_REGISTER: amt = irange(30, 60) * tier; if (b) { b->robbedDay = G.day; crime(CR_STORE, c); } break;
    case PR_TELLER: amt = irange(60, 110) * tier; if (b) { b->robbedDay = G.day; crime(CR_BANK, c); } break;
    case PR_DRAWERS: amt = irange(3, 14) * tier; if (rand() % 4 == 0) pickup_add(PK_TONIC, c, 0); if (town < NTOWN) crime(CR_BURGLE, c); break;
    case PR_CHEST:
        // an old miner's or an old outlaw's: money, and sometimes something better
        amt = irange(40, 90) * tier;
        pickup_add(PK_GOLD, c, 0);
        if (rand() % 2) pickup_add(PK_GOLD, (Vector2){c.x + 6, c.y}, 0);
        if (rand() % 3 == 0) pickup_add(PK_TONIC, c, 0);
        if (rand() % 3 == 0) pickup_add(PK_DYN, c, 0);
        pickup_add(PK_AMMO_P + rand() % 3, c, 0);
        break;
    }
    amt = (int)(amt * lm);
    if (o != PR_STRONGBOX && o != PR_DRAWERS && o != PR_CHEST && town < NTOWN) {
        loot_add(amt);
        if (o == PR_SAFE) {
            bool all = true;
            for (int y = b->y; y < b->y + b->h; y++) for (int x = b->x; x < b->x + b->w; x++) if (obj[y][x] == PR_SAFE && !ost[y][x]) all = false;
            if (all) heist_done(b->kind == BK_BIGBANK ? 4 : town == TN_COPPER ? 3 : 2);
        }
        if (o == PR_REGISTER && town == TN_GULCH) heist_done(0);
    }
    cash_burst(c, amt);
    sfx(SFX_chest, 0.6f, 1);
}

// cut someone loose: a man with a price on him comes up fighting, anybody else is just glad of it
static void untie(Actor *a) {
    if (a->state != AS_TIED) return;
    a->state = AS_IDLE; a->roped = 0; a->vel = (Vector2){0, 0}; a->stun = 0.5f; a->koed = false;
    a->hp = fmaxf(a->hp, a->hpMax * 0.3f);
    if (a->bounty >= 0 && a->bounty < MAX_BOUNTY && bounties[a->bounty].state == BS_ALIVE) { bounties[a->bounty].state = BS_ACTIVE; bounties[a->bounty].actor = (short)(a - act); }
    dnum_text(a->pos, "UNTIED", rgba(200, 230, 255, 255));
    sfx(SFX_pickup, 0.5f, 1.1f);
    if ((a->flags & AF_TARGET) || (a->faction == FA_OUTLAW && !notorious())) {
        a->state = AS_FIGHT; a->reactT = 0.6f; a->flags |= AF_ANGRY;
        actor_alert(a, P.pos);
        actor_say(a, "Big mistake, friend.");
    } else if (a->faction == FA_ANIMAL) {
        a->state = AS_FLEE; a->stT = 8; a->lastSeen = P.pos;
    } else {
        static const char *THX[] = {"Much obliged.", "Thank you kindly.", "I owe you one.", "About time somebody did."};
        actor_say(a, THX[rand() % 4]);
        if (a->faction == FA_OUTLAW) a->state = AS_WANDER;
    }
}

static void interact(float dt) {
    bool press = kpress(KEY_E), hold = kdown(KEY_E) && !inputLock;
    if (IT.kind != IN_TIE && IT.kind != IN_LOOT && IT.kind != IN_COACH && IT.kind != IN_HARVEST && IT.kind != IN_GOLDGRAB && IT.kind != IN_VAULT && IT.kind != IN_PICKUP) P.useT = 0;
    P.useNeed = IT.kind == IN_TIE ? 0.85f : IT.kind == IN_PICKUP ? 1.1f : IT.kind == IN_COACH ? 1.6f : IT.kind == IN_GOLDGRAB ? 0.8f : IT.kind == IN_VAULT ? 4.5f : IT.kind == IN_HARVEST ? harvest_time(IT.sub) : IT.kind == IN_LOOT && obj[IT.ty][IT.tx] == PR_SAFE ? 1.8f : 0.7f;
    switch (IT.kind) {
    case IN_EXIT: if (press) { if (P.horse >= 0) player_dismount(); else player_exit_veh(); } break;
    case IN_TRAIN: if (press) train_board(IT.idx, IT.sub); break;
    case IN_FARE: if (press) taxi_board(); break;
    case IN_FREIGHT: if (press) freight_use(); break;
    case IN_TRAINOFF: if (press && !train_riding_moving()) train_alight(); break;
    case IN_TRAINDRIVE: if (press) { if (train_controls() == 2) train_release_controls(); else train_take_controls(); } break;
    case IN_GOLDGRAB:
        if (hold) {
            P.useT += dt;
            if (P.useT > P.useNeed) { P.useT = 0; train_grab_gold(); }
        } else P.useT = 0;
        break;
    case IN_VAULT:
        if (hold) {
            P.useT += dt;
            if (P.useT > P.useNeed) { P.useT = 0; train_crack_vault(); }
        } else P.useT = 0;
        break;
    case IN_TIE:
        if (hold) {
            P.useT += dt;
            Actor *a = &act[IT.idx];
            a->stun = fmaxf(a->stun, 0.3f);
            if (P.useT > 0.85f) {
                P.useT = 0;
                a->state = AS_TIED; a->roped = 0; a->vel = (Vector2){0, 0};
                P.lassoOut = false;
                sfx(SFX_stab, 0.5f, 0.6f);
                dnum_text(a->pos, "HOGTIED", rgba(255, 230, 150, 255));
                if (a->flags & AF_TARGET) bounty_target_down(a, false);
                else if (a->faction == FA_OUTLAW) honor_add(1);
                ui_hint(6, "Pick them up with E, load them on your horse, and haul them to any sheriff.");
            }
        } else P.useT = 0;
        break;
    case IN_PICKUP:
        // a tap picks them up; holding E works the knots loose instead
        if (hold) {
            P.useT += dt;
            if (P.useT > P.useNeed) { P.useT = 0; untie(&act[IT.idx]); }
        } else {
            if (P.useT > 0 && P.useT < 0.3f) { act[IT.idx].state = AS_CARRIED; P.carry = IT.idx; sfx(SFX_pickup, 0.5f, 0.8f); }
            P.useT = 0;
        }
        break;
    case IN_CARTLOAD:
        if (press && P.carry >= 0 && trailer_load(P.carry)) { P.carry = -1; sfx(SFX_pickup, 0.5f, 0.7f); ui_hint(15, "Tied men on the cart count when you see a sheriff, as long as the cart is standing close by."); }
        break;
    case IN_CART: if (press) ui_open(-5, -1); break;
    case IN_DROP:
        if (press && P.carry >= 0) { Actor *a = &act[P.carry]; a->state = AS_TIED; a->pos = find_free((Vector2){P.pos.x + P.face * 10, P.pos.y + 2}, 30); P.carry = -1; }
        break;
    case IN_TALK:
        if (press) {
            Actor *a = &act[IT.idx];
            if (a->faction == FA_LAW && notorious() && !masked_safe() && !(G.curTown >= 0 && towns[G.curTown].lawless)) { G.recogT = 2; actor_say(a, "I know that face!"); break; }
            if (iron_refuse(a)) break;
            ui_open(a->role, a->bld);
        }
        break;
    case IN_CHAT: if (press && !iron_refuse(&act[IT.idx])) talk_start(IT.idx); break;
    case IN_MOUNT: if (press) player_mount(IT.idx); break;
    case IN_VEH: if (press) player_enter_veh(IT.idx); break;
    case IN_BOARD: if (press) { int t = town_at(P.pos); if (t >= 0) { G.uiTown = t; ui_open(-1, -1); } } break;
    case IN_REST: if (press) ui_open(-2, -1); break;
    case IN_LOOT:
        if (hold) {
            P.useT += dt;
            if (P.useT > P.useNeed) { P.useT = 0; loot_prop(IT.tx, IT.ty); }
        } else P.useT = 0;
        break;
    case IN_COACH:
        if (hold) {
            P.useT += dt;
            if (P.useT > P.useNeed) { P.useT = 0; if (veh[IT.idx].kind == VK_WAGON) caravan_loot(IT.idx); else coach_loot(&veh[IT.idx]); }
        } else P.useT = 0;
        break;
    case IN_HARVEST:
        if (hold) {
            P.useT += dt;
            P.vel = (Vector2){0, 0};
            harvest_tick(IT.sub, IT.tx, IT.ty, P.useT, dt);
            if (P.useT > P.useNeed) { P.useT = 0; harvest_do(IT.sub, IT.tx, IT.ty, IT.idx); }
        } else P.useT = 0;
        break;
    }
}

static void holdup(float dt) {
    if (P.holdupTgt >= 0) {
        Actor *a = &act[P.holdupTgt];
        float ad = fabsf(wrap_pi(angle_to(P.pos, a->pos) - P.aim));
        if (!a->on || a->state != AS_COWER || vdist(a->pos, P.pos) > 150 || ad > 0.7f || cur_wpn() == WP_LASSO) { P.holdupTgt = -1; return; }
        a->stT = 3;
        P.holdupT += dt;
        float need = a->role != RO_NONE ? 2.4f : 1.2f;
        if (P.holdupT >= need) {
            a->flags |= AF_ROBBED;
            int amt = a->cash;
            a->cash = 0;
            Building *b = a->bld >= 0 ? &bld[a->bld] : NULL;
            int kind = CR_ROB;
            if (a->role != RO_NONE && b) {
                int tier = b->town < NTOWN ? towns[b->town].tier : 1;
                bool fresh = G.day - b->robbedDay > 1.5f;
                if (a->role == RO_BANK) { amt = fresh ? irange(140, 220) * tier : irange(5, 20); kind = CR_BANK; }
                else { amt = fresh ? irange(45, 85) * tier : irange(3, 12); kind = CR_STORE; if (b->town == TN_GULCH && a->role == RO_STORE && fresh) heist_done(0); }
                b->robbedDay = G.day;
                for (int y = b->y; y < b->y + b->h; y++) for (int x = b->x; x < b->x + b->w; x++) if (obj[y][x] == PR_REGISTER || obj[y][x] == PR_TELLER) ost[y][x] = 1;
            }
            amt = (int)(amt * (1 + 0.05f * outlaw_rank_i()));
            loot_add(amt);
            // keepers toss it over the counter so it lands where you can reach it
            Vector2 drop = {a->pos.x, a->pos.y + 10};
            if (a->role != RO_NONE) drop = Vector2Add(P.pos, Vector2Scale(Vector2Normalize(Vector2Subtract(a->pos, P.pos)), 10));
            cash_burst(drop, amt);
            actor_say(a, a->role != RO_NONE ? "That's all of it! Go!" : "Take it! Don't shoot!");
            crime(kind, a->pos);
            honor_add(-3);
            P.holdupTgt = -1;
            a->state = AS_FLEE; a->stT = 8;
        }
        return;
    }
    if (!kpress(KEY_F) || !can_stick_up()) return;
    Actor *a = actor_near(mouseW, 22, holdup_ok);
    if (!a || vdist(a->pos, P.pos) > 115 || !line_clear((Vector2){P.pos.x, P.pos.y - 6}, (Vector2){a->pos.x, a->pos.y - 6})) {
        int s = stage_under_aim();
        if (s < 0) return;
        sfx(SFX_alarm, 0.25f, 1.6f);
        dnum_text((Vector2){P.pos.x, P.pos.y - 14}, "STICK 'EM UP!", rgba(255, 220, 120, 255));
        coach_holdup(&veh[s]);
        return;
    }
    sfx(SFX_alarm, 0.25f, 1.6f);
    dnum_text((Vector2){P.pos.x, P.pos.y - 14}, "STICK 'EM UP!", rgba(255, 220, 120, 255));
    if (a->faction == FA_LAW) { crime(CR_ASSAULT, a->pos); return; }
    if ((a->flags & AF_ARMED) && rand() % 100 < 40) {
        a->flags |= AF_ANGRY;
        actor_say(a, "Like hell!");
        actor_alert(a, P.pos);
        crime(CR_ASSAULT, a->pos);
        return;
    }
    a->state = AS_COWER; a->stT = 3;
    a->vel = (Vector2){0, 0};
    P.holdupTgt = (int)(a - act);
    P.holdupT = 0;
    actor_say(a, "Don't shoot!");
    noise_at(a->pos, 110, false);
}

static void drive(float dt) {
    Vehicle *v = &veh[P.veh];
    const VehDef *d = &VDEF[v->kind];
    Vector2 in = {(float)(kdown(KEY_D) || kdown(KEY_RIGHT)) - (float)(kdown(KEY_A) || kdown(KEY_LEFT)), (float)(kdown(KEY_S) || kdown(KEY_DOWN)) - (float)(kdown(KEY_W) || kdown(KEY_UP))};
    if (testMove.x || testMove.y) in = testMove;
    float top = d->top * veh_ground(v->kind, v->pos);
    if (veh_plow(v->kind)) top *= plow_blade(v, dt);
    if (v->hp < v->hpMax * 0.3f) top *= 0.7f;
    if (P.veh == P.myVeh) top *= trailer_drag(2);
    int tx0 = (int)floorf(v->pos.x / TILE), ty0 = (int)floorf(v->pos.y / TILE);
    int gt = tx0 >= 0 && ty0 >= 0 && tx0 < MAP_W && ty0 < MAP_H ? ter[ty0][tx0] : T_SAND;
    bool ice = gt == T_ICE;
    // a drift holds an ordinary motor that's lost its way on: below a crawl the wheels only spin
    bool bogged = false;
    if (gt == T_DEEP && !veh_snowkind(v->kind) && !veh_plow(v->kind)) {
        v->bogT = v->spd < 24 ? v->bogT + dt : 0;
        if (v->bogT > 0.25f) {
            bogged = true; top = fminf(top, 9);
            static float said;
            if (gtime - said > 8) { said = gtime; ui_msg("Stuck in the drift! Turn her round and crawl out, or get a machine made for snow."); }
        }
    } else v->bogT = 0;
    float acc = d->accel * (bogged ? 0.35f : 1), brake = ice ? 0.3f : 1;   // nothing stops quick on ice
    bool throttle = false;
    if (in.x || in.y) {
        in = Vector2Normalize(in);
        float dot = in.x * v->dir.x + in.y * v->dir.y;
        if (dot < -0.5f && v->spd > 40) v->spd -= d->accel * 2.2f * brake * dt;
        else {
            float cur = atan2f(v->dir.y, v->dir.x), want = atan2f(in.y, in.x);
            float da = wrap_pi(want - cur);
            float tr = d->turn * (v->spd < 30 ? 2.2f : 1) * dt;
            cur += clampf(da, -tr, tr);
            v->dir = (Vector2){cosf(cur), sinf(cur)};
            v->spd += acc * dt * (fabsf(da) < 1.2f ? 1 : 0.3f);
            throttle = true;
        }
    } else v->spd -= d->accel * 0.5f * (ice ? 0.22f : 1) * dt;
    if (v->spd > top) v->spd -= fminf(v->spd - top, d->accel * 2.5f * dt);
    if (v->spd < 0) v->spd = 0;
    // where it actually goes: on ice it slides on along its old line while the nose comes round
    Vector2 wantV = Vector2Scale(v->dir, v->spd);
    v->vel = Vector2Lerp(v->vel, wantV, clampf(veh_grip(v->kind, v->pos) * dt, 0, 1));
    float slip = Vector2Length(Vector2Subtract(v->vel, wantV));
    if (ice && slip > 45 && frand() < dt * 14) part_add(PA_DUST, (Vector2){v->pos.x + frange(-8, 8), v->pos.y + frange(-2, 3)}, vpolar(frange(0, 6.28f), frange(10, 30)), 0.4f, 1.8f, rgba(220, 240, 252, 255));
    if (bogged && throttle && frand() < dt * 20) dust_puff((Vector2){v->pos.x - v->dir.x * 12, v->pos.y + 2}, 2, 46);
    Vector2 before = v->pos;
    int mw = move_wheels(&v->pos, Vector2Scale(v->vel, dt), 8, Vector2Length(v->vel), v->kind);
    bool hit = mw == 1;
    if (mw == 2) { v->spd *= 0.82f; veh_damage(v, 4); }
    int tx = (int)floorf(v->pos.x / TILE), ty = (int)floorf(v->pos.y / TILE);
    if (bldAt[ty][tx]) { v->pos = before; hit = true; }
    if (hit) {
        float moved = vdist(before, v->pos) / fmaxf(dt, 0.0001f);
        if (v->spd > 90 && moved < v->spd * 0.5f) {
            veh_damage(v, v->spd * 0.05f);
            shake_add(4); sfx_at(SFX_thud, v->pos, 0.6f, 0.8f);
            dust_puff(v->pos, 6, 50);
            int fx = (int)floorf((v->pos.x + v->dir.x * 12) / TILE), fy = (int)floorf((v->pos.y + v->dir.y * 12) / TILE);
            prop_hit(fx, fy, 100, false);
        }
        if (moved < v->spd * 0.5f) { v->spd *= 0.4f; v->vel = Vector2Scale(v->vel, 0.4f); }
    }
    if (fabsf(v->dir.x) > 0.25f) v->face = v->dir.x > 0 ? 1 : -1;
    P.face = v->face;
    P.pos = v->pos;
    P.vel = v->vel;
}

static void ride(float dt, Vector2 in, bool run) {
    Horse *h = &horses[P.horse];
    const BreedDef *b = &BREED[h->breed];
    if (h->spook > 0) {
        h->spook -= dt;
        float a = gtime * 2.3f + sinf(gtime * 5) * 1.5f;
        Vector2 d = vpolar(a, b->gallop * 0.85f);
        h->vel = Vector2Lerp(h->vel, d, clampf(dt * 6, 0, 1));
        // it throws its weight one way, you lean the other; lose your grip and you're in the dirt
        P.balT -= dt;
        if (P.balT <= 0) { P.balT = frange(0.5f, 0.85f); P.balPush = P.balPush == 0 ? (rand() & 1 ? 1.f : -1.f) : (rand() % 100 < 65 ? -P.balPush : P.balPush); sfx(SFX_thud, 0.25f, 1.3f); }
        if (P.balPush != 0) P.bal = fminf(1, P.bal + (in.x * P.balPush > 0.3f ? 1.2f : -(1.4f + 0.2f * b->tier)) * dt);
        if (move_ride(&h->pos, Vector2Scale(h->vel, dt), 6)) h->vel = Vector2Scale(h->vel, -0.6f);
        if (P.bal <= 0) {
            int hi = P.horse;
            player_dismount();
            damage_player(8, h->pos);
            P.dodgeT = 0.3f; P.dodgeDir = vpolar(frange(0, 6.28f), 1);
            ui_msg("Thrown! Press the key it shows the moment it bucks. Or rope it first.");
            h->owner = HO_WILD; h->spook = 0;
            if (P.myHorse == hi) P.myHorse = -1;
            return;
        }
        if (h->spook <= 0) { ui_msg(TextFormat("You broke the %s. It's yours.", b->name)); sfx(SFX_fanfare, 0.4f, 1.2f); }
        P.pos = h->pos;
        P.face = h->face = h->vel.x > 0 ? 1 : -1;
        h->animT += dt * 14;
        return;
    }
    float top = run ? b->gallop : b->speed;
    h->stam = 100;
    P.stam = fminf(100, P.stam + dt * 16);
    top *= terrain_speed(h->pos, 1);
    if (P.carry >= 0) top *= 0.9f;
    if (P.horse == P.myHorse) top *= trailer_drag(1);
    Vector2 want = Vector2Scale(in, top);
    // ice: a horse can't stop or turn quick on it, and a hard turn at the gallop puts its feet out from under it
    int hx_ = (int)floorf(h->pos.x / TILE), hy_ = (int)floorf(h->pos.y / TILE);
    bool hice = hx_ >= 0 && hy_ >= 0 && hx_ < MAP_W && hy_ < MAP_H && ter[hy_][hx_] == T_ICE;
    static float slipT, slipSaid;
    if (slipT > 0) { slipT -= dt; want = Vector2Scale(want, 0.15f); }
    float hk = in.x || in.y ? 4.5f : 6;
    if (hice) hk = in.x || in.y ? 1.3f : 0.7f;
    float hs = Vector2Length(h->vel);
    if (hice && slipT <= 0 && hs > b->gallop * 0.68f && (in.x || in.y) && (h->vel.x * want.x + h->vel.y * want.y) < 0.15f * hs * Vector2Length(want)) {
        slipT = 0.75f;
        h->vel = Vector2Scale(h->vel, 0.4f);
        sfx_at(SFX_thud, h->pos, 0.45f, 0.9f);
        for (int k = 0; k < 6; k++) part_add(PA_DUST, (Vector2){h->pos.x + frange(-8, 8), h->pos.y + frange(-2, 3)}, vpolar(frange(0, 6.28f), frange(20, 50)), 0.5f, 2.2f, rgba(220, 240, 252, 255));
        if (gtime - slipSaid > 6) { slipSaid = gtime; ui_msg("Your horse slips on the ice!"); }
    }
    h->vel = Vector2Lerp(h->vel, want, clampf(dt * hk, 0, 1));
    Vector2 before = h->pos;
    slide_ride(&h->pos, Vector2Scale(h->vel, dt), 6);
    int tx = (int)floorf(h->pos.x / TILE), ty = (int)floorf(h->pos.y / TILE);
    if (bldAt[ty][tx]) { h->pos = before; h->vel = (Vector2){0, 0}; }
    float sp = Vector2Length(h->vel);
    if (sp > 20) {
        h->animT += dt * sp * 0.075f;
        if (fabsf(h->vel.x) > 12) h->face = h->vel.x > 0 ? 1 : -1;
        P.stepT -= dt * sp;
        if (P.stepT <= 0) { P.stepT = 30; dust_puff((Vector2){h->pos.x - h->face * 6, h->pos.y}, sp > b->speed + 10 ? 2 : 1, 14); }
    }
    P.pos = h->pos;
    P.vel = h->vel;
}

void player_die(void) {
    if (P.dead) return;
    P.dead = true;
    P.deadT = 0;
    P.deadeye = false;
    if (P.horse >= 0) player_dismount();
    if (P.veh >= 0) player_exit_veh();
    if (P.train >= 0) train_drop_rider();
    sfx(SFX_die_player, 0.7f, 1);
    G.deaths++;
}

void player_respawn(void) {
    int t = nearest_town(P.pos, G.bounty > 0 || G.heat > 0);
    int loss = P.money / 10;
    if (loss > 150) loss = 150;
    if (G.bounty > 0 || G.heat > 0) { int fine = (int)G.bounty; if (fine > P.money - loss) fine = P.money - loss; loss += fine; }
    P.money -= loss;
    law_clear();
    G.bounty = 0;
    G.combatT = G.bossT = 0;
    if (P.carry >= 0) { act[P.carry].on = false; P.carry = -1; }
    for (int i = 0; i < MAX_BOUNTY; i++) if (bounties[i].state == BS_ALIVE || bounties[i].state == BS_DEAD) { bounties[i].state = BS_ACTIVE; bounties[i].actor = -1; }
    // your horse and your motor survive you
    bool hasH = P.myHorse >= 0 && horses[P.myHorse].on, hasV = P.myVeh >= 0 && veh[P.myVeh].on && veh[P.myVeh].dieT <= 0;
    Horse hs = {0};
    Vehicle vs = {0};
    if (hasH) hs = horses[P.myHorse];
    if (hasV) vs = veh[P.myVeh];
    actors_clear();
    ai_reset();
    loops_hush();
    if (hasH) { horses[0] = hs; horses[0].rider = -1; horses[0].spook = 0; horses[0].callT = 0; horses[0].vel = (Vector2){0, 0}; horses[0].owner = HO_PLAYER; P.myHorse = 0; }
    if (hasV) { veh[0] = vs; veh[0].driver = -1; veh[0].spd = 0; P.myVeh = 0; }
    if (TRL.hitch) TRL.puller = TRL.hitch == 1 ? P.myHorse : P.myVeh;   // still tied to the same animal or motor
    memset(bul, 0, sizeof bul);
    P.dead = false;
    P.hp = P.hpMax; P.eye = P.eyeMax; P.stam = 100;
    P.invT = 2;
    P.pos = (Vector2){towns[t].docX * TILE + 8.f, towns[t].docY * TILE + 8.f};
    P.pos = find_free(P.pos, 80);
    if (P.myHorse >= 0 && horses[P.myHorse].on) horses[P.myHorse].pos = find_free((Vector2){P.pos.x + 22, P.pos.y + 8}, 60);
    G.day += 0.25f;
    G.state = ST_PLAY;
    G.fade = 1; G.fadeDir = -1;
    story_spawn_check();
    spawnNow = true;
    update_camera(0, true);
    ui_msg(loss > 0 ? TextFormat("Patched up in %s. It cost you $%d.", towns[t].name, loss) : TextFormat("You come to in %s.", towns[t].name));
    save_write();
}

// taken in: half the price on your head, a night in the cells, and turned out in the street
void player_arrest(void) {
    // a night in the cells takes some of the shine off a bad name
    int unp = G.loot - G.pardonLoot;
    bool wasNotorious = notorious();
    if (unp > 0) G.pardonLoot += unp / 2;
    if (G.honor < 0) G.honor /= 2;
    int fine = (int)ceilf(G.bounty * 0.5f);
    if (fine > P.money) fine = P.money;
    P.money -= fine;
    G.bounty = 0;
    law_clear();
    G.graceT = 120;
    G.combatT = 0;
    if (P.carry >= 0) { Actor *c = &act[P.carry]; c->state = AS_TIED; c->pos = P.pos; P.carry = -1; }
    P.holdupTgt = -1;
    P.lassoOut = false;
    for (int i = 0; i < MAX_ACT; i++) if (act[i].on && act[i].faction == FA_LAW && (act[i].flags & AF_PURSUER)) act[i].on = false;
    int t = nearest_town(P.pos, true);
    Vector2 p = {towns[t].docX * TILE + 8.f, towns[t].docY * TILE + 8.f};
    if (towns[t].sheriff >= 0) { Building *b = &bld[towns[t].sheriff]; p = (Vector2){b->doorX * TILE + 8.f, (b->y + b->h) * TILE + 12.f}; }
    P.pos = find_free(p, 60);
    P.vel = (Vector2){0, 0};
    G.day += 0.3f;
    G.fade = 1; G.fadeDir = -1;
    spawnNow = true;
    update_camera(0, true);
    ui_banner("ARRESTED", fine > 0 ? TextFormat("Fined $%d - half the price on your head", fine) : "You couldn't pay. They let you go anyway");
    ui_msg(wasNotorious && !notorious() ? TextFormat("A night in the %s cells. Folks are already forgetting your name.", towns[t].name) : TextFormat("A night in the %s cells. The law will let you be for a while.", towns[t].name));
    sfx(SFX_door, 0.6f, 0.7f);
    save_write();
}

// a small matter: a fine, a couple of hours in the lockup to think it over, and your gun back in its holster
void player_arrest_petty(int fine, const char *why) {
    if (fine > P.money) fine = P.money;
    P.money -= fine;
    law_clear();
    G.graceT = 90;
    G.combatT = 0;
    P.holster = true; P.reloadT = 0; P.lassoOut = false;
    if (P.carry >= 0) { Actor *c = &act[P.carry]; c->state = AS_TIED; c->pos = P.pos; P.carry = -1; }
    P.holdupTgt = -1;
    if (P.horse >= 0) player_dismount();
    if (P.veh >= 0) player_exit_veh();
    int t = nearest_town(P.pos, true);
    Vector2 p = {towns[t].docX * TILE + 8.f, towns[t].docY * TILE + 8.f};
    if (towns[t].sheriff >= 0) { Building *b = &bld[towns[t].sheriff]; p = (Vector2){b->doorX * TILE + 8.f, (b->y + b->h) * TILE + 12.f}; }
    P.pos = find_free(p, 60);
    P.vel = (Vector2){0, 0};
    G.day += 0.08f;
    G.fade = 1; G.fadeDir = -1;
    spawnNow = true;
    update_camera(0, true);
    ui_banner("ARRESTED", fine > 0 ? TextFormat("Fined $%d %s", fine, why) : TextFormat("Locked up a while %s", why));
    ui_msg(TextFormat("A couple of hours in the %s lockup. Keep it holstered in town.", towns[t].name));
    sfx(SFX_door, 0.6f, 0.7f);
    save_write();
}

void player_update(float dt) {
    if (P.dead) {
        P.deadT += dt;
        if (P.deadT > 1.4f && G.state == ST_PLAY) { G.state = ST_DEAD; G.deathT = 0; }
        return;
    }
    if (P.horse >= 0 || P.veh >= 0 || P.train >= 0) P.dodgeT = 0;
    if (P.invT > 0) P.invT -= dt;
    if (P.hurtFlash > 0) P.hurtFlash -= dt;
    if (P.armorFlash > 0) P.armorFlash -= dt;
    if (P.fireCd > 0) P.fireCd -= dt;
    if (P.recoil > 0) P.recoil -= dt * 7;
    if (P.meleeT > 0) P.meleeT -= dt;
    if (P.whistleT > 0) P.whistleT -= dt;
    minigun_think(dt);
    P.regenT += dt;
    if (P.regenT > 7 && P.hp < P.hpMax * 0.4f) P.hp = fminf(P.hpMax * 0.4f, P.hp + dt * 2.5f);
    Vector2 from = {P.pos.x, P.pos.y - (P.horse >= 0 ? 14 : P.veh >= 0 && veh[P.veh].kind == VK_WAR ? 22 : 6)};
    // the Gatling cools whenever it is not firing, and steams while it is too hot to touch
    P.gfireT += dt;
    if (P.gfireT > 0.25f) P.gheat = fmaxf(0, P.gheat - dt * 0.5f);
    if (P.gover && P.gheat < 0.35f) { P.gover = false; ui_msg("Cool enough. Give 'em hell."); }
    if (P.gover && P.veh >= 0 && frand() < dt * 18) part_add(PA_SMOKE, (Vector2){veh[P.veh].pos.x + cosf(P.aim) * 10, veh[P.veh].pos.y - 23 + sinf(P.aim) * 6}, (Vector2){frange(-6, 6), -26}, 0.6f, 2.2f, rgba(235, 235, 240, 200));
    P.aim = angle_to(from, mouseW);
    if (P.veh < 0 && P.dodgeT <= 0) P.face = cosf(P.aim) >= 0 ? 1 : -1;

    // weapons
    int prev = P.wcur;
    bool full = freight_carrying();   // a crate in your arms: no hand free for a gun
    if (full && (kpress(KEY_X) || kpress(KEY_Q) || kpress(KEY_ONE) || kpress(KEY_TWO) || kpress(KEY_THREE) || kpress(KEY_FOUR) || kpress(KEY_FIVE))) ui_msg("Your arms are full. Set the crate down first (E).");
    if (kpress(KEY_X) && !full) { P.holster = !P.holster; sfx(SFX_cock, 0.35f, P.holster ? 0.8f : 1.25f); if (P.holster) { P.reloadT = 0; P.lassoOut = false; } }
    for (int k = 0; k < 5; k++) if (kpress(KEY_ONE + k) && slot_ok(k) && !full) { P.wcur = k; P.holster = false; }
    float wh = GetMouseWheelMove();
    if (wh != 0) { int s = P.wcur; for (int k = 0; k < 5; k++) { s = (s + (wh < 0 ? 1 : 4)) % 5; if (slot_ok(s)) break; } P.wcur = s; }
    if (kpress(KEY_Q) && slot_ok(P.wlast) && !full) { P.wcur = P.wlast; P.holster = false; }
    if (!slot_ok(P.wcur)) P.wcur = 0;
    if (P.wcur != prev) { P.wlast = prev; P.reloadT = 0; P.fireCd = fmaxf(P.fireCd, 0.18f); P.lassoOut = false; sfx(SFX_cock, 0.4f, 1.25f); }
    int w = cur_wpn();
    if (kpress(KEY_R)) start_reload();
    if (P.reloadT > 0) {
        P.reloadT -= dt;
        if (P.reloadT <= 0) {
            const WeaponDef *d = &WDEF[w];
            int n = d->ammo < AM_NONE ? d->mag - P.mag[w] : 0;
            if (n > 0 && n > P.ammo[d->ammo]) n = P.ammo[d->ammo];
            if (n > 0) { P.mag[w] += n; P.ammo[d->ammo] -= n; }
            sfx(SFX_cock, 0.7f, frange(0.96f, 1.04f));
        }
    }
    // dead eye
    bool wantEye = mdown(MOUSE_BUTTON_RIGHT) && P.eye > 0 && (P.deadeye || P.eye > 12);
    if (wantEye && !P.deadeye) sfx(SFX_skill, 0.4f, 0.7f);
    P.deadeye = wantEye;
    if (P.deadeye) { P.eye -= dt * 26; if (P.eye <= 0) { P.eye = 0; P.deadeye = false; } }
    else P.eye = fminf(P.eyeMax, P.eye + dt * 3.5f);

    if (kpress(KEY_B)) { P.masked = !P.masked; sfx(SFX_swap, 0.3f, 1.5f); ui_msg(WEAR[P.wear[WR_MASK]].a == MK_SACK ? (P.masked ? "Hood on. Nobody can put a name to you." : "Hood off.") : P.masked ? "Bandana up. Witnesses won't pin a name on you so easy." : "Bandana down."); if (P.masked) ui_hint(19, "With a mask up, lawmen can't tell you're wanted - unless you have stars on you or they see you shoot. The flour-sack hood hides who you are entirely."); }
    if (kpress(KEY_T) && P.tonics > 0 && P.hp < P.hpMax) { P.tonics--; P.hp = fminf(P.hpMax, P.hp + 50); sfx(SFX_heal, 0.6f, 1); part_burst((Vector2){P.pos.x, P.pos.y - 8}, 8, 30, 0.6f, 2, rgba(120, 255, 140, 255), PA_DOT); }
    static float campT;
    if (kdown(KEY_C) && P.horse < 0 && P.veh < 0 && P.train < 0 && !P.inside) {
        campT += dt;
        if (campT > 1.1f) {
            campT = 0;
            if (G.heat > 0 || G.combatT > 0) ui_msg("No time to rest with lead in the air.");
            else if (G.curTown >= 0) ui_msg("Folks in town rent rooms. Try the saloon.");
            else ui_open(-2, -1);
        }
    } else campT = 0;
    if (kpress(KEY_G) && P.dynamite > 0 && P.fireCd <= 0) { P.dynamite--; throw_dynamite(player_hand(), mouseW, true); P.fireCd = 0.7f; }
    if (kpress(KEY_Z)) {
        if (!P.sightUp) ui_msg("Field glasses from a general store would let you see further.");
        else {
            P.viewLvl = (P.viewLvl + 1) % (P.sightUp + 1);
            static const char *VN[3] = {"Near view.", "Wide view.", "Widest view."};
            ui_msg(VN[P.viewLvl]);
            sfx(SFX_swap, 0.25f, 1.7f);
        }
    }
    if (kpress(KEY_H) && P.whistleT <= 0) {
        P.whistleT = 2;
        sfx(SFX_whistle, 0.6f, frange(0.97f, 1.03f));
        if (P.myHorse >= 0 && horses[P.myHorse].on && P.horse < 0) {
            Horse *h = &horses[P.myHorse];
            if (P.train >= 0) ui_msg("Your horse can't catch a train. Whistle once you're off.");
            else if (P.inside) ui_msg("Your horse won't come indoors.");
            else {
                if (vdist(h->pos, P.pos) > 420) {
                    for (int k = 0; k < 16; k++) {
                        Vector2 q = {P.pos.x + cosf(k * 0.39f + gtime) * 300, P.pos.y + sinf(k * 0.39f + gtime) * 190};
                        if (!solid_at(q.x, q.y) && walk_clear(q, (Vector2){q.x + 1, q.y})) { h->pos = q; break; }
                    }
                }
                h->callT = 14;
                h->callD = vdist(h->pos, P.pos);
                h->callChk = 2.2f;
            }
        } else if (P.horse < 0) ui_msg("You have no horse. Buy, tame or steal one.");
    }

    Vector2 in = {(float)(kdown(KEY_D) || kdown(KEY_RIGHT)) - (float)(kdown(KEY_A) || kdown(KEY_LEFT)), (float)(kdown(KEY_S) || kdown(KEY_DOWN)) - (float)(kdown(KEY_W) || kdown(KEY_UP))};
    if (testMove.x || testMove.y) in = testMove;
    if (in.x || in.y) in = Vector2Normalize(in);
    bool run = kdown(KEY_LEFT_SHIFT) || kdown(KEY_RIGHT_SHIFT);
    if (P.train >= 0) train_ride_input(in, dt);
    else if (P.veh >= 0) drive(dt);
    else if (P.horse >= 0) ride(dt, in, run);
    else {
        if (P.dodgeT > 0) {
            P.dodgeT -= dt;
            move_circle(&P.pos, Vector2Scale(P.dodgeDir, 190 * dt), 4);
        } else {
            P.sprint = run && P.stam > 0 && (in.x || in.y) && P.carry < 0;
            if (P.sprint) P.stam -= dt * 20; else P.stam = fminf(100, P.stam + dt * 16);
            if (P.stam <= 0) P.stam = -10;
            Vector2 wantP = Vector2Scale(in, player_speed());
            int px_ = (int)floorf(P.pos.x / TILE), py_ = (int)floorf(P.pos.y / TILE);
            bool pice = px_ >= 0 && py_ >= 0 && px_ < MAP_W && py_ < MAP_H && ter[py_][px_] == T_ICE;
            P.vel = pice ? Vector2Lerp(P.vel, wantP, clampf(dt * 2.4f, 0, 1)) : wantP;   // boots slide on the ice
            move_slide(&P.pos, Vector2Scale(P.vel, dt), 4);
            if (in.x || in.y) {
                P.walkT += dt * (P.sprint ? 1.35f : 1);
                P.stepT -= dt * Vector2Length(P.vel);
                if (P.stepT <= 0) { P.stepT = 26; if (!P.inside) dust_puff(P.pos, 1, 8); }
            }
            if (kpress(KEY_SPACE) && (in.x || in.y) && P.stam > 15 && P.carry < 0 && !freight_carrying()) {
                P.dodgeT = 0.3f; P.dodgeDir = in; P.invT = fmaxf(P.invT, 0.3f); P.stam -= 22;
                sfx(SFX_dodge, 0.4f, 1);
                dust_puff(P.pos, 4, 30);
            }
        }
    }
    P.pos.x = clampf(P.pos.x, 40, WORLD_W - 40);
    P.pos.y = clampf(P.pos.y, 40, WORLD_H - 40);

    if (inputLock) {
        if (!mdown(MOUSE_BUTTON_LEFT) && !kdown(KEY_E)) inputLock = false;
        P.lmbBuf = 0;
    } else if (mpress(MOUSE_BUTTON_LEFT)) P.lmbBuf = 0.22f;
    else if (P.lmbBuf > 0) P.lmbBuf -= dt;
    find_interact();
    if (P.dodgeT <= 0) {
        interact(dt);
        holdup(dt);
        if (P.useT <= 0 && P.holdupTgt < 0) fire(dt);
        else if (P.holdupTgt >= 0 && mpress(MOUSE_BUTTON_LEFT)) { P.holdupTgt = -1; fire(dt); }
    }
    lasso_update(dt);
    if (P.carry >= 0) {
        Actor *a = &act[P.carry];
        if (!a->on || a->state != AS_CARRIED) P.carry = -1;
        else a->pos = P.pos;
    }
    // 1.16.0: the tunnel between the countries
    if (!P.dead && tunnel_at(P.pos)) country_cross();
    // say so when you cross into new country, and warn if it is over your head
    static const char *lastReg;
    static float regCd;
    if (regCd > 0) regCd -= dt;
    const char *rn = region_name(P.pos);
    if (rn != lastReg && regCd <= 0) {
        if (lastReg && G.curTown < 0 && !P.inside && G.combatT <= 0) {
            bool rough = region_tier(P.pos) >= 3 && G.chapter < 3 && !G.won;
            ui_msg(TextFormat(rough ? "%s. Hard country - the guns out here are better than yours." : "%s", rn));
        }
        lastReg = rn;
        regCd = 8;
    }
    int t = town_at(P.pos);
    // once the town's name has gone by, point the way north
    if (t == TN_TIMBER && t == G.curTown && G.bannerT <= 0 && G.hintT <= 0 && !(G.hints & (1u << 27)))
        ui_hint(27, "The road north-west out of Timberline climbs to the tunnel through the mountains, to Overland Country. It's marked on your map.");
    if (t != G.curTown) {
        G.curTown = t;
        if (t >= 0) {
            if (!towns[t].found) { towns[t].found = true; if (t == TN_HOLE) world_map_refresh(); ui_banner(towns[t].name, t == TN_HOLE ? "Nobody draws inside the wall." : towns[t].lawless ? "No law here. Mind your back." : t == TN_FORT ? "United States Marshals" : region_name(P.pos)); sfx(SFX_fanfare, 0.3f, 1); }
            board_refresh(t, false);
            if (G.heat == 0) save_write();
            static float bugleT = -1000;
            if (t == TN_FORT && G.heat == 0 && G.combatT <= 0 && G.bossT <= 0 && gtime - bugleT > 240) { bugleT = gtime; music_sting(MU_ST_BUGLE); }
        }
    }
}

// a minigun's barrels spin up as soon as it's in your hands and keep turning until you put it away
static void minigun_think(float dt) {
    int w = cur_wpn();
    bool motor = w == WP_BRIMSTONE || w == WP_MINIGUN;
    bool out = motor && !P.holster && !P.dead && P.veh < 0 && G.state == ST_PLAY;
    if (out) P.spin = fminf(1, P.spin + dt / 0.8f);
    else if (motor || P.spin > 0) P.spin = fmaxf(0, P.spin - dt * 1.2f);
    if (motor) P.spinPh += dt * P.spin * 30;
    if (motor && P.spin > 0.02f) loop_at(LP_whirr, 1, P.pos, 0.06f + 0.12f * P.spin, (w == WP_BRIMSTONE ? 0.5f : 0.6f) + 0.55f * P.spin);
}

void player_weapon_draw(void) {
    if (P.holster && !(P.veh >= 0 && veh[P.veh].kind == VK_WAR)) return;
    int w = cur_wpn();
    const WeaponDef *d = &WDEF[w];
    Vector2 h = player_hand();
    float ang = P.aim;
    bool flip = cosf(ang) < 0;
    if (P.meleeT > 0) ang += (P.face > 0 ? 1 : -1) * (0.9f - P.meleeT * 8);
    if (P.reloadT > 0) ang = P.face > 0 ? 0.9f : PI - 0.9f;
    float rc = P.recoil > 0 ? P.recoil * 2.2f : 0;
    Vector2 p = {h.x - cosf(ang) * rc, h.y - sinf(ang) * rc};
    if (d->cls == WC_LASSO) {
        if (P.lassoOut) {
            Vector2 e = P.lassoPos;
            if (P.lassoT < 0.2f) e = Vector2Lerp(h, P.lassoPos, P.lassoT / 0.2f);
            Vector2 a = {h.x - icam.x, h.y - icam.y}, b = {e.x - icam.x, e.y - icam.y};
            Vector2 mid = {(a.x + b.x) / 2, (a.y + b.y) / 2 + 5};
            DrawLineV(a, mid, rgba(200, 168, 104, 255)); DrawLineV(mid, b, rgba(200, 168, 104, 255));
            DrawEllipseLines((int)b.x, (int)b.y, 7, 4, rgba(200, 168, 104, 255));
        } else spr_rot(WSPR[d->ws], p.x, p.y, gtime * 9, false, WHITE);
        spr(SP_HAND, h.x, h.y, false, WHITE);
        return;
    }
    if ((w == WP_DYNAMITE && P.dynamite <= 0) || (w == WP_KNIFE && P.knives <= 0)) return;
    if ((d->flags & WF_DUAL) && P.reloadT <= 0 && P.meleeT <= 0) {
        // second gun in the off hand; whichever fired last is the one that kicks
        float r0 = P.dualSide ? 0 : rc, r1 = P.dualSide ? rc : 0;
        Vector2 o = dual_hand(h);
        spr_rot(WSPR[d->ws], o.x - cosf(ang) * r1, o.y - sinf(ang) * r1, ang, flip, rgba(215, 215, 225, 255));
        spr(SP_HAND, o.x - cosf(ang) * r1, o.y - sinf(ang) * r1, false, WHITE);
        p = (Vector2){h.x - cosf(ang) * r0, h.y - sinf(ang) * r0};
    }
    int sid = WSPR[d->ws];
    if ((w == WP_BRIMSTONE || w == WP_MINIGUN) && P.spin > 0.05f) sid = SP_MGSPIN + (w == WP_MINIGUN ? 4 : 0) + ((int)P.spinPh & 3);
    spr_rot(sid, p.x, p.y, ang, flip, WHITE);
    spr(SP_HAND, p.x, p.y, false, WHITE);
}

void player_draw(void) {
    int base = CHSPR[P.masked ? CH_PLAYERM : CH_PLAYER];
    bool flip = P.face < 0;
    if (P.dead) {
        spr(SP_SHADOW, P.pos.x, P.pos.y + 1, false, rgba(255, 255, 255, 90));
        spr_rot_piv(base, P.pos.x, P.pos.y - 2, 8, 8, 1.5708f * P.face, false, rgba(200, 200, 200, 255));
        return;
    }
    bool blink = P.invT > 0 && P.hurtFlash <= 0 && P.dodgeT <= 0 && ((int)(P.invT * 20)) % 2;
    if (P.veh >= 0) { veh_draw(&veh[P.veh]); return; }
    if (P.horse >= 0) {
        horse_draw(&horses[P.horse], P.masked ? CH_PLAYERM : CH_PLAYER, false);
        if (P.carry >= 0) spr_rot_piv(CHSPR[ADEF[act[P.carry].type].ch], P.pos.x - horses[P.horse].face * 8, P.pos.y - 13, 8, 8, 1.5708f, false, rgba(230, 230, 230, 255));
        if (!blink) player_weapon_draw();
        if (horses[P.horse].spook > 0 && !ghostOn) {
            int bx = (int)(P.pos.x - icam.x), by = (int)(P.pos.y - 40 - icam.y);
            DrawRectangle(bx - 17, by - 1, 34, 5, rgba(20, 12, 28, 255));
            DrawRectangle(bx - 16, by, (int)(32 * clampf(P.bal, 0, 1)), 3, P.bal < 0.35f ? rgba(255, 96, 80, 255) : rgba(255, 214, 90, 255));
            if (P.balPush != 0) {
                const char *k = P.balPush > 0 ? "D >" : "< A";
                int tw = MeasureText(k, 20);
                DrawText(k, bx - tw / 2 + 1, by - 21, 20, rgba(20, 12, 28, 255));
                DrawText(k, bx - tw / 2, by - 22, 20, ((int)(gtime * 10) & 1) ? rgba(255, 244, 200, 255) : rgba(255, 214, 90, 255));
            }
        }
        return;
    }
    bool moving = Vector2Length(P.vel) > 12 && P.dodgeT <= 0;
    int frame = moving ? 2 + ((int)(P.walkT * 10)) % 4 : ((int)(gtime * 2)) % 2;
    spr(SP_SHADOW, P.pos.x, P.pos.y + 1, false, rgba(255, 255, 255, 90));
    if (blink) return;
    if (P.dodgeT > 0) {
        spr_rot_piv(base + frame, P.pos.x, P.pos.y - 7, 8, 8, P.dodgeT / 0.3f * 6.28f * P.face, false, WHITE);
        return;
    }
    bool behind = sinf(P.aim) < -0.45f;
    if (behind) player_weapon_draw();
    spr(base + frame, P.pos.x, P.pos.y, flip, WHITE);
    spr_flap(base + frame, P.pos.x, P.pos.y, flip, WHITE, 12345u);
    spr_snow(base + frame, P.pos.x, P.pos.y, flip, P.snow, 255);
    if (P.hurtFlash > 0) spr_solid(base + frame, P.pos.x, P.pos.y, flip, rgba(255, 60, 60, (int)(200 * P.hurtFlash / 0.35f)));
    if (P.carry >= 0) spr_rot_piv(CHSPR[ADEF[act[P.carry].type].ch], P.pos.x - P.face * 2, P.pos.y - 16, 8, 8, 1.5708f, false, rgba(230, 230, 230, 255));
    freight_draw_held();
    if (!behind) player_weapon_draw();
    if (P.useT > (IT.kind == IN_PICKUP ? 0.3f : 0) && !ghostOn) {
        int wd = (int)(16 * clampf(P.useT / fmaxf(P.useNeed, 0.1f), 0, 1));
        DrawRectangle((int)(P.pos.x - 9 - icam.x), (int)(P.pos.y - 24 - icam.y), 18, 4, rgba(20, 12, 28, 255));
        DrawRectangle((int)(P.pos.x - 8 - icam.x), (int)(P.pos.y - 23 - icam.y), wd, 2, rgba(255, 214, 90, 255));
    }
}

void player_debug(void) {
    extern bool inputLock;
    fprintf(stderr, "PSTATE holster %d wcur %d wpn %d lock %d dodge %.2f use %.2f holdup %d IT %d horse %d veh %d train %d fireCd %.2f reload %.2f carry %d lasso %d mag %d ui %d\n",
            P.holster, P.wcur, cur_wpn(), inputLock, P.dodgeT, P.useT, P.holdupTgt, IT.kind, P.horse, P.veh, P.train, P.fireCd, P.reloadT, P.carry, P.lassoOut, P.mag[cur_wpn()], G.ui);
}

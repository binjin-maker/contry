#include "game.h"

Bounty bounties[MAX_BOUNTY];
const char *CHAPTER_NAME[NCHAPTER] = {"Small Fry", "Short Fuse", "Mad Dog", "Last Rites", "Iron and Salt", "Snake Eyes", "The Vulture",
                                     "Sidewinder", "Lantern Jack", "The Gunsmith", "Hellgate", "The Baron"};
const char *HEIST_NAME[NHEIST] = {"Easy Money", "Stand and Deliver", "Small Town Savings", "Copper Kings", "The Big One", "Gold Fever"};
const char *HEIST_DESC[NHEIST] = {
    "Stick up the Dry Gulch general store. Aim at the keeper and press F.",
    "Shoot at a stagecoach to stop it, drop the messengers, then loot the strongbox.",
    "Empty both safes in the Dry Gulch bank. The vault door needs dynamite.",
    "Crack the vault of the Copperhead bank.",
    "First National of San Lazaro. Five safes and half the lawmen in the territory.",
    "Board the Gold Rush Special while she's rolling and crack her vault.",
};
static const int HEIST_BONUS[NHEIST] = {40, 120, 250, 500, 1500, 800};

static const struct { unsigned char type; short reward; const char *crime, *where; } CH[NCHAPTER] = {
    {AT_PETE, 60, "Horse theft, scouting for the Vulture Gang", "Rustler's Gulch (south)"},
    {AT_DOLORES, 150, "Dynamiting the Dry Gulch bank", "Silver Lode Mine (north)"},
    {AT_MADDOG, 280, "Train robbery, nine counts", "Whistle Stop (northeast)"},
    {AT_PREACHER, 450, "Murder, and banking for murderers", "Mission San Miguel (south)"},
    {AT_IKE, 700, "Holding the salt road by Gatling gun", "The Salt Sea (southeast)"},
    {AT_ROSA, 1000, "Seventeen duels, seventeen graves", "Perdition saloon (east)"},
    {AT_CRANE, 2500, "The murder of Sheriff Tom Holt", "Vulture's Roost (northeast)"},
    {AT_SAL, 1300, "Robbing the canyon caravans, eleven counts", "Caravan Graves (Runner's Canyon)"},
    {AT_LANTERN, 1600, "Running stolen gold through Goldmine Pass", "Robbers' Grotto (Goldmine Pass caves)"},
    {AT_CORLISS, 1900, "Arming the Vulture Gang", "Eagle Crag (the Back Country)"},
    {AT_HOLLISTER, 2400, "Murder of two federal marshals", "Hellgate saloon (the North)"},
    {AT_ASHBY, 5000, "Paying for the murder of Sheriff Tom Holt", "Old Fort Ashby (north of Bonanza Valley)"},
};
static const char *BRIEF7[] = {
    "Telegram from Abby Holt: Crane's ledgers came out of the Roost. The money that bought the Vultures came down from the North.",
    "Whoever it is signs only as 'the Baron', and pays a woman called Sidewinder Sal to raid the caravans in Runner's Canyon.",
    "She works the Sandsea, out of the old Caravan Graves. Start with her. The North pays better posters than we ever did.",
};
static const char *BRIEF0[] = {
    "You're the one my father wrote about. He said if things ever went bad, you'd come.",
    "The Vultures took the bank and they took him. Colonel Crane's gang. Seven names on my wall.",
    "Start at the bottom. Weasel Pete Mulroy scouted this town for them. He's camped at Rustler's Gulch, south of here.",
    "Alive pays full. Dead pays half. I'd like to hear what he knows.",
};
static const char *DONE[NCHAPTER][4] = {
    {"Pete sang before the cell door shut. The dynamite for the bank job came from a woman named Dolores Vane.",
     "She's dug in at the Silver Lode Mine, up past Copperhead. Mind where you step."},
    {"Dolores says the gang lives off the railroad. A brute called Mad Dog Mahoney runs the train jobs.",
     "He works out of Whistle Stop, the water tower east of Copperhead. He'll run. Bring a fast horse and a rope."},
    {"Mahoney bragged the whole ride in. The take goes to a man they call the Preacher.",
     "Elias Boone. He holds his services at the old San Miguel mission, west of San Lazaro. He shoots from a long way off."},
    {"Boone kept ledgers. Crane pays a man to hold the salt road so no law ever reaches Perdition.",
     "Iron Ike Brannigan. He bolted boiler plate to a steam wagon and hung a Gatling on it. Bullets won't do much. Bring dynamite."},
    {"With Ike gone the road east is open. The Motor Works rebuilt his wagon. Ask any mechanic. It's yours if you want the ugly thing.",
     "Crane's right hand sits in Perdition. Rosa Delgado. Nobody has ever beaten her to the draw. She carries the key to his gate."},
    {"Rosa's key. That opens Vulture's Roost, up on the mesa north of Perdition.",
     "Colonel Silas Crane. He rode with my father once, before he decided the territory owed him.",
     "Take this. It was Father's. End it."},
    {"It's over. Seven names, and you crossed out every one.",
     "Father would have bought you a drink and said nothing at all. That was high praise from him.",
     "The star is yours if you want it. Or keep riding. Either way, Dry Gulch owes you."},
    {"Sal talked. The goods she stole go north underground, through Goldmine Pass, under a man they call Lantern Jack.",
     "The mine mouth is north of Fort Caldwell. It's black as pitch down there. Jack holds the Robbers' Grotto, deep in the caves."},
    {"Jack's crates were full of new rifles, every one stamped with a maker's mark from the Back Country: E. Corliss, Rimrock.",
     "Ezra Corliss built half of Crane's guns. He's camped up at Eagle Crag, west of Rimrock, and he shoots from further off than you can see."},
    {"Corliss kept an order book. Every gun went to Hellgate, to Big Jim Hollister.",
     "Hollister runs Hellgate for the Baron. He drinks in the saloon and he has never lost a fight. Bring the heaviest iron you can carry."},
    {"Big Jim gave up the Baron's name before the doc was done with him: Cornelius Ashby. The timber king of Timberline.",
     "Ashby has dug in at Old Fort Ashby, north of Bonanza Valley, with every gun his money could buy.",
     "He paid for the bullet that killed my father. Finish it."},
    {"Ashby's ledgers are on their way to Washington. The syndicate is finished, North and West.",
     "You did what the law couldn't. Father always said the territory would need somebody like you.",
     "There's a star waiting in Dry Gulch, and one in Bonanza City, if you want either. Ride easy."},
};
static const int NDONE[NCHAPTER] = {2, 2, 2, 2, 2, 3, 3, 2, 2, 2, 3, 3};

static const char *FIRST[] = {"Jeb", "Clay", "Hank", "Buck", "Rufus", "Amos", "Zeke", "Cole", "Wade", "Earl", "Lyle", "Otis", "Virgil", "Gus", "Levi", "Abel"};
static const char *NICK[] = {"One-Eye", "Black", "Red", "Crazy", "Lucky", "Dusty", "Two-Gun", "Scarface", "Laughing", "Whiskey", "Bloody", "Slim", "Big", "Deacon", "Coyote", "Dirty"};
static const char *LAST[] = {"McGraw", "Tanner", "Briggs", "Doolin", "Harlan", "Slade", "Varga", "Quill", "Pruitt", "Calloway", "Dunn", "Stroud", "Rourke", "Vasquez", "Holloway", "Crowe"};
static const char *CRIMES[] = {"Cattle rustling", "Horse theft", "Stage robbery", "Claim jumping", "Murder", "Arson", "Train robbery", "Bank robbery", "Selling poison whiskey",
                               "Jailbreak", "Shooting a deputy", "Robbing the mail", "Cheating at cards, fatally"};
static bool gateOpen;
static float boardDay[NTOWN];

int story_poi(int ch) {
    for (int i = 0; i < npoi; i++) if (pois[i].story == ch) return i;
    return -1;
}

#define GATE_HP 330.f   // three sticks of dynamite
static float gateHp;
static void roost_gate(bool open) {
    gateOpen = open;
    if (roostGateX < 0 || roostGateY < 0) return;   // Overland has no Roost
    for (int k = 0; k < 3; k++) wal[roostGateY][roostGateX + k] = open ? 0 : W_LOG;
    if (!open) gateHp = GATE_HP;
    world_map_refresh();
}
bool roost_gate_open(void) { return gateOpen; }

// Anything that goes off against the gate counts: a thrown stick, a powder crate, a burning motor.
void roost_gate_blast(Vector2 p, float r, float dmg) {
    if (gateOpen) return;
    float gx0 = roostGateX * TILE, gx1 = gx0 + 3 * TILE, gy = roostGateY * TILE + 8.f;
    Vector2 near = {clampf(p.x, gx0, gx1), gy};
    if (vdist(p, near) > r * 0.7f + 10) return;
    gateHp -= dmg;
    Vector2 c = {gx0 + 1.5f * TILE, gy};
    part_burst(c, 16, 120, 0.8f, 2.5f, rgba(154, 110, 64, 255), PA_SQUARE);
    part_burst(c, 8, 70, 0.7f, 3, rgba(90, 62, 38, 255), PA_SQUARE);
    if (gateHp > 0) {
        ui_msg(gateHp > GATE_HP * 0.5f ? "The gate shudders. It will take more than that." : "The gate is hanging off its straps. One more.");
        return;
    }
    roost_gate(true);
    G.gateBlown = true;
    part_burst(c, 34, 190, 1.1f, 3.5f, rgba(154, 110, 64, 255), PA_SQUARE);
    part_burst(c, 14, 60, 1.2f, 6, rgba(70, 60, 60, 255), PA_SMOKE);
    dust_puff(c, 14, 90);
    shake_add(9);
    sfx_at(SFX_wall, c, 1.0f, 0.7f);
    ui_banner("THE GATE IS DOWN", "Vulture's Roost lies open");
    noise_at(c, 600, true);
}

void quests_init(void) {
    memset(bounties, 0, sizeof bounties);
    memset(boardDay, 0, sizeof boardDay);
    for (int i = 0; i < MAX_BOUNTY; i++) { bounties[i].actor = -1; bounties[i].spawn0 = -1; bounties[i].story = 255; }
    roost_gate(false);
    extern void ai_reset(void);
    ai_reset();
}

static int temp_spawn(int type, int tx, int ty, int poi, int bidx) {
    int si = -1;
    for (int i = 0; i < nspawn; i++) if ((spawns[i].flags & SF_TEMP) && spawns[i].deadUntil > 1e8f && spawns[i].actor < 0) { si = i; break; }
    if (si < 0) si = add_spawn(type, tx, ty, -1, 255, poi, 0, SF_GANG | SF_TEMP);
    if (si < 0) return -1;
    spawns[si] = (Spawn){(short)type, (short)tx, (short)ty, -1, -1, 255, (unsigned char)poi, 0, SF_GANG | SF_TEMP, 0, 0, (short)bidx};
    return si;
}

static void bounty_place(int bi) {
    Bounty *b = &bounties[bi];
    int tx, ty, poi = b->poi;
    if (b->story == 5 || b->story == 10) {
        // Rosa holds court in Perdition's saloon, Big Jim in Hellgate's
        int tw = b->story == 5 ? TN_PERDITION : TN_HELLGATE;
        Building *s = NULL;
        for (int i = 0; i < nbld; i++) if (bld[i].town == tw && bld[i].role == RO_SALOON) s = &bld[i];
        tx = s ? s->x + 7 : towns[tw].x; ty = s ? s->y + 5 : towns[tw].y;
        poi = 255;
    } else {
        Poi *p = &pois[b->poi];
        tx = p->x + (p->kind == PO_ROOST ? 0 : 1); ty = p->y + (p->kind == PO_ROOST ? -5 : p->kind == PO_MISSION ? 1 : 2);
        if (tsolid(tx, ty)) { Vector2 q = find_free((Vector2){tx * TILE + 8.f, ty * TILE + 8.f}, 80); tx = (int)(q.x / TILE); ty = (int)(q.y / TILE); }
        for (int i = 0; i < nspawn; i++) if (spawns[i].poi == b->poi && spawns[i].deadUntil < 1e8f) spawns[i].deadUntil = 0;
    }
    b->spawn0 = (short)temp_spawn(b->sprType, tx, ty, poi, bi);
    b->actor = -1;
}

static void story_post(void) {
    if (G.chapter >= NCHAPTER) return;
    Bounty *b = &bounties[0];
    memset(b, 0, sizeof *b);
    b->state = BS_ACTIVE; b->hide = false;
    b->story = (unsigned char)G.chapter;
    b->tier = (unsigned char)(G.chapter >= CRANE_DONE ? 5 : 1 + G.chapter / 2);
    b->reward = CH[G.chapter].reward;
    b->sprType = CH[G.chapter].type;
    b->crime = CH[G.chapter].crime;
    b->poi = (unsigned char)(story_poi(G.chapter) < 0 ? 255 : story_poi(G.chapter));
    b->town = TN_GULCH;
    snprintf(b->name, sizeof b->name, "%s", ADEF[CH[G.chapter].type].name);
    bounty_place(0);
    if ((G.chapter >= 6 || G.gateBlown) && !gateOpen) roost_gate(true);
}

void story_post_now(void) { story_post(); }

void story_spawn_check(void) {
    if ((G.chapter >= 6 || G.gateBlown) && !gateOpen) roost_gate(true);
    for (int i = 0; i < MAX_BOUNTY; i++) {
        Bounty *b = &bounties[i];
        if ((b->state != BS_ACTIVE && b->state != BS_ALIVE) || !bounty_here(i)) continue;
        b->state = BS_ACTIVE; b->hide = false;
        if (b->spawn0 < 0 || spawns[b->spawn0].bounty != i) bounty_place(i);
        else spawns[b->spawn0].deadUntil = 0;
        b->actor = -1;
    }
}

static void gen_bounty(int bi, int town) {
    Bounty *b = &bounties[bi];
    memset(b, 0, sizeof *b);
    int tier = towns[town].tier + (rand() % 3 == 0);
    if (town == TN_FORT) tier = 3 + (rand() & 1);
    if (tier > 5) tier = 5;
    // a town posts the faces from its own side of the mountains
    int zt = zone_of(towns[town].x, towns[town].y);
    int cand[MAX_POI], n = 0;
    for (int i = 0; i < npoi; i++) {
        Poi *p = &pois[i];
        if (p->story != 255 || (p->kind != PO_CAMP && p->kind != PO_BIGCAMP && p->kind != PO_GHOST && p->kind != PO_HIDEOUT && p->kind != PO_MINE && p->kind != PO_RUINS)) continue;
        int zp = zone_of(p->x, p->y);
        if (zp != zt && !((zt == Z_NORTH || zt == Z_BAND) && (zp == Z_NORTH || zp == Z_BAND))) continue;
        if (p->tier > tier || p->tier < tier - 1) continue;
        bool used = false;
        for (int k = 1; k < MAX_BOUNTY; k++) if (k != bi && bounties[k].state != BS_NONE && bounties[k].state != BS_DONE && bounties[k].poi == i) used = true;
        if (!used) cand[n++] = i;
    }
    if (!n) return;
    static const unsigned char TT[5][3] = {{AT_BANDIT, AT_BANDIT, AT_SHOTGUNNER}, {AT_RIFLEMAN, AT_SHOTGUNNER, AT_BANDIT}, {AT_BRUTE, AT_SHARP, AT_DYNAMITER}, {AT_BRUTE, AT_SHARP, AT_BHUNTER}, {AT_SHARP, AT_BHUNTER, AT_BRUTE}};
    static const short RW[5][2] = {{40, 90}, {120, 260}, {300, 600}, {700, 1100}, {1100, 1800}};
    b->state = BS_POSTED;
    b->tier = (unsigned char)tier;
    b->town = (unsigned char)town;
    b->poi = (unsigned char)cand[rand() % n];
    b->story = 255;
    b->sprType = TT[tier - 1][rand() % 3];
    b->reward = (short)(irange(RW[tier - 1][0], RW[tier - 1][1]) / 5 * 5);
    b->crime = CRIMES[rand() % 13];
    b->actor = -1; b->spawn0 = -1;
    b->postedDay = G.day;
    if (rand() & 1) snprintf(b->name, sizeof b->name, "%s %s %s", NICK[rand() % 16], FIRST[rand() % 16], LAST[rand() % 16]);
    else snprintf(b->name, sizeof b->name, "%s %s", FIRST[rand() % 16], LAST[rand() % 16]);
}

void board_refresh(int town, bool force) {
    for (int t = TOWN_LO; t < TOWN_HI; t++) {
        if (towns[t].lawless || (town >= 0 && t != town)) continue;
        if (!force && G.day - boardDay[t] < 1.0f && boardDay[t] > 0) {
            bool empty = false;
            for (int k = 0; k < BOARD_N; k++) if (bounties[bslot(t, k)].state == BS_NONE || bounties[bslot(t, k)].state == BS_DONE) empty = true;
            if (!empty) continue;
        }
        boardDay[t] = G.day;
        for (int k = 0; k < BOARD_N; k++) {
            int bi = bslot(t, k);
            Bounty *b = &bounties[bi];
            if (b->state == BS_NONE || b->state == BS_DONE || (b->state == BS_POSTED && (force || G.day - b->postedDay > 2))) gen_bounty(bi, t);
        }
    }
}

// ---------------------------------------------------------------- 1.15.0: contracts
// The marshal in Vermilion wants the Condor Gang broken, one name at a time; the sheriff in Mirage the two who run
// the dunes. Each pays better than any poster, and each of them carries a gun nobody else has.
typedef struct { const char *name, *crime, *desc; short type, reward, story, gun; } ContractStep;
static const ContractStep CSTEP[NCHAIN][3] = {
    {{"Dutch Haskell", "Claim jumping and murder", "The Condor Gang's money man. Dug in at the Lost Dutchman Mine, east of the river, sitting on a seam he killed for.", AT_BRUTE, 900, 100, WP_DUTCHMAN},
     {"Silent Mary Kettle", "Robbing the mule trains", "The gang's eyes. Lives in Cliff Palace, the old cliff houses west of the river, and never says a word.", AT_SHARP, 1300, 101, WP_HUSH},
     {"Ezra Vane, the Condor", "Running the Condor Gang", "The Condor himself. Keeps his camp on top of Shiva Temple, the butte west of the river. One way up.", AT_BHUNTER, 2200, 102, WP_CONDOR}},
    {{"Sand Viper Lou", "Poisoning the wells", "Runs the dunes from Viper Wells, north-east of town, and charges a dollar a cup for clean water.", AT_SHOTGUNNER, 700, 103, WP_VIPER},
     {"The Mirage Kid", "Thirteen men, most of them in fair fights", "Fastest gun in the dunes. Rides with the Dust Devil camp, east of town.", AT_SHARP, 1200, 104, WP_MIRAGE},
     {NULL, NULL, NULL, 0, 0, 0, 0}},
};
static const int CSTEPS[NCHAIN] = {3, 2};
int contract_chain(int town) { return town == TN_VERMILION ? 0 : town == TN_MIRAGE ? 1 : -1; }
bool contract_live(int c) { Bounty *b = &bounties[CSLOT(c)]; return b->state == BS_ACTIVE || b->state == BS_ALIVE || b->state == BS_DEAD; }
// the next name on a chain, or -1 when the chain is done
int contract_step(int c, const char **name, const char **desc, int *reward) {
    if (c < 0 || c >= NCHAIN || G.contract[c] >= CSTEPS[c]) return -1;
    const ContractStep *s = &CSTEP[c][G.contract[c]];
    if (name) *name = s->name;
    if (desc) *desc = s->desc;
    if (reward) *reward = s->reward;
    return G.contract[c];
}
void contract_take(int c) {
    if (c < 0 || c >= NCHAIN || G.contract[c] >= CSTEPS[c] || contract_live(c)) return;
    const ContractStep *s = &CSTEP[c][G.contract[c]];
    int poi = -1;
    for (int i = 0; i < npoi; i++) if (pois[i].story == s->story) poi = i;
    if (poi < 0) return;
    Bounty *b = &bounties[CSLOT(c)];
    memset(b, 0, sizeof *b);
    b->state = BS_ACTIVE; b->hide = false; b->tier = 5; b->town = (unsigned char)(c == 0 ? TN_VERMILION : TN_MIRAGE); b->poi = (unsigned char)poi; b->story = 255;
    b->sprType = (unsigned char)s->type; b->reward = s->reward; b->crime = s->crime; b->postedDay = G.day;
    snprintf(b->name, sizeof b->name, "%s", s->name);
    bounty_place(CSLOT(c));
    pois[poi].found = true;
    sfx(SFX_pickup, 0.6f, 0.8f);
    ui_banner("CONTRACT", TextFormat("%s - %s", s->name, pois[poi].name));
}
// a contract name brought in: their gun is yours, and the next name is waiting
static void contract_done(int c) {
    if (c < 0 || c >= NCHAIN || G.contract[c] >= CSTEPS[c]) return;
    const ContractStep *s = &CSTEP[c][G.contract[c]];
    G.contract[c]++;
    if (!P.owned[s->gun]) { give_gun(s->gun, false); ui_msg(TextFormat("You keep %s. Swap guns at a gunsmith or at your camp.", WDEF[s->gun].name)); }
    if (G.contract[c] >= CSTEPS[c]) {
        honor_add(15);
        ui_banner(c == 0 ? "THE CONDOR GANG IS BROKEN" : "THE DUNES ARE QUIET", c == 0 ? "The canyon trails are safe again" : "Mirage drinks clean water tonight");
        sfx(SFX_fanfare, 0.6f, 1);
    } else {
        honor_add(5);
        ui_banner("CONTRACT FILLED", TextFormat("Next: %s. Ask at the %s.", CSTEP[c][G.contract[c]].name, c == 0 ? "marshal's in Vermilion" : "sheriff's in Mirage"));
    }
}

void bounty_accept(int i) {
    Bounty *b = &bounties[i];
    if (b->state != BS_POSTED) return;
    int n = 0;
    for (int k = 1; k < CSLOT(0); k++) n += bounties[k].state == BS_ACTIVE || bounties[k].state == BS_ALIVE || bounties[k].state == BS_DEAD;
    if (n >= 3) { ui_msg("Three posters is plenty. Bring one in first."); sfx(SFX_error, 0.5f, 1); return; }
    b->state = BS_ACTIVE; b->hide = false;
    bounty_place(i);
    sfx(SFX_pickup, 0.6f, 0.8f);
    ui_msg(TextFormat("Poster taken: %s. Last seen at %s.", b->name, pois[b->poi].name));
}

void bounty_target_down(Actor *a, bool dead) {
    if (a->bounty < 0 || a->bounty >= MAX_BOUNTY) return;
    Bounty *b = &bounties[a->bounty];
    if (b->state != BS_ACTIVE && b->state != BS_ALIVE) return;
    if (dead) {
        b->state = BS_ACTIVE; b->hide = false;
        b->actor = -1;
        if (b->spawn0 >= 0) spawns[b->spawn0].deadUntil = 2e9f;
        Pickup *p = pickup_add(PK_PROOF, find_free(a->pos, 40), a->bounty);
        if (p) { p->t = -0.4f; p->vel = (Vector2){0, 0}; ui_msg(TextFormat("%s is dead. Grab the proof and take it to any sheriff.", b->name)); }
        else { b->state = BS_DEAD; ui_msg(TextFormat("%s is dead. Any sheriff will pay out.", b->name)); }
    } else {
        b->state = BS_ALIVE;
        ui_msg(TextFormat("%s is yours. Haul them in to any sheriff.", b->name));
    }
}

static bool cart_close(void) { return trailer_reach(320); }

bool bounty_can_turn_in(void) {
    if (P.carry >= 0 && act[P.carry].faction == FA_OUTLAW) return true;
    for (int i = 0; i < TR_CAP && cart_close(); i++) if (TRL.cap[i] >= 0 && act[TRL.cap[i]].faction == FA_OUTLAW) return true;
    for (int i = 0; i < MAX_BOUNTY; i++) if (bounties[i].state == BS_DEAD) return true;
    return false;
}

// what each story bounty was carrying: yours once they are turned in
const short STORY_GUN[NCHAPTER] = {WP_WEASEL, WP_TORMENTA, WP_HOWLER, WP_GOODWORD, WP_SWEEPER, WP_GEMELAS, WP_COLONEL, WP_SIDEWINDER, WP_LAMPLIGHTER, WP_CORLISS, WP_HAMMER, WP_BARON};

static int storyDone = -1;
static void story_after(void) {
    int ch = storyDone;
    storyDone = -1;
    if (ch >= 0 && ch < NCHAPTER && !P.owned[STORY_GUN[ch]]) {
        give_gun(STORY_GUN[ch], false);
        ui_msg(TextFormat("You keep %s. Swap guns at a gunsmith or at your camp.", WDEF[STORY_GUN[ch]].name));
    }
    if (ch == 4) { G.warWagon = true; ui_msg("The War Wagon is waiting at any Motor Works."); }
    if (ch == 5) { give_weapon(WP_GOLDEN); ui_banner("GOLDEN PEACEMAKER", "Tom Holt's revolver"); sfx(SFX_fanfare, 0.6f, 1); }
    if (ch == 6 || ch == NCHAPTER - 1) { game_win(); return; }
    story_post();
    ui_banner(TextFormat("CHAPTER %d", G.chapter + 1), CHAPTER_NAME[G.chapter]);
    save_write();
}

static void pay(int amt, const char *what) {
    P.money += amt;
    G.lawEarned += amt;
    dnum_text((Vector2){P.pos.x, P.pos.y - 20}, TextFormat("+$%d", amt), rgba(140, 240, 140, 255));
    ui_msg(TextFormat("%s  +$%d", what, amt));
    sfx(SFX_coins, 0.7f, 1);
}

void bounty_turn_in(int town) {
    float mul = 1 + 0.05f * law_rank_i();
    int story = -1;
    // the man over your shoulder, then everyone tied on the cart outside
    int who[1 + TR_CAP], nw = 0;
    if (P.carry >= 0) who[nw++] = P.carry;
    for (int i = 0; i < TR_CAP && cart_close(); i++) if (TRL.cap[i] >= 0 && act[TRL.cap[i]].faction == FA_OUTLAW) { who[nw++] = TRL.cap[i]; TRL.cap[i] = -1; }
    for (int w = 0; w < nw; w++) {
        Actor *a = &act[who[w]];
        int bi = a->bounty;
        if (bi >= 0 && bi < MAX_BOUNTY && (bounties[bi].state == BS_ALIVE || bounties[bi].state == BS_ACTIVE)) {
            Bounty *b = &bounties[bi];
            pay((int)(b->reward * mul), TextFormat("%s, alive.", b->name));
            honor_add(12);
            law_goodwill(b->reward);
            G.captures++;
            if (b->story != 255) story = b->story;
            if (b->spawn0 >= 0) spawns[b->spawn0].deadUntil = 2e9f;
            b->state = b->story != 255 ? BS_NONE : BS_DONE;
            b->actor = -1;
            if (bi >= CSLOT(0)) { b->state = BS_NONE; contract_done(bi - CSLOT(0)); }
        } else { pay((int)(14 * a->tier * mul), "Outlaw delivered."); honor_add(4); law_goodwill(60 * a->tier); G.captures++; }
        a->state = AS_JAILED;
        a->spawn = -1; a->bounty = -1;
        a->flags &= ~AF_TARGET;
        if (town >= 0 && towns[town].jailX) a->pos = (Vector2){towns[town].jailX * TILE + 8.f + frange(-3, 10), towns[town].jailY * TILE + 12.f};
        else a->on = false;
        if (who[w] == P.carry) P.carry = -1;
    }
    for (int i = 0; i < MAX_BOUNTY; i++) {
        Bounty *b = &bounties[i];
        if (b->state != BS_DEAD) continue;
        pay((int)(b->reward * 0.5f * mul), TextFormat("%s, dead.", b->name));
        honor_add(5);
        law_goodwill(b->reward / 2);
        if (b->story != 255) story = b->story;
        b->state = b->story != 255 ? BS_NONE : BS_DONE;
        if (i >= CSLOT(0)) { b->state = BS_NONE; contract_done(i - CSLOT(0)); }
    }
    if (story >= 0) {
        storyDone = story;
        G.chapter = story + 1;
        if (story != 6 && story < NCHAPTER - 1 && G.heat == 0 && G.combatT <= 0) music_sting(MU_ST_WIN); // the last chapter of each part goes straight to the ending theme
        dialog(town == TN_GULCH ? "Sheriff Holt" : "Telegram from Sheriff Holt", CH_SHERIFF, DONE[story], NDONE[story], story_after);
    } else save_write();
}

static void brief_done(void) {
    story_post();
    ui_banner("CHAPTER 1", CHAPTER_NAME[0]);
    ui_hint(3, "M opens the map. The red X marks your bounty. Your lasso (5) takes them alive.");
    save_write();
}

static void brief7_done(void) {
    story_post();
    ui_banner(TextFormat("CHAPTER %d", G.chapter + 1), CHAPTER_NAME[G.chapter]);
    ui_hint(24, "The North's story runs through Runner's Canyon, the caves under Goldmine Pass, the Back Country and Hellgate.");
    save_write();
}

void story_talk_sheriff(int town) {
    if (G.chapter == 0 && bounties[0].state == BS_NONE) {
        if (town == TN_GULCH) dialog("Sheriff Holt", CH_SHERIFF, BRIEF0, 4, brief_done);
        else say1("Sheriff", CH_SHERIFF, "Looking for work? Abby Holt in Dry Gulch is hiring guns to run down the Vulture Gang.");
    } else if (G.chapter == CRANE_DONE && bounties[0].state == BS_NONE) {
        dialog(town == TN_GULCH ? "Sheriff Holt" : "Telegram from Sheriff Holt", CH_SHERIFF, BRIEF7, 3, brief7_done);
    }
}

void heist_done(int i) {
    if (i < 0 || i >= NHEIST || G.heistDone[i]) return;
    G.heistDone[i] = true;
    G.heists++;
    int bonus = HEIST_BONUS[i];
    P.money += bonus;
    loot_add(bonus);
    ui_banner(TextFormat("HEIST: %s", HEIST_NAME[i]), TextFormat("Word gets around. +$%d", bonus));
    sfx(SFX_fanfare, 0.5f, 0.8f);
}

static bool proof_at(int bi, Vector2 *out) {
    for (int i = 0; i < MAX_PICK; i++)
        if (pick[i].on && pick[i].kind == PK_PROOF && pick[i].val == bi) { if (out) *out = pick[i].pos; return true; }
    return false;
}

// 1.15.2: jobs you can uncheck in the journal. The taxi fare and the freight job are only ever the one at a time, so
// unchecking them lasts as long as that fare or that load does.
unsigned char trackOff;
// 1.16.0: a poster belongs to the country its town is in (Meerwood's story and contracts to Meerwood, Overland's story slot to Overland)
bool bounty_here(int i) {
    if (i == OSLOT) return worldCountry == 1;
    if (i == 0 || (i >= CSLOT(0) && i < CSLOT(NCHAIN))) return worldCountry == 0;
    return town_country(bounties[i].town) == worldCountry;
}
bool bounty_live(int i) { Bounty *b = &bounties[i]; return bounty_here(i) && (b->state == BS_ACTIVE || b->state == BS_ALIVE || b->state == BS_DEAD); }
// which job the screen follows: -2 your fare, -3 your freight, -4 your road job, 0 and up a poster, -1 nothing. With all, unchecked ones too.
static int objective_pick(bool all) {
    char tb[8];
    if (!taxi_objective(tb, sizeof tb, NULL)) trackOff &= ~TRK_TAXI;
    if (!freight_objective(tb, sizeof tb, NULL)) trackOff &= ~TRK_FREIGHT;
    if (!plow_objective(tb, sizeof tb, NULL)) trackOff &= ~TRK_PLOW;
    if (taxi_objective(tb, sizeof tb, NULL) && (all || !(trackOff & TRK_TAXI))) return -2;
    if (freight_objective(tb, sizeof tb, NULL) && (all || !(trackOff & TRK_FREIGHT))) return -3;
    if (plow_objective(tb, sizeof tb, NULL) && (all || !(trackOff & TRK_PLOW))) return -4;
    if (G.chapter < NCHAPTER && !worldCountry && (all || !bounties[0].hide)) return 0;
    for (int i = 1; i < MAX_BOUNTY; i++) if (bounty_live(i) && (all || !bounties[i].hide)) return i;
    return -1;
}

static const char *objective_of(int pick) {
    static char buf[120];
    if (pick == -2) { taxi_objective(buf, sizeof buf, NULL); return buf; }
    if (pick == -3) { freight_objective(buf, sizeof buf, NULL); return buf; }
    if (pick == -4) { plow_objective(buf, sizeof buf, NULL); return buf; }
    if (pick < 0) return "";
    Bounty *b = &bounties[pick];
    if (pick > 0) {
        if (b->state == BS_ACTIVE) snprintf(buf, sizeof buf, proof_at(pick, NULL) ? "Pick up proof of %s" : "Bounty: %s - %s", b->name, pois[b->poi].name);
        else snprintf(buf, sizeof buf, "Deliver %s to a sheriff", b->name);
        return buf;
    }
    if (b->state == BS_NONE) { if (G.chapter == 0) return "Talk to Sheriff Holt in Dry Gulch"; return "See a sheriff about your next poster"; }
    if (b->state == BS_ALIVE) snprintf(buf, sizeof buf, "Deliver %s to a sheriff", b->name);
    else if (b->state == BS_DEAD) snprintf(buf, sizeof buf, "Take proof of %s to a sheriff", b->name);
    else if (proof_at(0, NULL)) snprintf(buf, sizeof buf, "Pick up proof of %s", b->name);
    else snprintf(buf, sizeof buf, "%s - %s", b->name, CH[b->story].where);
    return buf;
}
const char *objective_text(void) { return objective_of(objective_pick(false)); }
const char *objective_text_all(void) { return objective_of(objective_pick(true)); }
const char *objective_line(int pick) { return objective_of(pick); }

bool objective_pos(Vector2 *out) {
    int pick = objective_pick(false);
    { char tb[8]; if (pick == -2) return taxi_objective(tb, sizeof tb, out); if (pick == -3) return freight_objective(tb, sizeof tb, out); if (pick == -4) return plow_objective(tb, sizeof tb, out); }
    if (pick < 0) return false;
    Bounty *b = &bounties[pick];
    // no poster yet: Sheriff Holt to begin with, after that whichever sheriff is nearest
    if (pick == 0 && b->state == BS_NONE && G.chapter == 0) {
        if (towns[TN_GULCH].sheriff < 0) return false;
        Building *s = &bld[towns[TN_GULCH].sheriff];
        *out = (Vector2){s->doorX * TILE + 8.f, (s->y + s->h) * TILE + 8.f};
        return true;
    }
    if (b->state == BS_ACTIVE) {
        if (proof_at(pick, out)) return true;
        if (b->actor >= 0 && act[b->actor].on) { *out = act[b->actor].pos; return true; }
        if (b->poi < npoi) { *out = (Vector2){pois[b->poi].x * TILE + 8.f, pois[b->poi].y * TILE + 8.f}; return true; }
        int tw = b->story == 10 ? TN_HELLGATE : TN_PERDITION;
        *out = (Vector2){towns[tw].x * TILE + 8.f, towns[tw].y * TILE + 8.f};
        return true;
    }
    int t = nearest_town(P.pos, true);
    if (towns[t].sheriff < 0) return false;
    Building *s = &bld[towns[t].sheriff];
    *out = (Vector2){s->doorX * TILE + 8.f, (s->y + s->h) * TILE + 8.f};
    return true;
}

void game_win(void) {
    G.won = true;
    G.state = ST_END;
    music_sticky(CUE_ENDING);
    G.deathT = 0;
    save_write();
}

// ---------------------------------------------------------------- high noon
// Two places in the street in front of a building, a good few paces apart with nothing between them.
bool duel_street(int bi, Vector2 *me, Vector2 *him) {
    if (bi < 0 || bi >= nbld || bld[bi].doorX < 0) return false;
    Building *sb = &bld[bi];
    float fx = sb->doorX * TILE + 8.f;
    for (int row = 3; row <= 6; row++) {
        float fy = (sb->y + sb->h + row) * TILE + 8.f;
        Vector2 a = {fx - 44, fy}, b = {fx + 44, fy};
        if (blocked_at(a, 5) || blocked_at(b, 5) || !walk_clear(a, b)) continue;
        *me = a; *him = b;
        return true;
    }
    return false;
}

void duel_start(int ai) {
    G.duel = 1;
    G.duelFoe = ai;
    G.duelT = 0;
    G.duelDrawT = frange(2.6f, 4.6f);
    G.duelFired = false;
    G.duelEarly = false;
    G.duelMissT = 0;
    Actor *a = &act[ai];
    G.duelFoeT = a->type == AT_ROSA ? 0.62f : a->type == AT_CRANE ? 0.55f : 0.85f;
    a->vel = (Vector2){0, 0};
    a->face = P.pos.x > a->pos.x ? 1 : -1;
    for (int i = 0; i < MAX_ACT; i++) {   // clear the street around both of you
        Actor *o = &act[i];
        if (!o->on || i == ai || o->state == AS_DEAD || o->state == AS_CARRIED) continue;
        for (int k = 0; k < 2; k++) {
            Vector2 c = k ? P.pos : a->pos;
            float d = vdist(o->pos, c);
            if (d < 30) { Vector2 n = d < 1 ? (Vector2){0, 1} : Vector2Scale(Vector2Subtract(o->pos, c), 1 / d); Vector2 q = Vector2Add(c, Vector2Scale(n, 34)); if (!solid_at(q.x, q.y)) o->pos = q; }
        }
    }
    P.vel = (Vector2){0, 0};
    P.deadeye = false;
    actor_say(a, a->type == AT_ROSA ? "Nobody's faster." : "When the bell rings.");
    G.hintT = 0;
}

void duel_update(float dt) {
    if (!G.duel) return;
    Actor *a = &act[G.duelFoe];
    if (!a->on || a->state == AS_DEAD) { G.duel = 0; return; }
    G.duelT += dt;
    if (P.invT > 0) P.invT -= dt;
    if (P.hurtFlash > 0) P.hurtFlash -= dt;
    if (P.recoil > 0) P.recoil -= dt * 7;
    if (a->recoil > 0) a->recoil -= dt * 7;
    if (a->flash > 0) a->flash -= dt;
    bool click = mpress(MOUSE_BUTTON_LEFT);
    Vector2 fs = {a->pos.x - icam.x, a->pos.y - 7 - icam.y};
    bool onTarget = vdist(mouseWV, fs) < 17;
    if (G.duelMissT > 0) G.duelMissT -= dt;
    if (G.duel == 1) {
        // the click that started the duel, or a nervous second one, does not count against you
        if (click && G.duelT > 0.9f) {
            if (!G.duelEarly) {
                // first time is a flinch: everybody settles and the count starts over
                G.duelEarly = true; G.duelT = 0.9f; G.duelDrawT = frange(2.8f, 4.4f);
                ui_msg("Too soon! Keep your hand off it until the bell.");
                actor_say(a, "Easy. Wait for the bell.");
                sfx(SFX_error, 0.5f, 0.8f);
            } else {
                G.duel = 3; G.duelT = 0;
                ui_msg("You drew early!");
                fire_weapon(ADEF[a->type].wpn, actor_hand(a), angle_to(a->pos, P.pos), G.duelFoe, true, 0);
                P.invT = 0;
                damage_player(30, a->pos);
            }
        } else if (G.duelT >= G.duelDrawT) { G.duel = 2; G.duelT = 0; G.flashT = 0.12f; a->barkT = 0; sfx(SFX_bell, 1.0f, 1); }
    } else if (G.duel == 2) {
        if (click) {
            P.aim = angle_to(P.pos, mouseW);
            P.face = cosf(P.aim) >= 0 ? 1 : -1;
            fire_weapon(P.slot[0], player_hand(), P.aim, -1, false, 0);
            P.recoil = 1;
            if (!onTarget) G.duelMissT = 0.5f;
            if (onTarget) {
                G.duel = 4; G.duelT = 0;
                a->faction = FA_OUTLAW;
                a->phase |= 1;
                // Rosa goes down wounded so she can still be taken alive; hired guns just lose
                damage_actor(a, a->hp + 1, vpolar(P.aim, 1), a->type != AT_ROSA, true);
                if (a->type == AT_ROSA) { a->koed = false; actor_say(a, "Nobody... beats me..."); }
                dnum_text((Vector2){P.pos.x, P.pos.y - 22}, TextFormat("%.2f sec", G.duelT), rgba(255, 236, 150, 255));
                sfx(SFX_fanfare, 0.5f, 1.2f);
                shake_add(5);
                return;
            }
        }
        if (G.duelT >= G.duelFoeT) {
            G.duel = 3; G.duelT = 0;
            a->aim = angle_to(a->pos, P.pos);
            fire_weapon(ADEF[a->type].wpn, actor_hand(a), a->aim, G.duelFoe, true, 0);
            a->recoil = 1;
            P.invT = 0;
            damage_player(38, a->pos);
            ui_msg("Too slow.");
        }
    } else if (G.duel == 3) {
        if (P.dead) { G.duel = 0; return; }
        if (G.duelT > 1.6f) { G.duel = 1; G.duelT = 0.9f; G.duelDrawT = frange(2.8f, 4.6f); }
    } else if (G.duel == 4) {
        if (G.duelT > 1.2f) {
            G.duel = 0;
            if (a->type == AT_ROSA) {
                int tx = (int)(a->pos.x / TILE), ty = (int)(a->pos.y / TILE);
                for (int k = 0; k < 3; k++) {
                    int ai = actor_spawn(k == 0 ? AT_SHOTGUNNER : AT_BANDIT, find_free((Vector2){(tx + (k - 1) * 3) * TILE + 8.f, (ty + 4) * TILE + 8.f}, 80));
                    if (ai >= 0) { act[ai].flags |= AF_ANGRY; actor_alert(&act[ai], P.pos); actor_say(&act[ai], "Rosa's down! Kill 'em!"); }
                }
            }
        }
    }
}

void quests_update(float dt) {
    (void)dt;
    for (int i = 0; i < MAX_BOUNTY; i++) {
        Bounty *b = &bounties[i];
        if (b->state != BS_ACTIVE && b->state != BS_ALIVE) continue;
        if (b->actor >= 0 && (!act[b->actor].on || act[b->actor].bounty != i)) {
            b->actor = -1;
            if (b->state == BS_ALIVE) { b->state = BS_ACTIVE; if (b->spawn0 >= 0) spawns[b->spawn0].deadUntil = 0; ui_msg(TextFormat("%s slipped away.", b->name)); }
        }
        if (b->actor < 0) continue;
        Actor *a = &act[b->actor];
        if (a->type == AT_IKE && a->phase == 0 && a->state != AS_DEAD) {
            int v = veh_spawn(VK_WAR, find_free((Vector2){a->pos.x + 30, a->pos.y + 20}, 80), 0);
            a->phase = 1;
            if (v >= 0) { veh[v].driver = b->actor; a->pos = veh[v].pos; }
        }
        if (a->type == AT_IKE && a->phase == 1) {
            bool in = false;
            for (int k = 0; k < MAX_VEH; k++) if (veh[k].on && veh[k].kind == VK_WAR && veh[k].driver == b->actor) in = true;
            if (!in) { a->phase = 2; a->pos = find_free(a->pos, 60); actor_say(a, "You dented my wagon!"); actor_alert(a, P.pos); }
            else { a->state = AS_IDLE; a->vel = (Vector2){0, 0}; }
        }
        if (a->type == AT_ROSA && !(a->phase & 1) && a->state != AS_DEAD && a->state != AS_DOWN && a->state != AS_TIED) {
            if (!(a->flags & AF_ANGRY)) a->faction = FA_CIV;
            float d = vdist(a->pos, P.pos);
            if (d < 62 && !G.duel && G.ui == UI_NONE && P.horse < 0 && P.veh < 0 && !(a->flags & AF_ANGRY) && line_clear((Vector2){a->pos.x, a->pos.y - 6}, (Vector2){P.pos.x, P.pos.y - 6})) {
                // she is found indoors, and settles it outside: the two of you step into the street where you can see each other
                int rtx = (int)floorf(a->pos.x / TILE), rty = (int)floorf(a->pos.y / TILE);
                int ptx = (int)floorf(P.pos.x / TILE), pty = (int)floorf(P.pos.y / TILE);
                int bi = (bldAt[rty][rtx] ? bldAt[rty][rtx] : bldAt[pty][ptx]) - 1;
                Vector2 me, him;
                if (duel_street(bi, &me, &him)) {
                    P.pos = me; P.vel = (Vector2){0, 0}; P.face = 1;
                    a->pos = him; a->vel = (Vector2){0, 0}; a->state = AS_IDLE; a->stT = 6;
                    G.fade = 1; G.fadeDir = -1;
                    update_camera(0, true);
                }
                duel_start(b->actor);
            }
            if (a->flags & AF_ANGRY) { a->faction = FA_OUTLAW; a->phase |= 1; }
        }
        if (a->type == AT_CRANE && a->state == AS_DOWN && !(a->phase & 0x200)) { a->phase |= 0x200; actor_say(a, "Finish it, then."); }
    }
}

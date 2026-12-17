#include "game.h"

Actor act[MAX_ACT];
Horse horses[MAX_HORSE];
Vehicle veh[MAX_VEH];

#define CIVF 0
const ActorDef ADEF[AT_COUNT] = {
    [AT_MAN1] = {"Townsman", CH_MAN1, 40, 46, FA_CIV, WP_RUSTY, 1, 0.9f, 0.24f, 90, 0, 8},
    [AT_MAN2] = {"Farmhand", CH_MAN2, 45, 50, FA_CIV, WP_RUSTY, 1, 0.9f, 0.24f, 90, 0, 5},
    [AT_MAN3] = {"Rancher", CH_MAN3, 60, 50, FA_CIV, WP_CATTLEMAN, 1, 0.7f, 0.18f, 100, AF_ARMED, 12},
    [AT_MAN4] = {"Old-timer", CH_MAN4, 35, 38, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, 0, 6},
    [AT_MAN5] = {"Drifter", CH_MAN5, 55, 50, FA_CIV, WP_CATTLEMAN, 1, 0.7f, 0.2f, 100, AF_ARMED, 7},
    [AT_MINER] = {"Miner", CH_MINER, 55, 46, FA_CIV, WP_RUSTY, 1, 0.9f, 0.24f, 90, 0, 9},
    [AT_RICH] = {"Gentleman", CH_RICH, 40, 42, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, 0, 55},
    [AT_WOMAN1] = {"Townswoman", CH_WOMAN1, 35, 46, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, 0, 7},
    [AT_WOMAN2] = {"Homesteader", CH_WOMAN2, 40, 46, FA_CIV, WP_DOUBLE, 1, 0.8f, 0.2f, 60, AF_ARMED, 6},
    [AT_WOMAN3] = {"Saloon girl", CH_WOMAN3, 35, 48, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, 0, 14},
    [AT_WOMAN4] = {"Lady", CH_WOMAN4, 35, 44, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, 0, 30},
    [AT_VAQUERO] = {"Vaquero", CH_VAQUERO, 60, 54, FA_CIV, WP_CATTLEMAN, 2, 0.6f, 0.16f, 100, AF_ARMED, 10},
    [AT_SENORA] = {"Senora", CH_SENORA, 35, 46, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, 0, 9},
    [AT_SHOPKEEP] = {"Shopkeeper", CH_SHOPKEEP, 55, 44, FA_CIV, WP_DOUBLE, 1, 0.8f, 0.2f, 60, AF_KEEPER | AF_ARMED, 0},
    [AT_BARTENDER] = {"Bartender", CH_BARTENDER, 65, 44, FA_CIV, WP_DOUBLE, 1, 0.7f, 0.2f, 60, AF_KEEPER | AF_ARMED, 0},
    [AT_DOC] = {"Doc", CH_DOC, 40, 42, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, AF_KEEPER, 0},
    [AT_BANKER] = {"Teller", CH_BANKER, 40, 42, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, AF_KEEPER, 0},
    [AT_SMITH] = {"Smith", CH_SMITH, 80, 46, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, AF_KEEPER, 0},
    [AT_GUNSMITH] = {"Gunsmith", CH_GUNSMITH, 80, 48, FA_CIV, WP_SCHOFIELD, 2, 0.5f, 0.12f, 100, AF_KEEPER | AF_ARMED, 0},
    [AT_FENCE] = {"Whisper", CH_FENCE, 90, 50, FA_CIV, WP_SCHOFIELD, 3, 0.5f, 0.12f, 100, AF_KEEPER | AF_ARMED, 0},
    [AT_CLERK] = {"Clerk", CH_BANKER, 40, 42, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, AF_KEEPER, 0},
    [AT_SHERIFF] = {"Sheriff", CH_SHERIFF, 170, 60, FA_LAW, WP_REPEATER, 2, 0.45f, 0.10f, 130, AF_KEEPER | AF_ARMED | AF_NOFLEE, 0},
    [AT_DEPUTY] = {"Deputy", CH_DEPUTY, 80, 62, FA_LAW, WP_CATTLEMAN, 1, 0.6f, 0.15f, 100, AF_ARMED | AF_NOFLEE, 6},
    [AT_MARSHAL] = {"Marshal", CH_MARSHAL, 150, 66, FA_LAW, WP_REPEATER, 3, 0.4f, 0.09f, 150, AF_ARMED | AF_NOFLEE, 15},
    [AT_GUARD] = {"Guard", CH_GUARD, 100, 58, FA_LAW, WP_PUMP, 2, 0.5f, 0.17f, 70, AF_ARMED | AF_NOFLEE, 8},
    [AT_SOLDIER] = {"Trooper", CH_SOLDIER, 110, 62, FA_LAW, WP_VARMINT, 2, 0.5f, 0.11f, 150, AF_ARMED | AF_NOFLEE, 8},
    [AT_BANDIT] = {"Bandit", CH_BANDIT1, 55, 58, FA_OUTLAW, WP_RUSTY, 1, 0.75f, 0.20f, 95, AF_ARMED, 6},
    [AT_RIFLEMAN] = {"Rifleman", CH_BANDIT2, 60, 52, FA_OUTLAW, WP_VARMINT, 2, 0.85f, 0.10f, 170, AF_ARMED, 9},
    [AT_SHOTGUNNER] = {"Shotgunner", CH_BANDIT3, 85, 60, FA_OUTLAW, WP_DOUBLE, 2, 0.6f, 0.2f, 55, AF_ARMED, 10},
    [AT_BRUTE] = {"Bruiser", CH_BRUTE, 200, 50, FA_OUTLAW, WP_PUMP, 3, 0.6f, 0.22f, 60, AF_ARMED | AF_HEAVY | AF_NOFLEE, 16},
    [AT_KNIFER] = {"Cutthroat", CH_KNIFER, 45, 86, FA_OUTLAW, WP_KNIFE, 1, 0.3f, 0, 0, AF_NOFLEE, 5},
    [AT_DYNAMITER] = {"Dynamiter", CH_DYNAMITER, 65, 56, FA_OUTLAW, WP_DYNAMITE, 2, 1.0f, 0, 125, AF_ARMED, 12},
    [AT_SHARP] = {"Sharpshooter", CH_SHARP, 75, 48, FA_OUTLAW, WP_BOLT, 3, 1.0f, 0.02f, 230, AF_ARMED, 18},
    [AT_BHUNTER] = {"Bounty hunter", CH_BHUNTER, 130, 68, FA_OUTLAW, WP_SCHOFIELD, 3, 0.4f, 0.10f, 120, AF_ARMED | AF_NOFLEE, 22},
    [AT_GATLING] = {"Gatling crew", CH_BRUTE, 170, 0, FA_OUTLAW, WP_GATLING, 4, 0.9f, 0.10f, 230, AF_ARMED | AF_STATIC | AF_NOFLEE | AF_HEAVY, 20},
    [AT_PETE] = {"Weasel Pete", CH_PETE, 120, 74, FA_OUTLAW, WP_CATTLEMAN, 1, 0.6f, 0.2f, 110, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE, 10},
    [AT_DOLORES] = {"Dynamite Dolores", CH_DOLORES, 240, 64, FA_OUTLAW, WP_DYNAMITE, 2, 0.8f, 0, 120, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE, 20},
    [AT_MADDOG] = {"Mad Dog Mahoney", CH_MADDOG, 340, 66, FA_OUTLAW, WP_SAWED, 2, 0.5f, 0.2f, 60, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE | AF_HEAVY, 30},
    [AT_PREACHER] = {"Preacher Boone", CH_PREACHER, 400, 52, FA_OUTLAW, WP_BOLT, 3, 0.8f, 0.02f, 220, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE, 40},
    [AT_IKE] = {"Iron Ike", CH_IKE, 640, 46, FA_OUTLAW, WP_PUMP, 3, 0.6f, 0.2f, 70, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE | AF_HEAVY, 60},
    [AT_ROSA] = {"Rattlesnake Rosa", CH_ROSA, 440, 82, FA_OUTLAW, WP_PEACEMAKER, 3, 0.3f, 0.09f, 100, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE, 80},
    [AT_CRANE] = {"Colonel Crane", CH_CRANE, 850, 60, FA_OUTLAW, WP_REPEATER, 4, 0.4f, 0.07f, 140, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE | AF_HEAVY, 150},
    [AT_SNAKE] = {"Rattlesnake", -1, 14, 34, FA_ANIMAL, 0, 1, 0.5f, 0, 0, AF_NOFLEE, 0},
    [AT_COYOTE] = {"Coyote", -2, 32, 98, FA_ANIMAL, 0, 1, 0.3f, 0, 0, 0, 0},
    [AT_COUGAR] = {"Cougar", -3, 80, 124, FA_ANIMAL, 0, 3, 0.3f, 0, 0, AF_NOFLEE, 0},
    [AT_WOLF] = {"Wolf", -4, 50, 106, FA_ANIMAL, 0, 2, 0.3f, 0, 0, AF_NOFLEE, 0},
    [AT_COW] = {"Cow", -5, 140, 30, FA_ANIMAL, 0, 1, 1, 0, 0, 0, 0},
    [AT_CHICKEN] = {"Chicken", -6, 4, 42, FA_ANIMAL, 0, 1, 1, 0, 0, 0, 0},
    [AT_VULTURE] = {"Vulture", -7, 10, 40, FA_ANIMAL, 0, 1, 1, 0, 0, 0, 0},
    [AT_RABBIT] = {"Jackrabbit", -8, 8, 88, FA_ANIMAL, 0, 1, 1, 0, 0, 0, 0},
    [AT_PRONGHORN] = {"Pronghorn", -9, 46, 112, FA_ANIMAL, 0, 1, 1, 0, 0, 0, 0},
    [AT_BOAR] = {"Javelina", -10, 48, 98, FA_ANIMAL, 0, 1, 0.3f, 0, 0, AF_NOFLEE, 0},
    [AT_BISON] = {"Bison", -11, 260, 118, FA_ANIMAL, 0, 3, 0.3f, 0, 0, AF_NOFLEE, 0},
    [AT_BEAR] = {"Bear", -12, 220, 104, FA_ANIMAL, 0, 3, 0.3f, 0, 0, AF_NOFLEE, 0},
    [AT_TAILOR] = {"Tailor", CH_TAILOR, 45, 42, FA_CIV, WP_RUSTY, 1, 1, 0.3f, 90, AF_KEEPER, 0},
    [AT_ARMORER] = {"Armorer", CH_ARMORER, 90, 46, FA_CIV, WP_DOUBLE, 2, 0.7f, 0.2f, 70, AF_KEEPER | AF_ARMED, 0},
    [AT_SAL] = {"Sidewinder Sal", CH_SAL, 900, 72, FA_OUTLAW, WP_SIDEWINDER, 4, 0.4f, 0.08f, 160, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE, 120},
    [AT_LANTERN] = {"Lantern Jack", CH_LANTERN, 1100, 56, FA_OUTLAW, WP_LAMPLIGHTER, 4, 0.5f, 0.2f, 70, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE | AF_HEAVY, 140},
    [AT_CORLISS] = {"Ezra Corliss", CH_CORLISS, 950, 54, FA_OUTLAW, WP_CORLISS, 5, 0.6f, 0.01f, 260, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE, 160},
    [AT_HOLLISTER] = {"Big Jim Hollister", CH_HOLLISTER, 1400, 56, FA_OUTLAW, WP_HAMMER, 5, 0.4f, 0.06f, 120, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE | AF_HEAVY, 220},
    [AT_ASHBY] = {"Cornelius Ashby", CH_ASHBY, 1600, 52, FA_OUTLAW, WP_BARON, 5, 0.4f, 0.05f, 180, AF_ARMED | AF_BOSS | AF_TARGET | AF_NOFLEE | AF_HEAVY, 400},
};
static const short ANSPR[12] = {SP_A_SNAKE, SP_A_COYOTE, SP_A_COUGAR, SP_A_WOLF, SP_A_COW, SP_A_CHICKEN, SP_A_VULTURE, SP_A_RABBIT, SP_A_PRONGHORN, SP_A_BOAR, SP_A_BISON, SP_A_BEAR};
static const unsigned char ANN[12] = {SP_A_SNAKE_N, SP_A_COYOTE_N, SP_A_COUGAR_N, SP_A_WOLF_N, SP_A_COW_N, SP_A_CHICKEN_N, SP_A_VULTURE_N, SP_A_RABBIT_N, SP_A_PRONGHORN_N, SP_A_BOAR_N, SP_A_BISON_N, SP_A_BEAR_N};

const BreedDef BREED[NBREED] = {
    {"Old Nag", "Slow, tired and loyal.", HC_NAG, 30, 96, 140, 5, 80, 1},
    {"Quarter Horse", "A dependable ranch horse.", HC_BAY, 90, 104, 162, 7, 110, 1},
    {"Pinto Mustang", "Tough and sure-footed.", HC_PINTO, 220, 108, 174, 9, 130, 2},
    {"Appaloosa", "Hardy. Shrugs off a bullet.", HC_APPA, 420, 110, 184, 15, 165, 2},
    {"Palomino", "Fast and flashy.", HC_PALO, 750, 114, 194, 9, 120, 3},
    {"Thoroughbred", "Built for speed.", HC_CHEST, 1300, 118, 210, 10, 120, 3},
    {"Black Stallion", "Can't be bought. Only broken.", HC_BLACK, 0, 124, 224, 15, 170, 4},
    {"White Arabian", "The finest horse in the territory.", HC_WHITE, 2400, 122, 216, 17, 150, 4},
};
const VehDef VDEF[VK_COUNT] = {
    [VK_BUGGY] = {"Steam Buggy", "Slow to boil but steady on a road.", 450, 196, 64, 2.3f, 170, 0.25f},
    [VK_MOTOR] = {"Motor Wagon", "Benz pattern. Reliable as a mule.", 1300, 240, 92, 2.5f, 230, 0.3f},
    [VK_RUNABOUT] = {"Curved-Dash Runabout", "Fastest thing on four wheels.", 2600, 292, 132, 2.9f, 190, 0.2f},
    [VK_WAR] = {"War Wagon", "Iron Ike's boiler-plate monster. Gatling on top.", 0, 172, 62, 1.7f, 750, 0.6f},
    [VK_COACH] = {"Stagecoach", "", 0, 104, 50, 1.6f, 300, 0.5f},
    [VK_DUNE] = {"Dune Buggy", "Tube frame, fat tyres. Sand, rock or riverbed, she don't care.", 1600, 236, 112, 2.8f, 160, 1.0f},
    [VK_TOURING] = {"Touring Car", "Seven seats of lacquer and brass. The timber money drives one.", 3600, 300, 118, 2.6f, 270, 0.25f},
    [VK_LANDAU] = {"Steam Landau", "A gentleman's closed carriage with a boiler where the horses were.", 4200, 262, 96, 2.4f, 340, 0.25f},
    [VK_SPEEDSTER] = {"Speedster", "All hood and wheels. Nothing in the territory catches it on a road.", 5200, 345, 150, 3.0f, 190, 0.15f},
    [VK_ARMORED] = {"Armored Express", "The express company's rolling strongroom. Bullets just ring off it.", 6800, 228, 80, 2.0f, 720, 0.4f},
    [VK_CARRIAGE] = {"Carriage", "A black phaeton and a matched pair. Quiet, and it goes where a horse goes.", 1800, 214, 92, 2.5f, 230, 0.5f},
    [VK_WAGON] = {"Freight wagon", "", 0, 60, 30, 1.4f, 260, 0.5f},
    [VK_SNOWMO] = {"Snowmobile", "A sled with a motor in it: one ski to steer by, a rubber track to push, and a two-stroke that screams. Flies over snow and ice. Drags on bare ground.", 2400, 250, 140, 2.9f, 150, 0},
    [VK_SNOWBUG] = {"Snow Buggy", "Tracks behind, skis in front, a canvas cab with a stove in it. Not quick, but it goes anywhere the snow goes and most places it doesn't, and it holds on ice.", 3600, 176, 92, 2.2f, 330, 0},
    [VK_SLED] = {"Dog Sled", "Six huskies and a basket on runners. Quicker than any horse over snow, sure-footed on the ice. On bare ground the dogs have to drag it.", 950, 206, 120, 2.8f, 120, 0},
    [VK_SAND] = {"Sand Buggy", "Mesa Motor Company make: balloon tyres, a striped sun top and a petrol engine. The survey crews and the mail swear by it.", 1950, 248, 110, 2.8f, 210, 1.0f},
    [VK_PLOW] = {"Stand-On Plow", "A plow engine on short tracks: a steel blade out front, a plate at the back you stand on, and a wheel on a post to steer by. Cheap and handy, but a big drift stops it near dead.", 1400, 135, 80, 2.6f, 200, 0.3f},
    [VK_PLOWTRUCK] = {"Plow Truck", "A closed steel cab with a stove in it, chains on the tyres and a blade as wide as the road. Shoves through the big drifts that stop the little plows.", 4800, 205, 85, 2.0f, 480, 0.3f},
};
bool veh_horsed(int kind) { return kind == VK_COACH || kind == VK_CARRIAGE || kind == VK_WAGON || kind == VK_SLED; }
static bool veh_gas(int kind) { return kind == VK_MOTOR || kind == VK_RUNABOUT || kind == VK_DUNE || kind == VK_TOURING || kind == VK_SPEEDSTER || kind == VK_ARMORED || kind == VK_SAND || kind == VK_SNOWMO || kind == VK_SNOWBUG || veh_plow(kind); }
bool veh_snowkind(int kind) { return kind == VK_SNOWMO || kind == VK_SNOWBUG || kind == VK_SLED; }
// 1.16.0: what the ground under a motor allows. The snow machines and the sled are built for the winter and drag on bare
// ground; everything else crawls through snow, wallows in drifts, and keeps its speed on ice (whether it wants to or not).
float veh_ground(int kind, Vector2 p) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return 1;
    int t = ter[ty][tx];
    bool snowy = t == T_SNOW || t == T_DEEP || t == T_ICE || t == T_PACKED;
    // 1.16.5: a plow's blade clears what's in front of it, so the snow never gets under it; what holds it back is the
    // snow riding on the blade (plow_blade). The stand-on plow's short tracks crawl on bare ground.
    if (veh_plow(kind)) {
        if (snowy) return t == T_ICE ? 0.92f : 1;
        if (kind == VK_PLOW) return t == T_WATER ? 0.2f : 0.7f;
    }
    if (veh_snowkind(kind)) {
        if (snowy) return t == T_DEEP ? (kind == VK_SLED ? 0.86f : 0.95f) : t == T_ICE ? (kind == VK_SLED ? 0.88f : 1.04f) : 1;
        if (t == T_WATER) return 0.2f;
        // tracks will go over anything at a crawl; skis and runners grind on dirt and stone
        return kind == VK_SNOWBUG ? 0.72f : t == T_ROAD || t == T_GRASS || t == T_PINE ? 0.48f : 0.38f;
    }
    if (t == T_SNOW) return 0.46f;
    if (t == T_DEEP) return 0.34f;
    if (t == T_ICE) return 1;
    if (t == T_PACKED) return 0.95f;
    return 1 - (1 - terrain_speed(p, 2)) * (1 - VDEF[kind].off);
}
// how well it holds the line on ice (and how quick a turn bites everywhere else)
float veh_grip(int kind, Vector2 p) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    bool ice = tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && ter[ty][tx] == T_ICE;
    if (!ice) return 16;
    return kind == VK_SNOWBUG || kind == VK_PLOW ? 6.f : kind == VK_PLOWTRUCK ? 4.5f : kind == VK_SNOWMO ? 2.6f : kind == VK_SLED ? 2.2f : 1.25f;
}
// a closed body: whoever is aboard rides inside, and only a gun barrel shows at the window
bool veh_closed(int kind) { return kind == VK_ARMORED || kind == VK_LANDAU || kind == VK_SNOWBUG || kind == VK_PLOWTRUCK; }   // whoever's in it is behind the canvas
static bool veh_wide(int kind) { return kind == VK_WAR || kind == VK_COACH || kind == VK_ARMORED || kind == VK_LANDAU || kind == VK_CARRIAGE || kind == VK_WAGON || kind == VK_PLOWTRUCK; }

void actors_clear(void) {
    memset(act, 0, sizeof act);
    memset(horses, 0, sizeof horses);
    memset(veh, 0, sizeof veh);
    for (int i = 0; i < nspawn; i++) spawns[i].actor = -1;
    P.myHorse = P.myVeh = P.horse = P.veh = P.carry = -1;
    trailer_forget_men();
}

int actor_spawn(int type, Vector2 p) {
    for (int i = 0; i < MAX_ACT; i++) {
        if (act[i].on) continue;
        Actor *a = &act[i];
        const ActorDef *d = &ADEF[type];
        memset(a, 0, sizeof *a);
        a->on = a->alive = true;
        a->type = (short)type;
        a->spawn = a->mount = a->bounty = a->bld = a->drive = a->ride = -1;
        a->town = 255;
        a->faction = d->faction;
        a->flags = d->flags;
        a->tier = d->tier;
        a->pos = a->home = a->tgt = a->lastSeen = p;
        a->hp = a->hpMax = d->hp;
        a->face = rand() & 1 ? 1 : -1;
        a->mag = d->wpn < WP_COUNT ? WDEF[d->wpn].mag : 0;
        a->cash = d->cash ? irange(d->cash / 2, d->cash * 3 / 2) : 0;
        a->state = AS_IDLE;
        a->stT = frange(0, 3);
        a->animT = frange(0, 10);
        a->strafeDir = rand() & 1 ? 1 : -1;
        a->speedMul = 1;
        a->seeT = 99;
        return i;
    }
    return -1;
}

void actor_say(Actor *a, const char *s) {
    for (int i = 0; i < MAX_ACT; i++)
        if (act[i].on && &act[i] != a && act[i].barkT > 0 && fabsf(act[i].pos.x - a->pos.x) < 150 && fabsf(act[i].pos.y - a->pos.y) < 18) act[i].barkT = 0;
    snprintf(a->bark, sizeof a->bark, "%s", s);
    a->barkT = 2.4f;
}

bool actor_hostile(Actor *a) {
    if (a->state == AS_DEAD || a->state == AS_TIED || a->state == AS_CARRIED || a->state == AS_DOWN || a->state == AS_SURRENDER || a->state == AS_JAILED) return false;
    if (a->flags & AF_ANGRY) return true;
    if (a->faction == FA_OUTLAW) {
        if ((a->flags & (AF_TARGET | AF_PURSUER)) || a->type == AT_BHUNTER) return true;   // the one you hunt, and the ones hunting you
        return !outlaw_town(a->town) && !notorious();
    }
    if (a->faction == FA_LAW) return G.heat > 0;
    return false;
}

Actor *actor_near(Vector2 p, float maxd, bool (*f)(Actor *)) {
    Actor *best = NULL;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || train_actor_hidden(i)) continue;   // nobody inside a train you're not on is in reach
        float d = vdist((Vector2){a->pos.x, a->pos.y - 5}, p);
        if (d >= maxd || (f && !f(a))) continue;
        maxd = d; best = a;
    }
    return best;
}

Vector2 actor_hand(Actor *a) {
    float oy = a->mount >= 0 ? -18 : a->drive >= 0 || a->ride >= 0 ? -13 : -5;
    return (Vector2){a->pos.x + cosf(a->aim) * 4, a->pos.y + oy + sinf(a->aim) * 3};
}

// lawmen and outlaws drive motors too: the driver sits where the motor is, and the motor goes where he steers
int veh_seat(int ai, int kind, Vector2 p) {
    int v = veh_spawn(kind, find_free(p, 50), 0);
    if (v < 0) return -1;
    veh[v].driver = ai;
    act[ai].drive = (short)v;
    act[ai].pos = veh[v].pos;
    return v;
}

void driver_exit(Actor *a) {
    if (a->drive < 0) return;
    Vehicle *v = &veh[a->drive];
    if (v->driver == (int)(a - act)) v->driver = -1;
    a->drive = -1;
    a->pos = find_free((Vector2){v->pos.x - v->dir.y * 14, v->pos.y + 9}, 30);
}

// a second man rides along on the bench behind the driver and shoots from there
void passenger_seat(int ai, int v) {
    veh[v].pass = (short)ai;
    act[ai].ride = (short)v;
    act[ai].pos = veh[v].pos;
}

void passenger_exit(Actor *a) {
    if (a->ride < 0) return;
    Vehicle *v = &veh[a->ride];
    if (v->pass == (int)(a - act)) v->pass = -1;
    a->ride = -1;
    a->pos = find_free((Vector2){v->pos.x + v->dir.y * 14, v->pos.y + 9}, 30);
}

float drive_speed(const Actor *a) {
    const Vehicle *v = &veh[a->drive];
    const VehDef *d = &VDEF[v->kind];
    float top = d->top * veh_ground(v->kind, v->pos);
    if (v->hp < v->hpMax * 0.3f) top *= 0.7f;
    return top * 0.8f;
}

void drive_move(Actor *a, Vector2 dir, float spd, float dt) {
    Vehicle *v = &veh[a->drive];
    const VehDef *d = &VDEF[v->kind];
    v->drvT = 0;
    float cur = atan2f(v->dir.y, v->dir.x), target = 0;
    if ((dir.x || dir.y) && spd > 1 && a->roped <= 0 && a->stun <= 0) {
        float da = wrap_pi(atan2f(dir.y, dir.x) - cur);
        float tr = d->turn * (v->spd < 30 ? 2.2f : 1) * dt;
        cur += clampf(da, -tr, tr);
        v->dir = (Vector2){cosf(cur), sinf(cur)};
        target = spd * (fabsf(da) > 1.3f ? 0.4f : fabsf(da) > 0.6f ? 0.75f : 1);
    }
    bool backing = v->stuckT < 0;
    if (backing) { v->stuckT += dt; target = -45; }   // backing out of a jam
    v->spd += clampf(target - v->spd, -d->accel * 2.2f * dt, d->accel * dt);
    v->vel = Vector2Scale(v->dir, v->spd);
    Vector2 before = v->pos;
    int mw = move_wheels(&v->pos, Vector2Scale(v->dir, v->spd * dt), 8, v->spd, v->kind);
    bool hit = mw == 1;
    if (mw == 2) v->spd *= 0.85f;
    int tx = (int)floorf(v->pos.x / TILE), ty = (int)floorf(v->pos.y / TILE);
    if (tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && bldAt[ty][tx]) { v->pos = before; hit = true; }
    float moved = vdist(before, v->pos) / fmaxf(dt, 0.0001f);
    if (hit && fabsf(v->spd) > 20 && moved < fabsf(v->spd) * 0.4f) v->spd *= 0.4f;
    // wanting to go but getting nowhere: back up and come at it from another angle
    if (!backing) {
        if (target > 20 && moved < target * 0.3f) v->stuckT += dt;
        else if (v->stuckT > 0) v->stuckT = fmaxf(0, v->stuckT - dt * 0.5f);
        if (v->stuckT > 1.0f) { v->stuckT = -0.8f; v->dir = vpolar(cur + (rand() & 1 ? 1.2f : -1.2f), 1); }
    }
    if (fabsf(v->dir.x) > 0.25f) v->face = v->dir.x > 0 ? 1 : -1;
    a->pos = v->pos;
    a->vel = Vector2Scale(v->dir, v->spd);
    if (P.veh < 0 && !P.dead && v->spd > 60 && vdist(v->pos, P.pos) < 15) {
        damage_player(10 + v->spd * 0.05f, v->pos);
        Vector2 away = Vector2Normalize(Vector2Subtract(P.pos, v->pos));
        if (P.horse >= 0) move_circle(&horses[P.horse].pos, Vector2Scale(away, 18), 6);
        else if (P.train < 0) { P.dodgeT = 0.25f; P.dodgeDir = away; }
        v->spd *= 0.6f;
    }
}

void rider_dismount(Actor *a) {
    if (a->mount < 0) return;
    Horse *h = &horses[a->mount];
    h->rider = -1;
    h->owner = HO_NPC;
    h->vel = Vector2Scale(h->vel, 0.5f);
    h->spook = 0;
    a->mount = -1;
    a->pos = find_free((Vector2){a->pos.x, a->pos.y + 6}, 30);
}

// ---------------------------------------------------------------- horses
int horse_spawn(int breed, Vector2 p, int owner) {
    for (int i = 0; i < MAX_HORSE; i++) {
        if (horses[i].on) continue;
        Horse *h = &horses[i];
        memset(h, 0, sizeof *h);
        h->on = true;
        h->breed = (unsigned char)breed;
        h->coat = BREED[breed].coat;
        h->owner = (unsigned char)owner;
        h->saddled = owner != HO_WILD && owner != HO_SALE;
        h->pos = h->home = p;
        h->hp = h->hpMax = BREED[breed].hp;
        h->stam = 100;
        h->face = rand() & 1 ? 1 : -1;
        h->rider = -1;
        h->town = 255;
        h->t = frange(0, 5);
        return i;
    }
    return -1;
}

static void horse_sounds(void) {
    for (int i = 0; i < MAX_HORSE; i++) {
        Horse *h = &horses[i];
        if (!h->on) continue;
        float sp = Vector2Length(h->vel);
        if (sp < 22) continue;
        float vol = h->rider == -2 ? 0.5f : h->rider >= 0 ? 0.55f : 0.45f;
        float g = clampf((sp - 118) / 40.f, 0, 1);
        g = g * g * (3 - 2 * g);
        loop_at(LP_hoof_trot, i, h->pos, vol * (1 - 0.25f * g) * clampf(sp / 60.f, 0.4f, 1), clampf(sp / 110.f, 0.6f, 1.5f));
        if (g > 0) loop_at(LP_hoof_gallop, i, h->pos, vol * g, clampf(sp / 185.f, 0.75f, 1.3f));
    }
}

void horses_update(float dt) {
    horse_sounds();
    for (int i = 0; i < MAX_HORSE; i++) {
        Horse *h = &horses[i];
        if (!h->on) continue;
        if (h->rider == -2) continue;
        if (h->rider >= 0) {
            Actor *a = &act[h->rider];
            if (!a->on || a->mount != i) { h->rider = -1; h->owner = HO_NPC; continue; }
            h->pos = a->pos;
            h->vel = a->vel;
            float sp = Vector2Length(a->vel);
            if (sp > 15) { h->animT += dt * sp * 0.075f; if (fabsf(a->vel.x) > 10) h->face = a->vel.x > 0 ? 1 : -1; }
            continue;
        }
        float dp = vdist(h->pos, P.pos);
        if (i != P.myHorse && dp > 1250 && h->owner != HO_PLAYER) { h->on = false; continue; }
        h->stam = fminf(100, h->stam + dt * 14);
        Vector2 want = {0, 0};
        if (h->callT > 0 && i == P.myHorse) {
            h->callT -= dt;
            Vector2 d;
            if (dp < 26 || P.horse >= 0) h->callT = 0;
            h->callChk -= dt;
            if (h->callT > 0 && h->callChk <= 0) {
                // not getting any closer: it is hung up on something, so bring it round to a spot with a clear run
                if (dp > h->callD - 28 && dp > 60) {
                    for (int k = 0; k < 24; k++) {
                        float ang = k * 0.2618f + gtime, r = k < 12 ? 150 : 110;
                        Vector2 q = {P.pos.x + cosf(ang) * r * 1.5f, P.pos.y + sinf(ang) * r};
                        if (!solid_at(q.x, q.y) && walk_clear(q, (Vector2){q.x + 1, q.y}) && walk_clear(q, P.pos)) { h->pos = q; dp = vdist(q, P.pos); break; }
                    }
                }
                h->callD = dp;
                h->callChk = 1.6f;
            }
            else if (walk_clear_r(h->pos, P.pos, 6.3f) || !flow_dir_r(h->pos, 6.3f, &d)) want = Vector2Scale(Vector2Normalize(Vector2Subtract(P.pos, h->pos)), BREED[h->breed].gallop * 0.9f);
            else want = Vector2Scale(d, BREED[h->breed].gallop * 0.9f);
        } else if (h->spook > 0) {
            h->spook -= dt;
            want = Vector2Scale(Vector2Normalize(Vector2Subtract(h->pos, P.pos)), BREED[h->breed].gallop * 0.8f);
        } else if (h->owner == HO_WILD) {
            h->t -= dt;
            if (dp < 70 && Vector2Length(P.vel) > 90) h->spook = 2.5f;
            if (h->t <= 0) { h->t = frange(2, 6); h->home = (Vector2){h->home.x + frange(-30, 30), h->home.y + frange(-24, 24)}; }
            if (vdist(h->pos, h->home) > 14) want = Vector2Scale(Vector2Normalize(Vector2Subtract(h->home, h->pos)), 34);
        }
        h->vel = Vector2Lerp(h->vel, want, clampf(dt * 5, 0, 1));
        float sp = Vector2Length(h->vel);
        if (sp > 4) {
            Vector2 before = h->pos;
            move_ride(&h->pos, Vector2Scale(h->vel, dt), 6);
            int tx = (int)floorf(h->pos.x / TILE), ty = (int)floorf(h->pos.y / TILE);
            if (bldAt[ty][tx]) h->pos = before;
            h->animT += dt * sp * 0.075f;
            if (fabsf(h->vel.x) > 8) h->face = h->vel.x > 0 ? 1 : -1;
        }
        if (h->hp <= 0) {
            h->on = false;
            if (h->park > 0) { bld[h->park - 1].horseUntil = G.day + 2; h->park = 0; }
            dust_puff(h->pos, 8, 40);
            if (i == P.myHorse) { P.myHorse = -1; ui_msg("Your horse is dead."); }
        }
    }
}

void horse_draw(Horse *h, int ch, bool unused) {
    (void)unused;
    float sp = Vector2Length(h->vel);
    int fr = sp > 20 ? 1 + ((int)h->animT) % 4 : 0;
    int base = HORSESPR[h->coat] + (h->saddled ? 5 : 0) + fr;
    bool flip = h->face < 0;
    float bob = fr == 2 || fr == 3 ? -1 : 0;
    spr(SP_SHADOW + 2, h->pos.x, h->pos.y + 1, false, rgba(255, 255, 255, 80));
    // the rider sits up on the saddle: head and body above the horse's back, one leg down its side
    if (ch >= 0) {
        spr_crop(CHSPR[ch], h->pos.x - h->face * 1, h->pos.y - 13 + bob, flip, 14, WHITE);
        spr_flap(CHSPR[ch], h->pos.x - h->face * 1, h->pos.y - 13 + bob, flip, WHITE, (unsigned)(h - horses) * 2654435761u);
        spr_snow(CHSPR[ch], h->pos.x - h->face * 1, h->pos.y - 13 + bob, flip, h->snow, 255);
    }
    spr(base, h->pos.x, h->pos.y, flip, WHITE);
    spr_snow(base, h->pos.x, h->pos.y, flip, h->snow, 255);
    freight_draw_on(FC_HORSE, (int)(h - horses), h->pos, h->face, -12);
    if (ch >= 0) {
        unsigned lc = ch == CH_PLAYER || ch == CH_PLAYERM ? WEAR[P.wear[WR_OUTFIT]].c[3] : CHLEG[ch];
        Color c = {(unsigned char)(lc >> 16), (unsigned char)(lc >> 8), (unsigned char)lc, 255};
        DrawRectangle((int)(h->pos.x - h->face * 1 - 1 - icam.x), (int)(h->pos.y - 13 + bob - icam.y), 3, 7, rgba(27, 20, 36, 255));
        DrawRectangle((int)(h->pos.x - h->face * 1 - icam.x), (int)(h->pos.y - 13 + bob - icam.y), 2, 6, c);
    }
}

// ---------------------------------------------------------------- vehicles
int veh_spawn(int kind, Vector2 p, int owner) {
    for (int i = 0; i < MAX_VEH; i++) {
        if (veh[i].on) continue;
        Vehicle *v = &veh[i];
        memset(v, 0, sizeof *v);
        v->on = true;
        v->kind = (unsigned char)kind;
        v->owner = (unsigned char)owner;
        v->pos = p;
        v->dir = (Vector2){1, 0};
        v->face = 1;
        v->hp = v->hpMax = VDEF[kind].hp;
        v->driver = -1;
        v->pass = -1;
        v->cargo[0] = v->cargo[1] = -1;
        v->route = -1;
        return i;
    }
    return -1;
}

void veh_damage(Vehicle *v, float d) {
    if (v->dieT > 0 || !v->on) return;
    v->hp -= d;
    if (v->hp <= 0) {
        v->hp = 0;
        v->dieT = 1.6f;
        if (v->driver == -2) { player_exit_veh(); ui_msg("She's gonna blow!"); }
    }
}

void veh_draw(Vehicle *v) {
    bool flip = v->face < 0;
    int fr = ((int)v->animT) & 1;
    spr(SP_SHADOW + (veh_wide(v->kind) ? 4 : 3), v->pos.x, v->pos.y + 1, false, rgba(255, 255, 255, 80));
    if (v->kind == VK_COACH) {
        float hx = v->pos.x + v->face * 30;
        int hf = v->spd > 10 ? 1 + ((int)(v->animT * 0.8f)) % 4 : 0;
        spr(HORSESPR[HC_BAY] + hf, hx, v->pos.y - 2, flip, WHITE);
        spr(HORSESPR[HC_CHEST] + hf, hx + v->face * 3, v->pos.y + 2, flip, WHITE);
    } else if (v->kind == VK_WAGON) {
        // a mule team in the traces
        float hx = v->pos.x + v->face * 31;
        int hf = v->spd > 6 ? 1 + ((int)(v->animT * 0.8f)) % 4 : 0;
        spr(HORSESPR[HC_NAG] + hf, hx, v->pos.y - 2, flip, WHITE);
        spr(HORSESPR[HC_CHEST] + hf, hx + v->face * 3, v->pos.y + 2, flip, WHITE);
    } else if (v->kind == VK_CARRIAGE) {
        // a matched pair of blacks in the traces
        float hx = v->pos.x + v->face * 27;
        int hf = v->spd > 10 ? 1 + ((int)(v->animT * 0.8f)) % 4 : 0;
        spr(HORSESPR[HC_BLACK] + hf, hx, v->pos.y - 2, flip, WHITE);
        spr(HORSESPR[HC_BLACK] + hf, hx + v->face * 3, v->pos.y + 2, flip, WHITE);
    } else if (v->kind == VK_SLED) {
        // three pairs of huskies on the gangline, out in front, each pair a step out of time with the next
        for (int k = 2; k >= 0; k--) {
            int df = v->spd > 10 ? 1 + ((int)(v->animT * 1.1f) + k) % 4 : 0;
            float dx = v->pos.x + v->face * (24 + k * 13);
            DrawLineV((Vector2){dx - v->face * 8 - icam.x, v->pos.y - 4 - icam.y}, (Vector2){dx + v->face * 5 - icam.x, v->pos.y - 4 - icam.y}, rgba(200, 184, 144, 255));
            spr(SP_DOG + df + (k == 1 ? 5 : 0), dx, v->pos.y - 3, flip, WHITE);
            spr(SP_DOG + ((df + 2) % 4 + (df ? 1 : 0)) + (k == 2 ? 5 : 0), dx + v->face * 2, v->pos.y + 1, flip, WHITE);
        }
    }
    int ch = v->driver == -2 ? (P.masked ? CH_PLAYERM : CH_PLAYER) : v->driver >= 0 ? ADEF[act[v->driver].type].ch : -1;
    Color tint = v->dieT > 0 && ((int)(gtime * 14) & 1) ? rgba(255, 140, 120, 255) : WHITE;
    spr(VEHSPR[v->kind] + fr, v->pos.x, v->pos.y, flip, tint);
    spr_snow(VEHSPR[v->kind] + fr, v->pos.x, v->pos.y, flip, v->snow, 255);
    if (v->pass >= 0 && v->kind != VK_WAR && v->kind != VK_COACH && !veh_closed(v->kind)) {
        Actor *pa = &act[v->pass];
        // on the bench behind the driver; on a sled, down in the basket in front of the musher
        bool sled = v->kind == VK_SLED;
        float sx = v->pos.x + (VEHSEAT[v->kind][0] + (sled ? 13 : -9)) * v->face, sy = v->pos.y + VEHSEAT[v->kind][1] + 3 + (sled ? 2 : 0);
        spr_crop(CHSPR[ADEF[pa->type].ch], sx, sy, flip, sled ? 10 : 12, WHITE);
        spr_snow(CHSPR[ADEF[pa->type].ch], sx, sy, flip, v->snow, 255);
        int pw = ADEF[pa->type].wpn;
        if (wpn_is_gun(pw) && (pa->state == AS_FIGHT || pa->state == AS_HUNT)) {
            Vector2 hnd = {sx + cosf(pa->aim) * 4, sy - 13 + sinf(pa->aim) * 3};
            spr_rot(WSPR[WDEF[pw].ws], hnd.x, hnd.y, pa->aim, cosf(pa->aim) < 0, WHITE);
        }
    }
    // the driver sits on the seat in plain view, from the waist up; on a stand-on plow he stands on the plate, all of him
    if (ch >= 0 && v->kind != VK_WAR && !veh_closed(v->kind)) {
        spr_crop(CHSPR[ch], v->pos.x + VEHSEAT[v->kind][0] * v->face, v->pos.y + VEHSEAT[v->kind][1] + 3, flip, v->kind == VK_COACH ? 13 : v->kind == VK_PLOW ? 16 : 12, WHITE);
        spr_snow(CHSPR[ch], v->pos.x + VEHSEAT[v->kind][0] * v->face, v->pos.y + VEHSEAT[v->kind][1] + 3, flip, v->snow, 255);
    }
    if (v->driver == -2 && v->kind != VK_WAR) player_weapon_draw();
    if (v->driver >= 0 && v->kind != VK_WAR && v->kind != VK_COACH) {
        Actor *a = &act[v->driver];
        int wp = ADEF[a->type].wpn;
        if (wpn_is_gun(wp) && (a->state == AS_FIGHT || a->state == AS_HUNT)) {
            Vector2 h = actor_hand(a);
            h.x += VEHSEAT[v->kind][0] * v->face;
            spr_rot(WSPR[WDEF[wp].ws], h.x, h.y, a->aim, cosf(a->aim) < 0, WHITE);
        }
    }
    if (v->kind == VK_WAR && v->driver == -2) {
        Vector2 m = {v->pos.x, v->pos.y - 22};
        spr_rot(WSPR[WS_GATLING], m.x, m.y, P.aim, cosf(P.aim) < 0, WHITE);
    }
    freight_draw_on(FC_VEH, (int)(v - veh), v->pos, v->face, -14);
}

static void coach_update(Vehicle *v, float dt) {
    int r = v->route;
    if (r < 0 || coachPtN[r] < 2) return;
    if (v->t > 0) { v->t -= dt; v->spd = 0; return; }
    if (v->fireCd > 0) { v->fireCd -= dt; v->spd = fmaxf(0, v->spd - 120 * dt); return; }
    int n = coachPtN[r];
    int k = v->wp % (2 * n - 2);
    int idx = k < n ? k : 2 * n - 2 - k;
    Vector2 tgt = coachPt[r][idx];
    float d = vdist(v->pos, tgt);
    if (d < 12) { v->wp++; if (idx == 0 || idx == n - 1) v->t = 14; return; }
    Vector2 dir = Vector2Scale(Vector2Subtract(tgt, v->pos), 1 / d);
    if (train_near(Vector2Add(v->pos, Vector2Scale(dir, 34)), 30) && !train_near(v->pos, 14)) { v->spd = fmaxf(0, v->spd - 160 * dt); return; }   // let the train by
    v->dir = Vector2Normalize(Vector2Lerp(v->dir, dir, clampf(dt * 6, 0, 1)));
    v->spd = fminf(VDEF[VK_COACH].top, v->spd + 60 * dt);
    slide_ride(&v->pos, Vector2Scale(v->dir, v->spd * dt), 6);
    // not getting any nearer (a wagon parked on the road, say): steer straight at the point, and in the end go round
    if (vdist(v->pos, tgt) > d - v->spd * dt * 0.3f) {
        v->stuckT += dt;
        v->dir = dir;
        if (v->stuckT > 5) { v->pos = find_free(Vector2Lerp(v->pos, tgt, fminf(1, 40 / d)), 48); v->stuckT = 0; }
    } else v->stuckT = fmaxf(0, v->stuckT - dt * 0.5f);
    if (fabsf(v->dir.x) > 0.25f) v->face = v->dir.x > 0 ? 1 : -1;
}

void coach_holdup(Vehicle *v) {
    if (v->fireCd > 0 || v->smokeT > 0) return;
    v->fireCd = 60;
    sfx_at(SFX_alarm, v->pos, 0.5f, 1);
    for (int k = 0; k < 2 + (region_tier(v->pos) > 1); k++) {
        int ai = actor_spawn(AT_GUARD, find_free((Vector2){v->pos.x + (k - 1) * 18, v->pos.y + 14}, 40));
        if (ai < 0) continue;
        act[ai].flags |= AF_ANGRY | AF_ESCORT;
        snprintf(act[ai].name, sizeof act[ai].name, "Shotgun messenger");
        actor_alert(&act[ai], P.pos);
    }
    crime(CR_COACH, v->pos);
    ui_msg("The stage is stopped. Deal with the messengers, then loot the strongbox.");
}

void coach_loot(Vehicle *v) {
    int amt = (int)(irange(240, 380) * region_tier(v->pos) * (1 + 0.05f * outlaw_rank_i()));
    cash_burst((Vector2){P.pos.x, P.pos.y + 4}, amt);
    pickup_add(PK_GOLD, (Vector2){P.pos.x + 6, P.pos.y + 6}, 0);
    loot_add(amt);
    v->smokeT = G.day;
    v->fireCd = 5;
    heist_done(1);
    sfx(SFX_chest, 0.6f, 1);
    part_burst((Vector2){v->pos.x, v->pos.y - 8}, 8, 60, 0.4f, 1.5f, rgba(190, 150, 100, 255), PA_DOT);
}

// what a motor, a steam car or the stage sounds like going along
static void veh_sounds(Vehicle *v, int i, float dt) {
    const VehDef *d = &VDEF[v->kind];
    float t = clampf(v->spd / d->top, 0, 1.2f);
    bool running = v->driver != -1 && v->dieT <= 0;
    v->engT = running ? fminf(1, v->engT + dt * 1.1f) : 0;
    if (running && veh_gas(v->kind)) {
        float base = v->kind == VK_SNOWMO ? 1.5f : v->kind == VK_SNOWBUG ? 0.8f : v->kind == VK_PLOW ? 1.2f : v->kind == VK_PLOWTRUCK ? 0.66f : v->kind == VK_RUNABOUT ? 1.1f : v->kind == VK_DUNE ? 1.28f : v->kind == VK_SAND ? 1.16f : v->kind == VK_SPEEDSTER ? 1.22f : v->kind == VK_ARMORED ? 0.72f : v->kind == VK_TOURING ? 0.86f : 0.92f;
        loop_at(LP_eng_gas, i, v->pos, (0.34f + 0.5f * t) * (0.25f + 0.75f * v->engT), base * (0.8f + 0.55f * t) * (0.6f + 0.4f * v->engT));
    } else if (running && (v->kind == VK_BUGGY || v->kind == VK_WAR || v->kind == VK_LANDAU)) {
        float base = v->kind == VK_WAR ? 0.78f : 1.f, m = clampf(v->spd / 25.f, 0, 1);
        loop_at(LP_simmer, i, v->pos, 0.5f * v->engT, base);
        if (m > 0) loop_at(LP_eng_steam, i, v->pos, (0.32f + 0.45f * t) * m * (v->kind == VK_WAR ? 1.25f : 1), base * (0.55f + 0.75f * t));
    } else if (v->kind == VK_SLED && v->spd > 10) {
        // paws pattering on the snow, and the runners hissing
        float k = clampf(v->spd / 80.f, 0.3f, 1);
        loop_at(LP_hoof_trot, 3000 + i, v->pos, 0.32f * k, 1.9f + v->spd / 400.f);
    } else if (veh_horsed(v->kind) && v->spd > 10) {
        float r = fmaxf(0.55f, v->spd / 110.f), k = clampf(v->spd / 60.f, 0.3f, 1);
        loop_at(LP_hoof_trot, 3000 + i, v->pos, 0.6f * k, r);
        loop_at(LP_hoof_trot, 3100 + i, v->pos, 0.5f * k, r * 1.045f);
    }
    if (v->spd > 8) loop_at(LP_wheels, 4000 + i, v->pos, 0.2f * clampf(v->spd / 110.f, 0.2f, 1), 0.75f + 0.6f * clampf(v->spd / 160.f, 0, 1.2f));
}

void vehs_update(float dt) {
    for (int i = 0; i < MAX_VEH; i++) {
        Vehicle *v = &veh[i];
        if (!v->on) continue;
        if (v->pass >= 0) {
            Actor *pa = &act[v->pass];
            if (!pa->on || pa->ride != i || pa->state == AS_DEAD || pa->state == AS_DOWN || pa->state == AS_TIED || pa->state == AS_CARRIED) { if (pa->ride == i) pa->ride = -1; v->pass = -1; }
            else if (v->dieT > 0) passenger_exit(pa);
            else { pa->pos = v->pos; pa->vel = (Vector2){0, 0}; }
        }
        if (v->dieT > 0) {
            v->dieT -= dt;
            v->spd *= 0.96f;
            if (frand() < dt * 30) part_add(PA_SMOKE, (Vector2){v->pos.x + frange(-8, 8), v->pos.y - 12}, (Vector2){frange(-8, 8), -30}, 0.8f, 4, rgba(40, 36, 44, 255));
            if (v->dieT <= 0) {
                v->on = false;
                if (v->park > 0) { bld[v->park - 1].parkUntil = G.day + 2; v->park = 0; }
                explode((Vector2){v->pos.x, v->pos.y - 6}, 56, 90, v->owner == 1);
                if (i == P.myVeh) P.myVeh = -1;
                if (P.veh == i) P.veh = -1;
            }
            continue;
        }
        if (v->owner != 1 && v->kind != VK_COACH && v->driver == -1 && i != P.myVeh && i != P.veh && vdist(v->pos, P.pos) > 1300) {
            if (v->pass >= 0) { act[v->pass].on = false; act[v->pass].ride = -1; v->pass = -1; }
            v->on = false;
            continue;
        }
        if (v->kind == VK_COACH) {
            coach_update(v, dt);
            if (v->smokeT > 0 && G.day - v->smokeT > 1.5f) v->smokeT = 0;
        } else if (v->driver == -1) v->spd = fmaxf(0, v->spd - 140 * dt);
        if (v->driver >= 0 && v->kind != VK_WAR && v->kind != VK_COACH) {
            Actor *a = &act[v->driver];
            if (!a->on || a->drive != i || a->state == AS_DEAD || a->state == AS_DOWN || a->state == AS_TIED || a->state == AS_CARRIED) { v->driver = -1; if (a->drive == i) a->drive = -1; }
            else if ((v->drvT += dt) > 0.15f) v->spd = fmaxf(0, v->spd - 140 * dt);
        }
        if (v->driver >= 0 && v->kind == VK_WAR) {
            Actor *a = &act[v->driver];
            if (!a->on || a->state == AS_DEAD) v->driver = -1;
            else {
                float d = vdist(v->pos, P.pos);
                float want = angle_to(v->pos, P.pos) + (d < 150 ? 1.35f : 0.5f) * (i & 1 ? 1 : -1);
                float cur = atan2f(v->dir.y, v->dir.x);
                cur += clampf(wrap_pi(want - cur), -VDEF[VK_WAR].turn * dt, VDEF[VK_WAR].turn * dt);
                v->dir = (Vector2){cosf(cur), sinf(cur)};
                float top = d < 520 ? VDEF[VK_WAR].top * 0.62f : 0;
                v->spd += clampf(top - v->spd, -80 * dt, 50 * dt);
                Vector2 before = v->pos;
                { int mw = move_wheels(&v->pos, Vector2Scale(v->dir, v->spd * dt), 9, v->spd, VK_WAR); if (mw == 1) { v->spd *= 0.5f; v->dir = vpolar(cur + 1.2f, 1); } else if (mw == 2) v->spd *= 0.9f; }
                if (bldAt[(int)floorf(v->pos.y / TILE)][(int)floorf(v->pos.x / TILE)]) v->pos = before;
                if (fabsf(v->dir.x) > 0.25f) v->face = v->dir.x > 0 ? 1 : -1;
                a->pos = v->pos;
                v->t -= dt;
                if (d < 300 && line_clear((Vector2){v->pos.x, v->pos.y - 20}, (Vector2){P.pos.x, P.pos.y - 6})) {
                    G.bossT = 4;
                    G.bossType = -1;
                    if (v->t < -1.6f) v->t = 2.2f;
                    if (v->t > 0 && v->t < 1.5f) {
                        v->fireCd -= dt;
                        if (v->fireCd <= 0) {
                            v->fireCd = 0.085f;
                            Vector2 m = {v->pos.x, v->pos.y - 22};
                            float ang = angle_to(m, (Vector2){P.pos.x, P.pos.y - 6}) + frange(-0.16f, 0.16f);
                            fire_weapon(WP_GATLING, Vector2Add(m, vpolar(ang, 14)), ang, v->driver, true, 0.5f);
                        }
                    }
                }
                if (d < 16 && v->spd > 50) {
                    damage_player(16, v->pos);
                    Vector2 away = Vector2Normalize(Vector2Subtract(P.pos, v->pos));
                    if (P.horse >= 0) move_circle(&horses[P.horse].pos, Vector2Scale(away, 18), 6);
                    else if (P.veh >= 0) move_circle(&veh[P.veh].pos, Vector2Scale(away, 18), 8);
                    else if (P.train < 0) { P.dodgeT = 0.25f; P.dodgeDir = away; }
                }
            }
        }
        if (P.veh < 0 && P.horse < 0 && !P.dead) {
            float ax = veh_wide(v->kind) ? 18 : 13, ay = 6.5f;
            float dx = P.pos.x - v->pos.x, dy = P.pos.y - (v->pos.y - 1);
            float q = dx * dx / (ax * ax) + dy * dy / (ay * ay);
            if (q < 1) {
                Vector2 nrm = q < 0.0004f ? (Vector2){0, 1} : Vector2Normalize((Vector2){dx / (ax * ax), dy / (ay * ay)});
                move_circle(&P.pos, Vector2Scale(nrm, (1 - sqrtf(q)) * 10 + 0.4f), 4);
            }
        }
        // folks on foot see it coming and step out of its way in good time, well before anybody has to dive
        if (fabsf(v->spd) > 22) {
            Vector2 fw = v->spd >= 0 ? v->dir : Vector2Negate(v->dir);
            float sp0 = fabsf(v->spd), look = 40 + sp0 * 1.35f, half = (veh_wide(v->kind) ? 18 : 13) + 12;
            for (int k = 0; k < MAX_ACT; k++) {
                Actor *a = &act[k];
                if (!a->on || !a->alive || k == v->driver || a->drive >= 0 || a->ride >= 0 || a->mount >= 0 || a->bld >= 0 || a->roped > 0) continue;
                if (a->state != AS_IDLE && a->state != AS_WANDER && a->state != AS_RETURN && a->state != AS_SIT && a->state != AS_FLEE && a->state != AS_COWER) continue;
                if (a->faction == FA_ANIMAL || a->type == AT_VULTURE || actor_hostile(a) || traffic_holds(k)) continue;
                Vector2 rel = Vector2Subtract(a->pos, v->pos);
                float along = rel.x * fw.x + rel.y * fw.y;
                if (along < 2 || along > look) continue;
                float lat = fw.x * rel.y - fw.y * rel.x;
                if (fabsf(lat) > half) continue;
                float side = lat > 1.5f ? 1.f : lat < -1.5f ? -1.f : ((a->seed & 1) ? 1.f : -1.f);
                Vector2 out = {-fw.y * side, fw.x * side};
                float sp = 50 + 80 * (1 - along / look);
                Vector2 before = a->pos;
                move_circle(&a->pos, Vector2Scale(out, sp * dt), 4.3f);
                if (vdist(before, a->pos) < sp * dt * 0.3f) { out = Vector2Negate(out); move_circle(&a->pos, Vector2Scale(out, sp * dt), 4.3f); }
                a->vel = Vector2Scale(out, sp);
                a->animT += dt;
                if (fabsf(out.x) > 0.3f) a->face = out.x > 0 ? 1 : -1;
            }
        }
        if (v->spd > 8) {
            v->animT += dt * v->spd * 0.12f;
            v->smokeT -= dt * (veh_horsed(v->kind) ? 0 : 1);
            if (!veh_horsed(v->kind) && v->smokeT <= 0) {
                bool steam = v->kind == VK_BUGGY || v->kind == VK_WAR || v->kind == VK_LANDAU;
                v->smokeT = steam ? 0.12f : 0.3f;
                // where the stack or the exhaust is on each machine
                float ex = v->kind == VK_PLOW ? -4 : v->kind == VK_PLOWTRUCK ? 16 : v->kind == VK_SNOWMO ? 17 : v->kind == VK_SNOWBUG ? 18 : v->kind == VK_WAR ? 14 : v->kind == VK_DUNE ? 17 : v->kind == VK_SAND ? 19 : v->kind == VK_LANDAU ? -12 : v->kind == VK_TOURING ? 18 : v->kind == VK_SPEEDSTER ? 19 : v->kind == VK_ARMORED ? 20 : 11;
                float ey = v->kind == VK_PLOW ? 19 : v->kind == VK_PLOWTRUCK ? 34 : v->kind == VK_SNOWMO ? 7 : v->kind == VK_SNOWBUG ? 28 : v->kind == VK_BUGGY ? 22 : v->kind == VK_WAR ? 28 : v->kind == VK_DUNE ? 19 : v->kind == VK_SAND ? 11 : v->kind == VK_LANDAU ? 26 : 6;
                Vector2 e = {v->pos.x - v->face * ex, v->pos.y - ey};
                part_add(PA_SMOKE, e, (Vector2){frange(-6, 6), -18}, 0.6f, 2.6f, steam ? rgba(230, 230, 236, 255) : rgba(70, 66, 74, 255));
            }
            if (frand() < dt * v->spd * 0.08f) dust_puff((Vector2){v->pos.x - v->dir.x * 10, v->pos.y}, 1, 16);
            // run folks over
            if (v->spd > 70)
                for (int k = 0; k < MAX_ACT; k++) {
                    Actor *a = &act[k];
                    if (!a->on || k == v->driver || a->drive >= 0 || a->ride >= 0 || a->state == AS_DEAD || a->state == AS_CARRIED || a->mount >= 0 || a->type == AT_VULTURE) continue;
                    if (v->driver >= 0 && act[v->driver].faction == a->faction) continue;   // nobody runs down his own side
                    Vector2 rel = Vector2Subtract(a->pos, v->pos);
                    float rd = Vector2Length(rel);
                    bool foe = actor_hostile(a) || a->faction == FA_ANIMAL;
                    // a bystander still in the way at the last moment dives clear; only a dead-centre hit bowls them over
                    float inPath = fabsf(v->dir.x * rel.y - v->dir.y * rel.x);
                    if (!foe && rd < 30 && rd > 9 && rel.x * v->dir.x + rel.y * v->dir.y > 0 && inPath < (veh_wide(v->kind) ? 18 : 13) + 3 && a->state != AS_DOWN && a->state != AS_TIED) {
                        float side = v->dir.x * rel.y - v->dir.y * rel.x >= 0 ? 1.f : -1.f;
                        a->knock = Vector2Scale((Vector2){-v->dir.y * side, v->dir.x * side}, 150);
                        if (a->barkT <= 0) actor_say(a, "Watch it!");
                        continue;
                    }
                    if (rd > (foe ? 12 : 9)) continue;
                    damage_actor(a, v->spd * (foe ? 0.35f : 0.2f), v->dir, foe, v->driver == -2);
                    a->knock = Vector2Scale(v->dir, 160);
                    v->spd *= 0.85f;
                }
        }
        if (v->hp < v->hpMax * 0.35f && frand() < dt * 8) part_add(PA_SMOKE, (Vector2){v->pos.x + frange(-6, 6), v->pos.y - 14}, (Vector2){frange(-6, 6), -22}, 0.7f, 3, rgba(50, 46, 54, 255));
        veh_sounds(v, i, dt);
    }
}

// ---------------------------------------------------------------- drawing
static void hands_up(Actor *a, float y) {
    spr(SP_HAND, a->pos.x - 7, y, false, WHITE);
    spr(SP_HAND, a->pos.x + 7, y, false, WHITE);
}

void actor_draw(Actor *a) {
    const ActorDef *d = &ADEF[a->type];
    static const Color TINTS[5] = {{255, 255, 255, 255}, {255, 214, 214, 255}, {214, 232, 255, 255}, {232, 255, 214, 255}, {255, 236, 200, 255}};
    Color tint = TINTS[a->tint % 5];
    bool flip = a->face < 0;
    if (d->ch < 0) {
        int k = -d->ch - 1;
        float sp = Vector2Length(a->vel);
        int fr = a->type == AT_VULTURE ? ((int)(a->animT * 3)) % 2 : sp > 8 ? ((int)(a->animT * 9)) % ANN[k] : 0;
        if (a->type == AT_VULTURE) {
            spr(SP_SHADOW, a->pos.x, a->pos.y + 46, false, rgba(255, 255, 255, 50));
            spr(ANSPR[k] + fr, a->pos.x, a->pos.y, flip, WHITE);
            return;
        }
        if (a->state == AS_DEAD) { int g_ = a->skinned ? 120 : 170; spr_rot_piv(ANSPR[k], a->pos.x, a->pos.y - 3, SPR[ANSPR[k]].w / 2.f, SPR[ANSPR[k]].h / 2.f, PI, flip, rgba(g_, a->skinned ? 96 : g_, a->skinned ? 96 : g_, (int)(255 * clampf(a->t / 4, 0, 1)))); return; }
        spr(SP_SHADOW + (a->type == AT_COW || a->type == AT_BISON || a->type == AT_BEAR ? 2 : a->type == AT_SNAKE || a->type == AT_CHICKEN || a->type == AT_RABBIT ? 0 : 1), a->pos.x, a->pos.y + 1, false, rgba(255, 255, 255, 80));
        spr(ANSPR[k] + fr, a->pos.x, a->pos.y, flip, WHITE);
        spr_snow(ANSPR[k] + fr, a->pos.x, a->pos.y, flip, a->snow, 255);
        if (a->flash > 0) spr_solid(ANSPR[k] + fr, a->pos.x, a->pos.y, flip, rgba(255, 255, 255, (int)(220 * a->flash / 0.12f)));
        return;
    }
    int base = CHSPR[d->ch];
    if (a->state == AS_DEAD) {
        spr_rot_piv(base, a->pos.x, a->pos.y - 2, 8, 8, 1.5708f * a->face, false, rgba(170, 165, 170, (int)(255 * clampf(a->t / 4, 0, 1))));
        return;
    }
    if (a->state == AS_TIED || a->state == AS_JAILED) {
        float wig = a->state == AS_TIED ? sinf(gtime * 9 + a->animT) * 0.08f : 0;
        if (a->state == AS_JAILED) { spr(base, a->pos.x, a->pos.y, flip, rgba(210, 210, 220, 255)); return; }
        spr(SP_SHADOW + 1, a->pos.x, a->pos.y + 1, false, rgba(255, 255, 255, 70));
        spr_rot_piv(base, a->pos.x, a->pos.y - 3, 8, 8, 1.5708f * a->face + wig, false, tint);
        for (int k = -1; k <= 1; k += 2) DrawRectangle((int)(a->pos.x + k * 3 - icam.x), (int)(a->pos.y - 7 - icam.y), 1, 7, rgba(200, 168, 104, 255));
        return;
    }
    if (a->mount >= 0) {
        horse_draw(&horses[a->mount], d->ch, false);
        if (actor_hostile(a) && d->wpn < WP_COUNT) {
            Vector2 h = actor_hand(a);
            const WeaponDef *w = &WDEF[d->wpn];
            spr_rot(WSPR[w->ws], h.x, h.y, a->aim, cosf(a->aim) < 0, WHITE);
        }
        return;
    }
    bool moving = Vector2Length(a->vel) > 10;
    int frame = moving ? 2 + ((int)(a->animT * 9)) % 4 : ((int)(gtime * 2 + a->animT)) % 2;
    float y = a->pos.y;
    spr(SP_SHADOW, a->pos.x, a->pos.y + 1, false, rgba(255, 255, 255, 90));
    if (a->state == AS_DOWN) {
        if (a->koed) { spr_rot_piv(base, a->pos.x, a->pos.y - 3, 8, 8, 1.5708f * a->face, false, tint); return; }
        frame = 1; y += 2;
    }
    bool armed = (d->flags & AF_ARMED) && d->wpn < WP_COUNT && (a->state == AS_FIGHT || a->state == AS_HUNT) && a->type != AT_GATLING;
    bool behind = sinf(a->aim) < -0.45f;
    Vector2 h = actor_hand(a);
    float ang = a->aim;
    if (a->reloadT > 0) ang = a->face > 0 ? 0.9f : PI - 0.9f;
    float rc = a->recoil > 0 ? a->recoil * 2 : 0;
    if (armed && behind) spr_rot(WSPR[WDEF[d->wpn].ws], h.x - cosf(ang) * rc, h.y - sinf(ang) * rc, ang, cosf(ang) < 0, WHITE);
    if (a->type == AT_GATLING) {
        spr(PROPDEF[PR_CRATE].spr, a->pos.x - 9, a->pos.y + 3, false, WHITE);
        spr(PROPDEF[PR_CRATE].spr, a->pos.x + 9, a->pos.y + 3, false, WHITE);
    }
    spr(base + frame, a->pos.x, y, flip, tint);
    if (a->state != AS_DOWN) spr_flap(base + frame, a->pos.x, y, flip, tint, a->seed + (unsigned)(a - act) * 7919u);
    spr_snow(base + frame, a->pos.x, y, flip, a->snow, 255);
    if (a->flash > 0) spr_solid(base + frame, a->pos.x, y, flip, rgba(255, 255, 255, (int)(230 * a->flash / 0.12f)));
    if (a->type == AT_GATLING) spr_rot(WSPR[WS_GATLING], a->pos.x, a->pos.y - 7, a->aim, cosf(a->aim) < 0, WHITE);
    if (a->state == AS_COWER || a->state == AS_SURRENDER || a->state == AS_DOWN) hands_up(a, y - 13);
    else if (armed) {
        if (!behind) spr_rot(WSPR[WDEF[d->wpn].ws], h.x - cosf(ang) * rc, h.y - sinf(ang) * rc, ang, cosf(ang) < 0, WHITE);
        spr(SP_HAND, h.x, h.y, false, WHITE);
    } else if (a->type == AT_KNIFER && (a->state == AS_FIGHT || a->state == AS_HUNT)) spr_rot(WSPR[WS_KNIFE], h.x, h.y, a->aim + (a->recoil > 0 ? 0.8f : 0), cosf(a->aim) < 0, WHITE);
    if (a->roped > 0) DrawEllipseLines((int)(a->pos.x - icam.x), (int)(a->pos.y - 6 - icam.y), 7, 3, rgba(200, 168, 104, 255));
}

void actor_overlay(Actor *a) {
    if (a->state == AS_CARRIED || a->type == AT_VULTURE) return;
    int tx = (int)floorf(a->pos.x / TILE), ty = (int)floorf(a->pos.y / TILE);
    if (bldAt[ty][tx] && bld[bldAt[ty][tx] - 1].alpha > 0.5f) return;
    int x = (int)(roundf(a->pos.x) - icam.x), y = (int)(roundf(a->pos.y) - icam.y) - (a->mount >= 0 ? 30 : 20);
    bool target = (a->flags & AF_TARGET) != 0;
    if (a->state == AS_DEAD) return;
    if (taxi_hailer() == (int)(a - act)) {
        float bob = sinf(gtime * 5) * 1.5f;
        text_sh("$", x - 2, y - 14 + bob, 10, rgba(140, 240, 140, 255));
    }
    if (target) {
        const char *nm = a->name[0] ? a->name : ADEF[a->type].name;
        int w = text_w(nm, 10);
        text_sh(nm, x - w / 2, y - 12, 10, a->state == AS_DOWN || a->state == AS_TIED ? rgba(160, 255, 160, 255) : rgba(255, 214, 90, 255));
    }
    bool host = actor_hostile(a);
    if ((host || a->state == AS_DOWN) && (a->hp < a->hpMax || target) && a->hp > 0) {
        int w = target ? 26 : 14;
        DrawRectangle(x - w / 2 - 1, y - 1, w + 2, 4, rgba(20, 12, 28, 255));
        DrawRectangle(x - w / 2, y, (int)(w * clampf(a->hp / a->hpMax, 0, 1)), 2, a->faction == FA_LAW ? rgba(110, 160, 255, 255) : rgba(230, 60, 70, 255));
    }
    if (a->state == AS_FIGHT && a->reactT > 0 && a->sees) spr(SP_BANG + (a->faction == FA_LAW ? 0 : 1), a->pos.x, a->pos.y - (a->mount >= 0 ? 32 : 22), false, WHITE);
    else if (a->state == AS_HUNT && !a->sees) spr(SP_BANG + 2, a->pos.x, a->pos.y - 22, false, WHITE);
    if (a->state == AS_DOWN && !a->koed) spr(SP_BANG + 4, a->pos.x, a->pos.y - 24 + sinf(gtime * 6) * 1.5f, false, WHITE);
    if (a->abT2 > 0 && (a->type == AT_SHARP || a->type == AT_PREACHER) && a->sees) {
        Vector2 h = actor_hand(a);
        float len = ray_wall(h, a->aim, 320);
        Vector2 e = Vector2Add(h, vpolar(a->aim, len));
        float k = clampf(1 - a->abT2 / 1.0f, 0, 1);
        DrawLineV((Vector2){h.x - icam.x, h.y - icam.y}, (Vector2){e.x - icam.x, e.y - icam.y}, rgba(255, 60, 60, (int)(60 + 180 * k)));
    }
    if (a->barkT > 0 && a->bark[0]) {
        // long lines go onto two or three rows, and the box stays on the screen
        int w = 0, maxw = (int)fminf(170, VW - 12);
        int h = text_wrap_ex(a->bark, 0, 0, maxw, 10, WHITE, false, &w, false);
        float al = fminf(1, a->barkT * 2);
        float bx = clampf(x - w / 2.f, 4, VW - w - 4), by = y - 1 - h - (target ? 11 : 0);
        if (by < 2) by = 2;
        DrawRectangle((int)bx - 2, (int)by - 1, w + 4, h + 1, rgba(20, 14, 30, (int)(170 * al)));
        text_wrap_ex(a->bark, bx + w / 2.f, by, maxw, 10, rgba(240, 232, 214, (int)(255 * al)), true, NULL, true);
    }
}

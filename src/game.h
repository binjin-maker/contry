#pragma once
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "assets_gen.h"

#define GAME_VERSION "1.16.5"
#define DEV_CODE "232359"
#define GAME_NAME "Drygulch"
#define TILE 16
#define NAV_MAX 20
// The territory: the West (where it all started, 896 x 640) sits in the south-east corner. The Back Country lies
// beyond the mountains to its west, Runner's Canyon runs north through the mountain wall above it, and the North
// is on the far side of the wall. WX/WY put a spot given in the West's own terms on the big map.
#define WEST_X 448
#define WEST_Y 1920
#define WEST_W 896
#define WEST_H 640
#define MAP_W (WEST_X + WEST_W)
#define MAP_H (WEST_Y + WEST_H)
#define WX(v) (WEST_X + (v))
#define WY(v) (WEST_Y + (v))
#define BAND_Y 640          // the mountain wall and Runner's Canyon: rows BAND_Y .. WEST_Y - 1
#define NORTH_H 640         // the North: rows 0 .. NORTH_H - 1, columns WEST_X .. MAP_W - 1
#define BACK_W WEST_X       // the Back Country: columns 0 .. BACK_W - 1, beside the West
#define WORLD_W (MAP_W * TILE)
#define WORLD_H (MAP_H * TILE)
// The West was first laid out at 560 x 400; everything placed by hand was spread out by 1.6 from there.
#define WSC(v) ((int)((v) * 1.6f + 0.5f))
#define RAIL_Y WY(173)
// where the towns stand (the railroad and the roads are laid to them)
#define TX_GULCH WX(WSC(118))
#define TY_GULCH WY(WSC(214))
#define TX_COPPER WX(WSC(300))
#define TY_COPPER (RAIL_Y - 20)
#define TX_LAZARO WX(WSC(318))
#define TY_LAZARO WY(WSC(312))
#define TX_PERDITION WX(WSC(478))
#define TY_PERDITION WY(WSC(226))
#define TX_FORT WX(WSC(150))
#define TY_FORT WY(WSC(64))
#define TX_HOLE WX(WSC(358))
#define TY_HOLE WY(WSC(141))
#define TX_CALAVERA WX(WSC(150))
#define TY_CALAVERA WY(WSC(352))
#define TX_WHISTLE WX(WSC(404))
#define MAX_ACT 240
#define MAX_HORSE 72
#define MAX_VEH 40
#define MAX_BUL 500
#define MAX_PART 2000
#define MAX_PICK 260
#define MAX_DMG 80
#define MAX_BLD 400
#define MAX_SPAWN 2400
#define MAX_POI 128
#define BOARD_N 4   // posters on a town's board
// 1.16.0: two countries. Meerwood's towns keep their numbers; Overland Country's come after them. Only one country's
// world is in memory at a time, so a loop over "the towns" means the towns of the country you're in: TOWN_LO..TOWN_HI.
#define NTOWN_MW 18
#define NTOWN_OV 13
#define NTOWN (NTOWN_MW + NTOWN_OV)
#define NTOWN_OLD 14   // the towns before 1.15.0: their bounty slots keep their numbers in old saves
#define NCHAIN 2        // the contract chains: the Grand Canyon's (Vermilion) and the dunes' (Mirage)
#define MAX_BOUNTY_MW (1 + BOARD_N * NTOWN_MW + NCHAIN)
#define MAX_BOUNTY (MAX_BOUNTY_MW + BOARD_N * NTOWN_OV + 1)
#define CSLOT(c) (1 + BOARD_N * NTOWN_MW + (c))   // a contract's own slot
#define OSLOT (MAX_BOUNTY - 1)                    // Overland's story bounty
#define MAX_RP 4000
#define MAX_CP 420
extern int worldCountry;   // the country the world in memory was made for: 0 Meerwood, 1 Overland
#define TOWN_LO (worldCountry ? NTOWN_MW : 0)
#define TOWN_HI (worldCountry ? NTOWN : NTOWN_MW)
static inline int town_country(int t) { return t >= NTOWN_MW && t < NTOWN; }
static inline int bslot(int t, int k) {
    if (t >= NTOWN_MW) return MAX_BOUNTY_MW + (t - NTOWN_MW) * BOARD_N + k;
    // the first three posters of the old towns keep their old numbers in saves, then their fourth, then the new towns'
    if (t >= NTOWN_OLD) return 1 + BOARD_N * NTOWN_OLD + (t - NTOWN_OLD) * BOARD_N + k;
    return k < 3 ? 1 + t * 3 + k : 1 + 3 * NTOWN_OLD + t * (BOARD_N - 3) + (k - 3);
}
#define NREG 34
#define NCHAPTER 12
#define CRANE_DONE 7   // the chapter you're on once Crane is finished: the North's story starts here
#define NHEIST 6

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float frand(void) { return (float)rand() / (float)RAND_MAX; }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline int irange(int a, int b) { return a + rand() % (b - a + 1); }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline float angle_to(Vector2 a, Vector2 b) { return atan2f(b.y - a.y, b.x - a.x); }
static inline Vector2 vpolar(float ang, float len) { return (Vector2){cosf(ang) * len, sinf(ang) * len}; }
static inline float vdist(Vector2 a, Vector2 b) { return hypotf(a.x - b.x, a.y - b.y); }
static inline Color rgba(int r, int g, int b, int a) { return (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a}; }
static inline Color cfade(Color c, float a) { c.a = (unsigned char)clampf(c.a * a, 0, 255); return c; }
static inline Vector2 v2(float x, float y) { return (Vector2){x, y}; }
static inline Vector2 tcenter(int tx, int ty) { return (Vector2){tx * TILE + 8.f, ty * TILE + 8.f}; }
static inline float wrap_pi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }

enum { T_SAND, T_DUNE, T_HARD, T_SALT, T_ROCK, T_SCRUB, T_DIRT, T_ROAD, T_WATER, T_WOOD, T_BOARD, T_STONE, T_TILE, T_GRASS, T_PINE, T_CAVE, T_GRAVEL, T_SNOW, T_DEEP, T_ICE, T_PACKED, T_GRANITE, T_COUNT };
enum { W_NONE, W_CLIFF, W_WOOD, W_ADOBE, W_STONE, W_LOG };
enum { TF_RAIL = 1, TF_TOWN = 2, TF_INSIDE = 4, TF_ROAD = 8, TF_KEEP = 16, TF_DOOR = 32, TF_WINDOW = 64 };
enum { ST_TITLE, ST_PLAY, ST_DEAD, ST_END, ST_LOAD };
enum { PA_DOT, PA_SPARK, PA_SMOKE, PA_RING, PA_FLASH, PA_SQUARE, PA_EMBER, PA_SHARD, PA_DUST };
enum { FA_CIV, FA_LAW, FA_OUTLAW, FA_ANIMAL };
enum { TN_GULCH, TN_COPPER, TN_LAZARO, TN_PERDITION, TN_FORT, TN_HOLE, TN_CALAVERA, TN_RUNNERS, TN_BONANZA, TN_ELK, TN_TIMBER, TN_HELLGATE, TN_RIMROCK, TN_COLDWATER,
       TN_VERMILION, TN_HAVASU, TN_KAIBAB, TN_MIRAGE,   // 1.15.0: the Grand Canyon's three towns and the dunes' one
       TN_TAMARACK, TN_KETTLE, TN_IRONWOOD, TN_WHITECAP, TN_BLACKICE, TN_ERMINE, TN_NORTHSTAR,   // 1.16.0: Overland Country
       TN_SNOWSHOE, TN_HOARFROST, TN_CARIBOU, TN_LASTCHANCE, TN_COLDFOOT, TN_PTARMIGAN };
#define NWEST_TOWN 7
enum { Z_WEST, Z_BACK, Z_BAND, Z_NORTH, Z_WILD, Z_DUNES, Z_GREEN, Z_TAIGA, Z_SNOW, Z_ICE };   // Z_WILD is the Grand Canyon; Z_GREEN.. are Overland's
#define Z_GRAND Z_WILD
#define DUNE_X0 1050        // the dune country east of Runner's Canyon
#define DUNE_Y0 1280
#define DUNE_Y1 1900
float grand_river_x(float y);
int zone_of(int x, int y);
int zone_land(int x, int y);   // 1.15.2: whose land it is, by the swung borders
#define outlaw_town(t) ((t) >= 0 && (t) < NTOWN && towns[t].lawless)
int ov_zone(int x, int y);
float ov_snow(int x, int y);   // Overland: how deep in the winter a spot is, 0 (green valley) .. 1 (the icefields)
Vector2 tunnel_exit(int country);   // where you come out after the tunnel, in that country
bool tunnel_at(Vector2 p);          // in the dark of the portal
Vector2 tunnel_mouth_pos(void);
void country_cross(void);
int save_peek_country(void);
bool bounty_here(int i);
// weather.c
void weather_reset(void);
void weather_update(float dt);
void weather_draw(float light);
bool weather_snow(void);
float weather_amount(void);
float weather_storm(void);
float weather_vis(void);
float weather_ai_sight(void);
float weather_overcast(void);
float weather_wind(void);
void spr_flap(int id, float x, float y, bool flip, Color tint, unsigned seed);
void spr_snow(int id, float x, float y, bool flip, float amt, int bright);
void part_fall(Vector2 p, Vector2 v, float life, float size, Color c);
void snow_update(float dt);
void weather_north(int on);
int upd_state(void);
const char *upd_remote(void);
float upd_progress(void);
void upd_bytes(double *got, double *total, double *rate);
void upd_fake(float f);
void ui_update_bar(float x, float y, float w, bool box);
float snow_coat(int tx, int ty);
const char *weather_name(void);
void weather_force(int k);
float canyon_cx(float y);
extern int caravanRP0, caravanRP1;
#define MAX_CROUTE 900
extern Vector2 carRoute[2][MAX_CROUTE];
extern int carRouteN[2];
void caravans_init(void);
// the roads, as runs of road points, for the traffic to drive
#define MAX_SEG 160
#define MAX_ROADPT 6000
typedef struct { short a, b, ca, cb; unsigned char gravel; } RoadSeg;   // gravel: a motor road, no walkers, carriages or caravans   // a..b: raw road points; ca..cb: the cleaned, drivable route in roadPts
extern Vector2 roadPts[MAX_ROADPT];
extern int nRoadPts;
extern RoadSeg roadSeg[MAX_SEG];
extern int nRoadSeg;
bool traffic_holds(int ai);
void traffic_reset(void);
// fares: somebody waves you down for a ride in a motor or a carriage with a spare seat
void taxi_reset(void);
void taxi_update(float dt);
int taxi_hailer(void);
int taxi_rider(void);
bool taxi_prompt(char *buf, int n);
void taxi_board(void);
bool taxi_objective(char *buf, int n, Vector2 *pos);
void taxi_debug(void);
void taxi_force(void);
bool taxi_holds(int ai);
// freight.c
enum { FC_GROUND, FC_HANDS, FC_VEH, FC_HORSE, FC_CART };
void freight_reset(void);
bool freight_active(void);
bool freight_carrying(void);
void freight_fail(const char *why);
void freight_jolt(void);
int freight_offers(int town, int *dest, int *n, int *goods, int *pay, int max);
const char *freight_goods_name(int g);
bool freight_accept(int town, int dest, int n, int goods, int pay, Vector2 at);
void freight_abandon(void);
bool freight_prompt(char *buf, int n);
void freight_use(void);
void freight_update(float dt);
bool freight_objective(char *buf, int n, Vector2 *pos);
void freight_queue(void);
void freight_draw_ground(int i);
void freight_draw_on(int where, int idx, Vector2 p, int face, float bed);
void freight_draw_held(void);
void freight_debug(void);
// mapline.c
void mapline_reset(void);
void mapline_input(Vector2 mouseT, bool inside, float bs);
bool mapline_busy(void);
int mapline_hover(void);
void mapline_map(float ox, float oy, float s, float thick);
void mapline_world(void);
void mapline_save(FILE *f);
void mapline_load(const char *key, const char *v);
void mapline_tidy(void);
int mapline_count(void);
void freight_test_tp(int i);
bool taxi_can_offer(int ai);
int taxi_offer_dest(int ai);
int taxi_offer_price(int ai, int dest);
void taxi_offer_accept(int ai, int dest);
void traffic_noise(Vector2 p, float r);
void traffic_update(float dt);
void traffic_debug(void);
void caravans_update(float dt);
bool caravan_holds(int ai);
void caravan_noise(Vector2 p, float r);
bool caravan_master(int ai);
int caravan_wagon_near(Vector2 p);
void caravan_loot(int vi);
void caravans_map(float mx, float my, float sc);
void caravans_debug(int tp);
int talk_actor(void);
bool ui_caravan_open(void);

// actor types
enum {
    AT_MAN1, AT_MAN2, AT_MAN3, AT_MAN4, AT_MAN5, AT_MINER, AT_RICH, AT_WOMAN1, AT_WOMAN2, AT_WOMAN3, AT_WOMAN4, AT_VAQUERO, AT_SENORA,
    AT_SHOPKEEP, AT_BARTENDER, AT_DOC, AT_BANKER, AT_SMITH, AT_GUNSMITH, AT_FENCE, AT_CLERK,
    AT_SHERIFF, AT_DEPUTY, AT_MARSHAL, AT_GUARD, AT_SOLDIER,
    AT_BANDIT, AT_RIFLEMAN, AT_SHOTGUNNER, AT_BRUTE, AT_KNIFER, AT_DYNAMITER, AT_SHARP, AT_BHUNTER, AT_GATLING,
    AT_PETE, AT_DOLORES, AT_MADDOG, AT_PREACHER, AT_IKE, AT_ROSA, AT_CRANE,
    AT_SNAKE, AT_COYOTE, AT_COUGAR, AT_WOLF, AT_COW, AT_CHICKEN, AT_VULTURE,
    AT_RABBIT, AT_PRONGHORN, AT_BOAR, AT_BISON, AT_BEAR,
    AT_TAILOR, AT_ARMORER,
    AT_SAL, AT_LANTERN, AT_CORLISS, AT_HOLLISTER, AT_ASHBY, AT_COUNT
};
enum { AF_KEEPER = 1, AF_ARMED = 2, AF_BOSS = 4, AF_TARGET = 8, AF_PURSUER = 16, AF_ANGRY = 32, AF_ROBBED = 64, AF_STATIC = 128,
       AF_HEAVY = 256, AF_NOFLEE = 512, AF_AMBUSH = 1024, AF_TRAVELER = 2048, AF_NOLOOT = 4096, AF_ESCORT = 8192, AF_STORY = 16384, AF_CONVOY = 32768,
       AF_RAIDER = 65536, AF_CHASER = 131072, AF_GOLDESC = 262144 };   // 1.15.0: after the gold train; has decided whether to fetch a horse; 1.15.2: rides with it
// ai states
enum { AS_IDLE, AS_WANDER, AS_FLEE, AS_COWER, AS_FIGHT, AS_HUNT, AS_SURRENDER, AS_DOWN, AS_TIED, AS_CARRIED, AS_DEAD, AS_SIT, AS_RETURN, AS_JAILED, AS_RIDE };
// roles of keepers (what E does)
enum { RO_NONE, RO_STORE, RO_GUNS, RO_SALOON, RO_DOC, RO_BANK, RO_STABLE, RO_SHERIFF, RO_STAGE, RO_GARAGE, RO_FENCE, RO_HOTEL, RO_STATION, RO_TAILOR, RO_ARMOR };
// weapons
enum { WC_PISTOL, WC_RIFLE, WC_SHOTGUN, WC_THROW, WC_LASSO, WC_GATLING };
enum { AM_PISTOL, AM_RIFLE, AM_SHELL, AM_BOOM, AM_NONE };
enum {
    WP_RUSTY, WP_CATTLEMAN, WP_SCHOFIELD, WP_PEACEMAKER, WP_MAUSER, WP_GOLDEN, WP_SAWED,
    WP_VARMINT, WP_REPEATER, WP_BOLT, WP_BUFFALO, WP_LONGTOM, WP_DOUBLE, WP_PUMP,
    WP_KNIFE, WP_DYNAMITE, WP_LASSO, WP_GATLING,
    // 1.2.0 - appended so that weapon numbers in old saves keep their meaning
    WP_DERRINGER, WP_PEPPERBOX, WP_NAVY, WP_VOLCANIC, WP_DRAGOON, WP_MARESLEG, WP_LEMAT, WP_HANDCANNON, WP_TWIN, WP_LUGER,
    WP_SQUIRREL, WP_TRAPDOOR, WP_CARBINE, WP_HENRY, WP_SHARPS, WP_EVANS, WP_AUTOLOADER, WP_ELEPHANT, WP_MG,
    WP_BLUNDERBUSS, WP_LEVERSG, WP_GOOSE, WP_HUMPBACK,
    WP_WEASEL, WP_TORMENTA, WP_HOWLER, WP_GOODWORD, WP_SWEEPER, WP_GEMELAS, WP_COLONEL,
    // 1.7.0 - the full-auto guns
    WP_GATPISTOL, WP_SCHNELL, WP_BERGMANN, WP_TYPEWRITER, WP_PEROSA, WP_GARDNER, WP_MADSEN, WP_LEWIS, WP_MAXIM, WP_CAMEL, WP_DRUMSG,
    WP_BRIMSTONE,
    // 1.11.0
    WP_MINIGUN, WP_PIPEREV, WP_PIPERIFLE,
    WP_OFFICER, WP_M95, WP_EXPRESSRIF, WP_TRENCH, WP_HUNTER, WP_KENTUCKY, WP_PUNT, WP_CROSSBOW, WP_DUCKFOOT, WP_HOWDAH,
    WP_SIDEWINDER, WP_LAMPLIGHTER, WP_CORLISS, WP_HAMMER, WP_BARON,
    // 1.15.0: carried by the canyon's and the dunes' contract men
    WP_DUTCHMAN, WP_HUSH, WP_CONDOR, WP_VIPER, WP_MIRAGE,
    // 1.15.2: the law's own submachine gun, and the North's silver-and-gold rifle
    WP_THOMPSON, WP_DEGREASER,
    // 1.16.0: Overland's own, sold only up there
    WP_FROSTBITE, WP_KLONDIKE, WP_WHITEOUT, WP_MUSHER, WP_TRAPPER, WP_AVALANCHE, WP_AURORA, WP_POLARBEAR,
    WP_COUNT
};
// WF_PIERCE: carries on through a body it drops. WF_PUNCH: goes through bodies regardless. WF_DUAL: one in each hand.
// WF_HEAVY: slows you while it is out. WF_UNIQUE: taken off a bounty, never sold. WF_CRANK: barrels spin up while the trigger is held.
// WF_BOOM: every round bursts where it lands. WF_JAM: cheap work, now and then it jams. WF_QUIET: hardly a sound.
// WF_LAWFUL: every gunsmith in a town with law sells it, and no outlaw town does. WF_NORTHONLY: only the North's own towns.
enum { WF_PIERCE = 1, WF_PUNCH = 2, WF_DUAL = 4, WF_HEAVY = 8, WF_UNIQUE = 16, WF_CRANK = 32, WF_BOOM = 64, WF_JAM = 128, WF_QUIET = 256, WF_LAWFUL = 512, WF_NORTHONLY = 1024, WF_OVERLAND = 2048 };   // WF_OVERLAND: only Overland's gunsmiths
enum { ST_G = 1, ST_C = 2, ST_L = 4, ST_P = 8, ST_F = 16, ST_N = 32, ST_X = 64, ST_B = 128, ST_ALL = 15 };   // which towns stock it (N: the North, X: Hellgate, B: the Back Country)
typedef struct {
    const char *name, *desc;
    unsigned char cls, ammo, mag, pellets, tier, ws, sfx, slot;
    short dmg, price;
    float rate, reload, spread, range, speed;
    unsigned short flags;
    unsigned char stock;
} WeaponDef;
static inline bool wpn_is_gun(int w);
extern const WeaponDef WDEF[WP_COUNT];
static inline bool wpn_is_gun(int w) { return w >= 0 && w < WP_COUNT && WDEF[w].cls <= WC_SHOTGUN; }
void give_gun(int w, bool equip);
extern const short STORY_GUN[];
extern const short GUN_ORDER[];
extern const int GUN_ORDER_N;

typedef struct {
    const char *name;
    short ch, hp;
    float speed;
    unsigned char faction, wpn, tier;
    float react, aimErr, range;
    unsigned flags;
    short cash;
} ActorDef;
extern const ActorDef ADEF[AT_COUNT];

// items.c: what you carry
typedef struct { const char *name, *desc; short value; unsigned char stack, kind, heal; } ItemDef;
enum { IKD_GAME, IKD_ORE, IKD_WOOD, IKD_FOOD, IKD_TOOL };
#define MAX_INV 14
typedef struct { unsigned char item, n; } InvSlot;

typedef struct {
    bool on;
    short type, spawn, mount, bounty, bld, town;
    unsigned char faction, state, role, tier;
    unsigned flags;
    Vector2 pos, vel, home, tgt, knock, lastSeen;
    float hp, hpMax, t, stT, fireCd, reactT, animT, flash, aim, recoil, reloadT, strafeT, barkT, stun, burn, seeT, abT, abT2, speedMul, roped;
    int face, mag, cash, strafeDir, phase, tint;
    bool sees, koed, alive;
    bool introd, rallied;
    short foe1;     // a lawman's outlaw or an outlaw's lawman to shoot at, +1 (0: none)
    short drive;    // the motor this one is driving (-1: on foot or horseback)
    short ride;     // the motor this one rides in beside the driver (-1: none)
    float convT;    // a convoy man: how long he's been circling
    float foeT;
    float lookT, lookA;   // searching: standing and looking about
    Vector2 searched;     // the last-seen spot already reached
    signed char avoidSide;
    float avoidT;
    // getting about town: a planned route, the errand in hand, and who this person is
    unsigned char pathN, pathI, pathState, told;
    short pathX[NAV_MAX], pathY[NAV_MAX];
    Vector2 pathDst;
    float pathT, lingerT, giftDay, favorDay;
    short house, spot;
    unsigned seed;
    unsigned char hitBy, skinned, wild;   // what last hit it (1 ball, 2 buckshot, 3 blast), carcass already skinned, came with the wild herds
    char name[28];
    char bark[100];
    short chaseH;   // the horse an outlaw is running to, +1
    float extT;     // being walked somewhere from outside (a fare going to your motor, a lawman coming over): the idle AI leaves them be
    float snow;     // 1.16.0: how much snow has settled on them (0..1)
} Actor;

typedef struct {
    bool on;
    unsigned char coat, breed, owner, saddled;
    Vector2 pos, vel, home;
    float hp, hpMax, stam, animT, t, spook, callT, callD, callChk;
    int face, rider;
    short town, park;   // park: the building it's tied up outside (+1), 0 none
    float snow;
} Horse;
enum { HO_WILD, HO_PLAYER, HO_TOWN, HO_NPC, HO_SALE };
typedef struct { const char *name, *desc; unsigned char coat; short price; float speed, gallop, stam, hp; unsigned char tier; } BreedDef;
#define NBREED 8
extern const BreedDef BREED[NBREED];

typedef struct {
    bool on;
    unsigned char kind, owner;
    Vector2 pos, dir;
    float spd, hp, hpMax, animT, t, smokeT, fireCd, dieT, engT, stuckT, drvT;
    Vector2 vel;     // 1.16.0: where it's actually going, which on ice isn't always where it's pointed
    float bogT;      // stuck in a drift
    float snow;      // settled on it while it stood
    float plowLoad, plowSpill;   // 1.16.5: the snow riding on a plow's blade, and what's spilling off its ends
    unsigned char plowSide;
    short park;   // the building it's parked outside (+1), 0 none
    short pass;   // who rides beside the driver (-1: nobody)
    int face, driver, route, wp;
    short cargo[2];
} Vehicle;
typedef struct { const char *name, *desc; short price; float top, accel, turn, hp, off; } VehDef;
extern const VehDef VDEF[VK_COUNT];
bool veh_horsed(int kind);
bool veh_closed(int kind);
bool veh_snowkind(int kind);
float veh_ground(int kind, Vector2 p);
// plow.c: the plows, the drifts they push, and the motor works' road jobs
extern unsigned char *drift;
bool veh_plow(int kind);
void plow_reset(void);
float plow_blade(Vehicle *v, float dt);
float plow_strain(const Vehicle *v);
bool plow_active(void);
int plow_offers(int town, int *toward, int *pay, int *yards, int max);
bool plow_accept(int town, int slot);
void plow_abandon(void);
void plow_update(float dt);
bool plow_objective(char *buf, int n, Vector2 *pos);
void plow_draw_drifts(int tx0, int ty0, int tx1, int ty1);
void plow_debug(void);
void plow_autodrive(void);
void plow_test_tp(void);
float veh_grip(int kind, Vector2 p);

typedef struct {
    bool on, enemy, hitscan;
    short owner, wpn, kind;
    Vector2 pos, vel, start;
    float dmg, life, z, vz, range, fuse, spin, ang;
    unsigned char faction, lethal;
    short lastHit;
} Bullet;
enum { BU_BULLET, BU_DYNAMITE, BU_KNIFE, BU_SHELL };

typedef struct {
    bool on;
    int kind, val;
    Vector2 pos, vel;
    float t, z, vz;
} Pickup;

typedef struct {
    Vector2 pos, vel;
    float life, maxLife, size, rot, vr, drag, grav;
    Color col;
    int kind;
} Particle;

typedef struct {
    Vector2 pos;
    float t;
    int val;
    Color col;
    bool crit;
    char txt[36];
} DmgNum;

typedef struct {
    short x, y;
    unsigned char kind, w, h, town, tint, role;
    float alpha;
    short doorX, keeper;
    float robbedDay, alarmT;
    bool vaultOpen;
    float horseUntil, parkUntil;   // a stolen or dead horse, a stolen or wrecked motor: not replaced till then
} Building;

typedef struct {
    const char *name;
    short x, y, r;
    unsigned char tier, lawless;
    bool found;
    short sheriff, bank, jailX, jailY, docX, docY, stableX, stableY;
    float alarmT;
} Town;

enum { PO_CAMP, PO_BIGCAMP, PO_RANCH, PO_GHOST, PO_MISSION, PO_DEPOT, PO_MINE, PO_SALT, PO_OASIS, PO_ROOST, PO_REST, PO_HORSES, PO_CAVE, PO_HIDEOUT, PO_RUINS, PO_LOOKOUT };
typedef struct {
    const char *name;
    short x, y;
    unsigned char kind, tier, story;
    bool found;
    float clearedDay;
    short tx, ty;
} Poi;

typedef struct {
    short type, tx, ty, bld, actor;
    unsigned char town, poi, role, flags, mounted;
    float deadUntil;
    short bounty;
} Spawn;
enum { SF_WANDER = 1, SF_INSIDE = 2, SF_GANG = 4, SF_TEMP = 8, SF_SIT = 16 };

enum { BS_NONE, BS_POSTED, BS_ACTIVE, BS_ALIVE, BS_DEAD, BS_DONE };
typedef struct {
    unsigned char state, tier, town, poi, story, sprType;
    short reward, actor, spawn0, spawnN;
    char name[28];
    const char *crime;
    float postedDay;
    bool hide;   // unchecked in the journal: no line at the bottom of the screen, no marker on the maps
} Bounty;

// wardrobe.c
enum { WR_HAT, WR_OUTFIT, WR_MASK, WR_FACE, WR_COUNT };
enum { MK_BANDANA, MK_SKULL, MK_SACK, MK_GAS, MK_SCARF };
enum { FK_NONE, FK_STACHE, FK_BEARD, FK_PATCH, FK_CIGAR, FK_GOGGLES };
enum { AL_NONE, AL_LEATHER, AL_BISON, AL_STEEL, AL_BOILER, AL_MOOSE, AL_WHALE, AL_WOLF, AL_ICE };
#define WEAR_COUNT 48
#define WEAR_OV0 34      // 1.16.0: from here on the wear is Overland's, sold only by its tailors
#define ARMOR_COUNT 10
#define ARMOR_OV0 6      // and the armor likewise
typedef struct { const char *name, *desc; short price; unsigned char slot, stock, a; unsigned c[6]; } WearDef;
typedef struct { const char *name, *desc; short price, hp; unsigned char look, stock; float slow; } ArmorDef;
extern const WearDef WEAR[WEAR_COUNT];
extern const unsigned char WEAR_DEFAULT[WR_COUNT];
extern const char *const WEAR_SLOT[WR_COUNT];
extern const ArmorDef ARMORS[ARMOR_COUNT];

typedef struct {
    Vector2 pos, vel;
    float aim;
    int face;
    float hp, hpMax, eye, eyeMax, stam;
    int money;
    int wcur, wlast, slot[3];
    bool owned[WP_COUNT];
    int dualSide;
    InvSlot inv[MAX_INV];
    bool satchel, backpack;
    int mag[WP_COUNT], ammo[AM_NONE], knives, dynamite, tonics, gold;
    float fireCd, reloadT, recoil, meleeT, meleeAng; float lmbBuf;
    int horse, myHorse, veh, myVeh, carry;
    short train, tcar;
    float tlx, tly;
    float spinPh;
    float invT, hurtFlash, dodgeT, walkT, stepT, deadT, whistleT, holdupT, useT, regenT, lassoT, tieT, exposeT;
    float bal, balPush, balT;
    float useNeed;
    Vector2 dodgeDir, lassoPos;
    bool dead, masked, deadeye, sprint, inside, lassoOut;
    int lassoHit, hpUp, eyeUp, holdupTgt, curBld, tieTgt;
    int sightUp, lampUp, viewLvl;   // field glasses / telescope, lantern upgrades, and which view is on (Z)
    Vector2 camp;
    bool campOn;
    unsigned char wear[WR_COUNT], armor;
    float armorHp, armorFlash;
    unsigned long long ownWear;
    float spin, gheat, gfireT;   // crank guns' barrels; the War Wagon Gatling's heat
    bool gover, holster;
    float snow;
} Player;

// trailer.c
#define TR_KINDS 2
#define TR_CAP 4
#define TR_SLOTS 16
typedef struct { const char *name, *desc; short price; unsigned char men, slots; float slow, len; } TrailerDef;
typedef struct { bool on; unsigned char kind; signed char hitch; int face, puller; Vector2 pos; float animT; short cap[TR_CAP]; InvSlot inv[TR_SLOTS]; } Trailer;
extern Trailer TRL;
extern const TrailerDef TRDEF[TR_KINDS];


typedef struct {
    int state;
    bool paused;
    float clock, day, timeScale, dayT;
    int chapter, honor, lawEarned, loot, kills, captures, heists, pardonLoot;
    Vector2 lawSaw;   // where the law last laid eyes on you
    float surrT, graceT;   // standing still with your hands empty; after an arrest the law lets you be a while
    bool shotLaw;   // you have fired on the law since they came for you: no surrender
    bool heistDone[NHEIST];
    unsigned char contract[NCHAIN];   // 1.15.0: how far along each contract chain is
    int heat;
    float bounty, lostT, seenT, recogT, lawSpawnT, hunterT, eventT;
    float shake, hitStop, flashT, fade, fadeDir;
    Color flashCol;
    int fadeAction;
    float bannerT, msgT, titleT, deathT, hintT;
    char banner[80], banner2[200], msg[240], hint[360];
    int menuSel, menuPage;
    int devOpen, devSel, devGod;
    char devBuf[8];
    int ui, uiSel, uiScroll, uiTown, uiBld, uiTab;
    float uiT;
    int dlgN, dlgI;
    const char *dlgWho;
    int dlgSpr;
    const char *dlg[12];
    void (*dlgDone)(void);
    float dlgT;
    int duel, duelFoe, duelRound;
    float duelT, duelDrawT, duelFoeT;
    bool duelFired, duelEarly;
    float duelMissT;
    int curTown, lastTown;
    float townT;
    unsigned hints;
    float playTime;
    int deaths;
    bool won, mapOpen;
    int coachA, coachB;
    float saveT, combatT, bossT;
    int bossType;
    bool newGame, warWagon, gateBlown;
    int bank;
    int country;              // 1.16.0: the country you're in (0 Meerwood, 1 Overland)
    unsigned poiBits[2][4];   // which places you've found, country by country
    int ochapter;             // how far along Overland's story is
    bool ovSeen;              // been through the tunnel once
} Game;
enum { UI_NONE, UI_SHOP, UI_BOARD, UI_DIALOG, UI_MAP, UI_STABLE, UI_TRAVEL, UI_CHOICE, UI_TALK, UI_INV };

typedef struct {
    float volMusic, volSfx;
    int shake, fullscreen, showFps, autoReload, blind;
} Settings;

extern Game G;
extern Player P;
extern Settings SV;
extern unsigned char ter[MAP_H][MAP_W], tvar[MAP_H][MAP_W], wal[MAP_H][MAP_W], obj[MAP_H][MAP_W], ost[MAP_H][MAP_W], dec[MAP_H][MAP_W], tfl[MAP_H][MAP_W];
extern unsigned short bldAt[MAP_H][MAP_W];
extern Building bld[MAX_BLD];
extern int nbld;
extern Town towns[NTOWN];
extern Poi pois[MAX_POI];
extern int npoi;
extern Spawn spawns[MAX_SPAWN];
extern int nspawn;
extern Actor act[MAX_ACT];
extern Horse horses[MAX_HORSE];
extern Vehicle veh[MAX_VEH];
extern Bullet bul[MAX_BUL];
extern Pickup pick[MAX_PICK];
extern Particle part[MAX_PART];
extern DmgNum dnum[MAX_DMG];
extern Bounty bounties[MAX_BOUNTY];
extern Vector2 cam, icam;
extern int VW, VH, VSCALE, WVW, WVH, WSCALE, UW, UH, USCALE;
void gfx_begin_ui(void);
bool gfx_ui_pass(void);
Vector2 ui_at(Vector2 w);
extern Vector2 mouseWV;
extern Vector2 mouseW, mouseV;
extern float gtime;
extern Texture2D atlas, mapTex;
extern bool testFire, inputLock;
extern float frameDt;
bool kdown(int k);
bool kpress(int k);
bool mdown(int b);
bool mpress(int b);
void test_input_end(void);
int kchar(void);

// gfx.c
void gfx_init(void);
void gfx_resize(void);
void gfx_begin_world(void);
void gfx_present(void);
extern bool ghostOn;
void ghost_begin(Color c);
void ghost_end(void);
void spr(int id, float x, float y, bool flip, Color tint);
void spr_crop(int id, float x, float y, bool flip, int rows, Color tint);
void spr_crop_top(int id, float x, float y, bool flip, int skip, Color tint);
void spr_turn(int id, float x, float y, bool flip, float ox, float oy, float deg, Color tint);
void gfx_mask_begin(void);
void gfx_mask_end(Color tint);
void gfx_face_overlay(int kind);
// sight.c
extern bool sightOn;
void sight_update(void);
bool sight_point(Vector2 q);
bool sight_body(Vector2 p, float hw);
bool sight_actor(int i);
bool sight_tile(int tx, int ty);
void sight_shadows(void);
Color sight_shade(int tx, int ty);
void spr_scaled(int id, float x, float y, bool flip, float sc, Color tint);
void spr_rot(int id, float x, float y, float ang, bool flipY, Color tint);
void spr_rot_piv(int id, float x, float y, float px, float py, float ang, bool flipY, Color tint);
void spr_solid(int id, float x, float y, bool flip, Color c);
void spr_ui(int id, float x, float y, Color tint);
void spr_ui_scaled(int id, float x, float y, float sc, Color tint);
void glow_add(float x, float y, float r, Color c);
void light_add(float x, float y, float r, Color c);
void gfx_draw_glows(void);
void gfx_lighting(float ambient, Color amb);
void part_add(int kind, Vector2 p, Vector2 v, float life, float size, Color c);
void part_burst(Vector2 p, int n, float spd, float life, float size, Color c, int kind);
void dust_puff(Vector2 p, int n, float spd);
void parts_update(float dt);
void parts_draw(void);
void dnum_add(Vector2 p, int v, Color c, bool crit);
void dnum_text(Vector2 p, const char *t, Color c);
void dnums_update(float dt);
void dnums_draw(void);
void tiny_num(const char *s, int x, int y, Color c, int sc);
int tiny_w(const char *s, int sc);
void shake_add(float a);
void muzzle_flash(Vector2 p, float ang, int size);
void muzzles_update(float dt);
void muzzles_draw(void);
void text(const char *s, float x, float y, int size, Color c);
void text_c(const char *s, float x, float y, int size, Color c);
void text_sh(const char *s, float x, float y, int size, Color c);
void text_csh(const char *s, float x, float y, int size, Color c);
int text_w(const char *s, int size);
int text_wrap(const char *s, float x, float y, int w, int size, Color c, bool draw);
int text_wrap_ex(const char *s, float x, float y, int w, int size, Color c, bool draw, int *widest, bool center);
void panel(float x, float y, float w, float h, Color bg, Color border);
bool on_screen(Vector2 p, float m);

// world.c
void world_gen(void);
void world_gen_begin(void);
float world_gen_step(const char **next);
void ui_loading(float dt, float p, const char *lbl, int tip, int country);
int trailer_men(void);
void trailer_carry_to(Vector2 p);
extern float saveScale;
extern Vector2 saveOff;
Vector2 save_pt(Vector2 p);
void world_draw(void);
void world_update(float dt);
void world_lights(void);
bool tsolid(int tx, int ty);
bool thigh(int tx, int ty);
bool solid_at(float x, float y);
bool move_circle(Vector2 *p, Vector2 d, float r);
bool move_slide(Vector2 *p, Vector2 d, float r);
bool line_clear(Vector2 a, Vector2 b);
bool walk_clear(Vector2 a, Vector2 b);
bool walk_clear_r(Vector2 a, Vector2 b, float r);
bool blocked_at(Vector2 p, float r);
bool move_ride(Vector2 *p, Vector2 d, float r);
bool slide_ride(Vector2 *p, Vector2 d, float r);
int move_wheels(Vector2 *p, Vector2 d, float r, float spd, int kind);
void prop_knockdown(int tx, int ty, Vector2 dir);
Vector2 find_free(Vector2 p, float maxr);
float ray_wall(Vector2 a, float ang, float maxd);
void flow_update(float dt);
bool flow_dir(Vector2 from, Vector2 *out);
// items.c
extern const ItemDef ITEM[IT_COUNT];
int inv_cap(void);
int inv_count(int item);
int inv_used(void);
int inv_add(int item, int n);
bool inv_take(int item, int n);
void inv_tidy(void);
void inv_gain(int item, int n, Vector2 at);
int item_price(int item, int town);
void inv_open(void);
void inv_update(void);
void inv_draw(void);
void resources_place(void);
void wardrobe_apply(void);
void wardrobe_preview(const unsigned char wear[WR_COUNT], int armor);
void wardrobe_frames(const unsigned char wear[WR_COUNT], int armor, bool masked, Color out[6][256]);
void wardrobe_new(void);
bool wear_owned(int id);
void wear_give(int id);
void wear_put_on(int id);
void armor_put_on(int id);
float armor_slow(void);
int armor_mend_cost(void);
float armor_absorb(float dmg);
void gfx_patch(int id, const Color *px);
void trailer_reset(void);
void trailer_place(Vector2 p);
void trailer_buy(int kind, Vector2 p);
int trailer_captives(void);
bool trailer_reach(float r);
float trailer_drag(int what);
bool trailer_can_hitch(int *what);
void trailer_hitch(int what);
bool trailer_load(int actor);
int trailer_unload(int slot);
void trailer_forget_men(void);
void trailer_update(float dt);
void trailer_draw(void);
void trailer_save(FILE *f);
void trailer_read(const char *key, const char *v);
int cart_cap(void);
int cart_used(void);
int cart_count(int item);
int cart_add(int item, int n);
int cart_take(int item, int n);
bool cart_handy(void);
int goods_count(int item);
void goods_take(int item, int n);
void inv_open_cart(void);
void resources_update(float dt);
void resources_save(FILE *f);
void resources_restore(int x, int y, float day);
int harvest_find(char *text, int n, int *tx, int *ty, int *actor);
float harvest_time(int kind);
void harvest_tick(int kind, int tx, int ty, float useT, float dt);
void harvest_do(int kind, int tx, int ty, int actor);
void wild_update(float dt);
// nav.c
extern int navBudget;
extern float navThin;
extern bool navOutside;
bool nav_pass(int tx, int ty);
int nav_find(Vector2 a, Vector2 b, short *px, short *py, int max);
// town.c
void town_life_reset(void);
bool town_stroller(const Actor *a);
void town_routine(Actor *a, float dt);
void town_on_spawn(Actor *a, int spawnIdx);
bool talk_ok(const Actor *a);
void talk_start(int actorIdx);
void talk_update(void);
void talk_draw(void);
void talk_test(int i);
const char *actor_job(const Actor *a);
bool ai_walk_to(Actor *a, Vector2 dst, float spd, float dt);
void ai_ride_to(Actor *a, Vector2 dst, float spd, float dt);
bool flow_dir_r(Vector2 from, float r, Vector2 *out);
int town_at(Vector2 p);
int nearest_town(Vector2 p, bool lawful);
int region_tier(Vector2 p);
int region_index(Vector2 p);
const char *region_name(Vector2 p);
float terrain_speed(Vector2 p, int mode);
void explode_tiles(Vector2 p, float r);
bool prop_hit(int tx, int ty, float dmg, bool explosive);
void minimap_draw(float x, float y, int size);
void bigmap_draw(void);
void bigmap_open(void);
void bigmap_input(void);
void bigmap_test(float z, float cx, float cy);
float day_light(Color *amb);
bool in_cave(Vector2 p);
void cave_dark_update(float dt);
float cave_dark(void);
int add_spawn(int type, int tx, int ty, int bldi, int town, int poi, int role, int flags);
extern Vector2 rpts[MAX_RP];
extern int nrpts;
extern short coachPath[2][MAX_CP];
#define MAX_CPT 1400
extern Vector2 coachPt[2][MAX_CPT];
extern int coachPtN[2];
extern int coachPathN[2];
extern int roostGateX, roostGateY;
bool roost_gate_open(void);
void roost_gate_blast(Vector2 p, float r, float dmg);
void world_map_refresh(void);
void map_tile_refresh(int x, int y);
int road_point_near(Vector2 p, float mind, float maxd);
enum { DK_ACTOR, DK_HORSE, DK_VEH, DK_PLAYER, DK_ROOF, DK_TRAILER, DK_TRAIN, DK_DYN, DK_FREIGHT };
void dq_add(int kind, int idx, float y);
void draw_entity(int kind, int idx);
void roof_draw(int i);

// actors.c
int actor_spawn(int type, Vector2 p);
void actors_update(float dt);
void actor_draw(Actor *a);
void actor_overlay(Actor *a);
void actors_clear(void);
void spawns_update(void);
// game that never fights back: shooting at it is not a gunfight
#define animal_prey(t) ((t) == AT_RABBIT || (t) == AT_PRONGHORN || (t) == AT_COW || (t) == AT_CHICKEN || (t) == AT_VULTURE)
bool actor_hostile(Actor *a);
void actor_alert(Actor *a, Vector2 at);
void actor_die(Actor *a, bool byPlayer);
void actor_down(Actor *a);
Actor *actor_near(Vector2 p, float maxd, bool (*f)(Actor *));
void noise_at(Vector2 p, float r, bool gun);
void actor_say(Actor *a, const char *s);
int horse_spawn(int breed, Vector2 p, int owner);
void horses_update(float dt);
void horse_draw(Horse *h, int ch, bool flipOverride);
int veh_spawn(int kind, Vector2 p, int owner);
void vehs_update(float dt);
void veh_draw(Vehicle *v);
void veh_damage(Vehicle *v, float d);
Vector2 actor_hand(Actor *a);
void rider_dismount(Actor *a);
int veh_seat(int ai, int kind, Vector2 p);
void driver_exit(Actor *a);
void passenger_seat(int ai, int v);
void passenger_exit(Actor *a);
float drive_speed(const Actor *a);
void drive_move(Actor *a, Vector2 dir, float spd, float dt);
void actor_walk_to(Actor *a, Vector2 dst, float dt);
void coach_holdup(Vehicle *v);
void coach_loot(Vehicle *v);
void actors_clear_far(void);
void ai_reset(void);
extern bool spawnNow;

// combat.c
Bullet *bullet_add(int owner, int wpn, Vector2 p, float ang, bool enemy);
void bullets_update(float dt);
void bullets_draw(void);
void dyn_queue(void);
void dyn_draw(int i);
void damage_actor(Actor *a, float dmg, Vector2 dir, bool lethal, bool byPlayer);
void damage_player(float dmg, Vector2 from);
void explode(Vector2 p, float r, float dmg, bool byPlayer);
Pickup *pickup_add(int kind, Vector2 p, int val);
void pickups_update(float dt);
void pickups_draw(void);
void cash_burst(Vector2 p, int amount);
void fire_weapon(int wpn, Vector2 from, float ang, int owner, bool enemy, float dmgMul);
void throw_dynamite(Vector2 from, Vector2 to, bool byPlayer);

// player.c
void player_new(void);
void player_update(float dt);
void player_draw(void);
void player_weapon_draw(void);
Vector2 player_hand(void);
float player_speed(void);
void player_die(void);
void player_respawn(void);
void give_weapon(int w);
bool has_ammo(int w);
void player_mount(int h);
void player_dismount(void);
void player_enter_veh(int v);
void player_exit_veh(void);
const char *interact_prompt(void);
int cur_wpn(void);

// law.c
enum { CR_ASSAULT, CR_MURDER, CR_LAWKILL, CR_ROB, CR_STORE, CR_BANK, CR_HORSE, CR_COACH, CR_VANDAL, CR_BURGLE, CR_SUSPECT, CR_MOTOR, CR_TRAIN, CR_MENACE };
void crime(int kind, Vector2 at);
void law_update(float dt);
void law_clear(void);
void law_pay(void);
const char *law_rank(void);
const char *outlaw_rank(void);
int law_rank_i(void);
int outlaw_rank_i(void);
void honor_add(int d);
bool notorious(void);
bool pardon_needed(void);
void law_goodwill(int amt);
bool hauling_bounty(void);
bool hooded(void);
bool masked_safe(void);
void loot_add(int amt);
void law_saw_shot(void);
int pardon_price(void);
float law_escape_time(void);
bool surrendering(void);
void player_arrest(void);
void player_arrest_petty(int fine, const char *why);
bool iron_out(void);
bool iron_refuse(Actor *a);
void iron_debug(void);
void outlaws_rally(Vector2 p, float r);
void hole_breach(void);
float price_mul(int town);

// quests.c
void quests_init(void);
void quests_update(float dt);
void board_refresh(int town, bool force);
int contract_chain(int town);
int contract_step(int c, const char **name, const char **desc, int *reward);
void contract_take(int c);
bool contract_live(int c);
void bounty_accept(int i);
void bounty_target_down(Actor *a, bool dead);
void bounty_turn_in(int town);
bool bounty_can_turn_in(void);
const char *objective_text(void);
const char *objective_text_all(void);
const char *objective_line(int pick);
bool objective_pos(Vector2 *out);
bool bounty_live(int i);
enum { TRK_TAXI = 1, TRK_FREIGHT = 2, TRK_PLOW = 4 };
extern unsigned char trackOff;
void story_talk_sheriff(int town);
void story_post_now(void);
void heist_done(int i);
extern const char *HEIST_NAME[NHEIST], *HEIST_DESC[NHEIST];
extern const char *CHAPTER_NAME[NCHAPTER];
void game_win(void);
void duel_start(int actor);
bool duel_street(int bi, Vector2 *me, Vector2 *him);
void duel_update(float dt);
void story_spawn_check(void);
int story_poi(int ch);

// ui.c
void ui_hud(void);
void ui_title(float dt);
void ui_pause(void);
void ui_dead(void);
void ui_end(void);
void ui_dev(void);
void ui_overlay(void);
void ui_banner(const char *a, const char *b);
void ui_msg(const char *m);
void ui_hint(int id, const char *m);
void ui_cursor(void);
void ui_open(int kind, int bldi);
void ui_close(void);
void ui_update(void);
void ui_draw(void);
void dialog(const char *who, int ch, const char **lines, int n, void (*done)(void));
void say1(const char *who, int ch, const char *line);
bool ui_blocking(void);
bool ui_resting(void);
void ui_settings_draw(float x, float y, int sel);
int ui_settings_input(float x, float y, int sel);
#define NSETTINGS 6

// audio.c
enum {
#define X(n) SFX_##n,
#include "sfx_list.h"
#undef X
    SFX_COUNT
};
void audio_init(void);
void sfx(int id, float vol, float pitch);
void sfx_at(int id, Vector2 p, float vol, float pitch);
// running sounds: engines, hooves, wheels. Call loop_at every frame a thing makes the sound; the loudest few are heard.
enum {
#define X(n) LP_##n,
#include "loop_list.h"
#undef X
    LP_COUNT
};
void loop_at(int lp, int id, Vector2 pos, float vol, float pitch);
void loops_update(float dt);
void loops_hush(void);

// music.c
enum {
#define X(id, file, gain, loop, title, artist, lic) MU_##id,
#include "music_list.h"
#undef X
    MU_COUNT
};
enum {
    CUE_TITLE, CUE_INTRO, CUE_ENDING, CUE_DEATH,
    CUE_FRONTIER, CUE_HILLS, CUE_DESERT, CUE_SOUTH, CUE_BADLANDS, CUE_MESA, CUE_NIGHT,
    CUE_T_DRY, CUE_T_COP, CUE_T_SAN, CUE_T_PER, CUE_T_FORT,
    CUE_SALOON, CUE_SALOON_P, CUE_CANTINA, CUE_CHURCH, CUE_MISSION,
    CUE_GHOST, CUE_OASIS, CUE_RANCH, CUE_MUSTANG, CUE_CAMP, CUE_OUTLAW, CUE_ROOST,
    CUE_FIGHT, CUE_WANTED, CUE_HUNTED, CUE_HEIST, CUE_BOSS, CUE_FINAL, CUE_DUEL,
    // 1.16.1: Overland's winter soundtrack
    CUE_OV_VALE, CUE_OV_TAIGA, CUE_OV_SNOW, CUE_OV_ICE, CUE_OV_NIGHT, CUE_OV_STORM,
    CUE_OV_TOWN, CUE_OV_TOWNBIG, CUE_OV_BOOM, CUE_OV_LAWLESS, CUE_OV_FORT,
    CUE_OV_SALOON, CUE_OV_SALOON_P, CUE_OV_CHURCH, CUE_OV_CAMP, CUE_OV_GHOST, CUE_OV_OUTLAW,
    CUE_OV_FIGHT, CUE_OV_WANTED, CUE_OV_HUNTED,
    CUE_COUNT
};
void music_init(void);
void music_think(float dt);
void music_update(float dt);
void music_sting(int track);
void music_sticky(int cue);
int music_cue(void);
const char *music_cue_name(void);
const char *music_now(const char **artist);
int music_track_count(void);
void music_track_info(int i, const char **title, const char **artist, const char **lic);
void music_debug(char *out, int n);

// main.c
void game_new(void);
void game_continue(void);
void update_camera(float dt, bool snap);
const char *upd_status_text(Color *c);

// save.c
void save_write(void);
bool save_read(void);
bool save_exists(void);
#define NSLOT 3
extern int saveSlot;
bool slot_exists(int s);
int slot_last(void);
bool slot_summary(int s, char *out, int n);
void slot_remember(void);
void settings_write(void);
void settings_read(void);
void settings_apply(void);

// train.c
#define NRL 4
#define RLN_MAX 40000
#define RL_STEP 2.f
#define MAX_RARC 128
#define NTRAIN 9
#define NRSTA 14
enum { RK_NONE, RK_H, RK_V, RK_BEND };
enum { CK_LOCO, CK_BOX, CK_PASS, CK_EXPRESS, CK_GOLD, CK_VAULT, CK_CABOOSE };
typedef struct { Vector2 c; float r, a0, sw; } RailArc;
typedef struct { short x, y; } RailPortal;
typedef struct { const char *name; short line, x0, x1, y; signed char side, vert; } RailStation;   // vert: x0..x1 are rows and y is the column
int canyon_line_corners(short (*c)[2], int max);
void canyon_stations(RailStation *st);
int north_line_corners(short (*c)[2], int max);
void north_stations(RailStation *st);
typedef struct { bool on, inZone, wrecked, driven; unsigned char kind; signed char dir; float u, spd, wait, offT, whistleCd, hitCd, puffT, hp, hpMax, wreckT, throttle, stopU, stuckT; int atStop, leftStop, deployed; } Train;
extern Vector2 rlPt[NRL][RLN_MAX];
extern unsigned char rlBend[NRL][RLN_MAX];
extern int rlN[NRL];
extern float rlLen[NRL];
extern RailArc rarc[MAX_RARC];
extern int nrarc;
extern RailPortal rportal[2];
extern unsigned char rkind[MAP_H][MAP_W];
extern Train trains[NTRAIN];
extern RailStation RSTA[NRSTA];
extern bool worldReady;
void rail_geometry(void);
void trains_reset(void);
void trains_update(float dt);
void trains_queue(void);
void train_car_draw(int idx);
void rail_draw_bends(float x0, float y0, float x1, float y1);
void rail_draw_portal(int i);
int rail_portal_at(int tx, int ty);
bool train_near(Vector2 p, float r);
bool train_board_spot(int *ti, int *k);
bool train_express_near(void);
void train_board(int ti, int k);
void train_alight(void);
void train_drop_rider(void);
bool train_riding_moving(void);
float train_rider_key(void);
int train_fare(void);
void trains_map(float mx, float my, float sc, bool big);
void trains_debug(void);
float trains_gap(void);
void trains_blast(Vector2 p, float r, float dmg, bool byPlayer);
int train_bullet(Bullet *b);
int train_controls(void);
void train_take_controls(void);
void train_release_controls(void);
const char *train_drive_hud(void);
void posse_force(void);
void train_test_damage(int ti, float d);
void convoy_force(void);
void gold_map(float mx, float my, float sc, bool big, float cx0, float cy0, float cw, float ch);
bool train_actor_hidden(int ai);
void train_draw_interiors(void);
bool train_paying(int ti);
void train_tp_beside(int ti, int k, int side);
void trains_tp(int ti, float u);
float train_route_len(int ti);
float train_stop_u(int ti, int dir, int k);
void train_ride_input(Vector2 in, float dt);
int train_loot_kind(int *left);
void train_grab_gold(void);
void train_crack_vault(void);
float train_actor_key(int ai, float def);
const char *gold_hud(void);
void gold_force_start(void);
bool train_raid_holds(int ai);
void train_raid_kill(Actor *a);
void train_raid_force(void);
void train_raid_debug(void);
void gold_debug(void);
void gold_tp(int car);


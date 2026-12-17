// Town life: where townsfolk go through the day, who they are, and what they say when you stop to talk.
#include "game.h"

static const Color UI_BG = {30, 22, 26, 236};
static const Color UI_BD = {134, 98, 62, 255};
static const Color UI_TXT = {244, 232, 208, 255};
static const Color UI_DIM = {170, 150, 128, 255};
static const Color UI_GOLD = {255, 214, 90, 255};

static unsigned hash32(unsigned x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
#define PICK(arr, h) ((arr)[(h) % (sizeof(arr) / sizeof((arr)[0]))])

// ---------------------------------------------------------------- places to go
enum { SK_STREET, SK_DOOR, SK_SHOP, SK_WELL, SK_BOARD, SK_POST, SK_GRAVE, SK_SALOON, SK_CHURCH };
typedef struct { short x, y, bld; unsigned char kind; } Spot;
#define MAX_SPOT 60
static Spot spot[NTOWN][MAX_SPOT];
static int nspot[NTOWN];
static short house[NTOWN][12];
static int nhouse[NTOWN];
static bool built;

void town_life_reset(void) { built = false; }

static void add_spot(int t, int x, int y, int kind, int b) {
    if (nspot[t] >= MAX_SPOT || !nav_pass(x, y)) return;
    spot[t][nspot[t]++] = (Spot){(short)x, (short)y, (short)b, (unsigned char)kind};
}

// a free tile to stand on beside something, in front of it for choice
static bool beside(int x, int y, int *ox, int *oy) {
    static const int DX[6] = {0, -1, 1, 0, -1, 1}, DY[6] = {1, 1, 1, 2, 0, 0};
    for (int k = 0; k < 6; k++) if (nav_pass(x + DX[k], y + DY[k]) && !bldAt[y + DY[k]][x + DX[k]]) { *ox = x + DX[k]; *oy = y + DY[k]; return true; }
    return false;
}

static bool is_house(int kind) { return kind == BK_HOUSEA || kind == BK_HOUSEB || kind == BK_HOUSEC || kind == BK_ADOBEA || kind == BK_ADOBEB || kind == BK_CABIN; }

static void build_spots(void) {
    built = true;
    memset(nspot, 0, sizeof nspot);
    memset(nhouse, 0, sizeof nhouse);
    for (int i = 0; i < nbld; i++) {
        Building *b = &bld[i];
        int t = b->town;
        if (t >= NTOWN || b->doorX < 0) continue;
        int fx = b->doorX, fy = b->y + b->h;
        if (is_house(b->kind)) { if (nhouse[t] < 12) house[t][nhouse[t]++] = (short)i; continue; }
        switch (b->role) {
        case RO_STORE: case RO_GUNS: case RO_DOC: case RO_BANK: case RO_HOTEL: case RO_STAGE: case RO_STATION: case RO_TAILOR: case RO_ARMOR:
            add_spot(t, fx, fy, SK_DOOR, i);
            add_spot(t, fx, fy - 2, SK_SHOP, i);
            if (b->role == RO_STORE) add_spot(t, fx + 1, fy - 3, SK_SHOP, i);
            break;
        case RO_SALOON:
            add_spot(t, fx, fy, SK_DOOR, i);
            for (int k = 0, n = 0; k < 40 && n < 4; k++) {
                unsigned h = hash32((unsigned)(i * 131 + k * 7919));
                int x = b->x + 1 + (int)(h % (unsigned)(b->w - 2)), y = b->y + 1 + (int)((h >> 8) % (unsigned)(b->h - 2));
                if (nav_pass(x, y) && nav_pass(x, y + 1)) { add_spot(t, x, y, SK_SALOON, i); n++; }
            }
            break;
        case RO_SHERIFF: case RO_STABLE: case RO_GARAGE: add_spot(t, fx + 1, fy, SK_DOOR, i); break;
        default: if (b->kind == BK_CHURCH) { add_spot(t, fx, fy, SK_CHURCH, i); add_spot(t, fx - 1, fy + 1, SK_CHURCH, i); } break;
        }
    }
    for (int t = TOWN_LO; t < TOWN_HI; t++) {
        Town *tw = &towns[t];
        int graves = 0, posts = 0, sx, sy;
        for (int y = tw->y - tw->r; y <= tw->y + tw->r; y++)
            for (int x = tw->x - tw->r; x <= tw->x + tw->r; x++) {
                if (x < 2 || y < 2 || x >= MAP_W - 2 || y >= MAP_H - 3) continue;
                int o = obj[y][x];
                if (!o || bldAt[y][x] || !beside(x, y, &sx, &sy)) continue;
                if (o == PR_WELL) add_spot(t, sx, sy, SK_WELL, -1);
                else if (o == PR_BOARD) add_spot(t, sx, sy, SK_BOARD, -1);
                else if ((o == PR_TOMB1 || o == PR_TOMB2) && graves < 3 && (x + y) % 2 == 0) { add_spot(t, sx, sy, SK_GRAVE, -1); graves++; }
                else if ((o == PR_TROUGH || o == PR_HITCH || o == PR_SIGNPOST || o == PR_GALLOWS || o == PR_PUMP) && posts < 6 && (x * 7 + y * 3) % 3 == 0) { add_spot(t, sx, sy, SK_POST, -1); posts++; }
            }
        // along the main street
        int half = tw->r - 12;
        for (int k = 0; k < 9; k++) {
            int x = tw->x - half + (2 * half * k) / 8, y = tw->y + (k % 3);
            if (!bldAt[y][x]) add_spot(t, x, y, SK_STREET, -1);
        }
    }
}

bool town_stroller(const Actor *a) {
    if (a->town >= NTOWN || a->role != RO_NONE || a->spawn < 0 || a->mount >= 0) return false;
    if (!(spawns[a->spawn].flags & SF_WANDER) || (spawns[a->spawn].flags & (SF_GANG | SF_SIT | SF_INSIDE))) return false;
    if (a->type == AT_DEPUTY) return a->faction == FA_LAW;
    if (a->town == TN_HOLE && a->faction == FA_OUTLAW) return !(a->flags & AF_ANGRY) && a->type >= AT_BANDIT && a->type <= AT_SHARP;
    return a->faction == FA_CIV && a->type >= AT_MAN1 && a->type <= AT_SENORA;
}

static Vector2 tile_c(int x, int y, unsigned h) { return (Vector2){x * TILE + 8.f + (float)((int)(h % 7) - 3), y * TILE + 8.f + (float)((int)((h >> 4) % 5) - 2)}; }

static bool home_spot(Actor *a, Vector2 *out) {
    if (a->house < 0 || a->house >= nbld) return false;
    Building *b = &bld[a->house];
    int x = b->doorX, y = b->y + b->h - 2;
    if (!nav_pass(x, y)) { y = b->y + b->h - 3; if (!nav_pass(x, y)) return false; }
    *out = tile_c(x + (int)(a->seed % 2), y, a->seed);
    if (!nav_pass((int)(out->x / TILE), (int)(out->y / TILE))) *out = tile_c(x, y, 0);
    return true;
}

// Where next? Depends on the hour and on who is asking.
static bool choose_errand(Actor *a, Vector2 *out, int *outSpot) {
    int t = a->town;
    if (!built) build_spots();
    float h = G.clock;
    bool lawless = towns[t].lawless, deputy = a->type == AT_DEPUTY;
    bool night = (h >= 22 || h < 6) && !lawless, evening = h >= 18 && h < 22, late = lawless && (h >= 2 && h < 7);
    int r = rand() % 100, want;
    if (deputy) want = r < 70 ? SK_STREET : SK_DOOR;
    else if (night || late) want = r < 88 ? -1 : SK_SALOON;
    else if (evening) want = r < 40 ? SK_SALOON : r < 62 ? -1 : r < 85 ? SK_STREET : SK_DOOR;
    else want = r < 26 ? SK_STREET : r < 44 ? SK_DOOR : r < 62 ? SK_SHOP : r < 70 ? SK_WELL : r < 77 ? SK_BOARD : r < 84 ? SK_POST : r < 88 ? SK_GRAVE : r < 92 ? SK_CHURCH : r < 96 ? SK_SALOON : -1;
    *outSpot = -1;
    if (want < 0) { if (home_spot(a, out)) { *outSpot = -2; return true; } want = SK_STREET; }
    for (int pass = 0; pass < 2; pass++) {
        int n = 0, pick = -1;
        for (int i = 0; i < nspot[t]; i++)
            if (spot[t][i].kind == want && i != a->spot && rand() % ++n == 0) pick = i;
        if (pick >= 0) { *out = tile_c(spot[t][pick].x, spot[t][pick].y, hash32(a->seed + (unsigned)pick)); *outSpot = pick; return true; }
        want = SK_STREET;
    }
    return false;
}

static float linger_for(const Actor *a, int sp) {
    if (sp == -2) return (G.clock >= 22 || G.clock < 6) ? 20 : frange(10, 24);
    if (sp < 0) return frange(2, 5);
    switch (spot[a->town][sp].kind) {
    case SK_SHOP: return frange(8, 18);
    case SK_SALOON: return frange(16, 40);
    case SK_GRAVE: return frange(8, 14);
    case SK_WELL: case SK_BOARD: case SK_POST: case SK_CHURCH: return frange(6, 13);
    case SK_DOOR: return frange(5, 10);
    }
    return a->type == AT_DEPUTY ? frange(3, 8) : frange(4, 10);
}

void town_routine(Actor *a, float dt) {
    const ActorDef *d = &ADEF[a->type];
    switch (a->state) {
    case AS_WANDER: {
        a->lingerT += dt;
        bool there = ai_walk_to(a, a->tgt, d->speed * (a->type == AT_DEPUTY ? 0.62f : 0.7f), dt);
        if (fabsf(a->vel.x) > 4) a->face = a->vel.x > 0 ? 1 : -1;
        if (there || a->lingerT > 50) {
            a->state = AS_IDLE; a->stT = there ? linger_for(a, a->spot) : 1; a->vel = (Vector2){0, 0};
            if (there && a->spot >= 0 && spot[a->town][a->spot].kind != SK_STREET) a->face = (a->seed >> 3) & 1 ? 1 : -1;
        }
    } break;
    case AS_RETURN:   // done running from trouble: pick life back up
        a->state = AS_IDLE; a->stT = frange(1, 3);
        break;
    default: {
        a->state = AS_IDLE;
        a->vel = (Vector2){0, 0};
        if (a->stT > 0) break;
        // asleep at home: stay in till morning
        if (a->spot == -2 && (G.clock >= 22 || G.clock < 6) && !towns[a->town].lawless && rand() % 12) { a->stT = frange(8, 16); break; }
        Vector2 to; int sp;
        if (choose_errand(a, &to, &sp)) { a->tgt = to; a->spot = (short)sp; a->state = AS_WANDER; a->lingerT = 0; a->pathState = 0; }
        else a->stT = 3;
    } break;
    }
}

// ---------------------------------------------------------------- who they are
static const char *M_FIRST[] = {"Amos", "Silas", "Jeb", "Hank", "Wyatt", "Virgil", "Clay", "Ezra", "Otis", "Abel", "Josiah", "Luther", "Cole", "Rufus", "Eli", "Jasper", "Cyrus", "Gideon", "Enoch", "Tobias", "Zeke", "Walt", "Buck", "Morgan"};
static const char *F_FIRST[] = {"Clara", "Ada", "Mabel", "Hattie", "Josephine", "Abigail", "Ruth", "Pearl", "Nell", "Cora", "Esther", "Lottie", "Ida", "Martha", "Sadie", "Etta", "Winnie", "Belle", "Flora", "Lucinda"};
static const char *LAST[] = {"Tucker", "Mayfield", "Hollis", "Braddock", "Calloway", "Dunn", "Pruitt", "Whitlock", "Boone", "Garrity", "Harlan", "Stokes", "Thorne", "McAllister", "Ridley", "Cobb", "Larkin", "Yates", "Bishop", "Colter", "Marsh", "Sutter", "Vance", "Kincaid"};
static const char *LM_FIRST[] = {"Mateo", "Joaquin", "Esteban", "Rafael", "Tomas", "Ignacio", "Diego", "Santiago", "Emilio", "Vicente"};
static const char *LF_FIRST[] = {"Luz", "Carmen", "Ines", "Rosalia", "Esperanza", "Pilar", "Catalina", "Marisol", "Elena", "Paloma"};
static const char *L_LAST[] = {"Vega", "Morales", "Salazar", "Navarro", "Ortega", "Castillo", "Fuentes", "Robles", "Aguilar", "Montoya"};

static bool is_woman(int type) { return (type >= AT_WOMAN1 && type <= AT_WOMAN4) || type == AT_SENORA; }
static bool is_latin(int type) { return type == AT_VAQUERO || type == AT_SENORA; }

typedef struct { const char *job, *line; } Job;
static const Job J_MAN[] = {
    {"ranch hand", "I ride for an outfit north of here. When there's cattle left to ride for."},
    {"teamster", "I haul freight between the towns. Road agents take a third of it."},
    {"carpenter", "I build what the wind knocks down. Coffins, lately."},
    {"farrier", "I shoe horses. A good horse here is worth more than a good man."},
    {"drover", "Pushed three herds up this trail. Lost half of the last one to rustlers."},
    {"store clerk", "I count beans and weigh nails. It beats getting shot at."},
    {"telegraph man", "I work the wire. You'd be surprised what comes down it."},
    {"well digger", "I dig wells. Deeper every year."},
    {"barber", "Shave, haircut, pull a tooth. I hear everything in that chair."},
    {"gravedigger", "Business is steady. I wish it wasn't."},
};
static const Job J_WOMAN[] = {
    {"seamstress", "I mend what the desert tears. There's always work."},
    {"schoolteacher", "Eleven children in one room. Half of them can already shoot."},
    {"laundress", "I wash the dust out of this town. It comes right back."},
    {"boarding-house keeper", "I keep rooms. Mostly for men who don't give their right names."},
    {"baker", "Bread before sunup, every day. Folks have to eat, bandits or no."},
    {"rancher's wife", "We run forty head, when we can keep them."},
    {"midwife", "I've brought half this town into the world."},
};
static const Job J_MINER[] = {
    {"miner", "Twelve hours a day under the rock. Lungs full of it."},
    {"powder man", "I set the charges. Still got nine fingers."},
    {"mule skinner", "I drive the ore wagons. The mules have more sense than the boss."},
    {"assayer's helper", "I weigh the dust. Most of it's dirt."},
};
static const Job J_RICH[] = {
    {"cattle buyer", "I buy low and ship east. The railroad takes its cut. So does Crane."},
    {"railroad man", "The line goes where the money is. Lately that means paying for guards."},
    {"land agent", "I sell parcels. Water rights cost extra. Everything out here does."},
    {"mine owner", "I own two shafts and a great deal of debt."},
};
static const Job J_VAQ[] = {
    {"vaquero", "I work cattle, same as my father. He taught the gringos how."},
    {"horse breaker", "I gentle horses. The wild ones in the valley, sometimes."},
    {"muleteer", "I pack goods over the hills, where no wagon goes."},
    {"leather worker", "Saddles, holsters, belts. A good holster saves a life."},
};
static const Job J_SEN[] = {
    {"weaver", "My blankets go north on the stage. My sons went north too."},
    {"cook at the cantina", "I feed half of San Lazaro. Come hungry."},
    {"candle maker", "For the church, mostly. There are many to light this year."},
    {"tortilla seller", "Every morning before the heat. Ask anyone for mine."},
};
static const Job J_BAD[] = {
    {"gambler", "Cards, mostly. Dice when I'm desperate."},
    {"drifter", "I'm from wherever I was last. Ask no more than that."},
    {"claim jumper", "Found a claim somebody wasn't using. He objected. Briefly."},
    {"hired gun, retired", "I rode for Crane once. Don't ask what for."},
    {"whiskey peddler", "I sell what the saloon waters down. Mine's the real poison."},
    {"fence's runner", "I carry things for Whisper at the trading post. I don't look inside."},
};

static const Job *job_of(const Actor *a) {
    unsigned h = hash32(a->seed ^ 0x51ed27u);
    if ((a->town == TN_PERDITION || a->town == TN_CALAVERA || a->town == TN_HELLGATE) && a->type <= AT_SENORA) return &PICK(J_BAD, h);
    switch (a->type) {
    case AT_MINER: return &PICK(J_MINER, h);
    case AT_RICH: return &PICK(J_RICH, h);
    case AT_VAQUERO: return &PICK(J_VAQ, h);
    case AT_SENORA: return &PICK(J_SEN, h);
    }
    if (is_woman(a->type)) return &PICK(J_WOMAN, h);
    return &PICK(J_MAN, h);
}

const char *actor_job(const Actor *a) {
    if (a->type == AT_DEPUTY) return "deputy";
    if (a->type == AT_SOLDIER) return "trooper";
    if (a->type >= AT_MAN1 && a->type <= AT_SENORA) return job_of(a)->job;
    if (a->faction == FA_OUTLAW) return a->town == TN_PERDITION ? "Perdition" : "rides with a gang";
    return "";
}

void town_on_spawn(Actor *a, int si) {
    a->house = -1; a->spot = -1; a->pathN = 0; a->pathState = 0; a->told = 0; a->giftDay = -10;
    a->seed = hash32((unsigned)si * 2654435761u + 977u);
    bool human = a->type >= AT_MAN1 && a->type <= AT_SENORA;
    if (human && !a->name[0]) {
        unsigned h = a->seed;
        bool w = is_woman(a->type), l = is_latin(a->type) || (a->town == TN_LAZARO && (h >> 20) % 3 == 0);
        const char *f = l ? (w ? PICK(LF_FIRST, h) : PICK(LM_FIRST, h)) : (w ? PICK(F_FIRST, h) : PICK(M_FIRST, h));
        snprintf(a->name, sizeof a->name, "%s %s", f, l ? PICK(L_LAST, h >> 8) : PICK(LAST, h >> 8));
    }
    if (!town_stroller(a)) return;
    if (!built) build_spots();
    int t = a->town;
    if (nhouse[t] > 0 && a->type != AT_DEPUTY) a->house = house[t][a->seed % (unsigned)nhouse[t]];
    // start them off wherever the hour would have them, not all lined up on the street
    for (int tries = 0; tries < 8; tries++) {
        Vector2 to; int sp;
        if (!choose_errand(a, &to, &sp) || blocked_at(to, 4)) continue;
        // never pop into view: out of sight, or under a roof
        int b = bldAt[(int)(to.y / TILE)][(int)(to.x / TILE)];
        if (on_screen(to, 12) && !(b && bld[b - 1].alpha > 0.5f)) continue;
        a->pos = to; a->home = to; a->spot = (short)sp;
        a->state = AS_IDLE; a->stT = frange(0.5f, linger_for(a, sp));
        a->face = (a->seed >> 5) & 1 ? 1 : -1;
        break;
    }
}

// ---------------------------------------------------------------- talk
enum { TO_NEWS, TO_WHERE, TO_SELF, TO_BYE, TO_PLACE, TO_BACK, TO_MORE, TO_WORK, TO_REP, TO_LORE, TO_LORET, TO_FAVOR, TO_GIVE, TO_SELFT, TO_TRADE, TO_RIDE, TO_RIDEOK };
static struct {
    int actor, ch, nopt, sel, page, asked;
    char who[40], sub[40], line[260], note[60];
    char opt[10][34];
    int kind[10], arg[10];
    float chars, t;
} TK;

static const char *dir_word(float dx, float dy) {
    static const char *D[8] = {"east", "southeast", "south", "southwest", "west", "northwest", "north", "northeast"};
    float a = atan2f(dy, dx);
    int k = (int)floorf((a + PI / 8) / (PI / 4));
    return D[((k % 8) + 8) % 8];
}

bool talk_ok(const Actor *a) {
    if (!a->on || !a->alive || a->mount >= 0 || a->role != RO_NONE) return false;
    if (a->state != AS_IDLE && a->state != AS_WANDER && a->state != AS_SIT && a->state != AS_RETURN) return false;
    if (a->faction == FA_CIV) return a->type >= AT_MAN1 && a->type <= AT_SENORA;
    if (a->faction == FA_LAW) return G.heat == 0 && !notorious() && (a->type == AT_DEPUTY || a->type == AT_SOLDIER || a->type == AT_GUARD);
    if (a->faction == FA_OUTLAW) return a->town != TN_PERDITION && notorious() && !(a->flags & (AF_ANGRY | AF_TARGET | AF_PURSUER)) && a->type != AT_BHUNTER && a->type != AT_GATLING;
    return false;
}

static void set_line(const char *s) { snprintf(TK.line, sizeof TK.line, "%s", s); TK.chars = 0; TK.note[0] = 0; }
static void add_opt(int kind, int arg, const char *s) { if (TK.nopt < 10) { TK.kind[TK.nopt] = kind; TK.arg[TK.nopt] = arg; snprintf(TK.opt[TK.nopt], sizeof TK.opt[0], "%s", s); TK.nopt++; } }

static void main_opts(bool full) {
    TK.nopt = 0; TK.sel = 0; TK.page = 0;
    Actor *a = &act[TK.actor];
    if (full) {
        if (caravan_master(TK.actor)) add_opt(TO_TRADE, 0, "Let's trade.");
        add_opt(TO_NEWS, 0, TK.asked ? "Anything else going on?" : "What's the word?");
        if (a->town < NTOWN && a->faction == FA_CIV) add_opt(TO_WHERE, 0, "Looking for a place.");
        add_opt(TO_WORK, 0, a->faction == FA_LAW ? "Any bounties worth it?" : a->faction == FA_OUTLAW ? "Any jobs going?" : "Any work around here?");
        add_opt(TO_SELF, 0, "About yourself...");
        add_opt(TO_REP, 0, "What do folks say of me?");
        add_opt(TO_LORE, 0, "Tell me about the land.");
        if (a->faction == FA_CIV) add_opt(TO_FAVOR, 0, "Need a hand with aught?");
        if (taxi_can_offer(TK.actor)) add_opt(TO_RIDE, 0, "Need a ride somewhere?");
    }
    add_opt(TO_BYE, 0, "So long.");
}

static const char *PLACE[] = {"", "general store", "gunsmith", "saloon", "doctor", "bank", "stable", "sheriff", "stage office", "motor works", "trading post", "hotel", "railroad station", "tailor", "armorer"};

// more places than one page holds: the second page is behind "Somewhere else."
static void where_opts(int page) {
    int t = act[TK.actor].town;
    TK.nopt = 0; TK.sel = 0; TK.page = 1 + page;
    static const int ORDER[] = {RO_SHERIFF, RO_STORE, RO_GUNS, RO_TAILOR, RO_ARMOR, RO_SALOON, RO_DOC, RO_STABLE, RO_BANK, RO_STAGE};
    int have[10], n = 0;
    for (int k = 0; k < 10; k++)
        for (int i = 0; i < nbld; i++) if (bld[i].town == t && bld[i].role == ORDER[k]) { have[n++] = ORDER[k]; break; }
    int from = 0, to = n;
    if (n > 7) { from = page ? 6 : 0; to = page ? n : 6; }
    for (int k = from; k < to; k++) {
        char b[34];
        snprintf(b, sizeof b, "The %s.", t == TN_LAZARO && have[k] == RO_SALOON ? "cantina" : t == TN_FORT && have[k] == RO_STORE ? "quartermaster" : PLACE[have[k]]);
        add_opt(TO_PLACE, have[k], b);
    }
    if (n > 7 && !page) add_opt(TO_MORE, 0, "Somewhere else.");
    add_opt(TO_BACK, 0, "Never mind.");
}

static void say_place(int role) {
    Actor *a = &act[TK.actor];
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < nbld; i++) {
        if (bld[i].town != a->town || bld[i].role != role || bld[i].doorX < 0) continue;
        float d = vdist(a->pos, (Vector2){bld[i].doorX * TILE + 8.f, (bld[i].y + bld[i].h) * TILE + 8.f});
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) { set_line("Not in this town. Try the next one over."); return; }
    float dx = bld[best].doorX * TILE + 8.f - a->pos.x, dy = (bld[best].y + bld[best].h) * TILE + 8.f - a->pos.y;
    const char *dw = dir_word(dx, dy);
    static const char *SIGN[] = {"", "barrels out front", "a rifle on the sign", "the swinging doors", "the white door", "bars on the windows", "the corral beside it", "a star on the door", "the stage timetable outside", "", "", "", "",
                                 "the striped awning and the dummy in the window", "the dark shopfront with the breastplate inside"};
    char b[200];
    if (bd < 9 * TILE) snprintf(b, sizeof b, "You're near standing on it. Right there, %s of us. Look for %s.", dw, SIGN[role]);
    else if (bd < 24 * TILE) snprintf(b, sizeof b, "A short walk %s. Look for %s.", dw, SIGN[role]);
    else snprintf(b, sizeof b, "Clear across town, %s of here. Look for %s.", dw, SIGN[role]);
    set_line(b);
}

static const char *far_word(float tiles) { return tiles < 45 ? "not far" : tiles < 110 ? "a fair ride" : "a long ride"; }

// One piece of news. Useful ones first: a place you have not found, a face off the board, then advice and gossip.
static void say_news(void) {
    Actor *a = &act[TK.actor];
    unsigned h = hash32(a->seed + (unsigned)TK.asked * 7717u + (unsigned)(G.day * 3));
    char b[240];
    TK.asked++; a->told++;
    bool cold = !P.masked && (G.honor <= -30 || G.bounty > 100 || notorious()), bad = outlaw_town(a->town);
    if (a->told > 3) { set_line(PICK(((const char *[]){"That's all I know, and more than I ought to say.", "I've talked myself dry. Buy me a drink sometime.", "Nothing else worth the breath."}), h)); return; }
    if (a->faction == FA_LAW) {
        static const char *LAWNEWS[] = {
            "Bring them in breathing and the judge pays in full. Dead is half. Paperwork's the same either way.",
            "Any sheriff's office will take a bounty off your hands. Doesn't have to be the town that posted it.",
            "If your own name's on paper, you can settle it at the desk. Cheaper than a rope.",
            "Colonel Crane's riders have been on every road this month. We don't have the men to stop them.",
            "Folks who pull a mask up in town get watched. Folks who don't get remembered. Your choice.",
        };
        set_line(G.bounty > 0 && (h & 1) ? "I've seen a face like yours on paper. Settle it at the sheriff's desk before somebody settles it for you." : PICK(LAWNEWS, h >> 3));
        return;
    }
    if (cold && !bad && a->faction != FA_OUTLAW) { set_line(PICK(((const char *[]){"I've got nothing to tell the likes of you.", "Ask the sheriff. He's been wanting a word with you anyway.", "You want news? There's a rope with your name on it. That's the news."}), h)); return; }
    Vector2 here = a->pos;
    int kind = (int)(h % 100);
    // somewhere you have not been
    if (kind < 45) {
        int best = -1; float bd = 260;
        for (int i = 0; i < npoi; i++) {
            if (pois[i].found || pois[i].kind == PO_ROOST) continue;
            float d = hypotf(pois[i].x - here.x / TILE, pois[i].y - here.y / TILE) * (0.7f + (hash32(h + (unsigned)i) % 60) / 100.f);
            if (d < bd) { bd = d; best = i; }
        }
        if (best >= 0) {
            Poi *p = &pois[best];
            float dx = p->x - here.x / TILE, dy = p->y - here.y / TILE, dist = hypotf(dx, dy);
            const char *dw = dir_word(dx, dy), *fw = far_word(dist);
            switch (p->kind) {
            case PO_CAMP: case PO_BIGCAMP: snprintf(b, sizeof b, "There's a nest of no-goods %s of here, %s. %s, they call it. The sheriff would pay for some of those faces.", dw, fw, p->name); break;
            case PO_RANCH: snprintf(b, sizeof b, "%s lies %s, %s. Decent people. They'll let you water your horse.", p->name, dw, fw); break;
            case PO_GHOST: snprintf(b, sizeof b, "%s is %s of here, %s. Dried up when the silver did. Folks say it isn't as empty as it looks.", p->name, dw, fw); break;
            case PO_MISSION: snprintf(b, sizeof b, "The old mission, %s, is %s, %s. The padres take in anybody. Lately that's been a mistake.", p->name, dw, fw); break;
            case PO_DEPOT: snprintf(b, sizeof b, "%s is a rail stop %s of here, %s. The trains carry payroll, if you take my meaning.", p->name, dw, fw); break;
            case PO_MINE: snprintf(b, sizeof b, "%s is %s, %s. They pulled a fortune out of that hole once. Now it's all squatters with guns.", p->name, dw, fw); break;
            case PO_SALT: snprintf(b, sizeof b, "Out %s on the salt there's a camp, %s. Iron Ike's men. I'd ride wide around it.", dw, p->name); break;
            case PO_OASIS: snprintf(b, sizeof b, "If you're ever dying of thirst %s of here, look for %s. Sweet water and shade.", dw, p->name); break;
            case PO_HORSES: snprintf(b, sizeof b, "Wild horses run in %s, %s, %s. There's a black stallion with them nobody has ever broke.", p->name, dw, fw); break;
            case PO_CAVE: snprintf(b, sizeof b, "%s is %s of here, %s. Take a lantern and mark your turns. The mountain eats people who don't.", p->name, dw, fw); break;
            case PO_HIDEOUT: snprintf(b, sizeof b, "There's a gang laid up underground %s of here, %s. %s, they call it. Cold, dark, and full of stolen money.", dw, fw, p->name); break;
            case PO_RUINS: snprintf(b, sizeof b, "%s is %s of here, %s: houses built into the cliff by people gone a thousand years. Outlaws sleep in them now, and the old pots still hold things.", p->name, dw, fw); break;
            case PO_LOOKOUT: snprintf(b, sizeof b, "Ride out to %s, %s of here, %s. You can see half the canyon from the rim there, and every camp in it.", p->name, dw, fw); break;
            default: snprintf(b, sizeof b, "There's a good place to make camp %s of here, %s. %s. Travelers leave a fire laid.", dw, fw, p->name); break;
            }
            p->found = true;
            set_line(b);
            snprintf(TK.note, sizeof TK.note, "%s is on your map now.", p->name);
            return;
        }
    }
    // somebody off the board
    if (kind < 65) {
        for (int k = 0; k < MAX_BOUNTY; k++) {
            Bounty *q = &bounties[(k + h) % MAX_BOUNTY];
            if ((q->state != BS_ACTIVE && q->state != BS_POSTED) || q->poi >= npoi || !q->name[0]) continue;
            Poi *p = &pois[q->poi];
            float dx = p->x - here.x / TILE, dy = p->y - here.y / TILE;
            snprintf(b, sizeof b, "%s? There's $%d on that head. Last anyone heard, holed up at %s, %s of here.", q->name, q->reward, p->name, dir_word(dx, dy));
            bool isNew = !p->found;
            p->found = true;
            set_line(b);
            if (isNew) snprintf(TK.note, sizeof TK.note, "%s is on your map now.", p->name);
            return;
        }
    }
    static const char *TIPS[] = {
        "Bring a man in alive and he's worth double. A rope, or a knock on the head, and hold him down while you tie him.",
        "Every gunsmith keeps a different rack. What you can't find here, look for a town over.",
        "The quartermaster up at Fort Caldwell sells army rifles cheap, no questions about who's buying.",
        "Money in the bank stays yours. Money in your pocket goes to whoever buries you.",
        "If the law's on you, get out of their sight and stay out a while. They lose interest. Mostly.",
        "A campfire in the wild is as good as a bed. You can sit there till dark, if dark suits your business.",
        "Wild horses can be broke, if you can stay on. Lean against the bucking.",
        "The stage will carry you to any town you've seen before. Your horse trots along behind.",
        "The doctor patches bullet holes for a few dollars. Cheaper than the undertaker.",
        "You can whistle a good horse to you from clear across a valley.",
        "There's money walking around out there on four legs. The store buys hides, meat and bones. Mind you use a rifle: buckshot ruins a pelt.",
        "Rock with colour in it is ore. The store sells a pickaxe. The silver and the gold are up in the hills and the badlands, and round the old mines.",
        "The fort pays best for hides and firewood. Copperhead pays worst for ore. They dig their own.",
        "Bison let you be until you shoot one. Then the whole herd has an opinion.",
        "A bear stands up and roars before it comes. That's your one chance to be somewhere else.",
        "Raw meat cooks on any campfire, and cooked meat mends you near as well as a tonic.",
        "An axe will take down mesquite, joshua and cactus out in the open. Mesquite fetches the most.",
        "The tailor will sell you a hat, a coat, a bandana in any colour you like. Changes how you look and not one thing else.",
        "An armorer's vest gets hit before you do. Have it mended while it still holds together. That's cheaper than a new one.",
        "Every town's tailor carries different stock. Perdition's sells the kind of thing you rob a bank in.",
        "The livery sells carts. Hitch one behind your horse and you can haul four tied men to the sheriff in one trip. Slower going, mind.",
        "A store will buy straight off your cart if you leave it out front. Saves carrying it in a sack at a time.",
    };
    static const char *OUTLAW_TIPS[] = {
        "Whisper at the trading post buys gold bars and never asks where they came from.",
        "Pull your bandana up before you draw on a bank. A face they can't see is a face they can't post.",
        "Shoot at the stage and it stops. The strongbox is on the back. You didn't hear that from me.",
        "The big bank in San Lazaro keeps its vault behind iron. Dynamite opens iron.",
        "Sheriff here can be reasoned with. By reasoned I mean paid.",
        "Folks out here sell guns no honest town would stock. Bring money.",
        "North of the Devil's Anvil there's a town inside the red rock. The Hole in the Wall. One way in, and the law won't take it.",
        "The Hole in the Wall has a gap on its north side, off the Copperhead road. Ride in slow and keep your hands where they can see 'em.",
        "Way down south on the border road there's Calavera. No sheriff, no questions, and a cantina that never shuts.",
        "Up north, past the canyon, there's a gold camp called Hellgate. The heavy guns are sold there, the kind the army wants back.",
    };
    static const char *GOSSIP[NTOWN][4] = {
        {"Creek's been dry three summers now. Hence the name, I suppose.", "Sheriff Holt buried a brother last spring. Crane's men, they say. He hasn't smiled since.", "Weasel Pete used to sweep the saloon here, before he found out stealing paid better.", "Stage is late again. It's always late when there's a strongbox aboard."},
        {"The mine whistle runs this town, and the company runs the whistle.", "They found silver under Copperhead and it has been bad luck ever since.", "Company guards shot two men last month and called them claim jumpers.", "The motor works will sell you a machine that never gets tired. It gets shot just the same."},
        {"The river is all that keeps San Lazaro alive. Crane wants a dam on it.", "The mission bells stopped ringing a month ago. Nobody rides out to ask why.", "Rosa was born three streets from here. Her mother still lights candles for her.", "The cantina has the only music for a hundred miles. Go and hear it."},
        {"No sheriff in Perdition. We like it that way. Mostly.", "Half the men in this saloon have a price on them. The other half are thinking of collecting.", "Crane's fort is up on the mesa. His riders buy their whiskey here and pay in other people's money.", "A lawman rode in last winter. His horse rode out."},
        {"The army watches the road and nothing else. Orders.", "The colonel in charge here went to school with Crane. Draw your own conclusions.", "Troopers haven't been paid since spring. Some of them have started to listen to offers.", "They fire the morning gun at six. You'll hear it in Dry Gulch."},
        {"Rule of the Hole: nobody draws on anybody inside the wall. Break it and you don't ride out.", "Six deputies came through the gap one summer. Their horses came back.", "The trading post buys anything. Mind, it buys it cheap.", "Doc here digs out bullets for cash and never asks whose."},
        {"Calavera means skull. Nobody remembers whose.", "The rurales come up to the river and no further. Nor does anybody else's law.", "Half of what's sold at the trading post came over the border at night.", "The cantina's band plays till sunup. The fights start a little after."},
        {"Every caravan stops here twice, going and coming. We live off the twice.", "The canyon takes a man a week to walk. The train does it before lunch, if the sand lets it.", "Sand gets in the beans, the beds and the bank. We don't have a bank.", "Dust devils up the canyon some afternoons, tall as a church. Sit them out."},
        {"Bonanza City has an opera house now. Nobody's sure what an opera is.", "The silver kings live up the hill. The rest of us live downwind of the smelter.", "City marshal hangs a man a month, regular as rent.", "You can buy a motor here that'd make a Copperhead mechanic weep."},
        {"Elk Creek's all cattle and church socials. Trouble mostly rides through.", "Grass up to a horse's belly in June. Ranchers kill each other over it in August.", "There's an elk in the meadow the size of a stagecoach. Nobody's managed to shoot him.", "The schoolhouse burned and we built it back in a week. That's Elk Creek."},
        {"Timberline lives on the saw. You'll hear it from sunup.", "Bears come down to the cookhouse at night. The cook's lost two dogs and a nephew.", "The loggers get paid Saturday and the saloon gets paid Saturday night.", "Snow up here by October. Don't get caught on the high road."},
        {"Hellgate's what's left of a gold strike. The gold left. The men stayed.", "Nobody here has the same name two years running.", "The law came up the road once. We buried them by the gate, so the next ones would see.", "Anything sold in Hellgate fell off a wagon somewhere."},
        {"We look after our own in Rimrock. Strangers, we look at.", "My grandfather built the church with his own hands, and the gallows too.", "The gunsmith here makes pieces you won't see anywhere else. Ask him nice.", "A caravan comes in maybe twice a year. It's a holiday when it does."},
        {"Coldwater's spring never fails. That's the whole reason we're here.", "Everybody in Coldwater's a cousin of somebody. Mind what you say.", "We don't have a sheriff. We have Mrs. Haskell, and she's worse.", "The dry wash is the only way in that doesn't go underground."},
        {"Folks come to Vermilion to look at the canyon. Most of them stay to look at it some more.", "The marshal's been after the Condor Gang three years. They live in the canyon like it was a house.", "Don't ride the rim at night. The edge doesn't care who you are.", "Mule trains go down the side canyon to the river every morning, if nobody's shooting."},
        {"Havasu's at the bottom of everything. The water's the color of a jay's wing.", "People ride two days down the canyon to bathe under the falls. I don't blame them.", "The river ranch at Phantom grows the only peaches for a hundred miles.", "There's ruins in the cliffs older than anybody's grandfather's grandfather. Leave them be."},
        {"Kaibab Lodge is pine and snow and good coffee. Mostly snow.", "The caverns east of here go clear through to the North. Bring a lantern and a friend.", "The deer up here are big as horses and twice as smart.", "The rim on this side's higher. You see the whole world from Cape Royal."},
        {"Mirage is a well and some walls. The rest is sand.", "Every camp out in the dunes thinks it owns the place.", "The Sand Viper takes what she wants off the canyon freight. The rest of us just watch.", "Wind takes the tracks by morning. That's why the gangs like it out here."},
        {"Tamarack's the first town out of the tunnel. Everybody coming north stops here to buy a coat.", "The sawmill burned down in '94. Some say lightning. Some say the White Wolves.", "Larches go gold in the fall and drop their needles, the only pine that does. Pretty, for a week.", "The motor works here sells snow machines. Loud as sin, but they don't sink."},
        {"Kettle Creek's all fishermen and their lies.", "The lake freezes some winters, some it don't. Test it with a stick before you test it with a horse.", "There's beaver up the creek still. Trappers came back for them.", "Our armorer was a ship's blacksmith once. Makes armor like he's plating a hull."},
        {"Ironwood digs iron and coal. The smoke's the color of the sky in January.", "The mine's eaten nine men since spring. The company calls it the cost of steel.", "Snow starts at Ironwood and doesn't stop till the pole.", "Miners here would rather fight the White Wolves than pay them. Most of them pay."},
        {"Whitecap's the big town on the cold side of the Sawtooth. Bank, hotel, and a church with a real bell.", "The silver money's all in Whitecap and so are the men who want it.", "The bank shipped its gold south by sled last winter. The sled came back. The gold didn't.", "Folks skate on the river at Christmas. Somebody always goes through."},
        {"Black Ice is the White Wolves' town. You're welcome as long as you're spending.", "Nobody in Black Ice has frostbite. They take it off the next man's fingers.", "The sheriff left with the spring thaw two years back and nobody sent for another.", "The pawn shop buys pelts, gold and questions. It doesn't sell answers."},
        {"Fort Ermine keeps the pass open. That's the whole of its orders.", "The marshal here's been after the White Wolves since the snow came. The snow's winning.", "Troopers ride sled patrols now. The horses wouldn't go past the lake.", "The quartermaster sells winter rifles to anybody with a clean name."},
        {"Northstar's the last town before the icefields. After us it's white all the way.", "The trading post buys furs from folks nobody's ever seen come in.", "The northern lights get so bright some nights you can read by them.", "They say a lost gold sled sits out on the ice somewhere north of here, frozen in with its drivers."},
        {"Snowshoe's trappers and the folks who sell to trappers. Everybody smells of wood smoke and beaver.", "The tailor here sews coats out of whatever the trappers drag in. Wolf, fox, the odd bear.", "They named the town for the only way to get around it in February.", "A trapper went out to his line in the fall and never came back. They found his snowshoes standing up in a drift."},
        {"Hoarfrost cuts timber for the whole north. The mill whistle's the only clock we've got.", "Some mornings the frost grows on everything like fur. That's where the name comes from.", "The bank keeps the loggers' pay. Payday's the one night the saloon fills up.", "Fort Ermine's soldiers ride through now and then. They don't say what they're after."},
        {"Caribou Crossing is where the herds cross the Silverrun every spring. Thousands of them. The ground shakes.", "The motor works here'll sell you a snow machine. Half the town's got one now.", "In the dead of winter the river freezes hard enough to drive a wagon across.", "Out on the plain there's nothing to stop the wind. It comes clean down from the pole."},
        {"Gold under the ice, they say. Last Chance went from a tent to a town in one winter.", "Everybody here's either striking it rich or about to. Mostly about to.", "The big bank keeps the gold dust. Two vaults and a guard who doesn't sleep.", "The claim jumpers up in the hills will shoot you for a pan. Walk soft."},
        {"Coldfoot's the end of the world. No sheriff, no church, no mercy.", "The mine pays in gold or in lead. Depends who's asking.", "Men come up here to get lost. Most of them manage it.", "The wind off the icefields can strip the coat right off you."},
        {"Ptarmigan's named for the little white birds. You won't see 'em till they fly.", "Folks here keep the road between Tamarack and Whitecap. Coffee, hay, a bed if you need one.", "The meadows go white in October and stay white till May.", "Moose walk right down the main street come winter. Don't stand in their way."},
    };
    static const char *OV_TIPS[] = {
        "Out on the ice nothing stops quick. Not a horse, not a motor, not you. Go slow or go around.",
        "Deep snow will hold an ordinary motor by the axles. Keep the speed up through a drift or don't go in.",
        "The motor works up here sell snow machines. A snowmobile goes over a drift like it isn't there.",
        "A dog team pulls a sled over the snow quicker than any horse up here. The livery sells them.",
        "Our tailors sell coats fit for the north. Your Meerwood duds won't keep the wind out.",
        "The gunsmiths up here sell winter rifles. You'll not find them south of the tunnel.",
        "Wolves run in packs up in the snow. If you see one, the rest are already looking at you.",
        "A woodpile and a fire will keep you alive out there. So will turning back.",
        "Bring a man in alive and he's worth double. A rope, or a knock on the head, and hold him down while you tie him.",
        "Money in the bank stays yours. Money in your pocket goes to whoever buries you.",
    };
    static const char *OV_OUTLAW_TIPS[] = {
        "The White Wolves run Black Ice. Spend there and they'll like you fine.",
        "The Whitecap bank ships its gold by sled. Sleds tip over.",
        "Up past the lakes the law doesn't come. The fort can't keep up.",
        "The pawn in Black Ice buys gold bars and never asks where they came from.",
    };
    if (worldCountry && bad && kind < 85) set_line(PICK(OV_OUTLAW_TIPS, h >> 5));
    else if (worldCountry && kind < 82) set_line(PICK(OV_TIPS, h >> 5));
    else if (bad && kind < 85) set_line(PICK(OUTLAW_TIPS, h >> 5));
    else if (kind < 82) set_line(PICK(TIPS, h >> 5));
    else if (a->town < NTOWN) set_line(GOSSIP[a->town][(h >> 5) % 4]);
    else set_line(PICK(TIPS, h >> 7));
}


// ---------------------------------------------------------------- more to talk about
// Everything here is picked by the person's own seed, so the same face tells the same story each time you ask.
static void self_opts(void) {
    TK.nopt = 0; TK.sel = 0; TK.page = 0;
    add_opt(TO_SELFT, 0, "Where are you from?");
    add_opt(TO_SELFT, 1, "What do you do?");
    add_opt(TO_SELFT, 2, "Got family?");
    add_opt(TO_SELFT, 3, "What's this town like?");
    add_opt(TO_BACK, 0, "Back.");
}

static void lore_opts(void) {
    TK.nopt = 0; TK.sel = 0; TK.page = 0;
    if (worldCountry) {
        add_opt(TO_LORET, 10, "What's Overland?");
        add_opt(TO_LORET, 11, "The tunnel.");
        add_opt(TO_LORET, 12, "The snow up north?");
        add_opt(TO_LORET, 13, "Who runs the snow?");
        add_opt(TO_LORET, 14, "Any ghost stories?");
        add_opt(TO_BACK, 0, "Back.");
        return;
    }
    add_opt(TO_LORET, 0, G.chapter >= CRANE_DONE ? "What happened to Crane?" : "Who's Colonel Crane?");
    add_opt(TO_LORET, 1, "The railroad.");
    add_opt(TO_LORET, 2, "North, past the mountains?");
    add_opt(TO_LORET, 3, "What's out west?");
    add_opt(TO_LORET, 4, "Any ghost stories?");
    add_opt(TO_BACK, 0, "Back.");
}

static const char *FIRST_M[] = {"Jim", "Walt", "Eli", "Amos", "Jed", "Hank", "Silas", "Caleb", "Luis", "Mateo", "Tom", "Abe"};
static const char *FIRST_F[] = {"Mary", "Ada", "Clara", "Ruth", "Hattie", "Nell", "Lupe", "Rosa", "Ida", "Maggie", "Ines", "Sarah"};

static void say_self_topic(int k) {
    Actor *a = &act[TK.actor];
    unsigned h = hash32(a->seed ^ (0x2545f491u * (unsigned)(k + 1)));
    char b[260];
    bool woman = is_woman(a->type), latin = is_latin(a->type), bad = outlaw_town(a->town);
    if (a->faction == FA_LAW) {
        static const char *L[4][3] = {
            {"Kansas. Rode for the cattle trails before I pinned this on.", "Fort Smith, Arkansas. Hanging Judge Parker's country. I learned the trade there.", "Right here. My father kept the peace before me, what there was of it."},
            {"I walk the street, I break up fights, I fill the cells and I write it all down. Mostly the writing.", "Guard the jail, serve the papers, ride out when the sheriff says ride.", "Whatever the badge needs. Last week that was pulling a mule out of the creek."},
            {"A wife who wants me to quit and two boys who want to be me. I don't know who's right.", "No. This job doesn't leave a widow if you don't marry.", "A sister back east. She writes. I don't write back enough."},
            {"Quiet, if you don't count the nights. I count the nights.", "Good people, scared people. Crane's riders made them scared.", "It'll be a real town when the railroad and the law both stop needing guns."},
        };
        snprintf(b, sizeof b, "%s", L[k][h % 3]);
        set_line(b); return;
    }
    if (a->faction == FA_OUTLAW) {
        static const char *O[4][3] = {
            {"From wherever the last posse gave up.", "Texas, till Texas got particular about horses.", "Ask the man on the poster. He knows more than I do."},
            {"A little of this. Mostly other people's this.", "Cattle. Not mine, but I'm good with them.", "I ride. I shoot. I don't explain."},
            {"Had a brother. The Rangers have him now.", "Family's the men you ride with. The rest is just blood.", "Wife in Sonora thinks I'm a teamster. Let her."},
            {"Best town in the territory. Nobody asks your name.", "It's a place to spend money fast before somebody takes it off you.", "Quiet, when the shooting stops."},
        };
        snprintf(b, sizeof b, "%s", O[k][h % 3]);
        set_line(b); return;
    }
    switch (k) {
    case 0: {
        static const char *FROM[] = {"Came out from Missouri in '81. Wagon, two oxen, and more hope than sense.", "Born in a house you can see from here. Never been further than Copperhead.",
                                     "Got off the train to stretch my legs and never got back on.", "Followed a silver rumor west. It was only a rumor, but the sky was free.",
                                     "Ohio. Folks there thought I was crazy. Folks here think I'm from Ohio.", "Tennessee, after the war. There wasn't much war left to come home to."};
        static const char *LFROM[] = {"My family was here before the border was. The border came to us.", "I came up from Sonora with nothing but a mule. Now I have two mules.",
                                      "Born in San Lazaro. I will be buried in San Lazaro, God willing not soon.", "From Chihuahua. My grandmother still sends chiles every Christmas."};
        static const char *BFROM[] = {"Here and there. Mostly there.", "Somewhere with a rope waiting. Let's leave it at that.", "Came for the gold. Stayed for the company. The company's terrible."};
        set_line(bad ? PICK(BFROM, h) : latin ? PICK(LFROM, h) : PICK(FROM, h));
        return;
    }
    case 1: {
        const Job *j = job_of(a);
        static const char *MORE[] = {" Pays enough to eat, most weeks.", " My hands know it better than my head.", " Somebody has to.", " I'll do it till I can't.", " It's honest. Out here that counts for something."};
        snprintf(b, sizeof b, "%s%s", j->line, PICK(MORE, h >> 4));
        set_line(b); return;
    }
    case 2: {
        const char *m = PICK(FIRST_M, h >> 3), *f = PICK(FIRST_F, h >> 7);
        int kids = (int)((h >> 11) % 5);
        switch ((h >> 14) % 6) {
        case 0: snprintf(b, sizeof b, "My %s, %s, and %d little ones that eat like a cavalry troop.", woman ? "husband" : "wife", woman ? m : f, kids + 1); break;
        case 1: snprintf(b, sizeof b, "Lost my %s to the fever two winters back. Our girl %s keeps me going.", woman ? "husband" : "wife", f); break;
        case 2: snprintf(b, sizeof b, "Just me and a mule called %s. The mule's the smarter one.", latin ? "Paco" : "General Grant"); break;
        case 3: snprintf(b, sizeof b, "My boy %s went north to the mines past the mountains. Haven't had a letter since spring.", m); break;
        case 4: snprintf(b, sizeof b, "A brother, %s. He rides with the wrong crowd. If you meet him, be gentle. He's not bright.", m); break;
        default: snprintf(b, sizeof b, "My folks are buried up on the hill. I go up Sundays and tell them the news. %s", bad ? "They'd be ashamed." : "They'd laugh at most of it."); break;
        }
        set_line(b); return;
    }
    default: {
        static const char *TOWNSAY[NTOWN][3] = {
            {"Dry Gulch is small and dusty and stubborn. Like everybody in it.", "It's a fine place to raise children, if they can dodge lead.", "We had a good sheriff. Then we had a dead one. Now we have a scared one."},
            {"Copperhead belongs to the company. We just breathe here.", "The money comes up out of the hill and goes straight to San Francisco.", "Loud. Smoky. The whistle tells you when to wake, eat and sleep."},
            {"San Lazaro is the oldest town in the territory and the prettiest. Ask anybody from here.", "The river makes us rich in water and poor in everything else.", "We have a church, a cantina, and a bank. Every soul needs all three."},
            {"Perdition? It's a town where nobody owes anybody anything, least of all the truth.", "Drink, cards, and lead. Two of those will take your money.", "Best way to live long here is to look poor."},
            {"It's a fort. Orders, mud, bugles. The town is whatever grows around the walls.", "The troopers are bored and the officers are worse.", "Safe as anywhere, while the Colonel's on our side."},
            {"The Hole keeps its own law. You learn it fast or not at all.", "Nobody's from here. Everybody's hiding here.", "Red walls, one gap, a hundred guns. Cozy."},
            {"Calavera sits on the line and leans whichever way pays.", "No sheriff, no priest that stays. Plenty of music.", "You can buy anything here. The trouble is keeping it."},
            {"Runner's Rest is a well, a station and a saloon between two walls of rock.", "Quiet, except when a caravan's in.", "You learn to like sand or you leave."},
            {"Bonanza City's the biggest thing north of the canyon, and it knows it.", "Money, mud and a band every Sunday.", "Good for business. Bad for your boots."},
            {"Elk Creek's green and it's honest. Mostly.", "A good place to grow old, if the ranchers let you.", "Church on Sunday, dances on Saturday."},
            {"Timberline smells of pine and sawdust and loggers.", "Hard work, hard winters, hard drinking.", "The woods start where the town stops."},
            {"Hellgate's for folks the rest of the North doesn't want.", "You can live a long time here if you never ask a question.", "Not a town so much as a hiding place with a saloon."},
            {"Rimrock's the best town in the world. Ask anybody from Rimrock.", "We all know each other's business, and we all keep it.", "Folks here would give you the shirt off their backs. Once they know you."},
            {"Coldwater's small and that's how we like it.", "Good water, good neighbors, long winters.", "Nothing happens here, thank the Lord."},
            {"Vermilion sits on the edge of the world and charges admission.", "Red rock, thin air, and a view that makes grown men cry.", "Half this town guides tourists. The other half robs them."},
            {"Havasu Springs is the prettiest place in the territory. Don't tell anybody.", "Blue water, green trees, and a wall of red all around.", "We get by on peaches, mules and visitors."},
            {"Kaibab Lodge is a lodge, a store and a lot of trees.", "Hunters, loggers and the odd lost tourist.", "Quiet up here. The canyon does all the talking."},
            {"Mirage looks like it shouldn't be here. Some mornings it isn't.", "Sand in your bread, sand in your boots, sand in your bed.", "Everybody out here is either running from something or selling it."},
            {"Tamarack's a lumber town. Sawdust, coffee and the smell of pitch.", "Green down here, white up north. Tamarack's where you change your boots.", "The tunnel's what keeps us alive. Everything comes through it."},
            {"Kettle Creek's quiet. Fish, beaver and a lake you can see your face in.", "Good folks, cold water, long nights.", "We don't get trouble here. It doesn't swim."},
            {"Ironwood's a company town. The company just hasn't said so out loud.", "Coal dust and snow. You'll go home grey either way.", "Hard men, hard rock, hard winters."},
            {"Whitecap's the richest town in Overland and the coldest bank in the world.", "Silver, sled dogs and a church bell. What more do you want?", "We have a hotel with glass in every window. Try finding that north of here."},
            {"Black Ice? It's a place to drink where nobody counts.", "Pay the Wolves and keep your fingers. That's the town rule.", "Warm saloon, cold welcome."},
            {"It's a fort, mister. Logs, snow and bugles.", "The marshal runs a tight post. Tighter since the Wolves.", "Safest place in Overland, as long as the wall holds."},
            {"Northstar's the end of the line. Past here it's ice and the lights.", "Trappers, traders and folks who don't want finding.", "We keep the stove lit and the door barred."},
            {"Snowshoe's small, but you won't freeze here.", "Furs in, coffee and powder out. That's the whole trade.", "Mind the drifts past the edge of town. They're deeper than they look."},
            {"Hoarfrost. We cut wood and we burn wood.", "Logging's honest work. Cold, but honest.", "Watch for the log sleds on the road. They don't stop for nobody."},
            {"Caribou Crossing. Middle of everywhere.", "When the herds come through, nobody sleeps.", "Roads go every which way from here. Pick one."},
            {"Last Chance! Gold in every creek!", "Prices here would make a Whitecap banker blush.", "A man walked in with nothing last fall. Now he owns the hotel."},
            {"Coldfoot. You lost?", "No law up here but the cold.", "Keep your hands where I can see them and your money where the barkeep can."},
            {"Ptarmigan. Halfway to everywhere.", "Quiet town. We like it that way.", "Snow's early this year. Snow's always early."},
        };
        if (a->town < NTOWN) set_line(TOWNSAY[a->town][h % 3]);
        else set_line("I don't rightly live anywhere. The road's my town.");
        return;
    }
    }
}

static void say_rep(void) {
    Actor *a = &act[TK.actor];
    unsigned h = hash32(a->seed + (unsigned)(G.day * 5));
    char b[260] = "";
    int n = 0;
    #define ADD(...) do { if (n < 2) { size_t L = strlen(b); snprintf(b + L, sizeof b - L, "%s", L ? " " : ""); L = strlen(b); snprintf(b + L, sizeof b - L, __VA_ARGS__); n++; } } while (0)
    bool outl = a->faction == FA_OUTLAW || outlaw_town(a->town);
    if (P.masked) { set_line(a->faction == FA_OUTLAW ? "Can't see your face. Smart. Folks who show their faces end up on paper." : "Hard to say what folks say about a man with a rag over his face. Nothing good, I'd guess."); return; }
    if (G.chapter >= NCHAPTER) ADD("You're the one who brought down the Baron. Crane, Ashby, the whole rotten syndicate. They'll tell that one for a hundred years.");
    else if (G.chapter >= CRANE_DONE) ADD("You're the one who put an end to Colonel Crane. They'll sing about that up and down the territory.");
    else if (G.chapter >= 4) ADD("Folks say you've been crossing the Vultures off one by one. %s", outl ? "Some here aren't happy about it." : "About time somebody did.");
    if (notorious()) ADD(outl ? "Around here you're the %s. Drinks are on the house, mostly so you don't take the house." : "You're the %s. Mothers pull their children inside when you ride through.", outlaw_rank());
    else if (G.heistDone[5]) ADD("Somebody robbed the Gold Rush Special right off the rails. Word is it was you. The railroad's fit to be tied.");
    else if (G.heistDone[4]) ADD("They say somebody walked out of the First National with every dollar in San Lazaro. They say it was you.");
    if (G.bounty > 0) ADD("There's $%d on your head, you know. Somebody's always thinking about it.", (int)G.bounty);
    if (law_rank_i() >= 2) ADD("%s, they call you. The sheriffs like you. The men you bring in, less so.", law_rank());
    if (G.honor >= 60) ADD("Some say there's a family down south named their baby after you.");
    else if (G.honor <= -60) ADD("Folks cross the street when they see you coming. I'd cross it too, if I weren't stuck talking to you.");
    if (n == 0) {
        static const char *NOBODY[] = {"Nobody says much about you. Yet. Out here, that's a blessing.", "You're the new face. Folks are waiting to see what kind you are.", "Can't say I've heard your name. Do something worth talking about."};
        set_line(PICK(NOBODY, h));
    } else set_line(b);
    #undef ADD
}

static void say_work(void) {
    Actor *a = &act[TK.actor];
    unsigned h = hash32(a->seed + (unsigned)(G.day * 11) + (unsigned)TK.asked * 13u);
    char b[260];
    bool bad = a->faction == FA_OUTLAW || outlaw_town(a->town);
    if (worldCountry && bad && a->faction != FA_LAW) {
        static const char *OVHINT[] = {
            "The Whitecap bank ships its gold out by sled. Sleds tip over, and the drivers can't shoot in mittens.",
            "Last Chance's big bank holds the dust from every creek in the hills. Two vaults. Bring dynamite.",
            "Hoarfrost's bank keeps the loggers' pay. Payday's when the safe is full.",
            "Tamarack's bank is the first one out of the tunnel. Nobody up here expects a thing.",
            "The stores out here keep their cash in a coffee tin under the counter. Show a gun and they'll hand it over.",
        };
        set_line(PICK(OVHINT, h >> 3));
        return;
    }
    if (bad && a->faction != FA_LAW) {
        static const char *HINT[NHEIST] = {
            "The Dry Gulch store keeps a fat till and a nervous keeper. Point a gun at him and he'll fill your hat.",
            "Shoot at a stagecoach and it stops. Put down the messengers and the strongbox on the back is yours.",
            "The Dry Gulch bank has two safes and a vault door. The door wants dynamite.",
            "Copperhead's bank holds the mine payroll behind iron. Iron opens with dynamite.",
            "The First National in San Lazaro. Five safes and half the law in the territory. The big one.",
            "The Gold Rush Special runs every other day at one o'clock. Get aboard while she's rolling and crack her vault.",
        };
        int left[NHEIST], nl = 0;
        for (int i = 0; i < NHEIST; i++) if (!G.heistDone[i]) left[nl++] = i;
        if (nl == 0) { set_line("You've robbed everything worth robbing. Retire somewhere they don't know your face. If there's such a place."); return; }
        set_line(HINT[left[(h >> 3) % (unsigned)nl]]);
        return;
    }
    // honest work: the posters first, then the trades that pay
    int pick = (int)(h % 100);
    if (pick < 55) {
        for (int k = 0; k < MAX_BOUNTY; k++) {
            Bounty *q = &bounties[(k + h) % MAX_BOUNTY];
            if ((q->state != BS_ACTIVE && q->state != BS_POSTED) || q->poi >= npoi || !q->name[0]) continue;
            Poi *p = &pois[q->poi];
            float dx = p->x - a->pos.x / TILE, dy = p->y - a->pos.y / TILE;
            snprintf(b, sizeof b, "The sheriff's board has paper on %s. $%d. %s, %s of here, last anyone saw. Alive pays full.", q->name, q->reward, p->name, dir_word(dx, dy));
            bool isNew = !p->found;
            p->found = true;
            set_line(b);
            if (isNew) snprintf(TK.note, sizeof TK.note, "%s is on your map now.", p->name);
            TK.asked++;
            return;
        }
    }
    if (a->faction == FA_LAW) {
        static const char *LW[] = {"Every sheriff's office keeps a board. Take a poster, bring the face. Alive pays full, dead pays half.", "The big money's on the Vultures. Crane's men. Nobody else has the nerve."};
        static const char *OLW[] = {"Every sheriff's office keeps a board. Take a poster, bring the face. Alive pays full, dead pays half.", "The big money up here's on the White Wolves. Nobody else has the nerve."};
        set_line(worldCountry ? PICK(OLW, h >> 2) : PICK(LW, h >> 2)); return;
    }
    if (worldCountry) {
        static const char *OJOBS[] = {
            "The store buys furs and meat. Wolf, fox, bear. A good trapper eats well all winter.",
            "Ore pays, if you've a pickaxe and a strong back. The hills up here are full of it.",
            "Firewood sells everywhere up here. Nobody ever has enough. An axe pays for itself the first afternoon.",
            "Haul tied men in a cart, four at a time, and the sheriff pays for each. Saves a lot of cold riding.",
            "The motor works pays for plowing. Every storm drifts a road shut, and somebody has to push it open.",
            "A plow truck clears a road in a pass or two. A stand-on plow's cheaper, but a big drift stops it near dead.",
        };
        set_line(PICK(OJOBS, h >> 4));
        return;
    }
    static const char *JOBS[] = {
        "The store buys hides, meat and bones. If you can shoot straight, the prairie's full of money.",
        "Ore pays, if you've a pickaxe and a strong back. Silver and gold up in the hills.",
        "Firewood sells everywhere. Mesquite sells best. An axe pays for itself the first afternoon.",
        "The ranchers lose cattle to rustlers every week. Bring the rustlers to the sheriff and he pays.",
        "Haul tied men in a cart, four at a time, and the sheriff pays for each. Saves a lot of riding.",
        "The railroad's hiring guns for the gold train. Not the kind of job you come home from, mind.",
    };
    set_line(PICK(JOBS, h >> 4));
}

static void say_lore(int k) {
    Actor *a = &act[TK.actor];
    unsigned h = hash32(a->seed * 31u + (unsigned)k * 977u);
    bool bad = a->faction == FA_OUTLAW || outlaw_town(a->town);
    switch (k) {
    case 10: {
        static const char *O[] = {"Overland's what's past the mountains. Timber and fur down here in the green, silver and gold up in the snow.",
                                  "The railroad blasted the tunnel to bring the line through, then went broke before they laid a rail. So we got a tunnel and no train.",
                                  "Down south it's larch and pine and meadow. Go north a day and it's winter, and it stays winter."};
        set_line(PICK(O, h));
        return;
    }
    case 11: {
        static const char *T_[] = {"The tunnel's south of Tamarack, in the mountains. Ride through and you're back in Meerwood, where it's warm.",
                                   "Three miles of dark under the mountains. Folks sing going through so they know they're still alive.",
                                   "Everything comes through the tunnel: flour, cartridges, people. Mostly people running from something."};
        set_line(PICK(T_, h));
        return;
    }
    case 12: {
        static const char *S_[] = {"Past Ironwood the snow never goes. Drifts will swallow a motor to the doors. Get a snow buggy or a team of dogs.",
                                   "The lakes up there freeze hard enough to ride on. But ice is ice. Nothing stops on it.",
                                   "Up past Northstar it's the icefields. Blue ice, white snow and wind that takes the skin off you."};
        set_line(PICK(S_, h));
        return;
    }
    case 13: {
        static const char *W_[] = {"The White Wolves. A gang out of Black Ice. They take a cut of every pelt and every ounce that comes down from the north.",
                                   "The marshal at Fort Ermine has been after the White Wolves all winter. Their boss has never been seen this side of the icefields.",
                                   "The Wolves ride sleds and snow machines. You won't catch them on a horse, not up in the drifts."};
        set_line(PICK(W_, h));
        return;
    }
    case 14: {
        static const char *G2[] = {"Up in Wendigo Hollow the trappers say something walks the tree line at night, tall as a cabin, and it isn't a bear.",
                                   "There's an old fort out west of Ermine, Fort Lynx. Snowed in one winter with forty men. Come spring there were none, and no bodies.",
                                   "On the clearest nights the lights over the icefields come down so low they touch the snow. Horses won't go near."};
        set_line(PICK(G2, h));
        return;
    }
    case 0:
        if (G.chapter >= CRANE_DONE) {
            static const char *DONE_[] = {"Dead on his own mesa, and his Vultures with him. The roads are quieter. Not quiet. Quieter.", "Some say Crane begged at the end. Some say he laughed. Either way he's in the ground.", "Gone. Now the little gangs fight over what he left. Nothing out here stays empty long."};
            set_line(PICK(DONE_, h));
        } else if (bad) {
            static const char *B[] = {"The Colonel? He pays well and forgets nothing. That's all anyone here will tell you.", "Crane runs the Vultures from the Roost, up on the mesa north of Perdition. You don't go up uninvited.", "He rode with Sheriff Holt once, before the war in him came home with him."};
            set_line(PICK(B, h));
        } else {
            static const char *C[] = {"Colonel Silas Crane. Rode with the cavalry, came home thinking the territory owed him a kingdom. His gang's the Vultures.", "Crane killed Sheriff Tom Holt and took the Dry Gulch bank. Nobody's had the nerve to go after him since.", "They say Crane keeps a fort up on a mesa north of Perdition. The Vulture's Roost. One gate, and a key nobody's seen."};
            set_line(PICK(C, h));
        }
        return;
    case 1: {
        static const char *R[] = {"The local runs the loop through the towns, slow and steady. The Overland Express only stops at Copperhead. Folks set their clocks by it.",
                                  "Every other day at one, the Gold Rush Special runs three laps and goes east. Gold, guards, and a vault car. Folks pray nobody gets ideas.",
                                  "Drive a train yourself? You'd need to get to the engine's cab first. And then you'd have the whole railroad hunting you.",
                                  "When the law wants somebody bad, they send the posse special. A train full of deputies, out of the tunnel, right where you're standing."};
        set_line(PICK(R, h));
        return;
    }
    case 2: {
        static const char *N[] = {"Past the mountain wall up north there's greener country. Grass, rivers, towns bigger than ours. Getting there's the trick.",
                                  "Runner's Canyon cuts north through the mountains. A sea of sand between cliff walls. Caravans cross it, walking for weeks.",
                                  "There's an old mine they called the Goldmine. Folks say the tunnels go clear through the mountains and come out the other side, if you don't get lost.",
                                  "My cousin went north to the green country. Says the guns up there are bigger, the prices too, and the motors go like the wind.",
                                  "Past Timberline, right at the top of the North, there's a tunnel through the mountains. Comes out in the Overland. Snow country."};
        set_line(PICK(N, h));
        return;
    }
    case 3: {
        static const char *W[] = {"West of here it's rock and more rock. The back country. No railroad's ever gone in, and nobody's tried twice.",
                                   "The back country folks keep to themselves. Little towns up in the crags, everybody knows everybody, and strangers get looked at long.",
                                   "You get to the back country through the caves, or a little desert canyon the old-timers know. A caravan goes in maybe twice a year.",
                                   "They make guns out in the back country you won't see anywhere else. Odd ones. Folks swear by them."};
        set_line(PICK(W, h));
        return;
    }
    default: {
        static const char *G_[] = {"Out at the ghost town there's a piano that plays by itself, the nights the wind's from the east.",
                                   "Riders swear there's a pale horse that runs with the wild herd, and nobody's ever seen it up close.",
                                   "A man went into the old mine with a lantern and came out three days later with white hair. Wouldn't say a word.",
                                   "On the salt flats at noon you'll see a town on the horizon that isn't there. Don't ride for it.",
                                   "They say a train went into the east tunnel one night in '79 and never came out the other end.",
                                   "The mission bells ring sometimes, with no one in the tower. The padres stopped going up to look."};
        set_line(PICK(G_, h));
        return;
    }
    }
}

// what they could use: picked by the day, so each person needs something different each day
static const unsigned char FAVOR_IT[] = {IT_MEAT, IT_COOKED, IT_WOOD, IT_MESQUITE, IT_PEAR, IT_FEATHER, IT_PELT_RABBIT, IT_PELT_COYOTE, IT_BONES, IT_SNAKESKIN, IT_COAL};
static const char *FAVOR_ONE[] = {"a cut of raw meat", "a piece of cooked meat", "an armful of firewood", "a length of mesquite", "some prickly pears", "a bunch of feathers", "a rabbit pelt", "a coyote pelt",
                                  "a sack of bones", "a rattlesnake skin", "a lump of coal"};
static const char *FAVOR_MANY[] = {"%d cuts of raw meat", "%d pieces of cooked meat", "%d armfuls of firewood", "%d lengths of mesquite", "%d handfuls of prickly pears", "%d bunches of feathers", "%d rabbit pelts", "%d coyote pelts",
                                   "%d sacks of bones", "%d rattlesnake skins", "%d lumps of coal"};
static void favor_of(const Actor *a, int *item, int *n, int *pay) {
    unsigned h = hash32(a->seed + (unsigned)floorf(G.day) * 7919u);
    *item = (h % 100) < 30 ? IT_NONE : FAVOR_IT[(h >> 8) % (sizeof FAVOR_IT)];
    *n = 1 + (int)((h >> 16) % 3);
    if (*item != IT_NONE && ITEM[*item].value >= 6) *n = 1;
    *pay = *item == IT_NONE ? 0 : ITEM[*item].value * *n * 2 + 5;
}

static void say_favor(void) {
    Actor *a = &act[TK.actor];
    int item, n, pay;
    favor_of(a, &item, &n, &pay);
    TK.nopt = 0; TK.sel = 0; TK.page = 0;
    if (a->favorDay == floorf(G.day) + 1) { set_line("You've done plenty today. I won't forget it."); main_opts(true); return; }
    if (item == IT_NONE) {
        static const char *NO[] = {"Kind of you to ask. I'm getting by.", "Not today, friend. Ask me tomorrow.", "Just keep the road safe. That's help enough."};
        set_line(PICK(NO, hash32(a->seed)));
        main_opts(true);
        return;
    }
    char b[200], what[48];
    int fi = 0;
    for (int k = 0; k < (int)sizeof FAVOR_IT; k++) if (FAVOR_IT[k] == item) fi = k;
    if (n > 1) snprintf(what, sizeof what, FAVOR_MANY[fi], n); else snprintf(what, sizeof what, "%s", FAVOR_ONE[fi]);
    snprintf(b, sizeof b, "Now that you ask, I could use %s. I'd pay $%d.", what, pay);
    set_line(b);
    if (inv_count(item) >= n) add_opt(TO_GIVE, 0, TextFormat("Here, take %s.", n > 1 ? "these" : "this"));
    else snprintf(TK.note, sizeof TK.note, "You have %d.", inv_count(item));
    add_opt(TO_BACK, 0, "I'll keep an eye out.");
}

static void say_ride(void) {
    Actor *a = &act[TK.actor];
    TK.nopt = 0; TK.sel = 0; TK.page = 0;
    int dest = taxi_offer_dest(TK.actor);
    if (dest < 0) {
        static const char *NO[] = {"Kind of you, but I'm right where I need to be.", "In that thing? No thank you.", "Not today. Maybe some other time.", "I've got business here. Thanks all the same."};
        set_line(PICK(NO, hash32(a->seed + 41)));
        main_opts(true);
        return;
    }
    char b[200];
    static const char *YES[] = {"Now that you mention it, I've been meaning to get to %s. $%d suit you?", "%s, if you're going that way. I can pay $%d.", "Lord, yes. %s. I'll give you $%d to get me there."};
    snprintf(b, sizeof b, PICK(YES, hash32(a->seed + 43)), towns[dest].name, taxi_offer_price(TK.actor, dest));
    set_line(b);
    add_opt(TO_RIDEOK, dest, "Hop in.");
    add_opt(TO_BACK, 0, "Some other time.");
}

static void give_favor(void) {
    Actor *a = &act[TK.actor];
    int item, n, pay;
    favor_of(a, &item, &n, &pay);
    if (item == IT_NONE || !inv_take(item, n)) { set_line("You don't seem to have them on you."); main_opts(true); return; }
    P.money += pay;
    honor_add(1);
    a->favorDay = floorf(G.day) + 1;
    static const char *TY[] = {"Bless you. Here's your money, and then some thanks.", "Just what I needed. You're a good sort.", "Much obliged. I'll tell folks you're all right."};
    set_line(PICK(TY, hash32(a->seed + 3)));
    snprintf(TK.note, sizeof TK.note, "+$%d", pay);
    sfx(SFX_coins, 0.5f, 1.1f);
    main_opts(true);
}

void talk_start(int ai) {
    Actor *a = &act[ai];
    memset(&TK, 0, sizeof TK);
    TK.actor = ai; TK.ch = ADEF[a->type].ch;
    snprintf(TK.who, sizeof TK.who, "%s", a->name[0] ? a->name : ADEF[a->type].name);
    snprintf(TK.sub, sizeof TK.sub, "%s", actor_job(a));
    unsigned h = hash32(a->seed + (unsigned)(gtime * 3));
    bool law = a->faction == FA_LAW, lawful = a->town < NTOWN && !towns[a->town].lawless, bad = outlaw_town(a->town);
    bool full = true;
    static const char *NEUTRAL[] = {"Howdy. Something I can do for you?", "Afternoon. You look like you've come a ways.", "You're new. Folks notice new.", "Hot enough for you?", "Mind the dust. What do you need?", "Stranger. Help you with something?"};
    static const char *WARM[] = {"Well, if it isn't the one who's been cleaning up the territory!", "Good to see you. The town sleeps easier these days.", "Anything you need, friend. Just ask.", "My wife says a prayer for you every Sunday. What can I do?"};
    static const char *COLD[] = {"I know who you are. Say your piece and go.", "I don't want any trouble, mister.", "...What do you want?"};
    static const char *BADHI[] = {"You lost, or just stupid?", "Haven't seen you before. Let's keep it friendly.", "Talk's cheap here. So is everything else.", "You a lawman? ...No. You'd be dead by now."};
    static const char *LATIN[] = {"Buenas. What do you need, amigo?", "Hola, senor. You have come far?", "Dios te bendiga. How can I help?"};
    static const char *LAWHI[] = {"Citizen.", "Keep your irons holstered in town and we'll get along.", "Something to report?"};
    static const char *NIGHT[] = {"Late to be wandering. What is it?", "You startled me. Decent folks are abed."};
    if ((a->flags & AF_ROBBED) || P.holdupTgt == ai) { set_line("You already took everything I had. Leave me be!"); full = false; }
    else if (P.masked && lawful) { set_line("Take that rag off your face and maybe we'll talk."); full = false; }
    else if (law) set_line(G.bounty > 60 ? "You match a poster I've seen. Walk careful." : PICK(LAWHI, h));
    else if (bad) set_line(PICK(BADHI, h));
    else if (a->faction == FA_OUTLAW) {
        static const char *GANG[] = {"You've got sand, riding in here. Sit down before somebody gets nervous.", "We read about you. Half of it's lies, I reckon. Which half?", "No law out here but us. What do you want?", "Any friend of the Wanted posters is a friend of ours."};
        set_line(PICK(GANG, h));
    }
    else if (!P.masked && (G.honor <= -30 || G.bounty > 100 || notorious())) set_line(PICK(COLD, h));
    else if (G.honor >= 35 && (h & 1)) {
        set_line(PICK(WARM, h >> 2));
        // a thank-you from grateful folk, once a day each
        if (a->giftDay < floorf(G.day) && (h >> 6) % 3 == 0) {
            a->giftDay = floorf(G.day);
            if ((h >> 9) & 1) { P.tonics++; set_line("Here, take this tonic. It's little enough, for what you've done for us."); }
            else { P.ammo[AM_PISTOL] += 12; set_line("Take these cartridges. Put them where they'll do some good."); }
            sfx(SFX_pickup, 0.5f, 1);
        }
    }
    else if ((G.clock >= 22 || G.clock < 5) && (h & 3) == 0) set_line(PICK(NIGHT, h >> 2));
    else if (is_latin(a->type) && (h & 1)) set_line(PICK(LATIN, h >> 2));
    else set_line(PICK(NEUTRAL, h >> 2));
    main_opts(full);
    // stop and face you
    a->vel = (Vector2){0, 0};
    a->face = P.pos.x >= a->pos.x ? 1 : -1;
    if (a->state == AS_WANDER) { a->state = AS_IDLE; a->stT = 2.5f; a->spot = -1; } else a->stT = fmaxf(a->stT, 2.5f);
    P.face = a->pos.x >= P.pos.x ? 1 : -1;
    G.ui = UI_TALK; G.uiT = 0;
    sfx(SFX_blip, 0.3f, 1.1f);
}

static void say_self_intro(void) {
    Actor *a = &act[TK.actor];
    unsigned h = hash32(a->seed + 77);
    char b[160];
    if (a->faction == FA_LAW) snprintf(b, sizeof b, "Me? I'm just a %s. Not much to tell. What do you want to know?", actor_job(a));
    else if (a->faction == FA_OUTLAW) set_line("Me? Nobody worth a poster yet. Ask, and maybe I'll answer.");
    else {
        static const char *I[] = {"Me? I'm the %s around here. What do you want to know?", "Not much to tell. I'm a %s. Ask away.", "Most folks don't ask. I'm a %s, for my sins. What about me?"};
        snprintf(b, sizeof b, PICK(I, h), actor_job(a));
    }
    if (a->faction != FA_OUTLAW) set_line(b);
}

static const char *a_lore_intro(void) {
    static const char *I[] = {"What do you want to know?", "Ask away. I've lived here long enough to know a little.", "Sit a spell. What about?"};
    return PICK(I, hash32(act[TK.actor].seed + 5));
}

static void choose(int i) {
    if (i < 0 || i >= TK.nopt) return;
    sfx(SFX_menu_sel, 0.35f, 1);
    switch (TK.kind[i]) {
    case TO_NEWS: say_news(); main_opts(true); break;
    case TO_SELF: say_self_intro(); self_opts(); break;
    case TO_SELFT: { int k = TK.arg[i]; say_self_topic(k); self_opts(); TK.sel = k + 1 < TK.nopt ? k + 1 : 0; } break;
    case TO_WORK: say_work(); main_opts(true); TK.sel = i; break;
    case TO_REP: say_rep(); main_opts(true); TK.sel = i; break;
    case TO_LORE: set_line(a_lore_intro()); lore_opts(); break;
    case TO_LORET: { int k = TK.arg[i], ix = k >= 10 ? k - 10 : k; say_lore(k); lore_opts(); TK.sel = ix + 1 < TK.nopt ? ix + 1 : 0; } break;
    case TO_FAVOR: say_favor(); break;
    case TO_GIVE: give_favor(); break;
    case TO_WHERE: set_line("Which place?"); where_opts(0); break;
    case TO_PLACE: { int pg = TK.page - 1; say_place(TK.arg[i]); where_opts(pg); TK.sel = i; } break;
    case TO_MORE: set_line("Where, then?"); where_opts(1); break;
    case TO_BACK: set_line("Anything else?"); main_opts(true); TK.sel = 1; break;
    case TO_TRADE: ui_close(); ui_open(-6, -1); break;
    case TO_RIDE: say_ride(); break;
    case TO_RIDEOK: { int ai = TK.actor, d = TK.arg[i]; ui_close(); taxi_offer_accept(ai, d); } break;
    default: ui_close(); break;
    }
}

int talk_actor(void) { return G.ui == UI_TALK ? TK.actor : -1; }

void talk_test(int i) {
    if (G.ui != UI_TALK) { fprintf(stderr, "TALKLINE (not talking)\n"); return; }
    if (i >= 0) choose(i);
    TK.chars = 999;
    fprintf(stderr, "TALKLINE '%s' note '%s'\n", TK.line, TK.note);
    for (int k = 0; k < TK.nopt; k++) fprintf(stderr, "  OPT %d %s\n", k, TK.opt[k]);
}

#define TALK_W 372
#define TALK_H 112
// the box grows to fit whatever the person says, so the answers never sit on top of it
static float talk_h(void) {
    float pw = fminf(TALK_W, VW - 12);
    int th = text_wrap(TK.line, 0, 0, (int)(pw - 72), 10, WHITE, false);   // in pixels, two to a line's spacing
    int rows = TK.nopt > 8 ? (TK.nopt + 1) / 2 : TK.nopt > 4 ? 4 : TK.nopt;
    float h = 17 + th + 4 + (TK.note[0] ? 12 : 0) + rows * 11 + 6;
    return fminf(fmaxf(TALK_H, h), VH - 16);
}
static void talk_layout(float *px, float *py, float *ox, float *oy) {
    float h = talk_h();
    *px = VW / 2.f - fminf(TALK_W, VW - 12) / 2; *py = VH - h - 8;
    *ox = *px + 64; *oy = *py + h - 6 - 11.f * (TK.nopt > 8 ? (TK.nopt + 1) / 2 : TK.nopt > 4 ? 4 : TK.nopt);
}
static int talk_rows(void) { return TK.nopt > 8 ? (TK.nopt + 1) / 2 : 4; }

void talk_update(void) {
    if (TK.actor < 0 || !act[TK.actor].on || !act[TK.actor].alive) { ui_close(); return; }
    TK.chars += frameDt * 75;
    TK.t += frameDt;
    int len = (int)strlen(TK.line);
    bool typing = TK.chars < len;
    if (kpress(KEY_ESCAPE) || kpress(KEY_Q)) { ui_close(); return; }
    bool ok = kpress(KEY_ENTER) || kpress(KEY_E) || kpress(KEY_SPACE), click = mpress(MOUSE_BUTTON_LEFT);
    if (TK.t < 0.15f) return;
    if (typing) { if (ok || click) TK.chars = (float)len; return; }
    if (kpress(KEY_W) || kpress(KEY_UP)) { TK.sel = (TK.sel + TK.nopt - 1) % TK.nopt; sfx(SFX_menu_move, 0.3f, 1); }
    if (kpress(KEY_S) || kpress(KEY_DOWN)) { TK.sel = (TK.sel + 1) % TK.nopt; sfx(SFX_menu_move, 0.3f, 1); }
    for (int i = 0; i < TK.nopt && i < 9; i++) if (kpress(KEY_ONE + i)) { choose(i); return; }
    if (TK.nopt >= 10 && kpress(KEY_ZERO)) { choose(9); return; }
    float px, py, ox, oy;
    talk_layout(&px, &py, &ox, &oy);
    int cols = TK.nopt > 4 ? 2 : 1, rw = talk_rows();
    for (int i = 0; i < TK.nopt; i++) {
        float x = ox + (cols == 2 ? (i / rw) * 150.f : 0), y = oy + (cols == 2 ? i % rw : i) * 11.f;
        if (mouseV.x >= x && mouseV.x < x + (cols == 2 ? 148 : 290) && mouseV.y >= y - 1 && mouseV.y < y + 10 && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0 || click)) { TK.sel = i; if (click) { choose(i); return; } }
    }
    if (ok) choose(TK.sel);
}

void talk_draw(void) {
    float px, py, ox, oy, pw = fminf(TALK_W, VW - 12), th = talk_h();
    talk_layout(&px, &py, &ox, &oy);
    panel(px, py, pw, th, UI_BG, UI_BD);
    panel(px + 6, py + 6, 50, 50, rgba(60, 44, 40, 255), UI_BD);
    spr_ui_scaled(CHSPR[TK.ch], px + 7, py + 5, 3, WHITE);
    text_sh(TK.who, px + 64, py + 5, 10, UI_GOLD);
    if (TK.sub[0]) text(TK.sub, px + 64 + text_w(TK.who, 10) + 8, py + 5, 10, UI_DIM);
    char buf[260];
    int n = (int)TK.chars, len = (int)strlen(TK.line);
    if (n > len) n = len;
    memcpy(buf, TK.line, (size_t)n); buf[n] = 0;
    text_wrap(buf, px + 64, py + 17, (int)(pw - 72), 10, UI_TXT, true);
    if (n < len) return;
    if (TK.note[0]) text(TK.note, px + pw - 8 - text_w(TK.note, 10), oy - 13, 10, rgba(140, 240, 140, 255));
    int cols = TK.nopt > 4 ? 2 : 1, rw = talk_rows();
    for (int i = 0; i < TK.nopt; i++) {
        float x = ox + (cols == 2 ? (i / rw) * 150.f : 0), y = oy + (cols == 2 ? i % rw : i) * 11.f;
        bool sel = i == TK.sel;
        if (sel) DrawRectangle((int)x - 3, (int)y - 1, cols == 2 ? 148 : 296, 11, rgba(134, 98, 62, 110));
        text(TextFormat("%d. %s", i + 1, TK.opt[i]), x, y, 10, sel ? WHITE : UI_TXT);
    }
    text("[E] pick", px + 8, py + th - 24, 10, rgba(120, 104, 96, 255));
    text("[Esc] bye", px + 8, py + th - 13, 10, rgba(120, 104, 96, 255));
}

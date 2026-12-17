// The soundtrack: every situation in the game is a cue, every cue is a small pool of tracks.
#include "game.h"
#include "incbin.h"

#define X(id, file, gain, loop, title, artist, lic) INCBIN(mud_##id, "res/music/" #file ".ogg")
#include "music_list.h"
#undef X

typedef struct {
    const unsigned char *d, *e;
    float gain;
    bool loop;
    const char *title, *artist, *lic;
} TrackDef;
static const TrackDef TR[MU_COUNT] = {
#define X(id, file, gain, loop, title, artist, lic) {mud_##id, mud_##id##_end, gain, loop, title, artist, lic},
#include "music_list.h"
#undef X
};

// class 0: open country, changes lazily at the end of a tune
// class 1: a place, changes as you walk in or out
// class 2: trouble, cuts in at once
enum { CF_ONCE = 1 };
typedef struct {
    const char *name;
    signed char tr[3];
    unsigned char cls, flags;
    float gap0, gap1;
} CueDef;
#define NO -1
static const CueDef CUE[CUE_COUNT] = {
    [CUE_TITLE] = {"title", {MU_TITLE, NO, NO}, 1, 0, 0, 0},
    [CUE_INTRO] = {"intro", {MU_INTRO, NO, NO}, 1, CF_ONCE, 0, 0},
    [CUE_ENDING] = {"ending", {MU_ENDING, NO, NO}, 1, CF_ONCE, 0, 0},
    [CUE_DEATH] = {"death", {MU_DEATH, NO, NO}, 2, CF_ONCE, 0, 0},
    [CUE_FRONTIER] = {"frontier", {MU_FR1, MU_FR2, MU_FR3}, 0, 0, 4, 9},
    [CUE_HILLS] = {"hills", {MU_HL1, MU_HL2, NO}, 0, 0, 4, 9},
    [CUE_DESERT] = {"desert", {MU_DS1, MU_DS2, NO}, 0, 0, 5, 11},
    [CUE_SOUTH] = {"south", {MU_SO1, MU_SO2, NO}, 0, 0, 4, 9},
    [CUE_BADLANDS] = {"badlands", {MU_BD1, MU_BD2, NO}, 0, 0, 5, 11},
    [CUE_MESA] = {"mesa", {MU_MESA, MU_BD2, NO}, 0, 0, 5, 10},
    [CUE_NIGHT] = {"night", {MU_N1, MU_N2, MU_N3}, 0, 0, 6, 13},
    [CUE_T_DRY] = {"dry gulch", {MU_T_DRY, NO, NO}, 1, 0, 0, 0},
    [CUE_T_COP] = {"copperhead", {MU_T_COP, NO, NO}, 1, 0, 2, 4},
    [CUE_T_SAN] = {"san lazaro", {MU_T_SAN, NO, NO}, 1, 0, 2, 4},
    [CUE_T_PER] = {"perdition", {MU_T_PER, NO, NO}, 1, 0, 2, 4},
    [CUE_T_FORT] = {"fort caldwell", {MU_T_FORT1, MU_T_FORT2, NO}, 1, 0, 3, 6},
    [CUE_SALOON] = {"saloon", {MU_SAL1, MU_SAL2, NO}, 1, 0, 1.5f, 3},
    [CUE_SALOON_P] = {"perdition saloon", {MU_SAL_P, NO, NO}, 1, 0, 1.5f, 3},
    [CUE_CANTINA] = {"cantina", {MU_CANTINA, NO, NO}, 1, 0, 1.5f, 3},
    [CUE_CHURCH] = {"church", {MU_CHURCH, NO, NO}, 1, 0, 3, 6},
    [CUE_MISSION] = {"mission", {MU_MISSION, NO, NO}, 1, 0, 4, 8},
    [CUE_GHOST] = {"ghost town", {MU_GHOST, NO, NO}, 1, 0, 4, 8},
    [CUE_OASIS] = {"oasis", {MU_OASIS, NO, NO}, 1, 0, 5, 10},
    [CUE_RANCH] = {"ranch", {MU_RANCH, NO, NO}, 1, 0, 5, 10},
    [CUE_MUSTANG] = {"mustang valley", {MU_RODEO, NO, NO}, 1, 0, 4, 8},
    [CUE_CAMP] = {"campfire", {MU_CAMP, NO, NO}, 1, 0, 0, 0},
    [CUE_OUTLAW] = {"outlaw camp", {MU_OUTLAW, NO, NO}, 1, 0, 3, 6},
    [CUE_ROOST] = {"vulture's roost", {MU_ROOST, NO, NO}, 1, 0, 2, 4},
    [CUE_FIGHT] = {"fight", {MU_FIGHT1, MU_FIGHT2, MU_FIGHT3}, 2, 0, 0.3f, 0.3f},
    [CUE_WANTED] = {"wanted", {MU_WANT1, MU_WANT2, NO}, 2, 0, 0.3f, 0.3f},
    [CUE_HUNTED] = {"hunted", {MU_HUNTED, MU_HUNTED2, NO}, 2, 0, 0.3f, 0.3f},
    [CUE_HEIST] = {"hold-up", {MU_HEIST, NO, NO}, 2, 0, 0, 0},
    [CUE_BOSS] = {"boss", {MU_BOSS1, MU_BOSS2, NO}, 2, 0, 0.3f, 0.3f},
    [CUE_FINAL] = {"colonel crane", {MU_FINAL, MU_BOSS2, NO}, 2, 0, 0.3f, 0.3f},
    [CUE_DUEL] = {"duel", {MU_DUEL, NO, NO}, 2, 0, 0.5f, 0.5f},
    // 1.16.1: up through the tunnel, the winter's own
    [CUE_OV_VALE] = {"overland valleys", {MU_W_VALE1, MU_W_VALE2, MU_W_VALE3}, 0, 0, 4, 9},
    [CUE_OV_TAIGA] = {"snowy pines", {MU_W_TAIGA1, MU_W_TAIGA2, MU_W_TAIGA3}, 0, 0, 4, 9},
    [CUE_OV_SNOW] = {"snowfields", {MU_W_SNOW1, MU_W_SNOW2, MU_W_SNOW3}, 0, 0, 5, 10},
    [CUE_OV_ICE] = {"icefields", {MU_W_ICE1, MU_W_ICE2, MU_W_ICE3}, 0, 0, 5, 11},
    [CUE_OV_NIGHT] = {"winter night", {MU_W_N1, MU_W_N2, MU_W_N3}, 0, 0, 6, 13},
    [CUE_OV_STORM] = {"blizzard", {MU_W_STORM1, MU_W_STORM2, MU_W_STORM3}, 0, 0, 2, 5},
    [CUE_OV_TOWN] = {"snow town", {MU_W_TOWN1, MU_W_TOWN2, MU_W_TOWN3}, 1, 0, 2, 4},
    [CUE_OV_TOWNBIG] = {"winter town", {MU_W_BIG1, MU_W_BIG2, NO}, 1, 0, 2, 4},
    [CUE_OV_BOOM] = {"last chance", {MU_W_BOOM1, MU_W_BOOM2, MU_W_BOOM3}, 1, 0, 2, 4},
    [CUE_OV_LAWLESS] = {"lawless north", {MU_W_LAWL1, MU_W_LAWL2, NO}, 1, 0, 2, 4},
    [CUE_OV_FORT] = {"fort ermine", {MU_W_FORT1, MU_W_FORT2, NO}, 1, 0, 3, 6},
    [CUE_OV_SALOON] = {"north saloon", {MU_W_SAL1, MU_W_SAL2, MU_W_SAL3}, 1, 0, 1.5f, 3},
    [CUE_OV_SALOON_P] = {"rough saloon", {MU_W_SALP1, MU_W_SALP2, NO}, 1, 0, 1.5f, 3},
    [CUE_OV_CHURCH] = {"snow church", {MU_W_CHURCH1, MU_W_CHURCH2, NO}, 1, 0, 3, 6},
    [CUE_OV_CAMP] = {"cabin fire", {MU_W_CAMP1, MU_W_CAMP2, MU_W_CAMP3}, 1, 0, 0, 0},
    [CUE_OV_GHOST] = {"frozen ghosts", {MU_W_GHOST1, MU_W_GHOST2, MU_W_GHOST3}, 1, 0, 4, 8},
    [CUE_OV_OUTLAW] = {"wolves' camp", {MU_W_OUTLAW1, MU_W_OUTLAW2, NO}, 1, 0, 3, 6},
    [CUE_OV_FIGHT] = {"winter fight", {MU_W_FIGHT1, MU_W_FIGHT2, NO}, 2, 0, 0.3f, 0.3f},
    [CUE_OV_WANTED] = {"winter wanted", {MU_W_WANT1, MU_W_WANT2, NO}, 2, 0, 0.3f, 0.3f},
    [CUE_OV_HUNTED] = {"winter hunted", {MU_W_HUNT1, MU_W_HUNT2, NO}, 2, 0, 0.3f, 0.3f},
};

static Music mus[MU_COUNT];
static bool musLoaded[MU_COUNT], musOK[MU_COUNT], musOn[MU_COUNT];
static float musVol[MU_COUNT], musParkT[MU_COUNT];
static bool audioOK, musLog;
static int curCue = -1, curTr = -1, cueLast[CUE_COUNT], cueNext[CUE_COUNT];
static float gapT, inSpd = 1, outSpd = 1, duck = 1;
static int sting = -1, sticky = -1;
static bool stickyOn;
static int wantPrev = -1;
static float wantT;

static int cue_n(int c) { int n = 0; while (n < 3 && CUE[c].tr[n] != NO) n++; return n; }

void music_init(void) {
    audioOK = IsAudioDeviceReady();
    musLog = getenv("DG_MUSLOG") != NULL;
    for (int c = 0; c < CUE_COUNT; c++) { cueLast[c] = -1; cueNext[c] = rand() % cue_n(c); }
    cueNext[CUE_HUNTED] = cueNext[CUE_MESA] = cueNext[CUE_T_FORT] = cueNext[CUE_FINAL] = 0; // these open with their own tune
    for (int i = 0; i < MU_COUNT; i++) musParkT[i] = -1000;
}

static bool tr_load(int i) {
    if (!audioOK || i < 0) return false;
    if (!musLoaded[i]) {
        musLoaded[i] = true;
        SetAudioStreamBufferSizeDefault(8192);
        mus[i] = LoadMusicStreamFromMemory(".ogg", TR[i].d, (int)(TR[i].e - TR[i].d));
        SetAudioStreamBufferSizeDefault(2048);
        musOK[i] = IsMusicValid(mus[i]);
        if (musOK[i]) mus[i].looping = TR[i].loop;
    }
    return musOK[i];
}

// start a track from the top, or pick it up where it was left a moment ago
static void tr_start(int i, bool resume) {
    if (!tr_load(i)) return;
    if (musOn[i]) return; // still fading out: just bring it back up
    if (resume && gtime - musParkT[i] < 150) ResumeMusicStream(mus[i]);
    else { StopMusicStream(mus[i]); PlayMusicStream(mus[i]); }
    musOn[i] = true;
    musVol[i] = 0;
}

static void cue_track(int c, int variant, bool resume) {
    int n = cue_n(c), t, last = cueLast[c];
    float warm = CUE[c].cls == 2 ? 25 : 150;
    if (variant >= 0) t = CUE[c].tr[variant % n];
    else if (resume && last >= 0 && (musOn[last] || gtime - musParkT[last] < warm)) t = last;
    else { t = CUE[c].tr[cueNext[c] % n]; cueNext[c] = (cueNext[c] + 1) % n; resume = false; }
    cueLast[c] = t;
    curTr = t;
    tr_start(t, resume);
    if (musLog) fprintf(stderr, "MUS %.1f cue %s -> %s (%s)\n", gtime, CUE[c].name, TR[t].title, TR[t].artist);
}

static void cue_start(int c, int variant, float fadeOut, float fadeIn) {
    int old = curCue;
    float oldGap = curTr < 0 && gapT < 1e8f ? gapT : 0;
    curCue = c;
    outSpd = 1.f / fmaxf(fadeOut, 0.05f);
    inSpd = 1.f / fmaxf(fadeIn, 0.05f);
    curTr = -1;
    gapT = 0;
    if (c < 0) return;
    // riding out of a place into open country: a breath of quiet first, unless the old tune is still warm
    int last = cueLast[c];
    bool warm = last >= 0 && (musOn[last] || gtime - musParkT[last] < 150);
    if (CUE[c].cls == 0 && old >= 0 && !warm && variant < 0) {
        gapT = fmaxf(1.6f, old >= 0 && CUE[old].cls == 0 ? oldGap : 0);
        if (musLog) fprintf(stderr, "MUS %.1f cue %s (after a pause)\n", gtime, CUE[c].name);
        return;
    }
    cue_track(c, variant, true);
}

int music_cue(void) { return curCue; }
const char *music_cue_name(void) { return curCue >= 0 ? CUE[curCue].name : "-"; }
const char *music_now(const char **artist) {
    if (curTr < 0) return NULL;
    if (artist) *artist = TR[curTr].artist;
    return TR[curTr].title;
}
int music_track_count(void) { return MU_COUNT; }
void music_track_info(int i, const char **title, const char **artist, const char **lic) { *title = TR[i].title; *artist = TR[i].artist; *lic = TR[i].lic; }

// a one-shot laid over whatever is playing
void music_sting(int track) {
    if (!tr_load(track)) return;
    if (sting >= 0 && sting != track && musOn[sting]) { StopMusicStream(mus[sting]); musOn[sting] = false; musVol[sting] = 0; }
    sting = track;
    StopMusicStream(mus[track]);
    PlayMusicStream(mus[track]);
    musOn[track] = true;
    musVol[track] = 1;
    if (musLog) fprintf(stderr, "MUS %.1f sting %s\n", gtime, TR[track].title);
}

// a cue that keeps playing to the end of its tune once started (the overture, the ending)
void music_sticky(int cue) { sticky = cue; stickyOn = false; }

static bool hostiles_near(Vector2 c, float r) {
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (a->on && a->alive && a->faction == FA_OUTLAW && a->state != AS_TIED && a->state != AS_DOWN && a->state != AS_CARRIED && a->state != AS_JAILED && vdist(a->pos, c) < r) return true;
    }
    return false;
}

static int place_cue(void) {
    static int inPoi = -1;
    if (P.inside && P.curBld >= 0 && P.curBld < nbld) {
        const Building *b = &bld[P.curBld];
        bool law = !(b->town < NTOWN && towns[b->town].lawless);
        if (worldCountry && b->kind == BK_CHURCH) return CUE_OV_CHURCH;
        if (worldCountry && b->role == RO_SALOON) return law ? CUE_OV_SALOON : CUE_OV_SALOON_P;
        if (b->kind == BK_CHURCH) return b->town < NTOWN ? CUE_CHURCH : CUE_MISSION;
        if (b->role == RO_SALOON) return b->kind == BK_CANTINA ? CUE_CANTINA : !law ? CUE_SALOON_P : CUE_SALOON;
    }
    int campC = worldCountry ? CUE_OV_CAMP : CUE_CAMP;
    if (G.state == ST_PLAY && ui_resting()) return campC;
    if (P.campOn && vdist(P.pos, P.camp) < 64) return campC;
    static const float RAD[] = {[PO_CAMP] = 20, [PO_BIGCAMP] = 24, [PO_RANCH] = 17, [PO_GHOST] = 24, [PO_MISSION] = 25, [PO_DEPOT] = 22, [PO_MINE] = 22, [PO_SALT] = 24, [PO_OASIS] = 13, [PO_ROOST] = 32, [PO_REST] = 9, [PO_HORSES] = 18, [PO_CAVE] = 10, [PO_HIDEOUT] = 18, [PO_RUINS] = 20, [PO_LOOKOUT] = 10};
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < npoi; i++) {
        float d = hypotf(P.pos.x / TILE - pois[i].x, P.pos.y / TILE - pois[i].y);
        if (d < RAD[pois[i].kind] + (i == inPoi ? 3 : 0) && d < bd) { bd = d; best = i; }
    }
    inPoi = best;
    if (best >= 0) {
        const Poi *p = &pois[best];
        Vector2 c = {p->x * TILE + 8.f, p->y * TILE + 8.f};
        if (worldCountry) switch (p->kind) {
            case PO_GHOST: return CUE_OV_GHOST;
            case PO_REST: return CUE_OV_CAMP;
            case PO_RANCH: case PO_HORSES: break;
            default: if (hostiles_near(c, (RAD[p->kind] + 2) * TILE)) return CUE_OV_OUTLAW; break;
        }
        else switch (p->kind) {
        case PO_GHOST: return CUE_GHOST;
        case PO_MISSION: return CUE_MISSION;
        case PO_OASIS: return CUE_OASIS;
        case PO_RANCH: return CUE_RANCH;
        case PO_HORSES: return CUE_MUSTANG;
        case PO_REST: return CUE_CAMP;
        case PO_ROOST: if (hostiles_near(c, 30 * TILE)) return CUE_ROOST; break;
        default: if (hostiles_near(c, (RAD[p->kind] + 2) * TILE)) return CUE_OUTLAW; break;
        }
    }
    if (G.curTown >= 0 && G.curTown < NTOWN) {
        static const int TC[NTOWN] = {[TN_GULCH] = CUE_T_DRY, [TN_COPPER] = CUE_T_COP, [TN_LAZARO] = CUE_T_SAN, [TN_PERDITION] = CUE_T_PER, [TN_FORT] = CUE_T_FORT, [TN_HOLE] = CUE_T_PER, [TN_CALAVERA] = CUE_T_SAN,
                                      [TN_RUNNERS] = CUE_T_DRY, [TN_BONANZA] = CUE_T_COP, [TN_ELK] = CUE_T_DRY, [TN_TIMBER] = CUE_T_FORT, [TN_HELLGATE] = CUE_T_PER, [TN_RIMROCK] = CUE_T_SAN, [TN_COLDWATER] = CUE_T_DRY,
                                      [TN_VERMILION] = CUE_T_FORT, [TN_HAVASU] = CUE_T_SAN, [TN_KAIBAB] = CUE_T_FORT, [TN_MIRAGE] = CUE_T_PER,
                                      [TN_TAMARACK] = CUE_OV_TOWN, [TN_KETTLE] = CUE_OV_TOWN, [TN_IRONWOOD] = CUE_OV_TOWNBIG, [TN_WHITECAP] = CUE_OV_TOWNBIG, [TN_BLACKICE] = CUE_OV_LAWLESS,
                                      [TN_ERMINE] = CUE_OV_FORT, [TN_NORTHSTAR] = CUE_OV_FORT, [TN_SNOWSHOE] = CUE_OV_TOWN, [TN_HOARFROST] = CUE_OV_TOWNBIG, [TN_CARIBOU] = CUE_OV_TOWN,
                                      [TN_LASTCHANCE] = CUE_OV_BOOM, [TN_COLDFOOT] = CUE_OV_LAWLESS, [TN_PTARMIGAN] = CUE_OV_TOWN};
        return TC[G.curTown];
    }
    return -1;
}

static int country_cue(void) {
    if (worldCountry) {
        // the winter: storms over everything, then by night, then by how far north
        if (weather_storm() > 0.5f) return CUE_OV_STORM;
        if (G.clock < 5.5f || G.clock > 19.5f) return CUE_OV_NIGHT;
        int z = ov_zone((int)(P.pos.x / TILE), (int)(P.pos.y / TILE));
        return z == Z_GREEN ? CUE_OV_VALE : z == Z_TAIGA ? CUE_OV_TAIGA : z == Z_SNOW ? CUE_OV_SNOW : CUE_OV_ICE;
    }
    static const int RC[NREG] = {CUE_FRONTIER, CUE_FRONTIER, CUE_FRONTIER, CUE_HILLS, CUE_DESERT, CUE_SOUTH, CUE_HILLS, CUE_DESERT, CUE_BADLANDS, CUE_MESA, CUE_SOUTH,
                                 CUE_DESERT, CUE_DESERT, CUE_DESERT, CUE_NIGHT, CUE_FRONTIER, CUE_FRONTIER, CUE_HILLS, CUE_BADLANDS, CUE_HILLS, CUE_MESA, CUE_FRONTIER, CUE_MESA,
                                 CUE_HILLS, CUE_MESA, CUE_MESA, CUE_BADLANDS, CUE_SOUTH, CUE_BADLANDS, CUE_MESA, CUE_MESA, CUE_BADLANDS, CUE_DESERT, CUE_DESERT};
    int r = region_index(P.pos);
    int c = r >= 0 && r < NREG ? RC[r] : CUE_FRONTIER;
    bool night = G.clock < 5.5f || G.clock > 19.5f;
    if (night && c != CUE_BADLANDS && c != CUE_MESA) c = CUE_NIGHT;
    return c;
}

// what should be playing right now, and which tune of the pool if it matters
static int want_cue(int *variant) {
    *variant = -1;
    if (G.state == ST_TITLE || G.state == ST_LOAD) return CUE_TITLE;
    if (G.state == ST_DEAD) return CUE_DEATH;
    if (G.state == ST_END) return CUE_ENDING;
    if (G.duel) return CUE_DUEL;
    if (G.bossT > 0) {
        if (G.bossType == AT_CRANE) return CUE_FINAL;
        *variant = G.bossType < 0 ? 1 : (G.bossType - AT_PETE) & 1;
        return CUE_BOSS;
    }
    if (G.heat > 0) return G.heat >= 4 ? (worldCountry ? CUE_OV_HUNTED : CUE_HUNTED) : (worldCountry ? CUE_OV_WANTED : CUE_WANTED);
    if (G.combatT > 0) return worldCountry ? CUE_OV_FIGHT : CUE_FIGHT;
    if (P.holdupTgt >= 0) return CUE_HEIST;
    if (P.masked && P.inside && P.curBld >= 0 && P.curBld < nbld && bld[P.curBld].role == RO_BANK) return CUE_HEIST;
    if (sticky >= 0) return sticky;
    int c = place_cue();
    return c >= 0 ? c : country_cue();
}

void music_think(float dt) {
    int variant;
    int want = want_cue(&variant);
    if (sticky >= 0) {
        // the overture and the ending run their course, then step aside
        if (want == sticky && curCue == sticky) stickyOn = true;
        bool over = stickyOn && curCue == sticky && curTr < 0;
        if (over || G.state == ST_TITLE || (want != sticky && CUE[want].cls == 2)) {
            sticky = -1;
            stickyOn = false;
            want = want_cue(&variant);
        }
    }
    if (want != wantPrev) { wantPrev = want; wantT = 0; } else wantT += dt;
    if (want == curCue) {
        // same cue, but the boss changed
        if (variant >= 0 && curTr >= 0 && curTr != CUE[want].tr[variant % cue_n(want)] && wantT > 0.5f) cue_start(want, variant, 0.6f, 0.4f);
        return;
    }
    int wc = CUE[want].cls, cc = curCue >= 0 ? CUE[curCue].cls : 1;
    if (wc == 2) {
        // trouble cuts in at once; a plain fight only takes over from bigger trouble once that has really passed
        if (cc != 2 || (want != CUE_FIGHT && want != CUE_OV_FIGHT) || wantT > 3.5f) cue_start(want, variant, 0.5f, 0.25f);
    }
    else if (cc == 2) { if (wantT > 0.8f) cue_start(want, variant, 2.4f, 2.2f); }
    else if (wc == 1 || cc == 1) { if (wantT > 1.1f || curCue < 0) cue_start(want, variant, 1.5f, 1.2f); }
    else if (curTr < 0 || wantT > 40) cue_start(want, variant, 3.0f, 2.5f);
}

void music_update(float dt) {
    if (!audioOK) return;
    bool stinging = sting >= 0 && musOn[sting];
    duck += ((stinging ? 0.3f : 1.f) - duck) * clampf(dt * 5, 0, 1);
    float master = SV.volMusic * 0.9f * (G.paused ? 0.5f : 1);
    for (int i = 0; i < MU_COUNT; i++) {
        if (!musLoaded[i] || !musOK[i] || !musOn[i]) continue;
        bool isSting = i == sting;
        float tgt = i == curTr || isSting ? 1.f : 0.f;
        float d = tgt - musVol[i];
        float sp = (d > 0 ? inSpd : outSpd) * dt;
        musVol[i] += d > 0 ? fminf(d, sp) : fmaxf(d, -sp);
        if (tgt == 0 && musVol[i] <= 0.001f) {
            PauseMusicStream(mus[i]);
            musOn[i] = false;
            musVol[i] = 0;
            musParkT[i] = gtime;
            continue;
        }
        SetMusicVolume(mus[i], musVol[i] * TR[i].gain * master * (isSting ? 1.f : duck));
        UpdateMusicStream(mus[i]);
        if (!TR[i].loop && !IsMusicStreamPlaying(mus[i])) {
            // ran to the end
            musOn[i] = false;
            musVol[i] = 0;
            musParkT[i] = -1000;
            if (isSting) sting = -1;
            if (i == curTr) {
                curTr = -1;
                gapT = curCue >= 0 ? frange(CUE[curCue].gap0, CUE[curCue].gap1) : 0;
                if (curCue >= 0 && (CUE[curCue].flags & CF_ONCE)) gapT = 1e9f;
                if (musLog) fprintf(stderr, "MUS %.1f ended %s, next in %.1fs\n", gtime, TR[i].title, gapT > 1e8f ? -1.f : gapT);
            }
        }
    }
    if (curCue >= 0 && curTr < 0 && gapT < 1e8f) {
        gapT -= dt;
        if (gapT <= 0) { inSpd = CUE[curCue].cls == 0 ? 0.6f : 2.f; cue_track(curCue, -1, false); }
    }
}

void music_debug(char *out, int n) {
    int v, w = want_cue(&v);
    snprintf(out, n, "want %s cue %s track %s vol %.2f gap %.1f sting %s", CUE[w].name, music_cue_name(), curTr >= 0 ? TR[curTr].title : "-", curTr >= 0 ? musVol[curTr] : 0.f, gapT > 1e8f ? -1.f : gapT, sting >= 0 && musOn[sting] ? TR[sting].title : "-");
}

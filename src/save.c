#include "game.h"

float saveScale = 1;
Vector2 saveOff = {0, 0};
Vector2 save_pt(Vector2 p) { return (Vector2){p.x * saveScale + saveOff.x, p.y * saveScale + saveOff.y}; }
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

Settings SV = {0.7f, 0.8f, 1, 0, 0, 1, 1};
static char dirPath[420];
static char crimeStore[MAX_BOUNTY][48];

static const char *file(const char *name) {
    static char p[520];
    if (!dirPath[0]) {
#ifdef _WIN32
        const char *ad = getenv("APPDATA");
        snprintf(dirPath, sizeof dirPath, "%s\\" GAME_NAME, ad ? ad : ".");
#else
        const char *home = getenv("HOME");
        snprintf(dirPath, sizeof dirPath, "%s/.drygulch", home ? home : ".");
#endif
        MKDIR(dirPath);
    }
#ifdef _WIN32
    snprintf(p, sizeof p, "%s\\%s", dirPath, name);
#else
    snprintf(p, sizeof p, "%s/%s", dirPath, name);
#endif
    return p;
}

void settings_apply(void) {
    bool fs = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    if ((SV.fullscreen != 0) != fs) ToggleBorderlessWindowed();
}

void settings_write(void) {
    FILE *f = fopen(file("settings.txt"), "w");
    if (!f) return;
    fprintf(f, "music=%.2f\nsfx=%.2f\nshake=%d\nfullscreen=%d\nautoreload=%d\nblind=%d\n", SV.volMusic, SV.volSfx, SV.shake, SV.fullscreen, SV.autoReload, SV.blind);
    fclose(f);
}

void settings_read(void) {
    FILE *f = fopen(file("settings.txt"), "r");
    if (!f) return;
    char k[64];
    float v;
    while (fscanf(f, " %63[^=]=%f", k, &v) == 2) {
        if (!strcmp(k, "music")) SV.volMusic = clampf(v, 0, 1);
        else if (!strcmp(k, "sfx")) SV.volSfx = clampf(v, 0, 1);
        else if (!strcmp(k, "shake")) SV.shake = v != 0;
        else if (!strcmp(k, "fullscreen")) SV.fullscreen = v != 0;
        else if (!strcmp(k, "autoreload")) SV.autoReload = v != 0;
        else if (!strcmp(k, "blind")) SV.blind = v != 0;
    }
    fclose(f);
}

// three games side by side: slot 1 keeps the old save.txt so nothing from before goes missing
int saveSlot;
static const char *slot_name(int s) { static const char *N[NSLOT] = {"save.txt", "save2.txt", "save3.txt"}; return N[s < 0 || s >= NSLOT ? 0 : s]; }
bool slot_exists(int s) {
    FILE *f = fopen(file(slot_name(s)), "r");
    if (!f) return false;
    fclose(f);
    return true;
}
bool save_exists(void) { for (int s = 0; s < NSLOT; s++) if (slot_exists(s)) return true; return false; }
void slot_remember(void) {
    FILE *f = fopen(file("slot.txt"), "w");
    if (f) { fprintf(f, "%d\n", saveSlot); fclose(f); }
}
int slot_last(void) {
    int s = 0;
    FILE *f = fopen(file("slot.txt"), "r");
    if (f) { if (fscanf(f, "%d", &s) != 1) s = 0; fclose(f); }
    if (s < 0 || s >= NSLOT || !slot_exists(s)) for (s = 0; s < NSLOT && !slot_exists(s); s++) {}
    return s < NSLOT ? s : 0;
}
// one line about what's in a slot, for the title screen
bool slot_summary(int s, char *out, int n) {
    FILE *f = fopen(file(slot_name(s)), "r");
    if (!f) return false;
    char line[400];
    int ch = 0, money = 0, won = 0, ctry = 0;
    float play = 0, day = 0;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "chapter=%d", &ch) == 1 || sscanf(line, "money=%d", &money) == 1 || sscanf(line, "won=%d", &won) == 1 || sscanf(line, "playtime=%f", &play) == 1 || sscanf(line, "day=%f", &day) == 1 || sscanf(line, "country=%d", &ctry) == 1) continue;
    }
    fclose(f);
    int mins = (int)(play / 60);
    const char *what = ctry == 1 ? "Overland" : ch >= NCHAPTER ? "Story done" : ch < 0 ? "?" : CHAPTER_NAME[ch];
    snprintf(out, (size_t)n, "Ch.%d %s   $%d   Day %d   %dh %02dm", ch >= NCHAPTER ? NCHAPTER : ch + 1, what, money, (int)day + 1, mins / 60, mins % 60);
    return true;
}

void save_write(void) {
    if (G.state == ST_TITLE || G.state == ST_LOAD || P.dead) return;
    char tmp[540];
    snprintf(tmp, sizeof tmp, "%s.tmp", file(slot_name(saveSlot)));
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, "v=1\nmap=3\nday=%.4f\nmoney=%d\nbank=%d\ngold=%d\nhp=%.1f\nhpmax=%.1f\neyemax=%.1f\nhpup=%d\neyeup=%d\n", G.day, P.money, G.bank, P.gold, P.hp, P.hpMax, P.eyeMax, P.hpUp, P.eyeUp);
    Vector2 pp = P.pos;
    fprintf(f, "pos=%.1f,%.1f\nammo=%d,%d,%d,%d\nknives=%d\ndynamite=%d\ntonics=%d\nslots=%d,%d\nmasked=%d\n", pp.x, pp.y, P.ammo[0], P.ammo[1], P.ammo[2], P.ammo[3], P.knives, P.dynamite, P.tonics, P.slot[0], P.slot[1], P.masked);
    for (int i = 0; i < WP_COUNT; i++) if (P.owned[i]) fprintf(f, "wpn=%d,%d\n", i, P.mag[i]);
    fprintf(f, "bags=%d,%d\n", P.satchel, P.backpack);
    for (int i = 0; i < MAX_INV; i++) if (P.inv[i].item) fprintf(f, "inv=%d,%d,%d\n", i, P.inv[i].item, P.inv[i].n);
    fprintf(f, "look=%d,%d,%d,%d\narmor=%d,%.1f\n", P.wear[WR_HAT], P.wear[WR_OUTFIT], P.wear[WR_MASK], P.wear[WR_FACE], P.armor, P.armorHp);
    for (int i = 0; i < WEAR_COUNT; i++) if (wear_owned(i)) fprintf(f, "wear=%d\n", i);
    trailer_save(f);
    if (G.gateBlown) fprintf(f, "gate=1\n");
    // 1.16.0: which country you're in; the cut trees and dug veins are the world in memory's, so they stay behind if you've just left it
    fprintf(f, "country=%d\novseen=%d\nochapter=%d\n", G.country, G.ovSeen, G.ochapter);
    if (worldCountry == G.country) resources_save(f);
    if (P.myHorse >= 0 && horses[P.myHorse].on) { Horse *h = &horses[P.myHorse]; fprintf(f, "horse=%d,%.1f,%.1f,%.1f\n", h->breed, h->pos.x, h->pos.y, h->hp); }
    if (P.myVeh >= 0 && veh[P.myVeh].on && veh[P.myVeh].dieT <= 0) { Vehicle *v = &veh[P.myVeh]; fprintf(f, "veh=%d,%.1f,%.1f,%.1f\n", v->kind, v->pos.x, v->pos.y, v->hp); }
    fprintf(f, "pardon=%d\n", G.pardonLoot);
    fprintf(f, "sightup=%d\nlampup=%d\nview=%d\n", P.sightUp, P.lampUp, P.viewLvl);
    fprintf(f, "chapter=%d\nhonor=%d\nlawearned=%d\nloot=%d\nkills=%d\ncaptures=%d\nheists=%d\nprice=%.1f\nhints=%u\nplaytime=%.0f\ndeaths=%d\nwon=%d\nwarwagon=%d\n",
            G.chapter, G.honor, G.lawEarned, G.loot, G.kills, G.captures, G.heists, G.bounty, G.hints, G.playTime, G.deaths, G.won, G.warWagon);
    unsigned hb = 0, tb = 0, tb2 = 0;
    for (int i = 0; i < NHEIST; i++) if (G.heistDone[i]) hb |= 1u << i;
    for (int i = 0; i < NTOWN_MW; i++) if (towns[i].found) tb |= 1u << i;
    for (int i = NTOWN_MW; i < NTOWN; i++) if (towns[i].found) tb2 |= 1u << (i - NTOWN_MW);
    // the places you've found: the world in memory's from its pois, the other country's as they were left
    for (int k = 0; k < 4; k++) G.poiBits[worldCountry][k] = 0;
    for (int i = 0; i < npoi && i < 128; i++) if (pois[i].found) G.poiBits[worldCountry][i >> 5] |= 1u << (i & 31);
    const unsigned *mb = G.poiBits[0], *ob = G.poiBits[1];
    fprintf(f, "heistbits=%u\ntownbits=%u\ntownbits2=%u\npoibits=%u\npoibits2=%u\npoibits3=%u\npoibits4=%u\n", hb, tb, tb2, mb[0], mb[1], mb[2], mb[3]);
    fprintf(f, "opoibits=%u,%u,%u,%u\n", ob[0], ob[1], ob[2], ob[3]);
    fprintf(f, "contracts=%d,%d\n", G.contract[0], G.contract[1]);
    mapline_save(f);
    for (int i = 0; i < MAX_BOUNTY; i++) {
        Bounty *b = &bounties[i];
        if (b->state == BS_NONE) continue;
        int st = b->state == BS_ALIVE ? BS_ACTIVE : b->state;
        fprintf(f, "bounty=%d,%d,%d,%d,%d,%d,%d,%d,%.3f|%s|%s\n", i, st, b->tier, b->town, b->poi, b->story, b->sprType, b->reward, b->postedDay, b->name, b->crime ? b->crime : "");
    }
    for (int i = 0; i < MAX_BOUNTY; i++) if (bounties[i].hide) fprintf(f, "hidejob=%d\n", i);
    fprintf(f, "end=1\n");
    fclose(f);
    remove(file(slot_name(saveSlot)));
    char dst[540];
    snprintf(dst, sizeof dst, "%s", file(slot_name(saveSlot)));
    rename(tmp, dst);
    slot_remember();
}

int save_peek_country(void) {
    FILE *f = fopen(file(slot_name(saveSlot)), "r");
    if (!f) return 0;
    char line[400];
    int c = 0;
    while (fgets(line, sizeof line, f)) if (sscanf(line, "country=%d", &c) == 1) break;
    fclose(f);
    return c == 1 ? 1 : 0;
}

bool save_read(void) {
    FILE *f = fopen(file(slot_name(saveSlot)), "r");
    if (!f) return false;
    char line[400];
    bool end = false;
    int hbreed = -1, vkind = -1;
    Vector2 hp_ = {0, 0}, vp = {0, 0};
    float hhp = 0, vhp = 0;
    memset(P.owned, 0, sizeof P.owned);
    memset(P.inv, 0, sizeof P.inv);
    mapline_reset();
    P.satchel = P.backpack = false;
    if (P.myHorse >= 0) { horses[P.myHorse].on = false; P.myHorse = -1; }
    // a save from before the territory was spread out (map 1), or from before the North was opened (map 2):
    // the old country is the West now, so every position in it moves with the land
    saveScale = 1.6f;
    saveOff = (Vector2){WEST_X * TILE, WEST_Y * TILE};
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *v = eq + 1;
        int iv = atoi(v);
        float fv = (float)atof(v);
        if (!strcmp(line, "map")) { saveScale = iv >= 2 ? 1.f : 1.6f; saveOff = iv >= 3 ? (Vector2){0, 0} : (Vector2){WEST_X * TILE, WEST_Y * TILE}; }
        else if (!strcmp(line, "day")) { G.day = fv; G.clock = fmodf(G.day, 1) * 24; }
        else if (!strcmp(line, "money")) P.money = iv;
        else if (!strcmp(line, "bank")) G.bank = iv;
        else if (!strcmp(line, "gold")) P.gold = iv;
        else if (!strcmp(line, "hp")) P.hp = fv;
        else if (!strcmp(line, "hpmax")) P.hpMax = fv;
        else if (!strcmp(line, "eyemax")) { P.eyeMax = fv; P.eye = fv; }
        else if (!strcmp(line, "hpup")) P.hpUp = iv;
        else if (!strcmp(line, "eyeup")) P.eyeUp = iv;
        else if (!strcmp(line, "sightup")) P.sightUp = iv < 0 ? 0 : iv > 2 ? 2 : iv;
        else if (!strcmp(line, "lampup")) P.lampUp = iv < 0 ? 0 : iv > 2 ? 2 : iv;
        else if (!strcmp(line, "view")) P.viewLvl = iv;
        else if (!strcmp(line, "pos")) { sscanf(v, "%f,%f", &P.pos.x, &P.pos.y); P.pos = save_pt(P.pos); }
        else if (!strcmp(line, "ammo")) sscanf(v, "%d,%d,%d,%d", &P.ammo[0], &P.ammo[1], &P.ammo[2], &P.ammo[3]);
        else if (!strcmp(line, "knives")) P.knives = iv;
        else if (!strcmp(line, "dynamite")) P.dynamite = iv;
        else if (!strcmp(line, "tonics")) P.tonics = iv;
        else if (!strcmp(line, "slots")) sscanf(v, "%d,%d", &P.slot[0], &P.slot[1]);
        else if (!strcmp(line, "masked")) P.masked = iv != 0;
        else if (!strcmp(line, "trailer") || !strcmp(line, "tinv")) trailer_read(line, v);
        else if (!strcmp(line, "look")) { int a[4] = {0, 0, 0, 0}; sscanf(v, "%d,%d,%d,%d", &a[0], &a[1], &a[2], &a[3]); for (int k = 0; k < WR_COUNT; k++) if (a[k] >= 0 && a[k] < WEAR_COUNT && WEAR[a[k]].slot == k) P.wear[k] = (unsigned char)a[k]; }
        else if (!strcmp(line, "wear")) wear_give(iv);
        else if (!strcmp(line, "armor")) { int a = 0; float h = 0; sscanf(v, "%d,%f", &a, &h); if (a > 0 && a < ARMOR_COUNT && h > 0) { P.armor = (unsigned char)a; P.armorHp = fminf(h, ARMORS[a].hp); } }
        else if (!strcmp(line, "bags")) { int a = 0, b = 0; sscanf(v, "%d,%d", &a, &b); P.satchel = a != 0; P.backpack = b != 0; }
        else if (!strcmp(line, "cut")) { int x = 0, y = 0; float d = 0; if (sscanf(v, "%d,%d,%f", &x, &y, &d) == 3) resources_restore((int)roundf(x * saveScale + saveOff.x / TILE), (int)roundf(y * saveScale + saveOff.y / TILE), d); }
        else if (!strcmp(line, "inv")) { int i = 0, it = 0, n = 0; sscanf(v, "%d,%d,%d", &i, &it, &n); if (i >= 0 && i < MAX_INV && it > 0 && it < IT_COUNT && n > 0) { P.inv[i].item = (unsigned char)it; P.inv[i].n = (unsigned char)(n > ITEM[it].stack ? ITEM[it].stack : n); } }
        else if (!strcmp(line, "wpn")) { int w = 0, m = 0; sscanf(v, "%d,%d", &w, &m); if (w >= 0 && w < WP_COUNT) { P.owned[w] = true; P.mag[w] = m; } }
        else if (!strcmp(line, "horse")) { sscanf(v, "%d,%f,%f,%f", &hbreed, &hp_.x, &hp_.y, &hhp); hp_ = save_pt(hp_); }
        else if (!strcmp(line, "veh")) { sscanf(v, "%d,%f,%f,%f", &vkind, &vp.x, &vp.y, &vhp); vp = save_pt(vp); }
        else if (!strcmp(line, "chapter")) G.chapter = iv;
        else if (!strcmp(line, "gate")) G.gateBlown = iv != 0;
        else if (!strcmp(line, "honor")) G.honor = iv;
        else if (!strcmp(line, "lawearned")) G.lawEarned = iv;
        else if (!strcmp(line, "loot")) G.loot = iv;
        else if (!strcmp(line, "kills")) G.kills = iv;
        else if (!strcmp(line, "captures")) G.captures = iv;
        else if (!strcmp(line, "heists")) G.heists = iv;
        else if (!strcmp(line, "mline") || !strcmp(line, "mlp")) mapline_load(line, v);
        else if (!strcmp(line, "contracts")) { int a_ = 0, b_ = 0; sscanf(v, "%d,%d", &a_, &b_); G.contract[0] = (unsigned char)(a_ < 0 ? 0 : a_ > 3 ? 3 : a_); G.contract[1] = (unsigned char)(b_ < 0 ? 0 : b_ > 2 ? 2 : b_); }
        else if (!strcmp(line, "price")) G.bounty = fv;
        else if (!strcmp(line, "hints")) G.hints = (unsigned)strtoul(v, NULL, 10);
        else if (!strcmp(line, "playtime")) G.playTime = fv;
        else if (!strcmp(line, "deaths")) G.deaths = iv;
        else if (!strcmp(line, "won")) G.won = iv != 0;
        else if (!strcmp(line, "warwagon")) G.warWagon = iv != 0;
        else if (!strcmp(line, "pardon")) G.pardonLoot = iv;
        else if (!strcmp(line, "heistbits")) { for (int i = 0; i < NHEIST; i++) G.heistDone[i] = (iv >> i) & 1; }
        else if (!strcmp(line, "townbits")) { unsigned u = (unsigned)strtoul(v, NULL, 10); for (int i = 0; i < NTOWN_MW; i++) towns[i].found = (u >> i) & 1; }
        else if (!strcmp(line, "townbits2")) { unsigned u = (unsigned)strtoul(v, NULL, 10); for (int i = NTOWN_MW; i < NTOWN; i++) towns[i].found = (u >> (i - NTOWN_MW)) & 1; }
        else if (!strcmp(line, "poibits")) G.poiBits[0][0] = (unsigned)strtoul(v, NULL, 10);
        else if (!strcmp(line, "poibits2")) G.poiBits[0][1] = (unsigned)strtoul(v, NULL, 10);
        else if (!strcmp(line, "poibits3")) G.poiBits[0][2] = (unsigned)strtoul(v, NULL, 10);
        else if (!strcmp(line, "poibits4")) G.poiBits[0][3] = (unsigned)strtoul(v, NULL, 10);
        else if (!strcmp(line, "opoibits")) sscanf(v, "%u,%u,%u,%u", &G.poiBits[1][0], &G.poiBits[1][1], &G.poiBits[1][2], &G.poiBits[1][3]);
        else if (!strcmp(line, "country")) G.country = iv == 1 ? 1 : 0;
        else if (!strcmp(line, "ovseen")) G.ovSeen = iv != 0;
        else if (!strcmp(line, "ochapter")) G.ochapter = iv;
        else if (!strcmp(line, "bounty")) {
            int i = 0, st = 0, tier = 0, town = 0, poi = 0, story = 0, spr_ = 0, rew = 0;
            float pd = 0;
            char *bar1 = strchr(v, '|');
            if (!bar1) continue;
            *bar1 = 0;
            char *nm = bar1 + 1, *bar2 = strchr(nm, '|');
            if (!bar2) continue;
            *bar2 = 0;
            if (sscanf(v, "%d,%d,%d,%d,%d,%d,%d,%d,%f", &i, &st, &tier, &town, &poi, &story, &spr_, &rew, &pd) < 9 || i < 0 || i >= MAX_BOUNTY || spr_ < 0 || spr_ >= AT_COUNT) continue;
            Bounty *b = &bounties[i];
            b->state = (unsigned char)st; b->tier = (unsigned char)tier; b->town = (unsigned char)town; b->poi = (unsigned char)poi; b->story = (unsigned char)story;
            b->sprType = (unsigned char)spr_; b->reward = (short)rew; b->postedDay = pd; b->actor = -1; b->spawn0 = -1;
            snprintf(b->name, sizeof b->name, "%s", nm);
            snprintf(crimeStore[i], sizeof crimeStore[i], "%s", bar2 + 1);
            b->crime = crimeStore[i];
        }
        else if (!strcmp(line, "hidejob")) { int i = atoi(v); if (i >= 0 && i < MAX_BOUNTY) bounties[i].hide = true; }
        else if (!strcmp(line, "end")) end = true;
    }
    fclose(f);
    if (!end) return false;
    for (int i = 0; i < npoi && i < 128; i++) pois[i].found = (G.poiBits[worldCountry][i >> 5] >> (i & 31)) & 1;
    inv_tidy();
    mapline_tidy();
    if (P.viewLvl < 0 || P.viewLvl > P.sightUp) P.viewLvl = P.sightUp;
    // guns off bounties already brought in before those guns existed
    for (int c = 0; c < G.chapter && c < NCHAPTER; c++) give_gun(STORY_GUN[c], false);
    if (P.slot[0] < 0 || P.slot[0] >= WP_COUNT || !P.owned[P.slot[0]]) { P.slot[0] = WP_RUSTY; P.owned[WP_RUSTY] = true; }
    if (P.slot[1] >= WP_COUNT || (P.slot[1] >= 0 && !P.owned[P.slot[1]])) P.slot[1] = -1;
    P.hp = clampf(P.hp, 10, P.hpMax);
    P.pos = find_free(P.pos, 120);
    if (blocked_at(P.pos, 4)) {   // the world has grown a hill where you stood: wake up in the nearest town
        int t = nearest_town(P.pos, false);
        P.pos = find_free((Vector2){towns[t].x * TILE + 8.f, towns[t].y * TILE + 8.f}, 160);
    }
    if (hbreed >= 0 && hbreed < NBREED) { P.myHorse = horse_spawn(hbreed, find_free(hp_, 80), HO_PLAYER); if (P.myHorse >= 0 && hhp > 1) horses[P.myHorse].hp = hhp; }
    if (vkind >= 0 && vkind < VK_COUNT && vkind != VK_COACH) { P.myVeh = veh_spawn(vkind, find_free(vp, 80), 1); if (P.myVeh >= 0 && vhp > 1) veh[P.myVeh].hp = vhp; }
    return true;
}

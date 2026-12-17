#include "game.h"

void upd_boot(void);
void upd_start(void);
int upd_state(void);
const char *upd_remote(void);
void upd_restart(void);
static const char VERSION_MARK[] = "DGVERSION:" GAME_VERSION ":END";
const char *upd_local_version(void) { return VERSION_MARK + 10; }
enum { U_IDLE, U_CHECKING, U_UPTODATE, U_DOWNLOADING, U_READY, U_FAILED, U_OFFLINE };

Game G;
Vector2 mouseW, mouseV, mouseWV;   // the mouse in the world, on the UI layer, and on the world layer
float gtime;
bool testFire, inputLock;
float frameDt;
bool quitReq;
static float updReadyT;
static const char *testMode, *testShot;
static int testFrames, testFrame;
Vector2 testMove;

const char *upd_status_text(Color *c) {
    static char b[96];
    switch (upd_state()) {
    case U_CHECKING: *c = rgba(190, 170, 150, 255); return "Checking for updates...";
    case U_UPTODATE: *c = rgba(120, 220, 120, 255); return "Up to date";
    case U_DOWNLOADING: *c = rgba(255, 210, 90, 255); snprintf(b, sizeof b, "Downloading v%s...", upd_remote()); return b;
    case U_READY: *c = rgba(120, 220, 120, 255); snprintf(b, sizeof b, "v%s downloaded - restarting...", upd_remote()); return b;
    case U_FAILED: *c = rgba(255, 120, 120, 255); return "Update failed (will retry next launch)";
    case U_OFFLINE: *c = rgba(190, 170, 150, 255); return "Offline";
    default: *c = rgba(190, 170, 150, 255); return "";
    }
}

void update_camera(float dt, bool snap) {
    Vector2 look = {(mouseWV.x - WVW / 2.f) * 0.2f, (mouseWV.y - WVH / 2.f) * 0.2f};
    if (ui_blocking()) look = (Vector2){0, 0};
    Vector2 lead = {0, 0};
    if (P.horse >= 0) lead = Vector2Scale(horses[P.horse].vel, 0.32f);
    if (P.veh >= 0) lead = Vector2Scale(veh[P.veh].dir, veh[P.veh].spd * 0.36f);
    Vector2 tgt = {P.pos.x + look.x + lead.x - WVW / 2.f, P.pos.y - 8 + look.y + lead.y - WVH / 2.f};
    if (snap) cam = tgt;
    else {
        float k = clampf(dt * 7, 0, 1);
        cam.x += (tgt.x - cam.x) * k;
        cam.y += (tgt.y - cam.y) * k;
    }
    cam.x = clampf(cam.x, 0, WORLD_W - WVW);
    cam.y = clampf(cam.y, 0, WORLD_H - WVH);
}

void draw_entity(int kind, int idx) {
    switch (kind) {
    case DK_ACTOR: actor_draw(&act[idx]); break;
    case DK_HORSE: horse_draw(&horses[idx], -1, false); break;
    case DK_VEH: veh_draw(&veh[idx]); break;
    case DK_PLAYER: player_draw(); break;
    case DK_ROOF: roof_draw(idx); break;
    case DK_DYN: dyn_draw(idx); break;
    case DK_TRAILER: trailer_draw(); break;
    case DK_TRAIN: train_car_draw(idx); break;
    case DK_FREIGHT: freight_draw_ground(idx); break;
    }
}

static void intro_done(void) {
    ui_banner("DRY GULCH", "Meerwood Country, 1899");
    ui_hint(0, "WASD move - Mouse aim - LMB shoot - R reload - E interact / mount");
}

static void reset_state(void) {
    loops_hush();
    memset(&G, 0, sizeof G);
    G.timeScale = 1;
    G.day = 8 / 24.f;
    G.clock = 8;
    G.curTown = G.lastTown = -1;
    G.coachA = G.coachB = -1;
    actors_clear();
    memset(bul, 0, sizeof bul);
    memset(pick, 0, sizeof pick);
    memset(part, 0, sizeof part);
    memset(dnum, 0, sizeof dnum);
    trains_reset();
    traffic_reset();
    taxi_reset();
    freight_reset();
    plow_reset();
    mapline_reset();
}

// ---------------------------------------------------------------- the loading screen
// New Game and Continue wipe the slate, then make the world a slice per frame behind the loading screen; when it's
// made the screen fades to black and the game picks up from there.
static int loadMode = -1;   // 0 a new game, 1 the saved one
static float loadP, loadShow;
static const char *loadLbl;
static bool loadDone, loadCross, crossReq;
static int loadTip;

static void load_begin(int mode) {
    float tt = G.titleT;
    reset_state();
    G.titleT = tt;
    G.country = mode == 1 ? save_peek_country() : 0;
    world_gen_begin();
    loadMode = mode;
    loadP = loadShow = 0;
    loadLbl = NULL;
    loadDone = false;
    loadTip = rand();
    G.state = ST_LOAD;
    G.fade = 0; G.fadeDir = 0;
}

static void new_game_start(void) {
    G.state = ST_PLAY;
    G.newGame = true;
    board_refresh(-1, true);
    save_write();
    update_camera(0, true);
    G.fade = 1; G.fadeDir = -1;
    static const char *L[] = {
        "Three weeks back the Vulture Gang hit the Dry Gulch bank. Sheriff Tom Holt tried to stop them. They left him in the street.",
        "He taught you everything you know about a gun and most of what you know about being decent.",
        "His daughter Abby wears the star now, and she is hiring. Or you could just take what you want. Nobody out here will stop you but the law.",
    };
    dialog("", -1, L, 3, intro_done);
    music_sticky(CUE_INTRO);
}

static bool cont_start(void) {
    if (!save_read()) return false;
    world_map_refresh();
    G.state = ST_PLAY;
    spawnNow = true;
    for (int k = 0; k < WR_COUNT; k++) wear_give(P.wear[k]);
    wardrobe_apply();
    story_spawn_check();
    update_camera(0, true);
    G.fade = 1; G.fadeDir = -1;
    return true;
}

static void load_finish(void) {
    weather_reset();
    quests_init();
    trailer_reset();
    player_new();
    int mode = loadMode;
    loadMode = -1;
    if (mode == 1 && !cont_start()) { load_begin(0); return; }   // a save that won't read starts a new game instead
    if (mode == 0) new_game_start();
    if (loadCross) {
        loadCross = false;
        if (G.country) {
            ui_banner("OVERLAND COUNTRY", "Snow country. Mind the ice.");
            if (!G.ovSeen) { G.ovSeen = true; ui_hint(35, "Snow slows everyone down, and ice is slippery under hoof, wheel and boot. Ordinary motors bog down in deep snow: keep them moving, or buy a snowmobile, a snow buggy or a dog sled up here."); }
        } else ui_banner("MEERWOOD COUNTRY", "Back where it's warm.");
        sfx(SFX_fanfare, 0.35f, 0.9f);
        save_write();
    }
}

// The tunnel: whatever can't come through stays behind, your horse, your motor and your cart come with you, and the
// game saves on the far side and loads there, behind the loading screen.
void country_cross(void) {
    if (crossReq || P.dead || G.state != ST_PLAY || P.train >= 0) return;
    if (P.carry >= 0 || trailer_men() > 0) { static float said; if (gtime - said > 3) { said = gtime; ui_msg("Nobody takes a prisoner through the tunnel. Turn them in on this side first."); } return; }
    crossReq = true;
}
static void cross_now(void) {
    int to = !worldCountry;
    if (freight_active()) freight_abandon();
    if (plow_active()) plow_abandon();
    if (P.veh >= 0) player_exit_veh();
    if (P.horse >= 0) player_dismount();
    G.country = to;
    Vector2 at = tunnel_exit(to);
    P.pos = at;
    if (P.myHorse >= 0 && horses[P.myHorse].on) horses[P.myHorse].pos = (Vector2){at.x - 26, at.y + 12};
    if (P.myVeh >= 0 && veh[P.myVeh].on) veh[P.myVeh].pos = (Vector2){at.x + 30, at.y + 34};
    trailer_carry_to((Vector2){at.x - 30, at.y + 40});
    save_write();
    load_begin(1);
    loadCross = true;
}


// some of the making each frame, as much as fits in a slice; done, it fades out and starts the game
static void load_update(void) {
    if (!loadDone) {
        double t0 = GetTime();
        do loadP = world_gen_step(&loadLbl); while (loadP < 1 && GetTime() - t0 < 0.02);
        if (loadP >= 1) { loadDone = true; G.fadeDir = 1; }
    } else if (G.fade >= 1) load_finish();
    loadShow += (loadP - loadShow) * clampf(frameDt * 10, 0, 1);
    if (loadDone && G.fade > 0.6f) loadShow = 1;
}

// the tests skip the screen: make it all at once
static void load_now(void) {
    while (G.state == ST_LOAD) {
        while (world_gen_step(NULL) < 1) {}
        load_finish();
    }
}

void game_new(void) { load_begin(0); }
void game_continue(void) { load_begin(1); }

static bool behind_cliff(Vector2 p) {
    int ty = (int)floorf(p.y / TILE);
    if (ty + 1 >= MAP_H || ty < 0) return false;
    for (int dx = -5; dx <= 5; dx += 5) {
        int tx = (int)floorf((p.x + dx) / TILE);
        if (tx >= 0 && tx < MAP_W && wal[ty + 1][tx] == W_CLIFF && wal[ty][tx] != W_CLIFF) return true;
    }
    return false;
}

static void test_setup(void) {
    const char *e;
    if (strstr(testMode, "cont")) game_continue(); else game_new();
    load_now();
    G.ui = UI_NONE; G.dlgN = 0; G.fade = 0; G.fadeDir = 0;
    if ((e = getenv("DG_POS"))) { float x = 0, y = 0; sscanf(e, "%f,%f", &x, &y); P.pos = (Vector2){x * TILE + 8, y * TILE + 8}; if (P.myHorse >= 0) horses[P.myHorse].pos = (Vector2){P.pos.x + 20, P.pos.y}; }
    if ((e = getenv("DG_CLOCK"))) { G.day = (float)atof(e) / 24.f; G.clock = (float)atof(e); }
    if ((e = getenv("DG_MONEY"))) P.money = atoi(e);
    if ((e = getenv("DG_CH"))) G.chapter = atoi(e);
    if ((e = getenv("DG_HEAT"))) { G.heat = atoi(e); G.bounty = 200; G.seenT = 5; }
    if (strstr(testMode, "mount") && P.myHorse >= 0) { horses[P.myHorse].pos = P.pos; player_mount(P.myHorse); }
    if (strstr(testMode, "guns")) { for (int i = 0; i < WP_COUNT; i++) give_weapon(i); P.ammo[0] = P.ammo[1] = P.ammo[2] = P.ammo[3] = 200; P.dynamite = 9; P.knives = 9; P.slot[0] = WP_PEACEMAKER; P.slot[1] = WP_REPEATER; }
    if ((e = getenv("DG_GEAR"))) {
        int g = atoi(e);
        static const int SIDE[5] = {WP_RUSTY, WP_CATTLEMAN, WP_SCHOFIELD, WP_PEACEMAKER, WP_GOLDEN}, LONG[5] = {-1, WP_VARMINT, WP_REPEATER, WP_BOLT, WP_LONGTOM};
        if (g < 0) g = 0;
        if (g > 4) g = 4;
        give_weapon(SIDE[g]);
        if (LONG[g] >= 0) give_weapon(LONG[g]);
        P.wcur = 0;
        P.ammo[0] = 60 + g * 30; P.ammo[1] = g * 30; P.ammo[2] = g * 12;
        P.tonics = 1 + g; P.dynamite = g >= 2 ? 3 + g : 0;
        P.hpUp = g; P.hpMax = 100 + 12 * g; P.hp = P.hpMax;
    }
    if (strstr(testMode, "car")) { int v = veh_spawn(VK_RUNABOUT, find_free((Vector2){P.pos.x + 30, P.pos.y}, 60), 1); if (strstr(testMode, "drive")) player_enter_veh(v); }
    if (strstr(testMode, "fire")) testFire = true;
    if (strstr(testMode, "story")) story_spawn_check();
    update_camera(0, true);
    spawnNow = true;
    spawns_update();
}

void test_cmd(const char *c);
void test_bot(void);
extern Vector2 testAimW;
extern bool testAimOn;

int main(void) {
    upd_boot();
    settings_read();
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, GAME_NAME);
    if (getenv("DG_WIN")) { int ww = 1280, wh = 720; sscanf(getenv("DG_WIN"), "%dx%d", &ww, &wh); SetWindowSize(ww, wh); }
    SetWindowMinSize(480, 270);
    SetExitKey(KEY_NULL);
    SetTargetFPS(144);
    gfx_init();
    {
        Image ic = LoadImageFromTexture(atlas);
        const SprRect *s = &SPR[SP_C_PLAYER];
        ImageCrop(&ic, (Rectangle){(float)s->x, (float)s->y, (float)s->w, (float)s->h});
        ImageResizeNN(&ic, 64, 64);
        ImageFormat(&ic, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        SetWindowIcon(ic);
        UnloadImage(ic);
    }
    audio_init();
    upd_start();
    settings_apply();
    HideCursor();
    G.state = ST_TITLE;
    G.timeScale = 1;
    G.fade = 1; G.fadeDir = -1;
    G.clock = 17.8f;
    srand(getenv("DG_SEED") ? (unsigned)atoi(getenv("DG_SEED")) : (unsigned)time(NULL));
    music_init();
    testMode = getenv("DG_TEST");
    testShot = getenv("DG_SHOT");
    testFrames = getenv("DG_FRAMES") ? atoi(getenv("DG_FRAMES")) : 90;
    if (testMode && strncmp(testMode, "title", 5)) test_setup();
    if (testMode && getenv("DG_FAST")) SetTargetFPS(0);
    if (testMode && getenv("DG_RT")) SetTargetFPS(60);
    while (!WindowShouldClose() && !quitReq) {
        float dt = GetFrameTime();
        if (dt > 1 / 30.f) dt = 1 / 30.f;
        if (testMode) dt = 1 / 60.f;
        frameDt = dt;
        // a click or E that closed a menu must not also fire a shot or start a hold action
        if (G.state != ST_PLAY || ui_blocking()) inputLock = true;
        gtime += dt;
        gfx_resize();
        Vector2 m = GetMousePosition();
        mouseV = (Vector2){m.x / USCALE, m.y / USCALE};
        mouseWV = (Vector2){m.x / WSCALE, m.y / WSCALE};
        { extern bool testMouseVOn; extern Vector2 testMouseV; if (testMouseVOn) mouseV = testMouseV; }
        if (testMode && getenv("DG_AIM")) { float ax = 0, ay = 0; sscanf(getenv("DG_AIM"), "%f,%f", &ax, &ay); mouseWV = (Vector2){WVW / 2.f + ax, WVH / 2.f + ay}; }
        if (testMode && strstr(testMode, "bot") && G.state != ST_TITLE) test_bot();
        { extern bool testPlowAuto; if (testPlowAuto && G.state == ST_PLAY) plow_autodrive(); }
        if (testAimOn) mouseWV = (Vector2){testAimW.x - cam.x, testAimW.y - cam.y};
        mouseW = (Vector2){mouseWV.x + cam.x, mouseWV.y + cam.y};
        if (kpress(KEY_F11)) { SV.fullscreen = !SV.fullscreen; settings_apply(); settings_write(); }
        if (upd_state() == U_READY) {
            updReadyT += dt;
            if (updReadyT > 1.2f && (G.state == ST_TITLE || G.paused)) { if (G.state == ST_PLAY) save_write(); upd_restart(); }
        }
        if (crossReq && G.state == ST_PLAY) { crossReq = false; cross_now(); }
        if (G.state == ST_TITLE) {
            G.day += dt / 600.f;
        } else if (G.state == ST_LOAD) {
            load_update();
        } else if (G.state == ST_PLAY) {
            if (kpress(KEY_ESCAPE) && !G.devOpen) {
                if (G.ui != UI_NONE && G.ui != UI_DIALOG) ui_close();
                else if (G.ui == UI_NONE) { G.paused = !G.paused; G.menuSel = 0; G.menuPage = 0; sfx(G.paused ? SFX_pause_in : SFX_pause_out, 0.5f, 1); }
            }
            if (!G.paused) {
                G.playTime += dt;
                G.timeScale += ((P.deadeye ? 0.32f : 1.f) - G.timeScale) * clampf(dt * 12, 0, 1);
                float wdt = dt * G.timeScale;
                if (G.hitStop > 0) { G.hitStop -= dt; wdt = 0; }
                if (!ui_blocking()) {
                    G.day += wdt / 840.f;
                    G.clock = fmodf(G.day, 1.f) * 24.f;
                    player_update(P.deadeye ? dt * 0.8f : dt);
                    world_update(wdt);
                    flow_update(wdt);
                    spawns_update();
                    actors_update(wdt);
                    horses_update(wdt);
                    vehs_update(wdt);
                    caravans_update(wdt);
                    traffic_update(wdt);
                    taxi_update(wdt);
                    freight_update(wdt);
                    plow_update(wdt);
                    trains_update(wdt);
                    bullets_update(wdt);
                    pickups_update(wdt);
                    law_update(wdt);
                    quests_update(wdt);
                    resources_update(wdt);
                    cave_dark_update(wdt);
                    trailer_update(wdt);
                    wild_update(wdt);
                    if (G.combatT > 0) G.combatT -= dt;
                    if (G.bossT > 0) G.bossT -= dt;
                    G.saveT += dt;
                    if (G.saveT > 45 && G.heat == 0 && G.combatT <= 0 && !P.dead) { G.saveT = 0; save_write(); }
                } else if (G.duel) duel_update(dt);
                parts_update(wdt);
                weather_update(dt);
                snow_update(dt);
                muzzles_update(dt);
                dnums_update(dt);
                ui_update();
            }
            G.shake *= powf(0.001f, dt);
            if (G.flashT > 0) G.flashT -= dt;
            update_camera(dt, false);
        }
        if (G.fadeDir) {
            G.fade = clampf(G.fade + G.fadeDir * dt * 2.2f, 0, 1);
            if ((G.fadeDir > 0 && G.fade >= 1) || (G.fadeDir < 0 && G.fade <= 0)) G.fadeDir = 0;
        }
        music_think(dt);
        music_update(dt);
        loops_update(dt);

        gfx_begin_world();
        sight_update();
        if (G.state == ST_TITLE) {
            ui_title(dt);
        } else if (G.state == ST_LOAD) {
            ui_loading(dt, loadShow, loadLbl, loadTip, G.country);
        } else {
            for (int i = 0; i < MAX_ACT; i++) {
                Actor *a = &act[i];
                if (!a->on || a->state == AS_CARRIED || !on_screen(a->pos, 60)) continue;
                if (train_actor_hidden(i) || !sight_actor(i) || a->drive >= 0 || a->ride >= 0) continue;
                dq_add(DK_ACTOR, i, a->pos.y + (a->state == AS_DEAD || a->state == AS_TIED || a->state == AS_DOWN ? -6 : 0));
            }
            for (int i = 0; i < MAX_HORSE; i++)
                if (horses[i].on && horses[i].rider == -1 && on_screen(horses[i].pos, 60) && sight_body(horses[i].pos, 7)) dq_add(DK_HORSE, i, horses[i].pos.y);
            for (int i = 0; i < MAX_VEH; i++)
                if (veh[i].on && i != P.veh && on_screen(veh[i].pos, 80) && sight_body(veh[i].pos, 12)) dq_add(DK_VEH, i, veh[i].pos.y);
            if (TRL.on && on_screen(TRL.pos, 60)) dq_add(DK_TRAILER, 0, TRL.pos.y - 1);
            trains_queue();
            dyn_queue();
            freight_queue();
            dq_add(DK_PLAYER, 0, P.train >= 0 ? train_rider_key() : P.pos.y);
            world_draw();
            // anyone standing behind a mesa shows through as a faint silhouette
            if (!P.dead && behind_cliff(P.pos)) { ghost_begin(rgba(44, 26, 48, 150)); player_draw(); ghost_end(); }
            for (int i = 0; i < MAX_ACT; i++) {
                Actor *a = &act[i];
                if (!a->on || !a->alive || a->state == AS_CARRIED || !on_screen(a->pos, 30) || !behind_cliff(a->pos) || train_actor_hidden(i) || !sight_actor(i)) continue;
                ghost_begin(actor_hostile(a) ? rgba(140, 20, 30, 150) : rgba(60, 50, 70, 110));
                actor_draw(a);
                ghost_end();
            }
            bullets_draw();
            parts_draw();
            muzzles_draw();
            Color amb;
            float al = day_light(&amb);
            world_lights();
            if (cave_dark() > 0.02f && !P.dead) {
                float ck = cave_dark(), fl = 0.94f + 0.06f * sinf(gtime * 9.1f);
                light_add(P.pos.x, P.pos.y - 8, 150 * fl * (1 + 0.45f * P.lampUp), rgba((int)(255 * ck), (int)(222 * ck), (int)(168 * ck), 255));
            }
            gfx_lighting(al, amb);
            gfx_draw_glows();
            weather_draw(al);
            for (int i = 0; i < MAX_ACT; i++) if (act[i].on && on_screen(act[i].pos, 30) && !train_actor_hidden(i) && sight_actor(i)) actor_overlay(&act[i]);
            dnums_draw();
            if (G.state == ST_PLAY && P.masked && !P.dead && P.wear[WR_MASK] < WEAR_COUNT) {
                int mk = WEAR[P.wear[WR_MASK]].a;
                if (mk == MK_SACK) gfx_face_overlay(0);
                else if (mk == MK_GAS) gfx_face_overlay(1);
            }
            gfx_begin_ui();
            ui_hud();
            ui_draw();
            if (G.state == ST_DEAD) ui_dead();
            if (G.state == ST_END) ui_end();
            if (G.paused) ui_pause();
            ui_dev();
        }
        gfx_begin_ui();
        ui_overlay();
        ui_cursor();
        gfx_present();

        if (testMode) {
            testFrame++;
            test_input_end();
            const char *e = getenv("DG_DO");
            if (e) {
                static char buf[8192];
                snprintf(buf, sizeof buf, "%s", e);
                for (char *tok = strtok(buf, ";"); tok; tok = strtok(NULL, ";")) {
                    int f = 0, n = 0;
                    if (sscanf(tok, "%d:%n", &f, &n) >= 1 && f == testFrame) test_cmd(tok + n);
                }
            }
            for (int ev = 0; ev < 2; ev++)   // DG_EVERY=N:cmd|cmd runs those every N frames
                if ((e = getenv(ev ? "DG_EVERY2" : "DG_EVERY"))) {
                    int n = 0, k = 0;
                    if (sscanf(e, "%d:%n", &n, &k) >= 1 && n > 0 && k > 0 && testFrame % n == 0) {
                        static char eb[512];
                        snprintf(eb, sizeof eb, "%s", e + k);
                        for (char *c = eb, *bar; c && *c; c = bar ? bar + 1 : NULL) { bar = strchr(c, '|'); if (bar) *bar = 0; test_cmd(c); }
                    }
                }
            if ((e = getenv("DG_DUELBOT"))) { static int fired; if (G.duel == 2 && G.duelT > atoi(e) / 60.f && !fired) { test_cmd("click"); fired = 1; } if (G.duel != 2) fired = 0; }
            if ((e = getenv("DG_SHOTS"))) {
                char key[16], buf[256];
                snprintf(buf, sizeof buf, ",%s,", e);
                snprintf(key, sizeof key, ",%d,", testFrame);
                if (strstr(buf, key)) TakeScreenshot(TextFormat("shot_%04d.png", testFrame));
            }
            if (testFrame == testFrames && testShot) TakeScreenshot(testShot);
            if (testFrame > testFrames) break;
        }
    }
    if (G.state == ST_PLAY && !testMode) save_write();
    CloseWindow();
    return 0;
}

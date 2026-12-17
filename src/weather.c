// Weather. In Overland it snows nearly all the time, with a clear spell now and then and the odd blizzard that
// whites out the country: you see less, and so does everybody else. In Meerwood it rains now and then, harder up in
// the green North than down in the desert, and once in a while a thunderstorm rolls through.
#include "game.h"

enum { WX_CLEAR, WX_LIGHT, WX_HEAVY, WX_STORM };
static int wk = WX_CLEAR, forced = -1;
static float wT, wAmt, wStorm, thunderT, boomT, boomVol, locK = 1, locStorm;
// the far north keeps its own weather: it snows hard up there whatever the rest of the country is doing, and the
// blizzards come one after another with only a short lull between
static float nT, nLvl, locFar;
static bool nOn;

#define NFLAKE 1500
typedef struct { float x, y, z, ph; } Flake;
static Flake fl[NFLAKE];
#define NSHEET 16
#define NWISP 140
typedef struct { float x, y, w, h, z, a; } Sheet;   // a sheet of blowing snow, and the low wisps whipping along the ground
static Sheet sh_[NSHEET], wisp[NWISP];
static bool flInit;
static Vector2 lastCam;
static Texture2D fogTex;

// the wind comes in gusts: a slow swell and a quicker flutter, 0.35 .. 1.3
static float gust(void) {
    float t = gtime;
    return clampf(0.8f + 0.35f * sinf(t * 0.53f) * sinf(t * 0.21f + 1.1f) + 0.15f * sinf(t * 1.7f + 0.4f) * sinf(t * 0.9f), 0.35f, 1.3f);
}

void weather_reset(void) {
    wk = worldCountry ? WX_LIGHT : WX_CLEAR;
    wT = frange(60, 140);
    wAmt = worldCountry ? 0.35f : 0;
    wStorm = 0;
    thunderT = frange(6, 14);
    boomT = 0;
    forced = -1;
    nOn = false; nT = frange(20, 60); nLvl = 0;
}

// how far into the far north a spot lies: nothing short of the icefields, all of it at the top of the country
static float far_north(int tx, int ty) {
    if (!worldCountry || forced >= 0) return 0;
    float t = clampf((ov_snow(tx, ty) - 0.86f) / 0.12f, 0, 1);
    return t * t * (3 - 2 * t);
}

static void pick_next(void) {
    int r = rand() % 100;
    if (worldCountry) {
        // snowing is the rule: a break now and then, a blizzard once in a while
        wk = r < 14 ? WX_CLEAR : r < 58 ? WX_LIGHT : r < 86 ? WX_HEAVY : WX_STORM;
        wT = wk == WX_CLEAR ? frange(50, 120) : wk == WX_LIGHT ? frange(120, 260) : wk == WX_HEAVY ? frange(90, 200) : frange(60, 130);
    } else {
        wk = r < 70 ? WX_CLEAR : r < 86 ? WX_LIGHT : r < 95 ? WX_HEAVY : WX_STORM;
        wT = wk == WX_CLEAR ? frange(150, 360) : frange(70, 170);
    }
}

// how much of the weather reaches this spot: the snow is thinner down in Overland's green valleys, and blizzards only
// blow up where the winter is; the rain is scarcer in the desert and scarcer still in the dunes
static void local_k(void) {
    int tx = (int)(P.pos.x / TILE), ty = (int)(P.pos.y / TILE);
    if (worldCountry) {
        float s = ov_snow(tx, ty);
        locK = clampf(0.45f + s * 1.2f, 0.45f, 1);
        locStorm = clampf((s - 0.32f) / 0.3f, 0, 1);
        locFar = far_north(tx, ty);
    } else {
        locFar = 0;
        int z = zone_of(tx, ty);
        locK = z == Z_DUNES ? 0.35f : z == Z_WEST || z == Z_GRAND ? 0.75f : 1;
        locStorm = locK;
    }
}

bool weather_snow(void) { return worldCountry != 0; }
float weather_amount(void) { return fmaxf(wAmt * locK, locFar * (0.8f + 0.2f * nLvl)); }
float weather_storm(void) { return fmaxf(wStorm * locStorm, locFar * nLvl); }
// how far you can see through it, in world pixels (a long way, unless a blizzard is on)
float weather_vis(void) {
    float s = weather_storm();
    if (worldCountry) return s < 0.02f ? 1e9f : 2200 - (2200 - 215) * s;
    return s < 0.02f ? 1e9f : 2200 - (2200 - 460) * s;
}
// how far everybody else can see, as a share of a clear day
float weather_ai_sight(void) {
    float s = weather_storm(), a = weather_amount();
    if (worldCountry) return 1 - 0.55f * s - 0.08f * a;
    return 1 - 0.25f * s - 0.06f * a;
}
// how grey the day is
// how hard the wind is blowing where you are, 0 .. ~1.3 in a blizzard's gusts
float weather_wind(void) {
    if (cave_dark() > 0.5f) return 0;
    return worldCountry ? weather_amount() * 0.25f + weather_storm() * 0.8f * gust() : weather_storm() * 0.55f * gust() + weather_amount() * 0.08f;
}
float weather_overcast(void) { return clampf(weather_amount() * 0.6f + weather_storm() * 0.5f, 0, 1); }
const char *weather_name(void) {
    float a = weather_amount(), s = weather_storm();
    if (worldCountry) return s > 0.5f ? "Blizzard" : a > 0.5f ? "Heavy snow" : a > 0.12f ? "Snow" : "Clear";
    return s > 0.5f ? "Thunderstorm" : a > 0.5f ? "Rain" : a > 0.12f ? "Showers" : "Clear";
}
void weather_force(int k) { forced = k; wk = k; wT = 600; }
void weather_north(int on) { nOn = on; nT = on ? 150 : 60; nLvl = on ? 1 : 0; }   // tests

void weather_update(float dt) {
    if (G.state != ST_PLAY) return;
    if (forced < 0 && (wT -= dt) <= 0) pick_next();
    if (worldCountry) {
        if ((nT -= dt) <= 0) { nOn = !nOn; nT = nOn ? frange(80, 170) : frange(25, 70); }
        nLvl += ((nOn ? 1.f : 0.f) - nLvl) * clampf(dt * 0.1f, 0, 1);
    }
    float tgt = wk == WX_CLEAR ? 0 : wk == WX_LIGHT ? 0.4f : wk == WX_HEAVY ? 0.75f : 1;
    wAmt += (tgt - wAmt) * clampf(dt * (forced >= 0 ? 2 : 0.12f), 0, 1);
    wStorm += ((wk == WX_STORM ? 1.f : 0.f) - wStorm) * clampf(dt * (forced >= 0 ? 2 : 0.09f), 0, 1);
    local_k();
    // what it sounds like: rain on everything, the wind in a blizzard; quieter indoors
    bool under = P.inside || cave_dark() > 0.5f;
    float muff = under ? 0.35f : 1;
    if (worldCountry) loop_at(LP_wind, 1, P.pos, (weather_amount() * 0.18f + weather_storm() * 0.75f * gust()) * muff, 0.85f + weather_storm() * 0.15f + 0.12f * (gust() - 0.8f));
    else {
        loop_at(LP_rain, 1, P.pos, weather_amount() * 0.55f * muff, 1);
        loop_at(LP_wind, 1, P.pos, weather_storm() * 0.3f * muff, 1.1f);
        // thunder: the flash, then the crack a moment later
        if (weather_storm() > 0.4f && (thunderT -= dt) <= 0) {
            thunderT = frange(7, 22);
            if (cave_dark() < 0.5f) { G.flashT = 0.12f; G.flashCol = rgba(236, 240, 255, P.inside ? 60 : 150); }   // through the windows, if you're in
            boomT = frange(0.3f, 2.4f);
            boomVol = 0.85f - boomT * 0.2f;
        }
        if (boomT > 0 && (boomT -= dt) <= 0) sfx(SFX_thunder, boomVol * muff, frange(0.85f, 1.1f));
    }
}

static void fog_tex(void) {
    if (fogTex.id) return;
    Image im = GenImageColor(128, 128, BLANK);
    Color *px = (Color *)im.data;
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            float r = hypotf(x - 63.5f, y - 63.5f) / 63.5f, t = clampf((r - 0.28f) / 0.72f, 0, 1);
            px[y * 128 + x] = (Color){255, 255, 255, (unsigned char)(255 * t * t * (3 - 2 * t))};
        }
    fogTex = LoadTextureFromImage(im);
    SetTextureFilter(fogTex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(im);
}

// Indoors the weather is outside: it carries on past the walls, through the door and the windows where you can see out,
// and leaves the room you're standing in alone. exR is that room, on screen.
static Rectangle exR;
static bool exOn;
static bool keep_out(float x, float y) {
    if (exOn && x >= exR.x && y >= exR.y && x < exR.x + exR.width && y < exR.y + exR.height) return true;
    return !sight_tile((int)floorf((x + icam.x) / TILE), (int)floorf((y + icam.y) / TILE));
}
// a layer over the whole screen, less the room you're in
static int nRegions(Rectangle *r) {
    if (!exOn) { r[0] = (Rectangle){0, 0, (float)VW, (float)VH}; return 1; }
    float x0 = fmaxf(0, exR.x), y0 = fmaxf(0, exR.y), x1 = fminf((float)VW, exR.x + exR.width), y1 = fminf((float)VH, exR.y + exR.height);
    int n = 0;
    if (y0 > 0) r[n++] = (Rectangle){0, 0, (float)VW, y0};
    if (y1 < VH) r[n++] = (Rectangle){0, y1, (float)VW, VH - y1};
    if (x0 > 0) r[n++] = (Rectangle){0, y0, x0, y1 - y0};
    if (x1 < VW) r[n++] = (Rectangle){x1, y0, VW - x1, y1 - y0};
    return n;
}

// drawn over the world after its lighting, so it carries the light by hand: dim at night, bright by day
void weather_draw(float light) {
    float dt = frameDt;
    if (!flInit || fabsf(cam.x - lastCam.x) > 300 || fabsf(cam.y - lastCam.y) > 300) {
        for (int i = 0; i < NFLAKE; i++) fl[i] = (Flake){frange(0, (float)VW), frange(0, (float)VH), frange(0.55f, 1.25f), frange(0, 6.28f)};
        for (int i = 0; i < NSHEET; i++) sh_[i] = (Sheet){frange(-200, (float)VW), frange(-60, (float)VH), frange(120, 260), frange(50, 120), frange(0.8f, 1.3f), frange(0.5f, 1)};
        for (int i = 0; i < NWISP; i++) wisp[i] = (Sheet){frange(0, (float)VW), frange(0, (float)VH), frange(10, 34), 1, frange(0.7f, 1.4f), frange(0.4f, 1)};
        flInit = true;
        lastCam = cam;
    }
    float dcx = cam.x - lastCam.x, dcy = cam.y - lastCam.y;
    lastCam = cam;
    float amt = weather_amount(), storm = weather_storm();
    bool under = cave_dark() > 0.5f;   // underground there's no weather at all
    exOn = P.inside && P.curBld >= 0 && P.curBld < nbld;
    if (exOn) { Building *b = &bld[P.curBld]; exR = (Rectangle){b->x * (float)TILE - icam.x, b->y * (float)TILE - icam.y - 10, b->w * (float)TILE, b->h * (float)TILE + 10}; }
    float inK = exOn ? 0.45f : 1;   // from indoors you only see it out there, and only some of it
    float sh = 0.4f + 0.6f * light;
    float g = gust();
    if (amt > 0.01f && !under) {
        bool snow = weather_snow();
        int n = (int)(NFLAKE * clampf(snow ? amt * (0.4f + 0.6f * storm) : amt * 0.4f, 0, 1));
        float wind = snow ? (10 + storm * 230) * (storm > 0.1f ? g : 1) : 50 + storm * 70;
        for (int i = 0; i < n; i++) {
            Flake *f = &fl[i];
            f->x -= dcx * f->z; f->y -= dcy * f->z;
            if (snow) {
                f->x += (wind * f->z + sinf(gtime * 1.1f + f->ph) * 9) * dt;
                f->y += (16 + 24 * f->z + storm * 30) * dt;
            } else {
                f->x += wind * f->z * dt;
                f->y += (300 + 140 * f->z) * dt;
            }
            if (f->x < -8) f->x += VW + 16; else if (f->x > VW + 8) f->x -= VW + 16;
            if (f->y < -8) f->y += VH + 16; else if (f->y > VH + 8) { f->y -= VH + 16; f->x = frange(0, (float)VW); }
            if (keep_out(f->x, f->y)) continue;
            if (snow) {
                // a flake and the faint shadow under it, so it shows against the snow on the ground; in a hard wind it's a streak
                int s = f->z > 1.05f ? 2 : 1;
                unsigned char v = (unsigned char)(252 * sh);
                Color fc = rgba(v, v, (int)fminf(255, v * 1.03f + 4), (int)(170 + 85 * (f->z - 0.55f)));
                if (wind > 90) {
                    float L = wind * f->z * 0.035f;
                    DrawLineV((Vector2){f->x + 1, f->y + 1}, (Vector2){f->x + 1 - L, f->y + 1 - L * 0.18f}, rgba((int)(120 * sh), (int)(134 * sh), (int)(160 * sh), 60));
                    DrawLineV((Vector2){f->x, f->y}, (Vector2){f->x - L, f->y - L * 0.18f}, fc);
                    if (s > 1) DrawRectangle((int)f->x, (int)f->y, 2, 1, fc);
                    continue;
                }
                DrawRectangle((int)f->x + 1, (int)f->y + 1, s, s, rgba((int)(120 * sh), (int)(134 * sh), (int)(160 * sh), 70));
                DrawRectangle((int)f->x, (int)f->y, s, s, fc);
            } else {
                float L = 4 + 3 * f->z;
                Color c = rgba((int)(170 * sh), (int)(190 * sh), (int)(220 * sh), 110 + (int)(60 * (f->z - 0.55f)));
                DrawLineV((Vector2){f->x, f->y}, (Vector2){f->x - wind * 0.012f * L, f->y - L}, c);
            }
        }
        // rain spatters on the ground
        if (!snow)
            for (int i = 0; i < (int)(26 * amt); i++) {
                unsigned h = (unsigned)(i * 2654435761u) ^ (unsigned)(gtime * 9) * 40503u;
                float x = (float)(h % (unsigned)VW), y = (float)((h >> 12) % (unsigned)VH);
                if (keep_out(x, y)) continue;
                DrawRectangle((int)x, (int)y, 2, 1, rgba((int)(200 * sh), (int)(214 * sh), (int)(236 * sh), 90));
            }
    }
    // a blizzard's wind: sheets of blowing snow sweeping across, wisps racing low over the ground
    if (!under && weather_snow() && (storm > 0.02f || amt > 0.55f)) {
        fog_tex();
        float k = fmaxf(storm, (amt - 0.55f) * 0.8f);
        float wind = (40 + 320 * k) * g;
        Color sc = rgba((int)(240 * sh), (int)(244 * sh), (int)(252 * sh), 255);
        for (int i = 0; i < NSHEET; i++) {
            Sheet *s = &sh_[i];
            s->x += wind * s->z * 1.15f * dt - dcx * s->z; s->y += (8 + 20 * k) * dt - dcy * s->z + sinf(gtime * 0.7f + i) * 6 * dt;
            if (s->x > VW + 40) { s->x = -s->w - frange(0, 160); s->y = frange(-60, (float)VH); s->a = frange(0.5f, 1); }
            if (s->x < -s->w - 240) s->x = (float)VW + 20;
            if (s->y > VH + 60) s->y = -s->h; else if (s->y < -s->h - 60) s->y = (float)VH;
            float a = k * s->a * (0.16f + 0.18f * g) * inK;
            if (exOn && CheckCollisionRecs((Rectangle){s->x, s->y, s->w, s->h}, exR)) continue;
            // a soft-edged cloud of it: thin at the edges, thicker in the middle
            for (int r = 0; r < 4; r++) {
                float rw = s->w * (1 - r * 0.2f), rh = s->h * (1 - r * 0.22f);
                DrawEllipse((int)(s->x + s->w / 2), (int)(s->y + s->h / 2), rw / 2, rh / 2, cfade(sc, a * 0.28f));
            }
        }
        for (int i = 0; i < NWISP * fminf(1, k * 1.3f); i++) {
            Sheet *s = &wisp[i];
            s->x += wind * s->z * 1.6f * dt - dcx; s->y += sinf(gtime * 2.1f + i) * 10 * dt - dcy;
            if (s->x > VW + 40) { s->x = -s->w - frange(0, 60); s->y = frange(0, (float)VH); }
            if (s->x < -80) s->x = (float)VW + 20;
            if (s->y > VH + 8) s->y -= VH + 16; else if (s->y < -8) s->y += VH + 16;
            float a = k * s->a * 0.75f;
            float wv = sinf(s->x * 0.08f + i) * 1.5f;
            if (keep_out(s->x, s->y) || keep_out(s->x + s->w, s->y)) continue;
            DrawLineEx((Vector2){s->x, s->y + wv}, (Vector2){s->x + s->w, s->y - wv}, 1.4f, cfade(sc, a));
            DrawLineEx((Vector2){s->x + s->w * 0.2f, s->y + 2 + wv}, (Vector2){s->x + s->w * 0.9f, s->y + 2}, 1, cfade(sc, a * 0.6f));
        }
    }
    // a grey wash over everything in heavy weather, and in a blizzard a white-out with only a little clear ground round you
    if (!under) {
        Rectangle rg[4];
        int nr = nRegions(rg);
        float haze = (weather_snow() ? amt * 0.16f : amt * 0.1f) * inK;
        Color hc = weather_snow() ? rgba((int)(228 * sh), (int)(234 * sh), (int)(244 * sh), 255) : rgba((int)(70 * sh), (int)(80 * sh), (int)(100 * sh), 255);
        if (haze > 0.01f) for (int q = 0; q < nr; q++) DrawRectangleRec(rg[q], cfade(hc, haze));
        for (int q = 0; q < nr && storm > 0.02f && weather_snow(); q++) {
            if (exOn) BeginScissorMode((int)rg[q].x, (int)rg[q].y, (int)ceilf(rg[q].width), (int)ceilf(rg[q].height));
            fog_tex();
            // the white-out is thin round you and thickens toward the edges of what you can see, closing in a little with
            // each gust; it's shaped to the screen, so every edge gets its share
            float k = (1.3f - 0.42f * storm) * (1.08f - 0.12f * g);
            float Rx = VW * 0.62f * k, Ry = VH * 0.62f * k;
            Vector2 c = {P.pos.x - icam.x, P.pos.y - 10 - icam.y};
            float fsh = 0.62f + 0.38f * light;   // a white-out is white, even under a grey sky
            Color wc = rgba((int)(236 * fsh), (int)(241 * fsh), (int)(250 * fsh), 255);
            DrawRectangle(0, 0, VW, VH, cfade(wc, storm * (0.07f + 0.04f * g) * inK));
            Color fc = cfade(wc, storm * (0.52f + 0.12f * g) * inK);
            Rectangle dst = {c.x - Rx, c.y - Ry, Rx * 2, Ry * 2};
            DrawTexturePro(fogTex, (Rectangle){0, 0, 128, 128}, dst, (Vector2){0, 0}, 0, fc);
            if (dst.y > 0) DrawRectangle(0, 0, VW, (int)ceilf(dst.y), fc);
            if (dst.y + dst.height < VH) DrawRectangle(0, (int)(dst.y + dst.height), VW, VH - (int)(dst.y + dst.height) + 1, fc);
            if (dst.x > 0) DrawRectangle(0, (int)dst.y, (int)ceilf(dst.x), (int)dst.height + 1, fc);
            if (dst.x + dst.width < VW) DrawRectangle((int)(dst.x + dst.width), (int)dst.y, VW - (int)(dst.x + dst.width) + 1, (int)dst.height + 1, fc);
            if (exOn) EndScissorMode();
        }
        // frost creeping in round the edges of your view
        if (weather_snow() && storm > 0.05f && !exOn) {
            fog_tex();
            DrawTexturePro(fogTex, (Rectangle){0, 0, 128, 128}, (Rectangle){-VW * 0.1f, -VH * 0.15f, VW * 1.2f, VH * 1.3f}, (Vector2){0, 0}, 0, cfade(rgba((int)(214 * sh), (int)(232 * sh), (int)(250 * sh), 255), storm * 0.55f));
        }
    }
}

// ---------------------------------------------------------------- 1.16.0: snow that settles
// Whatever stands still out in the snow gathers it, a dusting, then a covering, then a heap, quicker the harder it
// comes down. Get moving and it shakes off in clumps. It melts indoors, and south of the tunnel.
static bool snow_inside(Vector2 p) {
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    return tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && (tfl[ty][tx] & TF_INSIDE);
}

static float fall_at(Vector2 p) {
    if (!weather_snow()) return 0;
    int tx = (int)(p.x / TILE), ty = (int)(p.y / TILE);
    float s = ov_snow(tx, ty), fn = far_north(tx, ty);
    float here = wAmt * clampf(0.45f + s * 1.2f, 0.45f, 1) + wStorm * clampf((s - 0.32f) / 0.3f, 0, 1) * 0.4f;
    return fmaxf(here, fn * (0.8f + 0.2f * nLvl) + fn * nLvl * 0.4f);
}

static void settle(float *acc, Vector2 pos, float spd, float dt, float top, float hw) {
    if (snow_inside(pos)) { *acc = fmaxf(0, *acc - dt * 0.12f); return; }
    if (spd > 14) {
        if (*acc <= 0) return;
        float lose = fminf(*acc, dt * (0.25f + spd / 90.f));
        *acc -= lose;
        if (!on_screen(pos, 40)) return;
        for (float n = lose * 90; n > 0; n -= 1)
            if (n >= 1 || frand() < n)
                part_fall((Vector2){pos.x + frange(-hw, hw), pos.y - top + frange(0, 4)}, (Vector2){frange(-30, 30), frange(-34, 4)}, frange(0.3f, 0.55f), frange(1, 2.2f), rgba(240, 246, 255, 255));
        return;
    }
    float f = fall_at(pos);
    if (f > 0) *acc = fminf(1, *acc + dt * f / 24.f);
    else if (!worldCountry) *acc = fmaxf(0, *acc - dt * 0.04f);
}

void snow_update(float dt) {
    if (G.state != ST_PLAY) return;
    for (int i = 0; i < MAX_HORSE; i++) {
        Horse *h = &horses[i];
        if (h->on) settle(&h->snow, h->pos, Vector2Length(h->vel), dt, 19, 8);
    }
    for (int i = 0; i < MAX_VEH; i++) {
        Vehicle *v = &veh[i];
        if (v->on && v->dieT <= 0) settle(&v->snow, v->pos, fmaxf(fabsf(v->spd), Vector2Length(v->vel)), dt, 21, 12);
    }
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !a->alive || a->type == AT_VULTURE || a->state == AS_DEAD || a->state == AS_CARRIED || a->state == AS_JAILED) continue;
        if (a->mount >= 0) { a->snow = horses[a->mount].snow; continue; }
        if (a->drive >= 0) { a->snow = veh[a->drive].snow; continue; }
        if (a->ride >= 0) { a->snow = veh[a->ride].snow; continue; }
        settle(&a->snow, a->pos, a->state == AS_TIED ? 0 : Vector2Length(a->vel) + Vector2Length(a->knock), dt, ADEF[a->type].ch >= 0 ? 15 : 9, 5);
    }
    if (P.dead) return;
    if (P.horse >= 0) P.snow = horses[P.horse].snow;
    else if (P.veh >= 0) P.snow = veh[P.veh].snow;
    else settle(&P.snow, P.pos, P.dodgeT > 0 ? 400 : Vector2Length(P.vel), dt, 15, 5);
}

// the coat of snow every prop out in the winter wears: none down in the green, a heap in the far north
float snow_coat(int tx, int ty) {
    if (!worldCountry || tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H || (tfl[ty][tx] & TF_INSIDE)) return 0;
    float s = ov_snow(tx, ty);
    if (s < 0.3f) return 0;
    return clampf((s - 0.3f) / 0.25f, 0, 1) * 0.67f + clampf((s - 0.84f) / 0.14f, 0, 1) * 0.33f;
}

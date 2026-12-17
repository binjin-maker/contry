#include "game.h"
#include "rlgl.h"

#ifdef _WIN32
#define KS_RSEC ".section .rdata,\"dr\"\n"
#else
#define KS_RSEC ".section .rodata\n"
#endif
#include "res_stamp.h"
__asm__(KS_RSEC ".balign 16\n.globl atlas_png\natlas_png:\n.incbin \"res/atlas.png\"\n.globl atlas_png_end\natlas_png_end:\n.byte 0\n.text\n");
extern const unsigned char atlas_png[], atlas_png_end[];

Texture2D atlas;
static RenderTexture2D rt, urt, lightRT, maskRT;
static Shader solidSh;
// VW x VH is the pass being drawn: the world, then the HUD and menus over it. The world's view widens with
// field glasses (WVW x WVH at WSCALE); the HUD, the menus and their text always keep the same size (UW x UH at USCALE).
int VW = 480, VH = 270, VSCALE = 2;
int WVW = 480, WVH = 270, WSCALE = 2, UW = 480, UH = 270, USCALE = 2;
static bool uiPass;
Vector2 cam;
Vector2 icam;
static Vector2 shakeOff;

typedef struct { float x, y, r; Color c; } GlowE;
#define MAX_GLOW 700
static GlowE glows[MAX_GLOW], lights[MAX_GLOW];
static int nglow, nlight;

Particle part[MAX_PART];
static int partNext;
DmgNum dnum[MAX_DMG];

static const char *SOLID_FS =
    "#version 330\n"
    "in vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; out vec4 finalColor;\n"
    "void main(){ vec4 t = texture(texture0, fragTexCoord); if (t.a < 0.01) discard; finalColor = vec4(fragColor.rgb, t.a * fragColor.a); }\n";

void gfx_resize(void) {
    if (uiPass) return;
    int w = GetScreenWidth(), h = GetScreenHeight();
    if (w < 64 || h < 64) return;
    int base = (int)floorf(h / 270.f + 0.35f);
    if (base < 1) base = 1;
    int sc = base;
    // field glasses and the telescope take in more of the country: a smaller whole-number scale, so the art stays crisp
    static const float VT[3] = {270, 340, 420};
    int lvl = P.viewLvl < 0 ? 0 : P.viewLvl > 2 ? 2 : P.viewLvl;
    if (G.state == ST_TITLE || G.state == ST_LOAD) lvl = 0;
    for (int l = 1; l <= lvl; l++) {
        int s2 = (int)floorf(h / VT[l] + 0.35f);
        if (s2 >= sc) s2 = sc - 1;
        if (s2 < (h >= 540 ? 2 : 1)) break;
        sc = s2;
    }
    int vw = (w + sc - 1) / sc, vh = (h + sc - 1) / sc, uw = (w + base - 1) / base, uh = (h + base - 1) / base;
    if (vw == WVW && vh == WVH && sc == WSCALE && uw == UW && uh == UH && base == USCALE && rt.id) return;
    WVW = vw; WVH = vh; WSCALE = sc; UW = uw; UH = uh; USCALE = base;
    VW = WVW; VH = WVH; VSCALE = WSCALE;
    if (rt.id) UnloadRenderTexture(rt);
    if (urt.id) UnloadRenderTexture(urt);
    if (lightRT.id) UnloadRenderTexture(lightRT);
    if (maskRT.id) UnloadRenderTexture(maskRT);
    rt = LoadRenderTexture(WVW, WVH);
    urt = LoadRenderTexture(UW, UH);
    lightRT = LoadRenderTexture(WVW, WVH);
    maskRT = LoadRenderTexture(WVW, WVH);
    SetTextureFilter(maskRT.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(rt.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(urt.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(lightRT.texture, TEXTURE_FILTER_POINT);
}

// 1.16.0: snow on things. Beside the atlas, in the same texture, sit three copies of it that hold nothing but the snow
// each sprite would carry: a dusting along its top edges, a covering two pixels deep, and a heap standing up over that
// with an outline of its own. Snow on the top of a thing only: nothing settles on boots, hooves or wheels.
static const int SNOWOX[3] = {ATLAS_W, 0, ATLAS_W}, SNOWOY[3] = {0, ATLAS_H, ATLAS_H};

// one sprite's snow at all three depths; each out[k] is w x (h + 2), its first two rows the ones over the sprite
static void snow_cover(const Color *src, int w, int h, int stride, Color *out[3]) {
    for (int k = 0; k < 3; k++) memset(out[k], 0, sizeof(Color) * w * (h + 2));
    #define OP(x, y) ((y) >= 0 && (y) < h && src[(y) * stride + (x)].a > 100)
    int top = -1, bot = -1;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (OP(x, y)) { if (top < 0) top = y; bot = y; }
    if (top < 0) return;
    int cut = top + (int)((bot - top) * 0.62f + 0.5f);
    const Color SN = {238, 244, 252, 255}, SH = {198, 210, 230, 255}, PI_ = {250, 252, 255, 255}, OL = {38, 36, 56, 255};
    for (int x = 0; x < w; x++)
        for (int y = 0; y < h; y++) {
            if (!OP(x, y)) continue;
            int r = y + 2;
            if (!OP(x, y - 1) && y <= cut) {
                for (int k = 0; k < 3; k++) out[k][r * w + x] = SN;
                out[2][(r - 1) * w + x] = PI_;
                if (!OP(x, y - 2)) out[2][(r - 2) * w + x] = OL;
            } else if (OP(x, y - 1) && !OP(x, y - 2) && y - 1 <= cut) {
                out[1][r * w + x] = SH;
                out[2][r * w + x] = SH;
            }
        }
    #undef OP
}

void gfx_init(void) {
    Image im = LoadImageFromMemory(".png", atlas_png, (int)(atlas_png_end - atlas_png));
    ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Image big = GenImageColor(ATLAS_W * 2, ATLAS_H * 2, BLANK);
    Color *bp = (Color *)big.data, *ap = (Color *)im.data;
    for (int y = 0; y < ATLAS_H; y++) memcpy(bp + (size_t)y * ATLAS_W * 2, ap + (size_t)y * ATLAS_W, sizeof(Color) * ATLAS_W);
    static Color buf[3][256 * 260];
    for (int i = 0; i < SPR_COUNT; i++) {
        const SprRect *s = &SPR[i];
        if (s->w > 256 || s->h > 256 || s->y < 2) continue;
        Color *out[3] = {buf[0], buf[1], buf[2]};
        snow_cover(ap + (size_t)s->y * ATLAS_W + s->x, s->w, s->h, ATLAS_W, out);
        for (int k = 0; k < 3; k++)
            for (int r = 0; r < s->h + 2; r++)
                for (int x = 0; x < s->w; x++) {
                    Color c = out[k][r * s->w + x];
                    if (c.a) bp[(size_t)(s->y - 2 + r + SNOWOY[k]) * ATLAS_W * 2 + s->x + x + SNOWOX[k]] = c;
                }
    }
    atlas = LoadTextureFromImage(big);
    UnloadImage(big);
    UnloadImage(im);
    SetTextureFilter(atlas, TEXTURE_FILTER_POINT);
    solidSh = LoadShaderFromMemory(NULL, SOLID_FS);
    gfx_resize();
}

void gfx_begin_world(void) {
    gfx_resize();
    BeginTextureMode(rt);
    ClearBackground(rgba(217, 180, 122, 255));
    if (G.shake > 0.05f && SV.shake) {
        float s = fminf(G.shake, 6.f);
        shakeOff = (Vector2){roundf(frange(-s, s)), roundf(frange(-s, s))};
    } else shakeOff = (Vector2){0, 0};
    icam = (Vector2){floorf(cam.x) + shakeOff.x, floorf(cam.y) + shakeOff.y};
    nglow = 0;
    nlight = 0;
}

// From here on everything is drawn into the UI layer, in its own pixels. It keeps its alpha (premultiplied) so it
// can be laid over the world afterwards.
void gfx_begin_ui(void) {
    if (uiPass) return;
    EndTextureMode();
    BeginTextureMode(urt);
    ClearBackground(BLANK);
    VW = UW; VH = UH; VSCALE = USCALE;
    uiPass = true;
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}
bool gfx_ui_pass(void) { return uiPass; }
// a point in the world, in the UI layer's pixels
Vector2 ui_at(Vector2 w) { float k = (float)WSCALE / USCALE; return (Vector2){(w.x - icam.x) * k, (w.y - icam.y) * k}; }

void gfx_present(void) {
    if (!uiPass) gfx_begin_ui();
    EndBlendMode();
    EndTextureMode();
    uiPass = false;
    VW = WVW; VH = WVH; VSCALE = WSCALE;
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(rt.texture, (Rectangle){0, 0, (float)WVW, -(float)WVH}, (Rectangle){0, 0, (float)WVW * WSCALE, (float)WVH * WSCALE}, (Vector2){0, 0}, 0, WHITE);
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawTexturePro(urt.texture, (Rectangle){0, 0, (float)UW, -(float)UH}, (Rectangle){0, 0, (float)UW * USCALE, (float)UH * USCALE}, (Vector2){0, 0}, 0, WHITE);
    EndBlendMode();
    if (SV.showFps) DrawFPS(8, GetScreenHeight() - 24);
    EndDrawing();
}

static inline Rectangle srect(int id, bool flipX, bool flipY) {
    const SprRect *s = &SPR[id];
    return (Rectangle){(float)s->x, (float)s->y, flipX ? -(float)s->w : (float)s->w, flipY ? -(float)s->h : (float)s->h};
}

// silhouette pass: while on, every sprite draws as a flat colour (things standing behind a mesa)
bool ghostOn;
static Color ghostCol;
void ghost_begin(Color c) { ghostOn = true; ghostCol = c; BeginShaderMode(solidSh); }
void ghost_end(void) { EndShaderMode(); ghostOn = false; }

// overwrite one 16x16 sprite in the atlas
void gfx_patch(int id, const Color *px) {
    if (id < 0 || id >= SPR_COUNT || !atlas.id || SPR[id].w != 16 || SPR[id].h != 16) return;
    UpdateTextureRec(atlas, (Rectangle){(float)SPR[id].x, (float)SPR[id].y, 16, 16}, px);
    // and the snow that goes on him, since a new hat is a new shape
    static Color b0[16 * 18], b1[16 * 18], b2[16 * 18];
    Color *out[3] = {b0, b1, b2};
    snow_cover(px, 16, 16, 16, out);
    for (int k = 0; k < 3; k++) UpdateTextureRec(atlas, (Rectangle){(float)(SPR[id].x + SNOWOX[k]), (float)(SPR[id].y - 2 + SNOWOY[k]), 16, 18}, out[k]);
}

// the snow on a sprite drawn where it was: amt 0..1 runs from a dusting to a heap, deepening smoothly
void spr_snow(int id, float x, float y, bool flip, float amt, int bright) {
    if (amt < 0.02f || id < 0 || id >= SPR_COUNT || ghostOn) return;
    const SprRect *s = &SPR[id];
    if (s->y < 2) return;
    float px = flip ? (s->w - 1 - s->px) : s->px;
    Vector2 d = {roundf(x - px) - icam.x, roundf(y - s->py) - icam.y - 2};
    if (d.x > VW || d.y > VH || d.x + s->w < 0 || d.y + s->h + 2 < 0) return;
    float a3 = fminf(amt, 1) * 3;
    int lv = (int)a3;
    unsigned char b = (unsigned char)(bright < 0 ? 0 : bright > 255 ? 255 : bright);
    for (int k = lv >= 3 ? 2 : lv - 1; k <= lv && k < 3; k++) {
        if (k < 0) continue;
        float al = k < lv ? 1 : a3 - lv;
        if (al < 0.03f) continue;
        Rectangle src = {(float)(s->x + SNOWOX[k]), (float)(s->y - 2 + SNOWOY[k]), flip ? -(float)s->w : (float)s->w, (float)(s->h + 2)};
        DrawTextureRec(atlas, src, d, (Color){b, b, b, (unsigned char)(255 * fminf(al, 1))});
    }
}

void spr(int id, float x, float y, bool flip, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    if (ghostOn) { if (id >= SP_SHADOW && id < SP_SHADOW + SP_SHADOW_N) return; tint = ghostCol; }
    const SprRect *s = &SPR[id];
    float px = flip ? (s->w - 1 - s->px) : s->px;
    Vector2 d = {roundf(x - px) - icam.x, roundf(y - s->py) - icam.y};
    if (d.x > VW || d.y > VH || d.x + s->w < 0 || d.y + s->h < 0) return;
    DrawTextureRec(atlas, srect(id, flip, false), d, tint);
}

void spr_scaled(int id, float x, float y, bool flip, float sc, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    const SprRect *s = &SPR[id];
    float px = flip ? (s->w - 1 - s->px) : s->px;
    Rectangle dst = {roundf(x - px * sc) - icam.x, roundf(y - s->py * sc) - icam.y, s->w * sc, s->h * sc};
    DrawTexturePro(atlas, srect(id, flip, false), dst, (Vector2){0, 0}, 0, tint);
}

void spr_crop(int id, float x, float y, bool flip, int rows, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    if (ghostOn) tint = ghostCol;
    const SprRect *s = &SPR[id];
    if (rows > s->h) rows = s->h;
    float px = flip ? (s->w - 1 - s->px) : s->px;
    Vector2 d = {roundf(x - px) - icam.x, roundf(y - s->py) - icam.y};
    if (d.x > VW || d.y > VH || d.x + s->w < 0 || d.y + s->h < 0) return;
    DrawTextureRec(atlas, (Rectangle){(float)s->x, (float)s->y, flip ? -(float)s->w : (float)s->w, (float)rows}, d, tint);
}

void spr_turn(int id, float x, float y, bool flip, float ox, float oy, float deg, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    if (ghostOn) tint = ghostCol;
    const SprRect *s = &SPR[id];
    if (fabsf(deg) < 1.5f) { spr(id, x - ox + s->px, y - oy + s->py, flip, tint); return; }
    Rectangle src = {(float)s->x, (float)s->y, flip ? -(float)s->w : (float)s->w, (float)s->h};
    Rectangle dst = {roundf(x - icam.x), roundf(y - icam.y), (float)s->w, (float)s->h};
    DrawTexturePro(atlas, src, dst, (Vector2){flip ? s->w - ox : ox, oy}, deg, tint);
}

// 1.16.0: clothes in the wind. The collar and coat (rows 9-13 of a person) are laid over again a pixel or two downwind,
// fluttering out and back; harder and further the harder it blows. Nothing flaps indoors.
void spr_flap(int id, float x, float y, bool flip, Color tint, unsigned seed) {
    if (id < 0 || id >= SPR_COUNT || ghostOn) return;
    float w = weather_wind();
    if (w < 0.1f) return;
    int tx = (int)floorf(x / TILE), ty = (int)floorf(y / TILE);
    if (tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && (tfl[ty][tx] & TF_INSIDE)) return;
    float ph = gtime * (6 + 6 * w) + (float)(seed % 997) * 0.37f;
    float s = sinf(ph) + 0.55f * sinf(ph * 2.3f + 1.1f);
    int dx = (s > 0.35f - w * 0.3f ? 1 : 0) + (w > 0.5f && s > 0.8f ? 1 : 0) + (w > 0.9f && s > 1.2f ? 1 : 0);
    if (!dx) return;
    const SprRect *sp = &SPR[id];
    if (sp->h < 14) return;
    float px = flip ? (sp->w - 1 - sp->px) : sp->px;
    Vector2 d = {roundf(x - px) - icam.x + dx, roundf(y - sp->py) - icam.y + 9};
    if (d.x > VW || d.y > VH || d.x + sp->w < 0 || d.y + 5 < 0) return;
    DrawTextureRec(atlas, (Rectangle){(float)sp->x, (float)(sp->y + 9), flip ? -(float)sp->w : (float)sp->w, 5}, d, cfade(tint, 0.8f));
}

void spr_crop_top(int id, float x, float y, bool flip, int skip, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    if (ghostOn) tint = ghostCol;
    const SprRect *s = &SPR[id];
    if (skip <= 0) { spr(id, x, y, flip, tint); return; }
    if (skip >= s->h) return;
    float px = flip ? (s->w - 1 - s->px) : s->px;
    Vector2 d = {roundf(x - px) - icam.x, roundf(y - s->py) - icam.y + skip};
    if (d.x > VW || d.y > VH || d.x + s->w < 0 || d.y + s->h < 0) return;
    DrawTextureRec(atlas, (Rectangle){(float)s->x, (float)(s->y + skip), flip ? -(float)s->w : (float)s->w, (float)(s->h - skip)}, d, tint);
}

void spr_solid(int id, float x, float y, bool flip, Color c) {
    if (ghostOn) return;
    BeginShaderMode(solidSh);
    spr(id, x, y, flip, c);
    EndShaderMode();
}

void spr_rot_piv(int id, float x, float y, float px, float py, float ang, bool flipY, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    if (ghostOn) tint = ghostCol;
    const SprRect *s = &SPR[id];
    float oy = flipY ? (s->h - py) : py;
    Rectangle dst = {roundf(x) - icam.x, roundf(y) - icam.y, (float)s->w, (float)s->h};
    DrawTexturePro(atlas, srect(id, false, flipY), dst, (Vector2){px, oy}, ang * RAD2DEG, tint);
}

void spr_rot(int id, float x, float y, float ang, bool flipY, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    spr_rot_piv(id, x, y, SPR[id].px, SPR[id].py, ang, flipY, tint);
}

void spr_ui(int id, float x, float y, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    DrawTextureRec(atlas, srect(id, false, false), (Vector2){roundf(x), roundf(y)}, tint);
}

void spr_ui_scaled(int id, float x, float y, float sc, Color tint) {
    if (id < 0 || id >= SPR_COUNT) return;
    const SprRect *s = &SPR[id];
    DrawTexturePro(atlas, srect(id, false, false), (Rectangle){roundf(x), roundf(y), s->w * sc, s->h * sc}, (Vector2){0, 0}, 0, tint);
}

void glow_add(float x, float y, float r, Color c) {
    if (nglow >= MAX_GLOW) return;
    glows[nglow++] = (GlowE){x, y, r, c};
}

void light_add(float x, float y, float r, Color c) {
    if (nlight >= MAX_GLOW) return;
    lights[nlight++] = (GlowE){x, y, r, c};
}

void gfx_draw_glows(void) {
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < nglow; i++) {
        GlowE *g = &glows[i];
        int id = g->r > 20 ? SP_GLOW + 1 : SP_GLOW;
        Rectangle dst = {roundf(g->x - g->r) - icam.x, roundf(g->y - g->r) - icam.y, g->r * 2, g->r * 2};
        if (dst.x > VW || dst.y > VH || dst.x + dst.width < 0 || dst.y + dst.height < 0) continue;
        DrawTexturePro(atlas, srect(id, false, false), dst, (Vector2){0, 0}, 0, g->c);
    }
    EndBlendMode();
}

// a one-colour mask drawn off to the side, then laid over the frame at one strength however often shapes overlap
void gfx_mask_begin(void) {
    EndTextureMode();
    BeginTextureMode(maskRT);
    ClearBackground(BLANK);
    rlDisableBackfaceCulling();
}

void gfx_mask_end(Color tint) {
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    EndTextureMode();
    BeginTextureMode(rt);
    DrawTextureRec(maskRT.texture, (Rectangle){0, 0, (float)VW, -(float)VH}, (Vector2){0, 0}, tint);
}

// ---------------------------------------------------------------- looking out through a hood or a gas mask
static Texture2D faceTex[2];
static int faceW, faceH;

static unsigned fh(unsigned x, unsigned y, unsigned s) { unsigned h = x * 374761393u + y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float fhf(unsigned x, unsigned y, unsigned s) { return (fh(x, y, s) & 0xffff) / 65535.f; }
static float smooth01(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

static void blend_px(Color *px, int w, int h, int x, int y, Color c, float a) {
    if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return;
    Color *d = &px[y * w + x];
    float da = d->a / 255.f, oa = a + da * (1 - a);
    if (oa <= 0) return;
    d->r = (unsigned char)((c.r * a + d->r * da * (1 - a)) / oa);
    d->g = (unsigned char)((c.g * a + d->g * da * (1 - a)) / oa);
    d->b = (unsigned char)((c.b * a + d->b * da * (1 - a)) / oa);
    d->a = (unsigned char)(oa * 255);
}

static void face_build(void) {
    for (int k = 0; k < 2; k++) if (faceTex[k].id) UnloadTexture(faceTex[k]);
    int w = VW, h = VH;
    float cx = w * 0.5f, cy = h * 0.5f;
    Image im = GenImageColor(w, h, BLANK);
    Color *px = (Color *)im.data;
    // the hood: a soft frame of sackcloth shadow round a wide, ragged pair of eye holes; the middle stays clear
    float rx = w * 0.45f, ry = h * 0.64f, ex = w * 0.13f;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float d1 = hypotf((x - (cx - ex)) / rx, (y - cy + h * 0.02f) / ry), d2 = hypotf((x - (cx + ex)) / rx, (y - cy + h * 0.02f) / ry);
            float d = fminf(d1, d2) + (fhf(x / 3, y / 3, 7) - 0.5f) * 0.08f;
            float a = 0.70f * smooth01(0.84f, 1.22f, d);
            int weave = ((x + y) % 4 < 2) ^ ((x - y) % 4 < 2);
            Color c = weave ? rgba(40, 30, 18, 255) : rgba(26, 19, 12, 255);
            px[y * w + x] = (Color){c.r, c.g, c.b, (unsigned char)(255 * a)};
        }
    faceTex[0] = LoadTextureFromImage(im);
    // the gas mask: just the shadow of the goggle's rubber round the edge of your view, nothing on the glass
    float A = w * 0.52f, B = h * 0.52f, gy = cy - h * 0.01f;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float u = (x - cx) / A, v = (y - gy) / B;
            float e = powf(fabsf(u), 4) + powf(fabsf(v), 4);
            float nose = v > 0 ? 0.55f * expf(-u * u * 40) * v * v : 0;
            float q = powf(e + nose, 0.25f);
            float al = 0.78f * smooth01(0.80f, 1.16f, q);
            px[y * w + x] = (Color){6, 9, 11, (unsigned char)(255 * al)};
        }
    faceTex[1] = LoadTextureFromImage(im);
    UnloadImage(im);
    faceW = w; faceH = h;
}

void gfx_face_overlay(int kind) {
    if (kind < 0 || kind > 1) return;
    if (faceW != VW || faceH != VH || !faceTex[kind].id) face_build();
    DrawTexture(faceTex[kind], 0, 0, WHITE);
}

void gfx_lighting(float ambient, Color amb) {
    if (ambient >= 0.99f) return;
    EndTextureMode();
    BeginTextureMode(lightRT);
    ClearBackground((Color){(unsigned char)(amb.r * ambient), (unsigned char)(amb.g * ambient), (unsigned char)(amb.b * ambient), 255});
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < nlight; i++) {
        GlowE *g = &lights[i];
        Rectangle dst = {roundf(g->x - g->r) - icam.x, roundf(g->y - g->r) - icam.y, g->r * 2, g->r * 2};
        if (dst.x > VW || dst.y > VH || dst.x + dst.width < 0 || dst.y + dst.height < 0) continue;
        DrawTexturePro(atlas, srect(SP_LIGHT, false, false), dst, (Vector2){0, 0}, 0, g->c);
    }
    EndBlendMode();
    EndTextureMode();
    BeginTextureMode(rt);
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTextureRec(lightRT.texture, (Rectangle){0, 0, (float)VW, -(float)VH}, (Vector2){0, 0}, WHITE);
    EndBlendMode();
}

void part_add(int kind, Vector2 p, Vector2 v, float life, float size, Color c) {
    Particle *q = &part[partNext];
    partNext = (partNext + 1) % MAX_PART;
    *q = (Particle){p, v, life, life, size, frange(0, 6.28f), frange(-8, 8), 2.5f, 0, c, kind};
    if (kind == PA_SMOKE) q->drag = 1.5f;
    if (kind == PA_DUST) { q->drag = 2.2f; q->grav = -6; }
    if (kind == PA_EMBER) { q->grav = -30; q->drag = 1.f; }
    if (kind == PA_SQUARE || kind == PA_SHARD) { q->grav = 140; q->drag = 1.2f; }
}

// a clump of snow knocked loose: it drops
void part_fall(Vector2 p, Vector2 v, float life, float size, Color c) {
    part_add(PA_DOT, p, v, life, size, c);
    Particle *q = &part[(partNext + MAX_PART - 1) % MAX_PART];
    q->grav = 190; q->drag = 2.5f;
}

void part_burst(Vector2 p, int n, float spd, float life, float size, Color c, int kind) {
    for (int i = 0; i < n; i++) {
        float a = frange(0, 6.2832f), s = spd * frange(0.3f, 1.f);
        part_add(kind, p, vpolar(a, s), life * frange(0.6f, 1.2f), size * frange(0.7f, 1.2f), c);
    }
}

void parts_update(float dt) {
    for (int i = 0; i < MAX_PART; i++) {
        Particle *q = &part[i];
        if (q->life <= 0) continue;
        q->life -= dt;
        q->vel.y += q->grav * dt;
        float d = 1.f / (1.f + q->drag * dt);
        q->vel.x *= d;
        q->vel.y *= d;
        q->pos.x += q->vel.x * dt;
        q->pos.y += q->vel.y * dt;
        q->rot += q->vr * dt;
        if ((q->kind == PA_SQUARE || q->kind == PA_SHARD) && q->life < q->maxLife * 0.6f && q->grav > 0) {
            if (q->vel.y > 0) { q->vel.y *= -0.35f; q->vel.x *= 0.6f; q->grav *= 0.5f; }
        }
    }
}

void parts_draw(void) {
    for (int i = 0; i < MAX_PART; i++) {
        Particle *q = &part[i];
        if (q->life <= 0) continue;
        float t = q->life / q->maxLife;
        float x = roundf(q->pos.x) - icam.x, y = roundf(q->pos.y) - icam.y;
        if (x < -40 || y < -40 || x > VW + 40 || y > VH + 40) continue;
        Color c = q->col;
        switch (q->kind) {
        case PA_DOT: {
            int s = (int)ceilf(q->size * (0.4f + 0.6f * t));
            DrawRectangle((int)x - s / 2, (int)y - s / 2, s, s, c);
        } break;
        case PA_SQUARE: {
            int s = (int)ceilf(q->size);
            DrawRectangle((int)x - s / 2, (int)y - s / 2, s, s, cfade(c, fminf(1, t * 2)));
        } break;
        case PA_SPARK: {
            Vector2 tail = {x - q->vel.x * 0.03f, y - q->vel.y * 0.03f};
            DrawLineV((Vector2){x, y}, tail, cfade(c, t));
        } break;
        case PA_SHARD: {
            Vector2 d = vpolar(q->rot, q->size);
            DrawLineV((Vector2){x - d.x, y - d.y}, (Vector2){x + d.x, y + d.y}, cfade(c, fminf(1, t * 2)));
        } break;
        case PA_SMOKE: {
            float r = q->size * (1.6f - t * 0.8f);
            DrawCircle((int)x, (int)y, r, cfade(c, t * 0.8f));
        } break;
        case PA_RING: {
            float r = q->size * (1.f - t) + 1;
            DrawCircleLines((int)x, (int)y, r, cfade(c, t));
            if (q->size > 20) DrawCircleLines((int)x, (int)y, r - 1, cfade(c, t * 0.6f));
        } break;
        case PA_FLASH: {
            DrawCircle((int)x, (int)y, q->size * (0.5f + t * 0.5f), cfade(c, t));
        } break;
        case PA_DUST: {
            float r = q->size * (1.8f - t * 0.9f);
            DrawCircle((int)x, (int)y, r, cfade(c, t * 0.55f));
        } break;
        case PA_EMBER: {
            DrawRectangle((int)x, (int)y, 1, 1, cfade(c, t));
            glow_add(q->pos.x, q->pos.y, 4, cfade(c, t * 0.5f));
        } break;
        }
    }
}

static const unsigned short DIG[13] = {0x7b6f, 0x2c97, 0x73e7, 0x73cf, 0x5bc9, 0x79cf, 0x79ef, 0x7249, 0x7bef, 0x7bcf, 0x01c0, 0x12a4, 0x05d0};

void tiny_num(const char *s, int x, int y, Color c, int sc) {
    int cx = x;
    Color sh = rgba(20, 12, 28, c.a);
    for (const char *p = s; *p; p++) {
        int d = *p == '-' ? 10 : *p == '/' ? 11 : *p == '+' ? 12 : (*p >= '0' && *p <= '9') ? *p - '0' : -1;
        if (d < 0) { cx += 2 * sc; continue; }
        for (int r = 0; r < 5; r++)
            for (int k = 0; k < 3; k++)
                if (DIG[d] & (1 << (14 - (r * 3 + k)))) DrawRectangle(cx + k * sc + sc, y + r * sc + sc, sc, sc, sh);
        for (int r = 0; r < 5; r++)
            for (int k = 0; k < 3; k++)
                if (DIG[d] & (1 << (14 - (r * 3 + k)))) DrawRectangle(cx + k * sc, y + r * sc, sc, sc, c);
        cx += 4 * sc;
    }
}

int tiny_w(const char *s, int sc) {
    int w = 0;
    for (const char *p = s; *p; p++) w += (*p == ' ' ? 2 : 4) * sc;
    return w > 0 ? w - sc : 0;
}

void dnum_add(Vector2 p, int v, Color c, bool crit) {
    for (int i = 0; i < MAX_DMG; i++) {
        if (dnum[i].t > 0) continue;
        dnum[i] = (DmgNum){{p.x + frange(-4, 4), p.y - 6}, 0.8f, v, c, crit, {0}};
        return;
    }
}

void dnum_text(Vector2 p, const char *t, Color c) {
    for (int i = 0; i < MAX_DMG; i++) {
        if (dnum[i].t > 0) continue;
        dnum[i] = (DmgNum){{p.x, p.y - 10}, 1.2f, 0, c, false, {0}};
        snprintf(dnum[i].txt, sizeof dnum[i].txt, "%s", t);
        return;
    }
}

void dnums_update(float dt) {
    for (int i = 0; i < MAX_DMG; i++) {
        if (dnum[i].t <= 0) continue;
        dnum[i].t -= dt;
        dnum[i].pos.y -= (dnum[i].txt[0] ? 14 : 22) * dt * (dnum[i].t > 0.5f ? 1.5f : 0.5f);
    }
}

void dnums_draw(void) {
    for (int i = 0; i < MAX_DMG; i++) {
        DmgNum *d = &dnum[i];
        if (d->t <= 0) continue;
        float a = fminf(1.f, d->t * 3);
        int x = (int)(roundf(d->pos.x) - icam.x), y = (int)(roundf(d->pos.y) - icam.y);
        if (d->txt[0]) {
            int w = text_w(d->txt, 10);
            DrawTextEx(GetFontDefault(), d->txt, (Vector2){(float)(x - w / 2 + 1), (float)(y + 1)}, 10, 1, cfade(rgba(20, 12, 28, 255), a));
            DrawTextEx(GetFontDefault(), d->txt, (Vector2){(float)(x - w / 2), (float)y}, 10, 1, cfade(d->col, a));
            continue;
        }
        char b[16];
        snprintf(b, sizeof b, "%d", d->val);
        int sc = d->crit ? 2 : 1;
        int w = (int)strlen(b) * 4 * sc;
        tiny_num(b, x - w / 2, y, cfade(d->col, a), sc);
    }
}

typedef struct { Vector2 p; float ang, t, life; int spr; } Muz;
#define MAX_MUZ 64
static Muz muz[MAX_MUZ];
static int muzNext;

void muzzle_flash(Vector2 p, float ang, int size) {
    Muz *m = &muz[muzNext];
    muzNext = (muzNext + 1) % MAX_MUZ;
    size = size < 0 ? 0 : size > 2 ? 2 : size;
    m->p = p; m->ang = ang; m->t = 0;
    m->life = 0.05f + size * 0.008f;
    m->spr = SP_MUZZLE + size * 2 + (rand() & 1);
    glow_add(p.x, p.y, 10 + size * 6, rgba(255, 170, 70, 190));
    light_add(p.x, p.y, 70 + size * 30, rgba(255, 210, 140, 255));
}

void muzzles_update(float dt) {
    for (int i = 0; i < MAX_MUZ; i++)
        if (muz[i].life > 0) { muz[i].t += dt; if (muz[i].t >= muz[i].life) muz[i].life = 0; }
}

void muzzles_draw(void) {
    for (int i = 0; i < MAX_MUZ; i++) {
        Muz *m = &muz[i];
        if (m->life <= 0) continue;
        const SprRect *s = &SPR[m->spr];
        spr_rot_piv(m->spr, m->p.x, m->p.y, 0, s->h / 2.f, m->ang, cosf(m->ang) < 0, WHITE);
        glow_add(m->p.x + cosf(m->ang) * 4, m->p.y + sinf(m->ang) * 4, 8 + s->w * 0.4f, rgba(255, 190, 90, 150));
    }
}

void shake_add(float a) {
    if (a > G.shake) G.shake = a;
}

void text(const char *s, float x, float y, int size, Color c) {
    DrawTextEx(GetFontDefault(), s, (Vector2){roundf(x), roundf(y)}, (float)size, (float)(size / 10), c);
}

int text_w(const char *s, int size) { return (int)MeasureTextEx(GetFontDefault(), s, (float)size, (float)(size / 10)).x; }

void text_c(const char *s, float x, float y, int size, Color c) { text(s, x - text_w(s, size) / 2, y, size, c); }

void text_sh(const char *s, float x, float y, int size, Color c) {
    int o = size >= 20 ? 2 : 1;
    text(s, x + o, y + o, size, rgba(20, 12, 28, c.a));
    text(s, x, y, size, c);
}

void text_csh(const char *s, float x, float y, int size, Color c) { text_sh(s, x - text_w(s, size) / 2, y, size, c); }

void panel(float x, float y, float w, float h, Color bg, Color border) {
    int X = (int)x, Y = (int)y, W = (int)w, H = (int)h;
    DrawRectangle(X + 1, Y, W - 2, H, bg);
    DrawRectangle(X, Y + 1, W, H - 2, bg);
    DrawRectangle(X + 1, Y, W - 2, 1, border);
    DrawRectangle(X + 1, Y + H - 1, W - 2, 1, border);
    DrawRectangle(X, Y + 1, 1, H - 2, border);
    DrawRectangle(X + W - 1, Y + 1, 1, H - 2, border);
}

void dust_puff(Vector2 p, int n, float spd) {
    // dust off dry ground, a powder of snow off snow
    int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
    int t = tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H ? ter[ty][tx] : T_SAND;
    bool snow = t == T_SNOW || t == T_DEEP || t == T_PACKED || t == T_ICE;
    Color c = snow ? rgba(240, 246, 252, 255) : t == T_GRASS || t == T_PINE ? rgba(170, 160, 120, 255) : rgba(226, 198, 150, 255);
    for (int i = 0; i < n; i++)
        part_add(PA_DUST, (Vector2){p.x + frange(-3, 3), p.y + frange(-2, 2)}, vpolar(frange(0, 6.283f), spd * frange(0.3f, 1.f)), frange(0.35f, 0.7f), frange(1.6f, 3.2f), c);
}

bool on_screen(Vector2 p, float m) {
    return p.x > cam.x - m && p.y > cam.y - m && p.x < cam.x + WVW + m && p.y < cam.y + WVH + m;
}

// wraps to a width; also says how wide the widest line came out, when asked
int text_wrap_ex(const char *s, float x, float y, int w, int size, Color c, bool draw, int *widest, bool center);
int text_wrap(const char *s, float x, float y, int w, int size, Color c, bool draw) { return text_wrap_ex(s, x, y, w, size, c, draw, NULL, false); }
int text_wrap_ex(const char *s, float x, float y, int w, int size, Color c, bool draw, int *widest, bool center) {
    char line[400];
    int n = 0, lines = 0, lastSp = -1;
    if (widest) *widest = 0;
    const char *p = s, *lineStart = s;
    while (1) {
        char ch = *p;
        if (ch == ' ') lastSp = n;
        if (ch && ch != '\n') { if (n < 398) line[n++] = ch; }
        line[n] = 0;
        bool brk = ch == 0 || ch == '\n';
        if (!brk && text_w(line, size) > w && lastSp > 0) {
            line[lastSp] = 0;
            int lw = text_w(line, size);
            if (widest && lw > *widest) *widest = lw;
            if (draw) text(line, center ? x - lw / 2 : x, y + lines * (size + 2), size, c);
            lines++;
            p = lineStart + lastSp + 1;
            lineStart = p; n = 0; lastSp = -1;
            continue;
        }
        if (brk) {
            int lw = text_w(line, size);
            if (widest && lw > *widest) *widest = lw;
            if (draw) text(line, center ? x - lw / 2 : x, y + lines * (size + 2), size, c);
            lines++;
            if (!ch) break;
            lineStart = p + 1; n = 0; lastSp = -1;
        }
        p++;
    }
    return lines * (size + 2);
}

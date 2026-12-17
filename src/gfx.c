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
static RenderTexture2D rt, lightRT, maskRT;
static Shader solidSh;
int VW = 480, VH = 270, VSCALE = 2;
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
    int w = GetScreenWidth(), h = GetScreenHeight();
    if (w < 64 || h < 64) return;
    int sc = (int)floorf(h / 270.f + 0.35f);
    if (sc < 1) sc = 1;
    int vw = (w + sc - 1) / sc, vh = (h + sc - 1) / sc;
    if (vw == VW && vh == VH && sc == VSCALE && rt.id) return;
    VW = vw; VH = vh; VSCALE = sc;
    if (rt.id) UnloadRenderTexture(rt);
    if (lightRT.id) UnloadRenderTexture(lightRT);
    if (maskRT.id) UnloadRenderTexture(maskRT);
    rt = LoadRenderTexture(VW, VH);
    lightRT = LoadRenderTexture(VW, VH);
    maskRT = LoadRenderTexture(VW, VH);
    SetTextureFilter(maskRT.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(rt.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(lightRT.texture, TEXTURE_FILTER_POINT);
}

void gfx_init(void) {
    Image im = LoadImageFromMemory(".png", atlas_png, (int)(atlas_png_end - atlas_png));
    atlas = LoadTextureFromImage(im);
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

void gfx_present(void) {
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(rt.texture, (Rectangle){0, 0, (float)VW, -(float)VH}, (Rectangle){0, 0, (float)VW * VSCALE, (float)VH * VSCALE}, (Vector2){0, 0}, 0, WHITE);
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
    // the hood: sackcloth at the edges of a wide, ragged pair of eye holes
    float rx = w * 0.44f, ry = h * 0.62f, ex = w * 0.13f;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float d1 = hypotf((x - (cx - ex)) / rx, (y - cy + h * 0.02f) / ry), d2 = hypotf((x - (cx + ex)) / rx, (y - cy + h * 0.02f) / ry);
            float d = fminf(d1, d2) + (fhf(x / 3, y / 3, 7) - 0.5f) * 0.08f;
            float t = smooth01(0.80f, 1.08f, d);
            float a = 0.12f + 0.80f * t;
            int weave = ((x + y) % 4 < 2) ^ ((x - y) % 4 < 2);
            Color c = weave ? rgba(46, 34, 20, 255) : rgba(30, 22, 14, 255);
            px[y * w + x] = (Color){c.r, c.g, c.b, (unsigned char)(255 * a)};
        }
    faceTex[0] = LoadTextureFromImage(im);
    // the gas mask: one wide goggle lens, a rubber skirt round the edge, scuffed glass
    float A = w * 0.485f, B = h * 0.47f, gy = cy - h * 0.01f;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float u = (x - cx) / A, v = (y - gy) / B;
            float e = powf(fabsf(u), 4) + powf(fabsf(v), 4);
            // the nose pocket pushes the bottom edge up in the middle
            float nose = v > 0 ? 0.55f * expf(-u * u * 40) * v * v : 0;
            float q = powf(e + nose, 0.25f);
            Color c;
            float a;
            if (q > 1) { c = rgba(8, 8, 10, 255); a = 0.96f; }
            else if (q > 0.975f) {
                float shine = clampf(-v * 0.8f - u * 0.3f, 0, 1);
                c = rgba((unsigned char)(48 + 46 * shine), (unsigned char)(50 + 46 * shine), (unsigned char)(48 + 42 * shine), 255);
                a = 1;
            } else { c = rgba(16, 26, 24, 255); a = 0.14f + 0.22f * powf(q, 6); }
            px[y * w + x] = (Color){c.r, c.g, c.b, (unsigned char)(255 * a)};
        }
    // the hose, dropping away out of the bottom corner
    for (float t = 0; t <= 1; t += 0.002f) {
        float hx_ = w * (0.57f + 0.07f * t), hy_ = h * (0.89f + 0.14f * t * t), r = h * (0.032f + 0.01f * t);
        for (int yy = (int)(hy_ - r); yy <= (int)(hy_ + r); yy++)
            for (int xx = (int)(hx_ - r); xx <= (int)(hx_ + r); xx++) {
                float d = hypotf(xx - hx_, yy - hy_) / r;
                if (d > 1 || xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
                int ring = ((int)(t * 60)) & 1;
                Color c = ring ? rgba(14, 14, 16, 255) : rgba(30, 30, 34, 255);
                if (d < 0.35f && yy < hy_) c = rgba(58, 58, 64, 255);
                px[yy * w + xx] = c;
            }
    }
    for (int s = 0; s < 10; s++) {
        unsigned sd = (unsigned)(s * 7 + 3);
        float x0 = cx + (fhf(sd, 1, 11) - 0.5f) * A * 1.6f, y0 = gy + (fhf(sd, 2, 11) - 0.5f) * B * 1.4f;
        float dir = fhf(sd, 3, 11) * 6.283f, len = 20 + fhf(sd, 4, 11) * 55, bend = (fhf(sd, 5, 11) - 0.5f) * 0.6f;
        for (float t = 0; t <= len; t += 0.5f) {
            float dd = dir + bend * t / len;
            int xx = (int)(x0 + cosf(dd) * t), yy = (int)(y0 + sinf(dd) * t);
            if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
            float u = (xx - cx) / A, v = (yy - gy) / B;
            if (powf(fabsf(u), 4) + powf(fabsf(v), 4) > 0.85f) continue;
            blend_px(px, w, h, xx, yy, rgba(222, 228, 220, 255), 0.12f + 0.05f * sinf(t * 0.4f));
        }
    }
    for (int s = 0; s < 6; s++) {
        unsigned sd = (unsigned)(s * 13 + 5);
        float x0 = cx + (fhf(sd, 1, 23) - 0.5f) * A * 1.6f, y0 = gy + (fhf(sd, 2, 23) - 0.5f) * B * 1.4f, rr = 10 + fhf(sd, 3, 23) * 20;
        for (int yy = (int)(y0 - rr); yy <= (int)(y0 + rr); yy++)
            for (int xx = (int)(x0 - rr); xx <= (int)(x0 + rr); xx++) {
                float d = hypotf(xx - x0, yy - y0) / rr;
                if (d >= 1) continue;
                float u = (xx - cx) / A, v = (yy - gy) / B;
                if (powf(fabsf(u), 4) + powf(fabsf(v), 4) > 0.85f) continue;
                blend_px(px, w, h, xx, yy, rgba(196, 200, 188, 255), 0.06f * (1 - d * d) * (0.6f + 0.4f * fhf(xx, yy, 29)));
            }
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
    for (int i = 0; i < n; i++)
        part_add(PA_DUST, (Vector2){p.x + frange(-3, 3), p.y + frange(-2, 2)}, vpolar(frange(0, 6.283f), spd * frange(0.3f, 1.f)), frange(0.35f, 0.7f), frange(1.6f, 3.2f), rgba(226, 198, 150, 255));
}

bool on_screen(Vector2 p, float m) {
    return p.x > cam.x - m && p.y > cam.y - m && p.x < cam.x + VW + m && p.y < cam.y + VH + m;
}

int text_wrap(const char *s, float x, float y, int w, int size, Color c, bool draw) {
    char line[200];
    int n = 0, lines = 0, lastSp = -1;
    const char *p = s, *lineStart = s;
    while (1) {
        char ch = *p;
        if (ch == ' ') lastSp = n;
        if (ch && ch != '\n') { if (n < 198) line[n++] = ch; }
        line[n] = 0;
        bool brk = ch == 0 || ch == '\n';
        if (!brk && text_w(line, size) > w && lastSp > 0) {
            line[lastSp] = 0;
            if (draw) text(line, x, y + lines * (size + 2), size, c);
            lines++;
            p = lineStart + lastSp + 1;
            lineStart = p; n = 0; lastSp = -1;
            continue;
        }
        if (brk) {
            if (draw) text(line, x, y + lines * (size + 2), size, c);
            lines++;
            if (!ch) break;
            lineStart = p + 1; n = 0; lastSp = -1;
        }
        p++;
    }
    return lines * (size + 2);
}

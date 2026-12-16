#include "game.h"
#include "incbin.h"

#define X(n) INCBIN(sfxd_##n, "res/sfx/" #n ".ogg")
#include "sfx_list.h"
#undef X

static const unsigned char *const SD_[SFX_COUNT] = {
#define X(n) sfxd_##n,
#include "sfx_list.h"
#undef X
};
static const unsigned char *const SE_[SFX_COUNT] = {
#define X(n) sfxd_##n##_end,
#include "sfx_list.h"
#undef X
};

#define VOICES 5
static Sound snd[SFX_COUNT][VOICES];
static int sndNext[SFX_COUNT];
static float sndLast[SFX_COUNT];
static bool sndOK;
static void loops_init(void);
void audio_init(void) {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    for (int i = 0; i < SFX_COUNT; i++) {
        Wave w = LoadWaveFromMemory(".ogg", SD_[i], (int)(SE_[i] - SD_[i]));
        snd[i][0] = LoadSoundFromWave(w);
        UnloadWave(w);
        for (int v = 1; v < VOICES; v++) snd[i][v] = LoadSoundAlias(snd[i][0]);
        sndLast[i] = -1;
    }
    sndOK = true;
    loops_init();
}

void sfx(int id, float vol, float pitch) {
    if (!sndOK || id < 0 || id >= SFX_COUNT) return;
    float now = (float)GetTime();
    if (now - sndLast[id] < 0.028f) return;
    sndLast[id] = now;
    Sound s = snd[id][sndNext[id]];
    sndNext[id] = (sndNext[id] + 1) % VOICES;
    SetSoundVolume(s, clampf(vol * SV.volSfx, 0, 1));
    SetSoundPitch(s, pitch * (G.timeScale < 0.8f ? 0.75f : 1));
    PlaySound(s);
}

void sfx_at(int id, Vector2 p, float vol, float pitch) {
    float d = vdist(p, P.pos);
    if (d > 620) return;
    sfx(id, vol * clampf(1.f - (d - 110) / 480.f, 0.1f, 1.f), pitch);
}

// ---------------------------------------------------------------- running sounds
// Each kind of loop has a few voices. Every frame the things making that sound report in; the loudest ones get a voice,
// and a voice stays with the same thing while it is among them, so its pitch glides instead of jumping.
#define X(n) INCBIN(loopd_##n, "res/loops/" #n ".wav")
#include "loop_list.h"
#undef X
static const unsigned char *const LD_[LP_COUNT] = {
#define X(n) loopd_##n,
#include "loop_list.h"
#undef X
};
static const unsigned char *const LE_[LP_COUNT] = {
#define X(n) loopd_##n##_end,
#include "loop_list.h"
#undef X
};
#define LVOICES 3
#define LQMAX 24
typedef struct { Music m; int id; float vol, pitch, pan; bool ok, started, playing; } LVoice;
typedef struct { int id; float vol, pitch, pan; } LEmit;
static LVoice LV[LP_COUNT][LVOICES];
static LEmit LQ[LP_COUNT][LQMAX];
static int LQn[LP_COUNT];

static void loops_init(void) {
    for (int t = 0; t < LP_COUNT; t++)
        for (int v = 0; v < LVOICES; v++) {
            LVoice *L = &LV[t][v];
            L->m = LoadMusicStreamFromMemory(".wav", LD_[t], (int)(LE_[t] - LD_[t]));
            L->ok = L->m.stream.buffer != NULL && L->m.frameCount > 0;
            L->m.looping = true;
            L->id = -1; L->pitch = 1; L->pan = 0.5f;
        }
}

void loop_at(int lp, int id, Vector2 pos, float vol, float pitch) {
    if (!sndOK || lp < 0 || lp >= LP_COUNT || vol <= 0.002f) return;
    float d = vdist(pos, P.pos);
    float g = vol * clampf(1.f - (d - 90) / 520.f, 0, 1);
    if (g <= 0.002f) return;
    LEmit e = {id, g, clampf(pitch, 0.25f, 3), 0.5f - clampf((pos.x - P.pos.x) / 700.f, -0.22f, 0.22f)};
    if (LQn[lp] < LQMAX) { LQ[lp][LQn[lp]++] = e; return; }
    int q = 0;
    for (int i = 1; i < LQMAX; i++) if (LQ[lp][i].vol < LQ[lp][q].vol) q = i;
    if (LQ[lp][q].vol < g) LQ[lp][q] = e;
}

void loops_update(float dt) {
    if (!sndOK) return;
    float slow = G.timeScale < 0.8f ? 0.75f : 1;
    for (int t = 0; t < LP_COUNT; t++) {
        LEmit *Q = LQ[t];
        int n = LQn[t];
        for (int i = 1; i < n; i++) { LEmit k = Q[i]; int j = i - 1; while (j >= 0 && Q[j].vol < k.vol) { Q[j + 1] = Q[j]; j--; } Q[j + 1] = k; }
        if (n > LVOICES) n = LVOICES;
        int vfor[LVOICES], got[LVOICES] = {0};
        for (int v = 0; v < LVOICES; v++) vfor[v] = -1;
        for (int e = 0; e < n; e++)
            for (int v = 0; v < LVOICES; v++)
                if (vfor[v] < 0 && LV[t][v].id == Q[e].id) { vfor[v] = e; got[e] = 1; break; }
        for (int e = 0; e < n; e++) {
            if (got[e]) continue;
            int best = -1;
            for (int v = 0; v < LVOICES; v++) if (vfor[v] < 0 && (best < 0 || LV[t][v].vol < LV[t][best].vol)) best = v;
            if (best < 0) break;
            vfor[best] = e;
            LVoice *L = &LV[t][best];
            L->id = Q[e].id;
            if (L->vol < 0.03f) { L->pitch = Q[e].pitch; L->pan = Q[e].pan; }
        }
        for (int v = 0; v < LVOICES; v++) {
            LVoice *L = &LV[t][v];
            if (!L->ok) continue;
            float tv = vfor[v] >= 0 ? Q[vfor[v]].vol : 0;
            if (vfor[v] >= 0) {
                L->pitch += (Q[vfor[v]].pitch - L->pitch) * clampf(dt * 7, 0, 1);
                L->pan += (Q[vfor[v]].pan - L->pan) * clampf(dt * 5, 0, 1);
            }
            L->vol += (tv - L->vol) * clampf(dt * (tv > L->vol ? 9 : 6), 0, 1);
            if (tv == 0 && L->vol < 0.004f) L->vol = 0;
            if (L->vol > 0) {
                if (!L->playing) { if (L->started) ResumeMusicStream(L->m); else { PlayMusicStream(L->m); L->started = true; } L->playing = true; }
                SetMusicVolume(L->m, clampf(L->vol * SV.volSfx, 0, 1));
                SetMusicPitch(L->m, L->pitch * slow);
                SetMusicPan(L->m, L->pan);
                UpdateMusicStream(L->m);
            } else if (L->playing) {
                PauseMusicStream(L->m);
                L->playing = false;
                L->id = -1;
            }
        }
        LQn[t] = 0;
    }
}

// cut every running sound at once: a reload, a death, the title screen
void loops_hush(void) {
    if (!sndOK) return;
    for (int t = 0; t < LP_COUNT; t++) {
        LQn[t] = 0;
        for (int v = 0; v < LVOICES; v++) {
            LVoice *L = &LV[t][v];
            if (L->playing) PauseMusicStream(L->m);
            L->playing = false; L->vol = 0; L->id = -1;
        }
    }
}

void loops_debug(char *out, int n) {
    int k = 0;
    out[0] = 0;
    for (int t = 0; t < LP_COUNT && k < n - 40; t++)
        for (int v = 0; v < LVOICES; v++)
            if (LV[t][v].playing) k += snprintf(out + k, (size_t)(n - k), "%d:%d id%d v%.2f p%.2f  ", t, v, LV[t][v].id, LV[t][v].vol, LV[t][v].pitch);
}

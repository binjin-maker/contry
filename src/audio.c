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

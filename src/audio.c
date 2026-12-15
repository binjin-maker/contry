#include "game.h"

#ifdef _WIN32
#define DG_RSEC ".section .rdata,\"dr\"\n"
#else
#define DG_RSEC ".section .rodata\n"
#endif
#define INCBIN(sym, file)                                                                                         \
    __asm__(DG_RSEC ".balign 16\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.globl " #sym "_end\n" #sym \
            "_end:\n.byte 0\n.text\n");                                                                            \
    extern const unsigned char sym[], sym##_end[];

#define X(n) INCBIN(sfxd_##n, "res/sfx/" #n ".ogg")
#include "sfx_list.h"
#undef X

INCBIN(mu_title, "res/music/title.ogg")
INCBIN(mu_day1, "res/music/day1.ogg")
INCBIN(mu_day2, "res/music/day2.ogg")
INCBIN(mu_day3, "res/music/day3.ogg")
INCBIN(mu_town, "res/music/town.ogg")
INCBIN(mu_night, "res/music/night.ogg")
INCBIN(mu_fight, "res/music/fight.ogg")
INCBIN(mu_boss, "res/music/boss.ogg")
INCBIN(mu_duel, "res/music/duel.ogg")
INCBIN(mu_death, "res/music/death.ogg")

static const unsigned char *const MD[MU_COUNT] = {mu_title, mu_day1, mu_day2, mu_day3, mu_town, mu_night, mu_fight, mu_boss, mu_duel, mu_death};
static const unsigned char *const ME[MU_COUNT] = {mu_title_end, mu_day1_end, mu_day2_end, mu_day3_end, mu_town_end, mu_night_end, mu_fight_end, mu_boss_end, mu_duel_end, mu_death_end};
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
static Music mus[MU_COUNT];
static bool musOK[MU_COUNT];
static float musVol[MU_COUNT];
static int musCur = -1;
static float musFadeSpd = 1.f;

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
    SetAudioStreamBufferSizeDefault(8192);
    for (int i = 0; i < MU_COUNT; i++) {
        mus[i] = LoadMusicStreamFromMemory(".ogg", MD[i], (int)(ME[i] - MD[i]));
        musOK[i] = IsMusicValid(mus[i]);
        if (musOK[i]) mus[i].looping = true;
    }
    SetAudioStreamBufferSizeDefault(2048);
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

int music_cur(void) { return musCur; }

void music_play(int track, float fade) {
    if (track == musCur) return;
    musCur = track;
    musFadeSpd = fade > 0.01f ? 1.f / fade : 100.f;
    if (track >= 0 && musOK[track] && musVol[track] <= 0.001f) {
        SeekMusicStream(mus[track], 0);
        PlayMusicStream(mus[track]);
    }
}

void music_update(float dt) {
    for (int i = 0; i < MU_COUNT; i++) {
        if (!musOK[i]) continue;
        float tgt = i == musCur ? 1.f : 0.f;
        float d = tgt - musVol[i];
        float sp = musFadeSpd * dt;
        musVol[i] += d > 0 ? fminf(d, sp) : fmaxf(d, -sp);
        if (musVol[i] <= 0.001f && tgt == 0) {
            if (IsMusicStreamPlaying(mus[i])) StopMusicStream(mus[i]);
            musVol[i] = 0;
            continue;
        }
        if (!IsMusicStreamPlaying(mus[i])) PlayMusicStream(mus[i]);
        SetMusicVolume(mus[i], musVol[i] * SV.volMusic * 0.7f * (G.paused ? 0.5f : 1));
        UpdateMusicStream(mus[i]);
    }
}

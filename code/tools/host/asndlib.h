#pragma once
#include "gccore.h"
#define SND_UNUSED 0
#define VOICE_MONO_16BIT 0
#define ASND_Init() ((void)0)
#define ASND_Pause(p) ((void)0)
#define ASND_StatusVoice(v) (rand() & 1)
void hostVoice(const void *p, int n, int hz, int l);
#define ASND_SetVoice(v, f, hz, d, p, n, l, r, cb) hostVoice(p, n, hz, l)
#define ASND_SetInfiniteVoice(v, f, hz, d, p, n, l, r) hostVoice(p, n, hz, l)
#define ASND_ChangeVolumeVoice(v, l, r) ((void)(l), (void)(r))
#define ASND_SetCallback(f) ((void)(f))

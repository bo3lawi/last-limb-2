/* the mixer of a program without sound: whoever needs its own brings one */
#include "../../../source/sound.h"
__attribute__((weak)) void playAt(Snd, V3, float, float) {}
__attribute__((weak)) void loopAt(int, Snd, V3, float, float) {}
__attribute__((weak)) void announce(Line, int, Line) {}
__attribute__((weak)) void voice(float, Voice, const V3 *, int, Throat, float) {}
__attribute__((weak)) void soundHush(float) {}
__attribute__((weak)) float voiceLine(const char *, V3, int, float, float) { return 0; }

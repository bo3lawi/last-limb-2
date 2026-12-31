#pragma once
#include "mode.h"
/* Test drive through all arenas, see tour.cpp. Only in builds with -DLL_TOUR */
#ifdef LL_TOUR
extern const Mode tour; void tourStart(); void tourNote(int); bool tourHold(); void tourSee(int slot, bool scene); extern float tourW, tourH;
#endif

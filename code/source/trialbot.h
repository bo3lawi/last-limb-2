#pragma once
#include "trial.h"
/* A made up player for the challenges, for tests only: tools/sim/challenge.cpp and the rig (LL_TRIAL). Moves the remote as a hand does. */
void botReset(int seed, float skill);                            /* skill 0 a beginner .. 1 very good */
void botPad(int slot, float dt);                                 /* fills pads[game.side[slot].pad] for this picture */

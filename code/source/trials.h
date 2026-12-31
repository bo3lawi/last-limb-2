#pragma once
#include "trial.h"
/* what trials.cpp puts into its table */
#define GAME(n) namespace n { void begin(); void step(float dt); void draw(int slot, float l, float r); void solid(); void shine(int slot); void end(); }
GAME(melon) GAME(cutline) GAME(arrows) GAME(heads) GAME(knives) GAME(iron) GAME(laststand) GAME(bowling) GAME(knighting)
#undef GAME

/* lines of light in the world, from shine(): between two places; a circle that looks at the camera */
void beam(V3 a, V3 b, float w, Col c);
void circle(V3 at, float r, float w, Col c);
void trialHint(float mid, float w, const char *s);      /* a line of help at the bottom, on a dark strip */
namespace knives { bool mark(int s, float &x, float &y); } namespace bowling { int state(int s); int still(int s, float *x); } namespace knighting { int wants(int s, V3 *p); }     /* what trialbot.cpp has to see */

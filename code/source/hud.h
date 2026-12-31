#pragma once
#include "gfx.h"
/* What stands on the picture of a fight (drawn by drawHud() of view.h). It reads fighters, events, style, finishers and bosses by itself and shows things only while
 * they matter. slot: 1 the first player, 0 the second. Everything lies inside of the visible area, at 4:3, 16:9 and in half a picture. */
void hudBanner(const char *title, const char *sub = 0, Col c = {255, 214, 120, 255}, float seconds = 2.2f);      /* large, for everybody: "Wave 3" */
void hudShouts(int slot);                                                 /* only what is shouted over the heads, for a mode with a picture of its own */
void hudKeep(int slot, float x0, float y0, float x1, float y1);           /* a place the mode draws on itself: words over heads keep off it; every picture */
void hudCue(int slot, const char *text, Col c, float size);              /* a word for this moment ("Now!") at the top beside the bars, so that nobody is hidden by it; every picture */
void hudInfo(int slot, const char *big, const char *small = 0);          /* top middle, quiet; for Mode::draw, every picture */
enum { GAIN_GOLD, GAIN_POINTS, GAIN_RENOWN, GAINS };
void hudGain(int slot, int kind, int amount, V3 from);                   /* small numbers that fly from a place of the world into the corner and add up there */
void hudHint(int slot, const char *text, const char *icon = 0, const char *atlas = "buttons");   /* a quiet line with a picture, for this picture only (hints.cpp) */
void hudReset();                                                         /* a new fight: called by itself when one begins */
extern bool hudOff;                                                      /* introductions, replay: nothing is drawn */

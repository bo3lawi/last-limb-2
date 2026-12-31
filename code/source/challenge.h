#pragma once
#include "mode.h"
/* Small games for one player, some of them for two against each other in split screen. Each lasts about a minute and gives a medal; best scores are in
 * profile.challenge. challenge.cpp: menu, card, countdown, score, result. trials_*.cpp: the games. things.cpp: what can be cut. */
enum { CH_MELON, CH_LINE, CH_ARROWS, CH_HEADS, CH_KNIVES, CH_IRON, CH_LAST, CH_BOWLING, CH_KNIGHT, CHALLENGES };   /* numbers of the save: never change the order */
enum { MED_NONE, MED_BRONZE, MED_SILVER, MED_GOLD, MED_CROWN };
extern const Mode challenge;
void challengeStart(int which, int pad, int pad2 = -1);          /* starts one of them from any menu, modeStart included */
bool challengeMenu(const Nav &nav, float dt);                    /* the list, with everything drawn; false: back */
int challengeMedals(int medal);                                  /* how many games have at least this medal */
const char *challengeName(int which);
void medalPic(int medal, float x, float y, float size, float a = 1);   /* its middle at x, y; MED_NONE: an empty place */

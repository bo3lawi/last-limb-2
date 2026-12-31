#pragma once
#include "gfx.h"
/* Scenes that come by themselves: a look round the arena with its name when a fight begins in a new place (or in another mode), the entry of a boss
 * (whoever is spawned with FB_BOSS while boss.id is set: name, title, announcer), and the last blow of a won fight once more (replay.h). A skips each of them.
 * During the look round and the replay fightStep does nothing; while a boss enters the players stand and nothing hurts them.
 *
 * A mode may say before openFight():
 *   introWish("The bandits' wood", "Free the smith")    shown in any case, with these lines instead of the arena's name
 *   introNone()                                         not this time (the player only starts over)
 * Nothing said: with the name of the arena, once, whenever the arena or the mode is another one than before. */
void introWish(const char *title, const char *sub = "");
void introNone();
extern bool introBosses;                        /* false: a mode shows its bosses in its own way */
bool showing();                                 /* one of these scenes is on: a mode should not write anything over it */
void showStop();                                /* leaving for a menu */
/* for hud.cpp */
bool introDraw();                               /* the card and the dark bars; false: none of these is on */
void showBars(float k); void showSkip(float a); bool showPressed();

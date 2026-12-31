#pragma once
#include "events.h"
/* What is heard and felt in a fight: every event of events.h becomes sounds with a place, voices, the announcer, the stands, and patterns in the motors of the remotes.
 * Nobody has to call play() in the rules: write an event. Works in every mode. */
void audioStep(float dt);                        /* once a picture of a fight, after the cameras (called by drawWorld). Does nothing new while the fight stands still */
void audioLeave();                               /* the fight is over or left for a menu: arena, loops and motors fall silent */
void audioEvent(const Event &e, float loud = 1); /* the sounds of one event again, for the replay: no announcer, no motors */
/* Motors: on and off in hundredths of a second, ends with 0. A stronger one (rank) replaces a weaker one that still runs */
void rumble(int slot, const u8 *pattern, int rank);
void audioCalm(bool on);                         /* true: no announcer lines for deeds and no stands from here, somebody else does it (style.cpp) */

#pragma once
/* The last seconds of a fight are written down, some thirty times a second: where every piece of a body, every weapon and every loose thing is.
 * After a won fight with a kill worth seeing it comes again from the side, slower towards the blow. What has been cut meanwhile is drawn where it still belonged. */
extern bool replayOn;                           /* false: never (challenges) */
void replayKeep();                              /* once a picture, after the fight has moved */
void replayForget();                            /* a new fight */
bool replayStep(float dt);                      /* true while it runs or begins now; fightStep waits */
void replayStop();
bool replayDraw();                              /* the sign */
void replaySwap(bool in);                       /* world.cpp: puts everybody where he was, and back */
bool replaying();

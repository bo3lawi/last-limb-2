#pragma once
#include "fight.h"
/* Old Wendel the cleaner: a man with a broom who comes in when a wave is over and enough lies about: the first of the dead goes to the gate by the ankle, the others and the pieces into his sack. The next wave waits for him a little.
 * Nothing touches him: he meets every blade with the broom and sends back whatever is thrown, without looking up from his work. */
void cleanerReset(); void cleanerStep(float dt);      /* alive.cpp */
int cleaner();                                        /* his number, -1 when he is not here */
bool cleanerBroom(Q &q, V3 &at);                      /* where to draw it, -z to the bristles */
bool cleanerHolds();                                  /* he is at work: the next wave waits, but not for ever */
void cleanerWanted();                                 /* a mode with waves, in every step: without it he stays away (story, campaign, duel) */
void cleanerCall();                                   /* for tests: he comes now */
struct CleanCount { int visits, corpses, pieces, parries, returned, disarms, left; float longest; }; extern CleanCount cleanCount;

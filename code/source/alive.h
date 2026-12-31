#pragma once
#include "fight.h"
/* The arena answers: looking around on foot, heads and limbs on the point of the sword, crows on the dead, the wounded who hold on to a leg.
 * alive.cpp the rules (nothing but the fight, so tools/sim plays it too) · alive_draw.cpp the crows. */

/* ---- looking round (obey in moves.cpp asks, camera.cpp shows). tilt: 1 at the ground before his feet, 0 as always, minus up */
struct Gaze { float tilt, hold; };
extern Gaze gaze[2];
extern bool lockOff[2];                             /* the player took the lock on the enemy off with Home: he turns and looks for himself, also in a fight */
bool roams(const Fighter &A);                       /* nobody is after him: the d-pad turns and tilts his view */
bool gazeKeys(Fighter &A, bool left, bool right, bool up, bool down, float dt, float &turn);     /* once a frame; true: the keys were used for looking */

/* ---- what is on the blade */
int spitted(const Fighter &A);                      /* number of the body, -1 */
void spitDrop(Fighter &A, V3 v = {0, 0, 0});        /* it slides off */
bool spitPut(Fighter &A, int body);                 /* for tests: puts it there */

/* ---- crows */
enum { CROWS = 7, CR_AWAY, CR_COMES, CR_EATS, CR_UP };
struct Crow { u8 st; V3 p, v, goal; float yaw, flap, t, peck, seed; s16 body; u16 serial; };
extern Crow crows[CROWS];
void aliveSolid() __attribute__((weak));            /* world.cpp draws them */

struct AliveCount { int spits, flings, scares, grabs, landed, scattered, crowsKilled; };
extern AliveCount aliveCount;                       /* for the tests */
extern bool aliveAll;                               /* for the tests: there are stands and an open sky, whatever the arena is */
void aliveShow(int what);                           /* the test rig: puts one of these things before the eyes of the player */
void aliveReset();                                  /* openFight() */
void aliveStep(float dt, float wdt);                /* the end of every step: dt of the hand, wdt of the world */

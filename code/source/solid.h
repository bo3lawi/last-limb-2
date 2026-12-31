#pragma once
#include "fight.h"
/* Things are solid. A remote cannot be stopped, a blade can: so every blade has two poses, where the hand wants it and where it is.
 * The rules (move.cpp) work out the wanted one exactly as before. solidStep() then keeps the blade out of walls, pillars, the ground, blades, shields, bodies and things,
 * and what is left between the two is one small offset:   blade = wanted pose + offset.
 * That is why it cannot feel like lag. The hand moves both at once, only the part of the way that leads into something is taken out; without a
 * contact the offset runs out within about a tenth of a second, and in free air there is none: the blade is the wanted pose, bit for bit.
 * Quick blows, clashes and stops at walls are still those of clash.cpp; this is for everything slower, and for the time after a blade was stopped.
 * What keeps the blade on the wrong side of a small thing for long lets it past (LET_GO), a pillar after the arm was drawn back.
 * The switch: Options, "Solid steel", profile.spare[0]. Off is the old game. */
inline bool solidOn = true;
void solidStep(float dt, float wdt);                /* once a frame, between the wishes and sweep(): dt real time (the hands of people), wdt that of the world */
/* hooks of move.cpp: the blade wants to move on from here; the owner turned round and took it along */
void solidWant(Fighter &A);
void solidTurn(Fighter &A, bool left, Q r);
float solidTame(const Fighter &A);                  /* 0..1: how much of the blade's speed is the hand's own. Catching up never hurts anybody */
bool solidLies(const Fighter &A, int whom);          /* the blade lay against him a moment ago and has hardly moved: too late to guard against it */
void solidBite(Fighter &A, int body, V3 at, V3 dir, float hold = 0);     /* an edge stays in wood for a moment, until it is drawn back; with hold (s) it is flesh: shorter, without the sound of wood */
void solidBite(Fighter &A, V3 at, V3 dir);               /* the same in something that stands there */
void solidReset();
/* for tests and whoever wants to know */
struct SolidInfo { bool touching, bound, flat, past; float behind, press; int on; };      /* behind: metres between the tip and where the hand wants it; press: how deep it leans; on: whom, -1; flat: it is ground, a wall or the top of something, where the blade slides as the hand does and may rest as long as it likes; past: it is let through a pillar now */
SolidInfo solidInfo(const Fighter &A, bool left = false);

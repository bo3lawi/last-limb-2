#pragma once
#include "fight.h"
/* Fire that spreads: hold a blade into a torch or a brazier and it burns for a while; what burns lights hay, burning hay lights people, and they run and throw themselves down. */
struct Blaze { V3 p; float t, size; s16 prop; };
enum { BLAZES = 6 }; extern Blaze blazes[BLAZES];     /* t: seconds left, 0 nothing burns there */
void fireReset(); void fireStep(float dt);            /* alive.cpp */
bool blazeAt(V3 p, int prop = -1);                    /* lights it; false: it burns already, or too much does */
float bladeBurns(int s);                              /* seconds left on the blade of player s */
bool firePanic(Fighter &A, struct Mind &m, struct Wish &w, float dt);      /* heartThink: he burns and thinks of nothing else */
extern V3 fireTest; struct FireCount { int lit, bales, panics, rolled, spread; }; extern FireCount fireCount;      /* tests: a torch stands there */

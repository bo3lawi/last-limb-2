#pragma once
#include "vec.h"
/* The arena as the rules see it: where people can stand, what stops a flying thing, what hurts. Plain data, filled by whoever
 * loads an arena (the fields are those of arena.h): empty `ground`, put things in, call placeReady(). The fight never asks what it looks like. */
enum { HZ_NONE, HZ_SPIKES, HZ_FIRE, HZ_PIT, HZ_BLADE };
struct Hazard { u8 kind; V3 at; float x, z, yaw; float phase; };        /* middle and half sizes; HZ_BLADE: swings through there */
extern Hazard hazards[12]; extern int hazardN;
struct PlaceBound { bool round; float x, z, r, x1, z1; };               /* round: middle and radius; else two corners. Several add up, let them overlap by a metre */
struct PlaceWall { float x0, z0, x1, z1, h; };
struct PlaceBlock { float x, z, r, h; };                                /* a pillar, a barrel */
struct PlaceSpawn { bool enemy; float x, z, yaw; };                     /* enemy false: where the players begin */
struct PlaceGate { V3 p; float yaw; };                                  /* yaw: which way they come in, 0 looks along -z */
struct Place {
	PlaceBound bound[28]; PlaceWall wall[48]; PlaceBlock block[80]; PlaceSpawn spawn[24]; PlaceGate gate[20];
	int bounds, walls, blocks, spawns, gates;
	float margin;                                       /* loose things may go so far beyond the bounds */
};
extern Place ground;
void placePlain(float r = 6.4f);                        /* the round arena of the first game: two gates, nothing in it */
void placeReady();                                      /* after filling: works out the size */
extern float placeR; extern V3 placeMid;                /* size and middle, for whoever needs only that */
extern V3 placeHeart;                                   /* where the fight is: people who come in walk towards it. The middle of an arena, in the long levels of the story the room of the moment */
V3 placeClamp(V3 p, float r, bool *wall = NULL);        /* the nearest place where somebody of radius r can stand; wall: he was pushed against something */
bool placeIn(V3 p);                                     /* inside the arena at all */
int placeHazard(V3 p, float r = 0);                     /* what is under or around him; -1 nothing, else number in hazards[] */
bool placeHit(V3 a, V3 b, float &t, V3 &n);             /* does something that flies from a to b hit a wall, a block or the ground; t: 0..1 */
bool placeFace(V3 a, V3 b, float &t, V3 &n);            /* the same for walls and the edge alone: no blocks, no ground (solid.cpp) */
bool placeSee(V3 a, V3 b);                              /* nothing high stands between */
V3 placeSteer(V3 p, V3 dir, float r, float side);       /* the way somebody takes who wants to go there and does not run into walls and fire; side 1 or -1: which way round he tries first */
/* rooms with necks and dead ends: where to go first to get from a to b, when they do not lie in one piece of the ground; else b itself */
V3 placeWay(V3 a, V3 b);
int placeGates(); V3 placeGate(int i, float &yaw);
V3 placeStart(int slot, float &yaw);                    /* where the players begin */
void placeStep(float dt);

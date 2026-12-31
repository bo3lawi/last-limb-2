#pragma once
#include "fight.h"
/* People who stand about in menus and stories: they breathe, look around and hold what they own. Only while no fight is on.
 *     stageCast(0, look, kit, place, yaw, ST_REST) once (or whenever something changes: it dresses him anew), then in every picture
 *     stageDraw(dt, eye, at, fov); gfx2D(); and what is written on top.
 * yaw 0 looks along +z as the models do. */
enum { ST_REST,        /* at ease: a long blade stands on its point, a pole beside him, short things hang in the hand */
	ST_GUARD,          /* ready to fight */
	ST_PROUD,          /* the weapon up in the air: he has won */
	ST_KNEEL };        /* on one knee, beaten */
void stageClear();                                  /* everything of the last fight goes away; stageCast does it by itself the first time. Before a fight begins as well (main.cpp) */
void stageCast(int i, const Look &k, const Kit &kit, V3 at, float yaw, int pose = ST_REST);     /* i: 0..7 */
void stageOff(int i);                               /* he goes; -1 all of them */
bool stageOn(int i);
void stageTurn(int i, float yaw); void stagePose(int i, int pose); void stageMove(int i, V3 at);
void stageDraw(float dt, V3 eye, V3 at, float fov);
extern float stageGlow;                             /* how much light of our own falls on them from beside the camera: dark arenas (1 usual) */
/* the camera named so in the arena's file, moving slowly; gives a place in front of it: far metres away, side to the right, on the ground */
void stageView(const char *view, float dt, V3 &eye, V3 &at, float &fov);
/* head and shoulders of somebody who speaks, x, y: middle, size: height of the box he is cut off by (units of gfx2D, which is on again afterwards) */
struct Portrait; void stageFace(const Portrait &p, float x, float y, float size, bool talks);
V3 stageSpot(V3 eye, V3 at, float far, float side, float *yaw = NULL);       /* yaw: he looks into the camera then */

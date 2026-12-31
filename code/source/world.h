#pragma once
#include "gfx.h"
/* The picture of the fight without the HUD. */
void drawWorld();                /* everybody who plays gets his part of the screen */
/* A mode may lead the camera of a side (0, 1): k = how much, 0 the usual one .. 1 entirely */
struct Lead { float k; V3 eye, at; float fov; };
extern Lead lead[2];
/* where a place of the world was seen in the last picture of this side, in the units of gfx2D for its part of the screen; false: behind the camera */
bool worldPoint(int side, V3 p, float &x, float &y);
void worldShow(V3 eye, V3 at, float fov);      /* the same scene from a place of your choice, over the whole screen: introductions, menus */
void worldStage(float t, float dt, V3 eye, V3 at, float fov);   /* only the arena, for menus: things given to meshDraw between stageBegin and this one are in it */
void stageBegin();
extern float worldAhead;         /* seconds by which flames, crowd and flags have gone on while the clock of the fight stood still */
void glow(V3 p, V3 x, V3 y, float r, Col c, u8 rim);
void glow(V3 p, float r, Col c);

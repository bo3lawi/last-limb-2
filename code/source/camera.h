#pragma once
#include "fight.h"
/* Where the pictures are taken from: behind the shoulder and a little higher the more enemies there are, through the eyes, from the side for the last
 * blow and for finishers, round the winner, over the fallen. Modes lead a camera with lead[] of world.h; whoever wants the whole screen for a scene sets `scene`. */
void cameraStep(float dt);                      /* once a picture, dt in real time, before anything is drawn */
void cameraPut(int slot);                       /* the camera for this player's part of the screen */
bool cameraInside(int slot);                    /* he looks through his own eyes right now: his head is not drawn */
bool cameraShot(int slot);                      /* a kill or a finisher is shown from the side: the HUD keeps quiet */
void cameraReset();                             /* the next picture starts from the usual place without a flight */
struct Scene { bool on; V3 eye, at; float fov; };   /* one picture over the whole screen, whoever plays: introductions, replay */
extern Scene scene;
/* a free place at the side of two people, about so far away; `side` 1 or -1 is tried first, 0: whichever sees more */
V3 cameraBeside(V3 mid, V3 along, float far, float up, float &side);

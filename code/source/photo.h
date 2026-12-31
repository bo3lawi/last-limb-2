#pragma once
#include "menu.h"
/* Pictures for bug reports, taken on the remote: /shared2/llphoto/photo01.bmp, beside each one photo01.txt with the last seconds of the fight in numbers (who, where, doing what).
 * On the pause menu 2 takes what is on the screen; the line "Photo" goes round the scene first. */
void photoKeep();                               /* once a picture while people fight: writes down where everybody is */
void photoTake();                               /* the next picture is kept; until then nothing may be drawn over the world */
bool photoWanted();
void photoGrab();                               /* before gfxEnd: reads it back and writes the files, if one is wanted */
void photoNote(float dt);                       /* "Photo 3 saved" for a moment */
void photoOpen(int slot);                       /* the camera that goes round, starting with this player */
bool photoRun(const Nav &nav, float dt);        /* draws the scene; false: back to the menu */

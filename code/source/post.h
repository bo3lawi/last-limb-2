#pragma once
#include "gfx.h"
/* What happens to the picture when the world is drawn and before the HUD comes on top: glow, colours of the arena, darker corners, blows and wounds.
 * Between two pictures: set what is wanted in postFx[side] (0 right half or the second player, 1 left half or the only player); it is used up by postDraw. */
struct PostFx {
	float hurt = 0;          /* 0..1 red corners */
	float grey = 0;          /* 0..1 colours go away: dying, dead */
	float blur = 0;          /* 0..1 the picture flies past the middle: a slow kill, a charge */
	float flash = 0;         /* 0..1 towards flashC */
	Col flashC = {255, 255, 255, 255};
	float dark = 0;          /* 0..1 black: fading in and out */
};
extern PostFx postFx[2];
void postGrade(const char *name, float strength);     /* the look of an arena: warm, cold, noon, night, fire, crypt, dusk; "" none */
void postDraw(int parts);                             /* 1 or 2 pictures side by side; leaves the chip ready for gfx2D */
extern bool postOn;                                   /* test */

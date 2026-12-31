#pragma once
#include "fight.h"
/* Things that are tossed, stand or hang and can be cut: real bodies with models (assets fruit/, prop/), used by the challenges and the practice yard.
 * They fly by themselves (in an arc that hangs for a moment at its highest place, so that a swing can meet it) and tell what a blade did to them. */
enum ThingKind { TK_MELON, TK_PUMPKIN, TK_CABBAGE, TK_APPLE, TK_ORANGE, TK_TURNIP, TK_CHEESE, TK_HAM, TK_BOMB,     /* tossed */
	TK_ROLL, TK_LOG, TK_CANDLE, TK_DUMMY, TK_DHEAD, TK_DARMS, TK_KINDS };                                       /* stand; the last three make a straw man */
struct ThingType { const char *name, *model; float scale, r, y0, y1, r1; Mat mat; Col juice; float tough; int points; };   /* its solid: a ball (r1 > 0: radius at both ends) or a post from y0 to y1 */
extern const ThingType thingTypes[TK_KINDS];
struct Thing {
	bool used, fixed, flying, cut, gold; u8 kind; s8 side;       /* fixed: stands or hangs, what the blade leaves stays there; side: whose lane, -1 anybody's */
	s16 body; u16 serial;
	Q q;                                                         /* of what stands: foot and q may be moved while it is whole */
	V3 from, apex, foot, v, spin; float t, up, fall, age;        /* flight: up seconds to the apex, then it falls with fall m/s2. foot: what stands holds on here */
	int tag, pieces;                                             /* tag: free for the game */
};
enum { THINGS = 48 };
extern Thing things[THINGS];
enum { TE_CUT, TE_AGAIN, TE_KNOCK, TE_LAND };                    /* cut in two; a piece cut once more; hit, but not cut; it fell to the ground whole */
struct ThingEvent { int what, thing, by; V3 at, n; float speed, arc, edge; const BlowLog *blow; };   /* at, n: place and direction of the cut in the world; by: slot of the fighter, -1 */
int thingStand(int kind, V3 foot, Q q, int side = -1);           /* foot: the origin of its model */
int thingToss(int kind, int side, V3 from, V3 apex, float up, float fall = 5);
void thingsStep(float dt, void (*on)(const ThingEvent &e));      /* once a picture, dt as the fight counts it */
void thingsClear();
void thingGone(int i);                                           /* it and its pieces vanish */
void thingFall(int i, V3 v);                                     /* lets go of it: from now on it is a loose body */
V3 thingAt(const Thing &t);                                      /* the middle of its model */
Xf thingXf(const Thing &t);
void thingsShine();                                              /* gold, burning fuses; from Mode::shine */

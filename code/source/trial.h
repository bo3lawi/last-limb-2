#pragma once
#include "challenge.h"
#include "things.h"
#include "fx.h"
#include "sound.h"
#include "ui.h"
#include "world.h"
/* What the games of challenge.h are made of; only for trials_*.cpp and challenge.cpp. Players: slot 1 the first, slot 0 the second one. */
struct Trial {
	const char *name, *text, *how[3];                    /* title, one line for the list, three short lines for the card */
	const char *icon, *motion;                           /* pictures of the atlases icons and motions */
	const char *arena; u8 weapon, stand; bool shield;    /* stand: see game.stand; shield: with a Nunchuk */
	bool high;                                           /* the camera looks over his head, so that nothing before him is hidden */
	bool two; float seconds; u32 medal[4]; const char *unit;       /* two: also for two players; seconds 0: until it is over by itself; bronze, silver, gold, crown */
	void (*begin)();                                     /* everybody stands in his place */
	void (*step)(float dt);                              /* dt as the fight counts it; also runs while counting down (trialOn false) */
	void (*draw)(int slot, float l, float r); void (*solid)(); void (*shine)(int slot); void (*end)();   /* all may be NULL */
};
extern const Trial trials[CHALLENGES];
struct Runner { int score, chain, bestChain, hits, miss; float chainT, shown, pulse, up, lost; bool out; V3 at; float yaw; };   /* out: he is done, the other one may go on. at, yaw: his place */
extern Runner runs[2]; extern float trialT; extern bool trialOn;   /* seconds played; it counts */
extern int trialNow; extern bool trialTwo, trialHigh;    /* trialHigh: Trial::high, may be changed while it runs */
extern V3 trialEye, trialLook; extern float trialFov;                           /* its place and what it looks at, as for ahead(); begin() may change them */
int playersN(); int sideOf(int n);                       /* 0, 1 -> slots 1, 0 */
V3 ahead(int slot, float right, float up, float away);   /* a place as the player sees it from where he stands */
Q towards(int slot);                                     /* models that look along +z look at him */
void stage(V3 at, float yaw, float gap = 3.6f);          /* puts the players there, side by side */
void award(int slot, int n, V3 at, const char *what = NULL);     /* points, with a number that flies up; n < 0 in red */
void popup(int slot, V3 at, Col c, float size, const char *s);   /* writing in the world */
void chain(int slot, bool good, float keep = 0);         /* one more in a row, or it breaks. keep: seconds until it is forgotten, 0 never */
int factor(int slot);                                    /* 1 to 4 by the chain */
void trialEnd();                                         /* it is over before the time */
float trialLeft();
void banner(const char *s, Col c, float seconds = 1.2f); /* large, in the middle of both pictures */

#pragma once
#include "fight.h"
/* Finishers. An enemy who is broken (guard broken, parried or staggering and already hurt, begging, on the ground, frozen) can be ended at once:
 * a sign asks for one swing, whoever does it within the time sees a short scripted execution. Each player has his own and is safe meanwhile.
 *
 * For the HUD: while finishers[slot].offer draw the motion `way` (names of the atlas ui/motions in the order of FW_) at `at`, a ring that empties
 * with left / all, and light it with `match`. Events: E_SIGN (it appears), E_FINISH (the execution begins), E_FINISHED (the blow has landed).
 * For cameras: while `on`, fighters[slot] and fighters[victim] are led by the script for `dur` seconds of game time, t runs from 0;
 * `side` is the better side to look from (1 = from his right), `hit` is the moment of the blow. */
enum { FW_LEFT, FW_RIGHT, FW_UP, FW_DOWN, FW_STAB, FW_WAYS };        /* where the blade goes, as the player sees it; stab: a push */
enum FinishKind { FK_SPIN,      /* once round, head off */
	FK_ACROSS,                  /* cut in half across the belly */
	FK_SPLIT,                   /* and lengthwise, from above */
	FK_RUN,                     /* run through and kicked off the blade */
	FK_ARMS,                    /* one arm, the other arm, and the boot */
	FK_KNEEL,                   /* on his knees: the head falls */
	FK_LEGS,                    /* the legs from under him, then down on him */
	FK_PIN,                     /* he lies: nailed to the ground */
	FK_STOMP,                   /* he lies: something blunt on his skull */
	FK_SKULL,                   /* he stands: the same from above, he sinks to his knees */
	FK_FLY,                     /* from below under the chin, he flies away */
	FK_LIFT,                    /* a long point lifts him up and throws him over the shoulder */
	FK_OWN,                     /* his own weapon turned against him */
	FK_HAZARD,                  /* thrown into spikes, fire, a pit */
	FK_SCISSORS,                /* two blades close round his neck */
	FK_NECK,                    /* bare hands */
	FK_SHATTER,                 /* frozen: he bursts */
	FK_CROSS,                   /* two slanting cuts, three pieces */
	FK_CORK,                    /* from below through the neck: the head goes straight up */
	FK_SLAPS,                   /* left, right, left, and off he goes. Best with a fish */
	FINISHERS };
struct FinishType { const char *name; float dur, hit, dist; u8 points; };          /* seconds, moment of the blow, how far apart they stand, style */
extern const FinishType finishTypes[FINISHERS];
struct Finisher {
	bool offer; int victim, way, kind; float left, all, match;              /* the sign: whom (number in fighters[], -1), which swing, seconds left of `all`, 0..1 how far the player's swing agrees at this moment */
	V3 at;                                                                  /* where a sign belongs in the world: before his chest */
	bool on; float t, dur, hit, side;                                       /* the execution */
	int done, last[3]; float rest;                                          /* how many so far; the last kinds; seconds until the next sign may come */
	V3 from, to, from2; float yaw0, yaw1, yawV0, yawV1, swung; Q q0; V3 h0; u32 did; bool struck; int trap; float fight;    /* of the script */
};
extern Finisher finishers[2];                                               /* by slot */
struct FinishRules { bool on = true, everywhere = false; float seconds = 1.6f, rest = 2.5f; int only = -1; };   /* only: always this kind if it can be done (tests, challenges, tutorial). openFight() sets it back */
extern FinishRules finishRules;                                             /* everywhere: not only in open fights (tutorial) */
bool finishOffer(int slot, int victim, int kind = -1);                      /* shows the sign now, whatever his state; false: not possible. For tutorial and bosses */
void finishNow(int slot);                                                   /* the sign is there: does it without waiting for the swing (tests, tutorial) */
void finishStep(float dt, float wdt);                                       /* once a frame, by the rules */
bool finishBlow(Fighter &A, Fighter &D, V3 vel, bool stab);                 /* A's blade touches D: was it the swing that was asked for? (clash.cpp) */
void finishReset();
/* Two players against each other: only who has hardly any blood or limbs left and is open can be finished, and he shakes himself free if he is quick (struggle in finisher.cpp). */
/* Whom nobody may finish: MF_NOFINISH in his mods. Bosses (FB_BOSS) only when less than a fifth of their blood is left. */

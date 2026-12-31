#pragma once
#include "fight.h"
/* The six bosses. A mode: openFight(), then bossStart(BOSS_HEADSMAN); in every step bossStep(dt); it is won when !bossAlive() and arenaClear().
 * They come in through a gate by themselves, speak, change their phase (event E_PHASE) and call for help. Nothing else is needed. */
enum { BOSS_HEADSMAN, BOSS_TWINS, BOSS_MORCANT, BOSS_JESTER, BOSS_BONEKING, BOSS_MADKING, BOSSES };
struct Boss {
	const char *name, *title;                         /* "The Headsman", "He has never needed a second blow" */
	int line;                                         /* SAY_... of sound.h: announce(line, 2, SAY_ENTERS) */
	const char *arena;                                /* for modeArena, his home */
	const struct Foe *foe[2]; int foes;               /* who he is; the Twins are two */
	const char *hint;                                 /* one line of help, for the introduction or after a defeat */
	const char *hello, *win, *lose;                   /* what he says when he comes in, when the player falls, when he does */
	int phases; float mark[3];                        /* phases, and where they lie on the health bar (0..1), phases - 1 marks */
	int points;
};
extern const Boss bosses[BOSSES];
void whisk(struct Fighter &A, V3 to);                /* he is somewhere else in the same moment */
struct BossNow {                                      /* for the bar */
	int id;                                           /* BOSS_..., -1 none */
	int slot[2];                                      /* numbers in fighters[], -1 not there (any more) */
	int phase;                                        /* 0 .. phases - 1 */
	float health, part[2];                            /* 0..1 for the big bar; for each of the Twins */
	float t;                                          /* seconds since he came in */
	bool open;                                        /* he can be hurt best right now: axe in the ground, skull lying there ... */
};
extern BossNow boss;
void bossStart(int id, float hard = 1, int players = 1, float delay = .5f);
void bossStep(float dt);                              /* dt as fightStep gets it */
bool bossAlive();                                     /* also true while he has not come in yet */
void bossLeave();                                     /* forgets him; openFight() empties the arena anyway */
const char *bossSpeaks(float &t);                     /* the line he says now and for how long still; NULL none. For large letters below the bar */

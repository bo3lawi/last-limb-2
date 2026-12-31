#pragma once
#include "mind.h"
/* Who comes: varied waves bought from a purse, and named groups for the campaign. Needs only an open fight (openFight) that runs.
 * A mode: openFight(); encounterWave(1, THEME_VILLAGE); ... arenaClear() -> the next. Everything is spawned with delays and comes in by
 * itself; nothing has to be called in every frame. Bosses: bosses.h. */
enum { THEME_VILLAGE, THEME_BANDITS, THEME_DEAD, THEME_ARMY, THEME_ARENA, THEME_COURT, THEME_MIXED, THEMES };
struct Theme { const char *name, *text; const char *arena[2]; };       /* for doors and maps: "The Village", one short line, arenas that suit it (names for modeArena) */
extern const Theme themes[THEMES];

/* gifts of champions: a glowing man with one gift. Number = FX_... of weapons.h, what lies on his blade */
Foe foeGift(const Foe &base, int fx);                 /* the same man as a champion: FX_FIRE, FX_FROST, FX_POISON, FX_THUNDER (or any other): stronger, glowing, its own name */
const Foe *foeKeep(const Foe &f);                     /* spawn() wants Foes that stay in memory: a copy that does (the last 64 are kept) */
Foe foeHard(const Foe &base, float hard);             /* 1 as in the table; .7 easy, 1.5 cruel: health, force, pace, skill */

struct Encounter {                                    /* what was made, for the title of the wave */
	int foes, elites, cost;                           /* people, champions among them, what they are worth together */
	const char *name, *text;                          /* rare events and groups have a name ("Drinking party") and a line; else NULL */
	int event;                                        /* EV_... below */
};
enum { EV_NONE, EV_DRUNKS, EV_THIEVES, EV_DUEL, EV_BRUTES, EV_FEUD, EV_BOMBS, EV_GRAVES, EV_HUNT, EV_GOLDEN, EV_GUARDS, EVENTS };
/* A wave: wave 1.. as strong as the number says, theme THEME_..., players 1 or 2, hard 1 = normal. delay: seconds until the first one comes in */
Encounter encounterWave(int wave, int theme, int players = 1, float hard = 1, float delay = .5f);
/* A named group: "bandits1" ... List: encounterNames. It comes in like a wave; false (foes 0) if the name is unknown */
Encounter encounterGroup(const char *name, int players = 1, float hard = 1, float delay = .5f);
extern const char *const *const encounterNames; extern const int encounterN;

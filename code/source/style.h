#pragma once
#include "fight.h"
/* What the stands think of a player: rank, combo, favour, deeds; and his fury. Everything per player, index = slot. Read events: E_DEED, E_RANK, E_GIFT, E_GOOD,
 * E_FURY_READY, E_FURY, E_FURY_END. openFight() begins anew; a mode that opens a new arena in the middle of a run copies styles[] and furies[] before and puts them back after it. */
enum { RANK_D, RANK_C, RANK_B, RANK_A, RANK_S, RANKS };
extern const char *const rankNames[RANKS];           /* "Dull" "Fair" "Bold" "Brutal" "Butcher", letters: "DCBAS"[rank] */

/* deeds with a name, the list is in style.cpp */
enum DeedId {
	DD_KILL, DD_HEAD, DD_HALF, DD_IMPALE, DD_CRUSH, DD_ARMLESS, DD_LEGLESS,
	DD_DOUBLE, DD_TRIPLE, DD_MASSACRE, DD_ONE_CUT, DD_FIRST,
	DD_RIPOSTE, DD_CHARGED, DD_BACK, DD_RUNNING, DD_DANCE, DD_NO_MERCY, DD_LAST_BREATH, DD_ONE_ARM, DD_KNEES, DD_DOWN,
	DD_PARRY, DD_PARRIES, DD_PERFECT, DD_CLASH,
	DD_THROWN, DD_KNIFE, DD_HATCHET, DD_LONG_SHOT, DD_RETURN, DD_SWAT, DD_ARM_KILL, DD_LEG_KILL, DD_HEADS_UP, DD_ROCK, DD_BOTTLE, DD_BOMB, DD_BOMB_MANY, DD_FISH, DD_SHIELD_THROW,
	DD_OWN_WEAPON, DD_DISARM, DD_SHIELD, DD_NAKED, DD_HAT,
	DD_PIT, DD_SPIKES, DD_FIRE, DD_BLADE, DD_POISON, DD_BLED, DD_ICE,
	DD_BOWLING, DD_BOOT, DD_BASH, DD_FISTS, DD_FRIENDLY,
	DD_FINISH, DD_RAMPAGE, DD_UNTOUCHED, DD_GHOST, DD_PIECES, DD_MASTER, DD_COMBO10, DD_COMBO25, DD_COMBO50,
	DD_TOGETHER, DD_SAVED, DD_GIFT,
	DEEDS };
struct Deed { const char *name; u16 points; bool show; u8 line; };           /* show: worth a line on the screen; line: what the announcer may say, SAY_... of sound.h, 0 nothing */
extern const Deed deeds[DEEDS];

struct Style {
	int rank; float meter;                       /* the rank and how much of the way to the next one, 0..1 */
	float points;                                /* 0..RANK_TOP, falls with time, when hit, when idle */
	float favour;                                /* 0..1, how much the stands love him; .5 at the beginning. Together: the same for both */
	int combo, bestCombo; float comboT;          /* clean blows in a row; seconds until it is forgotten */
	int tricks; u32 score;                       /* deeds so far; points of all deeds, times the rank */
	int bestRank, last; float lastT;             /* the newest deed worth showing, -1; seconds since */
	u16 count[DEEDS];                            /* how often each */
};
extern Style styles[2];
static const float RANK_TOP = 500;               /* a hundred for each rank */
void styleReset(int slot = -1);                  /* -1 both */
void styleDeed(int slot, int deed, int whom = -1, float k = 1);     /* modes may give some too */
void styleStep(float dt);                        /* once a frame, by the rules, after everything has happened */
/* the crowd's presents: at high favour food, weapons, coins, roses fly in, at low favour tomatoes. Goods (WF_GOOD in weapons.h) are taken by walking over them: E_GOOD */
struct CrowdRules { bool gifts = true, tomatoes = true; float every = 24; };
extern CrowdRules crowdRules;                    /* openFight() sets it back */
void crowdThrow(int weapon, V3 to);              /* one thing flies in from the stands */

/* ---- fury: a bar that clean blows, parries, perfect dodges and finishers fill. Full: weapon overhead and Z (or d-pad up, or 2 without a Nunchuk) */
struct Fury {
	float bar; bool ready;                       /* 0..1 */
	bool on; float left, all; bool both;         /* it runs; both: the two players at the same time, stronger */
	int kills;                                   /* in this one */
};
extern Fury furies[2];
bool furyStart(int slot);                        /* false: not full, not now */
void furyAdd(int slot, float x);
void furyStep(float dt);
float furyPace(const Fighter &f);                /* how fast time runs for him: less than 1 for the enemies of a furious player */
extern bool furyAllowed;                         /* openFight() sets it back to true */

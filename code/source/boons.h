#pragma once
#include "fight.h"
/* The boons of the gauntlet: gifts that last for one run. A table (boons.cpp), what a player owns, and what the gifts do.
 * Most of them are numbers in Mods, worked out anew in every frame; the others listen to the events of the fight.
 *
 * A mode: boonsReset(); boonOffer() for the cards, boonGive(); boonsArena() after openFight(); boonsWave() when a wave begins, boonsCleared() after it;
 * boonsStep(dt) in every frame before fightStep(). boonsDead() asks for the second life. Pictures: zones, gusts and shades below (gauntlet_ui.cpp draws them). */
enum Family : u8 { FA_FIRE, FA_FROST, FA_BLOOD, FA_THUNDER, FA_HOLY, FA_BONE, FA_WIND, FA_GOLD, FA_SHIELD, FA_THROW, FA_FISTS, FA_CROWD, FAMILIES, FA_DUO = FAMILIES, FA_CURSE, FA_COUNT };
struct FamilyInfo { const char *name, *icon; Col tint; };
extern const FamilyInfo families[FA_COUNT];
enum { R_COMMON, R_RARE, R_EPIC, R_LEGENDARY };
enum BoonId : u8 {
	B_EMBER, B_WILDFIRE, B_PYRE, B_HOTHEEL, B_SHADOW, B_DRAGON,
	B_COLD, B_BRITTLE, B_WINTERGUARD, B_SHATTER, B_ICESTEP, B_WINTER,
	B_LEECH, B_WOUNDS, B_HARVEST, B_RAGE, B_VEINS, B_HEART,
	B_SPARK, B_STORMBLOW, B_STATIC, B_CLAP, B_QUICK, B_STORM,
	B_BLESSED, B_DAWN, B_HALO, B_GROUND, B_JUDGE, B_ANGEL,
	B_BREAKER, B_HEADS, B_SPLINTER, B_LOOSE, B_CLUBS, B_RAISE,
	B_GALE, B_FEET, B_LUNGS, B_GUST, B_DANCER, B_EYE,
	B_GREED, B_CLOVER, B_MIDAS, B_GOLDVEIN, B_HAGGLE, B_FAVOUR,
	B_WALL, B_THORNS, B_RAM, B_ANSWER, B_STEADY, B_FORTRESS,
	B_BELT, B_HEAVY, B_FAN, B_SENDER, B_FAITHFUL, B_LOUD,
	B_BOOTS, B_KNUCKLES, B_SWEEP, B_NOMERCY, B_OPENHAND, B_TITAN,
	B_PICNIC, B_SHOWMAN, B_ENCORE, B_WARCRY, B_VOLUNTEER, B_OVATION,
	/* duets: two families together */
	D_STEAM, D_HOLYFIRE, D_STORMWALL, D_REDICE, D_CANNON, D_TEMPEST, D_JACKPOT, D_MIRROR,
	/* offers with a price */
	C_GLASS, C_OATH, C_HUNGER, C_BLOODMONEY, C_LEAD, C_DEVIL, C_HASTE, C_HAUNTED,
	BOONS };
static_assert(BOONS <= 128);                    /* a bit each in profile.gauntlet.known */
struct Boon {
	const char *name, *icon; u8 family, with, rank, most;      /* with: not used; most: levels */
	float v, up;                                 /* the number in its text at level 1, and what every further level adds */
	const char *text;                            /* # stands for that number */
};
extern const Boon boons[BOONS];
extern const u8 duetPairs[8][2];                 /* the two families of each duet, from D_STEAM on */
void boonText(char *to, int size, int id, int level);
static inline float boonValue(int id, int level) { return level > 0 ? boons[id].v + boons[id].up * (level - 1) : 0; }

/* what a player carries through a run. Slot = number in fighters[] */
struct Bag {
	u8 level[BOONS]; u8 order[BOONS]; int n;     /* order: in which they came */
	Mods base;                                   /* what he brings from outside: permanent upgrades. Before boonsApply() */
	float gold; int hearts;                      /* gold of the run; lives left */
	/* the state of single boons */
	int cuts, kills, heads, streak; float streakT, walked, dance, angel, angelBlood, storm, winter, cry, heavy, encore, mirrorRest; bool wasHeavy; V3 was; float luck;
};
extern Bag bags[2];
static inline int boonHas(int slot, int id) { return bags[slot & 1].level[id]; }
int boonCount(int slot, int family);             /* boons of a family, duets not counted */

void boonsReset();                               /* a new run: both bags empty; set base and gold afterwards */
void boonGive(int slot, int id);                 /* one level more */
void boonsApply(int slot);                       /* works out the mods anew, into game.side and the fighter */
/* n different ones for the cards. families_: a bit for each that may come; patron: a family that comes more often, -1; luck 0..3 or so: better ranks; least: at least this rank. Returns how many there are */
int boonOffer(int slot, int *to, int n, u32 families_, int patron, float luck, int least = R_COMMON);
int boonCurse(int slot);                         /* an offer with a price he does not have yet, -1 */
bool boonFits(int slot, int id);                 /* could be offered now */

void boonsArena();                               /* after openFight: nothing of the old arena is left */
void boonsWave(int wave);                        /* a wave begins */
float boonsCleared(int slot);                    /* it is over: health he gets from his boons, share of all */
bool boonsDead(int slot);                        /* he fell: true, he has a heart left and it is used up now; the mode lets him rise */
void boonsStep(float dt);
void boonsFoe(Foe &f);                           /* curses of the players make enemies stronger */
float boonsGold(int slot);                       /* how much more gold he gets, 1 = as usual */
float boonsPrice(int slot);                      /* what the pedlar asks, 1 = as usual */
extern u32 boonUsed[BOONS];                      /* how often each did something: tests */

/* to be drawn */
enum { Z_NONE, Z_FIRE, Z_ICE, Z_HOLY };
struct Zone { u8 kind; s8 by; float r, t, all; V3 p; int level; };
struct Gust { float t; s8 by; V3 p, dir; float power; u16 hit; };
struct Shade { float t; s8 by; V3 at, dir; };    /* a cut of the mirror blade */
extern Zone zones[16]; extern Gust gusts[8]; extern Shade shades[8];

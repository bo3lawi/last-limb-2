#pragma once
#include "boons.h"
#include "mode.h"
/* The gauntlet: a run for one or two, made for "one more". Four waves in an arena, the fourth with a boss, then one of two doors.
 * Between waves: boons (boons.h), now and then a chest, the pedlar, an offer with a price, a dare of the crowd. The Mad King waits in wave 20: who beats him
 * may take the crown home, or go on for as long as he can; there every arena adds a twist.
 * gauntlet.cpp has the rules, gauntlet_ui.cpp everything that is seen. The mode is started by gauntletMenu, the screen before a run where renown is spent. */
extern const Mode gauntlet;
bool gauntletMenu(const Nav &nav, float dt);     /* false: back */

/* ---- for good, paid with renown */
enum { UP_SKIN, UP_ARM, UP_SURGEON, UP_REROLL, UP_PURSE, UP_ARMOR, UP_RACK, UP_BOOKS, UP_EYE, UP_GIFT, UP_DUETS, UP_HEART, UPGRADES, UP_WEAPON = 20, UP_CROWNS = 22 };      /* the last: how often the Mad King fell */
struct Upgrade { const char *name, *icon, *text; u8 most, cost[4]; };
extern const Upgrade upgrades[UPGRADES];
int upgradeLevel(int id);
int upgradePrice(int id);                        /* of the next level, 0 = there is none */
bool upgradeBuy(int id);
bool weaponOpen(int weapon);                     /* may be chosen for the start */
u32 familiesOpen();                              /* a bit for each */
Kit gauntletKit(int slot, int build);            /* what he has when a run begins; the weapon he chose last: profile.gauntlet.upgrades[UP_WEAPON + slot] */

/* ---- a run */
enum Phase : u8 { GP_DARK, GP_FIGHT, GP_CLEAR, GP_CARDS, GP_CURSE, GP_PEDLAR, GP_DARE, GP_DOORS, GP_CROWN, GP_DEAD, GP_BILL };
enum { STAGE = 4, LAST = 5 * STAGE };            /* waves in one arena; the wave of the last boss */
enum { WA_NONE, WA_BANDAGE, WA_FEAST, WA_WEAPON, WA_ARMOR, WA_SCROLL, WA_REROLL, WA_KNIVES, WA_BOMBS, WA_HEART };
struct PedWare { u8 kind, id, fx; bool sold; int price; };      /* what the pedlar has */
void wareText(const PedWare &w, char *name, char *text, int size);
enum { GI_BOON, GI_GOLD, GI_FEAST, GI_WEAPON, GI_ARMOR, GI_RENOWN, GI_HEART, GIFTS };
struct GiftInfo { const char *name, *icon; Col tint; }; extern const GiftInfo giftInfo[GIFTS];
struct Door { u8 theme, gift, patron, danger; const char *arena; };      /* patron: the family whose boons come more often there; danger 1..3 */
struct ArenaInfo { const char *name, *title; }; extern const ArenaInfo arenaInfo[9];
const char *arenaTitle(const char *name);
enum { DA_NONE, DA_HEADS, DA_UNHURT, DA_QUICK, DA_STREAK, DA_LIMBS, DA_KICKS, DARES };
struct Dare { u8 kind; int need, have; float left; bool on, asked, failed; };
void dareText(const Dare &d, char *to, int size);
enum { TW_FAST, TW_HARD, TW_GIFTS, TW_BURST, TW_STORM, TW_SURGEON, TW_ARCHERS, TW_BOLD, TWISTS };
struct TwistInfo { const char *name, *text; }; extern const TwistInfo twistInfo[TWISTS];
struct Chest { bool on, open; V3 p; float y, vy, t, yaw, near; int kind; };

struct Player {                                  /* what each of the two chooses and collects */
	int rerolls, renown, kills, heads, limbs, parries, perfect; float hurt, lost, help, rise;      /* help: how far his friend has got him up; rise: seconds since he fell */
	int falls, scrolls;                                                                                    /* how often his friend has got him up: every time takes longer */
	int offer[4], n, at, got; bool done; float doneT; bool sealed;                                 /* cards; got: the one he took, -1. sealed: they came from a scroll */
	int curse, extra; bool look;                                                                  /* the offer with a price; what the devil gave for it, and he still looks at it */
	PedWare ware[6]; int wares, bought; char word[64]; float wordT;                                  /* the pedlar and what he says */
};
struct Run {                                     /* more: groups of this wave that have not come yet */
	Phase phase; float t; int wave, stage; bool fighting; float rest; int more;
	const char *arena; int theme, patron, danger, pad[2]; u32 twists; int newTwist; Door door[2]; int doorAt, doorPick; Door next;
	u8 todo[6]; int todoN, least; int boss;                                                       /* todo: phases still to come before the next wave; least: rank of the next cards; boss: BOSS_..., -1 */
	float dark, title, banner; char text[48], small[80];                                          /* 0..1 black; seconds the name of the arena and a banner still stand there */
	int kills, heads, limbs, bosses, dares, combo; float time; u32 score; int gold;               /* gold: all that was ever found */
	Player each[2]; Chest chest; Dare dare;
	int earned, place; bool newWave, newScore;                                                    /* the bill: renown, place in the best list (0..2, -1), records */
	bool won, home; int waits;                                                                   /* the Mad King is dead; he took the crown home; waits: the boss of this arena, -1 */
	int shown[2]; float countT;
};
extern Run run;
int players();
float runHard();                                 /* how strong the enemies of this wave are, 1 = normal */
bool gauntletRise(int slot, float blood);        /* stands up again where he fell */

extern float autoWait;                           /* test builds: a stand-in chooses after so many seconds. autoPick: how, -1 at random, else a boon he always takes */
extern int autoPick, gauntletFrom;               /* -2: like somebody who thinks. gauntletFrom: tests begin with this wave */

/* gauntlet_ui.cpp */
void gauntletHud(int slot, float left, float right); void gauntletScreen(); void gauntletSolid(); void gauntletShine(int slot);

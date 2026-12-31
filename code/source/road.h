#pragma once
#include <gctypes.h>
/* The Road to the Crown as data: seven regions of the map ui/map, their fights, and what is told. campaign.cpp plays it. */
enum Speaker : u8 { NOBODY_, GRISTLE, NAN_, HEADSMAN_, TWINS_, BONEKING_, MORCANT_, JESTER_, KING_, COUNT_, BERTA_, SMITH_, VILLAGER_, PRIEST_, BANDIT_, SOLDIER_, SPEAKERS };      /* NOBODY_: the parchment itself tells */
struct Tale { u8 who; const char *text; };
enum { TALES = 4 };
enum { KIND_WAVES,       /* one group after another */
	KIND_SURVIVE,        /* until the time is over; the groups come again and again */
	KIND_PROTECT,        /* waves, and somebody who must not die */
	KIND_WALL,           /* archers behind a barricade first */
	KIND_PAIR,           /* waves, with a friend at your side */
	KIND_BOSS };
enum { ROAD_SIDE = 1,    /* not on the way: opens after the second fight of its region */
	ROAD_UNARMED = 2,    /* begins with bare hands, things lie about */
	ROAD_BARE = 4 };     /* without armour */
enum { AIM_LIMBS_ON,     /* lose no limb */
	AIM_BLOOD,           /* n percent of the blood left */
	AIM_TAKE,            /* n limbs or heads */
	AIM_HEADS, AIM_PARRY, AIM_THROW, AIM_DEFLECT, AIM_FALL,     /* n times; FALL: pushed or thrown into spikes, fire, a pit */
	AIM_KICK, AIM_FINISH, AIM_KILLS,
	AIM_RANK,            /* style n = RANK_... once */
	AIM_FRIEND };        /* the friend or whoever is protected keeps n percent */
struct Loot { s8 slot, item; };                  /* SL_... and number of the list in armoury.cpp; slot -1 nothing */
struct Stage {
	const char *name, *what;                     /* what: one short line for the map */
	const char *arena; u8 region, kind, flags;
	const char *groups[3];                       /* names of encounter.h */
	s8 boss;                                     /* BOSS_... or -1 */
	float hard; u16 seconds;                     /* the third star; SURVIVE: how long */
	u8 aim, aimN; u16 gold; Loot loot;
	Tale before[TALES], after[TALES - 1];
};
extern const Stage road[]; extern const int roadN;
struct Region { const char *name, *text; u16 x, y; };                /* x, y: on the picture */
enum { REGIONS = 7, WAY = 16 }; extern const Region regions[REGIONS];
extern const u16 way[REGIONS - 1][WAY][2];                            /* the road between them, on the picture */
extern const Tale prologue[], epilogue[]; extern const int prologueN, epilogueN;
extern const char *const lostWords[]; extern const int lostN;        /* what Gristle says when you fell */
struct Portrait { const char *name, *head, *hair, *beard, *helm; u32 skin, hairC, cloth, trim; };   /* models without folder, NULL none; colours 0xRRGGBB */
extern const Portrait speakers[SPEAKERS];
void roadForget();                               /* how often somebody fell at the same place (campaign.cpp) */
const char *aimText(const Stage &s);             /* "Take 3 limbs" */

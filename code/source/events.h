#pragma once
#include "vec.h"
/* Everything that happens in a fight is written down here, once, by the rules. Camera, HUD, sound, style meter, campaign and
 * gauntlet read it; nobody takes anything out. Every reader keeps its own number:
 *     static u32 seen; while (const Event *e = eventNext(seen)) switch (e->type) { case E_KILL: ... }
 * who does it, whom it happens to: numbers of fighters[], -1 nobody. n and power mean what stands behind each name. */
enum EventType : u8 {
	E_NONE,
	/* swings and what stops them */
	E_SWING,          /* a full swing goes through the air; power: how fast, rad/s */
	E_TELL,           /* the computer winds up; power: seconds until the blow, n: which way (SW_... of mind.h) */
	E_WARN,           /* the same, but whom cannot see it: an attack from outside the picture; power: seconds */
	E_BLOCK,          /* whom stops the blow of who with the blade; power of the blow */
	E_SHIELD,         /* the same with a shield */
	E_PARRY,          /* whom knocks away the blade of who, who is open now */
	E_CLASH,          /* both swung with everything */
	E_GUARD,          /* the guard of whom is broken */
	/* blows that land; n: the bone (people.h) unless something else is said */
	E_HIT,            /* flesh is hit, comes first, before what follows from it; power */
	E_FLAT,           /* the edge was turned away */
	E_DENT,           /* armour holds; n: its place (A_HELM...) */
	E_ARMOR,          /* armour knocked off; n: its place */
	E_SHIELD_OFF,     /* the shield breaks or flies off */
	E_BONE,           /* a bone breaks */
	E_LIMB,           /* an arm or a leg comes off */
	E_HEAD,           /* the head does, or the skull is crushed */
	E_HALF,           /* cut in half */
	E_IMPALE,         /* run through */
	E_CRIT,           /* a blow with a bonus: n: C_... below */
	E_KILL,           /* whom will fall now; n: K_BY_... below; power of the last blow */
	E_FALL,           /* he hits the ground as a corpse */
	/* moves */
	E_DODGE, E_PERFECT,           /* a quick step; it made the blow of whom miss at the last moment */
	E_KICK, E_BASH, E_SHOVE,      /* who hits whom with the boot, the shield, the shaft; power. whom -1: into the air */
	E_KNOCK, E_RISE,              /* whom is knocked off his feet; who is up again */
	E_CHARGE, E_CHARGED,          /* the weapon is held back for a heavy blow; it is ready */
	/* things */
	E_DISARM,         /* the weapon flies out of the hand of whom */
	E_PICK, E_THROW,  /* n: weapon id (weapons.h) */
	E_THROWN,         /* what who threw or shot hits whom; n: weapon id */
	E_STICK,          /* it sticks in a wall or in the ground */
	E_DEFLECT,        /* who strikes something out of the air; whom had thrown it; n: weapon id */
	E_RETURN,         /* and sends it back */
	E_BREAK,          /* a bottle; n: weapon id */
	E_BOOM,           /* a bomb; power: radius */
	/* states */
	E_STATUS, E_STATUS_END,       /* n: ST_... of fight.h */
	E_HAZARD,         /* whom gets into something of the arena; n: HZ_... of place.h */
	E_TIRED,          /* out of breath */
	E_BEG, E_FLEE, E_TAUNT,       /* what the computer does */
	E_SPAWN,          /* who comes in */
	/* the match */
	E_ROUND,          /* n: game.state that begins */
	E_WAVE, E_CLEAR,  /* for the modes: n: number of the wave; the last enemy fell */
	E_SECOND,         /* who should have died but gets a second life */
	/* small things, mostly to be heard */
	E_TOUCH,          /* two blades meet without force */
	E_CHOP,           /* something that lies about, or a corpse, is hit; n: Mat of body.h; power */
	E_STEP,           /* a foot of who comes down */
	E_LAND,           /* a loose thing hits the ground; n: LAND_... below; power: speed, m/s */
	E_SHOUT,          /* who calls something, see shouts[] in mind.h; n: 1 without a voice, or with one that is already on its way */
	E_PHASE,          /* the boss who changes; n: the new phase, 1.. */
	/* finishers, style, fury: finisher.h, style.h. who: the player */
	E_SIGN, E_FINISH, E_FINISHED, /* the sign over whom, n: FW_..., power: seconds; the execution begins; its blow lands, n: FK_... */
	E_DEED,           /* n: DD_..., power: points he got for it */
	E_RANK,           /* n: the new rank, power: 1 up, -1 down */
	E_GIFT,           /* the stands throw something in; n: weapon id, at: where it will land, power: 1 a present, -1 a tomato */
	E_GOOD,           /* he takes food, a potion, coins, a rose; n: weapon id, power: how much (blood 0..1, or coins) */
	E_FURY_READY, E_FURY, E_FURY_END,     /* power of the last: radius of the wave */
	E_WALL,           /* a blade hits something hard; power: speed, n: WALL_..., dir: which way the wall looks */
	E_GRAZE,          /* a slow blade slides over whom: no harm, only to be heard and felt; n: Mat of body.h; power: speed, m/s */
	E_YIELD, E_SPARE, /* who gives up, whom: before whom, n: HE_... of heart.h; whom is out of the fight, n: 1 who let him go, 0 he got away, power: seconds since he gave up */
	E_USER,           /* from here on free for modes: E_USER + anything */
};
enum { WALL_SCRAPE, WALL_STOP, WALL_GROUND };                                          /* n of E_WALL */
enum { C_RIPOSTE = 1, C_CHARGED, C_RUNNING, C_BACK, C_FALLEN, C_LUCK, C_FROZEN };       /* n of E_CRIT */
enum { K_BY_HEAD, K_BY_HALF, K_BY_IMPALE, K_BY_CRUSH, K_BY_LIMBS, K_BY_BLOOD, K_BY_FIRE, K_BY_POISON, K_BY_BLAST, K_BY_FALL, K_BY_SPIKES, K_BY_OTHER };   /* n of E_KILL */
enum { LAND_BODY, LAND_LIMB, LAND_HEAD, LAND_WEAPON, LAND_ARMOR, LAND_WOOD, LAND_BONE };           /* n of E_LAND */
struct Event { u8 type; s8 who, whom; s16 n; float power; V3 at, dir; float t; };       /* t: game.clock */
enum { MAXEVENT = 128 };
extern Event events[MAXEVENT]; extern u32 eventN;                                        /* eventN: how many there ever were */
void event(int type, int who, int whom, V3 at, float power = 0, int n = 0, V3 dir = {0, 0, 0});
const Event *eventNext(u32 &seen);                                                       /* NULL when nothing is left; begins with the oldest still known */

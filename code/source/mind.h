#pragma once
#include "fight.h"
/* Computer opponents. A Foe describes a kind of enemy; its brain is a function that is asked in every frame what he wants and
 * answers in a Wish. Brains are put together from the small functions below; a new enemy usually needs only a line in a table,
 * a new boss a brain of twenty lines (example: brainBrute in mind.cpp, phases: m.phase and m.mem are free for the brain). */

/* ways of a blade. The first five are those of the first game */
enum { SW_RIGHT, SW_LEFT, SW_OVER, SW_LOW, SW_THRUST,        /* from his left as you see it .. */
	SW_RISE,                                                 /* from below upwards */
	SW_SPIN,                                                 /* once all the way round, hits everybody near */
	SW_SLAM,                                                 /* over the head into the ground: AT_QUAKE */
	SW_SHOOT,                                                /* draws the bow, aims, lets go */
	SW_THROW,                                                /* throws from the left hand, or what he holds when he has nothing there */
	SW_KICK, SW_BASH,                                        /* boot, shield */
	SW_LEAP,                                                 /* jumps at you with a blow from above */
	SW_TOUCH,                                                /* a lunge without the weapon: head, hand, whole body. Attack::land says what happens when it gets there */
	SW_CALL,                                                 /* weapon up, a cry, then Attack::land happens, wherever everybody stands */
	SWINGS };
enum { AT_KNOCK = 1,        /* knocks down */
	AT_BREAK = 2,           /* no guard stops it: step aside. Glints red */
	AT_QUAKE = 4,           /* where it hits the ground everybody near staggers */
	AT_PLAIN = 8,           /* no feint, please */
	AT_CHARGED = 16,        /* a heavy blow: E_CHARGED when it is ready */
	AT_ARMORED = 32,        /* hits do not interrupt it */
	AT_TRACK = 64,          /* turns after you until the last moment */
	AT_STICK = 128 };       /* when it hits nobody the weapon stays in the ground for a while: strike now */
struct Attack {
	const char *name; u8 path;                        /* SW_... */
	float wind = 1, swing = 1, rest = 1;              /* warning, blow and recovery: times those of his weapon and type */
	float reach = 0, near = 0;                        /* from how far he begins it, 0 = as his weapon does; not when nearer than near */
	float power = 1, step = 0;                        /* force; metres he comes forward during the blow */
	float chance = 1;                                 /* how often, compared with the others of the list */
	u32 flags = 0; s8 next = -1;                      /* AT_...; a chain: this one of the same list follows at once */
	s8 aim = -1;                                      /* the bone it goes for, -1 he chooses */
	void (*land)(Fighter &A, Fighter &D, Mind &m) = NULL;   /* SW_TOUCH, SW_CALL: what happens */
};

struct Wish {
	float ix, iy;                                     /* walking as with the stick: right, forward; 1 = full speed */
	V3 f, e; float thrust, rate;                      /* the blade: direction and edge as he sees it (-z forward), pushed forward, how fast he gets there (share of the way in this frame) */
	bool feed;                                        /* the blade shall not lag behind (in a swing) */
	bool face;                                        /* turn to the target (usual); false: turn by yaw below */
	float yaw, run;                                   /* run: 1 as fast as he can */
};
typedef void (*Brain)(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);      /* D: his target, NULL when there is none */

enum { M_GUARD, M_WIND, M_SWING, M_RECOVER, M_STAGGER };
struct Mind {
	int st, atk; float t, dur, cool, side, high, strafe; V3 f0, axis; float ang; int target; bool lunge; float off, thrust;   /* atk: SW_..., target: the bone he aims at, lunge: a feint is planned, off: the second sword is striking; side, high: where he believes the other blade to be */
	const Attack *list; int n, now;                   /* his attacks, the one he does now, -1 */
	Q goal; bool token, seen; float wait, ring, turn, sinceToken, sinceSwing;  /* token: the director lets him attack; ring: how far out he waits, turn: which way he circles */
	float flee, taunt, enter, react; V3 go; int want; /* seconds he still runs away; walks in from the gate; an answer is being thought over; where to; the item he wants, -1 */
	int sought, given; float near, nearAt, givenT;    /* the item he walks to, how near he came and when; the one he gave up, until when */
	int phase; float mem[10];                         /* for special brains */
	/* the life of the group */
	float poise;                                      /* how often he was shaken a moment ago: the next time it takes less of his time, so that nobody is beaten down without an answer */
	bool landed, stuck;                               /* landed: Attack::land has happened; stuck: his weapon is in the ground */
	u32 news;                                         /* NW_...: what happened to him since the last frame */
	int act; float actT, talk, fear; u8 fled;         /* act: what he does while he waits (AC_... in mind.cpp) and for how long; talk: rest before he calls again; fear 0..1, at 1 he runs; fled: how often he did */
};
enum { NW_HIT = 1,          /* his blow hurt somebody */
	NW_STOPPED = 2,         /* his blow was stopped */
	NW_PARRIED = 4,         /* his blade was knocked away */
	NW_HURT = 8,            /* he was hurt */
	NW_GUARDED = 16,        /* he stopped a blow */
	NW_LIMB = 32,           /* he lost a limb, or it is broken */
	NW_THROWN = 64,         /* something thrown hit him */
	NW_KICKED = 128,        /* boot or shield hit him */
	NW_SWUNG = 256,         /* his target has just swung */
	NW_ARMOR = 512 };       /* a piece of his armour came off */
extern Mind minds[MAXF];

/* a kind of enemy */
enum { FB_KICK = 1, FB_DODGE = 2, FB_BASH = 4,        /* what he can do */
	FB_COWARD = 8,                                    /* runs when badly hurt, begs without a weapon */
	FB_GREEDY = 16,                                   /* picks up better weapons */
	FB_THROW = 32,                                    /* uses his throwing weapons (kit.off) */
	FB_EAGER = 64,                                    /* does not wait for his turn */
	FB_CLASSIC = 128,                                 /* a duellist of the first game: old habits, no new tricks */
	FB_RUSH = 256,                                    /* comes running and strikes out of the run */
	FB_BOSS = 512,                                    /* bigger bar, others leave him room; the director never makes him wait */
	FB_BARE = 1024,                                   /* fights without a weapon and never picks one up */
	FB_FRONT = 2048,                                  /* waits in the first row, before those of the second */
	FB_BACK = 4096,                                   /* waits behind them */
	FB_LEADER = 8192 };                               /* gives the others courage; when he falls they lose it */
/* what they talk like, and their voices */
enum { TR_VILLAGE, TR_BANDIT, TR_ARMY, TR_ARENA, TR_COURT, TR_DEAD, TR_BEAST, TR_FOOL, TR_NONE, TRIBES };
struct Foe {
	const char *name = "", *hint = "";
	Look look = {}; Kit kit = {};
	float tough = 1, health = 1;                      /* how much a limb takes; how much blood he has */
	float speed = 1, wind = .7f, skill = .5f, might = .8f;   /* pace of legs and blade; seconds of warning; how well he guards, feints, answers (0..1); force of his blows (a player: 1) */
	u32 flags = 0; Mods mods = {};
	const Attack *attacks = NULL; int nAttacks = 0;   /* NULL: the usual ones for his weapon */
	Brain brain = NULL;                               /* NULL: brainSoldier */
	int points = 10, cost = 1;                        /* worth when killed; how much of a wave he takes up */
	float mercy = 0;                                  /* chance that he drops his weapon and begs instead of dying from loss of blood */
	u8 tribe = TR_ARENA;                              /* TR_...: what he shouts */
	u8 vary = 0;                                      /* 1: another face, hair and size each time he is spawned, 2: other colours too (bits) */
	float pitch = 0; u8 throat = 0;                   /* of his voice, 0: anything; TH_... of sound.h + 1, 0: what fits his body */
	bool (*refuse)(Fighter &f, int by, int how) = NULL;     /* asked when he should die (blood gone, limbs or head off): true = he does not, and has seen to it that he can go on */
	void (*each)(Fighter &f, Mind &m, float dt) = NULL;     /* once a frame as long as he lives, also while he lies there or staggers */
};
enum { FOE_WAT, FOE_ODO, FOE_BERTA, FOE_GRIM, FOE_ROLAND, FOE_CHAMPION,          /* the knights of the first game */
	FOE_PEASANT, FOE_SKELETON, FOE_SWORDSMAN, FOE_SHIELDMAN, FOE_SPEARMAN, FOE_ARCHER, FOE_BRUTE, FOE_THROWER,
	/* village */ FOE_FORKMAN, FOE_STONER, FOE_DRUNK, /* bandits */ FOE_THIEF, FOE_CUTTHROAT, FOE_AXEMAN, FOE_BOMBER, FOE_TORCHMAN, FOE_TWINBLADE,
	/* army */ FOE_SERGEANT, FOE_HALBERDIER, FOE_CROSSBOW, /* arena */ FOE_DUELLIST, FOE_BERSERKER, FOE_EXECUTIONER, FOE_GLADIATOR, FOE_FATBRUTE,
	/* dead */ FOE_BONEARCHER, FOE_GHOUL, FOE_DEADKNIGHT, /* court */ FOE_BLACKGUARD, FOE_WARDEN, FOE_LANCER, FOE_FOOL,
	/* champions */ FOE_FIRE, FOE_FROST, FOE_POISON, FOE_THUNDER, FOES };
extern const Foe foes[FOES];
Look foeLook(const Foe &t);                           /* how this one looks: for whoever spawns or shows him */
Foe foeOf(const Knight &k, int level);                /* an old knight as a new enemy: clothes and force go by the level */

/* What people call out in the fight: the HUD writes it over their heads. Event E_SHOUT when somebody begins; the voice to it is played by shout() itself. */
struct Shout { const char *text; float t; };          /* t: seconds it still stands there, 0 nothing */
extern Shout shouts[MAXF];
void shout(const Fighter &f, const char *text, float seconds = 1.7f, int voice = -1);     /* voice: V_... of sound.h, -1 a taunt, -2 silent */
enum { SH_COME, SH_TAUNT, SH_TURN, SH_BACK, SH_HURT, SH_LIMB, SH_FRIEND, SH_FLEE, SH_BEG, SH_WIN, SH_THROW, SH_PICK, SHOUTS };
bool shoutAt(const Fighter &f, int what, float chance = 1);   /* one of the lines of his tribe for SH_..., unless he or somebody else has just spoken */
float pitchOf(const Fighter &f); int throatOf(const Fighter &f);    /* for voice(): always the same for one man */

/* Signs on the ground: something will happen here in a moment, step out of it. Then it does, once or for a while. */
enum { OM_BOLT, OM_FIRE, OM_FROST, OM_POISON, OM_BONES, OM_QUAKE, OM_SWORD, OM_KINDS };      /* quake: the ground bursts open; sword: blades fall from the sky and stay a moment */
void omen(int kind, V3 at, float r, float wait, int by, float power = 1);       /* r: radius; wait: seconds of warning; fire and poison stay some seconds */
void omensClear();
int omenAt(V3 p, V3 &away);                          /* which one p stands in, -1 none; away: the way out */
/* Bones that fall apart and come together again (skeletons, the Bone King). While they lie there only a blow on the skull ends it */
void fallApart(Fighter &f, V3 push, float seconds); bool isApart(const Fighter &f);
bool foeTouch(Fighter &A, Fighter &D, float reach);            /* for SW_TOUCH: does he get hold of him? A step aside, a shield, distance save him */
void foeHit(Fighter &A, Fighter &D, float blood, float push, bool knock, const char *what);  /* and what it costs then */
void foeHurl(Fighter &A, Fighter &V, V3 v);                    /* A throws the man V through the air */
void tricksReset(int id);                                      /* called when a place in fighters[] is given to somebody new */

/* Who may attack. A crowd that strikes all at once is no fun: each attack needs a token. */
struct Director {
	int atOnce;                                       /* so many attack one player at the same time */
	float gap;                                        /* seconds between the beginnings of two attacks */
	float behind;                                     /* least warning of an attack the player cannot see, seconds */
	float bold;                                       /* 0..1 how close the others come */
	int crowd = 7;                                    /* so many enemies in the arena at once, the rest wait at the gates */
};
extern Director director;
void directorLevel(float d);                          /* 0 easy .. 1 normal .. 2 cruel; sets all of the above */

/* ---- for brains */
void mindReset(int id, const Foe *type);
void think(Fighter &A, float dt);                     /* one frame of a mind, called by the rules */
float mindDist(const Fighter &A, const Fighter &D);
void mindSee(Fighter &A, Fighter &D, Mind &m, float dt);          /* side and high follow the other blade, late */
bool mindBusy(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);   /* staggering, or an attack is running: it goes on by itself and has filled in w. A brain returns then */
void mindGuard(Fighter &A, Fighter &D, Mind &m, Wish &w);         /* holds the blade where the other one is */
void mindKeep(Fighter &A, Fighter &D, Mind &m, Wish &w, float ideal, float firm = 2.5f);   /* walks to this distance and circles a little */
void mindRing(Fighter &A, Fighter &D, Mind &m, Wish &w);          /* waits his turn: circles further out, apart from the others, threatens */
bool mindTurn(Fighter &A, Fighter &D, Mind &m);                   /* may he attack now? Takes the token */
const Attack *mindChoose(Fighter &A, Fighter &D, Mind &m, float dist);   /* one of his list for this distance, NULL none fits */
void mindStrike(Fighter &A, Fighter &D, Mind &m, const Attack &a);       /* begins it */
bool mindReact(Fighter &A, Fighter &D, Mind &m, Wish &w, float dt);      /* dodges or steps back from a blow that comes; true: he does it now */
bool mindFetch(Fighter &A, Mind &m, Wish &w);                     /* without a weapon: to the nearest one; false when there is none */
void mindWalk(Fighter &A, Mind &m, Wish &w, V3 to, float speed);  /* to a place, wherever he looks */
void mindTaunt(Fighter &A, Mind &m);
const Attack *attacksFor(int weapon, int &n);                     /* the usual list */
/* ready ones */
void brainSoldier(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);   /* everybody with something in his hand */
void brainClassic(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);   /* the duellist of the first game */
void brainArcher(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);
void brainBrute(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);
bool mindCommon(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);      /* what everybody does before he thinks of fighting (begs, staggers, strikes, comes in, flees, fetches a weapon); true: he is busy with it. Begin a brain with it */
void mindFlee(Fighter &A, Mind &m, float seconds);
void foesStep(float dt);                                                  /* foes.cpp, called by directorStep: signs, bones, thrown people */

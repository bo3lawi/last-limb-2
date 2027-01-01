#pragma once
#include "people.h"
#include "gfx.h"
#include "weapons.h"
#include "events.h"
/* The rules of the fight. Up to MAXF fighters who are all the same thing: a body, and a weapon that is pulled towards where its
 * owner wants it. The wish of a player comes from the remote (moves.cpp), that of the computer from its mind (mind.h).
 *
 * Where things are:  fight.cpp  rounds, spawning, one frame · hurt.cpp  what a blow does · clash.cpp  blades on their way: bodies, blades, shields
 * move.cpp  weapon, walking, pose · moves.cpp  dodge, kick, bash, charge, throwing, targets of the players · status.cpp  burning, poison ...
 * mind.cpp  computer opponents · foes.cpp  the table of enemies · items.cpp  things on the ground and in the air · place.cpp  the arena
 * stand.cpp  who plays the players in tests. rules.h  what these files share. Modes (campaign, gauntlet ...) need only this file, events.h and mind.h. */

enum { MAXF = PEOPLE, SLOT_BLUE = 0, SLOT_RED = 1 };               /* slot 1: first player, slot 0: second player, or an enemy */
enum { TEAM_ENEMY = 0, TEAM_PLAYER = 1, TEAM_OTHER = 2 };           /* different teams fight each other */

/* what a fighter brings to the arena */
struct Build { const char *name; float speed, tough, stamina, handle, push, stag; const char *desc; };   /* walking speed, how much a limb takes, how fast breath comes back, strength for heavy weapons, how far blows push you and how long they shake you */
extern const Build builds[3];                                      /* 0 light, 1 medium, 2 heavy; 1.0 = medium */
struct Kit {
	u8 weapon, build; bool helmet, shield, plate;                   /* shield: only for the computer, a player has one with the Nunchuk. helmet, plate: short for armor[A_HELM], armor[A_CHEST] */
	u8 armor[ARMORS];                                               /* AR_... of people.h for each place */
	u8 fx;                                                          /* what lies on the blade, FX_... of weapons.h */
	u8 off, offN;                                                   /* throwing weapon for the left hand (W_KNIFE, W_HATCHET, W_BOTTLE, W_BOMB) and how many */
};

/* Everything that makes a fighter better or worse than usual. Boons, armour, enemy types and difficulty only write here. */
enum { MF_BLOODLESS = 1,        /* does not bleed out: skeletons, stone */
	MF_UNDEAD = 2,              /* holy weapons hurt more, poison does nothing */
	MF_STEADY = 4,              /* cannot be knocked down, kicks hardly move him */
	MF_NOFIRE = 8, MF_NOFROST = 16, MF_NOPOISON = 32, MF_NOSTUN = 64,
	MF_FEARLESS = 128,          /* his swing goes on when he is hit */
	MF_KEEP = 256,              /* cannot be disarmed */
	MF_DODGE_STRIKE = 512,      /* a perfect dodge also charges the next blow */
	MF_PARRY_ALL = 1024,        /* blocking at the last moment counts as a parry */
	MF_RETURN = 2048,           /* everything he strikes out of the air flies back */
	MF_KICK_KNOCK = 4096,       /* his kicks always knock down */
	MF_THROW_STAY = 8192,       /* thrown weapons come back to his hand */
	MF_BLAST_KILL = 16384,      /* whom he kills bursts */
	MF_SECOND_LIFE = 32768,     /* gets up again once; the rules take the flag away then */
	MF_NOFINISH = 65536,        /* no finisher on him */
	MF_BYSTANDER = 131072 };    /* he is only there: nobody fights him, nothing hurts him */
struct Mods {
	float damage = 1, power = 1;            /* blood a blow costs; how easily it cuts limbs, breaks bones, dents armour */
	float speed = 1, swing = 1;             /* walking; for the computer also how fast it strikes */
	float breath = 1, cost = 1;             /* how fast breath comes back, how much everything costs */
	float health = 1, tough = 1;            /* blood; how much a limb takes (tough only counts when he is spawned) */
	float push = 1, steady = 1;             /* how far his blows push; how hard he is to push and stagger */
	float guard = 1;                        /* breath a blocked blow costs him, less is better */
	float crit = 0, critPower = 1.6f;       /* chance of a lucky blow, and how much it is worth. Riposte, charge ... have their own numbers in hurt.cpp and are multiplied by riposte, charge below */
	float riposte = 1, charge = 1, run = 1, back = 1, kick = 1, thrown = 1;    /* how much each of these does for him */
	float leech = 0, regen = 0, thorns = 0; /* share of the damage he gets as blood; blood a second; share of the damage the attacker gets back */
	float chargeTime = 1, dodge = 1;        /* time to charge; length of a dodge */
	float status = 1, resist = 1;           /* how long the states he causes last; how long states last on him */
	float slowmo = 1;                       /* how long slow motion lasts for his perfect dodges and parries */
	u32 flags = 0; u8 fx = FX_NONE;         /* MF_..., an effect on his blade whatever he holds */
};

/* States that last for a while */
enum { ST_BURN, ST_BLEED, ST_SLOW, ST_POISON, ST_STUN, ST_DOWN, STATUSES };
struct StatusKind { const char *name; float drain, walk, breath, most; Col col; };   /* blood a second, walking speed, breath while it lasts, longest time */
extern const StatusKind statusKinds[STATUSES];

enum { ALIVE, DYING, DOWN };                /* DOWN: his body lies there and belongs to nobody, this place in the table is free */
struct Blade { V3 hand, pHand; Q q, pQ; V3 w, lastAxis; float arc, stuck, dull, rush, bounce; bool whooshed, blocked; float pThrust; bool jab; };   /* the second sword, see the same names in Fighter */
struct Foe; struct Mind;
struct Fighter {
	Character c; int pad; /* whose remote, -1 the computer */ Kit kit; int weapon; int state; float timer;
	V3 pos, push; float yaw, walk, drop;       /* yaw 0 looks along -z; drop: how far down on the knees */
	V3 hand, pHand; Q q, pQ; V3 w; float reach; /* the weapon, in the world */
	float stamina, blood, arc, stuck, dull, stagger, stained, stun, rush, bounce; /* rush: swings on top of each other, bounce: thrown back by a block, stun: numb hand after one (two players) */
	V3 lastAxis; bool whooshed, blocked, hasShield, armed, lefty; Xf shield;
	int arms, legs;
	Blade off; bool two, offhand; V3 vel; float pThrust, luck, reel; bool jab, shove; u16 broken; float lift, knock, across;   /* two: a sword in the left hand too, offhand: that one is moving now, jab: pushing, reel: shoved back, broken: bones, one bit each, lift: hands raised for a high guard, knock: how briskly the blade turned a moment ago, rad/s */
	/* ---- new in the second game */
	int id, team, target; bool player, locked; /* target: number in fighters[], -1 nobody. player: slots 1 and 0 when a person (or a stand-in) plays them. locked: faces his target, else he runs free */
	const Foe *type; const char *name;         /* type: NULL for players */
	Mods mods; float might, hard;              /* force of his blows and pace of his mind from type and level */
	float armor[BONES];                        /* what the piece over each bone still takes, 0 = bare */
	float status[STATUSES], dose[STATUSES]; s8 statusBy[STATUSES];   /* seconds left, how strong, who did it */
	float dodge, dodgeRest; V3 dodgeV, ghost; bool perfect;          /* dodge: seconds of the quick step left; ghost: where he stood; blades pass through him while it lasts */
	float kick, kickRest; bool kicked;         /* the kick as a clock from 0, -1 = no kick */
	float bash, bashRest; bool bashed;         /* the same for the shield */
	float charge; bool charged; float keep;    /* 0..1 the heavy blow, ready, how long it stays ready once the weapon moves */
	float riposte, run;                        /* seconds in which the next blow counts more; 0..1 running */
	float fallen, rising;                      /* seconds he still lies on the ground; then 1..0 while he gets up */
	float glint, safe, busy, begging;          /* flash on the blade: a blow is coming. safe: nothing hurts him. busy: seconds in which somebody else leads him (finisher, entry): neither mind nor remote */
	float scrape;                              /* game.clock until which his blade throws no more sparks from the same wall */
	int through, lastBy, kills; float hurtAgo; /* bodies this swing went through; who hurt him last, -1; seconds since */
	V3 ball, ballV; Q ballQ, pBallQ; V3 pTip;  /* the flail's ball, and the chain as a blade of its own */
	int held; u8 knives; float grab;           /* body in the hand (severed limb, head), -1; throwing weapons left; seconds left of bending down */
	float aimT, flickT; int flicked;           /* targets of players: since the last change, how long the player's own choice holds */
	u8 btn, tapDir; float btnT, tapT; bool cUsed, bUsed; float throwT;   /* buttons, see moves.cpp */
	float hazard; V3 firm;                     /* rest before a trap hurts again; the last safe place he stood on */
	bool noShield; float stir = 0; V3 stirAt = {0, 0, 0};      /* stir: seconds since he moved the shield quickly, counts down */ u8 shieldKind; s8 shieldAt = -1;      /* a player without his shield; what kind he picked up, 0 his own; the item it is while it lies about, -1 none */
	float yield = 0, room = 0, hiding = 0;     /* the shield makes room for the sword arm, metres; room: how far a calm sword hand keeps to the outside of it; blocks one after the other while he only hides behind it */
	int offW;                                  /* `two`: what the left hand holds: the same as the right one, or a parrying dagger */
};
extern Fighter fighters[MAXF];
inline Fighter &foe = fighters[SLOT_BLUE], &me = fighters[SLOT_RED];
static inline bool alive(const Fighter &f) { return f.state == ALIVE; }
static inline bool alive(int i) { return i >= 0 && i < MAXF && fighters[i].state == ALIVE; }
static inline bool hostile(const Fighter &a, const Fighter &b) { return a.team != b.team; }
static inline Fighter *targetOf(const Fighter &f) { return f.target >= 0 && fighters[f.target].state != DOWN ? &fighters[f.target] : NULL; }
/* A person strikes with the trigger side of the remote, -y; the minds and the models lead with +y. So what lies in a player's hand is drawn, dropped and led by a finisher half a turn round */
static inline Q gripOf(const Fighter &f, Q q) { return f.player ? q * rotZ(M_PI) : q; }
/* bare hands of a player: they punch, punch.cpp */
static inline bool boxes(const Fighter &f) { return f.player && f.weapon == W_FIST && f.held < 0; }
static inline bool upright(const Fighter &f) { return f.state == ALIVE && f.fallen <= 0 && f.rising <= 0; }
int nearestEnemy(const Fighter &f, float far = 99);                 /* -1 none */

/* ---------------------------------------------------------------- the match */
struct Knight { const char *name, *hint; int weapon; bool helmet, shield, plate; float speed, wind, skill, tough; };   /* an opponent of the first game: all he is, in one line */
extern const Knight knights[6]; extern Knight rival;     /* rival: the one in the arena now, in a duel */
const Knight &knight();
enum { R_READY, R_FIGHT, R_WON, R_LOST, R_PRACTICE, R_DRAW };
/* A second remote with Motion Plus as the left hand: press + on it in the pause menu or during an open fight. The shield follows its angle, or the left one of two swords,
 * or a parrying dagger. Its + changes shield and dagger, B or a push strikes with it, A centres it, its d-pad steps aside, - changes the target. */
enum { LH_SHIELD, LH_DAGGER, LH_KINDS };
struct Pad; Pad *leftPad(const struct Fighter &A);                  /* the remote of his left hand, NULL */
bool leftTake(int pad);                                            /* this remote becomes the left hand, or stops being it when it is already; false: not possible now */
/* what belongs to one player rather than to the fight; index = his slot: 1 left (red), 0 right (blue) */
struct Side { int pad, wins; Kit kit; bool first; char msg[48]; Col msgC; float msgT, shake; Mods mods; Look look; bool dressed, lefty;
	int left = -1; u8 leftHas = LH_SHIELD; };   /* left: a second remote held in the left hand (one player alone), -1 none; leftHas: what it is with a one-handed weapon, LH_... */
/* mods: what boons and gear give this player; he gets a copy whenever he is spawned. look: clothes, face and helmet of this player once dressed is set (armoury.h) */
/* how a duel for two goes (duel.cpp); everything else fights with these usual ones. wins: whoever has so many rounds has the match; loose: weapons can be thrown and knocked away, as in open fights;
 * hold: nothing begins by itself after the match; dress: asked before every round, may change game.side[].kit */
struct DuelRules { int wins = 3; bool loose = false, hold = false; void (*dress)() = nullptr; };
inline DuelRules duelRules;
enum { G_QUICK, G_CAREER, G_VERSUS, G_TUTOR, G_OPEN };   /* practice is a state, not a mode. G_OPEN: anything built from spawn(): brawl, waves, campaign; whoever runs it ends it with fightEnd() */
struct Game {
	int round, state, level, limbs, heads, best; float t, slow, slowT, hitstop, excite, clock;
	int mode; bool versus; Side side[2];
	bool split, coop; int kills; bool disarm; u8 stand;   /* stand: the players keep looking where they look, 1 the stick only takes them sideways, 2 not at all (challenges; openFight forgets it) · split: two pictures; coop: two players on one side; disarm: weapons can be knocked out of hands and lost arms drop them (all modes except the classic duels) */
};
extern Game game;
void fightStart(int pad, int level);
void fightKnight(int pad, const Knight &k);     /* one fight against any knight, for the career; ends in R_WON or R_LOST */
void fightPractice();
void fightStep(float dt);
inline bool (*fightHold)(float dt) = nullptr;    /* asked before every step: true, nothing moves in this picture (introductions, replay: intro.cpp) */
void fightClear();                              /* takes everybody and everything away: menus */
void fightVersus(int left, int right);          /* a new match between two remotes */
void fightAgain();                             /* next round of it, or a new match */
bool duelOver();                               /* somebody has enough rounds */
bool fightWaiting();                           /* a remote is missing or not ready */
void fightWeapon(int side);                    /* practice: the next weapon */

/* ---------------------------------------------------------------- open fights: waves, campaign, gauntlet, bosses */
struct Spawn {
	const Foe *type = NULL; int team = TEAM_ENEMY;
	int gate = -1;                             /* comes in through this gate; -1 with placed false: the gate the players see best */
	bool placed = false; V3 at = {0, 0, 0}; float yaw = 0;   /* or stands here from the start */
	float delay = 0;                           /* seconds from now */
};
void openFight(int pad, int pad2 = -1);         /* empties the arena and puts one or two players in it (their kits and mods from game.side), state R_FIGHT. pad -1 and pad2 -1: one player */
int spawn(const Spawn &s);                      /* the number of the fighter, or -1 when he waits: for his time, or until there is room. Nobody is ever lost */
int spawn(const Foe &type, float delay = 0);    /* the usual enemy through a gate */
int arenaCount(int team);                       /* how many of a team are alive, those who still wait included */
bool arenaClear();                              /* no enemy lives or waits */
void arenaDrop();                               /* forgets everybody who still waits */
void fighterGone(int id);                       /* he is not there any more, nothing of him stays */
extern u32 gatesOpen;                           /* a bit for each gate through which people may come in, 0: all (openFight forgets it) */
bool playerRise(int slot);                      /* a fallen player comes back, whole: the next wave in co-op */
bool playerMend(int slot);                      /* between two waves: a living player is whole again (limbs, armour of his kit, toughness of his mods); blood, breath, place and what he holds stay as they are */
void fightEnd(int state);                       /* R_WON or R_LOST: game.t starts again. In G_OPEN the rules only say R_LOST by themselves, when every player is dead */

/* ---------------------------------------------------------------- things to do to fighters, for finishers, bosses, traps, boons */
bool isHuman(const Fighter &f);
void stagger(Fighter &f, float t);
void knockDown(Fighter &f, V3 push, float t = 1.1f, int by = -1);    /* off his feet; nothing happens to MF_STEADY */
void pushBack(Fighter &f, V3 push);                                  /* m/s, fades within half a second */
bool disarm(Fighter &f, V3 fly, int by = -1);                        /* the weapon flies away and lies there */
void addStatus(Fighter &f, int st, float seconds, int by = -1, float dose = 1);
void clearStatus(Fighter &f);
void wound(Fighter &f, float blood, int by, int how);                /* takes blood (1 = all of a normal man), kills when nothing is left; how: K_BY_... */
void heal(Fighter &f, float blood);
void kill(Fighter &f, float wait, int by, int how);                  /* he falls after so many seconds */
void takeArmor(Fighter &f, int bone, V3 vel, int by);                /* the piece over this bone comes off */
bool cutOff(Fighter &f, int bone, int by, V3 dir);                   /* a limb or the head, whatever is in the way; false if it is gone already */
void blast(V3 at, float radius, float power, int by);                /* a bomb goes off */
void slowMotion(float speed, float seconds);
extern bool slowWanted; extern float shakeLevel;                     /* settings: slow motion at all, how much pictures shake (1 usual) */
void say(const Fighter &f, const char *s, Col c);                    /* the line in the middle of a player's picture; nothing for the computer */
void giveWeapon(Fighter &f, int id, int fx = FX_NONE);               /* into his hand; what he held is gone */
static const Col SAY_GOOD = {255, 214, 120, 255}, SAY_BAD = {255, 150, 130, 255};

/* The tutorial's hold on the rules: what the instructor does, and a count of what the player managed. While it is on nothing hurts the player. */
enum { D_STAND, D_ATTACK, D_GUARD };
struct Drill { bool on, noSword, noShield, near, moves; int foe, atk; int centred, hits, clean, sideways, stabs, blocks, shields, parries; };   /* atk: 0 from the player's left, 1 right, 2 from above; noSword, noShield: only the other one stops his blows, near: he comes back when a blow pushed him away, moves: steps, kicks, throws are allowed */
extern Drill drill;
/* The blows that met a body, for those who want numbers. blowN counts them, blowLog[k % BLOWS] is number k: speed m/s, arc and edge 0..1, power against what
 * the limb still takes; whom -1 and body: a loose thing */
struct BlowLog { int by, whom, bone, body; u16 serial; float speed, arc, edge, wild, power, need; bool stab, live; V3 at, dir; };
enum { BLOWS = 16 };
extern BlowLog blowLog[BLOWS]; extern u32 blowN;
int foeTell(float &left);                      /* 1 the knight winds up, for so many seconds more; 2 he strikes; 0 neither */
struct Trail { V3 a, b; float s; };
extern Trail trails[MAXF][40]; extern int trailN[MAXF];

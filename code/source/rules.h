#pragma once
#include "fight.h"
#include "mind.h"
#include "items.h"
#include "place.h"
#include "input.h"
#include "sound.h"
#include <gccore.h>
#include <initializer_list>
/* What the files of the fight share among themselves. Everybody else: fight.h */

/* The calls of play() with the old names (up to S_DRUM) are those of the first game. While fightStep runs they are silent: what is heard
 * comes from the events, see audio.cpp. New sounds: write an event; playAt() and the newer names work here too. */
struct OldSounds { OldSounds() { playOld = false; } ~OldSounds() { playOld = true; } };

/* ---- small things (fight.cpp) */
static inline bool human(const Fighter &f) { return f.pad >= 0; }
static inline Side *sideOf(const Fighter &f) { return f.player ? &game.side[f.id] : NULL; }
void tell(const Fighter &A, const Fighter &D, const char *a, const char *d);      /* a line for each of the two */
void jolt(const Fighter &f, float a);                                             /* shakes his picture */
void buzz(const Fighter &f, float t);
void drama(float slow, float t, bool last = false);                               /* slow motion, but not for every man of a crowd */
int crowdSize();                                                                  /* enemies alive */
static inline V3 facing(const Fighter &f) { return v3(-sinf(f.yaw), 0, -cosf(f.yaw)); }
static inline V3 rightOf(const Fighter &f) { return v3(cosf(f.yaw), 0, -sinf(f.yaw)); }
static inline float flat(V3 a) { return sqrtf(a.x * a.x + a.z * a.z); }
/* how far to the side D sees this place: 0 straight ahead, 1 = 90 degrees, 2 behind him */
static inline float aside(const Fighter &D, V3 p) { V3 d = p - D.pos; d.y = 0; return 1 - dot(norm(d), facing(D)); }
static inline float weightOf(const Fighter &f) { return builds[f.kit.build].push * f.mods.steady / (f.c.size * f.c.size); }   /* 1 = a man of medium build, more = easy to push */

/* What a body does beside fighting: how it takes a blow, how it plays its part in a finisher. pose() adds it to the usual pose, actStep() lets it fade
 * unless `led`. Angles in radians. lean: chest forward, roll: to his right, twist: chest to his left, turn: the whole of him (the camera stays), nod and look: the head.
 * buckle, hop and clutch run from their first value down to 0: 1 = the knees give way for .5 s; seconds on one leg; seconds he holds the stump or wound at `limb`. */
struct Act {
	bool led; float knees, lean, roll, twist, turn, nod, look; Q root = {0, 0, 0, 1}; V3 shift = {0, 0, 0};    /* knees: 0..1 down on both; root: the whole body about the hips; shift: metres, in the world */
	V3 handL = {0, 0, 0}; float holdL = 0;                         /* the left hand goes there, in the world */
	float buckle = 0, hop = 0, clutch = 0; int limb = 0;
	bool falls = false; V3 fall = {0, 0, 0}, spin = {0, 0, 0};     /* a dead man falls with this speed and turns like this; without `falls` what the last blow left, which fades */
	float lifted = 0;                                              /* seconds somebody still holds him up in the air: see settle() */
	float graze = 0;                                                     /* rest until a blade that slides over him is noticed again */
	float coil = 0, dip = 0, tilt = 0, sink = 0, step = 0, paces = 0, was = 0; bool knew = false;   /* the body goes with the blade: shoulders turned, bent forward, bent aside, low in the knees, a step into the blow; paces: small steps while he turns on the spot, was: where he looked */
	float punch = -1, punchRest = 0, comboT = 0, bow = 0, force = 0, sweep = 0; int combo = 0; bool left = false, landed = false, pushed = false, swung = false; V3 aim = {0, 0, 0}; int at = -1, bone = 0;   /* a punch of a player, seconds since it began, see punch.cpp */
	V3 freeL = {0, 0, 0}; bool knewL = false;                      /* where the free left hand is, seen from its shoulder */
	float prone = 0;                                               /* flat on his belly, 0..1 */
	float stride = 0, side = 0;                                    /* how much of a walk is in the legs, and how much of that sideways (1 = to his right) */
};
extern Act acts[MAXF];
void graze(Fighter &A, Fighter &D, V3 at, V3 vel, int mat);          /* clash.cpp */
void actStep(Fighter &A, float dt);

/* ---- hurt.cpp */
void impact(const Weapon &W, float t, float power);                               /* everything stands still for a moment, longer for heavy weapons and strong blows */
void react(Fighter &D, int bone, V3 at, V3 dir, float power, bool blunt, bool stab, bool slap);   /* how the body takes a blow, for the eye only */
bool cutAt(Fighter &D, int bone, int by, V3 at, V3 n, V3 vel);     /* cutOff with a plane of your own */
struct Blow {
	int by; const Weapon *W; float power; V3 at, vel, n;           /* by: whose, -1 nobody's; n: the plane of the cut */
	bool full, stab, shaft, thrown;                                /* full: struck by a player */
	float arc, edge, rush, breath, speed;                          /* what the messages are about: how far it swung, how well the edge led, how wild, how tired */
	u8 fx; float crit; int why; u32 flags;                         /* crit: factor for flesh, why: C_..., flags: AT_... of the attack */
	bool sure = false;                                             /* fury: a clean cut goes through whatever it meets */
};
float force(const Fighter &f); float restedFor(const Fighter &f);      /* seconds since his last swing */
float thrustOf(const Fighter &f);
void struck(Fighter &A, Fighter *D, int id, V3 at, V3 vel, float speed, float align, Mat mat, bool stab, bool shaft);
/* what a blow does to the body `id`; D: its owner or NULL. Returns true when it went through: the blade goes on */
bool hurt(const Blow &b, Fighter *D, int id, Mat mat);
void countLimbs(Fighter &f);
bool intact(const Fighter &f, int low);
void dropShield(Fighter &f);
void stun(Fighter &f, float t);
void dropWeapon(Fighter &f, V3 v);                                 /* what he holds falls to the ground */
void dropAll(Fighter &f);                                          /* a corpse lets go of everything */
void burstOpen(Fighter &f);                                        /* MF_BLAST_KILL */

/* ---- clash.cpp */
static const float PARRY = 1.7f;                                   /* how fast the middle of a player's blade has to meet the other one, m/s: a real knock, more than moving a guard */
void bladeOf(const Fighter &A, const Fighter &D, V3 &tip);         /* where D's blade is, seen by A */
Q lookQ(V3 f, V3 edge);                                            /* blade along f, cutting edge along edge */
void sweep(Fighter &A, float dt);
extern bool shieldAllowed;                       /* the shield on the Nunchuk; openFight() sets it back to true */
/* what the shield of a player is good for. size: of what it covers, cost: breath a blow on it takes, feet: how fast he walks, rest: until the next bash, bash: its force, fly and hit: speed and force when thrown */
struct ShieldKind { float size, cost, feet, rest, bash, fly, hit; }; extern const ShieldKind shieldKinds[]; int shieldOf(const Fighter &f); float shieldSize(const Fighter &f);      /* moves.cpp; SHIELD_... of dress.h; metres from its middle to its rim */
static inline bool mayShield(const Fighter &A) { return human(A) && A.arms == 2 && weapons[A.weapon].shield > 0 && shieldAllowed && (pads[A.pad].nunchuk || (leftPad(A) && !A.two)); }      /* he could hold one */
static inline bool carries(const Fighter &A) { return mayShield(A) && (!A.noShield || drill.on); }      /* and does. A lesson always gives him one */
void clash(Fighter &A, Fighter &D, V3 at, V3 vel, float beat, bool shield, bool second = false, bool push = false);
extern float armGuard[2];                                         /* the story: the King's arm knocks away one blow by itself. 0 not, 1 when he is in need of it, 2 the next one */
void parried(Fighter &A, Fighter &D);                              /* D has knocked A's blade away */
bool covers(const Fighter &D, const Fighter &A, bool push);          /* his blade gets there in time */
bool shieldAt(const Fighter &D, V3 at);                            /* the shield covers this place */
V3 shieldFront(const Fighter &D);                                  /* which way it looks: his own way, or the way the second remote points */
float shieldBeat(const Fighter &D);                                /* how fast it moves in the left hand: a knock with it is a parry */
float apart(V3 p, V3 p2, V3 r, V3 r2, float &s, float &t, V3 &d);  /* shortest way between two segments */

/* ---- move.cpp */
/* ---- punch.cpp */
bool punch(Fighter &A, bool left, float force, float bow);        /* begins one; bow: how far it swings in from the side, 1 = from his right */
void punchStep(Fighter &A, V3 gw, float dt);                             /* reads the hand of the player, moves the fist and lets it land */
void moveWeapon(Fighter &A, Q goal, V3 gw, float thrust, float dt);
void moveOff(Fighter &A, float dt);
void chainStep(Fighter &A, float dt);                             /* the ball of a flail follows the hand */
void trailAdd(Fighter &A, float dt);                               /* the band behind the blade, for blades that sweep() does not move */
void swapOff(Fighter &A);
void walk(Fighter &A, Fighter *D, float ix, float iy, float dt, float run = 0, float turn = 0);
void pose(Fighter &A, float dt);
void keepApart(float dt);                                          /* nobody stands in anybody */
static const float OFF_TIME = .7f;                                 /* seconds for the computer's cut with the left hand, a good half of it warning */

V3 focus(const Fighter &D);                                        /* where to look at him: his feet, or the skull of a heap of bones */

/* ---- moves.cpp */
void obey(Fighter &A, float dt, float wdt);                        /* a player's wishes */
void pickTarget(Fighter &A, float dt);
bool dodge(Fighter &A, V3 dir);
bool kick(Fighter &A);
bool throwShield(Fighter &A);                                      /* B held and Z */
bool bash(Fighter &A);                                             /* what Z does: shield, second sword, a throw */
bool throwOff(Fighter &A);                                         /* one of the throwing weapons */
void throwHeld(Fighter &A, V3 v);                                  /* what is in the right hand */
void movesStep(Fighter &A, float dt);                              /* the clocks of all of these */
void footAndShield(Fighter &A, float dt);                          /* kick and bash land */
void charging(Fighter &A, V3 f, float dt);
void perfectDodge(Fighter &D, int by);                             /* the blow of `by` missed him at the last moment */

/* ---- status.cpp */
void statusStep(Fighter &f, float dt);
float slowed(const Fighter &f);                                    /* walking speed left */

/* ---- mind.cpp */
void directorStep(float dt);
void settle(Fighter &A, float dt);                                /* and brings down again who hangs there without a leap */
void leaping(Fighter &A);                                          /* lifts who is in the air, after walk() */

/* ---- stand.cpp, test builds: who plays for a person. 0 nobody, 1, 4, 6, 8, 9 a mind like that of the knights, 2 shakes, 3 nothing, 5 pokes,
 * 7 walks in with the point out, 10 a person: clean swings one after the other, and an eye for what comes in autoSkill of all cases */
extern int autoKind; extern float autoSkill;
static inline bool autoHands() { return autoKind == 2 || autoKind == 3 || autoKind == 5 || autoKind == 7 || autoKind >= 10; }   /* moves the weapon as a remote would */
void autoPlay(Fighter &A, float dt, float wdt);

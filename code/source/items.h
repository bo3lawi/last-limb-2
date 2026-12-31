#pragma once
#include "fight.h"
/* Things that lie in the arena, fly through it or stick in something. Weapons, stones, bottles, bombs, arrows are all weapons of
 * weapons.h with a number; shields and helmets are the loose bodies of the fighters who wore them, and so are heads and limbs. */
enum { IT_NONE, IT_LIES, IT_FLIES, IT_STICKS };
struct Item {
	u8 mode, weapon, fx, count;            /* count: so many knives in one heap */
	s8 by, team;                           /* who threw it: it does not hit his side; -1 anybody's */
	s16 body, in;                          /* lies: its solid in bodies[]. sticks: the body it sticks in, -1 a wall or the ground */
	V3 pos, v, w; Q q;                     /* middle of the grip and angle, as for drawWeapon */
	V3 at; Q turn;                         /* place and angle in the body it sticks in */
	float age, power, fuse, stained; int through; bool warned, returned;
	s16 part;                              /* a thrown head, limb, helmet or shield: its body in bodies[], -1 */
	u8 kind = 0; s8 whose = -1;            /* W_SHIELD: SHIELD_... of dress.h, and the player who threw it, whoever sent it back since */
	u16 serial; bool home;                 /* serial of the body it lies as, sticks in or is; home: on its way back to the hand (MF_THROW_STAY) */
};
enum { MAXITEM = 40 };
extern Item items[MAXITEM];
int itemNew(int weapon, V3 pos, Q q, V3 v = {0, 0, 0}, V3 w = {0, 0, 0});       /* lies there or falls down; -1 no room */
int itemThrow(Fighter &A, int weapon, V3 from, V3 v, float power, int part = -1);  /* flies and hurts */
int itemPelt(int weapon, V3 from, V3 v);          /* somebody in the stands throws it at whoever is in the way */
int itemStuck(int weapon, u8 fx, int body, V3 pos, Q q);   /* sits in a body from the start */
int itemShoot(Fighter &A, V3 from, V3 v);       /* an arrow */
void itemFree(int i);
void itemsClear();                              /* an empty arena; what is stuck in people goes too */
void itemsStep(float dt);
void itemsDraw(); void itemsShadow();           /* for view.cpp: draws what has no body of its own to be seen */
enum { PART = 1000 };                           /* PART + number of a body: a limb or a head instead of a weapon */
/* what B would take: a number to give to itemTake, -1 nothing. what: its name for the HUD ("Mace", "Shield", "Arm") */
int itemNear(const Fighter &f, const char **what = NULL);
inline void (*itemShield)(const Item &t, const Xf &x) = nullptr;     /* world.cpp: draws a shield that flies or lies about */
inline int (*itemShieldKind)(int body) = nullptr;                    /* and knows what a shield of the fallen looks like */
void shieldBack(Fighter &f);                    /* once a frame: a shield that nobody can reach any more is on his arm again */
bool itemTake(Fighter &f, int n);               /* takes it into the hand, lays down what he had */
int itemWeapon(const Fighter &f, float far);    /* the nearest real weapon that lies free, for the computer; -1 */
V3 itemPlace(int n);                            /* where that is */
Xf itemXf(const Item &t);                       /* place and angle to draw it at */
const char *inHand(const Fighter &f);           /* the name of what he holds ("Mace", "Leg", "Helmet", "Fists") */
void itemsScatter(const u8 *weapon, int n);     /* lays things around the arena */
V3 aimThrow(V3 from, V3 to, V3 toV, float speed, float drop);     /* the velocity that hits something moving */

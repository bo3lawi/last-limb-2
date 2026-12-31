#pragma once
#include "gfx.h"
/* The first six are those of the first game, with their old numbers. A player can choose everything before WEAPONS; what comes after it
 * is only found, thrown or carried by the computer. */
enum { W_SWORD, W_AXE, W_MACE, W_SPEAR, W_DAGGER, W_DUAL,
	W_GREAT, W_HALBERD, W_HAMMER, W_FLAIL, W_RAPIER, W_SCIMITAR, W_FALX, W_CLEAVER, W_CLUB, W_TORCH, W_SCYTHE, WEAPONS,
	W_BOW = WEAPONS, W_FIST, W_LIMB, W_HEAD, W_ROCK, W_BOTTLE, W_BOMB, W_KNIFE, W_HATCHET, W_ARROW,
	W_FISH, W_BREAD, W_APPLE, W_MEAT, W_POTION, W_ROSE, W_COINS, W_TOMATO,      /* the fish is a weapon; what follows are goods, taken by walking over them */
	W_TITAN,                                                                             /* a boon of the gauntlet */
	W_EMBER, W_FROSTBRAND, W_KINGSWORD, W_BONESAW,                          /* famous ones: won, never found. A player can own them (armoury.cpp) */
	W_KATANA, W_PICK, W_STAR, W_TRIDENT, W_SICKLES, W_ANCHOR, W_PAN, W_FLAMBERGE, W_THIRST, W_STORM,      /* free to choose like the first ones, see choosable(); a save knows weapons by number, so they stand here */
	W_SHIELD, W_ALL };                                                                   /* the shield of a player while it flies or lies about: never in the right hand */
enum { K_EDGE, K_BLUNT, K_POINT };   /* cuts with the edge / crushes, however it is turned / wants to be pushed */
enum {                               /* special rules */
	WF_CHAIN = 1,                    /* a ball on a chain with a will of its own; goes round shields */
	WF_STICK = 2,                    /* stays in what it is thrown at */
	WF_THROUGH = 4,                  /* loses little on the way through a body: made for crowds */
	WF_LEGS = 8,                     /* cuts legs far more easily */
	WF_LIMBS = 16,                   /* takes limbs easily */
	WF_KNOCK = 32,                   /* a full blow knocks people over */
	WF_DANCE = 64,                   /* stronger while you are moving */
	WF_HOOK = 128,                   /* reaches over a shield or a guard */
	WF_BLEED = 256,                  /* wounds go on bleeding */
	WF_LOOSE = 512,                  /* not a weapon: fists, a head, a bottle ... no guard with it */
	WF_DRAW = 2048,                  /* the first cut after a moment of rest is far stronger */
	WF_RETURN = 4096,                /* thrown, it comes back into the hand */
	WF_DAZE = 8192,                  /* a blow on the head stuns */
	WF_GOOD = 1024,                  /* food, coins ...: nobody holds or throws it, see E_GOOD */
};
/* what lies on the blade; also a gift of Kit and Mods */
enum { FX_NONE, FX_FIRE, FX_FROST, FX_POISON, FX_LEECH, FX_THUNDER, FX_HOLY, FXS };
struct Weapon {
	const char *name; float freq, z0, z1, power, tire, edge;   /* how fast it follows the hand, the part that hurts (metres from the hand), force of a swing, breath it costs, how far the edge sticks out */
	u8 kind; bool heavy, twoHanded, dual;                      /* heavy: lags behind the hand, more so when tired */
	float follow, stab, gaps, lunge;                           /* share of the hand's speed taken over at once, force of a thrust, how much of a thrust finds its way through armour, how far a push carries */
	float beat, guard, shield, grip;                           /* breath its blows cost the one who blocks, breath blocking with it costs, size of the shield on the Nunchuk, where the second hand holds it */
	float close, ideal, strike, reach;                         /* how near it lets you get; for the computer: waiting, cutting and thrusting distance */
	float wind, slow, rest, thrusts;                           /* the computer's warning, swing and recovery compared with a longsword, share of thrusts */
	u8 show[5];                                                /* for the choosing screen, 0..10: reach, speed, power, guard, breath */
	const char *desc; int price;
	const char *model;                                         /* weapon/<model> */
	float heft, dent;                                          /* weight in kg: throwing, knocking about; how fast armour gives way */
	float fly;                                                 /* force of a hit when thrown */
	u8 fx; u16 flags;
};
extern const Weapon weapons[W_ALL];
/* what a player can choose: ARMS weapons, armAt() counts them through, armOf() is the way back (-1: none of them) */
enum { ARMS = WEAPONS + W_STORM - W_KATANA + 1 };
constexpr bool choosable(int w) { return (w >= 0 && w < WEAPONS) || (w >= W_KATANA && w <= W_STORM); }
constexpr int armAt(int i) { return i < WEAPONS ? i : W_KATANA + i - WEAPONS; }
constexpr int armOf(int w) { return !choosable(w) ? -1 : w < WEAPONS ? w : WEAPONS + w - W_KATANA; }
static const float CHAIN = .40f, CHAIN_AT = .36f, BALL = .075f;   /* flail: length of the chain, where it begins on the handle, size of the ball */
void drawWeapon(int id, const Xf &x, float blood);            /* one of them; two swords are drawn as two calls */
void drawChain(V3 from, V3 ball, float blood);                /* the loose part of a flail */
void drawShield(const Xf &x, float r = .27f);

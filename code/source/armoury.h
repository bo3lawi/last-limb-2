#pragma once
#include "fight.h"
#include "menu.h"
#include "profile.h"
/* What the players own, wear and buy (profile.armoury). main.cpp calls armouryWear() before every fight, so all modes see it:
 * game.side[1].kit and look, side[0] for the second player, with clean mods. A mode that wants something else changes them in its start(). */
bool armouryMenu(const Nav &nav, float dt);
void armouryBegin();                             /* a new profile: what a peasant has */
void armouryWear(bool two = false);              /* two: red and blue clothes, so that nobody mixes them up */
void armouryKit(Kit &k, Look &l, int player = 0);      /* what the first (0) or second (1) player wears */
void wornKit(const Worn &w, Kit &k, Look &l);    /* the same for anything put together */
u32 armourySerial();                             /* another number whenever something about it changed */
/* The places something can be put, and what there is for each. Used by the duel too. */
enum { SL_WEAPON, SL_FX, SL_OFF, SL_SHIELD, SL_HELM, SL_CHEST, SL_SHOULDERS, SL_ARMS, SL_LEGS, SL_BUILD, SL_STYLE, SL_COLOUR, SL_FACE, SL_SIGN, SLOTS };
struct Ware { const char *name, *text, *deed; int price; const char *atlas, *pic; };    /* deed: how it is won when it is not for sale, else NULL */
extern const char *const slotNames[SLOTS];
int wareCount(int slot); Ware wareOf(int slot, int i); bool wareOwned(int slot, int i);
int wareWorn(const Worn &w, int slot); void warePut(Worn &w, int slot, int i);
void wareTraits(const Worn &w, float bar[7]);    /* reach, speed, power, guard of the weapon; protection, feet, breath of the whole man; 0..1 */
/* Gold and things won: true when it was new. */
void goldAdd(int gold);
bool grant(int slot, int i);
int wareWeapon(int id);                          /* the number of W_... in the list of weapons, -1 */
const char *signName(int i); Col signColour(int colour);

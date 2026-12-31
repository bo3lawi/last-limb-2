#pragma once
#include <gctypes.h>
/* What is kept for good in /shared2/lastlimb3.dat. Only add at the end of a block (spare), never change the order. Every mode writes its own block and calls profileSave() at quiet moments. */
struct Settings { u8 effects, voices, air, rumble, blood, slowmo, shake, hints, camera[2], leftHanded, difficulty, duel[8], spare[11], showSpeed; };      /* 0..10; blood 0 off 1 less 2 full; camera: 1 = through the eyes; duel: the rules last chosen, see duel.cpp */
struct CampaignSave { u8 begun, step, best[40], stars[40]; u16 deaths, spare0; u32 flags; u8 spare[48]; };
struct GauntletSave { u16 bestWave[4], runs; u32 bestScore[4], kills; u16 renown; u32 known[4]; u8 upgrades[24]; u8 top[2][3][8]; };       /* index: 0 alone, 1 together; known: boons seen, a bit each; upgrades: UP_... of gauntlet.h, 20 and 21 the weapons last chosen; top: the three best runs, see gauntlet.cpp */
struct ChallengeSave { u32 best[12]; u8 medal[12]; u8 spare[36]; };
/* what a player wears: numbers of the lists in armoury.cpp (weapon: W_..., armor: AR_... for each place) */
struct Worn { u8 weapon, build, helm, shieldKind, colour, sign, fx, wear, off, face, armor[5], spare; };
struct ArmourySave { u32 weapons, armorOwned, helms, shields, colours, fxOwned, offs, signs; Worn worn[2], duel[2]; };      /* owned: bits by number (weapons: those after WEAPONS follow as in armoury.cpp). worn: first and second player */
struct Stats { u32 fights, kills, limbs, heads, parries, throws, seconds; u32 spare[9]; };
struct Profile { u32 gold, earned; Settings set; CampaignSave campaign; GauntletSave gauntlet; ChallengeSave challenge; ArmourySave armoury; Stats stats; u8 spare[128]; };
/* profile.spare: 0 the switch of solid.h (0 on, 1 off) · 1..7 free · 8..39 people (kin.h, heart.h) · 40..63 the captive (captive.h) */
extern Profile profile;
void profileInit();                              /* reads it, or fills in the beginning */
void profileSave();                              /* writes only when something changed */
bool profileFresh();                             /* nobody has played yet */

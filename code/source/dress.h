#pragma once
#include "mesh.h"
#include "people.h"
/* What is seen of people and their things: models from the pack hung on the solids of body.cpp. dress() (people.h) puts them on. */
/* Look::helm and Look::shieldKind; 0 = the usual one for what he wears */
enum { HELM_USUAL, HELM_GREAT, HELM_BASCINET, HELM_NASAL, HELM_KETTLE, HELM_BARBUTE, HELM_SALLET, HELM_HORNED, HELM_CROWN, HELM_JESTER, HELM_HOOD,
	HELM_EXECUTIONER, HELM_LAUREL, HELM_PUMPKIN, HELM_BUCKET, HELM_TURNIP, HELMS };
enum { SHIELD_USUAL, SHIELD_ROUND, SHIELD_BUCKLER, SHIELD_HEATER, SHIELD_KITE, SHIELD_TOWER, SHIELD_PAVISE, SHIELD_SPIKED, SHIELDS };
/* three ways to fight with a shield; every look belongs to one of them */
enum { SC_ROUND, SC_SMALL, SC_LARGE, SHIELD_CLASSES };
constexpr int shieldClass(int kind) { return kind == SHIELD_BUCKLER ? SC_SMALL : kind == SHIELD_KITE || kind == SHIELD_TOWER || kind == SHIELD_PAVISE ? SC_LARGE : SC_ROUND; }
/* Look::wear: how his armour looks. The last two are clothes and go below nothing: seen only where he has no armour */
enum { WEAR_USUAL, WEAR_DARK, WEAR_GLADIATOR, WEAR_RAGS, WEAR_GAMBESON };
enum { HEAD_SKULL = 8, HEAD_BRUTE, HEAD_GHOUL, HEADS };                  /* Look::head after the ordinary people 0..7 */
extern const char *const helmNames[HELMS], *const shieldNames[SHIELDS];
/* How a fighter looks right now, kept for as long as a piece of him lies about. paint: number in Body::paint */
struct Outfit {
	Paint paint; Col trousers; u8 helm, shield;
	float flash, burn, ice, venom, soot;        /* 0..1: just hit, on fire, frozen, poisoned: these fade by themselves (dressStep), so give them again as long as they last. soot stays */
};
Outfit &outfit(int paint);
extern int dressGone;                           /* the fighter who is not drawn at all because the camera stands where he does, -1 */
void dressCrown(Character &c);                   /* the crown on his head, over what he wears there */
void dressDraw(int hide0, int hide1);           /* gives all bodies to the scene. hide: the fighter through whose eyes side 0 / 1 looks, -1 */
void dressStep(float dt);
void dressWarm();                                                    /* once a picture: unpacks a little of what people wear and carry, so that nobody who comes in stops the game for it */
bool dressWeapon(int id, const Xf &x, float blood, int fx);   /* false: there is no model */
bool dressChain(V3 from, V3 ball, float blood);
bool dressShield(int kind, const Xf &x, float r, const Paint &c);
const char *weaponPicture(int id);              /* its picture in the atlas ui/weapons or ui/things; NULL none */
const char *weaponModel(int id);                /* "weapon/longsword", "" none */
extern bool showSolids;                         /* test: draws the solids themselves */

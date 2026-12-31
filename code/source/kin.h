#pragma once
#include "mind.h"
#include "menu.h"
/* People who will be missed: every human enemy of an open fight is somebody, and some deaths count.
 * kin.cpp the rules (needs nothing but the rules of the fight, so tools/sim plays it too) · kin_words.cpp all words · kin_ui.cpp what is seen: name, card, things, the last page.
 * A mode calls kinBegin() after openFight(); without it nobody has a name (challenges, lessons, duels). heart.h owns kneeling, begging, running away. */

/* ---- from heart.cpp; missing in this branch, then nobody kneels */
bool heartKneels(int id) __attribute__((weak)); bool heartSpared(int id) __attribute__((weak)); bool heartKnew(int id) __attribute__((weak)); bool heartHides(int id) __attribute__((weak));

/* ---- words (kin_words.cpp) */
enum { KIN_MEN = 64, KIN_WOMEN = 24, KIN_HOMES = 16, KIN_PLACES = 17 };
enum { KL_MAN = 1, KL_WOMAN = 2, KL_TOWN = 4, KL_ARMY = 8, KL_FIVE = 16 };          /* whom a life fits; FIVE: only about every third fight */
enum { KT_HORSE, KT_DRAWING, KT_RING, KT_LETTER, KT_SHOE, KT_BREAD, KIN_THINGS };    /* what falls from the coat: models item/kin_... */
enum { KA_YOUNG, KA_MID, KA_OLD };
enum { KV_MAN1, KV_MAN2, KV_MAN3, KV_WOMAN };                                       /* who speaks a line: young, old, rough, a woman */
enum { KB_NONE, KB_BROTHERS, KB_TWINS, KB_FATHER, KB_SISTERS, KB_COUPLE, KB_FRIENDS, KB_OLD, KB_ANY = 255 };      /* FATHER: the first of the two is the father */
enum { KW_BEFORE, KW_HURT, KW_BODY, KW_LAST, KW_AVENGE };
struct KinLife { const char *trade, *fact; u8 kids, thing, age, flags; };
struct KinHalf { const char *name, *trade, *fact; u8 kids, thing, age, sex; };
struct KinPair { u8 bond, flags; KinHalf who[2]; };
struct KinThing { u8 kind; const char *text; };
struct KinPlace { const char *arena, *text; };
struct KinLine { const char *key; u8 when, voice, bond, part; const char *text; };   /* part: 1, 2 which of the pair; 3 he waves to the stands with it; 4 only at somebody young; 5 only with children; 6 only about a man; 7 the arm, 8 the leg was hit */
extern const char *const kinMen[KIN_MEN], *const kinWomen[KIN_WOMEN], *const kinHomes[KIN_HOMES]; extern const KinPlace kinPlaces[KIN_PLACES];
extern const KinLife kinLives[]; extern const KinPair kinPairs[]; extern const KinThing kinThings[]; extern const KinLine kinLines[]; extern const int kinLifeN, kinPairN, kinThingN, kinLineN;

/* ---- somebody. name: 0.. a man, KIN_MEN.. a woman, NAME_PAIR + 2 * pair + half; life the same way, LIFE_NONE: nothing is known about him */
enum { NAME_PAIR = 128, LIFE_NONE = 255 };
enum { KF_HERE, KF_DEAD, KF_HOME };
struct Kin { u8 name, life, home, fate, voice; bool woman, weight; u8 avenges; };    /* weight: his death was one of those that count; avenges: name + 1 of somebody of an earlier fight */
enum { KINS = 300 };
extern Kin kins[KINS]; extern int kinN, kinRun;                                             /* everybody of this run, in the order they came */
const char *kinName(const Kin &k); const char *kinTrade(const Kin &k); const char *kinFact(const Kin &k); int kinKids(const Kin &k); int kinThingOf(const Kin &k);
int kinBond(const Kin &k);                                                          /* KB_... */
const Kin *kinOf(int id);                                                           /* of fighters[id], NULL: he is nobody (a boss, a skeleton) */
const char *kinTag(int id);                                                         /* "Tom, baker" for over his head, NULL */

/* what lies there after a death that counts */
struct KinCount { int kills, moments, kneels, drags, last, words, five, avengers, gestures; }; extern KinCount kinCount;       /* for the tests */

/* ---- for the modes */
void kinBegin(bool fresh);                      /* after openFight(). fresh: a new run, everybody is forgotten; false: the next arena of the same run */
extern bool kinPageOn;                          /* the page after the fight: off, it was found lame */
bool kinAfter(Nav &nav, float dt) __attribute__((weak));      /* kin_ui.cpp. Ask where the last bill is left: true while the page "Who died today" is shown; when it is closed nav holds the button again that led to it */
bool kinPage() __attribute__((weak));                         /* draws it over everything; true: it is there, draw nothing else. From Mode::screen */
/* ---- hooks of the rules */
void kinOff();                                  /* openFight() */
void kinCome(int id, const Foe &t, Look &l, bool theirs);    /* fight.cpp: he gets his place now, before he is built; may change how he looks */
void kinStep(float dt);                         /* once a step */
bool kinMind(Fighter &A, Mind &m, Wish &w, float dt);         /* true: he is at a body and does not think of fighting */
bool kinKneels(int id);                         /* he does so on his knees */
bool kinQuiet();                                /* a death counted a moment ago: nobody makes jokes now */
/* ---- drawing, called when they are there */


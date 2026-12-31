#pragma once
#include "fight.h"
/* People who are afraid. Every human enemy of an open fight (not bosses, undead, story figures, runners) has a character and a nerve that wears down.
 * Off after openFight(); a mode that wants it calls heartBegin() right after it (brawl, gauntlet, campaign, story).
 * He who kneels is still an enemy until the player has made up his mind; he who is spared or has run is out of the count at once (E_SPARE) and leaves through a gate. */
enum { HC_BRAVE, HC_COWARD, HC_LOYAL, HC_SLY, HC_BROKEN, HC_FURIOUS, HEART_CHARS };
enum { HE_FIGHT, HE_RAGE, HE_HELP, HE_STAND, HE_NUMB, HE_KNEEL, HE_RUN, HE_DRAG, HE_DEAD, HE_HELLO, HE_FREE, HEARTS };     /* fights; mad with grief; helps one up; stands before one who kneels; shocked; kneels; runs; drags himself; plays dead; has met you before; goes home */
void heartBegin(); void heartEnd();
extern u8 *heartBook;                             /* 16 bytes that are kept: whom you let go, profile.spare + 8 */

/* ---- for others */
int heartSeed(int id);                            /* his own number, the same as long as he lives; 0 nobody of ours */
bool heartOn();                                   /* people with a heart are about */
bool heartCrawls(int id);                         /* flat on the ground, by his arms */
bool heartKneels(int id);                         /* he is on his knees with empty hands, or seems to be */
bool heartSpared(int id);                         /* he goes home */
bool heartShame(int id);                          /* he had given up when he was killed. True until his place is taken by somebody else */
void heartFace(int id, const struct Look &l); bool heartKnew(int id);   /* after kin has given him a face; he comes back, and keeps the one he had */
bool heartHides(int id);                          /* no name and no bar over him: he plays dead, or is on his way home */
int heartState(int id); float heartNerve(int id); /* HE_..., 1 calm .. 0 broken */

/* ---- hooks of the rules */
struct Look; struct Mind; struct Wish;
void heartBorn(int id, const Foe &t, int team, Look &l);              /* before his body is built */
void heartStep(float dt);                                             /* once a frame */
bool heartThink(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);  /* before his brain; true: he has other things on his mind than fighting */
void heartShow(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt);   /* after his brain: what fear does to his hands and feet */
bool heartYields(Fighter &f);                                         /* his blood is gone: gives up instead of dying */
bool heartRests(int id);                                              /* he has given up: no wound bleeds on, no clock runs out for him */
void heartHand(const Fighter &f, V3 &right, V3 &left);                /* on his knees: where the hands are, seen from his feet */

/* ---- for alive.cpp */
bool heartScare(int id, float much);              /* sees something terrible; true: it makes him furious instead */
void heartWait(int id);                           /* he stays on his knees a while longer: something is being decided */
void heartDecree(int id, bool death);             /* the stands have spoken: his death is no shame now */

/* ---- tests */
extern float autoMercy;                           /* how many of those who kneel the stand-in spares */
bool heartLetGo(const Fighter &f);                /* is this one of them? */
void heartTry(int id, int ch, int st);            /* makes him somebody of this character, HC_..., and lets him do this now */
struct HeartCount { int crawl, armed, mourned; int born, shaken, kneel, sly, stab, purse, run, gone, drag, play, caught, help, stand, rage, numb, spared, killed, back; float longest, out; };       /* longest: seconds from giving up to being out; out: the sum of them */
extern HeartCount heartCount;

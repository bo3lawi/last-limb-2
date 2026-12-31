#pragma once
#include "mode.h"
#include "road.h"
/* The story: seven long chapters, one for each place of the map. Each is a walk through a level of its own (arena/w1 .. w7: four rooms in a row with doors between them),
 * with a boss in his arena at the end and a choice after him. tale.cpp holds the chapters as lists of beats, story.cpp plays them: one beat after the other, some wait for something.
 * Old Gristle walks along, talks and sews. Words are spoken (snd/story/<key>) and written below, and nothing stops for them outside of the film scenes. */
enum Op : u8 {
	T_SAVE,      /* n: room to stand in (-1: where the arena lets players begin), s: arena. From here it goes on after a fall; another arena than the one now is loaded behind a dark screen */
	T_SAY,       /* n: who, key, s: what. Outside of a film the next beat follows at once */
	T_HUSH,      /* until everything is said */
	T_WAIT,      /* f seconds */
	T_FIGHT,     /* s: group of encounter.h, f: how hard, times that of the chapter. They come in through the gates of the room n */
	T_CLEAR,     /* until at most n of them are left */
	T_DOOR,      /* n: door, f: 1 open, 0 shut */
	T_GOTO,      /* until a player is in room n; the way there is shown */
	T_MEND,      /* Gristle sews: limbs, armour and blood */
	T_FILM, T_CUT,       /* a scene begins, ends: bars, cameras, nobody can be hurt, A goes on, B skips it */
	T_VIEW,      /* the picture of a scene: from a to b, f: angle. Otherwise the camera finds whoever speaks. s: the camera of the arena's file with this name */
	T_MEET,      /* n: who stands there now, before the players; a: metres to the side, up is not used, ahead */
	T_GONE,      /* n: he goes, 0: all of them */
	T_FRIEND,    /* n: he fights on the players' side from here on. 0: up to two whom you have spared, or Berta when there is nobody */
	T_BOSS,      /* n: BOSS_..., until he is beaten */
	T_CHOICE,    /* n: who kneels there. Swing or A */
	T_IF,        /* n: IF_..., the next beat only when it is so */
	T_CALL,      /* fn, until it returns true */
	T_PRIZE,     /* everything is written down and shown */
	T_END };
enum { IF_STRUCK, IF_SPARED, IF_KIND, IF_CRUEL, IF_TWO };      /* the boss of this chapter; most of them so far; two players */
struct Beat { u8 op; s8 n; float f; const char *s, *key; V3 a, b; bool (*fn)(float dt, bool first); };
struct Chapter { const char *name, *what; const Beat *beat; float hard; s8 boon; const char *lesson; s8 loot; u16 gold; const char *strike, *spare; };   /* boon: what the arm learns from the struck boss; loot: number in road[] whose prize this is */
extern const Chapter chapters[REGIONS];
extern const Mode story; extern int storyAt;     /* which chapter is played */
void storyBegin(int chapter, int from, int pad, int pad2);       /* from: number of the T_SAVE, -1 where it was left */
bool chapterDone(int r); int chapterFrom(int r); int chapterRooms(int r); bool chapterSpared(int r), chapterStruck(int r); int sparedAll(), struckAll(); bool turnipFound(int r); int turnipsAll();
int endingSeen();                                /* bits: 1 the crown, 2 the arm given back */
void storyShine(int slot);
void storyJoin(int pad);                         /* A on a remote nobody plays with: asks once, the second A brings the second player in, at the beginning of this part */
int partnerWaits(int own);                              /* a remote that is on and belongs to nobody, -1 none (roadmap.cpp) */
/* set pieces, set.cpp */
bool endCrowned(float dt, bool first), endCut(float dt, bool first), endHome(float dt, bool first), endThrone(float dt, bool first);      /* the two endings, in story.cpp */
bool setBoulders(float dt, bool first), setClap(float dt, bool first), setCage(float dt, bool first), setWave(float dt, bool first);
extern const Beat endCrown[], endArm[];
void setReset(), setStep(float dt), setDraw();

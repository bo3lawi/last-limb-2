#pragma once
#include "vec.h"
/* All sounds of the game: effects with a place in the arena, voices, the announcer and the air of each arena.
 * Everything may be called at any moment from the main thread and returns at once; nothing here has to be called once a picture
 * except ears() (so that left, right and distance are true). No music. How it works inside: head of sound.cpp. */

/* ---------------------------------------------------------------- effects */
enum Snd {
	/* the names of the first game, all with new sounds */
	S_WHOOSH,         /* one-handed blade through the air */
	S_SLICE,          /* a cut into flesh */
	S_CLANG,          /* blade against blade, hard and uncontrolled */
	S_THUD,           /* dull blow: flat of a blade, a limb on the ground */
	S_SPLAT,          /* wet: blood and pieces landing */
	S_CHEER,          /* the stands like it */
	S_BOOM,           /* big and low, for a kill or a title */
	S_CROWD,          /* not for play(), the old murmur; use ambience() */
	S_BONK,           /* wooden knock: wrong edge, pommel */
	S_GRUNT,          /* short effort of a man; voice(V_EFFORT) is better */
	S_FALL,           /* a body with all it wears hits the ground */
	S_STEP,           /* one foot, on the ground of this arena (see ambience and ground) */
	S_GASP,           /* the stands hold their breath */
	S_DRUM,           /* one hit on the big war drum */
	/* blades in the air */
	S_WHOOSH_BIG,     /* great sword, axe, hammer */
	S_WHOOSH_FAST,    /* dagger, or a very fast cut */
	S_THROW,          /* a weapon leaves the hand spinning */
	S_SPIN,           /* loop: it turns in the air (loopAt) */
	S_DASH,           /* a quick step or dive: cloth and sand */
	S_DRAW,           /* a sword leaves its sheath */
	S_PICKUP,         /* a weapon taken from the ground */
	S_DROP,           /* a weapon falls to the ground */
	/* what stops a blade */
	S_PARRY,          /* perfect parry: a clean bell of steel */
	S_BLOCK,          /* caught on the guard, short and heavy */
	S_SCRAPE,         /* blade slides along blade */
	S_PLATE,          /* on plate armour, it holds */
	S_MAIL,           /* on mail */
	S_WOOD,           /* on a shield, post or crate */
	S_STONE,          /* on a wall or pillar, with chips */
	S_HELMET,         /* helmet struck: a dull bell */
	S_ARMOR_OFF,      /* a piece of armour comes loose and falls */
	S_SHIELD_BREAK,   /* a shield bursts */
	S_STICK,          /* a thrown blade stays in wood */
	S_BREAK,          /* crate, barrel or pot to pieces */
	/* flesh */
	S_SEVER,          /* a limb comes off: cut, crack, wet */
	S_BONE,           /* a bone breaks */
	S_STAB,           /* point goes in */
	S_PULL,           /* and comes out */
	S_SPRAY,          /* blood under pressure */
	S_DRIP,           /* single drops */
	S_HEAD_DROP,      /* a head hits the ground and rolls */
	S_CRUSH,          /* hammer on a skull, a body cut in half */
	S_KICK,           /* boot into a belly */
	S_PUNCH,          /* fist, pommel, shield rim into flesh or cloth */
	S_PUNCH_FACE,     /* a bare fist on a head: smack and jaw */
	S_PUNCH_MAIL,     /* on mail: dull, the rings rattle */
	S_PUNCH_PLATE,    /* on plate, a helmet, a blade: a dull knock that hurts the hand */
	S_WHOOSH_FIST,    /* an arm through the air, quieter and softer than any blade */
	S_CLOTH,          /* turning, grabbing, falling cloth */
	/* feet; play(S_STEP) picks the right one by itself */
	S_STEP_STONE, S_STEP_SNOW, S_STEP_WOOD, S_STEP_GRASS, S_STEP_BONE,
	S_LAND,           /* both feet after a jump, heavy boots of a brute */
	/* arrows, bombs, elements */
	S_BOW, S_ARROW_FLY, S_ARROW_HIT, S_ARROW_OFF,       /* shot, passing close, into flesh or wood, turned away by steel */
	S_FUSE,           /* loop: a burning fuse (loopAt) */
	S_BOMB,           /* the explosion */
	S_FIRE,           /* loop: fire (loopAt) */
	S_IGNITE,         /* something catches fire */
	S_FREEZE,         /* ice grows over somebody */
	S_FROST,          /* a frozen man shatters */
	S_THUNDER,        /* lightning strikes */
	S_POISON, S_HEAL,
	S_SPIKES,         /* spikes shoot out of the ground */
	S_SAW,            /* swinging blade of a trap passes */
	/* the arena */
	S_GATE,           /* the portcullis goes up */
	S_GATE_SHUT,      /* and drops */
	S_CHAIN, S_HORN,  /* one blast of a war horn */
	S_COIN, S_COINS, S_DRINK, S_BONES,                  /* one coin, a purse, a flask, a skeleton falls apart */
	S_MELON,          /* fruit cut in the air: rind and juice */
	/* the stands */
	S_CHEER_BIG, S_APPLAUSE, S_BOO, S_LAUGH, S_CHANT,   /* the chant is spoken in time, it has no tune */
	/* signs for the player */
	S_GLINT,          /* an attack is coming */
	S_HEART,          /* two beats, when nearly dead */
	S_SLOW_IN, S_SLOW_OUT,
	S_STAMP,          /* a rating comes down on the bill */
	S_COMBO,          /* style meter goes up a step: raise the pitch with each step */
	/* menus */
	U_MOVE, U_OK, U_BACK, U_BUY, U_DENIED, U_CARD, U_UNLOCK, U_READY,
	S_COUNT
};
void soundInit();
void play(Snd s, float vol = 1, float pitch = 1);               /* no place: menus, signs, or something the player does himself */
inline bool playOld = true;                                     /* false: play() leaves out the names of the first game, see rules.h */
void playAt(Snd s, V3 place, float vol = 1, float pitch = 1);   /* somewhere in the arena, metres as in the fight */
void loopAt(int id, Snd s, V3 place, float vol = 1, float pitch = 1);  /* a sound that goes on: call it in every picture while it lasts, it fades by itself afterwards. id: any number of your own from 0 to 63 */

/* Who listens: one or two cameras (split screen), once a picture. right: unit vector to the right of the picture */
void ears(int n, const V3 *eye, const V3 *right);
void soundSlow(float speed);             /* 1 normal, less in slow motion: everything in the arena sounds lower and duller; menus and the announcer stay */
void soundPause(bool on);                /* pause menu: the arena falls silent, menus still sound */
void soundStop();                        /* leaving a fight: the arena, its loops and the announcer fade out */

/* ---------------------------------------------------------------- the air of an arena */
/* crowd_small crowd_big wind crypt forge snow forest hall camp yard gorge, or "" for silence. Cross fades. Also sets the echo and the ground of S_STEP. */
float storyVoice(const char *key);              /* a line of the story: snd/story/<key>. Seconds it takes, 0 when it was never spoken. The one before stops */
bool storyTalks(); void storyHush();
float voiceLine(const char *key, V3 place, int who = -1, float pitch = 1, float vol = 1);   /* the file snd/story/<key> spoken by a fighter in the arena; seconds, 0 when there is no such file */
void soundHush(float seconds);           /* somebody has died whom somebody knew: the stands, the air and the announcer are silent for so long, everything else is quieter */
void ambience(const char *name);
void soundGround(Snd step);                   /* another ground for S_STEP, after ambience() */
void crowdLevel(float excite);           /* 0 to 1: the stands swell with the fight; may be called every picture */

/* ---------------------------------------------------------------- the announcer */
enum Line {
	SAY_NONE, SAY_WELCOME, SAY_FIGHT, SAY_BEGIN,
	SAY_ROUND1, SAY_ROUND2, SAY_ROUND3, SAY_ROUND4, SAY_ROUND5, SAY_FINAL_ROUND,
	SAY_WAVE1, SAY_WAVE2, SAY_WAVE3, SAY_WAVE4, SAY_WAVE5, SAY_WAVE6, SAY_WAVE7, SAY_WAVE8, SAY_WAVE9, SAY_WAVE10, SAY_NEXT_WAVE, SAY_LAST_WAVE, SAY_THEY_COME,
	SAY_DECAPITATED, SAY_HEAD_OFF, SAY_DISMEMBERED, SAY_DISARMED, SAY_LEGLESS, SAY_CLEAN_CUT, SAY_CUT_IN_HALF, SAY_IMPALED,
	SAY_DOUBLE_KILL, SAY_TRIPLE_KILL, SAY_MASSACRE, SAY_BUTCHER, SAY_FLAWLESS, SAY_FINISH_HIM, SAY_PERFECT_PARRY, SAY_UNTOUCHABLE, SAY_BRUTAL,
	SAY_CROWD_LOVES, SAY_CROWD_MORE, SAY_CROWD_BORED,
	SAY_DEAD, SAY_VICTORY, SAY_CHAMPION, SAY_LAST_STANDING, SAY_RED_WINS, SAY_BLUE_WINS, SAY_WHITE_WINS, SAY_DRAW,
	SAY_HEADSMAN, SAY_TWINS, SAY_MORCANT, SAY_JESTER, SAY_BONE_KING, SAY_MAD_KING, SAY_ENTERS, SAY_ENTER,     /* SAY_ENTER: "enter the arena", for the Twins */
	SAY_NEW_WEAPON, SAY_CHOOSE_WEAPON, SAY_BOON, SAY_CHALLENGE_DONE, SAY_CHALLENGE_FAILED, SAY_RECORD, SAY_TIME_UP, SAY_GET_UP,
	SAY_COUNT
};
/* The announcer never talks over himself. priority 0: only if he is silent now; 1: waits up to 1.5 s, then it is stale and dropped;
 * 2: waits up to 4 s and pushes waiting lines of less weight aside; 3: at once, cuts him off. then: spoken right after it, for
 * example announce(SAY_HEADSMAN, 2, SAY_ENTERS). The same line is not repeated within ten seconds (priority 0: 35) unless the priority is 2 or 3. */
void announce(Line l, int priority = 1, Line then = SAY_NONE);
bool announcing();                       /* he speaks or is about to */

/* ---------------------------------------------------------------- voices of the fighters */
enum Voice {
	V_HIT, V_EFFORT, V_EFFORT_BIG,       /* hurt; a swing; a heavy blow */
	V_DEATH, V_SCREAM, V_CHOKE,          /* dies; loses a limb; cut throat */
	V_BREATH,                            /* out of breath */
	V_LAUGH, V_TAUNT,                    /* any of the taunts */
	V_MERCY, V_PLEASE, V_MY_ARM, V_MY_LEG, V_ARMLESS,   /* "Mercy!" "Please, no!" "Not my arm!" "My leg!" "I am armless!" (only the jester) */
	V_AGONY, V_SOB, V_WEAK, V_LAST,      /* how a maimed man goes on: screams; groans and whimpers; hardly any breath left. And the last breath of one who has bled to death */
	V_COUNT
};
enum Throat { TH_MAN, TH_SKELETON, TH_BRUTE, TH_JESTER, TH_KING, TH_WOMAN, TH_COUNT };      /* TH_WOMAN: screams of her own, the words of the lightest man */
/* pitch .8 deep to 1.25 high, keep it the same for one fighter: it also picks one of several men. who: number of the fighter, so that he
 * has one mouth: a scream cuts off his taunt, a taunt never cuts off a scream; -1 anybody. Without a place (nullptr) it is close by. */
void voice(float pitch, Voice kind, const V3 *place, int who = -1, Throat throat = TH_MAN, float vol = 1);
static inline void voice(float pitch, Voice kind, V3 place, int who = -1, Throat throat = TH_MAN, float vol = 1) { voice(pitch, kind, &place, who, throat, vol); }
void voiceHush(int who);                 /* and now it does not */
bool voiceBusy(int who);                 /* his mouth is making a sound */
void voiceStop(int who, float fade = .02f);   /* and now it is shut: the head is off, he is dead */

/* ---------------------------------------------------------------- settings, 0 to 1; change them at any time, the saving is up to the menu */
struct SoundSet { float all, effects, voices, ambience; bool remote; };
extern SoundSet soundSet;                /* remote: hits also from the speaker in the remote; off, see playRemote */
void playRemote(int pad, Snd s, float vol = 1);   /* nothing at all while soundSet.remote is off */

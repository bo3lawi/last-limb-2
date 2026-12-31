#pragma once
#include "body.h"
/* the people in the arena, their body parts and what they wear, and blood, dust and sparks */
enum { PELVIS, CHEST, HEAD, UARM_L, UARM_R, FARM_L, FARM_R, THIGH_L, THIGH_R, SHIN_L, SHIN_R, HELMET, SHIELD, BONES,
	PLATE = BONES, THING };                          /* only for loose bodies: a piece of armour that came off, anything else that lies about (items.h) */
enum { PEOPLE = 8 };                                 /* so many at once */
enum { OWN_FOE = 0, OWN_PLAYER = 1 };                /* the first two of fighters[]; the owner of a body is a number of that table */
extern const s8 parentOf[BONES];
extern const V3 anchorOf[BONES];                     /* joints of a man of 1.80 m; times Character::size */
/* Armour comes in pieces. The arms and legs have one for each bone, which dents and falls off by itself. */
enum { A_HELM, A_CHEST, A_SHOULDERS, A_ARMS, A_LEGS, ARMORS };
extern const s8 slotOf[BONES];                       /* which place protects this bone, -1 none */
enum { AR_NONE, AR_LEATHER, AR_MAIL, AR_PLATE, AR_GOLD, AR_BONE, ARMOR_SETS };
struct ArmorSet { const char *name; float tough, stop, weight; Col col; };   /* what it takes before it falls off (power of blows), share of a cut it holds back, burden of a full suit */
extern const ArmorSet armorSets[ARMOR_SETS];         /* models: armor/<name>/<bone> */
enum { SET_MAN, SET_SKELETON, SET_BRUTE, SET_WOMAN };
struct Look {
	Col skin, cloth, trousers, boots, trim; bool helmet, shield, plate;
	u8 build = 1, face = 0;                  /* build 0 light, 1 medium, 2 heavy; face (only for the old plain heads) 0 short hair, 1 bald with a long beard, 2 long hair, 3 short hair and beard */
	Col hairC = {84, 52, 36, 255}, metal = {255, 255, 255, 255};
	/* for the models, see docs/V2.md: body/<set>, head/<n>, hair/<n>, beard/<n> (0 none, else n - 1), helm and shield: 0 the usual one, else a number the engine knows */
	enum { NO_SHIELD = 8 };                  /* shieldKind of a player who wants none */
	u8 set = SET_MAN, head = 0, hair = 1, beard = 0, helm = 0, shieldKind = 0, wear = 0;      /* wear: other clothes and armour of the same worth, WEAR_... of dress.h */
	u8 armor[ARMORS] = {};                   /* AR_... in each place; helmet and plate above are the old short way to say helm and chest */
	float size = 1;                          /* 1.3 = a giant */
};
struct Character {
	int owner; int body[BONES]; Q pose[BONES]; V3 wob[BONES], wobv[BONES]; V3 pos; float yaw, size; u8 set;
	V3 elbow[2]; float slide;                /* where the elbows point, in his own directions; where the second hand holds the shaft, see secondHand() */
	V3 was[BONES]; Q wasQ[BONES];            /* where everything lay when he began to get up */
};
extern bool bodyPlain;                       /* set by whoever draws people with models: trimmings of the plain bodies are left out */
void build(Character &c, const Look &k, int owner, float tough);
void dress(Character &c, const Look &k);         /* puts the models on him (engine), called by build */
void meshBodyStain(int b, V3 at, float reach, float k);   /* blood on the models of a body (engine) */
void clearAway(Character &c);                    /* removes what is still attached */
void place(Character &c);                        /* body parts from the joint angles */
void sway(Character &c, float dt);               /* the springy part of the pose */
void wobble(Character &c, int bone, V3 at, V3 vel);
void limb(Character &c, int up, int low, V3 S, V3 H, V3 pole);
/* the same with a wrist: H is the middle of the fist, hold the way the handle runs out of it on the side of the thumb. The forearm turns with the handle, the hand bends as far as a hand
 * can, and the elbow goes where that is easiest, near pole */
void armHold(Character &c, bool left, V3 S, V3 H, V3 hold, V3 pole, float dt);
void armRest(Character &c, bool left, float dt);  /* no handle: the hand straightens */
V3 fistAt(const Character &c, bool left);        /* where the middle of the fist is now, after armHold() or limb() */
static const float WRIST_Y = .885f;
float secondHand(Character &c, V3 S, V3 H, V3 hold, float from, float to, float want, float dt);   /* how far behind the first hand (ahead: minus) the left one reaches the shaft best */
bool has(const Character &c, int bone);          /* still attached, right up to the hips? */
void bodiesMoved(float dt);                      /* once a picture, before the physics */
void detach(Character &c, V3 vel);
void collapse(Character &c, V3 push);
bool sever(Character &c, int id, V3 at, V3 n, V3 vel);
int armorFalls(Character &c, int bone, V3 vel);  /* the piece over this bone comes off as a loose body, -1: none there */
void shatter(Character &c, V3 vel);              /* every joint lets go: skeletons, frozen men */
void tumble(Character &c, V3 push);              /* falls over like a sack but stays himself */
void getUp(Character &c);                        /* takes hold of himself again; from now on settle() leads from lying to the pose */
void settle(Character &c, float k);              /* k 0 as he lay .. 1 as posed */

/* the effects themselves are in fx.h; what is still put into drops and flashes goes there with the next step */
struct Drop { V3 p, v; float life, size; Col c; bool blood; };
struct Splat { V3 p; float r; Col c; V3 v[7]; };
struct Print { V3 p, f; float t; };                 /* a foot in the sand */
struct Flash { V3 p, d; float t, t0, r; };          /* light of a hit; d: along a cut, 0: sparks all round */
extern Drop drops[380]; extern Splat splats[1]; extern Print prints[1]; extern Flash flashes[4];
extern V3 kicked[2];                                /* push for the camera of each player's side, taken by the view */
extern u8 bloodLevel;                               /* settings: 0 none, 1 less, 2 all of it */
void bleed(V3 p, V3 dir, int n, float speed, float spread);
void dust(V3 p, int n, float s);
void sparks(V3 p, int n);
void chips(V3 p, V3 dir, int n, Col c);             /* splinters of wood or bone, ice, glass */
void effectsStep(float dt);
void stain(V3 p, float reach);                      /* what is near p stays red */
void spray(V3 p, V3 n, V3 dir, float force);        /* a fan of blood that leaves in the plane of the cut, the way the blade went */

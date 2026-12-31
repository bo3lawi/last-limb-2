#pragma once
#include "vec.h"
/* Everything that can be cut is a rigid body made of convex solids. */
struct Col { u8 r, g, b, a; };
enum Mat : u8 { M_FLESH, M_STEEL, M_WOOD, M_BONE };
#define FACE_V 12
#define POLY_F 18
struct Face { u8 n, cap; Col col; V3 nrm; V3 v[FACE_V]; };
#define BODY_P 12
/* used 2 = trimmings: drawn and cut like the rest, but they never stop a blade, touch the ground or cast a shadow */
struct Poly { u8 used, nf; Mat mat; u8 piece; V3 mid; float rad; Face f[POLY_F]; };   /* mid, rad: a ball around it, set by bodyFinish, rad 0 = not known; piece 1 = a piece of armour that can come off */
typedef s16 MeshId;             /* as in mesh.h */
enum { MESH_BODY, MESH_ARMOR, MESH_HAIR, MESH_BEARD, MESH_EXTRA, MESH_FACE, MESHES = MESH_FACE + 4 };      /* MESH_FACE: the brows, one mesh for every FACE_ */
enum { MESH_HAND = MESH_EXTRA, MESH_GAUNTLET = MESH_HAIR };      /* the same places on a forearm: the hand, and what it wears */
enum { FACE_CALM, FACE_ANGRY, FACE_SCARED, FACE_HURT };
enum { OWN_LOOSE = -1, OWN_HELD = -2 };   /* held: a limb or a head in somebody's hand */
struct Body {
	bool used, dyn, asleep;
	bool hidden;                /* somebody else draws it (items), the solids are only for blades and the ground */
	u8 bone; s8 owner;          /* owner = living character it belongs to (number in fighters[]), or OWN_... */
	s8 was, item;               /* whose it was, -1 nobody's; its number in items[], -1 */
	int np; s16 poly[BODY_P];
	V3 pos, v, w; Q q;
	V3 org;                     /* where the local origin was in the unposed character */
	V3 lo, hi, ii; float im;
	float tough, dmg, cool, age, still;
	float bleed; V3 bp, bn;     /* open wound: time left, place and direction, local */
	u16 man;                    /* a new one for every fighter: which pieces once were one man, 0 none */
	int gen; u16 serial, from;  /* serial: a new one for every body, so that others notice when a number was given to somebody else. from: serial of what it was cut or broken from, 0 nothing */
	float hold, fade;           /* seconds in which it may not be taken away; 0..1 it is on its way out (sinks, or let it turn to glass) */
	Col juice;                  /* a: 0 it bleeds or splinters as its solids say, else it is a fruit and this is what comes out of it */
	u8 thing;                   /* its number in things.cpp + 1, 0 none; both halves keep it */
	Q bend; V3 wrist;           /* a forearm: how the hand is bent against it, see arm() in people.cpp (all 0: straight), and round which point of the unposed character */
	MeshId mesh[MESHES]; s16 paint;   /* what is seen, for the engine: -1 none. A piece of armour that falls off takes mesh[MESH_ARMOR] along as its MESH_BODY */
};
struct Joint { bool used; s16 a, b; V3 la, lb; };
#define MAXPOLY 760
#define MAXBODY 190
#define MAXJOINT 190
extern Poly polys[MAXPOLY];
extern Body bodies[MAXBODY]; extern int bodyMost;      /* so many loose pieces (about eleven make a man) may lie there before the oldest go: they are most of what has to be drawn in a late wave */
extern Joint joints[MAXJOINT];

int polyNew(Mat m);
/* tapered prism along Y with n sides; radii in X and Z at the bottom and the top */
int polyPrism(Mat m, int n, V3 bottom, float rx0, float rz0, V3 top, float rx1, float rz1, Col side, Col ends, float twist = 0);
int bodyNew();                           /* -1 when everything there is belongs to somebody */
void bodyFree(int b);
void bodyRoom(int nb, int np);           /* makes sure so many bodies and solids are free, takes the oldest loose ones */
void bodyTidy(float dt);                 /* once a frame: old loose pieces fade before it gets tight */
int polyFree();                          /* how many solids are left */
void bodyFinish(int b, float density);   /* centre of mass, size and inertia */
int jointNew(int a, int b, V3 worldAnchor);
/* cuts a body with a local plane; the side holding `keep` stays in b, the other side is returned (-1: nothing cut) */
int bodyCut(int b, V3 p, V3 n, V3 keep);
/* For the engine, empty until it brings its own. Cut: b was cut by the plane p, n (n points to nb, both given in the space of b before
 * the cut, so in the unposed character it lies at p + org). Free: b goes away. */
void meshBodyCut(int b, int nb, V3 p, V3 n);
void meshBodyFree(int b);
/* does the world segment pass through the body? returns the span as 0..1 */
bool bodySegment(const Body &b, V3 p0, V3 p1, float &t0, float &t1, Mat &mat);
void physicsStep(float dt);
static inline V3 toWorld(const Body &b, V3 l) { return b.pos + rot(b.q, l); }
static inline V3 toLocal(const Body &b, V3 w) { return rot(conj(b.q), w - b.pos); }
void onLand(int b, float speed);         /* game callback */
bool bodyFloor(V3 p);                    /* game callback: is there ground here? false over a pit */
bool bodyWalls(Body &b);                 /* game callback: keeps a loose thing inside the arena; false: it is gone (fell into a pit) */

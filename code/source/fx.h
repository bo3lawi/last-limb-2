#pragma once
#include "people.h"
/* Everything small that flies about, and what it leaves behind. The movement is in fx.cpp (no graphics chip, so tools/sim can use it),
 * the drawing in fxdraw.cpp. bleed, dust, sparks and chips of people.h end up here too. */
enum FxKind { P_BLOOD, P_MIST, P_SPARK, P_EMBER, P_DUST, P_SMOKE, P_FIRE, P_SNOW, P_STRAW, P_WOOD, P_BONE, P_STEEL, P_STONE, P_ICE, P_GOLD, P_LEAF,
	P_MOTE,           /* dust that hangs in the light */
	P_FROST, P_POISON, P_HOLY, P_LEECH, P_BOLT,   /* the gifts of blades */
	P_GLOW, P_STAR, P_RING, P_SLASH,   /* one bright moment: glow, star, ring on the ground, line along v */
	P_HAZE, P_FLY, FX_KINDS };         /* low mist, fireflies */
/* n pieces from p, on average with the velocity v, scattered by spread (m/s). size 1 = usual. col: instead of the usual colour */
void fx(int kind, int n, V3 p, V3 v = {0, 0, 0}, float spread = 1, float size = 1, const Col *col = NULL);
/* the same as a stream: n a second, call it every picture. All streams share the dice, so short ones work too */
void fxStream(int kind, float perSecond, float dt, V3 p, V3 v = {0, 0, 0}, float spread = 1, float size = 1, const Col *col = NULL);
void fxFlame(V3 p, float size, float dt);        /* a standing flame, for this picture: torches, a burning man. size: half its width */
void fxBurst(V3 p, float power);                 /* a bomb: fire, smoke, stones, a ring, light, a black mark */
/* Marks that stay: on the ground (n = up) or on a wall. The oldest go first. */
enum FxMark { K_BLOOD, K_POOL, K_SCORCH, K_FOOT, K_DRY, MARKS_KINDS };
void fxMark(int kind, V3 p, V3 n, float r, V3 along = {0, 0, 0}, const Col *col = NULL);
void fxLight(V3 p, float r, V3 col, float t);    /* a light that fades within t seconds */
void fxClear();                                  /* a new arena */
void fxAirAt(V3 eye);
void fxRun(int body, V3 at, float far);          /* blood runs down a body from there, so many metres */
void fxStep(float dt);                           /* effectsStep calls it */
/* what the air of the arena is full of: P_MOTE, P_SNOW, P_EMBER, P_LEAF ..., so many at a time; round the camera */
void fxAir(int kind, int count);
bool fxWall(V3 a, V3 b, V3 &at, V3 &n);          /* does the way from a to b meet a wall of the arena? (arena.cpp; nothing in tools/sim) */
void juice(V3 p, V3 n, V3 dir, float force, Col c, int drops = 30);   /* what bursts out of a fruit in the plane of the cut; it stays on the ground */
void splat(V3 p, float r, V3 v = {0, 0, 0});     /* a drop of blood lands */

struct Bit { V3 p, v; float life, all, size, turn, spin; Col c; u8 kind, cell; };
struct Mark { V3 p, x, y; Col c; float t; u8 cell; float grow; };   /* grow: 0..1, a pool spreads until it is there */
struct Flame { V3 p; float size, seed; };
struct Shine { V3 p, col; float r, t, all; };
struct BitKind { u8 cell, cells, draw; float life, size, grow, fall, drag, spin; Col a, b; };
enum { BIT_SOFT, BIT_ADD, BIT_LONG, BIT_LONGADD, BIT_FLAT };             /* how it is drawn: lit by the arena, light, both stretched along its way, a ring on the ground */
extern const BitKind bitKinds[FX_KINDS];
enum { BITS = 900, MARKS = 260, FLAMES = 40, SHINES = 12 };
extern Bit bits[BITS]; extern Mark marks[MARKS]; extern Flame flames[FLAMES]; extern int flameN; extern Shine shines[SHINES]; extern float fxClock;
void fxShadeMarks();                             /* fxdraw.cpp: marks on the ground, after the arena and before the people would be best */
void fxDraw();                                   /* all the rest, after sceneDraw */
/* A band behind a blade: n points, the newest first; a: near the hand, b: the tip, s 0..1 how strong */
struct Edge { V3 a, b; float s; };
void ribbon(const Edge *e, int n, int fx);       /* fx: FX_... of weapons.h, -1 white steel, -2 red */

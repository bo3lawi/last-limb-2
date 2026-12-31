#pragma once
#include "gfx.h"
/* Everything solid that is seen: models made in Blender, drawn by the graphics chip, and cut by planes like the bodies they belong to.
 * Models from the pack are never changed; copies and cut pieces are made at run time and have to be freed. */
struct Corner { V3 p; s8 n[3]; u8 pad; u8 c[4]; s16 u, v; };                 /* 24 bytes, see tools/assets/ll.py. c[3] of solid materials: 255 clean .. 0 full of blood */
/* MeshId (body.h): -1 = none, 0 is never given out either */
enum { T_SKIN, T_CLOTH, T_TRIM, T_HAIR, T_METAL, TINTS };
struct Paint { Col tint[TINTS]; float blood, flash, burn, ghost; Col edge = {0, 0, 0, 0}; };   /* blood 0..1 stains, flash: white when hit, burn: glowing edges, ghost: 0 solid .. 1 gone,
                                                                             edge: light of this colour on the edges, a: how strong */
extern const Paint PLAIN;
void meshInit();
MeshId meshFind(const char *name);                                        /* from the pack; complains once in the log and gives -1 if missing */
MeshId meshCopy(MeshId m, V3 origin, V3 scale);                          /* p -> (p - origin) * scale, a new one that has to be freed */
MeshId meshJoin(const MeshId *m, int n);                                  /* several into one new one */
MeshId meshSolid(const Poly *const *p, int n, V3 origin);                  /* made of the solids of body.cpp, moved by origin */
/* for things that change their shape while they are looked at (captive.cpp): a model of one material from corners and triangles, its corners to change, and a word when that is done */
MeshId meshMake(const char *material, const Corner *v, int nv, const u16 *i, int ni);
Corner *meshCorners(MeshId m, int &nv);                                   /* only of models of one's own; NULL */
void meshTouched(MeshId m);
void meshFree(MeshId m);                                                  /* harmless for models of the pack and for -1 */
void meshDrop(const char *start);                                         /* forgets models of the pack whose names begin so, and their pictures (between two pictures) */
extern bool meshHard;                            /* mesh.cpp, makeRoom */
/* Cuts with the plane through p with direction n (model space). front gets the side n points to, back the other; either may be -1 when nothing is there.
 * Both are new. Closed solids get a lid: flesh with bone in it, or the plain inside of steel, wood, straw. bone: where the bone is and how thick, r 0 = none. */
struct Bone { V3 p; float r; };
void meshCut(MeshId m, V3 p, V3 n, Bone bone, MeshId &front, MeshId &back);
void meshBounds(MeshId m, V3 &lo, V3 &hi);
void meshEach(MeshId m, void (*f)(V3 a, V3 b, V3 c, void *user), void *user);   /* all its triangles, but not those of shafts of light and mist */
void meshStain(MeshId &m, V3 p, float r, float k);                        /* blood round a point (model space), stays; a model of the pack becomes a copy first */
/* Drawing. Between sceneBegin and sceneEnd everything given to meshDraw also throws a shadow, unless told otherwise. */
enum { MD_NOSHADOW = 1, MD_ONLYSHADOW = 2, MD_NOFOG = 4,
	MD_NOT0 = 8, MD_NOT1 = 16,                                            /* not seen in the picture of side 0 / 1 (its own head in first person), but throws a shadow */
	MD_BAKED = 32,                                                        /* its light is in the colours: walls and floors; does not throw a shadow */
	MD_STILL = 64,                                                        /* throws a shadow, but the shadow picture is not made larger for it: furniture */
	MD_SKY = 128,                                                         /* behind everything else, before anything else is drawn */
	MD_FLOOR = 512,                                                       /* the floor: polished or wet ones show what stands on them, see sceneMirror */
	MD_CHEAP = 256 };                                                     /* far and small: light, tint and picture only */
void meshDraw(MeshId m, const Xf &x, const Paint &c = PLAIN, int flags = 0);
void meshDrawScaled(MeshId m, const Xf &x, V3 scale, const Paint &c = PLAIN, int flags = 0);
/* The scene. In this order, once a picture, before anything else is drawn:
 *   sceneBegin(); arenaDraw(); meshDraw(...) for everything else; sceneShadows();
 *   for each part of the screen: gfxView, gfxCamera, sceneDraw(side), [particles]; then sceneEnd().
 * Outside of a scene meshDraw draws at once, without shadows: menus. */
void sceneBegin();
void sceneShadows();
void sceneEase(int n);                                                                /* 1: people are not mirrored, the coarse models begin nearer; 2: nothing is mirrored (speed.cpp) */
void sceneMirror(float k, float rug = 0);                                              /* how much the floor (MD_FLOOR, flat, at height 0) mirrors: 0 not at all .. 1; rug: half the width of a carpet along z that does not */
void sceneDraw(int side);
void sceneEnd();
void sceneLightmap(GXTexObj *t);                                          /* for MD_BAKED models with a second pair of picture coordinates; NULL none */
/* From inside of sceneDraw, after everything solid: the chip is ready for quads of GX_VTXFMT1 (place, colour, picture) that lie on the ground and
 * take part in its shadow. fxShadeMarks of fxdraw.cpp is what is drawn there. */
void sceneMarks(GXTexObj *t);
/* A light for this picture only: sparks, fire, a glowing blade. The strongest four count. col 0..1 and above, r: how far it reaches */
void lightAdd(V3 p, float r, V3 col, bool people = false);              /* people: walls and ground have it already */
void lightsClear();
extern V3 lightRim;                                                       /* light on the edges of people, so that they stand out */
extern V3 shadowCol;                                                      /* what is left of the baked light in a shadow */
void meshStats(int &used, int &own, int &tris);

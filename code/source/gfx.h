#pragma once
#include <gccore.h>
#include "body.h"
#include "prof.h"
extern int scrW, scrH; extern bool wide;
void gfxInit();
inline bool picSkip = false;                    /* test pictures: nothing is drawn right now */
inline int picMark = 0;                         /* the same: what has happened last. With -DLL_FROM=n the pictures count from the first time it is n: 1 kill camera, 2 replay, 3 entry of a boss, 4 finisher, 5 end of a player, 6 winner */
void gfxBegin(Col clear);
void gfxEnd();
u32 gfxPictures();             /* how many times the television was refreshed since the start */
void gfxView(int i, int n);                    /* draw into part i of n, side by side */
extern float halfW;                             /* 2D: x runs from 320 - halfW to 320 + halfW */
void gfxCamera(V3 eye, V3 at, float fov);     /* 3D from here on */
void gfxCameraUp(V3 eye, V3 at, V3 up, float fov);
void gfxFog(float n, float f, Col c, bool keep = true);   /* keep: gfxFogAgain brings this one back */
enum Blend { B_NONE, B_ALPHA, B_ADD };
void gfxBlend(Blend b, bool zwrite, bool ztest = true);
void gfxPlain();                                /* corners with a place and a colour, no pictures: what quad, tri, box ... need */
void gfxFogBlack(bool on);                                                 /* for light: it gets weaker in the fog */
void gfxFogAgain();                             /* the fog that gfxFog was told last */
void gfxClearColour();                          /* copies clear the picture to what gfxBegin was given */
void gfxAgain();                                /* the usual copy filter after something was drawn into a texture; view, camera and blending have to be set anew */
void gfx2D();                                  /* 640x480 units, sides extend on wide screens */
extern V3 lightDir, camPos, camRight, camUp;
Col shade(Col c, V3 n);
extern V3 lightSun, lightSky, lightLow;        /* colour of the sun, of what comes from above and of what is everywhere; set by the arena */
struct Xf { Q q; V3 p; };
void drawPoly(const Poly &p, const Xf &x);
void drawPolyShadow(const Poly &p, const Xf &x);
/* shadows are first marked in the depth buffer and then darkened once, so overlaps stay even */
void shadowBegin();
void shadowEnd();
void tri(V3 a, V3 b, V3 c, Col k);
void quad(V3 a, V3 b, V3 c, V3 d, Col k);
void quad4(V3 a, Col ka, V3 b, Col kb, V3 c, Col kc, V3 d, Col kd);
void box(const Xf &x, V3 lo, V3 hi, Col c);
bool inView(V3 p, float r);                    /* could a ball there be seen by the camera? always true in 2D */
void drawSplat(V3 p, float r, float turn, Col c);   /* a ragged spot lying on the ground */
void drawDrop(V3 p, float r, Col c);           /* six corners, turned to the camera */
void billboard(V3 p, float r, Col c);
void rect(float x, float y, float w, float h, Col c);
enum Font { F_TEXT, F_TITLE };
float textW(Font f, float size, const char *s);
void text(Font f, float x, float y, float size, Col c, int align, const char *fmt, ...); /* align -1 left, 0 centre, 1 right */

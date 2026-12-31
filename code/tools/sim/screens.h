/* Everything that draws, sounds or belongs to menus, empty: for programs of tools/sim that play whole modes. Once per program, after the headers of source/. */
#pragma once
#include "../../source/fx.h"
#include "../../source/dress.h"
#include "../../source/mesh.h"
#include "../../source/mode.h"
#include "../../source/profile.h"
#include "../../source/ui.h"
#include "../../source/world.h"
#include "../../source/input.h"
#include "../../source/sound.h"
#include <stdlib.h>
bool simTalk = getenv("T"); Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {} float textW(Font, float, const char *) { return 50; }
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {} void drawDrop(V3, float, Col) {} void billboard(V3, float, Col) {}
V3 lightDir, camPos, camRight = {1, 0, 0}, camUp = {0, 1, 0}; bool inView(V3, float) { return true; } void gfxView(int, int) {} void gfx2D() {} void gfxBlend(Blend, bool, bool) {} void gfxPlain() {}
void uiPic(const char *, const char *, float, float, float, float, Col, bool) {} void uiPicMid(const char *, const char *, float, float, float, float, Col) {} void uiNine(const char *, float, float, float, float, float, Col, bool) {} void uiGlow(float, float, float, float, Col) {}
void uiButton(float, float, float, bool, const char *, const char *, bool, const char *) {} void uiKeys(const char *, float) {} void uiWrap(Font, float, float, float, float, Col, int, const char *, float) {} float uiLeft() { return 0; } float uiRight() { return 640; } void uiBar(const char *, float, float, float, float, float, bool, float, u8) {} void uiWeapon(int, float, float, float, Col) {}
void menuMove(int &, int, const Nav &) {} void menuShade(float, float, u8) {} void menuStage(float) {}
MeshId meshFind(const char *) { return 1; } MeshId meshCopy(MeshId, V3, V3) { return 1; } void meshDraw(MeshId, const Xf &, const Paint &, int) {} void meshDrawScaled(MeshId, const Xf &, V3, const Paint &, int) {} const Paint PLAIN = {}; void lightAdd(V3, float, V3, bool) {}
MeshId meshJoin(const MeshId *, int) { return 1; } bool dressWeapon(int, const Xf &, float, int) { return true; } void gfxFog(float, float, Col, bool) {}
Lead lead[2]; bool worldPoint(int, V3, float &, float &) { return false; } Profile profile; void profileSave() {} const Mode *mode;
void modeStart(const Mode &m, int a, int b) { mode = &m; m.start(a, b); } void modeArena(const char *) {}
/* sound and other things that say nothing in a program without pictures */
void announce(Line, int, Line) {} void soundStop() {} void playAt(Snd, V3, float, float) {} void loopAt(int, Snd, V3, float, float) {} void voice(float, Voice, const V3 *, int, Throat, float) {}
bool uiHas(const char *, const char *) { return true; }
void goldAdd(int) {}
void hudShouts(int) {}

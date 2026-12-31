/* What a program without pictures, sounds and remotes answers when a mode asks for them; include once in the simulation of a whole mode. modeArena reads the ground of the arena */
#include "noinfo.h"
#include "../../source/arena.h"
#include "../../source/camera.h"
#include "../../source/hud.h"
#include "../../source/intro.h"
#include "../../source/mesh.h"
#include "../../source/place.h"
#include "../../source/sound.h"
#include "../../source/stage.h"
#include "../../source/style.h"
#include "../../source/ui.h"
#include "../../source/world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
bool simTalk; extern int autoKind; extern float autoSkill; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {}
void play(Snd, float, float) {} void playAt(Snd, V3, float, float) {} void loopAt(int, Snd, V3, float, float) {} void announce(Line, int, Line) {} bool announcing() { return false; } void voice(float, Voice, const V3 *, int, Throat, float) {} void crowdLevel(float) {} void soundSlow(float) {} void ambience(const char *) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {} float textW(Font, float, const char *) { return 0; } void gfx2D() {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } Lead lead[2]; Scene scene; Arena arena;
bool saveGameLoad(void *, u32, u32) { return false; } bool saveGameStore(const void *, u32, u32) { return true; }
void introWish(const char *, const char *) {} void introNone() {} bool showing() { return false; } void hudBanner(const char *, const char *, Col, float) {} void hudGain(int, int, int, V3) {} void hudInfo(int, const char *, const char *) {}
MeshId meshFind(const char *) { return -1; } const Paint PLAIN = {}; void meshDrawScaled(MeshId, const Xf &, V3, const Paint &, int) {} const char *weaponPicture(int) { return ""; }
void stageView(const char *, float, V3 &, V3 &, float &) {} void stageFace(const Portrait &, float, float, float, bool) {} V3 stageSpot(V3, V3, float, float, float *) { return v3(0, 0, 0); } void stageCast(int, const Look &, const Kit &, V3, float, int) {} void stageTurn(int, float) {} void stageDraw(float, V3, V3, float) {}
void uiPic(const char *, const char *, float, float, float, float, Col, bool) {} void uiPicMid(const char *, const char *, float, float, float, float, Col) {} void uiNine(const char *, float, float, float, float, float, Col, bool) {} void uiGlow(float, float, float, float, Col) {} void uiKeys(const char *, float) {} void uiCrest(float, float, float, int, Col) {} void uiWrap(Font, float, float, float, float, Col, int, const char *, float) {} void uiWeapon(int, float, float, float, Col) {} float uiLeft() { return 0; } float uiRight() { return 640; }
void menuMove(int &, int, const Nav &) {} void menuShade(float, float, u8) {} void stagePose(int, int) {} void stageOff(int) {} void menuFoot(const char *) {}
/* the ground of an arena without its pictures */
void modeArena(const char *name) {
	if (!name) return; char f[80]; snprintf(f, sizeof f, "assets/out/arena/%s.txt", name); FILE *h = fopen(f, "r"); if (!h) { printf("no arena %s\n", name); exit(1); }
	memset(&ground, 0, sizeof ground); hazardN = 0; arena.rooms = arena.doors = 0; snprintf(arena.name, sizeof arena.name, "%s", name); ground.margin = .6f; char line[200]; const float D = M_PI / 180;
	while (fgets(line, sizeof line, h)) {
		char k[20] = "", w[20] = ""; float v[8] = {}; sscanf(line, "%19s", k); int n = sscanf(line, "%*s %f %f %f %f %f %f", v, v + 1, v + 2, v + 3, v + 4, v + 5); char *rest = line + strlen(k); sscanf(rest, "%19s", w); float q[8] = {}; int m = sscanf(rest, "%*s %f %f %f %f %f", q, q + 1, q + 2, q + 3, q + 4);
		if (!strcmp(k, "bound") && ground.bounds < 28) { bool c = !strcmp(w, "circle"); ground.bound[ground.bounds++] = {c, q[0], q[1], q[2], q[2], q[3]}; }
		if (!strcmp(k, "room")) arena.room[arena.rooms++] = {v[0], v[1], v[2], v[3]};
		if (!strcmp(k, "door")) arena.door[arena.doors++] = {v3(v[0], 0, v[1]), v[2] * D, v[3]};
		if (!strcmp(k, "wall") && ground.walls < 48) ground.wall[ground.walls++] = {v[0], v[1], v[2], v[3], n > 4 ? v[4] : 2};
		if (!strcmp(k, "block") && ground.blocks < 80) ground.block[ground.blocks++] = {v[0], v[1], v[2], n > 3 ? v[3] : 3};
		if (!strcmp(k, "spawn") && ground.spawns < 24) ground.spawn[ground.spawns++] = {!strcmp(w, "enemy"), q[0], q[1], q[2] * D + (float)M_PI};
		if (!strcmp(k, "gate") && ground.gates < 20) ground.gate[ground.gates++] = {v3(v[0], v[1], v[2]), v[3] * D + (float)M_PI};
		if (!strcmp(k, "hazard") && hazardN < 12) { int kind = !strcmp(w, "spikes") ? HZ_SPIKES : !strcmp(w, "fire") ? HZ_FIRE : !strcmp(w, "pit") ? HZ_PIT : HZ_BLADE; float hx = q[2] * .5f; hazards[hazardN] = {(u8)kind, v3(q[0], 0, q[1]), hx, m > 3 ? q[3] * .5f : hx, q[4] * D, hazardN * 1.7f}; hazardN++; }
	}
	fclose(h); placeReady();
}

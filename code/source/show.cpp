/* Test pictures of the engine without rules (tools/rig/show.sh): -DLL_SHOW=1 people, 2 arenas, 3 a melee, 4 speed, 5 states and gifts of blades, 6 every enemy and boss. */
#ifdef LL_SHOW
#include "arena.h"
#include "assets.h"
#include "bosses.h"
#include "dress.h"
#include "fight.h"
#include "fxdraw.h"
#include "mind.h"
#include "post.h"
#include "weapons.h"
#include "world.h"
#include <initializer_list>
#include <ogc/lwp_watchdog.h>
#include <stdio.h>
#include <string.h>
#ifndef LL_FROM
#define LL_FROM 0   /* 2: begins with the third arena */
#endif
struct Actor { Character c; int weapon, shield; Xf w, s; bool on; };
static Actor cast[PEOPLE]; static float clock_;
static Look person(int i) {
	static const Col skin[4] = {{236, 184, 146, 255}, {198, 140, 102, 255}, {146, 96, 70, 255}, {244, 200, 168, 255}}, cloth[8] = {{96, 122, 62, 255}, {58, 92, 140, 255}, {166, 46, 44, 255}, {120, 74, 132, 255}, {74, 120, 122, 255}, {52, 46, 60, 255}, {196, 142, 52, 255}, {200, 190, 170, 255}};
	static const Col trim[4] = {{222, 202, 168, 255}, {176, 44, 48, 255}, {214, 164, 72, 255}, {70, 72, 86, 255}}, hair[4] = {{84, 52, 36, 255}, {176, 122, 62, 255}, {52, 40, 40, 255}, {150, 74, 38, 255}};
	Look k = {skin[i % 4], cloth[i % 8], {112, 92, 78, 255}, {78, 52, 42, 255}, trim[(i * 3 + 1) % 4], false, false, false}; k.hairC = hair[(i + 1) % 4]; k.head = i % 8; k.hair = i % 7; k.beard = i % 3 == 1 ? i % 4 + 1 : 0; k.build = i % 3; return k;
}
/* stands there with the weapon raised to a guard */
static void stand(int i, V3 p, float yaw, int weapon, float turn, float lift, int shield) {
	Actor &a = cast[i]; a.on = true; a.weapon = weapon; a.shield = shield; Character &c = a.c; c.pos = p; c.yaw = yaw; Q Y = rotY(yaw); float s = c.size;
	c.pose[CHEST] = rotY(.35f * turn) * rotX(-.05f); c.pose[THIGH_L] = rotX(.28f); c.pose[THIGH_R] = rotX(-.22f); c.pose[SHIN_L] = rotX(-.35f); c.pose[SHIN_R] = rotX(-.25f); c.pos.y = -.04f; place(c);
	V3 f = rot(Y, v3(0, 0, 1)), l = rot(Y, v3(1, 0, 0)), top = p + v3(0, 1.41f * s, 0); a.w.p = top + l * ((-.30f + .25f * turn) * s) + f * (.36f * s) + v3(0, (-.30f + .25f * lift) * s, 0);
	a.w.q = Y * rotY(M_PI) * rotY(turn * .9f) * rotX(.75f + .5f * lift); limb(c, UARM_R, FARM_R, top - l * (.215f * s), a.w.p, v3(0, -1, 0) - l * .5f - f * .3f);
	a.s = {Y * rotY(M_PI) * rotY(-.35f), top + l * (.24f * s) + f * (.40f * s) - v3(0, .32f * s, 0)}; limb(c, UARM_L, FARM_L, top + l * (.215f * s), a.s.p, v3(0, -1, 0) + l * .5f - f * .3f);
}
static void clear_() { for (int i = 0; i < MAXBODY; i++) if (bodies[i].used) bodyFree(i); for (auto &a : cast) a.on = false; fxClear(); }
static void picture(V3 eye, V3 at, float fov, float dt) {
	gfxBegin(FOG_COL); profMark(P_DRAW); flameN = 0; sceneBegin(); lightsClear(); fxLights(); arenaDraw(clock_, .4f); dressDraw(-1, -1);
	for (auto &a : cast) if (a.on) { int p = a.c.body[CHEST] >= 0 ? bodies[a.c.body[CHEST]].paint : 0; if (a.weapon >= 0) { dressWeapon(a.weapon, a.w, .15f, weapons[a.weapon].fx); if (a.weapon == W_FLAIL) drawChain(a.w.p + rot(a.w.q, v3(0, 0, -CHAIN_AT)), a.w.p + rot(a.w.q, v3(0, 0, -.62f)) + v3(0, -.2f, 0), 0); } if (a.shield) dressShield(a.shield, a.s, .27f, outfit(p).paint); }
	arenaStep(dt, .4f); sceneShadows(); gfxCamera(eye, at, fov); gfxFog(fogNear, fogFar, FOG_COL); sceneDraw(1); fxDraw();
	for (auto &a : cast) if (a.on && a.weapon >= 0 && clock_ > 0) { Edge e[24]; int n = 0; if (&a - cast > 1) continue; for (int k = 0; k < 24; k++) { Q q = rotY(k * .11f) * a.w.q; V3 d = rot(q, v3(0, 0, -1)); e[n++] = {a.w.p + d * .4f, a.w.p + d * weapons[a.weapon].z1, 1}; } ribbon(e, n, a.weapon == W_TORCH ? 1 : &a == cast ? 0 : -1); }
	sceneEnd(); postDraw(1); gfxEnd(); fxAirAt(eye);
}
/* lets time go on for so many pictures, then stands still until the picture is taken */
static void shot(const char *name, V3 eye, V3 at, float fov, int frames = 30) {
	for (int i = 0; i < frames; i++) { clock_ += 1 / 60.f; if (i >= frames - 2) picture(eye, at, fov, 1 / 60.f); else { flameN = 0; arenaStep(1 / 60.f, .4f); } physicsStep(1 / 60.f); effectsStep(1 / 60.f); }
	for (int i = 0; i < 16; i++) { if (i == 3) SYS_Report("LL shot %s\n", name); picture(eye, at, fov, 0); }     /* the script stops the emulator and takes the picture */
}
static void people_() {
	static const int arms[8] = {W_SWORD, W_AXE, W_MACE, W_SPEAR, W_GREAT, W_FLAIL, W_SCIMITAR, W_HALBERD};
	static const u8 suit[8] = {AR_LEATHER, AR_MAIL, AR_PLATE, AR_GOLD, AR_PLATE, AR_LEATHER, 0, 0}, wear[8] = {0, 0, 0, 0, WEAR_DARK, WEAR_GLADIATOR, WEAR_RAGS, WEAR_GAMBESON};
	for (int row = 0; row < 3; row++) {
		clear_();
		for (int i = 0; i < 8; i++) {
			Look k = person(i + row * 3); if (row) k.build = 1;
			if (row == 1) { for (int a : {A_CHEST, A_ARMS, A_LEGS, A_SHOULDERS, A_HELM}) k.armor[a] = suit[i]; k.wear = wear[i]; k.helm = i + 1; if (i > 5) k.armor[A_HELM] = AR_LEATHER; }
			if (row == 2) { k.helm = i + 9; if (i < 6) { k.helmet = true; k.armor[A_HELM] = AR_MAIL; } if (i == 3) k.set = SET_WOMAN; if (i == 6) k.set = SET_BRUTE, k.size = 1.34f; if (i == 7) k.set = SET_SKELETON; }
			build(cast[i].c, k, i, 1); stand(i, v3(-3.15f + i * .9f, 0, 0), .15f * (3.5f - i) * .3f, arms[i], i & 1 ? .4f : -.3f, i % 3 * .3f, i % 4 == 0 || row == 1 ? 1 + i % 7 : 0);
		}
		char n[24]; const char *names[3] = {"people", "suits", "helms"}; if (!row) shot("people_all", v3(0, 1.7f, 5.4f), v3(0, .95f, 0), 40);
		snprintf(n, sizeof n, "%s_left", names[row]); shot(n, v3(-2.0f, 1.55f, 2.6f), v3(-1.9f, 1.05f, 0), 44); snprintf(n, sizeof n, "%s_right", names[row]); shot(n, v3(1.8f, 1.55f, 2.6f), v3(1.7f, 1.05f, 0), 44);
		if (!row) shot("people_face", v3(-2.0f, 1.62f, 1.05f), v3(-2.2f, 1.52f, 0), 36);
	}
}
static void melee() {
	static const int arms[8] = {W_SWORD, W_AXE, W_TORCH, W_SPEAR, W_GREAT, W_FLAIL, W_SCIMITAR, W_HALBERD}; static const V3 at[6] = {{0, 0, 1.6f}, {.3f, 0, -.7f}, {-1.7f, 0, -1.2f}, {2, 0, -1.4f}, {-3.2f, 0, .2f}, {3.4f, 0, .6f}};
	for (int i = 0; i < 6; i++) { build(cast[i].c, person(i + 1), i, 1); float yaw = i ? atan2f(at[0].x - at[i].x, at[0].z - at[i].z) : M_PI; stand(i, at[i], yaw, arms[i], i & 1 ? .5f : -.5f, .3f, i == 0 ? SHIELD_ROUND : i == 3 ? SHIELD_KITE : 0); }
	/* the second one loses his arm and head */
	V3 d = {.8f, .1f, .3f}; sever(cast[1].c, cast[1].c.body[UARM_R], cast[1].c.pos + v3(.2f, 1.3f, 0), norm(v3(.3f, 1, 0)), d * 7); sever(cast[1].c, cast[1].c.body[HEAD], cast[1].c.pos + v3(0, 1.5f, 0), norm(v3(.2f, 1, .1f)), d * 7); cast[1].weapon = -1;
	sparks(v3(-1.0f, 1.3f, .2f), 14); shot("melee_cut", v3(1.12f, 2.05f, 3.6f), v3(.1f, 1.05f, -.6f), 50, 9);
	collapse(cast[1].c, v3(0, 0, -1)); V3 c = cast[2].c.pos + v3(0, 1.2f, 0); sever(cast[2].c, cast[2].c.body[CHEST], c, norm(v3(.5f, 1, 0)), v3(3, 1, 0)); collapse(cast[2].c, v3(-.5f, 0, -1)); cast[2].weapon = -1;
	shot("melee_after", v3(1.12f, 2.05f, 3.6f), v3(.1f, 1.05f, -.6f), 50, 22); shot("melee_down", v3(-.9f, 1.3f, .9f), v3(-1.1f, .1f, -1.4f), 50, 90);
	fxBurst(v3(1.2f, 0, -2.4f), 1); shot("melee_boom", v3(1.12f, 2.05f, 3.6f), v3(.1f, 1.05f, -.6f), 50, 8); shot("melee_eyes", v3(0, 1.64f, 1.5f), v3(0, 1.2f, -.6f), 62, 60);
}
/* states and the gifts of blades: burning, frozen, poisoned, dazed; each swings another blade */
static void gifts() {
	static const u8 gift[6] = {FX_FIRE, FX_FROST, FX_POISON, FX_THUNDER, FX_HOLY, FX_LEECH}; static const s8 state[6] = {ST_BURN, ST_SLOW, ST_POISON, ST_STUN, -1, -1};
	for (int i = 0; i < 6; i++) {
		build(cast[i].c, person(i + 1), i, 1); stand(i, v3(-3.1f + i * 1.24f, 0, 0), 0, W_SWORD, 0, .2f, 0); Fighter &f = fighters[i]; Weapon const &w = weapons[W_SWORD]; (void)w;
		f.id = i; f.c = cast[i].c; f.state = ALIVE; f.weapon = W_SWORD; f.armed = true; f.kit.fx = gift[i]; f.pos = f.c.pos; f.hand = cast[i].w.p; f.blood = 1; f.pad = -1; for (auto &q : f.status) q = 0; if (state[i] >= 0) f.status[state[i]] = 99; trailN[i] = 0;
	}
	for (int n = 0; n < 200; n++) {
		game.clock += 1 / 60.f; float turn = -1.5f + 3 * clampf((n % 60) / 16.f, 0, 1);
		for (int i = 0; i < 6; i++) { Fighter &f = fighters[i]; f.q = rotY(M_PI) * rotY(-turn) * rotX(.75f - .5f * clampf((n % 60) / 16.f, 0, 1)); V3 d = rot(f.q, v3(0, 0, -1)); trails[i][trailN[i]++ % 40] = {f.hand + d * .3f, f.hand + d * .97f, n % 60 < 20 ? 1.f : 0.f}; }
		physicsStep(1 / 60.f); effectsStep(1 / 60.f);
		static const V3 eye[3] = {{0, 1.9f, 4.6f}, {-2.1f, 1.7f, 2.4f}, {1.9f, 1.7f, 2.4f}}; int k = n == 129 ? 0 : n == 131 ? 1 : n == 190 ? 2 : -1;
		if (k < 0) { if (n % 4 == 0) { gfxBegin(FOG_COL); worldShow(eye[0], v3(0, 1, 0), 50); gfxEnd(); } continue; }
		static const char *const name[3] = {"gifts_all", "gifts_left", "gifts_right"}; for (int q = 0; q < 16; q++) { if (q == 3) SYS_Report("LL shot %s\n", name[k]); gfxBegin(FOG_COL); worldShow(eye[k], v3(eye[k].x, 1.05f, 0), 50); gfxEnd(); }
	}
}
/* all enemies of foes.cpp and bosses.cpp as they are dressed for a fight, seven in a row */
static void foes_() {
	const int all = FOES + 7; static const Foe *who[FOES + 7]; int n = 0; for (int i = 0; i < FOES; i++) who[n++] = &foes[i]; for (auto &b : bosses) for (int k = 0; k < b.foes; k++) who[n++] = b.foe[k];
	for (int row = LL_FROM; row * 7 < all; row++) {
		clear_(); for (int i = 0; i < 7 && row * 7 + i < n; i++) {
			const Foe &f = *who[row * 7 + i]; Look l = foeLook(f); l.build = f.kit.build; memcpy(l.armor, f.kit.armor, sizeof l.armor); if (f.kit.helmet && !l.armor[A_HELM]) l.armor[A_HELM] = AR_PLATE; if (f.kit.plate && !l.armor[A_CHEST]) l.armor[A_CHEST] = AR_PLATE; l.helmet = l.armor[A_HELM]; l.plate = l.armor[A_CHEST] >= AR_PLATE; l.shield = f.kit.shield;
			build(cast[i].c, l, i, 1); stand(i, v3(-3.3f + i * 1.1f, 0, 0), .05f * (3 - i), f.kit.weapon, i & 1 ? .3f : -.2f, .2f, f.kit.shield ? 1 + (l.shieldKind ? l.shieldKind : 0) : 0); SYS_Report("LL %d %s\n", row * 7 + i, f.name);
		}
		char t[24]; snprintf(t, sizeof t, "foes%d", row); shot(t, v3(0, 1.75f, 5.6f), v3(0, 1.0f, 0), 40);
	}
}
void showRun(int what) {
	int i = 0; const char *names[16]; int n = 0; static char keep[16][24]; while (const char *a = arenaNext(i)) if (n < 16) { strcpy(keep[n], a); names[n] = keep[n]; n++; }
	if (what == 1) people_(); else if (what == 6) foes_(); else if (what == 5) gifts(); else if (what == 3) melee();
	else if (what == 2) for (int k = LL_FROM; k < n; k++) { clear_(); if (!arenaLoad(names[k])) continue; build(cast[0].c, person(1), 0, 1); stand(0, v3(0, 0, 0), M_PI, W_SWORD, .3f, .2f, 0); build(cast[1].c, person(4), 1, 1); stand(1, v3(.4f, 0, -2.4f), 0, W_AXE, .3f, .2f, 0);
		char s[40]; for (int q = 0; q < arena.views; q++) { sprintf(s, "%s_%s", names[k], arena.view[q].name); shot(s, arena.view[q].eye, arena.view[q].at, arena.view[q].fov); } sprintf(s, "%s_third", names[k]); shot(s, v3(1.12f, 2.08f, 1.7f), v3(.22f, 1.02f, -1.25f), 50); }
	else { melee(); u64 t = gettime(); while (ticks_to_millisecs(gettime() - t) < 20000) { clock_ += 1 / 60.f; picture(v3(1.12f, 2.05f, 3.6f), v3(.1f, 1.05f, -.6f), 50, 1 / 60.f); effectsStep(1 / 60.f); } }
	SYS_Report("LL shows done\n"); for (;;) VIDEO_WaitVSync();
}
#endif

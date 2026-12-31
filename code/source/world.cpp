/* Drawing the fight: collects everybody and everything for the scene, places the cameras, and lays effects and the finish on top. */
#include "alive.h"
#include "world.h"
#include "audio.h"
#include "camera.h"
#include "arena.h"
#include "dress.h"
#include "fight.h"
#include "fxdraw.h"
#include "input.h"
#include "post.h"
#include <initializer_list>
#include "intro.h"
#include "items.h"
#include "kin.h"
#include "mind.h"
#include "mode.h"
#include "react.h"
#include "rules.h"
#include "replay.h"
#include "sound.h"
#include "tour.h"
static const int PEOPLE_N = MAXF; static Fighter &who(int i) { return fighters[i]; }
static bool parts() { return game.split; }

/* a soft round light: strong in the middle, nothing at the rim */
void glow(V3 p, V3 x, V3 y, float r, Col c, u8 rim) {
	static const float ring[13][2] = {{0, 1}, {.5f, .866f}, {.866f, .5f}, {1, 0}, {.866f, -.5f}, {.5f, -.866f}, {0, -1}, {-.5f, -.866f}, {-.866f, -.5f}, {-1, 0}, {-.866f, .5f}, {-.5f, .866f}, {0, 1}};
	GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, 14); GX_Position3f32(p.x, p.y, p.z); GX_Color4u8(c.r, c.g, c.b, c.a);
	for (auto &k : ring) { V3 v = p + x * (k[0] * r) + y * (k[1] * r); GX_Position3f32(v.x, v.y, v.z); GX_Color4u8(c.r, c.g, c.b, rim); }
	GX_End();
}
void glow(V3 p, float r, Col c) { glow(p, camRight, camUp, r, c, 0); }

/* ------------------------------------------------------------------ who is seen */
static int fxOf(const Fighter &f) { return f.mods.fx ? f.mods.fx : f.kit.fx ? f.kit.fx : weapons[f.weapon].fx; }
static void hands(Fighter &f) { /* what he holds */
	if (f.state == DOWN) return;
	int gift = fxOf(f); const Q q = gripOf(f, f.q);
	if (f.armed && !dressWeapon(f.weapon, {q, f.hand}, f.stained, gift)) drawWeapon(f.weapon, {q, f.hand}, f.stained);
	if (f.two && !dressWeapon(f.offW, {f.off.q, f.off.hand}, f.stained * .5f, f.offW == f.weapon ? gift : 0)) drawWeapon(f.offW, {f.off.q, f.off.hand}, f.stained * .5f);
	if (f.armed && (weapons[f.weapon].flags & WF_CHAIN)) drawChain(f.hand + rot(f.q, v3(0, 0, -CHAIN_AT)), f.ball, f.stained);
	if (f.pad >= 0 && weapons[f.weapon].shield > 0 && f.shield.p.y > 0) {
		int p = f.c.body[CHEST] >= 0 ? bodies[f.c.body[CHEST]].paint : 0; const Outfit &o = outfit(p);
		const int k = shieldOf(f); dressShield(k, f.shield, k == SHIELD_BUCKLER ? shieldSize(f) : weapons[f.weapon].shield, o.paint);
	}
}
/* one that was thrown: in the colours of whoever threw it, as long as he is there */
static void lying(const Item &t, const Xf &x) {
	static Paint last[2]; static bool knows[2]; const int s = t.whose == 0 ? 0 : 1; const Fighter &f = fighters[s]; if (f.state != DOWN && f.c.body[CHEST] >= 0) { last[s] = outfit(bodies[f.c.body[CHEST]].paint).paint; knows[s] = true; }
	dressShield(t.kind && t.kind < SHIELDS ? t.kind : SHIELD_ROUND, x, t.kind == SHIELD_BUCKLER ? .21f : .27f, knows[s] ? last[s] : PLAIN);
}
static int kindOf(int body) { const int k = outfit(bodies[body].paint).shield; return k && k < SHIELDS ? k : SHIELD_ROUND; }
static void collect(float dt) {
	itemShield = lying; itemShieldKind = kindOf;
#ifdef LL_EYES   /* test: out of their own eyes */
	game.side[0].first = game.side[1].first = true;
#endif
	sceneBegin(); lightsClear(); reactStep(dt); fxLights(); arenaDraw(game.clock + worldAhead, game.excite);
	dressDraw(parts() && !scene.on && cameraInside(0) ? 0 : -1, !scene.on && cameraInside(1) ? 1 : -1);
	for (int i = 0; i < PEOPLE_N; i++) if (i != dressGone) hands(who(i));
	itemsDraw(); if (mode && mode->solid) mode->solid(); if (aliveSolid) aliveSolid();
	sceneShadows();
}
/* what glows on a blade, once a picture */
static void gifts(float dt) {
	static const s8 kind[FXS] = {-1, P_FIRE, P_FROST, P_POISON, P_LEECH, P_BOLT, P_HOLY}; static const float per[FXS] = {0, 70, 30, 26, 24, 16, 34};
	static const V3 shine[FXS] = {{0, 0, 0}, {1.1f, .5f, .15f}, {.25f, .5f, 1.1f}, {.25f, .7f, .12f}, {.7f, .05f, .15f}, {.45f, .5f, 1.2f}, {.9f, .75f, .35f}};
	for (int i = 0; i < PEOPLE_N; i++) {
		Fighter &f = who(i); int g = fxOf(f); if (f.state == DOWN || !f.armed) continue;
		if (f.weapon == W_TORCH) { V3 p = f.hand + rot(f.q, v3(0, 0, -.56f)); fxFlame(p, .075f, dt); lightAdd(p, 3.2f, v3(1.05f, .55f, .2f)); }
		if (g <= 0 || g >= FXS) continue;
		const Weapon &W = weapons[f.weapon]; V3 d = rot(f.q, v3(0, 0, -1)); float z = lerpf(W.z0, W.z1, rnd()); V3 p = f.hand + d * z;
		fxStream(kind[g], per[g], dt, p, g == FX_FIRE ? v3(0, .5f, 0) : v3(0, .1f, 0), g == FX_THUNDER ? 3 : .25f, g == FX_FIRE ? .55f : .8f); lightAdd(f.hand + d * ((W.z0 + W.z1) * .5f), 2.2f, shine[g]);
	}
}
/* the way of the tip: the same colours for everybody, the player's own a little cooler */
static void bands() {
	for (int k = 0; k < PEOPLE_N; k++) {
		Edge e[34]; int n = 0; const Fighter &f = who(k); if (f.state == DOWN) continue;
		for (int i = 1; i <= 34 && i <= trailN[k]; i++) { const Trail &t = trails[k][(trailN[k] - i) % 40]; e[n++] = {t.a, t.b + (t.b - t.a) * .07f, t.s}; }
		int g = fxOf(f); ribbon(e, n, g > 0 ? g : k == OWN_PLAYER || f.pad >= 0 ? 0 : -1);
	}
}
static void effects(int slot) {
	fxDraw(); bands();
	gfxBlend(B_ADD, false);
	if (mode && mode->shine) { mode->shine(slot); gfxBlend(B_ADD, false); }
	for (auto &f : fighters) if (f.glint > 0 && f.state == ALIVE && !game.versus) { /* a flash on the blade: here it comes. Red: no guard stops it. A player's own: the heavy blow is ready */
		const Mind &m = minds[f.id]; bool red = !f.player && m.list && m.now >= 0 && m.now < m.n && m.list[m.now].flags & AT_BREAK;
		V3 tip = f.hand + rot(f.q, v3(0, 0, -weapons[f.weapon].z1 * .93f)); float g = sinf(clampf(f.glint, 0, 1) * M_PI), z = clampf(len(tip - camPos) / 3.5f, .15f, 1);   /* a spear's point comes close to the eye */
		glow(tip, .30f * g * z, red ? Col{255, 50, 30, (u8)(220 * g)} : Col{255, 160, 80, (u8)(190 * g)});
		for (int s = 0; s < 2; s++) { float a = .5f + s * (float)M_PI / 2; V3 x = camRight * cosf(a) + camUp * sinf(a), y = camUp * cosf(a) - camRight * sinf(a); float r = .46f * g * z, w = r * .07f; quad(tip - x * r, tip - y * w, tip + x * r, tip + y * w, red ? Col{255, 130, 100, (u8)(250 * g)} : Col{255, 240, 200, (u8)(250 * g)}); }
	}
	gfxBlend(B_NONE, true);
}

static V3 earAt[2], earRight[2]; static int earN;
static void half(const Fighter &v, int slot) {
	cameraPut(slot);
#ifdef LL_TOUR
	tourSee(slot, false);
#endif
	 earAt[earN & 1] = camPos; earRight[earN++ & 1] = camRight; sceneDraw(slot); effects(slot); if (slot == 1 || !parts()) fxAirAt(camPos - cross(camRight, camUp) * 3);
}
float worldAhead;
static float passed() { static float last = -1; float t = game.clock + worldAhead, d = clampf(t - last, 0, .05f); last = t; return d; }
/* the same in real time, slow motion or not */
static float real() { static float last; float d = game.t - last; last = game.t; return d > 0 && d < .06f ? d : 1 / 60.f; }
extern bool hudShown;                                        /* hud.cpp */
void drawWorld() {
	if (picSkip) { replayKeep(); cameraStep(1 / 60.f); if (!scene.on) { cameraPut(1); if (parts()) cameraPut(0); } return; }
	soundPause(!hudShown); hudShown = false;                    /* the pause menu draws the world without the HUD */
#ifdef LL_FILM   /* film.cpp */
	bool filmCamera(V3 &, V3 &, float &); V3 fe, fa; float ff; if (filmCamera(fe, fa, ff)) { worldShow(fe, fa, ff); return; }
#endif
#ifdef LL_WALK   /* walk.cpp */
	bool walkCamera(V3 &, V3 &, float &); if (V3 we, wa; !scene.on && walkCamera(we, wa, lead[1].fov)) { replayKeep(); worldShow(we, wa, lead[1].fov); earAt[0] = camPos; earRight[0] = camRight; ears(1, earAt, earRight); audioStep(real()); return; }
#endif
	replayKeep(); if (scene.on) { replaySwap(true); worldShow(scene.eye, scene.at, scene.fov); replaySwap(false); earAt[0] = camPos; earRight[0] = camRight; ears(1, earAt, earRight); audioStep(real()); return; }
	earN = 0; float dt = passed(), now = real(); cameraStep(now); flameN = 0; collect(dt); arenaStep(dt, game.excite); gifts(dt);
	if (!parts()) half(who(1), 1); else { gfxView(0, 2); half(who(1), 1); gfxView(1, 2); half(who(0), 0); gfxView(0, 1); }
	sceneEnd(); postDraw(parts() ? 2 : 1); ears(earN, earAt, earRight); audioStep(now);
}
void worldShow(V3 eye, V3 at, float fov) {
	const Scene was = scene; scene.on = true; float dt = passed(); flameN = 0; collect(dt); scene = was; arenaStep(dt, game.excite); gifts(dt);
	gfxCamera(eye, at, fov); gfxFog(fogNear, fogFar, FOG_COL);
#ifdef LL_TOUR
	tourSee(1, true);
#endif
	sceneDraw(1); effects(1); fxAirAt(camPos - cross(camRight, camUp) * 3); sceneEnd(); postDraw(1);
}
void stageBegin() { audioLeave(); showStop(); sceneBegin(); lightsClear(); flameN = 0; }
void worldStage(float t, float dt, V3 eye, V3 at, float fov) {
	arenaDraw(t, .05f); fxStep(dt); fxLights(); arenaStep(dt, .05f); sceneShadows(); gfxCamera(eye, at, fov); gfxFog(fogNear, fogFar, FOG_COL);
	sceneDraw(1); fxDraw(); fxAirAt(camPos - cross(camRight, camUp) * 3); sceneEnd(); postDraw(1);
}

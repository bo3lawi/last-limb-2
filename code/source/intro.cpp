#include "intro.h"
#include "arena.h"
#include "bosses.h"
#include "camera.h"
#include "fight.h"
#include "fx.h"
#include "input.h"
#include "mind.h"
#include "mode.h"
#include "replay.h"
#include "sound.h"
#include "ui.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
bool introBosses = true;
enum { NOTHING, ROUND_LOOK, BOSS_ENTRY };
static int on; static float t, end_; static char title[48], sub[72]; static bool wished, never; static u32 seen; static bool pending, bossNext;
static const ArenaView *look[2]; static int bossId, bossSeen = -1; static V3 eye_, at_; static float side_ = 1;
static const float CUT = 1.9f, LOOK = 4.4f, ENTRY = 4.6f, HOME = .6f;
static float ease(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
static float part(float a, float b, float x) { return ease((x - a) / (b - a)); }
void introWish(const char *a, const char *b) { snprintf(title, sizeof title, "%s", a); snprintf(sub, sizeof sub, "%s", b); wished = true; never = false; }
void introNone() { never = true; wished = false; }
bool showing() { return on || replaying(); }
bool showPressed() { bool p = false; for (int s = 0; s < 2; s++) { const int k = game.side[s].pad; if (k >= 0 && k < 4 && fighters[s].player) p |= (pads[k].down & 0x0008) != 0; } return p; }      /* A, as WPAD_BUTTON_A */
void showStop() { on = NOTHING; pending = bossNext = false; scene.on = false; replayStop(); }

/* the usual place behind the player, where the scene ends */
static void home(V3 &eye, V3 &at, float &fov) {
	const Fighter &v = me; V3 F = rot(rotY(v.yaw), v3(0, 0, -1)), R = rot(rotY(v.yaw), v3(1, 0, 0));
	if (game.split) { V3 m = (me.pos + foe.pos) * .5f; eye = arenaEye(m, m - F * 3.4f + v3(0, 2.4f, 0)); at = m + F * 1.6f + v3(0, 1, 0); fov = 54; return; }
	if (game.side[SLOT_RED].first) { eye = v.pos + v3(0, 1.66f, 0) + F * .05f; at = v.pos + F * 1.9f + v3(0, 1.22f, 0); fov = 64; return; }
	eye = arenaEye(v.pos, v.pos - F * 1.75f + R * 1.08f + v3(0, 2.05f, 0)); at = v.pos + F * 1.3f + R * .2f + v3(0, 1.03f, 0); fov = 50;
}
static void put(V3 eye, V3 at, float fov) {
	float h = part(end_ - HOME - .3f, end_, t); if (h > 0) { V3 e, a; float f; home(e, a, f); eye = lerp(eye, e, h) + v3(0, h * (1 - h) * 3.2f, 0); at = lerp(at, a, on == BOSS_ENTRY ? h * h * h : h); fov = lerpf(fov, f, h); }
	scene = {true, eye, at, fov};
}
static void finish() { on = NOTHING; scene.on = false; cameraReset(); }
static bool skip() { if (t > .35f && t < end_ - HOME - .3f && showPressed()) { t = end_ - HOME - .3f; play(S_WHOOSH_BIG, .3f); return true; } return false; }

static void beginLook() {
	const ArenaView *menu_ = arenaView("menu"), *intro_ = arenaView("intro"), *best = NULL; int n = 0;
	for (int i = 0; i < arena.views; i++) if (&arena.view[i] != menu_ && &arena.view[i] != intro_ && rnd() * ++n <= 1) best = &arena.view[i];
	look[1] = intro_ ? intro_ : menu_; look[0] = best ? best : menu_; if (!look[0]) return; if (!look[1]) look[1] = look[0];
	if (!wished) { snprintf(title, sizeof title, "%s", arena.title); snprintf(sub, sizeof sub, "%s", mode ? mode->name : game.versus ? "A duel, first to three" : ""); }
	on = ROUND_LOOK; t = 0; end_ = LOOK;
}
static void listen() {
	while (const Event *e = eventNext(seen)) {
		if (e->type == E_ROUND && (e->n == R_FIGHT || e->n == R_READY) && !(game.mode != G_OPEN && e->n == R_FIGHT)) {
			static char where[24]; static const void *what; const void *now = mode ? (const void *)mode : (const void *)(size_t)(1 + game.mode); if (on || scene.on) { on = NOTHING; scene.on = false; }
			replayForget(); pending = game.mode != G_TUTOR && !never && (wished || strcmp(where, arena.name) || what != now); if (what != now) bossSeen = -1;
			snprintf(where, sizeof where, "%s", arena.name); what = now; never = false; bossNext = false; if (!pending) wished = false;
		}
		if (e->type == E_SPAWN && introBosses && e->who >= 0 && boss.id >= 0 && fighters[e->who].type && fighters[e->who].type->flags & FB_BOSS && fighters[e->who].team == TEAM_ENEMY) bossNext = true;
		if (e->type == E_KILL && e->whom >= 0 && boss.id >= 0 && (e->whom == boss.slot[0] || e->whom == boss.slot[1])) bossSeen = -1;
	}
}
/* the boss walks in, seen from below; then close, with his name */
static bool bossWhere(V3 &p, V3 &d, float &tall) {
	int n = 0; p = v3(0, 0, 0); tall = 1; float yaw = 0; for (int s : boss.slot) if (s >= 0 && fighters[s].state != DOWN) { p += fighters[s].pos; tall = fmaxf(tall, fighters[s].c.size); yaw = fighters[s].yaw; n++; }
	if (!n) return false; p *= 1.f / n; d = me.pos - p; d.y = 0; d = len(d) > .5f ? norm(d) : rot(rotY(yaw), v3(0, 0, -1)); return true;
}
static void entry(float dt) {
	V3 p, d; float tall; t += dt; skip(); if (t > end_ || !bossWhere(p, d, tall)) { finish(); return; }
	for (int s = 0; s < 2; s++) if (fighters[s].player) { fighters[s].busy = fmaxf(fighters[s].busy, .06f); fighters[s].safe = fmaxf(fighters[s].safe, .5f); }
	for (auto &f : fighters) if (f.state == ALIVE && !f.player) { Mind &m = minds[f.id]; if (m.st == M_GUARD) m.cool = fmaxf(m.cool, .5f); if (len(f.pos - me.pos) < 2.6f && m.st == M_GUARD && f.drop >= 0) f.busy = fmaxf(f.busy, .06f); }      /* nobody strikes or comes too near meanwhile; what he has begun he ends, or he would hang in the middle of a leap */
	const V3 r = v3(-d.z, 0, d.x); const float wide_ = (bosses[boss.id].foes > 1 ? 1.4f : 1) * tall;
	V3 a = p + d * (3.3f * wide_ - .5f * part(0, 1.6f, t)) + r * (side_ * 1.25f) + v3(0, .75f, 0), b = p + d * (2.5f * wide_ - .35f * part(1.5f, 4, t)) - r * (side_ * (.75f - .35f * part(1.5f, 4, t))) + v3(0, 1.25f * tall, 0);
	V3 want = t < 1.5f ? a : b, see = p + v3(0, (t < 1.5f ? 1.05f : 1.42f) * tall, 0); want = arenaEye(p + d * .3f, want); if (t <= dt * 1.5f || (t - dt < 1.5f && t >= 1.5f)) { eye_ = want; at_ = see; } eye_ = lerp(eye_, want, .10f); at_ = lerp(at_, see, .14f);
	put(eye_, at_, t < 1.5f ? 44 : 38);
	if (t - dt < 1.1f && t >= 1.1f && bosses[boss.id].line > 0) announce((Line)bosses[boss.id].line, 2, bosses[boss.id].foes > 1 ? SAY_ENTER : SAY_ENTERS);
}
/* called by fightStep before anything else: true, the fight waits */
static bool hold(float dt) {
	listen();
	if (on == BOSS_ENTRY) { entry(dt); return false; }
	if (on == ROUND_LOOK) {
		t += dt; worldAhead += dt; fxStep(dt); skip(); if (t > end_) { finish(); return false; }
		const int i = t < CUT ? 0 : 1; const ArenaView &v = *look[i]; const float k = i ? (t - CUT) / (LOOK - CUT) : t / CUT; V3 d = v.at - v.eye, r = norm(cross(d, v3(0, 1, 0))); d = norm(d);
		put(v.eye + r * ((i ? .55f : -.55f) * (k - .5f)) + d * (.5f * k), v.at + r * ((i ? .3f : -.3f) * (k - .5f)), v.fov * (1 - .05f * k)); return true;
	}
	if (pending && game.stand && !wished) pending = false;            /* a challenge measures its time by itself */
	if (pending && game.t > 0) { pending = false; beginLook(); wished = false; if (on) { scene = {true, look[0]->eye, look[0]->at, look[0]->fov}; return true; } }
	if (bossNext && boss.slot[0] >= 0 && fighters[boss.slot[0]].state == ALIVE && game.state == R_FIGHT) {
		bossNext = false; if (bossSeen == boss.id) return false;      /* known from the last try */
		bossId = bossSeen = boss.id; on = BOSS_ENTRY; picMark = 3; t = 0; end_ = ENTRY; side_ = rnd() < .5f ? -1 : 1; snprintf(title, sizeof title, "%s", bosses[bossId].name); snprintf(sub, sizeof sub, "%s", bosses[bossId].title); entry(dt); return false;
	}
	return replayStep(dt);
}
static const bool hooked = (fightHold = hold, true);

/* ------------------------------------------------------------------ cards */
void showBars(float k) { if (k <= 0) return; const float h = 48 * k, x = uiLeft() - 60, w = uiRight() - uiLeft() + 120; rect(x, -2, w, h + 2, {8, 4, 7, 255}); rect(x, 480 - h, w, h + 2, {8, 4, 7, 255}); }
void showSkip(float a) { if (a <= 0) return; const u8 c = (u8)(170 * clampf(a, 0, 1)); const float x = uiRight() - 60; uiPic("buttons", "a", x - 30, 441, 26, 26, {255, 255, 255, c}); text(F_TEXT, x, 443, 20, {235, 222, 206, c}, -1, "Skip"); }
static void card(float a, float x, float y, float size, bool red) { /* the name, a line that grows to both sides, one line below */
	const u8 c = (u8)(255 * a); const float w = fminf(textW(F_TITLE, size, title), 560), g = (w * .5f + 30) * (.4f + .6f * a), yl = y + size * 1.12f;
	uiGlow(x - g, y - 6, 2 * g, size * 1.12f + 10, {30, 8, 14, (u8)(150 * a)});
	fitText(F_TITLE, x + 2, y + 3, size, 580, {20, 6, 10, (u8)(c * .8f)}, 0, title); fitText(F_TITLE, x, y, size, 580, red ? Col{255, 120, 92, c} : Col{255, 224, 160, c}, 0, title);
	quad4(v3(x - g, yl, 0), {226, 160, 70, 0}, v3(x, yl, 0), {226, 160, 70, c}, v3(x, yl + 2.5f, 0), {226, 160, 70, c}, v3(x - g, yl + 2.5f, 0), {226, 160, 70, 0}); quad4(v3(x + g, yl, 0), {226, 160, 70, 0}, v3(x, yl, 0), {226, 160, 70, c}, v3(x, yl + 2.5f, 0), {226, 160, 70, c}, v3(x + g, yl + 2.5f, 0), {226, 160, 70, 0});
	if (sub[0]) fitText(F_TEXT, x, yl + 9, 23, 560, {240, 228, 214, c}, 0, sub);
}
bool introDraw() {
	if (!on) return replayDraw();
	gfx2D(); const float in = part(0, .35f, t), out = 1 - part(end_ - HOME, end_, t); showBars(out * (on == BOSS_ENTRY ? in : 1));
	float dark = on == ROUND_LOOK ? 1 - part(0, .45f, t) + (1 - fminf(1, fabsf(t - CUT) / .16f)) : (1 - fminf(1, fabsf(t - 1.5f) / .08f)) * .7f; if (game.split) dark += part(end_ - .18f, end_, t);
	if (dark > 0) rect(uiLeft() - 60, 0, uiRight() - uiLeft() + 120, 480, {8, 4, 7, (u8)(255 * clampf(dark, 0, 1))});
	const float a = on == ROUND_LOOK ? part(.5f, 1.0f, t) * (1 - part(end_ - 1.1f, end_ - .7f, t)) : part(1.55f, 1.95f, t) * (1 - part(end_ - 1.0f, end_ - .6f, t)); if (a > .01f) card(a, 320, 322, on == ROUND_LOOK ? 52 : 58, on == BOSS_ENTRY);
	float s = 0; if (const char *q = on == BOSS_ENTRY ? bossSpeaks(s) : NULL; q && *q && s > 0) fitText(F_TEXT, 320, 444, 23, 400, {244, 230, 214, (u8)(255 * clampf(s * 3, 0, 1) * out)}, 0, q);      /* what he says, in the dark bar */
	showSkip(part(.6f, 1, t) * (1 - part(end_ - 1.2f, end_ - .9f, t))); return true;
}

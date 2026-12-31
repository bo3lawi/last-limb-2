#include "replay.h"
#include "arena.h"
#include "assets.h"
#include "audio.h"
#include "camera.h"
#include "fight.h"
#include "fx.h"
#include "intro.h"
#include "items.h"
#include "ui.h"
#include "world.h"
#include <gccore.h>
#include <initializer_list>
#include <string.h>
bool replayOn = true;
struct Piece { u16 serial; u8 slot, pad; V3 x; s16 q[4]; };                     /* x, q: the unposed character is moved there, so it holds for everything that is cut out of this piece later */
struct Man { u8 state, weapon; bool armed, two; V3 pos, hand, off, ball; float yaw; Q q, offQ; Xf shield; };
struct Thing { u8 weapon, fx, slot, kind; Xf x; };
enum { PIECES = 132, THINGS = 24, SHOTS = 132 };
struct Shot { float clock; u8 pieces, things; Piece p[PIECES]; Man m[MAXF]; Thing t[THINGS]; };
static Shot *ring_; static int count; static bool none;
static Shot &shot(int i) { return ring_[i % SHOTS]; }                            /* i: count - 1 is the newest */
struct Last { bool on; float t; int who, whom; V3 at, a, b; u16 body; bool good; }; static Last last;
static bool run, done, swapped; static float now_, from_, to_, real_; static int hand_; static u32 seen; static V3 eye, at; static float side_, clock0, open_;
static Trail trailsWas[MAXF][40]; static int trailWas[MAXF]; static V3 tipWas[MAXF]; static float slowWas;
static struct { bool used; V3 pos; Q q; } bodyWas[MAXBODY]; static Man menWas[MAXF]; static Item itemsWas[MAXITEM];
bool replaying() { return run; }

static Man manOf(const Fighter &f) { return {(u8)f.state, (u8)f.weapon, f.armed, f.two, f.pos, f.hand, f.off.hand, f.ball, f.yaw, f.q, f.off.q, f.shield}; }
static void manTo(Fighter &f, const Man &m) { f.state = m.state; f.weapon = m.weapon; f.armed = m.armed; f.two = m.two; f.pos = m.pos; f.hand = m.hand; f.off.hand = m.off; f.ball = m.ball; f.yaw = m.yaw; f.q = m.q; f.off.q = m.offQ; f.shield = m.shield; }
void replayForget() { if (run) replayStop(); count = 0; last.on = false; done = false; }
void replayKeep() {
	static float was; static bool odd; if (!replayOn || none || run || game.clock == was) return;
	was = game.clock; odd = !odd; if (!odd) return;
	if (!ring_ && !(ring_ = (Shot *)mem2New(SHOTS * sizeof(Shot)))) { none = true; return; }
	if (count > 4 * SHOTS) count -= 2 * SHOTS;
	Shot &s = shot(count++); s.clock = game.clock; s.pieces = s.things = 0;
	for (int i = 0; i < MAXBODY && s.pieces < PIECES; i++) { const Body &b = bodies[i]; if (b.used && !b.hidden) { Piece &p = s.p[s.pieces++]; p.serial = b.serial; p.slot = i; p.x = b.pos - rot(b.q, b.org); const float *q = &b.q.x; for (int k = 0; k < 4; k++) p.q[k] = (s16)(clampf(q[k], -1, 1) * 32767); } }
	for (int i = 0; i < MAXF; i++) s.m[i] = manOf(fighters[i]);
	for (int i = 0; i < MAXITEM && s.things < THINGS; i++) { const Item &t = items[i]; if (!t.mode || t.part >= 0 || (t.mode == IT_LIES && t.body < 0)) continue; s.t[s.things++] = {t.weapon, t.fx, (u8)i, t.kind, itemXf(t)}; }
}
/* what has happened: is there a last blow worth another look */
static void listen() {
	while (const Event *e = eventNext(seen)) {
		if (e->type == E_KILL && e->whom >= 0 && e->who >= 0 && (game.versus || (fighters[e->who].player && fighters[e->whom].team == TEAM_ENEMY))) {
			const int b = fighters[e->whom].c.body[PELVIS]; last = {true, e->t, e->who, e->whom, e->at, fighters[e->who].pos, fighters[e->whom].pos, b >= 0 ? bodies[b].serial : (u16)0, e->n <= K_BY_LIMBS || e->n == K_BY_BLAST};
		}
	}
}
static Q quat(const Piece &p) { Q q; float *f = &q.x; for (int k = 0; k < 4; k++) f[k] = p.q[k] / 32767.f; return q; }
static const Piece *find(const Shot &s, u16 serial) { for (int i = 0; i < s.pieces; i++) if (s.p[i].serial == serial) return &s.p[i]; return NULL; }
/* the piece, or what it was a part of at that time */
static const Piece *root(const Shot &s, const Body &b) {
	const Piece *p = find(s, b.serial); u16 up = b.from; for (int n = 0; !p && up && n < 8; n++) { p = find(s, up); if (p) break; u16 next = 0; for (auto &o : bodies) if (o.used && o.serial == up) next = o.from; up = next; } return p;
}
static bool victim(V3 &p) { const Piece *k = last.body ? find(shot(hand_), last.body) : NULL; if (!k) return false; p = k->x + rot(quat(*k), v3(0, 1, 0)); return true; }      /* his middle: the unposed one stands on the floor */

static bool begin() {
	if (!count || !last.on || !last.good || game.clock - last.t > 3.2f) return false;
	const int first = count > SHOTS ? count - SHOTS : 0; from_ = fmaxf(shot(first).clock, last.t - 1.7f); to_ = fminf(shot(count - 1).clock, last.t + 1.0f); SYS_Report("LL replay: from %.2f before the blow to %.2f after it, %d shots\n", last.t - from_, to_ - last.t, count - first); if (last.t - from_ < .5f || to_ - last.t < .25f) return false;
	hand_ = first; while (hand_ < count - 2 && shot(hand_ + 1).clock < from_) hand_++;
	run = true; picMark = 2; now_ = from_; real_ = 0; slowWas = game.slow; clock0 = game.clock; memcpy(trailsWas, trails, sizeof trails); memcpy(trailWas, trailN, sizeof trailN); memset(trailN, 0, sizeof trailN); for (auto &t : tipWas) t = v3(0, 0, 0);
	V3 mid = (last.a + last.b) * .5f + v3(0, 1.0f, 0); side_ = -1; eye = cameraBeside(mid, last.b - last.a, clampf(len(last.b - last.a) * .5f + 2.2f, 2.9f, 3.8f), .05f, side_); at = mid; open_ = 47; return true;
}
void replayStop() {
	if (!run) return; if (swapped) replaySwap(false);
	run = false; done = true; scene.on = false; game.slow = 1; memcpy(trails, trailsWas, sizeof trails); memcpy(trailN, trailWas, sizeof trailN); for (auto &n : trailN) n = 0;
}
bool replayStep(float dt) {
	listen();
	if (!run) {
		const bool over = game.mode != G_TUTOR && (game.state == R_WON || (game.versus && game.state == R_LOST)); if (!over) { done = false; return false; }
		if (done || !replayOn || game.t < 1.15f || game.t > 1.38f) return false; done = true; if (!begin()) { SYS_Report("LL no replay: %d shots, kill %d good %d, %.2f s ago\n", count, last.on, last.good, game.clock - last.t); return false; }
	}
	real_ += dt; if (real_ > .3f && showPressed()) { replayStop(); return false; }
	/* quick towards the blow, slow through it */
	const float d = now_ - last.t, pace = d < -.55f ? .95f : d < -.2f ? lerpf(.95f, .30f, (d + .55f) / .35f) : d < .35f ? .30f : lerpf(.30f, .75f, clampf((d - .35f) / .4f, 0, 1)), was = now_; now_ += dt * pace; game.slow = pace; if (now_ >= to_) { replayStop(); return false; }
	while (hand_ < count - 2 && shot(hand_ + 1).clock <= now_) hand_++;
	worldAhead += dt * pace; fxStep(dt * pace);
	for (u32 k = eventN > MAXEVENT ? eventN - MAXEVENT : 0; k < eventN; k++) {
		const Event &e = events[k % MAXEVENT]; if (e.t <= was || e.t > now_) continue; audioEvent(e, .8f);
		if (e.type == E_LIMB || e.type == E_HEAD || e.type == E_HALF) { V3 v = len(e.dir) > .1f ? norm(e.dir) : v3(0, 1, 0); spray(e.at, v3(0, 1, 0), v, 1); bleed(e.at, v, 26, 3, 1.2f); } else if (e.type == E_HIT || e.type == E_IMPALE) bleed(e.at, e.dir, 12, 2.2f, 1); else if (e.type == E_BLOCK || e.type == E_PARRY || e.type == E_CLASH || e.type == E_SHIELD || e.type == E_DENT) sparks(e.at, 12);
	}
	/* the way of the blades */
	replaySwap(true);
	for (auto &f : fighters) if (f.state != DOWN && f.armed) {
		const Weapon &W = weapons[f.weapon]; V3 h = f.hand, z = rot(f.q, v3(0, 0, -1)), tip = h + z * W.z1; V3 &w = tipWas[f.id]; float v = len(w) > 0 ? len(tip - w) / (dt * pace) : 0; w = tip; if (W.flags & WF_LOOSE) continue;
		trails[f.id][trailN[f.id]++ % 40] = {h + z * (W.z0 + (W.z1 - W.z0) * .45f), tip, clampf(v / 14, 0, 1)}; }
	replaySwap(false);
	V3 mid = (last.a + last.b) * .5f + v3(0, 1.0f, 0), p; if (victim(p)) { p.y = fmaxf(p.y, .5f); mid = lerp(mid, p, .5f); } at = lerp(at, mid, .08f);
	V3 c = at, o = eye - c; float y = eye.y; o.y = 0; o = rot(rotY(side_ * dt * .16f), o) * (1 - dt * .045f); eye = arenaEye(c, c + o); eye.y = y;
	/* both of them stay in the picture: he who struck too, as long as he is near */
	const V3 F = norm(at - eye), R = norm(v3(-F.z, 0, F.x)); float want = 47 - 9 * clampf((d + 1.2f) / 1.2f, 0, 1); V3 both[2] = {shot(hand_).m[last.who].pos + v3(0, 1.1f, 0), mid};
	if (last.whom >= 0 && shot(hand_).m[last.whom].state != DOWN && !victim(p)) both[1] = shot(hand_).m[last.whom].pos + v3(0, 1.1f, 0);
	const V3 U = cross(R, F); const float shape = wide ? 16 / 9.f : 4 / 3.f; float half_ = tanf(want * (float)M_PI / 360);
	for (V3 b : both) for (float y : {-.55f, .72f}) { const V3 q = b + v3(0, y, 0) - eye; const float z = dot(q, F); if (len(b - mid) < 3.4f && z > .5f) half_ = fmaxf(half_, fmaxf((fabsf(dot(q, R)) / z + .20f) / shape, fabsf(dot(q, U)) / z / .78f)); }      /* .78: the dark bars */
	want = 2 * atanf(fminf(half_, .64f)) * 180 / (float)M_PI;
	open_ += (want - open_) * .07f; scene = {true, eye, at, open_}; return true;
}
void replaySwap(bool in) {
	if (!run || in == swapped) return; swapped = in;
	if (!in) {
		for (int i = 0; i < MAXBODY; i++) { bodies[i].used = bodyWas[i].used; bodies[i].pos = bodyWas[i].pos; bodies[i].q = bodyWas[i].q; }
		for (int i = 0; i < MAXF; i++) manTo(fighters[i], menWas[i]);
		memcpy((void *)items, itemsWas, sizeof items); return;
	}
	const Shot &a = shot(hand_), &b = shot(hand_ + 1); const float k = clampf((now_ - a.clock) / fmaxf(.001f, b.clock - a.clock), 0, 1);
	for (int i = 0; i < MAXBODY; i++) {
		Body &o = bodies[i]; bodyWas[i] = {o.used, o.pos, o.q}; if (!o.used || o.hidden) continue;
		const Piece *p = root(a, o), *n = root(b, o); if (!p) { o.used = false; continue; } Q q = quat(*p); V3 x = p->x; if (n) { q = nlerp(q, quat(*n), k); x = lerp(x, n->x, k); }
		o.q = q; o.pos = x + rot(q, o.org);
	}
	for (int i = 0; i < MAXF; i++) {
		Fighter &f = fighters[i]; menWas[i] = manOf(f); Man m = a.m[i]; const Man &n = b.m[i];
		if (n.state != DOWN && n.weapon == m.weapon) { m.pos = lerp(m.pos, n.pos, k); m.hand = lerp(m.hand, n.hand, k); m.off = lerp(m.off, n.off, k); m.ball = lerp(m.ball, n.ball, k); m.q = nlerp(m.q, n.q, k); m.offQ = nlerp(m.offQ, n.offQ, k); m.shield.p = lerp(m.shield.p, n.shield.p, k); m.shield.q = nlerp(m.shield.q, n.shield.q, k); } manTo(f, m);
	}
	memcpy((void *)itemsWas, items, sizeof items); for (auto &t : items) t.mode = IT_NONE;
	for (int i = 0; i < a.things; i++) {
		const Thing &t = a.t[i]; Xf x = t.x; for (int j = 0; j < b.things; j++) if (b.t[j].slot == t.slot && b.t[j].weapon == t.weapon) { x.p = lerp(x.p, b.t[j].x.p, k); x.q = nlerp(x.q, b.t[j].x.q, k); }
		Item &o = items[t.slot]; o = Item(); o.mode = IT_FLIES; o.weapon = t.weapon; o.fx = t.fx; o.kind = t.kind; o.whose = itemsWas[t.slot].whose; o.part = o.in = o.body = -1; o.pos = x.p; o.q = x.q;
	}
}
bool replayDraw() {
	if (!run) return false;
	gfx2D(); const float in = clampf(real_ / .2f, 0, 1), left = to_ - now_; showBars(in); float dark = (1 - clampf(real_ / .25f, 0, 1)) + (1 - clampf(left / .12f, 0, 1)); if (dark > 0) rect(uiLeft() - 60, 0, uiRight() - uiLeft() + 120, 480, {8, 4, 7, (u8)(255 * clampf(dark, 0, 1))});
	const float x = uiLeft() + 14; const u8 c = (u8)(fmodf(real_, 1) < .6f ? 255 : 90); for (int i = 0; i < 12; i++) { float a = i * .5236f, b = a + .5236f; tri(v3(x, 27, 0), v3(x + 7 * cosf(a), 27 + 7 * sinf(a), 0), v3(x + 7 * cosf(b), 27 + 7 * sinf(b), 0), {230, 50, 40, c}); }
	text(F_TITLE, x + 16, 12, 26, {244, 230, 214, 235}, -1, "Replay"); showSkip(1); return true;
}

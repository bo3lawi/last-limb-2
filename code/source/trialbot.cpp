#ifdef LL_TRIAL
#include "trialbot.h"
#include "trials.h"
#include "input.h"
#include "items.h"
#include "rules.h"
#include "mind.h"
#include <wiiuse/wpad.h>
#include <math.h>
#include <string.h>

static float skill = .7f; static u32 dice = 1;
static float d01() { dice = dice * 1103515245 + 12345; return (dice >> 16 & 32767) / 32767.f; }          /* its own dice: the game stays the same */
static float err(float beginner, float good) { return (d01() + d01() - 1) * 1.6f * lerpf(beginner, good, skill); }
static const float DEG = (float)M_PI / 180;
static Q pose(float y, float p, float r) { return rotY(y * DEG) * rotX(p * DEG) * rotZ(r * DEG); }
struct Step { float y, p, r, t; u32 btn; u8 nb; float nx, ny, push; bool move; };
struct Bot { Step q[24]; int n; float at; float y, p, r; Q was; float rest; int mark; float clock; };
static Bot bots[2]; static Bot *B; static int S;
static void to(float y, float p, float r, float t) { if (B->n < 24) B->q[B->n++] = {y, p, r, t, 0, 0, 0, 0, 0, true}; }
static void wait(float t, float nx = 0, float ny = 0, u8 nb = 0) { if (B->n < 24) B->q[B->n++] = {0, 0, 0, t, 0, nb, nx, ny, 0, false}; }
static void press(u32 b, float t = .1f) { if (B->n < 24) B->q[B->n++] = {0, 0, 0, t, b, 0, 0, 0, 0, false}; }
static void jab(float t) { if (B->n < 24) B->q[B->n++] = {0, 0, 0, t, 0, 0, 0, 0, .3f, false}; }
void botReset(int seed, float s) { memset((void *)bots, 0, sizeof bots); dice = seed * 7919 + 13; skill = s; for (auto &b : bots) { b.p = 30; b.was = pose(0, 30, 0); } }
/* one cut through two directions (degrees: yaw to the left, pitch up), so that the middle of the way is there after `lead` seconds */
static void slash(float ya, float pa, float yb, float pb, float reach = 62, float swing = .22f, float wind = .26f) {
	float dy = yb - ya, dp = pb - pa, l = sqrtf(dy * dy + dp * dp); if (l < 1) { dy = 0; dp = -1; l = 1; } dy /= l; dp /= l; const float my = (ya + yb) * .5f, mp = (pa + pb) * .5f, h = l * .5f + reach, r = -atan2f(dy, -dp) / DEG + err(26, 5);
	to(my - dy * h, mp - dp * h, r, wind); to(my + dy * h, mp + dp * h, r, swing);
}
static V3 local(V3 w) { const Runner &R = runs[S]; return rot(rotY(-R.yaw), w - R.at); }                 /* x right, -z ahead */
static float yawOf(V3 l) { return -atan2f(l.x - .12f, -l.z + .05f) / DEG; }
static float pitchOf(V3 l) { return atan2f(l.y - 1.22f, fmaxf(.3f, -l.z)) / DEG; }

/* ---- what it does in each game; called when the hand has nothing to do */
static void melon_() {
	int best = -1; float b0 = 9;
	for (int i = 0; i < THINGS; i++) { const Thing &t = things[i]; if (!t.used || !t.flying || t.side != S || t.kind == TK_BOMB) continue; float in = t.up - t.t + .10f; if (in > -.15f && in < b0) { b0 = in; best = i; } }
	if (best < 0 || b0 > .42f) { if (B->p != 30) to(0, 30, 0, .2f); return; }
	V3 a = local(things[best].apex), b = a; float far_ = 0; int n = 1; bool bomb = false;
	for (int i = 0; i < THINGS; i++) { const Thing &t = things[i]; if (i == best || !t.used || !t.flying || t.side != S) continue; V3 l = local(t.apex); float in = t.up - t.t + .10f; if (fabsf(in - b0) > .2f) continue; if (t.kind == TK_BOMB) { bomb = true; continue; } if (len(l - a) > far_ && d01() < .4f + .6f * skill) { far_ = len(l - a); b = l; } n++; }
	if (far_ < .1f) { /* one alone: across, unless a bomb is beside it */ bool down = bomb ? d01() < .3f + .7f * skill : d01() < .4f; if (down) b = a + v3(0, -.01f, 0); else b = a + v3((d01() < .5f ? .02f : -.02f), 0, 0); }
	else if (a.y < b.y - .05f) { V3 q = a; a = b; b = q; }
	const float w = clampf(b0 - .11f + err(.10f, .02f), .10f, .40f), e = err(9, 2), g = err(9, 2); slash(yawOf(a) + g, pitchOf(a) + e, yawOf(b) + g, pitchOf(b) + e, far_ < .1f && fabsf(b.y - a.y) > .005f ? 55 : 66, .21f, w); wait(.03f);
}
/* the lines are drawn before him: he cuts along them, more or less */
static void line_() {
	static const float job[8][3] = {{0, 1.22f, 0}, {0, 1.18f, -45}, {.10f, 1.03f, 90}, {0, 1.52f, 0}, {0, 1.03f, 0}, {0, 1.20f, 45}, {0, .79f, -20}, {0, 1.30f, 62}};
	int at = runs[S].hits + runs[S].miss; if (at > 7 || lead[S].fov < 49 || (B->mark == at + 1 && B->clock < 2.6f)) return;
	B->mark = at + 1; B->clock = 0; const float a = (job[at][2] + err(14, 3)) * DEG, x = job[at][0] + err(.10f, .02f), y = job[at][1] + err(.12f, .02f); V3 p = {x - cosf(a) * .2f, y - sinf(a) * .2f, -1.0f}, q = {x + cosf(a) * .2f, y + sinf(a) * .2f, -1.0f}; if (job[at][2] >= 0 && job[at][2] < 90 && at != 0) { V3 w = p; p = q; q = w; } if (job[at][2] == 90) { V3 w = p; p = q; q = w; }
	wait(.8f); slash(yawOf(p), pitchOf(p), yawOf(q), pitchOf(q), 58, .24f, .5f); wait(.2f);
}
/* heads: straw ones by their places, living ones by theirs */
static void heads_() {
	V3 a = {9, 0, 0}, b = {-9, 0, 0}; int n = 0; for (auto &t : things) if (t.used && t.fixed && !t.cut && t.side == S && t.kind == TK_DHEAD && t.foot.y > -.6f) { V3 l = local(t.foot + v3(0, 1.62f, 0)); if (l.x < a.x) a = l; if (l.x > b.x) b = l; n++; }
	if (n) { const float e = err(8, 2); if (d01() < .5f) { V3 w = a; a = b; b = w; } if (n == 1) b = a + v3(.02f, 0, 0); slash(yawOf(a), pitchOf(a) + e, yawOf(b), pitchOf(b) + e, 70, .26f, .42f); wait(.1f); return; }
	const Fighter &f = fighters[S]; const Fighter *D = targetOf(f); if (!D || D->state != ALIVE) { wait(.2f); return; }
	V3 l = rot(rotY(-f.yaw), D->pos + v3(0, 1.62f * D->c.size, 0) - f.pos); const float d = sqrtf(l.x * l.x + l.z * l.z); if (d > 1.75f) { wait(.15f, 0, 1); return; }
	const float e = err(9, 2), p = pitchOf(l) + e, y = yawOf(l); if (d01() < .5f) slash(y - 5, p, y + 5, p, 70, .24f, .34f); else slash(y + 5, p, y - 5, p, 70, .24f, .34f); wait(.1f);
}
/* arrows: a swing across whose middle meets the closing ring */
static void arrows_() {
	float b0 = 9; V3 at = {0, 0, 0}; const Runner &R = runs[S]; const V3 fw = rot(rotY(R.yaw), v3(0, 0, -1));
	for (auto &t : items) if (t.mode == IT_FLIES && t.weapon == W_ARROW && t.by > 1 && fighters[t.by].target == S) { const float in = (dot(t.pos - R.at, fw) - 1.0f) / fmaxf(4, len(t.v)); if (in > .04f && in < b0) { b0 = in; at = t.pos + t.v * in; } }
	if (b0 > .55f) { if (B->p != 25 || B->y != -20) to(-20, 25, 60, .15f); return; }
	if (b0 > .34f) return;
	const V3 l = local(at); const float w = clampf(b0 - .10f + err(.16f, .03f), .05f, .4f), y = yawOf(l); if (B->y < y) slash(y - 4, pitchOf(l), y + 4, pitchOf(l), 50, .20f, w); else slash(y + 4, pitchOf(l), y - 4, pitchOf(l), 50, .20f, w);
}
/* the instructor: the blade waits on the other side and sweeps into his */
static void iron_() {
	int e = -1; for (auto &f : fighters) if (f.id > 1 && f.state == ALIVE && f.target == S) e = f.id; if (e < 0) return;
	const Mind &m = minds[e]; if (m.st != M_WIND) { B->mark = 0; return; }
	const float left = m.dur - m.t; const int a = m.atk; const float y0 = a == SW_RIGHT ? -35 : a == SW_LEFT ? 35 : 0, y1 = a == SW_RIGHT ? 60 : a == SW_LEFT ? -60 : 0, p0 = a == SW_OVER ? 5 : 20, p1 = a == SW_OVER ? 85 : 30, r = a == SW_RIGHT ? 90 : a == SW_LEFT ? -90 : 0;
	if (!B->mark) { B->mark = 1; if (d01() < .25f * (1 - skill)) B->mark = 2; to(y0, p0, r * .5f, .16f); return; }
	if (B->mark == 1 && left < .10f + err(.20f, .05f)) { B->mark = 2; to(y1, p1, r, .20f); }
}
/* knives: points at it, holds still, flicks */
static void knives_() {
	float x, y; if (!knives::mark(S, x, y)) { wait(.1f); return; }
	const float Y = -atan2f(x - .10f, 5.8f) / DEG + err(3.2f, .8f), P = atan2f(y - 1.40f, 5.8f) / DEG + err(3.2f, .8f); to(Y, P, 0, .28f + .2f * (1 - skill)); wait(.12f); to(Y, P - 28, 0, .07f); to(Y, P, 0, .15f); wait(.35f * (1.2f - skill));
}
static void bowling_() {
	if (bowling::state(S) != 0) { if (B->p != 5) to(0, 5, 0, .3f); return; }
	float x; if (!bowling::still(S, &x)) return;
	const float Y = -atan2f(x, 6.9f) / DEG / .45f + err(12, 3), r = err(60, 10); to(Y, 5, 0, .4f); wait(.35f); to(Y * .5f, -110, r * .3f, .45f); to(Y * .5f, 35, r, .30f + .1f * d01()); wait(.4f); to(0, 5, 0, .3f);
}
/* knighting: up, over the shoulder, and down on it without haste; the other sort gets a cut */
static void knight_() {
	V3 p; const int k = knighting::wants(S, &p); if (!k) { if (B->p != 45) to(0, 45, 0, .25f); return; }
	const V3 l = local(p); if (k == 2) { const float y = yawOf(l), e = err(12, 3); wait(.12f + .25f * (1 - skill)); slash(y - 5, pitchOf(l) + e, y + 5, pitchOf(l) + e, 70, .22f, .26f); return; }
	const float y = yawOf(l) + err(16, 3), q = pitchOf(l) + err(7, 1.5f); to(y, q + 28, 0, .28f + .2f * (1 - skill)); to(y, q, 0, .32f - (d01() > .4f + .6f * skill ? .2f : 0)); wait(.12f); to(y, q + 28, 0, .16f);
}
static void think() {
	switch (trialNow) {
	case CH_LINE: line_(); break;
	case CH_HEADS: heads_(); break;
	case CH_MELON: melon_(); break;
	case CH_KNIVES: knives_(); break;
	case CH_BOWLING: bowling_(); break;
	case CH_ARROWS: arrows_(); break;
	case CH_IRON: iron_(); break;
	case CH_KNIGHT: knight_(); break;
	}
}
void botPad(int slot, float dt) {
	S = slot; B = &bots[slot]; Pad &p = pads[game.side[slot].pad < 0 ? 0 : game.side[slot].pad]; p.conn = p.mp = p.calibrated = p.nunchuk = true; p.shield = QID; p.held = p.down = 0; p.nbtn = 0; p.nx = p.ny = p.thrust = 0; B->clock += dt;
	autoKind = trialNow == CH_LAST && skill >= 0 ? 10 : 0; autoSkill = skill;      /* a whole fight: the stand-in of stand.cpp */
	if (!B->n && trialOn && skill < 0) { to(B->y > 0 ? -45 : 45, 20 + 30 * d01(), B->y > 0 ? -90 : 90, .10f); } else   /* somebody who only shakes it */
	if (!B->n && trialOn) think();
	float y = B->y, pi = B->p, r = B->r;
	if (B->n) {
		const Step s = B->q[0]; B->at += dt; const float k = fminf(1, B->at / fmaxf(s.t, .001f)), e = k * k * (3 - 2 * k);
		if (s.move) { y = lerpf(B->y, s.y, e); pi = lerpf(B->p, s.p, e); r = lerpf(B->r, s.r, e); } else { p.held = s.btn; if (B->at <= dt * 1.01f) p.down = s.btn; p.nbtn = s.nb; p.nx = s.nx; p.ny = s.ny; if (s.push > 0) p.thrust = s.push * sinf((float)M_PI * k); }
		if (k >= 1) { if (s.move) { B->y = s.y; B->p = s.p; B->r = s.r; } B->at = 0; B->n--; memmove(B->q, B->q + 1, B->n * sizeof(Step)); }
	}
	const Q q = pose(y, pi, r); p.w = qlog(conj(B->was) * q) * (1 / dt); p.q = q; B->was = q;
}
#endif

/* Challenges about aiming: Knife Thrower and Bowling. Knives, bones and balls here are not those of the rules: they need nothing but their own way. */
#include "trials.h"
#include "dress.h"
#include "input.h"
#include "mesh.h"
#include "place.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <wiiuse/wpad.h>

static const char *const boneName[11] = {"pelvis", "chest", "uarm_l", "uarm_r", "farm_l", "farm_r", "thigh_l", "thigh_r", "shin_l", "shin_r", "head"};
static MeshId part(const char *folder, const char *name) { char s[48]; snprintf(s, sizeof s, "%s/%s", folder, name); return meshFind(s); }
/* where the remote points, as the player stands: degrees to the left and up */
static void pointing(int s, float &yaw, float &pitch, V3 &d) { const Pad &p = pads[game.side[s].pad]; d = rot(p.q, v3(0, 0, -1)); yaw = atan2f(-d.x, -d.z) * 57.2958f; pitch = asinf(clampf(d.y, -1, 1)) * 57.2958f; }
/* how fast the point goes up, radians a second */
static float rising(int s) { const Pad &p = pads[game.side[s].pad]; return cross(rot(p.q, p.w), rot(p.q, v3(0, 0, -1))).y; }

/* ================================================================== Knife Thrower
 * The knife goes where the remote pointed before the hand moved: point, then a flick (or B). Boards first, then a wheel with apples and a man on it. */
namespace knives {
static const float FAR = 6.0f, BOARD = .40f, WHEEL = 1.36f, SPIN = 24;
struct Knife { u8 mode, axe; s8 side, on; V3 p, v; float t; Q q; V3 at; Q turn; };       /* mode 1 flies, 2 sticks in: on 0..2 a board, 3 the wheel; at, turn: there */
struct Board { float x, y, up, t, stay, sway, phase; bool on; float hit; };
struct Apple { float x, y; bool on, gold; float pop; };
static Knife knife[40]; static Board board[2][3];
static struct Lane { V3 aim, cross; float aimT, calm, rest, turn, spin, want, fear, yelp, next, flick, push; bool wheel, seen, ready, zWas; Apple apple[6]; int left, set, thrown; float red; } lane[2];
static const float place[6][2] = {{0, 1.02f}, {.80f, .10f}, {-.80f, .10f}, {.60f, -.40f}, {-.60f, -.40f}, {0, -.74f}};      /* free places on the wheel round the man */
static Xf wheelXf(int s) { return {towards(s) * rotZ(lane[s].turn), ahead(s, 0, WHEEL, FAR)}; }
static Xf boardXf(int s, int i) { const Board &b = board[s][i]; return {towards(s) * rotX(-.35f * b.hit), ahead(s, b.x + b.sway * sinf(b.phase), -1.0f + (b.y + 1.0f) * b.up, FAR)}; }
static void fill(int s) { Lane &L = lane[s]; L.left = 6; L.set++; const int g = L.set > 1 ? rand() % 6 : -1; for (int i = 0; i < 6; i++) L.apple[i] = {place[i][0], place[i][1], true, i == g, 0}; }
bool mark(int s, float &x, float &y) {            /* for trialbot.cpp: where something worth a knife will be when it arrives, beside and above his feet */
	const Lane &L = lane[s]; const float in = .72f; bool any = false; float best = 9;
	if (L.wheel) { const float t = L.turn + L.spin * in; for (auto &a : L.apple) if (a.on) { const float X = a.x * cosf(t) - a.y * sinf(t), Y = a.x * sinf(t) + a.y * cosf(t), d = fabsf(Y - .5f) + (a.gold ? -.5f : 0); if (d < best) { best = d; x = -X; y = WHEEL + Y; any = true; } } return any; }
	for (auto &b : board[s]) if (b.on && b.up > .7f && b.stay > .5f && b.stay < best) { best = b.stay; x = b.x + b.sway * sinf(b.phase + 1.7f * in); y = b.y; any = true; }
	return any;
}
void begin() {
	memset((void *)knife, 0, sizeof knife); memset((void *)board, 0, sizeof board); memset((void *)lane, 0, sizeof lane);
	const V3 to = rot(rotY(me.yaw), v3(0, 0, -1)); stage(placeMid - to * 3.4f, me.yaw, 4.0f);
	trialFov = 38; trialEye = v3(.95f, 2.10f, -1.9f); trialLook = v3(.12f, 1.30f, 4.5f); for (auto &L : lane) { L.aim = v3(0, 0, -1); L.want = .55f; }
}
static void shout_(int s, const char *w, Voice v) { Lane &L = lane[s]; if (L.yelp > 0) return; L.yelp = 1.5f; popup(s, ahead(s, .2f, WHEEL + 1.25f, FAR - .3f), {255, 236, 200, 255}, 24, w); voice(1.12f, v, ahead(s, 0, WHEEL, FAR), 60); }
static float seg(float x, float y, float ax, float ay, float bx, float by) { const float dx = bx - ax, dy = by - ay, t = clampf(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0, 1), px = x - ax - dx * t, py = y - ay - dy * t; return sqrtf(px * px + py * py); }
/* how far beside the man, metres; below 0: into him */
static float man(float x, float y) {
	float d = seg(x, y, 0, .42f, 0, -.02f) - .17f; d = fminf(d, seg(x, y, 0, .60f, 0, .70f) - .12f);
	for (int k = -1; k < 2; k += 2) d = fminf(d, fminf(seg(x, y, k * .20f, .42f, k * .68f, .72f) - .065f, seg(x, y, k * .10f, -.05f, k * .38f, -.88f) - .08f));
	return d;
}
static void lands(Knife &k) {
	const int s = k.side; Lane &L = lane[s]; Runner &r = runs[s];
	if (!L.wheel || lane[s].red < -1) for (int i = 0; i < 3; i++) { Board &b = board[s][i]; if (!b.on || b.up < .8f) continue; const Xf x = boardXf(s, i); const V3 l = rot(conj(x.q), k.p - x.p); const float d = sqrtf(l.x * l.x + l.y * l.y); if (d > BOARD) continue;
		k.mode = 2; k.on = i; k.at = v3(l.x, l.y, .05f); k.turn = conj(x.q) * k.q; b.hit = 1; b.stay = fminf(b.stay, .45f); play(S_STICK, 1, .9f + .2f * rnd()); fx(P_WOOD, 6, k.p, v3(0, .5f, 0), .8f); inputRumble(game.side[s].pad, .10f);
		const int n = d < .10f ? 50 : d < .22f ? 30 : 15; r.hits++; chain(s, true); award(s, n * factor(s), k.p + v3(0, .3f, 0), n == 50 ? "Bull's eye" : NULL); if (n == 50) play(S_CHEER, .7f); return; }
	if (L.wheel) {
		const Xf x = wheelXf(s); const V3 l = rot(conj(x.q), k.p - x.p); const float d = sqrtf(l.x * l.x + l.y * l.y);
		for (auto &a : L.apple) if (a.on && a.pop <= 0) { const float e = sqrtf((l.x - a.x) * (l.x - a.x) + (l.y - a.y) * (l.y - a.y)); if (e > .19f) continue;
			a.on = false; k.mode = 2; k.on = 3; k.at = v3(l.x, l.y, .06f); k.turn = conj(x.q) * k.q; L.left--; r.hits++; chain(s, true); juice(k.p, rot(x.q, v3(0, 0, 1)), v3(0, .4f, 0), 1.4f, a.gold ? Col{255, 214, 90, 255} : Col{230, 240, 170, 255}, 14); play(S_SPLAT, .8f, 1.3f); play(S_STICK, .8f); inputRumble(game.side[s].pad, .12f);
			if (a.gold) { fx(P_GOLD, 24, k.p, v3(0, 1.5f, 0), 2); play(S_COINS); } award(s, (a.gold ? 80 : 25) * factor(s), k.p + v3(0, .25f, 0), a.gold ? "Gold" : NULL);
			if (man(l.x, l.y) < .10f) { award(s, 10, k.p + v3(0, .5f, 0), "Close!"); static const char *const w[] = {"Mama!", "My ear!", "I felt that!", "Never again!"}; shout_(s, w[rand() % 4], V_PLEASE); }
			if (L.left <= 0) { award(s, 50, ahead(s, 0, 2.4f, FAR - .5f), "All six"); play(S_CHEER_BIG, .8f); announce(SAY_CROWD_LOVES, 0); L.next = .9f; L.want = -L.want * 1.22f; if (fabsf(L.want) > 1.9f) L.want = L.want > 0 ? 1.9f : -1.9f; }
			return; }
		if (d < 1.18f) {
			k.mode = 2; k.on = 3; k.at = v3(l.x, l.y, .06f); k.turn = conj(x.q) * k.q; const float m = man(l.x, l.y);
			if (m < 0) { k.at.z = .20f; r.miss++; award(s, -40, k.p, "Not him!"); chain(s, false); L.red = fminf(1, fmaxf(L.red, 0) + .3f); L.fear = 1; bleed(k.p, rot(x.q, v3(0, 0, 1)), 14, 1.8f, .6f); play(S_STAB); voice(1.12f, V_SCREAM, k.p, 60); play(S_BOO, .5f); inputRumble(game.side[s].pad, .3f); static const char *const w[] = {"Aaah!", "The apple! The APPLE!", "I want to go home!"}; L.yelp = 0; shout_(s, w[rand() % 3], V_SCREAM); }
			else { play(S_STICK, .9f, .8f); chain(s, false); r.miss++; if (m < .09f) { L.fear = .8f; award(s, 5, k.p, "Close!"); static const char *const w[] = {"Careful!", "Oh no, oh no", "Are your eyes open?"}; shout_(s, w[rand() % 3], V_MERCY); } else popup(s, k.p, BAD, 22, "Missed"); }
			return;
		}
	}
	chain(s, false); r.miss++; popup(s, k.p, BAD, 22, "Missed"); k.mode = 3;       /* past it, into the dark */
}
static void letGo(int s) {
	Lane &L = lane[s]; if (L.rest > 0 || L.aimT <= 0) return;
	int i = 0; for (int k = 0; k < 40; k++) { if (!knife[k].mode) { i = k; break; } if (knife[k].t > knife[i].t) i = k; }
	Knife &k = knife[i]; k = {}; k.mode = 1; k.side = s; k.axe = L.wheel && L.thrown % 5 == 4; L.thrown++; L.rest = .36f; const V3 from = ahead(s, .28f, 1.50f, .55f), to = L.cross; const float fast = 23, T = len(to - from) / fast;
	k.p = from; k.v = (to - from) * (1 / T) + v3(0, .5f * 6 * T, 0); play(S_THROW, .9f, 1.2f); fighters[s].dull = .2f;
}
void step(float dt) {
	for (int n = 0; n < playersN(); n++) {
		const int s = sideOf(n); Lane &L = lane[s]; const Pad &p = pads[game.side[s].pad]; Fighter &f = fighters[s]; f.stamina = 1; f.pos = runs[s].at;
		/* the last place at which the hand was quiet and pointed at the wall of targets */
		float yaw, pitch; V3 d; pointing(s, yaw, pitch, d); const float w = len(p.w), up = rising(s); L.rest -= dt; L.aimT -= dt; L.yelp -= dt; L.flick -= dt; L.calm = w < 3.2f && fabsf(yaw) < 40 && pitch > -32 && pitch < 34 ? L.calm + dt : 0;
		if (L.calm > .03f && L.flick <= 0) { L.aim = lerp(L.aim, d, fminf(1, 30 * dt)); L.aimT = 1.1f; }
		const V3 o = v3(.10f, 1.40f, -.2f), a = norm(L.aim); const float k = (FAR + o.z) / fmaxf(.3f, -a.z); L.cross = ahead(s, o.x + a.x * k, clampf(o.y + a.y * k, -.2f, 3.4f), FAR);
		/* one movement, one knife: the hand has to come to rest before the next, and a button has to be let go. (A push that never quite fades, or Z held down, once threw without end) */
		const float push = dt > .005f ? (p.thrust - L.push) / dt : 0; L.push = p.thrust; const bool z = p.nbtn & 1, pressed = z && !L.zWas; L.zWas = z; if (L.calm > .10f && L.flick <= 0) L.ready = true;
		if (trialOn && !runs[s].out) { if (L.ready && L.flick <= 0 && ((up < -6.5f && pitch < 60) || push > JAB_AT)) { letGo(s); L.flick = .28f; L.ready = false; } else if (p.down & (WPAD_BUTTON_B | WPAD_BUTTON_2) || pressed) { letGo(s); L.flick = .2f; } }
		/* boards come up, one, two, then three at a time */
		const float t = trialT; if (!L.wheel) { int on = 0; for (int i = 0; i < 3; i++) { Board &b = board[s][i]; if (b.on) { on++; b.stay -= dt; b.up = clampf(b.up + (b.stay > 0 ? 5 : -6) * dt, 0, 1); b.phase += dt * 1.7f; b.hit = fmaxf(0, b.hit - 4 * dt); if (b.stay <= 0 && b.up <= 0) { b.on = false; for (auto &q : knife) if (q.mode == 2 && q.side == s && q.on == i) q.mode = 0; } } }
			if (t > 19) { if (!on) { L.wheel = true; L.fear = 1; fill(s); L.turn = 0; for (auto &q : knife) if (q.side == s && q.mode == 2) q.mode = 0; if (n == 0) { banner("The wheel!", GOOD, 1.4f); play(S_HORN, .7f); } dust(ahead(s, 0, .1f, FAR), 16, 2); shout_(s, "Must it be me?", V_PLEASE); } }
			else if ((L.next -= dt) <= 0 && on < (t < 4 ? 1 : t < 11 ? 2 : 3)) { int i; do i = rand() % 3; while (board[s][i].on); Board &b = board[s][i]; b = {}; b.on = true; b.x = (i - 1) * 1.15f; b.y = 1.0f + rnd() * .9f; b.stay = t < 8 ? 3.4f : 2.6f; b.sway = t < 6 ? 0 : .35f + .25f * rnd(); b.phase = rnd() * 6; L.next = t < 4 ? .9f : .45f; playAt(S_CHAIN, ahead(s, b.x, 1, FAR), .5f, 1.4f); }
		} else {
			L.spin = lerpf(L.spin, trialOn || trialT < 1 ? L.want : 0, fminf(1, 1.6f * dt)); L.turn += L.spin * dt; L.fear = fmaxf(0, L.fear - .35f * dt); if (L.next > 0 && L.left <= 0 && (L.next -= dt) <= 0) { for (auto &q : knife) if (q.side == s && q.mode == 2) q.mode = 0; fill(s); play(S_CLOTH, .8f); }
		}
	}
	for (auto &k : knife) if (k.mode) { k.t += dt; if (k.mode == 2) { if (k.t > 9 && k.on == 3) k.mode = 0; continue; } const float z = dot(k.p - runs[k.side].at, rot(rotY(runs[k.side].yaw), v3(0, 0, -1))); k.v.y -= 6 * dt; const V3 was = k.p; k.p += k.v * dt; const float z1 = dot(k.p - runs[k.side].at, rot(rotY(runs[k.side].yaw), v3(0, 0, -1))), left = fmaxf(0, (FAR - z1) / fmaxf(1, len(k.v)));
		k.q = rotY(runs[k.side].yaw) * rotX(k.v.y * .06f) * rotX(-left * SPIN);                      /* it always arrives with the point */
		if (k.mode == 1 && z1 >= FAR - .06f) { k.p = lerp(was, k.p, clampf((FAR - .06f - z) / fmaxf(.001f, z1 - z), 0, 1)); lands(k); } if (k.t > 1.5f && k.mode != 2) k.mode = 0; }
}
void draw(int slot, float l, float r) { if (lane[slot].wheel || trialT > 4 || !trialOn) return; trialHint((l + r) * .5f, r - l - 20, "Point at it, then flick"); }
/* the man on the wheel: arms and legs out, and he does not hold still */
static void volunteer(int s) {
	static MeshId b[11], c[11], hair; static bool ready; if (!ready) { ready = true; for (int i = 0; i < 10; i++) { b[i] = part("body/man", boneName[i]); c[i] = i < 6 ? part("armor/gambeson", boneName[i]) : -1; } b[10] = meshFind("head/5"); c[10] = -1; hair = meshFind("hair/2"); }
	const Lane &L = lane[s]; Paint p = PLAIN; p.tint[T_SKIN] = {226, 172, 134, 255}; p.tint[T_CLOTH] = {170, 126, 60, 255}; p.tint[T_TRIM] = {90, 60, 40, 255}; p.tint[T_HAIR] = {110, 62, 30, 255}; p.blood = clampf(L.red, 0, .8f);
	const float q = .04f + .10f * L.fear, t = game.clock * (7 + 9 * L.fear); const Xf W = wheelXf(s); const float k = .94f;
	auto at = [&](Q turn, V3 joint, V3 to) -> Xf { V3 o = v3(to.x, to.y - .98f, to.z) * k - rot(turn, joint) * k; return {W.q * turn, W.p + rot(W.q, o + v3(0, 0, .17f))}; };
	const V3 K = v3(k, k, k); const Q body = rotZ(q * .35f * sinf(t * .8f)); meshDrawScaled(b[0], at(body, v3(0, .95f, 0), v3(0, .95f, 0)), K, p); meshDrawScaled(b[1], at(body, v3(0, 1.06f, 0), v3(0, 1.06f, 0)), K, p); for (int i = 0; i < 2; i++) if (c[i] >= 0) meshDrawScaled(c[i], at(body, v3(0, i ? 1.06f : .95f, 0), v3(0, i ? 1.06f : .95f, 0)), K, p);
	const Q head = rotY(.5f * sinf(t * .43f)) * rotX(.12f * sinf(t * .9f)); meshDrawScaled(b[10], at(head, v3(0, 1.47f, 0), v3(0, 1.47f, 0)), K, p); if (hair >= 0) meshDrawScaled(hair, at(head, v3(0, 1.47f, 0), v3(0, 1.47f, 0)), K, p);
	for (int m = 0; m < 2; m++) { const float o = m ? -1.f : 1.f; const Q arm = rotZ(o * (2.12f + q * sinf(t + m * 2))), fore = arm * rotZ(o * (.08f + q * sinf(t * 1.3f + m))); const V3 sh = v3(o * .215f, 1.41f, 0), el = v3(o * .235f, 1.13f, 0), e = sh + rot(arm, el - sh);
		const Q leg = rotZ(o * (.33f + q * .6f * sinf(t * .7f + m * 3))), low = leg * rotX(.10f + q * .5f); const V3 hip = v3(o * .095f, .94f, 0), kn = v3(o * .1f, .5f, 0), n = hip + rot(leg, kn - hip);
		const struct { int i; Q q; V3 j, to; } d[4] = {{2 + m, arm, sh, sh}, {4 + m, fore, el, e}, {6 + m, leg, hip, hip}, {8 + m, low, kn, n}};
		for (auto &x : d) { const Xf f = at(x.q, x.j, x.to); meshDrawScaled(b[x.i], f, K, p); if (c[x.i] >= 0) meshDrawScaled(c[x.i], f, K, p); } }
}
void solid() {
	static MeshId disc = -2, wheel, stand, apple, bale; if (disc == -2) { disc = meshFind("prop/disc"); wheel = meshFind("prop/bigwheel"); stand = meshFind("prop/wheelstand"); apple = meshFind("fruit/apple"); bale = meshFind("prop/haybale"); }
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); const Lane &L = lane[s];
		lightAdd(ahead(s, .5f, 2.4f, FAR - 1.9f), 5.0f, v3(1.0f, .74f, .46f) * .9f, true);
		if (L.wheel) { const Xf W = wheelXf(s); meshDraw(stand, {towards(s), ahead(s, 0, 0, FAR + .12f)}); meshDraw(wheel, W); volunteer(s); for (auto &a : L.apple) if (a.on) { Paint p = PLAIN; if (a.gold) { p.edge = {255, 200, 60, 200}; p.flash = .25f; } meshDrawScaled(apple, {W.q * rotZ(-L.turn), W.p + rot(W.q, v3(a.x, a.y, .13f))}, v3(1.35f, 1.35f, 1.35f), p); } }
		else for (int i = 0; i < 3; i++) if (board[s][i].on) meshDraw(disc, boardXf(s, i));
		for (int i = -2; i < 3; i++) meshDraw(bale, {towards(s) * rotY(i * .2f), ahead(s, i * 1.0f, 0, FAR + (L.wheel ? 1.1f : -.45f))}, PLAIN, MD_STILL); }
	for (auto &k : knife) if (k.mode) { Xf x = {k.q, k.p}; if (k.mode == 2) { const Xf W = k.on == 3 ? wheelXf(k.side) : boardXf(k.side, k.on); x = {W.q * k.turn, W.p + rot(W.q, k.at)}; x.p -= rot(x.q, v3(0, 0, -.20f)); }
		if (!dressWeapon(k.axe ? W_HATCHET : W_KNIFE, x, 0, 0)) drawWeapon(k.axe ? W_HATCHET : W_KNIFE, x, 0); }
}
void shine(int slot) {
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); if (trialTwo && s != slot) continue; const Lane &L = lane[s]; const bool on = L.aimT > 0; const V3 c = L.cross + rot(towards(s), v3(0, 0, .28f)); const Col k = !on ? Col{70, 50, 30, 255} : L.rest > 0 ? Col{120, 60, 20, 255} : Col{255, 214, 110, 255};
		circle(c, .085f, .012f, k); drawDrop(c, .022f, k); for (int i = 0; i < 4; i++) { const V3 d = i < 2 ? camRight * (i ? 1.f : -1.f) : camUp * (i & 1 ? 1.f : -1.f); beam(c + d * .11f, c + d * .17f, .010f, k); } }
	for (auto &k : knife) if (k.mode == 1 && (!trialTwo || k.side == slot)) beam(k.p - norm(k.v) * .7f, k.p, .020f, {200, 200, 210, 255});
}
}

/* ================================================================== Bowling
 * Ten skeletons at the end of the crypt and an iron ball. Point to choose the way, swing from below; the wrist gives it a bend. */
namespace bowling {
static const float ROLL = .25f, HALF = 1.30f, PINS = 7.6f, END = 10.4f; enum { RACKS = 5, PIN = 10 };
struct Pin { bool on, king; float x, z, up; bool rolls; float vx, vz, t; };        /* x, z: on the lane; rolls: what is left of him still knocks others over */
struct Bit_ { u8 on, i, side; V3 p, v, w; Q q; float t; };
static Bit_ bone[132]; static Pin pin[2][PIN]; static Pin moving[2][PIN];
enum { READY, BACK, ROLLS, COUNT, NEXT, DONE };
static struct Lane { int st, rack, ball, down, strikes; float t, aim, x, z, vx, vz, bend, off, rate, calm, look; Q spin; bool armed, hit; float sway; } lane[2];
static V3 at(int s, float x, float y, float z) { return ahead(s, x, y, z); }
static void rack(int s) {
	Lane &L = lane[s]; Pin *P = pin[s]; memset((void *)P, 0, sizeof pin[s]); L.ball = 0; L.down = 0; L.sway = 0; int n = 0; const float g = .50f;
	auto put = [&](float x, float z, bool king = false) { if (n < PIN) { P[n].on = true; P[n].x = x; P[n].z = z; P[n].up = -.12f * n; P[n].king = king; n++; } };
	switch (L.rack) {
	case 2: for (int i = 0; i < 5; i++) { put(-.95f + .1f * i, PINS + i * .42f); put(.95f - .1f * i, PINS + i * .42f); } break;          /* two rows, a gap between */
	case 3: put(0, PINS + .5f, true); for (int i = 0; i < 8; i++) put(.85f * sinf(i * .785f), PINS + .5f + .75f * cosf(i * .785f)); break;     /* the king and his guard */
	default: for (int row = 0; row < 4; row++) for (int i = 0; i <= row; i++) put((i - row * .5f) * g, PINS + row * g * .88f); }
	play(S_CHAIN, .8f); playAt(S_BONES, at(s, 0, 0, PINS), .9f);
}
void begin() {
	memset((void *)bone, 0, sizeof bone); memset((void *)lane, 0, sizeof lane); memset((void *)moving, 0, sizeof moving); game.stand = 1; trialFov = 42; trialEye = v3(.55f, 2.55f, -2.0f); trialLook = v3(0, .70f, 4.2f);
	const V3 to = rot(rotY(me.yaw), v3(0, 0, -1)); stage(placeMid - to * 3.9f, me.yaw, 3.4f); for (int n = 0; n < playersN(); n++) rack(sideOf(n));
}
static void shatter_(int s, Pin &p, float vx, float vz) {
	p.on = false; Lane &L = lane[s]; L.down++; const V3 v = rot(rotY(runs[s].yaw), v3(vx, 0, -vz)); const float k = p.king ? 1.35f : 1;
	static const V3 mid[11] = {{0, .92f, 0}, {0, 1.25f, 0}, {.22f, 1.27f, 0}, {-.22f, 1.27f, 0}, {.24f, .95f, 0}, {-.24f, .95f, 0}, {.1f, .72f, 0}, {-.1f, .72f, 0}, {.1f, .28f, 0}, {-.1f, .28f, 0}, {0, 1.62f, 0}};
	for (int i = 0; i < 11; i++) { int b = 0; for (int q = 0; q < 132; q++) { if (!bone[q].on) { b = q; break; } if (bone[q].t > bone[b].t) b = q; } Bit_ &B = bone[b]; B = {(u8)(p.king ? 2 : 1), (u8)i, (u8)s, at(s, p.x, 0, p.z) + rot(towards(s), mid[i] * k), v * (.45f + .75f * rnd()) + v3(rnd2() * .9f, 1.2f + 2.2f * rnd(), rnd2() * .9f), v3(rnd2(), rnd2(), rnd2()) * 11, towards(s), 0}; }
	for (auto &m : moving[s]) if (!m.rolls) { m = p; m.rolls = true; m.vx = vx; m.vz = vz; m.t = .40f; break; }
	const V3 w = at(s, p.x, .9f, p.z); playAt(S_BONES, w, 1, .9f + .25f * rnd()); playAt(S_BONE, w, .7f); fx(P_BONE, 7, w, v * .4f + v3(0, 1, 0), 1.6f); dust(at(s, p.x, .1f, p.z), 4, 1);
	if (p.king) award(s, 30, w + v3(0, .9f, 0), "The king!"); else { runs[s].score += 10; runs[s].pulse = 1; } runs[s].hits++; inputRumble(game.side[s].pad, .12f); if (p.king) { play(S_CHEER); }
}
static int standing(int s) { int n = 0; for (auto &p : pin[s]) n += p.on; return n; }
static void counted(int s) {
	Lane &L = lane[s]; const int left = standing(s); L.ball++; L.t = 0; const V3 up = at(s, 0, 2.0f, PINS - 1);
	if (!left && L.ball == 1) { L.strikes++; award(s, 25 + 25 * L.strikes, up, L.strikes > 1 ? L.strikes > 2 ? "Strike again and again" : "Strike again" : "Strike"); banner(L.strikes > 1 ? "Strike again!" : "Strike!", GOOD, 1.4f); play(S_CHEER_BIG); play(S_BOOM, .8f); if (!trialTwo) announce(SAY_MASSACRE, 1); chain(s, true); }
	else if (!left) { award(s, 25, up, "All down"); play(S_CHEER); L.strikes = 0; } else { if (L.ball > 1) L.strikes = 0; if (L.down == 0 && L.ball == 1) { play(S_LAUGH, .7f); } else play(S_APPLAUSE, .4f); }
	L.st = !left || L.ball > 1 ? NEXT : READY; L.armed = false;
}
int state(int s) { return lane[s].st; }         /* for trialbot.cpp: 0 he may throw */
int still(int s, float *x) { int n = 0; float z = 99; for (auto &p : pin[s]) if (p.on) { n++; if (p.z < z - .01f) { z = p.z; *x = p.x; } } if (n == PIN && lane[s].rack != 2) *x += .10f; *x += (lane[s].rack == 4 ? .55f * sinf((lane[s].sway + 2.2f) * 1.5f) : 0) - lane[s].off - .18f; return n; }
static void away(int s, float rate, float roll) { /* the ball leaves the hand */
	Lane &L = lane[s]; const float v = clampf(4.2f + rate * .42f, 5.5f, 10.5f), a = L.aim; L.st = ROLLS; L.t = 0; L.x = L.off + .18f; L.z = .7f; L.vx = sinf(a) * v; L.vz = cosf(a) * v; L.bend = clampf(roll, -1, 1) * 1.5f; L.spin = QID; L.hit = false; play(S_THROW, 1, .6f); play(S_STONE, .7f, .6f); inputRumble(game.side[s].pad, .15f); voice(1, V_EFFORT, fighters[s].pos, s);
	SYS_Report("LL bowl: rate %.1f, speed %.1f, %.1f degrees, bend %.2f\n", rate, v, a * 57.3f, L.bend);
}
static void pins(int s, float dt) {
	Lane &L = lane[s]; for (auto &p : pin[s]) if (p.on && p.up < 1) p.up += dt * 2.6f; if (L.rack == 4 && trialOn) L.sway += dt;
	/* what flies knocks over what stands */
	for (auto &m : moving[s]) if (m.rolls) { m.t -= dt; m.x += m.vx * dt; m.z += m.vz * dt; m.vx *= expf(-2.2f * dt); m.vz *= expf(-2.2f * dt); if (m.t <= 0 || m.vx * m.vx + m.vz * m.vz < 2.5f) { m.rolls = false; continue; }
		for (auto &p : pin[s]) if (p.on) { const float dx = p.x - m.x, dz = p.z - m.z, d = sqrtf(dx * dx + dz * dz); if (d < .36f) { const float v = sqrtf(m.vx * m.vx + m.vz * m.vz), nx = dx / fmaxf(d, .01f), nz = dz / fmaxf(d, .01f), k = clampf((nx * m.vx + nz * m.vz) / v, 0, 1); if (k < .1f) continue; shatter_(s, p, (nx * .7f + m.vx / v * .3f) * v * .7f, (nz * .7f + m.vz / v * .3f) * v * .7f); m.vx *= .5f; m.vz *= .5f; } } }
}
static float swayOf(int s, const Pin &p) { return lane[s].rack == 4 ? .55f * sinf(lane[s].sway * 1.5f) : 0; }
void step(float dt) {
	bool all = true;
	for (int n = 0; n < playersN(); n++) {
		const int s = sideOf(n); Lane &L = lane[s]; Fighter &f = fighters[s]; f.stamina = f.blood = 1; L.t += dt; if (L.st != DONE) all = false;
		/* he may go sideways behind the line */
		V3 l = rot(rotY(-runs[s].yaw), f.pos - runs[s].at); l.x = clampf(l.x, -.85f, .85f); f.pos = at(s, l.x, 0, 0); f.yaw = runs[s].yaw; L.off = l.x;
		float yaw, pitch; V3 d; pointing(s, yaw, pitch, d); const Pad &p = pads[game.side[s].pad]; const float w = len(p.w), up = rising(s);
		pins(s, dt);
		switch (L.st) {
		case READY: L.look = fmaxf(0, L.look - 3 * dt);
			if (!L.armed && w < 2.5f && fabsf(yaw) < 40 && pitch > -40 && pitch < 45) { L.calm += dt; if (L.calm > .05f) L.aim = lerpf(L.aim, clampf(-yaw / 57.3f * .45f, -.20f, .20f), fminf(1, 14 * dt)); } else L.calm = 0;
			if (!trialOn) { L.t = 0; break; }
			if (L.t > 15) { popup(s, at(s, 0, 1.6f, 3), BAD, 34, "Too slow"); L.st = COUNT; L.t = 0; break; }
			if (pitch < -48 || (d.z > .2f && pitch < 20)) { if (!L.armed) { L.armed = true; L.rate = 0; play(S_CLOTH, .4f); } }
			if (L.armed) { L.rate = fmaxf(L.rate * expf(-3 * dt), up * 1.0f + 0); L.rate = fmaxf(L.rate, w * .8f * (up > 1)); if (pitch > -14 && d.z < 0) { if (L.rate > 4) { const V3 rx = rot(p.q, v3(1, 0, 0)); away(s, L.rate, -rx.y * -1); } L.armed = false; } }
			break;
		case ROLLS: {
			const bool on = fabsf(L.x) < HALF; if (on) L.vx += L.bend * dt * clampf(L.t * 1.2f, 0, 1); else { if (!L.hit) { L.hit = true; play(S_THUD, .8f, .7f); popup(s, at(s, L.x, .8f, L.z), BAD, 28, "Off the lane"); play(S_GASP, .6f); } L.vx = 0; L.x = L.x > 0 ? HALF + .22f : -HALF - .22f; }
			L.x += L.vx * dt; L.z += L.vz * dt; const V3 v = v3(L.vx, 0, -L.vz); L.spin = qnorm(qexp(cross(v3(0, 1, 0), v) * (dt / ROLL)) * L.spin); loopAt(30 + s, S_STONE, at(s, L.x, 0, L.z), .25f, .5f);
			for (auto &q : pin[s]) if (q.on) { const float dx = q.x + swayOf(s, q) - L.x, dz = q.z - L.z, e = sqrtf(dx * dx + dz * dz); if (e > ROLL + (q.king ? .26f : .19f) || !on) continue; const float nx = dx / fmaxf(e, .01f), nz = dz / fmaxf(e, .01f), v = L.vx * nx + L.vz * nz; if (v <= 0) continue; if (!L.hit) { L.hit = true; play(S_CRUSH, 1, 1.1f); game.side[s].shake = 1; if (!trialTwo) slowMotion(.45f, .5f); }
				q.x += swayOf(s, q); const float k = q.king ? .5f : .20f; shatter_(s, q, nx * v * 1.05f, nz * v * 1.05f); L.vx -= nx * v * k; L.vz -= nz * v * k; }
			L.look = fminf(1, L.look + 2.4f * dt); if (L.z > END + 1.2f || L.t > 4 || L.vz < .6f) { L.st = COUNT; L.t = 0; } break; }
		case COUNT: if (L.t > .85f) counted(s); break;
		case NEXT: L.look = fmaxf(0, L.look - 2.5f * dt); if (L.t > .7f) { L.rack++; L.t = 0; if (L.rack >= RACKS) { L.st = DONE; for (auto &p : pin[s]) p.on = false; } else { rack(s); L.st = READY; } } break;
		default: L.look = fmaxf(0, L.look - 2.5f * dt); }
		/* the camera runs after the ball */
		if (L.look > 0 && trialOn) { Lead &C = lead[s]; const float k = L.look * L.look * (3 - 2 * L.look), z = fminf(L.z, PINS - 1.3f); C.eye = lerp(ahead(s, trialEye.x, trialEye.y, trialEye.z), at(s, L.x * .4f, 1.75f, z - 2.9f), k); C.at = lerp(ahead(s, trialLook.x, trialLook.y, trialLook.z), at(s, L.x * .3f, .6f, z + 1.6f), k); C.fov = lerpf(trialTwo ? fminf(60, trialFov + 10) : trialFov, trialTwo ? 60 : 50, k); C.k = 1; trialHigh = false; } else if (!trialTwo || (lane[0].look <= 0 && lane[1].look <= 0)) trialHigh = true;
	}
	for (auto &b : bone) if (b.on) { b.t += dt; if (b.t > 6) { b.on = 0; continue; } if (len(b.v) < .02f && b.t > 1) { if (b.t > 3) b.p.y -= .35f * dt; continue; } b.v.y -= 9.8f * dt; b.p += b.v * dt; b.q = qnorm(qexp(b.w * dt) * b.q); if (b.p.y < .07f) { b.p.y = .07f; if (b.v.y < -1.2f && rnd() < .3f) playAt(S_BONES, b.p, .15f, 1.4f); b.v = {b.v.x * .7f, fabsf(b.v.y) > .8f ? -b.v.y * .32f : 0, b.v.z * .7f}; b.w *= .55f; if (len(b.v) < .25f) b.v = b.w = v3(0, 0, 0); } }
	if (all && trialOn) trialEnd();
}
void draw(int slot, float l, float r) {
	const Lane &L = lane[slot]; const float mid = (l + r) * .5f; char s[48]; const bool sm = game.split; if (L.st == DONE) { text(F_TITLE, mid, 150, sm ? 36 : 48, GOOD, 0, "All done"); return; }
	snprintf(s, sizeof s, "%d of %d", (L.rack < RACKS ? L.rack : RACKS - 1) + 1, RACKS); text(F_TITLE, mid, 20, sm ? 28 : 34, WHITE, 0, "%s", s); for (int i = 0; i < 2; i++) uiPicMid("things", "bomb", mid - 14 + i * 28, sm ? 62 : 68, 26, 26, {255, 255, 255, (u8)(i < 2 - L.ball - (L.st == ROLLS || L.st == COUNT) ? 255 : 70)});
	if (L.st == READY && trialOn && L.t > 10) text(F_TITLE, mid, 100, 34, BAD, 0, "%d", (int)ceilf(15 - L.t));
	if (L.st == READY && trialOn) trialHint(mid, r - l - 20, L.armed ? "And forward!" : L.rack == 0 && !L.ball ? "Point the way, then swing from below" : "Swing from below");
	else if (L.down && (L.st == ROLLS || L.st == COUNT || L.st == NEXT)) { snprintf(s, sizeof s, "%d down", L.down); text(F_TITLE, mid, 376, sm ? 34 : 46, GOOD, 0, "%s", s); }
}
void solid() {
	static MeshId ball = -2, b[11], whole, crown, log; if (ball == -2) { ball = meshFind("prop/ball"); log = meshFind("prop/log"); crown = meshFind("helm/crown"); for (int i = 0; i < 10; i++) b[i] = part("body/skeleton", boneName[i]); b[10] = meshFind("head/skull"); whole = meshJoin(b, 11); }
	Paint P = PLAIN; P.tint[T_SKIN] = {232, 222, 196, 255};
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); const Lane &L = lane[s];
		if (L.st == READY || L.st == BACK) { const Fighter &f = fighters[s]; meshDraw(ball, {towards(s), f.hand + v3(0, -.24f, 0)}); } else if (L.st == ROLLS || L.st == COUNT) if (L.z < END + 1) meshDraw(ball, {rotY(runs[s].yaw) * L.spin, at(s, L.x, fabsf(L.x) > HALF ? ROLL * .7f : ROLL, L.z)});
		for (auto &p : pin[s]) if (p.on) { const float k = clampf(p.up, 0, 1), z = p.king ? 1.35f : 1; const Xf x = {towards(s) * rotY(.25f * sinf(p.x * 9 + p.z * 5)) * rotZ(.03f * sinf(game.clock * 2 + p.x * 7)), at(s, p.x + swayOf(s, p), -1.9f * (1 - k * (2 - k)), p.z)}; meshDrawScaled(whole, x, v3(z, z, z), P); if (p.king) meshDrawScaled(crown, x, v3(z, z, z), P); }
		for (int k = -1; k < 2; k += 2) for (int i = 0; i < 7; i++) meshDraw(log, {towards(s) * rotX(M_PI / 2), at(s, k * (HALF + .02f), .02f, 1.0f + i * 1.4f)}, PLAIN, MD_STILL); }
	static const V3 j[11] = {{0, .92f, 0}, {0, 1.25f, 0}, {.22f, 1.27f, 0}, {-.22f, 1.27f, 0}, {.24f, .95f, 0}, {-.24f, .95f, 0}, {.1f, .72f, 0}, {-.1f, .72f, 0}, {.1f, .28f, 0}, {-.1f, .28f, 0}, {0, 1.62f, 0}};
	for (auto &q : bone) if (q.on) { const float z = q.on > 1 ? 1.35f : 1; meshDrawScaled(b[q.i], {q.q, q.p - rot(q.q, j[q.i] * z)}, v3(z, z, z), P, MD_CHEAP); }
}
void shine(int slot) {
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); if (trialTwo && s != slot) continue; const Lane &L = lane[s]; if (L.st != READY) continue; const float a = .6f + .4f * sinf(game.clock * 5);
		for (int i = 0; i < 12; i++) { const float z = 1.0f + i * .52f, k = (1 - i / 13.f) * a, x = L.off + .18f + tanf(L.aim) * (z - .7f); if (fabsf(x) > HALF) break; const Col c = {(u8)(255 * k), (u8)(190 * k), (u8)(70 * k), 255}; beam(at(s, x, .06f, z), at(s, x + tanf(L.aim) * .3f, .06f, z + .3f), .05f, c); } }
}
}

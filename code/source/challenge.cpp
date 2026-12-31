/* The frame of the challenges: menu, card, countdown, score, medals. The games are in trials_*.cpp. */
#include "hud.h"
#include "info.h"
#include "trials.h"
#include "dress.h"
#include "rules.h"
#include "arena.h"
#include "armoury.h"
#include "input.h"
#include "finisher.h"
#include "style.h"
#include "items.h"
#include "mind.h"
#include "profile.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

int dressGone = -1; Runner runs[2]; float trialT; bool trialOn, trialTwo, trialHigh; int trialNow; V3 trialEye, trialLook; float trialFov;
enum { PH_CARD, PH_COUNT, PH_PLAY, PH_OVER, PH_RESULT };
static int phase; static float since, over_; static int ticked, stamped; static bool record_; static u32 before; static int prize;
static struct { bool on; Kit kit; } kept[2];
struct Popup { V3 at; float t, size; Col c; int slot; char s[44]; };
static Popup popups[16]; static int popN;
static struct { char s[40]; Col c; float t, all; } sign_;
static const int worth[5] = {0, 25, 40, 75, 150};      /* gold for a medal, paid once */
static const char *const medalName[5] = {"No medal", "Bronze", "Silver", "Gold", "Crown"};

/* ------------------------------------------------------------------ for the games */
static const Trial &now() { return trials[trialNow]; }
int playersN() { return trialTwo ? 2 : 1; }
int sideOf(int n) { return n ? 0 : 1; }
V3 ahead(int slot, float right, float up, float away) { const Runner &r = runs[slot]; Q q = rotY(r.yaw); return r.at + rot(q, v3(right, up, -away)); }
Q towards(int slot) { return rotY(runs[slot].yaw); }
void stage(V3 at, float yaw, float gap) {
	for (int n = 0; n < playersN(); n++) {
		int s = sideOf(n); Fighter &f = fighters[s]; V3 p = at; if (trialTwo) p += rot(rotY(yaw), v3(n ? gap * .5f : gap * -.5f, 0, 0));
		runs[s].at = p; runs[s].yaw = yaw; f.pos = p; f.yaw = yaw; f.vel = f.push = v3(0, 0, 0); f.hand = f.pHand = p + v3(0, 1.1f, 0); f.locked = false; f.target = -1;
	}
}
void popup(int slot, V3 at, Col c, float size, const char *s) { Popup &p = popups[popN++ % 16]; p = {at, 0, size, c, slot, ""}; snprintf(p.s, sizeof p.s, "%s", s); }
void banner(const char *s, Col c, float seconds) { snprintf(sign_.s, sizeof sign_.s, "%s", s); sign_.c = c; sign_.t = sign_.all = seconds; }
int factor(int slot) { int c = runs[slot].chain; return c >= 20 ? 4 : c >= 12 ? 3 : c >= 6 ? 2 : 1; }
void chain(int slot, bool good, float keep) {
	Runner &r = runs[slot]; int was = factor(slot);
	if (good) { r.chain++; r.chainT = keep; if (r.chain > r.bestChain) r.bestChain = r.chain; if (factor(slot) > was) { r.up = 1; play(S_COMBO, .8f, .8f + .2f * was); } }
	else { if (r.chain >= 6) { play(S_GASP, .5f); r.lost = 1; } r.chain = 0; }
}
void award(int slot, int n, V3 at, const char *what) {
	if (slot < 0 || slot > 1 || !trialOn || runs[slot].out) return;
	Runner &r = runs[slot]; r.score += n; if (r.score < 0) r.score = 0; r.pulse = 1; char s[28];
	if (what && n) snprintf(s, sizeof s, "%s %+d", what, n); else if (what) snprintf(s, sizeof s, "%s", what); else snprintf(s, sizeof s, "%+d", n);
	popup(slot, at, n < 0 ? BAD : n >= 50 ? GOOD : WHITE, n >= 50 || n < 0 ? 38 : 30, s);
}
void beam(V3 a, V3 b, float w, Col c) {
	const V3 u = norm(cross(b - a, camPos - a)) * w; const Col z = {0, 0, 0, 255}; quad4(a, c, b, c, b + u, z, a + u, z); quad4(a, c, b, c, b - u, z, a - u, z);
}
void circle(V3 at, float r, float w, Col c) {
	const Col z = {0, 0, 0, 255}; const int N = 24; V3 d = camRight, p0 = at + d * r; float r0 = r - w, r1 = r + w; if (r0 < 0) r0 = 0;
	for (int i = 1; i <= N; i++) { const float a = i * 2 * (float)M_PI / N; const V3 e = camRight * cosf(a) + camUp * sinf(a), p1 = at + e * r; quad4(p0, c, p1, c, at + e * r1, z, at + d * r1, z); quad4(p0, c, p1, c, at + e * r0, z, at + d * r0, z); d = e; p0 = p1; }
}
void trialEnd() { dressGone = -1; if (phase == PH_PLAY) { phase = PH_OVER; since = 0; trialOn = false; } }
float trialLeft() { return now().seconds > 0 ? fmaxf(0, now().seconds - trialT) : 99; }

/* ------------------------------------------------------------------ the mode */
static int medalFor(int which, u32 score) { int m = 0; while (m < 4 && score >= trials[which].medal[m]) m++; return m; }
const char *challengeName(int which) { return trials[which].name; }
int challengeMedals(int medal) { int n = 0; for (int i = 0; i < CHALLENGES; i++) n += profile.challenge.medal[i] >= medal; return n; }
static void go(int p) { phase = p; since = 0; ticked = stamped = 0; }
static void open_(int pad, int pad2) {
	const Trial &T = now(); trialTwo = pad2 >= 0 && T.two; trialOn = false; trialT = over_ = 0; memset((void *)runs, 0, sizeof runs); memset((void *)popups, 0, sizeof popups); sign_.t = 0; lead[0].k = lead[1].k = 0;
	trialHigh = T.high; trialFov = 50; trialEye = v3(.62f, 3.02f, -2.25f); trialLook = v3(.10f, .98f, 1.35f); thingsClear(); modeArena(T.arena);
	for (int s = 0; s < 2; s++) { if (!kept[s].on) { kept[s].on = true; kept[s].kit = game.side[s].kit; } Kit k = {}; k.weapon = T.weapon; k.build = 1; k.shield = T.shield; game.side[s].kit = k; game.side[s].mods = Mods(); }
	openFight(pad, trialTwo ? pad2 : -1); furyAllowed = false; shieldAllowed = T.shield; for (auto &f : fighters) f.noShield = false; crowdRules.gifts = crowdRules.tomatoes = false; finishRules.on = false; game.disarm = false; game.stand = T.stand; directorLevel(1);
	stage(me.pos, me.yaw); if (T.begin) T.begin();
}
static void start(int pad, int pad2) { open_(pad, pad2); go(PH_CARD); }
static bool busy() { return phase == PH_CARD || phase == PH_RESULT; }
static void result() {
	for (int s = 0; s < 2; s++) runs[s].shown = 0;
	prize = 0; if (trialTwo) { before = 0; record_ = false; int d = runs[1].score - runs[0].score; announce(d > 0 ? SAY_RED_WINS : d < 0 ? SAY_BLUE_WINS : SAY_DRAW, 2); return; }
	u32 sc = runs[1].score; int m = medalFor(trialNow, sc); ChallengeSave &S = profile.challenge; before = S.best[trialNow]; record_ = sc > before;
	if (record_) S.best[trialNow] = sc;
	prize = 0; for (int i = S.medal[trialNow] + 1; i <= m; i++) prize += worth[i];      /* every medal is paid once */
	if (prize) goldAdd(prize);
	if (m > S.medal[trialNow]) S.medal[trialNow] = m;
	profileSave(); SYS_Report("LL challenge %d %s: score %d, medal %d, best %d, hits %d, missed %d, chain %d, %.1f s\n", trialNow, now().name, runs[1].score, m, (int)S.best[trialNow], runs[1].hits, runs[1].miss, runs[1].bestChain, trialT);
}
static void lap(float dt) { /* the camera walks round while the card is there and comes to the player when it begins */
	for (int n = 0; n < playersN(); n++) {
		int s = sideOf(n); float a = runs[s].yaw + .9f + .10f * since; V3 c = runs[s].at + rot(rotY(runs[s].yaw), v3(0, 0, -1.6f));
		lead[s].eye = c + v3(sinf(a) * 4.6f, 2.5f, cosf(a) * 4.6f); lead[s].at = c + v3(0, 1.0f, 0); lead[s].fov = trialTwo ? 60 : 50;
		if (phase == PH_CARD) lead[s].k = 1; else if (phase == PH_COUNT && lead[s].k > 0) lead[s].k = fmaxf(0, 1 - since / 1.1f);
	}
}
static void above() { /* games in which he stands: over his head */
	static float ease; if (phase == PH_COUNT) ease = 1; if (phase == PH_CARD || (!trialHigh && ease <= 0)) return;
	if (!trialHigh && phase != PH_COUNT) { ease = fmaxf(0, ease - .03f); for (auto &l : lead) l.k = ease; return; }
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); Lead &L = lead[s]; const float was = L.k; const V3 e0 = L.eye, a0 = L.at; const float f0 = L.fov;
		const V3 eye = ahead(s, trialEye.x, trialEye.y, trialEye.z), at = ahead(s, trialLook.x, trialLook.y, trialLook.z); const float fov = trialTwo ? fminf(60, trialFov + 10) : trialFov, k = phase == PH_COUNT ? clampf(since / 1.1f, 0, 1) : 1, e = k * k * (3 - 2 * k);
		if (game.side[s].first && k >= 1) { L.k = 0; continue; }
		if (phase == PH_COUNT) { L.k = 1; L.eye = lerp(e0, eye, e); L.at = lerp(a0, at, e); L.fov = lerpf(f0, fov, e); } else { L.eye = eye; L.at = at; L.fov = fov; L.k = 1; } (void)was; }
}
static bool step(float dt, const Nav &nav) {
	const Trial &T = now(); since += dt; float wdt = game.hitstop > 0 ? 0 : dt * game.slow;
	if (phase == PH_PLAY || phase == PH_OVER || phase == PH_RESULT) above();
	for (auto &p : popups) if (p.s[0]) { p.t += dt; if (p.t > 1.1f) p.s[0] = 0; }
	if (sign_.t > 0) sign_.t -= dt;
	for (auto &r : runs) { r.pulse = fmaxf(0, r.pulse - dt * 4); r.up = fmaxf(0, r.up - dt * 1.4f); r.lost = fmaxf(0, r.lost - dt * .8f); if (r.chain && r.chainT > 0 && (r.chainT -= wdt) <= 0) r.chain = 0; }
	switch (phase) {
	case PH_CARD:
		lap(dt); if (nav.back) return false;
#ifdef LL_TRIAL
		if (since > .1f) { go(PH_COUNT); break; }
#endif
		if (nav.ok && since > .3f) { for (int n = 0; n < playersN(); n++) inputRecentre(game.side[sideOf(n)].pad); play(U_READY); go(PH_COUNT); }
		return true;
	case PH_COUNT: {
		lap(dt); above(); int k = (int)((since - .4f) / .8f); if (since > .4f && k >= ticked && k < 3) { ticked = k + 1; play(S_DRUM, .6f, 1.25f); }
		if (T.step) T.step(wdt);
		if (since > 2.8f) { play(S_DRUM, 1, .9f); play(S_HORN, .5f); go(PH_PLAY); if (!T.high) lead[0].k = lead[1].k = 0; trialOn = true; trialT = 0; banner("Go", GOOD, .8f); }
		return true; }
	case PH_PLAY: {
		trialT += dt; if (T.step) T.step(wdt);
		if (phase != PH_PLAY) return true;
		bool any = false; for (int n = 0; n < playersN(); n++) { int s = sideOf(n); if (fighters[s].state != ALIVE) runs[s].out = true; any |= !runs[s].out; }
		if (!any) { trialEnd(); return true; }
		if (T.seconds > 0) {
			float left = T.seconds - trialT; int sec = (int)ceilf(left); if (left <= 10 && sec != ticked && sec > 0) { ticked = sec; play(S_STICK, .35f, sec <= 3 ? 1.6f : 1.2f); }
			if (left <= 0) { banner("Time", GOOD, 1.6f); announce(SAY_TIME_UP, 3); play(S_DRUM, 1, .8f); trialEnd(); }
		}
		return true; }
	case PH_OVER:
		if (T.step) T.step(wdt);
		for (int n = 0; n < playersN(); n++) if (fighters[sideOf(n)].state == ALIVE) fighters[sideOf(n)].safe = 1;
		if (since > 2.0f) { result(); go(PH_RESULT); }
		return true;
	default: { /* the bill */
		bool all = true; for (int n = 0; n < playersN(); n++) { Runner &r = runs[sideOf(n)]; float to = r.score, was = r.shown; if (since > .3f) r.shown = fminf(to, r.shown + fmaxf(to * dt / 1.1f, dt * 20)); if (r.shown < to) all = false; if ((int)(was / 25) != (int)(r.shown / 25)) play(S_COIN, .25f, 1.2f); }
		if (all && !stamped) { stamped = 1; over_ = since; int m = trialTwo ? 1 : medalFor(trialNow, runs[1].score); play(S_STAMP, 1, m ? 1 : .7f); if (m) { play(m >= 3 ? S_CHEER_BIG : S_APPLAUSE, .8f); for (int n = 0; n < playersN(); n++) inputRumble(game.side[sideOf(n)].pad, .3f); }
			if (!trialTwo) announce(record_ && before ? SAY_RECORD : m ? SAY_CHALLENGE_DONE : SAY_CHALLENGE_FAILED, 2); }
		if (nav.back && since > .5f) return false;
		if (nav.ok && since > .5f) { if (!stamped) { for (auto &r : runs) r.shown = r.score; break; } play(U_OK); int a = game.side[1].pad, b = trialTwo ? game.side[0].pad : -1; open_(a, b); for (int n = 0; n < playersN(); n++) inputRecentre(game.side[sideOf(n)].pad); go(PH_COUNT); }
		return true; }
	}
	return true;
}
static void leave() {
	if (now().end) now().end();
	dressGone = -1; trialOn = false; lead[0].k = lead[1].k = 0; thingsClear(); game.stand = 0; for (int s = 0; s < 2; s++) if (kept[s].on) { game.side[s].kit = kept[s].kit; kept[s].on = false; }
	furyAllowed = shieldAllowed = true; soundStop();
}

/* ------------------------------------------------------------------ pictures */
void medalPic(int medal, float x, float y, float size, float a) {
	static const char *const n[5] = {"none", "bronze", "silver", "gold", "crown"}; uiPicMid("medals", n[medal < 0 ? 0 : medal > 4 ? 4 : medal], x, y, size, size, {255, 255, 255, (u8)(255 * clampf(a, 0, 1))});
}
static void outlined(float x, float y, float size, Col c, int align, const char *s) { text(F_TITLE, x + size * .05f, y + size * .05f, size, {24, 8, 12, (u8)(c.a * .8f)}, align, "%s", s); text(F_TITLE, x, y, size, c, align, "%s", s); }
/* a medal with its name and what it takes; not won yet: only a shadow of it */
static void medalRow(int i, bool got, float x, float y, float size) {
	if (!got) medalPic(MED_NONE, x, y, size, .8f); medalPic(i + 1, x, y, size, got ? 1 : .32f); const Col c = got ? INK : Col{61, 33, 23, 190};
	text(F_TEXT, x, y + size * .5f + 1, 17, c, 0, "%s", medalName[i + 1]); text(F_TEXT, x, y + size * .5f + 17, 21, c, 0, "%d", (int)now().medal[i]);
}
void trialHint(float mid, float w, const char *s) { const float W = fminf(textW(F_TEXT, 24, s) + 40, w); rect(mid - W * .5f, 400, W, 34, {20, 9, 13, 150}); fitText(F_TEXT, mid, 404, 24, W - 20, WHITE, 0, s); }
static void hud(int slot, float l, float r) {
	for (int i = 0; i < 9; i++) rect(l, i * 9, r - l, 9, {14, 6, 10, (u8)(126 - i * 14)});      /* the numbers can be read in front of a bright wall, too */
	const Trial &T = now(); const Runner &R = runs[slot]; const bool sm = game.split; const float mid = (l + r) * .5f, in = sm ? 10 : wide ? 26 : 30; char s[48];
	/* time in the middle, points on the left, the next medal on the right */
	if (T.seconds > 0) { float left = phase < PH_PLAY ? T.seconds : trialLeft(); int sec = (int)ceilf(left); bool hot = phase == PH_PLAY && left <= 10; float z = (sm ? 34 : 44) * (hot ? 1 + .18f * (1 - (ceilf(left) - left)) : 1); snprintf(s, sizeof s, "%d", sec); uiPicMid("icons", "hourglass", mid - (sm ? 26 : 34), 38, sm ? 24 : 30, sm ? 24 : 30, hot ? BAD : WHITE); outlined(mid + 6, 38 - z * .5f, z, hot ? BAD : WHITE, 0, s); }
	snprintf(s, sizeof s, "%d", R.score); float z = (sm ? 38 : 50) * (1 + .25f * R.pulse); outlined(l + in, 38 - z * .5f, z, GOOD, -1, s);
	const int f = factor(slot); const float cy = sm ? 60 : 68; if (R.chain > 1) { snprintf(s, sizeof s, "%d in a row", R.chain); text(F_TEXT, l + in + 1, cy, sm ? 18 : 21, WHITE, -1, "%s", s); if (f > 1) { snprintf(s, sizeof s, "x%d", f); outlined(l + in, cy + 20, (sm ? 32 : 42) * (1 + 1.1f * R.up * R.up), f > 3 ? BAD : GOOD, -1, s); } }
	else if (R.lost > 0) text(F_TEXT, l + in + 1, cy, sm ? 18 : 21, {255, 150, 130, (u8)(255 * fminf(1, R.lost * 3))}, -1, "Row broken");
	if (!trialTwo) { int m = medalFor(trialNow, R.score); float w = 90, x = r - in - 26; if (m) medalPic(m, x + 6, 38, 46); else medalPic(MED_NONE, x + 6, 38, 46);
		if (m < 4) { float lo = m ? T.medal[m - 1] : 0, k = clampf((R.score - lo) / (T.medal[m] - lo), 0, 1); snprintf(s, sizeof s, "%s %d", medalName[m + 1], (int)T.medal[m]); text(F_TEXT, x - 24, 18, 20, WHITE, 1, "%s", s); rect(x - 24 - w, 44, w, 9, {24, 10, 14, 190}); rect(x - 22 - w, 46, (w - 4) * k, 5, GOOD); } }
	else { int d = runs[slot].score - runs[1 - slot].score; snprintf(s, sizeof s, d ? "%+d" : "Even", d); outlined(r - in, 38 - 15, 30, d > 0 ? GREEN : d ? BAD : WHITE, 1, s); }
	if (T.draw) T.draw(slot, l, r);
	Side &d = game.side[slot]; if (d.msgT > 0 && phase == PH_PLAY) { Col c = d.msgC; c.a = (u8)(255 * clampf(d.msgT * 2.5f, 0, 1)); fitText(F_TITLE, mid, 86, sm ? 26 : 32, r - l - 40, c, 0, d.msg); }
	for (auto &p : popups) if (p.s[0] && p.slot == slot) { float x, y; if (!worldPoint(slot, p.at, x, y)) continue; float k = p.t / 1.1f, big = p.size * (sm ? .85f : 1) * (p.t < .12f ? .6f + 4.2f * p.t : 1.1f - .1f * fminf(1, (p.t - .12f) * 8)); Col c = p.c; c.a = (u8)(255 * clampf((1 - k) * 3, 0, 1)); float w = textW(F_TITLE, big, p.s) * .5f; x = clampf(x, l + w + 8, r - w - 8); y = clampf(y - 50 * k - big * .5f, trialNow == CH_IRON ? 112 : 70, 420); if (y < 122) x = fmaxf(x, l + (sm ? 90 : 116) + w); outlined(x, y, big, c, 0, p.s); }
	if (phase == PH_COUNT && since > .4f) { int k = 3 - (int)((since - .4f) / .8f); float u = fmodf(since - .4f, .8f) / .8f; if (k > 0) { snprintf(s, sizeof s, "%d", k); float q = (sm ? 100 : 140) * (1.25f - .25f * fminf(1, u * 5)); outlined(mid, 200 - q * .5f, q, {255, 214, 120, (u8)(255 * (1 - u * u))}, 0, s); } }
	if (phase == PH_PLAY && R.out) { outlined(mid, 180, sm ? 40 : 54, BAD, 0, "You are out"); }
	else if (sign_.t > 0) { float k = sign_.all - sign_.t, q = (sm ? 60 : 90) * (k < .15f ? 1.6f - 4 * k : 1); Col c = sign_.c; c.a = (u8)(255 * clampf(sign_.t * 4, 0, 1)); float w = textW(F_TITLE, q, sign_.s), m = r - l - 30; if (w > m) q *= m / w; outlined(mid, 150 - q * .3f, q, c, 0, sign_.s); }
}
static void card() {
	const Trial &T = now(); const float in = clampf(since * 5, 0, 1), x = 70, y = 64 + 30 * (1 - in) * (1 - in), w = 500, h = 344; const ChallengeSave &S = profile.challenge;
	uiNine("paper", x, y, w, h, 30); uiPicMid("icons", T.icon, x + 58, y + 58, 62, 62, INKRED); fitText(F_TITLE, x + 100, y + 30, 48, w - 130, INKRED, -1, T.name);
	uiPicMid("motions", T.motion, x + w - 88, y + 158, 124, 124); for (int i = 0; i < 3; i++) if (T.how[i]) { uiPicMid("icons", "swords", x + 46, y + 114 + i * 36, 20, 20, INKRED); fitText(F_TEXT, x + 66, y + 101 + i * 36, 24, w - 240, INK, -1, T.how[i]); }
	if (T.seconds > 0) { uiPicMid("icons", "hourglass", x + 46, y + 222, 22, 22, INKRED); text(F_TEXT, x + 66, y + 210, 24, INK, -1, "%d seconds", (int)T.seconds); }
	if (!trialTwo) for (int i = 0; i < 4; i++) medalRow(i, S.medal[trialNow] > i, x + 82 + i * 112, y + h - 78, 42);
	else text(F_TITLE, x + w * .5f, y + h - 66, 30, INKRED, 0, "The better one wins");
	uiKeys("a Start   b Back");
}
static void bill() {
	const Trial &T = now(); const float in = clampf(since * 5, 0, 1); const ChallengeSave &S = profile.challenge; char s[64];
	if (trialTwo) {
		int d = runs[1].score - runs[0].score; bool all = stamped;
		for (int n = 0; n < 2; n++) { int sl = sideOf(n); float x = 60 + n * 270, y = 96 + 30 * (1 - in); bool won = all && (n ? d < 0 : d > 0); if (won) uiGlow(x + 6, y + 6, 238, 248); uiNine("paper", x, y, 250, 260, 30); text(F_TITLE, x + 125, y + 26, 38, n ? Col{40, 70, 140, 255} : INKRED, 0, n ? "Blue" : "Red"); text(F_TITLE, x + 125, y + 84, 70, INK, 0, "%d", (int)runs[sl].shown); if (won) { float k = clampf((since - over_) * 5, 0, 1); uiPicMid("icons", "crown", x + 125, y + 200, 74 * (2 - k), 74 * (2 - k), {190, 130, 20, (u8)(255 * k)}); } else text(F_TEXT, x + 125, y + 188, 22, INK, 0, "Best row: %d", runs[sl].bestChain); }
		fitText(F_TITLE, 320, 30, 50, 500, GOOD, 0, T.name); if (all && !d) text(F_TITLE, 320, 366, 40, GOOD, 0, "A draw"); uiKeys("a Again   b Back"); return;
	}
	const float x = 110, y = 54 + 30 * (1 - in), w = 420, h = 362; int m = medalFor(trialNow, runs[1].score); uiNine("paper", x, y, w, h, 30); fitText(F_TITLE, 320, y + 24, 40, w - 80, INKRED, 0, T.name);
	text(F_TITLE, 320, y + 68, 78, INK, 0, "%d", (int)runs[1].shown); if (T.unit) text(F_TEXT, 320, y + 146, 21, INK, 0, "%s", T.unit);
	for (int i = 0; i < 4; i++) { float mx = x + 84 + i * 84, my = y + 214; bool got = runs[1].shown >= T.medal[i]; float k = 1; if (stamped && i + 1 == m) { float t = since - over_; k = 1 + .8f * fmaxf(0, 1 - t * 6) + .05f * sinf(since * 5); } if (!got) medalPic(MED_NONE, mx, my, 58, .8f); medalPic(i + 1, mx, my, (i + 1 == m && stamped ? 84 : 58) * k, got ? 1 : .32f); text(F_TEXT, mx, my + 44, 20, got ? INK : Col{61, 33, 23, 150}, 0, "%d", (int)T.medal[i]); }
	if (stamped) {
		if (m < 4) snprintf(s, sizeof s, "%d more for %s", (int)T.medal[m] - runs[1].score, m == 3 ? "the crown" : m == 2 ? "gold" : m ? "silver" : "bronze"); else snprintf(s, sizeof s, "Nobody does it better");
		text(F_TEXT, 320, y + 284, 24, INK, 0, "%s", s); if (record_) text(F_TITLE, 320, y + 312, 32, INKRED, 0, before ? "New best!" : "First result"); else if (S.best[trialNow]) text(F_TEXT, 320, y + 314, 23, INK, 0, "Your best: %d", (int)S.best[trialNow]);
	}
	if (stamped && prize) { const float k = clampf((since - over_ - .35f) * 5, 0, 1); static int rung; if (k <= 0) rung = 0; else if (!rung) { rung = 1; play(S_COINS, .8f); } uiPicMid("things", "coin", x + w - 62, y + 40, 30 * k, 30 * k); snprintf(s, sizeof s, "+%d", prize); text(F_TITLE, x + w - 82, y + 26, 28 * k, INKRED, 1, "%s", s); }
	uiKeys("a Again   b Back");
}
static void screen() {
	if (phase == PH_CARD) card(); else if (phase == PH_RESULT) bill();
	else if (trialTwo) { for (int k = 0; k < 2; k++) { gfxView(k, 2); gfx2D(); hud(k ? 0 : 1, 320 - halfW, 320 + halfW); } gfxView(0, 1); gfx2D(); rect(318.5f, 0, 3, 480, {26, 12, 18, 255}); }
	else hud(1, 320 - halfW, 320 + halfW);
	if (phase == PH_PLAY && trialNow == CH_KNIGHT && !trialTwo) hudShouts(1);
	if (phase == PH_PLAY || phase == PH_COUNT) for (int n = 0; n < playersN(); n++) { const Pad &p = pads[game.side[sideOf(n)].pad]; if (!p.conn) { rect(uiLeft() - 40, 296, uiRight() - uiLeft() + 80, 70, {26, 12, 18, 210}); text(F_TITLE, 320, 302, 34, BAD, 0, "Remote lost"); text(F_TEXT, 320, 338, 21, WHITE, 0, "Press A on it to go on"); } }
}
static void shine(int slot) { thingsShine(); if (now().shine) now().shine(slot); }
static void solid() { if (now().solid) now().solid(); }
static void paused() { fitText(F_TEXT, 320, 404, 22, 560, DIM, 0, "Only a game played to the end counts for a medal."); }
const Mode challenge = {"Challenge", start, step, busy, NULL, screen, leave, false, solid, shine, NULL, paused};
void challengeStart(int which, int pad, int pad2) { trialNow = which; modeStart(challenge, pad, pad2); }

/* ------------------------------------------------------------------ the menu */
bool challengeMenu(const Nav &nav, float dt) {
	static int at; static bool two; static float t, moved; t += dt; moved += dt; int was = at, first = -1, second = -1;
	for (int i = 0; i < 4; i++) if (pads[i].conn) { if (nav.pad >= 0 && i == nav.pad) continue; second = second < 0 ? i : second; }
	first = nav.pad; menuMove(at, CHALLENGES, nav); if (at != was) moved = 0;
	trialNow = at; const Trial &T = trials[at]; const ChallengeSave &S = profile.challenge; const bool can = T.two && second >= 0, pair = two && can;
	if (nav.dx && can) { two = !two; play(U_MOVE); }
	if (nav.back) { play(U_BACK); return false; }
	if (nav.ok) { play(U_OK); int a = first, b = pair ? second : -1; if (b >= 0 && b < a) { int q = a; a = b; b = q; } challengeStart(at, a, b); return true; }
	menuStage(dt);
	const float L = uiLeft(), R = uiRight(); char s[64]; menuShade(-120, L + 120 + 250);
	text(F_TITLE, L + 6, 10, 46, GOOD, -1, "Challenges"); snprintf(s, sizeof s, "%d of %d", challengeMedals(MED_CROWN), (int)CHALLENGES); text(F_TITLE, R - 6, 20, 28, WHITE, 1, "%s", s); medalPic(MED_CROWN, R - 28 - textW(F_TITLE, 28, s), 36, 36);
	for (int i = 0; i < CHALLENGES; i++) { const float y = 64 + i * 41; uiButton(L, y, 292, i == at, trials[i].name, NULL, false, trials[i].icon); if (S.medal[i]) medalPic(S.medal[i], L + 260, y + 22, 34); }
	/* the sheet of the chosen one */
	const float x = R - 300, w = 300, y = 66, h = 364, m = x + w * .5f, in = clampf(moved * 6, 0, 1);
	uiNine("paper", x, y, w, h, 28); fitText(F_TITLE, m, y + 16, 36, w - 50, INKRED, 0, T.name); uiWrap(F_TEXT, m, y + 57, 21, w - 50, INK, 0, T.text);
	uiPicMid("motions", T.motion, m - 58, y + 158 + 4 * sinf(t * 3), 104 * (.8f + .2f * in), 104 * (.8f + .2f * in)); uiPicMid("icons", T.icon, m + 62, y + 158, 72, 72, INKRED);
	for (int i = 0; i < 4; i++) medalRow(i, S.medal[at] > i, x + w * (i + .5f) / 4 + (1.5f - i) * 6, y + 232, 42);
	if (S.best[at]) text(F_TITLE, m, y + 298, 27, INKRED, 0, "Your best: %d", (int)S.best[at]); else text(F_TEXT, m, y + 301, 21, INK, 0, "Not played yet");
	if (S.medal[at] < 4) snprintf(s, sizeof s, "%s pays %d gold", medalName[S.medal[at] + 1], worth[S.medal[at] + 1]); else snprintf(s, sizeof s, "All medals won"); text(F_TEXT, m, y + 327, 19, INK, 0, "%s", s);
	infoTrial(at);
	menuFoot(!can ? "stick_any Choose   a Start   b Back" : pair ? "stick_any Choose   a Start for two   pad_sides Alone   b Back" : "stick_any Choose   a Start   pad_sides Two players   b Back");
	return true;
}

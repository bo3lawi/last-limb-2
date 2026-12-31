/* Challenge "Knighthood": people kneel down to be knighted. The flat of the blade on one shoulder, then on the other, gently. Whoever swings makes a widow.
 * And now and then one of them has not come for a title. */
#include "trials.h"
#include "input.h"
#include "mind.h"
#include "mesh.h"
#include "rules.h"
#include "sound.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace knighting {
enum { COMES, KNEELS, STABS, GOES };                                  /* what somebody is doing */
static const float NEAR = 1.42f;
struct Guest { bool on, killer; int lane, st, taps, clear, voice, said;     /* clear: the blade was away from this shoulder before, so nobody becomes a knight by walking into it */ float t, wait_, blood; char name[40]; };
static Guest guest[MAXF]; static Foe folk[6]; static int count_[2], lastName; static float next_[2], over[2]; static V3 tipWas[2]; static bool told;
static const char *const first[] = {"Reginald", "Turnip", "Oswald", "Bertram", "Nob", "Humphrey", "Wat", "Godfrey", "Egbert", "Cuthbert", "Hob", "Mordecai"};
static const char *const what_[] = {"the Damp", "of the Ditch", "Two-Spoons", "the Mostly Brave", "the Loud", "of Lower Turnip", "the Unwashed", "Goosebane", "the Late", "the Second Best", "who Was There", "the Adequate", "Half-a-Horse", "the Sniffer"};
/* what they have to say, three voices: first the ones who wait, then the new knights, the last is the one who came with a dagger */
struct Word { const char *key, *text; }; static const Word waits[3][2] = {{{"n03", "Is it now? Do I say something?"}, {"n04", "Not too close to the ears."}}, {{"n09", "Take your time. I only have two knees."}, {"n10", "I've got a pie in the oven."}}, {{"n15", "This floor's freezing."}, {"n16", "Any time today."}}},
	arisen[3][3] = {{{"n01", "A knight! Me! A knight!"}, {"n02", "Wait until my mother hears."}, {"n05", "Does this come with a horse?"}}, {{"n07", "Sir. They'll have to call me sir."}, {"n08", "Sixty years I waited for that."}, {"n11", "Much obliged."}}, {{"n13", "Is that it? I'm a knight now?"}, {"n14", "The lads won't believe this."}, {"n17", "Sir me. Sounds right."}}},
	false_[3] = {{"n06", "I never wanted a title!"}, {"n12", "This is for my brother."}, {"n18", "Look a bit closer."}};
static int turn_; static void says(const Fighter &A, const Word &w) { const float t = voiceLine(w.key, A.pos + v3(0, 1.5f, 0), A.id); ::shout(A, w.text, fmaxf(t + .3f, 1.6f), t > 0 ? -2 : (int)V_BREATH); }
static float patience(int s) { return lerpf(6.5f, 3.2f, clampf(count_[s] / 16.f, 0, 1)); }
static V3 shoulder(const Fighter &A, int side) { const int b = A.c.body[side ? UARM_R : UARM_L]; return (b >= 0 && has(A.c, side ? UARM_R : UARM_L) ? bodies[b].pos : A.pos + v3(0, 1, 0)) + v3(0, .15f, 0); }
static int guestOf(int s) { for (int i = 2; i < MAXF; i++) if (guest[i].on && guest[i].lane == s && guest[i].st != GOES && alive(i)) return i; return -1; }

static void brain(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	Guest &g = guest[A.id]; const int s = g.lane; m.st = M_GUARD; m.enter = 0; w.ix = w.iy = 0; w.rate = .1f; w.e = v3(1, 0, 0); w.f = norm(v3(.18f, -.75f, -.55f)); A.target = s;
	if (A.stagger > 0 || A.fallen > 0) { mindBusy(A, D, m, w, dt); return; }
	if (g.st == COMES) { const V3 to = ahead(s, 0, 0, NEAR); mindWalk(A, m, w, to, 1.9f); if (len(v3(to.x - A.pos.x, 0, to.z - A.pos.z)) < .14f || g.t > 3) { g.st = KNEELS; g.t = 0; } }
	else if (g.st == GOES) mindWalk(A, m, w, ahead(s, g.lane == 1 || !trialTwo ? 3.4f : -3.4f, 0, NEAR + 1.6f), 2.2f);
	else if (g.st == KNEELS) { if (g.killer && g.t > g.wait_ - .35f) w.f = norm(v3(.1f, .6f, -.6f)); else w.f = norm(v3(.05f, -.9f, -.45f)); }
	else w.f = g.t < g.wait_ * .75f ? norm(v3(.15f, .95f, .2f)) : norm(v3(-.05f, .1f, -1)), w.rate = .35f;
}
void begin() {
	memset(guest, 0, sizeof guest); count_[0] = count_[1] = 0; next_[0] = next_[1] = .2f; over[0] = over[1] = 0; told = false; lastName = -1;
	static const int from[6] = {FOE_PEASANT, FOE_PEASANT, FOE_CUTTHROAT, FOE_SWORDSMAN, FOE_FOOL, FOE_DUELLIST};
	for (int i = 0; i < 6; i++) { Foe &f = folk[i]; f = foes[from[i]]; f.brain = brain; f.flags = FB_CLASSIC; f.mercy = 0; f.health = .5f; f.kit.weapon = W_DAGGER; f.kit.shield = f.look.shield = false; f.name = ""; f.hint = ""; f.mods.flags |= MF_NOFINISH; f.attacks = NULL; f.nAttacks = 0; }
	stage(placeMid, me.yaw, 4.4f); trialFov = 50; trialEye = v3(.75f, 2.15f, -1.15f); trialLook = v3(.05f, .95f, 1.45f);
}
static void done(int i) { Guest &g = guest[i]; g.st = GOES; g.t = 0; fighters[i].begging = 0; fighters[i].safe = 99; next_[g.lane] = .15f; }
static void shout(int s, const char *t, Col c, float up = 2.05f) { popup(s, ahead(s, 0, up, NEAR), c, 30, t); }

static void visit(int i, float dt) {
	Guest &g = guest[i]; Fighter &A = fighters[i]; const int s = g.lane; Runner &r = runs[s]; g.t += dt; A.stamina = 1;
	if (g.st == GOES) { if (g.t > 1.9f) { fighterGone(i); g.on = false; } return; }
	/* he was hit: that is what the other kind of challenge is for */
	const bool hurt = A.state != ALIVE || A.blood < g.blood - .02f || A.arms < 2 || A.legs < 2; g.blood = A.blood;
	if (hurt) {
		if (g.killer) { r.hits++; chain(s, true); award(s, (g.st == STABS ? 60 : 30) * factor(s), ahead(s, 0, 1.9f, NEAR), g.st == STABS ? "Assassin!" : "Lucky guess"); play(S_CHEER, .7f); }
		else { r.miss++; chain(s, false); award(s, -50, ahead(s, 0, 1.9f, NEAR), "Not like that!"); play(S_BOO, .6f); }
		g.on = false; A.begging = 0; if (A.state == ALIVE) kill(A, .1f, s, K_BY_LIMBS); next_[s] = .9f; return;
	}
	if (g.st == KNEELS) {
		A.begging = 3; A.push = v3(0, 0, 0); if (g.t < .45f || !trialOn) return; if (!g.said && g.t > 1.3f && !g.taps) { g.said = 1; if (rnd() < .6f) says(A, waits[g.voice][turn_++ % 2]); }
		if (g.killer && g.t > g.wait_) { g.st = STABS; g.t = 0; g.wait_ = lerpf(1.35f, .85f, clampf(count_[s] / 16.f, 0, 1)); A.begging = 0; A.glint = 1; shout(s, "NOT A KNIGHT!", BAD, 2.2f); playAt(S_GLINT, A.pos, 1); says(A, false_[g.voice]); inputRumble(game.side[s].pad, .2f); return; }
		/* the blade lies on a shoulder: near enough, and slow enough */
		const Fighter &P = fighters[s]; const V3 tip = P.hand + rot(P.q, v3(0, 0, -weapons[P.weapon].z1)), d = tip - P.hand; const float v = len(tip - tipWas[s]) / fmaxf(dt, .001f), l2 = dot(d, d);
		int at = -1; float best = .20f; for (int k = 0; k < 2; k++) if (!(g.taps >> k & 1)) { const V3 q = shoulder(A, k); const float u = clampf(dot(q - P.hand, d) / l2, .25f, 1), e = len(P.hand + d * u - q); if (e > .27f) g.clear |= 1 << k; if (e < best && g.clear >> k & 1) { best = e; at = k; } }
		over[s] = at >= 0 && v < 4.2f ? over[s] + dt : 0;
		if (over[s] > .05f) {
			over[s] = 0; g.taps |= 1 << at; const V3 q = shoulder(A, at); play(S_BLOCK, .55f, at ? 1.25f : 1.1f); fx(P_SPARK, 8, q, v3(0, 1, 0), 1.6f, .7f); inputRumble(game.side[s].pad, .08f); chain(s, true);
			if (g.taps == 3) {
				r.hits++; count_[s]++; const float quick = clampf(1 - g.t / patience(s), 0, 1); award(s, (30 + (int)(3 * quick) * 10) * factor(s), ahead(s, .95f, 1.45f, NEAR), NULL); char b[48]; snprintf(b, sizeof b, "Arise, %s!", g.name); popup(s, ahead(s, 0, 2.45f, NEAR), GOOD, 30, b);
				play(S_CHEER, .35f + .1f * factor(s)); says(A, arisen[g.voice][turn_++ % 3]); done(i);
			} else award(s, 10, q);
			return;
		}
		if (g.t > patience(s)) { chain(s, false); r.miss++; shout(s, "He got bored and left", DIM); done(i); }
	} else if (g.st == STABS && g.t > g.wait_) {
		award(s, -40, ahead(s, 0, 1.9f, .8f), "Stabbed"); chain(s, false); r.miss++; const Fighter &P = fighters[s]; const int b = P.c.body[CHEST]; if (b >= 0) bleed(bodies[b].pos, rot(rotY(r.yaw), v3(0, .3f, 1)), 12, 1.8f, .5f);
		play(S_STAB); voice(1, V_HIT, P.pos, s); game.side[s].shake = 1; inputRumble(game.side[s].pad, .4f); done(i);
	}
}
void step(float dt) {
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); Fighter &f = fighters[s]; f.stamina = f.blood = 1; f.pos = runs[s].at; f.push = v3(0, 0, 0); f.yaw = runs[s].yaw; f.stagger = 0; }
	for (int i = 2; i < MAXF; i++) if (guest[i].on) visit(i, dt);
	for (int n = 0; n < playersN(); n++) {
		const int s = sideOf(n); const Fighter &P = fighters[s]; tipWas[s] = P.hand + rot(P.q, v3(0, 0, -weapons[P.weapon].z1));
		if (guestOf(s) >= 0 || (next_[s] -= dt) > 0) continue;
		const int all = count_[s] + runs[s].miss; Spawn w; w.type = &folk[rand() % 6]; w.placed = true; w.at = placeClamp(ahead(s, s == 1 || !trialTwo ? -2.6f : 2.6f, 0, NEAR + 1.1f), .3f); w.yaw = runs[s].yaw + M_PI; const int i = spawn(w); if (i < 2) { arenaDrop(); next_[s] = .3f; continue; }
		Guest &g = guest[i]; g = {}; g.on = true; g.lane = s; g.st = COMES; g.killer = all > 2 && rnd() < .27f; g.wait_ = .75f + 1.1f * rnd(); g.voice = rand() % 3; minds[i].talk = 999; /* no shouts of the fight */ g.blood = fighters[i].blood; if (!trialOn) g.t = 2.2f;
		int a = rand() % 12; if (a == lastName) a = (a + 1) % 12; lastName = a; snprintf(g.name, sizeof g.name, "Sir %s %s", first[a], what_[rand() % 14]);
	}
	for (auto &g : game.side) g.msgT = 0;
}
/* where it has to go: a soft light on every shoulder that waits, and for how long he still has patience */
void shine(int slot) {
	for (int i = 2; i < MAXF; i++) { const Guest &g = guest[i]; if (!g.on || g.st != KNEELS || (trialTwo && g.lane != slot) || !alive(i)) continue; const float left = clampf(1 - g.t / patience(g.lane), 0, 1), b = .5f + .5f * sinf(g.t * 7);
		for (int k = 0; k < 2; k++) if (!(g.taps >> k & 1)) { const V3 q = shoulder(fighters[i], k); drawDrop(q, .10f + .03f * b, {255, 200, 90, 255}); circle(q, .09f + .13f * left, .014f, left < .3f ? Col{255, 90, 50, 255} : Col{255, 225, 140, 255}); } }
}
void draw(int slot, float l, float r) {
	if (trialT < 7) trialHint((l + r) * .5f, r - l, "Lay the blade on both shoulders. Slowly!"); (void)slot;
}
/* for trialbot.cpp: 0 nothing to do, 1 lay it on p, 2 strike at p */
int wants(int s, V3 *p) {
	const int i = guestOf(s); if (i < 0) return 0; const Guest &g = guest[i]; const Fighter &A = fighters[i];
	if (g.st == STABS) { *p = A.pos + v3(0, 1.25f, 0); return 2; } if (g.st != KNEELS || g.t < .3f) return 0; *p = shoulder(A, g.taps & 1 ? 1 : 0); return 1;
}
}

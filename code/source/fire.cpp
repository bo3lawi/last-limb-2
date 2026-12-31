/* Fire that spreads, see fire.h */
#include "fire.h"
#include "arena.h"
#include "fx.h"
#include "heart.h"
#include "mind.h"
#include "place.h"
#include "rules.h"
#include "sound.h"
#include <string.h>
#pragma weak arena
Blaze blazes[BLAZES]; FireCount fireCount; V3 fireTest = {0, -9, 0};
static struct { float t, near; u8 weapon; } lit[2]; static u32 burnt[3]; static float bite;
float bladeBurns(int s) { return s < 2 ? lit[s].t : 0; }
static V3 tipOf(const Fighter &A) { return A.hand + rot(A.q, v3(0, 0, -weapons[A.weapon].z1)); }
static bool onFire(const Fighter &A) { return A.armed && A.held < 0 && choosable(A.weapon) && (A.mods.fx ? A.mods.fx : A.kit.fx) == FX_FIRE; }
void fireReset() {
	if (&arena) for (int i = 0; i < arena.props; i++) if (burnt[i >> 5] >> (i & 31) & 1) arena.prop[i].gone = false;
	for (int s = 0; s < 2; s++) if (lit[s].t > 0 && fighters[s].mods.fx == FX_FIRE) fighters[s].mods.fx = FX_NONE;
	memset(burnt, 0, sizeof burnt); memset((void *)lit, 0, sizeof lit); for (auto &b : blazes) b = {}; bite = 0;
}
bool blazeAt(V3 p, int prop) { if (prop >= 0 && burnt[prop >> 5] >> (prop & 31) & 1) return false; for (auto &b : blazes) if (b.t > 0 && flat(b.p - p) < .5f) return false; for (auto &b : blazes) if (b.t <= 0) { b = {p, 16, 0, (s16)prop}; if (prop >= 0) burnt[prop >> 5] |= 1u << (prop & 31); fireCount.bales++; playAt(S_IGNITE, p, 1); return true; } return false; }
static float line(V3 a, V3 b, V3 p) { const V3 d = b - a; const float u = clampf(dot(p - a, d) / fmaxf(dot(d, d), 1e-4f), 0, 1); return len(a + d * u - p); }
/* the blade of a player in a flame */
static void blade(Fighter &A, float dt) {
	auto &L = lit[A.id]; if (A.state != ALIVE || !A.armed || A.held >= 0 || !choosable(A.weapon) || (L.t > 0 && L.weapon != A.weapon)) { if (L.t > 0 && A.mods.fx == FX_FIRE) A.mods.fx = FX_NONE; L.t = L.near = 0; return; }
	const V3 tip = tipOf(A); if (L.t > 0) { if (A.mods.fx != FX_FIRE) { L.t = 0; return; } if ((L.t -= dt) <= 0) { A.mods.fx = FX_NONE; L.t = 0; playAt(S_FREEZE, tip, .3f, 1.4f); fx(P_SMOKE, 5, tip); } }
	bool in = line(A.hand, tip, fireTest) < .28f; if (&arena) for (int i = 0; i < arena.torches && !in; i++) in = line(A.hand, tip, arena.torch[i].p + v3(0, .10f, 0)) < .24f; for (auto &b : blazes) in |= b.t > 0 && line(A.hand, tip, b.p + v3(0, .5f, 0)) < .5f;
	L.near = in ? L.near + dt : 0; if (L.near < .12f || L.t > 12 || (!L.t && (A.mods.fx || A.kit.fx))) return;
	if (L.t <= 0) { playAt(S_IGNITE, tip, .8f, 1.2f); say(A, "YOUR BLADE BURNS", SAY_GOOD); buzz(A, .12f); fireCount.lit++; } L.t = 14; L.weapon = A.weapon; A.mods.fx = FX_FIRE;
}
static void straw(V3 p) { if (&arena) for (int i = 0; i < arena.props; i++) { const ArenaProp &q = arena.prop[i]; if (!q.gone && strstr(q.name, "haybale") && len(q.x.p + v3(0, .35f, 0) - p) < .80f) blazeAt(q.x.p, i); } }
void fireStep(float dt) {
	for (int s = 0; s < 2; s++) if (fighters[s].player) blade(fighters[s], dt);
	for (auto &A : fighters) if (A.state == ALIVE) { if (onFire(A)) { straw(tipOf(A)); } if (A.status[ST_BURN] > .3f) straw(A.pos + v3(0, .4f, 0)); }
	bite -= dt; const bool now = bite <= 0; if (now) bite = .4f;
	for (auto &b : blazes) if (b.t > 0) {
		b.t -= dt; b.size += (clampf(b.t * .3f, 0, 1) - b.size) * fminf(1, .9f * dt); const V3 up = v3(0, 1.3f * b.size, 0);
		fxStream(P_FIRE, 26 * b.size, dt, b.p + v3(0, .35f, 0), up, .55f, .7f + .7f * b.size); fxStream(P_EMBER, 9 * b.size, dt, b.p + v3(0, .6f, 0), up * 1.5f, .8f); fxStream(P_SMOKE, 4 * b.size, dt, b.p + v3(0, 1.2f, 0), up, .5f, 1.3f);
		if (b.t < 4 && b.prop >= 0 && &arena) arena.prop[b.prop].gone = true;
		if (b.t <= 0) { b = {}; continue; }
		if (now && b.size > .3f) for (auto &f : fighters) if (f.state == ALIVE && f.safe <= 0 && flat(f.pos - b.p) < .55f + .45f * b.size && f.status[ST_BURN] < 1) addStatus(f, ST_BURN, 1.6f, f.lastBy);
	}
}
static const char *const hot[] = {"Fire! Fire!", "Get it off me!", "Water! Somebody!", "Not the beard!", "Hot, hot, hot!"};
bool firePanic(Fighter &A, Mind &m, Wish &w, float dt) {
	static struct { int seed; float t; V3 to; bool gave; } P[MAXF]; auto &p = P[A.id]; const int seed = heartSeed(A.id);
	if (A.status[ST_BURN] < .25f || A.fallen > 0 || A.rising > 0 || A.stagger > 0 || A.busy > 0 || A.legs < 2 || m.st != M_GUARD || seed % 5 == 0) return false;
	if (p.seed != seed || p.t > 5) { if (p.seed != seed) { shout(A, hot[seed % 5], 1.8f, -2); fireCount.panics++; } p = {seed, 0, A.pos, false}; }
	p.t += dt; m.token = false; if (flat(p.to - A.pos) < .6f || rnd() < 1.2f * dt) { const float a = rnd() * 6.283f; p.to = placeClamp(A.pos + v3(sinf(a), 0, cosf(a)) * 3.2f, .4f); }
	mindWalk(A, m, w, placeWay(A.pos, p.to), 1.3f); w.run = 1; V3 d = p.to - A.pos; float a = atan2f(-d.x, -d.z) - A.yaw; while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; w.face = false; w.yaw = clampf(a * 6, -7, 7); w.f = norm(v3(.5f + .4f * sinf(game.clock * 13), .8f, -.3f)); acts[A.id].roll = .25f * sinf(game.clock * 11);
	if (!p.gave) for (auto &o : fighters) if (o.id != A.id && o.state == ALIVE && !o.player && o.safe <= 0 && o.status[ST_BURN] <= 0 && flat(o.pos - A.pos) < .75f) { p.gave = true; addStatus(o, ST_BURN, 1.8f, A.lastBy); fireCount.spread++; break; }
	if (p.t > 1.6f + (seed >> 6 & 3) * .35f) { fireCount.rolled++; p.t = 0; knockDown(A, A.vel * .6f + v3(0, 1.2f, 0), 1.2f); clearStatus(A); fx(P_SMOKE, 8, A.pos + v3(0, .3f, 0)); }
	return true;
}

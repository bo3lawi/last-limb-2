/* Set pieces of the story: things that happen once, in one place. See story.h. */
#include "story.h"
#include "arena.h"
#include "boons.h"
#include "bosses.h"
#include "fx.h"
#include "place.h"
#include "rules.h"
#include "sound.h"
#include <string.h>

static Q qaxis(V3 a, float w) { return qexp(a * w); }
/* ---- stones that come down the pass */
static struct Stone { bool on; V3 p, v; float r; Q q; int hit; } stone[6]; static float stoneT; static int stoneN; static bool rolling;
bool setBoulders(float, bool first) {
	if (first) { rolling = true; stoneN = 0; stoneT = .6f; memset(stone, 0, sizeof stone); }
	/* it goes on until a player has come close to the top */
	return !rolling || me.pos.z > -13.5f || stoneN > 14;
}
static void stones(float dt) {
	if (rolling && (stoneT -= dt) < 0) for (Stone &s : stone) if (!s.on) {
		const float x = clampf(me.pos.x + rnd2() * 1.1f, -2.7f, 2.7f); s = {true, v3(x, 3.6f, -8.2f), v3(rnd2() * .5f, 0, -3.8f - 1.2f * rnd()), .62f + .22f * rnd(), QID, 0}; stoneT = 1.5f - .05f * fminf(stoneN, 10); stoneN++; playAt(S_STONE, s.p, .8f, .6f); break;
	}
	if (stoneN > 14 || me.pos.z > -13.5f) rolling = false;
	for (Stone &s : stone) if (s.on) {
		s.v.y -= 11 * dt; s.p += s.v * dt; if (s.p.y < s.r) { s.p.y = s.r; if (s.v.y < -2.5f) { playAt(S_FALL, s.p, .9f, .7f); dust(v3(s.p.x, .1f, s.p.z), 8, 1); } s.v.y *= -.32f; } if (s.v.z > -6.4f) s.v.z -= 1.6f * dt;
		if (fabsf(s.p.x) > 3.4f - s.r) { s.p.x = clampf(s.p.x, -3.4f + s.r, 3.4f - s.r); s.v.x *= -.8f; }
		const V3 axis = norm(v3(s.v.z, 0, -s.v.x)); s.q = qnorm(qaxis(axis, len(v3(s.v.x, 0, s.v.z)) / s.r * dt) * s.q);
		bool gone = s.p.z < -26; for (int i = 0; i < ground.blocks && !gone; i++) { const PlaceBlock &b = ground.block[i]; const float dx = s.p.x - b.x, dz = s.p.z - b.z, m = b.r + s.r * .8f; if (dx * dx + dz * dz < m * m && s.p.y < 1.4f) gone = true; }
		for (auto &f : fighters) if (f.state == ALIVE && !(s.hit >> f.id & 1) && f.dodge <= 0) {
			V3 d = f.pos - s.p; d.y = 0; if (len(d) > s.r + .24f || s.p.y > 1.9f) continue; s.hit |= 1 << f.id; if (f.safe > 0) continue;
			wound(f, f.player ? .16f : .6f, -1, K_BY_OTHER); if (f.state == ALIVE) knockDown(f, norm(v3(s.v.x, 0, s.v.z)) * 5 + v3(0, 1.5f, 0), 1); say(f, "STEP ASIDE", SAY_BAD); jolt(f, 1.6f); playAt(S_THUD, s.p, 1); buzz(f, .3f);
		}
		if (gone) { s.on = false; playAt(S_STONE, s.p, 1, .7f); dust(s.p, 18, 1.4f); fx(P_DUST, 14, s.p, v3(0, 1, 0), 2.5f, 1.2f); }
	}
}

/* ---- the arm waves */
static float waveT;
bool setWave(float, bool) { waveT = 2.6f; play(S_WHOOSH, .3f, .8f); return true; }
static void wave(float dt) {
	if (waveT <= 0 || me.state != ALIVE) return; waveT -= dt; if (waveT <= 0) return; const float k = clampf(fminf(waveT * 3, (2.6f - waveT) * 3), 0, 1), s = sinf(waveT * 9) * .5f;
	me.busy = fmaxf(me.busy, .06f); const Q Y = rotY(me.yaw); const V3 to = me.pos + rot(Y, v3(.38f + .10f * s, lerpf(1.05f, 1.72f, k), -.22f)); me.hand = lerp(me.hand, to, fminf(1, dt * 10)); me.pHand = me.hand; const V3 up = norm(rot(Y, v3(.35f * s, 1, .15f)));
	const V3 from = rot(me.q, v3(0, 0, 1)); const V3 ax = cross(from, up); const float c = clampf(dot(from, up), -1, 1); if (len(ax) > .001f) me.q = qnorm(qaxis(norm(ax), acosf(c) * fminf(1, dt * 9)) * me.q); me.pQ = me.q;
}

/* ---- four thousand arms clap */
static float clapT;
bool setClap(float, bool) { clapT = 6; play(S_APPLAUSE, .9f); return true; }
/* they come out of both walls in pairs, each pair with its own time, and go back when it is enough */
static void clapping() {
	if (clapT <= 0) return; static MeshId arm[2] = {-2, -2}; static V3 mid[2]; if (arm[0] == -2) for (int k = 0; k < 2; k++) { arm[k] = meshFind(k ? "body/man/farm_r" : "body/man/farm_l"); if (arm[k] >= 0) { V3 lo, hi; meshBounds(arm[k], lo, hi); mid[k] = v3((lo.x + hi.x) * .5f, hi.y, (lo.z + hi.z) * .5f); } }
	static const Col skins[4] = {{236, 190, 156, 255}, {206, 150, 112, 255}, {150, 100, 70, 255}, {214, 206, 176, 255}};
	for (int i = 0; i < 16; i++) {
		const float side = i & 1 ? 1 : -1, t = 6 - clapT - .06f * i, out = clampf(fminf(t * 4, clapT * 3), 0, 1); if (out <= 0) continue;
		const V3 at = v3(side > 0 ? 7.85f : -8.85f, 1.75f + .62f * (i / 2 % 3), -4.9f + .70f * (i / 2)), n = v3(-side, 0, 0), r = v3(0, 0, side); const float open = .07f + .17f * fabsf(sinf(t * (8.5f + i % 3) + i)); Paint c = PLAIN; for (auto &q : c.tint) q = skins[(i * 7 >> 1) & 3];
		for (int k = 0; k < 2; k++) if (arm[k] >= 0) { const float g = k ? 1 : -1; const V3 dir = norm(n * .62f + v3(0, .80f, 0) - r * (g * .9f * (open - .07f))), y = dir * -1, z = n * -1;      /* the arm hangs along -y in its model */
			const Q q = lookQ(z * -1, y); meshDrawScaled(arm[k], {q, at + n * (-.55f + .60f * out) + v3(0, -.3f, 0) + r * (g * open) - rot(q, mid[k] * 1.55f)}, v3(1.55f, 1.55f, 1.55f), c); }
	}
}

/* ---- Nan in the cage */
static int caged = -1; static const V3 CAGE = {-13.2f, 0, -2.6f};
bool setCage(float, bool) {
	static Foe nan; nan = foes[FOE_PEASANT]; const Portrait &p = speakers[NAN_]; auto hex = [](u32 c) { return Col{(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; }; Look &l = nan.look; l = Look(); l.set = SET_WOMAN; l.head = 5; l.hair = 6; l.build = 0; l.skin = hex(p.skin); l.hairC = hex(p.hairC); l.cloth = hex(p.cloth); l.trim = hex(p.trim); l.trousers = {92, 82, 72, 255}; l.boots = {70, 52, 42, 255};
	memset(&nan.kit, 0, sizeof nan.kit); nan.kit.weapon = W_FIST; nan.name = p.name; nan.vary = 0; nan.tribe = TR_NONE; nan.flags = 0; nan.mods.flags = MF_BYSTANDER | MF_NOFINISH; nan.brain = [](Fighter &A, Fighter *, Mind &m, Wish &w, float) { m.st = M_GUARD; w.face = false; V3 d = me.pos - A.pos; float a = atan2f(-d.x, -d.z) - A.yaw; while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; w.yaw = clampf(a * 4, -4, 4); w.f = norm(v3(.1f, .4f + .3f * sinf(game.clock * 7), -1)); w.ix = w.iy = 0; };
	Spawn s; s.type = &nan; s.team = TEAM_PLAYER; s.placed = true; s.at = CAGE; s.yaw = M_PI; caged = spawn(s); return true;
}

void setReset() { memset(stone, 0, sizeof stone); rolling = false; waveT = clapT = 0; caged = -1; }
void setStep(float dt) {
	stones(dt); wave(dt); if (clapT > 0) clapT -= dt;
	if (caged >= 0) { Fighter &f = fighters[caged]; if (f.state != ALIVE || !(f.mods.flags & MF_BYSTANDER)) caged = -1; else if (arenaCount(TEAM_ENEMY) == 0 && f.hurtAgo > 200) caged = -1; else { f.safe = 1; f.push = v3(0, 0, 0); if (len(f.pos - CAGE) > .02f) whisk(f, CAGE); } }
}
void setDraw() {
	clapping();
	if (MeshId m = meshFind("prop/boulder"); m >= 0) for (const Stone &s : stone) if (s.on) meshDrawScaled(m, {s.q, s.p}, v3(s.r, s.r, s.r));
}

/* Fury, see style.h: some seconds in which the others are slow, every clean cut severs, nothing costs breath and thrown weapons come home. */
#include "rules.h"
#include "fx.h"
#include "style.h"
Fury furies[2]; bool furyAllowed = true;
static const float LASTS = 7;

static bool enemyOfRage(const Fighter &f, bool &both) {
	bool on = false; both = false; for (int i = 0; i < 2; i++) if (furies[i].on && fighters[i].player && fighters[i].state == ALIVE && hostile(f, fighters[i])) { on = true; both |= furies[i].both; }
	return on;
}
float furyPace(const Fighter &f) { bool both; if (f.player || !enemyOfRage(f, both)) return 1; return (f.type && f.type->flags & FB_BOSS ? .78f : both ? .42f : .55f); }
void furyAdd(int s, float x) {
	if (s < 0 || s > 1 || !fighters[s].player || !furyAllowed) return;
	Fury &f = furies[s]; if (f.on) return;
	f.bar = clampf(f.bar + x * .6f, 0, 1); if (f.bar >= 1 && !f.ready) { f.ready = true; event(E_FURY_READY, s, -1, fighters[s].pos + v3(0, 1.5f, 0)); buzz(fighters[s], .15f); play(S_DRUM, .7f, 1.3f); }
}
bool furyStart(int s) {
	if (s < 0 || s > 1 || !alive(s)) return false;
	Fury &f = furies[s]; Fighter &A = fighters[s]; if (!f.ready || f.on || !furyAllowed || !upright(A) || A.busy > 0) return false;
	Fury &o = furies[1 - s]; f.on = true; f.ready = false; f.kills = 0; f.all = f.left = LASTS; f.both = false;
	if (game.coop && o.on) { f.both = o.both = true; f.all = f.left = LASTS + 2; o.left = fminf(o.left + 3, LASTS + 2); o.all = fmaxf(o.all, o.left); say(fighters[1 - s], "RAGE TOGETHER", SAY_GOOD); }
	A.stamina = 1; A.stagger = A.stun = 0; A.safe = fmaxf(A.safe, .7f); A.rush = 0; clearStatus(A);
	say(A, f.both ? "RAGE TOGETHER" : "FURY", {255, 90, 60, 255}); jolt(A, 1.5f); buzz(A, .5f); game.excite = 1; play(S_BOOM); play(S_CHEER, 1); if (!game.split) slowMotion(.3f, .45f);
	for (auto &e : fighters) if (e.state == ALIVE && hostile(e, A) && flat(e.pos - A.pos) < 3) { stagger(e, .8f); pushBack(e, norm(e.pos - A.pos) * 2.5f); }
	fx(P_RING, 1, A.pos + v3(0, .05f, 0), v3(0, 0, 0), 0, 2.2f); fx(P_EMBER, 40, A.pos + v3(0, 1, 0), v3(0, 1.5f, 0), 2.2f, 1.2f); event(E_FURY, s, -1, A.pos, f.all, f.both); return true;
}
static void over(int s) {
	Fury &f = furies[s]; Fighter &A = fighters[s]; const float r = f.both ? 6 : 3.8f; f.on = false; f.bar = 0;
	if (A.state != ALIVE) { event(E_FURY_END, s, -1, A.pos, 0); return; }
	/* the last breath of it throws everybody back */
	for (auto &e : fighters) {
		if (e.state != ALIVE || !hostile(e, A) || e.busy > 0) continue;
		V3 d = e.pos - A.pos; d.y = 0; const float l = len(d); if (l > r) continue; const float k = 1 - .5f * l / r;
		knockDown(e, norm(d) * (4.5f * k) + v3(0, 2.2f * k, 0), 1.6f, s); if (e.fallen <= 0) stagger(e, 1.2f); wound(e, .10f * k * (f.both ? 1.5f : 1), s, K_BY_BLAST);
	}
	for (auto &b : bodies) if (b.used && b.dyn && b.owner == OWN_LOOSE) { V3 d = b.pos - A.pos; float l = len(d); if (l < r) { b.asleep = false; b.still = 0; b.v += norm(d + v3(0, .4f, 0)) * ((1 - l / r) * 5); } }
	fx(P_RING, 2, A.pos + v3(0, .06f, 0), v3(0, 0, 0), 0, r * .9f); dust(A.pos + v3(0, .1f, 0), 22, 3.5f); fx(P_EMBER, 30, A.pos + v3(0, .6f, 0), v3(0, 1, 0), 3.5f, 1); play(S_BOOM, 1, .8f); jolt(A, 1.5f); buzz(A, .4f); if (!game.split) slowMotion(.35f, .3f);
	A.stamina = fmaxf(A.stamina, .6f); event(E_FURY_END, s, -1, A.pos, r);
}
void furyStep(float dt) {
	for (int s = 0; s < 2; s++) {
		Fury &f = furies[s]; Fighter &A = fighters[s]; if (!f.on) continue;
		if (A.busy <= 0) f.left -= dt;
		A.stamina = 1; if (A.rush > .5f) A.rush = lerpf(A.rush, .5f, fminf(1, 2 * dt));
		const Weapon &W = weapons[A.weapon]; V3 b = rot(A.q, v3(0, 0, -1)); fxStream(P_EMBER, 46, dt, A.hand + b * lerpf(W.z0, W.z1, rnd()), v3(0, .7f, 0), .4f, .8f); fxStream(P_FIRE, 26, dt, A.hand + b * lerpf(W.z0, W.z1, rnd()), v3(0, .5f, 0), .2f, .4f);
		if (f.left <= 0 || A.state != ALIVE) over(s);
	}
}

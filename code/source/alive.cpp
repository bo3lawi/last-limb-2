/* The arena answers, see alive.h */
#include "alive.h"
#include "arena.h"
#include "cleaner.h"
#include "fire.h"
#include "fx.h"
#include "heart.h"
#include "items.h"
#include "mind.h"
#include "rules.h"
#include "sound.h"
#include "style.h"
#include <string.h>
#pragma weak arena
Gaze gaze[2]; Crow crows[CROWS]; AliveCount aliveCount;
bool aliveAll;
static bool stands_() { return aliveAll || (&arena && arena.seats >= 4); }
static bool there(int b, u16 serial) { return b >= 0 && bodies[b].used && bodies[b].serial == serial; }
/* the nearest enemy who still means it */
static float danger(const Fighter &A) { float d = 99; for (auto &o : fighters) if (o.state == ALIVE && hostile(A, o) && !heartRests(o.id) && !heartKneels(o.id)) d = fminf(d, flat(o.pos - A.pos)); return d; }

/* ------------------------------------------------------------------ looking round */
bool lockOff[2];
bool roams(const Fighter &A) { return A.player && A.id < 2 && game.mode == G_OPEN && !game.stand && !drill.on && (lockOff[A.id] || danger(A) > (gaze[A.id].hold > 0 ? 5.5f : 7.5f)); }
bool gazeKeys(Fighter &A, bool left, bool right, bool up, bool down, float dt, float &turn) {
	if (A.id > 1) return false;
	Gaze &g = gaze[A.id]; g.hold -= dt; const bool free = roams(A);
	if (!free) { /* in a fight he only glances down, as long as the key is held */
		g.hold = 0; const float to = down ? 1 : 0; g.tilt += clampf(to - g.tilt, -5 * dt, 5 * dt); return down;
	}
	if (left || right || up || down) g.hold = 2.5f;
	if (left != right) turn = left ? 2.1f : -2.1f;
	if (up != down) g.tilt = clampf(g.tilt + (down ? 1.9f : -1.9f) * dt, -.7f, 1); else if (g.hold <= 0 && flat(A.vel) > 1.2f) g.tilt += clampf(-g.tilt, -.9f * dt, .9f * dt);      /* walking on, he looks ahead again */
	return left || right || up || down;
}

/* ------------------------------------------------------------------ on the point */
static struct Spit { s16 body = -1; u16 serial; Q turn; float at, t, up, whip; bool shown; s16 near = -1; } spits[2];
static u16 shownTo;
static V3 point(const Fighter &A) { return A.hand + rot(A.q, v3(0, 0, -weapons[A.weapon].z1)); }
static bool sharp(const Fighter &A) { const Weapon &W = weapons[A.weapon]; return A.held < 0 && !A.offhand && (W.kind == K_EDGE || W.kind == K_POINT) && W.z1 > .5f && !(W.flags & (WF_CHAIN | WF_LOOSE)); }
/* a piece that hangs on no trunk */
static bool loosePart(int i) {
	const Body &b = bodies[i]; if (!b.used || b.owner != OWN_LOOSE || b.hidden || b.fade > 0 || b.bone < HEAD || b.bone > SHIN_R || b.gen > 2) return false;
	int todo[8] = {i}, n = 1; for (int k = 0; k < n; k++) { if (bodies[todo[k]].bone <= CHEST) return false; for (auto &j : joints) if (j.used && (j.a == todo[k] || j.b == todo[k])) { const int o = j.a == todo[k] ? j.b : j.a; bool known = false; for (int q = 0; q < n; q++) known |= todo[q] == o; if (!known && n < 8) todo[n++] = o; } }
	return true;
}
int spitted(const Fighter &A) { return A.id < 2 && there(spits[A.id].body, spits[A.id].serial) && bodies[spits[A.id].body].owner == OWN_HELD ? spits[A.id].body : -1; }
bool spitPut(Fighter &A, int i) {
	if (A.id > 1 || spitted(A) >= 0 || !loosePart(i)) return false;
	Spit &s = spits[A.id]; Body &b = bodies[i]; const V3 f = rot(A.q, v3(0, 0, -1)); s = Spit(); s.body = i; s.serial = b.serial; s.turn = conj(A.q) * b.q; s.at = weapons[A.weapon].z1 - (b.bone == HEAD ? .10f : .08f);
	b.owner = OWN_HELD; b.dyn = b.asleep = false; b.fade = 0; b.v = b.w = v3(0, 0, 0); b.pos = A.hand + f * s.at; A.stained = 1; aliveCount.spits++;
	playAt(S_STAB, b.pos, .9f); playAt(S_SPLAT, b.pos, .5f, .8f); bleed(b.pos, v3(0, .4f, 0), 6, .5f, .4f); buzz(A, .15f); return true;
}
static void letSlip(Spit &s, V3 v) { Body &b = bodies[s.body]; b.owner = OWN_LOOSE; b.dyn = true; b.asleep = false; b.still = b.age = 0; b.v = v; b.w = v3(rnd2(), rnd2(), rnd2()) * 5; b.hold = 6; b.cool = .25f; s.body = -1; }
void spitDrop(Fighter &A, V3 v) { if (spitted(A) >= 0) { letSlip(spits[A.id], v); playAt(S_SPLAT, point(A), .4f, 1.2f); } else if (A.id < 2) spits[A.id].body = -1; }
static const char *const dread[] = {"That's a head.", "I know that face.", "Put him down!", "No. No, no, no.", "He's looking at me!", "I want to go home."};
/* held up for all to see: the stands love it, they do not */
static void shows(Fighter &A, int body) {
	if (bodies[body].serial == shownTo) return;
	int n = 0, mad = -1; for (auto &o : fighters) if (o.state == ALIVE && hostile(A, o) && heartSeed(o.id) && !heartRests(o.id) && !heartKneels(o.id) && flat(o.pos - A.pos) < 10) {
		if (mad < 0 && heartScare(o.id, .30f)) { mad = o.id; continue; }      /* one of them had loved him */
		if (++n <= 2) shout(o, dread[(heartSeed(o.id) + n) % 6], 2.2f, V_BREATH); }
	if (!n && mad < 0 && !stands_()) return;
	shownTo = bodies[body].serial; aliveCount.scares++; if (stands_()) { play(S_CHEER_BIG, .8f); game.excite = 1; styles[A.id].favour = fminf(1, styles[A.id].favour + .12f); }
	if (n) say(A, "THEY ARE AFRAID", SAY_GOOD);
}
static void spitStep(Fighter &A, float dt) {
	Spit &s = spits[A.id]; const V3 f = rot(A.q, v3(0, 0, -1)); const Weapon &W = weapons[A.weapon]; int i = spitted(A);
	if (A.state != ALIVE || A.fallen > 0 || A.busy > 0 || !A.armed || !sharp(A)) { if (i >= 0) letSlip(s, A.vel); s.body = -1; s.near = -1; }
	else if (i >= 0) {
		Body &b = bodies[i]; const V3 out = cross(A.w, f * s.at); s.t += dt;
		s.whip = len(out) > 8.5f && s.t > .35f ? s.whip + dt : 0;
		if (s.whip > .045f) { /* flung off */
			const Fighter *D = targetOf(A); V3 v = norm(out) * clampf(len(out) * .8f, 9, 15); const V3 from = A.hand + f * s.at;
			if (D && D->state == ALIVE && aside(A, D->pos) < .7f && dot(out, facing(A)) > 0) v = aimThrow(from, D->pos + v3(0, 1.25f * D->c.size, 0), D->vel * .8f, len(v), 9.8f);
			const int part = s.body; s.body = -1; aliveCount.flings++; if (itemThrow(A, b.bone == HEAD ? W_HEAD : W_LIMB, from, v, weapons[b.bone == HEAD ? W_HEAD : W_LIMB].fly * A.mods.thrown * A.might, part) < 0) { s.body = part; letSlip(s, v); }
			play(S_WHOOSH, .8f, .8f); playAt(S_SPLAT, from, .6f); event(E_THROW, A.id, -1, from, len(v), b.bone == HEAD ? W_HEAD : W_LIMB, norm(v)); return;
		}
		b.q = qnorm(A.q * s.turn); b.pos = A.hand + f * s.at; b.v = b.w = v3(0, 0, 0); b.fade = 0; b.hold = 6; if (rnd() < dt * 1.5f) bleed(b.pos, v3(0, -.3f, 0), 1, .3f, .2f);
	} else { /* the point goes down into something that lies there */
		int near = -1; if (f.y < -.42f && len(A.w) * W.z1 < 6 && A.grab <= 0 && danger(A) > 2.4f) { const V3 t = A.hand + f * W.z1; float best = 9;
			for (int k = 0; k < MAXBODY; k++) { const Body &b = bodies[k]; if (!b.used || b.owner != OWN_LOOSE || b.bone < HEAD || b.bone > SHIN_R || len(b.v) > 3) continue; const V3 d = t - b.pos; const float l = dot(d, d); if (l > .16f || l > best) continue;
				const V3 q = toLocal(b, t); const float m = .07f; if (q.x < b.lo.x - m || q.x > b.hi.x + m || q.y < b.lo.y - m || q.y > b.hi.y + m || q.z < b.lo.z - m || q.z > b.hi.z + m || !loosePart(k)) continue; best = l; near = k; } }
		s.t = near >= 0 && near == s.near ? s.t + dt : 0; s.near = near; if (near >= 0 && s.t > .14f) spitPut(A, near);
	}
	/* on the point or in the fist: high up */
	i = spitted(A); if (i < 0 && A.held >= 0) i = A.held;
	const bool high = i >= 0 && bodies[i].used && bodies[i].bone == HEAD && f.y > .55f && bodies[i].pos.y > 1.75f && len(A.w) < 4; s.up = high ? s.up + dt : 0; if (s.up > .35f && s.up - dt <= .35f) shows(A, i);
}

/* ------------------------------------------------------------------ the wounded hold on */
static struct Grip { int id = -1, seed; float t, all; V3 at; } grip[2]; static const char *const beg[] = {"Take me home.", "Don't leave me here.", "Not like this.", "Tell her I was brave.", "Help me. Help me up."};
static void gripStep(Fighter &A, float dt) {
	Grip &g = grip[A.id];
	if (g.id < 0) {
		if (!upright(A) || A.dodge > 0) return;
		for (auto &o : fighters) if (o.state == ALIVE && heartState(o.id) == HE_DRAG && heartSeed(o.id) != g.seed && o.arms > 0 && o.fallen <= 0 && flat(o.pos - A.pos) < 1.0f) {
			g.seed = heartSeed(o.id); if (g.seed >> 4 & 1) continue; g.id = o.id; g.t = 0; g.all = 2.8f; g.at = A.pos; shout(o, beg[g.seed % 5], 2.6f, V_PLEASE); say(A, "KICK TO GET FREE", SAY_BAD); play(S_CLOTH, .8f); buzz(A, .2f); aliveCount.grabs++; return; }
		return;
	}
	Fighter &o = fighters[g.id]; g.t += dt; const bool off = o.state != ALIVE || heartSeed(g.id) != g.seed || A.state != ALIVE || A.dodge > 0 || A.kick > .1f || o.arms < 1 || g.t > g.all; if (off) { if (A.kick > .1f && o.state == ALIVE) stagger(o, .6f); g.id = -1; return; }
	heartWait(g.id); V3 d = A.pos - g.at; d.y = 0; if (len(d) > .28f) { A.pos = placeClamp(g.at + norm(d) * .28f, .3f); g.at += norm(d) * (.25f * dt); if (rnd() < dt * 6) buzz(A, .05f); }
}

/* ------------------------------------------------------------------ crows */
static float crowT; static bool outside_() { return aliveAll || (&arena && !strstr(arena.name, "crypt") && !strstr(arena.name, "forge") && !strstr(arena.name, "throne")); }
static float disturbed(V3 p) { float d = 99; for (auto &f : fighters) if (f.state == ALIVE && f.fallen <= 0) d = fminf(d, flat(f.pos - p) - (len(f.vel) > 2.4f ? 1.1f : 0)); return d; }
static void takeOff(Crow &c, V3 from) { V3 d = c.p - from; d.y = 0; d = len(d) > .05f ? norm(d) : v3(sinf(c.seed), 0, cosf(c.seed)); d = rot(rotY(rnd2() * .7f), d); c.st = CR_UP; c.t = 0; c.v = d * 2.6f + v3(0, 3.0f + rnd(), 0); playAt(S_CLOTH, c.p, .5f, 1.5f + .3f * rnd()); aliveCount.scattered++; }
static void crowStep(float dt) {
	if (!outside_()) return;
	if ((crowT -= dt) <= 0) { crowT = 1.5f + 2 * rnd();
		int free = -1, about = 0; for (int i = 0; i < CROWS; i++) { if (crows[i].st == CR_AWAY) free = i; else about++; }
		int b = -1, seenN = 0; for (int i = 0; i < MAXBODY; i++) { const Body &o = bodies[i]; if (o.used && o.owner == OWN_LOOSE && !o.hidden && o.fade <= 0 && (o.bone == CHEST || o.bone == PELVIS || o.bone == HEAD) && len(o.v) < .3f && o.pos.y < .6f && (o.asleep || o.age > 5) && disturbed(o.pos) > 3.6f) { bool taken = false; for (auto &c : crows) taken |= c.st != CR_AWAY && c.body == i; if (!taken && rnd() * ++seenN < 1) b = i; } }
		if (free >= 0 && b >= 0 && about < CROWS) { Crow &c = crows[free]; c = Crow(); c.st = CR_COMES; c.seed = rnd() * 6.283f; c.body = b; c.serial = bodies[b].serial; const float a = rnd() * 6.283f; c.flap = rnd() * 6; c.yaw = a + M_PI;
			/* on the ground beside him, never in him, in a wall or in another crow; it comes down from above, inside the walls */
			V3 at = bodies[b].pos; bool room = false; for (int k = 0; k < 8 && !room; k++) { const float w = c.seed + k * .785f; at = bodies[b].pos + v3(sinf(w), 0, cosf(w)) * .62f; at.y = .01f; const V3 q = placeClamp(at, .25f); room = flat(q - at) < .02f && placeHazard(at, .2f) < 0;
				for (int i = 0; i < MAXBODY && room; i++) if (const Body &o = bodies[i]; o.used && !o.hidden && o.owner == OWN_LOOSE && flat(o.pos - at) < .22f) room = false;
				for (auto &q : crows) if (&q != &c && q.st != CR_AWAY && q.st != CR_UP && len(q.goal - at) < .55f) room = false; }
			if (room) { c.goal = at; const V3 from = placeClamp(at + v3(sinf(a), 0, cosf(a)) * 4.5f, .4f); c.p = v3(from.x, 9, from.z); } else c.st = CR_AWAY; } }
	for (auto &c : crows) {
		if (c.st == CR_AWAY) continue;
		c.t += dt;
		if (c.st == CR_UP) { c.v.y += .6f * dt; c.v += v3(c.v.x, 0, c.v.z) * (.8f * dt); c.p += c.v * dt; c.flap += 24 * dt; c.yaw = atan2f(c.v.x, c.v.z); if (c.p.y > 9 || c.t > 4) c.st = CR_AWAY; }
		else if (!there(c.body, c.serial) || bodies[c.body].fade > 0) takeOff(c, c.p + v3(.1f, 0, 0));
		else {
			const Body &o = bodies[c.body]; auto turnTo = [&](V3 d, float k) { float t = atan2f(d.x, d.z) - c.yaw; t -= 2 * M_PI * floorf(t / (2 * M_PI) + .5f); c.yaw += t * fminf(1, k * dt); };
			if (c.st == CR_COMES) { /* a glide that gets flatter and slower, the last bit straight down */
				const V3 d = c.goal - c.p; const float l = len(d), side = flat(d); if (disturbed(c.goal) < 2.6f && l < 6) { takeOff(c, c.goal); continue; }
				const V3 want = side > .15f ? v3(d.x, d.y + fminf(.6f, side * .5f), d.z) : d; c.v = c.v + (norm(want) * fminf(5, .45f + l * 1.5f) - c.v) * fminf(1, 6 * dt); c.p += c.v * dt; if (c.p.y < c.goal.y) c.p.y = c.goal.y;
				if (side > .3f) turnTo(d, 6); else turnTo(o.pos - c.p, 5); c.flap += (l > 3 ? 11 : 19) * dt; if (l < .10f || c.t > 9) { c.st = l < .4f ? CR_EATS : CR_AWAY; c.t = 0; if (c.st == CR_EATS) { c.p = c.goal; aliveCount.landed++; } } }
			else { turnTo(o.pos - c.p, 3); c.peck = fmaxf(0, sinf(c.t * 7 + c.seed)) * (sinf(c.t * .9f + c.seed) > -.2f ? 1 : 0); if (disturbed(c.p) < 1.9f + .5f * sinf(c.seed) || flat(o.pos - c.goal) > 1.1f) for (auto &q : crows) if (q.st == CR_EATS && len(q.p - c.p) < 2.5f) { V3 from = c.p; float best = 99; for (auto &f : fighters) if (f.state == ALIVE && flat(f.pos - q.p) < best) { best = flat(f.pos - q.p); from = f.pos; } takeOff(q, from); } }
		}
		/* a blade finds them too */
		for (int s = 0; s < 2; s++) if (const Fighter &A = fighters[s]; A.player && A.state == ALIVE && len(A.w) > 7) { const V3 f = rot(A.q, v3(0, 0, -1)), d = c.p + v3(0, .1f, 0) - A.hand; const float u = clampf(dot(d, f), 0, weapons[A.weapon].z1); if (len(d - f * u) < .16f) { static const Col black = {34, 32, 42, 255}; fx(P_LEAF, 9, c.p, v3(0, 1.2f, 0), 1.6f, 1, &black); bleed(c.p, v3(0, 1, 0), 3, .5f, .5f); playAt(S_SLICE, c.p, .6f, 1.5f); c.st = CR_AWAY; aliveCount.crowsKilled++; } }
	}
}

/* ------------------------------------------------------------------ all of it */
void aliveReset() { cleanerReset(); fireReset(); for (auto &s : spits) s = Spit(); for (auto &g : grip) g = Grip(); for (auto &g : gaze) g = Gaze(); for (auto &c : crows) c = Crow(); shownTo = 0; crowT = 6; }
void aliveStep(float dt, float wdt) {
	if (game.mode != G_OPEN) return;
	for (int s = 0; s < 2; s++) if (Fighter &A = fighters[s]; A.player && A.state != DOWN) { spitStep(A, dt); gripStep(A, wdt); }
	crowStep(wdt); cleanerStep(wdt); fireStep(wdt);
}

/* ------------------------------------------------------------------ for pictures */
void aliveShow(int what) {
	Fighter &A = fighters[1]; Fighter *D = NULL; float b = 99; for (auto &f : fighters) if (f.state == ALIVE && hostile(A, f) && flat(f.pos - A.pos) < b) { b = flat(f.pos - A.pos); D = &f; }
	auto before = [&](V3 p, float far) { V3 d = p - placeHeart; d.y = 0; d = len(d) > .3f ? norm(d) : v3(0, 0, 1); A.pos = placeClamp(p - d * far, .35f); const V3 t = p - A.pos; A.yaw = atan2f(-t.x, -t.z); };
	SYS_Report("LL show %d\n", what);
	if (what == 0) { for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { cutOff(f, f.id & 1 ? HEAD : FARM_L, 1, rightOf(A)); if (f.state == ALIVE) kill(f, .1f, 1, K_BY_CRUSH); } }
	else if (what == 1) cleanerCall();
	else if (what == 8 && D) { for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY && f.id != D->id) kill(f, .1f, 1, K_BY_CRUSH); heartTry(D->id, HC_BROKEN, HE_KNEEL); before(D->pos, 2.4f); }
	else if (what == 2) { for (int i = 0; i < MAXBODY; i++) if (bodies[i].used && bodies[i].bone == HEAD && spitPut(A, i)) break; }
	else if (what == 3 && D) { D->pos = placeClamp(A.pos + facing(A) * 2.2f, .35f); D->yaw = A.yaw + 1.2f; cutOff(*D, THIGH_L, 1, rightOf(A)); if (D->state == ALIVE) { heartTry(D->id, HC_BROKEN, HE_DRAG); before(D->pos, 1.9f); } }
	else if (what == 4) blazeAt(placeClamp(A.pos + facing(A) * 2.4f + rightOf(A) * 1.2f, .4f));
	else if (what == 5) { if (cleaner() >= 0) before(fighters[cleaner()].pos, 2.4f); }
	else if (what == 6) { for (int i = 0; i < MAXBODY; i++) if (const Body &o = bodies[i]; o.used && o.owner == OWN_LOOSE && o.bone == CHEST && !o.hidden) { for (int k = 0; k < 3; k++) { Crow &c = crows[k]; c = Crow(); c.st = k < 2 ? CR_EATS : CR_COMES; c.seed = k * 2.1f; c.yaw = k * 2; c.serial = o.serial; c.body = i; c.goal = o.pos + v3(sinf(k * 1.4f + .6f), 0, cosf(k * 1.4f + .6f)) * .62f; c.goal.y = .01f; c.p = c.goal + v3(0, .9f * (k == 2), 0); } before(o.pos, 2.1f); break; } }
	else if (what == 7 && D) { addStatus(*D, ST_BURN, 5, 1); before(D->pos, 3); }
}

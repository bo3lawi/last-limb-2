/* Things on the ground and in the air: weapons that were dropped or thrown, arrows, stones, bottles, bombs, limbs. */
#include "rules.h"
#include "style.h"
#include "fx.h"

Item items[MAXITEM];
static const float FALLS = 9.8f, ARROW_FALLS = 2.5f, TAKE = 1.2f;        /* pull on what flies, m/s2; how far a hand reaches down, m */
static const Q ALONG = {-.70710678f, 0, 0, .70710678f};                  /* the solid of a weapon stands along y, its blade points along -z */

static bool small(int w) { return w == W_KNIFE || w == W_HATCHET || w == W_BOTTLE || w == W_BOMB || w == W_ROCK; }   /* goes into the left hand */
static bool bodyThere(int b, u16 serial) { return b >= 0 && bodies[b].used && bodies[b].serial == serial; }
Xf itemXf(const Item &t) {
	if (t.mode == IT_LIES) { const Body &b = bodies[t.body]; return {b.q * conj(ALONG), toWorld(b, -b.org)}; }
	if (t.mode == IT_STICKS && t.in >= 0) { const Body &b = bodies[t.in]; return {b.q * t.turn, toWorld(b, t.at)}; }
	return {t.q, t.pos};
}
static const char *partName(int b) { static const char *n[BONES] = {"Trunk", "Trunk", "Head", "Arm", "Arm", "Arm", "Arm", "Leg", "Leg", "Leg", "Leg", "Helmet", "Shield"}; return n[bodies[b].bone]; }
const char *inHand(const Fighter &f) { return f.held >= 0 ? partName(f.held) : weapons[f.weapon].name; }

/* ------------------------------------------------------------------ coming and going */
void itemFree(int i) {
	Item &t = items[i]; if (t.mode == IT_LIES && bodyThere(t.body, t.serial)) bodyFree(t.body);
	if (t.mode == IT_FLIES && t.part >= 0 && bodyThere(t.part, t.serial) && bodies[t.part].owner == OWN_HELD) { Body &b = bodies[t.part]; b.owner = OWN_LOOSE; b.dyn = true; b.asleep = false; b.hold = 4; }
	t.mode = IT_NONE;
}
void itemsClear() { for (int i = 0; i < MAXITEM; i++) if (items[i].mode) itemFree(i); }
static int slot() {
	int best = -1; float a = -1;
	for (int i = 0; i < MAXITEM; i++) {
		const Item &t = items[i]; if (!t.mode) return i;
		float v = t.age + (t.weapon == W_ARROW ? 60 : 0); if (t.mode != IT_FLIES && v > a) { a = v; best = i; }
	}
	if (best >= 0) itemFree(best);
	return best;
}
/* gives it a solid of its own that falls and lies like everything else */
static bool lay(Item &t, V3 v, V3 w) {
	int n = (int)(&t - items), o = bodyNew(); if (o < 0) { t.mode = IT_NONE; return false; }
	const Weapon &W = weapons[t.weapon]; Body &b = bodies[o]; const Col c = {120, 120, 130, 255};
	bool ball = W.z1 < .2f; float back = ball ? .05f : W.twoHanded ? .30f : .08f, thick = ball ? .055f : .022f, wide = fmaxf(thick, ball ? .055f : .03f + W.edge * .6f);
	int p = t.weapon == W_SHIELD ? polyPrism(M_WOOD, 8, v3(0, -.03f, 0), .26f, .26f, v3(0, .03f, 0), .26f, .26f, c, c) : polyPrism(W.kind == K_EDGE || W.kind == K_POINT ? M_STEEL : M_WOOD, 4, v3(0, -back, 0), thick * 1.41f, wide * 1.41f, v3(0, fmaxf(W.z1, .06f), 0), thick * 1.41f, wide * 1.41f, c, c);
	if (p < 0) { b.used = false; t.mode = IT_NONE; return false; }
	b.poly[b.np++] = p; b.bone = THING; b.hidden = true; b.item = n; b.dyn = true; b.pos = t.pos; b.q = qnorm(t.q * ALONG); b.v = v; b.w = w; b.hold = 6; bodyFinish(o, 900);
	t.mode = IT_LIES; t.body = o; t.serial = b.serial; t.in = -1; return true;
}
int itemNew(int weapon, V3 pos, Q q, V3 v, V3 w) {
	if (weapon == W_FIST || weapon == W_LIMB || weapon == W_HEAD || weapon == W_SHIELD) return -1;
	int i = slot(); if (i < 0) return -1;
	items[i] = Item(); Item &t = items[i]; t.weapon = weapon; t.count = 1; t.by = t.team = -1; t.part = t.body = t.in = -1; t.pos = pos; t.q = q; t.fuse = -1;
	return lay(t, v, w) ? i : -1;
}
void itemsScatter(const u8 *weapon, int n) {
	for (int i = 0; i < n; i++) {
		V3 p = v3(0, 0, 0); for (int k = 0; k < 8; k++) { float a = rnd() * 6.283f, r = placeR * (.35f + .6f * rnd()); p = placeClamp(placeMid + v3(sinf(a) * r, 0, cosf(a) * r), .4f); if (placeHazard(p, .5f) < 0) break; }
		int k = itemNew(weapon[i], p + v3(0, .25f, 0), rotY(rnd() * 6.283f)); if (k >= 0 && small(weapon[i]) && weapon[i] == W_KNIFE) items[k].count = 4;
	}
}

/* ------------------------------------------------------------------ throwing */
V3 aimThrow(V3 from, V3 to, V3 toV, float speed, float drop) {
	float t = len(to - from) / speed; V3 p = to;
	for (int i = 0; i < 2; i++) { p = to + toV * t; t = fmaxf(.02f, len(p - from) / speed); }
	return (p - from) * (1 / t) + v3(0, .5f * drop * t, 0);
}
static float falls(const Item &t) { return t.weapon == W_ARROW ? ARROW_FALLS : FALLS; }
/* points along its way, or turns over and over */
static bool straight(const Item &t) { const Weapon &W = weapons[t.weapon]; return t.weapon == W_ARROW || (W.kind == K_POINT && t.weapon != W_KNIFE); }
static void spin(Item &t) {
	V3 d = norm(t.v), side = cross(d, v3(0, 1, 0)); side = len(side) > .1f ? norm(side) : v3(1, 0, 0); const Weapon &W = weapons[t.weapon];
	if (straight(t)) { t.q = lookQ(d, v3(0, 1, 0)); t.w = v3(0, 0, 0); }
	else if (t.weapon == W_SHIELD) { const V3 up = norm(cross(side, d)); t.q = lookQ(up.y < 0 ? up * -1 : up, d); t.w = up * 20; }      /* flat, its face to the sky */
	else if (W.flags & WF_LOOSE) t.w = side * -6 + v3(rnd2(), rnd2(), rnd2()) * 5;
	else { t.q = lookQ(d, v3(0, 1, 0)); t.w = side * -(W.z1 > .7f ? 11.f : 19.f); }        /* edge first, handle over blade */
}
int itemThrow(Fighter &A, int weapon, V3 from, V3 v, float power, int part) {
	int i = slot(); if (i < 0) return -1;
	items[i] = Item(); Item &t = items[i]; t.mode = IT_FLIES; t.weapon = weapon; t.count = 1; t.by = A.id; t.team = A.team; t.part = part; t.body = t.in = -1; t.pos = from; t.v = v; t.power = power;
	t.fuse = weapon == W_BOMB ? 1.5f : -1; t.fx = weapons[weapon].fx; t.stained = A.stained; spin(t);
	if (part >= 0) { t.serial = bodies[part].serial; bodies[part].owner = OWN_HELD; bodies[part].dyn = false; t.q = A.q; }
	return i;
}
int itemShoot(Fighter &A, V3 from, V3 v) {
	int i = itemThrow(A, W_ARROW, from, v, weapons[W_ARROW].fly * A.might * A.mods.thrown); if (i >= 0) { items[i].fx = A.mods.fx ? A.mods.fx : A.kit.fx; play(S_WHOOSH, .7f, 1.7f); event(E_THROW, A.id, -1, from, len(v), W_ARROW, norm(v)); }
	return i;
}
/* a tomato meets somebody, a blade or the ground */
static void burst(int i, V3 v) {
	Item &t = items[i]; static const Col red = {214, 44, 30, 255}; fx(P_BLOOD, 12, t.pos, v * .15f, 1.8f, .8f, &red); fx(P_LEAF, 2, t.pos, v3(0, .5f, 0), 1); play(S_SPLAT, .6f, 1.6f); t.mode = IT_NONE;
}
/* thrown weapons come back by themselves: a gift, or fury */
static bool homes(const Fighter &A, int weapon) { return (A.player && weapons[weapon].flags & WF_RETURN) || A.mods.flags & MF_THROW_STAY || (A.player && A.id < 2 && furies[A.id].on); }
/* it has hit something and falls down there, or what is left of it */
static void drop(int i, V3 v) {
	Item &t = items[i]; if (t.weapon == W_TOMATO) { burst(i, v); return; }
	if (t.weapon == W_BOTTLE) { chips(t.pos, norm(v), 12, {120, 190, 130, 255}); play(S_CLANG, .5f, 2.2f); event(E_BREAK, t.by, -1, t.pos, 0, W_BOTTLE); t.mode = IT_NONE; return; }
	if (t.part >= 0) { if (bodyThere(t.part, t.serial)) { Body &b = bodies[t.part]; b.v = v; b.w = v3(rnd2(), rnd2(), rnd2()) * 6; b.cool = .2f; } itemFree(i); return; }
	Fighter *A = t.by >= 0 ? &fighters[t.by] : NULL;
	if (A && A->state == ALIVE && homes(*A, t.weapon) && t.weapon != W_ARROW && t.weapon != W_BOMB && !t.returned) { t.home = true; t.age = 0; return; }
	lay(t, v, t.w * .4f);
}
static void stick(int i, int in, V3 at, V3 dir) {
	Item &t = items[i]; const Weapon &W = weapons[t.weapon];
	if (t.home || (t.by >= 0 && fighters[t.by].state == ALIVE && homes(fighters[t.by], t.weapon) && t.weapon != W_ARROW)) { drop(i, dir * -2); return; }
	t.q = lookQ(norm(dir), v3(0, 1, 0)); t.pos = at - norm(dir) * (W.z1 * .82f); t.mode = IT_STICKS; t.in = in; t.v = t.w = v3(0, 0, 0); t.age = 0;
	if (in >= 0) { const Body &b = bodies[in]; t.serial = b.serial; t.at = toLocal(b, t.pos); t.turn = conj(b.q) * t.q; }
	else { play(S_BONK, .5f, 1.6f); event(E_STICK, t.by, -1, at, 0, t.weapon, dir); }
}
int itemPelt(int weapon, V3 from, V3 v) {
	int i = slot(); if (i < 0) return -1;
	items[i] = Item(); Item &t = items[i]; t.mode = IT_FLIES; t.weapon = weapon; t.count = 1; t.by = t.team = t.part = t.body = t.in = -1; t.fuse = -1; t.pos = from; t.v = v; t.q = lookQ(norm(v), v3(0, 1, 0)); spin(t); return i;
}
int itemStuck(int weapon, u8 fx, int body, V3 pos, Q q) {
	int i = slot(); if (i < 0) return -1;
	items[i] = Item(); Item &t = items[i]; const Body &b = bodies[body]; t.weapon = weapon; t.fx = fx; t.count = 1; t.by = t.team = t.body = t.part = -1; t.fuse = -1; t.stained = 1;
	t.mode = IT_STICKS; t.in = body; t.serial = b.serial; t.pos = pos; t.q = q; t.at = toLocal(b, pos); t.turn = conj(b.q) * q; return i;
}
static void explode(int i) { Item &t = items[i]; V3 at = t.pos; int by = t.by; t.mode = IT_NONE; blast(at + v3(0, .15f, 0), 2.6f, 11 * (by >= 0 ? fighters[by].mods.thrown : 1), by); }

/* somebody strikes it out of the air, or it runs into a shield. true: it is somewhere else now */
static bool stopped(int i, V3 p0, V3 p1) {
	Item &t = items[i];
	for (auto &D : fighters) {
		if (D.state != ALIVE || D.id == t.by || D.team == t.team || !upright(D) || !D.armed) continue;
		V3 d = p1 - D.pos; d.y = 0; if (len(d) > 2.6f) continue;
		const Weapon &V = weapons[D.weapon]; float u, v, sp = len(D.w); V3 f = rot(D.q, v3(0, 0, -1)), g;
		bool loose = V.flags & WF_LOOSE; float wide = D.player && sp > 5 ? .24f : .07f;
		/* one clean swing at the right moment finds everything that comes from the front within the length of the blade */
		V3 to = lerp(p0, p1, .5f) - (D.pos + v3(0, 1.2f, 0)); const bool bat = D.player && sp > 6 && D.arc > .25f && D.rush < 1 && len(to) < V.z1 + .5f && dot(norm(to), facing(D)) > .5f && dot(t.v, to) < 0;
		if (!loose && D.stun <= 0 && (apart(p0, p1, D.hand + f * .05f, D.hand + f * V.z1, u, v, g) < wide || bat) && (sp > 2.5f || D.player)) {
			V3 at = lerp(p0, p1, u); sparks(at, 9); play(S_CLANG, .8f, 1.5f); game.hitstop = .03f; buzz(D, .15f); event(E_DEFLECT, D.id, t.by, at, sp, t.weapon);
			bool good = D.player && ((sp > 8 && D.rush < 1) || D.mods.flags & MF_RETURN) && t.by >= 0 && fighters[t.by].state == ALIVE && t.part < 0;
			int by = t.by; t.pos = at; t.by = D.id; t.team = D.team; t.warned = false; t.age = 0;
			if (good) {
				Fighter &o = fighters[by]; t.v = aimThrow(at, o.pos + v3(0, 1.25f * o.c.size, 0), o.vel, fmaxf(15, len(t.v) * 1.1f), falls(t)); t.power *= 1.6f; spin(t); t.returned = true;
				say(D, "SENT BACK", SAY_GOOD); game.excite = fmaxf(game.excite, .7f); play(S_CHEER, .5f, 1.1f); event(E_RETURN, D.id, by, at, sp, t.weapon, norm(t.v));
			} else { say(D, "STRUCK AWAY", SAY_GOOD); if (t.weapon == W_BOMB) { t.v = facing(D) * 6 + v3(0, 3, 0); return true; } t.w = v3(rnd2(), rnd2(), rnd2()) * 12; drop(i, cross(D.w, at - D.hand) * .4f + v3(rnd2(), 1.5f, rnd2())); }
			return true;
		}
	}
	return false;
}
static void hitBody(int i, int id, V3 at, Mat mat) {
	Item &t = items[i]; const Weapon &W = weapons[t.weapon]; Body &o = bodies[id]; Fighter *D = o.owner >= 0 ? &fighters[o.owner] : NULL; Fighter *A = t.by >= 0 ? &fighters[t.by] : NULL;
	V3 dir = norm(t.v), v = t.v; float sp = len(v);
	if (t.weapon == W_TOMATO) { t.pos = at; burst(i, v * -1); if (D && D->player) { say(*D, "BOO", SAY_BAD); jolt(*D, .5f); buzz(*D, .1f); wobble(D->c, o.bone, at, v * .3f); } return; }
	if (D && shieldAt(*D, at) && dot(shieldFront(*D), dir) < 0) { /* a shield on the Nunchuk */
		play(S_BONK, .9f, 1.2f); sparks(at, 4); buzz(*D, .15f); jolt(*D, .3f); D->stamina = fmaxf(0, D->stamina - t.power * .008f); say(*D, "BLOCKED", SAY_GOOD); event(E_SHIELD, t.by, D->id, at, t.power, t.weapon, dir);
		t.pos = at - dir * .1f; if (t.weapon == W_BOMB) { t.v = v * -.25f; t.by = -1; t.team = -1; } else drop(i, v * -.15f + v3(0, 1, 0));
		return;
	}
	if (t.weapon == W_BOMB) { t.pos = at; explode(i); return; }
	float power = t.power * clampf(sp / 12, .5f, 1.3f); if (o.bone == SHIELD) power *= 1.4f;
	bool stab = W.kind == K_POINT, live = D && D->state == ALIVE; V3 n = norm(cross(rot(t.q, v3(0, 0, -1)), v)); if (len(cross(rot(t.q, v3(0, 0, -1)), v)) < .5f) n = norm(cross(dir, v3(0, 1, .1f)));
	Blow b = {t.by, &W, power, at, v, n, A && A->player, stab, false, true, 1, 1, 0, 1, sp, t.fx, 1, 0, 0};
	t.through++; if (live) event(E_THROWN, t.by, D->id, at, power, t.weapon, dir);
	/* a stone or a bottle on the head makes the weak lie down for a moment */
	if (live && W.kind == K_BLUNT && !D->player && (o.bone == HEAD || o.bone == HELMET || t.part >= 0) && weightOf(*D) > .85f) knockDown(*D, dir * 1.6f, .9f, t.by); else if (live) stagger(*D, W.kind == K_BLUNT ? .8f : .5f);
	bool through = hurt(b, D, id, mat); t.pos = at;
	if (through) { t.v = v * .55f; t.power *= .6f; if (t.through < 3) return; }
	const bool there = bodies[id].used; const Mat m = there && bodies[id].np ? polys[bodies[id].poly[0]].mat : M_STEEL;
	if (!through && there && W.flags & WF_STICK && (mat == M_FLESH || mat == M_WOOD || (m == M_FLESH && stab)) && bodies[id].bone != HELMET) { t.stained = 1; stick(i, id, at + dir * (stab ? .10f : .05f), dir); return; }
	drop(i, v * -.12f + v3(rnd2(), 1.2f, rnd2()));
}
static void fly(int i, float dt) {
	Item &t = items[i]; const Weapon &W = weapons[t.weapon];
	if (t.part >= 0 && !bodyThere(t.part, t.serial)) { t.mode = IT_NONE; return; }
	if (t.fuse > 0 && (t.fuse -= dt) <= 0) { explode(i); return; }
	if (t.home) { /* on its way back */
		Fighter &A = fighters[t.by]; V3 d = A.hand - t.pos; float l = len(d); t.v = d * (17 / fmaxf(l, .1f)); t.q = qnorm(qexp(v3(0, 22 * dt, 0)) * t.q);
		if (A.state != ALIVE || t.age > 2.5f) { t.home = false; t.returned = true; drop(i, t.v * .2f); return; }
		if (l < .45f) {
			int w = t.weapon; if (w == W_SHIELD) { if (A.noShield && mayShield(A)) { A.noShield = false; A.shieldKind = t.kind; A.shieldAt = -1; t.mode = IT_NONE; buzz(A, .1f); play(S_BONK, .4f, 1.4f); } else { t.home = false; t.returned = true; drop(i, v3(0, 1, 0)); } return; }
			if (small(w) && (A.kit.off == w || A.knives == 0) && (A.knives > 0 || A.weapon != W_FIST)) { A.kit.off = w; A.knives++; t.mode = IT_NONE; }
			else if (A.weapon == W_FIST) { u8 fx = t.fx; t.mode = IT_NONE; giveWeapon(A, w, fx); buzz(A, .1f); play(S_CLANG, .4f, 1.4f); }
			else { t.home = false; t.returned = true; drop(i, v3(0, 1, 0)); }
			return;
		}
		t.pos += t.v * dt; return;
	}
	t.v.y -= falls(t) * dt; V3 p0 = t.pos, p1 = p0 + t.v * dt; if (straight(t)) t.q = lookQ(norm(t.v), v3(0, 1, 0)); else t.q = qnorm(qexp(t.w * dt) * t.q);
	V3 f = rot(t.q, v3(0, 0, -1)); if (stopped(i, p0, p1 + (straight(t) ? f * W.z1 : v3(0, 0, 0)))) return;
	/* the way of its middle and the length of the thing itself */
	int best = -1; float b0 = 2; V3 at = p1; Mat bm = M_FLESH; const float reach = len(p1 - p0) + W.z1 + .3f;
	for (int k = 0; k < MAXBODY; k++) {
		const Body &o = bodies[k]; if (!o.used || o.owner < 0 || o.cool > 0 || (o.owner == t.by && !(t.team < 0 && t.age > .3f))) continue;
		Fighter &D = fighters[o.owner]; if (D.team == t.team || D.safe > 0 || D.state == DOWN) continue;
		V3 d = o.pos - p1; float r = reach + len(o.hi); if (dot(d, d) > r * r) continue;
		float a, b; Mat m; bool hit = false; V3 x = p1;
		if (bodySegment(o, p0, p1, a, b, m)) { hit = true; x = lerp(p0, p1, a); }
		else { V3 q0 = p1 + f * W.z0, q1 = p1 + f * W.z1; if (bodySegment(o, q0, q1, a, b, m)) { hit = true; x = lerp(q0, q1, straight(t) ? a : (a + b) * .5f); a += 1; } }
		if (!hit || a >= b0) continue;
		if (D.dodge > 0) { if (D.player && !D.perfect) perfectDodge(D, t.by); continue; }
		b0 = a; best = k; at = x; bm = m;
	}
	if (best >= 0) { hitBody(i, best, at, bm); return; }
	float h; V3 n; V3 tip = p1 + (straight(t) ? f * (W.z1 * .9f) : v3(0, 0, 0));
	if (placeHit(p0, tip, h, n)) {
		t.pos = lerp(p0, tip, h); bool ground = n.y > .5f;
		if (t.weapon == W_BOMB) { V3 v = t.v; float vn = dot(v, n); t.v = (v - n * (vn * 1.45f)) * .55f; t.pos += n * .03f; t.w *= .5f; if (ground && fabsf(t.v.y) < .6f) t.v.y = 0; return; }
		if (ground && !bodyFloor(t.pos)) { t.pos = p1; if (t.pos.y < -6) itemFree(i); return; }
		if (W.flags & WF_STICK && t.part < 0) stick(i, -1, t.pos + norm(t.v) * .06f, t.v); else { V3 v = t.v; drop(i, (v - n * (dot(v, n) * 1.3f)) * .4f); }
		return;
	}
	t.pos = p1; if (t.part >= 0) { Body &b = bodies[t.part]; b.pos = t.pos; b.q = t.q; b.v = t.v; }
	if (t.age > 6 || flat(t.pos - placeMid) > 45) itemFree(i);   /* over the walls and away */
}
void itemsStep(float dt) {
	int lying = 0; for (auto &t : items) lying += t.mode == IT_LIES;
	for (int i = 0; i < MAXITEM; i++) {
		Item &t = items[i]; if (!t.mode) continue;
		t.age += dt;
		if (t.mode == IT_FLIES) { fly(i, dt); continue; }
		if (t.mode == IT_LIES) {
			if (!bodyThere(t.body, t.serial)) { t.mode = IT_NONE; continue; }
			if (lying < 16 && t.weapon != W_ARROW) bodies[t.body].hold = 1;      /* weapons stay when the dead have to go */
			if (t.weapon == W_ARROW && t.age > 8) itemFree(i);
			if (t.fuse > 0 && (t.fuse -= dt) <= 0) { t.pos = bodies[t.body].pos; bodyFree(t.body); explode(i); }
			continue;
		}
		if (t.in >= 0 && !bodyThere(t.in, t.serial)) t.mode = IT_NONE;
		else if (t.weapon == W_ARROW && t.in < 0 && t.age > 10) t.mode = IT_NONE;
	}
}

/* ------------------------------------------------------------------ into the hand */

/* a piece that hangs on no trunk */
static bool apartFrom(int b) {
	s16 todo[16]; int n = 0, k = 0; todo[n++] = b;
	while (k < n) {
		int a = todo[k++]; if (bodies[a].bone <= CHEST) return false;
		for (auto &j : joints) if (j.used && (j.a == a || j.b == a)) { int o = j.a == a ? j.b : j.a; bool known = false; for (int i = 0; i < n; i++) known |= todo[i] == o; if (!known && n < 16) todo[n++] = o; }
	}
	return true;
}
/* a shield goes to the left arm, but only when nothing is there and the weapon leaves it free */
static bool wantsShield(const Fighter &f) { return f.player && f.noShield && !drill.on && mayShield(f); }
static bool free_(const Item &t) { return t.age > .35f && !(weapons[t.weapon].flags & WF_GOOD) && (t.mode == IT_LIES || (t.mode == IT_STICKS && (t.in < 0 || bodies[t.in].owner == OWN_LOOSE))) && t.weapon != W_ARROW && !(t.weapon == W_BOMB && t.fuse > 0); }
V3 itemPlace(int n) { return n < 0 ? v3(0, 0, 0) : n >= PART ? bodies[n - PART].pos : itemXf(items[n]).p; }
int itemNear(const Fighter &f, const char **what) {
	int best = -1; float least = 9; V3 from = f.pos + facing(f) * .4f;
	auto look = [&](int n, V3 p, float worse) { V3 d = p - from; float up = p.y; d.y = 0; float l = len(d); if (l > TAKE - fminf(worse, 0) || up > 1.9f || l + worse >= least) return; least = l + worse; best = n; };
	for (int i = 0; i < MAXITEM; i++) if (items[i].mode && free_(items[i]) && (items[i].weapon != W_SHIELD || wantsShield(f))) { const Xf x = itemXf(items[i]); V3 m = x.p + rot(x.q, v3(0, 0, -weapons[items[i].weapon].z1 * .4f)), a = m - from, b = x.p - from; a.y = b.y = 0; look(i, len(a) < len(b) ? m : x.p, items[i].weapon == W_SHIELD ? -.3f : small(items[i].weapon) ? .1f : 0); }
	for (int i = 0; i < MAXBODY; i++) {
		const Body &b = bodies[i]; if (!b.used || b.owner != OWN_LOOSE || b.hidden || b.fade > 0 || b.bone < HEAD || b.bone > SHIELD || b.gen > 2 || len(b.v) > 2.5f) continue;
		const float worse = b.bone == SHIELD && wantsShield(f) ? -.3f : .45f; V3 d = b.pos - from; d.y = 0; if (len(d) + worse >= fminf(least, TAKE + worse) || !apartFrom(i)) continue;
		look(PART + i, b.pos, worse);
	}
	if (what && best >= 0) {
		if (best < PART) *what = weapons[items[best].weapon].name;
		else *what = partName(best - PART);
	}
	return best;
}
bool itemTake(Fighter &f, int n) {
	if (n < 0 || !upright(f) || !f.armed || f.grab > 0) return false;
	V3 low = facing(f) * -.4f + rightOf(f) * .5f + v3(0, .6f, 0);
	if ((n >= PART ? bodies[n - PART].bone == SHIELD && bodies[n - PART].used && bodies[n - PART].owner == OWN_LOOSE : items[n].weapon == W_SHIELD) && wantsShield(f)) {
		if (n < PART) { if (!items[n].mode || !free_(items[n])) return false; f.shieldKind = items[n].kind; for (auto &o : fighters) if (o.shieldAt == n) o.shieldAt = -1; itemFree(n); } else { f.shieldKind = itemShieldKind ? itemShieldKind(n - PART) : 0; bodyFree(n - PART); f.shieldAt = -1; }
		f.noShield = false; f.grab = .28f; play(S_BONK, .5f, 1.3f); buzz(f, .1f); event(E_PICK, f.id, -1, f.pos + v3(0, 1, 0), 0, W_SHIELD); return true;
	}
	if (n < PART && items[n].weapon == W_SHIELD) return false;
	if (n >= PART) {
		int b = n - PART; if (!bodies[b].used || bodies[b].owner != OWN_LOOSE) return false;
		if (bodies[b].bone >= UARM_L && bodies[b].bone <= SHIN_R) for (auto &j : joints) if (j.used && (j.a == b || j.b == b)) { const int o = j.a == b ? j.b : j.a; if (bodies[o].used && bodies[o].owner == OWN_LOOSE && (bodies[o].bone == FARM_L || bodies[o].bone == FARM_R || bodies[o].bone == SHIN_L || bodies[o].bone == SHIN_R)) { b = o; break; } }     /* a whole arm or leg: by the wrist or the ankle */
		dropWeapon(f, low); f.held = b; Body &o = bodies[b]; o.owner = OWN_HELD; o.dyn = o.asleep = false; o.fade = 0; f.weapon = o.bone >= UARM_L && o.bone <= SHIN_R ? W_LIMB : W_HEAD; f.stained = 0; f.kit.fx = FX_NONE;
	} else {
		Item t = items[n]; if (!t.mode || !free_(t)) return false;
		if (small(t.weapon)) { /* a handful for the left hand */
			if (f.knives > 0 && f.kit.off != t.weapon) { int k = itemNew(f.kit.off, f.hand, QID, low); if (k >= 0) items[k].count = f.knives; f.knives = 0; }
			f.kit.off = t.weapon; f.knives = (u8)fminf(9, f.knives + t.count); itemFree(n);
		} else { itemFree(n); dropWeapon(f, low); giveWeapon(f, t.weapon, t.fx); f.stained = t.stained; }
	}
	f.grab = .28f; f.dull = fmaxf(f.dull, .2f); play(S_CLANG, .45f, 1.3f); buzz(f, .1f); event(E_PICK, f.id, -1, f.hand, 0, n >= PART ? f.weapon : items[n].weapon); return true;
}
void shieldBack(Fighter &f) {
	if (f.shieldAt < 0) return; const Item &t = items[f.shieldAt];
	const bool his = t.mode && t.weapon == W_SHIELD && t.whose == f.id; if (his) { const V3 p = itemPlace(f.shieldAt); if (p.y > -1 && flat(p - f.pos) < 16) return; itemFree(f.shieldAt); }
	f.shieldAt = -1; if (f.noShield && f.state == ALIVE) { f.noShield = false; say(f, "SHIELD BACK", SAY_GOOD); play(S_BONK, .4f, 1.5f); }
}
int itemWeapon(const Fighter &f, float far) {
	int best = -1;
	for (int i = 0; i < MAXITEM; i++) {
		const Item &t = items[i]; if (!t.mode || !free_(t) || !choosable(t.weapon)) continue;
		bool taken = false; for (auto &o : fighters) taken |= o.state == ALIVE && o.id != f.id && !o.player && minds[o.id].want == i;
		if (taken || (!f.player && minds[f.id].given == i && game.clock < minds[f.id].givenT)) continue;
		float d = flat(itemPlace(i) - f.pos); if (d < far) { far = d; best = i; }
	}
	return best;
}

/* ------------------------------------------------------------------ the picture, as long as there is no better one */
void itemsDraw() {
	for (auto &t : items) {
		if (!t.mode || t.part >= 0) continue;
		if (t.mode == IT_STICKS && t.in >= 0 && !bodyThere(t.in, t.serial)) continue;
		if (t.mode == IT_LIES && !bodyThere(t.body, t.serial)) continue;
		Xf x = itemXf(t);
		if (!inView(x.p, 1.7f)) continue;
		if (t.weapon == W_SHIELD) { if (itemShield) itemShield(t, x); continue; }
		drawWeapon(t.weapon, x, t.stained); if (weapons[t.weapon].dual) drawWeapon(t.weapon, {x.q * rotX(.25f), x.p + v3(.05f, .02f, .05f)}, t.stained);
		if (weapons[t.weapon].flags & WF_CHAIN) { V3 a = x.p + rot(x.q, v3(0, 0, -CHAIN_AT)), b = a + rot(x.q, v3(0, .14f, -CHAIN * .8f)); b.y = fmaxf(t.mode == IT_LIES ? BALL : b.y, BALL); drawChain(a, b, t.stained); }
	}
}
void itemsShadow() {}

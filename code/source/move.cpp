/* Weapon, walking and pose: how the wishes of a fighter become movement. */
#include "rules.h"
#include "dress.h"
#include "solid.h"
#include "heart.h"
#include "kin.h"

bool shieldAllowed = true;
/* What armour costs. The usual helmet is the measure, bare heads are a little quicker. */
static float load(const Kit &k) {
	float w = 0; for (int i = A_CHEST; i < ARMORS; i++) w += armorSets[k.armor[i]].weight * (i == A_CHEST ? 1 : .35f);
	return w;
}
static float burden(const Kit &k) { return (k.armor[A_HELM] ? 1 : 1.03f) * (1 - load(k)); }
static float stuffy(const Kit &k) { return (k.armor[A_HELM] ? 1 : 1.07f) * (1 - 1.75f * load(k)); }

/* ------------------------------------------------------------------ the weapon */
/* pulls the blade towards where it is wanted, in the world */
static void steer(Fighter &A, Q goal, V3 gw, float fr, float follow, float dt) {
	if (A.dull > 0) A.dull -= dt;
	if (A.stuck > 0) { A.stuck -= dt; fr *= human(A) ? .22f : .4f; if (!weapons[A.weapon].heavy) fr = fminf(fr, 26); }
	for (int i = 0; i < 5; i++) {
		float h = dt / 5;
		V3 e = qlog(goal * conj(A.q));
		A.w += (e * (fr * fr) + (gw * follow - A.w) * (2 * fr)) * h;
		float l = len(A.w); if (l > 45) A.w *= 45 / l;
		A.q = qnorm(qexp(A.w * h) * A.q);
	}
}
/* one swing lasts until the direction turns round or the blade slows down; returns how fast it turns */
/* what makes it wild is how quickly one swing follows the other: a cut every half second is a fight, five a second is shaking */
static float pace[MAXF][2];
float restedFor(const Fighter &f) { return pace[f.id][0]; }
static float swing(Fighter &A, float dt) {
	pace[A.id][A.offhand] += dt;
	const Weapon &W = weapons[A.weapon];
	V3 bl = A.w - rot(A.q, v3(0, 0, -1)) * dot(A.w, rot(A.q, v3(0, 0, -1)));
	float s = len(bl); A.knock = fmaxf(s, A.knock * expf(-3 * dt));
	bool flies = W.flags & WF_CHAIN && !A.offhand && len(A.ballV - A.vel) > 4;        /* the ball is still on its way */
	if ((s < 2.2f || dot(bl, A.lastAxis) < 0) && !flies) {
		if (A.whooshed && !boxes(A)) { A.stamina -= .07f * W.tire * A.mods.cost; A.rush = fminf(A.rush + (W.heavy ? .12f : .06f) + .46f * clampf((.50f - pace[A.id][A.offhand]) / .18f, 0, 1), 1.8f); pace[A.id][A.offhand] = 0; if (A.charged && !A.offhand) { A.charged = false; A.charge = 0; } }
		A.arc = 0; A.whooshed = false; A.through = 0; if (A.stuck <= 0 && A.bounce <= 0) A.blocked = false;
	}
	if (!A.player) A.rush = 0;   /* a knight never flails, his mind paces him */
	A.rush = fmaxf(0, A.rush - (A.rush > .9f ? .3f : .6f) * dt); if (A.bounce > 0) A.bounce -= dt;   /* a crowd wants more swings than a duel */
	A.lastAxis = bl; A.arc += s * dt;
	if (s > 8 && A.arc > .5f && !A.whooshed) {
		A.whooshed = true; if (boxes(A)) return s;
		play(S_WHOOSH, clampf(s * .045f, .2f, .9f), (W.heavy ? .7f : 1) * (.8f + s * .02f)); event(E_SWING, A.id, -1, A.hand, s, A.weapon);
	}
	return s;
}
/* the ball of a flail: hangs on its chain, flies on when the handle stops */
void chainStep(Fighter &A, float dt) {
	V3 at = v3(0, 0, -CHAIN_AT), was = A.pHand + rot(A.pQ, at), now = A.hand + rot(A.q, at), tv = (now - was) * (1 / fmaxf(dt, .001f)); A.pTip = was; A.pBallQ = A.ballQ;
	if (len(A.ball - now) > 1.5f) { A.ball = now + v3(0, -CHAIN, 0); A.ballV = v3(0, 0, 0); }
	float h = dt / 4;
	for (int i = 1; i <= 4; i++) {
		V3 tip = lerp(was, now, i / 4.f); A.ballV.y -= 9.8f * h; A.ballV *= 1 - .7f * h; A.ball += A.ballV * h;
		V3 d = A.ball - tip; float l = len(d); if (l <= CHAIN) continue;
		V3 n = d * (1 / l); A.ball = tip + n * CHAIN; float vn = dot(A.ballV - tv, n); if (vn > 0) A.ballV -= n * vn;
	}
	if (A.ball.y < BALL) { A.ball.y = BALL; A.ballV.y = fabsf(A.ballV.y) * .3f; }
	float l = len(A.ballV); if (l > 22) A.ballV *= 22 / l;
	A.ballQ = qfromto(v3(0, 0, -1), A.ball - now);
}
/* where the hand is when the blade points along f, as he sees it: the hand travels with the direction of the blade */
static V3 armAt(V3 f, bool left, float reach, float size) { return v3(left ? -.10f : .10f, 1.27f, -.02f) * size + norm(v3(f.x * .85f, f.y * .75f - .1f, f.z * .55f - .75f)) * reach; }
/* A blade that points back lies over the shoulder of its own hand, or beside the hip when it points down: the arm is folded then. By the rule above the hand would go
 * over to the other side of the head as soon as the blade leans a little that way. 0: the blade is in front, nothing changes there. For people only: minds have their own ways */
static float folded(V3 f) { const float k = clampf((f.z - .05f) / .75f, 0, 1); return k * k * (3 - 2 * k); }
static V3 atShoulder(V3 f, bool left, float size) { const float up = clampf((f.y + .6f) * 2, 0, 1); return v3(left ? -.27f : .27f, lerpf(.98f, 1.50f, up), -.10f) * size; }
/* Which shoulder? Both hold the blade nearly the same way, and the remote knows only that. But they are reached on different ways: over the own shoulder the point goes up and
 * over the head, to the other one it goes round the far side, with the arm in front of the chest. 1: the far shoulder. Decided while the point passes from front to back, then kept */
static float acrossNow(const Fighter &A, V3 f, float dt) {
	const float side = A.lefty ? f.x : -f.x; float to = A.across > .5f ? 1 : 0;
	if (f.z < .15f) to = side > (A.across > .5f ? .52f : .62f) ? 1 : 0; else if (side < -.15f) to = 0; else if (side > .80f) to = 1;
	const float step = dt * 9; return clampf(to, A.across - step, A.across + step);
}
/* goal and turning speed are given relative to where the fighter looks */
void moveWeapon(Fighter &A, Q goal, V3 gw, float thrust, float dt) {
	const Act &X = acts[A.id]; const bool round = !human(A) && !X.led && fabsf(X.turn) > .05f;      /* a blow turned him round, and his blade goes with him */
	const Weapon &W = weapons[A.weapon]; Q Y = rotY(A.yaw + (round ? X.turn : 0)); const float size = A.c.size; if (round) A.dull = fmaxf(A.dull, .06f);
	goal = Y * goal; gw = rot(Y, gw);
	if (human(A) && !boxes(A) && thrust > .03f && A.target >= 0 && fighters[A.target].state == ALIVE) { /* the point finds its man: a push that is aimed nearly right is turned a little towards the middle of him, the further the arm goes out the more */
		const Fighter &T = fighters[A.target]; const V3 d = norm(T.pos + v3(0, (1.22f - T.drop) * T.c.size, 0) - A.hand), g = rot(goal, v3(0, 0, -1)); const float off = acosf(clampf(dot(d, g), -1, 1));
		const float k = clampf((thrust - .03f) / .10f, 0, 1) * (W.kind == K_POINT ? .75f : .5f) * clampf((.42f - off) / .14f, 0, 1); if (off > .01f && k > 0) goal = qnorm(qexp(norm(cross(g, d)) * (off * k)) * goal);
	}
	A.pHand = A.hand; A.pQ = A.q; solidWant(A);
	float weak = (W.twoHanded && A.arms < 2 ? .6f : 1) * (A.stagger > 0 && !human(A) ? .5f : 1);
	/* being tired makes a heavy weapon heavier; a sword always stays in your hand and only cuts worse */
	float fr = (W.heavy ? W.freq * builds[A.kit.build].handle * (.55f + .45f * fminf(1, A.stamina * 4)) : human(A) ? W.freq : 45) * weak, follow = W.heavy ? W.follow : human(A) ? 1 : .9f;
	if (A.stun > 0) { A.stun -= dt; A.dull = fmaxf(A.dull, .05f); fr = fminf(fr, 13); follow = .3f; }
	if (A.fallen > 0 || A.rising > 0) A.dull = fmaxf(A.dull, .08f);
	steer(A, goal, gw, fr, follow, dt);
	/* the arm: the hand travels with the direction of the blade */
	V3 f = rot(conj(Y) * A.q, v3(0, 0, -1));
	V3 h = armAt(f, A.lefty, A.reach + thrust * W.lunge, size); const float back = human(A) ? folded(f) : 0; if (human(A)) A.across = acrossNow(A, f, dt);
	if (back > 0) { V3 far = atShoulder(f, !A.lefty, size); far.x *= 1.05f; far.y -= .06f * size; far.z -= .12f * size; h = lerp(h, lerp(atShoulder(f, A.lefty, size), far, A.across), back); }
	h.y -= A.drop;
	if (human(A)) { /* the remote cannot tell how high it is held: a blade held still across the body, tip a little up, means the guard above the head, hand out to one side */
		float high = len(A.w) < 3 && f.y > .08f && f.y < .75f ? .40f * clampf((fabsf(f.x) - .6f) * 5, 0, 1) * (1 - back) : 0;
		A.lift = lerpf(A.lift, high, fminf(1, (high > 0 ? 9 : 14) * dt)); h.y += A.lift; h.x -= (f.x > 0 ? 1.3f : -1.3f) * A.lift;
	}
	h.x += A.room * size; if (A.player) charging(A, f, dt);
	h.y = fmaxf(h.y, .12f);
	A.hand = A.pos + rot(Y, h);
	{ /* a push counts like a swing, or poking wildly would cost nothing */
		float v = (thrust - A.pThrust) / fmaxf(dt, .001f);
#ifdef LL_DEBUG
		static float top; if (human(A)) { top = fmaxf(top, v); if (v < .1f && top > .3f) { SYS_Report("LL thrust peaked at %.2f m/s\n", top); top = 0; } }
#endif
		if (v > JAB_AT && !A.jab) { A.luck = rnd(); A.jab = A.shove = true; if (human(A)) SYS_Report("LL push, %.1f m/s\n", v); }
		if (v < .2f && A.jab && boxes(A)) A.jab = false;
		if (v < .2f && A.jab) { A.jab = false; A.stamina -= .06f * W.tire * A.mods.cost; A.rush = fminf(A.rush + .4f, 1.8f); }
	}
	A.pThrust = thrust;
	if (W.flags & WF_CHAIN) chainStep(A, dt);
	float s = swing(A, dt);
	const Build &B = builds[A.kit.build]; float air = B.stamina * stuffy(A.kit) * A.mods.breath * (A.charge > 0 ? .4f : 1) * (A.run > .5f ? .3f : 1);
	for (int i = 0; i < STATUSES; i++) if (A.status[i] > 0) air *= statusKinds[i].breath;
	if (boxes(A)) punchStep(A, gw, dt);
	float was = A.stamina;
	A.stamina += (.24f * air - fmaxf(0, s - 5) * .034f * W.tire * A.mods.cost * (W.heavy ? 2 - B.handle : 1)) * dt * (human(A) || s < 5 ? 1 : .5f);
	A.stamina = clampf(A.stamina, 0, 1);
	if (was > .06f && A.stamina <= .06f) event(E_TIRED, A.id, -1, A.pos);
}

/* The second sword. Rules that know one blade are used for it by putting it in the place of the first for a moment. */
void swapOff(Fighter &A) {
	Blade b = {A.hand, A.pHand, A.q, A.pQ, A.w, A.lastAxis, A.arc, A.stuck, A.dull, A.rush, A.bounce, A.whooshed, A.blocked, A.pThrust, A.jab}, &o = A.off;
	A.hand = o.hand; A.pHand = o.pHand; A.q = o.q; A.pQ = o.pQ; A.w = o.w; A.lastAxis = o.lastAxis; A.arc = o.arc; A.stuck = o.stuck; A.dull = o.dull; A.rush = o.rush; A.bounce = o.bounce; A.whooshed = o.whooshed; A.blocked = o.blocked; A.pThrust = o.pThrust; A.jab = o.jab;
	o = b; A.offhand = !A.offhand; if (A.player && A.offW != A.weapon) { int w = A.weapon; A.weapon = A.offW; A.offW = w; }
}
/* a second remote moves the left blade exactly as the first one moves the right */
static void leftBlade(Fighter &A, const Pad &p, float dt) {
	swapOff(A); const Weapon &W = weapons[A.weapon]; const Q Y = rotY(A.yaw);
	A.pHand = A.hand; A.pQ = A.q; solidWant(A); steer(A, Y * p.q, rot(Y, rot(p.q, p.w)), A.stun > 0 ? 13 : W.freq, A.stun > 0 ? .3f : 1, dt);
	const V3 f = rot(conj(Y) * A.q, v3(0, 0, -1)); V3 h = lerp(armAt(f, true, A.reach + p.thrust * W.lunge, A.c.size), atShoulder(f, true, A.c.size), folded(f)); h.y = fmaxf(h.y - A.drop, .12f); A.hand = A.pos + rot(Y, h);
	const float v = (p.thrust - A.pThrust) / fmaxf(dt, .001f); if (v > JAB_AT && !A.jab) { A.luck = rnd(); A.jab = true; } if (v < .2f && A.jab) { A.jab = false; A.stamina -= .05f * W.tire * A.mods.cost; A.rush = fminf(A.rush + .4f, 1.8f); }
	A.pThrust = p.thrust; const float s = swing(A, dt); A.stamina = clampf(A.stamina - fmaxf(0, s - 5) * .022f * W.tire * A.mods.cost * dt, 0, 1);
	swapOff(A);
}
void moveOff(Fighter &A, float dt) {
	const Weapon &R = weapons[A.weapon]; const Pad *left = leftPad(A); const bool dirk = left && game.side[A.id].leftHas == LH_DAGGER && !R.twoHanded && !R.dual && A.held < 0;
	bool was = A.two; A.two = (R.dual || dirk) && A.arms == 2 && A.state != DOWN && A.fallen <= 0; A.offW = R.dual ? A.weapon : W_DAGGER;
	if (!A.two) return;
	if (left) {
		if (!was) { A.off = Blade(); A.off.hand = A.off.pHand = A.pos + v3(0, 1.1f, 0); A.off.q = A.off.pQ = rotY(A.yaw) * left->q; A.off.dull = .2f; }
		leftBlade(A, *left, dt); return;
	}
	Q Y = rotY(A.yaw), g; V3 h, gw = v3(0, 0, 0); float fr = 24;
	const Pad &p = pads[human(A) ? A.pad : 0]; Mind &m = minds[A.id];
	bool hand = human(A) && p.nunchuk; const float quick = A.player ? 1.7f : 1;       /* Z cuts with it, see bash() */
	if (hand && m.off <= 0) { /* a guard: upright on the left while held level, across over the head when tilted up, down before the legs, or over to a side */
		float u = p.up, s = p.side; V3 f = u > 0 ? lerp(v3(.12f, .85f, -.45f), v3(.95f, .22f, -.22f), u) : lerp(v3(.12f, .85f, -.45f), v3(.25f, -.75f, -.60f), -u);
		f.x += s * (u > 0 ? .55f * (1 - u) : .55f); h = v3(-.42f + s * (s > 0 ? .44f : .14f), 1.08f + (u > 0 ? .58f : .10f) * u, -.38f); if (u > 0) h.x += .08f * u;
		g = lookQ(f, fabsf(f.x) > .8f ? v3(0, 1, 0) : v3(-1, 0, 0));
	} else {
		V3 f = v3(.25f, .8f, -.5f); h = v3(-.27f, 1.08f, -.38f);
		if (!human(A)) { /* covers the side the first sword leaves open */
			bool busy = m.st == M_WIND || m.st == M_SWING; float s = busy ? m.side : -.4f; f = v3(s * .7f + .15f, m.high < -.4f ? -.5f : .7f, -.55f); h.x += clampf(s, -.5f, .6f) * .2f;
			if (A.stagger > 0) { f = v3(-.5f, -.4f, -.6f); m.off = 0; }
		}
		V3 e = v3(-1, 0, 0);
		if (m.off > 0) { /* wide to the left, then flat across */
			m.off -= dt * quick; float u = 1 - m.off / OFF_TIME, k = clampf((u - .6f) / .32f, 0, 1); k = k * k * (3 - 2 * k);
			V3 from = norm(v3(-.85f, .35f, .3f)), ax = norm(cross(from, v3(0, -.05f, -1)));
			f = rot(qexp(ax * (2.3f * k)), from); e = cross(ax, f); h = v3(-.22f, 1.22f, -.1f) + norm(v3(f.x * .7f, f.y * .5f, -.8f)) * .46f; fr = 45;
		}
		g = lookQ(f, e);
	}
	if (A.stun > 0) fr = 9;
	h = h * A.c.size; h.y -= A.drop; h = A.pos + rot(Y, h);
	if (!was) { A.off.hand = A.off.pHand = h; A.off.q = A.off.pQ = Y * g; A.off.w = v3(0, 0, 0); }
	swapOff(A);
	A.pHand = A.hand; A.pQ = A.q; solidWant(A); A.hand = A.hand + (h - A.hand) * fminf(1, 25 * dt);
	/* both edges are sharp */
	g = Y * g; Q g2 = g * rotZ(M_PI); auto away = [&](Q a) { return fabsf(a.x * A.q.x + a.y * A.q.y + a.z * A.q.z + a.w * A.q.w); }; if (away(g2) > away(g)) g = g2;
	steer(A, g, gw, fr, 0, dt); swing(A, dt);
	swapOff(A);
}

/* ------------------------------------------------------------------ walking */
static float wrap(float d) { while (d > M_PI) d -= 2 * M_PI; while (d < -M_PI) d += 2 * M_PI; return d; }
/* how near two people come to each other */
static float room(const Fighter &A, const Fighter &B) {
	float s = (A.c.size + B.c.size) * .5f;
	if (!hostile(A, B)) return .78f * s;
	if (A.fallen > 0 || B.fallen > 0 || A.state != ALIVE || B.state != ALIVE) return .5f * s;
	return (game.versus ? 1.25f : 1.0f) * fminf(weapons[A.weapon].close, weapons[B.weapon].close) * s;
}
V3 focus(const Fighter &D) { if (D.type && !D.player && isApart(D) && has(D.c, HEAD)) { V3 p = bodies[D.c.body[HEAD]].pos; p.y = D.pos.y; return p; } return D.pos; }
void walk(Fighter &A, Fighter *D, float ix, float iy, float dt, float run, float turn) {
	/* Turning. The blade is carried round with the body: turning is not a swing, and never spoils one */
	float d; V3 to = D ? focus(*D) - A.pos : facing(A); to.y = 0;
	if (D && A.locked) {
		d = wrap(atan2f(-to.x, -to.z) - A.yaw) * fminf(1, (A.stagger > 0 ? 2 : 7) * dt); float most = (A.player ? 5.2f : 7) * dt;
		if (A.player && (len(A.w) > 6 || A.whooshed)) most *= .5f;
		if (!A.player && game.mode == G_OPEN) { const Mind &m = minds[A.id]; const u32 fl = m.list && m.now >= 0 && m.now < m.n ? m.list[m.now].flags : 0; if (m.st == M_SWING && !(fl & AT_TRACK)) most = fminf(most * .2f, (fl & AT_BREAK ? .10f : .32f) / fmaxf(m.dur, .1f) * dt); }   /* once it has begun, a step to the side is enough */
		d = clampf(d, -most, most);
	} else d = turn * dt;
	A.yaw = wrap(A.yaw + d);
	if (fabsf(d) > 1e-5f && !(minds[A.id].atk == SW_SPIN && minds[A.id].st == M_SWING && !A.player)) {
		Q r = rotY(d); for (int k = 0; k < (A.two ? 2 : 1); k++) {
			V3 &h = k ? A.off.hand : A.hand, &w = k ? A.off.w : A.w, &ax = k ? A.off.lastAxis : A.lastAxis; Q &q = k ? A.off.q : A.q;
			h = A.pos + rot(r, h - A.pos); q = qnorm(r * q); w = rot(r, w); ax = rot(r, ax); solidTurn(A, k, r);
		}
	}
	float speed = A.legs == 2 ? 2.1f * builds[A.kit.build].speed * burden(A.kit) : A.legs == 1 ? .7f : .3f;
	speed *= A.mods.speed * slowed(A) * (.75f + .25f * A.c.size); if (human(A) && carries(A)) speed *= shieldKinds[shieldClass(shieldOf(A))].feet;
	A.run += clampf((A.legs == 2 && A.stagger <= 0 ? run : 0) - A.run, -4 * dt, 1.8f * dt); speed *= 1 + .8f * A.run;
	if (A.reel > 0) { A.reel -= dt; speed *= .35f; }   /* finding his feet after a shove */
	if (A.kick >= 0) speed *= .25f;
	if (A.fallen > 0 || A.rising > .3f || A.begging > 0 || A.grab > 0) speed = 0;
	V3 F = facing(A), R = rightOf(A), v = (F * iy + R * ix) * speed;
	if (A.dodge > 0) v = A.dodgeV;
	for (auto &o : fighters) { /* nobody walks into somebody */
		if (&o == &A || o.state == DOWN) continue;
		V3 n = o.pos - A.pos; n.y = 0; float l = len(n); if (l > room(A, o) || l < .01f) continue;
		n *= 1 / l; float vn = dot(v, n); if (vn > 0) v -= n * vn;
	}
	A.vel = v; V3 goes = (v + A.push) * dt; A.push *= expf(-6 * dt);
	bool wall = false; if (A.mods.flags & MF_BYSTANDER && A.busy > 0) return; A.pos = placeClamp(A.pos + goes, .35f * A.c.size, &wall); if (wall && A.dodge > 0) A.dodgeV *= .5f;
	A.walk += len(v) * dt * (iy < 0 ? -1 : 1) * lerpf(4.2f, 3.2f, A.run) / A.c.size;      /* running he takes longer steps, not only quicker ones */
	float want = A.begging > 0 || kinKneels(A.id) || (A.legs == 1 && acts[A.id].hop <= .1f) ? .43f : A.legs == 1 ? 0 : A.legs == 2 ? 0 : has(A.c, THIGH_L) || has(A.c, THIGH_R) ? .5f : .84f;
	if (A.grab > 0) want = fmaxf(want, .30f);
	A.drop = lerpf(A.drop, want * A.c.size, fminf(1, (A.grab > 0 ? 12 : 5) * dt));
}
Act acts[MAXF];
/* Who is off the ground without leaping falls: blows, finishers, falls and the entrance of a boss can cut a leap short. Only who is being lifted (Act::lifted, set anew in every step by whoever holds him) stays up */
void settle(Fighter &A, float dt) {
	static float fall[MAXF]; float &v = fall[A.id]; const Mind &m = minds[A.id];
	const bool held = acts[A.id].lifted > 0; acts[A.id].lifted = fmaxf(0, acts[A.id].lifted - dt);
	if (A.drop >= 0 || held || (!A.player && A.state == ALIVE && A.fallen <= 0 && A.busy <= 0 && m.st == M_SWING && m.atk == SW_LEAP)) { v = 0; return; }
	if (A.fallen > 0) { A.drop = v = 0; return; }        /* his body falls by itself */
	v += 14 * dt; A.drop += v * dt; if (A.drop < 0) return;
	A.drop = 0; if (v > 1.5f) { acts[A.id].buckle = 1; dust(A.pos, 6, .9f); event(E_STEP, A.id, -1, A.pos, 1); } v = 0;
}
/* nobody stands in anybody: friends push each other aside, enemies keep the distance of their weapons */
void keepApart(float dt) {
	for (int i = 0; i < MAXF; i++) for (int k = i + 1; k < MAXF; k++) {
		Fighter &A = fighters[i], &B = fighters[k]; if (A.state != ALIVE || B.state != ALIVE) continue;
		V3 n = B.pos - A.pos; n.y = 0; float l = len(n), r = room(A, B) - (hostile(A, B) ? .05f : 0); if (l >= r) continue;
		if (l < .01f) { n = v3(1, 0, 0); l = 1; }
		n *= (r - l) / l * fminf(1, (hostile(A, B) ? 4 : 6) * dt); float a = weightOf(A), b = weightOf(B), s = 2 / (a + b);
		if (A.fallen <= 0 && A.dodge <= 0) A.pos = placeClamp(A.pos - n * (a * s), .35f * A.c.size);
		if (B.fallen <= 0 && B.dodge <= 0) B.pos = placeClamp(B.pos + n * (b * s), .35f * B.c.size);
	}
}

/* the band behind the blade, for blades that are not moved by sweep() */
void trailAdd(Fighter &A, float dt) {
	const Weapon &W = weapons[A.weapon]; Trail *tr = trails[A.id]; int &tn = trailN[A.id]; if (W.flags & WF_LOOSE) return;
	const float way = len((A.hand + rot(A.q, v3(0, 0, -W.z1))) - (A.pHand + rot(A.pQ, v3(0, 0, -W.z1)))); const int n = (int)clampf(way / .06f, 1, 8);
	for (int s = 1; s <= n; s++) { float t = s / (float)n; V3 h = lerp(A.pHand, A.hand, t), f = rot(nlerp(A.pQ, A.q, t), v3(0, 0, -1)); tr[tn++ % 40] = {h + f * (W.z0 + (W.z1 - W.z0) * .45f), h + f * W.z1, clampf(way / fmaxf(dt, .002f) / 14, 0, 1)}; }
}

/* ------------------------------------------------------------------ the pose */
void actStep(Fighter &A, float dt) {
	Act &X = acts[A.id]; if (X.led) return;
	const float k = expf((X.clutch > .5f ? -2.4f : -5) * dt), sp = flat(A.vel); for (float *v : {&X.knees, &X.lean, &X.roll, &X.twist, &X.nod, &X.look, &X.holdL}) { *v *= k; if (fabsf(*v) < .004f) *v = 0; }
	if (X.turn) { const float d = (1.5f + fabsf(X.turn) * 4.2f) * dt; X.turn = fabsf(X.turn) <= d ? 0 : X.turn - (X.turn > 0 ? d : -d); }
	X.shift *= k; X.root = nlerp(QID, X.root, k); X.fall *= expf(-1.6f * dt); X.spin *= expf(-1.6f * dt);
	X.buckle = fmaxf(0, X.buckle - 2 * dt); X.hop = fmaxf(0, X.hop - dt); X.clutch = fmaxf(0, X.clutch - dt); if (A.fallen > 0 || A.begging > 0) X.buckle = X.hop = X.clutch = 0;
	const float soft = fminf(1, 9 * dt); X.stride += ((A.dodge > 0 || A.legs < 2 ? 0 : clampf(sp / 1.5f, 0, 1)) - X.stride) * soft; if (sp > .15f) X.side += (dot(A.vel, rightOf(A)) / sp - X.side) * soft;
	/* The body goes with the blade, for the eye only: nothing here moves the hand. Shoulders lead a sideways cut, a blow from above bends him over it, drawing back over the head
	 * stretches him, a low blade brings him into the knees, and speed makes him step into it */
	const bool fit = A.state == ALIVE && A.fallen <= 0 && A.rising <= 0 && A.begging <= 0 && A.legs == 2 && A.kick < 0 && A.dodge <= 0; const Q in = conj(rotY(A.yaw)); const float brisk = A.player ? 1 : clampf((len(A.w) - 6) / 5, 0, 1); const V3 w = rot(in, A.w) * brisk, h = rot(in, A.hand - A.pos) * (1 / A.c.size); const bool armed = fit && A.weapon != W_BOW;
	const V3 f = rot(in * A.q, v3(0, 0, -1)); const float hold = A.player ? 1 : 0;      /* how a computer fighter stands decides where he is hit: only his swings are for show */
	const float turn = armed ? clampf(w.y * .070f, -.50f, .50f) - f.x * .30f * hold : 0, bend = armed ? clampf(-w.x * .050f, -.20f, .42f) - clampf((f.y - .3f) * .20f, 0, .12f) * hold + (clampf((1.10f - h.y) * .25f, 0, .10f) - clampf((h.y - 1.55f) * .40f, 0, .12f)) * hold : 0, aside_ = armed ? clampf(-w.z * .024f - (h.x * .14f + f.x * .06f) * hold, -.20f, .20f) : 0;
	const float low = armed ? clampf((1.08f - h.y) * .5f, 0, .13f) * hold + clampf((len(A.w) - 7) * .014f, 0, .14f) : 0, into = armed ? clampf((len(w) - 4) * .12f, 0, 1) * (1 - X.stride) : 0; const float quick = fminf(1, 24 * dt), slow = fminf(1, 7 * dt);
	X.graze -= dt;
	X.coil += (turn - X.coil) * (fabsf(turn) > fabsf(X.coil) ? quick : slow); X.dip += (bend - X.dip) * (fabsf(bend) > fabsf(X.dip) ? quick : slow); X.tilt += (aside_ - X.tilt) * slow; X.sink += (low - X.sink) * (low > X.sink ? quick : slow); X.step += (into - X.step) * (into > X.step ? quick : slow * .5f);
	/* who turns on the spot lifts his feet */
	if (!X.knew) { X.knew = true; X.was = A.yaw; } const float round = fabsf(wrap(A.yaw - X.was)) / fmaxf(dt, .001f); X.was = A.yaw; const float paces = fit && round < 20 ? clampf((round - .35f) * .5f, 0, .55f) * (1 - X.stride) : 0; X.paces += (paces - X.paces) * fminf(1, 8 * dt); if (X.stride < .5f) A.walk += X.paces * 11 * dt;
	if (A.state == DYING && A.fallen <= 0 && A.legs > 0) { X.knees = fminf(1, X.knees / k + 3.4f * dt); A.drop = fmaxf(A.drop, .44f * A.c.size * X.knees); X.nod = lerpf(X.nod, .45f, fminf(1, 6 * dt)); }   /* the knees go first, then the rest */
}
/* One movement never jumps into the next. The poses above are made anew in every step, and where one takes over from another (up from the knees, out of a kick, a leg lost) a joint
 * can be somewhere else at once. What it jumped by is kept and melts away in about a quarter of a second; all other movement stays as quick as it is. The hand and the blade are not touched */
static void smooth(Fighter &A, float dt) {
	static struct { Q was[BONES], off[BONES]; float y, offY, clock; u32 serial; bool on; } S[MAXF]; auto &s = S[A.id]; Character &c = A.c;
	static const u8 joint[] = {PELVIS, CHEST, HEAD, THIGH_L, THIGH_R, SHIN_L, SHIN_R};
	const float y = c.pos.y - A.pos.y; const u32 serial = has(c, PELVIS) ? bodies[c.body[PELVIS]].serial : 0; const bool on = A.state != DOWN && serial && A.fallen <= 0 && A.rising <= 0;
	if (!on || !s.on || s.serial != serial) { for (int b : joint) { s.was[b] = c.pose[b]; s.off[b] = QID; } s.y = y; s.offY = 0; s.on = on; s.serial = serial; return; }
	const float melt = expf(-dt * 10);
	for (int b : joint) {
		const Q to = c.pose[b], step = to * conj(s.was[b]); s.was[b] = to; const V3 jump = qlog(step.w < 0 ? Q{-step.x, -step.y, -step.z, -step.w} : step); const float l = len(jump), most = 16 * dt;
		if (l > most) s.off[b] = qnorm(s.off[b] * qexp(jump * (-(1 - most / l))));      /* faster than a leg can be: from where it was */
		s.off[b] = nlerp(QID, s.off[b], melt); c.pose[b] = qnorm(s.off[b] * to);
	}
	const float d = y - s.y, m = 2.6f * dt; s.y = y; if (fabsf(d) > m) s.offY -= d - (d > 0 ? m : -m); s.offY *= melt; c.pos.y += s.offY;
}
static bool p_nun(const Fighter &A) { return human(A) && pads[A.pad].nunchuk && !leftPad(A); }
/* the fist at the end of a forearm, wherever that lies */
static bool fist(const Fighter &A, bool left, V3 &at, Q &q) {
	int b = left ? FARM_L : FARM_R; if (!has(A.c, b)) return false;
	Body &B = bodies[A.c.body[b]]; if (B.bend.w) B.bend = nlerp(B.bend, QID, .12f);      /* the wrist gives way */
	at = toWorld(B, v3(left ? .24f : -.24f, .80f, .01f) * A.c.size - B.org); q = B.q * rotX(-M_PI / 2); return true;
}
/* what lies in the hand and has a body of its own */
static void carry(Fighter &A) {
	if (A.held < 0) return;
	Body &b = bodies[A.held]; if (!b.used || b.owner != OWN_HELD) { A.held = -1; if (A.weapon == W_LIMB || A.weapon == W_HEAD) A.weapon = W_FIST; return; }
	/* a limb is gripped at its thin end, a head by the hair; the rest points away from him like a blade (-z of A.q) */
	bool head = b.bone == HEAD; Q q = A.q * rotX(head ? M_PI / 2 : -M_PI / 2); b.q = q; b.pos = A.hand + rot(q, v3(0, head ? -b.hi.y - .02f : -b.lo.y * .85f, 0)); b.v = b.w = v3(0, 0, 0);
}
static void lying(Fighter &A, float dt) {
	if (!has(A.c, PELVIS)) return;
	Body &p = bodies[A.c.body[PELVIS]]; A.pos = placeClamp(v3(p.pos.x, 0, p.pos.z), .3f); A.c.pos = A.pos; V3 h; Q q;
	if (fist(A, A.lefty, h, q)) { A.pHand = A.hand; A.hand = h; if (!human(A)) { A.pQ = A.q; A.q = nlerp(A.q, q, fminf(1, 10 * dt)); } }
	A.shield.p.y = -1; carry(A);
	if (A.hasShield && has(A.c, SHIELD)) { Body &S = bodies[A.c.body[SHIELD]]; if (!S.dyn) S.dyn = true; }
	if (A.state != ALIVE || (A.fallen -= dt) > 0) return;
	if (p.v.y < -3) { A.fallen = .1f; return; }                      /* still in the air */
	A.fallen = 0; A.rising = 1; A.stagger = 0; A.status[ST_DOWN] = 0; getUp(A.c); event(E_RISE, A.id, -1, A.pos);
	if (minds[A.id].st == M_STAGGER) { minds[A.id].st = M_GUARD; minds[A.id].t = 0; minds[A.id].cool = fmaxf(minds[A.id].cool, .6f); }
}
/* where on the shaft the second hand can be, behind the first one (minus: ahead). Only what has a long shaft before its head can be held ahead */
static void shaftOf(int w, float &from, float &to) {
	const Weapon &W = weapons[w]; from = W.z0 >= .6f ? -fminf(W.z0 - .20f, .55f) : .125f;
	to = w == W_KATANA ? .15f : w == W_AXE ? .18f : w == W_HAMMER || w == W_FLAMBERGE ? .33f : w == W_GREAT || w == W_FALX || w == W_TITAN ? .37f : W.z1 > 1.5f ? .52f : .42f;
}
void pose(Fighter &A, float dt) {
	if (A.fallen > 0) { lying(A, dt); return; }
	Character &c = A.c; const Act &X = acts[A.id]; const float size = c.size; c.pos = A.pos - v3(0, A.drop, 0) + X.shift; c.yaw = A.yaw + M_PI + X.turn;
	const Weapon &W = weapons[A.weapon]; const bool up = A.state == ALIVE && A.begging <= 0 && !X.led; const float kn = clampf(A.drop / (.43f * size), 0, 1), st = clampf(A.stagger * 2, 0, 1);
	const float sore = up ? clampf((.42f - A.blood) * 3, 0, 1) : 0, puff = up ? clampf(1 - A.stamina * 3, 0, 1) : 0, t0 = game.clock + c.owner * .7f, br = sinf(t0 * 2.2f) * (1 - puff) + sinf(t0 * 5.5f) * puff * 2.2f;
	/* Legs: the thigh forward is minus, the bent knee plus. On guard one foot stands ahead; walking they swing along the way he goes, the foot in the air with a bent knee.
	 * Then the hips sink until the lower foot stands on the ground, which gives the up and down of a walk by itself. */
	const float go = X.stride, along = sqrtf(fmaxf(0, 1 - X.side * X.side)), rest = 1 - .75f * go, amp = (.40f + .24f * A.run) * go, turned = (A.lefty != (A.hasShield || W.twoHanded || W.shield > 0 || A.two) ? 1 : -1) * (A.legs == 2 ? 1 : 0);
	float th[2], sh[2], zz[2]; float low = 0;
	for (int i = 0; i < 2; i++) {
		const float p = sinf(A.walk + i * M_PI), q = fmaxf(0, cosf(A.walk + i * M_PI)), limp = i ? 1 - .55f * sore : 1, left = i ? -1 : 1; const bool ahead = (turned > 0) == !i;
		th[i] = (ahead ? -.52f : .36f) * rest - (p * along + q * (.35f + .5f * A.run)) * amp * limp; sh[i] = (ahead ? .62f : .03f) * rest + (.14f + (.85f + .8f * A.run) * q * limp) * go * (.6f + .8f * amp);
		zz[i] = left * (.15f - .07f * go) - X.side * p * .34f * go;
	}
	if (up && A.legs == 2) { /* steps on the spot, the light bounce of a guard, low in the knees, one foot forward into the blow */
		const float bounce = !A.player ? 0 : (1 - go) * (1 - st) * .045f * (1 + sinf(t0 * 2.6f)) * (1 - puff * .5f), bow = X.sink + bounce;
		for (int i = 0; i < 2; i++) {
			const float q = fmaxf(0, cosf(A.walk + i * M_PI)) * X.paces; const bool ahead = (turned > 0) == !i;
			th[i] += -q * .75f - bow * 1.05f + X.step * (ahead ? -.34f : .30f); sh[i] += q * 1.35f + bow * 2.0f + X.step * (ahead ? .22f : .06f);
		}
	}
	/* in a leap he draws up one knee and trails the other foot: with straight legs he seems to hang in the air */
	if (A.drop < -.02f && X.lifted <= 0 && !X.led && A.legs == 2) { const float u = fminf(1, -A.drop * 3); th[0] = lerpf(th[0], -1.35f, u); sh[0] = lerpf(sh[0], 1.55f, u); th[1] = lerpf(th[1], .25f, u); sh[1] = lerpf(sh[1], 1.25f, u); }
	if (X.buckle > 0) { const float u = 1 - X.buckle, b = u < .2f ? u * 5 : (1 - u) * 1.25f, a = b * b * (3 - 2 * b) * .85f; for (int i = 0; i < 2; i++) { th[i] -= a * (i ? .9f : 1); sh[i] += a * 1.9f; } }
	float hops = 0;
	if (X.hop > 0 && kn < .5f) { /* on the good leg */
		const int bad = X.limb == THIGH_R || X.limb == SHIN_R; const float u = fminf(1, X.hop * 4), w = fabsf(sinf(X.hop * 9)); th[bad] = lerpf(th[bad], -.75f, u); sh[bad] = lerpf(sh[bad], 1.35f, u);
		th[1 - bad] = lerpf(th[1 - bad], -.30f * (1 - w), u); sh[1 - bad] = lerpf(sh[1 - bad], .55f * (1 - w), u); zz[1 - bad] *= 1 - u; hops = w * .10f * u;
	}
	for (int i = 0; i < 2; i++) { c.pose[THIGH_L + i] = rotX(th[i]) * rotZ(zz[i]); c.pose[SHIN_L + i] = rotX(sh[i]); low = fmaxf(low, (.44f * cosf(th[i]) + .50f * cosf(th[i] + sh[i])) * cosf(zz[i])); }
	c.pos.y += (hops - (.94f - low) * (1 - kn) * (A.legs > 0 ? 1 : 0)) * size;
	if (kn > .01f) { /* the good leg in front, the stump on the sand */
		bool left = intact(A, SHIN_L); auto to = [&](int b, Q q) { c.pose[b] = nlerp(c.pose[b], q, kn); };
		Q front = rotX(-1.5f * kn), down = rotX(1.5f * kn), stump = rotX(.25f * kn);
		to(THIGH_L, A.legs == 0 ? rotX(-.2f) : left ? front : stump); to(THIGH_R, A.legs == 0 ? rotX(.2f) : left ? stump : front);
		to(SHIN_L, left ? down : rotX(1.2f * kn)); to(SHIN_R, left ? rotX(1.2f * kn) : down);
	}
	if (A.kick >= 0 && A.legs == 2) { /* knee up, then the boot goes out */
		float u = clampf(A.kick / .12f, 0, 1), o = clampf((A.kick - .10f) / .06f, 0, 1), b = clampf((A.kick - .26f) / .22f, 0, 1);
		c.pose[THIGH_R] = nlerp(c.pose[THIGH_R], rotX(-1.45f), u * (1 - b)); c.pose[SHIN_R] = nlerp(c.pose[SHIN_R], rotX(1.6f - 1.5f * o), u * (1 - b)); c.pose[THIGH_L] = rotX(.10f);
	}
	if (X.knees > .01f) for (int b : {THIGH_L, THIGH_R}) { c.pose[b] = nlerp(c.pose[b], rotX(.08f) * rotZ(b == THIGH_L ? .12f : -.12f), X.knees); c.pose[b + 2] = nlerp(c.pose[b + 2], rotX(1.45f), X.knees); }
	Q Y = rotY(A.yaw + X.turn); V3 h = rot(conj(Y), A.hand - A.pos);
	if (W.kind == K_POINT) { /* a long thrust takes the body along, or the hand would leave the arm */
		float far = clampf(len(h - v3(A.lefty ? -.2f : .2f, 1.41f - A.drop, 0)) - .60f * size, 0, .45f); c.pos += rot(Y, v3(0, 0, -far));
		if (A.legs == 2) { c.pose[THIGH_L] = rotX(-far * 1.6f) * c.pose[THIGH_L]; c.pose[SHIN_L] = rotX(far * 1.2f) * c.pose[SHIN_L]; c.pose[THIGH_R] = rotX(far * 1.4f) * c.pose[THIGH_R]; }
	}
	const float hip = turned * .24f * (up ? rest : 0) + sinf(A.walk) * .10f * amp;      /* side on, with the foot ahead; walking the hips swing and the shoulders swing against them */
	const float hips = up ? X.coil * .38f : 0; c.pose[THIGH_L] = rotY(-hips) * c.pose[THIGH_L]; c.pose[THIGH_R] = rotY(-hips) * c.pose[THIGH_R];      /* the feet stay where they stand */
	c.pose[PELVIS] = rotY(hips - hip) * rotZ(sinf(game.clock * 1.1f + c.owner * 2) * .02f + sinf(A.walk) * .05f * go);
	if (A.dodge > 0 || A.run > .05f) { V3 l = rot(conj(Y), A.dodge > 0 ? A.dodgeV * .055f : A.vel * (A.run * .028f)); c.pose[PELVIS] = rotX(-l.z) * rotZ(l.x) * c.pose[PELVIS]; }   /* leans into it */
	c.pose[PELVIS] = X.root * c.pose[PELVIS];
	const float reachTurn = clampf(-(h.x - .1f) * .9f, -.5f, .5f), shoulders = reachTurn + (up ? X.coil : 0), over = up ? X.dip : 0;
	c.pose[CHEST] = rotY(shoulders + hip * .8f + X.twist) * rotX(.06f + br * .015f - st * .20f + sore * .36f + puff * .20f + .16f * A.run * go + (A.grab > 0 ? .7f : 0) - (A.kick >= 0 ? .18f : 0) + X.lean + over) * rotZ(X.roll + (up ? X.tilt : 0) + sinf(A.walk) * sore * go * .10f);
	/* whatever the shoulders do, the eyes stay on him */
	c.pose[HEAD] = rotY(clampf(X.look - (up ? (shoulders + hips) * .80f : 0), -1.2f, 1.2f)) * rotX(-.05f - over * .75f - st * .2f - .16f * A.run * go - sore * .10f - puff * .12f + clampf(X.nod, -.8f, .8f)) * rotZ(st * .2f * sinf(game.clock * 9));
	if (const bool flat_ = heartCrawls(A.id); flat_ || acts[A.id].prone > .01f) { float &k = acts[A.id].prone; k += ((flat_ ? 1 : 0) - k) * fminf(1, 5 * dt); const float s = sinf(A.walk * 2.6f + game.clock * .8f), lift = .10f * fabsf(cosf(A.walk * 2.6f));      /* on his belly, one arm after the other */
		c.pos.y = lerpf(c.pos.y, A.pos.y - .95f * size + (.17f + .02f * lift) * size, k); c.pose[PELVIS] = nlerp(c.pose[PELVIS], rotX(1.44f) * rotY(.10f * s), k); c.pose[CHEST] = nlerp(c.pose[CHEST], rotX(-.16f - lift) * rotY(.16f * s), k); c.pose[HEAD] = nlerp(c.pose[HEAD], rotX(-.72f + .12f * s), k);
		for (int i = 0; i < 2; i++) { const float p = i ? -s : s; c.pose[THIGH_L + i] = nlerp(c.pose[THIGH_L + i], rotX(-.10f - .30f * fmaxf(0, p)) * rotZ((i ? -1 : 1) * (.10f + .30f * fmaxf(0, p))), k); c.pose[SHIN_L + i] = nlerp(c.pose[SHIN_L + i], rotX(.10f + .55f * fmaxf(0, p)), k); } }
	c.pose[UARM_L] = rotX(-.4f) * rotZ(.25f); c.pose[UARM_R] = rotX(-.4f) * rotZ(-.25f); c.pose[FARM_L] = rotX(-.7f); c.pose[FARM_R] = rotX(-.7f);
	bool brokeL = A.broken & (1 << UARM_L | 1 << FARM_L), brokeR = A.broken & (1 << UARM_R | 1 << FARM_R);   /* a broken arm just hangs */
	if (brokeL) { c.pose[UARM_L] = rotX(.05f) * rotZ(.06f); c.pose[FARM_L] = rotX(-.1f); } if (brokeR) { c.pose[UARM_R] = rotX(.05f) * rotZ(-.06f); c.pose[FARM_R] = rotX(-.1f); }
	smooth(A, dt); sway(c, dt); place(c);
	auto finish = [&]() {
		if (A.rising > 0) { settle(c, 1 - A.rising); A.rising -= dt / .6f; V3 h; Q q; if (fist(A, A.lefty, h, q)) A.hand = h; if (A.rising <= 0) A.rising = 0; }
		carry(A);
	};
	if (!has(c, CHEST) || A.state == DOWN) { finish(); return; }
	Body &ch = bodies[c.body[CHEST]];
	V3 R = rot(Y, v3(1, 0, 0)), F = rot(Y, v3(0, 0, -1));
	V3 sr = toWorld(ch, anchorOf[UARM_R] * size - ch.org), sl = toWorld(ch, anchorOf[UARM_L] * size - ch.org), dn = v3(0, -1, 0), base = A.pos - v3(0, A.drop, 0) + X.shift;
	V3 begR = v3(.30f, 1.42f + br * .03f, -.32f), begL = v3(-.30f, 1.42f - br * .03f, -.32f); if (A.begging > 0) { heartHand(A, begR, begL); A.hand = base + rot(Y, begR * size); }
	if (const float k = acts[A.id].prone; k > .5f) { const float s = sinf(A.walk * 2.6f + game.clock * .8f), g = A.pos.y + .05f; V3 r = sr + F * (.34f + .20f * s) * size + R * .10f, l = sl + F * (.34f - .20f * s) * size - R * .10f; r.y = g + .10f * fmaxf(0, cosf(A.walk * 2.6f + game.clock * .8f)); l.y = g + .10f * fmaxf(0, -cosf(A.walk * 2.6f + game.clock * .8f));
		A.hand = r; A.shield.p.y = -1; const V3 out = v3(0, .6f, 0); limb(c, UARM_R, FARM_R, sr, r, R * .8f + out); limb(c, UARM_L, FARM_L, sl, l, R * -.8f + out); finish(); return; }
	/* a hand that is free goes to where it hurts: what is left of the arm or leg, the belly, the head */
	V3 sorely = v3(0, 0, 0); const float hold = X.led ? 0 : fmaxf(clampf(X.clutch * 4, 0, 1), A.state == ALIVE && A.stagger <= 0 && !human(A) ? sore * .9f : 0);
	if (hold > 0) {
		int b = X.clutch > 0 ? X.limb : CHEST; if (b >= UARM_L && b <= SHIN_R) while (b > CHEST && !has(c, b)) b = parentOf[b]; const Body *o = has(c, b) ? &bodies[c.body[b]] : &ch;
		sorely = X.clutch > 0 && b >= UARM_L && b <= SHIN_R ? toWorld(*o, v3(0, o->lo.y * .7f, o->hi.z + .03f)) : X.clutch > 0 && b == CHEST && X.limb >= UARM_L ? (X.limb == UARM_L || X.limb == FARM_L ? sl : sr) + rot(rotY(c.yaw), v3(0, -.08f, .06f)) :
			b == HEAD && has(c, HEAD) ? toWorld(*o, v3(.10f, 0, .06f)) : toWorld(ch, v3(.04f, 1.12f, .17f) * size - ch.org);
	}
	if (A.lefty && !human(A) && A.weapon == W_FIST && hold > 0 && A.begging <= 0) A.hand = lerp(A.hand, sorely, hold);
	if (A.grab > 0 && !A.lefty) A.hand = A.hand * .4f + (base + rot(Y, v3(.2f, .62f, -.45f) * size)) * .6f;
	/* a hand round a handle: the wrist bends and the forearm turns with it. Fists, stones and bows have none */
	const bool handle = A.begging <= 0 && A.grab <= 0 && A.weapon != W_BOW && (!(W.flags & WF_LOOSE) || A.weapon == W_LIMB || A.weapon == W_BOTTLE); const V3 along_ = rot(A.q, v3(0, 0, -1));
	auto holds = [&](bool left, V3 from, V3 to, V3 way, V3 out) { if (handle) armHold(c, left, from, to, way, out, dt); else { limb(c, left ? UARM_L : UARM_R, left ? FARM_L : FARM_R, from, to, out); armRest(c, left, dt); } };
	if (!A.lefty) holds(false, sr, A.hand, along_, R * .6f + dn);
	else { holds(true, sl, A.hand, along_, R * -.6f + dn); finish(); return; }
	V3 lh, pole = R * -.6f + dn; bool second = false; A.shield.p.y = -1; if (!carries(A) || A.two || !p_nun(A)) A.room = A.yield = 0; if (brokeL) { finish(); return; }
	Pad &p = pads[human(A) ? A.pad : 0]; float out = A.bash >= 0 ? sinf(clampf(A.bash / .34f, 0, 1) * M_PI) : 0;
	if (A.begging > 0) lh = base + rot(Y, begL * size);
	else if (A.two) lh = A.off.hand;
	else if (W.twoHanded && handle) { float from, to; shaftOf(A.weapon, from, to); const float at = secondHand(c, sl, A.hand, along_, from, to, W.grip > .1f || from < 0 ? W.grip : to, dt); lh = A.hand - along_ * at; second = true; }
	else if (W.twoHanded) lh = A.hand + rot(A.q, v3(0, 0, W.grip));
	else if (Pad *l = carries(A) ? leftPad(A) : NULL) { /* the second remote is the grip of the shield: it looks where the remote points */
		const V3 f = rot(l->q, v3(0, 0, -1)); V3 at = v3(-.12f, 1.25f, -.02f) * size + norm(v3(f.x * .8f, f.y * .85f, f.z * .35f - .55f)) * ((.40f + clampf(l->thrust, -.1f, .3f) * .7f + .18f * out) * size); at.x = fminf(at.x, .30f);
		lh = base + rot(Y, at); A.shield = {Y * l->q, lh + rot(Y, f) * .07f};
	} else if (p.nunchuk && carries(A)) {
		/* tilting the Nunchuk lifts, lowers and shifts it; it keeps facing him and only leans a little, or it would be edge on just when it is held up */
		V3 at = game.side[c.owner].first ? v3(-.20f, 1.02f, -.52f) : v3(-.16f, 1.19f, -.40f);      /* the Nunchuk held level: before the breast, not out at the side */
		at.y += p.up * (p.up > 0 ? .60f : .45f); if (p.up > 0) at.x += p.up * .08f;   /* up means over the head */
		at.x = clampf(at.x + p.side * (p.side > 0 ? .34f : .50f), -.66f, .18f); at.z += fabsf(p.side) * .05f; at.z += p.up > 0 ? p.up * .06f : 0;
		at += v3(at.x < -.2f ? .16f : 0, .05f, -.34f) * out;
		{ /* the arm with the sword goes past the shield, never through it: when it crosses, the shield gives way to the left, its right edge back to the breast. Who strikes across opens himself */
			static const float wide[SHIELDS] = {.27f, .27f, .21f, .25f, .27f, .33f, .33f, .28f}, tall[SHIELDS] = {.27f, .27f, .21f, .34f, .48f, .55f, .55f, .28f}; const int k = shieldOf(A); const V3 s = rot(conj(Y), sr - base), h = rot(conj(Y), A.hand - base); const float z = at.z - .06f; float want = 0;
			const float calm = clampf((5 - len(A.w)) / 3, 0, 1); const bool eyes = game.side[c.owner].first; const float early = eyes ? .22f : .10f, gap = eyes ? .16f : .09f;
			if (h.z < z + early && s.z > z) { const V3 x = lerp(s, h, fminf(1, (z - s.z) / fminf(h.z - s.z, -.01f))); const float over = fabsf(x.y - .05f - at.y) - tall[k]; want = clampf(at.x + wide[k] + gap - x.x + A.room * .85f, 0, .62f) * clampf((z + early - h.z) * 10, 0, 1) * clampf(1 - over * 8, 0, 1) * (1 - out); }
			A.room += (fminf(want, .24f) * calm - A.room) * fminf(1, (calm > .5f ? 7 : 14) * dt); want = fmaxf(0, want - A.room * .85f);
			A.yield += (want - A.yield) * fminf(1, (want > A.yield ? 26 : 9) * dt); at.x = fmaxf(at.x - A.yield, -.70f); at.z += A.yield * .30f;
		}
		lh = base + rot(Y, at); A.shield = {Y * (rotY(-p.side * .35f - A.yield * 1.1f) * rotX(p.up * (p.up > 0 ? .55f : .3f))), lh + F * .06f};
		const V3 now = v3(p.side, p.up, 0); if (len(now - A.stirAt) > .22f) { A.stir = .30f; A.stirAt = now; }      /* a quarter of its way at once */ else A.stirAt = lerp(A.stirAt, now, .10f);
	} else if (A.hasShield) {
		Mind &m = minds[c.owner]; bool open = (m.st == M_SWING && m.atk != SW_BASH) || A.stagger > 0;
		lh = base + rot(Y, (open ? v3(-.46f, 1.0f, -.12f) : v3(-.20f + clampf(m.side, -.6f, .2f) * .3f, 1.12f + clampf(m.high, -.5f, .6f) * .4f, -.40f - .30f * out)) * size);
	} else { /* Free: on guard the fist is before the breast, elbow down. Walking the arm hangs from its shoulder and swings against the left leg, running the elbow is bent and works from back to front.
		* Measured from the shoulder, or the elbow would fly out whenever the breast turns; and it takes a moment, a hand never jumps */
		const float k = go * (.65f + .35f * A.run) * (1 - st), swing = -sinf(A.walk) * along * (.34f + .40f * A.run), a = swing + .06f - .16f * A.run, e = .40f + 1.15f * A.run + .25f * fmaxf(0, swing);
		const V3 guard = v3(.02f, -.27f, -.30f), walks = v3(-.05f + .06f * A.run * fmaxf(0, swing), -.29f * cosf(a) - .30f * cosf(a + e), -.29f * sinf(a) - .30f * sinf(a + e));
		const V3 to = lerp(guard, walks, k) + v3(-.16f, .10f, .22f) * (st * (1 - hold)); Act &M = acts[A.id]; if (!M.knewL) { M.knewL = true; M.freeL = to; } M.freeL += (to - M.freeL) * fminf(1, 16 * dt);
		lh = sl + rot(Y, (M.freeL + v3(.05f, .02f, -.34f) * out) * size); pole = lerp(pole, F * -1.f + dn * .5f + R * -.25f, k);
		if (hold > 0 && A.bash < 0) lh = lerp(lh, sorely, hold);
	}
	if (X.holdL > 0) lh = lerp(lh, X.handL, X.holdL);
	if (second && X.holdL <= .3f) armHold(c, true, sl, lh, along_, pole, dt); else if (A.two && X.holdL <= .3f && A.begging <= 0) armHold(c, true, sl, lh, rot(A.off.q, v3(0, 0, -1)), pole, dt); else { limb(c, UARM_L, FARM_L, sl, lh, pole); armRest(c, true, dt); }
	if (A.hasShield && has(c, SHIELD)) { Body &S = bodies[c.body[SHIELD]]; S.q = rotY(c.yaw); S.pos = lh + F * .07f; }
	finish();
}

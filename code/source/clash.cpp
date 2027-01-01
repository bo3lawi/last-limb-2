/* Blades on their way: what a weapon meets in one frame, other blades and shields first, then bodies. */
#include "rules.h"
#include "dress.h"
#include "finisher.h"
#include "solid.h"

/* shortest way between two segments */
float apart(V3 p, V3 p2, V3 r, V3 r2, float &s, float &t, V3 &d) {
	V3 a = p2 - p, b = r2 - r, c = p - r; float A = dot(a, a), E = dot(b, b), F = dot(b, c), C = dot(a, c), B = dot(a, b), den = A * E - B * B;
	if (E < 1e-7f) { t = 0; s = clampf(A > 1e-7f ? -C / A : 0, 0, 1); d = (p + a * s) - r; return len(d); }
	s = den > 1e-7f ? clampf((B * F - C * E) / den, 0, 1) : .5f;
	t = (B * s + F) / E;
	if (t < 0) { t = 0; s = A > 1e-7f ? clampf(-C / A, 0, 1) : 0; } else if (t > 1) { t = 1; s = A > 1e-7f ? clampf((B - C) / A, 0, 1) : 0; }
	d = (p + a * s) - (r + b * t); return len(d);
}
void parried(Fighter &A, Fighter &D) {
	D.riposte = 1.2f; game.excite = fmaxf(game.excite, .6f); play(S_CHEER, .4f, 1.1f);
	event(E_PARRY, A.id, D.id, D.hand + rot(D.q, v3(0, 0, -.6f)), 0, A.weapon);
	/* a knock at full speed takes the weapon out of a loose hand */
	if (!A.player && D.player && D.knock > 9 && rnd() < .20f + .02f * (D.knock - 9) - (A.type ? A.type->skill * .2f : 0)) disarm(A, rightOf(D) * (dot(D.w, v3(0, 1, 0)) > 0 ? -2.5f : 2.5f) + v3(0, 3, 0), D.id);
}
void clash(Fighter &A, Fighter &D, V3 at, V3 vel, float beat, bool shield, bool second, bool push) {   /* second: stopped by the left one of two swords, push: with the point */
	const Weapon &W = weapons[A.weapon], &V = weapons[D.weapon]; bool mine = A.player; float sp = len(vel); Mind &am = minds[A.id], &dm = minds[D.id];
	const Attack *att = !A.player && am.list && am.now >= 0 ? &am.list[am.now] : NULL;
	float power = (A.offhand ? .5f : 1) * sp * (push ? thrustOf(A) * .8f : W.power * (.35f + .65f * clampf(A.arc / .95f, 0, 1))) * force(A) * (A.charged ? 1.8f * A.mods.charge : 1) * (att ? att->power : 1);
	sparks(at, 5 + (int)fminf(power, 14)); play(shield ? S_BONK : S_CLANG, clampf(power * .08f, .25f, 1), (shield ? .7f : 1.05f) + rnd() * .25f);
	if (sp > 4) impact(W, .025f, power);
	for (Fighter *f : {&A, &D}) { jolt(*f, clampf(power * .05f * (.7f + .2f * W.heft), 0, .9f)); buzz(*f, clampf(power * .012f, .05f, .2f)); }
	if (human(D) && !shield && !second) beat = fmaxf(beat, D.knock * .5f);   /* the middle of the blade counts, wherever they touch */
	/* knocking a knight's blade away while he strikes is a parry too, when yours gets there first */
	if (human(A) && !human(D) && !second && !shield && dm.st == M_SWING && A.rush < .75f && A.knock * .5f > PARRY && !(dm.list && dm.now >= 0 && dm.list[dm.now].flags & AT_BREAK)) {
		A.blocked = true; A.bounce = A.stuck = .02f; D.w = D.w * -.3f; D.blocked = true; if (drill.on) drill.parries++;
		say(A, "PARRY - strike now", SAY_GOOD); stagger(D, 1.15f); parried(D, A); SYS_Report("LL player parries first\n"); return;
	}
	A.blocked = true; A.bounce = .38f; A.stuck = .16f;
	bool clean = fmaxf(D.rush, second ? D.off.rush : 0) < .75f; const bool good = human(D) && beat > (second && D.offW == W_DAGGER ? PARRY * .6f : PARRY) && clean;      /* a parrying dagger is made for it; a shield only in the left hand proper */
	if (drill.on && !mine) { if (shield) drill.shields += power > 3; /* not his blade sliding off afterwards */ else if (beat > PARRY && clean) drill.parries++; else drill.blocks++; }
	if (!human(D) && A.rush > .75f) { dm.cool = 0; }     /* a wild attack invites an answer */
	else if (!human(D) && rnd() < (D.type ? D.type->skill : .5f) * .5f) dm.cool = fminf(dm.cool, .15f);
	A.w = A.w * -.3f; A.arc = 0;
	/* the blow pushes the other blade aside */
	V3 r = at - (second ? D.off.hand : D.hand); V3 kick = cross(r, vel) * (.35f * W.power / (dot(r, r) + .25f)); float k = len(kick); if (k > 9) kick *= 9 / k;
	if (!shield) { (second ? D.off.w : D.w) += kick * V.guard; float &k = second ? D.off.stuck : D.stuck; k = fmaxf(k, .07f + .006f * power); }
	D.push += v3(vel.x, 0, vel.z) * (.012f * W.power * fminf(1, sp / 6) * weightOf(D));
	if (power < 3.5f && !(drill.on && !mine)) { if (A.rush > .9f) say(A, "TOO WILD - one clean swing", SAY_BAD); event(E_TOUCH, A.id, D.id, at, power, A.weapon); return; }
	event(shield ? E_SHIELD : E_BLOCK, A.id, D.id, at, power, A.weapon, norm(vel));
	/* some attacks go through every guard */
	if (att && att->flags & AT_BREAK && !shield) D.stamina = 0;
	float tired = 1; if (shield && human(D)) { tired = 1 + .6f * D.hiding; D.hiding = fminf(D.hiding + 1, 4); }      /* nobody hides for ever: every blow he only takes costs more than the one before */
	D.stamina -= tired * power * (shield ? .009f * (human(D) ? 1.45f * shieldKinds[shieldClass(shieldOf(D))].cost : 1) : .014f) * (mine && game.mode == G_OPEN ? 2 : 1) * W.beat * (shield ? 1 : V.guard) * D.mods.guard * (second && W.beat > 1.2f ? 1.6f : 1);   /* one hand alone does not hold up an axe */
	SYS_Report("LL %s is stopped, power %.1f beat %.1f stamina left %.2f\n", mine ? "player" : "knight", power, beat, D.stamina);
	if (D.stamina <= .02f) {
		D.stamina = .25f; stagger(D, 1.2f); stun(D, 1.1f); tell(A, D, "GUARD BROKEN", "YOUR GUARD IS BROKEN"); game.excite = fmaxf(game.excite, .5f); event(E_GUARD, A.id, D.id, at, power);
		if (A.charged && !D.player && rnd() < .5f) disarm(D, norm(vel) * 3 + v3(0, 3, 0), A.id);
		if (att && att->flags & AT_KNOCK) knockDown(D, norm(vel) * 3, 1, A.id);
		return;
	}
	if (game.versus) {
		if (beat > 4.5f && D.whooshed && !shield && !second) { /* both swung with everything: nobody gets the better of it */
			say(A, "BLADES CLASH", SAY_GOOD); say(D, "BLADES CLASH", SAY_GOOD); D.blocked = true; D.bounce = .38f; D.arc = 0; event(E_CLASH, A.id, D.id, at, power);
		} else if (beat > (human(D) ? PARRY : 4.5f) && clean) { tell(D, A, "PARRY - strike now", "PARRIED"); stagger(A, 1.0f); stun(A, .85f); parried(A, D); }
		else { tell(D, A, "BLOCKED", "BLOCKED"); stagger(A, shield ? .22f : .4f); stun(A, shield ? .14f : .28f); }
		return;
	}
	bool late = D.mods.flags & MF_PARRY_ALL && D.player && !mine && len(D.w) > 1 && clean;
	if (!mine && D.player && (good || (!human(D) && beat > 4.5f && clean && !shield) || late)) { say(D, "PARRY - strike now", SAY_GOOD); stagger(A, 1.15f); parried(A, D); }
	else if (!mine) { say(D, "BLOCKED", SAY_GOOD); if (!(A.mods.flags & MF_FEARLESS)) stagger(A, clean ? .45f : .1f); }   /* a flailing blade that happens to be in the way buys no time */
	else { say(A, "BLOCKED", SAY_BAD); if (beat > 4.5f && clean) stagger(A, .35f); }
}

void bladeOf(const Fighter &A, const Fighter &D, V3 &tip) { tip = rot(rotY(-A.yaw), D.hand + rot(D.q, v3(0, 0, -weapons[D.weapon].z1 * .82f)) - A.pos); }
Q lookQ(V3 f, V3 edge) {
	V3 z = -norm(f), y = norm(edge - z * dot(edge, z)), x = cross(y, z);
	float m00 = x.x, m11 = y.y, m22 = z.z, tr = m00 + m11 + m22; Q q;
	if (tr > 0) { float s = sqrtf(tr + 1) * 2; q = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, .25f * s}; }
	else if (m00 > m11 && m00 > m22) { float s = sqrtf(1 + m00 - m11 - m22) * 2; q = {.25f * s, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s}; }
	else if (m11 > m22) { float s = sqrtf(1 + m11 - m00 - m22) * 2; q = {(y.x + x.y) / s, .25f * s, (z.y + y.z) / s, (z.x - x.z) / s}; }
	else { float s = sqrtf(1 + m22 - m00 - m11) * 2; q = {(z.x + x.z) / s, (z.y + y.z) / s, .25f * s, (x.y - y.x) / s}; }
	return qnorm(q);
}
/* A knight on guard gets its blade there in time if it was watching the right side. It sees the other blade late, and
 * the better it is, the less late: a feint, a fast swing or the moment after its own attack goes through. */
/* the sign is over him: he does not get his blade up any more */
static bool marked(const Fighter &A, const Fighter &D) { return A.player && A.id < 2 && finishers[A.id].offer && finishers[A.id].victim == D.id; }
bool covers(const Fighter &D, const Fighter &A, bool push) {
	const Mind &m = minds[D.id]; const Weapon &V = weapons[D.weapon]; const float skill = D.type ? D.type->skill : .5f;
	if (marked(A, D)) return false;
	if (human(D) || !upright(D) || !D.armed || V.flags & WF_LOOSE || D.weapon == W_BOW || D.stagger > 0 || m.st != M_GUARD || D.stamina < .08f || (game.state != R_FIGHT && drill.foe != D_GUARD)) return false;
	if (D.status[ST_STUN] > 0 || D.begging > 0 || aside(D, A.pos) > .6f || (D.target != A.id && rnd() > skill * .5f)) return false;   /* blows from the side, or from somebody he does not mind */
	V3 tip; bladeOf(D, A, tip); float wrong = fabsf(m.side - clampf(tip.x, -1, 1)) + .7f * fabsf(m.high - clampf(tip.y - 1.25f + A.drop, -1, 1));
	float may = .3f + .9f * skill - .22f * fmaxf(0, V.guard - 1) + (D.two ? .15f : 0) - (weapons[A.weapon].flags & WF_HOOK ? .18f : 0) - (A.charged ? .2f : 0);   /* a dagger is hard to guard with, a second sword helps */
	SYS_Report("LL guard: off by %.2f, may be off by %.2f\n", wrong, may);
	/* the point hardly moves before a push, so there is less to see: how well he reads it is settled when the push starts */
	if (push && A.luck + wrong * .5f > (game.mode == G_OPEN ? .16f : .32f) + .5f * skill) return false;
	return wrong < may;
}
V3 shieldFront(const Fighter &D) { return leftPad(D) && D.shield.p.y > 0 ? rot(D.shield.q, v3(0, 0, -1)) : facing(D); }
float shieldBeat(const Fighter &D) { if (human(D) && !D.two && D.stir > 0 && shieldClass(shieldOf(D)) == SC_SMALL) return PARRY * 1.5f;      /* a buckler that is moved into the blow parries it */
	const Pad *l = leftPad(D); return l && !D.two ? len(l->w) * .40f + (D.off.jab ? 2 : 0) : 0; }
/* A player's shield guards what is near it, seen from the front: the head only when it is up, the legs only when it is down.
 * The disc alone would let blows slip past its rim into the arm that holds it. */
bool shieldAt(const Fighter &D, V3 at) {
	if (!human(D) || drill.noShield || weapons[D.weapon].shield <= 0 || D.shield.p.y <= 0 || D.stun > 0 || !upright(D)) return false;
	V3 d = rot(rotY(-D.yaw), at - D.shield.p);
	return d.x * d.x + d.y * d.y < powf(shieldSize(D) * 1.1f + (shieldClass(shieldOf(D)) == SC_LARGE ? .09f : .15f), 2);
}

/* too near for the point: a push with the shaft in both hands makes room */
static void shove(Fighter &A, Fighter &D) {
	const Weapon &W = weapons[A.weapon]; V3 to = D.pos - A.pos; to.y = 0;
	if (W.kind != K_POINT || !W.twoHanded || A.arms < 2 || len(to) > 1.6f || !upright(D) || A.state != ALIVE || game.state == R_READY || A.rush >= .8f || A.stagger > 0 || dot(norm(to), rot(A.q, v3(0, 0, -1))) < (human(A) ? .3f : -1)) return;
	D.push += norm(to) * ((game.versus ? 2.0f : 5.6f) * weightOf(D)); stagger(D, .45f); stun(D, .25f); D.stamina -= .05f; A.stamina -= .15f;
	if (!human(A)) { Mind &m = minds[A.id]; m.st = M_GUARD; m.t = 0; m.cool = .05f; }
	D.reel = game.versus ? .35f : .8f; wobble(D.c, CHEST, D.pos + v3(0, 1.3f, 0), norm(to) * 4); play(S_BONK, .9f, .8f); jolt(D, .7f); buzz(A, .1f); buzz(D, .2f);
	tell(A, D, "SHOVED BACK", "SHOVED BACK"); SYS_Report("LL %s shoves\n", A.player ? "player" : "knight"); event(E_SHOVE, A.id, D.id, D.pos + v3(0, 1.2f, 0), 1); A.blocked = true;
}

/* what one opponent has to put in the way, and where it was a moment ago */
struct Meet { Fighter *D; bool guard; V3 dPrev, oPrev; float gap0, gapO; };
/* Walls, pillars and the ground. The inner part of a blade stops and jumps back, the last third only scrapes along with sparks: nobody should be safe
 * because he stands with his back to a wall. A pillar between two people stops everything. h: hand, b: tip. True: the blade stops here. */
static bool atWall(Fighter &A, V3 h, V3 b, V3 v, const Meet *meet, int nm) {
	const Weapon &W = weapons[A.weapon]; const bool chain = W.flags & WF_CHAIN && !A.offhand; float u; V3 n; if (!placeHit(h, b, u, n) || u < .02f) return false;
	const V3 x = lerp(h, b, u); const float in = -dot(v, n); const bool fresh = game.clock > A.scrape || A.scrape > game.clock + 1;
	if (n.y > .9f) { /* into the ground: sand flies, and a heavy head shakes it */
		const float f = fmaxf(in, len(v) * .6f); if (!fresh || f < 4.5f) return false;
		A.scrape = game.clock + .4f; dust(x, W.heavy ? 9 : 4, W.heavy ? 1.6f : .9f); play(S_THUD, clampf(f * .05f * (W.heavy ? 1.3f : .7f), .15f, .9f), W.heavy ? .8f : 1.5f); if (W.heavy) { jolt(A, clampf(f * .06f, .3f, .9f)); buzz(A, .1f); }
		event(E_WALL, A.id, -1, x, f, WALL_GROUND, n); return false;
	}
	bool between = false; for (int i = 0; i < nm; i++) if (meet[i].D->state == ALIVE && flat(meet[i].D->pos - x) < 1.0f && dot(meet[i].D->pos - x, n) > 0) between = true;
	const bool stops = in > 3 && (chain || u < (A.jab ? .92f : .68f)) && !between && A.bounce <= 0;
	if (!stops) {
		if (!fresh || len(v) < 4) return false;
		A.scrape = game.clock + .07f; sparks(x, 3); play(S_CLANG, .22f, 1.5f + rnd() * .4f); buzz(A, .04f); event(E_WALL, A.id, -1, x, len(v), WALL_SCRAPE, n); return false;
	}
	A.scrape = game.clock + .25f; sparks(x, 8 + (int)fminf(in, 12)); dust(x, 2, .5f); play(S_CLANG, clampf(in * .07f, .4f, 1), W.heavy ? .7f : .95f + rnd() * .15f); impact(W, .03f, in); jolt(A, .35f + .12f * W.heft); buzz(A, .14f);
	event(E_WALL, A.id, -1, x, in, WALL_STOP, n); A.blocked = true; A.stuck = .12f; A.bounce = .3f; A.arc = 0; if (!human(A)) stagger(A, .45f);
	if (human(A) && in > 5) for (int i = 0; i < ground.blocks; i++) if (const PlaceBlock &k = ground.block[i]; k.h < 1.4f && flat(x - v3(k.x, 0, k.z)) < k.r + .1f) solidBite(A, x, v);      /* a barrel, a crate */
	return true;
}

static const Weapon &offOf(const Fighter &D) { return weapons[D.offW]; }
/* follows the blade through the last frame in small steps, so fast swings cannot skip anything */
/* A slow blade lies against somebody: it goes on its way, he only notices. No harm, no stop, nothing that keeps the real blow away */
void graze(Fighter &A, Fighter &D, V3 at, V3 vel, int mat) {
	const float sp = len(vel); Act &X = acts[D.id];
	if (sp < .25f || !human(A) || A.state != ALIVE || D.state != ALIVE || X.graze > 0) return;
	X.graze = .38f; event(E_GRAZE, A.id, D.id, at, sp, mat, norm(vel));
	if (human(D) || X.led || D.busy > 0 || D.fallen > 0) return;
	const V3 l = rot(rotY(-D.c.yaw), norm(vel)); const float k = clampf(.5f + sp * .4f, .5f, 1); X.roll -= l.x * .07f * k; X.nod -= .10f * k; X.look += l.x * .18f * k; X.lean -= .05f * k;
}
void sweep(Fighter &A, float dt) {
	if (boxes(A)) return;
	if (!A.armed || A.state == DOWN || A.fallen > 0 || (game.versus && A.state != ALIVE)) return;
	const Weapon &W = weapons[A.weapon]; const bool chain = W.flags & WF_CHAIN && !A.offhand; Mind &am = minds[A.id];
	if (A.shove) { A.shove = false; if (Fighter *D = targetOf(A)) if (hostile(A, *D)) { shove(A, *D); if (A.blocked) return; } }
	/* the ball of a flail is a short blade that begins where the chain does */
	V3 hand1 = A.hand, hand0 = A.pHand; Q q1 = A.q, q0 = A.pQ; float z0 = W.z0, z1 = W.z1;
	if (chain) { hand1 = A.hand + rot(A.q, v3(0, 0, -CHAIN_AT)); hand0 = A.pTip; q1 = A.ballQ; q0 = A.pBallQ; }
	auto stopAt = [&](V3 h, Q q) { if (!chain) { A.hand = h; A.q = q; } else { A.ballV = A.ballV * -.25f; } };
	V3 tip0 = hand0 + rot(q0, v3(0, 0, -z1)), tip1 = hand1 + rot(q1, v3(0, 0, -z1));
	float dist = len(tip1 - tip0); int n = (int)clampf(dist / .03f, 1, 24);
	float tame = fminf(1, 24 * dt / fmaxf(dist, .001f)); /* nobody swings faster than 24 m/s; only a corrected position does */
	tame *= solidTame(A);
	/* running and leaping do not cut by themselves */
	V3 carry = A.vel + A.push; { float l = len(carry); carry = l > 2.2f ? carry * (1 - 2.2f / l) : v3(0, 0, 0); }
	/* who is near enough */
	static Meet meet[MAXF]; int nm = 0; static s16 near_[MAXBODY]; int nb = 0; V3 mid = (hand0 + hand1) * .5f; const float far = z1 + W.edge + len(hand1 - hand0) * .5f;
	for (auto &D : fighters) {
		if (D.state == DOWN || &D == &A || !hostile(A, D)) continue;
		V3 d = D.pos - A.pos; d.y = 0; if (len(d) > far + weapons[D.weapon].z1 + 1.4f) continue;
		Meet &k = meet[nm++]; const Weapon &V = weapons[D.weapon]; k.D = &D; k.gap0 = k.gapO = 9; k.dPrev = k.oPrev = v3(0, 0, 0); float s, t;
		/* a staggering knight holds his sword too loosely to stop a counter; fists and bows stop nothing */
		k.guard = !marked(A, D) && upright(D) && D.armed && A.state == ALIVE && !A.blocked && A.dull <= 0 && !(human(A) && !human(D) && D.stagger > .3f) && !(V.flags & WF_LOOSE) && D.weapon != W_BOW && D.status[ST_STUN] <= 0;
		if (!k.guard) continue;
		V3 f = rot(q0, v3(0, 0, -1)), hd = D.pHand, fd = rot(D.pQ, v3(0, 0, -1));            /* where the blades were at the start of the frame */
		k.gap0 = apart(hand0 + f * .1f, hand0 + f * z1, hd + fd * .05f, hd + fd * V.z1, s, t, k.dPrev);
		if (D.two) { fd = rot(D.off.pQ, v3(0, 0, -1)); k.gapO = apart(hand0 + f * .1f, hand0 + f * z1, D.off.pHand + fd * .05f, D.off.pHand + fd * offOf(D).z1, s, t, k.oPrev); }
	}
	for (int i = 0; i < MAXBODY; i++) {
		const Body &o = bodies[i];
		if (!o.used || o.owner == A.id || o.owner == OWN_HELD || o.cool > 0) continue;
		if (o.owner == OWN_LOOSE ? !A.player || o.hidden || o.fade > 0 : !hostile(A, fighters[o.owner])) continue;
		V3 d = o.pos - mid; float r = far + len(o.hi) * 1.15f + .05f; if (dot(d, d) < r * r) near_[nb++] = i;
	}
	bool hard = false; if (dist > 4 * dt && A.state == ALIVE && A.dull <= 0 && !A.blocked) { hard = fminf(tip0.y, tip1.y) < .05f; if (!hard) placeClamp(A.pos, z1 + .8f, &hard); }      /* is there anything hard near at all */
	V3 lastP = hand0; Q lastQ = q0; Trail *tr = trails[A.id]; int &tn = trailN[A.id];
	for (int s = 1; s <= n; s++) {
		float t = s / (float)n;
		V3 h = lerp(hand0, hand1, t); Q q = nlerp(q0, q1, t);
		V3 f = rot(q, v3(0, 0, -1)), up = rot(q, v3(0, 1, 0)), mv = (h + f * z1) - (lastP + rot(lastQ, v3(0, 0, -z1)));
		V3 off = up * (dot(mv, up) >= 0 ? W.edge : -W.edge);
		V3 a = h + f * z0 + off, b = h + f * z1 + off;
		if (!A.offhand && !(W.flags & WF_LOOSE) && (s % 2 == 0 || s == n)) tr[tn++ % 40] = {h + f * (z0 + (z1 - z0) * .45f) + off, b, clampf(dist / dt / 14, 0, 1)};
		auto across = [&](V3 v) { return W.kind == K_POINT ? v - f * dot(v, f) : v; };   /* a thrust slides along the other blade, only covers() can turn it away */
		auto speedAt = [&](float z) { return ((h + f * z) - (lastP + rot(lastQ, v3(0, 0, -z)))) * (n / dt) * tame - carry; };
		for (int i = 0; i < nm && !A.blocked; i++) {
			Meet &k = meet[i]; if (!k.guard) continue;
			Fighter &D = *k.D; const Weapon &V = weapons[D.weapon]; const Mind &dm = minds[D.id];
			V3 hd = lerp(D.pHand, D.hand, t); Q qd = nlerp(D.pQ, D.q, t); V3 fd = rot(qd, v3(0, 0, -1)), d; float u, v;
			float gap = apart(h + f * .1f, h + f * z1, hd + fd * .05f, hd + fd * V.z1, u, v, d);
			if (drill.noSword && human(D)) gap = 9;
			bool through = k.gap0 < .35f && gap < .35f && dot(d, k.dPrev) < 0 && u > .01f && u < .99f && v > .01f && v < .99f;
			/* a sword held still in the way is a guard and covers a little more than its own width */
			float thick = human(D) && len(D.w) < 3 && D.stun <= 0 ? (V.kind == K_POINT ? .06f : .13f) : V.kind != K_POINT && (human(D) || dm.st == M_GUARD) ? .07f : .035f;
			if (chain) thick += .03f;
			V3 va = across(speedAt(.1f + (z1 - .1f) * u)), vd = cross(D.w, fd * (.05f + (V.z1 - .05f) * v)), x = h + f * (.1f + (z1 - .1f) * u);
			/* a player turns a thrust away by moving his blade against it */
			bool thrusting = W.kind == K_POINT && A.jab && human(D) && D.stun <= 0 && D.rush < .75f;
			if (thrusting && gap < .10f && len(vd) > 1.2f) { clash(A, D, x, speedAt(z1), len(vd), false, false, true); stopAt(h, q); return; }
			/* a player who knocks at a striking blade means the blade, not the body behind it */
			if (human(A) && !human(D) && !A.offhand && dm.st == M_SWING && dm.atk <= SW_LEAP && A.target == D.id && A.rush < .75f && A.knock * .5f > PARRY && gap < .45f && gap < k.gap0) { clash(A, D, x, va, len(vd), false); stopAt(h, q); return; }
			/* only the one who strikes is stopped, the other one guards */
			if ((gap < thick || through) && len(va) > 2.2f && len(va) >= len(vd) * .8f && (through || dot(va, d) < 0)) { clash(A, D, x, va, len(vd), false); stopAt(h, q); return; }
			k.dPrev = d; k.gap0 = gap;
			if (D.two) {
				V3 ho = lerp(D.off.pHand, D.off.hand, t), fo = rot(nlerp(D.off.pQ, D.off.q, t), v3(0, 0, -1));
				gap = apart(h + f * .1f, h + f * z1, ho + fo * .05f, ho + fo * offOf(D).z1, u, v, d); va = across(speedAt(.1f + (z1 - .1f) * u)); vd = cross(D.off.w, fo * (.05f + (offOf(D).z1 - .05f) * v)); x = h + f * (.1f + (z1 - .1f) * u);
				through = k.gapO < .35f && gap < .35f && dot(d, k.oPrev) < 0 && u > .01f && u < .99f && v > .01f && v < .99f;
				if (thrusting && gap < .12f && len(vd) > .8f) { clash(A, D, x, speedAt(z1), len(vd), false, true, true); stopAt(h, q); return; }
				if ((gap < (D.stun > 0 ? .035f : .09f) || through) && len(va) > 2.2f && len(va) >= len(vd) * .8f && (through || dot(va, d) < 0)) { clash(A, D, x, va, len(vd), false, true); stopAt(h, q); return; }
				k.oPrev = d; k.gapO = gap;
			}
			if (human(D) && !drill.noShield && D.shield.p.y > 0 && V.shield > 0) { /* the shield on the Nunchuk hand */
				V3 nrm = rot(D.shield.q, v3(0, 0, -1)), c = D.shield.p; float da = dot(a - c, nrm), db = dot(b - c, nrm);
				if (da * db < 0) { V3 y = lerp(a, b, da / (da - db)); V3 sv = speedAt(z1 * .8f); if (len(y - c) < shieldSize(D) + .04f && len(sv) > 2) { clash(A, D, y, sv, shieldBeat(D), true); stopAt(h, q); return; } }
			}
		}
		/* a quick step aside at the last moment */
		if (!A.player && am.st == M_SWING) for (int i = 0; i < nm; i++) {
			Fighter &D = *meet[i].D; if (D.dodge <= 0 || D.perfect) continue;
			float u, v; V3 d; if (apart(a, b, D.ghost + v3(0, .5f, 0), D.ghost + v3(0, 1.6f, 0), u, v, d) > .34f) continue;
			perfectDodge(D, A.id);
		}
		int best = -1; float b0 = 2, b1 = 0; Mat bm = M_FLESH;
		for (int i = 0; i < nb; i++) {
			const Body &o = bodies[near_[i]]; if (!o.used || o.cool > 0 || o.owner == A.id) continue;
			if (o.owner >= 0 && (fighters[o.owner].dodge > 0 || fighters[o.owner].safe > 0)) continue;
			float t0, t1; Mat m;
			if (bodySegment(o, a, b, t0, t1, m) && t0 < b0) { best = near_[i]; b0 = t0; b1 = t1; bm = m; }
		}
		if (best >= 0 && A.dull <= 0 && !A.blocked && !(A.offhand && human(A) && pads[A.pad].nunchuk && am.off <= 0 && !leftPad(A))) {   /* the second sword only cuts when told to, moving the guard is no blow */
			Fighter *D = bodies[best].owner >= 0 ? &fighters[bodies[best].owner] : NULL;
			float z = z0 + (z1 - z0) * (b0 + b1) * .5f;
			V3 v = speedAt(z), vp = v - f * dot(v, f); float sp = len(vp), th = dot(v, f);
			bool point = W.kind == K_POINT; if (len(carry) <= 0) th -= fmaxf(0, dot(A.vel, f));   /* running into someone is not a thrust */
			/* a player's push is a push although his wrist turns meanwhile */
			const float pure = !human(A) ? W.twoHanded && point ? .6f : 1.3f : point ? W.twoHanded ? .22f : .45f : .7f;
			bool stab = th > (human(A) ? .9f : 1.1f) && A.jab && th > sp * pure, shaft = W.twoHanded && point && W.z0 + (W.z1 - W.z0) * b1 < 1.2f;
			if (W.kind == K_EDGE && W.z1 > 1.5f) shaft = false;
			if (shaft) { stab = false; if (sp < 3) { lastP = h; lastQ = q; continue; } }   /* leaning on somebody with the shaft is nothing yet */
			if (D && A.player && finishBlow(A, *D, stab ? f * th : vp, stab)) return;
			if (D && (stab || sp > 1.6f) && bodies[best].bone != SHIELD && !solidLies(A, D->id) && covers(*D, A, stab && point)) {
				V3 x = h + f * z; Q turn = lookQ(x + v3(0, .12f, 0) - D->hand, rot(D->q, v3(0, 1, 0))); D->q = nlerp(D->q, turn, .85f);
				clash(A, *D, x, v, 0, false, false, stab && point); stopAt(h, q); return;
			}
			if (D && A.state == ALIVE && sp + fabsf(th) > 2 && !(W.flags & (WF_CHAIN | WF_HOOK)) && shieldAt(*D, h + f * z) && dot(shieldFront(*D), A.pos - D->pos) > 0) { clash(A, *D, D->shield.p, v, shieldBeat(*D), true); stopAt(h, q); return; }
			if (stab) struck(A, D, best, h + f * z1, f * th, th * 2.6f, 1, bm, true, false);
			else if (sp > 1.6f) struck(A, D, best, h + f * z + off, vp, sp, fabsf(dot(vp, up)) / fmaxf(sp, .01f), bm, false, shaft);
			else if (D) graze(A, *D, h + f * z, vp, bm);
			if (A.stuck > 0) { stopAt(h, q); A.w = A.w * -.15f; return; }
		}
		if (hard && (s % 2 == 0 || s == n) && atWall(A, chain ? lastP : h, b, speedAt(z1), meet, nm)) { stopAt(lastP, lastQ); A.w = A.w * -.3f; return; }
		lastP = h; lastQ = q;
	}
}

/* Bare hands of a player. A push or a swing of the remote is a punch of that hand, button 2 one of the other, as long as that holds no shield.
 * The remote starts it and says how: a push goes straight, a swing comes in from the side, pointing up means the head. The fist then finds its own way to him, for a hand that only
 * follows the remote never gets there. Three quick ones that land are a combination, and the third throws him back or down. Weaker than any weapon, but quick, and it staggers. */
#include "rules.h"
#include "events.h"
#include "finisher.h"
#include <math.h>
static const float OUT = .095f, BACK = .20f, AGAIN = .27f, FAR = 1.95f;
static const float MIGHT = .42f;     /* of a blow that goes as fast */
static const float ARM = .74f;      /* from the shoulder, with the breast turned into it */

static Fighter *before(Fighter &A) {
	Fighter *best = targetOf(A); auto near_ = [&](const Fighter &o) { return hostile(A, o) && o.state != DOWN && flat(o.pos - A.pos) < FAR && aside(A, o.pos) < .6f; };
	if (best && best->state == ALIVE && near_(*best)) return best;
	best = NULL; float b0 = 9; for (auto &o : fighters) if (o.state == ALIVE && near_(o) && flat(o.pos - A.pos) < b0) { b0 = flat(o.pos - A.pos); best = &o; }
	return best;
}
static V3 shoulder(const Fighter &A, bool left) { return A.pos + rot(rotY(A.yaw), v3(left ? -.17f : .17f, 1.41f, -.06f) * A.c.size) - v3(0, A.drop, 0); }
bool punch(Fighter &A, bool left, float force, float bow) {
	Act &X = acts[A.id]; if (!upright(A) || A.busy > 0 || A.stun > 0 || A.stagger > .3f || A.grab > 0 || A.kick >= 0 || X.punchRest > 0 || A.dull > .1f || A.stamina < .05f || game.state == R_READY) return false;
	X.punch = 0; X.punchRest = AGAIN; X.left = left; X.landed = false; X.force = force; X.bow = bow; if (X.comboT <= 0) X.combo = 0;
	A.stamina -= .06f * A.mods.cost; A.dull = 0;
	const Q Y = rotY(A.yaw); const V3 f = rot(conj(Y) * A.q, v3(0, 0, -1)); const float size = A.c.size;
	X.aim = v3(left ? .04f : -.04f, 1.42f + clampf(f.y, -.5f, .4f) * .35f, -.95f) * size; X.at = -1;         /* nobody there: into the air */
	if (Fighter *D = before(A)) {
		X.at = D->id; X.bone = (f.y > -.12f || X.combo == 2) && has(D->c, HEAD) && D->c.size < 1.2f * size ? HEAD : has(D->c, CHEST) ? CHEST : PELVIS;
		const float gap = flat(D->pos - A.pos) - .80f * size; if (gap > 0) A.push += facing(A) * fminf(gap * 9, 5.5f);      /* a step into it */
	}
	event(E_SWING, A.id, -1, A.hand, 9 + 4 * force, W_FIST); return true;
}
static void land(Fighter &A, V3 from, V3 to, V3 vel) {
	Act &X = acts[A.id]; int id = -1; float b0 = 2, b1 = 0; Mat mat = M_FLESH;
	const V3 d = norm(to - from), end = to + d * .17f;
	for (int i = 0; i < MAXBODY; i++) {
		const Body &o = bodies[i]; if (!o.used || (o.cool > 0 && o.owner < 0) || o.owner == A.id || o.hidden) continue;
		if (o.owner >= 0 && (!hostile(A, fighters[o.owner]) || fighters[o.owner].dodge > 0 || fighters[o.owner].safe > 0)) continue;
		if (len(o.pos - to) > 1.2f + len(o.hi)) continue;
		float t0, t1; Mat m; if (bodySegment(o, from, end, t0, t1, m) && t0 < b0) { id = i; b0 = t0; b1 = t1; mat = m; }
	}
	(void)b1; if (id < 0) return;
	X.landed = true; const V3 at = from + (end - from) * b0; Fighter *D = bodies[id].owner >= 0 ? &fighters[bodies[id].owner] : NULL;
	if (D && finishBlow(A, *D, vel, true)) return;
	/* a blade is slow to stop a fist */
	if (D && D->state == ALIVE && bodies[id].bone != SHIELD && D->stagger <= 0 && X.combo < 2 && rnd() < .18f && covers(*D, A, false)) { X.combo = 0; X.comboT = 0; clash(A, *D, at, vel, 0, false); return; }
	/* a fist goes badly through mail and hardly through plate */
	const int bone = bodies[id].bone, on = bone == HELMET ? HEAD : bone; const float skin = D && on < HELMET && slotOf[on] >= 0 && (bone == HELMET || D->armor[on] > 0) ? 1 - .42f * armorSets[D->kit.armor[slotOf[on]]].stop : 1, reeled = D ? D->stagger : 0;
	const bool face = D && bodies[id].bone == HEAD, third = D && D->state == ALIVE && X.combo == 2; const float arc = A.arc, rush = A.rush; A.arc = 2; A.rush = 0;
	struck(A, D, id, at, vel, len(vel) * MIGHT * X.force * (third ? 1.45f : 1) * (face ? .62f : 1) * skin, 1, mat, false, false); A.arc = arc; A.rush = rush; A.stuck = 0; A.blocked = false;
	if (!D || bone == SHIELD) return;
	if (!third && D->state == ALIVE) D->stagger = fminf(D->stagger, fmaxf(reeled, .20f));      /* he can hit back */
	X.combo++; X.comboT = .95f;
	if (third) { X.combo = 0; X.comboT = 0; X.punchRest = .55f; if (D->state == ALIVE) { const V3 go = v3(d.x, 0, d.z); if (weightOf(*D) < 1.3f && skin > .55f && game.mode == G_OPEN) knockDown(*D, go * 2.6f + v3(0, .8f, 0), 1, A.id); else { D->push += go * 3; stagger(*D, .7f); } } }
}
void punchStep(Fighter &A, V3 gw, float dt) {
	Act &X = acts[A.id]; if (dt <= 0) return;
	X.punchRest = fmaxf(0, X.punchRest - dt); X.comboT = fmaxf(0, X.comboT - dt); A.shove = false;
	const float s = len(gw); if (s < 3) { X.swung = false; X.sweep = 0; } X.sweep += s * dt; if (!A.jab) X.pushed = false;
	if (A.jab && !X.pushed) { if (punch(A, A.lefty, 1, 0)) X.pushed = X.swung = true; }
	else if (s > 7 && X.sweep > .30f && !X.swung) { const V3 w = rot(conj(rotY(A.yaw)), gw); if (punch(A, A.lefty, 1.15f, clampf(w.y * .12f, -1, 1))) X.swung = true; }   /* turning to the left it comes from the right */
	if (X.punch < 0) return;
	if (!upright(A) || A.busy > 0) { X.punch = -1; return; }
	X.punch += dt; const float t = X.punch; if (t > OUT + BACK) { X.punch = -1; return; }
	const Q Y = rotY(A.yaw); const float size = A.c.size, side = X.left ? -1 : 1; const V3 sh = shoulder(A, X.left);
	if (X.at >= 0 && !X.landed && has(fighters[X.at].c, X.bone)) X.aim = rot(conj(Y), bodies[fighters[X.at].c.body[X.bone]].pos - A.pos);
	V3 aim = A.pos + rot(Y, X.aim) - sh; const float far = len(aim); aim = sh + norm(aim) * fminf(far, ARM * size);
	const float u = t < OUT ? 1 - powf(1 - t / OUT, 2) : 1 - (t - OUT) / BACK, k = t < OUT ? u : u * u * (3 - 2 * u);
	const V3 bent = rightOf(A) * (X.bow * .26f * size * sinf(fminf(1, k) * (float)M_PI)); const bool own = X.left == A.lefty;      /* the hand that holds things */
	if (own) A.hand = lerp(A.hand, aim, k) + bent; else { X.handL = aim + bent; X.holdL = k; }
	const float into = k * dt / (OUT * .6f); if (t < OUT) { X.twist = clampf(X.twist + side * .50f * into, -.6f, .6f); X.lean = fminf(X.lean + .16f * into, .25f); }
	if (!X.landed && t >= OUT * .6f && t < OUT + .08f) land(A, sh, aim, norm(aim - sh) * 9 + rightOf(A) * (-X.bow * 3));
}

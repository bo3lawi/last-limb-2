/* What fighters do besides swinging: quick steps, kicks, shield bashes, the heavy blow, throwing, picking up. And how the buttons
 * of a player become all this. Buttons (n: with a Nunchuk, d: without one):
 *   walk             n stick              d d-pad
 *   quick step       n C + stick          d the same direction twice
 *   kick             n C alone or forward d up twice
 *   left hand        n Z                  d 2        throws what lies in it, else the second sword cuts, else the shield (or the shaft) bashes
 *   target           n d-pad left, right; or hold C and flick the stick        d -
 *   pick up, swap    B
 *   throw            hold B and swing or push
 *   throw the shield n hold B and press Z       (with a second remote: B on both)
 *   heavy blow       hold the weapon back over the shoulder for a moment, then strike
 *   fury             bar full: weapon held up, then Z (or 2); or d-pad up: with a Nunchuk at any time, else with the weapon up
 *   finisher         the swing that the sign over a broken enemy asks for (finisher.cpp)
 * A, +, 1, HOME belong to the screens (main.cpp). Nothing here works in the tutorial or before a round has begun. */
#include "alive.h"
#include "dress.h"
#include "rules.h"
#include "style.h"
#include <wiiuse/wpad.h>

static bool may(const Fighter &A) { return upright(A) && A.busy <= 0 && A.begging <= 0 && A.stun <= 0 && game.state != R_READY && !(drill.on && !drill.moves && A.player); }

/* ------------------------------------------------------------------ feet */
bool dodge(Fighter &A, V3 dir) {
	if (!may(A) || (game.stand && A.player) || A.dodge > 0 || A.dodgeRest > 0 || A.legs < 2 || A.stagger > .45f || A.stamina < .10f || A.grab > 0) return false;
	dir.y = 0; if (len(dir) < .1f) dir = facing(A) * -1; dir = norm(dir);
	A.dodge = .27f * A.mods.dodge; A.dodgeV = dir * (6.4f * builds[A.kit.build].speed * (.6f + .4f * slowed(A))); A.dodgeRest = .55f; A.ghost = A.pos; A.perfect = false; A.kick = -1; A.stagger = 0;
	A.stamina -= .13f * A.mods.cost; play(S_WHOOSH, .35f, 1.5f); dust(A.pos + v3(0, .05f, 0), 3, .6f); event(E_DODGE, A.id, -1, A.pos, 0, 0, dir);
	return true;
}
void perfectDodge(Fighter &D, int by) {
	if (D.perfect) return;
	D.perfect = true; if (by >= 0 && !(fighters[by].mods.flags & MF_FEARLESS)) stagger(fighters[by], 1.0f);
	event(E_PERFECT, D.id, by, D.pos + v3(0, 1, 0)); if (!D.player) return;
	say(D, "PERFECT DODGE", SAY_GOOD); D.riposte = 1.4f; D.stamina = fminf(1, D.stamina + .15f); play(S_CHEER, .5f, 1.1f); buzz(D, .1f);
	drama(.35f, .55f * D.mods.slowmo, true); if (D.mods.flags & MF_DODGE_STRIKE) { D.charged = true; D.charge = 1; D.keep = 2; }
}
bool kick(Fighter &A) {
	if (!may(A) || A.kick >= 0 || A.kickRest > 0 || A.legs < 2 || A.dodge > 0 || A.stagger > .2f || A.stamina < .08f || A.grab > 0) return false;
	A.kick = 0; A.kicked = false; A.kickRest = .75f; A.stamina -= .09f * A.mods.cost; play(S_WHOOSH, .4f, .8f); return true;
}
/* ------------------------------------------------------------------ the left hand */
/* a second remote in it */
Pad *leftPad(const Fighter &A) {
	if (!A.player || A.id > 1 || !human(A) || game.split || game.versus || A.arms < 2) return NULL;
	const int l = game.side[A.id].left; return l >= 0 && l != A.pad && pads[l].conn && pads[l].mp && pads[l].calibrated ? &pads[l] : NULL;
}
bool leftTake(int pad) {
	Side &s = game.side[SLOT_RED]; if (game.split || game.versus || game.coop || pad < 0 || pad == s.pad || !pads[pad].conn || !pads[pad].mp) return false;
	s.left = s.left == pad ? -1 : pad; if (s.left >= 0) { inputRecentre(pad); inputRumble(pad, .2f); } return true;
}
/* Help with throwing: v is the throw that would hit, go the way it was thrown. Only a little is turned, so a bad throw misses. */
static V3 helped(V3 go, V3 v) {
	const float HELP = .30f, off = atan2f(go.x * v.z - go.z * v.x, go.x * v.x + go.z * v.z);      /* the sign is that of rotY backwards */
	return rot(rotY(off - clampf(off, -HELP, HELP)), v);
}
const ShieldKind shieldKinds[SHIELD_CLASSES] = {{1, 1, 1, 1, 1, 1, 1.35f}, {.80f, 1.5f, 1.05f, .60f, .85f, 1.15f, .8f}, {1.35f, .70f, .84f, 1.35f, 1.35f, .72f, 1.1f}};
int shieldOf(const Fighter &f) {
#ifdef LL_SHIELD   /* test: this one */
	return LL_SHIELD;
#endif
	const int k = f.shieldKind ? f.shieldKind : game.side[f.id & 1].look.shieldKind; if (k && k < SHIELDS) return k;
	return weapons[f.weapon].shield < .2f ? SHIELD_BUCKLER : SHIELD_ROUND;
}
float shieldSize(const Fighter &f) { return weapons[f.weapon].shield * shieldKinds[shieldClass(shieldOf(f))].size; }
static bool bashes(const Fighter &A) { return A.arms == 2 && (human(A) ? !weapons[A.weapon].twoHanded && carries(A) : A.hasShield); }
bool throwOff(Fighter &A) {
	if (!may(A) || A.knives == 0 || A.bashRest > 0 || A.arms < 1 || A.stagger > .3f) return false;
	const int w = A.kit.off; const Weapon &W = weapons[w]; V3 from = A.pos + facing(A) * .35f + rightOf(A) * (A.lefty ? .2f : -.25f) + v3(0, 1.45f * A.c.size - A.drop, 0); from.y = fmaxf(from.y, .3f);
	Fighter *D = targetOf(A); float fast = w == W_KNIFE ? 16 : w == W_HATCHET ? 13 : 11; V3 v;
	if (D && D->state == ALIVE && aside(A, D->pos) < .8f) {
		float h = w == W_BOMB ? A.player ? .95f : .25f : D->fallen > 0 ? .25f : (w == W_BOTTLE || w == W_ROCK ? 1.55f : 1.22f) * D->c.size - D->drop; float miss = A.player ? 0 : (1 - (A.type ? A.type->skill : .5f)) * .35f;
		v = aimThrow(from, D->pos + v3(rnd2() * miss, h + rnd2() * miss, rnd2() * miss), D->vel * .8f, fast, 9.8f); if (A.player) v = helped(facing(A), v);
	} else { V3 f = facing(A); if (A.player) { V3 b = rot(A.q, v3(0, 0, -1)); if (dot(b, f) > .5f) f = norm(b); } v = f * fast + v3(0, 1.6f, 0); }
	if (itemThrow(A, w, from, v, W.fly * A.mods.thrown * A.might, -1) < 0) return false;
	A.knives--; A.bash = .06f; A.bashed = true; A.bashRest = w == W_KNIFE ? .32f : .55f; A.stamina -= .05f * A.mods.cost; play(S_WHOOSH, .6f, 1.3f); event(E_THROW, A.id, -1, from, len(v), w, norm(v));
	return true;
}
/* the shield flies flat, like a plate, and lies there until he takes it again with B */
bool throwShield(Fighter &A) {
	if (!may(A) || !carries(A) || drill.on || !game.disarm || A.bashRest > 0 || A.stagger > .3f || A.grab > 0) return false;      /* also out of breath: whoever throws it away is glad to be rid of it */
	const ShieldKind &K = shieldKinds[shieldClass(shieldOf(A))]; V3 from = A.pos + facing(A) * .45f + rightOf(A) * -.15f + v3(0, 1.30f * A.c.size - A.drop, 0), v; Fighter *D = targetOf(A); const float fast = 14 * K.fly; from.y = fmaxf(from.y, .3f);
	if (D && D->state == ALIVE && aside(A, D->pos) < .8f && flat(D->pos - A.pos) < 14) v = helped(facing(A), aimThrow(from, D->pos + v3(0, D->fallen > 0 ? .25f : 1.2f * D->c.size - D->drop, 0), D->vel * .8f, fast, 9.8f));
	else v = facing(A) * fast + v3(0, 1.8f, 0);
	const int i = itemThrow(A, W_SHIELD, from, v, weapons[W_SHIELD].fly * K.hit * A.mods.thrown * A.might); if (i < 0) return false;
	items[i].kind = shieldOf(A); A.bUsed = true;      /* letting go of B takes nothing now */ items[i].whose = A.id; A.noShield = true; A.shieldAt = i; A.bash = .06f; A.bashed = true; A.bashRest = .65f; A.stamina = fmaxf(.02f, A.stamina - .08f * A.mods.cost);
	play(S_WHOOSH, .9f, .7f); buzz(A, .15f); event(E_THROW, A.id, -1, from, len(v), W_SHIELD, norm(v)); return true;
}
bool bash(Fighter &A) {
	if (!may(A) || A.bashRest > 0 || A.stagger > .3f || A.grab > 0 || A.stamina < .08f) return false;
	if (A.two && !leftPad(A)) { Mind &m = minds[A.id]; if (m.off > 0) return false; m.off = OFF_TIME; A.bashRest = 1.0f; A.stamina -= .06f * A.mods.cost; return true; }
	if (A.knives > 0) return throwOff(A);
	if (A.arms < 2) return false;
	if (boxes(A) && !bashes(A)) return punch(A, !A.lefty, 1, -.6f);
	A.hiding = 0; A.bash = 0; A.bashed = false; A.bashRest = bashes(A) ? .65f * (human(A) ? shieldKinds[shieldClass(shieldOf(A))].rest : 1) : .85f; A.stamina -= .08f * A.mods.cost; play(S_WHOOSH, .35f, .9f); return true;
}
/* boot, shield and shaft land */
static void push(Fighter &A, bool boot) {
	const bool shield = !boot && bashes(A); const float far = (boot ? 1.35f : shield ? 1.30f : 1.20f) * (.5f + .5f * A.c.size) + (A.run > .5f ? .25f : 0); const int kind = shield && human(A) ? shieldOf(A) : 0; const float k = boot ? A.mods.kick : kind ? shieldKinds[shieldClass(kind)].bash : 1; int hits = 0, done = 0;
	const int most = A.mods.flags & MF_KICK_KNOCK || !boot ? 2 : 1;
	for (int n = 0; n < most; n++) {
		Fighter *D = NULL; float best = far;
		for (auto &o : fighters) {
			if (o.state != ALIVE || !hostile(A, o) || done & 1 << o.id || o.dodge > 0 || o.safe > 0 || o.busy > 0 || aside(A, o.pos) > .5f || o.begging > 7) continue;
			float d = flat(o.pos - A.pos) - .3f * (o.c.size - 1); if (d < best) { best = d; D = &o; }
		}
		if (!D) break;
		hits++; done |= 1 << D->id; Fighter &o = *D; Mind &m = minds[o.id]; V3 dir = o.pos - A.pos; dir.y = 0; dir = norm(dir); V3 at = o.pos + v3(0, (boot ? .95f : 1.2f) * o.c.size - o.drop, 0) - dir * .15f;
		const Attack *a = m.list && m.now >= 0 ? &m.list[m.now] : NULL; const bool steady = o.mods.flags & MF_STEADY || (a && a->flags & AT_ARMORED && (m.st == M_WIND || m.st == M_SWING)), open = o.stagger > .3f, striking = !o.player && m.st == M_SWING && !(a && a->flags & AT_BREAK);
		play(S_BONK, 1, boot ? .7f : shield ? 1 : .85f); jolt(A, .4f); jolt(o, 1); buzz(A, .1f); buzz(o, .25f); game.hitstop = .04f; wobble(o.c, boot ? PELVIS : CHEST, at, dir * (boot ? 6 : 5));
		event(boot ? E_KICK : E_BASH, A.id, o.id, at, k, 0, dir);
		const float w = weightOf(o); if (o.held < 0 && o.stamina > 0) o.stamina -= (boot ? .22f : .15f) * k * o.mods.guard;
		if (o.fallen > 0) { /* on the ground: the heel */ play(S_THUD, 1, 1.4f); wound(o, .16f * k * A.might, A.id, K_BY_CRUSH); say(A, "STAMPED", SAY_GOOD); continue; }
		if (o.player) { /* a player with the shield in front of him only slides back */
			bool held = shieldAt(o, at + v3(0, .15f, 0)) && dot(shieldFront(o), dir) < 0;
			pushBack(o, dir * ((game.versus ? 3.2f : 4.2f) * k * (held ? .6f : 1))); if (held) { say(o, "BLOCKED", SAY_GOOD); stagger(o, .1f); if (o.stamina <= .02f) { stagger(o, 1); stun(o, .9f); o.stamina = .25f; say(o, "YOUR GUARD IS BROKEN", SAY_BAD); event(E_GUARD, A.id, o.id, at); } continue; }
			stagger(o, .55f); stun(o, .3f); o.reel = .4f; tell(A, o, boot ? "KICKED" : "SHIELD BASH", "PUSHED BACK"); if (A.type && A.type->flags & FB_BOSS && !boot) knockDown(o, dir * 3, .9f, A.id);
			if (o.stamina <= .02f) o.stamina = .2f;
			continue;
		}
		if (steady) { pushBack(o, dir * (1.4f * k)); say(A, "HE STANDS LIKE A TREE", SAY_BAD); if (o.stamina <= .02f) { o.stamina = .4f; stagger(o, 1.4f); m.st = M_STAGGER; m.t = 0; say(A, "OFF BALANCE - strike now", SAY_GOOD); event(E_GUARD, A.id, o.id, at); } continue; }
		pushBack(o, dir * ((boot ? o.hasShield && !open ? 3.4f : 5.8f : 3.6f) * k)); wound(o, (kind == SHIELD_SPIKED ? .09f : .02f) * k * w, A.id, kind == SHIELD_SPIKED ? K_BY_IMPALE : K_BY_CRUSH); if (kind == SHIELD_SPIKED) bleed(at, dir * -1, 8, 1.4f, .5f); if (o.state != ALIVE) continue;
		const bool over = (boot && (A.mods.flags & MF_KICK_KNOCK || open || A.run > .6f || (game.mode == G_OPEN && w * k > 1.25f))) || (!boot && (A.run > .6f || (open && (w > 1.2f || (kind && shieldClass(kind) == SC_LARGE)))));
		if (over && !(o.type && o.type->flags & FB_CLASSIC && game.mode != G_OPEN && !open)) { knockDown(o, dir * (2.6f * k) + v3(0, 1.1f, 0), 1.2f, A.id); say(A, "DOWN HE GOES", SAY_GOOD); }
		else if (striking && !boot) { say(A, "PARRY - strike now", SAY_GOOD); stagger(o, 1.2f); parried(o, A); }
		else { say(A, o.hasShield ? "SHIELD OPEN - strike now" : boot ? "KICKED" : "SHIELD BASH", SAY_GOOD); stagger(o, boot ? o.hasShield ? 1.0f : .75f : .8f); }
	}
	if (hits) return;
	event(boot ? E_KICK : E_BASH, A.id, -1, A.pos + facing(A) * .8f);
	/* a boot also moves what lies there */
	if (boot) for (auto &b : bodies) if (b.used && b.dyn && b.owner == OWN_LOOSE && b.fade <= 0) { V3 d = b.pos - (A.pos + facing(A) * .7f); d.y = 0; if (len(d) < .5f && b.pos.y < .8f) { b.asleep = false; b.still = 0; b.v += facing(A) * 4 + v3(0, 1.6f, 0); b.w += v3(rnd2(), rnd2(), rnd2()) * 8; } }
}
void footAndShield(Fighter &A, float dt) {
	if (A.kick >= 0) { A.kick += dt; if (!A.kicked && A.kick > .14f && upright(A)) { A.kicked = true; push(A, true); } if (A.kick > .48f) A.kick = -1; }
	if (A.bash >= 0) { A.bash += dt; if (!A.bashed && A.bash > .10f && upright(A)) { A.bashed = true; push(A, false); } if (A.bash > .34f) A.bash = -1; }
}

/* ------------------------------------------------------------------ the right hand */
void throwHeld(Fighter &A, V3 v) {
	if (A.weapon == W_FIST && A.held < 0) return;
	const Weapon &W = weapons[A.weapon]; const int w = A.weapon, part = A.held; float power = W.fly * A.mods.thrown * A.might * (A.charged ? 1.5f : 1); V3 from = A.hand + rot(A.q, v3(0, 0, -W.z1 * .3f)); u8 fx = A.mods.fx ? A.mods.fx : A.kit.fx; bool two = A.two;
	A.held = -1; int i = itemThrow(A, w, from, v, power, part); if (i >= 0) items[i].fx = fx; else if (part >= 0) { bodies[part].owner = OWN_LOOSE; bodies[part].dyn = true; }
	if (two && W.dual) { itemNew(w == W_DUAL ? W_SCIMITAR : w == W_SICKLES ? W_CLEAVER : w, A.off.hand, A.off.q, v3(0, .5f, 0), v3(rnd2(), 1, rnd2()) * 3); }
	A.weapon = W_FIST; A.two = A.charged = false; A.charge = 0; A.stained = 0; A.kit.fx = FX_NONE; A.dull = .25f; A.stamina -= .08f * A.mods.cost;
	play(S_WHOOSH, .9f, .8f); event(E_THROW, A.id, -1, from, len(v), w, norm(v));
}
/* a player holds B and swings: it leaves his hand when it points forward */
static bool letFly(Fighter &A) {
	const Weapon &W = weapons[A.weapon]; if (!game.disarm || !may(A) || (A.weapon == W_FIST && A.held < 0) || !A.armed || A.grab > 0) return false;
	V3 f = rot(A.q, v3(0, 0, -1)), F = facing(A), vt = cross(A.w, f * W.z1) + A.vel; float sp = len(A.w); bool push = A.jab;
	if (!(push && dot(f, F) > .5f) && !(sp > 7 && A.arc > .45f && dot(f, F) > .45f && dot(norm(vt), F) > -.45f)) return false;
	float fast = clampf(14.5f - W.heft * .9f, 9, 16) * (push && W.kind == K_POINT ? 1.15f : 1); V3 from = A.hand, v; Fighter *D = targetOf(A);
	const V3 way = push ? f : norm(vt); const V3 go = norm(v3(F.x + way.x * .5f, 0, F.z + way.z * .5f));      /* where the swing went */
	if (!D || D->state != ALIVE || aside(A, D->pos) > .7f || flat(D->pos - A.pos) > 14) v = go * fast + v3(0, 1.8f, 0);
	else v = helped(go, aimThrow(from, D->pos + v3(0, D->fallen > 0 ? .25f : 1.25f * D->c.size - D->drop, 0), D->vel * .8f, fast, 9.8f));
	throwHeld(A, v); buzz(A, .2f); return true;
}
/* The heavy blow. f: the blade as he sees it. Held back over the shoulder and kept still it gathers force */
void charging(Fighter &A, V3 f, float dt) {
	const Weapon &W = weapons[A.weapon]; const float s = len(A.w);
	bool can = (may(A) || (A.busy <= 0 && upright(A) && !drill.on && game.state != R_READY)) && !(W.flags & WF_LOOSE && A.held < 0) && A.stagger <= 0 && A.dodge <= 0 && !A.offhand;
	bool back = f.z > .10f || (f.y > .82f && f.z > -.25f);
	if (!can) { A.charge = 0; A.charged = false; return; }
	if (A.charged) {
		if (back && s < 3.5f) A.keep = .9f;
		else if (!A.whooshed && (A.keep -= dt) <= 0) { A.charged = false; A.charge = 0; }
		return;
	}
	if (back && s < 2.6f && A.stamina > .12f) {
		float was = A.charge; A.charge += dt / (.80f * A.mods.chargeTime * (W.heavy ? 1.15f : 1));
		if (was < .3f && A.charge >= .3f) event(E_CHARGE, A.id, -1, A.hand);
		if (A.charge >= 1) { A.charge = 1; A.charged = true; A.keep = .9f; A.glint = 1; buzz(A, .12f); play(S_CLANG, .35f, 1.9f); event(E_CHARGED, A.id, -1, A.hand); }
	} else A.charge = fmaxf(0, A.charge - dt * 3.5f);
}

/* ------------------------------------------------------------------ whom a player faces */
static struct Early { int what; V3 dir; float t; } early[2];          /* a button that came a moment too soon: it is kept and done as soon as he can */
enum { EA_NONE, EA_STEP, EA_KICK, EA_BASH, EA_HURL }; static const float EARLY = .24f;
static V3 leaning[2];                                               /* where the stick of each player points, in the world, 0 when it rests */
static float worth(const Fighter &A, const Fighter &o) {          /* less is nearer to his mind */
	float d = flat(o.pos - A.pos) + 1.7f * aside(A, o.pos);
	if (A.id < 2 && len(leaning[A.id]) > .5f) { V3 to = o.pos - A.pos; to.y = 0; if (len(to) > .4f) d -= 1.1f * fmaxf(0, dot(norm(to), norm(leaning[A.id]))); }      /* whom he goes to */ const Mind &m = minds[o.id];
	if ((m.st == M_WIND || m.st == M_SWING) && d < 5) d -= .9f;
	if (o.fallen > 0) d += .8f;
	if (o.begging > 0) d += 4;
	return d;
}
static void face(Fighter &A, int t) { if (A.target != t) { A.target = t; A.aimT = 0; } }
static void nextTarget(Fighter &A, int way) {                      /* 1: the next one to the right as he sees it */
	float now = 0, best = 9; int n = -1;
	auto angle = [&](const Fighter &o) { V3 d = o.pos - A.pos; return atan2f(dot(d, rightOf(A)), dot(d, facing(A))); };
	if (Fighter *D = targetOf(A)) now = angle(*D);
	for (auto &o : fighters) {
		if (o.state != ALIVE || !hostile(A, o) || o.id == A.target || flat(o.pos - A.pos) > 11) continue;
		float a = (angle(o) - now) * way; while (a < 0) a += 2 * M_PI; while (a > 2 * M_PI) a -= 2 * M_PI;
		if (a < best) { best = a; n = o.id; }
	}
	if (n >= 0) { face(A, n); A.locked = true; A.flicked = n; A.flickT = 3.5f; play(S_CLANG, .12f, 2.0f); }
}
void pickTarget(Fighter &A, float dt) {
	A.aimT += dt; if (A.flickT > 0) A.flickT -= dt;
	Fighter *D = targetOf(A); const bool live = D && D->state == ALIVE;
	if (game.mode != G_OPEN) { face(A, 1 - A.id); A.locked = true; return; }
	const bool busy = live && (A.whooshed || len(A.w) > 7 || A.jab);        /* never in the middle of a swing */
	int best = -1; float b0 = 99, nearest = 99;
	for (auto &o : fighters) {
		if (o.state != ALIVE || !hostile(A, o) || o.id == A.id) continue;
		float d = flat(o.pos - A.pos), w = worth(A, o) - (o.id == A.target ? .9f : 0); nearest = fminf(nearest, d); if (w < b0) { b0 = w; best = o.id; }
	}
	if (!busy && !(A.flickT > 0 && live) && (!live || (A.aimT > .45f && best >= 0))) { if (!(D && D->state == DYING && D->timer > 0 && nearest > 4)) face(A, best); }
	D = targetOf(A); if (!D || D->state == DOWN) { if (best >= 0) face(A, best); else A.target = -1; D = targetOf(A); }
	if (game.stand) { A.locked = false; return; }
	if (A.id < 2 && A.player && lockOff[A.id]) { A.locked = false; return; }      /* Home: he does the turning himself */
	if (A.id < 2 && gaze[A.id].hold > 0) { A.locked = false; return; }      /* he looks where he wants */
	/* nobody near: he runs where he wants */
	float d = D && D->state == ALIVE ? flat(D->pos - A.pos) : 99;
	if (A.locked ? d > 7.5f : d < 6.0f && (aside(A, D->pos) < 1 || d < 3)) A.locked = !A.locked;
	if (d > 90) A.locked = false;
	if (!live && D && D->state == DYING && A.aimT < 5) A.locked = true;     /* watches him fall */
}

/* ------------------------------------------------------------------ the remote */
static bool act(Fighter &A, int what, V3 dir) { return what == EA_STEP ? dodge(A, dir) : what == EA_KICK ? kick(A) : what == EA_HURL ? throwShield(A) : bash(A); }
/* the button was pressed: now, or in a moment when that is not possible yet (a stagger that ends, a step that is not over) */
static void wish(Fighter &A, int what, V3 dir = {0, 0, 0}) { Early &e = early[A.id & 1]; e.what = EA_NONE; if (!act(A, what, dir) && (A.stamina > .15f || what == EA_HURL)) e = {what, dir, EARLY}; }
void obey(Fighter &A, float dt, float wdt) {
	Pad &p = pads[A.pad]; const bool nun = p.nunchuk, open = may(A); float ix = p.nx, iy = p.ny; const u8 nb = nun ? p.nbtn : 0; const bool c = nb & 2, z = nb & 1, cWas = A.btn & 2, zWas = A.btn & 1;
	A.btn = nb; A.btnT += dt; A.tapT += dt;
	if (Early &e = early[A.id & 1]; e.what && ((e.t -= dt) <= 0 || act(A, e.what, e.dir))) e.what = EA_NONE;
	/* fury comes before everything else these buttons do */
	const bool raised = rot(p.q, v3(0, 0, -1)).y > .72f; bool rage = false;
	/* the second remote: B or a push strikes with what it is, its d-pad steps aside, - looks at the next one, + changes shield and dagger */
	Pad *l = leftPad(A); const bool lb = l && l->down & WPAD_BUTTON_B; bool strike = lb;
	if (l) {
		const float push = (l->thrust - A.off.pThrust) / fmaxf(dt, .001f); if (!A.two) { if (push > JAB_AT && !A.off.jab) strike = A.off.jab = true; else if (push < .2f) A.off.jab = false; A.off.pThrust = l->thrust; }
		{ const u32 d = l->down; if (d & (WPAD_BUTTON_LEFT | WPAD_BUTTON_RIGHT | WPAD_BUTTON_DOWN)) wish(A, EA_STEP, d & WPAD_BUTTON_DOWN ? facing(A) * -1 : rightOf(A) * (d & WPAD_BUTTON_LEFT ? -1.f : 1.f)); if (d & WPAD_BUTTON_UP) wish(A, EA_KICK); }
		if (l->down & WPAD_BUTTON_MINUS && game.mode == G_OPEN) nextTarget(A, 1);
		if (l->down & WPAD_BUTTON_PLUS) { Side &s = game.side[A.id]; s.leftHas = (s.leftHas + 1) % LH_KINDS; play(S_CLANG, .4f, 1.4f); say(A, s.leftHas == LH_DAGGER ? "LEFT HAND: DAGGER" : "LEFT HAND: SHIELD", SAY_GOOD); }
	}
	/* the d-pad beside the Nunchuk, or with - held, looks round when nobody is after him or the lock is off; in a fight down is a glance at the ground */
	float seen = 0; const bool looks = nun || p.held & WPAD_BUTTON_MINUS; const u32 pad = looks ? p.held : 0;
	const bool gazes = gazeKeys(A, pad & WPAD_BUTTON_LEFT, pad & WPAD_BUTTON_RIGHT, pad & WPAD_BUTTON_UP, pad & WPAD_BUTTON_DOWN, dt, seen), free = roams(A);
	if (A.id < 2 && furies[A.id].ready && open && !(gazes && free)) { if ((raised && !(p.held & WPAD_BUTTON_B) && ((z && !zWas) || lb || p.down & WPAD_BUTTON_2)) || (p.down & WPAD_BUTTON_UP && (nun || raised))) rage = furyStart(A.id); }
	/* B held as well: it is a throw, here as with the weapon. Z a moment before B counts, too: the bash that began is a throw then */
	const bool hurl = p.held & WPAD_BUTTON_B && carries(A) && game.disarm && !drill.on; auto left = [&] { if (hurl) wish(A, EA_HURL); else { if (p.held & WPAD_BUTTON_B && nun && !carries(A) && !weapons[A.weapon].shield && game.disarm && !drill.on && !A.noShield) say(A, "BOTH HANDS ARE FULL: NO SHIELD", SAY_BAD); wish(A, EA_BASH); } };
	if (hurl && p.down & WPAD_BUTTON_B && z && zWas && A.bash >= 0 && !A.bashed) { A.bash = -1; A.bashRest = 0; wish(A, EA_HURL); }
	if (strike && !rage) left();
	if (!nun && !gazes) {
		ix = (p.held & WPAD_BUTTON_RIGHT ? 1 : 0) - (p.held & WPAD_BUTTON_LEFT ? 1 : 0); iy = (p.held & WPAD_BUTTON_UP ? 1 : 0) - (p.held & WPAD_BUTTON_DOWN ? 1 : 0);
		int d = p.down & WPAD_BUTTON_UP ? 1 : p.down & WPAD_BUTTON_DOWN ? 2 : p.down & WPAD_BUTTON_LEFT ? 3 : p.down & WPAD_BUTTON_RIGHT ? 4 : 0;
		if (d) { if (A.tapDir == d && A.tapT < .30f) { if (d == 1) wish(A, EA_KICK); else wish(A, EA_STEP, d == 2 ? facing(A) * -1 : rightOf(A) * (d == 3 ? -1.f : 1.f)); A.tapDir = 0; } else { A.tapDir = d; A.tapT = 0; } }
		if (p.down & WPAD_BUTTON_2 && !rage) wish(A, EA_BASH);
		if (p.down & WPAD_BUTTON_MINUS && game.mode == G_OPEN) nextTarget(A, 1);
	} else if (nun) {
		const float tilt = sqrtf(ix * ix + iy * iy); V3 dir = facing(A) * iy + rightOf(A) * ix;
		if (z && !zWas && !rage) left();
		if (!free && p.down & (WPAD_BUTTON_LEFT | WPAD_BUTTON_RIGHT) && game.mode == G_OPEN) nextTarget(A, p.down & WPAD_BUTTON_RIGHT ? 1 : -1);
		if (c && !cWas) { A.btnT = 0; A.cUsed = false; }
		if (c && !A.cUsed) {
			if (tilt > .5f && A.btnT < .16f) { A.cUsed = true; if (iy > .75f * tilt) wish(A, EA_KICK); else wish(A, EA_STEP, dir); }
			else if (game.mode == G_OPEN && A.btnT > .16f) { /* held: the stick chooses whom he faces */
				if (fabsf(ix) > .6f && A.tapDir == 0) { nextTarget(A, ix > 0 ? 1 : -1); A.tapDir = 1; } else if (fabsf(ix) < .35f) A.tapDir = 0;
				ix = iy = 0;
			}
		}
		if (!c && cWas && !A.cUsed) { if (A.btnT < .30f) wish(A, EA_KICK); A.cUsed = true; A.tapDir = 0; }
	}
	/* B: a short press takes things, a long one lets the weapon go with the next swing */
	const bool b = p.held & WPAD_BUTTON_B; if (p.down & WPAD_BUTTON_B) { A.throwT = 0; A.bUsed = !open || !game.disarm; }
	if (b && !A.bUsed) { A.throwT += dt; if (letFly(A)) A.bUsed = true; }
	if (!b && A.throwT >= 0) { if (!A.bUsed && A.throwT < .40f && game.disarm) { if (spitted(A) >= 0) spitDrop(A, facing(A) * .6f); else { int n = itemNear(A); if (n >= 0) itemTake(A, n); } } A.throwT = -1; A.bUsed = true; }
	float run = 0, turn = 0; Fighter *D = targetOf(A); leaning[A.id & 1] = facing(A) * iy + rightOf(A) * ix;
	if (game.mode == G_OPEN) {
		/* nobody near: he goes where the stick points and looks there more and more; a little to the side turns gently, all the way quickly */
		if (!A.locked) { const float tilt = fminf(1, sqrtf(ix * ix + iy * iy)); turn = seen - ix * (.9f + 2.2f * fabsf(ix)); run = tilt > .82f && iy > .35f ? 1 : 0; ix *= nun ? .75f : .35f; }
		else if (iy > .85f && D && flat(D->pos - A.pos) > 2.7f) run = 1;
	}
	if (game.stand) { if (game.stand > 1) ix = 0; iy = run = turn = 0; D = NULL; }
	walk(A, D, ix, iy, wdt, run, turn); moveWeapon(A, p.q, rot(p.q, p.w), p.thrust, dt);
}
/* the clocks, for everybody, once a frame */
void movesStep(Fighter &A, float dt) {
	auto down = [&](float &t) { if (t > 0) t = fmaxf(0, t - dt); };
	down(A.dodge); down(A.dodgeRest); down(A.kickRest); down(A.bashRest); down(A.riposte); down(A.safe); down(A.busy); down(A.stir); down(A.grab); A.hiding = fmaxf(0, A.hiding - dt * (A.arc > .5f ? 3 : .2f)); A.glint -= dt * 2.5f; A.hurtAgo += dt;
	if (A.dodge > 0 && A.legs < 2) A.dodge = 0;
	footAndShield(A, dt); if (A.player) shieldBack(A);
}

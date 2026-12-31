/* Stand-ins for players in test builds and simulations, see rules.h */
#include "rules.h"
#include "heart.h"
#include "items.h"
#include "mind.h"
#include "place.h"
#include "finisher.h"
#include "style.h"
#include "items.h"
float autoSkill = .5f;
#ifdef LL_AUTO
int autoKind = LL_AUTO;
#else
int autoKind = 0;
#endif

/* Somebody with a remote and a Nunchuk: brings the blade back, cuts, looks for the next one. What the enemies announce he notices in
 * autoSkill of all cases, a quarter of a second late, and then steps aside, lifts the shield or knocks the blade away. Below 0 he is a beginner: slow, with long
 * pauses, short swings, the edge turned wrong now and then (-1 as clumsy as people get). */
static struct { int st, way; float t, dur, late, step; float a[3], b[3], now[3]; int from, answer; u32 told; bool poke; int omen; bool flee; float bomb, jam; V3 was; } P[2];
enum { HOLD, BACK, CUT, REST };
static Q hold(const float *a) { return rotY(a[0] * M_PI / 180) * rotX(a[1] * M_PI / 180) * rotZ(a[2] * M_PI / 180); }
/* with empty hands he goes to what lies about, and what fits into the left hand he throws */
static bool seeks(Fighter &A, Fighter *D, float dt, float &ix, float &iy) {
	if (A.knives > 0 && D && D->state == ALIVE && aside(A, D->pos) < .3f && flat(D->pos - A.pos) > 1.8f && flat(D->pos - A.pos) < 7 && rnd() < dt * 2) throwOff(A);
	if (!game.disarm || !(A.weapon == W_FIST && A.held < 0) || !A.armed || !upright(A)) return false;
	float best = 7; V3 to = A.pos; const bool full = A.knives > 1;
	for (int i = 0; i < MAXITEM; i++) if (items[i].mode == IT_LIES && items[i].age > .4f && items[i].weapon != W_ARROW && !(items[i].weapon == W_BOMB && items[i].fuse > 0)) { const int w = items[i].weapon; const bool real = choosable(w) || w >= W_FISH; if (w == W_SHIELD) continue; if (weapons[w].flags & WF_GOOD || (!real && (full || w == W_BOMB))) continue; const float d = flat(itemPlace(i) - A.pos) - (real ? 2 : 0); if (d < best) { best = d; to = itemPlace(i); } }
	if (best >= 7) return false; if (flat(to - A.pos) < .8f) { const int n = itemNear(A); if (n >= 0) itemTake(A, n); return true; }
	const V3 go = norm(v3(to.x - A.pos.x, 0, to.z - A.pos.z)); ix = dot(go, rightOf(A)); iy = dot(go, facing(A)); return true;
}
static void person(Fighter &A, float dt, float wdt) {
	auto &p = P[A.id & 1]; Pad &pad = pads[A.pad < 0 ? 0 : A.pad]; Fighter *D = targetOf(A); const Weapon &W = weapons[A.weapon]; pad.nunchuk = true;
	static const float ways[5][2][3] = {{{-95, 12, 90}, {75, -4, 90}}, {{95, 12, -90}, {-75, -4, -90}}, {{0, 100, 0}, {0, -45, 0}}, {{-80, 45, 55}, {60, -35, 55}}, {{0, -50, 0}, {0, 85, 0}}}, ready[3] = {-15, 40, 0};
	const float bad = clampf(-autoSkill, 0, 1); auto go = [&](int st, const float *to, float dur) { p.st = st; p.t = 0; p.dur = dur * (1 + .4f * bad); for (int i = 0; i < 3; i++) { p.a[i] = p.now[i]; p.b[i] = to[i] * (st == CUT && !p.poke ? 1 - .35f * bad * rnd() : 1); } if (st == BACK && !p.poke) p.b[2] += rnd2() * 50 * bad; if (st == CUT && !p.poke) p.b[2] = p.a[2]; };
	/* what comes? */
	float soon = 9; int who = -1;
	for (auto &o : fighters) if (o.state == ALIVE && !o.player && o.target == A.id && flat(o.pos - A.pos) < 3.6f) {
		const Mind &m = minds[o.id]; float left = m.st == M_WIND ? m.dur - m.t : m.st == M_SWING && m.t < m.dur ? -m.t : 9; if (left < soon) { soon = left; who = o.id; }
	}
	const int key = who < 0 ? -1 : who * 64 + minds[who].now + 1;      /* a new blow, also the next one of a chain */
	if (who >= 0 && key != p.from) { p.late = who == p.from / 64 && p.from >= 0 ? .12f : .25f; p.from = key; p.answer = rnd() < autoSkill * (aside(A, fighters[who].pos) > .8f ? .5f : 1) ? 1 + (rnd() < .5f) : 0; }
	if (who < 0 && p.late <= 0) { p.from = -1; pad.up *= 1 - 8 * dt; pad.side *= 1 - 8 * dt; }
	if (p.late > 0) p.late -= dt;
	if (who >= 0 && p.late <= 0) {
		const Mind &m = minds[who]; bool heavy = m.list && m.now >= 0 && m.now < m.n && m.list[m.now].flags & AT_BREAK;
		if (p.answer == 1 || (p.answer && heavy)) { if (m.st == M_SWING ? m.t > m.dur * .5f - .17f : soon < .02f) { V3 s = rightOf(A) * (rnd() < .5f ? 1.f : -1.f) - facing(A) * .5f; if (dodge(A, s)) p.answer = 0; } }
		else if (p.answer == 2 && soon < .25f) { pad.up = m.atk == SW_OVER ? .9f : m.atk == SW_LOW ? -.8f : .1f; pad.side = m.atk == SW_LEFT ? .7f : m.atk == SW_RIGHT ? -.3f : .1f; if (A.locked && A.target != who) { A.target = who; A.aimT = 0; } }
	}
	float dist = D ? flat(focus(*D) - A.pos) : 9, ix = 0, iy = 0; const bool live = D && D->state == ALIVE && !heartLetGo(*D);
	if (live) { float want = W.strike + .05f; if (isApart(*D)) want = W.strike - .35f; iy = clampf((dist - want) * 2.5f, -.8f, 1); if (A.stamina < .25f && p.st == HOLD) iy = -.7f; ix = .3f * sinf(game.clock * .9f); if (D->hasShield && dist < 1.3f && rnd() < dt * autoSkill * 3) kick(A); if (A.bashRest <= 0 && dist < (A.two ? W.strike + .1f : 1.15f) && rnd() < dt * (A.two ? 1.2f : .5f) * clampf(.5f + autoSkill, 0, 1)) bash(A); }
	if (who < 0) seeks(A, live ? D : NULL, dt, ix, iy);
	{ V3 out; int n = omenAt(A.pos, out); if (n != p.omen) { p.omen = n; p.flee = n >= 0 && rnd() < .3f + .7f * autoSkill; } if (n >= 0 && p.flee) { ix = dot(out, rightOf(A)); iy = dot(out, facing(A)); } }   /* off the burning ground */
	for (int i = 0; i < MAXITEM; i++) if (items[i].mode && items[i].weapon == W_BOMB && items[i].fuse > 0) { V3 d = A.pos - itemPlace(i); d.y = 0; if (len(d) < 2.3f && rnd() < dt * 9 * clampf(.25f + autoSkill, 0, 1)) p.bomb = .5f; if (len(d) < 2.3f && p.bomb > 0) { p.bomb -= dt; d = norm(d); ix = dot(d, rightOf(A)); iy = dot(d, facing(A)); if (len(A.pos - itemPlace(i)) < 1.6f && A.dodgeRest <= 0 && rnd() < dt * 4 * autoSkill) dodge(A, d); } }
	if (V3 go = facing(A) * iy + rightOf(A) * ix; len(go) > .1f && who < 0) { const V3 to = placeSteer(A.pos, go, .35f, sinf(game.clock * .25f + A.id) > 0 ? 1 : -1); ix = dot(to, rightOf(A)); iy = dot(to, facing(A)); }      /* round the fire, the pit and the pillars */
	/* a wall between them: round it, first one way, then the other */
	if (live && dist > W.strike + .3f && flat(A.pos - p.was) < .35f * dt) p.jam += p.jam < 0 ? 0 : dt; else if (p.jam > 0) p.jam = fmaxf(0, p.jam - .5f * dt);
	p.was = A.pos; if (p.jam > .7f) p.jam = -1.4f; if (p.jam < 0) { p.jam = fminf(0, p.jam + dt); ix = sinf(game.clock * .7f) > 0 ? 1 : -1; iy = -.2f; }
	/* the sign over somebody who is broken: seen as often as anything else */
	const Finisher &fin = finishers[A.id & 1]; static bool asked[2], will[2]; if (fin.offer && !asked[A.id & 1]) will[A.id & 1] = rnd() < .25f + .75f * autoSkill; asked[A.id & 1] = fin.offer;
	if (A.id < 2 && furies[A.id].ready) { int n = 0; for (auto &o : fighters) n += o.state == ALIVE && hostile(A, o) && flat(o.pos - A.pos) < 5; if (n >= 2 && rnd() < dt * (.3f + autoSkill)) furyStart(A.id); }
	const bool finish = fin.offer && live && will[A.id & 1] && fin.all - fin.left > .28f;
	p.t += dt; bool over = p.t >= p.dur;
	if (finish && p.st == HOLD && over && A.rush < .6f) { p.poke = fin.way == FW_STAB; p.way = fin.way == FW_LEFT ? 0 : fin.way == FW_RIGHT ? 1 : fin.way == FW_DOWN ? 2 : 4; static const float aim[3] = {4, 0, 0}; go(BACK, p.poke ? aim : ways[p.way][0], .20f); }
	switch (p.st) {
	case HOLD: if (live && dist < W.ideal + .25f && over && A.stamina > .3f && A.stagger <= 0 && A.fallen <= 0) {
			p.poke = W.kind == K_POINT && rnd() < (W.heavy ? .95f : .3f + .6f * W.thrusts); if (p.poke) { static const float aim[3] = {4, 0, 0}; go(BACK, aim, .22f); break; }
			V3 tip; bladeOf(A, *D, tip); p.way = rnd() < autoSkill ? (tip.x > .1f ? 1 : tip.x < -.1f ? 0 : rand() & 3) : rand() & 3; if (D->fallen > 0) p.way = 2;
			go(BACK, ways[p.way][0], W.freq < 50 ? .45f : .30f);
		} break;
	case BACK: if (over && p.t > p.dur + .06f) { if (p.poke) { if (dist < W.reach + .15f || p.t > 1.6f || finish) go(CUT, p.now, .16f); } else if (dist < W.strike + .35f || p.t > 1.6f || finish) go(CUT, ways[p.way][1], W.heavy ? .34f : .24f); } break;
	case CUT: if (p.t >= p.dur + (p.poke ? .06f : W.heavy ? .22f : 0)) go(REST, ready, .30f); break;   /* a heavy one still has a way to go when the hand is there */
	case REST: if (over) { p.st = HOLD; p.t = 0; p.dur = .10f + .35f * rnd() * (1.3f - autoSkill) + .35f * bad; } break;
	}
	float x = p.dur > 0 ? clampf(p.t / p.dur, 0, 1) : 1; x = x * x * (3 - 2 * x); Q before = hold(p.now); if (p.st != HOLD) for (int i = 0; i < 3; i++) p.now[i] = lerpf(p.a[i], p.b[i], x);
	Q q = hold(p.now); walk(A, D, ix, iy, wdt, iy > .9f && dist > 3 ? 1 : 0); moveWeapon(A, q, qlog(q * conj(before)) * (1 / fmaxf(dt, .001f)), p.poke && p.st == BACK ? -.06f * x : p.poke && p.st == CUT ? -.06f + .42f * x : 0, dt);
}
void autoPlay(Fighter &A, float dt, float wdt) {
	Fighter *D = targetOf(A); if (game.mode == G_OPEN) { pickTarget(A, wdt); D = targetOf(A); if (D) A.locked = true; }
	float dist = D ? flat(D->pos - A.pos) : 9; const Weapon &W = weapons[A.weapon]; static float ph; static Q was = QID;
	switch (autoKind) {
	case 3: walk(A, D, 0, 0, wdt); moveWeapon(A, rotX(-1), v3(0, 0, 0), 0, dt); break;
	case 7: walk(A, D, 0, 1, wdt); moveWeapon(A, QID, v3(0, 0, 0), 0, dt); break;
	case 5: ph += dt * 14; walk(A, D, 0, clampf((dist - W.reach + .1f) * 3, -1, 1), wdt); moveWeapon(A, rotY(sinf(game.clock * 1.7f) * .2f) * rotX(sinf(game.clock * 2.3f) * .2f), v3(0, 0, 0), .15f + .17f * sinf(ph), dt); break;
	case 2: {
		ph += dt * (10 + 5 * sinf(game.clock * .9f)); float a = sinf(ph) * 1.3f; V3 ax = norm(v3(sinf(game.clock * .7f) * .7f, 1, 0));
		Q g = qexp(ax * a) * rotZ(sinf(game.clock * 1.3f) * 2); V3 gw = qlog(g * conj(was)) * (1 / dt); was = g;
		walk(A, D, 0, clampf((dist - W.strike + .12f) * 3, -1, 1), wdt); moveWeapon(A, g, gw, 0, dt); break; }
	case 10: person(A, dt, wdt); break;
	default: think(A, wdt);
	}
}

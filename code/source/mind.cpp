/* Computer opponents: the parts brains are made of, the ready brains, and the director who decides whose turn it is. See mind.h */
#include "rules.h"
#include "heart.h"
#include "kin.h"
#include <initializer_list>
#include <string.h>

Mind minds[MAXF]; Director director = {2, .7f, .85f, .5f, 7};
static struct { float gap; } turnOf[MAXF];                          /* for each fighter who is attacked: seconds until the next attack on him may begin */

/* ------------------------------------------------------------------ attacks */
/* name, path, wind, swing, rest, reach, near, power, step, chance, flags, next, aim */
static const Attack edge[] = {
	{"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Over", SW_OVER, 1.05f, 1, 1, 0, 0, 1.1f, 0, .8f}, {"Low", SW_LOW, 1, 1, 1, 0, 0, 1, 0, .45f},
	{"Thrust", SW_THRUST, .95f, 1, 1, 0, 0, 1, .3f, .4f},
	{"One", SW_RIGHT, 1, 1, .2f, 0, 0, .85f, 0, .35f, AT_PLAIN, 6}, {"Two", SW_LEFT, .55f, .95f, 1.1f, 0, 0, 1, .4f, 0},
	{"Run", SW_OVER, .9f, 1, 1.3f, 4.2f, 2.4f, 1.15f, .8f, .5f, AT_PLAIN}, {"Kick", SW_KICK, .75f, 1, .8f, 1.35f, 0, 1, 0, .4f}, {"Bash", SW_BASH, .7f, 1, .7f, 1.35f, 0, 1, 0, .6f}};
static const Attack heavy[] = {
	{"Wide right", SW_RIGHT, 1.05f, 1, 1, 0, 0, 1, .2f, 1}, {"Wide left", SW_LEFT, 1.05f, 1, 1, 0, 0, 1, .2f, .8f}, {"Split", SW_OVER, 1.15f, 1, 1.15f, 0, 0, 1.15f, .2f, 1}, {"Reap", SW_LOW, 1.05f, 1, 1, 0, 0, 1, .2f, .4f},
	{"Heavy", SW_OVER, 1.9f, .95f, 1.4f, 0, 0, 1.5f, .5f, .25f, AT_CHARGED | AT_KNOCK | AT_PLAIN}, {"Kick", SW_KICK, .75f, 1, .8f, 1.35f, 0, 1, 0, .35f}};
static const Attack point[] = {
	{"Thrust", SW_THRUST, 1, 1, 1, 0, 0, 1, .2f, 1, 0, -1, CHEST}, {"High", SW_THRUST, 1, 1, 1, 0, 0, 1, .2f, .4f, 0, -1, HEAD}, {"Sweep", SW_LOW, 1.1f, 1, 1, 0, 0, .8f, 0, .2f},
	{"Double", SW_THRUST, .9f, 1, .15f, 0, 0, .8f, .2f, .35f, AT_PLAIN, 4}, {"Again", SW_THRUST, .5f, 1, 1, 0, 0, 1, .4f, 0}, {"Kick", SW_KICK, .7f, 1, .8f, 1.3f, 0, 1, 0, .6f}, {"Bash", SW_BASH, .7f, 1, .7f, 1.35f, 0, 1, 0, .4f}};
static const Attack blunt[] = {
	{"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, 0, .8f}, {"Over", SW_OVER, 1, 1, 1, 0, 0, 1.1f, 0, 1.2f}, {"Rise", SW_RISE, 1, 1, 1, 0, 0, 1, 0, .3f},
	{"Run", SW_OVER, .9f, 1, 1.4f, 4.0f, 2.4f, 1.15f, .8f, .5f, AT_PLAIN}, {"Kick", SW_KICK, .75f, 1, .8f, 1.35f, 0, 1, 0, .3f}, {"Bash", SW_BASH, .7f, 1, .7f, 1.35f, 0, 1, 0, .6f}};
static const Attack bare[] = {{"Punch", SW_RIGHT, .7f, 1, 1, 0, 0, 1.2f, .3f, 1}, {"Hammer", SW_OVER, .8f, 1, 1, 0, 0, 1.3f, .3f, .5f}, {"Kick", SW_KICK, .7f, 1, .8f, 1.3f, 0, 1, 0, .8f}};
static const Attack bow[] = {{"Shoot", SW_SHOOT, 1, 1, 1, 14, 2.6f, 1, 0, 1, AT_PLAIN}, {"Hold", SW_SHOOT, 1.6f, 1, 1, 14, 3, 1.4f, 0, .3f, AT_PLAIN}, {"Kick", SW_KICK, .7f, 1, .8f, 1.35f, 0, 1, 0, 1}, {"Limb", SW_LEFT, .8f, 1, 1, 1.4f, 0, 1.4f, .2f, .5f}};
static const Attack hurl[] = {{"Throw", SW_THROW, 1, 1, 1, 10, 2.2f, 1, 0, 1, AT_PLAIN}};
template <int N> static const Attack *list(const Attack (&a)[N], int &n) { n = N; return a; }
const Attack *attacksFor(int w, int &n) {
	const Weapon &W = weapons[w];
	if (w == W_BOW) return list(bow, n);
	if (w == W_FIST) return list(bare, n);
	if (W.kind == K_POINT) return list(point, n);
	if (W.heavy && W.kind == K_EDGE) return list(heavy, n);
	return W.kind == K_EDGE ? list(edge, n) : W.heavy && W.twoHanded ? list(heavy, n) : list(blunt, n);
}

/* ------------------------------------------------------------------ small things */
void mindReset(int id, const Foe *) {
	Mind &m = minds[id]; memset((void *)&m, 0, sizeof m); m.now = m.want = m.sought = m.given = -1; m.goal = QID; m.cool = .6f + rnd() * .6f; m.ring = .5f + rnd(); m.turn = rnd() < .5f ? -1 : 1; m.sinceToken = rnd() * 2;
	if (id < MAXF) { turnOf[id].gap = 0; tricksReset(id); }
}
static const Foe &kindOf(const Fighter &A) { static const Foe none; return A.type ? *A.type : none; }
static bool isSpear(const Fighter &A) { const Weapon &W = weapons[A.weapon]; return W.kind == K_POINT && W.twoHanded; }
static float paceOf(const Fighter &A) { return kindOf(A).speed * A.hard * A.mods.swing * (A.status[ST_SLOW] > 0 ? .6f : 1); }
float mindDist(const Fighter &A, const Fighter &D) { return flat(D.pos - A.pos) - .35f * (A.c.size + D.c.size - 2); }
void mindSee(Fighter &A, Fighter &D, Mind &m, float dt) {
	V3 tip; bladeOf(A, D, tip); float quick = (1.5f + 9 * kindOf(A).skill * A.hard) * dt;
	m.side = lerpf(m.side, clampf(tip.x, -1, 1), fminf(1, quick)); m.high = lerpf(m.high, clampf(tip.y - 1.25f + D.drop, -1, 1), fminf(1, quick));
}
void mindGuard(Fighter &A, Fighter &D, Mind &m, Wish &w) {
	const float s = m.side; const Weapon &W = weapons[A.weapon];
	if (A.weapon == W_BOW) { w.f = norm(v3(-.35f, .55f, -.75f)); w.e = v3(1, 0, 0); return; }
	if (W.flags & WF_LOOSE) { w.f = norm(v3(-.15f, .45f, -.9f)); w.e = v3(1, 0, 0); return; }
	if (isSpear(A)) w.f = v3(s * .3f, .12f + m.high * .35f, -1);            /* the point stays between you and him */
	else if (m.high > .45f) w.f = v3(s > 0 ? -.8f : .8f, .42f, -.42f);      /* blade across, over the head */
	else if (m.high < -.45f) w.f = v3(s * .8f, -.42f, -.62f);               /* low, covers the legs */
	else w.f = v3(s * .62f, .62f, -.55f);
	w.f = norm(w.f); w.e = v3(s > 0 ? 1 : -1, 0, -.2f);
}
void mindKeep(Fighter &A, Fighter &D, Mind &m, Wish &w, float ideal, float firm) {
	float dist = mindDist(A, D); m.strafe = sinf(game.clock * .7f + A.id * 2) + .5f * sinf(game.clock * 1.9f + A.id);
	w.ix = m.strafe * .22f; w.iy = clampf((dist - ideal) * firm, -.8f, .75f * kindOf(A).speed); if (dist > ideal + 1.6f) { w.iy = 1; w.run = kindOf(A).flags & FB_RUSH ? 1 : .4f; }
	if (A.stamina < .25f) w.iy = -.5f;
}
void mindWalk(Fighter &A, Mind &, Wish &w, V3 to, float speed) {
	V3 d = to - A.pos; d.y = 0; float l = len(d); if (l < .12f) return;
	d *= fminf(1, l * 3) * speed / l; w.ix = dot(d, rightOf(A)); w.iy = dot(d, facing(A)); w.run = speed > 1.1f ? 1 : 0;
}
void mindTaunt(Fighter &A, Mind &m) { m.taunt = .9f; play(S_GRUNT, .7f, .7f + rnd() * .2f); event(E_TAUNT, A.id, A.target, A.pos + v3(0, 1.6f, 0)); }
static bool mindGrab(Fighter &A, Mind &m, Wish &w);
/* What he does while he waits, so that waiting is never dull: he feints, calls names, runs round to the other side, fetches something better */
enum { AC_NONE, AC_TAUNT, AC_FEINT, AC_FLANK, AC_FETCH, AC_NOISE };
static float worth(const Fighter &A) { return A.weapon == W_FIST ? -20 : weapons[A.weapon].price; }
static void pastime(Fighter &A, Fighter &D, Mind &m, float dist) {
	const Foe &T = kindOf(A); const float r = rnd(); m.act = AC_NONE; m.actT = .7f + 1.6f * rnd();
	if (T.flags & FB_GREEDY && A.arms == 2 && !A.hasShield && game.disarm && r < .7f) { int i = itemWeapon(A, 4.5f); if (i >= 0 && weapons[items[i].weapon].price > worth(A) + 40 && weapons[items[i].weapon].kind != K_POINT) { m.want = i; m.act = AC_FETCH; m.actT = 4; return; } }
	if (r < .26f) { m.act = AC_FEINT; m.actT = .85f; A.glint = 0; }
	else if (r < .46f && dist < 5) { mindTaunt(A, m); shoutAt(A, SH_TAUNT, .8f); m.act = AC_TAUNT; m.actT = .9f; }
	else if (r < .62f) { m.act = AC_FLANK; m.actT = 1.2f + rnd(); m.turn = -m.turn; }
	else if (r < .74f && A.hasShield) { m.act = AC_NOISE; m.actT = 1.1f; }
}
/* waits his turn: keeps his distance, spreads out from the others, comes round to where he is seen */
void mindRing(Fighter &A, Fighter &D, Mind &m, Wish &w) {
	const Foe &T = kindOf(A); const float dist = mindDist(A, D), W = weapons[A.weapon].ideal; float want = fmaxf(W + .55f, 2.4f) + (1 - director.bold) * .8f + .6f * m.ring + (T.flags & FB_FRONT ? -.4f : T.flags & FB_BACK ? 1.1f : 0); V3 to = D.pos - A.pos; to.y = 0; to = norm(to); V3 side = v3(-to.z, 0, to.x);   /* side: to his right, as he looks at him */
	if (m.st == M_GUARD && (m.actT -= game.slow / 60) <= 0) pastime(A, D, m, dist);
	if (m.act == AC_FETCH) { if (m.want >= 0 && mindGrab(A, m, w)) return; m.act = AC_NONE; }
	float quick = 1; if (m.act == AC_FEINT && dist < 5) { want = m.actT > .4f ? W + .1f : W + 1.6f; quick = 2; if (m.actT > .4f) w.f = norm(v3(m.turn * .6f, .8f, .1f)); }
	V3 go = to * clampf((dist - want) * 1.4f * quick, -.8f, 1);
	for (auto &o : fighters) { if (o.id == A.id || o.id == D.id || o.state != ALIVE || hostile(A, o)) continue; V3 d = A.pos - o.pos; d.y = 0; float l = len(d); if (l < 1.8f) go += d * ((1.8f - l) / fmaxf(l, .1f)); }
	if (T.flags & FB_BACK) { /* behind one of the first row */
		const Fighter *front = NULL; float best = 6; for (auto &o : fighters) if (o.state == ALIVE && o.id != A.id && !hostile(A, o) && kindOf(o).flags & FB_FRONT) { float d = flat(o.pos - A.pos); if (d < best) { best = d; front = &o; } }
		if (front) { V3 b = front->pos - D.pos; b.y = 0; V3 p = front->pos + norm(b) * 1.3f - A.pos; p.y = 0; go += p * (.8f / fmaxf(1, len(p))); }
	}
	float at = aside(D, A.pos), way = D.player && at > .9f ? (dot(A.pos - D.pos, rightOf(D)) > 0 ? 1.f : -1.f) : m.turn * .55f;   /* from behind he drifts forward again */
	if (D.player && at > .9f) { V3 f = rightOf(D) * (way * .4f) + facing(D); go += f * .55f; } else go += side * (way * (m.act == AC_FLANK ? 1.5f : .5f) * (.6f + .4f * sinf(game.clock * .6f + A.id)));
	if (rnd() < .003f) m.turn = -m.turn;
	bool wall; placeClamp(A.pos + norm(go) * .5f, .4f, &wall); if (wall) m.turn = sinf(game.clock * .3f + A.id) > 0 ? 1 : -1;
	float l = len(go), most = m.act == AC_FLANK || m.act == AC_FEINT ? 1.1f : .75f; if (l > most && dist < want + 1.2f) go *= most / l; else if (dist > want + 2) { w.run = 1; }
	w.ix = dot(go, rightOf(A)); w.iy = dot(go, facing(A));
	if (m.taunt > 0) { w.f = norm(v3(.35f + .1f * sinf(game.clock * 14), 1, -.1f)); w.ix = w.iy = 0; }
	else if (m.act == AC_NOISE) { static float knock[MAXF]; w.f = norm(v3(-.75f + .25f * sinf(game.clock * 13), .15f, -.6f)); w.ix = w.iy = 0; if ((knock[A.id] -= game.slow / 60) < 0) { knock[A.id] = .48f; playAt(S_WOOD, A.pos, .5f, .9f + .1f * m.ring); } }
}

/* ------------------------------------------------------------------ whose turn is it */
void directorLevel(float d) {
	d = clampf(d, 0, 2); director.atOnce = d < .5f ? 1 : d < 1.4f ? 2 : 3; director.gap = lerpf(1.25f, .30f, d * .5f); director.behind = lerpf(1.1f, .65f, d * .5f); director.bold = clampf(.25f + d * .35f, 0, 1);
}
static bool asks[MAXF]; static float quiet[MAXF];                    /* quiet: for how long nobody has attacked him */
bool mindTurn(Fighter &A, Fighter &, Mind &m) { if (!m.token) asks[A.id] = true; return m.token; }
void mindFlee(Fighter &A, Mind &m, float t) {
	if (m.flee > 0) return;
	m.flee = t; m.fear = .3f; m.token = false; if (m.fled < 200) m.fled++; event(E_FLEE, A.id, A.target, A.pos); shoutAt(A, SH_FLEE, .8f);
}
/* what has happened since the last frame, for those who care */
static void listen() {
	static u32 seen; if (eventN - seen > 200) seen = eventN - MAXEVENT;
	for (auto &m : minds) m.news = 0;
	auto put = [](int i, u32 n) { if (i >= 0 && i < MAXF) minds[i].news |= n; };
	while (const Event *e = eventNext(seen)) switch (e->type) {
	case E_HIT: put(e->who, NW_HIT); put(e->whom, NW_HURT); if (e->whom >= 0 && e->power > 5) shoutAt(fighters[e->whom], SH_HURT, .10f); break;
	case E_BLOCK: case E_SHIELD: put(e->who, NW_STOPPED); put(e->whom, NW_GUARDED); break;
	case E_PARRY: put(e->who, NW_PARRIED); break;
	case E_LIMB: case E_BONE: put(e->whom, NW_LIMB); if (e->whom >= 0) shoutAt(fighters[e->whom], SH_LIMB, .75f); break;
	case E_THROWN: put(e->whom, NW_THROWN); break;
	case E_ARMOR: put(e->whom, NW_ARMOR); break;
	case E_KICK: case E_BASH: case E_SHOVE: put(e->whom, NW_KICKED); break;
	case E_BEG: if (e->who >= 0) shoutAt(fighters[e->who], SH_BEG); break;
	case E_THROW: if (e->who >= 0) shoutAt(fighters[e->who], SH_THROW, .3f); break;
	case E_SPAWN: if (e->who >= 0) shoutAt(fighters[e->who], SH_COME, .5f); break;
	case E_SWING: if (e->who >= 0) for (auto &f : fighters) if (f.state == ALIVE && !f.player && f.target == e->who) put(f.id, NW_SWUNG); break;
	case E_KNOCK: if (e->whom >= 0 && fighters[e->whom].player && e->who >= 0) shoutAt(fighters[e->who], SH_WIN, .5f); break;
	case E_KILL: { /* his friends have seen it */
		if (e->whom < 0) break;
		const Fighter &dead = fighters[e->whom]; const bool ugly = e->n == K_BY_HEAD || e->n == K_BY_HALF || e->n == K_BY_BLAST || e->n == K_BY_LIMBS, chief = kindOf(dead).flags & FB_LEADER; bool led = false, said = false;
		for (auto &o : fighters) led |= o.state == ALIVE && o.team == dead.team && kindOf(o).flags & FB_LEADER;
		for (auto &o : fighters) {
			if (o.state != ALIVE || o.player || o.id == dead.id) continue;
			if (o.team != dead.team) { if (dead.player) shoutAt(o, SH_WIN); continue; }
			const Foe &T = kindOf(o); const bool weak = T.flags & FB_COWARD || (T.tribe == TR_ARMY && chief); if (weak && flat(o.pos - dead.pos) < 7) minds[o.id].fear += (ugly ? .45f : .25f) * (led ? .3f : 1) + (chief ? .7f : 0);
			if (!said && flat(o.pos - dead.pos) < 6) said = shoutAt(o, SH_FRIEND, ugly || chief ? .55f : .25f);
		}
		break; }
	default: break;
	}
}
/* once a frame, before the minds think: gives tokens to those who asked in the last frame */
void directorStep(float dt) {
	listen(); foesStep(dt); heartStep(dt); for (auto &s : shouts) if (s.t > 0) s.t -= dt;
	for (int t = 0; t < MAXF; t++) {
		Fighter &D = fighters[t]; if (D.state != ALIVE) continue;
		int out = 0; for (auto &o : fighters) if (o.state == ALIVE && o.target == t && minds[o.id].token && !(kindOf(o).flags & FB_BOSS)) out++;
		if (turnOf[t].gap > 0) turnOf[t].gap -= dt;
		quiet[t] = out ? 0 : quiet[t] + dt; if (D.player && quiet[t] > 1.1f + director.gap && D.fallen <= 0) turnOf[t].gap = 0;
		if (D.fallen > 0 || D.rising > .5f) turnOf[t].gap = fmaxf(turnOf[t].gap, .35f);     /* nobody is cut down while he lies there */
		int most = D.player ? director.atOnce : 2, best = -1; float b0 = -99;
		for (auto &o : fighters) {
			if (o.state != ALIVE || o.target != t || !asks[o.id] || minds[o.id].token) continue;
			const Mind &m = minds[o.id]; const Foe &T = kindOf(o);
			if (T.flags & FB_BOSS) { minds[o.id].token = true; minds[o.id].sinceToken = 0; continue; }
			float back = D.player ? aside(D, o.pos) : 0; if (back > 1.3f && out) continue;     /* never from behind while somebody else is at it in front */
			float v = fminf(m.sinceToken, 8) - .5f * flat(o.pos - D.pos) - .9f * back + (T.flags & FB_EAGER ? 1.5f : 0) + rnd() * .5f; if (v > b0) { b0 = v; best = o.id; }
		}
		if (best >= 0 && out < most && turnOf[t].gap <= 0) { Mind &m = minds[best]; m.token = true; m.sinceToken = 0; m.wait = 0; turnOf[t].gap = D.player ? director.gap * (.8f + .4f * rnd()) : .3f; }
	}
	for (int i = 0; i < MAXF; i++) {
		asks[i] = false; Mind &m = minds[i]; const Fighter &A = fighters[i]; m.sinceToken += dt; if (m.talk > 0) m.talk -= dt; if (m.poise > 0) m.poise -= .45f * dt; if (!m.token) continue;
		/* a token that is not used goes back */
		m.wait = m.st == M_GUARD ? m.wait + dt : 0; if (A.state != ALIVE || A.fallen > 0 || m.wait > 3.5f) { m.token = false; m.sinceToken = 0; }
	}
}

/* ------------------------------------------------------------------ an attack from its beginning to its end */
static float reachOf(const Fighter &A, const Attack &a) { const Weapon &W = weapons[A.weapon]; return (a.reach > 0 ? a.reach : a.path == SW_THRUST && W.kind != K_POINT ? W.ideal : W.ideal + .15f) * (.4f + .6f * A.c.size); }
static bool able(const Fighter &A, const Attack &a) {
	const u32 can = kindOf(A).flags;
	if (a.path == SW_KICK) return can & FB_KICK && A.legs == 2 && A.kickRest <= 0;
	if (a.path == SW_BASH) return can & FB_BASH && A.hasShield && A.bashRest <= 0;
	if (a.path == SW_THROW) return A.knives > 0 || (A.held >= 0);
	return true;
}
const Attack *mindChoose(Fighter &A, Fighter &D, Mind &m, float dist) {
	if (!m.list) { const Foe &T = kindOf(A); if (T.attacks && A.weapon == T.kit.weapon) { m.list = T.attacks; m.n = T.nAttacks; } else m.list = attacksFor(A.weapon, m.n); }
	V3 tip; bladeOf(A, D, tip); const float skill = kindOf(A).skill; float sum = 0, w[24]; int n = m.n < 24 ? m.n : 24;
	for (int i = 0; i < n; i++) {
		const Attack &a = m.list[i]; w[i] = 0; if (a.chance <= 0 || dist > reachOf(A, a) || dist < a.near || !able(A, a)) continue;
		/* strike where the other blade is not */
		float k = 1; if (a.path == SW_RIGHT) k += tip.x < 0 ? 1.5f * skill : -.6f * skill; if (a.path == SW_LEFT) k += tip.x > 0 ? 1.5f * skill : -.6f * skill; if (a.path == SW_LOW) k += tip.y > 1.35f ? skill : 0; if (a.path == SW_KICK && D.hasShield) k += 1;
		if (a.near > 0) k *= kindOf(A).flags & FB_RUSH || a.path >= SW_SPIN ? 1.5f : .12f;
		sum += w[i] = a.chance * k;
	}
	if (sum <= 0) return NULL;
	float r = rnd() * sum; for (int i = 0; i < n; i++) if (w[i] > 0 && (r -= w[i]) <= 0) return &m.list[i];
	return NULL;
}
void mindStrike(Fighter &A, Fighter &D, Mind &m, const Attack &a) {
	const Foe &T = kindOf(A); const Weapon &W = weapons[A.weapon]; const bool chained = m.st == M_RECOVER, hidden = D.player && aside(D, A.pos) > .78f; const float dist = mindDist(A, D);
	m.now = m.list ? (int)(&a - m.list) : -1; if (m.now < 0 || m.now >= m.n) m.now = -1;
	m.atk = a.path; m.st = M_WIND; m.t = 0; m.lunge = m.landed = m.stuck = false;
	m.dur = (a.path == SW_SHOOT || a.path == SW_THROW || a.path >= SW_TOUCH ? 1 : a.path == SW_KICK || a.path == SW_BASH ? .8f : W.wind) * T.wind * a.wind / (A.hard * A.mods.swing) * (.9f + rnd() * .3f) * (A.status[ST_SLOW] > 0 ? 1.4f : 1);
	if (isSpear(A) && a.path == SW_THRUST && (dist < 1.6f || D.reel > 0)) m.dur *= .55f;
	if (hidden && !chained) m.dur = fmaxf(m.dur, director.behind);
	if (game.mode == G_OPEN && !chained) m.dur = fmaxf(m.dur, a.path == SW_KICK || a.path == SW_BASH ? .32f : .40f);      /* however cruel the level is: time enough to see it */
	static const u8 aims[SWINGS][3] = {{HEAD, UARM_L, UARM_R}, {HEAD, UARM_R, FARM_R}, {HEAD, CHEST, UARM_R}, {THIGH_L, THIGH_R, SHIN_L}, {CHEST, CHEST, HEAD}, {CHEST, UARM_L, HEAD}, {CHEST, CHEST, CHEST}, {CHEST, HEAD, CHEST},
		{CHEST, CHEST, HEAD}, {CHEST, CHEST, HEAD}, {PELVIS, PELVIS, PELVIS}, {CHEST, CHEST, CHEST}, {HEAD, CHEST, CHEST}, {CHEST, CHEST, CHEST}, {CHEST, CHEST, CHEST}};
	m.target = a.aim >= 0 ? a.aim : aims[m.atk][rand() % 3]; if (!has(D.c, m.target)) m.target = CHEST;
	A.glint = 1; if (!chained) play(S_GRUNT, .55f, (W.heavy ? .75f : 1) * (.9f + rnd() * .2f) / A.c.size);
	if (!(a.flags & AT_PLAIN) && m.atk < 2 && rnd() < T.skill * .18f && !drill.on) m.lunge = true;     /* a feint: changes sides half way */
	event(E_TELL, A.id, D.id, A.hand, m.dur, m.atk); if (hidden) { event(E_WARN, A.id, D.id, A.hand, m.dur, m.atk); if (!chained) shoutAt(A, SH_BACK, .5f); } else if (!chained && a.path < SW_CALL) shoutAt(A, SH_TURN, W.heavy || a.flags & AT_BREAK ? .4f : .12f);
	if (a.flags & AT_CHARGED) event(E_CHARGE, A.id, D.id, A.hand);
	SYS_Report("LL knight %d winds up %d for bone %d, feint %d\n", A.id, m.atk, m.target, m.lunge);
}
static void quake(Fighter &A, float power) {
	V3 at = A.pos + facing(A) * (1.25f * A.c.size); play(S_BOOM, .8f, 1.3f); dust(v3(at.x, .05f, at.z), 18, 2.6f); event(E_BOOM, A.id, -1, at, 1.2f, 1);
	for (auto &o : fighters) {
		if (o.state != ALIVE || !hostile(A, o)) { if (o.player) jolt(o, .8f); continue; }
		float d = flat(o.pos - at); if (o.player) jolt(o, clampf(1.8f - d * .3f, 0, 1.3f)); if (d > 1.7f * A.c.size || o.dodge > 0) continue;
		V3 dir = o.pos - at; dir.y = 0; if (d < .9f * A.c.size && !(o.mods.flags & MF_STEADY)) knockDown(o, norm(dir) * 2.4f + v3(0, 1.5f, 0), .8f, A.id); else { stagger(o, .6f); pushBack(o, norm(dir) * 3); say(o, "THE GROUND SHAKES", SAY_BAD); }
		wound(o, .05f * power, A.id, K_BY_CRUSH);
	}
}
static void endOf(Fighter &A, Mind &m) { m.token = false; m.sinceToken = 0; m.now = -1; m.st = M_GUARD; m.t = 0; m.cool = (.95f - .6f * kindOf(A).skill + rnd() * .9f) / A.hard; }
bool mindBusy(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	const Foe &T = kindOf(A); const Weapon &W = weapons[A.weapon]; const float spd = paceOf(A);
	const Attack *a = m.list && m.now >= 0 && m.now < m.n ? &m.list[m.now] : NULL; const bool spear = isSpear(A);
	if (A.stagger > 0) { if (m.st != M_STAGGER) { m.st = M_STAGGER; m.t = 0; m.now = -1; m.token = false; m.off = 0; } }
	else if (m.st == M_STAGGER) {
		m.st = M_GUARD; m.t = 0; m.cool = .25f + rnd() * .5f;
		/* on his feet again: out of reach, or the answer at once */
		if (game.mode == G_OPEN && A.fallen <= 0 && A.legs == 2 && !A.player && rnd() < .15f + .8f * T.skill) {
			if (T.flags & FB_DODGE && A.dodgeRest <= 0 && rnd() < .5f) dodge(A, facing(A) * -1 + rightOf(A) * (.4f * m.turn)); else if (rnd() < .5f && !(T.flags & FB_FRONT)) m.react = .38f; else { m.cool = 0; m.sinceToken += 5; }
		}
	}
	if (m.st == M_GUARD) return false;
	if (m.st == M_STAGGER) { w.f = norm(v3(.55f + .1f * sinf(game.clock * 11 + A.id), -.35f, -.6f)); w.iy = -.45f; return true; }
	if (!Dp || (Dp->state != ALIVE && m.st == M_WIND)) { endOf(A, m); return false; }
	Fighter &D = *Dp; const float dist = mindDist(A, D), strike = (m.atk == SW_THRUST ? W.reach : W.strike) * (.4f + .6f * A.c.size); const u32 fl = a ? a->flags : 0;
	switch (m.st) {
	case M_WIND: {
		if (m.lunge && m.t > m.dur * .55f) { m.lunge = false; m.atk ^= 1; m.now = -1; for (int i = 0; i < m.n; i++) if (m.list[i].path == m.atk && m.list[i].next < 0) { m.now = i; break; } m.dur += .22f; }
		static const V3 from[SWINGS] = {{.78f, .45f, .40f}, {-.80f, .42f, .30f}, {.10f, .93f, .35f}, {.80f, -.10f, .45f}, {.12f, .02f, -1}, {.55f, -.70f, .25f}, {.95f, .10f, .20f}, {.05f, .90f, .55f},
			{-.05f, 1, -.12f}, {.55f, .75f, .50f}, {.2f, .7f, -.6f}, {.4f, .5f, .1f}, {.10f, .93f, .40f}, {.75f, -.25f, .45f}, {.10f, 1, -.05f}};
		w.f = norm(from[m.atk]); w.e = m.atk == SW_OVER || m.atk == SW_SLAM || m.atk == SW_LEAP ? v3(0, 0, -1) : v3(m.atk == SW_LEFT ? 1 : -1, 0, 0);
		if (m.atk == SW_THRUST) w.thrust = spear ? -.28f : -.22f;
		w.rate = fminf(1, 9 * dt); w.iy = clampf((dist - strike) * 3, spear && dist > 1.6f ? -.9f : -.3f, (W.close < 1 ? 1 : .8f) * T.speed);
		if (m.atk == SW_SHOOT || m.atk == SW_THROW) { w.iy = 0; w.ix = 0; }
		if (m.atk == SW_KICK || m.atk == SW_BASH) w.iy = clampf((dist - 1.0f) * 3, -.2f, 1);
		if (m.atk == SW_TOUCH) w.iy = clampf((dist - (a && a->reach > 0 ? a->reach * .75f : 1)) * 3, -.2f, 1.1f);
		if (m.atk == SW_LEAP || m.atk == SW_CALL) w.iy = 0;
		if (a && a->near > 2 && m.atk < SW_SPIN) { w.iy = dist > strike + .3f ? 1.1f : .6f; w.run = 1; }      /* he comes running */
		if (fl & AT_BREAK && m.t < m.dur) A.glint = fmaxf(A.glint, .5f);
		if (fl & AT_CHARGED && m.t >= m.dur * .7f && m.t - dt < m.dur * .7f) { A.glint = 1; event(E_CHARGED, A.id, D.id, A.hand); play(S_CLANG, .4f, 1.7f); }
		if (m.t < m.dur) return true;
		if (a && a->near > 2 && m.atk < SW_SPIN && dist > strike + .35f && m.t < m.dur + 1.2f) return true;
		/* now it comes */
		m.t = 0; m.st = M_SWING;
		if (m.atk == SW_KICK || m.atk == SW_BASH) { if (m.atk == SW_KICK ? !kick(A) : !bash(A)) { endOf(A, m); return true; } m.dur = .40f; return true; }
		if (m.atk == SW_SHOOT) {
			float miss = (1 - T.skill) * .5f + .05f * len(D.vel); V3 from = A.hand + facing(A) * .25f, to = D.pos + v3(rnd2() * miss, (m.target == HEAD ? 1.62f : 1.2f) * D.c.size - D.drop + rnd2() * miss * .5f, rnd2() * miss);
			int i = itemShoot(A, from, aimThrow(from, to, D.vel * (.4f + .5f * T.skill), 18, 2.5f)); if (i >= 0 && a) items[i].power *= a->power;
			m.dur = .30f; return true;
		}
		if (m.atk == SW_THROW) {
			if (A.knives > 0) throwOff(A); else { V3 from = A.hand; throwHeld(A, aimThrow(from, D.pos + v3(0, 1.3f * D.c.size, 0), D.vel * .6f, 11, 9.8f)); m.list = NULL; m.now = -1; }
			m.dur = .30f; return true;
		}
		if (m.atk == SW_TOUCH) { m.dur = .32f; m.go = facing(A) * (clampf(dist - .7f, 0, 1.7f) / .16f); play(S_WHOOSH, .5f, .8f); return true; }
		if (m.atk == SW_CALL) { m.dur = .30f; if (a && a->land) { m.landed = true; a->land(A, D, m); } return true; }
		V3 shoulder = v3(.10f, 1.27f * A.c.size - A.drop, -.4f), aim = v3(0, 1.2f, -dist);
		if (m.atk == SW_SLAM) aim = v3(0, .05f, -fminf(dist, 1.5f * A.c.size)); else if (has(D.c, m.target)) aim = rot(rotY(-A.yaw), bodies[D.c.body[m.target]].pos - A.pos);
		m.f0 = w.f; V3 fm = norm(aim - shoulder);
		if (m.atk == SW_SPIN) { m.axis = v3(0, 1, 0); m.ang = .4f; m.f0 = norm(v3(.75f, .02f, -.65f)); m.dur = .62f * a->swing / spd * W.slow; m.side = 0; event(E_SWING, A.id, -1, A.hand, 10, A.weapon); return true; }
		m.axis = norm(cross(m.f0, fm)); m.ang = acosf(clampf(dot(m.f0, fm), -1, 1)) + (m.atk == SW_SLAM ? .15f : .85f); if (m.atk == SW_THRUST) m.f0 = fm;
		m.dur = (m.atk == SW_THRUST ? .26f : .13f + m.ang * .085f) / spd * (m.atk == SW_THRUST ? 1 : W.slow) * (a ? a->swing : 1);
		if (m.atk == SW_LEAP) { m.dur = .46f; V3 to = D.pos - A.pos; to.y = 0; float l = len(to); m.go = norm(to) * (fmaxf(0, fminf(l - 1.0f, 4.2f)) / m.dur); play(S_WHOOSH, .8f, .6f); }
		return true; }
	case M_SWING: {
		float u = clampf(m.t / fmaxf(m.dur, .01f), 0, 1), k = u * u * (1.6f - .6f * u); w.rate = 1; w.feed = true; bool over = m.t > m.dur + .08f || A.blocked;
		if (m.atk == SW_THRUST) { w.f = m.f0; w.e = v3(0, 1, 0); w.thrust = spear ? -.28f + .70f * k : -.22f + .62f * k; }
		else if (m.atk == SW_KICK || m.atk == SW_BASH || m.atk == SW_SHOOT || m.atk == SW_THROW) { mindGuard(A, D, m, w); w.rate = fminf(1, 6 * dt); w.feed = false; if (m.atk == SW_THROW && !A.blocked) w.f = norm(v3(.2f, .1f, -1)); over = m.t > m.dur; }
		else if (m.atk == SW_TOUCH) { /* the whole body goes forward, chest and head first */
			w.f = norm(v3(.75f, -.35f, .3f)); w.e = v3(1, 0, 0); w.feed = false; w.rate = fminf(1, 9 * dt); over = m.t > m.dur; if (m.t < .16f) { A.push = m.go; A.c.wobv[CHEST] += v3(34 * dt, 0, 0); A.c.wobv[HEAD] += v3(60 * dt, 0, 0); }
			if (!m.landed && m.t > .13f) { m.landed = true; if (a && a->land && foeTouch(A, D, 1.2f)) a->land(A, D, m); }
		}
		else if (m.atk == SW_CALL) { w.f = norm(v3(.1f, 1, -.05f)); w.e = v3(0, 0, -1); w.feed = false; w.rate = fminf(1, 9 * dt); over = m.t > m.dur; }
		else if (m.atk == SW_SPIN) { w.f = m.f0; w.e = v3(1, 0, 0); w.face = false; w.yaw = 2 * M_PI / fmaxf(m.dur, .01f) * 1.05f; w.iy = .3f; over = m.t > m.dur; if (A.blocked && m.t > .1f) over = true; }
		else {
			float g = m.atk == SW_LEAP ? clampf((u - .45f) / .55f, 0, 1) : k; if (m.atk == SW_LEAP) g = g * g * (1.6f - .6f * g);
			w.f = rot(qexp(m.axis * (m.ang * g)), m.f0); w.e = cross(m.axis, w.f);
		}
		if (m.atk <= SW_RISE) { w.iy = clampf((dist - strike) * 3, 0, .8f); if (a && a->step > 0 && dist > strike - .15f) w.iy += a->step * .5f / fmaxf(m.dur, .1f); w.iy = fminf(w.iy, 1.8f); }
		if (m.atk == SW_LEAP) A.push = m.go * (u < 1 ? 1 : .3f);
		if (!over) return true;
		if (fl & AT_QUAKE && m.t > m.dur && !A.blocked) quake(A, a ? a->power : 1);
		m.st = M_RECOVER; m.t = 0; m.dur = (A.blocked ? .55f : .7f - .35f * T.skill) * (m.atk < SW_SPIN ? W.rest : 1) * (a ? a->rest : 1) / A.hard; if (m.atk == SW_LEAP || fl & AT_QUAKE) m.dur += .25f;
		if (fl & AT_STICK && !A.blocked && m.atk != SW_THRUST) { m.stuck = true; m.dur = 1.7f * a->rest; m.go = A.pos; V3 tip = A.hand + rot(A.q, v3(0, 0, -W.z1)); event(E_STICK, A.id, -1, v3(tip.x, .03f, tip.z), 0, A.weapon, v3(0, -1, 0)); dust(v3(tip.x, .05f, tip.z), 8, 1.4f); play(S_BONK, .8f, .6f); if (A.c.size > 1.2f) { event(E_BOOM, A.id, -1, v3(tip.x, .05f, tip.z), .1f, 1); play(S_BOOM, .7f, 1.4f); for (auto &o : fighters) if (o.player) jolt(o, clampf(1.7f - flat(o.pos - tip) * .3f, 0, 1.1f)); } return true; }
		if (a && a->next >= 0 && a->next < m.n && !A.blocked && D.state == ALIVE && dist < reachOf(A, m.list[a->next]) + .5f && A.stamina > .15f) { mindStrike(A, D, m, m.list[a->next]); return true; }
		if (A.two && dist < W.strike + .3f && D.state == ALIVE && rnd() < .25f + .4f * T.skill) { m.off = OFF_TIME; m.dur = fmaxf(m.dur, m.off + .15f); play(S_GRUNT, .4f, 1.2f); }
		return true; }
	case M_RECOVER:
		w.f = norm(v3(m.atk == SW_RIGHT || m.atk == SW_LOW ? -.6f : .5f, -.25f, -.7f)); w.e = v3(1, 0, 0); w.iy = m.off > 0 ? clampf((dist - 1.1f) * 3, -.3f, .6f) : dist < W.ideal ? -.35f : 0;
		if (spear) { w.f = norm(v3(.1f, .1f, -1)); w.iy = -.55f; }
		if (W.close < 1 && A.weapon != W_FIST) w.iy = -.9f;                      /* in, stab, out again */
		if (m.atk == SW_SHOOT) { w.f = norm(v3(-.35f, .55f, -.75f)); w.iy = 0; }
		if (fl & AT_QUAKE) { w.f = norm(v3(.05f, -.45f, -1)); w.iy = 0; }
		if (m.stuck) { /* he pulls and pulls */
			const float low = clampf(1.0f * A.c.size / (W.z1 + .1f), .3f, .9f), tug = m.t > m.dur * .35f ? .10f * sinf(m.t * 13) : 0; w.f = norm(v3(.05f, -low + tug, -sqrtf(1 - low * low))); w.e = v3(0, -1, 0); w.ix = w.iy = 0; w.face = false; w.yaw = 0; w.rate = fminf(1, 14 * dt);
			if (m.t > m.dur) { m.stuck = false; dust(A.pos + facing(A) * .9f, 5, 1); }
		}
		if (m.atk == SW_TOUCH) { w.f = norm(v3(-.2f, .5f, -.8f)); w.iy = -.5f; }
		if (m.t > m.dur) endOf(A, m);
		return true;
	}
	return false;
}
/* a blow is on its way: does he get out of it? He makes up his mind once for each swing */
bool mindReact(Fighter &A, Fighter &D, Mind &m, Wish &w, float dt) {
	const Foe &T = kindOf(A); const float dist = mindDist(A, D);
	if (m.react > 0) { m.react -= dt; w.iy = -.95f; return true; }
	bool comes = D.armed && len(D.w) > 6 && D.arc > .25f && !D.blocked && dist < weapons[D.weapon].z1 + 1.1f && aside(D, A.pos) < .5f; m.sinceSwing += dt;
	if (D.charged && dist < 2.3f && T.skill > .3f && !comes) { w.iy = -.9f; return A.stamina > .2f && dist < 1.9f; }
	if (!comes) { m.seen = false; return false; }
	if (m.seen || m.sinceSwing < .35f) return false;
	m.seen = true; m.sinceSwing = 0; float r = rnd();
	if (T.flags & FB_DODGE && r < T.skill * .45f && A.dodgeRest <= 0) { V3 side = rightOf(A) * (m.side > 0 ? -1.f : 1.f); if (dodge(A, rnd() < .5f ? facing(A) * -1 : side - facing(A) * .4f)) { m.cool = fminf(m.cool, .35f); return true; } }
	if (!A.hasShield && r < .12f + T.skill * .35f && dist > 1.0f) { m.react = .30f; w.iy = -.95f; return true; }
	return false;
}
/* to the thing he wants, and takes it; false: it is gone, or he cannot get there: what lies in the fire he takes from the edge if his arm is long enough, else he leaves it */
static bool mindGrab(Fighter &A, Mind &m, Wish &w) {
	if (m.want >= 0 && (!items[m.want].mode || !choosable(items[m.want].weapon) || items[m.want].mode == IT_FLIES)) m.want = -1;
	if (m.want < 0) return false;
	V3 p = itemPlace(m.want); float d = flat(p - A.pos), reach = .75f;
	if (m.sought != m.want || d < m.near - .08f || !upright(A)) { m.sought = m.want; m.near = d; m.nearAt = game.clock; }
	if (game.clock - m.nearAt > .7f) { reach = 1.5f; if (d >= reach) { m.given = m.want; m.givenT = game.clock + 8; m.want = m.sought = -1; m.list = NULL; return false; } }
	if (d < reach) { if (A.grab <= 0) { if (itemTake(A, m.want)) shoutAt(A, SH_PICK, .6f); m.list = NULL; } m.want = m.sought = -1; return true; }
	mindWalk(A, m, w, p, 1.3f); w.f = norm(v3(.1f, -.2f, -1)); return true;
}
bool mindFetch(Fighter &A, Mind &m, Wish &w) {
	if (A.arms < 1 || A.held >= 0 || !game.disarm || kindOf(A).flags & FB_BARE) return false;
	if (m.want >= 0 && (!items[m.want].mode || !choosable(items[m.want].weapon) || items[m.want].mode == IT_FLIES)) m.want = -1;
	if (m.want < 0 && (m.want = itemWeapon(A, 7)) < 0) return false;
	return mindGrab(A, m, w);
}

/* ------------------------------------------------------------------ ready brains */
/* what everybody does before he thinks of fighting. true: he is busy with it */
bool mindCommon(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	const Foe &T = kindOf(A);
	if (A.begging > 0) { w.f = norm(v3(0, .6f, -1)); return true; }
	if (mindBusy(A, D, m, w, dt)) return true;
	if (!D || D->state != ALIVE) { /* nobody left: weapon up, and some dance */
		w.f = norm(v3(.2f, 1, -.15f + .25f * sinf(game.clock * 9 + A.id * 2))); w.e = v3(0, 0, -1); m.cool = fmaxf(m.cool, .5f); if (m.ring > 1) { w.face = false; w.yaw = m.turn * 2.2f; } if (rnd() < .004f) shoutAt(A, SH_WIN); return true;
	}
	mindSee(A, *D, m, dt); mindGuard(A, *D, m, w);
	if (m.enter > 0) {
		m.enter -= dt; V3 to = lerp(placeHeart, D->pos, .5f); mindWalk(A, m, w, to, 1.2f); w.run = .5f; if (mindDist(A, *D) < 3.4f || flat(A.pos - m.go) > 3.5f) m.enter = 0;
		return true;
	}
	if (T.flags & (FB_COWARD | FB_LEADER) || T.tribe == TR_ARMY || m.flee > 0) {
		int left = 0; for (auto &o : fighters) left += o.state == ALIVE && o.team == A.team;
		if (T.flags & FB_COWARD && D->player && m.flee <= 0 && !m.fled && (A.blood < .4f || (A.weapon == W_FIST && A.arms < 2))) m.fear += .6f;
		if (m.fear >= 1 && D->player && m.flee <= 0) { if (m.fled < 2 && left > 1) mindFlee(A, m, 2.4f + rnd() * 1.6f); else m.fear = 0; }
		/* cornered and alone he gives up, if he is one who does */
		if (left == 1 && m.fled && T.mercy > 0 && !heartSeed(A.id) && A.blood < .5f && mindDist(A, *D) < 1.9f && A.arms > 0 && A.legs == 2 && rnd() < .02f) { A.begging = 7; m.flee = 0; dropWeapon(A, v3(rnd2(), 1.5f, rnd2())); A.safe = .5f; play(S_GASP, .8f, 1.2f); event(E_BEG, A.id, D->id, A.pos); return true; }
	}
	if (m.flee > 0) {
		m.flee -= dt; m.token = false; V3 away = A.pos - D->pos; away.y = 0; away = norm(away); V3 c = (len(placeHeart) > .1f ? placeHeart : placeMid) - A.pos; c.y = 0; float edge = clampf(len(c) / placeR - .6f, 0, 1) * 2; c = norm(c);
		mindWalk(A, m, w, A.pos + (away + cross(v3(0, m.turn, 0), away) * edge + c * (edge * .4f)) * 2, 1.2f); w.run = 1; return true;
	}
	if (A.weapon == W_FIST && A.held < 0 && !(T.flags & FB_BARE) && mindFetch(A, m, w)) return true;
	return false;
}
/* everybody with something in his hand */
void brainSoldier(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const Foe &T = kindOf(A); const Weapon &W = weapons[A.weapon]; const float dist = mindDist(A, D);
	if (mindReact(A, D, m, w, dt)) return;
	bool rested = A.stamina > .25f; float ideal = W.ideal * (.4f + .6f * A.c.size) - (D.legs < 2 || D.stagger > .3f || D.fallen > 0 ? .4f : 0) - (A.legs < 2 ? .65f : 0); if (weapons[D.weapon].kind == K_POINT && weapons[D.weapon].twoHanded && !isSpear(A)) ideal = fminf(ideal, 1.45f);
	/* stones and knives fly from the second row */
	if (T.flags & FB_THROW && A.knives > 0 && m.cool <= 0 && dist > 2.3f && dist < 9 && rested && mindTurn(A, D, m)) { m.list = hurl; m.n = 1; mindStrike(A, D, m, hurl[0]); return; }
	if (m.list == hurl) m.list = NULL;
	if (!mindTurn(A, D, m)) { mindRing(A, D, m, w); if (dist < 1.5f && m.cool <= 0 && rested && A.legs < 2) m.sinceToken += dt * 3; return; }
	mindKeep(A, D, m, w, ideal);
	bool swinging = D.armed && len(D.w) > 5 && D.arc > .15f && !D.blocked;
	if (m.cool <= 0 && rested && A.armed && game.state != R_READY && (!swinging || rnd() < .02f)) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
void brainArcher(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (A.weapon != W_BOW) { brainSoldier(A, Dp, m, w, dt); return; }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D);
	if (mindReact(A, D, m, w, dt)) return;
	/* stays where nobody of his own stands in the way */
	V3 to = D.pos - A.pos; to.y = 0; bool clear = true; for (auto &o : fighters) if (o.state == ALIVE && o.id != A.id && !hostile(A, o)) { V3 d = o.pos - A.pos; d.y = 0; float along = dot(d, norm(to)); if (along > 0 && along < len(to) && len(d - norm(to) * along) < .45f) clear = false; }
	w.iy = dist < 3.6f ? -.9f : dist > 6.5f ? .7f : 0; w.ix = clear ? .25f * sinf(game.clock * .8f + A.id) : .7f * m.turn; bool wall; placeClamp(A.pos - norm(to) * .4f, .4f, &wall); if (wall && dist < 3.6f) { w.iy = 0; w.ix = .9f * m.turn; }
	if (rnd() < .004f) m.turn = -m.turn;
	if (m.cool <= 0 && A.stamina > .2f && (clear || dist < 1.5f) && mindTurn(A, D, m)) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* a giant: slow, does not flinch, hits the ground. Below half his blood he gets angry (phase 1) */
void brainBrute(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	static const Attack way[] = {
		{"Slam", SW_SLAM, 1.35f, 1.1f, 1.6f, 2.5f, 0, 1.25f, 0, 1, AT_QUAKE | AT_BREAK | AT_ARMORED | AT_PLAIN}, {"Sweep", SW_RIGHT, 1.15f, 1, 1.1f, 2.3f, 0, 1, .3f, 1, AT_KNOCK | AT_ARMORED}, {"Back", SW_LEFT, 1, 1, 1.1f, 2.3f, 0, 1, .3f, .8f, AT_ARMORED},
		{"Leap", SW_LEAP, 1.1f, 1, 1.5f, 5, 2.8f, 1.3f, 0, .8f, AT_KNOCK | AT_QUAKE | AT_ARMORED | AT_PLAIN}, {"Boot", SW_KICK, .8f, 1, .9f, 1.5f, 0, 1, 0, .7f},
		{"Spin", SW_SPIN, 1.2f, 1, 1.5f, 2.3f, 0, 1.1f, 0, 0, AT_KNOCK | AT_ARMORED | AT_PLAIN}, {"First", SW_RIGHT, .9f, .95f, .1f, 2.3f, 0, 1, .4f, 0, AT_ARMORED | AT_PLAIN, 7}, {"Then", SW_LEFT, .55f, .95f, .1f, 2.6f, 0, 1, .6f, 0, AT_ARMORED | AT_PLAIN, 0}};
	static Attack angry[8]; static bool made; if (!made) { made = true; for (int i = 0; i < 8; i++) { angry[i] = way[i]; angry[i].wind *= .85f; } angry[5].chance = .9f; angry[6].chance = 1; }
	if (!m.list || (m.list != way && m.list != angry)) { m.list = way; m.n = 8; }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D);
	if (!m.phase && A.blood < .5f) { m.phase = 1; m.list = angry; mindTaunt(A, m); A.stamina = 1; }
	if (m.taunt > 0) { w.f = norm(v3(.3f, 1, .1f)); w.iy = 0; return; }
	if (!mindTurn(A, D, m)) { mindRing(A, D, m, w); return; }
	mindKeep(A, D, m, w, 1.9f * A.c.size * .8f);
	if (m.cool <= 0 && A.stamina > .2f) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* the duellist of the first game, word for word */
void brainClassic(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (!Dp) { w.f = norm(v3(.2f, 1, -.15f)); return; }
	Fighter &D = *Dp; const Foe &K = kindOf(A); const Weapon &W = weapons[A.weapon], &V = weapons[D.weapon]; const bool spear = isSpear(A); const float hard = A.hard, spd = K.speed * hard * A.mods.swing;
	V3 to = D.pos - A.pos; to.y = 0; float dist = len(to); V3 tip; bladeOf(A, D, tip); bool swinging = D.armed && len(D.w) > 5 && D.arc > .15f && !D.blocked; V3 &f = w.f, &e = w.e; float &thrust = w.thrust;
	mindSee(A, D, m, dt); m.now = -1; m.list = NULL;
	if (A.stagger > 0) { if (m.st != M_STAGGER) { m.st = M_STAGGER; m.t = 0; } }
	else if (m.st == M_STAGGER) { m.st = M_GUARD; m.t = 0; m.cool = .25f + rnd() * .5f; }
	bool down = D.legs < 2 || D.stagger > .3f;
	float strike = m.atk == 4 && m.st != M_GUARD ? W.reach : W.strike, ideal = A.legs < 2 ? W.ideal - .68f : down ? W.ideal - .43f : W.ideal;   /* waits just out of reach, steps in to strike */
	if (V.kind == K_POINT && V.twoHanded && !spear && ideal > 1.45f) ideal = 1.45f;   /* standing back from a spear only helps the spear */
	V3 shoulder = v3(.10f, 1.27f - A.drop, -.4f);
	switch (m.st) {
	case M_GUARD: {
		mindGuard(A, D, m, w); w.rate = fminf(1, (4 + 9 * K.skill) * dt);
		m.strafe = sinf(game.clock * .7f + A.id * 2) + .5f * sinf(game.clock * 1.9f);
		w.ix = m.strafe * .22f; w.iy = clampf((dist - ideal) * 2.5f, -.8f, .62f * spd);
		if (A.stamina < .25f) w.iy = -.5f;
		if (swinging && K.skill > .45f && dist < 1.5f && A.stamina < .5f) w.iy = -.8f;
		if (m.cool <= 0 && dist < ideal + .15f && A.stamina > .28f && D.state == ALIVE && A.armed && game.state != R_READY && (!swinging || rnd() < .02f || (W.kind == K_POINT && D.rush > .75f && rnd() < .3f))) {
			/* strike where the other blade is not */
			bool smart = rnd() < .35f + K.skill * .6f; float side = tip.x;
			m.atk = smart ? (side > .15f ? 1 : side < -.15f ? 0 : tip.y > 1.35f ? 3 : 2) : rand() % 4;
			if (W.thrusts > 0 && (K.skill > .35f || W.kind == K_POINT) && rnd() < W.thrusts) m.atk = 4;
			static const u8 aims[5][3] = {{HEAD, UARM_L, UARM_R}, {HEAD, UARM_R, FARM_R}, {HEAD, CHEST, UARM_R}, {THIGH_L, THIGH_R, SHIN_L}, {CHEST, CHEST, HEAD}};
			m.target = aims[m.atk][rand() % 3]; if (!has(D.c, m.target)) m.target = CHEST;
			m.st = M_WIND; m.t = 0; m.dur = W.wind * K.wind / (hard * A.mods.swing) * (.9f + rnd() * .3f) * (spear && (dist < 1.6f || D.reel > 0) ? .55f : 1); if (spear && dist < 1.6f) m.atk = 4;
			A.glint = 1; play(S_GRUNT, .55f, (W.heavy ? .75f : 1) * (.9f + rnd() * .2f));
			if (drill.on) { m.atk = drill.atk; m.target = m.atk == 2 ? HEAD : CHEST; }
			m.lunge = rnd() < K.skill * .18f && m.atk < 2 && !drill.on; /* a feint: changes sides half way */
			event(E_TELL, A.id, D.id, A.hand, m.dur, m.atk);
			SYS_Report("LL knight %d winds up %d for bone %d, feint %d\n", A.id, m.atk, m.target, m.lunge);
		}
		break; }
	case M_WIND: {
		if (m.lunge && m.t > m.dur * .55f) { m.lunge = false; m.atk ^= 1; m.dur += .22f; }
		static const V3 from[5] = {{.78f, .45f, .40f}, {-.80f, .42f, .30f}, {.10f, .93f, .35f}, {.80f, -.10f, .45f}, {.12f, .02f, -1}};
		f = norm(from[m.atk]); e = m.atk == 2 ? v3(0, 0, -1) : v3(m.atk == 1 ? 1 : -1, 0, 0); w.rate = fminf(1, 9 * dt);
		thrust = m.atk == 4 ? (spear ? -.28f : -.22f) : 0; w.iy = clampf((dist - strike) * 3, spear && dist > 1.6f ? -.9f : -.3f, (W.close < 1 ? 1 : .75f) * spd);
		if (m.t >= m.dur) {
			V3 aim = v3(0, 1.2f, -dist); int b = D.c.body[m.target]; if (has(D.c, m.target)) aim = rot(rotY(-A.yaw), bodies[b].pos - A.pos);
			V3 fm = norm(aim - shoulder); m.f0 = f; m.axis = norm(cross(f, fm)); m.ang = acosf(clampf(dot(f, fm), -1, 1)) + .85f;
			if (m.atk == 4) m.f0 = fm;
			m.st = M_SWING; m.t = 0; m.dur = (m.atk == 4 ? .26f : .13f + m.ang * .085f) / spd * (m.atk == 4 ? 1 : W.slow);
		}
		break; }
	case M_SWING: {
		float u = clampf(m.t / m.dur, 0, 1), k = u * u * (1.6f - .6f * u); w.rate = 1; w.feed = true;
		if (m.atk == 4) { f = m.f0; e = v3(0, 1, 0); thrust = spear ? -.28f + .70f * k : -.22f + .62f * k; } else { f = rot(qexp(m.axis * (m.ang * k)), m.f0); e = cross(m.axis, f); }
		w.iy = clampf((dist - strike) * 3, 0, .8f);
		if (m.t > m.dur + .08f || A.blocked) { m.st = M_RECOVER; m.t = 0; m.dur = (A.blocked ? .55f : .7f - .35f * K.skill) * W.rest;
			if (A.two && dist < W.strike + .3f && D.state == ALIVE && rnd() < .25f + .4f * K.skill) { m.off = OFF_TIME; m.dur = fmaxf(m.dur, m.off + .15f); play(S_GRUNT, .4f, 1.2f); } }
		break; }
	case M_RECOVER:
		f = norm(v3(m.atk == 0 || m.atk == 3 ? -.6f : .5f, -.25f, -.7f)); e = v3(1, 0, 0); w.iy = m.off > 0 ? clampf((dist - 1.1f) * 3, -.3f, .6f) : -.35f;
		if (spear) { f = norm(v3(.1f, .1f, -1)); w.iy = -.55f; }
		if (W.close < 1) w.iy = -.9f;                                              /* in, stab, out again */
		if (m.t > m.dur) { m.st = M_GUARD; m.t = 0; m.cool = (.95f - .6f * K.skill + rnd() * .9f) / hard; }
		break;
	case M_STAGGER: f = norm(v3(.55f + .1f * sinf(game.clock * 11), -.35f, -.6f)); w.iy = drill.on ? 0 : -.45f; break;
	}
	if (D.state != ALIVE) { w.iy = w.ix = 0; f = norm(v3(.2f, 1, -.15f)); e = v3(0, 0, -1); m.st = M_GUARD; m.cool = 1; }
	if (drill.on && drill.foe != D_STAND) { w.ix = 0; if (drill.foe == D_GUARD) { w.iy = clampf((dist - 1.3f) * 3, -.3f, .5f); m.cool = 9; } }
	else if (game.state == R_PRACTICE) { w.ix = 0; w.iy = drill.near && dist > 1.3f ? .5f : 0; m.cool = 9; f = norm(v3(.5f, -.6f, -.4f)); if (m.st != M_STAGGER) m.st = M_GUARD; }
}

/* ------------------------------------------------------------------ one frame of a mind */
/* the nearest enemy, but he does not change his mind for a few steps; two players are shared fairly */
static void pickFoe(Fighter &A, Mind &m) {
	if (A.target >= 0 && fighters[A.target].state == ALIVE && hostile(A, fighters[A.target]) && (m.st != M_GUARD || m.token || rnd() > .02f)) return;
	int best = -1; float b0 = 1e9f;
	for (auto &o : fighters) {
		if (o.state != ALIVE || o.id == A.id || !hostile(A, o) || o.mods.flags & MF_BYSTANDER) continue;
		float d = flat(o.pos - A.pos) - (o.id == A.target ? 1.2f : 0); for (auto &p : fighters) if (p.state == ALIVE && p.id != A.id && p.team == A.team && p.target == o.id) d += .6f;
		if (d < b0) { b0 = d; best = o.id; }
	}
	if (best >= 0 || A.target < 0 || fighters[A.target].state == DOWN) A.target = best;
}
void leaping(Fighter &A) { const Mind &m = minds[A.id]; if (!A.player && m.st == M_SWING && m.atk == SW_LEAP) A.drop = -.60f * sinf(clampf(m.t / fmaxf(m.dur, .01f), 0, 1) * M_PI); }
void think(Fighter &A, float dt) {
	Mind &m = minds[A.id]; const Foe &T = kindOf(A); if (game.mode == G_OPEN) pickFoe(A, m); else A.target = 1 - A.id;
	Fighter *D = targetOf(A); Wish w = {0, 0, v3(0, .6f, -.8f), v3(1, 0, 0), 0, 0, false, true, 0, 0}; w.rate = fminf(1, (m.st == M_GUARD ? 4 + 9 * T.skill : 6) * dt);
	m.t += dt; if (m.cool > 0) m.cool -= dt; if (m.taunt > 0) m.taunt -= dt;
	/* whoever gives up is busy with that; after him comes who mourns or waits his turn */
	const bool gone = heartThink(A, D, m, w, dt), mourns = !gone && kinMind(A, m, w, dt);
	if (gone) { if (!w.face) D = NULL; } else if (!mourns) { (T.brain ? T.brain : brainSoldier)(A, D, m, w, dt); heartShow(A, D, m, w, dt); }
	/* round the corner: out of the dead end he came from, or into the one where his man hides */
	if (D && !mourns && ground.bounds > 8 && m.st == M_GUARD && A.begging <= 0 && !(A.mods.flags & MF_BYSTANDER)) { const V3 by = placeWay(A.pos, D->pos); if (flat(by - D->pos) > .1f) { V3 d = by - A.pos; d.y = 0; d = norm(d); w.ix = dot(d, rightOf(A)); w.iy = dot(d, facing(A)); w.run = .4f; } }
	/* he does not step into the fire by himself */
	if (A.hurtAgo > .4f && w.ix * w.ix + w.iy * w.iy > .003f) { V3 go = facing(A) * w.iy + rightOf(A) * w.ix, to = placeSteer(A.pos, go, .35f * A.c.size, m.turn < 0 ? -1 : 1); if (dot(to, go) < .95f * dot(go, go)) { w.ix = dot(to, rightOf(A)); w.iy = dot(to, facing(A)); w.run = 0; } }
	/* the fire lies between him and his man: after a while he jumps over it */
	static float shut[MAXF]; if (hazardN && D && upright(A)) {
		V3 to = D->pos - A.pos; to.y = 0; const float far = len(to); to = norm(to); int h = -1; if (far > 1.5f && placeHazard(A.pos, .1f) < 0) for (float l : {.5f, .9f, 1.3f}) if (h < 0) h = placeHazard(A.pos + to * l, .1f);
		shut[A.id] = h >= 0 && hazards[h].kind != HZ_PIT ? shut[A.id] + dt : 0; if (shut[A.id] > 2.4f) { shut[A.id] = 0; dodge(A, to); }
	}
	const Weapon &W = weapons[A.weapon];
	if (A.lefty && m.st != M_SWING) w.f.x = -w.f.x;
	if (W.kind == K_POINT) { m.thrust = m.st == M_SWING ? w.thrust : lerpf(m.thrust, w.thrust, fminf(1, 7 * dt)); w.thrust = m.thrust; }   /* no jerk of the point outside a thrust */
	Q before = m.goal, g = lookQ(w.f, w.e);
	/* both edges are sharp: take the way round with less turning of the wrist */
	Q g2 = g * rotZ(M_PI); auto away = [&](Q a) { return fabsf(a.x * before.x + a.y * before.y + a.z * before.z + a.w * before.w); };
	if (away(g2) > away(g)) g = g2;
	Q now = nlerp(before, g, w.rate); m.goal = now;
	V3 gw = w.feed ? qlog(now * conj(before)) * (1 / fmaxf(dt, .001f)) : v3(0, 0, 0); if (!w.face) gw.y += w.yaw;
	bool was = A.locked; if (!w.face) A.locked = false;
	walk(A, D, w.ix, w.iy, dt, w.run, w.face ? 0 : w.yaw); A.locked = was; leaping(A); moveWeapon(A, now, gw, w.thrust, dt);
}

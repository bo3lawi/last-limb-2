/* A blade that is held by what it touches, see solid.h */
#include "solid.h"
#include "rules.h"
#include "fx.h"
#include "style.h"
#include <string.h>
#ifdef LL_PROF
#include <ogc/lwp_watchdog.h>
#endif

#ifdef LL_AUTO
static const bool asked_ = (solidOn = !getenv("SOLID") || atoi(getenv("SOLID")), true);      /* SOLID=0 before a simulation: the old game */
#endif
static const float CATCH = .038f,       /* the offset falls to a third in this time, s */
	HELD = .09f,                        /* the same while it still touches something: less pull, less trembling between two things */
	SNAP_R = .006f, SNAP_H = .004f,     /* less than this is nothing: radians, metres */
	ARM = .34f, FOLD = .60f,            /* how far the hand gives way; and when the arm is drawn back to get past a pillar */
	SKIN = .012f,                       /* half the thickness of a blade */
	OUT = 2.5f,                         /* what already sits in something is eased out with so many m/s */
	STRIKES = 1.6f, STEEL = 2.2f, STONE = 5,   /* from these speeds on clash.cpp decides: bodies, blades, walls (a cut that is meant; below it the blade is held, not thrown back) */
	LET_GO = .45f;                      /* the hand is far on the other side for so long: past it */
static const V3 UP = {0, 1, 0};
enum { O_BONE, O_LOOSE, O_BLADE, O_DISC, O_PILLAR, O_TOP, O_FLAT };       /* O_TOP: the top of a block; O_FLAT: ground and walls */
enum { S_FLESH_, S_STEEL_, S_WOOD_, S_STONE_, S_SAND_ };                 /* what it sounds like */
struct Ob {
	u8 kind, stuff; s16 id; s8 who; int key; V3 a, b, ex, ez; float r;      /* a..b: the middle line; ex, ez: half axes across it, r: added all round; O_FLAT, O_TOP, O_DISC: a place, n its direction, r the size of a disc */
	V3 n, was; float gap, give, pushed, lever; float s; bool hit, near; V3 dir, p;    /* was: which way the blade lay last; gap: how far; give: how easily it yields (0 not at all); pushed: metres it has to yield; s: where on the blade; dir, p: of the contact */
};
enum { OBS = 28, PASSES = 5 };
struct Bite { float t; int body; u16 serial; V3 at, dir; float s; };
struct Solid {
	bool on, touch, was, bound, flat, leans, low; V3 wall, went; V3 oh, oa; Q tq, aq; V3 th, ah;             /* offset of the hand (m) and turn (rotation vector); the wanted pose; the one that was set */
	float tame, over, press, sound, spark, drone, rest, still, lean, draw, since, slow, shiver, turned; int whom;
	struct { int key; float t; } past[PASSES]; Bite bite; float lay[MAXF];      /* lay: seconds since it lay against each of them, counted down */
};
static Solid all[MAXF][2]; static float tired[MAXF], bindT[MAXF], bindAt[MAXF], cuts[MAXF], leanRest[MAXF]; static u16 cutMan[MAXF];
void solidReset() { memset(all, 0, sizeof all); memset(tired, 0, sizeof tired); memset(bindT, 0, sizeof bindT); memset(cuts, 0, sizeof cuts); memset(leanRest, 0, sizeof leanRest); }
/* dice of its own, so that the others fall as they always did */
static float dice() { static u32 x = 77; x = x * 1664525u + 1013904223u; return (x >> 8) / 16777216.f; }
static bool same(const Fighter &A, const Solid &s) { const V3 d = A.hand - s.ah; const float q = fabsf(A.q.x * s.aq.x + A.q.y * s.aq.y + A.q.z * s.aq.z + A.q.w * s.aq.w); return dot(d, d) < 1e-6f && q > .99999f; }
static Solid &of(const Fighter &A) { return all[A.id][A.offhand]; }

void solidTurn(Fighter &A, bool left, Q r) {
	Solid &s = all[A.id][left]; if (!s.on) return;
	auto h = [&](V3 p) { return A.pos + rot(r, p - A.pos); }; s.ah = h(s.ah); s.th = h(s.th); s.aq = qnorm(r * s.aq); s.tq = qnorm(r * s.tq); s.oh = rot(r, s.oh); s.oa = rot(r, s.oa); s.turned = 2 * fabsf(r.y);
}
void solidWant(Fighter &A) {
	Solid &s = of(A); if (!s.on) return;
	if (!same(A, s)) { s.on = false; s.oh = s.oa = v3(0, 0, 0); return; }       /* a blow stopped it, or somebody else moved it: that is where the hand is now */
	A.q = s.tq; A.hand = s.th;
}
bool solidLies(const Fighter &A, int whom) { return solidOn && whom >= 0 && of(A).lay[whom] > 0 && A.arc < .30f && !A.jab; }
float solidTame(const Fighter &A) { return solidOn ? of(A).tame : 1; }
static bool stone(const Solid &s);
SolidInfo solidInfo(const Fighter &A, bool left) {
	const Solid &s = all[A.id][left]; const float z = weapons[left ? A.offW : A.weapon].z1; if (!s.on) return {s.touch, s.bound, s.flat, stone(s), 0, s.press, s.whom};
	return {s.touch, s.bound, s.flat, stone(s), len(s.ah + rot(s.aq, v3(0, 0, -z)) - s.th - rot(s.tq, v3(0, 0, -z))), s.press, s.whom};
}
static bool stone(const Solid &s) { for (auto &p : s.past) if (p.t > 0 && p.key >= 4000 && p.key < 5000) return true; return false; }
static bool passing(const Solid &s, int key) { for (auto &p : s.past) if (p.t > 0 && p.key == key) return true; return false; }
static void letPast(Solid &s, int key, float t = .8f) { int k = 0; for (int i = 0; i < PASSES; i++) if (s.past[i].key == key) { k = i; break; } else if (s.past[i].t < s.past[k].t) k = i; s.past[k] = {key, t}; }

/* ------------------------------------------------------------------ what is in the way */
struct Pose { V3 h; Q q; };
struct Steel { float s0, s1, z0, edge; bool chain; };
static Pose shifted(const Pose &t, V3 oh, V3 oa) { return {t.h + oh, qnorm(qexp(oa) * t.q)}; }
/* how far the blade is from o (minus: inside), the way out, and where on the blade */
static float gapOf(Ob &o, const Pose &p, const Steel &B, V3 &n, float &s) {
	const V3 f = rot(p.q, v3(0, 0, -1)), up = rot(p.q, v3(0, 1, 0)), a = p.h + f * B.s0, b = p.h + f * B.s1;
	if (o.kind == O_FLAT) { n = o.n; const float x = dot(a - o.a, n), y = dot(b - o.a, n) - B.edge * fabsf(dot(up, n)); s = y < x ? B.s1 : B.s0; return fminf(x, y) - SKIN; }
	if (o.kind == O_DISC || o.kind == O_TOP) { /* the piece of the blade that lies over the disc: its lower end counts */
		n = o.kind == O_TOP || dot(o.n, o.was) >= 0 ? o.n : o.n * -1; const float x = dot(a - o.a, n) - SKIN - .01f, y = dot(b - o.a, n) - SKIN - .01f, wide = o.r + SKIN; s = B.s1; if (fminf(x, y) > 0) return fminf(x, y);
		const V3 ab = b - a, ka = a - o.a - n * (x + SKIN + .01f), kd = ab - n * dot(ab, n); const float A2 = dot(kd, kd), Bk = dot(ka, kd), C2 = dot(ka, ka) - wide * wide, D2 = Bk * Bk - A2 * C2; float t0 = 0, t1 = 1;
		if (A2 > 1e-6f) { if (D2 <= 0) return .5f; const float q = sqrtf(D2); t0 = fmaxf(0, (-Bk - q) / A2); t1 = fminf(1, (-Bk + q) / A2); if (t0 >= t1) return .5f; } else if (C2 > 0) return .5f;
		const float g0 = x + (y - x) * t0, g1 = x + (y - x) * t1, low = fminf(g0, g1); if (low > 0) return low;
		s = B.s0 + (B.s1 - B.s0) * (g1 < g0 ? t1 : t0); if (g0 <= 0 && g1 <= 0) return low;
		const V3 k = ka + kd * (x / (x - y)); const float l = len(k), rim = l - wide; if (rim > low && l > .02f) { n = k * (1 / l); s = B.s0 + (B.s1 - B.s0) * (x / (x - y)); return rim; }      /* over the rim it is nearer */
		return low;
	}
	float u, v; V3 d; const float l = apart(a, b, o.a, o.b, u, v, d); s = B.s0 + (B.s1 - B.s0) * u;
	const bool through = dot(d, o.was) < 0 && u > .001f && u < .999f && v > .001f && v < .999f;
	n = l < .004f ? o.was : d * ((through ? -1.f : 1.f) / l);
	const float x = dot(n, o.ex), z = dot(n, o.ez), r = sqrtf(x * x + z * z) + o.r + SKIN + (s > B.z0 ? B.edge * fabsf(dot(up, n)) : 0);
	return (through ? -l : l) - r;
}
static void fromBody(Ob &o, const Body &b, float slim) {
	const V3 h = (b.hi - b.lo) * .5f, c = toWorld(b, (b.hi + b.lo) * .5f); const M3 m = mat3(b.q); const V3 ax[3] = {m.x, m.y, m.z}; const float e[3] = {h.x, h.y, h.z};
	int k = e[1] >= e[0] * .85f && e[1] >= e[2] * .85f ? 1 : e[0] > e[2] ? 0 : 2; const int i = (k + 1) % 3, j = (k + 2) % 3;
	o.ex = ax[i] * (e[i] * slim); o.ez = ax[j] * (e[j] * slim); const float end = fmaxf(0, e[k] - fminf(e[i], e[j]) * .8f); o.a = c - ax[k] * end; o.b = c + ax[k] * end; o.r = 0;
	if (b.bone == SHIELD) { k = e[0] < e[1] ? (e[0] < e[2] ? 0 : 2) : e[1] < e[2] ? 1 : 2; o.kind = O_DISC; o.a = c + ax[k] * 0; o.n = ax[k]; o.r = (e[(k + 1) % 3] + e[(k + 2) % 3]) * .5f; }
}
static u8 stuffOf(Mat m) { return m == M_STEEL ? S_STEEL_ : m == M_FLESH ? S_FLESH_ : S_WOOD_; }
static bool guards(const Fighter &D) { const Weapon &V = weapons[D.weapon]; return upright(D) && D.armed && D.weapon != W_BOW && !(V.flags & WF_LOOSE) && D.stagger <= .3f && D.status[ST_STUN] <= 0 && D.busy <= 0; }

/* one blade, one frame: what is near it */
static int gather(Fighter &A, const Solid &s, const Pose &p0, const Pose &t, const Steel &B, Ob *ob, bool &hard) {
	int n = 0; const bool comp = !human(A) && !A.player; const float reach = B.s1 + B.edge; const V3 mid = (p0.h + t.h) * .5f; const float far = reach + len(t.h - p0.h) * .5f;
	auto add = [&]() -> Ob & { Ob &o = ob[n < OBS ? n++ : OBS - 1]; memset(&o, 0, sizeof o); o.id = -1; o.who = -1; return o; };
	/* the ground */
	if (fminf(t.h.y, p0.h.y) < reach + .1f && bodyFloor(mid)) { Ob &o = add(); o.kind = O_FLAT; o.stuff = S_SAND_; o.n = v3(0, 1, 0); o.a = v3(0, .002f, 0); }
	hard = false; placeClamp(A.pos, reach + .75f, &hard);
	if (hard) for (int i = 0; i < ground.blocks; i++) {
		const PlaceBlock &b = ground.block[i]; if (flat(v3(b.x, 0, b.z) - mid) > far + b.r) continue;
		Ob &o = add(); o.kind = O_PILLAR; o.key = 4000 + i; if (passing(s, o.key)) { n--; continue; } o.stuff = b.h < 1.4f ? S_WOOD_ : S_STONE_; o.a = v3(b.x, 0, b.z); o.b = v3(b.x, b.h, b.z); o.r = b.r;
		/* over it: then its top holds the blade */
		const V3 f = rot(p0.q, v3(0, 0, -1)); float u, v; V3 d; apart(p0.h + f * B.s0, p0.h + f * B.s1, o.a, o.b, u, v, d); if (p0.h.y + f.y * (B.s0 + (B.s1 - B.s0) * u) > b.h - .03f) { o.kind = O_TOP; o.a.y = b.h; o.n = v3(0, 1, 0); }
	}
	if (comp && minds[A.id].st == M_SWING) return n;
	for (auto &D : fighters) {
		if (&D == &A || D.state != ALIVE || !hostile(A, D) || D.dodge > 0 || (comp && A.target != D.id)) continue;
		if (V3 d = D.pos - mid; d.x * d.x + d.z * d.z > (far + 1.9f) * (far + 1.9f)) continue;
		if (!comp && guards(D) && minds[D.id].st != M_SWING && !passing(s, 3000 + D.id)) for (int k = 0; k < (D.two ? 2 : 1); k++) {
			const V3 h = k ? D.off.hand : D.hand; const Weapon &V = weapons[k ? D.offW : D.weapon]; const V3 f = rot(k ? D.off.q : D.q, v3(0, 0, -1));
			Ob &o = add(); o.kind = O_BLADE; o.stuff = V.kind == K_BLUNT && V.z0 < .4f ? S_WOOD_ : S_STEEL_; o.who = D.id; o.id = k; o.key = 3000 + D.id; o.a = h + f * .02f; o.b = h + f * V.z1; o.r = .012f;
			/* the better lever and the heavier blade: what is near his point yields easily */
			o.give = 1;
		}
		if (human(D) && D.shield.p.y > 0 && weapons[D.weapon].shield > 0 && !passing(s, 1000 + D.id)) { Ob &o = add(); o.kind = O_DISC; o.stuff = S_WOOD_; o.who = D.id; o.key = 1000 + D.id; o.a = D.shield.p; o.n = rot(D.shield.q, v3(0, 0, -1)); o.r = weapons[D.weapon].shield; }
	}
	for (int i = 0; i < MAXBODY && n < OBS; i++) {
		const Body &b = bodies[i]; if (!b.used || b.owner == A.id || b.owner == OWN_HELD) continue;
		const V3 d = b.pos - mid; const float r = far + len(b.hi); if (dot(d, d) > r * r) continue;
		int key; if (b.owner >= 0) { const Fighter &D = fighters[b.owner]; if (!hostile(A, D) || D.state == DOWN || D.dodge > 0 || (comp && A.target != D.id)) continue; key = 1000 + D.id; }
		else { if (comp || b.fade > 0 || b.gen > 40) continue; key = b.man ? 5000 + b.man : 20000 + i; }
		if (passing(s, key)) continue;
		/* nearer: the line of the blade, before and now */
		const V3 f0 = rot(p0.q, v3(0, 0, -1)), f1 = rot(t.q, v3(0, 0, -1)); auto near = [&](V3 h, V3 f) { const V3 c = b.pos - h; const float u = clampf(dot(c, f), 0, B.s1); const V3 e = c - f * u; return dot(e, e); };
		const float w = len(b.hi) + B.edge + .06f + .5f * len(f1 - f0) * B.s1; if (fminf(near(p0.h, f0), near(t.h, f1)) > w * w) continue;
		Ob &o = add(); o.kind = b.owner >= 0 ? O_BONE : O_LOOSE; o.id = i; o.who = b.owner; o.key = key; o.stuff = b.np ? stuffOf(polys[b.poly[0]].mat) : S_FLESH_; fromBody(o, b, .96f);
		if (b.owner >= 0) { const Fighter &D = fighters[b.owner]; if (b.bone == HELMET) o.stuff = S_STEEL_; else if (b.bone != SHIELD && b.bone < HELMET && slotOf[b.bone] >= 0 && D.armor[b.bone] > 0 && D.kit.armor[slotOf[b.bone]] >= AR_MAIL) o.stuff = S_STEEL_; }
		else if (b.dyn) { /* the arm behind the blade weighs too */ o.give = clampf(b.im * (3.f + 2 * weapons[A.weapon].heft), .02f, 40); if (b.fade > 0) o.give = 0; }
	}
	return n;
}
/* the walls: from the breast over the hand to the point, whatever is met there is a plane that holds the blade on this side */
static int walls(const Fighter &A, const Solid &s, const Pose &p, const Steel &B, Ob *ob, int n, int first) {
	const V3 f = rot(p.q, v3(0, 0, -1)), breast = A.pos + v3(0, 1.2f - A.drop, 0), tip = p.h + f * (B.s1 + SKIN); float t; V3 nn;
	for (int k = 0; k < 3 && n < OBS; k++) {
		if (k == 2 && !s.leans) break;      /* the wall it leaned on a moment ago: straight ahead of the point, an axe has a wide head */
		const V3 a = k == 2 ? tip + s.wall * .4f : k ? p.h : breast, b = k == 2 ? tip - s.wall * (B.edge + .10f) : k ? tip : p.h; if (!placeFace(a, b, t, nn)) continue;
		nn.y = 0; nn = norm(nn); const V3 x = lerp(a, b, t); bool known = false; for (int i = first; i < n; i++) known |= ob[i].kind == O_FLAT && dot(ob[i].n, nn) > .98f && fabsf(dot(x - ob[i].a, nn)) < .06f; if (known) continue;
		Ob &o = ob[n++]; memset(&o, 0, sizeof o); o.kind = O_FLAT; o.stuff = S_STONE_; o.id = o.who = -1; o.a = x; o.n = nn; o.gap = 9;
	}
	return n;
}

/* ------------------------------------------------------------------ out of it again */
/* Moves the pose as little as it can until nothing is in anything: what is far out on the blade turns it, what is near the hand moves the hand */
static bool project(Pose &p, V3 th, Ob *ob, int n, const Steel &B, float dt, float arm) {
	bool any = false;
	for (int it = 0; it < 7; it++) {
		bool moved = false;
		for (int i = 0; i < n; i++) {
			Ob &o = ob[i]; if (it && !o.near) continue; V3 d; float s; const float gap = gapOf(o, p, B, d, s); if (!it) o.near = gap < .30f; const float least = o.kind == O_FLAT ? 0 : fminf(0, o.gap + OUT * dt); if (gap >= least - 1e-4f) continue;
			const V3 l = rot(p.q, v3(0, 0, -s)), c = cross(l, d); const V3 oh = p.h - th; const float out = len(oh); const bool full = out > arm && dot(oh, d) > 0;
			const float wh = full ? .02f : 1, wa = 5, w = wh + wa * dot(c, c), dx = (least - gap) / (w + o.give); if (o.give > 0) { const V3 back = d * (dx * o.give); o.a -= back; o.b -= back; o.pushed += dx * o.give; }
			p.h += d * (dx * wh); V3 a = c * (dx * wa); const float al = len(a); if (al > .30f) a *= .30f / al;
			if (full && dot(c, c) < .02f) a += cross(l, v3(0, 1, 0)) * .06f;      /* straight against a wall and no room for the arm: the point goes up */
			p.q = qnorm(qexp(a) * p.q); o.hit = any = moved = true; o.dir = d; o.s = s;
		}
		if (V3 oh = p.h - th; len(oh) > arm) p.h = th + oh * (arm / len(oh));
		if (!moved) break;
	}
	return any;
}

/* ------------------------------------------------------------------ what a contact does, to be heard, felt and suffered */
static void feel(Fighter &A, Solid &s, const Ob &o, V3 at, float slide, float press, float dt) {
	const bool fresh = !s.was && s.since > .22f, comp = !A.player; if (fresh) s.drone = 0; const Weapon &W = weapons[A.weapon]; const bool metal = W.kind != K_BLUNT || W.dent > 1.3f;
	s.drone = clampf(s.drone + (slide > .3f ? .55f : -.8f) * dt, 0, 1); const float hard = clampf(press * 5, 0, 1), loud = (comp ? .5f : 1) * (1 - .8f * s.drone);
	if (s.sound <= 0 && (fresh || slide > .35f) && o.kind != O_BONE) {      /* on the living: graze() */
		const float v = (fresh ? .10f + .05f * fminf(slide, 4) : .05f + .07f * fminf(slide, 4)) * (.5f + .5f * hard) * loud, tone = .92f + .2f * dice() + .05f * fminf(slide, 4);
		switch (o.stuff) {
		case S_STEEL_: playAt(metal ? S_SCRAPE : S_WOOD, at, v * 1.3f, tone); break;
		case S_WOOD_: playAt(S_WOOD, at, v * .8f, tone * 1.2f); break;
		case S_STONE_: playAt(metal ? S_SCRAPE : S_WOOD, at, v * 1.2f, tone * 1.25f); if (fresh) playAt(S_STONE, at, v * .5f, 1.5f); break;
		case S_SAND_: playAt(fresh ? S_THUD : S_CLOTH, at, v * .7f, fresh ? 1.6f : .8f); if (slide > 1) dust(at, 1, .35f); break;
		default: playAt(S_CLOTH, at, v, tone); break;
		}
		s.sound = fresh ? .42f : clampf(.95f - .08f * slide, .60f, .95f) + .25f * dice();      /* a blade that rubs is heard now and then, not five times a second */
	}
	/* metal on something hard, and quick */
	if (metal && (o.stuff == S_STEEL_ || o.stuff == S_STONE_) && slide > (o.kind == O_BLADE ? .9f : 2.0f) && s.spark <= 0 && press > .01f) { sparks(at, o.kind == O_BLADE ? 2 : 1 + (int)fminf(slide * .4f, 3)); s.spark = .10f + .12f * dice(); }
	if (human(A) && s.still <= 0) {      /* the motor knows only on and off: short pulses, closer together the more it rubs */
		const float k = clampf(slide * .35f, 0, 1) * (.4f + .6f * hard) * (o.stuff == S_SAND_ || o.stuff == S_FLESH_ ? .6f : 1) + (o.kind == O_BLADE ? .35f * hard : 0);
		if (fresh) { inputRumble(A.pad, .03f + .02f * hard); s.still = .10f; } else if (k > .08f) { inputRumble(A.pad, .017f + .012f * k); s.still = lerpf(.24f, .07f, k); }
	}
}
/* a blade leans on somebody who lives */
static void onBody(Fighter &A, Solid &s, Fighter &D, const Ob &o, V3 at, V3 move, float press, const Steel &B, const Pose &p, float dt) {
	const Weapon &W = weapons[A.weapon]; Act &X = acts[D.id]; const float slide = len(move); s.whom = D.id;
	const Mat m = o.stuff == S_STEEL_ ? M_STEEL : o.stuff == S_WOOD_ ? M_WOOD : M_FLESH; const V3 in = o.dir * -1;
	if (slide > .25f || !s.was) graze(A, D, at, slide > .26f ? move : in * .3f, m);
	if (D.fallen > 0 || X.led || D.busy > 0 || D.state != ALIVE) return;
	/* he gives way: a light man more than a heavy one, and nobody for ever. A moment later he has found his feet */
	V3 h = v3(in.x, 0, in.z); const float side = len(h), k = clampf((press - .03f) * 5, 0, 1) * fmaxf(0, 1 - tired[D.id] / 1.1f);
	if (press > .03f) tired[D.id] = fminf(2.2f, tired[D.id] + 2 * dt);
	if (side > .3f && k > 0) {
		h *= 1 / side; const float want = k * (human(D) ? .45f : .85f) * weightOf(D) * (W.twoHanded ? 1.25f : 1) * (.7f + .15f * fminf(W.heft, 4)), has_ = dot(D.push, h); if (has_ < want) D.push += h * ((want - has_) * fminf(1, 9 * dt));
		if (!human(D)) { const V3 l = rot(rotY(-D.c.yaw), h); const float high = clampf((at.y - D.pos.y - .7f) * 1.6f, -.4f, 1), a = 2.6f * k * dt; X.lean = clampf(X.lean + l.z * a * high, -.24f, .24f); X.roll = clampf(X.roll - l.x * a * high, -.24f, .24f); if (o.id >= 0 && bodies[o.id].bone == HEAD) X.look = clampf(X.look + l.x * a * 1.5f, -.5f, .5f); }
	}
	if (!human(D) && tired[D.id] > 1.7f) { /* enough of it: he strikes the blade aside with the arm and is on his way */ letPast(s, o.key, .7f); s.on = true; minds[D.id].cool = fminf(minds[D.id].cool, .25f); tired[D.id] = 1.2f; }
	if (!human(A) || D.safe > 0 || o.id < 0 || !bodies[o.id].used || drill.on || D.mods.flags & MF_BYSTANDER) return;
	const Body &b = bodies[o.id]; const bool bare = o.stuff == S_FLESH_ && b.bone < HELMET && D.armor[b.bone] <= 0; const V3 f = rot(p.q, v3(0, 0, -1)), up = rot(p.q, v3(0, 1, 0));
	/* drawn along bare skin with some weight: a shallow cut. It stings, it never decides a fight */
	if (b.man != cutMan[D.id]) { cutMan[D.id] = b.man; cuts[D.id] = 0; }
	const float along = fabsf(dot(move, f)); if (bare && W.kind != K_BLUNT && o.s > B.z0 && press > .04f && along > .45f && fabsf(dot(up, o.dir)) > .45f) {
		s.draw += along * dt; if (s.draw > .16f) {
			s.draw = 0; bleed(at, in * -1, 3, .9f, .3f); stain(at, .10f); playAt(S_SPLAT, at, .16f, 1.7f); A.stained = fminf(1, A.stained + .05f);
			if (cuts[D.id] < .08f && D.blood > .35f) { cuts[D.id] += .012f; wound(D, .012f, A.id, K_BY_OTHER); }
		}
	} else s.draw = fmaxf(0, s.draw - .1f * dt);
	/* leaned on with the point for a while it goes in */
	const bool point = W.stab >= .7f && W.edge < .05f && !B.chain && o.s > B.s1 - .03f && dot(f, in) > .72f && b.bone != SHIELD && b.bone != HELMET && (bare || W.gaps > .3f) && press > .07f;
	s.lean = point ? s.lean + dt : fmaxf(0, s.lean - 2 * dt);
	if (s.lean > .75f && leanRest[D.id] <= 0) {
		s.lean = 0; leanRest[D.id] = 3; letPast(s, o.key, .9f); A.arc = 0; struck(A, &D, o.id, at + f * .02f, f * 2.4f, 2.4f * 2.6f, 1, m, true, false); A.blocked = true; playAt(S_STAB, at, .7f, .9f);
	}
}
/* two slow blades: they slide along each other, and the better lever moves the other one aside */
static void bind(Fighter &A, Solid &s, Fighter &D, const Ob &o, V3 at, float press, float slide, float dt) {
	const Weapon &W = weapons[A.weapon], &V = weapons[o.id ? D.offW : D.weapon]; s.bound = true; s.whom = D.id;
	if (human(D)) { if (!human(A)) return; }
	Solid &d = all[D.id][o.id]; const V3 h = o.id ? D.off.hand : D.hand, l = at - h; const float ll = fmaxf(dot(l, l), .02f);
	/* near his point he has no strength, near his hilt it is mine that is missing */
	const float far = sqrtf(ll) / V.z1, mine = o.s / fmaxf(W.z1, .1f), force = clampf((.35f + press * 3) * (W.heft + 1.4f) / (V.heft + 1.4f) * (far + .25f) / (mine + .25f) * (W.twoHanded ? 1.25f : 1) / (V.twoHanded ? 1.25f : 1) * (human(D) ? 1 : 1.25f - .5f * (D.type ? D.type->skill : .5f)), .1f, 2.5f);
	const float speed = clampf(o.pushed / fmaxf(dt, .004f), 0, 1.6f * force); const V3 turn = cross(l, o.dir * -1) * (speed * dt / ll);
	d.oa += turn; if (!human(D)) d.slow = .15f; if (float a = len(d.oa); a > .9f) d.oa *= .9f / a; d.on = d.on || len(d.oa) > SNAP_R;
	if (d.on && !d.touch) { d.tq = o.id ? D.off.q : D.q; d.th = h; d.aq = d.tq; d.ah = h; d.oh = v3(0, 0, 0); }
	if (human(D)) { if (d.still <= 0) { inputRumble(D.pad, .02f); d.still = .12f; } return; }
	/* what he does about it: pushes back, slips off, or steps away */
	Mind &m = minds[D.id]; if (press < .02f || m.st == M_WIND || D.target != A.id) return;
	if (bindT[D.id] <= 0) bindAt[D.id] = .45f + .7f * dice(); bindT[D.id] += 2 * dt; if (bindT[D.id] < bindAt[D.id] * 2) return;
	bindT[D.id] = -.8f; const V3 away = norm(v3(D.pos.x - A.pos.x, 0, D.pos.z - A.pos.z)); const float skill = D.type ? D.type->skill : .5f, r = dice();
	if (r < .35f) { /* back at you */ d.oa *= .2f; s.oa += cross(at - A.hand, o.dir) * (.30f * clampf(1.3f / force, .4f, 1.4f)); A.push += away * (-.7f * weightOf(A)); s.on = true; playAt(S_SCRAPE, at, .4f, .8f); sparks(at, 4); inputRumble(human(A) ? A.pad : -1, .07f); jolt(A, .15f); }
	else if (r < .35f + .4f * skill) { /* off it and round */ letPast(s, o.key, .9f); m.cool = fminf(m.cool, .1f); playAt(S_SCRAPE, at, .35f, 1.25f); }
	else { D.push += away * (1.9f * weightOf(D)); m.cool = fmaxf(m.cool, .3f); letPast(s, o.key, .35f); }
	(void)slide;
}
static void onThing(Fighter &A, const Ob &o, V3 at, float dt, float slide) {
	Body &b = bodies[o.id]; if (!b.used || !b.dyn || o.pushed <= 0) return;
	V3 d = o.dir * -1; if (d.y < -.35f && b.pos.y < .35f) return;       /* pressed on the ground */
	const float v = fminf(o.pushed / fmaxf(dt, .004f), 3.2f), has_ = dot(b.v, d); if (v < .05f || has_ >= v) return;
	const V3 dv = d * (v - has_), r = at - b.pos; b.v += dv; b.w += cross(r, dv) * (.6f / (dot(b.hi, b.hi) * .4f + dot(r, r) + .01f)); if (b.asleep && v > .15f) { b.asleep = false; b.still = 0; }
	if (b.man) b.hold = fmaxf(b.hold, .5f); (void)A; (void)slide;
}

/* ------------------------------------------------------------------ one blade */
static void one(Fighter &A, float dt) {
	Solid &s = of(A); const Weapon &W = weapons[A.weapon]; const bool comp = !A.player && !human(A);
	for (float *t : {&s.sound, &s.spark, &s.still, &s.slow}) if (*t > 0) *t -= dt;
	for (auto &p : s.past) if (p.t > 0) p.t -= dt;
	for (float &l : s.lay) if (l > 0) l -= dt;
	s.was = s.touch; s.since = s.touch ? 0 : s.since + dt; s.touch = s.bound = s.flat = false; s.tame = 1; s.press = 0; s.whom = -1;
	if (A.state != ALIVE || A.fallen > 0 || A.rising > 0 || A.busy > 0 || A.begging > 0 || !A.armed || A.weapon == W_FIST || A.weapon == W_BOW || boxes(A) || (game.state == R_READY)) { s.on = false; s.oh = s.oa = v3(0, 0, 0); s.over = 0; s.bite.t = 0; return; }
	const Steel B = {W.z1 < .3f ? 0 : .07f, W.flags & WF_CHAIN && !A.offhand ? CHAIN_AT : W.z1, W.z0, W.flags & WF_CHAIN ? 0 : W.edge, (W.flags & WF_CHAIN) != 0};
	const Pose p0 = {A.pHand, A.pQ}, t1 = {A.hand, A.q};                 /* where the blade was, where the hand wants it */
	if (!s.on) { s.oh = s.oa = v3(0, 0, 0); s.th = p0.h; s.tq = p0.q; }
	const Pose t0 = {s.th, s.tq};
	static Ob ob[OBS]; bool hard; int n = gather(A, s, p0, t1, B, ob, hard);
	if (!n && !hard && !s.on && s.bite.t <= 0) return;
	/* how quickly the hand moves: from a certain speed on it is a blow, and that is not for here */
	V3 carry = A.vel + A.push; { const float l = len(carry); carry = l > 2.2f ? carry * (1 - 2.2f / l) : v3(0, 0, 0); }
	const V3 f0 = rot(t0.q, v3(0, 0, -1)), f1 = rot(t1.q, v3(0, 0, -1)); auto speedAt = [&](float z) { return ((t1.h + f1 * z) - (t0.h + f0 * z)) * (1 / dt) - carry; };
	const bool strikes = A.stuck <= 0 && !A.blocked && A.dull <= 0 && A.bounce <= 0; const V3 vt = speedAt(B.s1); const float quick = len(vt), th = dot(vt, f1);
	bool swings = strikes && !(A.offhand && human(A) && pads[A.pad].nunchuk && minds[A.id].off <= 0 && !leftPad(A)); const bool thrust = swings && A.jab && th > 1.1f;
	/* near misses of the last pose: which side of everything is ours */
	int first = n; for (int i = 0; i < n; i++) {
		Ob &o = ob[i]; if (o.kind == O_FLAT) { o.gap = 9; continue; }
		if (o.kind == O_DISC) { o.was = o.n * (dot(p0.h - o.a, o.n) >= 0 ? 1.f : -1.f); } else if (o.kind != O_TOP) { const V3 f = rot(p0.q, v3(0, 0, -1)); float u, v; V3 d; const float l = apart(p0.h + f * B.s0, p0.h + f * B.s1, o.a, o.b, u, v, d); o.was = l > .004f ? d * (1 / l) : norm(p0.h - o.a); }
		V3 d; float z; o.gap = gapOf(o, p0, B, d, z); const V3 v = speedAt(z); const float sp = len(v - f1 * dot(v, f1));
		/* blows go where they always went */
		const bool past = o.kind == O_PILLAR ? strikes && -dot(vt, d) > STONE : o.kind == O_TOP ? strikes && quick > 4.5f : o.kind == O_BLADE ? strikes && sp > STEEL : swings && (sp > STRIKES || thrust || (human(A) && quick > 4 && sp > STRIKES * .6f));
		if (past) { ob[i--] = ob[--n]; }
	}
	first = n; const bool fly = strikes && quick > STONE;      /* through the outer third of a wall, as ever */
	/* the offset runs out. Not faster than a hand could: it is to be seen */
	V3 oh = s.oh, oa = s.oa; const bool behind = s.on;
	if (behind) { const float k = 1 - expf(-dt / (s.slow > 0 ? .20f : s.since < .034f ? HELD : CATCH)), way = len(oh) + len(oa) * B.s1, most = 11 * dt, u = way * k > most ? most / way : fmaxf(k, fminf(1, .25f * dt / fmaxf(way, 1e-4f))); oh *= 1 - u; oa *= 1 - u; if (len(oa) < SNAP_R && len(oh) < SNAP_H) oh = oa = v3(0, 0, 0); }
	/* a pillar between the blade and where it should be: the arm is drawn back until the point is past it. Over a barrel it is lifted */
	const bool folds = s.over > LET_GO; if (folds && s.low) { oh.y += 1.5f * dt; oa += cross(rot(p0.q, v3(0, 0, -1)), UP) * (4 * dt); } else if (folds) oh -= rot(p0.q, v3(0, 0, -1)) * (3.5f * dt);
	const float arm = folds ? FOLD : ARM; bool any = false; const int steps = comp ? 1 : clampf(ceilf(quick * dt / .10f), 1, 4); Pose p = t1;
	for (int k = 1; k <= steps; k++) {
		const float u = k / (float)steps; const Pose t = k == steps ? t1 : Pose{lerp(t0.h, t1.h, u), nlerp(t0.q, t1.q, u)}; p = oh.x || oh.y || oh.z || oa.x || oa.y || oa.z ? shifted(t, oh, oa) : t; bool hit = false;
		if (hard) n = walls(A, s, p, B, ob, n, first);
		if (hard && fly) for (int i = first; i < n; i++) if (-dot(vt, ob[i].n) > STONE) ob[i--] = ob[--n];
		if (n) hit = project(p, t.h, ob, n, B, dt / steps, arm);
		if (hit && hard && k == steps) { const int m = walls(A, s, p, B, ob, n, first); if (m > n && !fly) { n = m; project(p, t.h, ob, n, B, dt / steps, arm); } }
		if (hit) { any = true; oh = p.h - t.h; oa = qlog(p.q * conj(t.q)); }
		if (k < steps) for (int i = 0; i < n; i++) { Ob &o = ob[i]; if (o.kind == O_FLAT || o.kind == O_DISC || o.kind == O_TOP) continue; V3 d; float z; o.gap = gapOf(o, p, B, d, z); o.was = d; }
	}
	/* from one thing to the next it glides and does not jump, unless the hand does */
	s.shiver = fmaxf(0, s.shiver - 2 * dt); if (!any) s.went = v3(0, 0, 0);
	if (any && behind) {
		const V3 l = f1 * B.s1, d = (oh + cross(oa, l)) - (s.oh + cross(s.oa, l)); const float way = len(d);
		/* between two things that push against each other, or when it would go back and forth, only little at a time */
		bool wedge = false; for (int i = 0; i < n && !wedge; i++) for (int k = 0; k < i; k++) if (ob[i].hit && ob[k].hit && dot(ob[i].dir, ob[k].dir) < -.2f) { wedge = true; break; }
		const float most = fmaxf((wedge ? .5f : 1.6f) * quick, wedge ? .8f : 3.5f) * dt + 1.4f * (s.turned * B.s1 + len(A.vel) * dt); float u = way > most ? most / way : 1; if (dot(d, s.went) < 0) { u *= .3f; s.shiver = fminf(1.5f, s.shiver + .4f); } u /= 1 + 3 * s.shiver; s.went = d;
		if (u < 1) { oh = lerp(s.oh, oh, u); oa = lerp(s.oa, oa, u); p = shifted(t1, oh, oa); }
	}
	/* wood holds an edge for a moment, until it is drawn back */
	if (Bite &b = s.bite; b.t > 0) {
		b.t -= dt; const bool body = b.body >= 0; if (body && (!bodies[b.body].used || bodies[b.body].serial != b.serial)) b.t = 0;
		const V3 x = body && b.t > 0 ? toWorld(bodies[b.body], b.at) : b.at, w = t1.h + f1 * b.s, d = w - x; const float back = -dot(d, b.dir);
		if (back > .06f || len(d) > .5f || b.t <= 0) { b.t = 0; if (back > .02f) { playAt(S_STICK, x, .25f, 1.5f); inputRumble(human(A) ? A.pad : -1, .04f); } }
		else { Pose q = {t1.h + (p0.h - t0.h), qnorm(p0.q * conj(t0.q) * t1.q)}; for (int i = 0; i < 4; i++) { const V3 l = rot(q.q, v3(0, 0, -b.s)), e = x - (q.h + l); q.h += e * .3f; q.q = qnorm(qexp(cross(l, e) * (.7f / fmaxf(dot(l, l), .05f))) * q.q); }
			if (V3 o_ = q.h - t1.h; len(o_) > ARM) q.h = t1.h + o_ * (ARM / len(o_)); p = q; any = true; oh = p.h - t1.h; oa = qlog(p.q * conj(t1.q)); if (body && bodies[b.body].owner >= 0) fighters[bodies[b.body].owner].push += (d - UP * d.y) * (1.5f * dt); }
	}
	if (len(oh) < SNAP_H * .25f && len(oa) < SNAP_R * .25f) oh = oa = v3(0, 0, 0);
	const bool off = oh.x || oh.y || oh.z || oa.x || oa.y || oa.z; s.oh = oh; s.oa = oa;
	if (off || behind) { /* only what the hand does itself may hurt */
		const V3 a1 = off ? p.h + rot(p.q, v3(0, 0, -B.s1)) : t1.h + f1 * B.s1, a0 = p0.h + rot(p0.q, v3(0, 0, -B.s1)); const float real = len(a1 - a0), own = len((t1.h + f1 * B.s1) - (t0.h + f0 * B.s1)); s.tame = real > own ? clampf(own / fmaxf(real, 1e-4f), 0, 1) : 1;
	}
	s.turned = 0; s.on = off; s.th = t1.h; s.tq = t1.q; if (off) { A.hand = p.h; A.q = p.q; s.ah = p.h; s.aq = p.q; } else p = t1;
	/* what it touches */
	const bool long_ = len(oh + cross(oa, f1 * B.s1)) > .5f; s.leans = false; if (any) s.low = false; bool far = false; const Ob *worst = NULL; const V3 fp = rot(p.q, v3(0, 0, -1)), fw = rot(p0.q, v3(0, 0, -1));
	for (int i = 0; i < n && any; i++) {
		Ob &o = ob[i]; if (!o.hit) continue;
		const V3 at = p.h + fp * o.s, wants = t1.h + f1 * o.s; const float press = fmaxf(0, dot(at - wants, o.dir)); V3 v = (at - (p0.h + fw * o.s)) * (1 / dt); if (o.who >= 0) v -= fighters[o.who].vel; v -= o.dir * dot(v, o.dir); const float l = len(v); if (l > 6) v *= 6 / l; const float slide = fminf(l, 6);
		if (o.kind == O_FLAT && o.n.y < .5f) { s.leans = true; s.wall = o.n; }
		s.touch = true; if (!worst || press > s.press) { worst = &o; s.press = press; s.flat = o.kind == O_FLAT || o.kind == O_TOP; }
		if (o.kind != O_FLAT && o.kind != O_TOP && (press > .20f || long_)) { far = true; if (o.kind == O_PILLAR && o.b.y < 1.4f) s.low = true; if (s.over > LET_GO + (o.kind == O_PILLAR ? o.b.y < 1.4f ? .45f : .22f : 0)) { letPast(s, o.key); s.over = LET_GO * .8f; } }
		if (comp) { if (o.kind == O_BONE && fighters[o.who].player) graze(A, fighters[o.who], at, v, M_FLESH); continue; }
		if (o.kind == O_BONE && o.who >= 0) s.lay[o.who] = .12f;
		if (o.kind == O_BONE || (o.kind == O_DISC && o.who >= 0)) onBody(A, s, fighters[o.who], o, at, v, press, B, p, dt); else if (o.kind == O_BLADE) bind(A, s, fighters[o.who], o, at, press, slide, dt); else if (o.kind == O_LOOSE) onThing(A, o, at, dt, slide);
		if (worst == &o) { const float drone = slide; feel(A, s, o, at, drone, press, dt); }
	}
	s.over = far ? s.over + dt : fmaxf(0, s.over - 2 * dt);
	/* pushing is no swing: the way counts from where the blade came free. Shaking against somebody still is one, and tires like one */
	if (s.touch && worst && worst->stuff != S_SAND_ && s.press > .03f && quick < 3) A.arc = fminf(A.arc, .12f);
}
/* the ball of a flail, when it is slow: walls and pillars. Quick ones are for clash.cpp */
static void ball(Fighter &A) {
	if (!(weapons[A.weapon].flags & WF_CHAIN) || A.offhand || len(A.ballV) > 6) return;
	const V3 c = A.pos + v3(0, 1.1f, 0); float t; V3 n; if (!placeHit(c, A.ball + norm(A.ball - c) * BALL, t, n) || n.y > .5f) return;
	const float in = dot(A.ballV, n); if (in < 0) A.ballV -= n * (in * 1.35f);
	const V3 x = lerp(c, A.ball + norm(A.ball - c) * BALL, t); const float d = dot(A.ball - x, n); if (d < BALL) A.ball += n * fminf(BALL - d, .08f);
}
void solidBite(Fighter &A, int body, V3 at, V3 dir, float hold) {
	if (!solidOn || !A.player || body < 0) return; Solid &s = of(A); const Weapon &W = weapons[A.weapon]; if (W.kind != K_EDGE || W.flags & WF_CHAIN) return;
	const Body &b = bodies[body]; s.bite = {(hold > 0 ? hold : .16f) + .03f * W.heft, body, b.serial, toLocal(b, at), norm(dir), clampf(dot(at - A.hand, rot(A.q, v3(0, 0, -1))), .1f, W.z1)}; if (hold <= 0) playAt(S_STICK, at, .5f, .9f);
}
void solidBite(Fighter &A, V3 at, V3 dir) {
	if (!solidOn || !A.player) return; Solid &s = of(A); const Weapon &W = weapons[A.weapon]; if (W.kind != K_EDGE || W.flags & WF_CHAIN) return;
	s.bite = {.16f + .03f * W.heft, -1, 0, at, norm(dir), clampf(dot(at - A.hand, rot(A.q, v3(0, 0, -1))), .1f, W.z1)}; playAt(S_STICK, at, .5f, .9f);
}
void solidStep(float dt, float wdt) {
	if (!solidOn) return;
#ifdef LL_PROF
	static u32 sum, most, frames; const u64 t0 = gettime();
#endif
	for (int i = 0; i < MAXF; i++) { tired[i] = fmaxf(0, tired[i] - dt); if (bindT[i] > 0) bindT[i] = fmaxf(0, bindT[i] - dt); else bindT[i] = fminf(0, bindT[i] + dt); leanRest[i] = fmaxf(0, leanRest[i] - dt); }
	for (auto &A : fighters) {
		if (A.state == DOWN) { for (auto &s : all[A.id]) s = Solid(); continue; }
		const float t = human(A) || A.player ? dt : fmaxf(wdt * furyPace(A), .0002f); if (t < .002f) continue;
		one(A, t); ball(A); if (A.two && A.state == ALIVE) { swapOff(A); one(A, t); swapOff(A); } else all[A.id][1] = Solid();
	}
#ifdef LL_PROF
	const u32 us = ticks_to_microsecs(gettime() - t0); sum += us; if (us > most) most = us; if (++frames == 300) { SYS_Report("LL solid us avg %u worst %u\n", sum / 300, most); sum = most = frames = 0; }
#endif
}

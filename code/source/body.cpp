#include "people.h"
#include "prof.h"
#include <string.h>
Poly polys[MAXPOLY];
Body bodies[MAXBODY];
Joint joints[MAXJOINT];
__attribute__((weak)) void meshBodyCut(int, int, V3, V3) {}
__attribute__((weak)) void meshBodyFree(int) {}

int polyNew(Mat m) {
	static int from;             /* most of the first ones are taken: go on where the last one was found */
	for (int k = 0; k < MAXPOLY; k++) {
		int i = (from + k) % MAXPOLY; Poly &p = polys[i];
		if (!p.used) { p.used = 1; p.nf = 0; p.mat = m; p.piece = 0; p.rad = 0; from = i + 1; return i; }
	}
	return -1;
}
int polyFree() { int n = 0; for (auto &p : polys) n += !p.used; return n; }
static void faceNormal(Face &f) {
	V3 n = {0, 0, 0};
	for (int i = 1; i + 1 < f.n; i++) n += cross(f.v[i] - f.v[0], f.v[i + 1] - f.v[0]);
	f.nrm = norm(n);
}
int polyPrism(Mat m, int n, V3 b, float rx0, float rz0, V3 t, float rx1, float rz1, Col side, Col ends, float tw) {
	int id = polyNew(m);
	if (id < 0) return -1;
	Poly &p = polys[id];
	V3 lo[10], hi[10];
	for (int i = 0; i < n; i++) {
		float a = (i + .5f) * 2 * M_PI / n + tw;
		lo[i] = b + v3(sinf(a) * rx0, 0, cosf(a) * rz0);
		hi[i] = t + v3(sinf(a) * rx1, 0, cosf(a) * rz1);
	}
	for (int i = 0; i < n; i++) {
		int j = (i + 1) % n;
		Face &f = p.f[p.nf++];
		f.n = 4; f.cap = 0; f.col = side;
		f.v[0] = lo[i]; f.v[1] = lo[j]; f.v[2] = hi[j]; f.v[3] = hi[i];
		faceNormal(f);
	}
	Face &fb = p.f[p.nf++], &ft = p.f[p.nf++];
	fb.n = ft.n = n; fb.cap = ft.cap = 0; fb.col = ft.col = ends;
	for (int i = 0; i < n; i++) { ft.v[i] = hi[i]; fb.v[i] = lo[n - 1 - i]; }
	faceNormal(fb); faceNormal(ft);
	return id;
}

/* the loose piece that is missed least: the oldest, but nothing that was just cut off, picked up or thrown */
static int oldest(bool any) {
	int best = -1; float a = -1;
	for (int i = 0; i < MAXBODY; i++) {
		const Body &b = bodies[i];
		if (b.used && b.owner == OWN_LOOSE && (any || b.hold <= 0) && b.age + b.fade * 100 > a) { a = b.age + b.fade * 100; best = i; }
	}
	return best;
}
int bodyNew() {
	int best = -1;
	for (int i = 0; i < MAXBODY; i++) if (!bodies[i].used) { best = i; break; }
	if (best < 0) {
		best = oldest(false); if (best < 0) best = oldest(true);
		if (best < 0) return -1;
		bodyFree(best);
	}
	Body &b = bodies[best];
	memset((void *)&b, 0, sizeof b);
	static u16 count; b.serial = ++count;
	b.used = true; b.q = QID; b.owner = OWN_LOOSE; b.was = b.item = -1; b.man = 0; b.im = 1; b.ii = v3(1, 1, 1); b.tough = 8;
	for (auto &m : b.mesh) m = -1;
	return best;
}
void bodyFree(int b) {
	meshBodyFree(b);
	for (int i = 0; i < bodies[b].np; i++) polys[bodies[b].poly[i]].used = 0;
	bodies[b].used = false; bodies[b].np = 0;
	for (auto &j : joints) if (j.used && (j.a == b || j.b == b)) j.used = false;
}
void bodyRoom(int nb, int np) {
	int b = 0; for (auto &o : bodies) b += !o.used;
	int p = polyFree();
	while (b < nb || p < np) {
		int o = oldest(false); if (o < 0) o = oldest(true);
		if (o < 0) return;
		p += bodies[o].np; b++; bodyFree(o);
	}
}
int bodyMost = 64;
void bodyTidy(float dt) {
	int nb = 0, np = 0, going = 0, lie = 0;
	for (auto &b : bodies) if (b.used) { nb++; lie += b.owner == OWN_LOOSE && b.fade <= 0; np += b.np; if (b.hold > 0) b.hold -= dt; if (b.fade > 0) going += b.np; }
	/* room for two more fighters and the pieces of a few cuts */
	if (lie > bodyMost) { int o = -1; for (int i = 0; i < MAXBODY; i++) if (const Body &b = bodies[i]; b.used && b.owner == OWN_LOOSE && b.fade <= 0 && b.hold <= 0 && (o < 0 || b.age > bodies[o].age)) o = i; if (o >= 0) bodies[o].fade = .01f; }
	if (nb > MAXBODY - 40 || np - going > MAXPOLY - 170) { int o = oldest(false); if (o >= 0 && bodies[o].fade <= 0) bodies[o].fade = .01f; }
	for (int i = 0; i < MAXBODY; i++) {
		Body &b = bodies[i]; if (!b.used || b.fade <= 0) continue;
		if (b.owner != OWN_LOOSE) { b.fade = 0; continue; }
		b.fade += dt; b.dyn = false; b.pos.y -= dt * .25f;
		if (b.fade >= 1) bodyFree(i);
	}
}
static void bounds(Body &b) {
	b.lo = v3(9, 9, 9); b.hi = v3(-9, -9, -9);
	bool solid = false; for (int i = 0; i < b.np; i++) solid |= polys[b.poly[i]].used == 1;
	for (int i = 0; i < b.np; i++) {
		Poly &p = polys[b.poly[i]];
		if (solid && p.used == 2) continue;
		for (int f = 0; f < p.nf; f++) for (int k = 0; k < p.f[f].n; k++) {
			V3 v = p.f[f].v[k];
			b.lo = v3(fminf(b.lo.x, v.x), fminf(b.lo.y, v.y), fminf(b.lo.z, v.z));
			b.hi = v3(fmaxf(b.hi.x, v.x), fmaxf(b.hi.y, v.y), fmaxf(b.hi.z, v.z));
		}
	}
}
static void ball(Poly &p) {
	V3 lo = v3(9, 9, 9), hi = v3(-9, -9, -9); float r = 0;
	for (int f = 0; f < p.nf; f++) for (int k = 0; k < p.f[f].n; k++) {
		V3 v = p.f[f].v[k];
		lo = v3(fminf(lo.x, v.x), fminf(lo.y, v.y), fminf(lo.z, v.z)); hi = v3(fmaxf(hi.x, v.x), fmaxf(hi.y, v.y), fmaxf(hi.z, v.z));
	}
	p.mid = (lo + hi) * .5f;
	for (int f = 0; f < p.nf; f++) for (int k = 0; k < p.f[f].n; k++) { V3 d = p.f[f].v[k] - p.mid; r = fmaxf(r, dot(d, d)); }
	p.rad = sqrtf(r) + .005f;
}
void bodyFinish(int id, float density) {
	Body &b = bodies[id];
	bounds(b);
	V3 c = (b.lo + b.hi) * .5f;
	for (int i = 0; i < b.np; i++) {
		Poly &p = polys[b.poly[i]];
		for (int f = 0; f < p.nf; f++) for (int k = 0; k < p.f[f].n; k++) p.f[f].v[k] -= c;
		ball(p);
	}
	for (auto &j : joints) if (j.used) { if (j.a == id) j.la -= c; if (j.b == id) j.lb -= c; }
	b.bp -= c; b.lo -= c; b.hi -= c; b.org += c;
	b.pos += rot(b.q, c);
	V3 s = b.hi - b.lo;
	s = v3(fmaxf(s.x, .06f), fmaxf(s.y, .06f), fmaxf(s.z, .06f));
	float m = fmaxf(s.x * s.y * s.z * density * .7f, .3f);
	b.im = 1 / m;
	/* a little extra inertia keeps thin pieces stable */
	float k = 12 / (m * 1.6f);
	b.ii = v3(k / (s.y * s.y + s.z * s.z), k / (s.x * s.x + s.z * s.z), k / (s.x * s.x + s.y * s.y));
}
int jointNew(int a, int b, V3 w) {
	for (int i = 0; i < MAXJOINT; i++) if (!joints[i].used) {
		joints[i] = {true, (s16)a, (s16)b, toLocal(bodies[a], w), toLocal(bodies[b], w)};
		return i;
	}
	return -1;
}

/* splits src; returns the positive side as a new solid and shrinks src to the negative side */
static int polyCut(int src, V3 pt, V3 n, bool &allPos) {
	Poly &s = polys[src];
	int pos = 0, neg = 0;
	for (int f = 0; f < s.nf; f++) for (int k = 0; k < s.f[f].n; k++) {
		float d = dot(s.f[f].v[k] - pt, n);
		if (d > .002f) pos++; else if (d < -.002f) neg++;
	}
	allPos = false;
	if (!pos) return -1;
	if (!neg) { allPos = true; return -1; }
	int o = polyNew(s.mat);
	if (o < 0) return -1;
	Poly &p = polys[o]; p.used = s.used; p.piece = s.piece;
	static Poly tmp;
	tmp = s; s.nf = 0;
	V3 ring[48]; int nr = 0;
	for (int f = 0; f < tmp.nf; f++) {
		Face &src2 = tmp.f[f], A = src2, B = src2;
		A.n = B.n = 0;
		for (int k = 0; k < src2.n; k++) {
			V3 u = src2.v[k], v = src2.v[(k + 1) % src2.n];
			float du = dot(u - pt, n), dv = dot(v - pt, n);
			if (du >= 0 && A.n < FACE_V) A.v[A.n++] = u;
			if (du <= 0 && B.n < FACE_V) B.v[B.n++] = u;
			if ((du > 0 && dv < 0) || (du < 0 && dv > 0)) {
				V3 x = lerp(u, v, du / (du - dv));
				if (A.n < FACE_V) A.v[A.n++] = x;
				if (B.n < FACE_V) B.v[B.n++] = x;
				if (nr < 48) ring[nr++] = x;
			}
		}
		if (A.n >= 3 && p.nf < POLY_F - 1) p.f[p.nf++] = A;
		if (B.n >= 3 && s.nf < POLY_F - 1) s.f[s.nf++] = B;
	}
	/* close both sides with the cut surface */
	V3 c = {0, 0, 0};
	for (int i = 0; i < nr; i++) c += ring[i];
	if (nr >= 3) {
		c *= 1.f / nr;
		V3 ux = norm(cross(n, fabsf(n.y) < .8f ? v3(0, 1, 0) : v3(1, 0, 0))), uy = cross(n, ux);
		float an[48];
		for (int i = 0; i < nr; i++) an[i] = atan2f(dot(ring[i] - c, uy), dot(ring[i] - c, ux));
		for (int i = 1; i < nr; i++) for (int j = i; j && an[j] < an[j - 1]; j--) {
			float t = an[j]; an[j] = an[j - 1]; an[j - 1] = t;
			V3 r = ring[j]; ring[j] = ring[j - 1]; ring[j - 1] = r;
		}
		Face F; F.n = 0; F.cap = 1;
		F.col = s.mat == M_FLESH ? Col{190, 24, 28, 255} : s.mat == M_WOOD ? Col{214, 170, 110, 255} : s.mat == M_BONE ? Col{232, 220, 190, 255} : Col{120, 124, 134, 255};
		for (int i = 0; i < nr && F.n < FACE_V; i++)
			if (!F.n || len(ring[i] - F.v[F.n - 1]) > .004f) F.v[F.n++] = ring[i];
		if (F.n >= 3) {
			F.nrm = n; s.f[s.nf++] = F;
			Face G = F; G.nrm = -n;
			for (int i = 0; i < F.n; i++) G.v[i] = F.v[F.n - 1 - i];
			p.f[p.nf++] = G;
		}
	}
	return o;
}

int bodyCut(int id, V3 pt, V3 n, V3 keep) {
	if (dot(keep - pt, n) > 0) n = -n;       /* the kept side is the negative one */
	Body &b = bodies[id];
	s16 kept[BODY_P], gone[BODY_P]; int nk = 0, ng = 0;
	for (int i = 0; i < b.np; i++) {
		bool all;
		int o = polyCut(b.poly[i], pt, n, all);
		if (all) { gone[ng++] = b.poly[i]; continue; }
		kept[nk++] = b.poly[i];
		if (o >= 0 && ng < BODY_P) gone[ng++] = o;
	}
	if (!ng || !nk) return -1;
	/* bodyNew may take a loose piece away, but not this one */
	b.age = 0; s8 own = b.owner; b.owner = OWN_HELD;
	int o = bodyNew(); b.owner = own;
	if (o < 0) { for (int i = 0; i < ng; i++) { bool mine = false; for (int k = 0; k < b.np; k++) mine |= b.poly[k] == gone[i]; if (!mine) polys[gone[i]].used = 0; } return -1; }
	Body &c = bodies[o];
	c.dyn = true; c.bone = b.bone; c.was = b.was; c.man = b.man; c.hold = b.hold; c.paint = b.paint; c.juice = b.juice; c.thing = b.thing; c.hidden = b.hidden; c.pos = b.pos; c.q = b.q; c.v = b.v; c.w = b.w;
	c.org = b.org; c.tough = b.tough * 1.1f; c.gen = b.gen + 1; c.np = ng; c.from = b.serial;
	for (int i = 0; i < ng; i++) c.poly[i] = gone[i];
	b.np = nk; b.gen++;
	for (int i = 0; i < nk; i++) b.poly[i] = kept[i];
	for (auto &j : joints) if (j.used) {
		if (j.a == id && dot(j.la - pt, n) > 0) j.a = o;
		if (j.b == id && dot(j.lb - pt, n) > 0) j.b = o;
	}
	c.bp = pt; c.bn = -n; c.bleed = 1.6f;
	b.bp = pt; b.bn = n; b.bleed = 2.6f;
	meshBodyCut(id, o, pt, n);
	bodyFinish(id, 900); bodyFinish(o, 900);
	b.asleep = c.asleep = false;
	return o;
}

bool bodySegment(const Body &b, V3 p0, V3 p1, float &o0, float &o1, Mat &mat) {
	/* most bodies are nowhere near the blade: first a ball around the box, without turning anything */
	V3 D = p1 - p0, M = b.pos - p0; float r2 = dot(b.hi, b.hi) * 1.25f + .002f, m2 = dot(M, M), md = dot(M, D), dd = dot(D, D);
	if (md <= 0 ? m2 > r2 : md >= dd ? m2 - 2 * md + dd > r2 : (m2 - r2) * dd > md * md) return false;
	V3 a = toLocal(b, p0), d = toLocal(b, p1) - a;
	bool hit = false; o0 = 1; o1 = 0;
	/* quick box test */
	for (int k = 0; k < 3; k++) {
		float s = (&a.x)[k], e = s + (&d.x)[k], lo = (&b.lo.x)[k] - .01f, hi = (&b.hi.x)[k] + .01f;
		if ((s < lo && e < lo) || (s > hi && e > hi)) return false;
	}
	for (int i = 0; i < b.np; i++) {
		const Poly &p = polys[b.poly[i]];
		if (p.used == 2) continue;
		float t0 = 0, t1 = 1;
		for (int f = 0; f < p.nf && t0 < t1; f++) {
			float dn = dot(d, p.f[f].nrm), h = dot(p.f[f].v[0] - a, p.f[f].nrm);
			if (fabsf(dn) < 1e-6f) { if (h < 0) t1 = -1; }
			else { float t = h / dn; if (dn > 0) t1 = fminf(t1, t); else t0 = fmaxf(t0, t); }
		}
		if (t0 < t1) { if (!hit || t0 < o0) mat = p.mat; o0 = fminf(o0, t0); o1 = fmaxf(o1, t1); hit = true; }
	}
	return hit;
}

/* ---- rigid body physics: ground contacts and ball joints ----
 * Angles stay the same during one step, so all that follows from them is worked out once and not in every round. */
static M3 turnOf[MAXBODY], inertia[MAXBODY];   /* the angle, and how easily a push turns the body, both in the world */
static void prepare(int i) {
	const Body &b = bodies[i]; M3 m = turnOf[i] = mat3(b.q); V3 x = m.x * b.ii.x, y = m.y * b.ii.y, z = m.z * b.ii.z;
	inertia[i] = {x * m.x.x + y * m.y.x + z * m.z.x, x * m.x.y + y * m.y.y + z * m.z.y, x * m.x.z + y * m.y.z + z * m.z.z};
}
struct Contact { Body *b; const M3 *i; V3 r, turn; float k, bias, acc; };
struct Hinge { Joint *j; Body *a, *b; bool ma, mb; V3 ra, rb, push, wa[3], wb[3], col[3], over; float k[3], least; };
static void setUp(Hinge &h, float dt) {
	Body &a = *h.a, &b = *h.b; const M3 &A = turnOf[h.j->a], &B = turnOf[h.j->b];
	h.ma = a.dyn && !a.asleep; h.mb = b.dyn && !b.asleep;
	h.ra = A * h.j->la; h.rb = B * h.j->lb;
	/* Pulls the ends together again. Not faster in slow motion, and never like a catapult: arms are placed by hand
	 * while their owner lives, and there can be a gap at the shoulder when they come loose. */
	h.push = ((b.pos + h.rb) - (a.pos + h.ra)) * (.2f / fmaxf(dt, .008f)); float l = len(h.push); if (l > 4) h.push *= 4 / l;
	for (int k = 0; k < 3; k++) {
		V3 n = {k == 0 ? 1.f : 0.f, k == 1 ? 1.f : 0.f, k == 2 ? 1.f : 0.f}, ca = cross(h.ra, n), cb = cross(h.rb, n);
		h.wa[k] = inertia[h.j->a] * ca; h.wb[k] = inertia[h.j->b] * cb; h.k[k] = 0; h.col[k] = v3(0, 0, 0);
		if (a.dyn) h.k[k] += a.im + dot(ca, h.wa[k]);
		if (b.dyn) h.k[k] += b.im + dot(cb, h.wb[k]);
		if (h.ma) h.col[k] += n * a.im + cross(h.wa[k], h.ra);
		if (h.mb) h.col[k] += n * b.im + cross(h.wb[k], h.rb);
		h.k[k] = h.k[k] > 0 ? .8f / h.k[k] : 0;
	}
}
/* which way a joint of a whole limb bends about its own x: 1 knee, -1 elbow, 0 any way */
static int bendOf(const Body &a, const Body &b) {
	if (a.gen || b.gen) return 0;
	return (b.bone == SHIN_L && a.bone == THIGH_L) || (b.bone == SHIN_R && a.bone == THIGH_R) ? 1 : (b.bone == FARM_L && a.bone == UARM_L) || (b.bone == FARM_R && a.bone == UARM_R) ? -1 : 0;
}
static bool resting(const Body &b) { return !b.dyn || b.asleep; }
/* Dead men lie on each other and not in each other: chests, hips and heads of different men are balls to one another. under: what somebody sleeps on; if that goes away, he wakes */
struct Pair { Body *a, *b; V3 n; float bias, k, acc; };
static struct { s16 on; u16 serial; } under[MAXBODY];
static bool lump(const Body &b) { return b.used && b.dyn && b.owner == OWN_LOOSE && !b.gen && !b.hidden && b.fade <= 0 && (b.bone == HEAD || b.bone == CHEST || b.bone == PELVIS); }
static float girth(const Body &b) { const V3 d = b.hi - b.lo; return fminf(.17f, .42f * fminf(d.x, fminf(d.y, d.z))); }
static int pairs(Pair *ps, int most) {
	int n = 0; static u8 l[MAXBODY]; int nl = 0; for (int i = 0; i < MAXBODY; i++) if (lump(bodies[i])) l[nl++] = i;
	for (int x = 0; x < nl; x++) {
		const int i = l[x]; Body &a = bodies[i];
		if (a.asleep) { if (under[i].on < 0) continue; const Body &u = bodies[under[i].on]; if (!lump(u) || u.serial != under[i].serial || len(u.pos - a.pos) > .6f) { a.asleep = false; a.still = 0; under[i].on = -1; } else continue; }
		under[i].on = -1;
		for (int y = 0; y < nl && n < most; y++) {
			Body &b = bodies[l[y]]; if (x == y || (!b.asleep && y < x) || a.man == b.man) continue;
			const V3 d = a.pos - b.pos; const float r = girth(a) + girth(b), s = dot(d, d); if (s > r * r || s < 1e-6f) continue;
			const float g = sqrtf(s); Pair &p = ps[n++]; p = {&a, &b, d * (1 / g), clampf((r - g - .015f) * 6, 0, 1.2f), a.im + (b.asleep ? 0 : b.im), 0};
			if (d.y > .05f) under[i] = {(s16)l[y], b.serial}; else if (!b.asleep && d.y < -.05f) under[l[y]] = {(s16)i, a.serial};
		}
	}
	return n;
}

void physicsStep(float dt) {
	int before = profMark(P_PHYSICS);
	static Contact cs[MAXBODY * 8]; int nc = 0;
	static Hinge hs[MAXJOINT]; int nh = 0;
	static Pair ps[48]; const int np = pairs(ps, 48);
	for (int i = 0; i < MAXBODY; i++) {
		Body &b = bodies[i];
		if (!b.used || !b.dyn || b.asleep) continue;
		b.v.y -= 9.8f * dt;
		b.v *= 1 - .15f * dt; b.w *= 1 - (b.age > 1.2f && dot(b.v, b.v) < .06f ? 7 : 1.2f) * dt;      /* what lies nearly still comes to rest soon */
		float w = len(b.w); if (w > 25) b.w *= 25 / w;
		float reach = len(b.hi - b.lo) * .5f;
		prepare(i);
		if (b.pos.y - reach > .05f || !bodyFloor(b.pos)) continue;
		for (int k = 0; k < 8; k++) {
			V3 l = v3((k & 1 ? b.hi.x : b.lo.x) * .85f, (k & 2 ? b.hi.y : b.lo.y) * .97f, (k & 4 ? b.hi.z : b.lo.z) * .85f);
			V3 r = turnOf[i] * l;
			float y = b.pos.y + r.y;
			if (y > .01f) continue;
			V3 v = b.v + cross(b.w, r);
			if (v.y < -1.2f && b.age > .05f) onLand(i, -v.y);
			float bounce = v.y < -1.f ? -v.y * .25f : 0;
			V3 c = v3(-r.z, 0, r.x), t = inertia[i] * c;          /* r x up */
			cs[nc++] = {&b, &inertia[i], r, t, 1 / (b.im + dot(c, t)), fmaxf(bounce, clampf((-y - .008f) * 8, 0, 2)), 0};   /* a little may sink in, or it would tremble */
		}
	}
	/* Joints of bodies that lie still or are held cost nothing; a neighbour wakes them, and then they are here in the next step. */
	for (auto &j : joints) if (j.used) {
		Hinge &h = hs[nh]; h.j = &j; h.a = &bodies[j.a]; h.b = &bodies[j.b]; h.ma = h.mb = false; h.least = 0;
		if (!resting(*h.a) || !resting(*h.b)) nh++;
	}
	if (!nc && !nh) { bool any = false; for (auto &b : bodies) any |= b.used && !resting(b); if (!any) { profMark(before); return; } }
	for (int it = 0; it < 8; it++) {
		for (int i = 0; i < nh; i++) {
			Hinge &h = hs[i]; Body &a = *h.a, &b = *h.b;
			if (resting(a) && resting(b)) continue;
			if (a.asleep || b.asleep) { /* a moving limb wakes what it hangs on */
				Body &m = a.asleep ? b : a;
				if (dot(m.v, m.v) + dot(m.w, m.w) * .02f > .1f) { a.asleep = b.asleep = false; a.still = b.still = 0; }
			}
			if (it == 0 || h.ma != !resting(a) || h.mb != !resting(b)) {
				if (resting(a) || !h.ma) prepare(h.j->a);
				if (resting(b) || !h.mb) prepare(h.j->b);
				setUp(h, dt);
			}
			V3 dv = (b.v + cross(b.w, h.rb)) - (a.v + cross(a.w, h.ra)) + h.push;
			/* one axis at a time is simple and stable enough for limbs */
			for (int k = 0; k < 3; k++) {
				float l = -(&dv.x)[k] * h.k[k];
				if (h.mb) { (&b.v.x)[k] += l * b.im; b.w += h.wb[k] * l; }
				if (h.ma) { (&a.v.x)[k] -= l * a.im; a.w -= h.wa[k] * l; }
				dv += h.col[k] * l;
			}
			if (it == 0) { /* stiff joints, so a body folds instead of spinning like a rope */
				const bool whole = !a.gen && !b.gen && b.age < .7f;      /* he does not go limp at once: for a moment the muscles still hold */
				V3 rel = (b.w - a.w) * (whole ? .12f + .22f * (1 - b.age / .7f) : .12f);
				if (h.ma) a.w += rel * .5f;
				if (h.mb) b.w -= rel * .5f;
				const int kind = bendOf(a, b); Q bent = b.q * conj(a.q);
				if (kind) { /* knees and elbows bend one way only, and never sideways: turned back to where a man's limb can be */
					V3 l = rot(conj(a.q), qlog(bent)); const float x = l.x * kind; V3 t = v3((x < -.08f ? -.08f - x : x > 2.2f ? 2.2f - x : 0) * kind, clampf(l.y, -.25f, .25f) - l.y, clampf(l.z, -.15f, .15f) - l.z); const float g = len(t);
					if (g > .10f) { h.over = rot(a.q, t * (1 / g)); h.least = fmaxf(1e-3f, fminf((g - .10f) * 8, 7) * clampf(2 - b.age, 0, 1)); }
				} else if (fabsf(bent.w) < .853f) { /* the others: loose spring back to a straight limb when bent more than 1.1 */
					V3 bend = qlog(bent); float g = len(bend);
					if (g > 1.1f) { V3 t = bend * ((g - 1.1f) / g * 14 * dt); if (h.ma) a.w += t; if (h.mb) b.w -= t; }
				}
			}
		}
		for (int i = 0; i < nh; i++) if (Hinge &h = hs[i]; h.least > 0) { /* bent too far: it has to turn back at least so fast */
			const float x = h.least - dot(h.b->w - h.a->w, h.over); if (x <= 0) continue;
			if (h.ma) h.a->w -= h.over * (x * (h.mb ? .4f : 1)); if (h.mb) h.b->w += h.over * (x * (h.ma ? .6f : 1));
		}
		for (int i = 0; i < np; i++) {
			Pair &p = ps[i]; Body &a = *p.a, &b = *p.b; const bool mb = !b.asleep; const V3 v = mb ? a.v - b.v : a.v; const float old = p.acc, vn = dot(v, p.n);
			p.acc = fmaxf(0, old + (p.bias - vn) / p.k); const float l = p.acc - old; V3 j = p.n * l;
			if (p.acc > 0) { const V3 t = v - p.n * vn; const float s = len(t); if (s > .001f) j -= t * (fminf(s / p.k * .3f, p.acc * .3f) / s); }     /* cloth on cloth does not slide far */
			a.v += j * a.im; if (mb) b.v -= j * b.im;
		}
		for (int i = 0; i < nc; i++) {
			Contact &c = cs[i]; Body &b = *c.b;
			V3 v = b.v + cross(b.w, c.r);
			float l = (c.bias - v.y) * c.k, old = c.acc;
			c.acc = fmaxf(0, old + l); l = c.acc - old;
			b.v.y += l * b.im; b.w += c.turn * l;
			float s = sqrtf(v.x * v.x + v.z * v.z);
			if (s > .001f) {
				V3 t = v3(v.x / s, 0, v.z / s), x = cross(c.r, t), y = *c.i * x;
				l = -fminf(s / (b.im + dot(x, y)) * .5f, c.acc * .35f);
				b.v += t * (l * b.im); b.w += y * l;
			}
		}
	}
	for (int i = 0; i < MAXBODY; i++) {
		Body &b = bodies[i];
		if (!b.used || !b.dyn) continue;
		b.age += dt;
		if (b.asleep) continue;
		b.pos += b.v * dt;
		b.q = qnorm(qexp(b.w * dt) * b.q);
		if (!bodyWalls(b)) { bodyFree(i); continue; }
		float calm = b.age > 4 ? 30 : b.age > 3 ? 6 : b.age > 1.5f ? 3 : 1;            /* a piece that has lain there for long may not tremble for ever */
		if (dot(b.v, b.v) < .03f * calm && dot(b.w, b.w) < .25f * calm) b.still += dt; else b.still = 0;
		if (b.still > .8f) { b.asleep = true; b.v = b.w = v3(0, 0, 0); }
	}
	profMark(before);
}

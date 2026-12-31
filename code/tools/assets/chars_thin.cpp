/* thins a triangle mesh by joining edges, least visible change first (quadric error), for chars_kit.py.
   w: how much each vertex matters (the back of a head less than the face). Open edges must lie at x = 0 and stay there. */
#include <vector>
#include <array>
#include <queue>
#include <cmath>
#include <algorithm>
using namespace std;
struct Q { double a[10] = {}; void plane(double x, double y, double z, double d, double w) { double p[4] = {x, y, z, d}; int k = 0; for (int i = 0; i < 4; i++) for (int j = i; j < 4; j++) a[k++] += p[i] * p[j] * w; }
	void add(const Q &o) { for (int i = 0; i < 10; i++) a[i] += o.a[i]; }
	double at(const double *v) const { double x = v[0], y = v[1], z = v[2]; return a[0] * x * x + 2 * a[1] * x * y + 2 * a[2] * x * z + 2 * a[3] * x + a[4] * y * y + 2 * a[5] * y * z + 2 * a[6] * y + a[7] * z * z + 2 * a[8] * z + a[9]; } };
struct P3 { double v[3]; };
static P3 sub(const P3 &a, const P3 &b) { return {{a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2]}}; }
static P3 crs(const P3 &a, const P3 &b) { return {{a.v[1] * b.v[2] - a.v[2] * b.v[1], a.v[2] * b.v[0] - a.v[0] * b.v[2], a.v[0] * b.v[1] - a.v[1] * b.v[0]}}; }
static double dt(const P3 &a, const P3 &b) { return a.v[0] * b.v[0] + a.v[1] * b.v[1] + a.v[2] * b.v[2]; }
struct E { double c; int a, b, sa, sb; P3 t; bool operator<(const E &o) const { return c > o.c; } };
static vector<P3> p; static vector<Q> q; static vector<double> wt; static vector<vector<int>> vf; static vector<array<int, 3>> f; static vector<char> fd, bd; static vector<int> st, up; static double keep, fold, needle;
static void around(int v, vector<int> &r) { r.clear(); for (int i : vf[v]) if (!fd[i]) for (int k = 0; k < 3; k++) if (f[i][k] != v) r.push_back(f[i][k]); sort(r.begin(), r.end()); r.erase(unique(r.begin(), r.end()), r.end()); }
static bool solve(const Q &z, P3 &o, bool flat) {
	double A[3][4] = {{z.a[0], z.a[1], z.a[2], -z.a[3]}, {z.a[1], z.a[4], z.a[5], -z.a[6]}, {z.a[2], z.a[5], z.a[7], -z.a[8]}};
	if (flat) { A[0][0] = 1; A[0][1] = A[0][2] = A[0][3] = 0; A[1][0] = A[2][0] = 0; }
	double tr = A[0][0] + A[1][1] + A[2][2];
	for (int i = 0; i < 3; i++) { int m = i; for (int j = i + 1; j < 3; j++) if (fabs(A[j][i]) > fabs(A[m][i])) m = j; swap(A[i], A[m]); if (fabs(A[i][i]) < 2e-3 * tr) return false; for (int j = 0; j < 3; j++) if (j != i) { double k = A[j][i] / A[i][i]; for (int c = i; c < 4; c++) A[j][c] -= k * A[i][c]; } }
	for (int i = 0; i < 3; i++) o.v[i] = A[i][3] / A[i][i]; return true;
}
static bool edge(int a, int b, E &e) {
	Q z = q[a]; z.add(q[b]); P3 m, best; double c = 1e30; e.a = a; e.b = b; e.sa = st[a]; e.sb = st[b]; P3 d = sub(p[a], p[b]); double l2 = dt(d, d);
	auto tryat = [&](const P3 &t) { double k = z.at(t.v); if (k < c) { c = k; best = t; } };
	if (bd[a] != bd[b]) best = bd[a] ? p[a] : p[b], c = z.at(best.v);
	else { for (int i = 0; i < 3; i++) m.v[i] = (p[a].v[i] + p[b].v[i]) / 2; tryat(m); tryat(p[a]); tryat(p[b]); P3 o; if (solve(z, o, bd[a])) { P3 g = sub(o, m); if (dt(g, g) < l2 * .8) tryat(o); } }
	if (bd[a]) best.v[0] = 0; e.t = best; double w = (wt[a] + wt[b]) / 2; e.c = max(c, 0.) + keep * l2 * l2 * w; return true;
}
static bool ok(const E &e) {                       /* no folds, no holes, no needles */
	static vector<int> A, B, C; around(e.a, A); around(e.b, B); C.clear(); set_intersection(A.begin(), A.end(), B.begin(), B.end(), back_inserter(C)); int sh = 0; for (int i : vf[e.a]) if (!fd[i]) for (int k = 0; k < 3; k++) sh += f[i][k] == e.b;
	if ((int)C.size() != sh || sh > 2 || (bd[e.a] && bd[e.b] && sh != 1) || (sh == 1 && !(bd[e.a] && bd[e.b]))) return false;
	for (int s = 0; s < 2; s++) { int v = s ? e.b : e.a, o = s ? e.a : e.b; for (int i : vf[v]) { if (fd[i]) continue; P3 t[3]; bool gone = false; int me = 0; for (int k = 0; k < 3; k++) { if (f[i][k] == o) gone = true; if (f[i][k] == v) me = k; t[k] = p[f[i][k]]; } if (gone) continue;
		P3 n0 = crs(sub(t[1], t[0]), sub(t[2], t[0])); t[me] = e.t; P3 n1 = crs(sub(t[1], t[0]), sub(t[2], t[0])); double l0 = sqrt(dt(n0, n0)), l1 = sqrt(dt(n1, n1)); if (dt(n0, n1) < fold * l0 * l1) return false; double L = 0; for (int k = 0; k < 3; k++) { P3 g = sub(t[k], t[(k + 1) % 3]); L = max(L, dt(g, g)); } if (l1 < needle * L && l1 < l0) return false; } }
	return true;
}
extern "C" void thin(int nv, double *v, double *w, int nt, int *t, int target, double keep_, int *outv, int *outt) {
	keep = keep_; p.assign(nv, {}); q.assign(nv, {}); wt.assign(w, w + nv); vf.assign(nv, {}); f.resize(nt); fd.assign(nt, 0); bd.assign(nv, 0); st.assign(nv, 0); for (int i = 0; i < nv; i++) for (int k = 0; k < 3; k++) p[i].v[k] = v[i * 3 + k];
	vector<pair<pair<int, int>, int>> es;
	for (int i = 0; i < nt; i++) { for (int k = 0; k < 3; k++) { f[i][k] = t[i * 3 + k]; vf[f[i][k]].push_back(i); int a = t[i * 3 + k], b = t[i * 3 + (k + 1) % 3]; es.push_back({{min(a, b), max(a, b)}, i}); }
		P3 n = crs(sub(p[f[i][1]], p[f[i][0]]), sub(p[f[i][2]], p[f[i][0]])); double l = sqrt(dt(n, n)); if (l < 1e-14) continue; for (double &x : n.v) x /= l; double d = -dt(n, p[f[i][0]]); for (int k = 0; k < 3; k++) q[f[i][k]].plane(n.v[0], n.v[1], n.v[2], d, l * wt[f[i][k]]); }
	sort(es.begin(), es.end()); vector<pair<int, int>> u;
	for (size_t i = 0; i < es.size();) { size_t j = i; while (j < es.size() && es[j].first == es[i].first) j++; auto e = es[i].first; u.push_back(e); if (j - i == 1) { bd[e.first] = bd[e.second] = 1; } i = j; }
	priority_queue<E> h; E e; for (auto &x : u) if (edge(x.first, x.second, e)) h.push(e);
	int left = nt, round = 0, before = nt; vector<int> nb; fold = .35; needle = .07;
	while (left > target) {
		if (h.empty()) {                               /* refused edges may fit now that their neighbours changed; the last rounds are less strict */
			if (++round > 8) break; if (left == before) { fold = max(.15, fold * .7); needle = max(.03, needle * .7); } before = left; vector<pair<int, int>> l;
			for (int i = 0; i < nt; i++) if (!fd[i]) for (int k = 0; k < 3; k++) { int a = f[i][k], b = f[i][(k + 1) % 3]; l.push_back({min(a, b), max(a, b)}); }
			sort(l.begin(), l.end()); l.erase(unique(l.begin(), l.end()), l.end()); for (auto &x : l) if (edge(x.first, x.second, e)) h.push(e);
			if (h.empty()) break; }
		e = h.top(); h.pop(); if (st[e.a] != e.sa || st[e.b] != e.sb || st[e.a] < 0 || st[e.b] < 0) continue; if (!ok(e)) continue;
		p[e.a] = e.t; q[e.a].add(q[e.b]); wt[e.a] = max(wt[e.a], wt[e.b]); st[e.a]++; st[e.b] = -1; bd[e.a] |= bd[e.b];
		for (int i : vf[e.b]) if (!fd[i]) { bool both = false; for (int k = 0; k < 3; k++) both |= f[i][k] == e.a; if (both) { fd[i] = 1; left--; } else { for (int k = 0; k < 3; k++) if (f[i][k] == e.b) f[i][k] = e.a; vf[e.a].push_back(i); } }
		auto &l = vf[e.a]; l.erase(remove_if(l.begin(), l.end(), [](int i) { return fd[i]; }), l.end()); around(e.a, nb); int a = e.a; for (int b : nb) if (edge(a, b, e)) h.push(e);
	}
	up.assign(nv, -1); int n = 0, m = 0;
	for (int i = 0; i < nt; i++) if (!fd[i]) { for (int k = 0; k < 3; k++) { int x = f[i][k]; if (up[x] < 0) up[x] = n++; outt[m * 3 + k] = up[x]; } m++; }
	for (int i = 0; i < nv; i++) if (up[i] >= 0) for (int c = 0; c < 3; c++) v[up[i] * 3 + c] = p[i].v[c];
	outv[0] = n; outv[1] = m;
}

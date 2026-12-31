/* Checks the guided calibration on a PC with a made-up remote whose errors are known.
 * g++ -O2 -Isource tools/calibtest.cpp source/calib.cpp source/track.cpp -o /tmp/calibtest && /tmp/calibtest */
#include "calib.h"
#include <stdio.h>
#include <vector>
#include <algorithm>
static float gs() { float a = 0; for (int i = 0; i < 12; i++) a += rnd(); return a - 6; }
int main() {
	std::vector<float> before, after, left;
	for (int seed = 1; seed <= 20; seed++) {
		srand(seed * 31); float M[9], R[3]; V3 b = {gs() * .1f, gs() * .1f, gs() * .1f};
		for (int i = 0; i < 9; i++) M[i] = i % 4 ? gs() * .02f : 1 + gs() * .04f;
		for (float &r : R) r = 1 + gs() * .005f;
		static CalSample rec[9][4000]; CalTurn T[9]; Track tr; tr.init(); double t = 1, la = 0;
		auto run = [&](int kind, CalSample *out) {   /* 0-5: axis turns slow and quick, 6: free swings */
			tr.rec = out; tr.recN = 0; tr.recMax = 4000; Q place = qexp(v3(gs(), gs(), gs()) * .006f), q = QID, pq = QID; float dur = kind > 5 ? 6 : kind < 3 ? 4 : 1.2f, s1 = gs() * .15f, s2 = gs() * .15f; V3 b0 = tr.restMean;
			double next = t; for (double u = 0; u < dur + 1.2; u += .0005) {
				float x = clampf(u / dur, 0, 1), s = x * x * x * (10 - 15 * x + 6 * x * x), k = sinf(M_PI * x); V3 ax = kind % 3 == 0 ? v3(0, 1, 0) : kind % 3 == 1 ? v3(1, 0, 0) : v3(0, 0, 1);
				q = kind > 5 ? rotY(k * sinf(u * 6) * 1.1f) * rotX(k * sinf(u * 7.3f) * .8f) * rotZ(k * sinf(u * 4.1f) * 1.4f) : qexp(ax * (s * 2 * (float)M_PI)) * qexp(v3(s1, s2, s1) * k);
				if (x >= 1) q = q * place; else if (x > .9f) q = q * qexp(qlog(place) * ((x - .9f) * 10));
				V3 w = qlog(conj(pq) * q) * (1 / .0005f); pq = q;
				if (t + u >= next) {
					next += 1 / 164.; bool f[3]; V3 g; const float *wi = &w.x, *bi = &b.x; float *gi = &g.x;
					for (int i = 0; i < 3; i++) { f[i] = fabsf(wi[i]) > 7.5f; gi[i] = (M[i * 3] * w.x + M[i * 3 + 1] * w.y + M[i * 3 + 2] * w.z) * (f[i] ? R[i] : 1) + bi[i] + gs() * .004f; }
					if (rnd() > .003f) tr.sample(la = fmax(ceil((t + u) / .008) * .008, la + .00002), &g, f, false, rot(conj(q), v3(0, 1, 0)));
				}
			}
			t += dur + 1.2; return CalTurn{out, tr.recN, b0, tr.restMean};
		};
		run(7, rec[7]); run(7, rec[7]);
		for (int k = 0; k < 6; k++) T[k] = run(k, rec[k]);
		float m[9], r[3], one[3] = {1, 1, 1}, id[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
		left.push_back(calSolve(T, 6, m, r));
		CalTurn f = run(6, rec[6]);
		before.push_back(len(qlog(calReplay(f, id, one))) * 57.3f); after.push_back(len(qlog(calReplay(f, m, r))) * 57.3f);
	}
	auto p = [](std::vector<float> v, float q) { std::sort(v.begin(), v.end()); return v[(size_t)((v.size() - 1) * q)]; };
	printf("after 6 s of wild swinging and putting it back: before %.1f / %.1f, after %.1f / %.1f degrees off (typical / worst); leftover in the fit %.2f\n", p(before, .5f), p(before, 1), p(after, .5f), p(after, 1), p(left, .5f));
}

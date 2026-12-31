/* Measures the tracking on a PC against made-up but imperfect hardware, where the true angle is known.
 * g++ -O2 -Isource tools/tracktest.cpp source/track.cpp -o /tmp/tracktest && /tmp/tracktest */
#include "track.h"
#include <stdio.h>
#include <vector>
#include <algorithm>
static float gs() { float a = 0; for (int i = 0; i < 12; i++) a += rnd(); return a - 6; }
static float angle(Q a, Q b) { return len(qlog(conj(a) * b)) * 57.2958f; }
/* version 1 of the game, for comparison */
struct Old {
	Q q = QID; V3 bias = {0, 0, 0}, lo, hi, sum, w = {0, 0, 0}, wp = {0, 0, 0}; float ct = 0; int cn = 0; bool cal = false; double tp = 0;
	void sample(double t, V3 raw, V3 acc) {
		float h = tp ? clampf(t - tp, 0, .05f) : 0; tp = t;
		if (!cn) { lo = hi = raw; sum = v3(0, 0, 0); ct = 0; }
		lo = v3(fminf(lo.x, raw.x), fminf(lo.y, raw.y), fminf(lo.z, raw.z)); hi = v3(fmaxf(hi.x, raw.x), fmaxf(hi.y, raw.y), fmaxf(hi.z, raw.z));
		V3 r = hi - lo;
		if (r.x > .06f || r.y > .06f || r.z > .06f || len(raw) > .45f || fabsf(len(acc) - 1) > .12f) cn = 0;
		else { sum += raw; cn++; ct += h; if (ct > .7f) { V3 m = sum * (1.f / cn); bias = cal ? lerp(bias, m, .5f) : m; cal = true; cn = 0; } }
		w = raw - bias; q = qnorm(q * qexp((w + wp) * (.5f * h))); wp = w;
		float sp = len(w), g = len(acc), gn = sp < 1 ? 1.2f : sp < 4 ? .3f : 0;
		if (g > .75f && g < 1.25f) q = qnorm(q * qexp(cross(acc * (1 / g), rot(conj(q), v3(0, 1, 0))) * fminf(gn * h, .5f)));
	}
};
struct Hw { const char *name; float scale, accOff, jitter, loss, rate, hole, poll; };
struct Res { std::vector<float> mid, tilt, g; };
static float pct(std::vector<float> &v, float p) { std::sort(v.begin(), v.end()); return v.empty() ? 0 : v[(size_t)((v.size() - 1) * p)]; }
int main() {
	const Hw hws[] = {{"clean remote", 0, 0, .0005f, 0, 100}, {"uneven radio", 0, 0, .006f, .01f, 100}, {"scale 5% off", .05f, .03f, .003f, .003f, 100},
		{"scale 10% off", .10f, .05f, .004f, .005f, 100}, {"with Nunchuk", .05f, .03f, .004f, .005f, 50}, {"reports lost for 30-100 ms", .05f, .03f, .004f, .005f, 100, .35f}, {"reports held up 30-100 ms", .05f, .03f, .004f, .005f, 100, -.35f}, {"164/s, read every 8 ms", .05f, .03f, .001f, .003f, 164, 0, .008f}, {"like White with a Nunchuk", .05f, .03f, .001f, 0, 87, 0, .040f}, {"like White: bunches every 40 ms", .05f, .03f, .001f, 0, 175, 0, .040f}, {"164/s, read every 16.7 ms", .05f, .03f, .001f, .003f, 164, 0, .0167f}};
	printf("degrees off (typical / worst 5%%)      while moving: old        new     | tilt at rest after a swing: old        new      | scale left over %%, typical / worst\n");
	for (auto &hw : hws) {
		Res o, n;
		for (int seed = 1; seed <= 12; seed++) {
			srand(seed * 77);
			V3 b = {gs() * .06f, gs() * .06f, gs() * .06f}, ao = {gs() * hw.accOff * .6f, gs() * hw.accOff * .6f, gs() * hw.accOff * .6f};
			float sc[6]; for (float &s : sc) s = 0; for (int i = 0; i < 3; i++) { float c = clampf(gs(), -1.7f, 1.7f) * hw.scale; sc[i] = 1 + c; sc[i + 3] = 1 + c + gs() * hw.scale * .2f; }
			Track T; T.init(); Old O; const double dt = .001; double t = 1;
			/* path: poses with rests between, smooth in between */
			V3 from = {0, 0, 0}, to = from; double t0 = 1, dur = 2.5; bool moving = false; Q q = QID, pq = QID; V3 pw = {0, 0, 0};
			double holeT = 0, nextS = 1, nextF = 1, lastArr = 0; struct Pk { double a; V3 g; bool f[3]; V3 acc; }; std::vector<Pk> fly; int moves = 0; double rest0 = 1; bool measured = true; bool gyroTurn = false; (void)gyroTurn;
			float trem = rnd() * 6;
			while (t < 95) {
				t += dt; double x = (t - t0) / dur;
				if (x >= 1) {
					from = to; t0 = t; moving = !moving;
					if (moving) { to = v3(rnd2() * 1.2f, rnd2() * .8f, rnd2() * 1.6f); dur = .16 + rnd() * .35; moves++; }
					else { dur = .35 + rnd() * .8; rest0 = t; measured = false; }
					x = 0;
				}
				float s = moving ? x * x * x * (10 - 15 * x + 6 * x * x) : 0; V3 e = lerp(from, to, moving ? s : 0);
				if (t > 4) { e.x += .006f * sinf(t * 9 + trem); e.y += .006f * sinf(t * 7.3f); e.z += .008f * sinf(t * 8.1f); }
				q = rotY(e.x) * rotX(e.y) * rotZ(e.z);
				V3 w = qlog(conj(pq) * q) * (float)(1 / dt); pq = q; V3 wd = (w - pw) * (float)(1 / dt); pw = w;
				if (t >= nextS) {
					nextS += 1 / hw.rate;
					if (moving && x < .1 && rnd() < fabsf(hw.hole) * .3f) holeT = t + .03 + rnd() * .07;
					if (rnd() >= hw.loss && (t > holeT || hw.hole < 0)) {
						Pk k; V3 r = {0, 0, -.45f};          /* the hand swings round the elbow */
						V3 lin = (cross(wd, r) + cross(w, cross(w, r))) * (1 / 9.81f);
						k.acc = rot(conj(q), v3(0, 1, 0)) + lin + ao + v3(gs(), gs(), gs()) * .008f;
						k.acc = v3(roundf(k.acc.x * 100) / 100, roundf(k.acc.y * 100) / 100, roundf(k.acc.z * 100) / 100);
						float *g = &k.g.x, *wi = &w.x, *bi = &b.x;
						for (int i = 0; i < 3; i++) { k.f[i] = fabsf(wi[i]) > 7.5f; float st = k.f[i] ? .0058f : .00127f; g[i] = roundf((wi[i] * sc[i + (k.f[i] ? 3 : 0)] + bi[i] + gs() * .004f) / st) * st; }
						double lastArr0 = lastArr; k.a = fmax((hw.hole < 0 ? fmax(t, holeT) : t) + .002 + fabsf(gs()) * hw.jitter, lastArr + .0002); if (hw.poll > 0) k.a = fmax(ceil((t + .002) / hw.poll) * hw.poll, lastArr0 + .00002);
						lastArr = k.a; fly.push_back(k);
					}
				}
				while (fly.size() && fly[0].a <= t) { Pk k = fly[0]; fly.erase(fly.begin()); T.sample(k.a, &k.g, k.f, false, k.acc); O.sample(k.a, k.g, k.acc); }
				if (t >= nextF) {
					nextF += 1 / 60.;
					/* heading has no reference without a sensor bar, so line it up at the start of each rest */
					Q a = O.q * qexp(O.w * .012f), c = T.ahead(t, .004f);
					static Q ho, hn;
					auto head = [&](Q z) { V3 d = rot(q * conj(z), v3(0, 0, -1)); return rotY(atan2f(-d.x, -d.z)); };
					if (!moving) { if (t - rest0 > .3) { ho = head(O.q); hn = head(T.q); } if (!measured && t - rest0 > .1 && t > 25) { measured = true;
						auto tilt = [&](Q z) { V3 u = rot(z, rot(conj(q), v3(0, 1, 0))); return acosf(clampf(u.y, -1, 1)) * 57.3f; }; o.tilt.push_back(tilt(O.q)); n.tilt.push_back(tilt(T.q)); } }
					else if (t > 25) { o.mid.push_back(angle(ho * a, q)); n.mid.push_back(angle(hn * c, q)); }
				}
			}
			for (int i = 0; i < 6; i++) n.g.push_back(fabsf(T.gain[i] * sc[i] - 1) * 100);
			if (0) { fprintf(stderr, "%s: moves %d learned %d gain", hw.name, moves, T.learned); for (int i = 0; i < 6; i++) fprintf(stderr, " %.3f(%.3f)", T.gain[i], 1 / sc[i]); fprintf(stderr, " off %.3f %.3f %.3f (%.3f %.3f %.3f)\n", T.off.x, T.off.y, T.off.z, ao.x, ao.y, ao.z); }
		}
		printf("%-34s %5.1f / %5.1f  %5.1f / %5.1f  |  %5.1f / %5.1f  %5.1f / %5.1f  | %4.1f / %4.1f\n", hw.name, pct(o.mid, .5f), pct(o.mid, .95f), pct(n.mid, .5f), pct(n.mid, .95f), pct(o.tilt, .5f), pct(o.tilt, .95f), pct(n.tilt, .5f), pct(n.tilt, .95f), pct(n.g, .5f), pct(n.g, 1));
	}
}

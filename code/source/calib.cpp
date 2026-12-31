#include "calib.h"
#include <string.h>

Q calReplay(const CalTurn &t, const float m[9], const float r[3]) {
	Q q = QID; V3 last = v3(0, 0, 0);
	for (int i = 0; i < t.n; i++) {
		const CalSample &s = t.s[i];
		V3 g = s.g - lerp(t.bias0, t.bias1, i / (float)t.n);
		if (s.fast & 1) g.x *= r[0];
		if (s.fast & 2) g.y *= r[1];
		if (s.fast & 4) g.z *= r[2];
		V3 w = v3(m[0] * g.x + m[1] * g.y + m[2] * g.z, m[3] * g.x + m[4] * g.y + m[5] * g.z, m[6] * g.x + m[7] * g.y + m[8] * g.z);
		q = q * qexp((w + last) * (.5f * s.h) + cross(last, w) * (s.h * s.h / 12)); last = w;
		if ((i & 63) == 0) q = qnorm(q);
	}
	return qnorm(q);
}
V3 calAngle(const CalTurn &t) {
	V3 a = v3(0, 0, 0);
	for (int i = 0; i < t.n; i++) a += (t.s[i].g - lerp(t.bias0, t.bias1, i / (float)t.n)) * t.s[i].h;
	return a;
}
float calSolve(const CalTurn *t, int n, float m[9], float ratio[3]) {
	/* least squares by repeated linearising: 9 matrix entries and 3 factors, pulled gently towards "perfect remote" */
	float x[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1}, x0[12]; memcpy(x0, x, sizeof x);
	/* First guess from the turns themselves: whole turns of 360 degrees, and as few of them as possible. Copies of
	 * the Motion Plus can be far off (seen: 1.65 times). It is one chip, so all axes start from the same scale. */
	float best = 1e9f, start = 1;
	for (float s = .45f; s <= 1.6f; s += .002f) {
		float e = 0;
		for (int k = 0; k < n; k++) {
			V3 v = calAngle(t[k]); float turns = fmaxf(fabsf(v.x), fmaxf(fabsf(v.y), fabsf(v.z))) * s / (2 * (float)M_PI), whole = fmaxf(1, roundf(turns));
			e += (turns - whole) * (turns - whole) + .003f * whole;
		}
		if (e < best) { best = e; start = s; }
	}
	for (int a = 0; a < 3; a++) x[a * 4] = x0[a * 4] = start;
	const float place = .015f; /* how exactly a hand puts it back, rad */
	V3 e[16]; if (n > 16) n = 16;
	for (int round = 0; round < 4; round++) {
		float A[12][13]; memset(A, 0, sizeof A);
		for (int i = 0; i < 12; i++) {
			float s = i > 8 ? .04f : i % 4 == 0 ? .12f : .04f, w = 1 / (s * s);
			A[i][i] += w; A[i][12] += w * (x0[i] - x[i]);
		}
		for (int k = 0; k < n; k++) {
			e[k] = qlog(calReplay(t[k], x, x + 9));
			V3 J[12];
			for (int i = 0; i < 12; i++) { float o = x[i]; x[i] += .004f; J[i] = (qlog(calReplay(t[k], x, x + 9)) - e[k]) * 250.f; x[i] = o; }
			float w = 1 / (place * place);
			for (int i = 0; i < 12; i++) { for (int j = 0; j < 12; j++) A[i][j] += w * dot(J[i], J[j]); A[i][12] -= w * dot(J[i], e[k]); }
		}
		for (int i = 0; i < 12; i++) {
			int p = i; for (int j = i + 1; j < 12; j++) if (fabsf(A[j][i]) > fabsf(A[p][i])) p = j;
			for (int k = 0; k < 13; k++) { float v = A[i][k]; A[i][k] = A[p][k]; A[p][k] = v; }
			for (int j = 0; j < 12; j++) if (j != i) { float f = A[j][i] / A[i][i]; for (int k = i; k < 13; k++) A[j][k] -= f * A[i][k]; }
		}
		for (int i = 0; i < 12; i++) x[i] += A[i][12] / A[i][i];
	}
	memcpy(m, x, 9 * sizeof(float)); memcpy(ratio, x + 9, 3 * sizeof(float));
	float s = 0; for (int k = 0; k < n; k++) s += len(qlog(calReplay(t[k], m, ratio)));
	return n ? s / n * 57.2958f : 0;
}

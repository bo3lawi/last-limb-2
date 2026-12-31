#include "track.h"
#include <string.h>

void Track::init() {
	memset((void *)this, 0, sizeof *this);
	q = qs = nowQ = QID; per = .006f; burst = .012f; sig = .5f; barAge = 9;
	mat[0] = mat[4] = mat[8] = ratio[0] = ratio[1] = ratio[2] = 1;
	doubt(true);
	for (float &p : Po) p = .05f * .05f;
}
/* Both ranges are the same sensor, so their errors are nearly the same: 6% common, 1.5% apart. */
void Track::doubt(bool all) {
	const float c = all ? .06f * .06f : .005f * .005f, d = all ? .015f * .015f : .002f * .002f;
	if (all) { memset(P, 0, sizeof P); for (float &g : gain) g = 1; misfit = 0; }
	for (int i = 0; i < 3; i++) { P[i][i] += c + d; P[i + 3][i + 3] += c + d; P[i][i + 3] += c; P[i + 3][i] += c; }
}
void Track::calibrated3(const float m[9], const float r[3]) {
	memcpy(mat, m, sizeof mat); memcpy(ratio, r, sizeof ratio);
	doubt(true); memset(P, 0, sizeof P); doubt(false); seg = false;
}
/* Measured on a "Motion 2 in 1" remote whose Motion Plus has no calibration stored (six full turns, checked
 * against gravity): it turns only 0.6 times as far as the usual scale says. */
void Track::copyRemote() {
	const float m[9] = {.596f, 0, 0, 0, .610f, 0, 0, 0, .572f}, r[3] = {.98f, .967f, 1.09f};
	memcpy(mat, m, sizeof mat); memcpy(ratio, r, sizeof ratio); doubt(true); seg = false;
}
V3 Track::correct(V3 raw, const bool *fast) const {
	V3 n = raw - bias;
	n = v3(n.x * gain[fast[0] ? 3 : 0] * (fast[0] ? ratio[0] : 1), n.y * gain[fast[1] ? 4 : 1] * (fast[1] ? ratio[1] : 1), n.z * gain[fast[2] ? 5 : 2] * (fast[2] ? ratio[2] : 1));
	return v3(mat[0] * n.x + mat[1] * n.y + mat[2] * n.z, mat[3] * n.x + mat[4] * n.y + mat[5] * n.z, mat[6] * n.x + mat[7] * n.y + mat[8] * n.z);
}
void Track::startSegment() { qs = q; memset(J, 0, sizeof J); segT = segA = 0; seg = true; segBar = barAge < .1f; }
void Track::turn(float yaw) { q = qnorm(rotY(yaw) * q); nowQ = qnorm(rotY(yaw) * nowQ); seg = false; barAge = 9; }

/* one Kalman step for the six scale errors */
bool Track::scalar(const float *h, float y, float r) {
	float Ph[6], s = r;
	for (int i = 0; i < 6; i++) { Ph[i] = 0; for (int k = 0; k < 6; k++) Ph[i] += P[i][k] * h[k]; }
	for (int i = 0; i < 6; i++) s += h[i] * Ph[i];
	if (y * y > 7 * s) return false;            /* does not fit at all: a knock or a slip, not a scale error */
	for (int i = 0; i < 6; i++) gain[i] = clampf(gain[i] + Ph[i] / s * y, .75f, 1.3f);
	for (int i = 0; i < 6; i++) for (int k = 0; k < 6; k++) P[i][k] -= Ph[i] * Ph[k] / s;
	return true;
}

/* learn the zero point of the gyro whenever the remote lies still */
void Track::calm(V3 raw, V3 acc, float h) {
	if (!calmN) { lo = hi = raw; sum = v3(0, 0, 0); calmT = 0; }
	lo = v3(fminf(lo.x, raw.x), fminf(lo.y, raw.y), fminf(lo.z, raw.z));
	hi = v3(fmaxf(hi.x, raw.x), fmaxf(hi.y, raw.y), fmaxf(hi.z, raw.z));
	V3 r = hi - lo;
	if (r.x > .06f || r.y > .06f || r.z > .06f || len(raw) > .45f || fabsf(len(acc) - 1) > .12f) { calmN = 0; still = false; return; }
	sum += raw; calmN++; calmT += h;
	if (calmT > .7f) {
		V3 m = sum * (1.f / calmN); restMean = m; rests++;
		bias = calibrated ? lerp(bias, m, .5f) : m;
		if (!calibrated) seg = false;
		calibrated = still = true; calmN = 0;
	}
}

/* Between two short rests the gyro alone should end up where gravity says it is.
 * What is left over tells how far its scale is off, separately for each axis and range. */
void Track::restCheck(V3 acc, float h) {
	accS = lerp(accS, acc, fminf(1, h * 25)); accL = lerp(accL, acc, fminf(1, h * 8));
	bool rest = len(w) < .35f && len(accS - accL) < .03f && fabsf(len(accS) - 1) < .1f;
	restT = rest ? restT + h : 0;
	if (restT < .16f) return;
	restT = 0;
	/* every rest also says something about the accelerometer's own zero point: its length has to be 1 */
	V3 a = accL - off; float l = len(a), y = l - 1; V3 d = a * (-1 / l);
	float hd[3] = {d.x, d.y, d.z}, s = .015f * .015f, *o = &off.x;
	for (int i = 0; i < 3; i++) s += hd[i] * hd[i] * Po[i];
	if (y * y < 12 * s) for (int i = 0; i < 3; i++) { float k = Po[i] * hd[i] / s; o[i] -= k * y; Po[i] *= 1 - k * hd[i]; if (Po[i] < 1e-5f) Po[i] = 1e-5f; }
	if (seg && segA > .6f && segT < 12) {
		V3 e = cross(norm(rot(qs, accL - off)), v3(0, 1, 0));
		float r = .035f * .035f + .004f * .004f * segT * segT + .012f * .012f * segA * segA;
		if (len(e) < .6f) {
			bool fit = scalar(J[0], e.x, r); fit = scalar(J[2], e.z, r) && fit;
			/* if nothing fits any more, what was learned before is wrong: start over */
			misfit = fit ? (misfit > 0 ? misfit - 1 : 0) : misfit + 2;
			if (misfit > 9) { doubt(true); learned = 0; }
			if (segBar && barAge < .1f) {
				V3 f = rot(qs, v3(0, 0, -1)); float err = barYaw - atan2f(-f.x, -f.z);
				if (fabsf(err) < .6f) scalar(J[1], err, .1f * .1f);
			}
			learned++;
		}
	}
	if (!seg || segA > .6f || segT > 3) startSegment();
}

/* The remote measures at an even pace, but its reports arrive in bunches (White: 7 at once every 40 ms), and
 * some remotes send every value twice. The moment a report arrives therefore says little. A bunch is collected
 * first, and then spread evenly over the time since the one before. Reports that were lost or held up need no
 * special care that way. */
void Track::sample(double arrival, const V3 *gyro, const bool *fast, bool clipped, V3 acc) {
	float gap = arrival - ta;
	if (!begun || gap > .25f || gap < 0) {
		begun = true; nWait = 0; t0 = nowT = ta = arrival; wPrev = v3(0, 0, 0); seg = false; if (sig < .3f) sig = .3f;
	} else {
		burst = clampf(burst + (gap > burst ? .96f : -.04f) * .0015f, .004f, .05f);
		if (nWait && (gap > fmaxf(per * 1.8f, .006f) || ta - t0 > .045 || nWait == NP)) finish();
	}
	ta = arrival;
	Reading r = {arrival, gyro ? *gyro : v3(0, 0, 0), acc, {gyro && fast[0], gyro && fast[1], gyro && fast[2]}, clipped, gyro != NULL};
	wait[nWait++] = r;
	preview();
}
static bool same(const Reading &a, const Reading &b) { return a.g.x == b.g.x && a.g.y == b.g.y && a.g.z == b.g.z; }

void Track::finish() {
	float span = ta - t0, h = span / nWait, use = 0;
	if (span < .1f) { paceT = paceT * .97f + span; paceN = paceN * .97f + nWait; per = clampf(paceT / paceN, .002f, .025f); }
	if (span > .09f) seg = false;       /* learn nothing from a movement with a long hole */
	if (span > .06f) sig = fminf(.6f, sig + .15f * len(w) * span);
	for (int i = 0; i < nWait; i++) {
		use += h;
		if (!wait[i].gyro) continue;
		int k = i + 1; while (k < nWait && !wait[k].gyro) k++;
		if (k < nWait && same(wait[i], wait[k])) continue;  /* the second of a pair has the right time */
		step(use, wait[i]); use = 0;
	}
	if (use > 0 && begun) q = qnorm(q * qexp(w * use));
	t0 = ta; nWait = 0;
}
/* the angle right now, before the bunch is complete */
void Track::preview() {
	nowQ = q; V3 last = wPrev; float use = 0;
	float h = nWait * per > ta - t0 ? (ta - t0) / nWait : per;
	nowT = t0 + nWait * h; nowW = last;
	for (int i = 0; i < nWait; i++) {
		use += h;
		if (!wait[i].gyro || (i + 1 < nWait && same(wait[i], wait[i + 1]))) continue;
		V3 n = correct(wait[i].g, wait[i].f);
		nowQ = nowQ * qexp((n + last) * (.5f * use));
		last = nowW = n; use = 0;
	}
	nowQ = qnorm(nowQ * qexp(nowW * use));
}

void Track::step(float h, const Reading &r) {
	const V3 *gyro = &r.g; const bool *fast = r.f; bool clipped = r.clip; V3 acc = r.a - off;
	calm(*gyro, acc + off, h);
	if (rec && recN < recMax) rec[recN++] = {h, *gyro, (u8)(fast[0] | fast[1] << 1 | fast[2] << 2)};
	V3 n = correct(*gyro, fast);
	V3 mid = (n + wPrev) * (.5f * h);
	/* second order: the axis itself turns between two samples */
	V3 rv = mid + cross(wPrev, n) * (h * h / 12);
	Q dq = qexp(rv), half = qexp(rv * .5f);
	if (seg) {
		Q m = qs * half; const V3 ax[3] = {v3(1, 0, 0), v3(0, 1, 0), v3(0, 0, 1)}; const float *v = &mid.x;
		for (int i = 0; i < 3; i++) { V3 c = rot(m, ax[i] * v[i]); int j = i + (fast[i] ? 3 : 0); J[0][j] += c.x; J[1][j] += c.y; J[2][j] += c.z; }
		qs = qnorm(qs * dq); segT += h; segA += len(mid);
		if (clipped || !calibrated) seg = false;
	}
	q = qnorm(q * dq);
	wPrev = w = n;
	/* how unsure the angle is grows with every turn; gravity is trusted in proportion */
	float sp = len(w), al = len(acc);
	sig = fminf(.6f, sig + (.02f * sp + .004f) * h + (clipped ? .15f * sp * h : 0));
	float sa = .06f + 1.5f * fabsf(al - 1) + .06f * sp + .8f * len(accS - accL);
	if (al > .6f && al < 1.5f && sp < 6) {
		float k = sig * sig / (sig * sig + sa * sa * 12);
		V3 e = cross(acc * (1 / al), rot(conj(q), v3(0, 1, 0)));
		q = qnorm(q * qexp(e * k)); sig *= sqrtf(1 - k);
		if (sp < .6f && calibrated) bias -= e * (.03f * h);
	}
	barAge += h;
	restCheck(acc + off, h);
}

void Track::bar(float yaw, float dt) {
	V3 f = rot(q, v3(0, 0, -1)); float err = yaw - atan2f(-f.x, -f.z);
	barYaw = yaw; barAge = 0;
	if (fabsf(err) > .7f) return;
	Q r = rotY(err * fminf(1, .6f * dt));
	q = qnorm(r * q); nowQ = qnorm(r * nowQ);
}

Q Track::ahead(double now, float lead) const {
	float a = clampf(now - nowT, 0, .045f) + lead;
	return qnorm(nowQ * qexp(nowW * a));
}

#pragma once
#include <math.h>
#include <stdlib.h>
#include <gctypes.h>

struct V3 { float x, y, z; };
static inline V3 v3(float x, float y, float z) { return {x, y, z}; }
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
static inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V3 &operator+=(V3 &a, V3 b) { a = a + b; return a; }
static inline V3 &operator-=(V3 &a, V3 b) { a = a - b; return a; }
static inline V3 &operator*=(V3 &a, float s) { a = a * s; return a; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1 / l) : V3{0, 1, 0}; }
static inline V3 lerp(V3 a, V3 b, float t) { return a + (b - a) * t; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float rnd() { return rand() / (float)RAND_MAX; }
static inline float rnd2() { return rnd() * 2 - 1; }

struct Q { float x, y, z, w; };
static const Q QID = {0, 0, 0, 1};
static inline Q operator*(Q a, Q b) {
	return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
	        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static inline Q conj(Q q) { return {-q.x, -q.y, -q.z, q.w}; }
static inline Q qnorm(Q q) {
	float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
	if (l < 1e-6f) return QID;
	l = 1 / l;
	return {q.x * l, q.y * l, q.z * l, q.w * l};
}
static inline V3 rot(Q q, V3 v) {
	V3 u = {q.x, q.y, q.z}, t = cross(u, v) * 2;
	return v + t * q.w + cross(u, t);
}
/* rotation vector (axis * angle) to quaternion */
static inline Q qexp(V3 r) {
	float a = len(r);
	if (a < 1e-5f) return qnorm({r.x * .5f, r.y * .5f, r.z * .5f, 1});
	float s = sinf(a * .5f) / a;
	return {r.x * s, r.y * s, r.z * s, cosf(a * .5f)};
}
static inline V3 qlog(Q q) {
	if (q.w < 0) q = {-q.x, -q.y, -q.z, -q.w};
	V3 v = {q.x, q.y, q.z};
	float s = len(v);
	if (s < 1e-5f) return v * 2;
	return v * (2 * atan2f(s, q.w) / s);
}
static inline Q nlerp(Q a, Q b, float t) {
	float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, s = d < 0 ? -t : t, r = 1 - t;
	return qnorm({a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s});
}
static inline Q rotY(float a) { return {0, sinf(a / 2), 0, cosf(a / 2)}; }
static inline Q rotX(float a) { return {sinf(a / 2), 0, 0, cosf(a / 2)}; }
static inline Q rotZ(float a) { return {0, 0, sinf(a / 2), cosf(a / 2)}; }
/* shortest rotation from one direction to another */
static inline Q qfromto(V3 a, V3 b) {
	a = norm(a); b = norm(b);
	float d = dot(a, b);
	if (d < -0.9999f) { V3 p = norm(fabsf(a.x) < .8f ? cross(a, v3(1, 0, 0)) : cross(a, v3(0, 1, 0))); return {p.x, p.y, p.z, 0}; }
	V3 c = cross(a, b);
	return qnorm({c.x, c.y, c.z, 1 + d});
}
/* the same turn as a matrix: cheaper than rot() as soon as more than two vectors are turned by it */
struct M3 { V3 x, y, z; };   /* where the three axes end up */
static inline M3 mat3(Q q) {
	float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z, xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
	float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2, wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
	return {{1 - (yy + zz), xy + wz, xz - wy}, {xy - wz, 1 - (xx + zz), yz + wx}, {xz + wy, yz - wx, 1 - (xx + yy)}};
}
static inline V3 operator*(const M3 &m, V3 v) {
	return {m.x.x * v.x + m.y.x * v.y + m.z.x * v.z, m.x.y * v.x + m.y.y * v.y + m.z.y * v.z, m.x.z * v.x + m.y.z * v.y + m.z.z * v.z};
}

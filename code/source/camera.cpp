#include <initializer_list>
#include "camera.h"
#include "alive.h"
#include "arena.h"
#include "finisher.h"
#include "post.h"
#include "profile.h"
#include "react.h"
#include "world.h"
Scene scene; Lead lead[2];
bool fxWall(V3 a, V3 b, V3 &at, V3 &n);
static float ease(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
static float turn(float a) { while (a > (float)M_PI) a -= 2 * (float)M_PI; while (a < -(float)M_PI) a += 2 * (float)M_PI; return a; }
/* follows without a jolt and without swinging over; T: about how long it takes */
static float follow(float x, float to, float &v, float T, float dt) {
	float w = 2 / T, q = w * dt, e = 1 / (1 + q + .48f * q * q + .235f * q * q * q), c = x - to, h = (v + w * c) * dt; v = (v - w * h) * e; return to + (c + h) * e;
}
static V3 follow(V3 x, V3 to, V3 &v, float T, float dt) { return {follow(x.x, to.x, v.x, T, dt), follow(x.y, to.y, v.y, T, dt), follow(x.z, to.z, v.z, T, dt)}; }

/* a kill, a finisher, the end of a player, the round of the winner: a second camera that takes over by k */
enum { NO_SHOT, KILL_SHOT, FINISH_SHOT, DEATH_SHOT, WINNER_SHOT };
struct Eye {
	bool known; V3 base, baseV; float yaw, yawV, lean, leanV, crowd, crowdV, far, farV, tall, tallV, wall = 1, tight, tightV, hip = 1, hipV, hipTo = 1, over, overV, fov, fovV, punch, high, highV; V3 off, fly;
	int shot; float k, t, dur, side, spin; int whom; V3 mid, along, eye, at; float fov2;
};
static struct { V3 eye, right, up; float k; } view[2];
static Eye eyes[2]; static u32 seen; static bool heard;
bool cameraInside(int s) { return game.side[s].first && fighters[s].state != DOWN && eyes[s].k < .02f; }
bool cameraShot(int s) { return (eyes[s].shot == KILL_SHOT || eyes[s].shot == FINISH_SHOT) && eyes[s].k > .3f; }
void cameraReset() { for (auto &e : eyes) e.known = false, e.shot = NO_SHOT, e.k = 0, e.off = e.fly = v3(0, 0, 0); }
static bool person(int i) { return i >= 0 && i < 2 && fighters[i].player; }
static V3 middle(const Fighter &f) { int b = f.c.body[PELVIS]; return b >= 0 && bodies[b].used ? bodies[b].pos : f.pos + v3(0, .9f, 0); }

V3 cameraBeside(V3 mid, V3 along, float far, float up, float &side) {
	static const float turnBy[3] = {1.35f, 1.0f, 1.8f}; V3 best = mid + v3(0, up, 0); float most = -99, bestSide = 1; along.y = 0; along = len(along) > .01f ? norm(along) : v3(0, 0, -1);
	for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 3; i++) {
		V3 d = rot(rotY(s * turnBy[i]), along), to = mid + d * far; to.y = mid.y + up; V3 e = arenaEye(mid, to); float room = len(v3(e.x - mid.x, 0, e.z - mid.z)) / far, v = room * 2 - i * .12f + (side == s ? .5f : 0);
		for (auto &f : fighters) if (f.state != DOWN) { V3 q = f.pos - mid; q.y = 0; float z = dot(q, d); if (z > .7f && z < far + .3f && len(q - d * z) < .55f) v -= .9f; }        /* somebody stands in the way */
		const V3 across = v3(-d.z, 0, d.x); for (float k : {-.62f, -.36f, .36f, .62f}) { V3 at, n; const V3 q = mid + across * (k * far * room); if (fxWall(e, q, at, n) && len(at - e) < .72f * len(q - e)) v -= .28f; }        /* a tree or a tent fills the edge of the picture */
		if (v > most) { most = v; best = e; bestSide = s; }
	}
	side = bestSide; return best;
}
static void begin(int s, int kind, V3 mid, V3 along, float far, float up, float fov, float dur, float side, int whom) {
	Eye &e = eyes[s]; if (e.shot == kind && e.whom == whom) return;
	if (e.shot > kind && e.k > .1f && kind != WINNER_SHOT) return;
	picMark = kind == KILL_SHOT ? 1 : kind == FINISH_SHOT ? 4 : 5; e.shot = kind; e.t = 0; e.dur = dur; e.whom = whom; e.mid = mid; e.along = along; e.side = side; e.fov2 = fov; e.eye = cameraBeside(mid, along, far * (game.split ? 1.25f : 1), up, e.side); e.at = mid; e.spin = 0;
}
static bool nobodyLeft() { for (auto &f : fighters) if (alive(f) && f.team == TEAM_ENEMY) return false; return true; }
static bool last(int whom) { return game.versus || (whom >= 0 && fighters[whom].team == TEAM_ENEMY && (game.mode == G_OPEN ? arenaClear() : nobodyLeft())); }
static void events_() {
	if (!heard) { heard = true; seen = eventN; }
	const float shake = profile.set.shake / 10.f;
	while (const Event *q = eventNext(seen)) {
		const int a = person(q->who) ? q->who : -1, d = person(q->whom) ? q->whom : -1; auto in = [&](float x) { if (a >= 0) eyes[a].punch = fmaxf(eyes[a].punch, x); };
		auto quake = [&](V3 at, float power, float reach) { for (int s = 0; s < 2; s++) if (person(s)) { float k = power * clampf(1 - len(fighters[s].pos - at) / reach, 0, 1) * shake; eyes[s].fly += v3(rnd2() * .4f, -k, rnd2() * .4f); } };
		switch (q->type) {
		case E_HIT: if (q->power > 5) in(clampf((q->power - 4) * .4f, 0, 3)); break;
		case E_LIMB: case E_HEAD: case E_HALF: case E_CRIT: in(5); break;
		case E_PARRY: if (d >= 0) eyes[d].punch = fmaxf(eyes[d].punch, 3); break;
		case E_PERFECT: in(5); break;
		case E_BOOM: quake(q->at, 2.2f, 10); break;
		case E_LAND: if (q->n == LAND_BODY && q->power > 1.5f) quake(q->at, .35f, 4); break;
		case E_STEP: if (q->who >= 0 && fighters[q->who].c.size > 1.2f) quake(q->at, .9f * (fighters[q->who].c.size - .8f), 6); break;
		case E_PHASE: quake(q->at, 1.2f, 14); break;
		case E_KILL:
			if (a >= 0 && q->whom >= 0 && a != q->whom && last(q->whom)) { const Fighter &A = fighters[a], &D = fighters[q->whom]; V3 m = (middle(A) + middle(D)) * .5f, al = D.pos - A.pos; if (len(al) < 4) begin(a, KILL_SHOT, m, al, 3.0f, .35f, 42, 1.5f, 1, q->whom); } break;
		case E_FINISH: if (a >= 0 && q->whom >= 0) { const Fighter &A = fighters[a], &D = fighters[q->whom]; begin(a, FINISH_SHOT, (middle(A) + middle(D)) * .5f, D.pos - A.pos, 3.0f, .4f, 42, 9, 0, q->whom); } break;
		case E_FINISHED: in(6); break;
		case E_ROUND: if (q->n == R_READY || (q->n == R_FIGHT && game.mode == G_OPEN)) cameraReset(); break;       /* a new fight does not begin with a flight from the last one */
		default: break;
		}
	}
}
static bool finishing(int s) { return finishers[s].on; }
void cameraStep(float dt) {
	events_();
	for (int s = 0; s < 2; s++) {
		Eye &e = eyes[s]; const Fighter &v = fighters[s]; if (!v.player) { e.shot = NO_SHOT; e.k = 0; continue; }
		if (v.state != ALIVE && e.shot != DEATH_SHOT && e.shot != KILL_SHOT) { V3 F = rot(rotY(v.yaw), v3(0, 0, -1)); begin(s, DEATH_SHOT, middle(v), F, 2.9f, 1.7f, 46, 1e9f, e.side, -1); }
		if (v.state == ALIVE && e.shot == DEATH_SHOT) e.shot = NO_SHOT;
		const bool won = v.state == ALIVE && (game.versus ? game.state == (s == SLOT_RED ? R_WON : R_LOST) : game.state == R_WON);
		if (won && game.t > 1.5f && e.shot != WINNER_SHOT && e.shot != FINISH_SHOT) {
			e.shot = WINNER_SHOT; picMark = 6; e.t = 0; e.dur = 1e9f; e.whom = -1; e.side = 1; float most = -1; const V3 m = middle(v) + v3(0, .32f, 0);         /* begins where there is most room, best a little beside his face */
			if (!game.side[s].first && len(view[s].eye - m) < 5) { const V3 c = view[s].eye - m; e.spin = atan2f(-c.x, -c.z); if (arenaRoom(m, m + rot(rotY(e.spin - .5f), v3(0, 0, -2.5f))) > arenaRoom(m, m + rot(rotY(e.spin + .5f), v3(0, 0, -2.5f))) + .1f) e.side = -1; }     /* from where he is seen now, round to his face */
			else for (int i = 0; i < 8; i++) { const float a = i * .785f, room = fminf(1, arenaRoom(m, m + rot(rotY(v.yaw + a), v3(0, 0, -2.5f)))) + .25f * cosf(a - .6f); if (room > most) { most = room; e.spin = v.yaw + a; } }
		}
		if (!won && e.shot == WINNER_SHOT) e.shot = NO_SHOT;
		e.t += dt; if (e.shot == FINISH_SHOT && !finishing(s) && e.t > .3f && e.dur > 8) e.dur = e.t + .35f;
		if (e.shot && e.t > e.dur) e.shot = NO_SHOT;
		const float fast = game.side[s].first ? 99 : e.shot == KILL_SHOT || e.shot == FINISH_SHOT ? 6 : e.shot ? 1.1f : 3.2f;      /* out of his own eyes: a cut, not a flight through his head */ e.k = clampf(e.k + (e.shot ? dt : -dt) * fast, 0, 1);
		if (!e.shot) continue;
		/* the shot itself */
		if (e.shot == WINNER_SHOT) {
			const V3 m = middle(v) + v3(0, .32f, 0); const float far = game.split ? 3.0f : 2.5f; auto away = [&](float a) { return m + rot(rotY(a), v3(0, 0, -1)) * far + v3(0, .15f + .25f * sinf(e.t * .3f), 0); };
			if (arenaRoom(m, away(e.spin + e.side * .35f)) < .62f && arenaRoom(m, away(e.spin - e.side * .35f)) > .7f) e.side = -e.side;        /* a wall ahead: round the other way */
			e.spin += e.side * dt * (.42f + (game.side[s].first ? 0 : 1.3f * clampf(1 - e.t / 2.2f, 0, 1))); const V3 p = arenaEye(m, away(e.spin)); if (e.t < .05f) { e.eye = p; e.at = m; } e.eye = lerp(e.eye, p, .06f); e.at = lerp(e.at, m, .1f); e.fov2 = game.split ? 52 : 44;
		} else if (e.shot == DEATH_SHOT) {
			V3 m = middle(v), d = e.eye - m; d.y = 0; e.at = lerp(e.at, m + v3(0, .1f, 0), .06f); V3 to = m + rot(rotY(dt * .22f), len(d) > .1f ? norm(d) : v3(0, 0, 1)) * (2.4f + fminf(e.t, 6) * .12f); to.y = 1.5f + fminf(e.t, 7) * .16f; e.eye = lerp(e.eye, arenaEye(m, to), .08f);
		} else {
			V3 m = e.whom >= 0 && fighters[e.whom].state != DOWN && len(fighters[e.whom].pos - v.pos) < 5 ? (middle(v) + middle(fighters[e.whom])) * .5f : e.mid; m.y = clampf(m.y, .75f, 1.25f); e.mid = lerp(e.mid, m, .08f); e.at = lerp(e.at, e.mid + v3(0, .16f, 0), .15f);
			V3 d = e.eye - e.mid; float y = e.eye.y; d.y = 0; d = rot(rotY(-e.side * dt * .20f), d) * (1 - dt * .10f); V3 to = e.mid + d; to.y = y - dt * .10f; e.eye = arenaEye(e.mid, to);
		}
	}
	if (game.state == R_WON && game.t < 9) game.excite = fmaxf(game.excite, .95f);      /* on their feet for the winner */
}
/* somebody stands between the lens and the player: how much higher the lens has to be to look over his head */
static float behindWhom(int s, V3 eye, V3 base) {
	V3 d = base - eye; d.y = 0; const float l = len(d); float rise = 0; if (l < .8f) return 0;
	for (auto &f : fighters) if (f.id != s && f.state == ALIVE && f.fallen <= 0) {
		V3 g = f.pos - eye; g.y = 0; const float z = dot(g, d) / l, off = len(g - d * (z / l)), t = z / l; if (z < .1f || z > l - .4f) continue;
		rise = fmaxf(rise, ((1.86f * f.c.size - 1.15f * t) / (1 - t) - eye.y) * clampf((.52f * f.c.size - off) / .2f, 0, 1));
	}
	return rise;
}
/* the last word: nothing between his head and the lens, whatever moved it */
static V3 cameraFree(V3 head, V3 eye) { V3 at, n, d = eye - head; const float l = len(d); if (l < .05f || !fxWall(head, eye + d * (.14f / l), at, n)) return eye; return head + d * clampf((len(at - head) - .14f) / l, .1f, 1); }
/* what stands round the player: how many, how far to the side, how tall */
static void crowd(const Fighter &v, Eye &e, float dt) {
	float n = 0, sum = 0, tall = 0; const Fighter *T = targetOf(v);
	for (auto &f : fighters) if (alive(f) && hostile(f, v)) {
		V3 d = f.pos - v.pos; d.y = 0; float r = len(d), w = clampf(1.5f - r / 5.5f, 0, 1), a = turn(atan2f(-d.x, -d.z) - v.yaw); n += w; tall = fmaxf(tall, w * (f.c.size - 1)); if (fabsf(a) < 2.0f) sum += w * clampf(a, -1.2f, 1.2f);
	}
	e.crowd = follow(e.crowd, clampf((n - 1) / 3.2f, 0, 1), e.crowdV, .9f, dt); e.lean = follow(e.lean, clampf(sum / (1 + n) * .55f, -.28f, .28f) * (game.split ? .5f : 1), e.leanV, .55f, dt); e.tall = follow(e.tall, clampf(tall, 0, .8f), e.tallV, .7f, dt);
	float r = T ? len(v3(T->pos.x - v.pos.x, 0, T->pos.z - v.pos.z)) : 2.4f; e.far = follow(e.far, clampf(r * .55f, 1.0f, 2.3f), e.farV, .35f, dt); e.high = follow(e.high, T && T->fallen > 0 ? -.22f : 0, e.highV, .5f, dt);
}
bool worldPoint(int s, V3 p, float &x, float &y) {
	const auto &c = view[s & 1]; V3 d = p - c.eye; float z = dot(d, cross(c.up, c.right)); if (z < .1f) return false;
	x = 320 + dot(d, c.right) * c.k / z; y = 240 - dot(d, c.up) * c.k / z; return true;
}
void cameraPut(int s) {
	const Fighter &v = fighters[s]; Eye &e = eyes[s]; Side &d = game.side[s]; const bool split = game.split, first = d.first && v.state != DOWN; const float dt = 1 / 60.f, set = profile.set.shake / 10.f;
	const V3 stand = v.pos - v3(0, v.drop * .85f, 0);
	if (!e.known || len(v3(stand.x - e.base.x, 0, stand.z - e.base.z)) > 3) { e.known = true; e.base = stand; e.yaw = v.yaw; e.baseV = v3(0, 0, 0); e.yawV = e.lean = e.leanV = e.crowd = e.crowdV = e.farV = e.fovV = 0; e.far = 1.3f; e.fov = 50; e.wall = e.hip = e.hipTo = 1; e.tight = e.tightV = e.hipV = e.over = e.overV = 0; }
	crowd(v, e, dt); e.base = follow(e.base, stand, e.baseV, first ? .02f : .10f, dt); float to = e.yaw + turn(v.yaw - e.yaw); e.yaw = follow(e.yaw, to, e.yawV, first ? .07f : .17f, dt);
	V3 eye, at; float fov;
	if (first) {
		V3 F = rot(rotY(e.yaw + e.lean * .35f), v3(0, 0, -1)); float bob = v.walk; eye = e.base + v3(0, 1.66f * v.c.size, 0) + F * .05f + v3(0, .010f * sinf(bob * 2), 0); at = e.base + F * clampf(e.far * 1.5f, 1.5f, 3) + v3(0, 1.22f + e.high + 1.1f * e.tall, 0); fov = split ? 74 : 64;
	} else {
		const float a = e.yaw + e.lean * .6f, n = e.crowd, run = v.locked ? 0 : clampf(v.run, 0, 1); V3 F = rot(rotY(a), v3(0, 0, -1)), R = rot(rotY(a), v3(1, 0, 0)), L = rot(rotY(e.yaw + e.lean), v3(0, 0, -1));
		const float back = 1.75f + .95f * n + 2.0f * e.tall + .25f * run, up = (split ? 2.18f : 2.05f) + .62f * n + .25f * e.tall, out = (split ? .74f : 1.08f) - .10f * n;
		/* a wall behind him: the camera comes to his side instead of climbing on his shoulders; a pillar on the right: over the left one */
		auto place = [&](float hip) { return e.base - F * lerpf(back, split ? .85f : .75f, e.tight) + R * (hip * lerpf(out, split ? .95f : 1.3f, e.tight)) + v3(0, up, 0); };
		e.tight = follow(e.tight, clampf((1 - arenaRoom(e.base, e.base - F * back + v3(0, up, 0))) * 1.7f, 0, 1), e.tightV, .30f, dt);
		{ const Fighter *T = targetOf(v); auto lost = [&](float hip) { V3 a, b; return T && T->state == ALIVE && fxWall(arenaEye(e.base, place(hip)), T->pos + v3(0, 1.3f * T->c.size, 0), a, b) ? .4f : 0; };      /* he shall see his enemy */
		  auto way = [&](float hip) { return behindWhom(s, place(hip), e.base) > .1f ? .22f : 0; };
		  const float r = arenaRoom(e.base, place(1)) + (e.hipTo > 0 ? .16f : .10f) - lost(1) - way(1), l = arenaRoom(e.base, place(-1)) + (e.hipTo < 0 ? .16f : 0) - lost(-1) - way(-1); if (r < .95f || e.hipTo < 0) e.hipTo = r >= l ? 1 : -1; } e.hip = follow(e.hip, e.hipTo, e.hipV, .40f, dt);
		eye = place(e.hip); at = e.base + L * (e.far + .35f * n) + R * ((split ? .12f : .20f) * e.hip * (1 - e.tight)) + v3(0, 1.03f - .08f * n + .50f * e.tall + e.high, 0); fov = (split ? 60 : 50) + 4 * n + 4 * run + 5 * e.tight;
		/* not inside of a wall, quickly in and softly out again; close to his back it looks over his head */
		const float k = arenaRoom(e.base, eye); e.wall += (k - e.wall) * (k < e.wall ? .45f : .05f); const float w = fminf(e.wall, k + .12f); V3 q = eye - e.base; eye.x = e.base.x + q.x * w; eye.z = e.base.z + q.z * w; eye.y += clampf(.75f - w * len(v3(q.x, 0, q.z)), 0, .75f) * .7f;
		e.over = follow(e.over, clampf(behindWhom(s, eye, e.base), 0, 1.15f), e.overV, .32f, dt); eye.y += e.over;
		for (auto &f : fighters) if (f.id != s && f.state == ALIVE) { V3 g = f.pos - eye; g.y = 0; float r = len(g); if (r < .75f) eye.y = fmaxf(eye.y, lerpf(2.45f * f.c.size, eye.y, clampf(r / .75f, 0, 1))); }      /* nobody's back fills the picture */
		eye = cameraFree(e.base + v3(0, 1.45f, 0), eye);
	}
	/* he looks at the ground, or up */
	if (const float g = s < 2 && v.state == ALIVE ? gaze[s].tilt : 0; fabsf(g) > .005f) {
		const V3 F = rot(rotY(e.yaw), v3(0, 0, -1)); const float k = ease(fabsf(g));
		if (g > 0) { at = lerp(at, e.base + F * (first ? .75f : .95f) + v3(0, .05f, 0), k); if (!first) eye = cameraFree(e.base + v3(0, 1.45f, 0), eye + F * (.55f * k) + v3(0, .22f * k, 0)); }
		else at = lerp(at, eye + F * 4 + v3(0, 3.2f, 0), k);
	}
	e.punch = fmaxf(0, e.punch - dt * 13); e.fov = follow(e.fov, fov - e.punch * (first ? 1 : 1.3f), e.fovV, .09f, dt); fov = e.fov;
	/* a blow knocks the picture its own way and a spring brings it back within a quarter of a second; a little shaking on top */
	V3 &kick = kicked[s]; e.fly += kick * ((split ? .8f : 1) * set * 1.4f); kick = v3(0, 0, 0); if (len(e.fly) > 3.4f) e.fly *= 3.4f / len(e.fly);
	for (int i = 0; i < 2; i++) { e.fly += (e.off * -300 - e.fly * 30) * (1 / 120.f); e.off += e.fly * (1 / 120.f); }
	V3 j = v3(rnd2(), rnd2(), 0) * (.010f * d.shake * set), o = j + e.off * (first ? .35f : .8f), l = j + e.off * (first ? .8f : 1.7f);
	if (e.k > 0) { float k = ease(e.k); V3 z = v3(0, k * (1 - k) * .5f, 0); at = lerp(at, e.at, k); eye = cameraFree(at, lerp(eye, e.eye, k) + z); fov = lerpf(fov, e.fov2 + (split ? 8 : 0), k); }
	if (lead[s].k > 0) { const Lead &L = lead[s]; float k = ease(L.k); eye = lerp(eye, L.eye, k); at = lerp(at, L.at, k); fov = lerpf(fov, L.fov, k); }
	gfxCamera(eye + o, at + l, fov); view[s] = {camPos, camRight, camUp, 240 / tanf(fov * (float)M_PI / 360)}; gfxFog(fogNear, fogFar, FOG_COL);
	reactPost(s, v.state != ALIVE, v.blood);
}

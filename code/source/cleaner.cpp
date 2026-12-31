/* The man who cleans up, see cleaner.h */
#include "cleaner.h"
#include "arena.h"
#include "alive.h"
#include "fx.h"
#include "heart.h"
#include "items.h"
#include "mind.h"
#include "place.h"
#include "rules.h"
#include "sound.h"
#include <string.h>
#pragma weak arena
CleanCount cleanCount;
enum { CL_LOOK, CL_GO, CL_TAKE, CL_DRAG, CL_SWEEP, CL_LEAVE };
static struct { int id = -1; u8 st = CL_LOOK; bool drag = false; float t = 0, all = 0, jam = 0, next = 0, guard = 0, quiet = 0; V3 at = {0, 0, 0}, home = {0, 0, 0}, was = {0, 0, 0}; s16 body = -1; u16 serial = 0, skip = 0; int knocks = 0, done = 0, line = 0, dead = 0; float cool[MAXF] = {}; } C;
static Foe man;
int cleaner() { return C.id; }
static bool called;                                                  /* by a test: he comes for less, too */
static float wanted;                                                 /* only where wave follows wave: those two ask for him in every step */
void cleanerWanted() { wanted = .5f; }
void cleanerReset() { called = false; C = {}; C.next = 6; wanted = 0; }
static const int MESS = 50;                                          /* loose pieces on the ground before he comes; a whole body has eleven */
static const float REST = 100;                                        /* seconds before he comes again, however it looks: he is a guest, not a part of every wave */
static const float SHIFT = 18;                                       /* seconds the others wait for him */
bool cleanerHolds() { return C.id >= 0 && C.st != CL_LEAVE && C.all < SHIFT; }
void cleanerCall() { C.next = 0; called = true; }

/* ---- what he says. Dry, never angry */
struct OldWord { const char *key, *text; };
static const OldWord hello[] = {{"o01", "Look at this. Just look at it."}, {"o02", "I did this floor an hour ago."}, {"o03", "Don't mind me."}},
	works[] = {{"o04", "Mind the broom."}, {"o05", "I'm working."}, {"o06", "Your elbow's too high."}, {"o07", "No."}, {"o08", "I swept for kings, boy."}, {"o09", "Finished? I'm not."}},
	disarm_[] = {{"o10", "Pick that up. I'm not your mother."}}, thrown_[] = {{"o11", "You dropped this."}}, chat[] = {{"o14", "You made this. I only live in it."}, {"o15", "Nobody ever thanks the broom."}, {"o16", "I knew this one. Good boots."}, {"o22", "You're bleeding on the clean bit."}, {"o17", "Blood's easy. It's the teeth."}, {"o20", "Lift your feet."}, {"o18", "Forty years, and not one clean day."}, {"o19", "That one still owed me a copper."}, {"o21", "They all look the same from down here."}}, hurry[] = {{"o23", "Hold the gate! I'm not done!"}},
	bye[] = {{"o12", "Try to keep it clean."}, {"o13", "Same again tomorrow, I suppose."}};
template <int N> static void speak(Fighter &A, const OldWord (&l)[N], bool must = false) {
	if (C.quiet > 0 && !must) return; const auto &w = l[C.line++ % N]; const float s = voiceLine(w.key, A.pos + v3(0, 1.6f, 0), A.id); shout(A, w.text, fmaxf(s + .3f, 2.2f), s > 0 ? -2 : V_BREATH); C.quiet = fmaxf(s, 2) + 1.2f;
}

/* ---- the dead: everything that hangs together */
static int whole(int i, int *all, bool &trunk) {
	int n = 1; all[0] = i; trunk = false;
	for (int k = 0; k < n; k++) { trunk |= bodies[all[k]].bone == PELVIS || bodies[all[k]].bone == CHEST; for (auto &j : joints) if (j.used && (j.a == all[k] || j.b == all[k])) { const int o = j.a == all[k] ? j.b : j.a; bool known = false; for (int q = 0; q < n; q++) known |= all[q] == o; if (!known && n < 16) all[n++] = o; } }
	return n;
}
static bool rubbish(int i) { const Body &b = bodies[i]; return b.used && b.owner == OWN_LOOSE && !b.hidden && b.fade <= 0 && b.bone >= PELVIS && b.bone <= SHIN_R && (b.asleep || (b.age > 3 && len(b.v) < .5f)) && b.pos.y < .8f; }
static float playerNear(V3 p) { float d = 99; for (int s = 0; s < 2; s++) if (fighters[s].player && fighters[s].state == ALIVE) d = fminf(d, flat(fighters[s].pos - p)); return d; }
static int nextPiece(V3 from) {
	int best = -1; float b = 99; for (int i = 0; i < MAXBODY; i++) { if (!rubbish(i) || bodies[i].serial == C.skip || playerNear(bodies[i].pos) < 1.7f) continue; const float d = flat(bodies[i].pos - from) - (bodies[i].bone <= CHEST ? 1.5f : 0); if (d < b) { b = d; best = i; } } return best;
}
static bool valid() { return C.body >= 0 && bodies[C.body].used && bodies[C.body].serial == C.serial && bodies[C.body].owner == OWN_LOOSE; }
static void away() { int all[16]; bool trunk; const int n = whole(C.body, all, trunk); for (int k = 0; k < n; k++) bodyFree(all[k]); C.body = -1; }

/* ---- nothing gets through */
static void met(Fighter &A, V3 at) { C.at = at; C.guard = .34f; cleanCount.parries++; }
static void parries(Fighter &A, float dt) {
	const float tall = 1.8f * A.c.size;
	for (auto &B : fighters) {
		C.cool[B.id] -= dt; if (B.id == A.id || B.state != ALIVE || B.fallen > 0 || C.cool[B.id] > 0) continue; const Weapon &W = weapons[B.weapon]; const V3 f = rot(B.q, v3(0, 0, -1)); if (flat(B.pos - A.pos) > W.z1 + 1.6f) continue;
		bool hit = false; V3 at; float sp = 0; for (float u : {0.f, .35f, .6f, .8f, 1.f}) { const V3 p = B.hand + f * (W.z1 * u); if (p.y > tall + .1f || flat(p - A.pos) > .58f) continue; const float v = len(cross(B.w, p - B.hand) + B.vel); if (!hit || v > sp) { sp = v; at = p; } hit = true; }
		if (B.kick > .06f && B.kick < .30f && flat(B.pos - A.pos) < 1.35f && aside(B, A.pos) < .8f) { /* a boot meets the handle too */
			C.cool[B.id] = .6f; met(A, B.pos + facing(B) * .7f + v3(0, .8f, 0)); playAt(S_BONK, C.at, .8f, .9f); B.push = norm(v3(B.pos.x - A.pos.x, 0, B.pos.z - A.pos.z)) * 3.2f; acts[B.id].buckle = 1; buzz(B, .15f); if (B.player) speak(A, works); continue; }
		if (!hit || (sp < 3 && !B.player)) continue; V3 out = B.pos - A.pos; out.y = 0; out = len(out) > .05f ? norm(out) : facing(A);
		at = v3(A.pos.x, at.y, A.pos.z) + norm(v3(at.x - A.pos.x, 0, at.z - A.pos.z) + out * .2f) * .5f; const bool hard = sp > 3.2f; C.cool[B.id] = hard ? .28f : .4f; met(A, at);
		playAt(S_BONK, at, hard ? .9f : .35f, 1.15f + .2f * rnd()); if (hard) { playAt(W.kind == K_BLUNT ? S_BONK : S_CLANG, at, .7f, 1.2f + .2f * rnd()); sparks(at, 7); game.hitstop = fmaxf(game.hitstop, .02f); }
		B.blocked = true; B.bounce = hard ? .38f : .1f; B.stuck = hard ? .16f : .06f; B.w = B.w * -.3f; B.arc = 0; B.push += out * (hard ? 1.6f : .8f); jolt(B, hard ? .6f : .15f); buzz(B, hard ? .14f : .05f);
		if (!B.player) { if (hard) stagger(B, .5f); continue; } if (!hard) continue;
		if (++C.knocks % 9 == 0 && B.weapon != W_FIST) { dropWeapon(B, rightOf(B) * (rnd2() * 1.5f) + v3(0, 4.6f, 0)); play(S_GASP, .7f); cleanCount.disarms++; say(B, "DISARMED BY A BROOM", SAY_BAD); speak(A, disarm_, true); }
		else speak(A, works);
	}
	for (auto &t : items) { /* and what flies goes back to whoever threw it */
		if (t.mode != IT_FLIES || t.by == A.id) continue; const V3 d = A.pos + v3(0, 1.1f, 0) - t.pos; if (len(d) > 1.25f || dot(d, t.v) <= 0) continue;
		const int by = t.by; V3 v = t.v * -.6f; if (by >= 0 && by < MAXF && fighters[by].state == ALIVE) v = aimThrow(t.pos, fighters[by].pos + v3(0, 1.15f, 0), fighters[by].vel * .5f, clampf(len(t.v) * .8f, 7, 13), 9.8f);
		t.v = v; t.by = A.id; t.team = TEAM_OTHER; t.age = 0; t.home = false; t.warned = false; met(A, t.pos); playAt(S_BONK, t.pos, 1, 1.1f); cleanCount.returned++; if (by >= 0 && by < 2 && fighters[by].player) speak(A, thrown_);
	}
}

/* ---- his work */
static void turnTo(Fighter &A, Wish &w, V3 d) { d.y = 0; w.face = false; if (len(d) < .05f) { w.yaw = 0; return; } float a = atan2f(-d.x, -d.z) - A.yaw; while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; w.yaw = clampf(a * 6, -6, 6); }
static void walk(Fighter &A, Mind &m, Wish &w, V3 to, float speed) { const V3 way = placeWay(A.pos, to); mindWalk(A, m, w, way, speed); w.run = 0; turnTo(A, w, way - A.pos); }
static void to(int st) { C.st = st; C.t = C.jam = 0; }
static void brainCleaner(Fighter &A, Fighter *, Mind &m, Wish &w, float dt) {
	m.st = M_GUARD; m.token = false; w.face = false; w.ix = w.iy = w.yaw = 0; w.f = norm(v3(.22f, -.80f, -.55f)); w.rate = fminf(1, 8 * dt); Act &X = acts[A.id]; C.t += dt; C.all += dt; const bool moves = C.st == CL_GO || C.st == CL_DRAG || C.st == CL_LEAVE;
	if (moves) C.jam = flat(A.pos - C.was) < .25f * dt ? C.jam + dt : fmaxf(0, C.jam - dt); C.was = A.pos;
	/* who comes near hears something */
	if (C.quiet < -7 && C.st != CL_LEAVE && playerNear(A.pos) < 3.2f) speak(A, chat);
	{ int foes_ = 0; for (auto &f : fighters) foes_ += f.state == ALIVE && f.team == TEAM_ENEMY; if (foes_ && C.st != CL_LEAVE && C.st != CL_DRAG) { speak(A, hurry, true); to(CL_LEAVE); } }
	switch (C.st) {
	case CL_LOOK: { const int i = C.done >= 30 || C.all > SHIFT ? -1 : nextPiece(A.pos); if (i < 0) { speak(A, bye); to(CL_LEAVE); break; } C.body = i; C.serial = bodies[i].serial; to(CL_GO); break; }
	case CL_GO: if (!valid()) { to(CL_LOOK); break; } walk(A, m, w, bodies[C.body].pos, 2.1f); if (flat(bodies[C.body].pos - A.pos) < .75f) to(CL_TAKE); else if (C.jam > 2.5f || C.t > 14) { C.skip = C.serial; to(CL_LOOK); } break;
	case CL_TAKE: if (!valid()) { to(CL_LOOK); break; } turnTo(A, w, bodies[C.body].pos - A.pos); X.lean = lerpf(X.lean, .75f, .2f); X.handL = bodies[C.body].pos; X.holdL = fminf(1, C.t * 3); if (C.t < .5f) break; {
			int all[16]; const int n = whole(C.body, all, C.drag); playAt(S_CLOTH, A.pos, .6f, .9f);
			if (C.drag && C.dead++) { C.drag = false; cleanCount.corpses++; }      /* only the first goes the long way */
			if (!C.drag) { const V3 at = bodies[C.body].pos; dust(at, 3, .5f); away(); C.done++; cleanCount.pieces++; for (int i = 0; i < MAXBODY; i++) if (rubbish(i) && bodies[i].bone > CHEST && flat(bodies[i].pos - at) < 1.7f) { bool on = false; for (auto &j : joints) on |= j.used && (j.a == i || j.b == i); if (!on) { bodyFree(i); cleanCount.pieces++; } } to(CL_SWEEP); break; }
			/* by the ankle, if there is one */
			int g = -1; for (int k = 0; k < n; k++) if (const int b = bodies[all[k]].bone; b >= THIGH_L && b <= SHIN_R && bodies[all[k]].gen < 2 && (g < 0 || b > bodies[g].bone)) g = all[k]; for (int k = 0; k < n && g < 0; k++) if (bodies[all[k]].bone >= UARM_L) g = all[k]; if (g >= 0) { C.body = g; C.serial = bodies[g].serial; } to(CL_DRAG); } break;
	case CL_DRAG: { if (!valid()) { to(CL_LOOK); break; } walk(A, m, w, C.home, 1.7f); int all[16]; bool trunk; const int n = whole(C.body, all, trunk); Body &b = bodies[C.body]; const V3 back = A.pos - facing(A) * .55f - rightOf(A) * .22f + v3(0, .50f, 0); V3 v = (back - b.pos) * 9; if (const float l = len(v); l > 4) v *= 4 / l;
		for (int k = 0; k < n; k++) { Body &o = bodies[all[k]]; o.asleep = false; o.still = 0; o.hold = 6; if (all[k] != C.body && flat(o.pos - A.pos) > 1.2f && o.pos.y < .35f) o.v = lerp(o.v, v3(A.vel.x, o.v.y, A.vel.z), fminf(1, 5 * dt)); } b.v = v; X.handL = b.pos + v3(0, .05f, 0); X.holdL = 1; X.lean = lerpf(X.lean, .22f, .1f); X.nod = lerpf(X.nod, .15f, .1f); if (rnd() < dt * 2) dust(b.pos, 1, .4f);
		if (flat(A.pos - C.home) < .9f) { away(); C.done += 2; cleanCount.corpses++; to(CL_SWEEP); } else if (C.jam > 2.5f || C.t > 12 || flat(b.pos - A.pos) > 2.6f) { C.skip = C.serial; to(CL_LOOK); } break; }
	case CL_SWEEP: w.f = norm(v3(.65f * sinf(C.t * 5), -.85f, -.65f)); X.lean = lerpf(X.lean, .28f, .15f); X.nod = lerpf(X.nod, .25f, .15f); w.iy = .22f; if (rnd() < dt * 5) dust(A.pos + facing(A) * .9f, 1, .5f); if (C.t > .7f) to(CL_LOOK); break;
	case CL_LEAVE: walk(A, m, w, C.home, 1.8f); if (flat(A.pos - C.home) < .8f || C.t > 16 || (C.jam > 4 && playerNear(A.pos) > 4)) { dust(A.pos, 3, .5f); fighterGone(A.id); C.id = -1; C.next = REST; cleanCount.left++; cleanCount.longest = fmaxf(cleanCount.longest, C.all); return; } break;
	}
	if ((C.guard -= dt) > 0) { const V3 d = C.at - (A.pos + v3(0, 1.05f, 0)); w.f = norm(rot(conj(rotY(A.yaw)), norm(d)) + v3(0, .15f, 0)); w.rate = 1; X.lean = 0; }
}
static bool open_() { return (aliveAll || wanted > 0) && game.mode == G_OPEN && game.state == R_FIGHT && !game.stand && !drill.on && heartOn() && !(&arena && arena.rooms) && placeGates() > 0; }
void cleanerStep(float dt) {
	C.quiet -= dt; wanted -= dt; if (C.id >= 0 && (fighters[C.id].type != &man || fighters[C.id].state != ALIVE)) { C.id = -1; C.next = 25; }
	if (C.id >= 0) { Fighter &A = fighters[C.id]; A.safe = 1; A.blood = A.stamina = 1; if (A.status[ST_BURN] > 0 || A.status[ST_SLOW] > 0) clearStatus(A); parries(A, dt); return; }
	if ((C.next -= dt) > 0 || !open_()) return; C.next = .4f;
	int n = 0, m2 = 0, room = 0, foes_ = 0; V3 mid = v3(0, 0, 0); bool boss = false; for (int i = 0; i < MAXBODY; i++) if (rubbish(i)) { m2++; mid += bodies[i].pos; bool on = false; for (auto &j : joints) on |= j.used && (j.a == i || j.b == i); n += bodies[i].bone == CHEST ? 3 : on ? 0 : 1; } for (auto &f : fighters) { room += f.state == DOWN; foes_ += f.state == ALIVE && f.team == TEAM_ENEMY; boss |= f.state == ALIVE && f.type && f.type->flags & FB_BOSS && !f.player; }
	/* only when it is really a mess: about five bodies, or the same in pieces. Where drawing is eased (speed.cpp) fewer may lie there, so he comes sooner */
	if (!called && m2 < (bodyMost * 2 / 3 < MESS ? bodyMost * 2 / 3 : MESS)) return;
	if (n < 4 || room < 2 || foes_ || boss) return; mid *= 1.f / m2;
	int g = -1; float best = 99, yaw = 0; for (int i = 0; i < placeGates(); i++) if (!gatesOpen || gatesOpen >> i & 1) { float y; const V3 q = placeClamp(placeGate(i, y), .4f); const float d = flat(q - mid) - fminf(playerNear(q), 5); if (d < best) { best = d; g = i; yaw = y; C.home = q; } } if (g < 0) return;
	man = foes[FOE_PEASANT]; Look &l = man.look; l = Look(); l.build = 0; l.head = 3; l.hair = 0; l.beard = 3; l.skin = {222, 176, 146, 255}; l.hairC = {196, 190, 180, 255}; l.cloth = {104, 100, 92, 255}; l.trim = {190, 178, 150, 255}; l.trousers = {84, 74, 62, 255}; l.boots = {62, 48, 38, 255}; l.size = .96f;
	memset((void *)&man.kit, 0, sizeof man.kit); man.kit.weapon = W_FIST; man.name = "Old Wendel"; man.vary = 0; man.tribe = TR_NONE; man.flags = 0; man.mercy = 0; man.mods = Mods(); man.mods.flags = MF_BYSTANDER | MF_NOFINISH | MF_STEADY; man.brain = brainCleaner;
	Spawn s; s.type = &man; s.team = TEAM_PLAYER; s.placed = true; s.at = C.home; s.yaw = yaw; const int id = spawn(s); if (id < 0) return;
	const V3 home = C.home; const int line = C.line; C = {}; C.home = home; C.line = line; C.id = id; C.was = home; cleanCount.visits++; speak(fighters[id], hello, true);
}
bool cleanerBroom(Q &q, V3 &at) { if (C.id < 0 || fighters[C.id].state != ALIVE) return false; q = fighters[C.id].q; at = fighters[C.id].hand; return true; }

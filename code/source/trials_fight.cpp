/* Challenges against people: Arrow Wall, Iron Hands, Last Stand. */
#include "trials.h"
#include "input.h"
#include "mind.h"
#include "items.h"
#include "mesh.h"
#include "rules.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ================================================================== Arrow Wall
 * Bowmen at the other end of the bridge. A ring closes where each arrow will be: a clean swing at that moment sends it back to the man who shot it.
 * Nothing kills the player here: an arrow that gets through sticks in him, costs points and breaks the row. */
namespace arrows {
enum { SPOTS = 6 };
static const float FAR = 10.6f;
struct Spot { int lane, who; float x, rest; };                       /* one place of a bowman, who: his number in fighters[], -1 nobody */
static Spot spot[SPOTS]; static int spots, shots[2]; static float next_[2]; static u32 seen; static Foe man[3]; static int last[2]; static bool told;
static struct { bool on; u16 lane; float x, h; } way[MAXITEM];       /* arrows on their way to a player: beside and above his feet */
static struct Order { float draw, all, speed, x, h; bool fire; } order[MAXF];
static V3 back(int s) { return rot(rotY(runs[s].yaw), v3(0, 0, 1)); }
static void loose(Fighter &A, const Order &o) {
	const int s = A.target; if (s < 0 || s > 1) return;
	const V3 from = A.hand + facing(A) * .25f; const int i = itemShoot(A, from, aimThrow(from, ahead(s, o.x, o.h, 0), v3(0, 0, 0), o.speed, 2.5f));
	if (i < 0) return;
	way[i] = {true, (u16)s, o.x, o.h}; if (o.fire) items[i].fx = FX_FIRE;
	playAt(S_BOW, from, 1, .9f + .2f * rnd()); playAt(S_ARROW_FLY, from, .7f);
}
static void bowman(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	Order &o = order[A.id]; for (auto &p : spot) if (p.who == A.id) A.target = p.lane;
	if (A.stagger > 0) { mindBusy(A, D, m, w, dt); return; }
	m.st = M_GUARD; m.enter = 0; w.ix = w.iy = 0; w.rate = fminf(1, 9 * dt); w.e = v3(-1, 0, 0); w.f = norm(v3(-.30f, .25f, -.90f)); if (!D) return;
	if (o.draw > 0) { w.f = norm(v3(-.05f, 1, -.12f)); if ((o.draw -= dt) <= 0) loose(A, o); }
}
static void man_(int k, float delay) { Spot &p = spot[k]; p.rest = delay; p.who = -1; }
void begin() {
	seen = eventN; memset((void *)way, 0, sizeof way); memset((void *)order, 0, sizeof order); shots[0] = shots[1] = 0; next_[0] = next_[1] = .9f; last[0] = last[1] = -1; told = false;
	for (int i = 0; i < 3; i++) { Foe &f = man[i]; f = foes[i == 2 ? FOE_CROSSBOW : FOE_ARCHER]; f.brain = bowman; f.flags = FB_CLASSIC; f.mercy = 0; f.health = .4f; f.mods.flags |= MF_NOFINISH; }
	const V3 to = rot(rotY(me.yaw), v3(0, 0, -1)); stage(placeMid - to * (FAR * .5f), me.yaw, 4.2f);
	trialFov = 46; trialEye = v3(1.30f, 2.45f, -2.0f); trialLook = v3(.30f, 1.15f, 4.5f); spots = 0; for (int n = 0; n < playersN(); n++) for (int k = 0; k < (trialTwo ? 2 : 3); k++) { spot[spots] = {sideOf(n), -1, trialTwo ? k * 1.7f - .85f : (k - 1) * 2.3f, 0}; man_(spots++, .05f * k); }
	director.crowd = 7;
}
static void order_(int s, float later, float k) {                     /* one of the bowmen of this lane draws */
	int can[SPOTS], n = 0; for (int i = 0; i < spots; i++) if (spot[i].lane == s && spot[i].who >= 0 && alive(spot[i].who) && order[spot[i].who].draw <= 0 && i != last[s]) can[n++] = i;
	if (!n) return;
	const int at = can[rand() % n]; last[s] = at; Order &o = order[spot[at].who]; shots[s]++;
	o.fire = shots[s] > 6 && shots[s] % 7 == 0; o.draw = o.all = lerpf(1.05f, .60f, k) + later; o.speed = lerpf(9.5f, 14, k) * (o.fire ? .85f : 1); o.x = clampf(spot[at].x * .14f + rnd2() * .14f, -.45f, .45f); o.h = rnd() < .3f ? 1.58f : 1.22f;
	Fighter &A = fighters[spot[at].who]; A.glint = 1; playAt(S_GLINT, A.pos, .7f, o.fire ? .8f : 1.1f);
}
static void through(int i, int s) {                                   /* nobody stopped it: it sits in him */
	const V3 at = items[i].pos, dir = norm(items[i].v); const bool fire = items[i].fx == FX_FIRE; itemFree(i); way[i].on = false; Fighter &f = fighters[s]; Runner &r = runs[s];
	const int bone = way[i].h > 1.45f ? HEAD : CHEST, b = f.c.body[bone]; const V3 p = b >= 0 ? bodies[b].pos + (at - bodies[b].pos) * .25f : at;
	if (b >= 0) itemStuck(W_ARROW, FX_NONE, b, p - dir * .42f, lookQ(dir, v3(0, 1, 0)));
	bleed(p, dir * -1, 10, 1.6f, .5f); play(S_ARROW_HIT); voice(1, V_HIT, f.pos, s); wobble(f.c, bone, p, dir * 5); game.side[s].shake = 1; inputRumble(game.side[s].pad, .35f);
	if (!trialOn) return;
	award(s, fire ? -30 : -15, ahead(s, 0, 1.9f, 1.0f), "Hit"); chain(s, false); r.miss++;
}
void step(float dt) {
	const float k = clampf(trialT / 60, 0, 1);
	for (int n = 0; n < playersN(); n++) { Fighter &f = fighters[sideOf(n)]; f.stamina = f.blood = 1; f.safe = 1; }
	for (int i = 0; i < spots; i++) { Spot &p = spot[i];
		if (p.who >= 0 && !alive(p.who)) { order[p.who].draw = 0; man_(i, 1.3f); }
		if (p.who < 0 && (p.rest -= dt) <= 0) { Spawn w; w.type = &man[rand() % 3]; w.placed = true; w.at = ahead(p.lane, p.x, 0, FAR); w.yaw = runs[p.lane].yaw + M_PI; p.who = spawn(w); if (p.who >= 0) { order[p.who] = {}; dust(w.at, 8, 1.2f); } } }
	/* who shoots next */
	if (trialOn && trialLeft() > 1.6f) for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); if ((next_[s] -= dt) > 0) continue;
		const bool last_ = trialLeft() < 13, two = last_ || (trialT > 20 && rnd() < .15f + .4f * k); order_(s, 0, k); if (two) order_(s, lerpf(.55f, .42f, k), k); if (last_ && !trialTwo && rnd() < .5f) order_(s, .85f, k);
		next_[s] = lerpf(1.9f, .95f, k) + (two ? .5f : 0); if (!told && last_) { told = true; banner("All of them!", BAD, 1.2f); play(S_HORN, .8f); } }
	/* what is in the air */
	float near_ = 9;
	for (int i = 0; i < MAXITEM; i++) if (way[i].on) {
		Item &t = items[i]; if (t.mode != IT_FLIES || t.weapon != W_ARROW || t.by < 2) { way[i].on = false; continue; }
		const int s = way[i].lane; const float away = dot(t.pos - runs[s].at, back(s) * -1); if (away < .22f) { through(i, s); continue; }
		near_ = fminf(near_, away);
	}
	if (!trialTwo && trialOn && near_ < 3.4f) { game.slow = fminf(game.slow, lerpf(.50f, .75f, k)); game.slowT = .03f; }     /* the last metres take a little longer; the sword does not */
	while (const Event *e = eventNext(seen)) {
		const int s = e->who; if (s < 0 || s > 1 || !trialOn) continue;
		if (e->type == E_DEFLECT && e->n == W_ARROW) { Runner &r = runs[s]; r.hits++; chain(s, true); const u32 q = seen; const Event *b = eventNext(seen); const bool home = b && b->type == E_RETURN; if (!home) seen = q; award(s, (home ? 25 : 10) * factor(s), e->at, home ? "Back" : NULL); inputRumble(game.side[s].pad, .12f); play(S_ARROW_OFF, .8f); }
		else if (e->type == E_THROWN && e->whom > 1 && e->n == W_ARROW) { Fighter &f = fighters[e->whom]; const bool fire = order[e->whom].fire; const V3 at = f.pos + v3(0, 2.0f, 0);
			award(s, (fire ? 40 : 15) * factor(s), at, fire ? "Burn!" : "Got him"); if (fire) { addStatus(f, ST_BURN, 3, s); announce(SAY_BRUTAL, 0); } if (f.state == ALIVE) kill(f, .12f, s, K_BY_IMPALE); playAt(S_CHEER, at, .6f); }
	}
	for (auto &g : game.side) g.msgT = 0;
}
void solid() {
	static MeshId bale = -2, barrel; if (bale == -2) { bale = meshFind("prop/haybale"); barrel = meshFind("prop/barrel"); }
	for (int i = 0; i < spots; i++) { const Spot &p = spot[i]; meshDraw(i & 1 ? barrel : bale, {towards(p.lane) * rotY(i * .3f - .3f), ahead(p.lane, p.x + .55f, 0, FAR - .75f)}, PLAIN, MD_STILL); }
}
void shine(int slot) {
	for (int i = 0; i < MAXITEM; i++) if (way[i].on && items[i].mode == IT_FLIES) {
		const Item &t = items[i]; const int s = way[i].lane; if (trialTwo && s != slot) continue;
		const float sp = fmaxf(4, len(t.v)), away = dot(t.pos - runs[s].at, back(s) * -1) - 1.05f, in = away / sp; const bool fire = t.fx == FX_FIRE; const V3 at = ahead(s, way[i].x, way[i].h, 1.05f);
		beam(t.pos - norm(t.v) * .9f, t.pos, .03f, fire ? Col{255, 120, 30, 255} : Col{210, 190, 150, 255}); drawDrop(t.pos, fire ? .20f : .10f, fire ? Col{255, 110, 20, 255} : Col{200, 180, 140, 255});
		if (in > .95f || in < -.06f) continue;
		const bool now_ = in < .16f; const float u = clampf(1 - in / .95f, 0, 1); const Col c = now_ ? Col{255, 236, 120, 255} : fire ? Col{(u8)(230 * u), (u8)(80 * u), 10, 255} : Col{(u8)(190 * u), (u8)(170 * u), (u8)(130 * u), 255};
		circle(at, .13f, .010f, c); circle(at, .13f + .55f * fmaxf(0, in), now_ ? .035f : .016f, c);
	}
	for (auto &f : fighters) if (f.id > 1 && f.state == ALIVE && order[f.id].draw > 0 && order[f.id].fire) drawDrop(f.hand + v3(0, .1f, 0), .16f, {255, 120, 30, 255});
}
}

/* ================================================================== Iron Hands
 * The instructor strikes in time: a drum for each blow he raises, steel for each blow that is knocked away. He never tires and gets faster. Only parries make a row. */
namespace iron {
enum { FROM_LEFT, FROM_RIGHT, FROM_ABOVE, WAYS };
static struct One { int who, now, queue[4], level; float rest, tell, all, tempo; bool told, open; u32 done; } one[2]; static Foe master_; static Attack list[2][3]; static u32 seen, blows;
static float pace(int s) { return lerpf(2.05f, 1.00f, clampf(one[s].level / 9.f, 0, 1)); }
static int pick(int s, int before) { const int l = one[s].level; if (l < 1) return before == FROM_LEFT ? FROM_RIGHT : FROM_LEFT; int k; do k = rand() % 3; while (k == before && rnd() < .7f); return k; }
static void teacher(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	const int s = A.target == 0 && playersN() > 1 ? 0 : 1; One &o = one[s]; A.stamina = 1; A.blood = 1;
	if (mindBusy(A, D, m, w, dt)) { w.iy = clampf(w.iy, -.4f, .4f); return; }
	if (!D) return;
	mindSee(A, *D, m, dt); mindGuard(A, *D, m, w); const float d = mindDist(A, *D); w.ix = 0; w.iy = clampf((d - 1.55f) * 3, -.8f, .8f);
	w.f = norm(v3(.15f, .55f, -.80f));
	if (o.told || o.rest > 0 || !trialOn) return;
	/* the next one */
	o.now = o.queue[0]; for (int i = 0; i < 3; i++) o.queue[i] = o.queue[i + 1]; o.queue[3] = pick(s, o.queue[2]);
	const float T = pace(s); for (int i = 0; i < 3; i++) { Attack &a = list[s][i]; a.wind = clampf(T * .52f, .42f, 1.05f) / (weapons[A.weapon].wind * master_.wind); a.swing = clampf(T * .80f, .80f, 1.6f); a.rest = clampf(T * .42f, .35f, .8f); }
	m.list = list[s]; m.n = 3; mindStrike(A, *D, m, list[s][o.now]); m.dur = clampf(T * .52f, .42f, 1.05f); o.told = true; o.tell = 0; o.all = m.dur; o.rest = T; o.open = true; play(S_DRUM, .75f, o.now == FROM_LEFT ? 1.0f : o.now == FROM_RIGHT ? 1.25f : 1.55f);
}
void begin() {
	memset((void *)one, 0, sizeof one); seen = eventN; blows = blowN; drill = {}; drill.on = true; drill.foe = D_ATTACK; drill.noShield = true; drill.near = true;
	master_ = foes[FOE_DUELLIST]; Foe &f = master_; f.name = "The Instructor"; f.kit.weapon = W_SWORD; f.kit.shield = f.look.shield = false; f.brain = teacher; f.flags = FB_BOSS | FB_FRONT; f.skill = 0; f.wind = 1; f.speed = 1; f.might = .8f; f.vary = 0; f.mods.flags = MF_STEADY | MF_KEEP | MF_NOFINISH | MF_NOSTUN;
	static const Attack way[3] = {{"Left", SW_RIGHT, 1, 1, 1, 2.6f, 0, 1, .15f, 1, AT_PLAIN, -1, CHEST}, {"Right", SW_LEFT, 1, 1, 1, 2.6f, 0, 1, .15f, 1, AT_PLAIN, -1, CHEST}, {"Above", SW_OVER, 1, 1, 1, 2.6f, 0, 1, .15f, 1, AT_PLAIN, -1, HEAD}};
	for (int s = 0; s < 2; s++) for (int i = 0; i < 3; i++) list[s][i] = way[i];
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); One &o = one[s]; for (int i = 0; i < 4; i++) o.queue[i] = i & 1; o.now = 2; o.rest = .5f; o.who = -1; }
}
static void judge(int s, int what, V3 at) { /* 2 parried, 1 only blocked, 0 hit */
	One &o = one[s]; Runner &r = runs[s]; if (!o.open || !trialOn || (what == 1 && o.tell < o.all)) return;      /* blades that touch while he still winds up are no block: the arrow would be gone before the blow */
	o.open = false; o.done++;
	if (what == 2) { r.hits++; chain(s, true); award(s, 20 * factor(s), at); play(S_PARRY, .9f, 1 + .05f * fminf(8, r.chain % 9)); inputRumble(game.side[s].pad, .15f); }
	else if (what == 1) { award(s, 5, at, "Blocked"); play(S_BLOCK, .8f); chain(s, false); }
	else { award(s, -10, ahead(s, 0, 1.9f, .7f), "Hit"); chain(s, false); r.miss++; voice(1, V_HIT, fighters[s].pos, s); play(S_PUNCH, .8f); }
	/* faster when it goes well, a little slower when not */
	static const int after[] = {3, 6, 10, 14, 19, 24, 30, 36, 43}; int l = 0; while (l < 9 && r.hits >= after[l]) l++;
	if (what == 0 && o.level > 1) o.level--; else if (l > o.level) { o.level = o.level + 1; if (o.level % 2 == 0) { banner(o.level > 7 ? "Like lightning!" : "Faster!", GOOD, .9f); play(S_CHEER, .5f); } }
}
void step(float dt) {
	for (int n = 0; n < playersN(); n++) {
		const int s = sideOf(n); One &o = one[s]; Fighter &f = fighters[s]; f.stamina = f.blood = 1; if (o.who < 0) { Spawn w; w.type = &master_; w.placed = true; w.at = ahead(s, 0, 0, 1.6f); w.yaw = runs[s].yaw + M_PI; o.who = spawn(w); if (o.who < 0) continue; }
		Fighter &A = fighters[o.who]; A.target = s; A.safe = 1; A.pos.x = lerpf(A.pos.x, ahead(s, 0, 0, 1.55f).x, fminf(1, 4 * dt)); A.push = v3(0, 0, 0); if (A.stagger > .16f) A.stagger = .16f;
		f.pos = runs[s].at; f.push = v3(0, 0, 0); f.yaw = runs[s].yaw; f.stagger = 0; if (o.rest > 0) o.rest -= dt; const Mind &m = minds[A.id];
		if (o.told) { o.tell += dt; if (m.st == M_GUARD || m.st == M_STAGGER || o.tell > 2.2f) { o.told = false; if (o.open) { o.open = false; } } }
	}
	while (const Event *e = eventNext(seen)) { const int s = e->whom; if (s < 0 || s > 1) continue; if (e->type == E_PARRY) judge(s, 2, e->at); }
	if (blowN - blows > BLOWS) blows = blowN - BLOWS;
	for (; blows != blowN; blows++) { const BlowLog &b = blowLog[blows % BLOWS]; if (b.whom >= 0 && b.whom < 2 && b.by > 1) judge(b.whom, 0, b.at); }
	/* a blow that was only held: E_BLOCK comes before E_PARRY, so it is asked for at the end */
	static u32 held; if (eventN - held > 60) held = eventN - 60; while (const Event *e = eventNext(held)) if (e->type == E_BLOCK && e->whom >= 0 && e->whom < 2 && e->who > 1 && one[e->whom].open) judge(e->whom, 1, e->at);
	for (auto &g : game.side) g.msgT = 0;
}
void draw(int slot, float l, float r) {
	const One &o = one[slot]; const bool sm = game.split; const float mid = (l + r) * .5f, y = 84, qx = mid + (sm ? 16 : 0), away = sm ? 104 : 120; static const s8 way[WAYS] = {1, -1, 0};
	if (!trialOn) return;
	/* from where it comes, and the two after it */
	if (o.told && o.open) { const float u = clampf(o.tell / fmaxf(o.all, .1f), 0, 1); const bool now_ = o.tell > o.all - .10f; const float x = o.now == FROM_LEFT ? mid - away : o.now == FROM_RIGHT ? mid + away : mid, yy = o.now == FROM_ABOVE ? 156 : 210, z = 64 * (now_ ? 1.35f : .7f + .3f * u);
		rect(x - z * .55f, yy - z * .55f, z * 1.1f, z * 1.1f, now_ ? Col{255, 244, 190, 240} : Col{240, 222, 184, (u8)(60 + 130 * u)}); uiArrow(way[o.now], x, yy, z, {255, 255, 255, (u8)(150 + 105 * u)}); }
	rect(qx - 80, y - 22, 160, 44, {240, 222, 184, 225}); for (int i = 0; i < 3; i++) uiArrow(way[o.queue[i]], qx - 52 + i * 52, y, i ? 26 : 34, {255, 255, 255, (u8)(255 - 60 * i)});
	uiPicMid("icons", "lightning", sm ? qx + 94 : qx - 104, y, 24, 24, GOOD); char s[16]; snprintf(s, sizeof s, "%d", o.level + 1); text(F_TITLE, sm ? qx + 106 : qx - 122, y - 15, 28, GOOD, sm ? -1 : 1, "%s", s);
}
void end() { drill = {}; }
}

/* ================================================================== Last Stand
 * One scratch and it is over. They come one by one, then not. */
namespace laststand {
static float next_, bonus; static int sent, kills; static u32 seen; static float blood_[2]; static bool over_[2];
void begin() { next_ = .2f; bonus = 10; sent = kills = 0; seen = eventN; for (int s = 0; s < 2; s++) { blood_[s] = fighters[s].blood; over_[s] = false; } directorLevel(.35f); }
static int who(int n) {
	static const u8 list[] = {FOE_PEASANT, FOE_FORKMAN, FOE_PEASANT, FOE_SKELETON, FOE_THIEF, FOE_PEASANT, FOE_SWORDSMAN, FOE_SKELETON, FOE_AXEMAN, FOE_CUTTHROAT, FOE_SPEARMAN, FOE_GHOUL, FOE_SHIELDMAN, FOE_TWINBLADE, FOE_DUELLIST, FOE_BERSERKER, FOE_HALBERDIER, FOE_GLADIATOR, FOE_DEADKNIGHT, FOE_EXECUTIONER};
	const int N = sizeof list; if (n < N) return list[n]; return list[6 + rand() % (N - 6)];
}
static void fallen(int s, const char *why) { Fighter &f = fighters[s]; if (f.state != ALIVE || over_[s]) return; over_[s] = true; if (why) popup(s, f.pos + v3(0, 2, 0), BAD, 34, why); play(S_HEART, 1); play(S_GASP, 1); slowMotion(.25f, 1.0f); kill(f, .25f, f.lastBy, K_BY_BLOOD); }
void step(float dt) {
	if (!trialOn) return;
	const float t = trialT; directorLevel(clampf(.1f + t / 100, 0, 1.6f));
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); Fighter &f = fighters[s]; if (f.state != ALIVE) continue; if (f.blood < blood_[s] - .003f) { fallen(s, "One scratch"); continue; } blood_[s] = f.blood; f.stamina = fmaxf(f.stamina, .18f); }
	const int want = (t < 18 ? 1 : t < 40 ? 2 : t < 70 ? 3 : t < 100 ? 4 : 5) + playersN() - 1; if ((next_ -= dt) <= 0 && arenaCount(TEAM_ENEMY) < want) { static Foe f[MAXF]; Foe &q = f[sent % MAXF]; q = foes[who(sent)]; q.mercy = 0; q.flags &= ~(u32)(FB_COWARD | FB_GREEDY); q.wind *= t < 30 ? 1.45f : 1.2f; q.skill *= t < 40 ? .6f : .85f; q.health *= .7f; spawn(q); sent++; next_ = 1.0f; }
	if (t >= bonus) { for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); if (!runs[s].out) award(s, 20, fighters[s].pos + v3(0, 2.1f, 0), "Still standing"); } bonus += 10; play(S_CHANT, .5f); }
	while (const Event *e = eventNext(seen)) if (e->type == E_KILL && e->who >= 0 && e->who < 2 && e->whom > 1) { const int s = e->who; kills++; runs[s].hits++; chain(s, true, 9); award(s, 20 * factor(s), fighters[e->whom].pos + v3(0, 1.8f, 0)); if (kills % 10 == 0) announce(SAY_CROWD_LOVES, 1); }
}
void draw(int slot, float l, float r) {
	const float x = l + (game.split ? 34 : 52), y = 398, b = fmodf(game.clock, 1.0f), z = 52 * (1 + .16f * fmaxf(0, 1 - b * 5) + .10f * fmaxf(0, 1 - fabsf(b - .28f) * 9)); const bool on = fighters[slot].state == ALIVE;
	uiPicMid("icons", "heart", x, y, z, z, on ? Col{235, 50, 44, 255} : Col{80, 60, 64, 200}); text(F_TITLE, x + 34, y - 18, 32, on ? WHITE : BAD, -1, on ? "1" : "0");
}
}

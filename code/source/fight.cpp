/* The match: who is in the arena, rounds and open fights, and one frame of everything. The other parts are listed in fight.h */
#include "alive.h"
#include "rules.h"
#include "solid.h"
#include "heart.h"
#include "kin.h"
#include "finisher.h"
#include "style.h"
#include <wiiuse/wpad.h>
#include <string.h>

/*   speed: how fast the blade travels, wind: seconds of warning, skill: how well it guards */
const Knight knights[6] = {
	{"Wat the Peasant", "Never held a sword before", 0, false, false, false, .80f, .85f, .20f, 1.05f},
	{"Squire Odo", "Only a dagger. Do not let him come close", W_DAGGER, true, false, false, .80f, .98f, .28f, 1.0f},
	{"Berta Shieldwall", "Go round the shield. Steel does not stop a mace", W_MACE, false, true, false, .95f, .66f, .50f, 1.25f},
	{"Grim the Axe", "Do not try to stop the axe. Step back", W_AXE, true, false, false, .95f, .72f, .45f, 1.35f},
	{"Sir Roland", "Beat the spear aside, then get past the point", W_SPEAR, true, false, true, .95f, .74f, .52f, 1.4f},
	{"The Champion", "Everything at once", 0, true, true, true, 1.12f, .50f, .80f, 1.4f},
};
const Build builds[3] = {
	{"Light", 1.15f, .85f, 1.2f, .84f, 1.35f, 1.2f, "Quick feet, long breath. Heavy weapons drag."},
	{"Medium", 1, 1, 1, 1, 1, 1, "No weakness, no gift."},
	{"Heavy", .87f, 1.2f, .85f, 1.18f, .65f, .8f, "Hard to shake, strong with axe and mace."}};
static Kit start() { Kit k = {}; k.build = 1; k.helmet = true; return k; }
static Game fresh() { Game g = {}; for (auto &s : g.side) { s = Side(); s.kit = start(); } g.slow = 1; return g; }
Fighter fighters[MAXF]; Game game = fresh(); Drill drill; Knight rival;
BlowLog blowLog[BLOWS]; u32 blowN;
Trail trails[MAXF][40]; int trailN[MAXF];
const Knight &knight() { return rival; }
static float harder() { return game.mode != G_QUICK ? 1 : 1 + .12f * (game.level / 6); }
static Foe foeNow, meNow;                     /* the opponent of a duel as a type; whoever stands in for a player */
static float began;

/* ------------------------------------------------------------------ what the players see and feel */
bool isHuman(const Fighter &f) { return human(f); }
void say(const Fighter &f, const char *s, Col c) { Side *d = sideOf(f); if (!d) return; strncpy(d->msg, s, sizeof d->msg - 1); d->msgT = 1.3f; d->msgC = c; }
void tell(const Fighter &A, const Fighter &D, const char *a, const char *d) { say(A, a, SAY_GOOD); say(D, d, SAY_BAD); }
void jolt(const Fighter &f, float a) { if (Side *d = sideOf(f)) d->shake = fmaxf(d->shake, a * shakeLevel); }
void buzz(const Fighter &f, float t) { if (human(f) && t > .1f) inputRumble(f.pad, .05f); }      /* only the first knock: the real patterns come from the events, audio.cpp */
bool slowWanted = true; float shakeLevel = 1;
void slowMotion(float speed, float seconds) { if (!slowWanted) return; game.slow = speed; game.slowT = seconds; }
int crowdSize() { int n = 0; for (auto &f : fighters) n += f.state == ALIVE && f.team == TEAM_ENEMY; return n; }
void drama(float slow, float t, bool last) {
	int n = game.mode == G_OPEN && !last ? crowdSize() : 0;
	if (n > 0) { if (rnd() > .30f) return; slow = fmaxf(slow, .4f); t *= .45f; }
	slowMotion(slow, t);
}
int foeTell(float &left) { const Mind &m = minds[SLOT_BLUE]; left = m.dur - m.t; return foe.state != ALIVE ? 0 : m.st == M_WIND ? 1 : m.st == M_SWING ? 2 : 0; }
int nearestEnemy(const Fighter &f, float far) {
	int n = -1; for (auto &o : fighters) if (o.state == ALIVE && hostile(f, o)) { float d = flat(o.pos - f.pos); if (d < far) { far = d; n = o.id; } }
	return n;
}

/* ------------------------------------------------------------------ setting up */
/* takes away what is left of him; the place is free */
static void empty(int id) {
	Fighter &f = fighters[id]; if (f.held > 0 && bodies[f.held].used && bodies[f.held].owner == OWN_HELD) { bodies[f.held].owner = OWN_LOOSE; bodies[f.held].dyn = true; }
	acts[id] = Act(); f.c.owner = id; clearAway(f.c); f = Fighter(); f.id = f.c.owner = id; f.state = DOWN; f.pad = f.target = f.lastBy = f.held = -1; f.kick = f.bash = f.throwT = -1; for (auto &b : f.statusBy) b = -1;
	for (auto &b : f.c.body) b = -1;
	f.q = f.pQ = f.ballQ = f.pBallQ = f.off.q = f.off.pQ = QID; mindReset(id, NULL);
}
static void setUp(int id, const Look &look, const Kit &kit, float tough, const Mods &mods) {
	Fighter &f = fighters[id];
	empty(id); f.state = ALIVE;
	Kit k = kit; if (k.helmet && !k.armor[A_HELM]) k.armor[A_HELM] = AR_PLATE;
	if (k.plate && !k.armor[A_CHEST]) k.armor[A_CHEST] = AR_PLATE;
	k.helmet = k.armor[A_HELM]; k.plate = k.armor[A_CHEST] >= AR_PLATE;
	if (weapons[k.weapon].shield <= 0) k.shield = false;
	Look l = look; l.build = k.build; l.helmet = k.helmet; l.plate = k.plate; l.shield = k.shield; memcpy(l.armor, k.armor, sizeof l.armor);
	bodyRoom(BONES + 4, 90); build(f.c, l, id, tough * builds[k.build].tough * mods.tough);
	f.kit = k; if (!f.kit.fx) f.kit.fx = weapons[k.weapon].fx;
	f.weapon = k.weapon; f.mods = mods; f.might = f.hard = 1; f.name = "You"; f.noShield = look.shieldKind == Look::NO_SHIELD; f.locked = true; f.hurtAgo = 99; f.knives = k.offN;
	f.stamina = f.blood = 1; f.hasShield = has(f.c, SHIELD); f.armed = true; f.arms = f.legs = 2; f.reach = .52f * l.size; f.dull = f.off.dull = .3f;
	for (int b = 0; b < HELMET; b++) if (slotOf[b] >= 0) f.armor[b] = armorSets[k.armor[slotOf[b]]].tough * (slotOf[b] == A_CHEST ? 1.6f : 1) * mods.tough;
	trailN[id] = 0;
}
static Look playerLook(int side) {
	if (game.side[side].dressed) return game.side[side].look;
	Look l = {{226, 176, 140, 255}, {124, 130, 146, 255}, {92, 96, 110, 255}, {70, 72, 86, 255}, {176, 44, 48, 255}, true, false, false}; l.face = 3; l.beard = 1;
	if (game.versus || game.coop) { l.cloth = {158, 46, 44, 255}; l.trim = {236, 206, 140, 255}; if (side == SLOT_BLUE) { l.skin = {198, 140, 102, 255}; l.cloth = {44, 86, 160, 255}; l.head = 1; l.beard = 0; } }
	return l;
}
static void setPlayer(int side, int team) {
#ifdef LL_WEAPON   /* test builds: what the player holds */
	game.side[1].kit.weapon = LL_WEAPON;
#endif
#ifdef LL_BUILD
	game.side[1].kit.build = LL_BUILD;
#endif
	Kit k = game.side[side].kit; k.shield = false; setUp(side, playerLook(side), k, 1.75f, game.side[side].mods);
	Fighter &f = fighters[side]; f.player = true; f.team = team; f.pad = game.side[side].pad; f.lefty = game.side[side].lefty; f.name = game.versus || game.coop ? side ? "Red" : "Blue" : "You";
	mindReset(side, NULL); minds[side].cool = 1.2f;
	/* test builds: a mind plays. It has the head of its opponent, or an average one */
	if (autoKind) { static const Knight average = {"Average", "", 0, true, false, false, 1.0f, .50f, .55f, 1}; if (!autoHands()) f.pad = -1; meNow = foeOf(autoKind == 6 || game.mode == G_OPEN ? average : rival, 4); if (game.mode == G_OPEN) { meNow.brain = NULL; meNow.flags = FB_BOSS | FB_KICK; } f.type = &meNow; f.hard = harder(); }
}
static void setFoe(int id, const Foe &t, int team) {
	Look l = foeLook(t); heartBorn(id, t, team, l); kinCome(id, t, l, team != TEAM_PLAYER); heartFace(id, l); setUp(id, l, t.kit, t.tough, t.mods); Fighter &f = fighters[id]; f.type = &t; f.team = team; f.name = t.name; f.might = t.might; f.mods.health *= t.health; mindReset(id, &t);
	if (game.mode == G_OPEN && team != TEAM_PLAYER && !(t.flags & FB_BOSS)) for (auto &a : f.armor) a *= .55f;     /* in a crowd steel gives way sooner */
	/* whoever knows how to fight is not cut in half by the first blow: he goes with it. Arms and legs come off as ever */
	if (game.mode == G_OPEN && team != TEAM_PLAYER) for (int b : {PELVIS, CHEST, HEAD}) if (f.c.body[b] >= 0) bodies[f.c.body[b]].tough *= 1 + (b == HEAD ? .5f : 1.1f) * t.skill;
}
static void removeAll(bool loose) {
	for (int i = 0; i < MAXF; i++) empty(i);
	itemsClear(); arenaDrop();
	if (loose) for (int i = 0; i < MAXBODY; i++) if (bodies[i].used) bodyFree(i);
}
void fightClear() { removeAll(true); game.split = game.coop = game.versus = false; game.mode = G_QUICK; game.state = R_WON; }
static void calm() { game.t = 0; game.slow = 1; game.slowT = game.hitstop = 0; began = game.clock; event(E_ROUND, -1, -1, v3(0, 0, 0), 0, game.state); }
static void newRound() {
	for (int i = 2; i < MAXF; i++) empty(i);
	itemsClear(); arenaDrop(); game.disarm = game.split = game.coop = false; finishReset(); if (game.versus) { game.split = true; game.disarm = duelRules.loose; if (duelRules.dress) duelRules.dress(); }
	setPlayer(SLOT_RED, TEAM_PLAYER); me.pos = v3(0, 0, 1.5f); me.yaw = 0; me.target = SLOT_BLUE;
	if (game.versus) setPlayer(SLOT_BLUE, TEAM_ENEMY);
	else { foeNow = foeOf(knight(), game.level); foeNow.tough *= harder(); setFoe(SLOT_BLUE, foeNow, TEAM_ENEMY); foe.hard = harder(); }
	foe.pos = v3(0, 0, -1.7f); foe.yaw = M_PI; foe.target = SLOT_RED; minds[0].cool = 1.6f; minds[1].cool = 1.2f;
	calm();
}
static void begin(int mode, int pad) { game.mode = mode; game.versus = mode == G_VERSUS; game.side[1].pad = pad; game.state = R_READY; newRound(); }
void fightStart(int pad, int level) { game.level = level; rival = knights[level % 6]; begin(G_QUICK, pad); }
void fightKnight(int pad, const Knight &k) { rival = k; begin(G_CAREER, pad); }
void fightPractice() {
	if (game.mode == G_OPEN) game.mode = G_QUICK;
	game.versus = false; if (!rival.name) rival = knights[0];
	game.state = R_PRACTICE; newRound(); foe.pos.z = .15f; me.pos.z = .15f + fmaxf(1.35f, weapons[me.weapon].reach);
}
void fightVersus(int left, int right) {
	game.mode = G_VERSUS; game.versus = true; if (!rival.name) rival = knights[0];
	game.side[1].pad = left; game.side[0].pad = right; game.side[0].wins = game.side[1].wins = 0; game.round = 0;
	game.state = R_READY; newRound();
}
bool duelOver() { return game.versus && (game.side[0].wins >= duelRules.wins || game.side[1].wins >= duelRules.wins); }
void fightAgain() {
	if (duelOver()) { fightVersus(game.side[1].pad, game.side[0].pad); return; }
	game.round++; game.state = R_READY; newRound();
}
bool fightWaiting() {
	if (autoKind) return false;
	for (Fighter *f : {&me, &foe}) if (f->player && human(*f)) { const Pad &p = pads[f->pad]; if (!p.conn || (game.state == R_READY && p.mp && !p.calibrated)) return true; }
	return false;
}
void fightWeapon(int i) { Fighter &f = fighters[i]; u8 &w = game.side[i].kit.weapon; w = armAt((armOf(w) + 1) % ARMS); giveWeapon(f, w); f.kit.weapon = w; play(S_CLANG, .4f, 1.3f); }

/* ------------------------------------------------------------------ open fights */
u32 gatesOpen; void fighterGone(int id) { if (id >= 0 && id < MAXF) empty(id); }
static struct Wait { Spawn s; float t; } waits[48]; static int waitN; static int lastGate = -1;
static int roomFor() { for (int i = 2; i < MAXF; i++) if (fighters[i].state == DOWN) return i; return !game.coop && foe.state == DOWN && !foe.player ? SLOT_BLUE : -1; }
static bool comeIn(const Spawn &s) {
	int id = roomFor(); if (id < 0 || !s.type) return false;
	V3 p = s.at; float yaw = s.yaw; setFoe(id, *s.type, s.team); Fighter &f = fighters[id]; Mind &m = minds[id];
	if (!s.placed) {
		int n = placeGates(), g = s.gate;
		if (g < 0 || g >= n) { /* the gate the players see best, but not always the same */
			float best = -9; for (int i = 0; i < n; i++) if (!gatesOpen || gatesOpen >> i & 1) { float y, v = rnd() * 1.1f - (i == lastGate ? .5f : 0); V3 q = placeGate(i, y); for (Fighter *a : {&me, &foe}) if (a->player && a->state == ALIVE) v -= aside(*a, q) - fminf(flat(q - a->pos), 5) * .2f; if (v > best) { best = v; g = i; } }
		}
		lastGate = g; p = placeGate(g, yaw); V3 side = v3(cosf(yaw), 0, -sinf(yaw)); p = placeClamp(p + side * (rnd2() * .9f), .4f); m.enter = 2.2f;
		for (int k = 0; k < 6; k++) for (auto &o : fighters) if (o.id != id && o.state == ALIVE) { V3 d = p - o.pos; d.y = 0; if (len(d) < .8f) p = placeClamp(p + (len(d) > .01f ? norm(d) : side) * .5f, .4f); }
	}
	f.pos = p; f.yaw = yaw; m.go = p; f.safe = s.placed ? .2f : .5f; f.hand = f.pHand = p + v3(0, 1.1f, 0); f.ball = f.hand;
	event(E_SPAWN, id, -1, p, 0, s.type->points); if (!s.placed) dust(p, 5, .8f);
	return true;
}
int spawn(const Spawn &s) {
	if (!s.type) return -1;
	if (s.delay <= 0 && !waitN && roomFor() >= 0) { int id = roomFor(); comeIn(s); return id; }
	if (waitN < 48) waits[waitN++] = {s, s.delay}; else SYS_Report("LL too many wait to come in\n");
	return -1;
}
int spawn(const Foe &type, float delay) { Spawn s; s.type = &type; s.delay = delay; return spawn(s); }
static void comeStep(float dt) {
	static float last; last += dt;
	for (int i = 0; i < waitN; i++) waits[i].t -= dt;
	/* one after another, not all in one spot */
	int here = 0; for (auto &f : fighters) here += f.state == ALIVE && f.team != TEAM_PLAYER;
	for (int i = 0; i < waitN && last > .18f; i++) if (waits[i].t <= 0 && roomFor() >= 0 && (here < director.crowd || waits[i].s.team == TEAM_PLAYER)) { Spawn s = waits[i].s; for (int k = i + 1; k < waitN; k++) waits[k - 1] = waits[k]; waitN--; comeIn(s); last = 0; break; }
}
void arenaDrop() { waitN = 0; }
int arenaCount(int team) { int n = 0; for (auto &f : fighters) n += f.state == ALIVE && f.team == team; for (int i = 0; i < waitN; i++) n += waits[i].s.team == team; return n; }
bool arenaClear() { return arenaCount(TEAM_ENEMY) + arenaCount(TEAM_OTHER) == 0; }
void openFight(int pad, int pad2) {
	heartEnd(); removeAll(true); drill = {}; game.stand = 0; finishReset(); styleReset(); omensClear(); kinOff(); aliveReset(); director.crowd = 7; gatesOpen = 0;
	game.mode = G_OPEN; game.versus = false; game.coop = game.split = pad2 >= 0; game.disarm = true; game.kills = 0; game.side[1].pad = pad; if (pad2 >= 0) { game.side[0].pad = pad2; if (game.side[1].left == pad2) game.side[1].left = -1; }      /* the remote of the second player was the left hand of the first one before */
	for (int s = 1; s >= (game.coop ? 0 : 1); s--) { setPlayer(s, TEAM_PLAYER); Fighter &f = fighters[s]; f.pos = placeStart(s, f.yaw); f.hand = f.pHand = f.pos + v3(0, 1.1f, 0); f.locked = false; }
	game.state = R_FIGHT; calm();
}
bool playerRise(int s) {
	if (s < 0 || s > 1 || (s == 0 && !game.coop) || game.mode != G_OPEN || fighters[s].state == ALIVE) return false;
	Fighter &f = fighters[s]; if (f.state == DYING) collapse(f.c, v3(0, 0, 0));
	int kills = f.kills; V3 at = f.pos; setPlayer(s, TEAM_PLAYER); f.kills = kills; f.pos = placeClamp(at, .4f); f.safe = 2; f.locked = false; f.hand = f.pHand = f.pos + v3(0, 1.1f, 0); if (game.state == R_LOST) { game.state = R_FIGHT; game.t = 0; }
	event(E_RISE, s, -1, f.pos); return true;
}
bool playerMend(int s) {
	if (s < 0 || s > 1 || game.mode != G_OPEN || !fighters[s].player || fighters[s].state != ALIVE) return false;
	Fighter &f = fighters[s]; if (f.held >= 0) dropWeapon(f, v3(0, 1, 0));
	const Fighter was = f; setPlayer(s, was.team); f.pos = was.pos; f.yaw = was.yaw; f.hand = f.pHand = was.hand; f.q = f.pQ = was.q; f.blood = was.blood; f.stamina = was.stamina; f.kills = was.kills; f.mods = was.mods;
	f.weapon = was.weapon; f.kit.weapon = was.kit.weapon; f.kit.fx = was.kit.fx; f.kit.off = was.kit.off; f.knives = was.knives; f.stained = was.stained; f.safe = fmaxf(was.safe, .6f); f.locked = false; f.target = was.target; f.ball = f.hand + v3(0, -CHAIN, 0); f.btn = was.btn; f.bUsed = true;
	if (!was.noShield) { f.noShield = false; f.shieldKind = was.shieldKind; }      /* one he picked up stays with him; one he threw away is given back */
	return true;
}
void fightEnd(int state) { game.state = state; calm(); }

/* ------------------------------------------------------------------ one frame */
/* who lives, bleeds, dies and falls */
static void life(Fighter &A, float dt) {
	if (A.stagger > 0) A.stagger -= dt;
	if (A.state == ALIVE && (game.state == R_FIGHT || game.mode == G_OPEN)) {
		/* open stumps cost blood until the end */
		int bone = 0; for (int b : {FARM_L, FARM_R, SHIN_L, SHIN_R}) bone += (A.broken & (1 << b | 1 << parentOf[b])) && has(A.c, b);   /* broken but still on: bleeds inside, less */
		float x = ((2 - A.arms) * .022f + (2 - A.legs) * .026f - bone * .013f) * (A.player ? .8f : game.mode == G_OPEN ? 2.2f : 1); if (A.mods.flags & MF_BLOODLESS) x *= .5f;
		if (A.arms + A.legs < 4) for (int i = 0; i < SHIELD; i++) if (has(A.c, i) && bodies[A.c.body[i]].gen > 0 && bodies[A.c.body[i]].bleed <= 0) bodies[A.c.body[i]].bleed = .8f;
		if (heartRests(A.id)) x = 0;
		if (x > 0) wound(A, x * dt, -1, K_BY_BLOOD);
		if (A.begging > 0 && !heartRests(A.id) && (A.begging -= dt) <= 0) kill(A, .2f, A.lastBy, K_BY_BLOOD);
		statusStep(A, dt);
	}
	if (A.state != DYING || (A.timer -= dt) > 0) return;
	const Fighter *D = A.lastBy >= 0 ? &fighters[A.lastBy] : targetOf(A); V3 push = A.fallen > 0 ? v3(0, 0, 0) : (D && D != &A ? facing(*D) * .8f : v3(0, 0, 0)) + v3(rnd2() * .4f, 0, rnd2() * .4f);
	Act &X = acts[A.id]; dropAll(A); const bool blown = X.falls || (A.fallen <= 0 && len(X.fall) > .3f); collapse(A.c, blown ? X.fall : push); if (blown) for (int b : A.c.body) if (b >= 0 && bodies[b].used) { bodies[b].w += X.spin; bodies[b].v += cross(X.spin, bodies[b].pos - (A.pos + v3(0, .95f, 0))); } X = Act();
	A.state = DOWN; A.fallen = A.rising = 0; event(E_FALL, A.id, -1, A.pos);
	if (game.mode == G_OPEN) {
		if (A.player && game.state == R_FIGHT && !alive(SLOT_RED) && !(game.coop && alive(SLOT_BLUE))) { SYS_Report("LL open fight lost after %.0f s, %d kills\n", game.clock - began, game.kills); fightEnd(R_LOST); }
		return;
	}
	if (game.state == R_PRACTICE) game.t = 0;
	else if (game.state == R_FIGHT && game.versus) {
		Fighter &o = fighters[1 - A.id];
		if (o.state != ALIVE) game.state = R_DRAW; else { game.state = A.id == SLOT_RED ? R_LOST : R_WON; game.side[o.id].wins++; }
		SYS_Report("LL round over: %s, after %.0f s, blood %.2f / %.2f, score %d:%d\n", game.state == R_DRAW ? "both fell" : game.state == R_WON ? "red" : "blue", game.clock - began, me.blood, foe.blood, game.side[1].wins, game.side[0].wins);
		calm();
	} else if (game.state == R_FIGHT) {
		game.state = A.id == SLOT_RED ? R_LOST : R_WON; if (game.state == R_WON) { game.round++; if (game.level + 1 > game.best) game.best = game.level + 1; }
		SYS_Report("LL round over: %s wins, level %d, after %.0f s, blood %.2f / %.2f arms %d%d legs %d%d\n", A.id == SLOT_RED ? "knight" : "player", game.level + 1, game.clock - began, me.blood, foe.blood, me.arms, foe.arms, me.legs, foe.legs);
		calm();
	}
}
/* a place to stand on near p: not in a wall and not on a trap. Between a pillar and a pit the wall pushes back into the pit, so one ring after the other is searched */
static V3 firmNear(V3 p) {
	auto good = [](V3 q) { V3 c = placeClamp(q, .4f); c.y = q.y; return len(c - q) < .02f && placeHazard(q, .3f) < 0; };
	const V3 c = placeClamp(p, .4f); if (good(c)) return c;
	for (float r = .15f; r < 4; r += .15f) for (int i = 0; i < 16; i++) { const V3 q = c + v3(cosf(i * .3927f), 0, sinf(i * .3927f)) * r; if (good(q)) return q; }
	return c;
}
/* spikes, fire, pits and blades */
static void harm(Fighter &f, float dt) {
	if (f.hazard > 0) f.hazard -= dt;
	if (!hazardN || f.state != ALIVE || f.busy > 0) return;
	int h = placeHazard(f.pos, .12f); if (h < 0) { if (f.fallen <= 0 && f.dodge <= 0) f.firm = f.pos; return; }
	const int kind = hazards[h].kind; if (f.hazard > 0 || (f.dodge > 0 && kind != HZ_PIT) || (kind != HZ_PIT && f.safe > 0)) return;
	const int by = f.hurtAgo < 2.5f ? f.lastBy : -1; V3 out = f.pos - hazards[h].at; out.y = 0; out = norm(out); event(E_HAZARD, by, f.id, f.pos, 0, kind); f.hazard = .8f;
	switch (kind) {
	case HZ_SPIKES: play(S_SPLAT, 1, .8f); bleed(f.pos + v3(0, .4f, 0), v3(0, 1, 0), 14, 2, .6f); if (f.fallen > 0 && !f.player) { wound(f, .7f, by, K_BY_SPIKES); addStatus(f, ST_BLEED, 4, by); } else { wound(f, f.player ? .14f : .35f, by, K_BY_SPIKES); addStatus(f, ST_BLEED, 3, by); if (f.state == ALIVE) { stagger(f, .5f); pushBack(f, out * 3.5f); } } say(f, "SPIKES", SAY_BAD); break;
	case HZ_FIRE: addStatus(f, ST_BURN, 2.5f, by); f.hazard = .5f; break;
	case HZ_BLADE: play(S_SLICE); if (!f.player && rnd() < .6f) cutOff(f, rnd() < .5f ? SHIN_L : CHEST, by, out); else wound(f, .22f, by, K_BY_OTHER); if (f.state == ALIVE) knockDown(f, out * 4, .8f, by); break;
	case HZ_PIT:
		if (!f.player) { say(fighters[by >= 0 ? by : f.id], "INTO THE PIT", SAY_GOOD); event(E_KILL, by, f.id, f.pos, 0, K_BY_FALL); f.state = DYING; f.timer = 0; f.lastBy = by; f.kick = -1; minds[f.id].token = false; if (by >= 0) { fighters[by].kills++; if (fighters[by].player) game.kills++; } game.excite = 1; play(S_CHEER, .8f); break; }
		/* a player climbs out again, and it costs */
		wound(f, .25f, by, K_BY_FALL); if (f.state != ALIVE) break;
		if (f.fallen > 0) { f.fallen = 0; f.rising = 0; getUp(f.c); }
		f.pos = f.firm = firmNear(f.firm); f.push = f.dodgeV = v3(0, 0, 0); f.dodge = 0; f.safe = 1.2f; say(f, "OUT OF THE PIT", SAY_BAD); jolt(f, 1.4f); break;
	}
}
void fightStep(float dt) {
	OldSounds quiet; if (fightHold && fightHold(dt)) return;
	if (game.slowT > 0) game.slowT -= dt; else game.slow = lerpf(game.slow, 1, fminf(1, 8 * dt));
	float wdt = dt * game.slow;
	if (game.hitstop > 0) { game.hitstop -= dt; wdt *= .05f; }
	game.clock += wdt; for (auto &d : game.side) { d.shake *= expf(-9 * dt); d.msgT -= dt; } game.excite *= expf(-.7f * dt); game.t += dt;
	if (game.state == R_READY) { me.dull = foe.dull = .1f; if (me.pos.z < 1.1f) me.pos.z = 1.1f; if (foe.pos.z > -1.2f && human(foe)) foe.pos.z = -1.2f; }
	if (game.state == R_READY && game.t > (game.versus ? 3 : 1.8f)) { game.state = R_FIGHT; game.t = 0; event(E_ROUND, -1, -1, v3(0, 0, 0), 0, R_FIGHT); }
	if (game.state == R_PRACTICE && foe.state == DOWN && game.t > 2.4f) fightPractice();
#ifdef LL_AUTO
	if (game.mode != G_OPEN && game.t > 3 && (game.state == R_WON || game.state == R_LOST || game.state == R_DRAW)) { if (game.versus) { if (!duelRules.hold || !duelOver()) fightAgain(); } else fightStart(0, (game.level + 1) % 6); }
#endif
	placeStep(wdt); if (game.mode == G_OPEN) { comeStep(wdt); directorStep(wdt); }
	const float world = wdt;
	/* your own weapon keeps real time, also in slow motion: it has to stay with your hand */
	for (auto &f : fighters) {
		if (f.state == DOWN) continue;
		const float wdt = world * furyPace(f);
		movesStep(f, wdt); if (f.player && !autoKind) pickTarget(f, wdt);
		if (f.fallen > 0) continue;
		if (f.busy > 0) { f.vel = v3(0, 0, 0); f.pHand = f.hand; f.pQ = f.q; continue; }
		if (f.player && autoKind) autoPlay(f, dt, wdt); else if (human(f)) obey(f, dt, wdt); else think(f, wdt);
	}
	for (auto &f : fighters) if (f.state != DOWN && f.busy <= 0) moveOff(f, human(f) ? dt : wdt * furyPace(f));
	solidStep(dt, wdt);
	/* who is looked at first changes every frame, so that nobody has an advantage */
	static int turn; if (game.versus) turn = ~turn & 1; else if (game.mode == G_OPEN) turn = (turn + 1) % MAXF; else turn = 1;
	for (int i = 0; i < MAXF; i++) {
		Fighter &f = fighters[game.mode == G_OPEN ? (turn + i) % MAXF : i < 2 ? i ^ turn : i]; if (f.state == DOWN || f.busy > 0) continue;
		float t = human(f) ? dt : fmaxf(wdt * furyPace(f), .0002f); sweep(f, t);
		if (f.two && f.state == ALIVE) { swapOff(f); sweep(f, t); swapOff(f); }
	}
	finishStep(dt, wdt); keepApart(wdt); itemsStep(wdt);
	for (auto &f : fighters) if (f.state != DOWN) { const float t = wdt * furyPace(f); settle(f, fmaxf(t, dt * .5f)); actStep(f, t); pose(f, t); }
	for (auto &f : fighters) if (f.state != DOWN) { life(f, wdt); harm(f, wdt); }
	for (auto &b : bodies) if (b.used && b.cool > 0) b.cool -= dt;
	bodiesMoved(wdt); physicsStep(wdt * .5f); physicsStep(wdt * .5f);
	bodyTidy(wdt); effectsStep(wdt); furyStep(wdt); styleStep(wdt); kinStep(wdt); aliveStep(dt, wdt);
}

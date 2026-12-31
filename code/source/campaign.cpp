/* One fight of the campaign: story, fight, story, reward. What there is to fight is in road.cpp, the map in roadmap.cpp. */
#include "campaign.h"
#include "arena.h"
#include "armoury.h"
#include "bosses.h"
#include "camera.h"
#include "encounter.h"
#include "heart.h"
#include "hud.h"
#include "intro.h"
#include "items.h"
#include "kin.h"
#include "mesh.h"
#include "place.h"
#include "sound.h"
#include "stage.h"
#include "style.h"
#include "ui.h"
#include "world.h"
#include <initializer_list>
#include <stdio.h>
#include <string.h>

enum { PH_SETTLE, PH_BEFORE, PH_FIGHT, PH_WON, PH_AFTER, PH_REWARD, PH_LOST };
static struct {
	int phase, frame, group, round;      /* group: the next one of the stage; round: how many came so far */
	float t, clock, rest; bool waiting, two, paid;
	int count, done, friendAt; u32 seen, fed; float aimT, friendLast; const char *lost;
} R;
static Teller teller; static int told = -1, words; static CampaignSave &C = profile.campaign;
static const Stage &now() { return road[roadAt]; }
static void to(int phase) { R.phase = phase; R.t = 0; }
static bool person(int i) { return i >= 0 && i < MAXF && fighters[i].player; }

/* ------------------------------------------------------------------ the friend, and the woman behind the cart */
static V3 cart; static bool cartOn; static Foe pal;
static Fighter *mate() { if (R.friendAt < 0) return NULL; Fighter &f = fighters[R.friendAt]; return f.type && f.team == TEAM_PLAYER && !f.player && f.state == ALIVE ? &f : NULL; }
/* Nan stays near her cart, on the side away from them, and hits who comes too close */
static void brainNan(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	if (mindCommon(A, D, m, w, dt)) return;
	V3 away = cart - D->pos; away.y = 0; const V3 home = cart + norm(away) * 1.75f; const float dist = mindDist(A, *D);
	if (dist < 1.9f && m.cool <= 0 && mindTurn(A, *D, m)) if (const Attack *a = mindChoose(A, *D, m, dist)) { mindStrike(A, *D, m, *a); return; }
	V3 go = home - A.pos; go.y = 0; if (len(go) > .35f) mindWalk(A, m, w, home, clampf(len(go), .35f, 1.05f)); else w.ix = w.iy = 0;
}
static void friendComes(bool nan) {
	pal = foes[FOE_BERTA]; const Portrait &p = speakers[nan ? NAN_ : BERTA_]; auto col = [](u32 c) { return Col{(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; };
	Look &l = pal.look; l = Look(); l.skin = col(p.skin); l.hairC = col(p.hairC); l.cloth = col(p.cloth); l.trim = col(p.trim); l.trousers = {92, 82, 72, 255}; l.boots = {70, 52, 42, 255}; l.set = SET_WOMAN; l.head = 5; l.hair = 6; l.build = nan ? 0 : 2;
	pal.name = p.name; pal.hint = ""; pal.vary = 0; pal.mercy = 0; pal.points = 0; const int easy = 2 - profile.set.difficulty;
	if (nan) { memset(&pal.kit, 0, sizeof pal.kit); pal.kit.weapon = W_CLUB; pal.brain = brainNan; pal.flags = 0; pal.skill = .7f; pal.might = .6f; pal.health = 2.6f + .9f * easy; pal.tough = 2.2f; pal.tribe = TR_NONE; }
	else { pal.flags &= ~(FB_COWARD | FB_LEADER); pal.flags |= FB_EAGER; pal.skill = .75f; pal.might = 1.05f; pal.health = 2.4f + .6f * easy; pal.tough = 1.8f; pal.tribe = TR_NONE; pal.mods.regen = .008f; }
	Spawn s; s.type = &pal; s.team = TEAM_PLAYER; s.placed = true; const Fighter &me_ = fighters[SLOT_RED]; const V3 f = rot(rotY(me_.yaw), v3(0, 0, -1)), r = v3(-f.z, 0, f.x); s.yaw = me_.yaw; s.at = placeClamp(nan ? cart - f * 1.75f : me_.pos + r * 1.5f + f * .2f, .4f);
	R.friendAt = spawn(s); R.friendLast = 1;
}

/* ------------------------------------------------------------------ things that are put into the arena, and taken out again */
static int blocksWas = -1; static struct Thing { const char *mesh; V3 at; float yaw, scale; } thing[16]; static int things;
static void put(const char *mesh, V3 at, float yaw, float r, float h, float scale = 1) { if (things < 16) thing[things++] = {mesh, at, yaw, scale}; if (r > 0 && ground.blocks < 48) ground.block[ground.blocks++] = {at.x, at.z, r, h}; }
static void giveBack() { if (blocksWas >= 0) { ground.blocks = blocksWas; placeReady(); } blocksWas = -1; things = 0; cartOn = false; }
static void solid() { for (int i = 0; i < things; i++) { const Thing &t = thing[i]; if (MeshId m = meshFind(t.mesh); m >= 0) meshDrawScaled(m, {rotY(t.yaw), t.at}, v3(t.scale, t.scale, t.scale)); } }
/* a row of barrels and crates across the arena with a way round it on both sides */
static void barricade(V3 mid, V3 side) {
	const float yaw = atan2f(side.x, side.z);
	for (int i = 0; i < 7; i++) { const float x = (i - 3) * .92f; const bool crate = i % 3 == 1; put(crate ? "prop/crate" : "prop/barrel", mid + side * x, crate ? yaw + .1f * i : i * 1.3f, .47f, .9f); }
}

/* ------------------------------------------------------------------ the beginning */
/* who plays out of his own eyes has no body to be seen: in the story the camera stands outside, so he gets it back until the fight begins */
static bool eyes[2];
static void eyesOff() { for (int k = 0; k < 2; k++) if (game.side[k].first) { eyes[k] = true; game.side[k].first = false; } }
static void eyesOn() { for (int k = 0; k < 2; k++) if (eyes[k]) { eyes[k] = false; game.side[k].first = true; } }
/* Whoever falls again and again at the same place has it a little easier there each time, except on hard */
static int falls, fallsAt = -1;
void roadForget() { falls = 0; fallsAt = -1; }
static int pity() { return profile.set.difficulty < 2 && fallsAt == roadAt ? falls > 9 ? 9 : falls : 0; }
static float hardness() { return now().hard * (1 - .08f * pity()) * (profile.set.difficulty == 0 ? .72f : profile.set.difficulty == 1 ? 1 : 1.35f) * (R.two ? 1 + .045f * now().region : 1); }
static void start(int pad, int pad2) {
	const Stage &s = now(); const int level = profile.set.difficulty; const bool story = told != roadAt; giveBack(); bossLeave(); modeArena(s.arena);
	memset(&R, 0, sizeof R); R.two = pad2 >= 0; R.friendAt = -1; R.rest = 0; R.waiting = true; lead[0].k = lead[1].k = 0; scene.on = false;
	for (auto &d : game.side) {
		if (s.flags & ROAD_UNARMED) { d.kit.weapon = W_FIST; d.kit.fx = 0; d.kit.off = d.kit.offN = 0; d.kit.shield = false; }
		if (s.flags & ROAD_BARE) { memset(d.kit.armor, 0, sizeof d.kit.armor); d.kit.helmet = d.kit.plate = false; d.look.helm = 0; }
		d.mods.health = level == 0 ? 1.7f : level == 1 ? 1.25f : .95f; d.mods.resist = level == 0 ? .5f : level == 1 ? .75f : 1; d.mods.tough = level == 0 ? 1.5f : level == 1 ? 1.2f : 1; d.mods.breath = level == 0 ? 1.15f : 1;
		d.mods.health *= 1 + .14f * pity();
	}
	blocksWas = ground.blocks; openFight(pad, pad2); heartBegin(); kinBegin(true); if (level < 2) for (auto &f : fighters) if (f.player && has(f.c, HEAD)) bodies[f.c.body[HEAD]].tough *= level ? 1.6f : 2.5f;      /* a head goes last: nobody likes to lose a fight to the first blow */
	 directorLevel(clampf(.25f + s.region * .13f + (level - 1) * .35f, 0, 2));
	const Fighter &me_ = fighters[SLOT_RED]; const V3 f = rot(rotY(me_.yaw), v3(0, 0, -1)), side = v3(-f.z, 0, f.x);
	if (s.kind == KIND_WALL) {
		barricade(me_.pos + f * 6.1f, side); const int n = level + 2;
		for (int i = 0; i < n; i++) { Spawn a; a.type = foeKeep(foeHard(foes[FOE_ARCHER], hardness())); a.placed = true; a.at = me_.pos + f * 7.5f + side * ((i - (n - 1) * .5f) * 1.8f); a.yaw = me_.yaw + M_PI; spawn(a); }
	}
	if (s.kind == KIND_PROTECT) { cart = me_.pos + f * 3.4f - side * 1.5f; cartOn = true; put("prop/cart", cart, me_.yaw + 1.2f, .95f, 1.1f); }
	placeReady(); if (s.kind == KIND_PROTECT || s.kind == KIND_PAIR) friendComes(s.kind == KIND_PROTECT);
	if (s.flags & ROAD_UNARMED) {
		static const u8 tavern[] = {W_BOTTLE, W_BOTTLE, W_BOTTLE, W_ROCK, W_CLUB, W_BOTTLE, W_ROCK, W_TORCH, W_BOTTLE}, fish[] = {W_FISH, W_FISH, W_BOTTLE, W_KNIFE, W_FISH, W_ROCK, W_CLEAVER, W_CLUB}, giant[] = {W_ROCK, W_ROCK, W_SPEAR, W_HATCHET, W_BOMB, W_ROCK, W_TORCH, W_KNIFE, W_BOMB};
		if (s.region == 0) itemsScatter(tavern, sizeof tavern); else if (s.region == 4) itemsScatter(fish, sizeof fish); else itemsScatter(giant, sizeof giant);
	}
	eyesOff(); hudBanner("", "", GOOD, 0); R.seen = eventN; if (!story) told = roadAt; teller.begin(s.before, story ? TALES : 0); SYS_Report("LL road %d %s, hard %.2f\n", roadAt, s.name, hardness());
}
static void comes(int k) {
	const Encounter e = encounterGroup(now().groups[k], R.two ? 2 : 1, hardness(), R.round ? .3f : .6f); if (R.round++) { hudBanner(e.name ? e.name : "And more", e.text); announce(SAY_THEY_COME, 1); }
}
static void begins() {
	const Stage &s = now(); told = roadAt; game.stand = 0; eyesOn(); to(PH_FIGHT); R.rest = s.kind == KIND_WALL ? 0 : .5f;
	if (s.kind == KIND_BOSS) { bossStart(s.boss, hardness(), R.two ? 2 : 1, .5f); return; }
	hudBanner(s.name, starText(s, 1)); announce(SAY_FIGHT, 1); if (s.kind == KIND_WALL) { R.waiting = false; shout(fighters[2], "There he is!", 1.6f); }
}

/* ------------------------------------------------------------------ the special aim */
static bool counts(int aim) { return aim >= AIM_TAKE && aim != AIM_RANK && aim != AIM_FRIEND; }
static void listen() {
	const Stage &s = now(); int n = R.count;
	while (const Event *e = eventNext(R.seen)) {
		const bool by = person(e->who), foe_ = e->whom >= 0 && !person(e->whom) && fighters[e->whom].team != TEAM_PLAYER;
		if (by && foe_) { Stats &c = profile.stats; c.kills += e->type == E_KILL; c.limbs += e->type == E_LIMB; c.heads += e->type == E_HEAD; c.throws += e->type == E_THROWN; }
		if (e->type == E_PARRY && person(e->whom)) profile.stats.parries++;
		if (e->type == E_GOOD && person(e->who) && e->n == W_COINS) R.done += (int)e->power;
		if (e->type == E_SPARE && by && s.aim == AIM_KILLS) n++;       /* out of the fight is out of the fight */
		if (e->type == E_SPAWN && e->who >= 0) R.fed &= ~(1u << e->who);
		switch (s.aim) {
		case AIM_TAKE: n += by && foe_ && (e->type == E_LIMB || e->type == E_HEAD || e->type == E_HALF); break;
		case AIM_HEADS: n += by && foe_ && e->type == E_HEAD; break;
		case AIM_PARRY: n += e->type == E_PARRY && person(e->whom); break;
		case AIM_THROW: n += by && foe_ && e->type == E_THROWN; break;
		case AIM_DEFLECT: n += by && e->type == E_DEFLECT; break;
		case AIM_FALL: if (foe_ && !(R.fed >> e->whom & 1) && (e->type == E_HAZARD || (e->type == E_KILL && (e->n == K_BY_FALL || e->n == K_BY_SPIKES)))) { R.fed |= 1u << e->whom; n++; } break;
		case AIM_KICK: n += by && foe_ && e->type == E_KICK; break;
		case AIM_FINISH: n += by && e->type == E_FINISHED; break;
		case AIM_KILLS: n += by && foe_ && e->type == E_KILL; break;
		}
	}
	if (s.aim == AIM_RANK) { n = 0; for (int k = 0; k < 2; k++) if (fighters[k].player && styles[k].bestRank > n) n = styles[k].bestRank; }
	if (n != R.count) { const bool was = R.count >= s.aimN, is = n >= s.aimN; R.count = n; if (!was && (counts(s.aim) || is)) R.aimT = is ? 3 : 2; if (is && !was) play(U_READY, .8f); }
}
static bool aimMet() {
	const Stage &s = now(); bool ok = true;
	switch (s.aim) {
	case AIM_LIMBS_ON: for (auto &f : fighters) if (f.player) ok &= f.arms == 2 && f.legs == 2; return ok;
	case AIM_BLOOD: for (auto &f : fighters) if (f.player) ok &= f.state == ALIVE && f.blood >= s.aimN * .01f; return ok;
	case AIM_FRIEND: return mate() && mate()->blood >= s.aimN * .01f;
	}
	return R.count >= s.aimN;
}

/* ------------------------------------------------------------------ the end: everything is given and written down at once, shown later */
static struct { int stars, fresh, gold, before, shown, stamped, at; float t; Loot loot[6]; int loots; bool over; } P;      /* the prize. at: the loot that is shown, -1 the stars */
static void give(int slot, int item, bool show = true) { if (grant(slot, item) && show && P.loots < 6) P.loot[P.loots++] = {(s8)slot, (s8)item}; }
static void win() {
	const Stage &s = now(); fightEnd(R_WON); to(PH_WON); memset(&P, 0, sizeof P); P.at = -1; bool half = true; for (auto &f : fighters) if (f.player) half &= f.state == ALIVE && f.blood >= .5f;
	const int was = C.stars[roadAt]; P.stars = 1 | (aimMet() ? 2 : 0) | ((s.kind == KIND_SURVIVE ? half : R.clock <= s.seconds) ? 4 : 0); P.fresh = P.stars & ~was; P.before = profile.gold;
	P.gold = (was & 1 ? s.gold / 3 : s.gold) + ((P.fresh >> 1 & 1) + (P.fresh >> 2 & 1)) * (s.gold / 4) + R.done; goldAdd(P.gold);
	C.stars[roadAt] |= P.stars; const int sec = (int)clampf(R.clock, 1, 255); if (!C.best[roadAt] || sec < C.best[roadAt]) C.best[roadAt] = sec;
	if (s.loot.slot >= 0) give(s.loot.slot, s.loot.item);
	if (s.boss == BOSS_BONEKING) for (int k : {SL_SHOULDERS, SL_ARMS, SL_LEGS}) give(k, 5, false);
	if (s.boss == BOSS_MADKING) { give(SL_WEAPON, wareWeapon(W_KINGSWORD)); give(SL_SIGN, 7); }
	const int all = roadStarsAll(); if (all >= 10) give(SL_SIGN, 4); if (all >= 20) give(SL_SIGN, 5); if (all >= 40) give(SL_HELM, 12); if (all >= 55) give(SL_SIGN, 6);
	roadForget(); profile.stats.fights++; SYS_Report("LL road won %d, stars %d, gold %d, %.0f s, loot %d\n", roadAt, P.stars, P.gold, R.clock, P.loots);
}
static void fall(const char *why) { if (game.state != R_LOST) fightEnd(R_LOST); C.deaths++; if (fallsAt != roadAt) falls = 0; fallsAt = roadAt; falls++; R.lost = why; words = (words + 1 + rand() % 3) % lostN; to(PH_LOST); SYS_Report("LL road lost %d after %.0f s\n", roadAt, R.clock); }

/* ------------------------------------------------------------------ one frame of the fight */
/* it is over: who is left runs, and the dead fall apart */
static void scatter() {
	int k = 0; arenaDrop(); for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { if (f.mods.flags & MF_UNDEAD) kill(f, .15f + .2f * k++, -1, K_BY_OTHER); else mindFlee(f, minds[f.id], 30); }
}
static void playing(float dt) {
	const Stage &s = now(); listen(); if (R.aimT > 0) R.aimT -= dt; R.clock += dt; if (game.state == R_LOST) { fall(NULL); return; }
	if (R.friendAt >= 0) { Fighter *f = mate(); if (f) R.friendLast = f->blood; else if (s.kind == KIND_PROTECT) { R.friendLast = 0; fall("Nan Stitch is dead"); return; } else R.friendLast = 0; }
#ifdef LL_QUICK   /* tests: the fight is won or lost after so many seconds */
	if (R.clock > LL_QUICK) { arenaDrop(); for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) kill(f, 0, 1, K_BY_BLOOD); win(); return; }
#endif
	if (s.kind == KIND_BOSS) { bossStep(dt); if (bossAlive() || R.clock < 5) R.rest = 0; else if ((R.rest += dt) > .8f || arenaClear()) { scatter(); win(); } return; }
	if (s.kind == KIND_SURVIVE) {
		const float left = s.seconds - R.clock; if (left > 6 && (R.rest -= dt) <= 0 && arenaCount(TEAM_ENEMY) <= (R.two ? 3 : 1 + profile.set.difficulty)) { comes(R.group); do R.group = (R.group + 1) % 3; while (!s.groups[R.group]); R.rest = 7; }
		if (left < 10 && left > 0 && (int)left != (int)(left + dt)) play(S_DRUM, .5f, 1.1f);
		if (left <= 0) {
			play(S_BOOM, .6f); announce(SAY_LAST_STANDING, 2); scatter();
			win();
		}
		return;
	}
	if (!R.waiting && arenaClear()) {
		if (R.group >= 3 || !s.groups[R.group]) { win(); return; }
		R.waiting = true; R.rest = 1.9f; event(E_CLEAR, -1, -1, v3(0, 0, 0), 0, R.round); for (int k = 0; k < 2; k++) { playerRise(k); if (fighters[k].player) heal(fighters[k], .25f); }
	}
	if (R.waiting && (R.rest -= dt) <= 0) { R.waiting = false; comes(R.group++); }
}

/* ------------------------------------------------------------------ pictures for the stories */
static void shot(bool on, float dt) {        /* the knight from the front and a little from below, the wide arena when nobody in particular speaks */
	static float k, m; m += dt; k = on ? 1 : fmaxf(0, k - dt * 1.4f); if (k <= 0) { lead[0].k = lead[1].k = 0; scene.on = false; return; }
	const Fighter &a = fighters[SLOT_RED]; V3 eye, at; float fov; const bool wide = teller.at < teller.n && teller.t[teller.at].who == NOBODY_ && on;
	if (wide) stageView("menu", dt, eye, at, fov);
	else { const V3 f = rot(rotY(a.yaw), v3(0, 0, -1)), r = v3(-f.z, 0, f.x); eye = a.pos + f * 2.5f + r * (1.25f + .12f * sinf(m * .25f)) + v3(0, 1.45f, 0); at = a.pos + r * (R.friendAt >= 0 ? .4f : -.15f) + v3(0, 1.02f, 0); fov = 46; }
	if (R.two) { scene = {on, eye, at, fov}; return; }
	if (on) lead[1] = {1, eye, at, fov}; else lead[1].k = k;
}

/* ------------------------------------------------------------------ stars, gold, loot */
static const float STAR0 = .55f, STARS = .6f; enum { COINS = 18 };
static float coinsFrom() { return STAR0 + STARS * 3 + .25f; }
static int coinsN() { return P.gold < COINS ? P.gold : COINS; }
static float allDone() { return coinsFrom() + coinsN() * .055f + .75f; }
static bool reward(const Nav &nav, float dt) {      /* false: over */
	P.t += dt;
	if (P.at < 0) {
		while (P.stamped < 3 && P.t > STAR0 + STARS * P.stamped + .16f) { if (P.stars >> P.stamped & 1) { play(S_STAMP, 1, 1 + .06f * P.stamped); if (P.fresh >> P.stamped & 1) play(U_READY, .5f, 1 + .12f * P.stamped); inputRumble(game.side[1].pad, .12f); if (R.two) inputRumble(game.side[0].pad, .12f); } P.stamped++; }
		int landed = 0; for (int i = 0; i < coinsN(); i++) landed += P.t > coinsFrom() + i * .055f + .55f; if (landed > P.shown) { P.shown = landed; play(S_COIN, .5f, .95f + .1f * rnd()); }
		if (nav.ok && P.t < allDone()) { P.t = allDone(); play(U_MOVE); return true; }
	} else if (nav.ok && P.t < .4f) return true;
	if (!nav.ok) return true;
	if (++P.at < P.loots) { P.t = 0; play(U_UNLOCK); if (P.loot[P.at].slot == SL_WEAPON) announce(SAY_NEW_WEAPON, 2); return true; }
	play(U_OK); return false;
}
static float pop(float t) { return t <= 0 ? 0 : t < .16f ? lerpf(2.6f, .92f, t / .16f) : t < .3f ? lerpf(.92f, 1, (t - .16f) / .14f) : 1; }      /* a stamp comes down */
static void rewardDraw() {
	const float Rr = uiRight(), a = clampf(P.t * 4, 0, 1); char b[96]; const Stage &s = now(); rect(-120, 0, 880, 480, {14, 6, 10, (u8)(P.at < 0 ? 120 * a : 170)});
	/* the purse */
	const int n = coinsN(), sum = n && P.at < 0 ? P.before + P.gold * P.shown / n : P.before + P.gold; snprintf(b, sizeof b, "%d", sum); const float pw = textW(F_TITLE, 28, b) + 62, px = Rr - 24 - pw; uiNine("panel", px, 18, pw, 46, 18); uiPic("things", "coin", px + 12, 27, 28, 28); text(F_TITLE, px + 46, 25, 28, GOOD, -1, "%s", b);
	if (P.at < 0) {
		const float y = 66 + (1 - a) * 20; uiNine("paper", 70, y, 500, 322, 32); text(F_TITLE, 320, y + 22, 40, INKRED, 0, "%s", s.name); snprintf(b, sizeof b, "Won in %d:%02d", (int)R.clock / 60, (int)R.clock % 60); text(F_TEXT, 320, y + 70, 21, INK, 0, "%s", b);
		for (int i = 0; i < 3; i++) {
			const float x = 160 + i * 160, cy = y + 150, k = pop(P.t - STAR0 - STARS * i); uiPicMid("icons", "star", x, cy, 92, 92, {70, 40, 26, 70});
			if ((P.stars >> i & 1) && k > 0) { uiPicMid("icons", "star", x, cy, 92 * k, 92 * k, {255, 196, 72, (u8)(k > 1.6f ? 160 : 255)}); }
			uiWrap(F_TEXT, x, cy + 50, 19, 148, P.stars >> i & 1 ? INK : Col{61, 33, 23, 150}, 0, starText(s, i));
		}
		{ snprintf(b, sizeof b, "+%d", P.gold); const float gw = textW(F_TITLE, 32, b) + 42; uiPic("things", "coin", 320 - gw * .5f, y + 258, 34, 34); text(F_TITLE, 320 - gw * .5f + 42, y + 256, 32, INK, -1, "%s", b); }
		for (int i = 0; i < n; i++) { const float u = (P.t - coinsFrom() - i * .055f) / .55f; if (u <= 0 || u >= 1) continue; const float e = u * u * (3 - 2 * u), x = lerpf(280, px + 26, e), cy = lerpf(y + 275, 41, e) - 70 * sinf(M_PI * u) * (.5f + .1f * (i % 6)); uiPicMid("things", "coin", x, cy, 26 * fabsf(cosf(P.t * 11 + i)) + 5, 26); }
		uiKeys(P.t < allDone() ? "a Quicker" : "a Go on"); return;
	}
	const Loot &l = P.loot[P.at]; const Ware w = wareOf(l.slot, l.item); const float k = P.t < .25f ? lerpf(.5f, 1.08f, P.t / .25f) : lerpf(1.08f, 1, clampf((P.t - .25f) * 6, 0, 1)), g = .75f + .25f * sinf(P.t * 3); const bool weapon = !strcmp(w.atlas, "weapons");
	uiGlow(170, 96, 300, 190, {255, 180, 70, (u8)(200 * g)}); uiNine("panel", 150, 82, 340, 300, 30); text(F_TEXT, 320, 96, 21, DIM, 0, "New in your armoury: %s", slotNames[l.slot]);
	const Col c = l.slot == SL_COLOUR ? signColour(l.item) : Col{255, 255, 255, 255}; if (w.pic) uiPicMid(w.atlas, w.pic, 320, 180, (weapon ? 230 : 118) * k, (weapon ? 115 : 118) * k, c);
	fitText(F_TITLE, 320, 252, 38, 300, GOOD, 0, w.name); uiWrap(F_TEXT, 320, 302, 21, 300, WHITE, 0, w.text); uiKeys("a Take it");
}

/* ------------------------------------------------------------------ the mode */
static bool talk() { return R.phase == PH_BEFORE || R.phase == PH_AFTER || R.phase == PH_REWARD; }
static bool step(float dt, const Nav &pressed) {
	Nav nav = pressed;
	R.t += dt; const Stage &s = now();
	switch (R.phase) {
	case PH_SETTLE: game.stand = 2; if (++R.frame > 2) { if (teller.n) to(PH_BEFORE); else begins(); } break;
	case PH_BEFORE: game.stand = 2; if (!teller.step(nav, dt)) begins(); break;
	case PH_FIGHT: playing(dt); break;
	case PH_WON: if (R.t > 2.6f && !showing()) { profileSave(); teller.begin(s.after, TALES - 1); to(teller.n ? PH_AFTER : PH_REWARD); } break;
	case PH_AFTER: if (!teller.step(nav, dt)) to(PH_REWARD); break;
	case PH_REWARD: if (!R.paid) R.paid = !reward(nav, dt); if (R.paid && !(kinAfter && kinAfter(nav, dt))) return false; break;
	case PH_LOST: if (R.t > 1.5f && !(kinAfter && kinAfter(nav, dt))) { if (nav.ok) { play(U_OK); modeStart(campaign, game.side[1].pad, R.two ? game.side[0].pad : -1); R.t = -9; } else if (nav.back) { play(U_BACK); return false; } } break;
	}
	if (R.phase >= PH_WON && R.phase <= PH_REWARD) for (auto &f : fighters) if (f.player && f.state == ALIVE) { f.safe = 2; f.status[ST_BLEED] = f.status[ST_BURN] = f.status[ST_POISON] = 0; f.blood = fmaxf(f.blood, .12f); }
	shot(R.phase <= PH_BEFORE && (teller.n || R.phase == PH_SETTLE), dt); return true;
}
static void bar(float x, float y, float w, const char *name, float v) { rect(x, y + 22, w, 9, {20, 10, 14, 170}); rect(x + 1, y + 23, (w - 2) * clampf(v, 0, 1), 7, v > .35f ? Col{120, 190, 96, 255} : BAD); text(F_TEXT, x, y, 18, WHITE, -1, "%s", name); }
static void draw(int slot, float left, float right) {
	const Stage &s = now(); if (R.phase != PH_FIGHT) return; char b[48], c[64]; const float mid = (left + right) * .5f;
	if (s.kind == KIND_SURVIVE) { const int n = (int)clampf(s.seconds - R.clock, 0, 999) + 1; snprintf(b, sizeof b, "%d:%02d", n / 60, n % 60); hudInfo(slot, b, R.aimT > 0 ? NULL : "Hold out"); }
	if (R.aimT > 0) {
		const float a = clampf(R.aimT * 2, 0, 1); const bool is = R.count >= s.aimN; if (is) snprintf(b, sizeof b, "Done"); else snprintf(b, sizeof b, "%d of %d", R.count, s.aimN); snprintf(c, sizeof c, "%s", aimText(s)); const float w = fmaxf(textW(F_TEXT, 18, c), 90) + 54, y = 92;
		uiNine("panel", mid - w * .5f, y, w, 50, 16, {255, 255, 255, (u8)(230 * a)}); uiPic("icons", "star", mid - w * .5f + 10, y + 12, 26, 26, is ? Col{255, 210, 90, (u8)(255 * a)} : Col{150, 120, 100, (u8)(255 * a)}); Col k = is ? GOOD : WHITE; k.a = (u8)(255 * a); text(F_TITLE, mid - w * .5f + 42, y + 4, 21, k, -1, "%s", b); k = DIM; k.a = (u8)(180 * a); text(F_TEXT, mid - w * .5f + 42, y + 27, 17, k, -1, "%s", c);
	}
	if (R.friendAt >= 0) { hudInfo(slot, "", NULL); bar(uiRight() - 134, 12, 130, pal.name, R.friendLast); }
}
static void screen() {
	if (R.phase >= PH_WON && kinPage && kinPage()) return;
	if (R.phase == PH_BEFORE || R.phase == PH_AFTER) teller.draw(false);
	if (R.phase == PH_REWARD) rewardDraw();
	if (R.phase == PH_LOST && R.t > 1.5f) {
		const Stage &s = now(); const float a = clampf((R.t - 1.5f) * 3, 0, 1); rect(-120, 0, 880, 480, {14, 6, 10, (u8)(110 * a)}); text(F_TITLE, 320, 84, 62, BAD, 0, "%s", R.lost ? R.lost : "You fell");
		const char *says = s.kind == KIND_BOSS && words % 2 == 0 ? bosses[s.boss].hint : lostWords[words];
		const float L = uiLeft() + 30, W = uiRight() - uiLeft() - 60; rect(-120, 418, 880, 62, {14, 6, 10, 255}); uiNine("paper", L, 306, W, 124, 26, {255, 255, 255, (u8)(255 * a)}); rect(L + 12, 314, 108, 108, INK); rect(L + 14, 316, 104, 104, FACEBACK); stageFace(speakers[GRISTLE], L + 66, 368, 104, R.t < 4); text(F_TITLE, L + 134, 319, 23, INKRED, -1, "%s", speakers[GRISTLE].name); uiWrap(F_TEXT, L + 134, 348, 22, W - 160, INK, -1, says); if (pity() >= 2) text(F_TEXT, 320, 278, 19, {255, 236, 190, (u8)(255 * a)}, 0, "They are tired too. The next try is a little easier."); uiKeys("a Again   b Back to the map", 446);
	}
}
static void leave() { giveBack(); eyesOn(); bossLeave(); lead[0].k = lead[1].k = 0; scene.on = false; if (R.phase == PH_FIGHT) told = -1; }
static void paused() {
	const Stage &s = now(); const float w = 640 <= uiRight() - uiLeft() - 160 ? 250 : 0; if (!w || R.phase != PH_FIGHT) return; const float x = 500, y = 96; char b[96]; uiNine("panel", x, y, uiRight() - x - 8, 210, 24); const float iw = uiRight() - x - 36;
	fitText(F_TITLE, x + 16, y + 12, 24, iw, GOOD, -1, s.name); uiWrap(F_TEXT, x + 16, y + 42, 18, iw, DIM, -1, s.what);
	for (int i = 0; i < 3; i++) { const bool have = C.stars[roadAt] >> i & 1; uiPic("icons", "star", x + 14, y + 92 + i * 34, 20, 20, have ? Col{255, 214, 110, 255} : Col{150, 125, 105, 130}); if (i == 1 && counts(s.aim)) snprintf(b, sizeof b, "%s (%d)", starText(s, i), R.count); else snprintf(b, sizeof b, "%s", starText(s, i)); uiWrap(F_TEXT, x + 40, y + 92 + i * 34, 17, iw - 26, have ? GOOD : WHITE, -1, b); }
}
const Mode campaign = {"The Road to the Crown", start, step, NULL, draw, screen, leave, true, solid, NULL, talk, paused};

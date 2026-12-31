/* The brawl: see brawl.h. How a mode is made: openFight(), then spawn() until arenaClear(), and fightEnd() when it is over. */
#include "cleaner.h"
#include "brawl.h"
#include "bosses.h"
#include "encounter.h"
#include "fight.h"
#include "items.h"
#include "kin.h"
#include "menu.h"
#include "mind.h"
#include "heart.h"
#include "hud.h"
#include "ui.h"
#include <stdio.h>

static int wave; static float rest; static bool fighting; static u32 seen; int brawlOnly = -1; BrawlSet brawlSet = {NULL, -2, 1}; BrawlSum brawlSum;
int brawlWave() { return wave; }
/* who comes from which wave on, and how often */
static const struct { u8 foe, from; float often; } who[] = {{FOE_PEASANT, 1, 3}, {FOE_THROWER, 2, .8f}, {FOE_SKELETON, 3, 1.6f}, {FOE_SWORDSMAN, 3, 1.4f}, {FOE_ARCHER, 4, .8f}, {FOE_SPEARMAN, 4, 1}, {FOE_SHIELDMAN, 5, 1}, {FOE_ODO, 5, .4f},
	{FOE_BERTA, 6, .4f}, {FOE_BRUTE, 5, .35f}, {FOE_GRIM, 7, .4f}, {FOE_ROLAND, 8, .4f}, {FOE_CHAMPION, 9, .4f}};
static void next() {
	wave++; brawlSum.wave = wave;
	fighting = true; rest = 0; directorLevel(clampf(.5f + wave * .09f, 0, 2)); event(E_WAVE, -1, -1, v3(0, 0, 0), 0, wave); char s[24]; snprintf(s, sizeof s, "Wave %d", wave); if (brawlSet.theme == -2) hudBanner(s); SYS_Report("LL wave %d begins, blood %.2f\n", wave, me.blood);
#ifndef LL_BOSSHARD
#define LL_BOSSHARD 1
#endif
#ifdef LL_BOSS   /* test: one of the bosses at once; he is also what the replay is tried with */
	bossStart(LL_BOSS, LL_BOSSHARD, game.coop ? 2 : 1); return;
#endif
#ifdef LL_GROUP  /* test: a named group of encounter.h, or LL_THEME with wave LL_WAVE */
	encounterGroup(LL_GROUP, game.coop ? 2 : 1); return;
#elif defined LL_THEME
	{ Encounter e = encounterWave(LL_WAVE + wave - 1, LL_THEME, game.coop ? 2 : 1); SYS_Report("LL %s, %d foes\n", e.name ? e.name : "-", e.foes); return; }
#endif
	if (brawlSet.theme > -2) { /* from the menu: groups with a character, now and then something else altogether */
		const int n = game.coop ? 2 : 1; const float hard = (wave < 9 ? .66f + .04f * wave : 1 + .05f * (wave - 9)) * (n > 1 ? 1.1f : 1);
		if (wave % 5 == 0) { /* every fifth wave is one of the six bosses, alone; after the last one they come again in any order, and harder */
			const int k = wave / 5 - 1; static int last = -1; int b = k < BOSSES ? k : rand() % BOSSES; if (b == last) b = (b + 1) % BOSSES; last = b;
			bossStart(b, (.92f + .07f * k) * (n > 1 ? 1.1f : 1), n, .8f); hudBanner(bosses[b].name, bosses[b].title, {255, 150, 130, 255}, 3.2f); return;
		}
		const Encounter e = encounterWave(wave, brawlSet.theme < 0 ? THEME_MIXED : brawlSet.theme, n, hard, .5f); if (e.name) hudBanner(e.name, e.text); else hudBanner(s); return;
	}
	int purse = 3 + wave + wave / 3; if (game.coop) purse = purse * 3 / 2;
	if (wave % 5 == 0) { spawn(foes[FOE_BRUTE], .5f); purse -= foes[FOE_BRUTE].cost; }
	float delay = 0; bool archer = false;
	for (int tries = 0; purse > 0 && tries < 60; tries++) {
		float sum = 0; for (auto &w : who) if (w.from <= wave) sum += w.often;
		float r = rnd() * sum; int k = 0; for (auto &w : who) { if (w.from > wave) continue; k = w.foe; if ((r -= w.often) <= 0) break; }
		if (brawlOnly >= 0) k = brawlOnly;
		if (foes[k].cost > purse || (k == FOE_ARCHER && archer)) { if (brawlOnly >= 0) break; continue; }
		archer |= k == FOE_ARCHER; purse -= foes[k].cost; spawn(foes[k], delay); delay += tries < 3 ? .3f : 1.4f;
	}
}
/* who leaves or starts again in the middle keeps what he has done */
static void brawlLeave() { if (brawlSum.kills && brawlSum.over == 0 && brawlBill) brawlBill(); brawlSum = {}; bossLeave(); }
static void brawlStart(int pad, int pad2) {
	brawlLeave();
	if (brawlSet.arena) { static const char *const any[] = {"pit", "yard", "forest", "bridge", "crypt", "snow", "colosseum", "forge", "throne"}; static int last = -1; int k; do k = rand() % 9; while (k == last); last = k; modeArena(*brawlSet.arena ? brawlSet.arena : any[k]); }
	openFight(pad, pad2); heartBegin(); kinBegin(true); wave = brawlSet.from - 1; brawlSum = {}; seen = eventN;
#ifdef LL_WALK   /* =2 in the list of walk.cpp: one scratch and he falls; =4: a brute who only leaps; =200 + n: from wave n on */
	extern int walkPlay; if (walkPlay > 200) wave = walkPlay - 201; if (walkPlay == 2) for (int s = 0; s < 2; s++) if (fighters[s].player) fighters[s].blood = .03f;
	if (walkPlay == 4) { static const Attack hop[] = {{"Leap", SW_LEAP, .5f, 1, .3f, 6, 0, 0, 0, 1, AT_PLAIN}}; static Foe b; b = foes[FOE_BRUTE]; b.flags |= FB_EAGER; b.brain = [](Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) { m.list = hop; m.n = 1; if (mindCommon(A, D, m, w, dt)) return; mindStrike(A, *D, m, hop[0]); }; Spawn s; s.type = &b; s.placed = true; s.at = me.pos + rot(rotY(me.yaw), v3(0, 0, -3)); s.yaw = me.yaw + M_PI; spawn(s); }
#endif
	rest = 2.2f; fighting = false;
	static const u8 things[] = {W_ROCK, W_BOTTLE, W_KNIFE, W_BOMB, W_CLUB, W_AXE, W_TORCH, W_FLAIL}; itemsScatter(things, 8);
}
static bool brawlStep(float dt, const Nav &pressed) {
	Nav nav = pressed;
	while (const Event *e = eventNext(seen)) {
		if (e->type == E_SPARE) brawlSum.spared++;
		if (e->who < 0 || e->who > 1 || !fighters[e->who].player || e->whom < 0 || fighters[e->whom].team != TEAM_ENEMY) continue;
		brawlSum.kills += e->type == E_KILL; brawlSum.heads += e->type == E_HEAD; brawlSum.limbs += e->type == E_LIMB;
	}
	if (game.state == R_FIGHT && fighting) brawlSum.time += dt;
	if (game.state == R_LOST) {
		if (brawlSum.over == 0 && brawlBill) brawlBill();
		brawlSum.over += dt;
#if LL_AUTO >= 8
		if (game.t > 3) { brawlStart(game.side[1].pad, game.coop ? game.side[0].pad : -1); return true; }
#endif
		if (brawlSum.over < 1.7f) return true;
		if (kinAfter && kinAfter(nav, dt)) return true;
		if (nav.back) return false;
		if (nav.ok) brawlStart(game.side[1].pad, game.coop ? game.side[0].pad : -1);
	}
#ifdef LL_BOSS
	bossStep(dt); if (game.state == R_FIGHT && fighting && !bossAlive()) { fighting = false; fightEnd(R_WON); SYS_Report("LL boss beaten\n"); } if (game.state == R_WON && game.t > 8) brawlStart(game.side[1].pad, -1);
#endif
#ifndef LL_BOSS
	if (boss.id >= 0) bossStep(dt * game.slow);
#endif
	if (game.state != R_FIGHT) return true;
	cleanerWanted();
	if (fighting && arenaClear() && !(boss.id >= 0 && bossAlive())) {
		const bool big = boss.id >= 0; if (big) bossLeave();
		fighting = false; rest = big ? 4.5f : 3.2f; event(E_CLEAR, -1, -1, v3(0, 0, 0), 0, wave); hudBanner("Cleared");
		for (int s = 0; s < 2; s++) { playerRise(s); if (fighters[s].player) heal(fighters[s], big ? .8f : .35f); }
		if (wave % 2 == 0) { static const u8 gift[] = {W_GREAT, W_HALBERD, W_HAMMER, W_SCIMITAR, W_SCYTHE, W_CLEAVER, W_HATCHET, W_BOMB, W_FALX, W_SPEAR}; u8 g[2] = {gift[rand() % 10], gift[rand() % 10]}; itemsScatter(g, 2); }
	}
	if (!fighting && !(cleanerHolds() && rest < 1) && (rest -= dt * game.slow) <= 0) next();
	return true;
}
static void brawlHud(int slot, float left, float right) {
	char s[24], t[24]; snprintf(s, sizeof s, "Wave %d", wave < 1 ? 1 : wave); snprintf(t, sizeof t, "%d left", arenaCount(TEAM_ENEMY)); hudInfo(slot, s, fighting ? t : NULL); (void)left; (void)right;
}
static bool brawlTalk() { return brawlSum.over > .9f; }
const Mode brawl = {"Brawl", brawlStart, brawlStep, NULL, brawlHud, brawlScreen, brawlLeave, true, NULL, NULL, brawlTalk};

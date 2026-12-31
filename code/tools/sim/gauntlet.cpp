/* The gauntlet on the PC: gauntlet.sh <runs> [runs|boons|all|log]
 * runs: how long runs last, how far they go, what the stand-in took · boons: every boon at its highest level for some waves, how much further a run gets with it ·
 * PICK=-1 chooses at random, -2 (usual) like somebody who thinks, a number always that one. WAIT=8: seconds before each choice, for the length of a run. HARD=0..2
 * boons: ONLY=<boon> one alone, BASE=<wave> BASET=<s> known already
 * all: everything at once and each alone at every level for a while, only to see that nothing breaks · log: one run told in full */
#include "../../source/gauntlet.h"
#include "../../source/encounter.h"
#include "../../source/bosses.h"
#include "../../source/input.h"
#include "../../source/items.h"
#include "../../source/mind.h"
#include "../../source/place.h"
#include "../../source/profile.h"
#include "../../source/sound.h"
#include "../../source/style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {}
void play(Snd, float, float) {} void playAt(Snd, V3, float, float) {} void loopAt(int, Snd, V3, float, float) {} void announce(Line, int, Line) {} bool announcing() { return false; } void voice(float, Voice, const V3 *, int, Throat, float) {} void crowdLevel(float) {} void soundSlow(float) {} void ambience(const char *) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {} float textW(Font, float, const char *) { return 0; }
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind; extern float autoSkill;
bool saveGameLoad(void *, u32, u32) { return false; } bool saveGameStore(const void *, u32, u32) { return true; }
void gauntletHud(int, float, float) {} void gauntletScreen() {} void gauntletSolid() {} void gauntletShine(int) {}
void armouryBegin() {} void introWish(const char *, const char *) {} bool showing() { return false; } void hudBanner(const char *, const char *, Col, float) {} void hudGain(int, int, int, V3) {}
/* the ground of an arena without its pictures */
void modeArena(const char *name) {
	char f[80]; snprintf(f, sizeof f, "assets/out/arena/%s.txt", name); FILE *h = fopen(f, "r"); if (!h) { printf("no arena %s\n", name); exit(1); }
	memset(&ground, 0, sizeof ground); hazardN = 0; ground.margin = .6f; char line[200]; const float D = M_PI / 180;
	while (fgets(line, sizeof line, h)) {
		char k[20] = "", w[20] = ""; float v[8] = {}; sscanf(line, "%19s", k); int n = sscanf(line, "%*s %f %f %f %f %f %f", v, v + 1, v + 2, v + 3, v + 4, v + 5); char *rest = line + strlen(k); sscanf(rest, "%19s", w); float q[8] = {}; int m = sscanf(rest, "%*s %f %f %f %f %f", q, q + 1, q + 2, q + 3, q + 4);
		if (!strcmp(k, "bound") && ground.bounds < 8) { bool c = !strcmp(w, "circle"); ground.bound[ground.bounds++] = {c, q[0], q[1], q[2], q[2], q[3]}; }
		if (!strcmp(k, "wall") && ground.walls < 32) ground.wall[ground.walls++] = {v[0], v[1], v[2], v[3], n > 4 ? v[4] : 2};
		if (!strcmp(k, "block") && ground.blocks < 48) ground.block[ground.blocks++] = {v[0], v[1], v[2], n > 3 ? v[3] : 3};
		if (!strcmp(k, "spawn") && ground.spawns < 24) ground.spawn[ground.spawns++] = {!strcmp(w, "enemy"), q[0], q[1], q[2] * D + (float)M_PI};
		if (!strcmp(k, "gate") && ground.gates < 8) ground.gate[ground.gates++] = {v3(v[0], v[1], v[2]), v[3] * D + (float)M_PI};
		if (!strcmp(k, "hazard") && hazardN < 12) { int kind = !strcmp(w, "spikes") ? HZ_SPIKES : !strcmp(w, "fire") ? HZ_FIRE : !strcmp(w, "pit") ? HZ_PIT : HZ_BLADE; float hx = q[2] * .5f; hazards[hazardN] = {(u8)kind, v3(q[0], 0, q[1]), hx, m > 3 ? q[3] * .5f : hx, q[4] * D, hazardN * 1.7f}; hazardN++; }
	}
	fclose(h); placeReady();
}
static int hard_ = 1; static const float DT = 1 / 60.f; static int coop; static float menus; static const Nav none = {-1, 0, 0, false, false, false};
static long stuck; static const char *why = "";
/* who is still there when a wave does not end */
static void whoIsLeft() {
	printf("  STUCK wave %d phase %d state %d in %s, %d wanted\n", run.wave, run.phase, game.state, run.arena, arenaCount(TEAM_ENEMY));
	for (auto &f : fighters) if (f.state != DOWN) printf("    %d %s state %d team %d blood %.2f at %.1f %.1f, fallen %.1f, legs %d arms %d, weapon %s\n", f.id, f.name, f.state, f.team, f.blood, f.pos.x, f.pos.z, f.fallen, f.legs, f.arms, weapons[f.weapon].name);
}
static void frame() {
	bool own = gauntlet.busy(); if (own) menus += DT; gauntlet.step(DT, none); if (!gauntlet.busy()) fightStep(DT);
	for (auto &f : fighters) if (f.state != DOWN && !(f.pos.x == f.pos.x && fabsf(f.pos.x) < 60 && fabsf(f.pos.z) < 60 && f.blood == f.blood)) { printf("BROKEN fighter %d at %.1f %.1f blood %.2f wave %d\n", f.id, f.pos.x, f.pos.z, f.blood, run.wave); exit(1); }
}
static void start() { gauntlet.start(0, coop ? 1 : -1); menus = 0; }
/* until the end or the limit; returns false when a wave does not end */
static bool play_(float limit, int stop) {
	int wave = 0; float since = 0; for (float t = 0; t < limit && run.phase != GP_BILL && run.wave <= stop; t += DT) { frame(); since += DT; if (run.wave != wave) { wave = run.wave; since = 0; } if (since > 420) { stuck++; printf("STUCK in wave %d phase %d, %d enemies:", run.wave, run.phase, arenaCount(TEAM_ENEMY)); for (auto &f : fighters) if (f.state == ALIVE) printf(" %s %.1f,%.1f b%.2f", f.name, f.pos.x, f.pos.z, f.blood); printf("\n"); return false; } }
	return true;
}
static float average(int runs, int pick, int stop, float *time = NULL) { float sum = 0, t = 0; for (int r = 0; r < runs; r++) { srand(1000 + r); start(); if (pick >= 0) { while (boonHas(1, pick) < boons[pick].most) { boonGive(1, pick); if (coop) boonGive(0, pick); } } play_(3000, stop); sum += run.phase == GP_BILL ? run.wave : stop + 1; t += run.time; } if (time) *time = t / runs; return sum / runs; }
int main(int n, char **v) {
	auto env = [](const char *k, float d) { return getenv(k) ? (float)atof(getenv(k)) : d; }; const int runs = n > 1 ? atoi(v[1]) : 20; const char *what = n > 2 ? v[2] : "runs";
	autoKind = (int)env("MODE", 10); autoSkill = env("SKILL", .5f); coop = (int)env("COOP", 0); autoWait = env("WAIT", 0); autoPick = (int)env("PICK", -2); if (getenv("HARD")) hard_ = atoi(getenv("HARD")); gauntletFrom = (int)env("FROM", 1); profileInit(); profile.set.difficulty = hard_; srand((int)env("SEED", 5)); memset(bodies, 0, 0);
	const int one = (int)env("ONE", -1); for (int i = 0; i < UPGRADES; i++) profile.gauntlet.upgrades[i] = one < 0 || one == i ? (u8)fminf(upgrades[i].most, env("UP", 0)) : 0;      /* ONE: only this upgrade has the level UP */ profile.gauntlet.upgrades[UP_WEAPON] = profile.gauntlet.upgrades[UP_WEAPON + 1] = (int)env("WEAPON", 0); const GauntletSave fresh = profile.gauntlet;
	if (!strcmp(what, "runs") || !strcmp(what, "log")) {
		int hist[80] = {}, taken[BOONS] = {}; float wave = 0, time = 0, menu = 0, kills = 0, earned = 0, gold = 0; long boon = 0; int bossesDown = 0, dares = 0, won = 0; float whole = 0, clearT = 0, purse = 0; clock_t c = clock(); float byWave[80] = {}, atWave[80] = {}; simTalk = !strcmp(what, "log");
		for (int r = 0; r < runs; r++) {
			if (!(int)env("KEEP", 0)) profile.gauntlet = fresh; start(); int last = 0; float t0 = 0, t = 0; for (; t < 9000 && run.phase != GP_BILL; t += DT) { frame(); clearT += !gauntlet.busy() && !run.fighting ? DT : 0; if (run.wave != last) { if (last && last < 80) { byWave[last] += run.time - t0; atWave[last]++; } last = run.wave; t0 = run.time; } if ((run.fighting && run.time - t0 > 240) || t > 8990) { stuck++; why = "long"; whoIsLeft(); break; } }
			whole += t; won += run.won; wave += run.wave; time += run.time; menu += menus; kills += run.kills; hist[run.wave < 80 ? run.wave : 79]++; earned += run.earned; gold += run.gold; purse += bags[1].gold; bossesDown += run.bosses; dares += run.dares; for (int i = 0; i < BOONS; i++) { taken[i] += bags[1].level[i]; boon += bags[1].level[i]; }
		}
		printf("wave %.1f on average, %.0f s of fighting, %.0f kills, %.1f boons, %.0f gold (%.0f not spent), renown %.1f, bosses %.2f, dares %.2f a run, %ld stuck %s, %.0f s\n  %d of %d beat the last boss; between waves %.0f s outside of menus, %.1f minutes in all, %.1f when the hands are half as quick\n  ends in wave:", wave / runs, time / runs, kills / runs, boon / (float)runs, gold / runs, purse / runs, earned / runs, bossesDown / (float)runs, dares / (float)runs, stuck, why, (clock() - c) / (float)CLOCKS_PER_SEC, won, runs, clearT / runs, whole / runs / 60, (whole + time * .6f) / runs / 60);
		for (int i = 0; i < 80; i++) if (hist[i]) printf(" %d:%d", i, hist[i]); printf("\n  seconds of each wave:"); for (int i = 1; i < 40; i++) if (atWave[i]) printf(" %d:%.0f", i, byWave[i] / atWave[i]);
		if (simTalk) { printf("\n  taken:"); for (int i = 0; i < BOONS; i++) if (taken[i]) printf(" %s %d,", boons[i].name, taken[i]); } printf("\n"); return 0;
	}
	if (!strcmp(what, "boons")) {
		const int stop = (int)env("STOP", 40); float t0 = env("BASET", 0), base = env("BASE", 0); if (base == 0) { base = average(runs * 2, -1, stop, &t0); printf("without: wave %.2f, %.0f s\n", base, t0); } int from = (int)env("ONLY", -1);
		for (int i = from < 0 ? 0 : from; i < (from < 0 ? BOONS : from + 1); i++) { memset(boonUsed, 0, sizeof boonUsed); float t, w = average(runs, i, stop, &t); printf("%-18s %-9s %d  %+5.2f waves  %+4.0f s  did %.1f a run\n", boons[i].name, families[boons[i].family].name, boons[i].rank, w - base, t - t0, boonUsed[i] / (float)runs); fflush(stdout); }
		return 0;
	}
	/* nothing may break: each boon at each level, then all of them */
	for (int i = 0; i < BOONS; i++) for (int l = 1; l <= boons[i].most; l++) { start(); for (int k = 0; k < l; k++) { boonGive(1, i); if (coop) boonGive(0, i); } play_(env("TIME", 60), 99); }
	for (int r = 0; r < runs; r++) { gauntletFrom = 1 + r * 7 % 40; start(); for (int i = 0; i < BOONS; i++) for (int l = 0; l < boons[i].most; l++) if (rand() % 10 < 9) { boonGive(1, i); if (coop) boonGive(0, i); } play_(600, 99); printf("all boons from wave %d: wave %d, %.0f s, %d kills\n", gauntletFrom, run.wave, run.time, run.kills); }
	int never = 0; for (int i = 0; i < BOONS; i++) if (!boonUsed[i]) { printf("never seen to do anything: %s\n", boons[i].name); never++; } printf("done, %ld stuck, %d boons that only change numbers or never worked\n", stuck, never); return 0;
}

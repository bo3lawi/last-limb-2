/* The campaign on the PC: road.sh <games> [each|career|log]
 * each: every fight so many times with what a player would wear by then: how often it is won, how long it takes, which stars, how it is lost
 * career: whole campaigns from the first fight to the king, again until won, gold spent on the way: tries and minutes
 * SKILL=0..1, COOP=1, LEVEL=0 easy 1 normal 2 hard, ONLY=<fight>, MODE=<stand-in>, WEAPON=<W_...> */
#include "../../source/campaign.h"
#include "../../source/armoury.h"
#include "../../source/bosses.h"
#include "../../source/encounter.h"
#include "../../source/input.h"
#include "../../source/mind.h"
#include "../../source/place.h"
#include "../../source/profile.h"
#include "../../source/style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "nopics.h"
static bool again; const Mode *mode; int menuPad[2] = {0, -1}; bool menuFresh() { return false; } float menuAge() { return 1; } void menuOpen(Menu, int, int) {} void menuPartner(int) {} int partnerWaits(int) { return -1; } void modeStart(const Mode &, int, int) { again = true; }
static const float DT = 1 / 60.f; static int coop; enum { WON, FELL, LONG };
static struct { int stars; float t, blood; const char *why; } last;
/* what took the player's blood, by name */
static struct { char name[40]; float sum; } took[12]; static float lossLeft;
static void blame(const char *who, float b) { for (auto &t : took) if (!*t.name || !strcmp(t.name, who)) { snprintf(t.name, sizeof t.name, "%s", who); t.sum += b; return; } }
/* one fight, from the beginning to the reward */
static int fight(int at) {
	static const Nav none = {-1, 0, 0, false, false, false}; roadAt = at; armouryWear(coop); mode = &campaign; again = false; const int before = profile.campaign.stars[at]; profile.campaign.stars[at] = 0; const u32 deaths = profile.campaign.deaths; const Stage &s_ = road[at];
	campaign.start(0, coop ? 1 : -1); if (getenv("NOTRAP")) hazardN = 0; if (getenv("DIR")) directorLevel(atof(getenv("DIR"))); int press = 0; float t = 0; last = {}; int out = LONG;
	for (float all = 0; all < 900; all += DT) {
		Nav n = none; if (campaign.talk() || game.state == R_LOST) { if (++press % 12 == 0) n.ok = true; n.pad = 0; } if (!campaign.talk() && game.state == R_FIGHT && !game.stand) t += DT;
		if (!campaign.step(DT, n)) { out = WON; break; } if (again) { out = FELL; break; }
		if (game.state == R_FIGHT) { last.blood = 0; for (int k = 0; k <= coop; k++) last.blood += fmaxf(0, fighters[1 - k].blood) / (1 + coop); }
		if (t > 420) break; float was[2] = {fighters[0].blood, fighters[1].blood}; const u32 e0 = eventN; fightStep(DT);
		for (int k = 0; k <= coop; k++) { const Fighter &f = fighters[1 - k]; const float d = was[1 - k] - f.blood; const char *who = f.status[ST_BLEED] > 0 ? "bleeding" : "?"; char b[40]; for (u32 e = e0; e < eventN; e++) { const Event &v = events[e % MAXEVENT]; if (v.whom != f.id) continue; if (v.type == E_KILL) { static const char *const by[] = {"beheaded", "cut in half", "impaled", "crushed", "limbs lost", "bled out", "burnt", "poison", "blast", "fell", "spikes", "other"}; blame(by[v.n], 1); } if (v.type == E_HAZARD) { who = "trap"; continue; } if (v.who >= 0 && v.who != f.id && (v.type == E_HIT || v.type == E_THROWN || v.type == E_KILL || v.type == E_LIMB)) { const Mind &m = minds[v.who]; const Attack *a = m.list && m.now >= 0 && m.now < m.n ? &m.list[m.now] : NULL; snprintf(b, sizeof b, "%s/%s", fighters[v.who].name ? fighters[v.who].name : "?", a && a->name ? a->name : ""); who = b; } } if (d > .003f || (d > .0005f && who[0] == 'b')) blame(who, d); }
		for (auto &f : fighters) if (f.state != DOWN && !(fabsf(f.pos.x) < 60 && fabsf(f.pos.z) < 60 && f.blood == f.blood)) { printf("BROKEN %s: %s at %.1f %.1f\n", road[at].name, f.name, f.pos.x, f.pos.z); exit(1); }
	}
	if (out == FELL) lossLeft += s_.kind == KIND_BOSS ? boss.health : arenaCount(TEAM_ENEMY);
	if (out == LONG) { printf("  STUCK in %s after %.0f s, state %d, %d wanted, boss %d:", road[at].name, t, game.state, arenaCount(TEAM_ENEMY), bossAlive()); for (auto &f : fighters) if (f.state != DOWN) printf(" [%s team %d state %d b%.2f at %.1f,%.1f arms %d legs %d fallen %.1f]", f.name ? f.name : "you", f.team, f.state, f.blood, f.pos.x, f.pos.z, f.arms, f.legs, f.fallen); printf("\n"); }
	last.stars = profile.campaign.stars[at]; last.t = t; profile.campaign.stars[at] |= before; profile.campaign.deaths = deaths; campaign.leave(); return out;
}
/* somebody who spends his gold as it comes: chest, head and limbs in turn, now and then a weapon he fancies */
static void shop(int only) {
	static const u8 order[][2] = {{SL_CHEST, 1}, {SL_HELM, 3}, {SL_LEGS, 1}, {SL_ARMS, 1}, {SL_CHEST, 2}, {SL_SHOULDERS, 1}, {SL_HELM, 4}, {SL_LEGS, 2}, {SL_ARMS, 2}, {SL_SHOULDERS, 2}, {SL_CHEST, 3}, {SL_HELM, 1}, {SL_LEGS, 3}, {SL_ARMS, 3}, {SL_SHOULDERS, 3}, {SL_CHEST, 4}};
	for (int p = 0; p < 2; p++) for (auto &o : order) {
		Worn &w = profile.armoury.worn[p]; if (o[0] != SL_HELM && wareWorn(w, o[0]) >= o[1]) continue; const Ware q = wareOf(o[0], o[1]);
		if (o[0] == SL_HELM && wareWorn(w, SL_HELM) == o[1]) continue; if (o[0] == SL_HELM && w.helm && o[1] == 3) continue;
		if (!wareOwned(o[0], o[1])) { if (q.deed || (int)profile.gold < q.price) break; profile.gold -= q.price; grant(o[0], o[1]); } warePut(w, o[0], o[1]);
	}
	if (only >= 0) for (auto &w : profile.armoury.worn) w.weapon = only;
}
static void begin(int level) { memset(&profile, 0, sizeof profile); profile.set.difficulty = level; profile.set.slowmo = 1; armouryBegin(); memset(styles, 0, sizeof styles); }
int main(int n, char **v) {
	auto env = [](const char *k, float d) { return getenv(k) ? (float)atof(getenv(k)) : d; }; const int games = n > 1 ? atoi(v[1]) : 20, only = (int)env("ONLY", -1), level = (int)env("LEVEL", 1), weapon = (int)env("WEAPON", -1); const char *what = n > 2 ? v[2] : "each";
	simTalk = !strcmp(what, "log"); autoKind = (int)env("MODE", 10); autoSkill = env("SKILL", .5f); coop = (int)env("COOP", 0); clock_t c = clock(); float low = 1; int stuck = 0; memset(took, 0, sizeof took);
	if (strcmp(what, "career")) {
		begin(level); printf("%-4s%-22s%5s %5s %5s  %4s %4s  %s\n", "", "", "won", "time", "blood", "aim", "3rd", "worn");
		for (int i = 0; i < roadN; i++) {
			const Stage &s = road[i]; shop(weapon); const Profile keep = profile; int won = 0, aim = 0, third = 0; float t = 0, blood = 0, tl = 0;
			if (only < 0 || only == i) { for (int g = 0; g < games; g++) { srand(100 * i + g + (int)env("SEED", 1) * 7919); profile = keep; roadForget(); const int r = fight(i); stuck += r == LONG; if (r == WON) { won++; t += last.t; blood += last.blood; aim += last.stars >> 1 & 1; third += last.stars >> 2 & 1; } else tl += last.t; }
				const Worn &w = keep.armoury.worn[0]; const float p = won / (float)games; low = fminf(low, p); printf("%2d  %-22s%4.0f%% %4.0fs %4.0f%%  %3.0f%% %3.0f%%  %s c%d h%d l%d a%d s%d, %d gold%s", i, s.name, p * 100, won ? t / won : 0, won ? blood * 100 / won : 0, won ? aim * 100.f / won : 0, won ? third * 100.f / won : 0, weapons[w.weapon].name, w.armor[1], w.helm, w.armor[A_LEGS], w.armor[A_ARMS], w.armor[A_SHOULDERS], (int)keep.gold, games > won ? "" : "\n"); if (games > won) printf("  lost after %.0f s, left %.2f\n", tl / (games - won), lossLeft / (games - won)); if (only >= 0) { printf("    blood lost to:"); for (auto &t : took) if (t.sum > .02f * games) printf(" %s %.2f,", t.name, t.sum / games); printf("\n"); } memset(took, 0, sizeof took); lossLeft = 0; fflush(stdout); }
			profile = keep; profile.campaign.stars[i] = 1; goldAdd(s.gold); if (s.loot.slot >= 0) grant(s.loot.slot, s.loot.item);
		}
		printf("lowest %.0f%%, stuck %d, %.0f s\n", low * 100, stuck, (clock() - c) / (float)CLOCKS_PER_SEC); return 0;
	}
	float tries[64] = {}, time = 0; int gold = 0, stars = 0, most = 0;
	for (int g = 0; g < games; g++) { srand(g + 1); begin(level); for (int i = 0; i < roadN; i++) { if (!roadOpen(i) && !(road[i].flags & ROAD_SIDE)) { printf("DEAD END before %s\n", road[i].name); return 1; } int k = 0; shop(weapon); for (; k < 60; k++) { const int r = fight(i); time += last.t; tries[i]++; if (r == WON) break; } if (k == 60) printf("  %s: not won in 60 tries\n", road[i].name); if (k > most) most = k; } gold += profile.earned; stars += roadStarsAll(); }
	printf("whole campaigns: %.0f minutes of fighting, %d gold, %d of %d stars, most tries %d\n  tries:", time / games / 60, gold / games, stars / games, roadN * 3, most + 1); for (int i = 0; i < roadN; i++) printf(" %d:%.1f", i, tries[i] / games); printf("\n"); return 0;
}
/* the chapters of the story (story.cpp) are played by tale.sh; here all of them are done, so that every fight is open */
#include "../../source/story.h"
const Chapter chapters[REGIONS] = {};
bool chapterDone(int) { return true; } bool turnipFound(int) { return false; } int chapterFrom(int) { return 0; } int chapterRooms(int) { return 4; } bool chapterSpared(int) { return false; } bool chapterStruck(int) { return true; } int sparedAll() { return 0; } int struckAll() { return 6; } int endingSeen() { return 1; } void storyBegin(int, int, int, int) {}

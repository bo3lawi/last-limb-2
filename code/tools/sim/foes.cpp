/* Enemies one by one on the PC, played against by a stand-in for a person.
 * foes.sh types [runs] [from] [to] [how many at once]: every kind: time and swings to kill him, blood he costs, for three skills (beginner, usual, good)
 * foes.sh boss [runs] [which, -1 all] [hard]: how often he is beaten, how long it takes
 * foes.sh wave [runs] [theme, -1 all]: waves 1, 5, 10, 15, 20 of encounter.h, each from full health · foes.sh group [runs] [name]
 * foes.sh weapons [runs] [from] [to]: every weapon a player can choose against the same eight groups
 * SKILL=x only this skill, WEAPON=n, MODE=n another stand-in (2 shakes ...), COOP=1, TALK=1 the log of the game, SEED=n, LATE=1 the later groups for the table of weapons */
#include "stub/quiet.h"
#include "../../source/mind.h"
#include "../../source/items.h"
#include "../../source/place.h"
#include "../../source/bosses.h"
#include "../../source/encounter.h"
#include <string.h>
#include <time.h>
#include <functional>
struct Sum { int ev[E_USER + 1]; float time, gave, swings, blows, kills, won, lost, n, heads, frames, first; int hurtBy[SWINGS + 1]; float hits; int dies[16], early, lostLimb; float before, wild; int his[E_USER + 1]; float loss[SWINGS + 2]; };   /* dies: how the player ended; early: with more than a third of his blood left, before: how much; lostLimb: limbs of his */
static int env(const char *n, int d) { return getenv(n) ? atoi(getenv(n)) : d; }
static u32 ev; static int weapon; static bool coop; static float most = 120;
/* one fight; true: won */
static bool bout(Sum &s, std::function<void()> begin, std::function<void(float)> each, std::function<bool()> done) {
	for (int k = 0; k < 2; k++) { Kit q = {}; q.weapon = weapon; q.build = 1; q.helmet = true; game.side[k].kit = q; game.side[k].mods = Mods(); }
	openFight(0, coop ? 1 : -1); while (eventNext(ev)) {}
	begin(); float t = 0, first = -1, was[2] = {1, 1}; bool over = false;
	for (; t < most && game.state == R_FIGHT; t += 1 / 60.f) {
		fightStep(1 / 60.f); each(1 / 60.f * game.slow); s.frames++;
		while (const Event *e = eventNext(ev)) {
			const bool mine = e->who >= 0 && fighters[e->who].player; if (mine) s.ev[e->type]++; else if (e->who >= 0) s.his[e->type]++; if (first < 0 && (e->type == E_HIT || e->type == E_BLOCK || e->type == E_SHIELD) ) first = t;
			s.swings += e->type == E_SWING && mine; s.blows += e->type == E_HIT && mine;
			if (e->type == E_KILL && e->whom >= 0 && !fighters[e->whom].player) { s.kills++; s.heads += e->n == K_BY_HEAD; }
			if (e->type == E_LIMB && e->whom >= 0 && fighters[e->whom].player) s.lostLimb++;
			if (e->type == E_KILL && e->whom >= 0 && fighters[e->whom].player) { s.dies[e->n & 15]++; const float b = was[e->whom & 1]; s.before += b; s.early += b > .33f; }
			if (e->type == E_HIT && e->whom >= 0 && fighters[e->whom].player) { s.hits++; if (e->who >= 0) s.hurtBy[minds[e->who].atk]++; }
		}
		for (int k = 0; k < 2; k++) { const Fighter &f = fighters[k]; if (f.player && f.blood < was[k]) s.loss[f.hurtAgo > .05f || f.lastBy < 0 || f.lastBy == f.id ? SWINGS : minds[f.lastBy].atk] += was[k] - f.blood; was[k] = f.blood; }
		if (done()) { over = true; break; }
	}
	s.n++; s.time += t - (first > 0 ? first : 0); s.first += first > 0 ? first : t; s.gave += (1 - fmaxf(0, me.blood)) + (coop ? 1 - fmaxf(0, foe.blood) : 0); s.won += over && game.state == R_FIGHT; s.lost += game.state != R_FIGHT; return over;
}
static const char *const wayName[] = {"right", "left", "over", "low", "thrust", "rise", "spin", "slam", "shoot", "throw", "kick", "bash", "leap", "touch", "call", "?", "?"};
static const float skills[3] = {-.6f, .3f, .9f};     /* a beginner, somebody who has played for an hour, somebody good */
static bool whole;
static void line(const Sum *s, int n) {
	for (int k = 0; k < n; k++) { const Sum &a = s[k]; printf(" | %5.1fs %4.1fsw %3.0f%%hp %3.0f%%", (a.time + (whole ? a.first : 0)) / a.n / fmaxf(1, a.kills / a.n), a.swings / fmaxf(1, a.kills), 100 * a.gave / a.n, 100 * a.won / a.n); }
}
/* how the player ends: early means with a third of his blood or more */
static void ends(const Sum *s, int n) {
	static const char *const how[] = {"head", "half", "impale", "crush", "limbs", "blood", "fire", "poison", "blast", "fall", "spikes", "other"}; int d[16] = {}, all = 0, early = 0, limbs = 0; float runs = 0; for (int k = 0; k < n; k++) { for (int i = 0; i < 16; i++) d[i] += s[k].dies[i], all += s[k].dies[i]; early += s[k].early; limbs += s[k].lostLimb; runs += s[k].n; }
	printf("  | %.1f limbs", limbs / fmaxf(1, runs)); if (!all) return; printf(", dead %d, early %d:", all, early); for (int i = 0; i < 12; i++) if (d[i]) printf(" %s %d", how[i], d[i]);
}
int main(int n, char **v) {
	const char *what = n > 1 ? v[1] : "types"; auto arg = [&](int i, int d) { return n > i ? atoi(v[i]) : d; }; int runs = arg(2, 20); autoKind = env("MODE", 10); weapon = env("WEAPON", 0); coop = env("COOP", 0); simTalk = env("TALK", 0); srand(env("SEED", 5));
	int from = 0, to = 3; if (getenv("SKILL")) { from = 0; to = 1; } auto skill = [&](int k) { autoSkill = getenv("SKILL") ? atof(getenv("SKILL")) : skills[k]; }; clock_t c0 = clock(); float frames = 0;
	directorLevel(1); setvbuf(stdout, NULL, _IOLBF, 0);
	if (!strcmp(what, "king")) { /* foes.sh king [runs]: he falls apart and nobody touches the skull. He has to stand up again, with dead men lying about, too, and fight on */
		int bad = 0; for (int r = 0; r < runs; r++) {
			srand(r + 1); for (int k = 0; k < 2; k++) { Kit q = {}; q.build = 1; q.helmet = true; game.side[k].kit = q; game.side[k].mods = Mods(); } openFight(0, -1); while (eventNext(ev)) {}
			autoSkill = -1; const int dead = r % 3 * 3; for (int i = 0; i < dead; i++) spawn(foes[FOE_SWORDSMAN], .1f); for (int t = 0; t < 40; t++) fightStep(1 / 60.f);
			for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { f.pos = placeClamp(v3(rnd2() * .8f, 0, rnd2() * .8f), .4f); kill(f, .1f, -1, K_BY_OTHER); } for (int t = 0; t < 120; t++) fightStep(1 / 60.f);
			bossStart(BOSS_BONEKING, 1, 1); int id = -1, falls = 0; float up = 0, longest = 0; bool was = false, down = false;
			for (int t = 0; t < 60 * 40; t++) {
				Fighter &P = fighters[1].player ? fighters[1] : fighters[0]; P.safe = 1; P.blood = 1; P.pos = placeClamp(v3(9, 0, 9), .5f); fightStep(1 / 60.f); bossStep(1 / 60.f);
				if (id < 0) { for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY && f.c.set == SET_SKELETON) id = f.id; continue; }
				Fighter &K = fighters[id]; if (t == 300) { K.safe = 0; K.pos = v3(0, 0, 0); wound(K, 50, P.id, K_BY_CRUSH); down = true; } if (!down) continue;
				if (simTalk && t % 60 == 0) printf("  %.1f fallen %.2f rising %.2f blood %.3f apart %d state %d y %.2f v %.2f at %.1f,%.1f st %d mode %d gs %d\n", t / 60.f, K.fallen, K.rising, K.blood, isApart(K), K.state, bodies[K.c.body[PELVIS]].pos.y, bodies[K.c.body[PELVIS]].v.y, K.pos.x, K.pos.z, minds[id].st, (int)game.mode, (int)game.state);
				const bool apart = isApart(K); if (apart && !was) { falls++; if (simTalk) printf("  %.2f falls, blood %.2f rising %.2f\n", t / 60.f, K.blood, K.rising); } if (!apart && was && simTalk) printf("  %.2f together, blood %.3f arms %d legs %d\n", t / 60.f, K.blood, K.arms, K.legs); was = apart; up = apart || K.rising > 0 || K.fallen > 0 ? 0 : up + 1 / 60.f; longest = fmaxf(longest, up);
			}
			printf("%d dead: fell %d times, stood %.1f s, blood %.2f%s\n", dead, falls, longest, id >= 0 ? fighters[id].blood : 0, longest < 4 ? "  FAILED he does not get up" : ""); bad += longest < 4;
		}
		printf("%d failed\n", bad); return bad > 0;
	}
	if (!strcmp(what, "types")) {
		int many = arg(5, 1); whole = true; printf("%-3s%-18s for each skill -.6 .3 .9: seconds and swings a kill, blood it costs, won\n", "", "");
		for (int i = arg(3, 0); i <= arg(4, FOES - 1); i++) {
			Sum s[3] = {}; for (int k = from; k < to; k++) { skill(k); for (int r = 0; r < runs; r++) bout(s[k], [&] { for (int j = 0; j < many; j++) spawn(foes[i], .1f + j * .3f); }, [](float) {}, [] { return arenaClear(); }); frames += s[k].frames; }
			printf("%-3d%-18s", i, foes[i].name); line(s, to); ends(s, to); printf("  ways:"); for (int p = 0; p < SWINGS; p++) { float h = 0, a = 0; for (int k = 0; k < to; k++) { h += s[k].hurtBy[p]; a += s[k].hits; } if (h > .04f * a) printf(" %d:%.0f", p, 100 * h / a); } if (getenv("DETAIL")) { static const struct { int e; const char *s; } w[] = {{E_BLOCK, "blocked"}, {E_SHIELD, "shield"}, {E_DENT, "dent"}, {E_ARMOR, "armour off"}, {E_SHIELD_OFF, "shield off"}, {E_FLAT, "flat"}, {E_HIT, "hit"}, {E_LIMB, "limb"}, {E_HEAD, "head"}, {E_HALF, "half"}, {E_KICK, "kick"}}; printf("\n      a kill:"); for (auto &x : w) { int c = 0; float ki = 0; for (int k = 0; k < to; k++) { c += s[k].ev[x.e]; ki += s[k].kills; } printf(" %s %.1f", x.s, c / fmaxf(ki, 1)); } printf("\n      he:"); static const struct { int e; const char *s; } h[] = {{E_TELL, "tells"}, {E_SWING, "swings"}, {E_BLOCK, "stopped"}, {E_SHIELD, "by shield"}, {E_PARRY, "parry"}, {E_FLAT, "flat"}, {E_HIT, "hits"}}; for (auto &x : h) { int c = 0; float ki = 0; for (int k = 0; k < to; k++) { c += s[k].his[x.e]; ki += s[k].kills; } printf(" %s %.1f", x.s, c / fmaxf(ki, 1)); } } printf("\n");
		}
	} else if (!strcmp(what, "boss")) {
		most = 400; float hard = n > 4 ? atof(v[4]) : 1;
		for (int i = 0; i < BOSSES; i++) if (arg(3, -1) < 0 || arg(3, -1) == i) {
			int hw[SWINGS] = {}, ha = 0; Sum every[3] = {}; printf("%-22s", bosses[i].name); for (int k = from; k < to; k++) {
				Sum s = {}; skill(k); float wt = 0, left = 0; int ph[4] = {}; for (int r = 0; r < runs; r++) { float t0 = s.time; bool w = bout(s, [&] { bossStart(i, hard, coop ? 2 : 1); }, [](float dt) { bossStep(dt); }, [] { return !bossAlive() && arenaClear(); }); if (w) wt += s.time - t0; else { left += boss.health; ph[boss.phase & 3]++; } }
				frames += s.frames; printf(" | %3.0f%% won, %3.0fs (all %3.0fs), left %2.0f%%, lost in %d %d %d, %3.0f blows", 100 * s.won / s.n, wt / fmaxf(1, s.won), s.time / s.n, 100 * left / fmaxf(1, s.n - s.won), ph[0], ph[1], ph[2], s.blows / s.n);
			for (int p = 0; p < SWINGS; p++) hw[p] += s.hurtBy[p], ha += s.hurtBy[p]; every[k] = s; }
			printf("\n     hit by:"); for (int p = 0; p < SWINGS; p++) if (hw[p] > .03f * ha) printf(" %s %.0f%%", wayName[p], 100.f * hw[p] / ha); printf(" | blood lost by:"); { float all = 0; for (auto &e : every) for (float l : e.loss) all += l; for (int p = 0; p <= SWINGS; p++) { float l = 0; for (auto &e : every) l += e.loss[p]; if (l > .03f * all) printf(" %s %.0f%%", p == SWINGS ? "wounds, fire" : wayName[p], 100 * l / all); } } ends(every, to); printf(" | blows taken a minute:"); for (int k = 0; k < to; k++) printf(" %.1f", every[k].hits * 60 / fmaxf(1, every[k].time)); printf(", finishers, signs a fight:"); for (int k = 0; k < to; k++) printf(" %.1f %.1f", every[k].ev[E_FINISH] / every[k].n, every[k].ev[E_SIGN] / every[k].n); printf("\n");
		}
	} else if (!strcmp(what, "odd")) { /* foes.sh odd [runs] [which] [hard in hundredths]: what looks broken in a fight with a boss: jumps, sinking, hovering, standing about, a mad spin */
		autoSkill = .3f; const float hard = arg(4, 100) * .01f; most = 240;
		for (int i = 0; i < BOSSES; i++) if (arg(3, -1) < 0 || arg(3, -1) == i) {
			int jumps = 0, sunk = 0, up = 0, idle = 0, spin = 0, fr = 0, strikes = 0, out = 0; float far = 0, longest = 0, low = 9; int byAtk[SWINGS + 1] = {}; V3 was[MAXF]; float yaw[MAXF]; int on[MAXF] = {}; float quiet[2] = {}; Sum s = {};
			for (int r = 0; r < runs; r++) { memset(on, 0, sizeof on); quiet[0] = quiet[1] = 0; bout(s, [&] { bossStart(i, hard, 1); }, [&](float dt) { bossStep(dt); for (int k = 0; k < bosses[i].foes; k++) { const int n = boss.slot[k]; if (n < 0) continue; const Fighter &f = fighters[n]; const Mind &m = minds[n]; if (f.state != ALIVE || f.fallen > 0) { on[n] = 0; quiet[k] = 0; continue; } fr++;
				if (on[n]) { const float d = len(f.pos - was[n]); if (d > .30f) { jumps++; far = fmaxf(far, d); byAtk[m.st == M_SWING || m.st == M_WIND ? m.atk : SWINGS]++; if (simTalk) printf("jump %s %.2f st %d atk %d t %.2f rising %.2f busy %.2f\n", bosses[i].name, d, m.st, m.atk, m.t, f.rising, f.busy); } float y = f.yaw - yaw[n]; y -= 2 * M_PI * floorf(y / (2 * M_PI) + .5f); spin += fabsf(y) > .5f; }
				was[n] = f.pos; yaw[n] = f.yaw; on[n] = 1; float lo = 9; for (int b : {SHIN_L, SHIN_R}) if (has(f.c, b)) { const Body &q = bodies[f.c.body[b]]; const float yy = toWorld(q, v3(0, q.lo.y, 0)).y; lo = fminf(lo, fminf(yy, toWorld(q, v3(0, q.hi.y, 0)).y)); }
				if (lo < 9) { low = fminf(low, lo); sunk += lo < -.12f; up += lo > .30f && m.atk != SW_LEAP && f.rising <= 0; } bool wall; placeClamp(f.pos, .15f, &wall); out += wall;
				const bool acts_ = m.st == M_WIND || m.st == M_SWING || f.busy > 0; if (acts_) { quiet[k] = 0; strikes++; } else { quiet[k] += dt; longest = fmaxf(longest, quiet[k]); idle += quiet[k] > 6; } } }, [] { return !bossAlive() && arenaClear(); }); }
			printf("%-22s jumps %d (most %.2f m), spins %d, sunk %.1f%%, hovers %.1f%%, in a wall %.1f%%, idle over 6 s %.1f%% (longest %.0f s), won %.0f%% |", bosses[i].name, jumps, far, spin, 100.f * sunk / fr, 100.f * up / fr, 100.f * out / fr, 100.f * idle / fr, longest, 100 * s.won / s.n); for (int k = 0; k <= SWINGS; k++) if (byAtk[k]) printf(" %s %d", k == SWINGS ? "else" : wayName[k], byAtk[k]); printf("\n");
		}
	} else if (!strcmp(what, "wave")) {
		static const int at[5] = {1, 5, 10, 15, 20};
		for (int th = 0; th < THEMES; th++) if (arg(3, -1) < 0 || arg(3, -1) == th) for (int k = from; k < to; k++) {
			skill(k); printf("%-12s %.1f", themes[th].name, autoSkill); for (int w : at) { Sum s = {}; float people = 0; for (int r = 0; r < runs; r++) bout(s, [&] { directorLevel(clampf(.5f + w * .09f, 0, 2)); Encounter e = encounterWave(w, th, coop ? 2 : 1); people += e.foes; }, [](float) {}, [] { return arenaClear(); }); frames += s.frames; printf(" | w%-2d %4.1f foes %3.0fs %3.0f%%hp %3.0f%%", w, people / runs, s.time / s.n, 100 * s.gave / s.n, 100 * s.won / s.n); } printf("\n");
		}
	} else if (!strcmp(what, "weapons")) {
		static const char *const easy[] = {"village3", "bandits2", "army1", "army2", "dead2", "arena2", "brute", "court2"}, *const late[] = {"bandits3", "army2", "army3", "dead3", "dead4", "arena2", "arena3", "court3"}, *const *g = env("LATE", 0) ? late : easy; printf("%-12s won and blood lost for each skill, then won against each (all skills)\n", ""); for (int j = 0; j < 8; j++) printf(" %s", g[j]); printf("\n");
		for (int i = arg(3, 0); i <= arg(4, WEAPONS - 1); i++) {
			weapon = i; Sum s[3] = {}, by[8] = {}; for (int k = from; k < to; k++) { skill(k); for (int r = 0; r < runs; r++) for (int j = 0; j < 8; j++) { const float w = s[k].won; bout(s[k], [&] { encounterGroup(g[j], coop ? 2 : 1); }, [](float) {}, [] { return arenaClear(); }); by[j].n++; by[j].won += s[k].won - w; } }
			printf("%-12s", weapons[i].name); line(s, to); printf(" "); for (auto &b : by) printf(" %3.0f", 100 * b.won / b.n); int fin = 0, sign = 0, limb = 0, armour = 0, knock = 0; float n = 0; for (int k = 0; k < to; k++) { fin += s[k].ev[E_FINISH]; sign += s[k].ev[E_SIGN]; limb += s[k].ev[E_LIMB]; armour += s[k].ev[E_ARMOR]; knock += s[k].ev[E_KNOCK]; n += s[k].n; }
			printf("  a fight: finishers %.1f of %.1f, limbs %.1f, armour %.1f, felled %.1f\n", fin / n, sign / n, limb / n, armour / n, knock / n);
		}
	} else for (int i = 0; i < encounterN; i++) if (n < 4 || !strcmp(v[3], encounterNames[i])) {
		Sum s[3] = {}; Encounter e = {}; for (int k = from; k < to; k++) { skill(k); for (int r = 0; r < runs; r++) bout(s[k], [&] { e = encounterGroup(encounterNames[i], coop ? 2 : 1); }, [](float) {}, [] { return arenaClear(); }); }
		printf("%-14s %-24s %2d foes", encounterNames[i], e.name ? e.name : "", e.foes); line(s, to); ends(s, to); printf("\n");
	}
	if (frames > 0) printf("%.3f ms a frame\n", (clock() - c0) * 1000.f / CLOCKS_PER_SEC / frames);
}

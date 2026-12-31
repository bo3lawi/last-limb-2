/* Duel against the computer, see rival.h */
#include "info.h"
#include "rival.h"
#include "arena.h"
#include "encounter.h"
#include "gauntlet.h"
#include "hud.h"
#include "intro.h"
#include "mind.h"
#include "place.h"
#include "profile.h"
#include "rules.h"
#include "sound.h"
#include "stage.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* who knows how to stand alone: from the weakest to the strongest */
static const u8 who[] = {FOE_PEASANT, FOE_SKELETON, FOE_AXEMAN, FOE_SWORDSMAN, FOE_SPEARMAN, FOE_SHIELDMAN, FOE_TWINBLADE, FOE_GLADIATOR, FOE_DUELLIST, FOE_HALBERDIER, FOE_BERSERKER, FOE_WARDEN, FOE_SERGEANT, FOE_DEADKNIGHT, FOE_BLACKGUARD, FOE_EXECUTIONER, FOE_BRUTE};
static const struct { const char *name, *text; float hard, mind; } levels[] = {{"Normal", "A fair fight.", 1.8f, 1.2f}, {"Hard", "He is stronger, faster and blocks more.", 2.6f, 1.7f}, {"Cruel", "One mistake can be the last.", 3.6f, 2}, {"Easy", "He is weak and gives you time.", 1, .6f}};
static const u8 winsOf[] = {2, 3, 5, 1};
enum { FOESN = sizeof who, LEVELS = 4, WINS = sizeof winsOf, ARENAS = 9 };
/* in the profile: nothing chosen yet is all 0, and that is a good choice, too */
enum { S_FOE, S_LEVEL, S_WEAPON, S_WINS, S_ARENA, ROWS }; static u8 (&set)[11] = profile.set.spare;
static int foeAt() { return who[(set[S_FOE] + 3) % FOESN]; }                                      /* 0: the swordsman */
static int armAt_(int i) { return i < 0 ? -1 : armAt(i); }
static int weaponAt() { return armAt_(set[S_WEAPON] % (ARMS + 1) - 1); }                                /* -1: what he wears from the armoury */

/* ------------------------------------------------------------------ the match */
RivalSum rivalSum; enum { CALL, FIGHT_, AFTER, SHEET }; static int phase; static float t; static bool called, won; static u32 seen; static struct { int hits, limbs, heads, parries; } done[2]; static Foe man;
static int wins() { return winsOf[set[S_WINS] % WINS]; }
static void to(int p) { phase = p; t = 0; }
static void round_(int pad) {
	if (weaponAt() >= 0) { game.side[1].kit.weapon = weaponAt(); game.side[1].kit.fx = FX_NONE; }
	openFight(pad); directorLevel(levels[set[S_LEVEL] % LEVELS].mind);
	Spawn s; s.type = &man; s.placed = true; s.at = placeClamp(me.pos + facing(me) * 3.6f, .5f); if (flat(s.at - me.pos) < 2) s.at = placeClamp(placeMid + (placeMid - me.pos) * .5f, .5f);
	const V3 d = me.pos - s.at; s.yaw = atan2f(-d.x, -d.z); spawn(s); seen = eventN; called = false; to(CALL);
}
static void start(int pad, int) {
	const auto &L = levels[set[S_LEVEL] % LEVELS]; man = foeHard(foes[foeAt()], L.hard); man.flags &= ~(u32)(FB_COWARD | FB_GREEDY); man.mercy = 0;      /* nobody runs away or begs in a duel */
	const int a = set[S_ARENA] % (ARENAS + 1); modeArena(arenaInfo[a ? a - 1 : rand() % ARENAS].name);
	static char s[40]; snprintf(s, sizeof s, wins() > 1 ? "First to %d rounds" : "One round", wins()); introWish(man.name, s);
	rivalSum = {}; memset(done, 0, sizeof done); SYS_Report("LL rival %s, %s, first to %d\n", man.name, L.name, wins()); round_(pad);
}
static void ends(bool mine) {
	won = mine; rivalSum.wins[!mine]++; rivalSum.over = rivalSum.wins[!mine] >= wins(); SYS_Report("LL rival round %d: %s, %d to %d\n", rivalSum.round + 1, mine ? "won" : "lost", rivalSum.wins[0], rivalSum.wins[1]);
	if (rivalSum.over && mine) fightEnd(R_WON); to(AFTER);
}
static bool step(float dt, const Nav &nav) {
	if (showing()) return true;
	t += dt;
	while (const Event *e = eventNext(seen)) {
		const int k = e->who == SLOT_RED ? 0 : 1; if (e->who < 0 || e->who == e->whom) continue;
		done[k].hits += e->type == E_HIT; done[k].limbs += e->type == E_LIMB; done[k].heads += e->type == E_HEAD; if (e->type == E_PARRY && e->whom >= 0) done[e->whom == SLOT_RED ? 0 : 1].parries++;
	}
	switch (phase) {
	case CALL:
		if (t < .1f) break;
		if (!called) { called = true; const bool last = wins() > 1 && rivalSum.wins[0] == wins() - 1 && rivalSum.wins[1] == wins() - 1; announce(last ? SAY_FINAL_ROUND : (Line)(SAY_ROUND1 + (rivalSum.round < 4 ? rivalSum.round : 4)), 2); play(S_DRUM, .5f, .8f); }
		if (t > 1.9f) { announce(SAY_FIGHT, 2); to(FIGHT_); } break;
	case FIGHT_:
		if (me.state == DOWN || game.state == R_LOST) ends(false); else if (arenaClear()) ends(true); break;
	case AFTER:
		if (t < 1.2f || (t < 3.2f && !nav.ok)) break;
		if (rivalSum.over) { play(U_CARD); profile.stats.fights++; to(SHEET); } else { rivalSum.round++; introNone(); round_(game.side[1].pad); } break;
	case SHEET:
		if (t < .5f) break;
		if (nav.ok) { play(U_OK); modeStart(rivals, game.side[1].pad); t = -9; } else if (nav.back) return false;
	}
	return true;
}
static bool busy() { return phase == CALL && called; }     /* not at once: the look round the arena begins in the first step of the fight */
static bool talk() { return phase == SHEET || (phase == AFTER && t > .8f); }
static void hud(int slot, float, float) { char a[24], b[32]; snprintf(a, sizeof a, "%d : %d", rivalSum.wins[0], rivalSum.wins[1]); snprintf(b, sizeof b, "Round %d", rivalSum.round + 1); hudInfo(slot, a, b); }
static void screen() {
	if (showing()) return; char s[64];
	if (phase == CALL) {
		if (!called) return;
		const float in = clampf(t * 6, 0, 1); const bool last = wins() > 1 && rivalSum.wins[0] == wins() - 1 && rivalSum.wins[1] == wins() - 1;
		rect(-120, 132, 880, 108, {14, 6, 10, (u8)(150 * in)}); if (last) snprintf(s, sizeof s, "Final round"); else snprintf(s, sizeof s, "Round %d", rivalSum.round + 1); text(F_TITLE, 320, 138, 58, GOOD, 0, "%s", s);
		snprintf(s, sizeof s, "You  %d : %d  %s", rivalSum.wins[0], rivalSum.wins[1], man.name); fitText(F_TEXT, 320, 202, 26, 560, WHITE, 0, s); return;
	}
	if (phase == AFTER && t > .8f) { rect(-120, 132, 880, 108, {14, 6, 10, 150}); fitText(F_TITLE, 320, 138, 58, 560, won ? GOOD : BAD, 0, won ? "Round won" : "Round lost"); snprintf(s, sizeof s, "You  %d : %d  %s", rivalSum.wins[0], rivalSum.wins[1], man.name); fitText(F_TEXT, 320, 202, 26, 560, WHITE, 0, s); if (t > 1.2f) uiKeys("a Go on"); return; }
	if (phase != SHEET) return;
	const float a = clampf(t < -1 ? 1 : t * 5, 0, 1), y = 62 + (1 - a) * 16; const Col BLUE = {26, 52, 120, 255}; rect(-120, 0, 880, 480, {14, 6, 10, (u8)(120 * a)}); uiNine("paper", 120, y, 400, 344, 30, {255, 255, 255, (u8)(255 * a)});
	text(F_TITLE, 320, y + 20, 44, won ? INKRED : INK, 0, won ? "You win the duel" : "You lose the duel"); text(F_TITLE, 320, y + 70, 60, INK, 0, "%d : %d", rivalSum.wins[0], rivalSum.wins[1]);
	text(F_TEXT, 200, y + 138, 22, INKRED, 0, "You"); fitText(F_TEXT, 440, y + 138, 22, 130, BLUE, 0, man.name);
	static const char *const name[] = {"Blows landed", "Limbs taken", "Heads taken", "Blows parried"};
	for (int i = 0; i < 4; i++) { const float Y = y + 176 + i * 34; const int v[2] = {(&done[0].hits)[i], (&done[1].hits)[i]}; text(F_TEXT, 320, Y, 24, INK, 0, "%s", name[i]); text(F_TITLE, 200, Y - 3, 28, INKRED, 0, "%d", v[0]); text(F_TITLE, 440, Y - 3, 28, BLUE, 0, "%d", v[1]); }
	uiKeys("a Once more   b Another opponent");
}
static void leave() { rivalSum = {}; to(FIGHT_); }
static void paused() { char s[64]; snprintf(s, sizeof s, "You %d : %d %s. %s", rivalSum.wins[0], rivalSum.wins[1], man.name, levels[set[S_LEVEL] % LEVELS].name); fitText(F_TEXT, 320, 407, 22, 560, WHITE, 0, s); }
const Mode rivals = {"Duel", start, step, busy, hud, screen, leave, true, NULL, NULL, talk, paused};

/* ------------------------------------------------------------------ choosing */
bool rivalMenu(const Nav &nav, float dt) {
	static int at, cast_ = -1; static const u8 many[ROWS] = {FOESN, LEVELS, ARMS + 1, WINS, ARENAS + 1}; if (menuFresh()) cast_ = -1;
	menuMove(at, ROWS, nav);
	if (nav.back) { play(U_BACK); cast_ = -1; stageClear(); return false; }
	if (nav.dx) { play(U_MOVE); set[at] = (set[at] % many[at] + nav.dx + many[at]) % many[at]; }
	if (nav.ok) { play(U_OK); profileSave(); cast_ = -1; modeStart(rivals, nav.pad); return true; }
	V3 eye, look; float fov, yaw; stageView("menu", dt, eye, look, fov); const V3 spot = stageSpot(eye, look, 3.1f, .78f, &yaw); const Foe &F = foes[foeAt()];
	if (cast_ != foeAt() || !stageOn(0)) { cast_ = foeAt(); stageCast(0, foeLook(F), F.kit, spot, yaw - .25f, ST_GUARD); } stageMove(0, spot); stageDraw(dt, eye, look, fov); gfx2D();
	const float L = uiLeft(); menuShade(L - 60, 380, 150); text(F_TITLE, L + 6, 26, 52, GOOD, -1, "Duel"); const auto &V = levels[set[S_LEVEL] % LEVELS]; const int w = weaponAt(), a = set[S_ARENA] % (ARENAS + 1); char n[24]; if (wins() > 1) snprintf(n, sizeof n, "First to %d", wins()); else snprintf(n, sizeof n, "One");
	const struct { const char *name, *value, *icon; } row[ROWS] = {{"Opponent", F.name, "skull"}, {"Difficulty", V.name, "fist"}, {"Your weapon", w < 0 ? "Armoury" : weapons[w].name, "swords"}, {"Rounds", n, "hourglass"}, {"Arena", a ? arenaInfo[a - 1].title : "Surprise", "crown"}};
	for (int i = 0; i < ROWS; i++) { const float y = 94 + i * 50; const bool on = i == at; uiButton(L, y, 336, on, "", NULL, false, row[i].icon); text(F_TEXT, L + 58, y + 11, 21, on ? GOOD : DIM, -1, "%s", row[i].name); fitText(F_TITLE, L + 302, y + 8, 25, 146, on ? GOOD : WHITE, 1, row[i].value); if (on) uiTurn(L + 349, y + 22); }
	static const char *const help[ROWS] = {NULL, NULL, "What you wear and carry comes from the armoury.", "So many rounds win the duel.", "Mind what is at the edge of it."}; uiNine("panel", L, 350, 336, 80, 22); if (at == S_WEAPON && w >= 0) { uiWeapon(w, L + 14, 366, 96); uiWrapMid(F_TEXT, L + 118, 388, 20, 204, WHITE, -1, weapons[w].desc ? weapons[w].desc : ""); } else uiWrapMid(F_TEXT, L + 20, 388, 21, 300, WHITE, -1, at == S_FOE ? F.hint : at == S_LEVEL ? V.text : help[at]);
	if (at == S_FOE) infoFoe(F); else if (at == S_WEAPON && w >= 0) infoWeapon(w);
	menuFoot("stick_any Choose   pad_sides Change   a Fight   b Back"); return true;
}

/* Practice: any weapon on any enemy, as many as wanted, standing still, slow or in earnest, with the numbers of each blow for those who like them. Nobody dies for good. */
#include "info.h"
#include "mode.h"
#include "arena.h"
#include "input.h"
#include "mind.h"
#include "rules.h"
#include "stage.h"
#include "ui.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int enemy = FOE_PEASANT, arm = W_SWORD, many = 1, mood = 0; static bool numbers = true;
static const char *const moods[3] = {"Stands still", "Slow and weak", "In earnest"};
static Foe man; static float gone, dead; static u32 blows, seen; static int cuts, kills, limbs; static BlowLog last; static float shown, best;

/* ------------------------------------------------------------------ the fight */
static void stands(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	if (mindBusy(A, D, m, w, dt) || !D) return;
	m.enter = 0; w.ix = w.iy = 0; w.rate = fminf(1, 6 * dt); w.f = norm(v3(.5f, -.6f, -.4f)); w.e = v3(1, 0, 0); A.stamina = .05f;
}
static void come(float far) {
	int n = 0; for (auto &f : fighters) n += f.state == ALIVE && f.team == TEAM_ENEMY;
	for (int i = 0; n + i < many; i++) { Spawn s; s.type = &man; s.placed = true; const float side = (i - (many - n - 1) * .5f) * 1.6f; s.at = placeClamp(me.pos + facing(me) * far + rightOf(me) * side, .5f); if (flat(s.at - me.pos) < 1.6f) s.at = placeClamp(placeMid + (placeMid - me.pos) * .5f + rightOf(me) * side, .5f); const V3 d = me.pos - s.at; s.yaw = atan2f(-d.x, -d.z); spawn(s); dust(s.at, 6, 1); }
}
static Kit own; static bool lent;     /* what he wore before: he gets it back */
static void start(int pad, int) {
	if (!lent) { lent = true; own = game.side[1].kit; }
	game.side[1].kit.weapon = arm; game.side[1].kit.fx = FX_NONE; modeArena("yard"); openFight(pad); directorLevel(mood < 2 ? 0 : 1);
	man = foes[enemy]; if (mood == 0) { man.brain = stands; man.attacks = NULL; man.nAttacks = 0; man.each = NULL; } if (mood < 2) { man.might *= .45f; man.skill *= .4f; man.wind *= 1.5f; man.mercy = 0; man.flags &= ~(u32)(FB_COWARD | FB_GREEDY); }
	gone = dead = shown = best = 0; cuts = kills = limbs = 0; blows = blowN; seen = eventN; come(enemy == FOE_ARCHER || enemy == FOE_CROSSBOW || enemy == FOE_BONEARCHER ? 5.0f : mood ? 3.4f : 2.0f);
}
static bool step(float dt, const Nav &) {
	shown += dt; if (mood < 2) me.stamina = fmaxf(me.stamina, .15f);
	if (me.state == DOWN) { if ((dead += dt) > 1.6f) { dead = 0; playerRise(SLOT_RED); playerMend(SLOT_RED); me.blood = 1; } } else { dead = 0; if (me.state == ALIVE && me.hurtAgo > 4) heal(me, .12f * dt); if (me.state == ALIVE && (me.arms < 2 || me.legs < 2) && me.hurtAgo > 5) playerMend(SLOT_RED); }
	if (arenaCount(TEAM_ENEMY) < many) { if ((gone += dt) > (mood ? 1.6f : 1.1f)) { gone = 0; come(mood ? 3.6f : 2.0f); } } else gone = 0;
	while (const Event *e = eventNext(seen)) { if (e->who != 1) continue; kills += e->type == E_KILL; limbs += e->type == E_LIMB || e->type == E_HEAD; }
	if (blowN - blows > BLOWS) blows = blowN - BLOWS;
	for (; blows != blowN; blows++) { const BlowLog &b = blowLog[blows % BLOWS]; if (b.by != 1 || b.whom < 0 || (shown < .25f && b.power < last.power)) continue; last = b; shown = 0; cuts++; best = fmaxf(best, b.power); }
	return true;
}
static void draw(int, float l, float r) {
	char s[64]; snprintf(s, sizeof s, "Kills %d   Limbs %d", kills, limbs); text(F_TEXT, r - 24, 18, 21, WHITE, 1, "%s", s);
	if (!numbers) return;
	const float x = r - 232, y = 50; uiNine("panel", x, y, 210, 122, 20); if (!cuts) { uiWrap(F_TEXT, x + 105, y + 34, 21, 180, DIM, 0, "Strike him: here you see what the blow was worth."); return; }
	const struct { const char *name; float v, most, need; } row[4] = {{"Speed", last.speed, 20, 0}, {"Swing", last.arc * 100, 100, 40}, {last.stab ? "Point" : "Edge", last.edge * 100, 100, 70}, {"Force", last.power, fmaxf(12, last.need), last.need}};
	for (int i = 0; i < 4; i++) { const float yy = y + 12 + i * 25; const bool good = row[i].v >= row[i].need; text(F_TEXT, x + 16, yy, 19, DIM, -1, "%s", row[i].name); rect(x + 76, yy + 7, 80, 8, {20, 8, 12, 220}); rect(x + 77, yy + 8, 78 * clampf(row[i].v / row[i].most, 0, 1), 6, good ? GOOD : BAD); if (row[i].need > 0) rect(x + 76 + 78 * clampf(row[i].need / row[i].most, 0, 1), yy + 4, 2, 14, WHITE); text(F_TEXT, x + 196, yy, 19, good ? WHITE : BAD, 1, i == 1 || i == 2 ? "%.0f%%" : "%.1f", row[i].v); }
}
static void leave() { if (lent) game.side[1].kit = own; lent = false; }
static void paused() { fitText(F_TEXT, 320, 407, 22, 560, WHITE, 0, "Another enemy or weapon: Leave, then choose it"); }
static const Mode practising = {"Practice", start, step, NULL, draw, NULL, leave, true, NULL, NULL, NULL, paused};

/* ------------------------------------------------------------------ the menu */
enum { R_ENEMY, R_WEAPON, R_MANY, R_MOOD, R_NUMBERS, ROWS };
bool practiceMenu(const Nav &nav, float dt) {
	static int at, cast_ = -1, castMood; static float t; t += dt; if (menuFresh()) cast_ = -1;
	menuMove(at, ROWS, nav);
	if (nav.back) { play(U_BACK); cast_ = -1; stageClear(); return false; }
	if (nav.dx) { play(U_MOVE); switch (at) { case R_ENEMY: enemy = (enemy + nav.dx + FOES) % FOES; break; case R_WEAPON: arm = armAt((armOf(arm) + nav.dx + ARMS) % ARMS); break; case R_MANY: many = clampf(many + nav.dx, 1, 4); break; case R_MOOD: mood = (mood + nav.dx + 3) % 3; break; case R_NUMBERS: numbers ^= 1; break; } }
	if (nav.ok) { play(U_OK); cast_ = -1; modeStart(practising, nav.pad); return true; }
	/* he himself stands there */
	V3 eye, look; float fov, yaw; stageView("menu", dt, eye, look, fov); const V3 spot = stageSpot(eye, look, 3.1f, .78f, &yaw); const Foe &F = foes[enemy]; if (cast_ != enemy || !stageOn(0)) { cast_ = enemy; castMood = -1; stageCast(0, foeLook(F), F.kit, spot, yaw - .25f, mood == 2 ? ST_GUARD : ST_REST); }
	if (castMood != mood) { castMood = mood; stagePose(0, mood == 2 ? ST_GUARD : ST_REST); } stageMove(0, spot); stageTurn(0, yaw - .25f + .15f * sinf(t * .6f)); stageDraw(dt, eye, look, fov); gfx2D();
	const float L = uiLeft(); menuShade(L - 60, 380, 150); text(F_TITLE, L + 6, 26, 52, GOOD, -1, "Practice"); char n[8]; snprintf(n, sizeof n, "%d", many);
	const struct { const char *name, *value, *icon; } row[ROWS] = {{"Enemy", F.name, "skull"}, {"Weapon", weapons[arm].name, "swords"}, {"How many", n, "crown"}, {"Behaviour", moods[mood], "fist"}, {"Numbers", numbers ? "Shown" : "Hidden", "scroll"}};
	for (int i = 0; i < ROWS; i++) { const float y = 94 + i * 50; const bool on = i == at; uiButton(L, y, 336, on, "", NULL, false, row[i].icon); text(F_TEXT, L + 58, y + 11, 21, on ? GOOD : DIM, -1, "%s", row[i].name); fitText(F_TITLE, L + 302, y + 8, 25, 140, on ? GOOD : WHITE, 1, row[i].value); if (on) { uiTurn(L + 349, y + 22); } }
	if (at == R_WEAPON) { uiNine("panel", L, 350, 336, 80, 22); uiWeapon(arm, L + 14, 366, 96); uiWrapMid(F_TEXT, L + 118, 388, 20, 204, WHITE, -1, weapons[arm].desc ? weapons[arm].desc : ""); }
	else { uiNine("panel", L, 350, 336, 80, 22); static const char *const help[3] = {"He lets you try every cut on him.", "He fights, but softly. Learn his blows.", "As in a real fight. You get up again."}; uiWrapMid(F_TEXT, L + 20, 388, 21, 300, WHITE, -1, at == R_MOOD ? help[mood] : at == R_NUMBERS ? "Speed, swing, edge and force of each blow." : at == R_MANY ? "Up to four at the same time." : F.hint); }
	if (at == R_ENEMY) infoFoe(F); else if (at == R_WEAPON) infoWeapon(arm);
	menuFoot("stick_any Choose   pad_sides Change   a Fight   b Back"); return true;
}

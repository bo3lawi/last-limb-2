#include "options.h"
#include "controls.h"
#include "fight.h"
#include "input.h"
#include "mode.h"
#include "people.h"
#include "profile.h"
#include "solid.h"
#include "sound.h"
#include "ui.h"

enum { R_NUM, R_SWITCH, R_WORDS, R_GO, R_NOTE };
static u8 solidWish = 1;        /* the switch of solid.h, kept the other way round in profile.spare[0]: a new file begins with 0 = on */
struct Row { const char *name, *icon; u8 kind; u8 *v; const char *words[3]; const char *help; void (*open)(const Nav &); };
static Settings &S = profile.set;
static bool page, direct;     /* the controls are shown; from the pause menu itself */
static void remotes_(const Nav &) { remotesOpen(); }
static void controls_(const Nav &nav) { controlsOpen(nav.pad); page = true; direct = false; }
void optionsControls(int pad) { controlsOpen(pad); page = direct = true; }
static const Row rows[] = {
	{"Controls", "scroll", R_GO, NULL, {}, "What every button does, with and without Nunchuk", controls_},
	{"Sounds", "swords", R_NUM, &S.effects, {}, "Steel, feet and everything that breaks", NULL},
	{"Voices", "skull", R_NUM, &S.voices, {}, "Fighters, the crowd's herald, last words", NULL},
	{"Surroundings", "wind", R_NUM, &S.air, {}, "Wind, fire and the crowd", NULL},
	{"Difficulty", "crown", R_WORDS, &S.difficulty, {"Easy", "Normal", "Hard"}, "How hard they hit, and how many dare at once", NULL},
	{"Blood", "drop", R_WORDS, &S.blood, {"Off", "Less", "Full"}, "Limbs come off either way", NULL},
	{"Solid steel", "swords", R_SWITCH, &solidWish, {}, "Blades are held by what they touch. Off: as it was", NULL},
	{"Slow motion", "hourglass", R_SWITCH, &S.slowmo, {}, "For the best moments", NULL},
	{"Screen shake", "hammer", R_NUM, &S.shake, {}, "How much a blow shakes the picture", NULL},
	{"Show fps", "eye", R_SWITCH, &S.showSpeed, {}, "100% is full speed. Less: the computer cannot keep up", NULL},
	{"Rumble", "fist", R_SWITCH, &S.rumble, {}, "The remote feels every hit", NULL},
	{"Hints", "scroll", R_SWITCH, &S.hints, {}, "A word of help now and then", NULL},
	{"Camera, player 1", "eye", R_WORDS, &S.camera[0], {"Behind", "Eyes", NULL}, "In a fight + changes it too", NULL},
	{"Camera, player 2", "eye", R_WORDS, &S.camera[1], {"Behind", "Eyes", NULL}, "In a fight + changes it too", NULL},
	{"Sword hand", "arm", R_WORDS, &S.leftHanded, {"Right", "Left", NULL}, "The hand that holds the remote. Player 1", NULL},
	{"Second remote", "shield", R_NOTE, NULL, {}, "Alone in a fight, press + on a second remote: it is your left hand", NULL},
	{"Remotes", "target", R_GO, NULL, {}, "Check, calibrate, find Motion Plus", remotes_},
};
enum { ROWS = sizeof rows / sizeof rows[0], SHOWN = 8 };

void optionsApply() {
	soundSet.effects = S.effects * .1f; soundSet.voices = S.voices * .1f; soundSet.ambience = S.air * .1f; rumbleOn = S.rumble; bloodLevel = S.blood; slowWanted = S.slowmo; shakeLevel = S.shake * .125f;
	game.side[1].first = S.camera[0]; game.side[0].first = S.camera[1]; game.side[1].lefty = S.leftHanded; solidWish = profile.spare[0] != 1; if (solidOn != (solidWish != 0)) { solidOn = solidWish; solidReset(); }
}
void optionsKeep() { S.camera[0] = game.side[1].first; S.camera[1] = game.side[0].first; }
static void change(const Row &r, int d, int pad) {
	u8 &v = *r.v; int n = r.kind == R_NUM ? 11 : r.kind == R_SWITCH ? 2 : r.words[2] ? 3 : 2, was = v;
	v = r.kind == R_NUM ? (u8)clampf(v + d, 0, 10) : (u8)((v + d + n) % n); if (v == was) return;
	if (r.v == &solidWish) profile.spare[0] = !solidWish;
	optionsApply(); play(U_MOVE); if (r.v == &S.effects) play(S_CLANG, .6f); else if (r.v == &S.voices) voice(1, V_TAUNT, NULL, -1); else if (r.v == &S.rumble && v) inputRumble(pad, .25f);
}
static bool overFight = true;     /* the remotes are looked at from the start screen only: the way back from there leads to the menus, out of the fight */
bool optionsRun(const Nav &nav, float dt) {
	if (page) { if (controlsRun(nav)) return true; page = false; if (direct) return false; play(U_BACK); Nav none = nav; none.back = none.ok = false; none.dx = none.dy = 0; return optionsRun(none, dt); }
	static int at, top; const int rowN = overFight ? ROWS - 1 : ROWS; (void)dt; optionsKeep(); if (at >= rowN) at = rowN - 1; int was = at; menuMove(at, rowN, nav); const Row &r = rows[at];
	if (was == at && r.v) { if (nav.dx) change(r, nav.dx, nav.pad); else if (nav.ok) change(r, r.kind == R_NUM && *r.v == 10 ? -10 : 1, nav.pad); } else if (nav.ok && r.open) { play(U_OK); r.open(nav); }
	if (at < top) top = at; if (at >= top + SHOWN) top = at - SHOWN + 1; if (top > rowN - SHOWN) top = rowN - SHOWN;
	gfx2D(); rect(-120, 0, 880, 480, {14, 6, 10, 120}); uiNine("panel", 96, 62, 448, 348, 28); text(F_TITLE, 320, 10, 46, GOOD, 0, "Options");
	for (int i = 0; i < SHOWN; i++) {
		const int k = top + i; const Row &q = rows[k]; const float y = 80 + i * 39.5f; const bool on = k == at; const Col c = on ? GOOD : WHITE;
		if (on) { rect(108, y - 2, 410, 37, {150, 36, 38, 190}); rect(108, y - 2, 4, 37, GOOD); }
		uiPicMid("icons", q.icon, 134, y + 16, 26, 26, on ? GOOD : Col{255, 236, 210, 170}); text(F_TITLE, 156, y + 1, 27, c, -1, "%s", q.name);
		if (q.kind == R_NUM) uiStones(346, y + 17, *q.v);
		else if (q.kind == R_GO) uiPicMid("buttons", "arrow_right", 498, y + 17, 26, 26);
		else if (q.kind == R_NOTE) uiPicMid("buttons", "plus", 425, y + 17, 26, 26);
		else { const char *w = q.kind == R_SWITCH ? *q.v ? "On" : "Off" : q.words[*q.v % 3]; text(F_TEXT, 425, y + 3, 24, c, 0, "%s", w ? w : ""); if (on) { uiPicMid("buttons", "arrow_left", 346, y + 17, 24, 24); uiPicMid("buttons", "arrow_right", 504, y + 17, 24, 24); } }
	}
	/* where in the list */
	rect(524, 80, 5, 312, {90, 66, 60, 200}); rect(524, 80 + 312.f * top / rowN, 5, 312.f * SHOWN / rowN, {214, 164, 72, 230});
	rect(-120, 412, 880, 28, {20, 9, 13, 150}); fitText(F_TEXT, 320, 415, 22, 580, WHITE, 0, r.help);
	menuFoot(r.kind == R_GO ? "stick_any Choose   a Open   b Back" : r.kind == R_NOTE ? "stick_any Choose   b Back" : "stick_any Choose   pad_sides Change   b Back"); return !nav.back;
}
bool optionsMenu(const Nav &nav, float dt) { menuStage(dt); overFight = false; const bool stay = optionsRun(nav, dt); overFight = true; return stay; }

#include "tutor.h"
#include "hud.h"
#include <gccore.h>
#include <math.h>
#include <stdio.h>
#include <wiiuse/wpad.h>
#include "input.h"
#include "menu.h"
#include "ui.h"
#include "sound.h"

/* The first part: what nobody can do without, in about two minutes. All the rest is in school.cpp. */
enum { L_CENTRE, L_WALK, L_CHOP, L_SIDE, L_BLOCK, L_SHIELD, L_PARRY, LESSONS };
/* what the instructor does (see Drill), which blow, how much he takes, how often you have to do it */
struct Lesson { const char *name, *how, *more, *atlas, *pic; int foe, atk; float tough; int times; };
static const Lesson lesson[LESSONS] = {
	{"Your sword", "Point the remote straight at the screen and press A.", "It follows your hand. If it ever points wrong, do this again.", "buttons", "a", D_STAND, 0, 3, 1},
	{"Walking", "Step away from him, then walk up close.", "Distance decides who can hit.", "buttons", "stick_updown", D_STAND, 0, 3, 2},
	{"The chop", "Bring the remote back over your shoulder and swing it down once.", "One full swing cuts deep. Shaking does nothing.", "motions", "down", D_STAND, 0, 3, 2},
	{"The side cut", "Turn your wrist so the buttons face sideways, then swing across.", "The buttons are the sharp edge. The edge goes first.", "motions", "right", D_STAND, 0, 3, 2},
	{"Blocking", "He chops down. Point the sword to your left, a little up, and hold still.", "A sword that is held still stops a blow.", "motions", "raise", D_ATTACK, 2, 3, 2},
	{"The shield", "He chops down. Tip the Nunchuk up to raise your shield.", "Tip it sideways to move the shield there.", "motions", "nunchuk", D_ATTACK, 2, 3, 2},
	{"The parry", "Point forward. On \"Now!\" sweep left into his sword, then cut him.", "After a parry he stands open. That is your chance.", "motions", "left", D_ATTACK, 0, 3, 2},
};
int tutorFrom; static int at, done, pad; static float won, hurtT, open_; static Drill was;
static bool active; static Kit kit; static Knight old; static int level;

static bool skipped(int l) { return l == L_SHIELD ? !pads[pad].nunchuk : l == L_BLOCK ? pads[pad].nunchuk : false; }
static int count() { int n = 0; for (int i = 0; i < LESSONS; i++) n += !skipped(i); return n; }
static void place() { rival.tough = lesson[at].tough; fightPractice(); foe.pos.z = at == L_CENTRE || at == L_WALK || lesson[at].foe == D_ATTACK ? -.35f : .3f; }
static void begin(int l) {
	while (l < LESSONS && skipped(l)) l++;
	at = l; done = 0; won = hurtT = open_ = 0; drill = {}; drill.on = true;
	SYS_Report("LL lesson %d begins\n", at + 1); if (at >= LESSONS) return;
	drill.foe = lesson[at].foe; drill.atk = lesson[at].atk; drill.noSword = at == L_SHIELD; drill.noShield = at == L_BLOCK || at == L_PARRY; drill.near = at > L_WALK; was = drill; place();
}
void tutorStart(int p) {
	if (!active) { kit = game.side[1].kit; old = rival; level = game.level; active = true; }
	pad = p; game.mode = G_TUTOR; game.versus = false; game.level = 1; game.side[1].pad = p;
	game.side[1].kit = {W_SWORD, 1, true, false, false}; rival = {"The Instructor", "", W_SWORD, false, false, false, .8f, 1.25f, .3f, 3};
	begin(tutorFrom); tutorFrom = 0;
}
void tutorLeave() {
	if (!active) return;
	active = false; drill = {}; game.side[1].kit = kit; rival = old; game.level = level; game.mode = G_QUICK;
}
bool tutorOver() { return at >= LESSONS; }
bool tutorPads(int i) {
	Pad &p = pads[i];
	if (p.down & WPAD_BUTTON_1) return false;
	if (p.down & WPAD_BUTTON_A) { pad = i; game.side[1].pad = me.pad = i; inputRecentre(i); drill.centred++; play(S_BONK, .25f, 1.6f); }
	if (i != pad) return true;
	if (p.down & WPAD_BUTTON_PLUS) game.side[1].first ^= 1;
	if ((p.down & WPAD_BUTTON_MINUS) && at < LESSONS) begin(at + 1);
	return true;
}
/* the moment to begin the parry: a quarter of a second to react and the knock itself fit in before the swords meet */
static bool cue(int tell, float left) { return tell == 2 || (tell == 1 && left < (at == L_BLOCK || at == L_SHIELD ? .3f : done ? .04f : 0)); }
bool tutorCue() { float left; int t = foeTell(left); return cue(t, left); }
static bool did() { /* something the lesson asks for happened since the last frame */
	float dist = len(v3(foe.pos.x - me.pos.x, 0, foe.pos.z - me.pos.z));
	switch (at) {
	case L_CENTRE: return drill.centred > was.centred;
	case L_WALK: return done == 0 ? dist > 2.4f : dist < 1.3f;
	case L_CHOP: return drill.clean > was.clean;
	case L_SIDE: return drill.sideways > was.sideways;
	case L_BLOCK: return drill.blocks > was.blocks;
	case L_SHIELD: return drill.shields > was.shields;
	case L_PARRY: if (drill.parries > was.parries) open_ = 2; return open_ > 0 && drill.hits > was.hits;
	}
	return false;
}
void tutorStep(float dt) {
	if (at >= LESSONS) return;
	if (skipped(at) && won <= 0) { begin(at + 1); return; }   /* the Nunchuk was pulled out */
	if (won > 0) { if ((won -= dt) <= 0) begin(at + 1); return; }
	me.stamina = fmaxf(me.stamina, .4f);
	if (foe.state == ALIVE) foe.blood = fmaxf(foe.blood, .5f);
	if (open_ > 0) open_ -= dt;
	/* he goes on with whole limbs, so every try is the same */
	if (foe.state == ALIVE && (foe.arms < 2 || foe.legs < 2 || foe.broken)) { if ((hurtT += dt) > 1.6f) { hurtT = 0; place(); } } else hurtT = 0;
	/* his blows come slowly at first; your own sword keeps its speed */
	float left; if (foeTell(left) == 2) { game.slow = done ? .6f : .5f; game.slowT = .05f; }
	static bool shownCue; bool c = lesson[at].foe == D_ATTACK && tutorCue(); if (c && !shownCue) SYS_Report("LL now\n"); shownCue = c;
	if (did()) {
		done++; SYS_Report("LL lesson %d, %d of %d\n", at + 1, done, lesson[at].times); open_ = 0; inputRumble(pad, .12f);
		if (done >= lesson[at].times) { won = 2.6f; drill.foe = D_STAND; play(S_CHEER, .8f); play(S_CLANG, .5f, 1.4f); } else play(S_CLANG, .4f, 1.4f);
	}
	else if (at == L_PARRY && drill.hits > was.hits) { snprintf(game.side[1].msg, sizeof game.side[1].msg, "TOO EARLY - wait for his swing"); game.side[1].msgT = 1.6f; game.side[1].msgC = BAD; }
	was = drill;
}
/* the sheet at the bottom of a lesson: a picture of what to do, and one or two short lines. more: the lesson is learned, this is what to remember; the fight above it stays free to see */
void lessonSheet(const char *name, const char *right, const char *how, const char *more, const char *atlas, const char *pic, int done, int times, float beat) {
	const float L = uiLeft(), R = uiRight(), w = R - L - 142, z = 78 * (1 + .06f * sinf(beat * 5)); if (more) { atlas = "buttons"; pic = "done"; how = more; }
	const float y = textW(F_TEXT, 24, how) > w ? 330 : 337;                /* one line stands in the middle, not at the top */
	uiNine("panel", L, 318, R - L, 118, 26); if (pic && uiHas(atlas, pic)) uiPicMid(atlas, pic, L + 62, 377, z, z);
	text(F_TITLE, L + 116, y, 32, GOOD, -1, "%s", more ? "Well done" : name); if (right) text(F_TEXT, R - 24, 336, 20, DIM, 1, "%s", right);
	uiWrap(F_TEXT, L + 116, y + 38, 24, w, WHITE, -1, how);
	for (int i = 0; i < times; i++) uiPic("bars", i < done ? "charge_on" : "charge_off", R - 48 - (times - 1 - i) * 26, 298, 24, 24);
}
void tutorHud() {
	if (at >= LESSONS) {
		uiNine("paper", 110, 104, 420, 226, 30); text(F_TITLE, 320, 126, 52, INKRED, 0, "You are ready");
		uiWrap(F_TEXT, 320, 194, 24, 350, INK, 0, "One clean swing. Watch his sword. The quick step, the kick and more can wait until you want them.");
		uiKeys("a Story     plus More moves     b Menu"); return;
	}
	const Lesson &l = lesson[at]; int n = 0; for (int i = 0; i <= at; i++) n += !skipped(i);
	const char *how = l.how, *pic = l.pic; static float beat; beat += 1 / 60.f;
	if (at == L_WALK) { how = done ? "Good. Now walk up close to him." : pads[pad].nunchuk ? "Pull the stick back and step away from him." : "Hold the pad down and step away from him."; pic = pads[pad].nunchuk ? done ? "stick_up" : "stick_down" : done ? "pad_up" : "pad_down"; }
	if (at == L_PARRY && open_ > 0) { how = "Parried! Cut him now!"; pic = "right"; }
	char s[24]; snprintf(s, sizeof s, "%d of %d", n, count()); lessonSheet(l.name, s, how, won > 0 ? l.more : NULL, l.atlas, pic, done, l.times, beat);
	if (won > 0) return;
	float left; int tell = foeTell(left);
	if (lesson[at].foe == D_ATTACK && open_ <= 0) {
		if (tell && !cue(tell, left)) hudCue(1, "Here it comes...", WHITE, 42);
		else if (tell) hudCue(1, at == L_PARRY ? "Now!" : "Hold!", BAD, 56);
	}
}
int tutorAt(int &d) { d = won > 0 ? -1 : done; return at; }

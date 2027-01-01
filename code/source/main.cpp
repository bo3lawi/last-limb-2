/* Last Limb 2: a sword that follows your hand, and knights who come apart */
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <ogc/lwp_watchdog.h>
#include <initializer_list>
#include <stdlib.h>
#include <string.h>
#include "alive.h"
#include "speed.h"
#include "heart.h"
#include "arena.h"
#include "dress.h"
#include "audio.h"
#include "armoury.h"
#include "brawl.h"
#include "campaign.h"
#include "duel.h"
#include "fight.h"
#include "hud.h"
#include "input.h"
#include "info.h"
#include "menu.h"
#include "mode.h"
#include "options.h"
#include "photo.h"
#include "profile.h"
#include "save.h"
#include "sound.h"
#include "stage.h"
#include "story.h"
#include "tour.h"
#include "tutor.h"
#include "view.h"
#include "wizard.h"
#include "challenge.h"
#include "rival.h"

/* ------------------------------------------------------------------ which screen */
/* BOOT waits for a remote, ASK is the question at the very first start, MENU shows the uppermost of the open menus, the start screen when none is open */
enum Screen { BOOT, ASK, MENU, REMOTES, WIZARD, JOIN, FIGHT, PAUSE, SET, PHOTO };
static Screen screen; static float since; static bool fresh;
static int first = -1;                       /* JOIN: who was quicker */
static int pauseAt, pauser;                  /* the line of the pause menu; whose camera it changes */
static const Nav NOBODY = {-1, 0, 0, false, false, false};
static void go(Screen s) { screen = s; since = 0; fresh = true; }

/* Everything changes behind a short darkness: what is given to fadeTo happens when the picture is black */
static struct { float a; int dir; void (*call)(void *); alignas(8) char keep[40]; } fade = {1, -1, NULL, {}};
template <class F> static void fadeTo(F f) {
	static_assert(sizeof f <= sizeof fade.keep); if (fade.dir > 0) return;
	memcpy((void *)fade.keep, (const void *)&f, sizeof f); fade.call = [](void *p) { (*(F *)p)(); }; fade.dir = 1;
}
static void to(Screen s) { fadeTo([=] { go(s); }); }

/* ------------------------------------------------------------------ open menus */
static struct Open { Menu m; int a, b; } stack[6]; static int depth; static Menu joinFor; int menuPad[2] = {0, -1};
bool menuFresh() { return fresh; }
float menuAge() { return since; }
static void toMenu() { if (depth) { menuPad[0] = stack[depth - 1].a; menuPad[1] = stack[depth - 1].b; } else menuPad[1] = -1; ambience(arena.sound); go(MENU); }
void menuOpen(Menu m, int pad, int pad2) { fadeTo([=] { if (depth < 6) stack[depth++] = {m, pad, pad2}; toMenu(); }); }
void menuPartner(int pad) { menuPad[1] = pad; if (depth) stack[depth - 1].b = pad; }
void menuJoin(Menu m) { joinFor = m; first = -1; to(JOIN); }
static void menuBack() { play(U_BACK); profileSave(); fadeTo([] { if (depth) depth--; toMenu(); }); }

/* the ways to play that are made of spawn(), see mode.h */
const Mode *mode;
static void modeNow(const Mode &m, int pad, int pad2) { stageClear(); armouryWear(pad2 >= 0); mode = &m; ambience(arena.sound); for (int i : {pad, pad2}) inputRecentre(i); go(FIGHT); m.start(pad, pad2); }
void modeStart(const Mode &m, int pad, int pad2) { const Mode *p = &m; fadeTo([=] { modeNow(*p, pad, pad2); }); }
void modeArena(const char *name) { if (name && strcmp(name, arena.name) && !arenaLoad(name)) return; ambience(arena.sound); }
static bool over() { return game.state == R_WON || game.state == R_LOST || game.state == R_DRAW; }
/* out of any fight, to the menu it was started from */
static void leave() {
	fadeTo([] { audioLeave(); const Mode *m = mode; mode = NULL; if (m && m->leave) m->leave(); tutorLeave(); soundPause(false); optionsKeep(); profileSave(); inputSave(); toMenu(); });
}
static void lesson(int pad) { fadeTo([=] { stageClear(); ambience(arena.sound); inputRecentre(pad); tutorStart(pad); go(FIGHT); }); }
static void practice(int pad) { fadeTo([=] { stageClear(); ambience(arena.sound); inputRecentre(pad); armouryWear(); game.mode = G_QUICK; game.level = 0; game.side[1].pad = pad; fightPractice(); go(FIGHT); }); }

/* ------------------------------------------------------------------ buttons during a fight */
static void pauseOn(int i) { pauser = game.split && i == game.side[0].pad ? 0 : 1; pauseAt = 0; inputSave(); for (auto &d : game.side) d.shake = 0; play(U_OK); soundPause(true); go(PAUSE); }
static void pauseOff() { soundPause(false); screen = FIGHT; }
/* whose remote is this? A remote that came back under another number takes its old place */
static int sideFor(int i, bool two) {
	for (int n = 1; n >= (two ? 0 : 1); n--) if (i == game.side[n].pad) return n;
	if (pads[i].down & WPAD_BUTTON_A) for (int n = 1; n >= (two ? 0 : 1); n--) if (!pads[game.side[n].pad].conn) { game.side[n].pad = fighters[n].pad = i; inputRecentre(i); break; }
	return -1;
}
static void fightPads() {
	for (int i = 0; i < 4; i++) {
		Pad &p = pads[i]; if (!p.conn) continue;
		if (game.mode == G_TUTOR && !game.versus) {
			if (tutorOver() && p.down & WPAD_BUTTON_PLUS) { fadeTo([=] { tutorLeave(); modeNow(school, i, -1); }); return; }
			if (tutorOver() && (p.down & (WPAD_BUTTON_A | WPAD_BUTTON_B))) { bool on = p.down & WPAD_BUTTON_A; leave(); if (on) { depth = 0; stack[depth++] = {campaignMenu, i, -1}; } return; }
			if (tutorPads(i)) continue;
		}
		if (p.down & WPAD_BUTTON_HOME && mode && game.mode == G_OPEN && !over() && !game.stand && !drill.on && !(mode->busy && mode->busy()) && !(mode->talk && mode->talk())) { /* Home: the lock on the enemy, on or off */
			for (int s = 0; s < 2; s++) if (Fighter &f = fighters[s]; f.player && f.state == ALIVE && game.side[s].pad == i) { lockOff[s] ^= 1; play(S_CLANG, .25f, lockOff[s] ? 1.2f : 1.8f); say(f, lockOff[s] ? "LOCK OFF" : "LOCK ON", SAY_GOOD); game.side[s].msgT = 1.4f; f.aimT = 9; }
			continue; }
		if (p.down & WPAD_BUTTON_1) { pauseOn(i); return; }      /* Home without a lock to switch does nothing */
		const bool two = game.versus || game.coop, busy = mode && ((mode->busy && mode->busy()) || (mode->talk && mode->talk()));
		if (mode || two) {
			int k = sideFor(i, two);
			if (k < 0) { /* the left hand has buttons of its own */
				if (mode == &story && !two && i != game.side[1].left && p.down & WPAD_BUTTON_A) { storyJoin(i); continue; }      /* a friend wants to come along */
				if (mode && !two) { if (i == game.side[1].left) { if (p.down & WPAD_BUTTON_A) inputRecentre(i); } else if (p.down & WPAD_BUTTON_PLUS && leftTake(i)) say(me, "LEFT HAND READY", SAY_GOOD); }
				continue;
			}
			if (p.down & WPAD_BUTTON_PLUS) game.side[k].first ^= 1;
			if ((p.down & WPAD_BUTTON_A) && !busy) { inputRecentre(i); if (!over()) play(S_BONK, .25f, 1.6f); }
			continue;
		}
		if (p.down & WPAD_BUTTON_A) { game.side[1].pad = me.pad = i; inputRecentre(i); play(S_BONK, .25f, 1.6f); }
		if (i != game.side[1].pad) continue;
		if (p.down & WPAD_BUTTON_PLUS) game.side[1].first ^= 1;
		if (game.state == R_PRACTICE && (p.down & WPAD_BUTTON_B)) fightWeapon(1);
	}
}
static void again(int pad) {
	if (mode) { const Mode *m = mode; int a = game.side[1].pad, b = game.versus || game.coop ? game.side[0].pad : -1; fadeTo([=] { soundPause(false); modeNow(*m, a, b); }); }
	else if (game.mode == G_TUTOR) lesson(pad); else practice(pad);
}
static void pause(const Nav &nav) {
	menuMove(pauseAt, P_COUNT, nav); bool &eyes = game.side[pauser].first;
	bool one = false; for (auto &p : pads) one |= p.conn && (p.down & WPAD_BUTTON_1);
	if (nav.back || (one && since > 0)) { play(U_BACK); pauseOff(); return; }
	for (int i = 0; i < 4; i++) if (pads[i].conn && pads[i].down & WPAD_BUTTON_PLUS && i != game.side[1].pad && leftTake(i)) play(U_OK);     /* + on a second remote: the left hand */
	if (pauseAt == P_CAMERA && (nav.ok || nav.dx)) { eyes ^= 1; play(U_MOVE); return; }
	for (auto &p : pads) if (p.conn && p.down & WPAD_BUTTON_2) { photoTake(); return; }
	for (int i = 0; i < 4; i++) if (pads[i].conn && pads[i].down & WPAD_BUTTON_MINUS) { play(U_OK); optionsControls(i); go(SET); return; }
	if (!nav.ok) return;
	play(U_OK);
	switch (pauseAt) {
	case P_GO: inputRecentre(nav.pad); pauseOff(); break;
	case P_AGAIN: again(nav.pad); break;
	case P_SET: go(SET); break;
	case P_PHOTO: photoOpen(pauser); go(PHOTO); break;
	case P_LEAVE: leave(); break;
	}
}

/* ------------------------------------------------------------------ the start screen and what it opens itself */
static bool together(const Nav &nav, float dt) {
	static int at; static const MenuLine line[] = {{"Story", "crown", "The road to the crown, side by side"}, {"Gauntlet", "wolf", "Wave after wave, with gifts between them"}, {"Brawl", "axe", "No gifts, no doors, only more and more of them"}};
	menuStage(dt); menuList("Together", at, line, 3, nav); if (nav.back) return false;
	if (nav.ok) { play(U_OK); if (at == 0) menuOpen(campaignMenu, menuPad[0], menuPad[1]); else if (at == 1 && gauntletMenu) menuOpen(gauntletMenu, menuPad[0], menuPad[1]); else menuOpen(brawlMenu, menuPad[0], menuPad[1]); }
	return true;
}
static bool duels(const Nav &nav, float dt) {
	static int at; static const MenuLine line[] = {{"Against the computer", "skull", "You choose the opponent, how hard, and the rounds"}, {"For two", "swords", "One against one, half the screen each"}};
	menuStage(dt); menuList("Duel", at, line, 2, nav); if (nav.back) return false;
	if (nav.ok) { play(U_OK); if (at == 0) menuOpen(rivalMenu, nav.pad); else menuJoin(duelMenu); }
	return true;
}
static bool arenaMenu(const Nav &nav, float dt) {
	static int at; static const MenuLine line[] = {{"Gauntlet", "wolf", "Wave after wave. Pick a gift after each", "A gift after every wave: hundreds of combinations, some of them unfair. Each run earns renown, and renown stays.", "Choose gifts of one or two families, they get stronger together. Spend renown on things that last.", "The Mad King watches from wave one. He comes down for the last."},
		{"Brawl", "axe", "No gifts, no doors, only more and more of them", "Endless waves with only what you brought. Every fifth wave a boss comes.", "Pick up better weapons from the ground. Thin out the edges, do not run into the middle.", "The record belongs to somebody who is not here any more."}};
	menuStage(dt); menuList("Arena", at, line, 2, nav); if (nav.back) return false;
	if (nav.ok) { play(U_OK); if (at == 0 && gauntletMenu) menuOpen(gauntletMenu, nav.pad); else menuOpen(brawlMenu, nav.pad); }
	return true;
}
static bool training(const Nav &nav, float dt) {
	static int at; static const MenuLine line[] = {{"First steps", "scroll", "Cut, block and parry: two minutes"}, {"More moves", "boot", "Step, kick, throw, finish them, fury"}, {"Practice", "target", "Any weapon on any enemy"}};
	menuStage(dt); menuList("Training", at, line, 3, nav); if (nav.back) return false;
	if (nav.ok) { play(U_OK); if (at == 0) lesson(nav.pad); else if (at == 1) modeStart(school, nav.pad); else if (at == 2) { if (practiceMenu) menuOpen(practiceMenu, nav.pad); else practice(nav.pad); } }
	return true;
}
static void title(const Nav &nav, float dt) {
	static int at; const bool ready = titleReady(); titleDraw(at, dt); if (!ready) return; menuMove(at, T_COUNT, nav); if (!nav.ok) return;
	play(U_OK); int i = nav.pad;
	switch (at) {
	case T_CAMPAIGN: menuOpen(campaignMenu, i); break;
	case T_ARENA: menuOpen(arenaMenu, i); break;
	case T_DUEL: menuOpen(duels, i); break;
	case T_TOGETHER: menuJoin(together); break;
	case T_CHALLENGES: if (challengeMenu) menuOpen(challengeMenu, i); else menuOpen(training, i); break;
	case T_ARMOURY: menuOpen(armouryMenu, i); break;
	case T_TRAINING: menuOpen(training, i); break;
	case T_OPTIONS: menuOpen(optionsMenu, i); break;
	}
}
void remotesOpen() { to(REMOTES); }
static void remotes() {
	for (int i = 0; i < 4; i++) {
		Pad &p = pads[i]; if (!p.conn) continue;
		if ((p.down & WPAD_BUTTON_PLUS) && p.mp) { wizardStart(i); go(WIZARD); return; }
		if (p.down & WPAD_BUTTON_MINUS) { useBar = !useBar; saveFlush(); }
		if (p.down & WPAD_BUTTON_2) inputRetry(i);
		if (p.down & (WPAD_BUTTON_A | WPAD_BUTTON_B)) { inputRecentre(i); inputSave(); play(U_BACK); fadeTo(toMenu); return; }
	}
}
static void join() {
	if (first >= 0 && !pads[first].conn) first = -1;
	for (int i = 0; i < 4; i++) {
		Pad &p = pads[i]; if (!p.conn) continue;
		if (p.down & (WPAD_BUTTON_1 | WPAD_BUTTON_B)) { play(U_BACK); if (first >= 0) first = -1; else fadeTo(toMenu); return; }
		if (!(p.down & WPAD_BUTTON_A) || i == first) continue;
		inputRecentre(i); inputRumble(i, .2f); play(U_READY);
		if (first < 0) first = i; else { menuOpen(joinFor, first, i); return; }
	}
}
/* the very first start: one question */
static void ask(const Nav &nav, float dt) {
	static int at; const bool ready = titleReady(); askDraw(at, dt); if (!ready) return; menuMove(at, 2, nav); if (!nav.ok) return;
	play(U_OK); if (at == 0) lesson(nav.pad); else { profileSave(); fadeTo(toMenu); }
}
/* the title comes by itself once a remote with Motion Plus answers; without one the remotes are shown */
static void boot(float dt) {
	static float none; bool conn = false, busy = false; if (fade.dir > 0) return;
	for (auto &p : pads) if (p.conn) { conn = true; busy |= p.searching; if (p.mp) { if (profileFresh()) to(ASK); else fadeTo(toMenu); return; } }
	none = conn && !busy ? none + dt : 0;
	if (none > 2.5f || (conn && since > 12)) to(REMOTES);
}

/* ------------------------------------------------------------------ main */
/* test pictures (tools/rig/pic.sh): with -DLL_FRAMES=260,700 the fight stands still at these pictures, long enough to look at them */
#ifdef LL_FRAMES
#ifndef LL_HOLD
#define LL_HOLD 22
#endif
static bool picHold() {
	static const int stop[] = {LL_FRAMES}; static int n, held, shots;
#ifdef LL_FROM
	static bool begun; if (!begun) { begun = picMark == LL_FROM; if (!begun) { picSkip = true; return false; } }
#endif
	for (int k : stop) if (n == k && held < LL_HOLD) { if (held++ == 3) SYS_Report("LL frozen %d\n", ++shots); game.side[0].shake = game.side[1].shake = 0; return true; }
	n++; held = 0; picSkip = true; for (int k : stop) picSkip &= n > k || n < k - 110;      /* far from the next picture nothing is drawn: quick */
	return false;
}
#elif defined LL_TOUR
static bool picHold() { return tourHold(); }
#else
static bool picHold() { return false; }
#endif
static void fight(const Nav &nav, float dt) {        /* the first step also while waiting: it puts everybody in place */
	if (picHold()) { drawWorld(); drawHud(); if (mode && mode->screen) { gfx2D(); mode->screen(); } return; }
	const bool on = (!fightWaiting() || game.t == 0) && fade.dir <= 0;
	if (mode) {
		bool own = mode->busy && mode->busy();
		if (on && !mode->step(dt, own || over() || (mode->talk && mode->talk()) ? nav : NOBODY)) leave();
		if (mode->busy) own = mode->busy();
		if (on && !own && dt > 0) { fightStep(dt); photoKeep(); }
		drawWorld(); drawHud();
#ifdef LL_WALK
		if (hudOff) return;
#endif
		if (mode->screen) { gfx2D(); mode->screen(); }
		return;
	}
	if (on && dt > 0) { if (game.mode == G_TUTOR && !game.versus) tutorStep(dt); fightStep(dt); photoKeep(); }     /* 0 only when a test holds the picture: speeds would be 0 / 0 */
	drawWorld(); drawHud();
}
#ifdef LL_WALK
void walkInit(); bool walkStep(), walkGreen();   /* walk.cpp */
#endif
/* On a real Wii the sounds come from the card first, which takes some seconds. Without them there is no game: nothing would be heard and the story would have no levels */
static void packPicture(float k) {
	gfxBegin({14, 10, 14, 255}); gfx2D(); text(F_TITLE, 320, 190, 44, {236, 222, 196, 255}, 0, "Last Limb 2"); text(F_TEXT, 320, 262, 20, {190, 176, 156, 255}, 0, "Loading");
	rect(200, 290, 240, 6, {52, 40, 44, 255}); rect(200, 290, 240 * k, 6, {190, 44, 40, 255}); gfxEnd();
}
static void packBring(const char *self) {
#ifdef LL_WALK
	extern bool walkFast; walkFast = false;
#endif
	const int r = savePack(self, packPicture);
#ifdef LL_WALK
	walkFast = r == PACK_GOOD;
#endif
	if (r == PACK_GOOD) return;
	const char *a = r == PACK_NOCARD ? "No SD card or USB stick was found." : r == PACK_WRONG ? "sounds.pak is damaged or belongs to another version." : "The file sounds.pak is missing.";
	const char *b = saveWhere() == SAVE_DOLPHIN ? "In Dolphin, start \"Last Limb 2.dol\" instead." : "Copy the whole folder last-limb-2 into the folder apps on the card.";
	SYS_Report("LL no sounds: %s\n", a);
	for (const u64 t = gettime(); ticks_to_millisecs(gettime() - t) < 30000 && !SYS_ResetButtonDown();) {
		gfxBegin({14, 10, 14, 255}); gfx2D(); text(F_TITLE, 320, 150, 40, {236, 222, 196, 255}, 0, "The game can't start"); text(F_TEXT, 320, 222, 20, {236, 222, 196, 255}, 0, "%s", a);
		text(F_TEXT, 320, 252, 20, {236, 222, 196, 255}, 0, "%s", b); text(F_TEXT, 320, 310, 17, {170, 156, 140, 255}, 0, "It closes by itself after 30 seconds, or press Reset on the console."); gfxEnd();
	}
	exit(0);
}
int main(int argc, char **argv) {
	const char *self = argc > 0 && argv ? argv[0] : NULL; const u64 born = gettime(); gfxInit(); packBring(self); const u64 seen = gettime(); soundInit(); const u64 heard = gettime(); arenaInit(); const u64 built = gettime(); inputInit(self); profileInit(); heartBook = profile.spare + 8; optionsApply();
	srand((u32)gettime());
#ifdef LL_SEED
	srand(LL_SEED);
#endif
#ifdef LL_WALK
	srand(1); walkInit();
#endif
	u64 last = gettime(); bool quit = false;
	SYS_Report("LL start, version 27: graphics %u, sounds %u, arena %u, the rest %u ms\n", (unsigned)ticks_to_millisecs(seen - born), (unsigned)ticks_to_millisecs(heard - seen), (unsigned)ticks_to_millisecs(built - heard), (unsigned)ticks_to_millisecs(gettime() - built));
#ifdef LL_SHOW   /* pictures of the engine alone, see show.cpp */
	void showRun(int); showRun(LL_SHOW);
#endif
#ifdef LL_TOUR    /* all arenas, see tour.cpp */
	tourStart(); modeNow(tour, 0, -1);
#endif
#ifdef LL_TRIAL   /* a challenge or a lesson at once, see trialtest.cpp */
	void trialTest(void (*lesson)(int pad)); trialTest(lesson);
#endif
#ifdef LL_AUTO
#ifdef LL_FILM   /* pictures of moves, see film.cpp */
	extern const Mode film; modeNow(film, 0, -1);
#else
	go(FIGHT); if (LL_AUTO == 4) { game.level = 3; fightVersus(0, 1); } else if (LL_AUTO >= 8) modeNow(brawl, 0, LL_AUTO == 9 ? 1 : -1); else fightStart(0, 0);
#endif
#endif
	while (SYS_MainLoop()) {
		u64 now = gettime(); float dt = clampf(ticks_to_microsecs(now - last) * 1e-6f, .001f, .05f); last = now;
#if defined LL_FRAMES || defined LL_TOUR
		dt = 1 / 60.f;
#endif
#ifdef LL_WALK
		dt = walkStep() ? 0 : 1 / 60.f;
#else
		inputUpdate(dt);
#endif
#ifdef LL_TOUR
		for (auto &p : pads) p.down = p.held = 0, p.conn = p.mp = p.calibrated = true;
#endif
		Nav nav = navRead(dt);
		/* the dark moment between two screens */
		if (fade.dir > 0 && fade.a >= 1) { if (quit) break; fade.dir = -1; fade.call(fade.keep); last = gettime(); }
		fade.a = clampf(fade.a + fade.dir * dt / (fade.dir > 0 ? .14f : .22f), 0, 1);
		if (nav.home && (screen == BOOT || (screen == MENU && !depth)) && !quit) {   /* only the title ends the game: everywhere else Home is the lock, and a second press must not throw anybody out */
			quit = true; fade.dir = 0; fadeTo([] {});
		}
		if (fade.dir > 0) { nav = NOBODY; for (auto &p : pads) p.down = 0; }
		since += dt; Screen before = screen;
		/* what the buttons do in screens that are not menus */
		switch (screen) {
		case BOOT: boot(dt); break;
		case REMOTES: remotes(); break;
		case JOIN: join(); break;
		case FIGHT: fightPads(); break;
		case PAUSE: pause(nav); break;
		default: break;
		}
		if (screen != before) nav = NOBODY;   /* one press, one step */
		gfxBegin(screen == REMOTES || screen == WIZARD ? Col{74, 44, 58, 255} : FOG_COL); bool f = fresh; Screen shown = screen;
		switch (screen) {
		case BOOT: bootDraw(since, dt); break;
		case ASK: ask(nav, dt); break;
		case MENU: {
			Nav n = nav; if (infoOpen()) { n = NOBODY; n.pad = nav.dy ? nav.pad : -1; n.dy = nav.dy; }      /* the sheet of info.h lies on it: only up and down go on */
			infoClear(); u32 down[4]; if (infoOpen()) for (int i = 0; i < 4; i++) { down[i] = pads[i].down; pads[i].down = pads[i].held = 0; pads[i].nx = pads[i].ny = 0; }
			const bool lies = infoOpen(); if (depth) { if (!stack[depth - 1].m(n, dt)) menuBack(); } else title(n, dt);
			if (lies) for (int i = 0; i < 4; i++) pads[i].down = down[i];
			if (fade.dir <= 0) infoStep(nav); infoDraw(dt); break; }
		case REMOTES: remotesDraw(); break;
		case WIZARD: if (!wizardRun(dt)) go(REMOTES); break;
		case JOIN: joinDraw(first, dt); break;
		case FIGHT: fight(nav, dt); break;
		case PAUSE: drawWorld(); if (!photoWanted()) pauseDraw(pauseAt, game.side[pauser].first); break;
		case PHOTO: if (!photoRun(nav, dt)) { play(U_BACK); go(PAUSE); since = -.1f; } break;
		case SET: drawWorld(); if (!optionsRun(nav, dt)) { play(U_BACK); optionsKeep(); go(PAUSE); since = -.1f; } break;
		}
		if (f && shown == screen) fresh = false;
		if (photoWanted()) photoGrab(); else photoNote(dt);
		if (fade.a > 0) { gfx2D(); rect(-200, -20, 1040, 520, {8, 4, 6, (u8)(255 * fade.a)}); }
		speedStep(gfxPictures(), arena.name); dressWarm();
		if (profile.set.showSpeed && !photoWanted()) speedDraw(gfxPictures(), wide);
#ifdef LL_WALK
		if (walkGreen()) { gfx2D(); rect(-200, -20, 1040, 520, {0, 255, 0, 255}); }
#endif
		gfxEnd();
	}
	optionsKeep(); profileSave(); inputSave();
	for (int i = 0; i < 4; i++) WPAD_Rumble(i, 0);
	WPAD_Shutdown();
	return 0;
}

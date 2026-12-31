#include "photo.h"
#include "arena.h"
#include "assets.h"
#include "info.h"
#include "camera.h"
#include "fight.h"
#include "input.h"
#include "mind.h"
#include "mode.h"
#include "people.h"
#include "save.h"
#include "sound.h"
#include "ui.h"
#include "world.h"
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <wiiuse/wpad.h>

/* ------------------------------------------------------------------ the last seconds */
struct Man { const char *name; u8 state, st, atk, weapon; V3 pos; float yaw, drop, fallen, rising, stagger, busy, blood; float status[STATUSES]; V3 body; };
struct Moment { float clock, slow; Man m[MAXF]; };
enum { MOMENTS = 120, EVENTS = 160 };           /* twelve seconds */
static Moment *moments; static int momentN; static Event happened[EVENTS]; static int happenedN; static u32 seen; static float clockWas = -1;
void photoKeep() {
	while (const Event *e = eventNext(seen)) if (e->type != E_STEP) happened[happenedN++ % EVENTS] = *e;
	if (game.clock < clockWas) clockWas = -1;
	if (clockWas >= 0 && game.clock - clockWas < .1f) return;
	if (!moments && !(moments = (Moment *)mem2New(MOMENTS * sizeof(Moment)))) return;
	clockWas = game.clock; Moment &k = moments[momentN++ % MOMENTS]; k.clock = game.clock; k.slow = game.slow;
	for (int i = 0; i < MAXF; i++) {
		const Fighter &f = fighters[i]; const Mind &m = minds[i]; const int b = f.c.body[PELVIS];
		k.m[i] = {f.name, (u8)f.state, (u8)m.st, (u8)m.atk, (u8)f.weapon, f.pos, f.yaw, f.drop, f.fallen, f.rising, f.stagger, f.busy, f.blood, {}, b >= 0 && f.state != DOWN ? bodies[b].pos : v3(0, 0, 0)};
		for (int s = 0; s < STATUSES; s++) k.m[i].status[s] = f.status[s];
	}
}

/* ------------------------------------------------------------------ the files */
enum { MOST = 60, OUTW = 852, OUTH = 480, ROOM = 54 + OUTW * OUTH * 3 };
static u8 *page; static u32 used; static int wanted; static int number, shown; static float note; static bool good, dark;
static void put(const char *f, ...) __attribute__((format(printf, 1, 2)));
static void put(const char *f, ...) { if (used + 400 > ROOM) return; va_list a; va_start(a, f); int n = vsnprintf((char *)page + used, 400, f, a); va_end(a); if (n > 0) used += n < 400 ? n : 399; }
static void words() {
	static const char *const state[] = {"alive", "dying", "down"}, *const mind[] = {"guard", "wind", "swing", "recover", "stagger"};
	used = 0; put("Last Limb 2, photo %d\narena %s, mode %s (%d), state %d, clock %.2f, slow %.2f, two players %d, eyes %d\n", number, arena.name, mode ? mode->name : "-", game.mode, game.state, game.clock, game.slow, game.versus || game.coop, game.side[1].first);
	put("camera %.2f %.2f %.2f\n\nwhat happened (time type who whom n power at)\n", camPos.x, camPos.y, camPos.z);
	for (int i = happenedN > EVENTS ? happenedN - EVENTS : 0; i < happenedN; i++) { const Event &e = happened[i % EVENTS]; put("%.2f %d %d %d %d %.2f %.1f %.1f %.1f\n", e.t, e.type, e.who, e.whom, e.n, e.power, e.at.x, e.at.y, e.at.z); }
	put("\nwho was where (drop below 0: in the air)\n");
	for (int i = momentN > MOMENTS ? momentN - MOMENTS : 0; i < momentN; i++) {
		const Moment &k = moments[i % MOMENTS]; put("%.2f slow %.2f\n", k.clock, k.slow);
		for (int n = 0; n < MAXF; n++) {
			const Man &m = k.m[n]; if (m.state == DOWN) continue;
			put(" %d %s %s %s/%d w%d pos %.2f %.2f %.2f yaw %.2f drop %.2f hips %.2f fallen %.2f rising %.2f stagger %.2f busy %.2f blood %.2f st", n, m.name ? m.name : "?", state[m.state % 3], mind[m.st % 5], m.atk, m.weapon, m.pos.x, m.pos.y, m.pos.z, m.yaw, m.drop, m.body.y, m.fallen, m.rising, m.stagger, m.busy, m.blood);
			for (float s : m.status) put(" %.1f", s); put("\n");
		}
	}
}
/* what the graphics chip has just drawn, as a .bmp that Windows opens: in the shape of the screen, whatever the shape of its dots */
/* Dolphin only shows it to the game when "Skip EFB Access from CPU" is off for it (default: on), else everything reads as black: dark */
static void picture() {
	dark = true;
	const int w = wide ? OUTW : 640, h = OUTH, W = scrW, H = scrH, row = w * 3; u8 *p = page; memset(p, 0, 54);
	auto le = [&](int at, u32 v) { for (int i = 0; i < 4; i++) p[at + i] = v >> (8 * i); };
	p[0] = 'B'; p[1] = 'M'; used = 54 + row * h; le(2, used); le(10, 54); le(14, 40); le(18, w); le(22, h); p[26] = 1; p[28] = 24; le(34, row * h);
	static GXColor line[720]; static int have; have = -1;
	for (int y = 0; y < h; y++) {
		const int from = y * H / h; if (from != have) { have = from; for (int x = 0; x < W; x++) GX_PeekARGB(x, from, &line[x]); }
		for (int x = 0; dark && x < W; x += 16) dark = !(line[x].r | line[x].g | line[x].b); u8 *o = p + 54 + (h - 1 - y) * row;
		for (int x = 0; x < w; x++) { const int u = x * W * 256 / w, a = u >> 8, k = u & 255, b = a + 1 < W ? a + 1 : a; const GXColor &A = line[a], &B = line[b]; *o++ = (A.b * (256 - k) + B.b * k) >> 8; *o++ = (A.g * (256 - k) + B.g * k) >> 8; *o++ = (A.r * (256 - k) + B.r * k) >> 8; }
	}
}
void photoTake() { if (!wanted) wanted = 3; picSkip = false; }   /* two pictures without the menu first: glow and shadows lag one behind. picSkip: only test builds leave pictures out */
bool photoWanted() { return wanted; }
void photoGrab() {
	if (!wanted || --wanted) return;
	 note = 2.6f; good = false; if (!page && !(page = (u8 *)mem2New(ROOM))) return;
	GX_DrawDone(); const u64 t = gettime(); picture(); char name[2][40]; auto names = [&] { for (int i = 0; i < 2; i++) snprintf(name[i], sizeof name[i], "/shared2/llphoto/photo%02d.%s", number, i ? "txt" : "bmp"); };
	if (!number) { saveDir("/shared2/llphoto"); for (number = 1; number < MOST; number++) { names(); if (!saveThere(name[1])) break; } }
	names(); shown = number; good = true; if (dark) saveGone(name[0]); else good = saveFile(name[0], page, used);
	words(); good &= saveFile(name[1], page, used); number = number % MOST + 1; names(); saveGone(name[0]); saveGone(name[1]);     /* the gap says where the next one goes, also after the last */
	play(U_OK); SYS_Report("LL photo %d: %s, %u ms\n", shown, !good ? "NOT saved" : dark ? "only words, no picture" : "saved", (unsigned)ticks_to_millisecs(gettime() - t));
}
void photoNote(float dt) {
	if (note <= 0) return;
	const float a = fminf(1, note * 2); note -= dt; gfx2D(); rect(170, 16, 300, 36, {20, 9, 13, (u8)(200 * a)});
	if (good) text(F_TEXT, 320, 22, 24, {GOOD.r, GOOD.g, GOOD.b, (u8)(255 * a)}, 0, dark ? "Notes %d saved. Picture: F9" : "Photo %d saved", shown); else text(F_TEXT, 320, 22, 24, BAD, 0, "The photo could not be saved");
}

/* ------------------------------------------------------------------ round the scene */
static struct { int who; float yaw, up, far; } eye;
void photoOpen(int slot) { const Fighter &f = fighters[slot]; const int t = f.target; eye = {t >= 0 && t < MAXF && fighters[t].state != DOWN ? t : slot, f.yaw + .6f, .35f, 3.6f}; }
bool photoRun(const Nav &nav, float dt) {
	if (nav.back && !wanted) return false;
	bool next = false; float x = 0, y = 0, z = 0;
	for (auto &p : pads) { if (!p.conn) continue; const u32 h = p.held; x += !!(h & WPAD_BUTTON_RIGHT) - !!(h & WPAD_BUTTON_LEFT) + (fabsf(p.nx) > .3f ? p.nx : 0); y += !!(h & WPAD_BUTTON_UP) - !!(h & WPAD_BUTTON_DOWN) + (fabsf(p.ny) > .3f ? p.ny : 0); z += !!(h & WPAD_BUTTON_MINUS) - !!(h & WPAD_BUTTON_PLUS); next |= p.down & WPAD_BUTTON_1; if (p.down & WPAD_BUTTON_2) photoTake(); }
	if (nav.ok) photoTake();
	eye.yaw += x * 1.8f * dt; eye.up = clampf(eye.up + y * 1.1f * dt, -.05f, 1.45f); eye.far = clampf(eye.far + z * 3 * dt, .9f, 9);
	if (next) { play(U_MOVE); for (int i = 0; i < MAXF; i++) { eye.who = (eye.who + 1) % MAXF; if (fighters[eye.who].state != DOWN) break; } }
	const Fighter &f = fighters[eye.who]; const V3 at = f.pos + v3(0, 1.05f * f.c.size, 0); const V3 from = at + v3(sinf(eye.yaw) * cosf(eye.up), sinf(eye.up), cosf(eye.yaw) * cosf(eye.up)) * eye.far; V3 to = arenaEye(at, from); to.y = fmaxf(to.y, .12f);
	worldShow(to, at, 52); gfx2D(); infoClear(); if (!wanted) menuFoot("pad Turn   minus plus Zoom   1 Next fighter   2 Photo   b Back");
	return true;
}

/* Test builds only (-DLL_WALK, tools/rig/walk.sh): a list of presses from /shared2/walk.txt instead of remotes, with a fixed time step, so that every picture
 * comes out the same however slow the machine is. Words: A B 1 2 + - U D L R = press and let go, with _ behind it hold it for 3/4 of a second · wN = wait N pictures · s = picture · 2 before a word: second remote
 * =N a number for the mode that starts next (gauntlet.cpp: 1 all pages, 2 the bill, 3 the bill with the crown, 4 in a brawl: a brute who only leaps, 100 + n: from wave n on with some boons)
 * qY,P,R the remote is held at these angles (yaw, pitch, roll in degrees; pitch 180: back over the shoulder) from here on
 * Z the button on the Nunchuk, Zb with B held: the shield flies
 * i player 1 stands before the shield he threw
 * nX,Y the stick of the Nunchuk is held there, n0,0 lets go · j the remote is pushed forward and drawn back
 * ^ the d-pad is held up from here on, again ^ lets go
 * kN the enemy before player 1 loses the part N (enum of the bones in people.h), and player 1 has it in the hand
 * WN player 1 has weapon N in the hand (weapons.h)
 * o player 1 stands before something that fell from a coat (kin.h)
 * tN player 1 stands before barrel N of the story level, t0 the one with the golden turnip
 * ! from here on every picture is drawn, again ! stops (for films, tools/rig/rec.sh): a green picture and the time of the console mark both places
 * cA,D,H,S,F a camera goes round player 1 and his enemy: begins at A degrees from his back, D metres away, H above their middle, S degrees a second, angle F; c gives the usual one back
 * h without and again with everything that is written · VN how well the made up person fights, in hundredths · g player 1 cannot die, again g ends it
 * dN of what is recorded only every Nth picture is drawn: quick, to look for good places
 * yCS the nearest enemy comes before player 1 and does something of heart.h: C his character (HC_...), S 1 kneels, 2 runs, 3 drags himself, 4 plays dead, 0 is shocked; y100: he is only badly hurt
 * aN the arena with this number is loaded at once, whatever runs (tests of the memory)
 * xN player 1 begins the finisher N (finisher.h)
 * ~ a person swings from here on, again ~ stops · any other word is ignored */
#ifdef LL_WALK
#include "gfx.h"
#include "input.h"
#include "items.h"
#include "kin.h"
#include "finisher.h"
#include "place.h"
#include "photo.h"
#include "rules.h"
#include "heart.h"
#include "world.h"
#include "hud.h"
#include "sound.h"
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wiiuse/wpad.h>
static char list[4096] ATTRIBUTE_ALIGN(32); static const char *at = list; static int wait_ = 1, push, pusher, rest, held, shots; static bool swing, up; bool walkFast = true; int walkPlay = 0;
static bool rec, god; static int green, every = 1, recN; static float cam[5], camT; static bool camOn; static V3 camMid; extern float autoSkill;
bool walkGreen() { return green > 0; }
/* the camera of a film, once a step, also when nothing is drawn */
static V3 camEye, camAt;
static void camStep() {
	const Fighter *P = NULL; for (auto &f : fighters) if (f.player && f.pad == 0) P = &f; if (!camOn || !P) return;
	const Fighter *D = targetOf(*P); V3 m = P->pos; if (D && len(D->pos - P->pos) < 5) m = (P->pos + D->pos) * .5f; m.y = P->pos.y + 1.05f;
	static float yaw; if (camT == 0) { camMid = m; yaw = P->yaw; } camMid = camMid + (m - camMid) * .07f; const float a = (cam[0] + cam[3] * camT) * M_PI / 180; camT += 1 / 60.f;
	camAt = camMid + v3(0, cam[2] * .4f, 0); camEye = placeClamp(camMid + rot(rotY(yaw + a), v3(0, 0, 1)) * cam[1], .3f); camEye.y = camMid.y + cam[2];
}
bool walkCamera(V3 &eye, V3 &at, float &fov) { if (!camOn || camT <= 0) return false; eye = camEye; at = camAt; fov = cam[4]; return camOn && camT > 0; }
void walkInit() { ISFS_Initialize(); s32 fd = ISFS_Open("/shared2/walk.txt", ISFS_OPEN_READ), n = fd >= 0 ? ISFS_Read(fd, list, sizeof list - 1) : 0; list[n > 0 ? n : 0] = 0; if (fd >= 0) ISFS_Close(fd); SYS_Report("LL walk: %d letters\n", (int)n); autoKind = 0; }
/* true: this picture is held for the camera: nothing moves */
bool walkStep() {
	auto soon = [] { const char *q = at; while (*q == ' ') q++; return *q == 's' && wait_ <= 2; }; walkFast = !held && !soon() && !photoWanted(); picSkip = walkFast;
#ifdef LL_PROF
	walkFast = picSkip = false;      /* every picture is drawn, so that it can be timed */
#endif
	if (rec) walkFast = picSkip = every > 1 && recN++ % every && green <= 0;
	camStep(); if (green > 0) green--;
#ifdef LL_SNDLOG
	{ extern void heardStep(float); if (!held) heardStep(1 / 60.f); }
#endif
	if (god) for (auto &f : fighters) if (f.player && f.pad == 0 && f.state == ALIVE) { f.blood = fmaxf(f.blood, .6f); }
	if (held) { held--; return true; }
	for (int i = 0; i < 4; i++) { Pad &p = pads[i]; if (i < 2) { p.conn = p.mp = p.calibrated = true; if (p.q.w == 0) p.q = QID; } p.down = 0; }
	if (rest > 0 && --rest == 0) for (auto &p : pads) p.held = p.nbtn = 0;
	if (up) pads[0].held |= WPAD_BUTTON_UP; else if (!rest) pads[0].held &= ~WPAD_BUTTON_UP;
	if (push > 0) { push--; pads[pusher].thrust = .04f * (push > 6 ? 12 - push : push); }
	if (--wait_ > 0) return false;
	while (*at == ' ' || *at == '\n') at++;
	if (!*at) { wait_ = 9999; SYS_Report("LL walk over\n"); return false; }
	char w[40]; int n = 0; while (*at && *at != ' ' && *at != '\n') { if (n < 39) w[n++] = *at; at++; } w[n] = 0;
	const char *q = w; int who = 0; if (q[0] == '2' && q[1]) { who = 1; q++; }
	static const struct { char c; u32 b; } key[] = {{'A', WPAD_BUTTON_A}, {'B', WPAD_BUTTON_B}, {'1', WPAD_BUTTON_1}, {'2', WPAD_BUTTON_2}, {'+', WPAD_BUTTON_PLUS}, {'-', WPAD_BUTTON_MINUS}, {'U', WPAD_BUTTON_UP}, {'D', WPAD_BUTTON_DOWN}, {'L', WPAD_BUTTON_LEFT}, {'R', WPAD_BUTTON_RIGHT}, {'H', WPAD_BUTTON_HOME}};
	wait_ = 1;
	if (*q == 'w') wait_ = atoi(q + 1); else if (*q == 's') { SYS_Report("LL frozen %d\n", ++shots); held = 5; walkFast = picSkip = false; return true; }
	else if (*q == 'q') { float a[3] = {}; char *e = w; e = strchr(w, 'q') + 1; for (float &f : a) { f = strtof(e, &e) * M_PI / 180; if (*e) e++; } pads[who].q = rotY(a[0]) * rotX(a[1]) * rotZ(a[2]); pads[who].w = v3(0, 0, 0); }
	else if (*q == 'n') { char *e = strchr(w, 'n') + 1; pads[who].nunchuk = true; pads[who].nx = strtof(e, &e); if (*e) e++; pads[who].ny = strtof(e, &e); }
	else if (*q == 'v') { extern void aliveShow(int); aliveShow(atoi(q + 1)); }
	else if (*q == 'j') { push = 12; pusher = who; wait_ = 2; }
	else if (*q == 'W') { for (auto &f : fighters) if (f.player && f.state == ALIVE && f.pad == 0) giveWeapon(f, atoi(q + 1)); }
	else if (*q == 'k') { const int b = atoi(q + 1); Fighter *P = NULL; for (auto &f : fighters) if (f.player && f.state == ALIVE && f.pad == 0) P = &f; Fighter *D = P ? targetOf(*P) : NULL;
		if (D) { cutOff(*D, b, P->id, rightOf(*P)); int n = -1; for (int i = 0; i < MAXBODY; i++) if (bodies[i].used && bodies[i].owner == OWN_LOOSE && bodies[i].bone == b) n = i; const bool got = n >= 0 && itemTake(*P, PART + n); SYS_Report("LL part %d body %d taken %d\n", b, n, got); } }
	else if (*q == 'y') { const int k = atoi(q + 1); Fighter *P = NULL, *D = NULL; for (auto &f : fighters) if (f.player && f.state == ALIVE && f.pad == 0) P = &f; float b = 99; if (P) for (auto &f : fighters) if (f.state == ALIVE && heartSeed(f.id) && heartState(f.id) == 0 && flat(f.pos - P->pos) < b) { b = flat(f.pos - P->pos); D = &f; }
		if (D) { D->pos = placeClamp(P->pos + facing(*P) * 1.7f, .35f); D->yaw = P->yaw + M_PI; P->target = D->id; if (k < 100) heartTry(D->id, k / 10, k % 10 + 4); else D->blood = .3f; } SYS_Report("LL heart word %d: %d\n", k, D ? D->id : -1); }
	else if (*q == 't') { extern V3 storyTurnip(int); const V3 at = storyTurnip(atoi(q + 1)); V3 d = placeHeart - at; d.y = 0; if (len(d) > 12) d = v3(.1f, 0, 1); for (auto &f : fighters) if (f.player && f.pad == 0) { f.pos = placeClamp(at + norm(d) * 1.05f, .35f); d = at - f.pos; f.yaw = atan2f(-d.x, -d.z); } }
	else if (*q == 'Z') { if (q[1]) pads[who].down = pads[who].held = WPAD_BUTTON_B; pads[who].nbtn = 1; rest = 5; wait_ = 9; }
	else if (*q == 'i') { for (auto &f : fighters) if (f.player && f.pad == 0 && f.shieldAt >= 0) { const V3 at = itemPlace(f.shieldAt); f.pos = placeClamp(v3(at.x, 0, at.z) - facing(f) * .8f, .35f); } }
	else if (*q == 'x') { const int k = atoi(q + 1); Fighter *P = NULL; for (auto &f : fighters) if (f.player && f.state == ALIVE && f.pad == 0) P = &f; Fighter *D = P ? targetOf(*P) : NULL; if (D) { D->safe = 0; if (finishOffer(P->id, D->id, k)) finishNow(P->id); else SYS_Report("LL finisher %d not possible\n", k); } }
	else if (*q == '^') up ^= 1;
	else if (*q == '!') { rec ^= 1; green = 1;
#ifdef LL_RECBEEP   /* once, to see how sound and picture lie */
		play(S_CLANG, 1);
#endif
	 walkFast = picSkip = false; recN = 0; SYS_Report("LL rec %d %llu\n", rec, (unsigned long long)ticks_to_microsecs(gettime())); }
	else if (*q == 'c') { camOn = q[1]; camT = 0; char *e = strchr(w, 'c') + 1; for (float &f : cam) { f = strtof(e, &e); if (*e) e++; } }
	else if (*q == 'a') { extern bool arenaLoad(const char *); extern const char *arenaNext(int &); int i = 0; const char *n = NULL; for (int k = atoi(q + 1); k >= 0; k--) { n = arenaNext(i); if (!n) break; } char s[32]; if (n) { snprintf(s, sizeof s, "%s", n); arenaLoad(s); } }
	else if (*q == 'h') hudOff ^= 1;
	else if (*q == 'V') autoSkill = atoi(q + 1) * .01f;
	else if (*q == 'g') god ^= 1;
	else if (*q == 'd') every = atoi(q + 1);
	else if (*q == '=') walkPlay = atoi(q + 1);
	else if (*q == '~') { swing ^= 1; autoKind = swing ? 10 : 0; } else for (auto &k : key) if (*q == k.c) { pads[who].down = pads[who].held = k.b; const bool l = q[1] == '_'; rest = l ? 45 : 4; wait_ = l ? 50 : 9; }
	return false;
}
#endif

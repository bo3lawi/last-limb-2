/* Test: a fight in every arena in every view, one after the other (tools/rig/tour.sh, tools/sim/eyes.sh). -DLL_TOUR=<views>: 1 over the shoulder, 2 through the eyes,
 * 4 two halves, 16 a duel, 8 stops for pictures. -DLL_TOUR_FROM=n -DLL_TOUR_N=n: only these arenas. -DLL_TOUR_GROUP="\"name\"" -DLL_TOUR_WAVE=n: who comes.
 * All the time it looks whether the cameras see what they should and counts what is wrong: in a wall, somebody before the lens, the player or his enemy hidden or outside of the picture, a jump. */
#ifdef LL_TOUR
#include "tour.h"
#include "arena.h"
#include "bosses.h"
#include "camera.h"
#include "encounter.h"
#include "fx.h"
#include "intro.h"
#include "mind.h"
#include "replay.h"
#include "rules.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
#ifndef LL_TOUR_FROM
#define LL_TOUR_FROM 0
#endif
#ifndef LL_TOUR_N
#define LL_TOUR_N 99
#endif
#ifndef LL_TOUR_WAVE
#define LL_TOUR_WAVE 6
#endif
#ifndef LL_TOUR_SHOTS   /* which pictures, one bit each: look1 look2 fight1 fight2 shot replay won */
#define LL_TOUR_SHOTS 127
#endif
static bool wanted(int bits);                    /* some of these are still to be taken */
extern int autoKind; extern float autoSkill; bool fxWall(V3 a, V3 b, V3 &at, V3 &n);
#define TURN(k) ((k) == 3 ? 16 : 1 << (k))      /* the bit of each view */
static char names[16][24]; static int nArena, at_, kind, frame, held; static float clock_, done_; static bool weak, over_, finished;
enum { SEEN, CLIP, LENS, HIDDEN, OUT, FOE_HIDDEN, FOE_OUT, JUMP, COVERED, WHATS }; static const char *const what[WHATS] = {"pictures", "in a wall", "lens", "hidden", "outside", "foe hidden", "foe outside", "jump", "covered"};
enum { K_THIRD, K_EYES, K_HALF, K_SHOT, K_LOOK, K_REPLAY, K_WON, K_DEAD, KINDS }; static const char *const kinds[KINDS] = {"third", "eyes", "half", "shot", "look", "replay", "won", "dead"};
static int sum[KINDS][WHATS], told[KINDS][WHATS]; static V3 last[3]; static int lastKind[3] = {-1, -1, -1}, lastFrame[3];
static void clashReport();
static void report() {
	clashReport();
	for (int k = 0; k < KINDS; k++) if (sum[k][0]) { char s[200]; int n = snprintf(s, sizeof s, "LL eyes %-9s %-6s %6d", names[at_], kinds[k], sum[k][0]); for (int i = 1; i < WHATS; i++) n += snprintf(s + n, sizeof s - n, " | %s %.1f", what[i], sum[k][i] * 100.f / sum[k][0]); SYS_Report("%s\n", s); }
	memset(sum, 0, sizeof sum); memset(told, 0, sizeof told);
}
static void bad(int k, int w, V3 a, V3 b) { sum[k][w]++; if (told[k][w]++ % 90 == 0 && told[k][w] < 300) SYS_Report("LL look %s %s %s: eye %.2f %.2f %.2f to %.2f %.2f %.2f frame %d\n", names[at_], kinds[k], what[w], camPos.x, camPos.y, camPos.z, a.x, a.y, a.z, frame), (void)b; }
static bool inside(V3 p, float rim) { V3 d = p - camPos, F = cross(camUp, camRight); float z = dot(d, F); return z > .1f && fabsf(dot(d, camRight)) / z < rim * tourW && fabsf(dot(d, camUp)) / z < rim * tourH; }
float tourW = 1, tourH = 1;
static bool wall(V3 a, V3 b) { V3 at, n; return fxWall(a, b, at, n); }
static V3 chest(const Fighter &f) { int b = f.c.body[CHEST]; return b >= 0 && bodies[b].used ? bodies[b].pos : f.pos + v3(0, 1.2f, 0); }
void tourSee(int slot, bool scene_) {
	const Fighter &v = fighters[slot], *T = targetOf(v); const bool won = game.state == R_WON; int k = scene_ ? replaying() ? K_REPLAY : K_LOOK : v.state != ALIVE ? K_DEAD : cameraShot(slot) ? K_SHOT : won && game.t > 1.5f ? K_WON : cameraInside(slot) ? K_EYES : game.split ? K_HALF : K_THIRD;
	const int c = scene_ ? 2 : slot; const V3 F = cross(camUp, camRight), z = v3(0, 0, 0); sum[k][SEEN]++;
	for (int i = 0; i < 9; i++) { V3 d = F + camRight * ((i % 3 - 1) * tourW) + camUp * ((i / 3 - 1) * tourH); if (wall(camPos - F * .05f, camPos + d * .09f)) { bad(k, CLIP, camPos + d * .09f, z); break; } }
	for (auto &f : fighters) if (f.state != DOWN && !(k == K_EYES && f.id == slot)) { bool on = false; for (int b : {PELVIS, CHEST, HEAD}) if (int q = f.c.body[b]; q >= 0 && bodies[q].used) { V3 d = bodies[q].pos - camPos; on |= len(d) < .42f * f.c.size && dot(d, F) > -.1f; } if (on) { bad(k, LENS, chest(f), z); break; } }
	if (lastKind[c] == k && lastFrame[c] == frame - 1 && len(camPos - last[c]) > (k == K_LOOK ? 99 : .45f) && k != K_EYES) bad(k, JUMP, last[c], z);
	last[c] = camPos; lastKind[c] = k; lastFrame[c] = frame;
	if (k == K_LOOK) { if (boss.id >= 0 && boss.slot[0] >= 0 && fighters[boss.slot[0]].state == ALIVE && clock_ > .5f) { const V3 q = chest(fighters[boss.slot[0]]); if (wall(camPos, q)) bad(k, HIDDEN, q, z); if (!inside(q, .95f)) bad(k, OUT, q, z); } return; }
	const V3 m = chest(v);
	if (k != K_EYES && v.state != DOWN && !(k == K_REPLAY && len(m - camPos) > 4.6f)) { if (wall(camPos, m)) bad(k, HIDDEN, m, z); if (!inside(m, .97f)) bad(k, OUT, m, z); }
	if (k == K_THIRD || k == K_HALF) for (auto &f : fighters) if (f.id != slot && f.state == ALIVE) { V3 q = chest(f) - camPos, d = m - camPos; const float l = len(d), z_ = dot(q, d) / l; if (z_ > .2f && z_ < l - .45f && len(q - d * (z_ / l)) < .27f * f.c.size) { bad(k, COVERED, chest(f), z); break; } }
	if (k <= K_HALF && T && T->state == ALIVE && len(T->pos - v.pos) < 4 && v.locked) { V3 t = chest(*T); if (wall(camPos, t) && !wall(v.pos + v3(0, 1.6f, 0), t)) bad(k, FOE_HIDDEN, t, z); if (!inside(t, .95f)) bad(k, FOE_OUT, t, z); }
}

#ifdef LL_TOUR_SOUND   /* what is heard goes to files, one for each arena and bus (only on a PC) */
#include <stdio.h>
enum { BLOCK = 240 }; void soundRender(s16 *o, bool rightFirst); extern s32 busL[6][BLOCK], busR[6][BLOCK]; extern float soundGain; struct IdLevel { int n; float sum, top; }; extern IdLevel idLevel[]; const char *soundName(int i);
static void record() {
	static FILE *f[6]; static int of = -1; static float due; static long blocks, held1, held3, held6; static float least = 1; static const char *const bus[5] = {"effects", "voices", "air", "say", "signs"};
	if (of != at_) {
		if (of >= 0) SYS_Report("LL limiter %-9s: over 1 dB %.1f %%, over 3 dB %.1f %%, over 6 dB %.1f %%, most %.1f dB\n", names[of], held1 * 100.f / blocks, held3 * 100.f / blocks, held6 * 100.f / blocks, 20 * log10f(least)); blocks = held1 = held3 = held6 = 0; least = 1;
		for (int i = 0; i < 6; i++) { if (f[i]) fclose(f[i]); char n[80]; snprintf(n, sizeof n, "/tmp/show/snd/%s_%s.raw", names[at_], i < 5 ? bus[i] : "all"); f[i] = fopen(n, of > at_ ? "ab" : "wb"); } of = at_;
	}
	for (due += 800; due >= BLOCK; due -= BLOCK) {
		s16 o[BLOCK * 2]; soundRender(o, false); if (f[5]) fwrite(o, 2, BLOCK * 2, f[5]); blocks++; held1 += soundGain < .891f; held3 += soundGain < .708f; held6 += soundGain < .5f; least = fminf(least, soundGain);
		for (int b = 0; b < 5; b++) { for (int i = 0; i < BLOCK; i++) { o[i * 2] = (s16)clampf(busL[b][i] / 128.f, -32767, 32767); o[i * 2 + 1] = (s16)clampf(busR[b][i] / 128.f, -32767, 32767); } if (f[b]) fwrite(o, 2, BLOCK * 2, f[b]); }      /* 6 dB lower */
	}
}
static void levels() { for (int i = 0; i < S_COUNT + 2; i++) if (idLevel[i].n) SYS_Report("LL level %-14s %5d times, usual %.1f dB, top %.1f dB\n", soundName(i), idLevel[i].n, 20 * log10f(idLevel[i].sum / idLevel[i].n + 1e-5f), 20 * log10f(idLevel[i].top + 1e-5f)); }
#endif
/* every line of writing: is it inside, does it lie on another one? For the log, most frequent first (tools/sim/eyes.sh prints them) */
struct Seen { char s[24]; float x0, y0, x1, y1; }; static Seen seen[64]; static int seenN; static struct { char a[24], b[24]; int n; int kind; float x, y; } clashes[200]; static int clashN;
static void clash_(const char *a, const char *b, int k, float x, float y) {
	for (int i = 0; i < clashN; i++) if (clashes[i].kind == k && !strncmp(clashes[i].a, a, 9) && !strncmp(clashes[i].b, b, 9)) { clashes[i].n++; return; }
	if (clashN < 200) { snprintf(clashes[clashN].a, 24, "%s", a); snprintf(clashes[clashN].b, 24, "%s", b); clashes[clashN].n = 1; clashes[clashN].x = x; clashes[clashN].y = y; clashes[clashN++].kind = k; }
}
void tourTextNew() { seenN = 0; }
void tourText(const char *s, float x0, float y0, float x1, float y1, int alpha) {
	if (alpha < 100 || !s[0]) return; const float L = 320 - halfW + 6, R = 320 + halfW - 6; if (x0 < L || x1 > R || y0 < 8 || y1 > 472) clash_(s, "OUTSIDE", kind, x0 < L ? x0 : x1, y0);
	for (int i = 0; i < seenN; i++) { const Seen &q = seen[i]; const float w = fminf(x1, q.x1) - fmaxf(x0, q.x0), h = fminf(y1, q.y1) - fmaxf(y0, q.y0); if (w > 5 && h > 3 && strncmp(q.s, s, 23)) clash_(q.s, s, kind, x0, y0); }
	if (seenN < 64) { snprintf(seen[seenN].s, 24, "%s", s); seen[seenN].x0 = x0; seen[seenN].y0 = y0; seen[seenN].x1 = x1; seen[seenN++].y1 = y1; }
}
static void clashReport() { for (int i = 0; i < clashN; i++) SYS_Report("LL text view %d %5d times: \"%s\" on \"%s\" at %.0f %.0f\n", clashes[i].kind, clashes[i].n, clashes[i].b, clashes[i].a, clashes[i].x, clashes[i].y); clashN = 0; }
static void begin(int, int) {
	modeArena(names[at_]); frame = held = 0; clock_ = done_ = 0; weak = over_ = false; autoKind = 10; autoSkill = .75f; tourNote(-1);
	game.side[1].first = kind == 1; game.side[0].first = false; for (auto &s : game.side) s.mods.health = 3; if (kind == 3) { fightVersus(0, 1); SYS_Report("LL tour %s, duel\n", names[at_]); return; } if ((LL_TOUR & 8) && !(LL_TOUR_SHOTS & 3)) introNone(); openFight(0, kind == 2 ? 1 : -1);
#ifdef LL_TOUR_BOSS
	bossStart((LL_TOUR_BOSS + at_) % BOSSES, .4f, kind == 2 ? 2 : 1);
#elif defined LL_TOUR_GROUP
	encounterGroup(LL_TOUR_GROUP, kind == 2 ? 2 : 1, .7f);
#else
	encounterWave(LL_TOUR_WAVE, THEME_MIXED, kind == 2 ? 2 : 1, .7f);
#endif
	SYS_Report("LL tour %s, view %d\n", names[at_], kind);
#ifdef LL_TOUR_MAP   /* how near the seen walls are at some heights: m next to one, . free */
	for (float y : {1.4f, 2.0f, 2.6f, 3.1f}) for (float z = -9; z <= 9; z += 1) { char r[64]; int n = 0; for (float x = -9; x <= 9; x += .5f) { float d = 9; for (int i = 0; i < 8; i++) { V3 a = v3(x, y, z), q, m; if (fxWall(a, a + rot(rotY(i * .785f), v3(0, 0, -2)), q, m)) d = fminf(d, len(q - a)); } r[n++] = d < .2f ? '#' : d < .5f ? 'm' : d < 1 ? ':' : '.'; } r[n] = 0; SYS_Report("LL map %.1f %5.1f %s\n", y, z, r); }
#endif
}
static void next() {
	do kind++; while (kind < 4 && !(LL_TOUR & TURN(kind))); if (kind < 4) { begin(0, 0); return; }
	report(); kind = -1; do kind++; while (kind < 4 && !(LL_TOUR & TURN(kind))); if (++at_ >= nArena || at_ >= LL_TOUR_FROM + LL_TOUR_N) { at_ = LL_TOUR_FROM; if (LL_TOUR & 8) { SYS_Report("LL shows done\n"); finished = true; for (;;) VIDEO_WaitVSync(); } }
	begin(0, 0);
}
static bool step(float dt, const Nav &) {
#ifdef LL_TOUR_SOUND
	record(); static int t_; if (++t_ % 5000 == 0) levels();
#endif
	if (!showing()) clock_ += dt;
	if (kind == 3) { if (clock_ > ((LL_TOUR & 8) ? 25 : 60) || ((LL_TOUR & 8) && !wanted(127))) next(); return true; }
#ifdef LL_TOUR_BOSS
	bossStep(dt);
#endif
	if (game.state == R_FIGHT) {
		for (int s = 0; s < 2; s++) if (fighters[s].player && fighters[s].state == ALIVE && fighters[s].blood < .3f) heal(fighters[s], .5f);
		if ((LL_TOUR & 8) && clock_ < 15 && clock_ > 5 && !wanted(12)) clock_ = 15;
		if (clock_ > 15) for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { f.blood = fminf(f.blood, .06f); for (auto &a : f.armor) a = 0; }
		if (clock_ > 15) arenaDrop();
		if (clock_ > 50) for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) kill(f, 0, 1, K_BY_BLOOD);
		if (clock_ > 4 && arenaClear()) fightEnd(R_WON);
	} else if ((done_ += dt) > 9 || ((LL_TOUR & 8) && !wanted(32 + 64) && (!wanted(16) || done_ > 1.5f))) next();
	if ((LL_TOUR & 8) && !wanted(127)) next();
	return true;
}
const Mode tour = {"Tour", begin, step, NULL, NULL, NULL, NULL, true};
void tourStart() { int i = 0; while (const char *a = arenaNext(i)) if (nArena < 16) snprintf(names[nArena++], sizeof names[0], "%s", a); at_ = LL_TOUR_FROM; kind = 0; while (!(LL_TOUR & TURN(kind))) kind++; }

/* ------------------------------------------------------------------ pictures: each of these moments once in every fight */
enum { N_LOOK1, N_LOOK2, N_FIGHT1, N_FIGHT2, N_SHOT, N_REPLAY, N_WON, NOTES }; static const char *const note[NOTES] = {"look1", "look2", "fight1", "fight2", "shot", "replay", "won"};
static int noted, ready; static bool wanted(int bits) { return bits & LL_TOUR_SHOTS & ~noted; }
void tourNote(int) { noted = 0; ready = 0; }
bool tourHold() {
	if (!(LL_TOUR & 8)) { frame++; return false; }
	if (held > 0) { held++; if (held == 5) SYS_Report("LL shot %s_%d_%s\n", names[at_], kind, note[ready]); if (held < 14) return true; held = 0; noted |= 1 << ready; ready = 0; return false; }
	frame++; static int run; int want = -1, near_ = 0; static int runs[NOTES]; (void)run;
	for (auto &f : fighters) near_ += f.state == ALIVE && hostile(f, me) && len(f.pos - me.pos) < 3.6f;
	const bool look = showing() && !replaying(), is[NOTES] = {look && !(noted & 1 << N_LOOK1), look, !look && clock_ > 5 && near_ >= 2, clock_ > (wanted(1 << N_FIGHT1) ? 11 : 6) && near_ >= 2, cameraShot(1), replaying(), game.state == R_WON && !replaying() && game.t > 2.2f};
	static const int wait[NOTES] = {70, 100, 40, 40, 24, 75, 60}; bool soon = false;
	for (int i = 0; i < NOTES; i++) if (!wanted(1 << i) || !is[i]) runs[i] = 0; else { runs[i]++; soon |= runs[i] >= wait[i] - 4; if (runs[i] >= wait[i] && want < 0) want = i; }
	picSkip = !soon; if (want >= 0) { ready = want; held = 1; runs[want] = 0; return true; } return false;
}
#else
int tourNone;
#endif

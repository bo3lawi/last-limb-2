/* People who are afraid: heart.sh [fights]. First every behaviour once by hand, then fights of every kind with a stand-in: how often each thing happens in 100 fights,
 * how many give up, how long that takes, and the same fights without it. */
#include "../../source/rules.h"
#include "../../source/mind.h"
#include "../../source/heart.h"
#include "../../source/encounter.h"
#include "../../source/input.h"
#include "nopics.h"
#include <functional>
static const float DT = 1 / 60.f; static int bad; static u32 ev; static int count[E_USER + 1]; static Event last_[E_USER + 1];
static void ok(const char *s, bool yes) { printf("%s %s\n", yes ? "  ok  " : "FAILED", s); bad += !yes; }
static void step(float t, std::function<void()> f = NULL) { for (float x = 0; x < t; x += DT) { if (f) f(); fightStep(DT); while (const Event *e = eventNext(ev)) { count[e->type]++; last_[e->type] = *e; } } }
static void begin(const char *place = "yard") { modeArena(place); Kit k = {}; k.weapon = W_SWORD; k.build = 1; k.helmet = true; game.side[1].kit = game.side[0].kit = k; for (auto &s : game.side) s.mods = Mods(); openFight(0); heartBegin(); ev = eventN; memset(count, 0, sizeof count); }
static Foe calm_; static int man(float ahead, int kind = FOE_SWORDSMAN, float side = 0) { calm_ = foes[kind]; Spawn s; s.type = &calm_; s.placed = true; s.at = me.pos + facing(me) * ahead + rightOf(me) * side; s.yaw = me.yaw + M_PI; return spawn(s); }
static void hold(float pitch) { pads[0].q = rotX(pitch); pads[0].w = v3(0, 0, 0); }      /* a hand that holds still */
static void byHand() {
	autoKind = 0; const float DOWN_ = -1.0f; pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = pads[0].nunchuk = true; hold(DOWN_);
	begin(); int a = man(2); step(.5f); heartTry(a, HC_BROKEN, HE_KNEEL); ok("he kneels with empty hands", heartKneels(a) && fighters[a].weapon == W_FIST && count[E_YIELD] == 0 && !arenaClear()); step(.1f); ok("and says so", count[E_YIELD] == 1 && count[E_SHOUT] >= 1);
	float t = 0; while (!count[E_SPARE] && t < 12) { step(DT, [&] { hold(DOWN_); }); t += DT; } printf("       lowered sword: %.1f s\n", t); ok("a lowered sword spares him, and the wave is over", count[E_SPARE] == 1 && last_[E_SPARE].n == 1 && last_[E_SPARE].who == 1 && t < 4 && arenaClear() && heartSpared(a));
	t = 0; while (fighters[a].state == ALIVE && t < 25) { step(DT); t += DT; } printf("       gone after %.1f s\n", t); ok("he leaves through the gate, nobody is dead", fighters[a].state == DOWN && t < 21 && !count[E_KILL]);
	begin(); a = man(2); step(.5f); heartTry(a, HC_BROKEN, HE_KNEEL); t = 0; while (!count[E_SPARE] && t < 12) { step(DT, [&] { hold(.6f); }); t += DT; } printf("       nothing at all: %.1f s\n", t); ok("doing nothing spares him too", count[E_SPARE] == 1 && t < 6);
	/* the sword sinks right in front of him, at different speeds and distances: he must live. A real blow kills him */
	{ int hurt_ = 0, tries = 0; for (float d : {1.0f, 1.2f, 1.45f}) for (float sec : {.30f, .45f, .8f}) for (float side : {-.3f, 0.f, .3f}) { hold(.6f); begin(); a = man(d); step(.5f, [&] { fighters[a].safe = .1f; minds[a].cool = 9; }); heartTry(a, HC_BROKEN, HE_KNEEL); step(1.1f); fighters[a].safe = 0; float x = 0; const float b0 = fighters[a].blood; step(sec, [&] { x += DT / sec; const Q was = pads[0].q; pads[0].q = rotY(side * x) * rotX(.6f - 1.6f * fminf(1, x)); pads[0].w = rot(conj(pads[0].q), qlog(pads[0].q * conj(was)) * (1 / DT)); }); pads[0].w = v3(0, 0, 0); step(.4f); tries++; hurt_ += fighters[a].state != ALIVE || fighters[a].blood < b0 - .001f || count[E_LIMB]; } printf("       %d of %d hurt by a sword that is only lowered\n", hurt_, tries); ok("lowering the sword before him does not cut him", hurt_ == 0);
	  int dead = 0; for (int i = 0; i < 10; i++) { hold(.2f); begin(); a = man(1.2f); step(.5f, [&] { fighters[a].safe = .1f; minds[a].cool = 9; }); heartTry(a, HC_BROKEN, HE_KNEEL); step(1.1f); fighters[a].blood = .25f; for (int side : {1, -1}) for (int part = 0; part < 2; part++) { const Q p = pads[0].q, q = (part ? rotY(-1.3f * side) : rotY(1.6f * side)) * rotX(-.25f) * rotZ(1.57f * side); float x = 0; const float sec = part ? .22f : .3f; step(sec, [&] { x += DT / sec; const Q was = pads[0].q; pads[0].q = nlerp(p, q, fminf(1, x)); pads[0].w = rot(conj(pads[0].q), qlog(pads[0].q * conj(was)) * (1 / DT)); }); } dead += fighters[a].state != ALIVE; } printf("       %d of 10 dead after two real swings\n", dead); ok("a real blow does", dead >= 7); hold(DOWN_); }
	begin(); a = man(1.6f); step(.5f); heartTry(a, HC_SLY, HE_KNEEL); step(4, [&] { hold(DOWN_); }); ok("the liar does nothing while he is watched", !count[E_TELL]); step(6, [&] { hold(DOWN_); }); ok("and goes", count[E_SPARE] == 1);
	begin(); a = man(1.9f); step(.5f); heartTry(a, HC_SLY, HE_KNEEL); me.locked = false; me.target = -1; t = 0; while (!count[E_TELL] && t < 8) { step(DT, [&] { hold(DOWN_); me.locked = false; me.yaw = atan2f(fighters[a].pos.x - me.pos.x, fighters[a].pos.z - me.pos.z); }); t += DT; } printf("       stabs after %.1f s, warning %.2f s\n", t, last_[E_TELL].power); ok("turn away and he stabs, with a warning", count[E_TELL] == 1 && t > 1.6f && last_[E_TELL].power >= .4f && !heartKneels(a));
	begin(); a = man(2); int b = man(3, FOE_SWORDSMAN, 2), c = man(3, FOE_SWORDSMAN, -2); step(.5f); heartTry(a, HC_BROKEN, HE_KNEEL); step(1.2f); kill(fighters[a], .2f, 1, K_BY_HEAD); step(.3f); ok("killing him is a shame", heartShame(a)); { int moved = 0; for (int i = 0; i < 40; i++) { begin(); a = man(2); b = man(3, FOE_SWORDSMAN, 2); c = man(3, FOE_SWORDSMAN, -2); step(.4f); heartTry(a, HC_BROKEN, HE_KNEEL); step(1); kill(fighters[a], .2f, 1, K_BY_HEAD); step(.1f); for (int o : {b, c}) moved += heartState(o) == HE_NUMB || heartState(o) == HE_RAGE; } printf("       %d of 80 others are shocked or furious\n", moved); ok("the others feel it", moved > 24); }
	begin(); a = man(3); step(.5f); heartTry(a, HC_COWARD, HE_RUN); t = 0; while (fighters[a].state == ALIVE && t < 12) { step(DT); t += DT; } printf("       out of the gate after %.1f s\n", t); ok("a runner is gone", count[E_SPARE] == 1 && last_[E_SPARE].n == 0 && arenaClear() && t < 7);
	begin(); a = man(2); b = man(3, FOE_SWORDSMAN, 2); step(.5f); heartTry(a, HC_SLY, HE_DEAD); step(.8f, [&] { fighters[b].safe = 1; minds[b].cool = 9; }); ok("he plays dead", heartHides(a) && fighters[a].fallen > 0 && fighters[a].state == ALIVE); t = 0; while (!count[E_SPARE] && t < 12) { step(DT, [&] { minds[b].cool = 9; }); t += DT; } printf("       up and away after %.1f s\n", t); ok("and is out of it within ten seconds", count[E_SPARE] == 1 && t < 10);
	begin(); a = man(2); step(.4f); fighters[a].mods.health = 9; cutOff(fighters[a], THIGH_L, 1, v3(1, 0, 0)); cutOff(fighters[a], THIGH_R, 1, v3(1, 0, 0)); if (fighters[a].state == ALIVE) { fighters[a].blood = .3f; heartTry(a, HC_BROKEN, HE_KNEEL); t = 0; while (!count[E_SPARE] && t < 12) { step(DT); t += DT; } ok("without legs he drags himself away and does not bleed to death", count[E_SPARE] == 1 && !count[E_KILL] && t < 8); } else ok("without legs: died of it", false);
	for (int k : {FOE_SKELETON, FOE_BRUTE, FOE_GHOUL}) { begin(); a = man(2, k); ok("not the dead and not the giants", heartSeed(a) == 0); }
	modeArena("yard"); openFight(0); a = man(2); ok("nobody where no mode asks for it", heartSeed(a) == 0);
	/* the book */
	{ int again = 0, same = 0, tries = 0; for (int i = 0; i < 60; i++) { memset(heartBook, 0, 16); begin(); step(.2f); a = man(2, FOE_PEASANT); step(.3f); heartTry(a, HC_BROKEN, HE_KNEEL); step(6, [&] { hold(DOWN_); }); u8 was[4]; memcpy(was, heartBook, 4); if (!was[0]) continue; tries++; step(26); a = man(3, FOE_PEASANT); if (heartState(a) == HE_HELLO) { again++; step(6, [&] { hold(DOWN_); }); same += heartSpared(a) || fighters[a].state == DOWN; } } printf("       %d of %d come back, %d of them do no harm\n", again, tries, same); ok("whom you let go you may meet again", tries > 50 && again > 8 && same == again); }
	for (auto &x : fighters) if (x.pos.x != x.pos.x) ok("no NaN", false);
}
struct Sum { int fights, won, stuck; float time; HeartCount c; int kills; };
static Sum fights(int theme, int n, bool heart, int wave) {
	static const char *const place[] = {"yard", "forest", "crypt", "snow", "pit", "throne", "colosseum"}; Sum s = {}; heartCount = {}; autoKind = 10;
	for (int i = 0; i < n; i++) {
		srand(100 + i); begin(place[theme]); if (!heart) heartEnd(); directorLevel(1); encounterWave(wave + i % 3, theme); float t = 0; for (; t < 240 && game.state == R_FIGHT && !(t > 3 && arenaClear()); t += DT) step(DT);
		s.fights++; s.time += t; s.won += game.state == R_FIGHT && t < 240; s.kills += count[E_KILL]; if (t >= 240) { s.stuck++; for (auto &f : fighters) if (f.state == ALIVE) printf("  STUCK %s heart %d t%d fallen %.1f at %.1f %.1f\n", f.name, heartState(f.id), f.team, f.fallen, f.pos.x, f.pos.z); }
	}
	s.c = heartCount; return s;
}
int main(int n, char **v) {
	simTalk = getenv("TOLD"); srand(4); if (getenv("SKILL")) autoSkill = atof(getenv("SKILL")); else autoSkill = .6f; byHand(); const int runs = n > 1 ? atoi(v[1]) : 60, wave = getenv("WAVE") ? atoi(getenv("WAVE")) : 5; if (getenv("MERCY")) autoMercy = atof(getenv("MERCY"));
	static const char *const name[] = {"village", "bandits", "dead", "army", "arena", "court", "mixed"}; printf("\n%d fights each, in 100 fights; `out`: of all people of ours, who left alive\n         won  before  time before | people shaken kneel(sly stab purse) run play(caught) drag help stand rage numb | spared killed out  mean longest\n", runs);
	for (int k = 0; k < 7; k++) { if (getenv("THEME") && atoi(getenv("THEME")) != k) continue; const Sum o = fights(k, runs, false, wave), s = fights(k, runs, true, wave); const float q = 100.f / runs; const HeartCount &c = s.c; const int gone = c.spared + c.gone;
		printf("%-8s %3.0f%%  %3.0f%%  %4.0fs %4.0fs | %5.0f %5.0f %5.0f(%3.0f %3.0f %3.0f) %4.0f %4.0f(%3.0f) %4.0f %4.0f %4.0f %4.0f %4.0f | %4.0f %4.0f  %3.0f%%  %4.1fs %4.1fs\n", name[k], s.won * q, o.won * q, s.time / runs, o.time / runs, c.born * q, c.shaken * q, c.kneel * q, c.sly * q, c.stab * q, c.purse * q, c.run * q, c.play * q, c.caught * q, c.drag * q, c.help * q, c.stand * q, c.rage * q, c.numb * q, c.spared * q, c.killed * q, 100.f * gone / fmaxf(1, c.born), c.out / fmaxf(1, gone + c.killed), c.longest);
		if (c.longest > 16) { /* up to 9 s of it he only crawls */ printf("FAILED somebody took too long\n"); bad++; } if (s.stuck > o.stuck) { printf("FAILED fights that do not end\n"); bad++; } }
	printf("%d failed\n", bad); return bad != 0;
}

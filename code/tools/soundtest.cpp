/* The mixer on a PC: checks with numbers what nobody can listen to, and writes a minute of a made-up fight to a WAV file.
 *   mkdir -p /tmp/stub && printf '#pragma once\n#include <stdint.h>\ntypedef uint8_t u8; typedef int8_t s8; typedef int16_t s16; typedef uint16_t u16; typedef int32_t s32; typedef uint32_t u32; typedef uint64_t u64;\n' > /tmp/stub/gctypes.h
 *   g++ -O2 -g -std=gnu++20 -DLL_SOUNDTEST -fsanitize=address,undefined -I/tmp/stub -Isource tools/soundtest.cpp source/sound.cpp -o /tmp/soundtest && /tmp/soundtest [demo.wav]
 * Run from the root of the repository (the files are read from assets/out). */
#include "sound.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <map>
#include <string>
#include <vector>
#include <filesystem>
void soundRender(s16 *o, bool rightFirst);

static std::map<std::string, std::vector<u8>> pack;
static std::vector<u8> *file(const char *name) {
	auto it = pack.find(name);
	if (it == pack.end()) {
		std::string path = std::string("assets/out/") + name; std::vector<u8> d;
		if (FILE *f = fopen(path.c_str(), "rb")) { u8 b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f); }
		it = pack.emplace(name, d).first;
	}
	return it->second.empty() ? NULL : &it->second;
}
bool assetHas(const char *name) { return file(name) != NULL; }
const u8 *assetData(const char *name, u32 &size) { auto *f = file(name); size = f ? f->size() : 0; return f ? f->data() : NULL; }

/* ---------------------------------------------------------------- rendering */
static std::vector<s16> tape; static int failed;
static void check(bool ok, const char *what) { if (!ok) { failed++; printf("FAILED: %s\n", what); } }
struct Level { float peak, rms; int full; };
static Level run(float secs, void (*each)(float t) = NULL) {
	Level l = {}; double sum = 0; int blocks = (int)(secs * 200 + .5f); s16 b[480];
	for (int i = 0; i < blocks; i++) {
		if (each) each(i * .005f);
		soundRender(b, false); tape.insert(tape.end(), b, b + 480);
		for (int k = 0; k < 480; k++) { float v = fabsf(b[k] / 32767.f); if (v > l.peak) l.peak = v; sum += v * v; l.full += v > .999f; }
	}
	l.rms = sqrt(sum / (blocks * 480.0 + 1)); return l;
}
static float dB(float v) { return 20 * log10f(v + 1e-9f); }
static void quiet() { soundStop(); ambience(""); run(4); tape.clear(); }
static void wav(const char *path) {
	FILE *f = fopen(path, "wb"); if (!f) { printf("cannot write %s\n", path); return; }
	u32 n = tape.size() * 2, h[11] = {0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, n};
	fwrite(h, 4, 11, f); fwrite(tape.data(), 2, tape.size(), f); fclose(f);
}

static const V3 EYE = {0, 1.7f, 4}, RIGHT = {1, 0, 0};
/* ---------------------------------------------------------------- a minute of the game */
struct Cue { float t; void (*f)(); };
static const V3 A = {-.8f, 1, 0}, B = {.9f, 1, -.5f}, FAR = {-9, 1, -8}, SIDE = {7, 1, -2};
#define C(t, ...) {t, [] { __VA_ARGS__; }}
static const Cue demo[] = {
	C(0.0f, ambience("crowd_big"); crowdLevel(.15f)), C(.3f, play(S_HORN)), C(1.6f, announce(SAY_WELCOME, 2)), C(3.6f, playAt(S_GATE, FAR)),
	C(5.8f, announce(SAY_HEADSMAN, 2, SAY_ENTERS); crowdLevel(.4f)), C(6.6f, playAt(S_CHEER, B)), C(8.6f, voice(.85f, V_TAUNT, B, 1)), C(9.6f, announce(SAY_FIGHT, 3); play(S_DRUM)),
	C(10.2f, playAt(S_STEP, A)), C(10.55f, playAt(S_STEP, B)), C(10.9f, playAt(S_STEP, A)), C(11.1f, playAt(S_WHOOSH, A); voice(1.05f, V_EFFORT, A, 0)), C(11.3f, playAt(S_CLANG, B)),
	C(12.0f, playAt(S_WHOOSH, B); voice(.85f, V_EFFORT, B, 1)), C(12.18f, playAt(S_BLOCK, A)), C(12.3f, playAt(S_SCRAPE, A)), C(13.1f, playAt(S_WHOOSH_FAST, A)), C(13.25f, playAt(S_MAIL, B); voice(.85f, V_HIT, B, 1)),
	C(14.0f, playAt(S_WHOOSH_BIG, B); voice(.85f, V_EFFORT_BIG, B, 1)), C(14.3f, playAt(S_PARRY, A); play(S_SLOW_IN); soundSlow(.35f)), C(15.6f, soundSlow(1); play(S_SLOW_OUT); announce(SAY_PERFECT_PARRY, 1)),
	C(16.2f, playAt(S_CHEER, B); crowdLevel(.65f)), C(17.0f, playAt(S_KICK, B); voice(.85f, V_HIT, B, 1)), C(17.4f, playAt(S_FALL, B)), C(18.2f, voice(1.05f, V_LAUGH, A, 0)),
	C(19.2f, playAt(S_DASH, B)), C(19.8f, playAt(S_WHOOSH, A); voice(1.05f, V_EFFORT, A, 0)), C(20.0f, playAt(S_PLATE, B)), C(20.6f, playAt(S_ARMOR_OFF, B); playAt(S_GASP, B)),
	C(21.6f, playAt(S_WHOOSH, A)), C(21.78f, playAt(S_SLICE, B); playAt(S_SPRAY, B); voice(.85f, V_HIT, B, 1)), C(22.8f, playAt(S_WHOOSH_BIG, A); voice(1.05f, V_EFFORT_BIG, A, 0)),
	C(23.05f, playAt(S_SEVER, B); playAt(S_SPRAY, B); voice(.85f, V_SCREAM, B, 1); soundSlow(.45f)), C(23.9f, playAt(S_DROP, B); playAt(S_DRIP, B)), C(24.6f, soundSlow(1); announce(SAY_DISARMED, 2); playAt(S_CHEER_BIG, B); crowdLevel(.9f)),
	C(26.4f, voice(.85f, V_AGONY, B, 1)), C(28.0f, voice(.85f, V_MERCY, B, 1)), C(29.2f, play(S_HEART); voice(1.05f, V_BREATH, A, 0)), C(30.3f, play(S_HEART)),
	C(31.2f, playAt(S_WHOOSH, A); voice(1.05f, V_EFFORT, A, 0)), C(31.4f, playAt(S_SEVER, B); playAt(S_BONE, B); voice(.85f, V_DEATH, B, 1); play(S_BOOM, .8f)), C(31.9f, playAt(S_HEAD_DROP, B)), C(32.3f, playAt(S_FALL, B); playAt(S_SPLAT, B)),
	C(32.8f, announce(SAY_DECAPITATED, 3); playAt(S_CHEER_BIG, A)), C(35.0f, playAt(S_APPLAUSE, A); play(S_STAMP)), C(37.0f, play(S_COMBO, 1, 1.0f)), C(37.3f, play(S_COMBO, 1, 1.12f)), C(37.6f, play(S_COMBO, 1, 1.26f)),
	C(38.2f, announce(SAY_NEXT_WAVE, 2); playAt(S_GATE, FAR); crowdLevel(.35f)), C(40.0f, voice(1, V_TAUNT, FAR, 2, TH_JESTER)), C(41.4f, voice(1, V_TAUNT, SIDE, 3, TH_BRUTE); playAt(S_LAND, SIDE)),
	C(42.8f, voice(1, V_LAUGH, FAR, 2, TH_JESTER)), C(43.5f, playAt(S_BOW, FAR)), C(43.75f, playAt(S_ARROW_FLY, A)), C(44.4f, playAt(S_BOW, FAR)), C(44.65f, playAt(S_ARROW_HIT, A); voice(1.05f, V_HIT, A, 0)),
	C(45.5f, playAt(S_THROW, SIDE)), C(46.0f, playAt(S_STICK, FAR)), C(46.6f, playAt(S_IGNITE, SIDE)), C(47.6f, playAt(S_THUNDER, FAR); playAt(S_GASP, A)), C(49.6f, ambience("crypt"); crowdLevel(0)),
	C(50.8f, voice(1, V_TAUNT, B, 4, TH_SKELETON); playAt(S_STEP, B)), C(52.4f, playAt(S_WHOOSH, A)), C(52.6f, playAt(S_BONES, B); voice(1, V_DEATH, B, 4, TH_SKELETON)),
	C(54.2f, voice(1, V_TAUNT, FAR, 5, TH_KING)), C(56.0f, announce(SAY_MAD_KING, 2, SAY_ENTERS)), C(58.3f, play(S_DRUM)), C(58.7f, play(U_UNLOCK)),
};
static void demoEach(float t) {
	static size_t next; V3 eye = EYE, right = RIGHT; ears(1, &eye, &right);
	while (next < sizeof demo / sizeof *demo && demo[next].t <= t) demo[next++].f();
	if (t > 45.4f && t < 46.0f) { V3 p = {7 - (t - 45.4f) * 18, 1.3f, -2}; loopAt(1, S_SPIN, p); }
	if (t > 46.7f && t < 49.3f) loopAt(2, S_FIRE, SIDE);
}

int main(int argc, char **argv) {
	clock_t c0 = clock(); soundInit(); printf("loaded %zu files in %.0f ms\n", pack.size(), (clock() - c0) * 1000.0 / CLOCKS_PER_SEC);
	V3 eye = EYE, right = RIGHT; ears(1, &eye, &right);
	/* every effect alone is heard, and not too loud */
	float lo = 0, hi = -99;
	for (int i = 0; i < S_COUNT; i++) {
		if (i == S_CROWD) continue;
		tape.clear(); play((Snd)i); Level l = run(1.2f); char s[64]; snprintf(s, sizeof s, "effect %d is silent or clips (peak %.1f)", i, dB(l.peak));
		check(l.peak > .02f && !l.full, s); hi = fmaxf(hi, dB(l.peak)); if (dB(l.peak) < lo) lo = dB(l.peak); run(5);
	}
	printf("effects alone: peaks from %.1f to %.1f dB\n", lo, hi); quiet();
	for (int i = 1; i < SAY_COUNT; i++) { announce((Line)i, 3); Level l = run(.6f); char s[64]; snprintf(s, sizeof s, "line %d is silent", i); check(l.peak > .05f, s); run(4); tape.clear(); }
	quiet();
	for (int th = 0; th < TH_COUNT; th++) for (int k = 0; k < V_COUNT; k++) {
		bool none = th == TH_SKELETON && (k == V_BREATH || k >= V_MERCY);
		voice(1, (Voice)k, (const V3 *)NULL, -1, (Throat)th); Level l = run(1.2f); char s[64]; snprintf(s, sizeof s, "voice %d of throat %d", k, th); check(none ? l.peak < .01f : l.peak > .01f, s); run(4); tape.clear();
	}
	quiet();
	/* twelve loud things in the same moment: the limiter holds */
	ambience("crowd_big"); crowdLevel(1); run(2);
	const Snd heap[] = {S_BOMB, S_SEVER, S_CLANG, S_PARRY, S_CRUSH, S_THUNDER, S_BOOM, S_DRUM, S_CHEER_BIG, S_BLOCK, S_PLATE, S_SHIELD_BREAK};
	for (Snd s : heap) play(s, 1.5f);
	announce(SAY_DECAPITATED, 3); Level mix = run(3); printf("twelve at once: peak %.2f dB, %d samples at full scale, rms %.1f dB\n", dB(mix.peak), mix.full, dB(mix.rms)); check(!mix.full, "the mix clips"); quiet();
	/* the announcer: a small line waits or goes stale, a great one cuts in */
	announce(SAY_WELCOME, 1); run(.3f); check(announcing(), "announcer speaks");
	announce(SAY_FIGHT, 0); announce(SAY_BEGIN, 1); run(4.5f); check(!announcing(), "stale line was dropped");
	announce(SAY_HEADSMAN, 2, SAY_ENTERS); run(.3f); check(announcing(), "pair speaks"); run(5); check(!announcing(), "pair done"); quiet();
	/* same sound over and over, many voices, loops that stop by themselves */
	for (int i = 0; i < 200; i++) { playAt((Snd)(i % (S_COUNT - 1) == S_CROWD ? 0 : i % (S_COUNT - 1)), v3(sinf(i), 1, cosf(i)), 1, 1); voice(.8f + (i % 5) * .1f, (Voice)(i % V_COUNT), v3(1, 1, 0), i % 8, (Throat)(i % TH_COUNT)); run(.01f); }
	soundStop(); run(8); Level end = run(.5f); check(end.peak < .002f, "something goes on after soundStop");
	for (int i = 0; i < 100; i++) { loopAt(3, S_FIRE, v3(1, 1, 0)); run(.01f); }
	check(run(.2f).peak > .005f, "loop plays"); run(1); check(run(.3f).peak < .002f, "loop fades by itself");
	/* pain: it ends at once when the mouth is shut, gives way to a warning, and does not go on after a pause that ends the fight */
	auto cry = [](int n) { for (int i = 0; i < n; i++) voice(1, V_AGONY, v3(i - 1.f, 1.7f, 0), 3 + i, TH_MAN); };
	cry(1); run(.4f); check(voiceBusy(3) && run(.2f).rms > .005f, "agony sounds"); voiceStop(3, .012f); run(.05f); check(!voiceBusy(3) && run(.2f).peak < .03f, "agony ends at once (but for the echo)"); quiet();
	cry(3); run(.5f); { float before = run(.12f).rms; playAt(S_GLINT, v3(0, 1, 60), .02f); run(.25f); float under = run(.12f).rms; printf("three in agony: %.1f dB, while a warning is due %.1f dB\n", dB(before), dB(under)); } quiet();
	cry(2); run(.3f); soundPause(true); run(.5f); soundStop(); soundPause(false); check(run(.4f).peak < .002f, "agony after a pause that ended the fight"); quiet();
	/* pause: the arena stops, menus sound */
	ambience("forge"); run(2); soundPause(true); run(.5f); check(run(.5f).peak < .002f, "paused arena is silent"); play(U_OK); check(run(.3f).peak > .02f, "menu in pause"); soundPause(false); check(run(1).peak > .002f, "arena comes back"); quiet();
	/* far is quieter, left is left */
	auto side = [](V3 p, float &l, float &r) { tape.clear(); playAt(S_CLANG, p); run(.5f); l = r = 0; for (size_t i = 0; i < tape.size(); i += 2) { l += (float)tape[i] * tape[i]; r += (float)tape[i + 1] * tape[i + 1]; } run(3); };
	float l1, r1, l2, r2, l3, r3; side(v3(-3, 1.7f, 3), l1, r1); side(v3(3, 1.7f, 3), l2, r2); side(v3(0, 1.7f, -20), l3, r3);
	check(l1 > r1 * 2 && r2 > l2 * 2, "left and right"); check(l3 + r3 < (l1 + r1) * .3f, "distance");
	quiet();
	/* every file is somebody's: asked for by name, at the start or with one of the arenas */
	for (const char *a : {"crowd_small", "crowd_big", "wind", "crypt", "forge", "snow", "forest", "hall", "camp"}) { ambience(a); run(.1f); } quiet();
	int on = 0, bytes = 0; for (auto &e : std::filesystem::recursive_directory_iterator("assets/out/snd")) if (e.is_regular_file()) {
		std::string n = e.path().string().substr(strlen("assets/out/")); on++; bytes += e.file_size(); if (!pack.count(n)) { failed++; printf("FAILED: nobody plays %s\n", n.c_str()); }
	}
	printf("%d files, %d KB\n", on, bytes / 1024); check(bytes <= 7 << 20, "more than 7 MB");
	/* the minute, and what it costs */
	clock_t c1 = clock(); Level d = run(61, demoEach); double cost = (clock() - c1) * 1000.0 / CLOCKS_PER_SEC / (61 * 200);
	printf("demo: peak %.1f dB, rms %.1f dB, %d at full scale, %.3f ms of this PC for a block of 5 ms\n", dB(d.peak), dB(d.rms), d.full, cost);
	check(!d.full, "demo clips");
	wav(argc > 1 ? argv[1] : "/tmp/soundtest.wav");
	printf("%d failed\n", failed); return failed != 0;
}

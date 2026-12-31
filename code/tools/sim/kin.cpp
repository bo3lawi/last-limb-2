/* The people of kin.h on the PC. kin.sh words: do all texts fit their boxes, measured with the font of the game · kin.sh <runs>: brawls with a stand-in, how often a death counts, how long the fights last with names and without
 * SKILL=0..1, COOP=1, WAVE=n ends a run there (8), LOG=1 what they say. */
#include "nopics.h"
#include "../../source/brawl.h"
#include "../../source/finisher.h"
#include "../../source/kin.h"
#include "../../source/profile.h"
#include <math.h>
#include <set>
#include <string>
Profile profile; static int bad;
static unsigned char font[2][96]; static float width(int f, float size, const std::string &s) { float w = 0; for (char c : s) { if (c < 32 || c > 126) { printf("  a letter the font does not have: %s\n", s.c_str()); bad++; return 0; } w += font[f][c - 32]; } return w * size / 42; }
static void fits(const char *what, int f, float size, float most, const std::string &s, float least = 1) { const float w = width(f, size, s); if (w > most / least) { printf("  too wide for %s, %.0f of %.0f: %s\n", what, w, most, s.c_str()); bad++; } }
static int rows(float size, float most, const std::string &s) { int n = 1; std::string row; size_t i = 0; while (i < s.size()) { size_t e = s.find(' ', i); if (e == std::string::npos) e = s.size(); const std::string w = s.substr(i, e - i), t = row.empty() ? w : row + " " + w; if (!row.empty() && width(0, size, t) > most) { n++; row = w; } else row = t; i = e + 1; } return n; }
static void words() {
	FILE *h = fopen("data/font.bin", "rb"); if (!h) { printf("no font\n"); exit(1); } for (int f = 0; f < 2; f++) { fseek(h, f * (96 + 512 * 256), SEEK_SET); if (fread(font[f], 1, 96, h) != 96) exit(1); } fclose(h);
	std::set<std::string> name, fact, thing, line; const float page = 640 - 92;                                   /* a 4:3 picture is the narrowest */
	auto once = [](std::set<std::string> &s, const char *t) { if (!s.insert(t).second) { printf("  twice: %s\n", t); bad++; } };
	int kids = 0, some = 0, women = 0, army = 0;
	for (auto n : kinMen) once(name, n); for (auto n : kinWomen) once(name, n);
	const std::string longest = "Humphrey, "; for (int i = 0; i < kinLifeN; i++) { const KinLife &l = kinLives[i]; once(fact, l.fact); fits("the page", 0, 18, page, l.fact); fits("the page", 1, 22, page, longest + l.trade); fits("the name over a head", 0, 20, 150, longest + l.trade, .62f); fits("the card", 1, 23, 400, longest + l.trade + " from the Potters' Row", .75f); if (!(l.flags & KL_FIVE)) { kids += l.kids; some += l.kids > 0; } women += !!(l.flags & KL_WOMAN); army += !!(l.flags & KL_ARMY); if ((l.thing == KT_SHOE || l.thing == KT_DRAWING) && !l.kids) printf("  note: %s has no child but a %s\n", l.trade, l.thing == KT_SHOE ? "shoe" : "drawing"); }
	for (int i = 0; i < kinPairN; i++) for (auto &h : kinPairs[i].who) { once(name, h.name); once(fact, h.fact); fits("the page", 0, 18, page, h.fact); fits("the page", 1, 22, page, std::string(h.name) + ", " + h.trade); fits("the name over a head", 0, 20, 150, std::string(h.name) + ", " + h.trade, .62f); }
	for (int i = 0; i < kinThingN; i++) { once(thing, kinThings[i].text); if (rows(19, 396, kinThings[i].text) > 2) { printf("  three lines on the card: %s\n", kinThings[i].text); bad++; } }
	for (int i = 0; i < kinLineN; i++) { once(line, kinLines[i].text); fits("a word over a head", 0, 21, 420, kinLines[i].text); }
	printf("%zu names (%d men, %d women, %d in pairs), %zu facts (%d for women, %d for soldiers), %d things, %d lines\n", name.size(), KIN_MEN, KIN_WOMEN, kinPairN * 2, fact.size(), women, army, kinThingN, kinLineN);
	printf("children beside the men with five: %d lives of %d have some, %d in all\nsizes of the texts: %s\n", some, kinLifeN, kids, bad ? "WRONG" : "all fit");
}
static struct { float time, kills, waves, won; } sum[2];
static void runs(int n) {
	autoKind = 10; if (getenv("SKILL")) autoSkill = atof(getenv("SKILL")); const int stop = getenv("WAVE") ? atoi(getenv("WAVE")) : 8; const bool coop = getenv("COOP"), log = getenv("LOG"); brawlSet.theme = getenv("THEME") ? atoi(getenv("THEME")) : -1;
	int people = 0, twice = 0, row = 0, fives = 0, pairs = 0, kids = 0, dead = 0, home = 0, over = 0, hurt = 0; float still = 0, away = 0, longest = 0; KinCount all = {};
	for (int with = 1; with >= 0; with--) { srand(5); for (int r = 0; r < n; r++) {
		for (int s = 0; s < 2; s++) { Kit k = {}; k.weapon = r % 3 == 0 ? W_AXE : W_SWORD; k.build = 1; k.helmet = true; game.side[s].kit = k; }
		if (getenv("NOISE")) for (int i = 24; i < 40; i++) profile.spare[i] = rand();      /* a broken file */
		kinCount = {}; modeArena(r % 2 ? "bridge" : "pit"); brawl.start(0, coop ? 1 : -1); if (!with) kinOff(); float t = 0; int last = 0, lastKill = -1; const char *said[MAXF] = {}; float down[MAXF] = {};
		for (; t < 900 && game.state == R_FIGHT && brawlWave() <= stop; t += 1 / 60.f) {
			const int m0 = kinCount.moments; const float b0 = me.blood; fightStep(1 / 60.f); brawl.step(1 / 60.f, Nav{-1, 0, 0, false, false, false});
			if (kinCount.moments > m0) { if (lastKill >= 0 && kinCount.kills - lastKill < 2) row++; lastKill = kinCount.kills; last++; if (me.blood < b0 - .01f) hurt++; }
			for (auto &f : fighters) { const bool k = kinKneels(f.id); if (k) { still += 1 / 60.f; if ((down[f.id] += 1 / 60.f) > longest) longest = down[f.id]; if (minds[f.id].st == M_SWING) over++; } else down[f.id] = 0;
				if (!std::isfinite(f.pos.x + f.hand.x + f.yaw)) { printf("NOT A NUMBER\n"); exit(1); }
				if (with && log && shouts[f.id].t > 0 && shouts[f.id].text != said[f.id] && kinTag(f.id)) printf("%3d %6.1f  %-28s %s\n", r, t, kinTag(f.id), shouts[f.id].text); said[f.id] = shouts[f.id].t > 0 ? shouts[f.id].text : NULL; }
		}
		if (!getenv("NOISE")) for (int i = 0; i < 128; i++) if ((i < 24 || i > 38) && profile.spare[i]) { printf("wrote into byte %d of the save\n", i); exit(1); }
		sum[with].time += t; sum[with].kills += game.kills; sum[with].waves += brawlWave(); sum[with].won += game.state == R_FIGHT;
		if (!with) continue;
		std::set<std::string> f, l; bool five = false; for (int i = 0; i < kinN; i++) { const Kin &k = kins[i]; people++; if (*kinFact(k) && !f.insert(kinFact(k)).second) twice++; if (i < 80 && !l.insert(kinName(k)).second) twice++; five |= kinKids(k) == 5; pairs += k.name >= NAME_PAIR; if (k.fate == KF_DEAD) { dead++; kids += kinKids(k); } else home++; }
		fives += five; all.kills += kinCount.kills; all.moments += kinCount.moments; all.kneels += kinCount.kneels; all.drags += kinCount.drags; all.last += kinCount.last; all.words += kinCount.words; all.avengers += kinCount.avengers; all.gestures += kinCount.gestures;
	} }
	const float k = 1.f / n; printf("%d fights, people: %.1f a fight, %.0f%% in pairs, %.1f children among the dead of a fight, a man with five children in %.0f%% of the fights, repeats %d\n", n, people * k, 100.f * pairs / fmaxf(people, 1), kids * k, 100 * fives * k, twice);
	printf("a death counts: %.1f a fight, one of %.1f kills, two in a row %d, blood lost in that very step %d\n", all.moments * k, all.kills / fmaxf(all.moments, 1), row, hurt);
	printf("at the body: kneels %.1f, drags away %.1f, longest %.1f s on the knees, strikes from there %d\nwords: %.1f a fight, last words %.1f, came for somebody %.2f, small gestures %.1f\n", all.kneels * k, all.drags * k, longest, over, all.words * k, all.last * k, all.avengers * k, all.gestures * k, away);
	for (int w = 1; w >= 0; w--) printf("%s: %.0f s, %.1f kills, wave %.1f, %.0f%% get through wave %d, %.2f s a kill\n", w ? "with names   " : "without names", sum[w].time * k, sum[w].kills * k, sum[w].waves * k, 100 * sum[w].won * k, stop, sum[w].time / fmaxf(sum[w].kills, 1));
	if (twice || row || over || away > 1) { printf("WRONG\n"); bad++; }
}
/* the button that leaves the last bill leads to the page once, and works again when the page is closed */
Col thin(Col c, float) { return c; } float softly(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); } void lightAdd(V3, float, V3, bool) {} void uiWrapMid(Font, float, float, float, float, Col, int, const char *, float) {}
static void page() {
	auto is = [](const char *what, bool ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); bad += !ok; }; const Nav none = {-1, 0, 0, false, false, false}, ok = {0, 0, 0, true, false, false}, back = {0, 0, 0, false, true, false};
	kinPageOn = true; kinN = 0; Nav v = ok; is("nobody died: no page", !kinAfter(v, .02f) && v.ok && !kinPage());
	for (int run = 0; run < 3; run++) {
		kinBegin(true); kinOff(); kinN = run == 2 ? KINS : 9; for (int i = 0; i < kinN; i++) { kins[i] = Kin(); kins[i].name = i % (KIN_MEN + KIN_WOMEN); kins[i].life = i % 91; kins[i].fate = i % 3 ? KF_DEAD : KF_HERE; }
		v = none; is("no button: no page", !kinAfter(v, .02f)); v = run ? back : ok; is("a button: the page", kinAfter(v, .02f) && kinPage()); v = ok; is("too early to close it", kinAfter(v, .02f) && kinPage());
		for (int i = 0; i < 100; i++) { v = none; kinAfter(v, .02f); kinPage(); } v = ok; is("closed, and the first button is back", !kinAfter(v, .02f) && v.back == (run > 0) && v.ok == !run && !kinPage()); v = ok; is("only once", !kinAfter(v, .02f)); is("whoever is left went home", kins[0].fate == KF_HOME);
	}
}
int main(int n, char **v) { if (n > 1 && !strcmp(v[1], "words")) words(); else if (n > 1 && !strcmp(v[1], "page")) page(); else runs(n > 1 ? atoi(v[1]) : 40); return bad != 0; }

/* What is said in a fight, and how much of it is really spoken. voices.sh [runs]: brawls through wave 8 with a stand-in, every line counted.
 * spoken: a recording of these very words; only text: other words stand over the head than the mouth says, or it only grunts. LIST=1 names them all */
#include "../../source/sound.h"
#define voice voiceNone
#include "nopics.h"
#undef voice
#include "../../source/brawl.h"
#include "../../source/cleaner.h"
#include "../../source/kin.h"
#include "../../source/mind.h"
#include "../../source/profile.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>
Profile profile; static std::map<std::string, int> spoken, silent; static int kinds[V_COUNT]; static std::string key_[MAXF];
void voice(float, Voice v, const V3 *, int, Throat, float) { kinds[v]++; }
float voiceLine(const char *key, V3, int who, float, float) { char s[80]; snprintf(s, sizeof s, "assets/out/snd/story/%s_0.snd", key); FILE *f = fopen(s, "rb"); if (!f) { printf("no sound for %s\n", key); return 0; } fclose(f); if (who >= 0 && who < MAXF) key_[who] = key; return 1.4f; }
Col thin(Col c, float) { return c; } float softly(float x) { return x; } void lightAdd(V3, float, V3, bool) {} void uiWrapMid(Font, float, float, float, float, Col, int, const char *, float) {}
int main(int n, char **a) {
	const int runs = n > 1 ? atoi(a[1]) : 20; autoKind = 10; if (getenv("SKILL")) autoSkill = atof(getenv("SKILL")); brawlSet.theme = getenv("THEME") ? atoi(getenv("THEME")) : -1; float time = 0; srand(7);
	for (int r = 0; r < runs; r++) {
		for (int s = 0; s < 2; s++) { Kit k = {}; k.weapon = W_SWORD; k.build = 1; k.helmet = true; game.side[s].kit = k; }
		modeArena(r % 2 ? "bridge" : "pit"); brawl.start(0, -1); const char *was[MAXF] = {}; float left[MAXF] = {};
		for (float t = 0; t < 900 && game.state == R_FIGHT && brawlWave() <= 8; t += 1 / 60.f, time += 1 / 60.f) {
			for (auto &k : key_) k.clear(); fightStep(1 / 60.f); brawl.step(1 / 60.f, Nav{-1, 0, 0, false, false, false});
			for (int i = 0; i < MAXF; i++) { const Shout &s = shouts[i]; if (s.t > 0 && s.text && (s.text != was[i] || s.t > left[i] + .01f)) (key_[i].empty() ? silent : spoken)[s.text]++; was[i] = s.t > 0 ? s.text : NULL; left[i] = s.t; }
		}
	}
	printf("the cleaner: %.1f visits a fight\n", (float)cleanCount.visits / runs);
	int a_ = 0, b = 0; for (auto &x : spoken) a_ += x.second; for (auto &x : silent) b += x.second; const float m = time / 60;
	printf("%d fights, %.0f minutes. A minute: %.1f lines spoken (%zu different), %.1f only as text (%zu different)\n", runs, m, a_ / m, spoken.size(), b / m, silent.size());
	if (getenv("LIST")) for (auto *l : {&spoken, &silent}) { printf(l == &spoken ? "SPOKEN\n" : "ONLY TEXT\n"); std::vector<std::pair<int, std::string>> v; for (auto &x : *l) v.push_back({x.second, x.first}); std::sort(v.rbegin(), v.rend()); for (auto &x : v) printf("%4d  %s\n", x.first, x.second.c_str()); }
}

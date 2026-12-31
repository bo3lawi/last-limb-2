/* The story on the PC: tale.sh <games> [log]: plays every chapter from door to door with a stand-in until it is through: tries, minutes, where he fell.
 * ONLY=<chapter>, SKILL=0..1, COOP=1, LEVEL=0..2, MERCY=0..1 how often he spares */
#include "../../source/story.h"
#include "../../source/arena.h"
#include "../../source/armoury.h"
#include "../../source/bosses.h"
#include "../../source/campaign.h"
#include "../../source/input.h"
#include "../../source/mind.h"
#include "../../source/place.h"
#include "../../source/profile.h"
#include "../../source/style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nopics.h"
static bool again; const Mode *mode; int menuPad[2] = {0, -1}; bool menuFresh() { return false; } float menuAge() { return 1; } void menuOpen(Menu, int, int) {} void menuPartner(int) {} void modeStart(const Mode &, int, int) { again = true; }
static const float DT = 1 / 60.f; static int falls[REGIONS][8]; extern int storySave(); extern V3 storyTurnip(int i = 0);
/* NIP=1: is the golden turnip of the chapter there, can somebody stand beside it, and does an ordinary slash cut it? */
static int nip(int r) {
	static const u8 where[REGIONS] = {1, 2, 1, 2, 2, 1, 1}; const Nav none = {-1, 0, 0, false, false, false}; autoKind = 0; srand(5 + r); memset(&profile, 0, sizeof profile); profile.set.difficulty = 1; armouryBegin(); armouryWear(false); mode = &story; storyAt = r; storyBegin(r, where[r], 0, -1); story.start(0, -1);
	Q was = QID; float t = 0, first = 0; int tries = 0;
	for (; t < 90 && !turnipFound(r); t += DT) {
		Nav nav = none; if (story.talk()) { nav.pad = 0; nav.back = true; } if (!story.step(DT, nav)) break;
		Pad &p = pads[0]; p.conn = p.mp = p.calibrated = true; p.down = p.held = 0; const float c = fmodf(t, 1.4f), k = clampf(c < .7f ? c / .7f : 1 - (c - .7f) / .22f, 0, 1), e = k * k * (3 - 2 * k), y = lerpf(-68, 68, e); const Q q = rotY(y * M_PI / 180) * rotX(-12 * M_PI / 180) * rotZ(-M_PI / 2);
		p.w = qlog(conj(was) * q) * (1 / DT); p.q = q; was = q;
		if (!story.talk() && t > 3) { if (!first) first = t; if (c < DT) { tries++; for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) fighterGone(f.id); const V3 at = storyTurnip(); V3 d = placeHeart - at; d.y = 0; me.pos = placeClamp(at + norm(d) * 1.05f, .3f); d = at - me.pos; me.yaw = atan2f(-d.x, -d.z); me.blood = 1; } }
		fightStep(DT);
	}
	printf("chapter %d: turnip at %.1f,%.1f %s after %d slashes\n", r, storyTurnip().x, storyTurnip().z, turnipFound(r) ? "cut" : "NOT CUT", tries); story.leave(); return turnipFound(r) ? 0 : 1;
}
int main(int n, char **v) {
	if (getenv("NIP")) return nip(getenv("ONLY") ? atoi(getenv("ONLY")) : 0);
	auto env = [](const char *k, float d) { return getenv(k) ? (float)atof(getenv(k)) : d; }; const int games = n > 1 ? atoi(v[1]) : 4, only = (int)env("ONLY", -1), level = (int)env("LEVEL", 1), coop = (int)env("COOP", 0); const float mercy = env("MERCY", .5f);
	simTalk = n > 2; autoKind = (int)env("MODE", 10); autoSkill = env("SKILL", .5f); int stuck = 0; const Nav none = {-1, 0, 0, false, false, false};
	for (int r = 0; r < REGIONS; r++) {
		if (only >= 0 && only != r) continue; float all = 0; int fell = 0, done = 0;
		for (int g = 0; g < games; g++) {
			srand(1000 * r + g + 77 * (int)env("SEED", 1)); memset(&profile, 0, sizeof profile); profile.set.difficulty = level; profile.set.slowmo = 1; armouryBegin(); for (int k = 0; k < r; k++) profile.campaign.stars[32 + k] = rnd() < mercy ? 3 : 5;
			static const u8 plate[] = {0, 1, 1, 2, 2, 2, 3}; for (auto &w : profile.armoury.worn) for (auto &a : w.armor) a = plate[r];
			armouryWear(coop); mode = &story; again = false; storyAt = r; storyBegin(r, 0, 0, coop ? 1 : -1); again = false; story.start(0, coop ? 1 : -1); if (!g) for (int i = 0; i < 1; i++) { story.step(DT, none); const V3 n = storyTurnip(), s = placeClamp(n, .4f); printf("  chapter %d: turnip at %.1f,%.1f, %.2f m free\n", r, n.x, n.z, len(n - s)); }
			float t = 0, went = 0; int press = 0; bool over = false;
			for (; t < 2400 && !over; t += DT) {
				Nav nav = none; const bool talk = story.talk(); if (talk || game.state == R_LOST) { nav.pad = 0; if (++press % 14 == 0) nav.ok = true; if (press % 900 == 899) nav.back = true; }
				if (!story.step(DT, nav)) { over = true; break; }
				if (again) { falls[r][storySave() & 7]++; fell++; again = false; armouryWear(coop); story.start(0, coop ? 1 : -1); went = t; if (fell > 60 * (g + 1)) break; }
				fightStep(DT);
				for (auto &f : fighters) if (f.state != DOWN && !(fabsf(f.pos.x) < 60 && fabsf(f.pos.z) < 60 && f.blood == f.blood)) { printf("BROKEN chapter %d: %s at %.1f %.1f\n", r, f.name, f.pos.x, f.pos.z); return 1; }
			}
			(void)went; if (!over) { stuck++; printf("  STUCK in chapter %d at part %d, %d enemies, room heart %.1f,%.1f:", r, storySave(), arenaCount(TEAM_ENEMY), placeHeart.x, placeHeart.z); for (auto &f : fighters) if (f.state != DOWN) printf(" [%s team %d b%.2f at %.1f,%.1f fallen %.2f busy %.2f safe %.2f arms %d legs %d armed %d st %d yaw %.1f]", f.name, f.team, f.blood, f.pos.x, f.pos.z, f.fallen, f.busy, f.safe, f.arms, f.legs, f.armed, minds[f.id].st, f.yaw); printf("\n"); } else { done++; all += t; }
			story.leave();
		}
		printf("%d %-26s through %d of %d, %.1f minutes, %.1f falls:", r, chapters[r].name, done, games, done ? all / done / 60 : 0, fell / (float)games); for (int k = 0; k < chapterRooms(r); k++) printf(" %.1f", falls[r][k] / (float)games); printf("\n");
	}
	printf("stuck %d\n", stuck); return stuck > 0;
}
/* what only the story asks for */
void meshDraw(MeshId, const Xf &, const Paint &, int) {} void meshFree(MeshId) {} MeshId meshCopy(MeshId, V3, V3) { return -1; } void drawDrop(V3, float, Col) {} extern const Mode campaign; const Mode campaign = {}; void meshBounds(MeshId, V3 &a, V3 &b) { a = v3(-1, 0, -1); b = v3(1, 2, 1); } float storyVoice(const char *) { return 0; } void storyHush() {} V3 arenaEye(V3, V3 b) { return b; } void cameraReset() {} void signOf(int, float, float, float, float) {}
void gfxBlend(Blend, bool, bool) {} void showBars(float) {} void showSkip(float) {} void uiWrapMid(Font, float, float, float, float, Col, int, const char *, float) {} const ArenaView *arenaView(const char *) { return NULL; } void glow(V3, float, Col) {}
void dressCrown(Character &) {}

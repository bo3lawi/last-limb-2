/* The brawl: what is chosen before it, and the bill after it. The rules are in brawl.cpp, which also runs without this file (tools/sim). */
#include "brawl.h"
#include "encounter.h"
#include "gauntlet_ui.h"
#include "input.h"
#include "kin.h"
#include "sound.h"
#include "style.h"
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ before */
enum { ARENAS_ = 9 }; static int where_;            /* 0: another one each time */
static const char *const placeText[ARENAS_] = {"Mud, straw and an angry village", "Wooden men and wooden walls", "Smoke between the trees", "Nowhere to go but down", "Quiet, until you came", "Old walls under the snow", "The whole city has come",
	"Mind the glowing parts", "Marble floors stain so easily"};
bool brawlMenu(const Nav &nav, float dt) {
	static int at; const bool two = menuPad[1] >= 0; char name[3][64]; static const char *const help[4] = {"No gifts, no doors, only more and more of them", "Where you fight", "Who comes", "Where you begin. The first waves are easy"};
	const char *people = brawlSet.theme < 0 ? "Everybody" : themes[brawlSet.theme].name, *place = where_ ? arenaInfo[where_ - 1].title : "Any arena"; const int from = brawlSet.from;
	snprintf(name[0], sizeof name[0], "%s", place); snprintf(name[1], sizeof name[1], "%s", people); snprintf(name[2], sizeof name[2], "From wave %d", from);
	const MenuLine line[4] = {{"Fight", "axe", help[0]}, {name[0], "eye", help[1]}, {name[1], "skull", help[2]}, {name[2], "hourglass", help[3]}};
	menuStage(dt); menuList(two ? "Brawl for two" : "The Brawl", at, line, 4, nav, at ? "stick_any Choose   pad_sides Change   b Back" : NULL); if (at) uiTurn(uiLeft() + 286, 134 + at * 50 + 18);
	/* to the right: the arena, who comes, how far he got */
	const float w = wide ? 316 : 272, x = uiRight() - w - 20, y = 96, pw = w - 28, ph = pw * .62f; uiNine("panel", x, y, w, ph + 112, 26);
	if (where_) uiPic("places", arenaInfo[where_ - 1].name, x + 14, y + 14, pw, ph); else for (int i = 0; i < 4; i++) { static const u8 four[4] = {0, 4, 6, 8}; uiPic("places", arenaInfo[four[i]].name, x + 14 + (i & 1) * pw / 2, y + 14 + (i >> 1) * ph / 2, pw / 2 - (i & 1 ? 0 : 2), ph / 2 - (i >> 1 ? 0 : 2)); }
	fitText(F_TITLE, x + w / 2, y + ph + 18, 28, pw, GOOD, 0, at == 2 ? people : place); fitText(F_TEXT, x + w / 2, y + ph + 47, 20, pw, WHITE, 0, at == 2 ? (brawlSet.theme < 0 ? "Whoever has the time" : themes[brawlSet.theme].text) : where_ ? placeText[where_ - 1] : "Another one every time");
	const GauntletSave &g = profile.gauntlet; const int k = two ? 3 : 2; char s[64]; if (g.bestWave[k]) snprintf(s, sizeof s, "Best: wave %d, %u points", g.bestWave[k], (unsigned)g.bestScore[k]); else snprintf(s, sizeof s, "Nobody has tried yet"); fitText(F_TEXT, x + w / 2, y + ph + 72, 21, pw, {255, 226, 130, 255}, 0, s);
	if (nav.back) return false;
	if (at && (nav.dx || nav.ok)) {
		const int d = nav.dx < 0 ? -1 : 1; play(U_MOVE);
		if (at == 1) where_ = (where_ + d + ARENAS_ + 1) % (ARENAS_ + 1); else if (at == 2) brawlSet.theme = (brawlSet.theme + 1 + d + THEMES + 1) % (THEMES + 1) - 1; else { static const u8 step[4] = {1, 4, 8, 12}; int i = 0; while (i < 3 && step[i] < from) i++; brawlSet.from = step[(i + d + 4) & 3]; }
		return true;
	}
	if (nav.ok) { play(U_OK); brawlSet.arena = where_ ? arenaInfo[where_ - 1].name : ""; modeStart(brawl, menuPad[0], menuPad[1]); }
	return true;
}

/* ------------------------------------------------------------------ after */
static bool newWave, newScore; static u32 score;
void brawlBill() {                                  /* he fell: count, keep */
	const int two = game.coop, k = 2 + two; GauntletSave &g = profile.gauntlet; const BrawlSum &b = brawlSum; score = 0; for (int s = 1; s >= 1 - two; s--) score += styles[s].score; score += (b.wave - brawlSet.from) * 100 + (b.kills + b.spared) * 20;
	const bool real = b.kills + b.spared > 0; newWave = real && b.wave > g.bestWave[k]; newScore = real && score > g.bestScore[k]; if (newWave) g.bestWave[k] = b.wave; if (newScore) g.bestScore[k] = score;
	const int gold = (b.kills + b.spared) * 2 + (b.wave - brawlSet.from) * 5; profile.gold += gold; profile.earned += gold; profile.stats.fights++; profile.stats.kills += b.kills; profile.stats.heads += b.heads; profile.stats.limbs += b.limbs; profile.stats.seconds += (u32)b.time; profileSave();
}
void brawlScreen() {
	const float t = brawlSum.over - .9f; if (t <= 0 || kinPage()) return;
	const BrawlSum &b = brawlSum; const float in = softly(t / .3f), w = wide ? 420 : 380, x = 320 - w / 2, top = 92 - 480 * (1 - in); char s[80]; dim(.62f * in); const int k = game.coop ? 3 : 2;
	snprintf(s, sizeof s, game.coop ? "You both fell in wave %d" : "You fell in wave %d", b.wave); fitText(F_TITLE, 320, 16, 46, halfW * 2 - 60, BAD, 0, s);
	const int more = profile.gauntlet.bestWave[k] - b.wave; if (!b.kills) snprintf(s, sizeof s, "The crowd wants its money back"); else if (newWave) snprintf(s, sizeof s, "Nobody here got further than that"); else if (more > 0) snprintf(s, sizeof s, more == 1 ? "One wave short of your best" : "%d waves short of your best", more); else snprintf(s, sizeof s, "As far as your best"); fitText(F_TEXT, 320, 64, 22, halfW * 2 - 50, WHITE, 0, s);
	uiNine("paper", x, top, w, 316, 28); const struct { const char *n; int v; } row[] = {{"Enemies beaten", b.kills + b.spared}, {"Heads", b.heads}, {"Limbs", b.limbs}, {"Gold", (b.kills + b.spared) * 2 + (b.wave - brawlSet.from) * 5}}; const int rows = sizeof row / sizeof *row; int seen = 0;
	for (int i = 0; i <= rows; i++) {
		const float q = clampf((t - .35f - .15f * i) / .2f, 0, 1), y = top + 24 + i * 32; if (q <= 0) break;
		seen = i + 1; if (i < rows) { text(F_TEXT, x + 30, y, 25, INK, -1, "%s", row[i].n); text(F_TITLE, x + w - 30, y - 2, 28, INK, 1, "%d", (int)(row[i].v * q + .5f)); } else { text(F_TEXT, x + 30, y, 25, INK, -1, "Time in the fight"); text(F_TITLE, x + w - 30, y - 2, 28, INK, 1, "%d:%02d", (int)b.time / 60, (int)b.time % 60); }
	}
	const float q = softly((t - 1.2f) / .7f); rect(x + 28, top + 190, w - 56, 2, {61, 33, 23, 110}); text(F_TITLE, x + 30, top + 202, 38, INKRED, -1, "Score"); text(F_TITLE, x + w - 30, top + 197, 46, INKRED, 1, "%u", (unsigned)(score * q));
	if (profile.gauntlet.bestWave[k]) fitText(F_TEXT, 320, top + 256, 23, w - 60, INK, 0, (snprintf(s, sizeof s, "Best: wave %d, %u points", profile.gauntlet.bestWave[k], (unsigned)profile.gauntlet.bestScore[k]), s));
	const bool st = t > 2 && (newWave || newScore); if (st) { const float z = 1 + 1.8f * (1 - softly((t - 2) / .13f)); uiPicMid("cards", "seal_legendary", x + w - 10, top + 282, 74 * z, 74 * z); fitText(F_TITLE, 320, top + 280, 26, w - 60, INKRED, 0, newWave ? "New best wave" : "New best score"); }
	if (t > .8f) uiKeys("a Again   b Leave");
	static int was; if (seen > was) play(S_COIN, .5f, .9f + .05f * seen); was = seen; static bool stamp; if (st && !stamp) { play(S_STAMP, 1); play(S_CHEER, .8f); } stamp = st;
}

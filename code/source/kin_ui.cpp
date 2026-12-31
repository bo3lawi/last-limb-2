/* What is seen of the people of kin.h: the page after the fight. */
#include "kin.h"
#include "gauntlet_ui.h"
#include "mesh.h"
#include "sound.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ who died today */
static struct { bool on, done; float t; Nav held; int run; } P;
static int dead() { int n = 0; for (int i = 0; i < kinN; i++) n += kins[i].fate == KF_DEAD; return n; }
bool kinPageOn = false;
bool kinAfter(Nav &nav, float dt) {
	if (!kinPageOn) return false;
	if (P.run != kinRun) { P.run = kinRun; P.done = P.on = false; }
	if (P.on) {
		P.t += dt; if (P.t > .7f && (nav.ok || nav.back)) { P.on = false; P.done = true; nav = P.held; play(U_BACK, .4f); return false; }
		return true;
	}
	if (P.done || !(nav.ok || nav.back) || !dead()) return false;
	P.on = true; P.t = 0; P.held = nav; soundHush(3); return true;
}
/* "Ned, Ida, Rafe and 4 more" */
static void names(char *to, int size, int fate, const bool *left_out, int most) {
	int n = 0, all = 0; for (int i = 0; i < kinN; i++) all += kins[i].fate == fate && !(left_out && left_out[i]);
	*to = 0; int len_ = 0; for (int i = kinN - 1; i >= 0 && n < most && len_ < size - 40; i--) if (kins[i].fate == fate && !(left_out && left_out[i])) { len_ += snprintf(to + len_, size - len_, n ? ", %s" : "%s", kinName(kins[i])); n++; }
	if (all > n) snprintf(to + len_, size - len_, " and %d more", all - n);
}
bool kinPage() {
	if (!P.on) return false;
	enum { ROWS = 6 }; int row[ROWS], rows = 0; static bool in[KINS]; memset(in, 0, sizeof in); int all = 0, kids = 0, home = 0;
	for (int i = 0; i < kinN; i++) { if (kins[i].fate == KF_DEAD) { all++; kids += kinKids(kins[i]); } else home++; if (kins[i].fate == KF_HERE) kins[i].fate = KF_HOME; }
	/* those one may remember first: somebody small waits for them, their death counted, they had come for somebody or together; else the last ones. In the order they fell */
	for (; rows < ROWS; rows++) { int best = -1, b0 = -1; for (int i = 0; i < kinN; i++) { const Kin &k = kins[i]; if (k.fate != KF_DEAD || in[i] || !*kinFact(k)) continue; const int v = k.weight * 400 + (kinKids(k) > 0) * 700 + (k.avenges > 0) * 500 + (k.name >= NAME_PAIR) * 100 + i / 4; if (v > b0) { b0 = v; best = i; } } if (best < 0) break; in[best] = true; }
	{ int n = 0; for (int i = 0; i < kinN && n < rows; i++) if (in[i]) row[n++] = i; }
	const float a = softly(P.t / .5f), w = 548, x = 320 - w / 2; rect(-140, 0, 920, 480, {10, 6, 9, (u8)(255 * a)});
	text(F_TITLE, 320, 26, 38, thin({226, 214, 198, 255}, a), 0, "Who died today"); float y = 82; char s[256]; auto show = [&](int n) { return softly((P.t - .3f - .12f * n) / .4f); };
	for (int i = 0; i < rows; i++, y += 43) {
		const Kin &k = kins[row[i]]; const float b = show(i); if (*kinTrade(k)) snprintf(s, sizeof s, "%s, %s", kinName(k), kinTrade(k)); else snprintf(s, sizeof s, "%s", kinName(k));
		fitText(F_TITLE, x, y, 22, w, thin({236, 226, 210, 255}, b), -1, s); fitText(F_TEXT, x, y + 21, 18, w, thin({178, 164, 152, 255}, b), -1, kinFact(k));
	}
	y += 6; const float b = show(rows + 1);
	if (all > rows) { char n[230]; names(n, sizeof n, KF_DEAD, in, 22); snprintf(s, sizeof s, rows ? "Also %s." : "%s.", n); uiWrap(F_TEXT, x, y, 18, w, thin({178, 164, 152, 255}, b), -1, s); }
	if (home) { char n[160]; names(n, sizeof n, KF_HOME, NULL, 7); snprintf(s, sizeof s, "Went home: %s.", n); fitText(F_TEXT, x, 398, 19, w, thin({186, 206, 170, 255}, show(rows + 2)), -1, s); }
	if (kids) { static const char *const word[] = {"", "One child", "Two children", "Three children", "Four children", "Five children", "Six children", "Seven children", "Eight children", "Nine children", "Ten children"}; if (kids <= 10) snprintf(s, sizeof s, "%s in all.", word[kids]); else snprintf(s, sizeof s, "%d children in all.", kids); text(F_TITLE, 320, 420, 22, thin({236, 226, 210, 255}, show(rows + 4)), 0, "%s", s); }
	if (P.t > .7f) uiKeys("a Go on", 448);
	return true;
}

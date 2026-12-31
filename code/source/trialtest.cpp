/* Test builds only (-DLL_TRIAL, tools/rig/frames.sh, trial.sh): what the file /shared2/lltrial says is played at once.
 * "0 f300,900": challenge 0 played by the made up player of trialbot.cpp, only these pictures are drawn; "0two f.." for two; several with ; between them.
 * Without f: the challenge begins as from the menu, a script moves the remotes. "t3": lesson 3 of the tutorial */
#ifdef LL_TRIAL
#include "trialbot.h"
#include "arena.h"
#include "armoury.h"
#include "gfx.h"
#include "input.h"
#include "tutor.h"
#include "hud.h"
#include <ogc/lwp_watchdog.h>
#include "view.h"
#include "world.h"
#include <gccore.h>
#include <string.h>
static void frames(const char *s, bool two) {
	static int frozen; int f = 0; botReset(3, .8f); srand(3);
	while (s && *s) {
		const int to = atoi(s); while (*s >= '0' && *s <= '9') s++; s = *s == ',' ? s + 1 : NULL;
		for (; f < to; f++) {
			for (int i = 0; i < 1 + two; i++) botPad(1 - i, 1 / 60.f);
			const bool own = mode->busy && mode->busy(); mode->step(1 / 60.f, own && f == 30 ? Nav{0, 0, 0, true, false, false} : Nav{-1, 0, 0, false, false, false});
			if (!mode->busy || !mode->busy()) fightStep(1 / 60.f);
#ifdef LL_REC    /* films: every picture */
#ifndef LL_RECFROM   /* the pictures before are left out */
#define LL_RECFROM 0
#endif
			picSkip = f < LL_RECFROM; gfxBegin(FOG_COL); drawWorld(); if (!picSkip) { drawHud(); if (mode->screen) { gfx2D(); mode->screen(); } if (f == LL_RECFROM) rect(-200, -20, 1040, 520, {0, 255, 0, 255}); } gfxEnd(); continue;
#endif
			if (to - f < 90) { picSkip = true; gfxBegin(FOG_COL); drawWorld(); gfxEnd(); }      /* the camera and the small things have to come along */
		}
		picSkip = false;
		for (int i = 0; i < 16; i++) { gfxBegin(FOG_COL); game.side[0].shake = game.side[1].shake = 0; drawWorld(); drawHud(); if (mode->screen) { gfx2D(); mode->screen(); } gfxEnd(); if (i == 8) SYS_Report("LL frozen %d\n", ++frozen); }
	}
}
void trialTest(void (*lesson)(int pad)) {
	static char s[256] ATTRIBUTE_ALIGN(32); s32 fd = ISFS_Open("/shared2/lltrial", ISFS_OPEN_READ); if (fd < 0) return;
	ISFS_Read(fd, s, 255); ISFS_Close(fd); const bool two = strstr(s, "two");
	if (!strchr(s, 'f')) {
		for (int i = 0; i < 400 && !(pads[0].conn && pads[0].mp && (!two || (pads[1].conn && pads[1].mp))); i++) { inputUpdate(1 / 60.f); gfxBegin({0, 0, 0, 255}); gfxEnd(); }
		SYS_Report("LL title\n"); if (*s == 't') { tutorFrom = atoi(s + 1); lesson(0); } else challengeStart(atoi(s), 0, two ? 1 : -1);
		return;
	}
	for (const char *q = s; q; ) {
		const char *e = strchr(q, ';'), *f = strchr(q, 'f'), *w = strstr(q, "two"); const bool b = w && (!e || w < e);
		if (mode) mode->leave();
		trialNow = atoi(q); armouryWear(b); mode = &challenge; challenge.start(0, b ? 1 : -1); if (f && (!e || f < e)) frames(f + 1, b);
		q = e ? e + 1 : NULL;
	}
	SYS_Report("LL pictures done\n"); for (;;) { gfxBegin({0, 0, 0, 255}); gfxEnd(); }
}
#endif

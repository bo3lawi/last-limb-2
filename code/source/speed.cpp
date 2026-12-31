#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include "speed.h"
#include "body.h"
#include "mesh.h"
#include <string.h>
#include "ui.h"

/* milliseconds of the real world */
static u32 realTime() {
#ifdef GEKKO
	static s32 dev = -99; if (dev == -99) dev = IOS_Open("/dev/dolphin", 0);
	if (dev >= 0) {
		static u32 ms ATTRIBUTE_ALIGN(32); static ioctlv out[1] ATTRIBUTE_ALIGN(32); out[0].data = &ms; out[0].len = 4;
		if (IOS_Ioctlv(dev, 1, 0, 1, out) >= 0) return ms;      /* GET_ELAPSED_TIME */
		dev = -1;
	}
#endif
	return (u32)ticks_to_millisecs(gettime());
}
static int ease_; int speedEase() { return ease_; }
static void easeTo(int n, int percent) { if (n != ease_) SYS_Report("LL speed %d%%: drawing level %d\n", percent, n); ease_ = n; sceneEase(n); bodyMost = n > 1 ? 33 : n ? 46 : 64; }
void speedStep(u32 pictures, const char *arena) {
	static u32 last, began; static int slow; static char where[20]; static bool on;
	if (strncmp(where, arena, 19)) { strncpy(where, arena, 19); slow = -4; easeTo(0, 100); }      /* loading is no lag */
	if (!on || pictures - began > 120) { on = true; last = realTime(); began = pictures; return; }
	if (pictures - began < 30) return; const u32 now = realTime(), t = now - last;
	const int percent = t ? (int)((pictures - began) * (VIDEO_GetCurrentTvMode() == VI_PAL ? 20.f : 16.683f) * 100 / t + .5f) : 100; last = now; began = pictures;
	if (percent >= 92) { if (slow > 0) slow--; else if (slow < 0) slow++; return; }
	if (++slow >= 3 && ease_ < 2) { slow = -2; easeTo(ease_ + 1, percent); }
}
void speedDraw(u32 pictures, bool wide) {
	static u32 last, began; static int drawn = -1, fps, percent = -1;
	if (drawn < 0 || pictures - began > 600) { drawn = 0; last = realTime(); began = pictures; return; }        /* just switched on */
	drawn++;
	if (pictures - began >= 30) {
		const u32 now = realTime(), t = now - last;
		if (t > 0) { fps = (drawn * 1000 + t / 2) / t; percent = (int)((pictures - began) * (VIDEO_GetCurrentTvMode() == VI_PAL ? 20.f : 16.683f) * 100 / t + .5f); }
#ifdef LL_PROF
		SYS_Report("LL speed %d fps %d%%, %u ms of the real world\n", fps, percent, (unsigned)t);
#endif
		last = now; began = pictures; drawn = 0;
	}
	if (percent < 0) return;
	const float x = wide ? -96 : 14; const Col c = percent >= 96 ? Col{170, 235, 150, 255} : percent >= 85 ? Col{250, 214, 90, 255} : Col{255, 96, 80, 255};
	gfx2D(); rect(x, 452, 112, 20, {10, 6, 8, 150}); text(F_TEXT, x + 6, 451, 18, c, -1, "%d fps  %d%%", fps, percent);
}

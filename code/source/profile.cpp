#include "profile.h"
#include "save.h"
#include "armoury.h"
#include <string.h>
Profile profile; static Profile kept; static bool fresh;
enum { VERSION = 1 };
void profileInit() {
	fresh = !saveGameLoad(&profile, sizeof profile, VERSION);
	if (fresh) {
		memset(&profile, 0, sizeof profile); Settings &s = profile.set; s.effects = 8; s.voices = 8; s.air = 6; s.rumble = 1; s.blood = 2; s.slowmo = 1; s.shake = 8; s.hints = 1; s.difficulty = 1;
		profile.gold = 0; armouryBegin();
	}
#ifdef LL_RICH   /* test builds: gold to spend */
	profile.gold = LL_RICH;
#endif
	kept = profile;
}
void profileSave() { if (!fresh && !memcmp(&kept, &profile, sizeof profile)) return; if (saveGameStore(&profile, sizeof profile, VERSION)) { kept = profile; fresh = false; } }
bool profileFresh() { return fresh; }

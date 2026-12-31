/* What every button does. The rules behind it are obey() in moves.cpp and the buttons of the fight in main.cpp: change both together. */
#include "controls.h"
#include "input.h"
#include "sound.h"
#include "ui.h"

struct Key { const char *atlas, *key, *key2, *name, *text; };     /* key2: a second picture beside it, or NULL */
enum { LINES = 16, HALF = LINES / 2 };
static const Key with[LINES] = {
	{"motions", "left", NULL, "Strike", "Swing the remote. Push it to stab"},
	{"motions", "tilt", NULL, "Block", "Hold your weapon across his blow"},
	{"motions", "raise", NULL, "Heavy blow", "Hold it back, then strike"},
	{"motions", "nunchuk", NULL, "Shield", "Tilt the Nunchuk to move it"},
	{"buttons", "z", NULL, "Left hand", "Shield bash. B and Z: throws it"},
	{"buttons", "b", NULL, "Take and throw", "Press: take. Hold and swing: throw"},
	{"buttons", "home", NULL, "Lock on the enemy", "On or off. Off: the pad looks round"},
	{"buttons", "stick_any", NULL, "Walk", "All the way forward: run"},
	{"buttons", "c", "stick_any", "Quick step", "C with the stick to a side or back"},
	{"buttons", "c", NULL, "Kick", "C alone, or with the stick forward"},
	{"buttons", "pad_sides", NULL, "Next enemy", "Nobody near: you look round"},
	{"buttons", "pad_down", NULL, "Look down", "Hold it. Works in a fight too"},
	{"buttons", "pad_up", NULL, "Fury", "When the fury bar is full"},
	{"motions", "stab", "b", "Take a head", "Stab one on the ground. B: let go"},
	{"buttons", "a", NULL, "Straighten the sword", "Point at the screen, then press A"},
	{"buttons", "plus", "1", "Camera and pause", "Plus: behind or eyes. 1: pause"}};
static const Key without[LINES] = {
	{"motions", "left", NULL, "Strike", "Swing the remote. Push it to stab"},
	{"motions", "tilt", NULL, "Block", "Hold your weapon across his blow"},
	{"motions", "raise", NULL, "Heavy blow", "Hold it back, then strike"},
	{"buttons", "2", NULL, "Left hand", "Bash, second blade, knives"},
	{"motions", "stab", "2", "Bare hands", "Push or swing: right. 2: left"},
	{"buttons", "b", NULL, "Take and throw", "Press: take. Hold and swing: throw"},
	{"buttons", "home", NULL, "Lock on the enemy", "On or off. Off: the pad turns you"},
	{"buttons", "pad", NULL, "Walk", "Hold up to run"},
	{"buttons", "pad_sides", NULL, "Quick step", "Left, right or down twice"},
	{"buttons", "pad_up", NULL, "Kick", "Up twice"},
	{"buttons", "minus", NULL, "Next enemy", "Looks at the next one"},
	{"buttons", "minus", "pad", "Look round, look down", "Hold minus, then the pad"},
	{"buttons", "2", NULL, "Fury", "Bar full, weapon over your head: 2"},
	{"motions", "stab", "b", "Take a head", "Stab one on the ground. B: let go"},
	{"buttons", "a", NULL, "Straighten the sword", "Point at the screen, then press A"},
	{"buttons", "plus", "1", "Camera and pause", "Plus: behind or eyes. 1: pause"}};
static bool nunchuk;

void controlsOpen(int pad) { nunchuk = pad >= 0 && pad < 4 && pads[pad].nunchuk; }
bool controlsRun(const Nav &nav) {
	if (nav.dx || nav.ok) { nunchuk ^= 1; play(U_MOVE); }
	gfx2D(); rect(-120, 0, 880, 480, {14, 6, 10, 150}); uiNine("panel", 12, 86, 616, 344, 28);
	text(F_TITLE, 320, 4, 46, GOOD, 0, "Controls");
	text(F_TEXT, 320, 55, 25, WHITE, 0, nunchuk ? "With Nunchuk" : "Without Nunchuk"); uiPicMid("buttons", "arrow_left", 200, 70, 26, 26); uiPicMid("buttons", "arrow_right", 440, 70, 26, 26);
	const Key *l = nunchuk ? with : without;
	for (int i = 0; i < LINES; i++) {
		const Key &q = l[i]; const float x = i < HALF ? 28 : 326, y = 96 + i % HALF * 40.5f, z = q.key2 ? 26 : 35;
		uiPicMid(q.atlas, q.key, q.key2 ? x + 15 : x + 29, y + 21, z, z); if (q.key2) uiPicMid("buttons", q.key2, x + 45, y + 21, z, z);
		fitText(F_TITLE, x + 64, y - 1, 22, 216, GOOD, -1, q.name); fitText(F_TEXT, x + 64, y + 19, 18, 218, WHITE, -1, q.text);
	}
	menuFoot("pad_sides With or without Nunchuk   b Back"); return !nav.back;
}

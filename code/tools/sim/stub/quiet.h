#pragma once
/* What a program without pictures and sound needs in place of the graphics, the remotes and the mixer. Include it once, after sound.h, gfx.h, input.h and menu.h */
#include "../../../source/fight.h"
#include "../../../source/input.h"
#include "../../../source/sound.h"
#include "../../../source/menu.h"
#include <stdio.h>
#include <stdlib.h>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind; extern float autoSkill;

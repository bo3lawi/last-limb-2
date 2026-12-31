#pragma once
#include "gfx.h"
void drawRemote(Xf x);          /* the little model of a remote */
void wizardStart(int pad);
bool wizardRun(float dt);       /* one frame; false when finished or cancelled */

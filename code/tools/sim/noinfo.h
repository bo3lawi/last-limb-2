#pragma once
/* the sheets of info.cpp, for programs without pictures */
#include "../../source/info.h"
#include "../../source/ui.h"
__attribute__((weak)) void infoOffer(const char *, const char *, const char *, const char *, const char *, const char *, const InfoBar *, int) {}
__attribute__((weak)) void infoWeapon(int) {} __attribute__((weak)) void infoWare(int, int) {} __attribute__((weak)) void infoFoe(const Foe &) {} __attribute__((weak)) void infoTrial(int) {}
__attribute__((weak)) int shieldBars(int, InfoBar *) { return 0; } __attribute__((weak)) bool infoOffered() { return false; }
__attribute__((weak)) void uiArrow(int, float, float, float, Col) {}

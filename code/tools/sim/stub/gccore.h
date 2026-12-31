#pragma once
#include <gctypes.h>
#include <stdio.h>
extern bool simTalk;
#define SYS_Report(...) do { if (simTalk) printf(__VA_ARGS__); } while (0)
struct GXTexObj { int none; };

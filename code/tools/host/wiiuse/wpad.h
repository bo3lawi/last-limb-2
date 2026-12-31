#pragma once
#include "../gccore.h"
enum { WPAD_BUTTON_2 = 1, WPAD_BUTTON_1 = 2, WPAD_BUTTON_B = 4, WPAD_BUTTON_A = 8, WPAD_BUTTON_MINUS = 16, WPAD_BUTTON_HOME = 128, WPAD_BUTTON_LEFT = 256, WPAD_BUTTON_RIGHT = 512, WPAD_BUTTON_DOWN = 1024, WPAD_BUTTON_UP = 2048, WPAD_BUTTON_PLUS = 4096 };
enum { WPAD_ERR_NONE = 0, WPAD_CHAN_ALL = -1, WPAD_FMT_BTNS_ACC_IR = 1, WPAD_DATA_IR = 4 };
struct WPADData { u32 data_present; struct { struct { u8 visible; u16 rx, ry; } dot[4]; } ir; };
#define WPAD_Init() ((void)0)
#define WPAD_SetVRes(a, b, c) ((void)0)
#define WPAD_SetDataFormat(a, b) ((void)0)
#define WPAD_Shutdown() ((void)0)
#define WPAD_BatteryLevel(i) 100
#define WPAD_Rumble(i, on) ((void)0)
void WPAD_ScanPads(); s32 WPAD_Probe(int i, u32 *type); u32 WPAD_ButtonsHeld(int i); u32 WPAD_ButtonsDown(int i); WPADData *WPAD_Data(int i);

/* Just enough of libogc to run the whole game on a PC. gx_auto.h is made by run.sh from the GX_ names in source/. */
#include <string.h>
#pragma once
#include "gctypes.h"
#include <math.h>
#include <stdio.h>
#include <unistd.h>
#ifndef __cplusplus
#error C++ only
#endif
struct GXColor { u8 r, g, b, a; };
struct GXRModeObj { u32 viTVMode; u16 fbWidth, efbHeight, xfbHeight, viXOrigin, viYOrigin, viWidth, viHeight; u8 field_rendering, aa; u8 sample_pattern[12][2], vfilter[7]; };
struct GXTexObj { u32 v[8]; }; struct GXLightObj { u32 v[16]; };
struct guVector { f32 x, y, z; };
typedef f32 Mtx[3][4]; typedef f32 Mtx44[4][4];
#include "gx_auto.h"
void hostBegin(int prim, int n); void hostVertex(float x, float y, float z); void hostEnd();
#define GX_Begin(p, f, n) hostBegin(p, n)
#define GX_Position3f32(x, y, z) hostVertex(x, y, z)
#define GX_End() hostEnd()
#define GX_EndDispList() (hostEnd(), 1024)
void guPerspective(Mtx44 m, f32 fov, f32 aspect, f32 n, f32 f); void guLookAt(Mtx m, const guVector *e, const guVector *u, const guVector *a);
static inline void guOrtho(Mtx44 m, f32, f32, f32, f32, f32, f32) { for (int i = 0; i < 16; i++) m[i / 4][i % 4] = 0; }
static inline void guMtxIdentity(Mtx m) { for (int i = 0; i < 12; i++) m[i / 4][i % 4] = i % 5 == 0; }
#define guMtxTransApply(a, b, x, y, z) ((void)0)
#define guMtxRotRad(m, axis, a) guMtxIdentity(m)
#define guMtxConcat(a, b, o) memcpy(o, a, sizeof(Mtx))
#define IRQ_Disable() 0u
#define IRQ_Restore(l) ((void)(l))
#define ISFS_Rename(a, b) 0
enum { VI_NON_INTERLACE = 1, VI_MAX_WIDTH_NTSC = 720, VI_PAL = 1, CONF_ASPECT_16_9 = 1 };
typedef void (*VIRetraceCallback)(u32);
GXRModeObj *VIDEO_GetPreferredMode(void *); void VIDEO_WaitVSync(); void VIDEO_SetPostRetraceCallback(VIRetraceCallback);
#define VIDEO_Init() ((void)0)
#define VIDEO_Configure(m) ((void)0)
#define VIDEO_SetNextFramebuffer(f) ((void)0)
#define VIDEO_SetBlack(b) ((void)0)
#define VIDEO_Flush() ((void)0)
#define VIDEO_GetCurrentTvMode() 0
#define MEM_K0_TO_K1(p) (p)
#define SYS_AllocateFramebuffer(m) ((void *)0)
#define CONF_GetAspectRatio() CONF_ASPECT_16_9
#define DCFlushRange(p, n) ((void)0)
#define DCInvalidateRange(p, n) ((void)0)
bool SYS_MainLoop(); void SYS_Report(const char *f, ...) __attribute__((format(printf, 1, 2)));
enum { ISFS_OPEN_READ = 1, ISFS_OPEN_WRITE = 2 };
#define ISFS_Initialize() 0
s32 ISFS_Open(const char *p, int m); s32 ISFS_Read(s32 f, void *d, u32 n); s32 ISFS_Write(s32 f, const void *d, u32 n);
#define ISFS_Close(f) 0
#define ISFS_CreateFile(...) 0
#define ISFS_Delete(p) 0
#define ISFS_CreateDir(...) 0
u64 gettime(); void hostSleep(u32 us);
#define usleep hostSleep
#define TB_TIMER_CLOCK 60750
#define secs_to_ticks(s) ((u64)(s) * (TB_TIMER_CLOCK * 1000))
#define millisecs_to_ticks(s) ((u64)(s) * TB_TIMER_CLOCK)
#define microsecs_to_ticks(s) ((u64)(s) * (TB_TIMER_CLOCK / 125) / 8)
#define ticks_to_microsecs(t) (((u64)(t) * 8) / (u64)(TB_TIMER_CLOCK / 125))
#define ticks_to_millisecs(t) ((u64)(t) / (u64)TB_TIMER_CLOCK)

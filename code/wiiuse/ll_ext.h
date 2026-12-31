/* Last Limb extension driver: Motion Plus and Nunchuk at the same time.
 * Replaces the extension handling of libogc's wiiuse, which can only read one of them. */
#ifndef LL_EXT_H
#define LL_EXT_H
#include <gctypes.h>
#ifdef __cplusplus
extern "C" {
#endif

#define LL_RING 64
#define LL_KEEP 256

typedef struct {
	u64 t;          /* time base when the report arrived */
	float gyro[3];  /* rad/s, right handed, x = left, y = back, z = up; bias not removed */
	float acc[3];   /* g, same axes */
	u8 has_gyro;
	u8 fast;        /* bit per axis: measured in the fast, coarser range */
	u8 clipped;     /* turned faster than the Motion Plus can measure */
} LLSample;

typedef struct {
	/* diagnostics */
	u8 step, busy, ready;
	u8 mp, nunchuk;
	u8 id_ext[6], id_mp[6], id_active[6];
	u8 cal_ok;
	u8 cal_none;           /* nothing stored at all: a copy, measured to be far from the usual scale */
	u8 unit[10];           /* which remote and Motion Plus this is: address, then a sum of the stored calibration */
	u8 attempts;
	u32 n_mp, n_nc, n_rep;
	/* nunchuk */
	float nc_x, nc_y;      /* -1..1 */
	float nc_acc[3];       /* g */
	u8 nc_btn;             /* 1 = Z, 2 = C */
	/* samples */
	LLSample ring[LL_RING];
	volatile u32 head;
	/* internal */
	u8 pending, attach, ext_bit, retry;
	u8 ext_try, ext_ign;   /* a copy whose "something is plugged in" bit is stuck must not make us look again for ever */
	u8 odd, no_odd;        /* an unknown name taken for a Nunchuk, and that this turned out wrong */
	u8 nc_n, nc_have;      /* finding the stick's centre */
	float nc_sum[2];
	u64 t_wait, t_done, t_last_mp, t_last_nc, t_mismatch;
	u8 buf[32] __attribute__((aligned(32)));
	u8 cal[32];
	float zero[2][3], scale[2][3];
	float nc_zero[3], nc_g[3], nc_c[2], nc_r[2];
	/* the first and the latest extension reports as they came in, to study a Nunchuk that misbehaves: 6 bytes, milliseconds, step */
	u8 first[LL_KEEP][8], last[LL_KEEP][8]; u32 n_raw; u8 nc_cal[16];
} LLExt;

extern LLExt ll_ext[4];

/* Call once per frame for each remote. force = 1 restarts detection. */
void ll_ext_poll(int chan, int force);

struct wiimote_t;
void ll_ext_status(struct wiimote_t *wm, int attachment);
void ll_ext_report(struct wiimote_t *wm, const u8 *ext);

#ifdef __cplusplus
}
#endif
#endif

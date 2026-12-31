#include <stdio.h>
#include <string.h>
#include <math.h>
#include <ogcsys.h>
#include <ogc/machine/processor.h>
#include <ogc/lwp_watchdog.h>
#include "definitions.h"
#include "wiiuse_internal.h"
#include "io.h"
#include "ll_ext.h"

LLExt ll_ext[4];
static struct wiimote_t *s_wm[4];

enum { S_IDLE, S_OFF1, S_WAKE, S_OFF2, S_ID, S_NCCAL, S_MPINIT, S_MPID, S_MPCAL, S_MPON, S_CHECK, S_DONE, S_READY };

static LLExt *ext_of(struct wiimote_t *wm) { return &ll_ext[wm->unid & 3]; }

static void on_done(struct wiimote_t *wm, ubyte *data, uword len) { ext_of(wm)->pending = 0; }

static void wr(struct wiimote_t *wm, uint addr, ubyte v)
{
	LLExt *e = ext_of(wm);
	e->pending = 1;
	if (!wiiuse_write_data(wm, addr, &v, 1, on_done)) e->pending = 0;
}
static void rd(struct wiimote_t *wm, uint addr, int len)
{
	LLExt *e = ext_of(wm);
	memset(e->buf, 0, sizeof e->buf);
	e->pending = 1;
	if (!wiiuse_read_data(wm, e->buf, addr, len, on_done)) e->pending = 0;
}

static u16 be16(const u8 *p) { return (p[0] << 8) | p[1]; }

/* Real units differ a little, so use the calibration stored in the Motion Plus when it looks sane. */
static void parse_cal(LLExt *e)
{
	int b, i, ok = 1;
	static const int ord[3] = {2, 1, 0}; /* stored yaw, roll, pitch; wanted pitch(x), roll(y), yaw(z) */
	for (b = 0; b < 2; b++) {            /* 0 = fast block, 1 = slow block */
		const u8 *p = e->cal + b * 16;
		float deg = p[12] * 6.0f;
		if (deg < (b ? 90 : 400) || deg > (b ? 700 : 3000)) ok = 0;
		for (i = 0; i < 3; i++) {
			int z = be16(p + ord[i] * 2), s = be16(p + 6 + ord[i] * 2);
			int d = s > z ? s - z : z - s;
			if (z < 0x6000 || z > 0xA000 || d < 0x1800 || d > 0x7000) ok = 0;
			e->zero[b][i] = z / 4.0f;
			e->scale[b][i] = d ? deg * (M_PI / 180.0f) / (d / 4.0f) : 0;
		}
	}
	e->cal_ok = ok;
	for (b = i = 0; i < 32; i++) b |= e->cal[i];
	e->cal_none = !b;
	if (!ok)
		for (i = 0; i < 3; i++) {
			e->zero[0][i] = e->zero[1][i] = 0x1F7F;
			e->scale[1][i] = (M_PI / 180.0f) * 595.0f / 8192.0f;
			e->scale[0][i] = e->scale[1][i] * 2000.0f / 440.0f;
		}
}

static void parse_nc_cal(LLExt *e, const u8 *d)
{
	int i;
	memcpy(e->nc_cal, d, 16); e->nc_n = 0; e->nc_sum[0] = e->nc_sum[1] = 0;
	for (i = 0; i < 3; i++) {
		e->nc_zero[i] = d[i] << 2;
		e->nc_g[i] = (d[4 + i] << 2) - (d[i] << 2);
		if (e->nc_zero[i] < 300 || e->nc_zero[i] > 700 || e->nc_g[i] < 100 || e->nc_g[i] > 400) {
			e->nc_zero[i] = 512; e->nc_g[i] = 205;
		}
	}
	for (i = 0; i < 2; i++) {
		int mx = d[8 + i * 3], mn = d[9 + i * 3], c = d[10 + i * 3];
		if (mx > c + 40 && mn < c - 40) { e->nc_c[i] = c; e->nc_r[i] = ((mx - c) + (c - mn)) * 0.5f; }
		else { e->nc_c[i] = 128; e->nc_r[i] = 98; }
	}
}

static void start(LLExt *e)
{
	e->busy = 1; e->ready = 0; e->mp = 0; e->nunchuk = 0; e->pending = 0;
	e->step = S_OFF1; e->t_wait = 0; e->retry = 0; e->t_mismatch = 0;
	e->attempts++;
}

static void enter_expansion(struct wiimote_t *wm, int on)
{
	wm->exp.type = EXP_NONE;
	WIIMOTE_DISABLE_STATE(wm, WIIMOTE_STATE_EXP_FAILED);
	WIIMOTE_DISABLE_STATE(wm, WIIMOTE_STATE_EXP_HANDSHAKE);
	if (on) WIIMOTE_ENABLE_STATE(wm, WIIMOTE_STATE_EXP);
	else WIIMOTE_DISABLE_STATE(wm, WIIMOTE_STATE_EXP);
	wiiuse_set_ir_mode(wm);
	wiiuse_status(wm, NULL);
}

/* neither nothing nor anything known */
static int odd_name(const u8 *b)
{
	int i, same = 1;
	for (i = 1; i < 6; i++) if (b[i] != b[0]) same = 0;
	return !same && !(b[3] == 0x20 && (b[2] == 0xA4 || b[2] == 0xA6));
}

static void run(struct wiimote_t *wm, LLExt *e, u64 now)
{
	if (e->pending || now < e->t_wait) return;
	switch (e->step) {
	case S_OFF1: /* switches Motion Plus off; only after a moment does the extension behind it hear us */
		wr(wm, WM_EXP_MEM_ENABLE1, 0x55); e->step = S_WAKE; break;
	case S_WAKE:
		wr(wm, WM_EXP_MEM_ENABLE1, 0x55); e->step = S_OFF2; e->t_wait = now + millisecs_to_ticks(60); break;
	case S_OFF2:
		wr(wm, WM_EXP_MEM_ENABLE2, 0x00); e->step = S_ID;
		e->t_wait = now + millisecs_to_ticks(120); break;
	case S_ID:
		rd(wm, WM_EXP_ID, 6); e->step = S_NCCAL; break;
	case S_NCCAL:
		memcpy(e->id_ext, e->buf, 6);
		e->nunchuk = e->buf[2] == 0xA4 && e->buf[3] == 0x20 && e->buf[4] == 0 && e->buf[5] == 0;
		e->odd = 0;
		if (!e->nunchuk && !e->no_odd && e->attach && odd_name(e->buf)) { /* perhaps misread: ask again, then believe it is a copied Nunchuk */
			if (e->retry++ < 3) { e->step = S_ID; e->t_wait = now + millisecs_to_ticks(60); break; }
			e->nunchuk = e->odd = 1;
		}
		if (e->nunchuk) rd(wm, WM_EXP_MEM_CALIBR, 16);
		e->step = S_MPINIT; break;
	case S_MPINIT:
		if (e->nunchuk) parse_nc_cal(e, e->buf);
		wr(wm, WM_EXP_MOTION_PLUS_ENABLE, 0x55);
		e->step = S_MPID; e->t_wait = now + millisecs_to_ticks(40); break;
	case S_MPID:
		rd(wm, 0x04A600FA, 6); e->step = S_MPCAL; break;
	case S_MPCAL:
		memcpy(e->id_mp, e->buf, 6);
		if (e->buf[5] != 0x05) { e->step = S_DONE; break; }
		rd(wm, 0x04A60020, 32); e->step = S_MPON; break;
	case S_MPON:
		memcpy(e->cal, e->buf, 32); parse_cal(e);
		wr(wm, WM_EXP_MOTION_PLUS_MODE, e->nunchuk ? 0x05 : 0x04);
		e->step = S_CHECK; e->t_wait = now + millisecs_to_ticks(150); e->id_active[5] = 0; e->retry = 0; break;
	case S_CHECK:
		if (e->retry && e->buf[2] == 0xA4 && e->buf[5] == 0x05) {
			memcpy(e->id_active, e->buf, 6); e->mp = 1; e->step = S_DONE; break;
		}
		if (e->retry++ >= 6) { memcpy(e->id_active, e->buf, 6); e->step = S_DONE; break; }
		rd(wm, WM_EXP_ID, 6); e->t_wait = now + millisecs_to_ticks(80); break;
	case S_DONE:
		if (e->mp) {
			u32 h = 2166136261u; int i;
			for (i = 0; i < 32; i++) h = (h ^ e->cal[i]) * 16777619u;
			memcpy(e->unit, &wm->bdaddr, 6); memcpy(e->unit + 6, &h, 4);
		}
		e->ext_bit = e->nunchuk; e->n_raw = 0;
		if (e->nunchuk) e->ext_try = e->ext_ign = 0;
		else if (e->ext_try >= 3) e->ext_ign = 1;
		enter_expansion(wm, e->mp || e->nunchuk);
		e->busy = 0; e->ready = 1; e->step = S_READY;
		e->t_done = e->t_last_mp = e->t_last_nc = now;
		SYS_Report("LL remote %d: try %d ext %02x%02x%02x%02x%02x%02x mp %02x%02x%02x%02x%02x%02x active %02x%02x%02x%02x%02x%02x -> mp=%d nunchuk=%d cal=%d\n",
			wm->unid, e->attempts, e->id_ext[0], e->id_ext[1], e->id_ext[2], e->id_ext[3], e->id_ext[4], e->id_ext[5],
			e->id_mp[0], e->id_mp[1], e->id_mp[2], e->id_mp[3], e->id_mp[4], e->id_mp[5],
			e->id_active[0], e->id_active[1], e->id_active[2], e->id_active[3], e->id_active[4], e->id_active[5],
			e->mp, e->nunchuk, e->cal_ok);
		break;
	}
}

/* An answer can get lost on the radio. Without this the queue would wait for it for ever. */
static void unstick(struct wiimote_t *wm, u64 now)
{
	static struct cmd_blk_t *last[4]; static u64 since[4]; static u8 tries[4];
	int i = wm->unid & 3;
	struct cmd_blk_t *c = wm->cmd_head;
	if (c != last[i]) { last[i] = c; since[i] = now; tries[i] = 0; return; }
	if (!c || c->state != CMD_SENT) { since[i] = now; return; }
	if (now - since[i] < millisecs_to_ticks(300)) return;
	since[i] = now;
	if ((c->data[0] != WM_CMD_READ_DATA || c->cb != on_done) && tries[i]++ < 4) {
		SYS_Report("LL remote %d: command %02x was not answered, sending it again\n", i, c->data[0]);
		c->state = CMD_READY;
		wiiuse_send_next_command(wm);
		return;
	}
	SYS_Report("LL remote %d: gave up on command %02x\n", i, c->data[0]);
	wm->cmd_head = c->next;
	c->state = CMD_DONE;
	if (c->cb == on_done) c->cb(wm, NULL, 0);
	__lwp_queue_append(&wm->cmdq, &c->node);
	last[i] = NULL;
	wiiuse_send_next_command(wm);
}

void ll_ext_poll(int chan, int force)
{
	u32 level;
	LLExt *e = &ll_ext[chan];
	struct wiimote_t *wm;
	u64 now = gettime();
	_CPU_ISR_Disable(level);
	wm = s_wm[chan];
	if (wm && WIIMOTE_IS_CONNECTED(wm)) unstick(wm, now);
	if (!wm || !WIIMOTE_IS_CONNECTED(wm) || !WIIMOTE_IS_SET(wm, WIIMOTE_STATE_HANDSHAKE_COMPLETE)) {
		if (e->step != S_IDLE) { u32 h = e->head; memset(e, 0, sizeof *e); e->head = h; }
		s_wm[chan] = NULL;
		_CPU_ISR_Restore(level);
		return;
	}
	if (e->step == S_IDLE) start(e);
	else if (e->ready) {
		int bad = 0;
		if (force) { bad = 1; e->attempts = 0; }
		else if (e->mp) {
			if (now - e->t_last_mp > secs_to_ticks(1)) bad = 1;           /* went silent */
			if (e->nunchuk && now - e->t_last_nc > secs_to_ticks(1)) { bad = 1; if (e->odd) e->no_odd = 1; }   /* pulled out: only its silence counts, the bit is wrong on some copies */
			if (!e->nunchuk && e->ext_bit && !e->ext_ign) bad = 2;        /* plugged in */
		} else if (e->attach != e->nunchuk) bad = 1;
		if (!bad) e->t_mismatch = 0;
		else if (!e->t_mismatch) e->t_mismatch = now;
		if (force || (bad && now - e->t_mismatch > millisecs_to_ticks(400) && now - e->t_done > secs_to_ticks(e->attempts < 5 ? 1 : 6))) {
			if (bad == 2) e->ext_try++;
			if (force) e->ext_try = e->ext_ign = e->no_odd = 0;
			start(e);
		}
		else if (!e->mp && e->attempts < 3 && now - e->t_done > secs_to_ticks(1)) start(e);
	}
	if (e->busy) run(wm, e, now);
	_CPU_ISR_Restore(level);
}

void ll_ext_status(struct wiimote_t *wm, int attachment)
{
	if (wm->unid > 3) return;
	s_wm[wm->unid] = wm;
	ext_of(wm)->attach = attachment;
}

void ll_ext_report(struct wiimote_t *wm, const u8 *b)
{
	LLExt *e;
	LLSample *s;
	int i, is_mp = 0;
	if (wm->unid > 3) return;
	s_wm[wm->unid] = wm;
	e = ext_of(wm);
	e->n_rep++;
	s = &e->ring[e->head % LL_RING];
	s->t = gettime();
	s->has_gyro = 0;
	s->acc[0] = ((int)wm->accel.x - (int)wm->accel_calib.cal_zero.x) / (float)(wm->accel_calib.cal_g.x ? wm->accel_calib.cal_g.x : 100);
	s->acc[1] = ((int)wm->accel.y - (int)wm->accel_calib.cal_zero.y) / (float)(wm->accel_calib.cal_g.y ? wm->accel_calib.cal_g.y : 100);
	s->acc[2] = ((int)wm->accel.z - (int)wm->accel_calib.cal_zero.z) / (float)(wm->accel_calib.cal_g.z ? wm->accel_calib.cal_g.z : 100);
	if (b && e->ready) {
		if (e->nunchuk) {
			u8 *k = e->n_raw < LL_KEEP ? e->first[e->n_raw] : e->last[e->n_raw % LL_KEEP];
			memcpy(k, b, 6); k[6] = (u8)ticks_to_millisecs(s->t); k[7] = e->attempts; e->n_raw++;
		}
		if (e->mp) {
			is_mp = (b[5] & 2) != 0;
			e->ext_bit = b[4] & 1; if (!e->ext_bit) e->ext_try = e->ext_ign = 0;
		}
		if (is_mp) {
			int slow[3] = { b[3] & 1, (b[4] >> 1) & 1, (b[3] >> 1) & 1 };
			int v[3] = { b[2] | ((b[5] & 0xFC) << 6), b[1] | ((b[4] & 0xFC) << 6), b[0] | ((b[3] & 0xFC) << 6) };
			s->fast = s->clipped = 0;
			for (i = 0; i < 3; i++) {
				s->gyro[i] = (v[i] - e->zero[slow[i]][i]) * e->scale[slow[i]][i];
				if (!slow[i]) s->fast |= 1 << i;
				if (v[i] < 60 || v[i] > 16323) s->clipped = 1;
			}
			s->has_gyro = 1;
			e->n_mp++; e->t_last_mp = s->t;
		} else if (e->nunchuk) {
			int z, c;
			if (e->mp) { z = !(b[5] & 4); c = !(b[5] & 8); }
			else { z = !(b[5] & 1); c = !(b[5] & 2); }
			e->nc_btn = (z ? 1 : 0) | (c ? 2 : 0);
			/* nobody pushes the stick in the moment it is found, so that is its middle; what a copy has stored is often wrong */
			if (e->nc_n < 16) {
				e->nc_sum[0] += b[0]; e->nc_sum[1] += b[1];
				if (++e->nc_n == 16) for (i = 0; i < 2; i++) { float m = e->nc_sum[i] / 16; if (m > 96 && m < 160) e->nc_c[i] = m; }
			}
			for (i = 0; i < 2; i++) {
				float v = (b[i] - e->nc_c[i]) / e->nc_r[i] * 1.05f;
				v = v > 1 ? 1 : v < -1 ? -1 : v;
				if (i) e->nc_y = v; else e->nc_x = v;
			}
			for (i = 0; i < 3; i++) {
				int raw = (i == 2 && e->mp) ? ((b[4] & 0xFE) << 2) : (b[2 + i] << 2);
				e->nc_acc[i] = (raw + 2 - e->nc_zero[i]) / e->nc_g[i];
			}
			e->n_nc++; e->t_last_nc = s->t;
		}
	}
	e->head++;
}

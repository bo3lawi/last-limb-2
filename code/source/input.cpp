#include "input.h"
#include "prof.h"
#include "save.h"
#include "assets.h"
#include "fight.h"
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <ogc/lwp_watchdog.h>
#include <string.h>
extern "C" {
#include "../wiiuse/ll_ext.h"
}
Pad pads[4];
static float rumble[4];

/* remote axes (left, back, up) to game axes (right, up, back) */
static V3 w2g(const float *v) { return {-v[0], v[2], v[1]}; }

static void store(Pad &p) { if (p.mp && p.tr.learned > p.savedAt) { saveStore(p.unit, p.tr, p.guided); p.savedAt = p.tr.learned; } }
void inputSaveNow(int i) { Pad &p = pads[i]; saveStore(p.unit, p.tr, p.guided); p.savedAt = p.tr.learned; saveFlush(); }
bool useBar = true;
/* 20 bytes a report: time in microseconds, gyro in mrad/s, accelerometer in 1/4000 g, flags, step */
struct Raw { u32 us; s16 g[3], a[3]; u8 flags, step; u16 zero; };
static struct Recording { char magic[4]; u32 n; u8 cal[32], unit[10], pad[14]; Raw r[36000]; } *raw;    /* in MEM2: the program itself fills most of MEM1 */
static int recPad = -1, recStep;
void inputRecord(int i) {
	if (!raw && !(raw = (Recording *)mem2New(sizeof(Recording)))) return;
	memset(raw, 0, 64); memcpy(raw->magic, "LLR1", 4); memcpy(raw->cal, ll_ext[i].cal, 32); memcpy(raw->unit, pads[i].unit, 10); recPad = i; }
void inputRecordMark(int step) { recStep = step; }
void inputRecordEnd() { if (recPad < 0) return; recPad = -1; saveRaw(raw, 64 + raw->n * sizeof(Raw)); }
static s16 s16of(float v) { return (s16)clampf(v, -32767, 32767); }

void inputSave() { for (auto &p : pads) store(p); saveFlush(); inputNote(); }
void inputNote() {
	static struct { char magic[4]; u32 pad, frames, mp, nc; u8 idExt[6], idMp[6], idAct[6], cal[16], mode, attempts; float stick[4], up[4], g[2], rate[2]; u8 first[LL_KEEP][8], last[LL_KEEP][8]; } n ATTRIBUTE_ALIGN(32);
	static u32 had;
	for (int i = 0; i < 4; i++) {
		const LLExt &e = ll_ext[i]; const Pad &p = pads[i]; if (!e.ready || !e.nunchuk || e.n_raw < 60 || e.n_raw == had) continue;
		memcpy(n.magic, "LLN1", 4); n.pad = i; n.frames = had = e.n_raw; n.mp = e.n_mp; n.nc = e.n_nc; memcpy(n.idExt, e.id_ext, 6); memcpy(n.idMp, e.id_mp, 6); memcpy(n.idAct, e.id_active, 6); memcpy(n.cal, e.nc_cal, 16);
		n.mode = e.mp; n.attempts = e.attempts; memcpy(n.stick, p.stickSeen, 16); memcpy(n.up, p.tiltSeen, 16); n.g[0] = p.gSeen[0]; n.g[1] = p.gSeen[1]; n.rate[0] = p.rateMp; n.rate[1] = p.rateNc;
		memcpy(n.first, e.first, sizeof n.first); memcpy(n.last, e.last, sizeof n.last); saveRaw(&n, sizeof n, true); return;
	}
}
/* the gyro's zero point of remotes that were here before: one that comes back in the middle of a duel need not be laid down again */
static struct { u8 unit[10]; bool known; V3 bias; } seen[8]; static int seenN;
static void leaves(const Pad &p) {
	if (!p.mp || !p.tr.calibrated) return;
	int k = 0; while (k < 8 && !(seen[k].known && !memcmp(seen[k].unit, p.unit, 10))) k++;
	if (k == 8) k = seenN++ % 8;
	memcpy(seen[k].unit, p.unit, 10); seen[k].known = true; seen[k].bias = p.tr.bias;
}
static void returns(Pad &p) { for (auto &s : seen) if (s.known && !memcmp(s.unit, p.unit, 10)) { p.tr.bias = s.bias; p.tr.calibrated = true; } }
static void clear(Pad &p) { memset((void *)&p, 0, sizeof p); p.q = p.shield = QID; p.arm.init(); p.tr.init(); }

static double seconds(u64 t) { static u64 t0 = 0; if (!t0) t0 = t - secs_to_ticks(10); return (double)(s64)(t - t0) / (TB_TIMER_CLOCK * 1000.0); }

void inputInit(const char *self) {
	saveInit(self);
	WPAD_Init();
	WPAD_SetVRes(WPAD_CHAN_ALL, 640, 480);
	WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC_IR);
	for (auto &p : pads) clear(p);
}
void inputRecentre(int i) {
	if (i < 0 || i > 3) return; /* a hand without a remote */
	Pad &p = pads[i];
	V3 f = rot(p.q, v3(0, 0, -1));
	if (fabsf(f.y) > .85f) { V3 u = rot(p.q, v3(0, 1, 0)); f = f.y > 0 ? -u : u; } /* held straight up or down */
	float a = -atan2f(-f.x, -f.z);
	p.tr.turn(a); p.q = qnorm(rotY(a) * p.q);
	if (p.nunchuk) p.arm.centre();
}
void inputRetry(int i) { ll_ext_poll(i, 1); }
bool rumbleOn = true;
void inputRumble(int i, float s) { if (rumbleOn && i >= 0 && s > rumble[i]) rumble[i] = s; }

/* without Motion Plus only the tilt is known */
static void tiltOnly(Track &t, V3 acc) {
	float g = len(acc);
	if (g < .75f || g > 1.25f) return;
	t.q = qnorm(t.q * qexp(cross(acc * (1 / g), rot(conj(t.q), v3(0, 1, 0))) * .14f));
}

void inputUpdate(float dt) {
	profMark(P_INPUT);
#ifdef LL_DROP   /* test build: the first remote is thrown out every so many seconds */
	static float drop; if ((drop += dt) > LL_DROP) { drop = 0; SYS_Report("LL drops a remote: %d\n", WPAD_Disconnect(0)); }
#endif
	WPAD_ScanPads();
	u64 now = gettime();
	for (int i = 0; i < 4; i++) {
		Pad &p = pads[i]; LLExt &e = ll_ext[i];
		u32 type;
		p.conn = WPAD_Probe(i, &type) == WPAD_ERR_NONE;
		ll_ext_poll(i, 0);
		if (!p.conn) { if (p.hadConn) { SYS_Report("LL remote %d: gone\n", i); leaves(p); store(p); saveFlush(); clear(p); p.tail = e.head; } rumble[i] = 0; continue; }
		if (!p.hadConn) { clear(p); p.conn = true; p.hadConn = 1; p.tail = e.head; }
		p.held = WPAD_ButtonsHeld(i); p.down = WPAD_ButtonsDown(i);
		p.mp = e.ready && e.mp; p.nunchuk = e.ready && e.nunchuk; p.searching = e.busy;
		p.battery = WPAD_BatteryLevel(i); p.calOk = e.cal_ok;
		memcpy(p.idExt, e.id_ext, 6); memcpy(p.idMp, e.id_mp, 6); memcpy(p.idAct, e.id_active, 6);
		if (p.mp && memcmp(p.unit, e.unit, 10)) {
			memcpy(p.unit, e.unit, 10);
			p.known = saveLoad(p.unit, p.tr, p.guided); p.savedAt = p.tr.learned;
			if (!p.known && e.cal_none) p.tr.copyRemote();
			returns(p);
			SYS_Report("LL remote %d: unit %02x%02x%02x%02x%02x%02x/%02x%02x%02x%02x %s, %d moves\n", i, p.unit[0], p.unit[1], p.unit[2], p.unit[3], p.unit[4], p.unit[5], p.unit[6], p.unit[7], p.unit[8], p.unit[9], p.known ? "known" : "new", p.tr.learned);
		}
		/* save now and then, but not in the middle of a fight: the picture stops for about 60 ms while it writes */
		p.saveT += dt;
		if (p.saveT > (game.state == R_FIGHT ? 300 : 10) && p.tr.learned >= p.savedAt + 5 && len(p.w) < .3f) { p.saveT = 0; store(p); saveFlush(); }
		Q before = p.q;
		u32 head = e.head;
		if (head - p.tail > LL_RING - 8) p.tail = head - (LL_RING - 8);
		for (; p.tail != head; p.tail++) {
			LLSample s = e.ring[p.tail % LL_RING];
			V3 acc = w2g(s.acc), raw_ = w2g(s.gyro);
			p.acc = acc;
			if (i == recPad && raw->n < 36000) raw->r[raw->n++] = {(u32)ticks_to_microsecs(s.t), {s16of(raw_.x * 1000), s16of(raw_.y * 1000), s16of(raw_.z * 1000)}, {s16of(acc.x * 4000), s16of(acc.y * 4000), s16of(acc.z * 4000)}, (u8)(s.has_gyro | s.fast << 1 | s.clipped << 4), (u8)recStep, 0};
			/* remote axes left, back, up are bits 0, 1, 2; the game wants x, up, back */
			bool fast[3] = {(s.fast & 1) != 0, (s.fast & 4) != 0, (s.fast & 2) != 0};
			if (p.mp || s.has_gyro) p.tr.sample(seconds(s.t), s.has_gyro ? &raw_ : NULL, fast, s.clipped, acc);
			if (s.has_gyro) {
				float h = p.tPrev ? clampf(ticks_to_microsecs(s.t - p.tPrev) * 1e-6f, 0, .05f) : 0; p.tPrev = s.t;
				/* a push towards the screen: forward acceleration without gravity, forgotten quickly */
				float sp = len(p.tr.w), fwd = -(acc - p.tr.off - rot(conj(p.tr.q), v3(0, 1, 0))).z;
				p.tv = (p.tv + pushOf(fwd, sp) * PUSH_GAIN * 9.8f * h) * (1 - 4 * h);
				p.reach = clampf((p.reach + p.tv * h) * (1 - 4 * h), -.1f, .35f);
			} else if (!p.mp) { /* without Motion Plus nobody knows how fast it turns: a push is what goes forward and hardly aside */
				float h = p.tPrev ? clampf(ticks_to_microsecs(s.t - p.tPrev) * 1e-6f, 0, .05f) : 0; p.tPrev = s.t;
				const V3 a = acc - rot(conj(p.tr.q), v3(0, 1, 0)); const float fwd = -a.z, aside = sqrtf(a.x * a.x + a.y * a.y);
				p.tv = (p.tv + pushOf(aside < .3f + .6f * fabsf(fwd) ? fwd : 0, 0) * PUSH_GAIN * 9.8f * h) * (1 - 4 * h);
				p.reach = clampf((p.reach + p.tv * h) * (1 - 4 * h), -.1f, .35f); tiltOnly(p.tr, acc);
			}
		}
		p.thrust += (p.reach - p.thrust) * fminf(1, 30 * dt);   /* reports may come in bunches */
		if (p.mp) { p.w = p.tr.nowW; p.calibrated = p.tr.calibrated; p.drift = len(p.tr.bias) * 57.3f; p.q = p.tr.ahead(seconds(now), .010f); }
		else p.q = p.tr.q;
		if (!p.mp) { p.w = lerp(p.w, qlog(conj(before) * p.q) * (1 / fmaxf(dt, .001f)), .5f); p.calibrated = true; }
		/* the sensor bar quietly removes sideways drift while pointing at the TV */
		WPADData *d = WPAD_Data(i);
		p.pointer = false;
		if (useBar && d && (d->data_present & WPAD_DATA_IR)) {
			int n = 0; float sx = 0, sy = 0;
			for (int k = 0; k < 4; k++) if (d->ir.dot[k].visible) { sx += d->ir.dot[k].rx; sy += d->ir.dot[k].ry; n++; }
			V3 f = rot(p.tr.q, v3(0, 0, -1)), r = rot(p.tr.q, v3(1, 0, 0));
			if (n >= 2 && n <= 3) {
				p.pointer = true;
				/* offset of the bar in the camera, turned upright */
				float cx = (sx / n - 512) / 1024 * .73f, cy = (sy / n - 384) / 1024 * .73f;
				float roll = atan2f(-r.y, sqrtf(r.x * r.x + r.z * r.z));
				float ux = cx * cosf(roll) - cy * sinf(roll);
				ux = atanf(ux);             /* pointing left moves the bar to the right in the picture, which counts down */
#ifdef LL_DEBUG
				static int dbg; if (++dbg % 40 == 0) SYS_Report("LL bar yaw %.1f from camera %.1f roll %.1f pitch %.1f n %d\n", atan2f(-f.x, -f.z) * 57.3f, ux * 57.3f, roll * 57.3f, asinf(f.y) * 57.3f, n);
#endif
				if (len(p.w) < 1.5f && fabsf(f.y) < .5f && fabsf(roll) < .6f) {
					if (p.mp) p.tr.bar(-ux, dt);
					else { float err = -ux - atan2f(-f.x, -f.z); if (fabsf(err) < .7f) p.tr.q = qnorm(rotY(err * fminf(1, 6 * dt)) * p.tr.q); }
				}
			}
		}
		/* Nunchuk */
		p.nx = p.ny = 0; p.nbtn = 0;
		if (p.nunchuk) {
			float m = sqrtf(e.nc_x * e.nc_x + e.nc_y * e.nc_y);
			if (m > .18f) { float k = fminf(1, (m - .18f) / .52f) / m;   /* copies often do not reach the rim */ p.nx = e.nc_x * k; p.ny = e.nc_y * k; }
			p.nbtn = e.nc_btn;
			V3 a = w2g(e.nc_acc); p.arm.step(a, len(p.w), dt); p.up = p.arm.up; p.side = p.arm.side;
			p.shield = rotX(p.up * 1.2f) * rotZ(-p.side * 1.2f);   /* for the second sword */
			p.stickSeen[0] = fminf(p.stickSeen[0], e.nc_x); p.stickSeen[1] = fmaxf(p.stickSeen[1], e.nc_x); p.stickSeen[2] = fminf(p.stickSeen[2], e.nc_y); p.stickSeen[3] = fmaxf(p.stickSeen[3], e.nc_y);
			p.tiltSeen[0] = fminf(p.tiltSeen[0], p.arm.up_); p.tiltSeen[1] = fmaxf(p.tiltSeen[1], p.arm.up_); p.tiltSeen[2] = fminf(p.tiltSeen[2], p.arm.side_); p.tiltSeen[3] = fmaxf(p.tiltSeen[3], p.arm.side_);
			p.gSeen[0] += (len(a) - p.gSeen[0]) * .01f; p.gSeen[1] = fmaxf(p.gSeen[1], len(a));
		}
		p.rateT += dt;
		if (p.rateT >= 1) {
			p.rateMp = (e.n_mp - p.lastMp) / p.rateT; p.rateNc = (e.n_nc - p.lastNc) / p.rateT;
			p.lastMp = e.n_mp; p.lastNc = e.n_nc; p.rateT = 0;
		}
		static float rep[4];
		if ((rep[i] += dt) > 5) {
			rep[i] = 0;
			SYS_Report("LL remote %d: step %d pending %d reports %u mp=%d nunchuk=%d gyro %.0f/s nunchuk %.0f/s drift %.2f deg/s calibrated=%d bar=%d\n", i, e.step, e.pending, (unsigned)e.n_rep, p.mp, p.nunchuk,
				p.rateMp, p.rateNc, p.drift, p.calibrated, p.pointer);
			const Track &t = p.tr;
			SYS_Report("LL tuning %d: %d moves, scale %.3f %.3f %.3f fast %.3f %.3f %.3f, level %.3f %.3f %.3f, period %.1f ms\n", i, t.learned,
				t.gain[0], t.gain[1], t.gain[2], t.gain[3], t.gain[4], t.gain[5], t.off.x, t.off.y, t.off.z, t.per * 1000);
		}
		bool on = rumble[i] > 0;
		static bool was[4];
		if (on != was[i]) { WPAD_Rumble(i, on); was[i] = on; }
		if (on) rumble[i] -= dt;
	}
}

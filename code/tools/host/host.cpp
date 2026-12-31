/* Runs the whole game on a PC without pictures or sound, as fast as it goes, with sanitizers watching: remotes held by
 * nobody press every button, swing, fall asleep, disconnect, come back under another number, lose their Nunchuk.
 * See run.sh. Usage: soak <seed> <frames> <calm|wild|LL_AUTO builds: anything> */
#include "../../source/fight.h"
#include "../../source/input.h"
#include "../../source/items.h"
#include "../../source/place.h"
#include <wiiuse/wpad.h>
#include <stdarg.h>
#include <string.h>
#include <random>
extern "C" {
#include "../../wiiuse/ll_ext.h"
}
LLExt ll_ext[4];
static std::mt19937 R; static float rf(float a, float b) { return a + (b - a) * (R() % 100000) / 100000.f; } static bool one(int n) { return R() % n == 0; }
static u64 now_ = secs_to_ticks(100); static long frame, frames; static bool wild, talk; static VIRetraceCallback onVsync; static long bad;
static void fail(const char *s) { if (bad++ < 20) { printf("frame %ld: %s\n", frame, s); } }
u64 gettime() { return now_ += 40; }
void hostSleep(u32 us) { now_ += microsecs_to_ticks(us); }
void SYS_Report(const char *f, ...) { char s[600]; va_list a; va_start(a, f); int n = vsnprintf(s, sizeof s, f, a); va_end(a); if (n >= 500) fail("long report"); if (talk || strstr(s, "nan")) printf("%ld: %s", frame, s); }

/* ---- drawing: counts corners and looks for numbers that are none */
static int want, got; static long corners, most;
void hostBegin(int, int n) { if (want != got) fail("corners do not match GX_Begin"); want = n; got = 0; if (n < 3) fail("GX_Begin with too few corners"); }
void hostVertex(float x, float y, float z) { got++; corners++; if (!(fabsf(x) < 1e4f && fabsf(y) < 1e4f && fabsf(z) < 1e4f)) fail("a corner is nowhere"); }
void hostEnd() { if (want != got) fail("corners do not match GX_End"); want = got = 0; }
void guPerspective(Mtx44 m, f32 fov, f32 aspect, f32, f32) { memset(m, 0, sizeof(Mtx44)); float c = 1 / tanf(fov * M_PI / 360); m[0][0] = c / aspect; m[1][1] = c; }
void guLookAt(Mtx m, const guVector *e, const guVector *u, const guVector *a) {
	V3 E = {e->x, e->y, e->z}, b = norm(E - v3(a->x, a->y, a->z)), r = norm(cross(v3(u->x, u->y, u->z), b)), U = cross(b, r); V3 k[3] = {r, U, b};
	for (int i = 0; i < 3; i++) { m[i][0] = k[i].x; m[i][1] = k[i].y; m[i][2] = k[i].z; m[i][3] = -dot(k[i], E); }
}
static GXRModeObj mode_ = {0, 640, 480, 480, 0, 0, 640, 480, 0, 0, {}, {}};
GXRModeObj *VIDEO_GetPreferredMode(void *) { return &mode_; }
void VIDEO_SetPostRetraceCallback(VIRetraceCallback f) { onVsync = f; }
void VIDEO_WaitVSync() { u64 f = microsecs_to_ticks(16683); now_ = (now_ / f + 1) * f; if (onVsync) onVsync(0); }
void hostVoice(const void *p, int n, int hz, int l) { if (!p || n <= 0) fail("sound without data"); if (hz < 1000 || hz > 144000) fail("sound with a strange speed"); (void)l; }

/* ---- storage */
static u8 disk[400000]; static u32 used, at;
s32 ISFS_Open(const char *n, int) { at = 0; return strstr(n, "walk.txt") ? getenv("WALK") ? 4 : -106 : 3; }      /* WALK: the words of source/walk.cpp, with XTRA=-DLL_WALK */
s32 ISFS_Read(s32 fd, void *d, u32 n) { if (fd == 4) { strncpy((char *)d, getenv("WALK"), n); return (s32)strlen((char *)d); } u32 k = n < used - at ? n : used - at; memcpy(d, disk + at, k); at += k; return k; }
s32 ISFS_Write(s32, const void *d, u32 n) { if (at + n > sizeof disk) return -1; memcpy(disk + at, d, n); at += n; if (n < 5000 && at == n) used = n; return n; }

/* ---- remotes */
static struct Hand { bool on, mp, nun, still; u32 held, down; Q q; V3 axis; float speed, t; int unit; double due; WPADData d; } H[4];
static void plug(int i, bool on) {
	Hand &h = H[i]; LLExt &e = ll_ext[i]; h.on = on; u32 head = e.head; memset((void *)&e, 0, sizeof e); e.head = head; h.held = h.down = 0; if (!on) return;
	h.q = QID; e.ready = 1; e.mp = h.mp; e.nunchuk = h.nun; memset(e.unit, h.unit + 1, 10); e.cal_none = h.unit & 1;
}
void WPAD_ScanPads() {
	static bool begun; float dt = 1 / 60.f;
	if (!begun) { begun = true; for (int i = 0; i < 4; i++) { H[i].unit = i; H[i].mp = i != 2; H[i].nun = i != 1; } plug(0, true); plug(1, true); }
	for (int i = 0; i < 4; i++) {
		Hand &h = H[i]; LLExt &e = ll_ext[i];
		if (wild && one(h.on ? 1500 : 500)) { if (!h.on) { h.unit = R() % 6; h.mp = !one(5); h.nun = one(2); } plug(i, !h.on); }
		if (!h.on) continue;
		if (wild && one(1500)) { h.nun ^= 1; e.ready = 0; e.busy = 1; }       /* the Nunchuk goes in or out: looked for again */
		else if (e.busy && one(60)) { e.busy = 0; e.ready = 1; e.mp = h.mp; e.nunchuk = h.nun; }
		u32 was = h.held; h.held = 0;
		static const u32 B[] = {WPAD_BUTTON_A, WPAD_BUTTON_B, WPAD_BUTTON_PLUS, WPAD_BUTTON_MINUS, WPAD_BUTTON_1, WPAD_BUTTON_2, WPAD_BUTTON_UP, WPAD_BUTTON_DOWN, WPAD_BUTTON_LEFT, WPAD_BUTTON_RIGHT};
		static const int rare[] = {90, 200, 400, 4000, 6000, 3000, 20, 60, 60, 60};
		for (int k = 0; k < 10; k++) if (was & B[k] ? !one(k > 5 ? 40 : 5) : one(rare[k] * (wild ? 1 : 2))) h.held |= B[k];
		h.down = h.held & ~was;
		if ((h.t -= dt) <= 0) { h.t = rf(.1f, 1.2f); h.still = one(3); if (one(40)) h.t = 5; h.axis = norm(v3(rf(-1, 1), rf(-1, 1), rf(-1, 1))); h.speed = h.still ? 0 : one(12) ? rf(20, 60) : rf(1, 18); }
		e.nc_x = rf(-1, 1); e.nc_y = rf(-.3f, 1); e.nc_btn = R() & 3; for (float &a : e.nc_acc) a = one(300) ? 0 : rf(-1.5f, 1.5f);
		h.d.data_present = one(4) ? WPAD_DATA_IR : 0; for (auto &d : h.d.ir.dot) d = {(u8)one(2), (u16)(R() % 1024), (u16)(R() % 768)};
		if (wild && one(700)) h.due -= rf(0, .4f);                              /* the radio goes quiet, then everything at once */
		for (h.due += dt; h.due > 0; h.due -= .005f) {
			h.q = qnorm(h.q * qexp(h.axis * (h.speed * .005f)));
			LLSample &s = e.ring[e.head % LL_RING]; V3 w = h.axis * h.speed, a = rot(conj(h.q), v3(0, 1, 0)); float n = h.still ? .002f : .05f;
			s.t = now_ - microsecs_to_ticks((int)(h.due * 1e6)); s.has_gyro = e.ready && e.mp && (!e.nunchuk || (e.head & 1)); s.fast = h.speed > 9 ? R() & 7 : 0; s.clipped = h.speed > 35;
			float g[3] = {-w.x, w.z, w.y}, c[3] = {-a.x, a.z, a.y}; for (int k = 0; k < 3; k++) { s.gyro[k] = g[k] + rf(-n, n); s.acc[k] = c[k] + rf(-n, n); if (wild && one(4000)) s.acc[k] = rf(-8, 8); }
			if (wild && one(5000)) memset(s.acc, 0, sizeof s.acc);
			e.head++; e.n_rep++;
		}
	}
}
s32 WPAD_Probe(int i, u32 *) { return H[i].on ? WPAD_ERR_NONE : -1; }
u32 WPAD_ButtonsHeld(int i) { return H[i].held; }
u32 WPAD_ButtonsDown(int i) { return H[i].down; }
WPADData *WPAD_Data(int i) { return &H[i].d; }
extern "C" void ll_ext_poll(int, int) {}

/* ---- after every frame: is everything still where it can be? */
static bool okV(V3 v, float m) { return fabsf(v.x) < m && fabsf(v.y) < m && fabsf(v.z) < m; }
static bool okQ(Q q) { float l = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w; return l > .98f && l < 1.02f; }
/* every other seed: open fights among pits, fire, spikes, swinging blades, pillars and a wall */
static bool odd; static void furnish() {
	placePlain(); if (game.mode != G_OPEN) return;
	for (hazardN = 0; hazardN < 5; hazardN++) hazards[hazardN] = {(u8)(1 + R() % 4), v3(rf(-5, 5), 0, rf(-5, 5)), rf(.4f, 1.4f), rf(.4f, 1.4f), rf(0, 3), rf(0, 6)};
	for (int i = 0; i < 3; i++) ground.block[ground.blocks++] = {rf(-5, 5), rf(-5, 5), rf(.2f, .6f), rf(.8f, 3)};
	ground.wall[ground.walls++] = {rf(-5, 5), rf(-5, 5), rf(-5, 5), rf(-5, 5), 2}; placeReady();
}
bool SYS_MainLoop() {
	if (odd && frame % 1500 == 10) furnish();

	static int mb, mp, mj, over; static long rounds; static int st;
	if (want != got) fail("unfinished drawing");
	int nb = 0, np = 0, nj = 0, refs = 0;
	for (auto &b : bodies) if (b.used) {
		nb++; refs += b.np;
		if (!okV(b.pos, 30) || !okV(b.v, 200) || !okV(b.w, 100)) { fail("a body flies away"); if (bad < 20) printf("  bone %d owner %d age %.2f generation %d, at %.2f %.2f %.2f speed %.1f %.1f %.1f turning %.1f %.1f %.1f, size %.3f %.3f %.3f\n", b.bone, b.owner, b.age, b.gen, b.pos.x, b.pos.y, b.pos.z, b.v.x, b.v.y, b.v.z, b.w.x, b.w.y, b.w.z, b.hi.x * 2, b.hi.y * 2, b.hi.z * 2); }
		if (!okQ(b.q)) fail("a body has a broken angle");
		if (b.np < 1 || b.np > BODY_P) fail("a body with a wrong number of solids");
		for (int i = 0; i < b.np; i++) { const Poly &p = polys[b.poly[i]]; if (!p.used) fail("a body uses a solid that was given back"); if (p.nf > POLY_F) fail("too many faces"); for (int f = 0; f < p.nf && f < POLY_F; f++) if (p.f[f].n < 3 || p.f[f].n > FACE_V) fail("a face with a wrong number of corners"); }
	}
	for (auto &p : polys) np += p.used != 0; for (auto &j : joints) if (j.used) { nj++; if (!bodies[j.a].used || !bodies[j.b].used) fail("a joint holds a body that is gone"); }
	if (np != refs) fail("solids leak");
	for (Fighter &f_ : fighters) if (Fighter *f = &f_; f->state != DOWN) { if (!okV(f->pos, 10) || !okV(f->hand, 20) || !okV(f->w, 60) || !okV(f->push, 200)) { fail("a fighter is nowhere"); if (bad < 20) printf("  %s at %.1f %.1f %.1f hand %.1f %.1f w %.1f push %.1f\n", f->name, f->pos.x, f->pos.y, f->pos.z, len(f->hand - f->pos), f->hand.y, len(f->w), len(f->push)); } if (game.t > 0 && !okQ(f->q)) fail("a weapon has a broken angle"); if (!(f->blood <= 1.01f && f->blood > -9) || !(f->stamina >= -1 && f->stamina <= 1.01f)) fail("blood or stamina is not a number"); }
	for (auto &t : items) if (t.mode) { Xf x = itemXf(t); if (!okV(x.p, 40) || !okQ(x.q) || !okV(t.v, 100)) { fail("a thing is nowhere"); if (bad < 20) printf("  mode %d weapon %d in %d body %d part %d age %.2f at %.1f %.1f %.1f v %.1f %.1f %.1f q %.2f %.2f %.2f %.2f\n", t.mode, t.weapon, t.in, t.body, t.part, t.age, x.p.x, x.p.y, x.p.z, t.v.x, t.v.y, t.v.z, x.q.x, x.q.y, x.q.z, x.q.w); } }
	for (auto &p : pads) if (p.conn) { if (!okQ(p.q)) fail("a remote has a broken angle"); if (!okV(p.w, 200) || !(p.thrust > -.2f && p.thrust < .4f)) fail("a remote has no speed"); }
	mb = nb > mb ? nb : mb; mp = np > mp ? np : mp; mj = nj > mj ? nj : mj; most = corners > most ? corners : most; corners = 0;
	if (game.state != st) { if (st == R_FIGHT && game.state != R_READY && game.state != R_PRACTICE) rounds++; st = game.state; } (void)over;
	static long restless; static int shown; for (auto &b : bodies) if (b.used && b.dyn && !b.asleep && b.age > 6) { restless++; if (talk && shown++ % 300 == 0) printf("  awake after %.1f s: body %d bone %d gen %d at %.2f %.2f %.2f v %.2f w %.2f size %.2f %.2f %.2f still %.2f\n", b.age, (int)(&b - bodies), b.bone, b.gen, b.pos.x, b.pos.y, b.pos.z, len(b.v), len(b.w), b.hi.x * 2, b.hi.y * 2, b.hi.z * 2, b.still); }
	if (++frame < frames) return true; printf("restless %.2f bodies a frame\n", restless / (double)frame);
	printf("%ld frames, %ld rounds, at most %d of %d bodies, %d of %d solids, %d of %d joints, %ld corners drawn, %ld problems\n", frame, rounds, mb, MAXBODY, mp, MAXPOLY, mj, MAXJOINT, most, bad);
	return false;
}
#undef main
int gameMain(int, char **);
int main(int c, char **v) {
	R.seed(c > 1 ? atoi(v[1]) : 1); odd = c > 1 && atoi(v[1]) % 2 == 0 && !getenv("PLAIN"); frames = c > 2 ? atol(v[2]) : 20000; wild = c < 4 || !strcmp(v[3], "wild"); talk = c > 4;
	now_ += R() % 100000000; gameMain(0, NULL); return bad ? 1 : 0;
}

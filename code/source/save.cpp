#include "save.h"
#include "input.h"
#include "assets.h"
#include <gccore.h>
#include <string.h>
#include <stdio.h>
#ifdef GEKKO
#include <fat.h>
#include <sdcard/wiisd_io.h>
#include <ogc/usbstorage.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <ogc/lwp_watchdog.h>
#endif

/* Where everything lies. In Dolphin: files under /shared2 of its pretended Wii, as always. On a real Wii: only the SD card or a USB
 * stick, beside the game; its built-in memory (NAND) is never opened. The ISFS_ calls stand in the nand... functions below and
 * nowhere else in the game (test builds aside), and nothing gets there unless SAVE_DOLPHIN. */
static int where; static char base[72] = "";
int saveWhere() { return where; }
static bool nand() { return where == SAVE_DOLPHIN; }
static bool nandWrite(const char *path, const void *data, u32 size) {
	if (!nand()) return false;
	const s32 fd = ISFS_Open(path, ISFS_OPEN_WRITE); if (fd < 0) return false;
	u32 done = 0; while (done < size) { const u32 n = size - done > 65536 ? 65536 : size - done; if (ISFS_Write(fd, (const u8 *)data + done, n) != (s32)n) break; done += n; }
	ISFS_Close(fd); return done == size;
}
static s32 nandRead(const char *path, void *data, u32 size) { const s32 fd = nand() ? ISFS_Open(path, ISFS_OPEN_READ) : -1; if (fd < 0) return -1; const s32 n = ISFS_Read(fd, data, size); ISFS_Close(fd); return n; }
#ifdef GEKKO
/* /shared2/name on the card: <folder of the game>/name */
static const char *onCard(const char *path, const char *end = "") { static char s[2][128]; static int k; k ^= 1; if (!strncmp(path, "/shared2/", 9)) path += 9; snprintf(s[k], sizeof s[k], "%s/%s%s", base, path, end); return s[k]; }
/* libogc writes to the NAND by itself: the list of remotes (CONF_SaveChanges in wiiuse/wpad.c) and what to start next (wiilaunch.c). All of
 * it goes through IOS_Write (the Makefile sends every call here; cards, sticks and Bluetooth do not use it). On a real Wii: say yes, write nothing. */
extern "C" s32 __real_IOS_Write(s32 fd, const void *buf, s32 len);
extern "C" s32 __wrap_IOS_Write(s32 fd, const void *buf, s32 len) {
	if (nand()) return __real_IOS_Write(fd, buf, len);
#ifdef LL_CARD
	SYS_Report("LL kept off the NAND: %d bytes\n", (int)len);
#endif
	return len;
}
static s32 cardRead(const char *path, void *data, u32 size) { FILE *f = fopen(onCard(path), "rb"); if (!f) return -1; const s32 n = fread(data, 1, size, f); fclose(f); return n; }
static bool cardWrite(const char *path, const void *data, u32 size) {
	/* whole under another name first: there is always one good copy, also when the power goes */
	FILE *f = fopen(onCard(path, ".new"), "wb"); if (!f) return false;
	bool ok = fwrite(data, 1, size, f) == size; ok &= !fclose(f); if (!ok) { unlink(onCard(path, ".new")); return false; }
	unlink(onCard(path)); return !rename(onCard(path, ".new"), onCard(path));
}
static bool dolphin; static int packed = PACK_NOCARD; static void (*packHow)(float);
static void packRead() {
	if (packed == PACK_GOOD) return;
	u32 size, at = 0; u8 *to = assetsSpace(size); struct stat st; const char *name = onCard("sounds.pak");
	const int f = open(name, O_RDONLY); if (f < 0) { if (packed == PACK_NOCARD) packed = PACK_MISSING; SYS_Report("LL no %s\n", name); return; }
	packed = PACK_WRONG; const u64 t = gettime();
	if (!fstat(f, &st) && (u32)st.st_size == size) while (at < size) {
		if (packHow) packHow(at / (float)size);
		const u32 n = size - at > 1 << 20 ? 1 << 20 : size - at; if (read(f, to + at, n) != (int)n) break; at += n;
	}
	close(f); if (at == size) { DCFlushRange(to, size); packed = PACK_GOOD; }
	SYS_Report("LL %s: %u of %u bytes in %u ms\n", name, (unsigned)at, (unsigned)size, (unsigned)ticks_to_millisecs(gettime() - t));
}
static bool tryCard(int kind, const char *name, const DISC_INTERFACE *io, const char *self) {
	if (!fatMountSimple(name, io)) return false;
	const u32 n = strlen(name); const char *slash = strrchr(self, '/');
	if (!strncmp(self, name, n) && self[n] == ':' && slash && slash - self < (int)sizeof base - 1 && slash[-1] != ':') { memcpy(base, self, slash - self); base[slash - self] = 0; }
	else { char d[24]; snprintf(d, sizeof d, "%s:/apps", name); mkdir(d, 0777); snprintf(base, sizeof base, "%s/last-limb-2", d); mkdir(base, 0777); }
	packRead();
	/* to save, a card that is locked is as good as none */
	FILE *f = fopen(onCard("test.tmp"), "wb"); if (!f) { fatUnmount(name); base[0] = 0; return false; } fclose(f); unlink(onCard("test.tmp"));
	where = kind; return true;
}
static void place(const char *self) {
	static bool done; if (done) return; done = true;
	s32 d = -1;
#ifndef LL_CARD      /* test builds: as on a real Wii */
	d = IOS_Open("/dev/dolphin", 0);
#endif
	if (d >= 0) { dolphin = true; IOS_Close(d); where = ISFS_Initialize() >= 0 ? SAVE_DOLPHIN : SAVE_NOWHERE; }
	else { const bool usb = !strncmp(self, "usb", 3);      /* first where the game was started from */
		if (!(usb && tryCard(SAVE_USB, "usb", &__io_usbstorage, self)) && !tryCard(SAVE_SD, "sd", &__io_wiisd, self) && !usb) tryCard(SAVE_USB, "usb", &__io_usbstorage, self); }
	SYS_Report("LL saving: %s %s\n", where == SAVE_DOLPHIN ? "Dolphin" : where ? "card" : "nowhere", base);
}
int savePack(const char *self, void (*how)(float)) {
	packHow = how; place(self ? self : "");
	if (dolphin) packed = PACK_GOOD;      /* lastlimb.dol brings it along; boot.dol alone does not, and assetsSounds sees that */
	return packed == PACK_GOOD && !assetsSounds() ? PACK_MISSING : packed;
}
#else
static s32 cardRead(const char *, void *, u32) { return -1; }
static bool cardWrite(const char *, const void *, u32) { return false; }
static void place(const char *) { where = ISFS_Initialize() >= 0 ? SAVE_DOLPHIN : SAVE_NOWHERE; }
#endif
static s32 anyRead(const char *path, void *data, u32 size) { return nand() ? nandRead(path, data, size) : where ? cardRead(path, data, size) : -1; }

static const char PATH[] ATTRIBUTE_ALIGN(32) = "/shared2/lastlimb.dat";
enum { SLOTS = 8, MAGIC = 0x4C4C4334 }; /* LLC4 */
struct Entry { u8 id[10]; u16 used; u32 age; s32 learned; float gain[6], off[3], P[6][6], Po[3], mat[9], ratio[3], guided; };
struct File { u32 magic, sum, clock, noBar; Entry e[SLOTS]; };
static File file ATTRIBUTE_ALIGN(32);
static bool ready, dirty;

static u32 hash(const void *from, const void *to) {
	const u8 *p = (const u8 *)from, *end = (const u8 *)to; u32 h = 2166136261u;
	while (p < end) h = (h ^ *p++) * 16777619u;
	return h;
}
static u32 checksum() { return hash(&file.clock, &file + 1); }
void saveInit(const char *self) {
	place(self ? self : ""); ready = where != SAVE_NOWHERE; const s32 n = anyRead(PATH, &file, sizeof file);
	if (n != (s32)sizeof file || file.magic != MAGIC || file.sum != checksum()) { memset(&file, 0, sizeof file); file.magic = MAGIC; }
	useBar = !file.noBar;
	SYS_Report("LL calibration file: read %d\n", n);
}
static Entry *find(const u8 *id) {
	for (auto &e : file.e) if (e.used && !memcmp(e.id, id, 10)) return &e;
	return NULL;
}
bool saveLoad(const u8 *id, Track &t, float &guided) {
	Entry *e = find(id);
	if (!e) return false;
	for (int i = 0; i < 6; i++) if (!(e->gain[i] >= .75f && e->gain[i] <= 1.3f)) return false;
	memcpy(t.mat, e->mat, sizeof t.mat); memcpy(t.ratio, e->ratio, sizeof t.ratio); guided = e->guided;
	memcpy(t.gain, e->gain, sizeof t.gain); memcpy(t.P, e->P, sizeof t.P); memcpy(t.Po, e->Po, sizeof t.Po);
	t.off = {e->off[0], e->off[1], e->off[2]}; t.learned = e->learned;
	/* a little doubt, so it keeps following slow changes */
	t.doubt(false);
	for (float &p : t.Po) p += .005f * .005f;
	return true;
}
void saveStore(const u8 *id, const Track &t, float guided) {
	Entry *e = find(id);
	if (!e) { e = file.e; for (auto &x : file.e) if (!x.used) { e = &x; break; } else if (x.age < e->age) e = &x; }
	memset((void *)e, 0, sizeof *e);
	memcpy(e->id, id, 10); e->used = 1; e->age = ++file.clock; e->learned = t.learned;
	memcpy(e->mat, t.mat, sizeof t.mat); memcpy(e->ratio, t.ratio, sizeof t.ratio); e->guided = guided;
	memcpy(e->gain, t.gain, sizeof t.gain); memcpy(e->P, t.P, sizeof t.P); memcpy(e->Po, t.Po, sizeof t.Po);
	e->off[0] = t.off.x; e->off[1] = t.off.y; e->off[2] = t.off.z;
	dirty = true;
}
void saveFlush() {
	if (!ready || (!dirty && file.noBar == (u32)!useBar)) return;
	dirty = false; file.noBar = !useBar; file.sum = checksum();
	bool ok = !nand() ? cardWrite(PATH, &file, sizeof file) : nandWrite(PATH, &file, sizeof file);
	if (!ok && nand()) { ISFS_CreateFile(PATH, 0, 3, 3, 3); ok = nandWrite(PATH, &file, sizeof file); }
	SYS_Report("LL calibration %ssaved\n", ok ? "" : "NOT ");
}
void saveRaw(const void *data, u32 size, bool nunchuk) { const bool ok = saveFile(nunchuk ? "/shared2/lastlimb.nun" : "/shared2/lastlimb.rec", data, size); SYS_Report("LL recording %ssaved: %u bytes\n", ok ? "" : "NOT ", (unsigned)size); }

/* paths for ISFS have to lie on a border of 32 bytes */
static const char *onBorder(const char *p) { static char s[64] ATTRIBUTE_ALIGN(32); strncpy(s, p, sizeof s - 1); return s; }
#ifdef GEKKO
bool saveThere(const char *path) { if (nand()) { const s32 fd = ISFS_Open(onBorder(path), ISFS_OPEN_READ); if (fd >= 0) ISFS_Close(fd); return fd >= 0; } struct stat st; return where && !stat(onCard(path), &st); }
void saveGone(const char *path) { if (nand()) ISFS_Delete(onBorder(path)); else if (where) unlink(onCard(path)); }
void saveDir(const char *path) { if (nand()) ISFS_CreateDir(onBorder(path), 0, 3, 3, 3); else if (where) mkdir(onCard(path), 0777); }
#else
bool saveThere(const char *) { return false; } void saveGone(const char *) {} void saveDir(const char *) {}
#endif
bool saveFile(const char *path, const void *data, u32 size) {
	if (!where) return false;
	if (!nand()) return cardWrite(path, data, size);
	path = onBorder(path); ISFS_Delete(path); ISFS_CreateFile(path, 0, 3, 3, 3); return nandWrite(path, data, size);
}

/* ------------------------------------------------------------------ progress */
static const char GAME[] ATTRIBUTE_ALIGN(32) = "/shared2/lastlimb3.dat", FRESH[] ATTRIBUTE_ALIGN(32) = "/tmp/lastlimb3.dat";   /* lastlimb2.dat belongs to the first game */
enum { GMAGIC = 0x4C4C4731 }; /* LLG1 */
static struct { u32 magic, sum, version, size; u8 data[1008]; } gf ATTRIBUTE_ALIGN(32);
static u32 gameSum() { return hash(&gf.version, &gf + 1); }
static bool readGame(const char *path, u32 size, u32 version) {
	memset(&gf, 0, sizeof gf); const s32 n = anyRead(path, &gf, sizeof gf);
	bool ok = n == (s32)sizeof gf && gf.magic == GMAGIC && gf.sum == gameSum() && gf.version == version && gf.size == size;
	SYS_Report("LL progress %s: read %d, %s\n", path, n, ok ? "good" : "not used");
	return ok;
}
bool saveGameLoad(void *data, u32 size, u32 version) {
	if (!ready || size > sizeof gf.data) return false;
	if (!readGame(GAME, size, version) && (nand() || !readGame("/shared2/lastlimb3.dat.new", size, version))) return false;
	memcpy(data, gf.data, size); return true;
}
bool saveGameStore(const void *data, u32 size, u32 version) {
	if (!ready || size > sizeof gf.data) return false;
	memset(&gf, 0, sizeof gf); gf.magic = GMAGIC; gf.version = version; gf.size = size; memcpy(gf.data, data, size); gf.sum = gameSum();
	if (!nand()) { const bool ok = cardWrite(GAME, &gf, sizeof gf); SYS_Report("LL progress %ssaved\n", ok ? "" : "NOT "); return ok; }
	/* written whole in /tmp first and then moved over the old one, so there is always one good copy; a file may be moved but not renamed */
	ISFS_Delete(FRESH); s32 c = ISFS_CreateFile(FRESH, 0, 3, 3, 3), fd = ISFS_Open(FRESH, ISFS_OPEN_WRITE), n = -1, r = -1;
	if (fd >= 0) { n = ISFS_Write(fd, &gf, sizeof gf); ISFS_Close(fd); }
	if (n == (s32)sizeof gf) { r = ISFS_Rename(FRESH, GAME); }
	SYS_Report("LL progress saved: create %d, open %d, wrote %d, rename %d\n", c, fd, n, r);
	return r >= 0;
}

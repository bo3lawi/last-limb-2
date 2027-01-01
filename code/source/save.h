#pragma once
#include "track.h"
/* Remembers what was learned about each remote, in one small file. In Dolphin under Wii/shared2, on a real Wii on the SD card or USB stick, never in its built-in memory. */
enum { SAVE_NOWHERE, SAVE_DOLPHIN, SAVE_SD, SAVE_USB }; int saveWhere();
/* Brings sounds.pak into its place if the loader has not done so: on a real Wii from the folder of the game on the card. how: 0 to 1, for a picture of it */
enum { PACK_GOOD, PACK_NOCARD, PACK_MISSING, PACK_WRONG }; int savePack(const char *self, void (*how)(float));
void saveInit(const char *self);      /* self: from where the game was started, if known (argv[0]) */
bool saveLoad(const u8 id[10], Track &t, float &guided);   /* true if this remote was known */
void saveStore(const u8 id[10], const Track &t, float guided);
void saveFlush();
void saveRaw(const void *data, u32 size, bool nunchuk = false);
/* any other file: a photo and its words */
bool saveFile(const char *path, const void *data, u32 size);
bool saveThere(const char *path); void saveGone(const char *path); void saveDir(const char *path);
/* The game's own progress, in a second file, so the calibration above is never touched by it. */
bool saveGameLoad(void *data, u32 size, u32 version);          /* false if missing, broken or of another version */
bool saveGameStore(const void *data, u32 size, u32 version);

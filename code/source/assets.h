#pragma once
#include <gccore.h>
/* The pack: everything that the scripts in tools/assets made (assets/out), linked into the program and unpacked into MEM2
 * when somebody first asks for it. Names are paths below assets/out; the ending may be left out where it is clear.
 * Nothing here ever stops the game: what is missing is reported once in the log and comes back as NULL, "" or -1. */
void assetsInit();                                      /* first of all, before anything else asks for memory */
u8 *assetsSpace(u32 &size);                             /* where sounds.pak has to lie, and how long it is exactly */
bool assetsSounds();                                    /* it lies there: from now on its names are found too. false: it does not */
bool assetHas(const char *name);                        /* with its ending: "snd/clang.snd" */
const u8 *assetData(const char *name, u32 &size);       /* raw bytes, 32 byte aligned, big endian; they stay until assetDrop */
const char *assetText(const char *name);                /* "arena/pit" or "arena/pit.txt", ended by 0; "" when missing */
GXTexObj *texFind(const char *name);                    /* "fx/smoke" or "fx/smoke.tex"; NULL when missing */
const char *assetNext(const char *start, int &i);       /* walks through all names that begin so; i = 0 at first, NULL at the end */
void assetDrop(const char *start);                      /* forgets data, texts and textures whose names begin so (between two pictures) */
/* A pool in MEM2, for these things and for pieces cut at run time. 32 byte aligned, NULL when it is full. */
void *mem2New(u32 size);
extern bool mem2High;                            /* true while the parts of an arena are read */
void mem2Free(void *p);
extern bool (*mem2Short)();                                   /* asked when nothing is left: true if it gave something back (mesh.cpp) */
u32 mem2Left();

#pragma once
#include "mesh.h"
/* The arenas of assets/out/arena, described by arena/<name>.txt (docs/V2.md). What the rules need goes to
 * `ground` and `hazards` of place.h; angles as in the game: yaw 0 looks along -z. */
struct ArenaTorch { V3 p; float size; };
struct ArenaView { char name[12]; V3 eye, at; float fov; };
enum { PROP_FREE, PROP_SOLID, PROP_BREAK, PROP_LOOSE };                    /* free: only to look at. break, loose: the game may take them out (gone) and put bodies there */
struct ArenaProp { MeshId mesh; Xf x; float scale; u8 kind; bool gone; char name[28]; };
struct ArenaRoom { float x0, z0, x1, z1; }; struct ArenaDoor { V3 p; float yaw, w; };          /* long levels: rooms in a row, and the doors between them (yaw as in the files: 0 leads along +z) */
struct Arena {
	char name[24], title[40], sound[24];
	ArenaTorch torch[32]; ArenaView view[8]; ArenaProp prop[96];
	ArenaRoom room[6]; ArenaDoor door[6]; int rooms, doors;
	int torches, views, props, seats;
};
extern Arena arena;
bool arenaLoad(const char *name);                /* "colosseum"; gives back what the last one used. Takes a moment: behind a dark screen. false: there is none, the old one stays */
const char *arenaNext(int &i);                   /* names of all arenas there are, i = 0 at first, NULL at the end */
void arenaInit();                                /* loads the first one */
const ArenaView *arenaView(const char *name);    /* a camera place made for menus and introductions, NULL */
/* where a camera that wants to be at `to` can be, seen from `from`: not inside of a wall, not behind one */
V3 arenaEye(V3 from, V3 to);
float arenaRoom(V3 from, V3 to);                 /* the same as a share of the way, 0..1 */
void arenaDraw(float t, float excite);           /* between sceneBegin and sceneShadows: gives everything to the scene. excite 0..1: the crowd */
void arenaStep(float dt, float excite);          /* once a picture: flames, smoke, dust, lights */
extern Col arenaFog; extern float fogNear, fogFar;
#define FOG_COL arenaFog
/* the first game's times of day; no longer of use */
enum { MOOD_WARM, MOOD_SUNSET, MOOD_NIGHT, MOOD_NOON, MOODS };
extern int arenaMood;

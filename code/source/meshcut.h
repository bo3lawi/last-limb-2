#pragma once
#include "mesh.h"
/* Cutting closed solids by a plane, without the graphics chip, so that it can be tested on a PC (tools/mesh). */
enum Inside : u8 { IN_FLESH, IN_CLOTH, IN_STEEL, IN_WOOD, IN_STRAW, IN_BONE, IN_STONE,
	IN_MELON, IN_PUMPKIN, IN_PALE, IN_GREEN, IN_CITRUS, IN_CHEESE,       /* fruit and the like: with a rind and seeds */
	IN_OVER, INSIDES };   /* over: painted on a lid, not part of the solid */
enum { GEO_PARTS = 24 };
struct GeoPart { s16 mat; u8 in; u32 first, count; };                     /* what its inside looks like */
struct Geo { Corner *v; u16 *i; int nv, ni, np; GeoPart part[GEO_PARTS]; };
/* lid: materials for the lids by Inside. false: too big or too many pieces, nothing done. The results lie in memory that the next cut uses again. */
bool geoCut(const Geo &g, V3 p, V3 n, const Bone &bone, const s16 lid[INSIDES], Geo &front, Geo &back);

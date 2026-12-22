/* WallHit.h: the course's walls: the polygons of the course's WallHit file, plus up to 128 walls added
 * at run time.
 *
 * The original names are Map::WallHit::CManagerBase and Map::WallHit::CManager; other managers are
 * called CManager too, so these carry the prefix WallHit.
 */
#ifndef RACE_WALLHIT_H
#define RACE_WALLHIT_H

#include "race/PolyTree.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

/* A wall added at run time: its outline and its box, grown by 15000 on every side. */
typedef struct AddedWall {
    int32_t count;
    Vec2 pt[8];
    float minx, minz, maxx, maxz;
} AddedWall;
RR_SIZE32(AddedWall, 0x54);

typedef struct WallHitManager WallHitManager;

typedef struct WallHitManagerVtbl {
    void (*Fini)(WallHitManager *self);
    void (*Delete)(WallHitManager *self);
    void (*Load)(WallHitManager *self, const PolyTreeFile *file);
} WallHitManagerVtbl;

struct WallHitManager {
    const WallHitManagerVtbl *vt;
    void *unread4;
    PolyTree set;               /* each record is one corner, a Vec2: a wall runs from it to the next */
    int32_t count;              /* added walls */
    int32_t slot[128];          /* by the wall's id: its place in wall[], -1 free */
    AddedWall wall[128];
};
/* No RR_SIZE32: PolyTree has a native layout of its own. */

extern const WallHitManagerVtbl g_WallHitManagerBaseVtbl;
extern const WallHitManagerVtbl g_WallHitManagerVtbl;
extern WallHitManager g_wallHit;

/* CManagerBase: the same object without the reset of the added walls on Load. */
void WallHitManagerBase_Fini(WallHitManager *self);
void WallHitManagerBase_Delete(WallHitManager *self);
void WallHitManagerBase_Load(WallHitManager *self, const PolyTreeFile *file);

void WallHitManager_Init(WallHitManager *self);
void WallHitManager_Fini(WallHitManager *self);
void WallHitManager_Delete(WallHitManager *self);
void WallHitManager_Load(WallHitManager *self, const PolyTreeFile *file);
void WallHitManager_Free(WallHitManager *self);
/* The course's walls near a point, of one area of the course (a root of the tree). Returns their number. */
int WallHitManager_FindPolygons(WallHitManager *self, const Vec2 **found, const Vec4 *pos, int area);
/* The same and the added walls, 64 in all; *nPoly gets the number of the course's own. */
int WallHitManager_FindPolygonsAndAddedWalls(WallHitManager *self, const Vec2 **found, const Vec4 *pos,
                                             int area, int32_t *nPoly);
/* Adds a box of w by d; returns its id (-1, and nothing added, when all 128 are taken). In the original the box's outline never reaches the wall: a
   vector that was not set is copied instead of its corners (zero here). Nothing in the game calls it. */
int WallHitManager_AddWall(WallHitManager *self, float a, float b, float w, float d);
void WallHitManager_RemoveWall(WallHitManager *self, int id);

#endif

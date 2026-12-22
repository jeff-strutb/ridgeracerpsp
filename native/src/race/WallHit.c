/* WallHit.c: the course's walls, from its WallHit file and added at run time. */
#include "race/WallHit.h"

#include <stdlib.h>

const WallHitManagerVtbl g_WallHitManagerBaseVtbl = {
    .Fini = WallHitManagerBase_Fini,
    .Delete = WallHitManagerBase_Delete,
    .Load = WallHitManagerBase_Load,
};

const WallHitManagerVtbl g_WallHitManagerVtbl = {
    .Fini = WallHitManager_Fini,
    .Delete = WallHitManager_Delete,
    .Load = WallHitManager_Load,
};

/* No walls, and every slot free, as the original's constructor leaves it. */
WallHitManager g_wallHit = {
    .vt = &g_WallHitManagerVtbl,
    .slot = { [0 ... 127] = -1 },
};

static void ForgetAddedWalls(WallHitManager *self)
{
    self->count = 0;
    for (int i = 0; i < 128; i++)
        self->slot[i] = -1;
}

/* A manager without walls. (The original has this only inside the start up code of g_wallHit.) */
void WallHitManager_Init(WallHitManager *self)
{
    self->vt = &g_WallHitManagerVtbl;
    self->unread4 = NULL;
    self->set.type = 0;
    self->set.file = NULL;
    ForgetAddedWalls(self);
}

/* @from 0x0c5938
   Takes the course's walls. */
void WallHitManagerBase_Load(WallHitManager *self, const PolyTreeFile *file)
{
    PolyTreeLoad(&self->set, file);
}

/* @from 0x0c5954
   Lets go of the course's walls. */
void WallHitManager_Free(WallHitManager *self)
{
    PolyTreeFree(&self->set);
}

/* @from 0x0c5970
   Finds the course's walls near a point. */
int WallHitManager_FindPolygons(WallHitManager *self, const Vec2 **found, const Vec4 *pos, int area)
{
    return PolyTreeGather(&self->set, (const void **)found, area, pos->x, pos->z);
}

/* @from 0x0c5998
   Finds the course's walls near a point, then appends the sides of every added wall whose box holds the
   point and that begin within 15000 of it. The outlines have two corners to spare at either end, so that
   a side's neighbours can be read. 64 are kept at most. */
int WallHitManager_FindPolygonsAndAddedWalls(WallHitManager *self, const Vec2 **found, const Vec4 *pos,
                                             int area, int32_t *nPoly)
{
    int n = PolyTreeGather(&self->set, (const void **)found, area, pos->x, pos->z);

    if (nPoly)
        *nPoly = n;
    for (int k = 0; k < self->count; k++) {
        const AddedWall *w = &self->wall[k];
        if (!(w->minx <= pos->x && pos->x <= w->maxx && w->minz <= pos->z && pos->z <= w->maxz))
            continue;
        for (int j = 2; j < w->count - 2; j++) {
            float dx = pos->x - w->pt[j].x;
            float dz = pos->z - w->pt[j].y;
            if (dx * dx + dz * dz < 225000000.0f) {
                if (n < 64)
                    found[n] = &w->pt[j];
                n++;
            }
        }
    }
    if (n > 64)
        n = 64;
    return n;
}

/* @from 0x0c5b04
   Adds a wall in the first free slot: an outline of eight points and its box, grown by 15000 on every
   side. The original works out the corners of the box and then stores a vector it never set in each
   point; here that vector is zero. Nothing calls this. */
int WallHitManager_AddWall(WallHitManager *self, float a, float b, float w, float d)
{
    const Vec2 unset = { 0.0f, 0.0f };
    AddedWall *e;
    int id = -1;

    (void)a;
    (void)b;
    (void)w;
    (void)d;
    for (int i = 0; i < 128; i++) {
        if (self->slot[i] == -1) {
            id = i;
            break;
        }
    }
    if (id < 0)
        return id;
    e = &self->wall[self->count];
    self->slot[id] = self->count;
    self->count++;
    e->count = 8;
    for (int i = 0; i < e->count; i++) {
        e->pt[i] = unset;
        if (i == 0) {
            e->maxx = e->minx = e->pt[0].x;
            e->maxz = e->minz = e->pt[0].y;
        } else {
            if (e->pt[i].x < e->minx)
                e->minx = e->pt[i].x;
            if (e->pt[i].y < e->minz)
                e->minz = e->pt[i].y;
            if (e->maxx < e->pt[i].x)
                e->maxx = e->pt[i].x;
            if (e->maxz < e->pt[i].y)
                e->maxz = e->pt[i].y;
        }
    }
    e->minx -= 15000.0f;
    e->minz -= 15000.0f;
    e->maxx += 15000.0f;
    e->maxz += 15000.0f;
    return id;
}

/* @from 0x0c5cf4
   Removes an added wall: the last one moves into its place. */
void WallHitManager_RemoveWall(WallHitManager *self, int id)
{
    self->count--;
    for (int i = 0; i < 128; i++) {
        if (self->count == self->slot[i]) {
            if (id != i) {
                self->wall[self->slot[id]] = self->wall[self->count];
                self->slot[i] = self->slot[id];
            }
            break;
        }
    }
    self->slot[id] = -1;
}

/* @from 0x0c6034
   Takes the course's walls and forgets the added ones. */
void WallHitManager_Load(WallHitManager *self, const PolyTreeFile *file)
{
    WallHitManagerBase_Load(self, file);
    ForgetAddedWalls(self);
}

/* @from 0x0c5ee4
   Lets go of the walls. */
void WallHitManagerBase_Fini(WallHitManager *self)
{
    self->vt = &g_WallHitManagerBaseVtbl;
    WallHitManager_Free(self);
    PolyTreeFree(&self->set);
}

/* @from 0x0c5f34
   The same, and frees the manager. */
void WallHitManagerBase_Delete(WallHitManager *self)
{
    WallHitManagerBase_Fini(self);
    free(self);
}

/* @from 0x0c5f8c
   Lets go of the walls. */
void WallHitManager_Fini(WallHitManager *self)
{
    WallHitManagerBase_Fini(self);
}

/* @from 0x0c5fdc
   The same, and frees the manager. */
void WallHitManager_Delete(WallHitManager *self)
{
    WallHitManager_Fini(self);
    free(self);
}

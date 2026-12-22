/* The places on the starting grid of a wireless race: the host gives every console an entry and deals the
 * places out among them at random. */
#include "race/StartingGrid.h"

#include <stdio.h>
#include <string.h>

#include "rr/rr_math.h"
#include "rr/rr_os.h"

/* @from 0x083a9c 0x083ac0
   Seeds the random numbers from the clock. */
void CStartingGridManager_Init(CStartingGridManager *self)
{
    (void)self;
    rr_srand(os_time_low());
}

/* @from 0x083ae4 0x083aec */
void CStartingGridManager_Fini(CStartingGridManager *self)
{
    (void)self;
}

/* @from 0x083af4
   Starts again for n places, at most 8. */
void CStartingGridManager_BeginEntry(CStartingGridManager *self, int n)
{
    int i;

    self->count = (int8_t)n;
    if (self->count > GRID_PLACES) {
        puts("CStartingGridManager:Err in Begin()");
        self->count = GRID_PLACES;
    }
    for (i = 0; i < GRID_PLACES; i++) {
        self->taken[i] = 0;
        self->pos[i] = -1;
    }
}

/* @from 0x083b5c */
int CStartingGridManager_TakeFirstFree(CStartingGridManager *self)
{
    int n = CStartingGridManager_CountTaken(self);
    int i;

    if (n >= self->count || n > GRID_PLACES)
        return -1;
    for (i = 0; i < GRID_PLACES; i++) {
        if (self->taken[i] == 0) {
            self->taken[i] = 1;
            return i;
        }
    }
    return -1;
}

/* @from 0x083bd4
   Takes entry id; -1 when somebody has it. */
int CStartingGridManager_TakeEntry(CStartingGridManager *self, int id)
{
    if (self->taken[id] == 0) {
        self->taken[id] = 1;
    } else {
        puts("CANNOT GET STARTING GRID ID");
        id = -1;
    }
    return id;
}

/* @from 0x083c18
   Deals the places 1, 2, 3 ... each to one of the entries that have none yet. */
void CStartingGridManager_DealPositions(CStartingGridManager *self)
{
    int left = CStartingGridManager_CountTaken(self);
    int place;

    if (left == 0)
        return;     /* the original divides by it */
    for (place = 1; left > 0; place++, left--) {
        int r = rr_rand() % left;
        int i, n;

        for (i = 0, n = 0; i < GRID_PLACES; i++) {
            if (self->taken[i] == 1 && self->pos[i] == -1) {
                if (r == n)
                    break;
                n++;
            }
        }
        if (i < GRID_PLACES)
            self->pos[i] = (int8_t)place;
    }
}

/* @from 0x083ce4 */
int CStartingGridManager_CountTaken(const CStartingGridManager *self)
{
    int n = 0;
    int i;

    for (i = 0; i < GRID_PLACES; i++)
        if (self->taken[i] == 1)
            n++;
    return n;
}

/* @from 0x083d18 */
int CStartingGridManager_MessageSize(const CStartingGridManager *self)
{
    (void)self;
    return (int)sizeof(GridMsg);
}

/* @from 0x083d20 */
void CStartingGridManager_WriteMessage(const CStartingGridManager *self, GridMsg *d)
{
    d->count = self->count;
    memcpy(d->taken, self->taken, sizeof d->taken);
    memcpy(d->pos, self->pos, sizeof d->pos);
}

/* @from 0x083dac */
void CStartingGridManager_ReadMessage(CStartingGridManager *self, const GridMsg *s)
{
    self->count = s->count;
    memcpy(self->taken, s->taken, sizeof self->taken);
    memcpy(self->pos, s->pos, sizeof self->pos);
}

/* @from 0x083e38 */
void CStartingGridManager_ClearOwn(CStartingGridManager *self)
{
    memset(self->mine, 0, sizeof self->mine);
}

/* @from 0x083e58
   Marks an entry as this console's. */
void CStartingGridManager_MarkOwn(CStartingGridManager *self, unsigned int id)
{
    if (id < GRID_PLACES)
        self->mine[id] = 1;
    else
        puts("CStartingGridManager::CheckMyID Error");
}

/* @from 0x083e98
   Marks the first entry that is taken and not this console's yet; -1 when there is none. */
int CStartingGridManager_MarkFirstOtherAsOwn(CStartingGridManager *self)
{
    int i;

    for (i = 0; i < GRID_PLACES; i++) {
        if (self->taken[i] == 1 && self->mine[i] == 0) {
            self->mine[i] = 1;
            return i;
        }
    }
    return -1;
}

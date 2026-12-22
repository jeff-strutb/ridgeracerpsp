/* StartingGrid.h: CStartingGridManager, the places on the starting grid of a wireless race. */
#ifndef RACE_STARTINGGRID_H
#define RACE_STARTINGGRID_H

#include "rr/rr_types.h"

enum { GRID_PLACES = 8 };

/* What is sent. */
typedef struct GridMsg {
    int8_t count;
    int8_t taken[GRID_PLACES];
    int8_t pos[GRID_PLACES];
} GridMsg;
RR_SIZE32(GridMsg, 0x11);

typedef struct CStartingGridManager {
    int8_t count;
    int8_t taken[GRID_PLACES];
    int8_t mine[GRID_PLACES];   /* the entry is this console's */
    int8_t pos[GRID_PLACES];    /* from 1; -1 not dealt */
} CStartingGridManager;
RR_SIZE32(CStartingGridManager, 0x19);

void CStartingGridManager_Init(CStartingGridManager *self);     /* seeds the random numbers */
void CStartingGridManager_Fini(CStartingGridManager *self);
void CStartingGridManager_BeginEntry(CStartingGridManager *self, int n);
int CStartingGridManager_TakeFirstFree(CStartingGridManager *self);     /* the entry, or -1 */
int CStartingGridManager_TakeEntry(CStartingGridManager *self, int id);
/* The original writes one byte past pos when a round finds no entry: keep that write off the end. */
void CStartingGridManager_DealPositions(CStartingGridManager *self);
int CStartingGridManager_CountTaken(const CStartingGridManager *self);
int CStartingGridManager_MessageSize(const CStartingGridManager *self);
void CStartingGridManager_WriteMessage(const CStartingGridManager *self, GridMsg *d);
void CStartingGridManager_ReadMessage(CStartingGridManager *self, const GridMsg *s);
void CStartingGridManager_ClearOwn(CStartingGridManager *self);
void CStartingGridManager_MarkOwn(CStartingGridManager *self, unsigned int id);
int CStartingGridManager_MarkFirstOtherAsOwn(CStartingGridManager *self);

#endif

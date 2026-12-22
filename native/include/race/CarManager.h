/* CarManager.h: CCarManager, the list of the cars to draw, and the order and passes they are drawn in. */
#ifndef RACE_CARMANAGER_H
#define RACE_CARMANAGER_H

#include "race/CarModel.h"
#include "race/DispName.h"
#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

typedef struct CView CView;             /* system/CameraView.h */
typedef struct RaceView RaceView;       /* sequence/RaceView.h */

enum {                                  /* the flags of DrawCars and DrawNames */
    CARDRAW_NO_PLAYER = 1,
    CARDRAW_NO_PLAYER_TRAILS = 2,
    CARDRAW_THIRD_KIND_NEAR = 4         /* the second pass of the third kind only when it is near */
};

/* The decomp's CarEntry. */
typedef struct CarDrawEntry {
    int32_t kind;
    float key;                  /* the distance it is sorted by */
    CCarModel *car;
    CDispName name;
    Vec4 lastCentre[2];         /* the body's place at the last tick's drawing: the view's, the mirror's */
} CarDrawEntry;

typedef struct CCarManager {
    int32_t n;
    CarDrawEntry *entries;
    CarDrawEntry **order;
    Vec4 lastPlane[2][4];       /* the side planes of the last tick's drawing: the view's, the mirror's */
} CCarManager;

extern CCarManager g_carManager;

int CCarManager_CarListAllocate(CCarManager *self, int count);      /* 0, or -1 without memory */
void CCarManager_CarListFree(CCarManager *self);
void CCarManager_CarListSet(CCarManager *self, int i, CCarModel *car, int kind, const char *name);
/* A tick of every car's lights; when the view's camera has cut, their trails are dropped. */
void CCarManager_StepCarLights(CCarManager *self, const RaceView *view);
void CCarManager_SortEntriesByDepth(CCarManager *self, int lo, int hi);
void CCarManager_SortCars(CCarManager *self);
/* DrawCars draws as MODEL_PASS_VIEW, DrawSubScreenCars (the mirror's) as MODEL_PASS_MIRROR. Which cars are
   in the view goes by the opened view (CView.planeA); the mirror keeps its own shape. A car is left out only
   when it was also outside at the last tick, as pictures are drawn between the two. */
void CCarManager_DrawCars(CCarManager *self, int flags, CView *view, GfxList *l);
void CCarManager_DrawSubScreenCars(CCarManager *self, CView *view, GfxList *l);
void CCarManager_DrawNames(CCarManager *self, int flags, CView *view, GfxList *l);

#endif

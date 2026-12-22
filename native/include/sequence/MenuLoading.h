/* MenuLoading.h: the loading screen. */
#ifndef SEQUENCE_MENULOADING_H
#define SEQUENCE_MENULOADING_H

#include "sequence/MenuBase.h"

struct CLoading;
typedef struct CLoadingSub {
    CSwgSub base;
    struct CLoading *owner;
} CLoadingSub;
RR_SIZE32(CLoadingSub, 0x10);

typedef struct CLoading {
    CBaseMenu base;
    CLoadingSub sub;
    bool restartRequested;              /* loading is over: the movie asks once, and plays its end */
    TexFile *textures[10];
} CLoading;
RR_SIZE32(CLoading, 0x204);
RR_OFF32(CLoading, restartRequested, 0x1d8);
RR_OFF32(CLoading, textures, 0x1dc);

extern const CBaseMenuVtbl g_CLoadingVtbl;
extern const CSwgSubVtbl g_CLoadingSubVtbl;

void CLoading_Init(CLoading *self);
void CLoading_Fini(CLoading *self);
void CLoading_Delete(CLoading *self);
int  CLoading_SetSettings(CLoading *self, const CMenuData *data, int unused);
int  CLoading_GetSettings(CLoading *self, CMenuData *data, int unused);
void CLoading_Setup(CLoading *self, const SwgData *movie, const TexPack *textures);
void CLoading_Close(CLoading *self);
void CLoading_LoadingFinished(CLoading *self);

int  CLoadingSub_AnswerQuery(CSwgSub *self, int id);
void CLoadingSub_HandleEvent(CSwgSub *self, int id, int value);

#endif

/* CamScenery.h: CCamScenery, a camera that moves slowly between two places and shows the scenery. */
#ifndef RACE_CAMSCENERY_H
#define RACE_CAMSCENERY_H

#include "race/CamBurial.h"
#include "race/CamProto.h"
#include "race/CamSway.h"

/* A move (the "zones" of the Replay file). Times are in frames. */
typedef struct SceneryPoint {
    Vec3 pos, pos1;             /* from and to */
    Vec3 at, at1;               /* what it looks at, from and to */
    float ang[3];               /* a fixed turn */
    Vec3 base;                  /* the eye kept for the course's map, unless zero */
    float fov, fov1;            /* the lens, from and to; see CamLens.fov */
    float swayRate;
    float swayY, swayX, swayZ;
    float coursePos;            /* the view's distance along the course, unless zero */
    int32_t start, accel, cruise, decel;
    uint8_t unk_74[4];
    float lensParam;
    uint8_t unk_7c[12];
    float dist0, dist1;         /* the two places' distances along the course, worked out when negative */
    uint8_t unk_90[8];
} SceneryPoint;
RR_SIZE32(SceneryPoint, 0x98);
RR_OFF32(SceneryPoint, fov, 0x48);
RR_OFF32(SceneryPoint, lensParam, 0x78);

typedef struct CCamScenery {
    CCamProto base;
    SceneryPoint *table;
    SceneryPoint *cur;
    CamSway sway, sway2;
    int32_t moveFrame;
    float coursePos;
} CCamScenery;
RR_SIZE32(CCamScenery, 0x1c4);
RR_OFF32(CCamScenery, moveFrame, 0x1bc);

extern const CCamProtoVtbl CCamScenery_vtbl;

extern const float g_scenerySwayLeast RR_DATA(0x1d5db4);

void CCamScenery_Fini(CCamScenery *self);
void CCamScenery_Delete(CCamScenery *self);
void CCamScenery_Set(CCamScenery *self, const CamParam *p);     /* a CamReplayParam */
void CCamScenery_Reset(CCamScenery *self);
void CCamScenery_Start(CCamScenery *self, int32_t *arg);
void CCamScenery_ApplyToView(CCamScenery *self);
void CCamScenery_Step(CCamScenery *self);                       /* nothing */
void CCamScenery_Stop(CCamScenery *self);

#endif

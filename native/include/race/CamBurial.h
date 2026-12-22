/* CamBurial.h: CCamBurial, a camera that stands beside the course and zooms in as the cars pass. */
#ifndef RACE_CAMBURIAL_H
#define RACE_CAMBURIAL_H

#include "race/CamProto.h"
#include "race/CamSway.h"

typedef struct ReplayFile ReplayFile;       /* race/CamTV.h */

/* A place to stand (the "spots" of the Replay file). */
typedef struct BurialPoint {
    Vec3 pos;
    Vec3 at;                    /* the angles it looks along */
    float fov;                  /* see CamLens.fov */
    uint8_t unk_1c[24];
    int32_t inUse;
    float dist;                 /* its distance along the course, worked out when negative */
} BurialPoint;
RR_SIZE32(BurialPoint, 0x3c);
RR_OFF32(BurialPoint, inUse, 0x34);

/* The parameters of the cameras that take their places from the Replay file. */
typedef struct CamReplayParam {
    CamParam base;
    const ReplayFile *replay;
} CamReplayParam;
RR_SIZE32(CamReplayParam, 0x1c);

typedef struct CCamBurial {
    CCamProto base;
    BurialPoint *table;
    BurialPoint *cur;           /* NULL until started */
    CamSway sway;
    float zoom;
    uint8_t unk_f4[4];
    float pointCourseDistance;
    uint8_t unk_fc[4];
} CCamBurial;
RR_SIZE32(CCamBurial, 0x100);
RR_OFF32(CCamBurial, zoom, 0xf0);

extern const CCamProtoVtbl CCamBurial_vtbl;

extern const float g_burialZoomRange RR_DATA(0x1d5d74);         /* a car nearer than this zooms in, */
extern const float g_burialFullZoomRange RR_DATA(0x1d5d78);     /* all the way from here */
extern const float g_burialZoomCurve RR_DATA(0x1d5d7c);
extern const float g_burialSwayStep RR_DATA(0x1d5d80);
extern const float g_burialZoomDecay RR_DATA(0x1d5d84);
extern const float g_burialSwayAmplitude RR_DATA(0x1d5d88);
extern const float g_burialInViewRange RR_DATA(0x1d5d8c);
extern float g_burialFastSpeed, g_burialSlowSpeed;  /* set at start-up from g_speedUnitFactor */

void CamBurial_InitStatics(void);
void CCamBurial_Fini(CCamBurial *self);
void CCamBurial_Delete(CCamBurial *self);
void CCamBurial_Set(CCamBurial *self, const CamParam *p);       /* a CamReplayParam */
void CCamBurial_Reset(CCamBurial *self);
void CCamBurial_Start(CCamBurial *self, int32_t *arg);
void CCamBurial_ApplyToView(CCamBurial *self);
void CCamBurial_Step(CCamBurial *self);                         /* nothing */
void CCamBurial_Stop(CCamBurial *self);
/* Asked by the game, so with the original's 480:272 view and lens: a replay's choice of cameras must not
   depend on the window. */
int32_t CCamBurial_IsFollowedCarInView(CCamBurial *self);

#endif

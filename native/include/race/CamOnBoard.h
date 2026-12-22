/* CamOnBoard.h: CCamOnBoard, a camera mounted on the car. */
#ifndef RACE_CAMONBOARD_H
#define RACE_CAMONBOARD_H

#include "race/CamProto.h"
#include "race/CamSway.h"

/* A place on the car. */
typedef struct OnBoardMount {
    Vec3 pos;                   /* in the car's axes */
    Vec3 ang;
    float fov;                  /* see CamLens.fov */
    int16_t lens;               /* 0: the setting's own */
    int16_t sways;              /* it shakes with the speed */
} OnBoardMount;
RR_SIZE32(OnBoardMount, 0x20);

typedef struct CCamOnBoard {
    CCamProto base;
    int32_t unread28;
    Vec4 startPos;              /* the car's position when the camera started */
    int32_t unread48;
    OnBoardMount *cur;
    CamSway sway;
    float peakSway;             /* the strongest sway since the start */
    uint8_t unk_108[8];
} CCamOnBoard;
RR_SIZE32(CCamOnBoard, 0x110);
RR_OFF32(CCamOnBoard, sway, 0x38);

extern const CCamProtoVtbl CCamOnBoard_vtbl;

extern OnBoardMount g_onBoardMounts[10];        /* filled at start-up (values in CamOnBoard.cpp) */
extern float g_onBoardMaxSwaySpeed, g_onBoardMinSwaySpeed;      /* also at start-up */
extern const float g_onBoardSwaySpeed RR_DATA(0x1d5da8);
extern const float g_onBoardSwayAmplitude RR_DATA(0x1d5db0);

void CamOnBoard_InitStatics(void);
void CCamOnBoard_Fini(CCamOnBoard *self);
void CCamOnBoard_Delete(CCamOnBoard *self);
void CCamOnBoard_Set(CCamOnBoard *self, const CamParam *p);
void CCamOnBoard_Reset(CCamOnBoard *self);
void CCamOnBoard_Start(CCamOnBoard *self, int32_t *arg);
void CCamOnBoard_ApplyToView(CCamOnBoard *self);
void CCamOnBoard_Stop(CCamOnBoard *self);

#endif

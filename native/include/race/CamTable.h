/* CamTable.h: the lens settings of the cameras and small helpers they share. */
#ifndef RACE_CAMTABLE_H
#define RACE_CAMTABLE_H

#include "race/TrackGeometry.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct RaceView RaceView;               /* sequence/RaceView.h */

/* A lens setting: what SetLensSetting puts on a view. */
typedef struct CamLens {
    float fov;                  /* degrees, as the game has it. The window and the player's setting open
                                   it (rr_view_lens) only where a view's projection and planes are made */
    float lensParam;
    float unread8;
    int32_t keepLevel;          /* the horizon stays level */
    int32_t viewValue16;
    int32_t unread20;
    float viewValue24;
    int32_t lens28;
    float unread32;
    int32_t unread36;
    float viewValue40;
    int32_t viewValue44;
    int32_t viewValue48;
} CamLens;
RR_SIZE32(CamLens, 0x34);

/* A ramp: hiVal at and above hi, loVal at and below lo, a straight line between. */
typedef struct Ramp {
    float hiVal, hi;
    float loVal, lo;
} Ramp;
RR_SIZE32(Ramp, 0x10);

/* The settings: 0 first person, 1 chase, 2 roadside (CCamBurial), 3 on board, 4 TV, 5 scenery,
   7 car check. Filled at start-up (values in CamTable.cpp). */
extern CamLens g_lensSettings[9];
extern PlaneList g_cameraWalls;             /* the walls near the camera being tested */

void CamTable_InitStatics(void);            /* fills the settings; RaceCameras_InitStatics calls it */

/* An angle brought into range. */
static inline Angle WrappedAngle(float a)
{
    Angle r = { a };

    WrapAngleSplitTurn(&r);
    return r;
}

void SetLensSetting(int32_t n, RaceView *v);
/* Tests a camera's move from last to pos against the walls within 100 units, puts the corrected position in out
   and keeps it 100 units above the ground. Returns the wall test's result. */
int32_t KeepCameraOffWalls(const Vec4 *pos, const Vec4 *last, int32_t area, Vec4 *out);
float ReadRamp(const Ramp *r, float x);
Euler DirectionToEuler(Vec4 v);             /* the yaw and pitch (order 4) of a direction */
void DebugPrintLine(char *buf, int32_t line, const char *fmt, ...);     /* nothing in retail */

#endif

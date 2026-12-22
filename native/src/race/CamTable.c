/* The lens settings of the cameras, and the helpers they share. */
#include "race/CamTable.h"

#include "race/CamTV.h"
#include "race/MapManager.h"
#include "sequence/RaceView.h"

CamLens g_lensSettings[9];
PlaneList g_cameraWalls;

/* @from 0x08271c 0x0828a4
   The settings; the ninth is empty. */
void CamTable_InitStatics(void)
{
    const CamLens settings[9] = {
        { g_degToRad * 27.5f, 1.0f, 1.0f, 0, 0, 0, 0, 0, 1.0f, -1, 1.0f, 0, 0 },
        { g_degToRad * 30.0f, 1.0f, 1.0f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 1, 1 },
        { g_degToRad * 15.0f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0 },
        { g_degToRad * 27.5f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0 },
        { g_degToRad * 27.5f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0 },
        { g_degToRad * 27.5f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0 },
        { g_degToRad * 27.5f, 0, 0, 0, 0, 0, 0, 0, 1.0f, -1, 1.0f, 0, 0 },
        { g_degToRad * 30.0f, 1.0f, 1.0f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 1, 1 },
    };

    memcpy(g_lensSettings, settings, sizeof g_lensSettings);
}

/* @from 0x0823f0
   Puts setting n on a view. The lens is the original's; the view opens it for the window. */
void SetLensSetting(int32_t n, RaceView *v)
{
    const CamLens *l = &g_lensSettings[n];

    v->clearedByLens676 = 0;
    v->base.halfFov = l->fov * 0.5f;
    v->base.scale = 1.0f / TanRational(v->base.halfFov);
    v->lensParam = l->lensParam;
    v->keepLevel = l->keepLevel;
    v->lensValue720 = l->viewValue48;
    v->lensValue724 = l->viewValue16;
    v->lensValue728 = l->viewValue24;
    v->lens = l->lens28;
    v->lensValue732 = l->viewValue44;
    v->lensValue736 = l->viewValue40;
}

/* @from 0x08249c */
int32_t KeepCameraOffWalls(const Vec4 *pos, const Vec4 *last, int32_t area, Vec4 *out)
{
    int32_t hit;
    float ground;

    CollectPlanes(&g_cameraWalls, area, pos->x, pos->z);
    hit = SlideAlongWalls(&g_cameraWalls, pos, last, out, 100.0f);
    ground = CourseAreas_GetGroundHeight(&g_courseAreas, pos->x, pos->z);
    if (pos->y + 100.0f < ground)
        out->y = ground + 100.0f;
    else
        out->y = 0;
    return hit;
}

/* @from 0x082588 */
float ReadRamp(const Ramp *r, float x)
{
    if (x <= r->lo)
        return r->loVal;
    if (r->hi <= x)
        return r->hiVal;
    return r->loVal + (r->hiVal - r->loVal) * ((x - r->lo) / (r->hi - r->lo));
}

/* @from 0x0825dc
   The yaw from the direction's x and z, then the pitch from its height with the yaw undone. */
Euler DirectionToEuler(Vec4 v)
{
    Euler r;
    Angle yaw = WrappedAngle(Atan2Poly(-v.x, -v.z));

    RotatePair(WrappedAngle(-yaw.a), &v.z, &v.x);
    r.a[0] = WrappedAngle(Atan2Poly(v.y, -v.z)).a;
    r.a[1] = yaw.a;
    r.a[2] = 0;
    r.order = 4;
    return r;
}

/* @from 0x0828c4 */
void DebugPrintLine(char *buf, int32_t line, const char *fmt, ...)
{
    (void)buf;
    (void)line;
    (void)fmt;
}

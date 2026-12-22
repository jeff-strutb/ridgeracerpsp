/* How a computer's car chooses its place across the road. Its lateral position is a share of the way from
 * the racing line to the road's edge, or of the room between the middle and the edge; both keep it 2 metres
 * off the edge. It looks for the cars near it, picks a share that passes them, measures the bends ahead
 * for its pedals, and wobbles now and then. */
#include <float.h>

#include "race/CarDriveStep.h"
#include "race/CarMatrix.h"
#include "race/CourseRoadLine.h"
#include "race/MapManager.h"
#include "race/RaceRandom.h"
#include "race/RidgeComcar.h"
#include "race/SlotResetChain.h"

#define FRAME (1.0f / 60.0f)

static inline float LineAt(const CRidgeComcar *o, int32_t k)
{
    return o->base.courseLine[k].lateral * 1.024f;
}

/* An angle that is at most a turn out, into -pi..pi. */
static inline float WrapOnce(float a)
{
    if (3.1415927f < a)
        return a - 6.2831855f;
    if (a < -3.1415927f)
        return a + 6.2831855f;
    return a;
}

/* @from 0x0fa900
   The road point of a sum of two. */
int32_t WrapRoadIndexSum(CRidgeComcar *unused, int32_t a, int32_t b)
{
    (void)unused;
    return CourseAreas_WrapIndex(&g_courseAreas, a + b);
}

/* The road's width on one side at a car's place: between point k's and j's. */
static float WidthBetween(int32_t k, int32_t j, int negative, float frac)
{
    int16_t neg, pos, nextNeg, nextPos;
    int edge, next;

    CourseAreas_GetRoadWidths(&g_courseAreas, k, &neg, &pos);
    CourseAreas_GetRoadWidths(&g_courseAreas, j, &nextNeg, &nextPos);
    edge = negative ? neg : pos;
    next = negative ? nextNeg : nextPos;
    return (float)(next - edge) * frac + (float)edge;
}

/* @from 0x0fa928
   Places the car's share on the road ten points ahead, and returns the way there as an angle in the car's
   axes. */
float PlaceOnRoadLine(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    const CarPhys *course = &o->base.base.course;
    float x = course->courseT;
    float frac = x - (float)rr_f2i(x);
    int32_t k = CRidgeComcar_Vt(o)->WrapRoadIndexSum(o, ph->segment, 10);
    int32_t j = CourseAreas_WrapIndex(&g_courseAreas, k + 1);
    float lateral, h, x0, y0, z0, x1, y1, z1;
    Vec4 pos, rel;
    Angle dh, a;

    if (d->mode == LATERAL_LINE_SHARE) {
        const CourseLine *line = o->base.courseLine;
        float from = line[k].lateral;
        float at = (from + (line[j].lateral - from) * frac) * 1.024f;
        int negative = d->com.lineShare < 0.0f;

        lateral = WidthBetween(k, j, negative, frac) * 0.001f - 1.0f;
        lateral = negative ? lateral + at : lateral - at;
        lateral -= 2.0f;
        if (lateral < 0.0f)
            lateral = 0.0f;
        lateral *= d->com.lineShare;
        lateral += at;
    } else {
        lateral = WidthBetween(k, j, d->com.roomShare < 0.0f, frac);
        lateral *= 0.001f;
        lateral -= 2.0f;
        lateral *= d->com.roomShare;
    }

    CourseAreas_GetCenterPoint(&g_courseAreas, (float)k, &x0, &y0, &z0);
    CourseAreas_GetCenterPoint(&g_courseAreas, (float)j, &x1, &y1, &z1);
    pos = v4_make(((x1 - x0) * frac + x0) * 0.001f, -((y1 - y0) * frac + y0) * 0.001f,
                  -((z1 - z0) * frac + z0) * 0.001f, 1.0f);
    h = CourseAreas_GetPointHeading(&g_courseAreas, k);
    dh.a = CourseAreas_GetPointHeading(&g_courseAreas, j) - h;
    WrapAngleSplitTurn(&dh);
    a.a = h + dh.a * frac;
    WrapAngleSplitTurn(&a);
    pos.x += CosPolyReduced(a.a) * lateral;
    pos.z += SinPolyReduced(a.a) * lateral;

    rel = v4_make(pos.x - course->posX * 0.001f, pos.y - -course->posY * 0.001f,
                  pos.z - -course->posZ * 0.001f, 0.0f);
    Vec3TransformBankE100(&pos, &ph->matA, &rel);
    return Atan2Poly(pos.z, pos.x);
}

/* @from 0x0fadd4
   The push the body gets in a turn: sideways to the way the car goes, by its weight and how far its
   heading moves this frame. */
void UpdateBodyTurn(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    BodyRecord *g = g_bodyRecord;
    Angle turn;
    Vec4 t;

    g->turnSize = fabsf(ph->drive.com.headingStep);
    if (1.5707964f <= g->turnSize)
        g->turnSize = 3.1415927f - g->turnSize;
    if (g->turnSize < 0.017453292f) {
        g->turnSize = g->turnSize / 0.017453292f;
        ph->turning = 0;
        g->pushSize = ph->mass * 9.8f * g->turnSize * 0.2f;
    } else {
        ph->turning = 1;
        g->pushSize = ph->mass * 9.8f * 0.2f;
    }
    if (ph->speed < 10.0f)
        g->pushSize = g->pushSize * (ph->speed * 0.1f);
    ph->slipAngle = -Atan2Poly(ph->localVel.x, ph->localVel.z);
    g->push = v4_make(0.0f, 0.0f, -g->pushSize * o->base.corneringLossRatio, 0.0f);
    Mat34_SetIdentity(&g->turnMatrix);
    turn.a = ph->slipAngle;
    WrapAngleSplitTurn(&turn);
    Mat34_RotatePlane(&g->turnMatrix, turn, 2, 0);
    Vec3TransformBankE100(&t, &g->turnMatrix, &g->push);
    Vec3TransformBankE100(&ph->tyreForce, &ph->matB, &t);
}

/* @from 0x0fafe8
   flag 0: from a's rear corner to b's front one; else the other way. */
float BoxGap(CRidgeComcar *unused, const CCarDyn *a, const CCarDyn *b, int32_t flag)
{
    (void)unused;
    return (flag ? a->corner[0].z - b->corner[2].z : b->corner[0].z - a->corner[2].z) + 0.5f;
}

/* The room from the racing line to the road's edge on one side, less 2 metres. */
static float RoomFromLine(const CRidgeComcar *o, int32_t k, int negative)
{
    int16_t neg, pos;

    CourseAreas_GetRoadWidths(&g_courseAreas, k, &neg, &pos);
    return (negative ? ((float)neg * 0.001f - 1.0f) + LineAt(o, k)
                     : ((float)pos * 0.001f - 1.0f) - LineAt(o, k)) - 2.0f;
}

/* @from 0x0fb01c */
float LateralShareFromLine(CRidgeComcar *o, int32_t k, float x)
{
    float t = x - LineAt(o, k);
    int negative = t < 0.0f;
    float r = t / RoomFromLine(o, k, negative);

    return negative ? rr_clampf(r, -1.0f, 0.0f) : rr_clampf(r, 0.0f, 1.0f);
}

/* The room from the middle of the road to its edge on x's side, less 2 metres. */
static float RoomAtSide(int32_t i, float x)
{
    int16_t neg, pos;

    CourseAreas_GetRoadWidths(&g_courseAreas, i, &neg, &pos);
    return (float)(x >= 0.0f ? pos : neg) * 0.001f - 2.0f;
}

/* @from 0x0fb194 */
float LateralShareOfRoom(CRidgeComcar *o, int32_t i, float x)
{
    float d = RoomAtSide(i, x);

    (void)o;
    if (d > 0.0f)
        return x / d;
    return x >= 0.0f ? 1.0f : -1.0f;
}

/* @from 0x0fb240 */
float LateralFromLineShare(CRidgeComcar *o, float x, int32_t k)
{
    float d = RoomFromLine(o, k, x < 0.0f);

    if (d < 0.0f)
        d = 0.0f;
    return LineAt(o, k) + d * x;
}

/* @from 0x0fb364 */
float LateralFromRoomShare(CRidgeComcar *o, float x, int32_t i)
{
    float d = RoomAtSide(i, x);

    (void)o;
    return d < 0.0f ? 0.0f : x * d;
}

/* @from 0x0fb3f0
   Changes what the car's lateral position is a share of, keeping the position, and starts the move to the
   share aimed for: back to the line in a second, or to a share of the room in a second and more. */
void SetLateralMode(CRidgeComcar *o, int32_t mode)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(o);
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;

    if (!o->base.courseLine)
        return;
    switch (mode) {
    case LATERAL_LINE_SHARE:
        if (d->mode == LATERAL_LINE_SHARE)
            return;
        d->mode = LATERAL_LINE_SHARE;
        d->com.lineShare = vt->LateralShareFromLine(o, ph->segment,
                                                    vt->LateralFromRoomShare(o, d->com.roomShare, ph->segment));
        d->com.lineShareTarget = 0.0f;
        d->com.moveRate = d->com.lineShareTarget - d->com.lineShare;
        d->com.moveLength = 1.0f;
        d->com.moveTime = 1.0f;
        break;
    case LATERAL_ROOM_SHARE: {
        float r;

        if (d->mode != mode) {
            d->mode = mode;
            d->com.roomShare = vt->LateralShareOfRoom(o, ph->segment,
                                                      vt->LateralFromLineShare(o, d->com.lineShare, ph->segment));
        }
        r = d->com.roomShareTarget - d->com.roomShare;
        d->com.moveTime = fabsf(r) + 1.0f;
        d->com.moveRate = r / d->com.moveTime * FRAME;
        break;
    }
    }
    d->com.moving = 1;
}

/* @from 0x0fb534
   The share at which this car can pass car s: the middle of the wider side of the road beside it. None
   when the racing line runs clear of that car. */
void FindPassingShare(CRidgeComcar *o, CCarDyn *s, RoadShare *out)
{
    int16_t left, right;
    float lateral = s->sideMetres;
    float gap = LineAt(o, s->segment) - lateral;
    float target;

    if (2.0f < gap || gap < -2.0f) {
        out->f = 0.0f;
        out->flag = 0;
        return;
    }
    CourseAreas_GetRoadWidths(&g_courseAreas, s->segment, &left, &right);
    if (lateral < 0.0f) {
        target = (((float)right * 0.001f - lateral) - 2.0f) * 0.5f;
        target += lateral;
    } else {
        target = (((float)left * 0.001f + lateral) - 2.0f) * 0.5f;
        target -= lateral;
    }
    out->f = CRidgeComcar_Vt(o)->LateralShareOfRoom(o, s->segment, target);
    out->flag = 1;
}

/* The distance between two places on the ground. */
static float GroundDistance(const Vec4 *a, const Vec4 *b)
{
    float x = a->x - b->x;
    float z = a->z - b->z;

    return sqrtf(x * x + z * z);
}

/* @from 0x0fb680
   Notes which of the two cars ahead are reached soon: the places across the road of those reached within
   2 seconds, from left to right, and how soon the player's car is reached (below 0 when the gap to it is
   small and only grows). Returns whether there is a car ahead. */
int32_t FindNearCars(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    float gap[2] = { 0.0f, 0.0f };
    float time[2] = { 0.0f, 0.0f };
    float best[2] = { FLT_MAX, FLT_MAX };
    float t;

    d->com.closingTime = -FLT_MAX;
    if (!ph->ahead[0])
        return 0;
    for (int i = 0; i < 2 && ph->ahead[i]; i++) {
        const CCarDyn *s = ph->ahead[i];
        float rate;

        gap[i] = (float)ph->gapToAhead[i] * 0.01f - CRidgeComcar_Vt(o)->BoxGap(o, ph, s, 0);
        t = GroundDistance(&ph->prevPos, &s->prevPos);
        rate = (GroundDistance(&ph->pos, &s->pos) - t) / 0.016666668f;
        if (rate < 0.0f)
            time[i] = gap[i] / -rate;
        if (s->notPlayerCar == 0) {
            if (time[i] != 0.0f)
                d->com.closingTime = time[i];
            else if (gap[i] < ph->speed * 0.8f)
                d->com.closingTime = -rate;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (!(time[i] < 2.0f && 0.0f < time[i]))
            continue;
        if (time[i] < best[1]) {
            best[1] = time[i];
            d->com.nearLateral[1] = ph->ahead[i]->sideMetres;
            if (d->com.nearCount < 2)
                d->com.nearCount++;
        }
        if (best[1] < best[0]) {
            t = best[1];
            best[1] = best[0];
            best[0] = t;
            t = d->com.nearLateral[1];
            d->com.nearLateral[1] = d->com.nearLateral[0];
            d->com.nearLateral[0] = t;
        }
    }
    if (d->com.nearCount == 2 && d->com.nearLateral[0] > d->com.nearLateral[1]) {
        t = d->com.nearLateral[1];
        d->com.nearLateral[1] = d->com.nearLateral[0];
        d->com.nearLateral[0] = t;
    }
    return 1;
}

/* @from 0x0fba10
   The share in the middle of the widest gap that the near cars leave in the free room. Returns 0 when there
   is none to take: no near car, a single one that is off the racing line, or a gap the line runs through. */
int32_t FindGapBetweenCars(CRidgeComcar *o, RoadShare *out)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    int32_t n = d->com.nearCount;
    float line = LineAt(o, ph->segment);
    float edge[4];
    float best = 0.0f;
    float mid, x;
    int at = 0;

    if (n == 0)
        return 0;
    if (n == 1 && 2.5f < fabsf(d->com.nearLateral[0] - line))
        return 0;
    edge[0] = d->com.roomLeft;
    for (int i = 0; i < n; i++)
        edge[i + 1] = d->com.nearLateral[i];
    edge[n + 1] = d->com.roomRight;
    for (int i = 0; i < n + 1; i++) {
        x = fabsf(edge[i] - edge[i + 1]);
        if (best < x) {
            best = x;
            at = i;
        }
    }
    mid = best * 0.5f + edge[at];
    x = mid - line;
    if (x < 2.0f && -2.0f < x)
        return 0;
    out->f = CRidgeComcar_Vt(o)->LateralShareOfRoom(o, ph->segment, mid);
    out->flag = 1;
    return 1;
}

/* Whether car i of the cars ahead, or behind, is beside this one. */
static int IsBeside(CRidgeComcar *o, int behind, int i)
{
    CCarDyn *ph = &o->base.base.dynamics;

    if (behind)
        return (float)ph->gapToBehind[i] * -0.01f < CRidgeComcar_Vt(o)->BoxGap(o, ph, ph->behind[i], 1);
    return (float)ph->gapToAhead[i] * 0.01f < CRidgeComcar_Vt(o)->BoxGap(o, ph, ph->ahead[i], 0);
}

/* @from 0x0fbbe8
   A car beside this one that stands between it and the racing line; NULL when there is none. */
CCarDyn *FindCarTowardsLine(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    float target = LineAt(o, CRidgeComcar_Vt(o)->WrapRoadIndexSum(o, ph->segment, 10));
    float gap = target - ph->sideMetres;

    for (int behind = 0; behind < 2; behind++) {
        CCarDyn *const *list = behind ? ph->behind : ph->ahead;

        for (int i = 0; i < 2 && list[i]; i++) {
            float d, e;

            if (!IsBeside(o, behind, i))
                continue;
            d = list[i]->sideMetres - ph->sideMetres;
            e = list[i]->sideMetres - target;
            if (gap < 0.0f ? d < 0.0f && -1.5f < e : 0.0f < d && e < 1.5f)
                return list[i];
        }
    }
    return NULL;
}

/* @from 0x0fbe28
   The free room across the road: from edge to edge, less 2 metres, and less what the cars beside this one
   take with 3 metres to spare. When the racing line lies outside it the car stays where it is across the
   road; when only the car does, it goes back to the line. */
void KeepInFreeRoom(CRidgeComcar *o)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(o);
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    int16_t neg, pos;
    float h;
    int lineOut, carOut;

    CourseAreas_GetRoadWidths(&g_courseAreas, ph->segment, &neg, &pos);
    d->com.roomLeft = -((float)neg * 0.001f - 2.0f);
    d->com.roomRight = (float)pos * 0.001f - 2.0f;
    for (int behind = 0; behind < 2; behind++) {
        CCarDyn *const *list = behind ? ph->behind : ph->ahead;

        for (int i = 0; i < 2 && list[i]; i++) {
            float side;

            if (!IsBeside(o, behind, i))
                continue;
            side = list[i]->sideMetres;
            if (side - ph->sideMetres < 0.0f) {
                if (d->com.roomLeft < side + 3.0f)
                    d->com.roomLeft = side + 3.0f;
            } else {
                if (side - 3.0f < d->com.roomRight)
                    d->com.roomRight = side - 3.0f;
            }
        }
    }
    h = LineAt(o, ph->segment);
    lineOut = h < d->com.roomLeft || d->com.roomRight < h;
    h = ph->sideMetres;
    carOut = h < d->com.roomLeft || d->com.roomRight < h;
    if (lineOut) {
        d->com.roomShareTarget = vt->LateralShareOfRoom(o, ph->segment, h);
        vt->SetLateralMode(o, LATERAL_ROOM_SHARE);
    } else if (carOut) {
        vt->SetLateralMode(o, LATERAL_LINE_SHARE);
    }
}

/* @from 0x0fc138
   In a bend, a car with nothing else to do moves in front of the player's: when that one is 1.5 to 4
   seconds ahead, or draws away slowly. */
void FollowPlayerLateral(CRidgeComcar *o)
{
    CarDrive *d = &o->base.base.dynamics.drive;
    float t = d->com.closingTime;

    if (d->com.moving || d->com.holding)
        return;
    if (!(0.2f < d->com.bendTotal))
        return;
    if (0.0f < t ? !(1.5f < t && t < 4.0f) : !(-10.0f < t))
        return;
    d->com.roomShareTarget = g_playerCar->base.dynamics.roomShare;
    CRidgeComcar_Vt(o)->SetLateralMode(o, LATERAL_ROOM_SHARE);
}

/* @from 0x0fc1fc
   A car told to keep to a side drives near the road's edge, on the side the bends ahead ask for. */
void HoldRoadSide(CRidgeComcar *o)
{
    CarDrive *d = &o->base.base.dynamics.drive;
    float s;

    if (d->com.sideMode != 1 || d->com.moving || d->com.holding)
        return;
    s = d->com.bendNeg + d->com.bendPos;
    if (s < 0.0f) {
        if (d->com.positiveSide == 0 && s < -0.2f)
            d->com.positiveSide = 1;
    } else {
        if (d->com.positiveSide == 1 && 0.2f < s)
            d->com.positiveSide = 0;
    }
    d->com.roomShareTarget = d->com.positiveSide == 0 ? -0.9f : 0.9f;
    CRidgeComcar_Vt(o)->SetLateralMode(o, LATERAL_ROOM_SHARE);
}

/* @from 0x0fc2e0 */
void ComcarSlot61Nothing(CRidgeComcar *o)
{
    (void)o;
}

/* @from 0x0fc2e8
   Chooses where to drive across the road this frame: in the free room, through a gap between the cars
   ahead, before the player's car. With nothing to do it goes back to the line, or takes a place within a
   tenth of it for a second or two. */
void UpdateLateralTarget(CRidgeComcar *o)
{
    const CRidgeComcarVtbl *vt = CRidgeComcar_Vt(o);
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    float t;

    d->com.nearCount = 0;
    d->com.nearLateral[0] = FLT_MAX;
    d->com.nearLateral[1] = FLT_MAX;
    d->com.moving = 0;
    if (o->base.courseLine) {
        RoadShare share;

        vt->KeepInFreeRoom(o);
        vt->FindNearCars(o);
        if (vt->FindGapBetweenCars(o, &share)) {
            d->com.roomShareTarget = share.f;
            d->com.holding = 1;
            vt->SetLateralMode(o, LATERAL_ROOM_SHARE);
        }
        vt->FollowPlayerLateral(o);
        vt->StepComcarPace(o);
    }
    if (d->com.moving != 0 || !(d->com.idleTime <= 0.0f) || !(d->com.moveTime <= 0.0f))
        return;
    d->com.holding = 0;
    if (d->mode != LATERAL_LINE_SHARE) {
        vt->SetLateralMode(o, LATERAL_LINE_SHARE);
        return;
    }
    t = (RandomStepFloat(&ph->random) - 0.5f) * 0.2f;
    d->com.moveLength = 1.0f;
    d->com.lineShareTarget = t;
    d->com.moveRate = t - d->com.lineShare;
    d->com.moveTime = 1.0f;
    d->com.idleTime = RandomStepFloat(&ph->random) + 1.0f;
}

/* Moves a share by a step, with all wheels on the ground, and ends the move at its target or its time. */
static void MoveShare(const CCarDyn *ph, CarDrive *d, float *share, float target, float step)
{
    if (ph->wheelsDown == 4) {
        *share += step;
        d->com.moveTime -= FRAME;
    }
    if ((0.0f < step && target <= *share) || (step < 0.0f && target >= *share)) {
        *share = target;
        d->com.moveTime = 0.0f;
    }
    if (d->com.moveTime <= 0.0f) {
        d->com.moveTime = 0.0f;
        *share = target;
    }
}

/* @from 0x0fc4a8
   A frame of the move across the road. A share of the line speeds up to the middle of the move and slows
   down again; a share of the room goes evenly. Without a move the idle time runs. */
void StepLateralMove(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;

    switch (d->mode) {
    case LATERAL_LINE_SHARE:
        if (0.0f < d->com.moveTime) {
            float length = d->com.moveLength;
            float mean = d->com.moveRate / length * FRAME;
            float half = length * 0.5f;
            float step = mean + mean;

            step *= half < d->com.moveTime ? (length - d->com.moveTime) / half : d->com.moveTime / half;
            MoveShare(ph, d, &d->com.lineShare, d->com.lineShareTarget, step);
        } else {
            d->com.idleTime -= FRAME;
            if (d->com.idleTime < 0.0f)
                d->com.idleTime = 0.0f;
        }
        break;
    case LATERAL_ROOM_SHARE:
        d->com.lineShare = 0.0f;
        d->com.lineShareTarget = 0.0f;
        if (0.0f < d->com.moveTime) {
            MoveShare(ph, d, &d->com.roomShare, d->com.roomShareTarget, d->com.moveRate);
        } else {
            d->com.idleTime -= FRAME;
            if (d->com.idleTime < 0.0f)
                d->com.moveTime = 0.0f;     /* not the idle time, as in the original */
        }
        break;
    }
}

/* The way the road, or the computer cars' line on it, heads at a point. */
static float HeadingAhead(const CRidgeComcar *o, int32_t i)
{
    float w;

    if (o->base.base.dynamics.drive.mode == LATERAL_LINE_SHARE)
        w = (float)-o->base.courseLine[i].heading * 3.1415927f * (1.0f / 32768.0f);
    else
        w = CourseAreas_GetPointHeading(&g_courseAreas, i);
    return WrapOnce(w + 1.5707964f);
}

/* @from 0x0fc6e8
   Adds up the road's turns ahead, over as many metres as the car makes in a second (10 to 100): to either
   side, in all, and the largest one. The largest is compared by size but kept with its sign, as in the
   original, so that after a turn to the negative side the next one always takes its place. */
void MeasureRoadBend(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    float neg = 0.0f, pos = 0.0f, peak = 0.0f;
    float sum, rest, ang, t;
    int32_t i;

    d->com.lookAhead = ph->speed;
    if (100.0f < d->com.lookAhead)
        d->com.lookAhead = 100.0f;
    if (d->com.lookAhead < 10.0f)
        d->com.lookAhead = 10.0f;
    ang = AngleDifference(d->com.steerTarget, ph->velHeading);
    t = WrapOnce(ang + ph->velHeading);
    i = CourseAreas_WrapIndex(&g_courseAreas, ph->segment + rr_f2i(d->com.lookAhead / 2.5f));
    if (ang < 0.0f)
        neg += ang;
    else
        pos += ang;
    sum = fabsf(ang);
    for (rest = d->com.lookAhead; 0.0f < rest; rest -= 1.024f) {
        float w = HeadingAhead(o, i);

        ang = WrapOnce(d->mode == LATERAL_LINE_SHARE ? AngleDifference(t, w) : t - w);
        if (ang < 0.0f)
            neg += ang;
        else
            pos += ang;
        sum += fabsf(ang);
        if (peak < fabsf(ang))
            peak = ang;
        t = w;
        i = CourseAreas_WrapIndex(&g_courseAreas, i + 1);
    }
    d->com.bendNeg = neg;
    d->com.bendPos = pos;
    d->com.bendTotal = sum;
    d->com.bendPeak = peak;
    d->com.bendRate = sum * FRAME;
}

/* @from 0x0fcc08
   Starts a wobble in a car that has none and stands on its wheels: half as large as the road's turn over
   the next three seconds, by a fifth more or less, and 2.5 to 3.5 seconds long. */
void StartWobble(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    float at, cur;
    float sum = 0.0f;
    int32_t idx = 0;

    if (d->com.wobbling != 0 || ph->wheelsDown != 4)
        return;
    at = (float)ph->segment;
    cur = CourseAreas_GetPointHeading(&g_courseAreas, ph->segment);
    for (int n = 0; n < 3; n++) {
        float prev = cur;

        at += ph->speed;
        idx = CourseAreas_WrapIndex(&g_courseAreas, rr_f2i(at));
        cur = CourseAreas_GetPointHeading(&g_courseAreas, idx);
        sum += AngleDifference(cur, prev) * 0.5f;
    }
    d->com.wobbleIndex = idx;
    d->com.wobbleSize = sum * ((RandomStepFloat(&ph->random) * 0.4f - 0.2f) + 1.0f);
    d->com.wobblePeriod = (RandomStepFloat(&ph->random) + 3.0f) - 0.5f;
    d->com.wobbling = 1;
    d->com.wobbleTime = 0.0f;
}

/* @from 0x0fcd88
   A frame of the wobble: it grows for half its time and shrinks for the other, and the car slips as much.
   At its end, or past the road point it was made for, the heading keeps what is left of it. */
void StepWobble(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    CarDrive *d = &ph->drive;
    float half, value, here, there;

    o->base.slipRatio = 0.0f;
    if (d->com.wobbling == 0)
        return;
    half = d->com.wobblePeriod * 0.5f;
    if (d->com.wobbleTime < half)
        value = d->com.wobbleSize * (d->com.wobbleTime / half);
    else
        value = d->com.wobbleSize - d->com.wobbleSize * ((d->com.wobbleTime - half) / half);
    o->base.slipRatio = fabsf(value) < 1.0f ? fabsf(value) : 1.0f;
    d->com.wobble = value;
    d->com.wobbleTime += 0.016666668f;
    there = (float)d->com.wobbleIndex;
    here = (float)ph->segment;
    if (!(d->com.wobblePeriod <= d->com.wobbleTime) && rr_f2i(AngleDiffWrap(&here, &there)) < 0)
        return;
    d->com.heading = d->com.heading + d->com.wobble;
    d->com.wobbling = 0;
    d->com.wobble = 0.0f;
}

/* @from 0x0fcec0 */
void SetBelowLevel(CRidgeComcar *o)
{
    o->base.input.word |= DRIVE_GAS_FULL;
}

/* @from 0x0fced0
   The pedals for the bend ahead: full gas while it asks for less than the car can turn, else none, with a
   wobble, and the brake at twice that. A slow car always drives on. */
void UpdateBendLevel(CRidgeComcar *o)
{
    CCarDyn *ph = &o->base.base.dynamics;
    DriveBits *in = &o->base.input;
    float level = o->base.limits.leftGain * o->base.timeScale;
    float rate = ph->drive.com.bendRate;

    in->gas = 0;
    in->brake = 0;
    if (rate < level) {
        in->gas = 7;
    } else {
        if (level + level <= rate)
            in->brake = 7;
        if (level <= rate)
            CRidgeComcar_Vt(o)->StartWobble(o);
    }
    if (ph->speed < 5.5f && in->gas == 0) {
        in->gas = 7;
        in->brake = 0;
    }
}

/* @from 0x0fcfd8
   A frame of the engine, the gears and the pedals. The engine's push goes to the car while its driven
   wheels are down, with some extra for a time after the start. */
void ComcarDriveStep(CRidgeComcar *o)
{
    CRidgeCar *car = &o->base;
    CCarDyn *ph = &car->base.dynamics;
    CarEngine *e = &car->engine;
    CarDrive *d = &ph->drive;

    CarWheelSpinStep(car);
    CarEngineStep(e, ph->drivenDown, ph->slipAngle, ph->speed);
    ComcarEngineStepGear(e, car->input.shiftUp, car->input.shiftDown, ph->wheelsDown);
    CarGasStep(car, &car->input);
    CarBrakeStep(car, &car->input);
    if (ph->drivenDown != 0) {
        ph->extForce.z += e->wheelForce;
        if (0.0f < d->com.gripTime) {
            const ComcarParam *g = d->com.paramInUse;
            float ratio = d->com.gripTime / g->gripTime;

            if (!(g->gripTime <= 60.0f))
                ratio *= ratio;
            ph->extForce.z += ratio * g->gripForce * 9.8f / 0.32f;
            d->com.gripTime -= FRAME;
            if (d->com.gripTime < 0.0f)
                d->com.gripTime = 0.0f;
        }
    }
    ph->sideShare = 0.225f;
    if (e->brake == 0.0f && car->replayState != CAR_HELD && e->pedal == 0.0f)
        e->brake = 1.0f;
}

/* @from 0x0fd184
   Turns the car's heading towards its place on the line, within the limits of its steering, and works out
   the turns of the nose and of the way it goes that bring it onto that heading in three frames. */
void UpdateSteering(CRidgeComcar *o)
{
    CRidgeCar *car = &o->base;
    CCarDyn *ph = &car->base.dynamics;
    CarDrive *d = &ph->drive;
    float target = CRidgeComcar_Vt(o)->PlaceOnRoadLine(o);
    float x, hi, lo, turn;
    Angle nose;

    d->com.steerTarget = target;
    x = AngleDifference(target, d->com.heading);
    hi = car->limits.leftGain * car->timeScale * car->steerScale;
    lo = car->limits.rightGain * car->timeScale * car->steerScale;
    if (hi < x)
        x = hi;
    else if (x < lo)
        x = lo;
    x = AngleDifference(x, d->com.headingStep);
    d->com.headingStep = d->com.headingStep + x * 30.0f * FRAME;
    ph->travelAngle = -Atan2Poly(ph->localVel.x, ph->localVel.z);
    if (ph->wheelsDown >= 3)
        d->com.heading = WrapOnce(d->com.heading + d->com.headingStep);
    nose.a = ph->rot.a[1] + 1.5707964f;
    WrapAngleSplitTurn(&nose);
    turn = AngleDifference(d->com.heading, WrapOnce(nose.a)) * FRAME / 0.05f;
    ph->yawRate = WrapOnce(turn + d->com.wobble * FRAME / 0.05f);
    x = AngleDifference(d->com.heading, ph->turnAngle);
    ph->slide = ph->wheelsDown >= 3 ? x * FRAME / 0.05f : x * FRAME;
}

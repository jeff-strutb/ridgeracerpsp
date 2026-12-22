/* A car's movement of the tick against the walls around it: how far it is put back, and how it bounces. */
#include "race/CarEventDispatch.h"

#include "race/CarMatrix.h"
#include "race/MapManager.h"
#include "race/TrackGeometry.h"

/* Between the course's axes and the car's: y and z change sign. */
static inline void FlipYZ(Vec4 *v)
{
    v->y = -v->y;
    v->z = -v->z;
    v->w = 1.0f;
}

static inline void RotateBy(Mat34 *m, float angle, int i, int j)
{
    Angle a = { angle };

    WrapAngleSplitTurn(&a);
    Mat34_RotatePlane(m, a, i, j);
}

/* From the course's units to metres in the car's axes. */
static inline void ToMetres(Vec4 *v)
{
    FlipYZ(v);
    Vec3ScaleSelf(v, 0.001f);
}

/* @from 0x0be874
   Moves the car's outline from its last place to this one. When it meets a wall, the hit is kept in the
   car; the wall's edges, at the ground and raised, and its normal go to the body record; the car keeps 95
   hundredths of its speed along the wall, leaves the wall at 8 m/s, does not go down, and is put back out
   of the wall. */
void CarBuildFrameBlock(CCarEventList *list, CRidgeCar *car)
{
    CCarBufferPSP *b = &car->base;
    CCarDyn *ph = &b->dynamics;
    BodyContact *c = &g_bodyRecord->contact;
    Vec4 push = { 0 }, slide = { 0 }, dir = { 0 }, end0 = { 0 }, end1 = { 0 }, up = { 0 };
    Vec4 to, from, out;
    Vec4 t = { 0 };
    float angle = 0.0f, speed = 0.0f;
    int kind;

    (void)list;
    c->lateral = ph->sideMetres;
    c->section = ph->segment;
    c->turn = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    ph->collided = 0;
    CollectPlanes(&b->hitState, b->course.section, b->course.posX, b->course.posZ);

    to = ph->pos;
    FlipYZ(&to);
    Vec3ScaleSelf(&to, 1000.0f);
    from = ph->prevPos;
    FlipYZ(&from);
    Vec3ScaleSelf(&from, 1000.0f);
    kind = PushOutlineFromWalls(&b->hitState, &to, ph->rot.a[1], &from, ph->prevRot.a[1], &push, &slide, &angle,
                                &speed, &dir, &end0, &end1);

    b->hitKind = 0;
    b->contactPush = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    b->wallPush = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    b->wallHitAngle.a = 0.0f;
    b->wallHitDamage = 0.0f;
    b->wallDirection = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    if (kind == 0)
        return;

    ph->collided = 1;
    b->hitKind = kind;
    b->contactPush = push;
    b->wallPush = slide;
    b->wallHitAngle.a = angle;
    b->wallHitDamage = speed;
    b->wallDirection = dir;
    end1.y = end0.y = CourseAreas_GetGroundHeightAndNormal(&g_courseAreas, end0.x, end0.z, &up);
    ToMetres(&push);
    ToMetres(&end0);
    ToMetres(&end1);
    FlipYZ(&up);

    /* The wall between its ends, ten metres high, and its normal. */
    c->edge0 = end1;
    c->edge1 = end0;
    out = up;
    Vec3ScaleSelf(&out, 10.0f);
    Vec3AddInl(&t, &c->edge0, &out);
    c->edge0Up = t;
    Vec3AddInl(&t, &c->edge1, &out);
    c->edge1Up = t;
    Vec3SubInl(&t, &c->edge1, &c->edge0Up);
    c->side0 = t;
    Vec3SubInl(&t, &c->edge1Up, &c->edge0);
    c->side1 = t;
    Vec3CrossInl(&t, &c->side0, &c->side1);
    out = t;
    Vec3NormalizeSelf(&out);

    /* The speed in the wall's axes: x along it, z into it. */
    c->turn.x = Atan2Poly(out.y, sqrtf(1.0f - out.y * out.y));
    c->turn.y = Atan2Poly(-out.x, out.z);
    Mat34_SetIdentity(&c->rot);
    RotateBy(&c->rot, c->turn.y, 2, 0);
    RotateBy(&c->rot, c->turn.x, 1, 2);
    Vec3TransformBankE100(&t, &c->rot, &ph->vel);
    c->velocity = t;
    c->velocity.x *= 0.95f;
    c->velocity.z = -8.0f;
    if (c->velocity.y < 0.0f)
        c->velocity.y = 0.0f;
    Vec3TransformM100(&t, &c->rot, &c->velocity);
    ph->vel = t;
    Vec3AddSelf(&ph->pos, &push);
}

/* @from 0x0bef6c
   Works out a place along a direction in its own copies; nobody gets it. */
void PlaceMatrixAlongDirection(CCarEventList *list, Vec4 dir, Vec4 pos, Placement place)
{
    float yaw = -Atan2Poly(dir.x, dir.z);
    float pitch = Atan2Poly(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z));

    (void)list;
    Mat34_SetIdentity(&place.rot);
    RotateBy(&place.rot, yaw, 2, 0);
    RotateBy(&place.rot, pitch, 1, 2);
    place.pos = v4_make(-pos.x, -pos.y, -pos.z, 1.0f);
}

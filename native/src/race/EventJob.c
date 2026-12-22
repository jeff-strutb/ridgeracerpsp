/* What each type of course event does. Every type has four handlers, reached through four tables: Eval
 * scores how urgently a running event wants to be drawn (below 0: not at all), Run draws it, Release lets
 * go of what it holds, and Flag answers 1. The events of some types keep a work object that steps once a
 * tick: the moving models, the helicopter, the cyclists, the flashes, the fireworks, the leaves, the
 * pigeons and the cows. */
#include "race/EventJob.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race/CourseEmitter.h"
#include "race/Fireworks.h"
#include "race/GeModelDisplayList.h"
#include "race/MapManager.h"
#include "race/RecordTable.h"
#include "sequence/RaceView.h"

RaceView *g_eventView;
EventList *g_eventShade;
int32_t g_eventMode;
Matrix g_eventViewTranspose;
Matrix g_eventBillboardMatrix;

CMotWorkList g_motWorks;
CHeliWorkList g_heliWorks;
CCycleWorkList g_cycleWorks;
CFlashWorkList g_flashWorks;
CHanabiWorkList g_hanabiWorks;
CLeafWorkList g_leafWorks;
CHatoWorkList g_hatoWorks;
CUshiWorkList g_ushiWorks;

enum { OBJ_FOURTH_LIGHT = 0x40 };       /* CourseObject.flags: drawn with the fourth light on */

#define WHITE 0xffffffffu

/* The part number of a drawn object: a view of its own per mode, since the small picture is drawn in the
   same tick as the main one. */
static inline int32_t Part(int32_t n)
{
    return g_eventMode << 8 | n;
}

/* An angle of 65536 to the turn in radians. */
static inline float Rad(int32_t a)
{
    return (float)a * 6.2831855f * 1.52587890625e-05f;
}

/* An angle in radians through the 16-bit angle, wrapped to one turn, and turned the other way. */
static inline float WrapTurn(float a)
{
    return (float)(rr_f2i(a * 65536.0f / 6.2831855f) & 0xffff) * 6.2831855f * 1.52587890625e-05f;
}

static inline float ReverseTurn(float a)
{
    return (float)(0xffff - rr_f2i(a * 65536.0f / 6.2831855f)) * 6.2831855f * 1.52587890625e-05f;
}

static inline Vec4 EventPos(const Event *ev)
{
    return v4_make(ev->pos.x, ev->pos.y, ev->pos.z, 0.0f);
}

static inline int32_t Param(const Event *ev, int32_t key, int32_t i)
{
    return *GetEventParam(ev, key, i);
}

static inline void *Work(const CEventBuffer *w)
{
    return *w->data;
}

/* Turns the current transform by the event's rotation, and scales it by its scale, if it has them. */
static void ApplyRotation(const Event *ev)
{
    if (ev->flags & EVENT_ROTATION) {
        Vec3 r;
        GetEventRotation(&r, ev);
        RotateZ(r.z);
        RotateY(r.y);
        RotateX(r.x);
    }
}

static void ApplyScale(const Event *ev)
{
    if (ev->flags & EVENT_SCALE) {
        Vec3 s;
        GetEventScale(&s, ev);
        Scale(s.x, s.y, s.z);
    }
}

/* How far round the course from the event's beginning the camera is. */
static int32_t DistanceIn(const Event *ev)
{
    int32_t len = g_courseLength;
    int32_t at = rr_f2i(g_eventView->coursePos) + len - ev->rzpBegin;

    while (at >= len)
        at -= len;
    return at;
}

/* The score of an object at a place: nearer objects, and objects whose own distance is greater, score
   higher; beyond its radius from the camera it is not drawn. */
static float ScoreDistance(const CourseObject *o, const Vec4 *p)
{
    float r2 = o->radius * o->radius;
    Vec4 d = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

    Vec3Sub(&d, p, &g_eventView->base.pos);
    float l2 = Vec3Dot(&d, &d);
    if (r2 < l2)
        return -1.0f;
    return (o->dist + 0.999f) - l2 / 2000.0f / 2000.0f / 1000.0f / 1000.0f;
}

static int InView(const CourseObject *o, const Vec4 *p)
{
    Vec4 c = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

    Vec3Add(&c, (const Vec4 *)o->boxes, p);
    return CView_InSphere(&g_eventView->base, &c, o->boxes->w) != 0;
}

/* The same for an object that must also be in view. */
static float ScoreInView(int32_t obj, const Vec4 *p)
{
    const CourseObject *o = &g_mapManager.events.objects[obj];

    return InView(o, p) ? ScoreDistance(o, p) : -1.0f;
}

static float ScoreEvent(const Event *ev)
{
    Vec4 p = EventPos(ev);
    return ScoreInView(ev->obj, &p);
}

static float ScoreEventByDistance(const Event *ev)
{
    Vec4 p = EventPos(ev);
    return ScoreDistance(&g_mapManager.events.objects[ev->obj], &p);
}

/* Draws a course object as part n of an event. */
static void DrawPart(GfxList *l, const void *owner, int32_t n, int32_t obj, const Matrix *m, GfxColor color)
{
    gfx_object(l, owner, Part(n));
    WriteModelListAtMatrix(obj, m, l, color);
    gfx_object(l, NULL, 0);
}

/* An event takes its work object on its first tick; the first to take it brings it up to date. */
static void TakeWork(CEventJobWorkBase *s)
{
    if (++s->ref == 1)
        s->vt->Update(s);
}

static void ReleaseWork(CEventBuffer *w)
{
    CEventJobWorkBase *s = Work(w);

    if (--s->ref < 0)
        puts("CEventJobWorkBase  Refrence Counter Overflow!!");
}

/* @from 0x0cfaf4
   Notes the camera and builds the matrix that faces it (its turn undone), and from that the one that
   faces it upright: the camera's direction laid flat, and the side and top axes crossed from it. */
void BeginEventFrame(RaceView *view, EventList *shade, int32_t mode)
{
    Vec4 up = v4_make(0.0f, 1.0f, 0.0f, 0.0f);
    Vec4 side = { 0 }, top = { 0 }, dir = { 0 };

    g_eventShade = shade;
    g_eventMode = mode;
    g_eventView = view;
    WriteRotationTranspose(&view->base.view, &g_eventViewTranspose);
    g_eventBillboardMatrix = g_eventViewTranspose;
    dir.x = -g_eventViewTranspose.m[2][0];
    dir.y = 0.0f;
    dir.z = -g_eventViewTranspose.m[2][2];
    Vec3Normalize(&dir, &dir);
    Vec3Cross(&side, &dir, &up);
    Vec3Normalize(&side, &side);
    Vec3Cross(&top, &side, &dir);
    Matrix *b = &g_eventBillboardMatrix;
    b->m[0][0] = side.x, b->m[0][1] = top.x, b->m[0][2] = dir.x, b->m[0][3] = 0.0f;
    b->m[1][0] = side.y, b->m[1][1] = top.y, b->m[1][2] = dir.y, b->m[1][3] = 0.0f;
    b->m[2][0] = side.z, b->m[2][1] = top.z, b->m[2][2] = dir.z, b->m[2][3] = 0.0f;
}

/* ---- no type of its own ---- */

/* @from 0x0d2ed4 */
float CEventHandler_Eval(CEventBuffer *w)
{
    (void)w;
    return -1.0f;
}

/* @from 0x0d2ee0 */
void CEventHandler_Run(CEventBuffer *w, GfxList *l)
{
    (void)w;
    (void)l;
}

/* @from 0x0d2ee8 */
void CEventHandler_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d54c0 */
int32_t CEventHandler_Flag(void)
{
    return 1;
}

/* ---- type 0: an object standing at its place ---- */

/* @from 0x0cfc6c */
float CEvent00_Eval(CEventBuffer *w)
{
    return ScoreEvent(w->ev);
}

/* @from 0x0cfe10
   The object at the event's place, turned and scaled as the event says. */
void CEvent00_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    Translate(ev->pos.x, ev->pos.y, ev->pos.z);
    ApplyRotation(ev);
    ApplyScale(ev);
    StoreTransform(&m);
    PopTransform();
    DrawPart(l, ev, 0, ev->obj, &m, WHITE);
}

/* @from 0x0cff30 */
void CEvent00_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5430 */
int32_t CEvent00_Flag(void)
{
    return 1;
}

/* ---- type 1: facing the camera ---- */

/* @from 0x0cff38 */
float CEvent01_Eval(CEventBuffer *w)
{
    return ScoreEvent(w->ev);
}

/* A camera-facing matrix at the event's place, scaled as the event says. */
static void FacingMatrix(Matrix *m, const Matrix *facing, const Event *ev)
{
    if (ev->flags & EVENT_SCALE) {
        SetIdentityTransform();
        MultiplyTransform(facing);
        ApplyScale(ev);
        StoreTransform(m);
    } else {
        *m = *facing;
    }
    m->tx = ev->pos.x;
    m->ty = ev->pos.y;
    m->tz = ev->pos.z;
}

/* @from 0x0d00dc */
void CEvent01_Run(CEventBuffer *w, GfxList *l)
{
    Matrix m;

    FacingMatrix(&m, &g_eventViewTranspose, w->ev);
    DrawPart(l, w->ev, 0, w->ev->obj, &m, WHITE);
}

/* @from 0x0d01c0 */
void CEvent01_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5438 */
int32_t CEvent01_Flag(void)
{
    return 1;
}

/* ---- type 20: facing the camera, fading in and out ---- */

/* @from 0x0d01c8 */
float CEvent20_Eval(CEventBuffer *w)
{
    return ScoreEvent(w->ev);
}

/* @from 0x0d036c
   Fades in, holds and fades out over a period that repeats (by the frame counter when the period is given
   negative, else by the event's own time); for the rest of the period it is not there. */
void CEvent20_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    int32_t period = Param(ev, EVENT_FRAMES, 0);
    int32_t hold = Param(ev, EVENT_PARAMS, 0);
    int32_t fade = Param(ev, EVENT_PARAMS, 1);
    int32_t t;
    float a = 1.0f;

    if (period < 0) {
        t = g_frameCounter;
        period = -period;
    } else {
        t = (int32_t)((uint32_t)w->count << 10) / 60;
    }
    t %= period;
    if (t < fade) {
        a = (float)t / (float)fade;
    } else {
        t -= fade;
        if (t >= hold) {
            t -= hold;
            if (t >= fade)
                return;
            a = (float)(fade - t) / (float)fade;
        }
    }
    Matrix m = g_eventViewTranspose;
    m.tx = ev->pos.x;
    m.ty = ev->pos.y;
    m.tz = ev->pos.z;
    DrawPart(l, ev, 0, ev->obj, &m, (uint32_t)rr_f2i(a * 255.0f) << 24 | 0xffffff);
}

/* @from 0x0d0524 */
void CEvent20_Release(CEventBuffer *w)
{
    (void)w;
}

/* ---- type 2: facing the camera, but upright ---- */

/* @from 0x0d052c */
float CEvent02_Eval(CEventBuffer *w)
{
    return ScoreEventByDistance(w->ev);
}

/* @from 0x0d0630 */
void CEvent02_Run(CEventBuffer *w, GfxList *l)
{
    Matrix m;

    FacingMatrix(&m, &g_eventBillboardMatrix, w->ev);
    DrawPart(l, w->ev, 0, w->ev->obj, &m, WHITE);
}

/* @from 0x0d0720 */
void CEvent02_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5440 */
int32_t CEvent02_Flag(void)
{
    return 1;
}

/* ---- type 3: nothing ---- */

/* @from 0x0d0728 */
float CEvent03_Eval(CEventBuffer *w)
{
    (void)w;
    return -1.0f;
}

/* @from 0x0d0734 */
void CEvent03_Run(CEventBuffer *w, GfxList *l)
{
    (void)w;
    (void)l;
}

/* @from 0x0d073c */
void CEvent03_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5448 */
int32_t CEvent03_Flag(void)
{
    return 1;
}

/* ---- type 4: facing the camera, turned about its place ---- */

/* @from 0x0d0744 */
float CEvent04_Eval(CEventBuffer *w)
{
    return ScoreEventByDistance(w->ev);
}

/* @from 0x0d0848 */
void CEvent04_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    SetTranslation(ev->pos.x, ev->pos.y, ev->pos.z);
    MultiplyTransform(&g_eventViewTranspose);
    StoreTransform(&m);
    PopTransform();
    DrawPart(l, ev, 0, ev->obj, &m, WHITE);
}

/* @from 0x0d0930 */
void CEvent04_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5450 */
int32_t CEvent04_Flag(void)
{
    return 1;
}

/* ---- type 5: nothing ---- */

/* @from 0x0d0938 */
float CEvent05_Eval(CEventBuffer *w)
{
    (void)w;
    return -1.0f;
}

/* @from 0x0d0944 */
void CEvent05_Run(CEventBuffer *w, GfxList *l)
{
    (void)w;
    (void)l;
}

/* @from 0x0d094c */
void CEvent05_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5458 */
int32_t CEvent05_Flag(void)
{
    return 1;
}

/* ---- type 6: moved by an animation ---- */

/* The event's place moved on by its work object's matrix. */
static Vec4 MovedPos(const Event *ev, const CMotWork *sh)
{
    Vec4 p = EventPos(ev);

    Vec3Add(&p, &p, (const Vec4 *)&sh->matrix.t);
    return p;
}

/* @from 0x0d0954
   Takes the moving model, which starts again on a new lap; its sound is heard from where it is, when the
   event has one. */
float CEvent06_Eval(CEventBuffer *w)
{
    const Event *ev = w->ev;
    CMotWork *sh = Work(w);

    if (w->count == 0) {
        TakeWork(&sh->base);
        if (g_eventView->lapsDone != sh->cam) {
            sh->cam = g_eventView->lapsDone;
            sh->animTime = 0.0f;
            gfx_object_cut(ev);
        }
    }
    Vec4 p = MovedPos(ev, sh);
    if (ev->flags & EVENT_PROG)
        StartCourseEmitter(g_courseEmitters, 1, p.x, p.y, p.z);
    return ScoreInView(ev->obj, &p);
}

/* @from 0x0d0b78 */
void CEvent06_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    const CMotWork *sh = Work(w);
    Matrix m;

    PushTransform();
    LoadTransform(&sh->matrix);
    Translate(ev->pos.x, ev->pos.y, ev->pos.z);
    StoreTransform(&m);
    PopTransform();
    if (g_mapManager.events.objects[ev->obj].flags & OBJ_FOURTH_LIGHT) {
        gfx_object(l, ev, Part(0));
        WriteModelListFromMatrixFloats(ev->obj, &m, l, WHITE);
        gfx_object(l, NULL, 0);
    } else {
        DrawPart(l, ev, 0, ev->obj, &m, WHITE);
    }
}

/* @from 0x0d0c3c */
void CEvent06_Release(CEventBuffer *w)
{
    ReleaseWork(w);
}

/* @from 0x0d5460 */
int32_t CEvent06_Flag(void)
{
    return 1;
}

/* ---- type 21: the helicopter and the aeroplane with a propeller ---- */

/* @from 0x0d0c80 */
float CEvent21_Eval(CEventBuffer *w)
{
    const Event *ev = w->ev;
    CHeliWork *sh = Work(w);

    if (w->count == 0)
        TakeWork(&sh->base.base);
    Vec4 p = MovedPos(ev, &sh->base);
    StartCourseEmitter(g_courseEmitters, ev->flags & EVENT_PROG ? 3 : 0, p.x, p.y, p.z);
    return ScoreInView(ev->obj, &p);
}

/* @from 0x0d0e94
   The body, then up to two turning parts: the main rotor over it (or the propeller at its nose), and the
   tail rotor. */
void CEvent21_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    const CHeliWork *sh = Work(w);
    int32_t rotors = (int32_t)((ev->flags & EVENT_MODELS) >> 14);
    Matrix m;

    PushTransform();
    LoadTransform(&sh->base.matrix);
    Translate(ev->pos.x, ev->pos.y, ev->pos.z);
    ApplyRotation(ev);
    StoreTransform(&m);
    DrawPart(l, ev, 0, ev->obj, &m, WHITE);
    PushTransform();
    if (rotors > 0) {
        if (!(ev->flags & EVENT_PROG)) {
            Translate(0.0f, 4400.0f, 100.0f);
            RotateX(1.5707964f);
        } else {
            Translate(0.0f, 0.0f, -8200.0f);
            RotateY(3.14159f);
        }
        RotateZ(Rad(sh->rotorAngle));
        StoreTransform(&m);
        DrawPart(l, ev, 1, Param(ev, EVENT_MODELS, 0), &m, WHITE);
    }
    PopTransform();
    if (rotors >= 2) {
        Translate(0.0f, 774.0f, -5477.0f);
        RotateY(1.5707964f);
        RotateZ(Rad(sh->rotorAngle));
        StoreTransform(&m);
        DrawPart(l, ev, 2, Param(ev, EVENT_MODELS, 1), &m, WHITE);
    }
    PopTransform();
}

/* @from 0x0d10c4 */
void CEvent21_Release(CEventBuffer *w)
{
    ReleaseWork(w);
}

/* @from 0x0d5490 */
int32_t CEvent21_Flag(void)
{
    return 1;
}

/* ---- type 16: turned by the cyclists' position ---- */

/* @from 0x0d1108 */
float CEvent16_Eval(CEventBuffer *w)
{
    if (w->count == 0)
        TakeWork(Work(w));
    return ScoreEventByDistance(w->ev);
}

/* @from 0x0d1258 */
void CEvent16_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    const CCycleWork *sh = Work(w);
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    SetTranslation(ev->pos.x, ev->pos.y, ev->pos.z);
    ApplyRotation(ev);
    Angle a = { Rad(sh->position) };
    WrapAngle(&a);
    RotateZ(a.a);
    StoreTransform(&m);
    PopTransform();
    DrawPart(l, ev, 0, ev->obj, &m, WHITE);
}

/* @from 0x0d135c */
void CEvent16_Release(CEventBuffer *w)
{
    ReleaseWork(w);
}

/* @from 0x0d5470 */
int32_t CEvent16_Flag(void)
{
    return 1;
}

/* ---- type 12: nothing ---- */

/* @from 0x0d13a0 */
float CEvent12_Eval(CEventBuffer *w)
{
    (void)w;
    return 0.0f;
}

/* @from 0x0d13ac */
void CEvent12_Run(CEventBuffer *w, GfxList *l)
{
    (void)w;
    (void)l;
}

/* @from 0x0d13b4 */
void CEvent12_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5468 */
int32_t CEvent12_Flag(void)
{
    return 1;
}

/* ---- type 24: a cycle of models ---- */

/* @from 0x0d13bc
   On its first tick picks where in the cycle it begins: by chance when its period is negative, else now. */
float CEvent24_Eval(CEventBuffer *w)
{
    if (w->count == 0) {
        if (Param(w->ev, EVENT_FRAMES, 0) < 0)
            w->typeState = MapManager_Rand(&g_mapManager);
        else
            w->typeState = g_mapManager.frameCount;
    }
    return ScoreEvent(w->ev);
}

/* Time since the event began its cycle, 1024 units to the tick. */
static inline int32_t CycleTime(const CEventBuffer *w)
{
    return (int32_t)((uint32_t)(g_frameCounter - w->typeState) << 10);
}

/* @from 0x0d15c8
   The model whose turn it is, its texture shifted by a fraction from two more parameters. */
void CEvent24_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    int32_t period = Param(ev, EVENT_FRAMES, 0);
    int32_t count = Param(ev, EVENT_NUM, 0);
    int32_t num = Param(ev, EVENT_PARAMS, 1);
    int32_t den = Param(ev, EVENT_PARAMS, 2);
    int32_t k = CycleTime(w) / (period * 60) % count;
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    SetTranslation(ev->pos.x, ev->pos.y, ev->pos.z);
    StoreTransform(&m);
    PopTransform();
    gfx_object(l, ev, Part(0));
    WriteModelListAtScreenPoint(ev->obj + k, &m, l, WHITE, (float)num / (float)den, 0.0f);
    gfx_object(l, NULL, 0);
}

/* @from 0x0d1730 */
void CEvent24_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d54a0 */
int32_t CEvent24_Flag(void)
{
    return 1;
}

/* ---- type 23: a cycle of models blended one into the next ---- */

/* @from 0x0d1738
   On its first tick picks where in the cycle it begins: at some past frame when its period is negative,
   else now. */
float CEvent23_Eval(CEventBuffer *w)
{
    if (w->count == 0) {
        if (Param(w->ev, EVENT_FRAMES, 0) < 0) {
            int32_t f = g_mapManager.frameCount;
            w->typeState = f == 0 ? 0 : MapManager_Rand(&g_mapManager) % f;
        } else {
            w->typeState = g_mapManager.frameCount;
        }
    }
    return ScoreEvent(w->ev);
}

/* @from 0x0d1964
   The model whose turn it is, fading in over the event's fade time, and the others fading out over the
   fade time after their turn. */
void CEvent23_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    int32_t periods = (int32_t)((ev->flags & EVENT_FRAMES) >> 11);
    float fade = 0.0f;
    Matrix m;

    if (periods > 1) {
        fade = (float)Param(ev, EVENT_FRAMES, 1) * 60.0f;
        if (fade < 0.0f)
            fade = -fade;
    }
    int32_t period = Param(ev, EVENT_FRAMES, 0) * 60;
    int32_t count = Param(ev, EVENT_NUM, 0);
    if (period < 0)
        period = -period;
    int32_t t = CycleTime(w);
    int32_t cur = t / period % count;
    PushTransform();
    SetIdentityTransform();
    SetTranslation(ev->pos.x, ev->pos.y, ev->pos.z);
    ApplyRotation(ev);
    StoreTransform(&m);
    PopTransform();
    for (int32_t i = 0; i < count; i++) {
        float f;
        if (i == cur) {
            float in = (float)(t % period);
            if (!(in < fade)) {
                DrawPart(l, ev, i, ev->obj + i, &m, WHITE);
                continue;
            }
            f = in / fade;
        } else {
            float out = (float)((t - (i + 1) * period) % (count * period));
            if (!(0.0f <= out && out < fade))
                continue;
            f = 1.0f - out / fade;
        }
        f = rr_clampf(f, 0.0f, 1.0f);
        DrawPart(l, ev, i, ev->obj + i, &m, (uint32_t)rr_f2i(f * 254.0f) << 24 | 0xffffff);
    }
}

/* @from 0x0d1c98 */
void CEvent23_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5498 */
int32_t CEvent23_Flag(void)
{
    return 1;
}

/* ---- type 18: camera flashes in the crowd ---- */

/* @from 0x0d1ca0 */
float CEvent18_Eval(CEventBuffer *w)
{
    if (w->count == 0)
        TakeWork(Work(w));
    return ScoreEventByDistance(w->ev);
}

/* @from 0x0d1df0
   The first two flashes, each when its time has run out: at its place about the event, in the event's
   rotation, facing the camera. */
void CEvent18_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    const CFlashWork *sh = Work(w);

    for (int i = 0; i < 2 && i < sh->flashCount; i++) {
        const Flash *f = &sh->flashes[i];
        Vec3 r;
        Matrix m;

        if (sh->periods[i] > 0)
            continue;
        PushTransform();
        SetIdentityTransform();
        Translate(ev->pos.x, ev->pos.y, ev->pos.z);
        if (ev->flags & EVENT_ROTATION) {
            GetEventRotation(&r, ev);
            RotateZ(WrapTurn(r.z));
            RotateY(WrapTurn(r.y));
            RotateX(WrapTurn(r.x));
        }
        Translate(f->x, f->y, f->time);
        if (ev->flags & EVENT_ROTATION) {
            RotateX(ReverseTurn(r.x));
            RotateY(ReverseTurn(r.y));
            RotateZ(ReverseTurn(r.z));
        }
        ApplyScale(ev);
        MultiplyTransform(&g_eventViewTranspose);
        StoreTransform(&m);
        PopTransform();
        DrawPart(l, f, 0, ev->obj, &m, WHITE);
    }
}

/* @from 0x0d20a8 */
void CEvent18_Release(CEventBuffer *w)
{
    ReleaseWork(w);
}

/* @from 0x0d5480 */
int32_t CEvent18_Flag(void)
{
    return 1;
}

/* ---- type 32: the fireworks ---- */

/* @from 0x0d20ec */
float CEvent32_Eval(CEventBuffer *w)
{
    (void)w;
    return 2000.0f;
}

/* @from 0x0d20f8 */
void CEvent32_Run(CEventBuffer *w, GfxList *l)
{
    const Vec3 *p = &w->ev->pos;

    StartCourseEmitter(g_courseEmitters, 2, p->x, p->y, p->z);
    g_effectMgr.cfg.frozen = g_mapManager.paused;
    FireworksDraw(&g_effectMgr, l, &g_eventView->base, p->x, p->y, p->z);
}

/* @from 0x0d2184 */
void CEvent32_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d54a8 */
int32_t CEvent32_Flag(void)
{
    return 1;
}

/* ---- type 33: blown leaves ---- */

/* @from 0x0d218c */
float CEvent33_Eval(CEventBuffer *w)
{
    CLeafWork *sh = Work(w);

    if (w->count == 0)
        StartLeafLoop(&sh->loop);
    StepLeafLoop(&sh->loop);
    return 0.0f;
}

/* @from 0x0d21d8 */
void CEvent33_Run(CEventBuffer *w, GfxList *l)
{
    (void)w;
    (void)l;
}

/* @from 0x0d21e0 */
void CEvent33_Release(CEventBuffer *w)
{
    LeafLoopStop(&((CLeafWork *)Work(w))->loop);
}

/* @from 0x0d54b0 */
int32_t CEvent33_Flag(void)
{
    return 1;
}

/* ---- type 17: the pigeons ---- */

/* Back to rest at a random place within its range, with a random time until it takes off. */
void HatoBird_Scatter(HatoBird *self)
{
    self->state = 0;
    self->speed = self->rate * -1.7881393432617188e-06f * (float)MapManager_Rand(&g_mapManager);
    float r = self->range * 3.0517578125e-05f * (float)MapManager_Rand(&g_mapManager);
    float a = (float)(MapManager_Rand(&g_mapManager) * 2) * 6.2831855f * 1.52587890625e-05f * 0.63661975f;
    self->x = r * rr_vcos(a);
    self->z = r * rr_vsin(a);
    self->anim.time = 0.0f;
    gfx_object_cut(self);
}

/* @from 0x0d2204
   Takes the flock, which is put back to rest on a new lap; once the camera is far enough past the event's
   beginning, a resting flock takes off. */
float CEvent17_Eval(CEventBuffer *w)
{
    CHatoWork *sh = Work(w);

    if (w->count == 0) {
        TakeWork(&sh->base);
        if (g_eventView->lapsDone != sh->cam) {
            sh->cam = g_eventView->lapsDone;
            for (int i = 0; i < sh->count; i++)
                HatoBird_Scatter(&sh->birds[i]);
        }
    }
    if (sh->count > 0 && sh->birds[0].state == 0 &&
        DistanceIn(w->ev) >= Param(w->ev, EVENT_RZP_STEPS, 0)) {
        for (int i = 0; i < sh->count; i++)
            sh->birds[i].state = 1;
    }
    return 0.0f;
}

/* @from 0x0d247c
   Every pigeon at its place about the event with its own matrix, facing the camera or turned by the
   event's rotation on both sides. A flying one beats its wings; when the event gives two more parameters
   it glides (the last model) for part of the time. */
void CEvent17_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    const CHatoWork *sh = Work(w);
    int32_t frames = Param(ev, EVENT_NUM, 0);
    int32_t period = Param(ev, EVENT_PARAMS, 0);
    int32_t beat = -1, glide = -1;
    int face = !(ev->flags & EVENT_PROG);

    if (((ev->flags & EVENT_PARAMS) >> 21) >= 6) {
        beat = Param(ev, EVENT_PARAMS, 4);
        glide = Param(ev, EVENT_PARAMS, 5);
    }
    PushTransform();
    for (int i = 0; i < sh->count; i++) {
        const HatoBird *b = &sh->birds[i];
        int32_t frame = 0;
        Matrix m;

        SetIdentityTransform();
        Translate(ev->pos.x + b->x, ev->pos.y, ev->pos.z + b->z);
        if (!face)
            ApplyRotation(ev);
        MultiplyTransform(&b->m);
        if (face)
            MultiplyTransform(&g_eventViewTranspose);
        else
            ApplyRotation(ev);
        StoreTransform(&m);
        if (b->state == 2) {
            float t = b->speed * 1024.0f;
            frame = rr_f2i(t / ((float)period * 60.0f)) % (frames - 1) + 1;
            if (beat >= 0 && glide > 0 && rr_f2i(t / 60.0f) % (beat + glide) > beat)
                frame = frames - 1;
        }
        DrawPart(l, b, 0, ev->obj + frame, &m, WHITE);
    }
    PopTransform();
}

/* @from 0x0d274c */
void CEvent17_Release(CEventBuffer *w)
{
    ReleaseWork(w);
}

/* @from 0x0d5478 */
int32_t CEvent17_Flag(void)
{
    return 1;
}

/* ---- type 19: fades with the distance, by keys ---- */

/* @from 0x0d2790
   How opaque it is comes from the event's keys (a distance and a value each) at the camera's distance from
   the event's beginning, falling to 0 at its end. Without keys it is not drawn. */
float CEvent19_Eval(CEventBuffer *w)
{
    const Event *ev = w->ev;
    const CourseObject *o = &g_mapManager.events.objects[ev->obj];
    Vec4 p = EventPos(ev);

    if (!InView(o, &p))
        return -1.0f;
    w->typeState = 100;
    int32_t n = (int32_t)((ev->flags & EVENT_PARAMS) >> 21);
    if (n == 0)
        return -1.0f;
    int32_t len = g_courseLength;
    int32_t d = (rr_f2i(g_eventView->coursePos) + len - ev->rzpBegin) % len;
    int32_t fromDist = 0, fromValue = 0;
    int32_t toDist = 0, toValue = 100;
    int32_t i;
    for (i = 0; i < n; i++) {
        fromValue = toValue;
        fromDist = toDist;
        toDist = Param(ev, EVENT_RZP_STEPS, i);
        toValue = Param(ev, EVENT_PARAMS, i);
        if (d < toDist)
            break;
    }
    if (i == n) {
        fromDist = toDist;
        toDist = ev->rzpEnd;
        fromValue = toValue;
        toValue = 0;
    }
    int32_t span = toDist - fromDist;
    if (span == 0)
        w->typeState = toValue;
    else
        w->typeState = ((toDist - d) * fromValue + (d - fromDist) * toValue) / span;
    return ScoreDistance(o, &p);
}

/* @from 0x0d2a54 */
void CEvent19_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    Translate(ev->pos.x, ev->pos.y, ev->pos.z);
    ApplyRotation(ev);
    if (!(ev->flags & EVENT_PROG))
        MultiplyTransform(&g_eventViewTranspose);
    ApplyScale(ev);
    StoreTransform(&m);
    PopTransform();
    DrawPart(l, ev, 0, ev->obj, &m, (uint32_t)w->typeState << 24 | 0xffffff);
}

/* @from 0x0d2b74 */
void CEvent19_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d5488 */
int32_t CEvent19_Flag(void)
{
    return 1;
}

/* ---- type 34: the cows ---- */

/* @from 0x0d2b7c
   The cows set off once the camera is far enough past the event's beginning. */
float CEvent34_Eval(CEventBuffer *w)
{
    CUshiWork *sh = Work(w);

    if (DistanceIn(w->ev) >= Param(w->ev, EVENT_RZP_STEPS, 0) && sh->state == 0) {
        sh->state = 1;
        sh->time = 0;
        sh->clearedAtReset = 0;
    }
    return ScoreEvent(w->ev);
}

/* @from 0x0d2da0
   The model the animation has come to. */
void CEvent34_Run(CEventBuffer *w, GfxList *l)
{
    const Event *ev = w->ev;
    const CUshiWork *sh = Work(w);
    Matrix m;

    PushTransform();
    SetIdentityTransform();
    Translate(ev->pos.x, ev->pos.y, ev->pos.z);
    ApplyRotation(ev);
    ApplyScale(ev);
    StoreTransform(&m);
    PopTransform();
    DrawPart(l, ev, 0, ev->obj + sh->time / (sh->period * 60) % sh->count, &m, WHITE);
}

/* @from 0x0d2ecc */
void CEvent34_Release(CEventBuffer *w)
{
    (void)w;
}

/* @from 0x0d54b8 */
int32_t CEvent34_Flag(void)
{
    return 1;
}

/* ---- the work objects ---- */

/* @from 0x0d3ea8 */
void CEventJobWorkBase_Reset(CEventJobWorkBase *self)
{
    (void)self;
}

/* The current transform's rotation from a pose key's angles. */
static void RotateByKey(const PoseKey *k)
{
    RotateZ(Rad((int16_t)k->rot[2]));
    RotateY(Rad((int16_t)k->rot[1]));
    RotateX(Rad((int16_t)k->rot[0]));
}

/* Steps the animation's time by its speed; at the end it starts again when it loops, else it holds.
   1 when it has started again. */
static int StepMotion(CMotWork *self)
{
    int again = 0;

    self->animTime = self->animTime + self->animSpeed;
    float last = (float)(self->anim.hdr->frames - 1);
    if (last <= self->animTime / 60.0f) {
        float end = last * 60.0f;
        if (self->loop) {
            self->animTime = self->animTime - end;
            again = 1;
        } else {
            self->animTime = end;
        }
    }
    self->anim.time = self->animTime / 60.0f;
    return again;
}

/* An animation that starts again far from where it ended jumps there; one that closes its round does
   not. */
static void CutIfFar(const Event *ev, const Matrix *was, const Matrix *now)
{
    float x = now->tx - was->tx, y = now->ty - was->ty, z = now->tz - was->tz;

    if (x * x + y * y + z * z > 5000.0f * 5000.0f)
        gfx_object_cut(ev);
}

/* @from 0x0d3e98 */
void CMotWork_Setup(CMotWork *self, Event *e)
{
    self->base.ev = e;
}

/* @from 0x0d3ea0 */
void CMotWork_Stop(CMotWork *self)
{
    (void)self;
}

/* @from 0x0d3eb0
   Finds the event's animation in the Motion file, and its start, speed and whether it loops in the event's
   parameters. */
void CMotWork_Init(CMotWork *self)
{
    const Event *ev = self->base.ev;
    int32_t id = Param(ev, EVENT_MOTIONS, 0);
    int32_t n = (int32_t)((ev->flags & EVENT_FRAMES) >> 11);

    memset(&self->anim, 0, sizeof self->anim);
    SetupParamBlock(&self->anim, CExcelData_At(&g_mapManager.mapClass, id));
    self->animTime = n >= 2 ? (float)Param(ev, EVENT_FRAMES, 1) * 60.0f : 0.0f;
    self->animSpeed = n < 3 ? 60.0f : (float)Param(ev, EVENT_FRAMES, 2) * 0.6f;
    self->loop = Param(ev, EVENT_FRAMES, 0) == 0;
    self->cam = -1;
}

/* @from 0x0d3fe8 */
void CMotWork_Reset(CMotWork *self)
{
    self->animTime = 0.0f;
    gfx_object_cut(self->base.ev);
}

/* @from 0x0d5124
   While an event uses it and the race runs: steps the animation and builds the matrix from its two pose
   keys (the first moves and scales, the second turns). */
void CMotWork_Update(CMotWork *self)
{
    PoseKey k0, k1;

    if (g_mapManager.paused || self->base.ref == 0)
        return;
    Matrix was = self->matrix;
    int again = StepMotion(self);
    BuildKeyAtTime(&k0, &self->anim, NULL, 0);
    BuildKeyAtTime(&k1, &self->anim, NULL, 1);
    PushTransform();
    SetIdentityTransform();
    Translate(k0.pos.x, k0.pos.y, k0.pos.z);
    RotateByKey(&k1);
    Scale(k0.scale.x, k0.scale.y, k0.scale.z);
    StoreTransform(&self->matrix);
    PopTransform();
    if (again)
        CutIfFar(self->base.ev, &was, &self->matrix);
}

/* @from 0x0d3ff0
   The same with the rotors turning (also while the race is held), a slow bob up and down and a sway. */
void CHeliWork_Update(CHeliWork *self)
{
    CMotWork *b = &self->base;
    PoseKey k0, k1;

    if (b->base.ref == 0)
        return;
    self->rotorAngle = (self->rotorAngle - 7827) & 0xffff;
    self->spareAngle = (self->spareAngle - 4187) & 0xffff;
    self->swayAngle = (self->swayAngle + 236) & 0xffff;
    self->bobAngle = (self->bobAngle + 509) & 0xffff;
    if (g_mapManager.paused)
        return;
    Matrix was = b->matrix;
    int again = StepMotion(b);
    BuildKeyAtTime(&k0, &b->anim, NULL, 0);
    BuildKeyAtTime(&k1, &b->anim, NULL, 1);
    PushTransform();
    SetIdentityTransform();
    Translate(k0.pos.x, k0.pos.y + rr_vsin(Rad(self->bobAngle) * 0.63661975f) * 150.0f, k0.pos.z);
    RotateZ(Rad((int16_t)k1.rot[2]));
    RotateY(Rad((int16_t)k1.rot[1]));
    RotateY(rr_vsin(Rad(self->swayAngle) * 0.63661975f) * 0.031459f);
    RotateX(Rad((int16_t)k1.rot[0]));
    Scale(k0.scale.x, k0.scale.y, k0.scale.z);
    StoreTransform(&b->matrix);
    PopTransform();
    if (again)
        CutIfFar(b->base.ev, &was, &b->matrix);
}

/* @from 0x0d4224
   Reads each cyclist's interval, and picks which one is due and when. */
void CCycleWork_Setup(CCycleWork *self, Event *e)
{
    self->base.ev = e;
    self->count = (int32_t)((e->flags & EVENT_FRAMES) >> 11);
    self->intervals = calloc((size_t)self->count + 1, sizeof *self->intervals);
    self->carried = calloc((size_t)self->count + 1, sizeof *self->carried);
    for (int i = 0; i < self->count; i++) {
        self->intervals[i] = Param(e, EVENT_FRAMES, i);
        self->carried[i] = i > 0 && self->intervals[i] == 0 ? self->carried[i - 1] : 0;
    }
    if (self->intervals[0] > 0) {
        self->cur = 0x1e3779af % self->count;
        self->time = 0x23a81499 % self->intervals[self->cur];
    } else {
        self->time = 0;
        self->cur = 0;
    }
}

/* @from 0x0d4380 */
void CCycleWork_Stop(CCycleWork *self)
{
    free(self->intervals);
    free(self->carried);
    self->intervals = NULL;
    self->carried = NULL;
}

/* @from 0x0d43d8
   Moves the time on, from one cyclist's interval to the next one's, and works out how far through the
   whole round it is, 65535 to the round. */
void CCycleWork_Update(CCycleWork *self)
{
    if (self->base.ref == 0 || g_mapManager.paused)
        return;
    self->time += 1024;
    while (self->time >= self->intervals[self->cur] * 60) {
        self->time -= self->intervals[self->cur] * 60;
        self->cur = (self->cur + 1) % self->count;
    }
    self->position = rr_f2i((float)(self->cur * 65535) +
                            (float)self->time * 65535.0f / (float)(self->intervals[self->cur] * 60)) /
                     self->count;
}

/* A flash's next time and place, by chance within what the event gives. */
static void PlaceFlash(CFlashWork *self, int i)
{
    const Event *ev = self->base.ev;
    int32_t period = Param(ev, EVENT_PARAMS, 1);
    int32_t w = Param(ev, EVENT_PARAMS, 2);
    int32_t h = Param(ev, EVENT_PARAMS, 3);

    self->periods[i] = period * MapManager_Rand(&g_mapManager) / 32768;
    self->flashes[i].time = 0.0f;
    self->flashes[i].x = (float)(w * (MapManager_Rand(&g_mapManager) - 16384) / 32768);
    self->flashes[i].y = (float)(h * MapManager_Rand(&g_mapManager) / 32768);
}

/* @from 0x0d4510 */
void CFlashWork_Setup(CFlashWork *self, Event *e)
{
    self->base.ev = e;
    self->flashCount = Param(e, EVENT_PARAMS, 0);
    self->periods = calloc((size_t)self->flashCount + 1, sizeof *self->periods);
    self->flashes = calloc((size_t)self->flashCount + 1, sizeof *self->flashes);
    for (int i = 0; i < self->flashCount; i++)
        PlaceFlash(self, i);
}

/* @from 0x0d46e0 */
void CFlashWork_Stop(CFlashWork *self)
{
    free(self->periods);
    free(self->flashes);
    self->periods = NULL;
    self->flashes = NULL;
}

/* @from 0x0d4738
   Counts each flash's time down; one that has run out fires again elsewhere after a new time. */
void CFlashWork_Update(CFlashWork *self)
{
    if (self->base.ref == 0 || g_mapManager.paused)
        return;
    for (int i = 0; i < self->flashCount; i++) {
        if (--self->periods[i] < -1) {
            PlaceFlash(self, i);
            self->flashes[i].level = 1.0f;
            gfx_object_cut(&self->flashes[i]);
        }
    }
}

/* @from 0x0d492c
   The fireworks take their texture from the event's object. */
void CHanabiWork_Setup(CHanabiWork *self, Event *e)
{
    if (self->active == 0) {
        self->active = 1;
        FireworksSetup(&g_effectMgr, g_mapManager.events.objects[e->obj].model);
    }
}

/* @from 0x0d4980 */
void CHanabiWork_Stop(CHanabiWork *self)
{
    if (self->active == 1) {
        self->active = 0;
        FreeCurveTables(&g_effectMgr, self);
    }
}

/* @from 0x0d49bc */
void CHanabiWork_Update(CHanabiWork *self)
{
    (void)self;
}

/* @from 0x0d49c4
   The leaves' place, the way they blow, their number and colour. */
void CLeafWork_Setup(CLeafWork *self, Event *e)
{
    self->base.ev = e;
    if (self->active == 0) {
        self->active = 1;
        StartLeaves(&self->loop);
    }
    self->loop.pos = e->pos;
    GetEventRotation(&self->loop.rot, e);
    self->loop.count = (uint8_t)Param(e, EVENT_NUM, 0);
    for (int i = 0; i < 3; i++)
        self->loop.colour[i] = (uint8_t)Param(e, EVENT_PARAMS, i);
}

/* @from 0x0d4ac4 */
void CLeafWork_Stop(CLeafWork *self)
{
    if (self->active == 1) {
        self->active = 0;
        StopLeaves(&self->loop);
    }
}

/* @from 0x0d4af4 */
void CLeafWork_Update(CLeafWork *self)
{
    (void)self;
}

/* @from 0x0d5294
   Counts the time until a bird that takes off is in the air, then runs its animation to the last frame,
   and builds its matrix from the two pose keys. */
void HatoBird_Update(HatoBird *self)
{
    PoseKey k0, k1;

    switch (self->state) {
    case 1:
        self->speed = self->speed + 1.0f;
        if (self->speed >= 0.0f)
            self->state = 2;
        break;
    case 2:
        self->speed = self->speed + 1.0f;
        self->anim.time = self->speed;
        if ((float)self->anim.hdr->frames <= self->speed) {
            self->state = 3;
            self->anim.time = (float)(self->anim.hdr->frames - 1);
        }
        break;
    default:
        break;
    }
    BuildKeyAtTime(&k0, &self->anim, NULL, 0);
    BuildKeyAtTime(&k1, &self->anim, NULL, 1);
    PushTransform();
    SetIdentityTransform();
    Translate(k0.pos.x, k0.pos.y, k0.pos.z);
    RotateByKey(&k1);
    Scale(k0.scale.x, k0.scale.y, k0.scale.z);
    StoreTransform(&self->m);
    PopTransform();
}

/* @from 0x0d4afc
   Builds the flock, every bird with an animation of its own and at rest at a place of its own. */
void CHatoWork_Setup(CHatoWork *self, Event *e)
{
    float rate = (float)Param(e, EVENT_PARAMS, 2);
    float range = (float)Param(e, EVENT_PARAMS, 3);

    self->base.ev = e;
    self->count = Param(e, EVENT_PARAMS, 1);
    self->birds = calloc((size_t)self->count + 1, sizeof *self->birds);
    for (int i = 0; i < self->count; i++) {
        HatoBird *b = &self->birds[i];
        SetupParamBlock(&b->anim, CExcelData_At(&g_mapManager.mapClass, Param(e, EVENT_MOTIONS, 0)));
        b->rate = rate;
        b->range = range;
        HatoBird_Scatter(b);
    }
    self->cam = -1;
}

/* @from 0x0d4d64 */
void CHatoWork_Stop(CHatoWork *self)
{
    free(self->birds);
    self->birds = NULL;
}

/* @from 0x0d4d94 */
void CHatoWork_Update(CHatoWork *self)
{
    if (self->base.ref == 0 || g_mapManager.paused)
        return;
    for (int i = 0; i < self->count; i++)
        HatoBird_Update(&self->birds[i]);
}

/* @from 0x0d4e04 */
void CUshiWork_Setup(CUshiWork *self, Event *e)
{
    self->base.ev = e;
    self->period = e->flags & EVENT_WIDTH ? Param(e, EVENT_RZP_STEPS, 0) : 32;
    self->count = Param(e, EVENT_NUM, 0);
    self->cam = -9999;
    self->clearedAtReset = 0;
    self->time = 0;
    self->state = 0;
    self->length = self->count * self->period * 60;
}

/* @from 0x0d4eb0 */
void CUshiWork_Stop(CUshiWork *self)
{
    (void)self;
}

/* @from 0x0d4eb8
   Runs the animation forwards to its end or back to 80% of it, then holds it until the next lap, which
   puts it back to rest. */
void CUshiWork_Update(CUshiWork *self)
{
    switch (self->state) {
    case 1:
        self->time += 1024;
        if (self->time >= self->length) {
            self->state = 3;
            self->time = self->length - 1;
            self->frame = self->length - 1;
        }
        break;
    case 2:
        self->time -= 1024;
        if (self->time < self->length * 8 / 10) {
            self->state = 3;
            self->frame = self->time;
        }
        break;
    case 3:
        if (self->cam == -9999)
            self->cam = g_eventView->lapsDone;
        if (self->cam != g_eventView->lapsDone)
            self->state = 0;
        self->cam = g_eventView->lapsDone;
        break;
    default:
        break;
    }
}

/* @from 0x0d4f9c */
void CUshiWork_Reset(CUshiWork *self)
{
    self->cam = -9999;
    self->time = 0;
    self->clearedAtReset = 0;
    self->state = 0;
}

typedef void (*WorkFn)(CEventJobWorkBase *self);
typedef void (*WorkSetupFn)(CEventJobWorkBase *self, Event *e);
#define WORK_VTBL(T, SETUP, STOP, RESET) \
    const CEventJobWorkBaseVtbl T##_vtbl = { (WorkFn)T##_Update, (WorkSetupFn)SETUP, (WorkFn)STOP, (WorkFn)RESET }
WORK_VTBL(CMotWork, CMotWork_Setup, CMotWork_Stop, CMotWork_Reset);
WORK_VTBL(CHeliWork, CMotWork_Setup, CMotWork_Stop, CMotWork_Reset);
WORK_VTBL(CCycleWork, CCycleWork_Setup, CCycleWork_Stop, CEventJobWorkBase_Reset);
WORK_VTBL(CFlashWork, CFlashWork_Setup, CFlashWork_Stop, CEventJobWorkBase_Reset);
WORK_VTBL(CHanabiWork, CHanabiWork_Setup, CHanabiWork_Stop, CEventJobWorkBase_Reset);
WORK_VTBL(CLeafWork, CLeafWork_Setup, CLeafWork_Stop, CEventJobWorkBase_Reset);
WORK_VTBL(CHatoWork, CHatoWork_Setup, CHatoWork_Stop, CEventJobWorkBase_Reset);
WORK_VTBL(CUshiWork, CUshiWork_Setup, CUshiWork_Stop, CUshiWork_Reset);

/* @from 0x0d4fb4
   The work objects of one type of event: one per event, set up from it and hung on it. Those moved by an
   animation (init) then find it. */
static void *BuildWorks(EventBlock *b, int type, size_t size, const CEventJobWorkBaseVtbl *vt, WorkFn init,
                        int32_t *count)
{
    *count = 0;
    for (int i = 0; i < b->count; i++) {
        if (b->events[i]->type == type)
            ++*count;
    }
    if (*count == 0)
        return NULL;
    uint8_t *arr = calloc((size_t)*count, size);
    uint8_t *at = arr;
    for (int i = 0; i < b->count; i++) {
        Event *e = b->events[i];
        if (e->type != type)
            continue;
        CEventJobWorkBase *w = (CEventJobWorkBase *)at;
        w->vt = vt;
        vt->Setup(w, e);
        if (init)
            init(w);
        b->work[i] = w;
        at += size;
    }
    return arr;
}

#define BUILD(LIST, TYPE, T, INIT) \
    LIST.arr = BuildWorks(b, TYPE, sizeof *LIST.arr, &T##_vtbl, (WorkFn)INIT, &LIST.count)
#define EACH_WORK(LIST, FN) \
    for (int i = 0; i < LIST.count; i++) { \
        CEventJobWorkBase *w = (CEventJobWorkBase *)&LIST.arr[i]; \
        w->vt->FN(w); \
    }
#define STOP_WORKS(LIST) \
    do { \
        EACH_WORK(LIST, Stop) \
        free(LIST.arr); \
        LIST.arr = NULL; \
        LIST.count = 0; \
    } while (0)

/* @from 0x0d2ef0
   Builds the work objects of every type that has them. */
void CreateEventWorks(EventBlock *b)
{
    BUILD(g_motWorks, 6, CMotWork, CMotWork_Init);
    BUILD(g_heliWorks, 21, CHeliWork, CMotWork_Init);
    BUILD(g_cycleWorks, 16, CCycleWork, NULL);
    BUILD(g_flashWorks, 18, CFlashWork, NULL);
    BUILD(g_hanabiWorks, 32, CHanabiWork, NULL);
    BUILD(g_leafWorks, 33, CLeafWork, NULL);
    BUILD(g_hatoWorks, 17, CHatoWork, NULL);
    BUILD(g_ushiWorks, 34, CUshiWork, NULL);
}

/* @from 0x0d37bc */
void StopEventWorks(void)
{
    STOP_WORKS(g_motWorks);
    STOP_WORKS(g_heliWorks);
    STOP_WORKS(g_cycleWorks);
    STOP_WORKS(g_flashWorks);
    STOP_WORKS(g_hanabiWorks);
    STOP_WORKS(g_leafWorks);
    STOP_WORKS(g_hatoWorks);
    STOP_WORKS(g_ushiWorks);
}

/* @from 0x0d3b2c */
void UpdateEventWorks(int32_t a, RaceView *view, CourseAreas *areas)
{
    (void)a;
    (void)view;
    (void)areas;
    EACH_WORK(g_motWorks, Update)
    EACH_WORK(g_heliWorks, Update)
    EACH_WORK(g_cycleWorks, Update)
    EACH_WORK(g_flashWorks, Update)
    EACH_WORK(g_hanabiWorks, Update)
    EACH_WORK(g_leafWorks, Update)
    EACH_WORK(g_hatoWorks, Update)
    EACH_WORK(g_ushiWorks, Update)
}

/* @from 0x0d3d94
   Puts the animations of the moving models, the helicopter and the cows back to their beginning. */
void ResetEventWorkCameraCuts(void)
{
    EACH_WORK(g_motWorks, Reset)
    EACH_WORK(g_heliWorks, Reset)
    EACH_WORK(g_ushiWorks, Reset)
}

/* ---- the tables ---- */
#define BASE(f) CEventHandler_##f
#define HANDLERS(f) \
    CEvent00_##f, CEvent01_##f, CEvent02_##f, CEvent03_##f, CEvent04_##f, CEvent05_##f, CEvent06_##f, BASE(f), \
    BASE(f), BASE(f), BASE(f), BASE(f), CEvent12_##f, BASE(f), BASE(f), BASE(f), \
    CEvent16_##f, CEvent17_##f, CEvent18_##f, CEvent19_##f, CEvent20_##f, CEvent21_##f, BASE(f), CEvent23_##f, \
    CEvent24_##f, BASE(f), BASE(f), BASE(f), BASE(f), BASE(f), BASE(f), BASE(f), \
    CEvent32_##f, CEvent33_##f, CEvent34_##f, BASE(f)
#define CEvent20_Flag CEventHandler_Flag    /* type 20 answers through the common one */

const EventEvalFn g_eventEvalHandlers[EVENT_TYPE_COUNT] = { HANDLERS(Eval) };
const EventRunFn g_eventRunHandlers[EVENT_TYPE_COUNT] = { HANDLERS(Run) };
const EventReleaseFn g_eventReleaseHandlers[EVENT_TYPE_COUNT] = { HANDLERS(Release) };
const EventFlagFn g_eventFlagHandlers[EVENT_TYPE_COUNT] = { HANDLERS(Flag) };

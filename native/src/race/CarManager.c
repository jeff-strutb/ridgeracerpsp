/* The list of the cars to draw: they are sorted by their distance and drawn in passes, first all shadows,
 * then the bodies, the light trails and the head lights' flares. */
#include <stdlib.h>
#include <string.h>

#include "race/CarManager.h"
#include "race/ModelTint.h"
#include "sequence/RaceView.h"
#include "system/CameraView.h"

#define CAR_RADIUS  2500.0f

/* What a CarDrawEntry.kind is: the player's own car, which the view from inside leaves out; another; one that
   is seen through (the ghost). */
enum { KIND_PLAYER = 0, KIND_OTHER = 1, KIND_CLEAR = 2 };

CCarManager g_carManager;

/* @from 0x0ca814
   Room for the cars, one entry each. Returns 0, or -1 without memory. */
int CCarManager_CarListAllocate(CCarManager *self, int count)
{
    int i;

    self->entries = calloc((size_t)rr_maxi(count, 1), sizeof *self->entries);
    if (!self->entries)
        return -1;
    self->order = calloc((size_t)rr_maxi(count, 1), sizeof *self->order);
    if (!self->order) {
        free(self->entries);
        self->entries = NULL;
        return -1;
    }
    for (i = 0; i < count; i++) {
        CDispName_Init(&self->entries[i].name);
        self->order[i] = &self->entries[i];
    }
    self->n = count;
    LoadNameFont();
    return 0;
}

/* @from 0x0ca98c */
void CCarManager_CarListFree(CCarManager *self)
{
    int i;

    for (i = 0; i < self->n; i++)
        CDispName_FreeSprites(&self->entries[i].name);
    ReleaseNameFont();
    free(self->order);
    self->order = NULL;
    if (self->entries) {
        for (i = 0; i < self->n; i++)
            CDispName_Fini(&self->entries[i].name);
        free(self->entries);
        self->entries = NULL;
    }
    self->n = 0;
}

/* @from 0x0caa5c
   Fills in one entry: the car's kind, its model and the name over it. */
void CCarManager_CarListSet(CCarManager *self, int i, CCarModel *car, int kind, const char *name)
{
    CarDrawEntry *e = self->entries;

    if (e && i < self->n) {
        e[i].kind = kind;
        e[i].car = car;
        CDispName_Regist(&e[i].name, name);
    }
}

/* @from 0x0caab4
   A tick of every car's lights. The trails hold places in the view, so they end when the camera cuts. */
void CCarManager_StepCarLights(CCarManager *self, const RaceView *view)
{
    int i;

    for (i = 0; i < self->n; i++) {
        CCarModel_StepLights(self->entries[i].car);
        if (view && view->cameraCut)
            ResetLights(&self->entries[i].car->table);
    }
}

/* @from 0x0cab50
   Sorts the entries lo to hi, the furthest first. */
void CCarManager_SortEntriesByDepth(CCarManager *self, int lo, int hi)
{
    CarDrawEntry **a = self->order, *pivot;
    int mid, last, i;

    if (lo >= hi)
        return;
    mid = (lo + hi) / 2;
    pivot = a[mid];
    a[mid] = a[lo];
    last = lo;
    for (i = lo + 1; i <= hi; i++) {
        if (a[i]->key < pivot->key) {
            CarDrawEntry *t;

            last++;
            t = a[last];
            a[last] = a[i];
            a[i] = t;
        }
    }
    a[lo] = a[last];
    a[last] = pivot;
    CCarManager_SortEntriesByDepth(self, lo, last - 1);
    CCarManager_SortEntriesByDepth(self, last + 1, hi);
}

/* @from 0x0cac40
   Sorts the cars by their distance in the view. */
void CCarManager_SortCars(CCarManager *self)
{
    int i;

    for (i = 0; i < self->n; i++)
        self->entries[i].key = self->entries[i].car->model.view.m[3][2];
    CCarManager_SortEntriesByDepth(self, 0, self->n - 1);
}

/* How far away a car is for its detail, fading and darkening: its depth over the lens's scale, so that a
   telephoto lens brings it nearer. A window that is taller than the original's screen shows more above and
   below but the car as large as before: only what the lens itself opens counts. */
static int SeenDistance(const CView *view, const CCarModel *car)
{
    float open = view->ownFrame ? 1.0f : view->openY / rr_view()->ky;

    return rr_f2i(car->model.view.m[3][2] / (view->scale / open));
}

/* Which drawing of the cars it is, for lastCentre and lastPlane. */
enum { SEEN_VIEW = 0, SEEN_MIRROR = 1 };

static Vec4 Centre(const CCarModel *car)
{
    const Mat44 *body = &car->model.bone[0];

    return v4_make(body->m[3][0], body->m[3][1], body->m[3][2], 1.0f);
}

static int Outside(const Vec4 *plane, const Vec4 *c)
{
    return plane->x * c->x + plane->y * c->y + plane->z * c->z + plane->w + CAR_RADIUS <= 0.0f;
}

/* Whether a car is seen in a picture between the last tick and this one: it is not when one side of the view has
   it outside in both. */
static int InView(const CCarManager *self, const CView *view, const CarDrawEntry *e, int which)
{
    Vec4 centre = Centre(e->car);
    int i;

    for (i = 0; i < 4; i++)
        if (Outside(&view->planeA[i], &centre) && Outside(&self->lastPlane[which][i], &e->lastCentre[which]))
            return 0;
    return 1;
}

/* Keeps where the view and the cars are, for the next tick's InView. */
static void KeepSeen(CCarManager *self, const CView *view, int which)
{
    int i;

    memcpy(self->lastPlane[which], view->planeA, sizeof self->lastPlane[which]);
    for (i = 0; i < self->n; i++)
        self->entries[i].lastCentre[which] = Centre(self->entries[i].car);
}

/* Moves the depth of a car's shadow nearer by what 500 units are at its distance, as a viewport depth
   centre. */
static void SetShadowDepth(CModel *m, const Mat44 *proj)
{
    Vec4 p = v4_make(m->view.m[3][0], m->view.m[3][1], m->view.m[3][2], m->view.m[3][3]);
    Vec4 a = mat44_vec4(proj, p), b;

    p.z += 500.0f;
    b = mat44_vec4(proj, p);
    m->depthCentre = (b.z * rr_rcp(b.w) - a.z * rr_rcp(a.w)) * -32768.0f + 32767.0f;
}

/* @from 0x0cac88
   Draws the cars of the player's view, in the order of their distance. A car outside it is marked as
   hidden, unless it is in a jump scene. The shine darkens between 15000 and 30000 units. */
void CCarManager_DrawCars(CCarManager *self, int flags, CView *view, GfxList *l)
{
    Matrix proj = view->proj;
    CarDrawEntry *e;
    CCarModel *car;
    int i;

    LoadTransform(&proj);
    for (i = 0; i < self->n; i++) {
        car = self->entries[i].car;
        if (!car->hiddenBits)
            SetShadowDepth(&car->model, &view->proj);
    }

    WriteStencilBegin(l);
    for (i = 0; i < self->n; i++) {
        GfxColor tint = 0xffffff;
        int distance, level = 0;

        e = self->order[i];
        car = e->car;
        if (car->hiddenBits)
            continue;
        if (!car->inJump && !InView(self, view, e, SEEN_VIEW)) {
            car->hiddenBits = 2;
            continue;
        }
        if (e->kind == KIND_PLAYER && (flags & CARDRAW_NO_PLAYER))
            continue;
        if (e->kind == KIND_CLEAR)
            continue;
        distance = SeenDistance(view, car);
        if (e->kind != KIND_PLAYER) {
            level = 1;
            if (distance < -19999)
                level = distance < -29999 ? 3 : 2;
        }
        car->detail = (int8_t)level;
        if (distance < -29999) {
            tint = 0;
        } else if (distance < -14999) {
            int c = (-30000 - distance) * 255 / -15000;

            tint = (GfxColor)(c | c << 8 | c << 16);
        }
        SetModelTint(&car->model, tint);
        CCarModel_DrawFirstPass(car, MODEL_PASS_SHADOW, l);
    }
    WriteStencilOff(l);
    KeepSeen(self, view, SEEN_VIEW);

    WriteRenderState(l);
    for (i = 0; i < self->n; i++) {
        e = self->order[i];
        car = e->car;
        if (car->hiddenBits)
            continue;
        if (e->kind == KIND_PLAYER && (flags & CARDRAW_NO_PLAYER))
            continue;
        ApplyPalettes(&car->res);
        if (e->kind != KIND_CLEAR)
            CCarModel_Draw(car, MODEL_PASS_VIEW, l);
        else if (!(flags & CARDRAW_THIRD_KIND_NEAR) || SeenDistance(view, car) < -1899)
            CCarModel_DrawFaded(car, 128, MODEL_PASS_VIEW, l);
    }
    WriteStencilEnd(l);

    BeginLightTrails(l);
    for (i = 0; i < self->n; i++) {
        e = self->order[i];
        car = e->car;
        if (e->kind == KIND_PLAYER && (flags & CARDRAW_NO_PLAYER_TRAILS))
            continue;
        if (e->kind == KIND_CLEAR)
            continue;
        if (car->hiddenBits)
            DrawLightTrails(&car->table, NULL, 0, car, MODEL_PASS_VIEW, l);
        else
            DrawLightTrails(&car->table, &car->model.view, car->lightsOn, car, MODEL_PASS_VIEW, l);
    }
    EndLightTrails(l, &view->view);

    BeginFlarePass(view, l);
    for (i = 0; i < self->n; i++) {
        e = self->order[i];
        car = e->car;
        if (car->hiddenBits)
            continue;
        if (e->kind == KIND_PLAYER && (flags & CARDRAW_NO_PLAYER))
            continue;
        CCarModel_DrawHeadLightFlares(car, MODEL_PASS_VIEW, l);
    }
    EndFlarePass(l);
}

/* @from 0x0cb114
   Draws the cars in the mirror, but the player's, in the reverse order: coarse, dark and without shadows,
   lights' trails or flares. */
void CCarManager_DrawSubScreenCars(CCarManager *self, CView *view, GfxList *l)
{
    int i;

    WriteRenderState(l);
    for (i = self->n - 1; i >= 0; i--) {
        CarDrawEntry *e = self->order[i];
        CCarModel *car = e->car;
        int level = 0;

        if (car->hiddenBits & 1)
            continue;
        if (e->kind == KIND_PLAYER)
            continue;
        CCarModel_UpdateWorldMatrix(car, &view->view);
        if (!InView(self, view, e, SEEN_MIRROR)) {
            car->hiddenBits = 2;
            continue;
        }
        if (e->kind != KIND_CLEAR)
            level = SeenDistance(view, car) < -29999 ? 3 : 2;
        car->detail = (int8_t)level;
        SetModelTint(&car->model, 0);
        ApplyPalettes(&car->res);
        if (e->kind != KIND_CLEAR)
            CCarModel_Draw(car, MODEL_PASS_MIRROR, l);
        else if (SeenDistance(view, car) < -1499)
            CCarModel_DrawFaded(car, 128, MODEL_PASS_MIRROR, l);
    }
    KeepSeen(self, view, SEEN_MIRROR);
    WriteStencilEnd(l);
}

/* @from 0x0cb2ac
   The other players' names over their cars. */
void CCarManager_DrawNames(CCarManager *self, int flags, CView *view, GfxList *l)
{
    int i;

    (void)flags;
    WriteNameState(l);
    for (i = 0; i < self->n; i++) {
        CarDrawEntry *e = self->order[i];
        Mat44 *body;
        Vec4 at;

        if (e->kind == KIND_PLAYER || e->car->hiddenBits)
            continue;
        /* the name raises the point it is given, and the body's matrix keeps that until it is placed again */
        body = &e->car->model.bone[0];
        at = v4_make(body->m[3][0], body->m[3][1], body->m[3][2], body->m[3][3]);
        CDispName_Render(&e->name, view, &at, l);
        body->m[3][0] = at.x;
        body->m[3][1] = at.y;
        body->m[3][2] = at.z;
        body->m[3][3] = at.w;
    }
    EndNames(l);
}

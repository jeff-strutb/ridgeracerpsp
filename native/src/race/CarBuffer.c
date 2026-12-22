/* The root of every car in a race: its state as the rest of the game reads it, its files and its model. The slots
 * that drive it are empty here. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race/CarBuffer.h"
#include "race/CarData.h"
#include "race/CarWheelEffects.h"
#include "race/RidgeCarBase.h"
#include "sequence/SequenceManager.h"

const CCarBufferPSPVtbl g_CCarBufferPSPVtbl = {
    .Fini = CCarBufferPSP_Fini,
    .Delete = CCarBufferPSP_Delete,
    .Start = CCarBufferPSP_Start,
    .Step = CCarBufferPSP_Step,
    .UpdateWheels = CCarBufferPSP_UpdateWheels,
    .UpdateOrientation = CCarBufferPSP_UpdateOrientation,
    .UpdateCoursePosition = CCarBufferPSP_UpdateCoursePosition,
    .ApplySteering = CCarBufferPSP_ApplySteering,
    .UpdateLimits = CCarBufferPSP_UpdateLimits,
    .UpdateBodyMatrix = CCarBufferPSP_UpdateBodyMatrix,
    .UpdateCourseZones = CCarBufferPSP_UpdateCourseZones,
    .UpdateHeading = CCarBufferPSP_UpdateHeading,
    .PlaceWheelsUnlessType1 = CCarBufferPSP_PlaceWheelsUnlessType1,
    .Stop = CCarBufferPSP_Stop,
    .EmptyCarSlot14 = CCarBufferPSP_EmptyCarSlot14,
    .GetHitFlag = CCarBufferPSP_GetHitFlag,
    .Move = CCarBufferPSP_Move,
    .BuildDirections = CCarBufferPSP_BuildDirections,
    .TrackPeakSpeed = CCarBufferPSP_TrackPeakSpeed
};

/* @from 0x0edae0
   The four sets of angles are zero; the car's start sets the rest. */
void CCarDyn_Init(CCarDyn *self)
{
    memset(&self->rot, 0, sizeof self->rot);
    memset(&self->prevRot, 0, sizeof self->prevRot);
    memset(&self->groundTilt, 0, sizeof self->groundTilt);
    memset(&self->roadTilt, 0, sizeof self->roadTilt);
}

/* @from 0x0ec364 0x0ec4f0 */
void CCarBufferPSP_Init(CCarBufferPSP *self)
{
    memset(self, 0, sizeof *self);
    self->vt = &g_CCarBufferPSPVtbl;
    CarPhysConstruct(&self->course);
    CCarModel_Init(&self->model);
    CCarDyn_Init(&self->dynamics);
    CCarBufferPSP_Reset(self);
}

/* @from 0x0ec67c 0x0ec6a4 */
void CCarBufferPSP_Fini(CCarBufferPSP *self)
{
    self->vt = &g_CCarBufferPSPVtbl;
    CarPhysDestruct(&self->course);
}

/* @from 0x0ec6cc */
void CCarBufferPSP_Delete(CCarBufferPSP *self)
{
    CCarBufferPSP_Fini(self);
    free(self);
}

/* @from 0x0ec708 */
void CCarBufferPSP_GetPosition(const CCarBufferPSP *self, Vec3 *out)
{
    out->x = self->pos.x;
    out->y = self->pos.y;
    out->z = self->pos.z;
}

static void PutPosition(Mat43p *m, const Vec4 *p)
{
    m->m[3][0] = p->x;
    m->m[3][1] = p->y;
    m->m[3][2] = p->z;
}

/* @from 0x0ec724
   The car's place: its turn and its position. */
Mat43p CCarBufferPSP_GetMatrix(const CCarBufferPSP *self)
{
    Mat43p m;

    CCarBufferPSP_GetMatrixInto(self, &m);
    return m;
}

/* @from 0x0ec780 */
void CCarBufferPSP_GetMatrixInto(const CCarBufferPSP *self, Mat43p *out)
{
    Mat43p_FromQuat(out, &self->rot);
    PutPosition(out, &self->pos);
}

/* @from 0x0ec818 */
void CCarBufferPSP_GetMatrix44(const CCarBufferPSP *self, Mat44 *out)
{
    Mat43p m;

    CCarBufferPSP_GetMatrixInto(self, &m);
    Mat44_FromMat43p(out, &m);
}

/* @from 0x0ec8b8
   A wheel's place in the car. */
Mat43p CCarBufferPSP_GetWheelMatrix(const CCarBufferPSP *self, int i)
{
    Mat43p m;

    CCarBufferPSP_GetWheelMatrixInto(self, i, &m);
    return m;
}

/* @from 0x0ec91c */
void CCarBufferPSP_GetWheelMatrixInto(const CCarBufferPSP *self, int i, Mat43p *out)
{
    Mat43p_FromEuler(out, &self->wheelRot[i]);
    PutPosition(out, &self->wheelPos[i]);
}

/* @from 0x0ec9c8 */
void CCarBufferPSP_GetWheelMatrix44(const CCarBufferPSP *self, int i, Mat44 *out)
{
    Mat43p m;

    CCarBufferPSP_GetWheelMatrixInto(self, i, &m);
    Mat44_FromMat43p(out, &m);
}

/* @from 0x0eca68 */
Mat43p CCarBufferPSP_GetSecondWheelMatrix(const CCarBufferPSP *self, int i)
{
    Mat43p m;

    CCarBufferPSP_GetSecondWheelMatrixInto(self, i, &m);
    return m;
}

/* @from 0x0ecacc */
void CCarBufferPSP_GetSecondWheelMatrixInto(const CCarBufferPSP *self, int i, Mat43p *out)
{
    Mat43p_FromEuler(out, &self->wheelBaseRot[i]);
    PutPosition(out, &self->wheelBasePos[i]);
}

/* @from 0x0ecb78 */
void CCarBufferPSP_GetSecondWheelMatrix44(const CCarBufferPSP *self, int i, Mat44 *out)
{
    Mat43p m;

    CCarBufferPSP_GetSecondWheelMatrixInto(self, i, &m);
    Mat44_FromMat43p(out, &m);
}

/* @from 0x0ecc18
   The network address of the member who drives the car. */
void CCarBufferPSP_SetColourBytes(CCarBufferPSP *self, const uint8_t *address)
{
    memcpy(self->linkAddress, address, sizeof self->linkAddress);
}

static void SetXyz(Vec4 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* What both Reset and Setup clear: the motion, the pedals, the gauges and the hits. */
static void ClearMotion(CCarBufferPSP *self)
{
    int i;

    SetXyz(&self->vel, 0, 0, 0);
    SetXyz(&self->accel, 0, 0, 0);
    SetXyz(&self->angAccel, 0, 0, 0);
    SetXyz(&self->angVel, 0, 0, 0);
    self->gas = 0;
    self->brake = 0;
    self->gear = 1;
    self->rpm = 0;
    self->clearedAtSetup6e0 = 0;
    for (i = 0; i < 3; i++)
        self->wallOffset[i] = 1000000.0f;       /* no wall near */
    for (i = 0; i < 4; i++)
        self->slip[i] = 0;
    self->clearedAtReset710 = 0;
    self->clearedAtReset714 = 0;
    self->meterGear = 1;
    self->meterRpm = 0;
    SetXyz(&self->wallPush, 0, 0, 0);
    SetXyz(&self->contactPush, 0, 0, 0);
    self->hitKind = 0;
    self->clearedAtSetup764 = 0;
    self->wallHitAngle.a = 0;
    self->wallHitDamage = 0;
    SetXyz(&self->pushSum, 0, 0, 0);
    SetXyz(&self->push, 0, 0, 0);
    self->carHit = 0;
    self->clearedAtSetup7a4 = 0;
    self->hitTurn.a = 0;
    self->hitStrength = 0;
}

/* @from 0x0ecc4c
   Empties the car: nobody's, at the origin, its wheels a metre to each side and 0.3 metres up. */
void CCarBufferPSP_Reset(CCarBufferPSP *self)
{
    const Vec4 zero = { 0, 0, 0, 0 };
    Matrix here;
    Mat43p identity;
    int i;

    self->active = 0;
    self->carType = 0;
    self->ownCar = 0;
    self->name.name = NULL;
    self->linkId = -1;
    memset(self->linkAddress, 0, sizeof self->linkAddress);
    memset(self->playerName, 0, sizeof self->playerName);
    self->finishRecorded = 0;
    self->hidden = 0;
    self->randomValue = 0;
    self->rot = (Quat){ 0, 0, 0, 1.0f };
    SetXyz(&self->pos, 0, 0, 0);
    self->speed = 0;
    ClearMotion(self);
    self->boostShare = 0;
    self->jumpEvent = 0;
    self->jumpIndex = 0;
    self->startGrade = 0;
    self->clearedAtReset720 = 0;
    self->wrongWay = 0;
    self->boostPressure = 0;
    for (i = 0; i < 3; i++)
        self->boostGauge[i] = 0;
    SetXyz(&self->wallDirection, 0, 0, 0);
    self->clearedAtReset7b0 = 0;
    self->clearedAtReset7b4 = 0;
    self->clearedAtReset7b8 = 0;
    self->clearedAtReset7bc.a = 0;
    self->clearedAtReset7c0 = 0;
    for (i = 0; i < 4; i++) {
        self->wheelWorld[i] = zero;
        self->prevWheelPos[i] = zero;
        self->wheelSlip[i] = 0;
        self->wheelTravel[i] = 0;
    }
    self->rearBottomed = 0;
    self->groundClearance = 0;
    self->skidState = 0;
    self->boostState = 0;
    self->lamp = 0;
    self->wheelTurn = 0;
    self->shiftState = 0;
    self->effectFlags = 0;
    self->hit = NULL;
    self->mdl = NULL;
    self->clut = NULL;
    self->dyn = NULL;
    self->colour = 0;
    self->light = 0;
    self->angVel.y = 1.0f;
    for (i = 0; i < 4; i++) {
        float x = i & 1 ? -1000.0f : 1000.0f, z = i & 2 ? 1000.0f : -1000.0f;

        SetXyz(&self->wheelPos[i], x, 300.0f, z);
        SetXyz(&self->wheelBasePos[i], x, 300.0f, z);
        memset(&self->wheelRot[i], 0, sizeof self->wheelRot[i]);
        memset(&self->wheelBaseRot[i], 0, sizeof self->wheelBaseRot[i]);
    }
    self->brakeDiscGlow = 1.0f;
    self->brakeDiscGlowLow = 1.0f;
    self->brakeGlow = 0;
    self->braking = 0;
    SetIdentityTransform();
    StoreTransform(&here);
    Mat43p_SetIdentity(&identity);
    for (i = 0; i < 9; i++) {
        self->world[i] = here;
        self->bodyMat[i] = identity;
    }
}

/* A cell of one byte in the car's row of the car table. */
static int CarByte(const char *column, const char *row)
{
    const void *cell = CDataBase_Get(&g_carDataBase, column, row, 0, 0);

    if (cell)
        memcpy(&g_cellCopy, cell, (size_t)s_cellSize[DB_CELL_1]);
    return *(const uint8_t *)&g_cellCopy;
}

/* @from 0x0ed314
   Puts a car of the car table into the race: what it is, where it stands, and at rest. */
void CCarBufferPSP_Setup(CCarBufferPSP *self, int type, int ownCar, DbRow name, int random, Quat rot, Vec4 pos)
{
    self->active = 1;
    self->carType = type;
    self->ownCar = ownCar;
    self->name = name;
    self->randomValue = random;
    self->finishRecorded = 0;
    self->rot = rot;
    self->pos = pos;
    ClearMotion(self);
    self->effectFlags = CarByte("EffectType", name.name);
    self->hit = NULL;
    /* the effects use no more of the car than its CCarBufferPSP */
    ResetWheelEffects((CRidgeCar *)self);
    gfx_object_cut(&self->model);
}

/* @from 0x0ed568 */
void CCarBufferPSP_SetupHitState(CCarBufferPSP *self)
{
    SelectOutline(&self->hitState, self->hit, self->carType);
}

/* A file of the package "<name><suffix>"; NULL when it is not loaded. */
static void *CarFile(const char *name, const char *suffix, const char *file)
{
    CPackage *package;

    snprintf(g_sceneName, sizeof g_sceneName, "%s%s", name ? name : "", suffix);
    package = CSequence_FindScenePlayer(&g_sequence, g_sceneName);
    return package ? CPackage_FindFile(package, file) : NULL;
}

/* The file "<kind><number>" of any package. */
static void *NumberedFile(const char *kind, int number)
{
    snprintf(g_sceneName, sizeof g_sceneName, "%s%d", kind, number);
    return CSequence_FindNamedData(&g_sequence, g_sceneName);
}

/* @from 0x0ed58c
   Finds the car's four files. The player's cars have a package each; cars that differ only in class share the model
   and the outline of the one named in "CarName". The others' are numbered, the model and the outline
   by the body, the paint and the data by the row in the car table. */
void CCarBufferPSP_LoadResources(CCarBufferPSP *self)
{
    const char *row = self->name.name;

    if (!row)
        return;
    switch (self->carType) {
    case CAR_PLAYER:
    case CAR_NET_PLAYER:
    case CAR_GHOST: {
        const char *body = CDataBase_Get(&g_carDataBase, "CarName", row, 0, 0);

        self->mdl = CarFile(body, "_M", "Mdl");
        self->clut = CarFile(row, "_M", "Clut");
        self->hit = CarFile(body, "_M", "Hit");
        self->dyn = CarFile(row, "_M", "Dyn");
        break;
    }
    case CAR_COMPUTER:
    case CAR_NET_OTHER: {
        int body = CarByte("PanelType", row);
        int number = CDataBase_Find(&g_carDataBase, row, g_carDataBase.rowName, g_carDataBase.rows);

        self->mdl = NumberedFile("Mdl", body);
        self->clut = NumberedFile("Clut", number);
        self->hit = NumberedFile("Hit", body);
        self->dyn = NumberedFile("Dyn", number);
        break;
    }
    case CAR_PANEL:
        self->mdl = CarFile(row, "_S", "Mdl");
        self->clut = CarFile(row, "_S", "Clut");
        self->hit = CarFile(row, "_S", "Hit");
        self->dyn = NULL;
        break;
    }
}

/* @from 0x0ed938
   Builds the car's model in the paint of its class, or in the colours the car list gives it. */
void CCarBufferPSP_BuildModel(CCarBufferPSP *self)
{
    CCarModel_SetupCarModel(&self->model, self->mdl, 1, self->clut, CarByte("Grade", self->name.name) % 3);
    if (self->colour >= 0 && self->light >= 0) {
        PaintBody(&self->model.res, self->colour & 0xff, self->colour >> 8 & 0xff, self->colour >> 16 & 0xff);
        self->model.model.colour[2] = (GfxColor)self->light;
        self->model.model.colour[3] = (GfxColor)self->light;
    }
}

/* @from 0x0eda14 */
void CCarBufferPSP_ReleaseModel(CCarBufferPSP *self)
{
    CCarModel_Release(&self->model);
}

/* @from 0x0eda30 */
void CCarBufferPSP_Start(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda38 */
void CCarBufferPSP_Step(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda40 */
void CCarBufferPSP_UpdateWheels(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda48 */
void CCarBufferPSP_UpdateOrientation(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda50 */
void CCarBufferPSP_UpdateCoursePosition(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda58 */
void CCarBufferPSP_ApplySteering(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda60 */
void CCarBufferPSP_UpdateLimits(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda68 */
void CCarBufferPSP_UpdateBodyMatrix(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda70 */
void CCarBufferPSP_UpdateCourseZones(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda78 */
void CCarBufferPSP_UpdateHeading(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda80 */
void CCarBufferPSP_PlaceWheelsUnlessType1(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda88 */
void CCarBufferPSP_Stop(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda90 */
void CCarBufferPSP_EmptyCarSlot14(CCarBufferPSP *self) { (void)self; }

/* @from 0x0eda98 */
int CCarBufferPSP_GetHitFlag(CCarBufferPSP *self) { (void)self; return 0; }

/* @from 0x0edaa0 */
void CCarBufferPSP_Move(CCarBufferPSP *self) { (void)self; }

/* @from 0x0edaa8 */
int CCarBufferPSP_BuildDirections(CCarBufferPSP *self) { (void)self; return 0; }

/* @from 0x0edab0 */
void CCarBufferPSP_TrackPeakSpeed(CCarBufferPSP *self) { (void)self; }

/* A car's body as the race draws it: where the body, the wheels, the steering knuckles and the shadows
 * are this tick, how bright its lights are, and the flares of its head lights. */
#include <math.h>

#include "race/CarBuffer.h"
#include "race/CarModel.h"
#include "rr/rr_view.h"
#include "system/CameraView.h"
#include "system/Dither.h"
#include "system/GraphicsDraw.h"
#include "system/ScreenSample.h"
#include "system/TextureManager.h"

/* The bones of a car. A wheel has three: where it is, that with its turn, and its turn where it is
   mounted. */
enum {
    BONE_BODY = 0,
    BONE_WHEEL_TURNED = 1,
    BONE_WHEEL_PLACE = 5,
    BONE_WHEEL_MOUNTED = 9,
    BONE_KNUCKLE = 13,
    BONE_SHADOW_DOWN = 15,      /* the shadow straight below */
    BONE_SHADOW_LIGHT = 16      /* and the one the light casts */
};

#define MODEL_UNIT      0.00024414062f      /* 1 / 4096: a unit of the model file in the model's own scale */
#define KNUCKLE_OPEN    0.69813174f         /* 40 degrees */
#define DEGREE          0.017453292f

FlareLook g_flareLook = { 1.5f, 1.5f, 0.0f, 0.0f };
float g_flareHalfWidth, g_flareHalfHeight;
Vec2 g_flareStarOutline[13];
Vec2 g_flareCircleOutline[13];

/* The rest of the view the flares are drawn in, in game pixels. */
static float s_flareCentreX, s_flareCentreY;    /* its middle */
static float s_flareScale;                      /* how much higher than the original's screen it is */

static const Vec4 *s_wheelScale = &g_modelWheelScale;

/* What is seen of each lamp, for its flare. The answer comes a tick or two after the question, so it is kept
   here and not in the car, which may be gone by then. */
typedef struct FlareSight {
    const CCarModel *car;
    int pass;
    float share[2];
} FlareSight;
static FlareSight s_sight[64];
static int s_nextSight;

static uint8_t Level(float x)
{
    return (uint8_t)rr_f2i(x);
}

static void StoreBone(Mat44 *out)
{
    Matrix m;

    StoreTransform(&m);
    *out = m;
}

static void MultiplyBone(const Mat44 *m)
{
    Matrix t = *m;

    MultiplyTransform(&t);
}

/* @from 0x01dbc4
   Sets the model up from its file: the places of the wheels, lights and knuckles (left and right mirror each
   other), how far the pop-up lights open, and the paint of one of its colour sets. Returns 0 when it
   has no palettes or no model. */
int CCarModel_SetupCarModel(CCarModel *self, CModelHeader *data, int area, PalFile *clut, int colour)
{
    CModel *m = &self->model;
    CModelHeader *h;
    float front, rear, k = MODEL_UNIT;
    uint32_t v;

    if (!SetupPalettes(&self->res, area, clut))
        return 0;
    m->data = data;
    if (!SetupModel(m))
        return 0;
    h = m->data;
    self->table.lamps = h->lamps;
    ResetLights(&self->table);

    front = -h->wheelbase * 0.5f;
    rear = h->wheelbase * 0.5f;
    self->wheel[0].x = -h->frontTrack * 0.5f * k;
    self->wheel[0].y = h->frontRadius * k;
    self->wheel[0].z = front * k;
    self->wheel[1].x = h->frontTrack * 0.5f * k;
    self->wheel[1].y = h->frontRadius * k;
    self->wheel[1].z = front * k;
    self->wheel[2].x = -h->rearTrack * 0.5f * k;
    self->wheel[2].y = h->rearRadius * k;
    self->wheel[2].z = rear * k;
    self->wheel[3].x = h->rearTrack * 0.5f * k;
    self->wheel[3].y = h->rearRadius * k;
    self->wheel[3].z = rear * k;

    self->light[0].x = h->light[0];
    self->light[0].y = h->light[1];
    self->light[0].z = h->light[2];
    self->light[1].x = -h->light[0];
    self->light[1].y = h->light[1];
    self->light[1].z = h->light[2];
    self->flareSize = h->flareWidth * 0.5f * 136.0f;
    self->col[0] = h->flareColour[0];
    self->col[1] = h->flareColour[1];
    self->col[2] = h->flareColour[2];

    self->pivot[0].x = h->axle[0] * k;
    self->pivot[0].y = h->axle[1] * k;
    self->pivot[0].z = h->axle[2] * k;
    self->pivot[1].x = -h->axle[0] * k;
    self->pivot[1].y = h->axle[1] * k;
    self->pivot[1].z = h->axle[2] * k;
    self->knuckle[0].x = h->knuckle[0];
    self->knuckle[0].y = h->knuckle[1];
    self->knuckle[0].z = h->knuckle[2];
    self->knuckle[1].x = h->knuckle[0];
    self->knuckle[1].y = -h->knuckle[1];
    self->knuckle[1].z = -h->knuckle[2];
    self->steerMax = (float)h->angle * 3.1415927f / 180.0f;
    self->steer = 0.0f;

    self->headLightFlag = h->flags & 1;
    self->mode = h->flags >> 1 & 3;
    PaintBody(&self->res, h->colour[colour][0], h->colour[colour][1], h->colour[colour][2]);
    ApplyPalettes(&self->res);
    m->colour[2] = m->colour[3] = h->colour2[colour] & 0xffffff;
    v = h->colour[colour][3];
    m->colour[0] = v | v << 8 | v << 16;
    v = h->colour2[colour] >> 24;
    m->colour[1] = v | v << 8 | v << 16;
    m->envAlpha = h->envAlpha[colour];
    m->texSet = colour;
    return 1;
}

/* @from 0x01dee4
   Lets go of the paint and the light trails. */
void CCarModel_Release(CCarModel *self)
{
    ReleasePalettes(&self->res);
    self->table.lamps = NULL;
    ResetLights(&self->table);
}

/* @from 0x01df1c
   A fifth of the way up to full. */
float LightRiseFifth(float x)
{
    return x + 0.2f - x * 0.2f;
}

/* @from 0x01df34
   A fifth of the way down to dark. */
float LightFallFifth(float x)
{
    return x - x * 0.2f;
}

/* @from 0x01df48
   Down by a tenth, twice; dark once it is below a tenth. */
float LightFadeTenth(float x)
{
    x = x - x * 0.1f;
    if (x < 0.1f)
        x = 0.0f;
    return x - x * 0.1f;
}

/* @from 0x01df78
   Up like a gas discharge lamp: slowly at first, then at once to 0.8, then on to full. */
float LightBrighten(float x)
{
    if (x < 0.8f) {
        x += 0.01f;
        if (0.05f < x)
            x = 0.8f;
    } else {
        x += 0.02f;
        if (1.0f < x)
            x = 1.0f;
    }
    return x;
}

/* @from 0x01dfd8
   Down to 0.2 at once, then by 0.02 a tick, dark below a tenth. */
float LightDim(float x)
{
    if (0.2f < x) {
        x = 0.2f;
    } else {
        x -= 0.02f;
        if (x < 0.1f)
            x = 0.0f;
    }
    return x;
}

/* The turns about the three axes, by an angle in quarter turns. */
static Mat44 TurnX(float q)
{
    Mat44 m = mat44_identity();
    float c = rr_vcos(q), s = rr_vsin(q);

    m.m[1][1] = c, m.m[1][2] = s;
    m.m[2][1] = -s, m.m[2][2] = c;
    return m;
}

static Mat44 TurnY(float q)
{
    Mat44 m = mat44_identity();
    float c = rr_vcos(q), s = rr_vsin(q);

    m.m[0][0] = c, m.m[0][2] = -s;
    m.m[2][0] = s, m.m[2][2] = c;
    return m;
}

static Mat44 TurnZ(float q)
{
    Mat44 m = mat44_identity();
    float c = rr_vcos(q), s = rr_vsin(q);

    m.m[0][0] = c, m.m[0][1] = s;
    m.m[1][0] = -s, m.m[1][1] = c;
    return m;
}

static void PutAt(Mat44 *m, const Vec4 *p, float scale)
{
    m->m[3][0] = p->x * scale;
    m->m[3][1] = p->y * scale;
    m->m[3][2] = p->z * scale;
    m->m[3][3] = 1.0f;
}

/* @from 0x01e028
   A front wheel: a has its steering at its place, b its steering and roll there, c its roll where it is
   mounted. */
void BuildFrontWheelMatrices(const Vec4 *pos, const Vec4 *at, const float *rot, Mat44 *a, Mat44 *b, Mat44 *c)
{
    Mat44 x = TurnX(rot[0] * s_wheelScale->y), y = TurnY(rot[1] * s_wheelScale->y);

    *b = mat44_mul3(&x, &y);
    PutAt(b, pos, s_wheelScale->x);
    *a = y;
    PutAt(a, pos, s_wheelScale->x);
    *c = x;
    PutAt(c, at, 1.0f);
}

/* @from 0x01e094
   A rear wheel, which does not steer: a is only its place. */
void BuildRearWheelMatrices(const Vec4 *pos, const Vec4 *at, const float *rot, Mat44 *a, Mat44 *b, Mat44 *c)
{
    Mat44 x = TurnX(rot[0] * s_wheelScale->y);

    *a = mat44_identity();
    PutAt(a, pos, s_wheelScale->x);
    *b = x;
    PutAt(b, pos, s_wheelScale->x);
    *c = x;
    PutAt(c, at, 1.0f);
}

/* @from 0x01e0ec
   A part that turns about an axle of its own: the pop-up lights, the wheels' covers, the rotor. at: the
   axle's three angles, angle: how far it is turned. */
void BuildKnuckleMatrix(const Vec4 *pivot, const Vec4 *at, Mat44 *out, float angle)
{
    Mat44 z = TurnZ(at->z * s_wheelScale->y);
    Mat44 y = TurnY(at->y * s_wheelScale->y);
    Mat44 x = TurnX((at->x + angle) * s_wheelScale->y);
    Mat44 yz = mat44_mul3(&y, &z);

    *out = mat44_mul3(&x, &yz);
    PutAt(out, pivot, 1.0f);
}

/* The body's matrix in the view, and the body's inverse. */
static void PlaceInView(CModel *m, const Mat44 *view)
{
    const Mat44 *body = &m->bone[BONE_BODY];
    Mat44 inv = mat44_identity();
    Vec3 t = mat44_dir_t(body, v3_make(body->m[3][0], body->m[3][1], body->m[3][2]));
    int i, j;

    m->view = mat44_mul(body, view);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            inv.m[i][j] = body->m[j][i];
    inv.m[3][0] = -t.x;
    inv.m[3][1] = -t.y;
    inv.m[3][2] = -t.z;
    m->lightSpace = inv;
}

/* The shadow on the ground along a light's direction, as a bone: the model flattened in the world, but in
   the body's own space, since every bone is drawn within the body. */
static void PlaceShadow(CModel *m, int bone, const Vec4 *plane, const Vec4 *light)
{
    Matrix inv = m->lightSpace;

    LoadTransform(&inv);
    ApplyShadowProjection(plane, &light->x);
    MultiplyBone(&m->bone[BONE_BODY]);
    g_transform.m[3][0] *= MODEL_UNIT;
    g_transform.m[3][1] *= MODEL_UNIT;
    g_transform.m[3][2] *= MODEL_UNIT;
    StoreBone(&m->bone[bone]);
}

/* The model's wheel i from a wheel's place and angles, as the car's kind has it: covered wheels
   (CAR_FRONT_SPREAD) neither steer nor roll, and with a rotor they do not steer. */
static void PlaceWheel(CCarModel *self, int i, const Vec4 *pos, const float *rot)
{
    Mat44 *bone = self->model.bone;
    Mat44 *a = &bone[BONE_WHEEL_PLACE + i], *b = &bone[BONE_WHEEL_TURNED + i], *c = &bone[BONE_WHEEL_MOUNTED + i];

    if (i < 2) {
        float turn[3] = { rot[0], rot[1], rot[2] };

        if (self->mode == CAR_FRONT_SPREAD)
            turn[0] = turn[1] = 0.0f;
        else if (self->mode == CAR_FRONT_ROTOR)
            turn[1] = 0.0f;
        BuildFrontWheelMatrices(pos, &self->wheel[i], turn, a, b, c);
    } else {
        BuildRearWheelMatrices(pos, &self->wheel[i], rot, a, b, c);
    }
}

/* The left (0) or right (1) knuckle. steer: the front wheel's steering angle, which opens the cover on the
   side it turns to; rotor: the rotor's angle. */
static void PlaceKnuckle(CCarModel *self, int side, float steer, float rotor)
{
    float angle;

    if (self->mode == CAR_FRONT_SPREAD) {
        if (side)
            steer = -steer;
        angle = 0.0f;
        if (!(steer <= 0.0f)) {
            angle = steer * 2.0f;
            if (KNUCKLE_OPEN < angle)
                angle = KNUCKLE_OPEN;
        }
    } else if (self->mode == CAR_FRONT_ROTOR) {
        angle = rotor;
    } else {
        angle = self->steer;
    }
    BuildKnuckleMatrix(&self->pivot[side], &self->knuckle[side], &self->model.bone[BONE_KNUCKLE + side], angle);
}

/* @from 0x01e14c
   Places the model for this tick from its own matrix (the body bone) and wheels: its place in the view, the two
   shadows on the ground, the wheels and the knuckles. */
void CCarModel_PlaceModelWithLights(CCarModel *self, const Mat44 *view, const Vec4 *ground,
                                    const Vec4 *normal, const Vec4 *light)
{
    CModel *m = &self->model;
    Matrix save;
    Vec4 plane;
    int i;

    self->hiddenBits = 0;
    self->inJump = 0;
    StoreTransform(&save);
    PlaceInView(m, view);
    PlaneFromPointNormal(&plane, ground, &normal->x);
    PlaceShadow(m, BONE_SHADOW_LIGHT, &plane, light);
    PlaceShadow(m, BONE_SHADOW_DOWN, &plane, &g_modelDownLight);
    s_wheelScale = &g_modelWheelScale;
    for (i = 0; i < 4; i++)
        PlaceWheel(self, i, &self->wheel[i], &self->wheelRot[i].x);
    for (i = 0; i < 2; i++)
        PlaceKnuckle(self, i, self->wheelRot[i].y, self->wheelRot[i].x);
    CCarModel_ComputeShadowVectors(self);
    LoadTransform(&save);
}

/* @from 0x01e500
   The same with light from above, on the ground the model stands on. */
void CCarModel_PlaceModelDefaultLight(CCarModel *self, const Mat44 *view)
{
    const Mat44 *body = &self->model.bone[BONE_BODY];
    Vec4 ground = v4_make(body->m[3][0], body->m[3][1], body->m[3][2], body->m[3][3]);
    Vec4 up = v4_make(body->m[1][0], body->m[1][1], body->m[1][2], body->m[1][3]);

    CCarModel_PlaceModelWithLights(self, view, &ground, &up, &g_defaultLight);
}

/* The body's matrix from the model's own position and angles. */
static void PlaceBody(CCarModel *self)
{
    Matrix save;

    StoreTransform(&save);
    SetIdentityTransform();
    Translate(self->pos.x, self->pos.y, self->pos.z);
    RotateEulerZYX(self->rot.x, self->rot.y, self->rot.z);
    StoreBone(&self->model.bone[BONE_BODY]);
    LoadTransform(&save);
}

/* @from 0x01e528
   Places the model at its own position and angles. */
void CCarModel_PlaceModelFromBody(CCarModel *self, const Mat44 *view, const Vec4 *ground,
                                  const Vec4 *normal, const Vec4 *light)
{
    PlaceBody(self);
    CCarModel_PlaceModelWithLights(self, view, ground, normal, light);
}

/* @from 0x01e5d0
   The same with light from above. */
void CCarModel_PlaceDefaultLight(CCarModel *self, const Mat44 *view)
{
    PlaceBody(self);
    CCarModel_PlaceModelDefaultLight(self, view);
}

/* @from 0x01e648
   Places the model where a car of the race is, and takes over what the car's state shows: the wheels blur
   with their speed, the brake discs and brake lights glow, the engine glows with its speed and the nitro.
   The ground's point is moved up along the normal, so that the shadow lies above the road. The car counts its
   wheels from the other side: its 1, 0, 3, 2 are the model's 0, 1, 2, 3. */
void CCarModel_PlaceModelFromCar(CCarModel *self, const CCarBufferPSP *car, const Mat44 *view,
                                 Vec4 *ground, const Vec4 *normal, const Vec4 *light)
{
    static const uint8_t carWheel[4] = { 1, 0, 3, 2 };
    CModel *m = &self->model;
    Matrix save;
    Vec4 plane;
    float slip, x;
    int i;

    self->hiddenBits = (uint8_t)car->hidden;
    if ((int8_t)car->hidden != 0)
        return;
    self->inJump = car->jumpEvent != 0;
    self->lightsOn = (int8_t)car->lamp;

    slip = fabsf(car->wheelTurn);
    if (slip < 0.2617994f)
        slip = 0.0f;
    else if (slip < 1.2217306f)
        slip = (slip - 0.2617994f) / 0.9599312f;
    else
        slip = 1.0f;
    slip = slip * 255.0f;
    m->alpha[9] = Level(255.0f - slip);
    m->alpha[10] = Level(slip);
    m->alpha[1] = Level(car->brakeDiscGlow * 255.0f);
    m->alpha[2] = Level(car->brakeDiscGlow * 255.0f);
    x = car->brakeGlow * 255.0f;
    m->alpha[3] = Level(x);
    self->table.bright[0] = x;
    x = car->braking * 255.0f;
    m->alpha[4] = Level(x);
    self->table.bright[1] = x;
    if (self->mode == CAR_FRONT_ROTOR)
        self->wheelTurn = car->wheelTurn * 0.2f;
    if (self->mode == CAR_FRONT_GLOW) {
        float glow = car->rpm;
        float boost = car->boostShare * 255.0f;

        if (glow < -10000.0f)
            glow = 0.0f;
        else if (glow < 14000.0f)
            glow = (glow - -10000.0f) / 24000.0f * 255.0f;
        else
            glow = 255.0f;
        m->alpha[7] = Level(glow < boost ? boost : glow);
        m->alpha[5] = Level(boost);
    }

    StoreTransform(&save);
    m->bone[BONE_BODY] = car->world[0];
    PlaceInView(m, view);
    ground->x += normal->x * 25.0f;
    ground->y += normal->y * 25.0f;
    ground->z += normal->z * 25.0f;
    PlaneFromPointNormal(&plane, ground, &normal->x);
    PlaceShadow(m, BONE_SHADOW_LIGHT, &plane, light);
    PlaceShadow(m, BONE_SHADOW_DOWN, &plane, &g_carDownLight);
    s_wheelScale = &g_carWheelScale;
    for (i = 0; i < 4; i++)
        PlaceWheel(self, i, &car->wheelPos[carWheel[i]], car->wheelRot[carWheel[i]].a);
    for (i = 0; i < 2; i++)
        PlaceKnuckle(self, i, car->wheelRot[carWheel[i]].a[1], -self->wheelAngle);
    CCarModel_ComputeShadowVectors(self);
    LoadTransform(&save);
}

/* @from 0x01ed64
   The body's place in another view (the mirror's), unless the car is out of sight. */
void CCarModel_UpdateWorldMatrix(CCarModel *self, const Mat44 *view)
{
    self->hiddenBits &= 1;
    if (!self->hiddenBits)
        self->model.view = mat44_mul(&self->model.bone[BONE_BODY], view);
}

/* @from 0x01edb8
   The two vectors in m's axes, three rows of two. */
void TransformShadowVectors(float out[6], const Mat44 *m, const Vec3 *u, const Vec3 *v)
{
    Vec3 a = mat44_dir_t(m, *u), b = mat44_dir_t(m, *v);

    out[0] = a.x, out[1] = b.x;
    out[2] = a.y, out[3] = b.y;
    out[4] = a.z, out[5] = b.z;
}

/* @from 0x01edfc
   How the environment picture lies on the car: the view's right and up, turned round, in the body's axes and in
   those of the two knuckles. */
void CCarModel_ComputeShadowVectors(CCarModel *self)
{
    CModel *m = &self->model;
    Vec3 u = v3_make(-m->view.m[0][0], -m->view.m[1][0], -m->view.m[2][0]);
    Vec3 v = v3_make(-m->view.m[0][1], -m->view.m[1][1], -m->view.m[2][1]);
    float *e = m->envMat[0];

    e[0] = u.x, e[1] = v.x;
    e[2] = u.y, e[3] = v.y;
    e[4] = u.z, e[5] = v.z;
    TransformShadowVectors(m->envMat[BONE_KNUCKLE], &m->bone[BONE_KNUCKLE], &u, &v);
    TransformShadowVectors(m->envMat[BONE_KNUCKLE + 1], &m->bone[BONE_KNUCKLE + 1], &u, &v);
}

/* @from 0x01ee78
   Draws the car at its level of detail. */
void CCarModel_Draw(CCarModel *self, int pass, GfxList *l)
{
    self->model.list = l;
    DrawPart(&self->model, self->detail, self, pass);
}

/* @from 0x01ee98
   Draws what comes first of all cars: the shadow. */
void CCarModel_DrawFirstPass(CCarModel *self, int pass, GfxList *l)
{
    self->model.list = l;
    DrawPart(&self->model, self->detail + 4, self, pass);
}

/* @from 0x01eebc
   Draws the car see-through: the ghost. */
void CCarModel_DrawFaded(CCarModel *self, int alpha, int pass, GfxList *l)
{
    self->model.list = l;
    DrawPartFaded(&self->model, self->detail, alpha, self, pass);
}

/* @from 0x01eee4
   The lights a tick on. When they are switched on, pop-up lights first open; when off, everything dims and
   they close once dark. The levels go to the model's parts and to the light trails, which fade by a tick.
   A rotor turns towards the speed the wheels ask for, wrapped so that it never seems to stand. */
void CCarModel_StepLights(CCarModel *self)
{
    CModel *m = &self->model;
    float x;

    if (self->lightsOn) {
        int open = 1;

        self->lampLevel = LightRiseFifth(self->lampLevel);
        if (self->steerMax != 0.0f) {
            self->steer = self->steer + DEGREE;
            if (self->steerMax <= self->steer)
                self->steer = self->steerMax;
            else
                open = 0;
        }
        if (open) {
            self->headLightLevel = LightRiseFifth(self->headLightLevel);
            self->headLightBright = LightBrighten(self->headLightBright);
        }
    } else {
        self->lampLevel = LightFallFifth(self->lampLevel);
        self->headLightLevel = LightFadeTenth(self->headLightLevel);
        self->headLightBright = LightDim(self->headLightBright);
        x = self->headLightFlag ? self->headLightBright : self->headLightLevel;
        if (x == 0.0f && self->steerMax != 0.0f) {
            self->steer = self->steer - DEGREE;
            if (self->steer < 0.0f)
                self->steer = 0.0f;
        }
    }
    x = self->lampLevel * 255.0f;
    m->alpha[5] = Level(x);
    self->table.bright[2] = x;
    x = self->headLightLevel * 255.0f;
    m->alpha[7] = Level(x);
    self->table.bright[4] = x;
    x = self->headLightBright * 255.0f;
    m->alpha[8] = Level(x);
    self->table.bright[5] = x;
    m->alpha[6] = self->lightsOn ? 255 : 0;
    self->table.bright[3] = self->lightsOn ? 255.0f : 0.0f;
    FadeLights(&self->table);

    if (self->mode == CAR_FRONT_ROTOR) {
        float target = 0.06981317f;                     /* 4 degrees a tick */
        float speed = self->wheelTurn;

        if (!(speed < target)) {
            if (speed < 0.34906587f) {                  /* 20 */
                target = speed;
            } else {
                target = speed - 0.34906587f;
                target = (float)rr_fmod(target, 0.34906587f) + 0.34906587f;
            }
        }
        if (self->wheelSpeed < target)
            self->wheelSpeed = self->wheelSpeed + 0.0034906587f;
        else if (target < self->wheelSpeed)
            self->wheelSpeed = self->wheelSpeed - (target < 0.34906587f ? 0.0069813174f : 0.0034906587f);
        self->wheelAngle = self->wheelAngle + self->wheelSpeed;
        if (6.2831855f < self->wheelAngle)
            self->wheelAngle = self->wheelAngle - 6.2831855f;
    }
}

/* @from 0x01f234
   The picture the paint reflects. */
void CCarModel_SetTexture(CCarModel *self, uint32_t texId)
{
    self->model.envTex = FindTextureInfo(texId);
}

/* @from 0x01f264
   Prepares the flares of a view: its projection, with depths as the depth buffer has them (1 near, 0 far)
   instead of -1 to 1, and where its middle and edges are. */
void BeginFlarePass(CView *view, GfxList *l)
{
    Matrix proj = view->proj;

    LoadTransform(&proj);
    g_transform.m[2][2] = g_transform.m[2][2] * -0.5f + g_transform.m[2][3] * 0.5f;
    g_transform.m[3][2] = g_transform.m[3][2] * -0.5f;
    if (view->ownFrame) {
        g_flareHalfWidth = (float)(view->w / 2);
        g_flareHalfHeight = (float)(view->h / 2);
        s_flareCentreX = fabsf(g_flareHalfWidth);
        s_flareCentreY = g_flareHalfHeight;
        s_flareScale = 1.0f;
    } else {
        const RrView *win = rr_view();

        g_flareHalfWidth = view->w < 0 ? win->w * -0.5f : win->w * 0.5f;
        g_flareHalfHeight = win->h * 0.5f;
        s_flareCentreX = win->x0 + win->w * 0.5f;
        s_flareCentreY = win->y0 + win->h * 0.5f;
        s_flareScale = win->ky;
    }
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    WriteDitherAlternating(l);
}

static float *SightOf(const CCarModel *car, int pass)
{
    FlareSight *s;
    int i;

    for (i = 0; i < RR_COUNT(s_sight); i++)
        if (s_sight[i].car == car && s_sight[i].pass == pass)
            return s_sight[i].share;
    s = &s_sight[s_nextSight];
    s_nextSight = (s_nextSight + 1) % RR_COUNT(s_sight);
    s->car = car;
    s->pass = pass;
    s->share[0] = s->share[1] = 0.0f;
    return s->share;
}

/* A strength 0 to 1 as a byte. */
static uint8_t Strength(float x)
{
    return (uint8_t)rr_clampi(rr_f2i(x * 256.0f), 0, 255);
}

/* The car's light colour at a flare's strength. */
static GfxColor FlareColour(const CCarModel *self, uint32_t s)
{
    return (s * self->col[0] / 255) | (s * self->col[1] / 255) << 8 | (s * self->col[2] / 255) << 16;
}

/* One shape: a fan from its middle, as strong as the lamp can be seen, to a rim that is clear. */
static void DrawFlare(float x, float y, GfxColor colour, uint32_t alpha, const Vec2 *shape, float size, GfxList *l)
{
    GfxVtx *v = gfx_vtx(14);
    int i;

    memset(v, 0, 14 * sizeof *v);
    v[0].x = x;
    v[0].y = y;
    v[0].color = colour | alpha << 24;
    for (i = 0; i < 13; i++) {
        v[i + 1].x = x + shape[i].x * size;
        v[i + 1].y = y + shape[i].y * size;
        v[i + 1].color = colour;
    }
    gfx_draw_2d(l, GFX_TRIANGLE_FAN, GFX_V_COLOR, v, 14);
}

/* @from 0x01f2f0
   The flares of a car's two head lights: a star that grows as the light turns to the camera, and a disc that
   shows only when it looks straight into it. Their size goes by the distance. How much of the lamp
   is hidden is measured on the screen and dims the flare, a tick or two late. */
void CCarModel_DrawHeadLightFlares(CCarModel *self, int pass, GfxList *l)
{
    const Mat44 *place = &self->model.view;
    const Vec3 axis = v3_make(place->m[2][0], place->m[2][1], place->m[2][2]);
    FlareLook *look = &g_flareLook;
    FlareLevels level;
    float *share;
    int k;

    look->small = self->headLightFlag ? self->headLightBright : self->headLightLevel;
    if (!(place->m[2][2] < 0.0f) || !(0.0f < look->small))
        return;
    look->large = look->small * 0.8f;
    share = SightOf(self, pass);
    for (k = 0; k < 2; k++) {
        Vec3 p = mat44_point(place, v3_from4(self->light[k]));
        float facing = v3_dot(axis, v3_norm(p)) * look->small;
        float f = facing * facing, near, size, x, y, z;
        uint32_t alpha;
        ViewPos at;
        Vec4 q;

        f *= f;
        f *= f;
        level.small[k] = Strength(rr_sat0(facing * (k ? look->gain : look->sharpness)) * look->large);
        level.large[k] = Strength(rr_sat0(f));
        /* turned away from the camera: nothing of the lamp has been measured */
        if (level.small[k] == 0)
            continue;

        near = rr_rcp(-p.z);
        q = mat44_vec4(&g_transform, v4_make(p.x, p.y, p.z + 100.0f, 1.0f));
        x = q.x * near * g_flareHalfWidth + s_flareCentreX;
        y = s_flareCentreY - q.y * near * g_flareHalfHeight;
        z = q.z * rr_rcp(q.w);
        size = g_transform.m[1][1] * self->flareSize * near * s_flareScale;
        /* a wide window can have a lamp beside the camera, a little behind it, still turned towards it */
        if (!(p.z < 0.0f)) {
            share[k] = 0.0f;
            continue;
        }
        at.x = (int16_t)rr_clampi(rr_f2i(floorf(x)), INT16_MIN, INT16_MAX);
        at.y = (int16_t)rr_clampi(rr_f2i(floorf(y)), INT16_MIN, INT16_MAX);
        at.z = (uint16_t)rr_clampi(rr_f2i(z * 65535.0f), 0, 65535);
        WriteScreenSampleSum(&at, 0, &share[k], l);     /* 0 at once outside the window */
        alpha = (uint32_t)rr_f2i(rr_sat0(share[k]) * 128.0f);
        if (alpha == 0)
            continue;
        gfx_blend(l, GFX_OP_ADD, GFX_F_2SRC_ALPHA, GFX_F_FIX, 0, 0xffffff);
        gfx_enable(l, GFX_BLEND);
        gfx_disable(l, GFX_DEPTH_TEST);
        gfx_depth_write(l, 0);
        gfx_disable(l, GFX_TEXTURE);
        gfx_object(l, self, ModelObjectPart(pass, CAR_OBJ_FLARE + k * 2));
        DrawFlare(x, y, FlareColour(self, level.small[k]), alpha, g_flareStarOutline, size, l);
        if (level.large[k] > 0) {
            gfx_object(l, self, ModelObjectPart(pass, CAR_OBJ_FLARE + k * 2 + 1));
            DrawFlare(x, y, FlareColour(self, level.large[k]), alpha, g_flareCircleOutline, size, l);
        }
    }
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_depth_write(l, 1);
}

/* @from 0x01f9a0
   The flares are done. */
void EndFlarePass(GfxList *l)
{
    gfx_object(l, NULL, 0);
    WriteDither(l);
}

/* @from 0x01f9bc */
uint8_t GetBodyColourRed(int i)
{
    return g_bodyColours[i][0];
}

/* @from 0x01f9d8 */
uint8_t GetBodyColourGreen(int i)
{
    return g_bodyColours[i][1];
}

/* @from 0x01f9f4 */
uint8_t GetBodyColourBlue(int i)
{
    return g_bodyColours[i][2];
}

/* @from 0x01fa10 */
uint32_t GetBodyColourPacked(int i)
{
    return GFX_RGBA(GetBodyColourRed(i), GetBodyColourGreen(i), GetBodyColourBlue(i), 0);
}

/* @from 0x01fa70 */
uint8_t LightColourRed(int i)
{
    return g_lightColours[i].r;
}

/* @from 0x01fa90 */
uint8_t LightColourGreen(int i)
{
    return g_lightColours[i].g;
}

/* @from 0x01fab0 */
uint8_t LightColourBlue(int i)
{
    return g_lightColours[i].b;
}

/* @from 0x01fad0 */
uint32_t GetLightColourPacked(int i)
{
    return GFX_RGBA(LightColourRed(i), LightColourGreen(i), LightColourBlue(i), 0);
}

/* @from 0x01fb30 */
uint32_t LightColour24(void)
{
    return GetLightColourPacked(24);
}

/* @from 0x01fb4c */
uint32_t LightColour25(void)
{
    return GetLightColourPacked(25);
}

/* @from 0x01fb68 0x0201b4
   The rims of the two flare shapes, a point every 30 degrees and the first once more to close them: a star
   of six rays and a disc. */
void InitFlareOutlines(void)
{
    static const float angle[13] = {
        0.0f, 0.5235988f, 1.0471976f, 1.5707964f, 2.0943952f, 2.617994f, 3.1415927f,
        3.6651917f, 4.1887903f, 4.712389f, 5.235988f, 5.759587f, 6.2831855f
    };
    int i;

    for (i = 0; i < 13; i++) {
        float c = rr_cosf(angle[i]) * 0.5f, s = rr_sinf(angle[i]) * 0.5f;

        g_flareStarOutline[i].x = i & 1 ? c : c * 0.15f;
        g_flareStarOutline[i].y = i & 1 ? s : s * 0.15f;
        g_flareCircleOutline[i].x = c * 9.0f / 15.0f;
        g_flareCircleOutline[i].y = s * 9.0f / 15.0f;
    }
}

/* @from 0x0201d4
   A new car: no lights, no trails, the wheels straight. */
void CCarModel_Init(CCarModel *self)
{
    memset(self, 0, sizeof *self);
    CModel_Init(&self->model);
}

/* @from 0x0202b4
   A new model: everything at the origin, body and wheels in full, white. */
void CModel_Init(CModel *self)
{
    const Mat44 identity = mat44_identity();
    int i;

    memset(self, 0, sizeof *self);
    self->view = identity;
    self->lightSpace = identity;
    for (i = 0; i < MODEL_BONES; i++)
        self->bone[i] = identity;
    self->alpha[0] = 255;
    self->alpha[9] = 255;
    self->alpha[11] = 128;
    for (i = 0; i < 4; i++)
        self->colour[i] = 0xffffff;
    self->ownColour = 0x80000000;
    self->envAlpha = 255;
    self->depthCentre = MODEL_DEPTH_CENTRE;
    self->envColour = 0xffffff;
    for (i = 0; i < 2; i++)
        self->lightDir[i].y = 1.0f;
    self->lights = 1;
}

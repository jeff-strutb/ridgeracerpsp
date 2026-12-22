/* The car model (retail 0x01dbc4 to 0x02048c): a car's body as the race draws it. It reads the
   car's model header (wheel positions, light positions, body colours), places the body and
   its four wheels every frame from the car's physics state (steering, suspension, wheel spin),
   keeps the brake, head and tail light levels, and draws the light flares. Most of the matrix
   work runs on the vector unit, through the matrix stack helpers at 0x028188 to 0x028eb4.
   The file's static data (two circles of flare offsets), its startup entry and the model's
   inline constructors close the object file (0x0201b4 to 0x02048c). */

#include <math.h>

extern "C" {
int SetupPalettes(void *res, int a, int b);
void PaintBody(void *res, int r, int g, int b);
void ApplyPalettes(void *res);
void ReleasePalettes(void *res);
void ResetLights(void *g);
void FadeLights(void *res);
int SetupModel(void *model);
void DrawPart(void *model, int anim);
void DrawPartFaded(void *model, int anim, int arg);
int FindTextureInfo(int);
void StoreTransform(void *m) __asm__("_Z14StoreTransformP6Matrix");
void LoadTransform(void *m) __asm__("_Z13LoadTransformPK6Matrix");
void PlaneFromPointNormal(void *out, void *pos, void *vel);
void ApplyShadowProjection(void *a, void *b);
void MultiplyTransform(void *m);
void SetIdentityTransform(void);
void Translate(float x, float y, float z);
void RotateEulerZYX(float x, float y, float z);
unsigned int *WriteDitherAlternating(unsigned int *p);
void WriteDither(void);
unsigned int *WriteScreenSampleSum(short *pos, int a, unsigned int *list);
void *AllocFrameData(int size) __asm__("_Z14AllocFrameDataj");
}

/* A vector of four floats. */
struct Vec4 {
    float x, y, z, w;
};

/* A 4x4 matrix. */
struct Mat {
    void Identity()
    {
        m[0] = 1.0f;
        m[1] = 0;
        m[2] = 0;
        m[3] = 0;
        m[4] = 0;
        m[5] = 1.0f;
        m[6] = 0;
        m[7] = 0;
        m[8] = 0;
        m[9] = 0;
        m[10] = 1.0f;
        m[11] = 0;
        m[12] = 0;
        m[13] = 0;
        m[14] = 0;
        m[15] = 1.0f;
    }
    float m[16];
};

/* Sets a matrix member to the identity, written out in place. */
#define SET_IDENTITY(M)                                                                    \
    do {                                                                                   \
        M.m[0] = 1.0f;                                                                     \
        M.m[1] = 0;                                                                        \
        M.m[2] = 0;                                                                        \
        M.m[3] = 0;                                                                        \
        M.m[4] = 0;                                                                        \
        M.m[5] = 1.0f;                                                                     \
        M.m[6] = 0;                                                                        \
        M.m[7] = 0;                                                                        \
        M.m[8] = 0;                                                                        \
        M.m[9] = 0;                                                                        \
        M.m[10] = 1.0f;                                                                    \
        M.m[11] = 0;                                                                       \
        M.m[12] = 0;                                                                       \
        M.m[13] = 0;                                                                       \
        M.m[14] = 0;                                                                       \
        M.m[15] = 1.0f;                                                                    \
    } while (0)


/* One row of the model's animation table (80 bytes); its sixteen values start at zero. */
struct AnimRow {
    void Clear()
    {
        v[0] = 0;
        v[1] = 0;
        v[2] = 0;
        v[3] = 0;
        v[4] = 0;
        v[5] = 0;
        v[6] = 0;
        v[7] = 0;
        v[8] = 0;
        v[9] = 0;
        v[10] = 0;
        v[11] = 0;
        v[12] = 0;
        v[13] = 0;
        v[14] = 0;
        v[15] = 0;
    }
    int v[16];
    int p64[4];
};

/* The resource the model draws with (16 bytes). */
struct CResource {
    CResource() : clearedAtStart0(0) {}
    int clearedAtStart0;
    int p4[3];
};

/* The model's animation table: whether it is on, and eight rows. */
struct CAnimTable {
    CAnimTable() : on(0)
    {
        for (int i = 0; i < 8; i++)
            rows[i].Clear();
    }
    int on;
    int p4[3];
    AnimRow rows[8];
};

/* The car model header in the model data. */
struct CModelHeader {
    char p0[6];
    short angle;
    char p8[32];
    int extraTable;
    float wheelbase;
    float frontTrack;
    float frontRadius;
    float unread56;
    float rearTrack;
    float rearRadius;
    float unread68;
    float axle[3];
    float knuckle[3];
    char p96[32];
    float light[3];
    float flareWidth;
    unsigned char flareColour[3];
    unsigned char npipes;
    unsigned char colour[3][4];
    unsigned int colour2[3];
    unsigned char envAlpha[3];
    signed char flags;
};

/* The model as the renderer sees it (1712 bytes). */
struct CModel {
    CModel()
    {
        data = 0;
        texSet = 0;
        texture = 0;
        SET_IDENTITY(world);
        SET_IDENTITY(inverse);
        for (int k = 0; k < 17; k++)
            SET_IDENTITY(part[k]);
        for (int i = 0; i < 15; i++)
            for (int j = 0; j < 6; j++)
                envMat[i][j] = 0;
        for (int n = 0; n < 12; n++)
            level[n] = 0;
        int i;
        level[0] = 255;
        level[9] = 255;
        colour[0] = 0xffffff;
        colour[1] = 0xffffff;
        level[11] = 128;
        alphaCmd = 0x80000000;
        envAlpha = 255;
        boneCmd = 0x4746fffe;
        colour[2] = 0xffffff;
        colour[3] = 0xffffff;
        envColour = 0xffffff;
        for (i = 0; i < 2; i++) {
            lightDir[i].x = 0;
            lightDir[i].y = 1.0f;
            lightDir[i].z = 0;
            lightAmbient[i] = 0;
            lightDiffuse[i] = 0;
            lightSpecular[i] = 0;
        }
        lights = 1;
        culled = 0;
    }
    void SetLevel(int i, unsigned int v) { level[i] = v; }
    CModelHeader *data;
    int list;
    int texSet;
    int texture;
    Mat world;
    Mat inverse;
    Mat part[17];
    float envMat[15][6];
    unsigned char level[12];
    unsigned int colour[4];
    unsigned char envAlpha;
    unsigned int alphaCmd;
    unsigned int boneCmd;
    unsigned int envColour;
    int p1636[3];
    Vec4 lightDir[2];
    int lightAmbient[2];
    int lightDiffuse[2];
    int lightSpecular[2];
    short culled;
    unsigned char lights;
    unsigned char p1707[5];
};

/* A car's physics state, as far as the model reads it. */
struct CCarState {
    char p0[128];
    int hidden;
    char p132[124];
    Vec4 wheelPos[4];
    char p320[64];
    Vec4 wheelRot[4];
    char p448[128];
    Mat world;
    char p640[1088];
    float brakeDiscGlow;
    float brakeDiscGlowLow;
    float brakeGlow;
    float braking;
    char p1744[12];
    float rpm;
    char p1760[32];
    float boostShare;
    int jumpEvent;
    char p1800[312];
    int lamp;
    float wheelTurn;

    /* A wheel's place and rotation. */
    Vec4 *WheelPos(int i) { return &wheelPos[i]; }
    Vec4 *WheelRot(int i) { return &wheelRot[i]; }
};

class CCarModel {
public:
    CCarModel()
    {
        rot.z = 0;
        rot.y = 0;
        rot.x = 0;
        for (int i = 0; i < 4; i++) {
            wheelRot[i].z = 0;
            wheelRot[i].y = 0;
            wheelRot[i].x = 0;
        }
        steer = 0;
        wheelSpeed = 0;
        wheelTurn = 0;
        wheelAngle = 0;
        headLightFlag = 0;
        lightsOn = 0;
        headLightLevel = 0;
        lampLevel = 0;
        headLightBright = 0;
        detail = 0;
        hiddenBits = 0;
        inJump = 0;
    }
    int SetupCarModel(CModelHeader *data, int a, int b, int colour);
    void Release();
    void PlaceModelWithLights(Mat *world, void *pos, void *vel, void *c);
    void PlaceModelDefaultLight(Mat *world);
    void PlaceModelFromBody(Mat *world, void *pos, void *vel, void *c);
    void PlaceDefaultLight(Mat *world);
    void PlaceModelFromCar(CCarState *s, Mat *world, Vec4 *pos, Vec4 *vel, void *c);
    void UpdateWorldMatrix(Mat *world);
    void ComputeShadowVectors();
    void Draw();
    void DrawFirstPass();
    void DrawFaded(int arg);
    void StepLights();
    void SetTexture(int a);
    unsigned int *BeginFlarePass(unsigned int *p);
    unsigned int *DrawHeadLightFlares(unsigned int *list);
    /* The matrix of one of the model's parts. */
    Mat *Part(int i) { return &model.part[i]; }
    /* The car's light colour scaled by a flare's strength (0 to 255). */
    unsigned int FlareColour(unsigned int s)
    {
        return (s * col[0] / 255) | (s * col[1] / 255) << 8 | (s * col[2] / 255) << 16;
    }

    Vec4 pos;
    Vec4 rot;
    Vec4 wheel[4];
    Vec4 light[2];
    Vec4 pivot[2];
    Vec4 knuckle[2];
    float steerMax;
    float steer;
    float wheelTurn;
    float wheelSpeed;
    float wheelAngle;
    int p212[3];
    Vec4 wheelRot[4];
    CModel model;
    CResource res;
    CAnimTable table;
    float brakeGlowLevel;
    float brakeLightLevel;
    float light5Level;
    float light6Level;
    float light7Level;
    float light8Level;
    float unread2696;
    float unread2700;
    float lampLevel;
    float headLightLevel;
    float headLightBright;
    float flareSize;
    unsigned char col[3];
    signed char headLightFlag;
    signed char mode;
    signed char lightsOn;
    signed char detail;
    unsigned char hiddenBits;
    unsigned char inJump;
    char p2729[7];
};
typedef char CCarModelSize[sizeof(CCarModel) == 2736 ? 1 : -1];
typedef char CModelSize[sizeof(CModel) == 1712 ? 1 : -1];

float LightRiseFifth(float x);
float LightFallFifth(float x);
float LightFadeTenth(float x);
float LightBrighten(float x);
float LightDim(float x);
void BuildFrontWheelMatrices(Vec4 *pos, Vec4 *at, const void *rot, Mat *a, Mat *b, Mat *c);
void BuildRearWheelMatrices(Vec4 *pos, Vec4 *at, const void *rot, Mat *a, Mat *b, Mat *c);
void BuildKnuckleMatrix(Vec4 *pivot, Vec4 *at, Mat *out, float angle);
void TransformShadowVectors(float *out, Mat *m);

extern Vec4 g_modelDownLight;
extern Vec4 g_modelWheelScale;
extern float g_defaultLight[];
extern Vec4 g_carDownLight;
extern Vec4 g_carWheelScale;
extern float g_flareLook[];
extern unsigned char g_bodyColours[][3];
struct CColour12 {
    unsigned char r;
    char p1[3];
    unsigned char g;
    char p5[3];
    unsigned char b;
    char p9[3];
};
extern CColour12 g_lightColours[];
unsigned char GetBodyColourRed(int i);
unsigned char GetBodyColourGreen(int i);
unsigned char GetBodyColourBlue(int i);
unsigned char LightColourRed(int i);
unsigned char LightColourGreen(int i);
unsigned char LightColourBlue(int i);
unsigned int GetLightColourPacked(int i);
int g_flareHalfWidth;
int g_flareHalfHeight;

/* A flare's outline offset. */
struct FlarePoint {
    float x;
    float y;
};
extern FlarePoint g_flareStarOutline[13];
extern FlarePoint g_flareCircleOutline[13];

/* @implements 0x01dbc4 us SetupCarModel
   WHAT IT DOES: Sets the model up from its model data: the resource it draws with, the wheel,
   light and axle positions (halved, mirrored left to right, then scaled from model units),
   the steering limit, the body colour (one of the car's colour sets) and the light flags.
   Returns 0 if the resource or the model data cannot be set up. */
int CCarModel::SetupCarModel(CModelHeader *data, int a, int b, int colour)
{
    CCarModel tmp;

    if (!SetupPalettes(&res, a, b))
        return 0;
    model.data = data;
    CModel *m = &model;
    if (!SetupModel(m))
        return 0;
    table.on = model.data->extraTable;
    ResetLights(&table);
    CModelHeader *h = model.data;
    float hw = h->wheelbase;
    float fx = h->frontTrack;
    float rx = h->rearTrack;
    float wz = -hw * 0.5f;
    float hz = hw * 0.5f;
    float w0x = -fx * 0.5f;
    float w1x = fx * 0.5f;
    float w2x = -rx * 0.5f;
    float w3x = rx * 0.5f;
    float fy = h->frontRadius;
    float ry = h->rearRadius;
    wheel[0].x = w0x;
    wheel[0].y = fy;
    wheel[0].z = wz;
    wheel[1].x = w1x;
    wheel[1].y = fy;
    wheel[1].z = wz;
    wheel[2].x = w2x;
    wheel[2].y = ry;
    wheel[2].z = hz;
    wheel[3].x = w3x;
    wheel[3].y = ry;
    wheel[3].z = hz;
    float lx = h->light[0];
    float ly = h->light[1];
    float lz = h->light[2];
    light[0].x = lx;
    light[0].y = ly;
    light[0].z = lz;
    light[1].x = -lx;
    light[1].y = ly;
    light[1].z = lz;
    flareSize = h->flareWidth * 0.5f * 136.0f;
    col[0] = h->flareColour[0];
    col[1] = h->flareColour[1];
    col[2] = h->flareColour[2];
    float ax = h->axle[0];
    float ay = h->axle[1];
    float az = h->axle[2];
    pivot[0].x = ax;
    pivot[0].y = ay;
    pivot[0].z = az;
    pivot[1].x = -ax;
    pivot[1].y = ay;
    pivot[1].z = az;
    float kx = h->knuckle[0];
    float ky = h->knuckle[1];
    float kz = h->knuckle[2];
    knuckle[0].x = kx;
    knuckle[0].y = ky;
    knuckle[0].z = kz;
    knuckle[1].x = kx;
    knuckle[1].y = -ky;
    knuckle[1].z = -kz;
    steerMax = h->angle * 3.1415927f / 180.0f;
    steer = 0.0f;
    wheel[0].x = w0x * 0.00024414062f;
    wheel[0].y = fy * 0.00024414062f;
    wheel[0].z = wz * 0.00024414062f;
    wheel[1].x = w1x * 0.00024414062f;
    wheel[1].y = fy * 0.00024414062f;
    wheel[1].z = wz * 0.00024414062f;
    wheel[2].x = w2x * 0.00024414062f;
    wheel[2].y = ry * 0.00024414062f;
    wheel[2].z = hz * 0.00024414062f;
    wheel[3].x = w3x * 0.00024414062f;
    wheel[3].y = ry * 0.00024414062f;
    wheel[3].z = hz * 0.00024414062f;
    pivot[0].x = ax * 0.00024414062f;
    pivot[0].y = ay * 0.00024414062f;
    pivot[0].z = az * 0.00024414062f;
    pivot[1].x = -ax * 0.00024414062f;
    pivot[1].y = ay * 0.00024414062f;
    pivot[1].z = az * 0.00024414062f;
    headLightFlag = h->flags & 1;
    mode = (h->flags >> 1) & 3;
    PaintBody(&res, h->colour[colour][0], h->colour[colour][1], h->colour[colour][2]);
    ApplyPalettes(&res);
    CModelHeader *d = model.data;
    m->colour[3] = m->colour[2] = d->colour2[colour] & 0xffffff;
    unsigned int v = d->colour[colour][3];
    m->colour[0] = v | v << 8 | v << 16;
    v = d->colour2[colour] >> 24;
    m->colour[1] = v | v << 8 | v << 16;
    unsigned char *mc = &d->envAlpha[colour];
    m->envAlpha = *mc;
    m->texSet = colour;
    return 1;
}

/* @implements 0x01dee4 us _ZN9CCarModel7ReleaseEv
   WHAT IT DOES: Releases the model's resource and switches its animation table off. */
void CCarModel::Release()
{
    ReleasePalettes(&res);
    table.on = 0;
    ResetLights(&table);
}

/* @implements 0x01df1c us LightRiseFifth
   WHAT IT DOES: Moves a light level a fifth of the way up towards full. */
float LightRiseFifth(float x)
{
    return x + 0.2f - x * 0.2f;
}

/* @implements 0x01df34 us LightFallFifth
   WHAT IT DOES: Moves a light level a fifth of the way down towards off. */
float LightFallFifth(float x)
{
    return x - x * 0.2f;
}

/* @implements 0x01df48 us LightFadeTenth
   WHAT IT DOES: Fades a light level down by a tenth (twice), switching it off once it drops
   below a tenth. */
float LightFadeTenth(float x)
{
    x = x - x * 0.1f;
    if (x < 0.1f)
        x = 0.0f;
    return x - x * 0.1f;
}

/* @implements 0x01df78 us LightBrighten
   WHAT IT DOES: Brightens a light level: slowly while below 0.8 (jumping to 0.8 once past
   0.05), faster above it, up to full. */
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

/* @implements 0x01dfd8 us LightDim
   WHAT IT DOES: Dims a light level: down to 0.2 at once, then by 0.02 a frame, off below a
   tenth. */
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

/* @implements 0x01e028 us BuildFrontWheelMatrices
   WHAT IT DOES: Builds a front wheel's three matrices on the vector unit: its position (the
   physics wheel position scaled by the model scale), its steering and spin rotations, and the
   combined placement of the wheel at its mounting point. */
void BuildFrontWheelMatrices(Vec4 *pos, Vec4 *at, const void *rot, Mat *a, Mat *b, Mat *c)
{
    __asm__ volatile(
        "lv.q C030.q, 0(%0)\n"
        "\tvscl.t C430.t, C030.t, S000.s\n"
        "\tlv.q C030.q, 0(%1)\n"
        "\tlv.q C020.q, 0(%2)\n"
        "\tvscl.t C020.t, C020.t, S001.s\n"
        "\tvmidt.q M300.q\n"
        "\tvrot.t C310.t, S020.s, [0, c, s]\n"
        "\tvrot.t C320.t, S020.s, [0, -s, c]\n"
        "\tvmidt.q M200.q\n"
        "\tvrot.t C200.t, S021.s, [c, 0, -s]\n"
        "\tvrot.t C220.t, S021.s, [s, 0, c]\n"
        "\tvmmul.t M100.t, M200.t, M300.t\n"
        "\tvzero.t R103.t\n"
        "\tsv.q C200.q, 0(%3)\n"
        "\tsv.q C210.q, 16(%3)\n"
        "\tsv.q C220.q, 32(%3)\n"
        "\tsv.q C430.q, 48(%3)\n"
        "\tsv.q C100.q, 0(%4)\n"
        "\tsv.q C110.q, 16(%4)\n"
        "\tsv.q C120.q, 32(%4)\n"
        "\tsv.q C430.q, 48(%4)\n"
        "\tsv.q C300.q, 0(%5)\n"
        "\tsv.q C310.q, 16(%5)\n"
        "\tsv.q C320.q, 32(%5)\n"
        "\tsv.q C030.q, 48(%5)\n"
        "1:"
        : : "r"(pos), "r"(at), "r"(rot), "r"(a), "r"(b), "r"(c) : "memory");
}

/* @implements 0x01e094 us BuildRearWheelMatrices
   WHAT IT DOES: Builds a rear wheel's three matrices on the vector unit: its position, its
   spin rotation, and its placement at the mounting point (rear wheels do not steer). */
void BuildRearWheelMatrices(Vec4 *pos, Vec4 *at, const void *rot, Mat *a, Mat *b, Mat *c)
{
    __asm__ volatile(
        "lv.q C030.q, 0(%0)\n"
        "\tvscl.t C430.t, C030.t, S000.s\n"
        "\tlv.q C030.q, 0(%1)\n"
        "\tlv.q C020.q, 0(%2)\n"
        "\tvscl.t C020.t, C020.t, S001.s\n"
        "\tvmidt.q M300.q\n"
        "\tvrot.t C310.t, S020.s, [0, c, s]\n"
        "\tvrot.t C320.t, S020.s, [0, -s, c]\n"
        "\tsv.q C400.q, 0(%3)\n"
        "\tsv.q C410.q, 16(%3)\n"
        "\tsv.q C420.q, 32(%3)\n"
        "\tsv.q C430.q, 48(%3)\n"
        "\tsv.q C300.q, 0(%4)\n"
        "\tsv.q C310.q, 16(%4)\n"
        "\tsv.q C320.q, 32(%4)\n"
        "\tsv.q C430.q, 48(%4)\n"
        "\tsv.q C300.q, 0(%5)\n"
        "\tsv.q C310.q, 16(%5)\n"
        "\tsv.q C320.q, 32(%5)\n"
        "\tsv.q C030.q, 48(%5)\n"
        "1:"
        : : "r"(pos), "r"(at), "r"(rot), "r"(a), "r"(b), "r"(c) : "memory");
}

/* @implements 0x01e0ec us BuildKnuckleMatrix
   WHAT IT DOES: Builds the matrix of a steering knuckle on the vector unit: the pivot's
   rotations, then the steering angle (added to the knuckle's own angle), placed at the
   pivot. */
void BuildKnuckleMatrix(Vec4 *pivot, Vec4 *at, Mat *out, float angle)
{
    __asm__ volatile(
        "lv.q C430.q, 0(%0)\n"
        "\tlv.q C020.q, 0(%1)\n"
        "\tlv.s S030.s, %3\n"
        "\tvadd.s S020.s, S020.s, S030.s\n"
        "\tvscl.t C020.t, C020.t, S001.s\n"
        "\tvmidt.q M300.q\n"
        "\tvmidt.q M200.q\n"
        "\tvrot.t C300.t, S022.s, [c, s, 0]\n"
        "\tvrot.t C310.t, S022.s, [-s, c, 0]\n"
        "\tvrot.t C200.t, S021.s, [c, 0, -s]\n"
        "\tvrot.t C220.t, S021.s, [s, 0, c]\n"
        "\tvmmul.t M100.t, M300.t, M200.t\n"
        "\tvmidt.q M200.q\n"
        "\tvrot.t C210.t, S020.s, [0, c, s]\n"
        "\tvrot.t C220.t, S020.s, [0, -s, c]\n"
        "\tvmmul.t M300.t, M100.t, M200.t\n"
        "\tsv.q C300.q, 0(%2)\n"
        "\tsv.q C310.q, 16(%2)\n"
        "\tsv.q C320.q, 32(%2)\n"
        "\tsv.q C430.q, 48(%2)"
        : : "r"(pivot), "r"(at), "r"(out), "m"(angle) : "memory");
}

/* The model scale on the vector unit (model units per world unit). */
static const float kFlareSize = -0.5f;
static const float kFlareDepth = 0.5f;
static const float kModelScale = 0.00024414062f;

/* The depth bias added before projecting a flare. */
static const float kFlareDepthScale = 100.0f;

/* How far ahead along the velocity the lights are placed. */
static const float kLightLead = 25.0f;

/* Vector unit helpers. The matrix in M300 is the one being built; M200 and M100 are scratch.
   The statements take their pointers as in and out operands, so nothing after one of them
   reuses the pointer: retail forms every matrix address again for the calls that follow. */
static inline void VLoadM300(const Mat *m)
{
    __asm__ volatile(
        "lv.q C300.q, 0(%0)\n"
        "\tlv.q C310.q, 16(%0)\n"
        "\tlv.q C320.q, 32(%0)\n"
        "\tlv.q C330.q, 48(%0)"
        : "+r"(m) : : "memory");
}

/* Copies a matrix, leaving it in M300. */
static inline void VCopyM300(Mat *out, const Mat *m)
{
    __asm__ volatile(
        "lv.q C300.q, 0(%1)\n"
        "\tlv.q C310.q, 16(%1)\n"
        "\tlv.q C320.q, 32(%1)\n"
        "\tlv.q C330.q, 48(%1)\n"
        "\tsv.q C300.q, 0(%0)\n"
        "\tsv.q C310.q, 16(%0)\n"
        "\tsv.q C320.q, 32(%0)\n"
        "\tsv.q C330.q, 48(%0)"
        : "+r"(out), "+r"(m) : : "memory");
}

/* Multiplies the given matrix by M300 and stores the product. */
static inline void VMulStore(const Mat *a, Mat *out)
{
    __asm__ volatile(
        "lv.q C200.q, 0(%0)\n"
        "\tlv.q C210.q, 16(%0)\n"
        "\tlv.q C220.q, 32(%0)\n"
        "\tlv.q C230.q, 48(%0)\n"
        "\tvmmul.q M100.q, M200.q, M300.q\n"
        "\tsv.q C100.q, 0(%1)\n"
        "\tsv.q C110.q, 16(%1)\n"
        "\tsv.q C120.q, 32(%1)\n"
        "\tsv.q C130.q, 48(%1)"
        : "+r"(a), "+r"(out) : : "memory");
}

/* Stores the inverse of the rigid matrix M300 (transposed rotation, moved translation). */
static inline void VStoreInverse(Mat *out)
{
    __asm__ volatile(
        "vmmov.t M200.t, E300.t\n"
        "\tvtfm3.t C230.t, M300.t, C330.t\n"
        "\tvneg.t C230.t, C230.t\n"
        "\tsv.q C200.q, 0(%0)\n"
        "\tsv.q C210.q, 16(%0)\n"
        "\tsv.q C220.q, 32(%0)\n"
        "\tsv.q C230.q, 48(%0)"
        : "+r"(out) : : "memory");
}

/* Scales the translation of the current matrix (M700) to model units. */
static inline void VScaleTranslation()
{
    __asm__ volatile("lv.s S400.s, %0\n\tvscl.t C730.t, C730.t, S400.s" : : "m"(kModelScale));
}

/* Loads the wheel scales into S000 and S001 and sets M400 to the identity. */
static inline void VWheelScale(const Vec4 *scale)
{
    __asm__ volatile("lv.s S000.s, 0(%0)\n\tlv.s S001.s, 4(%0)\n\tvmidt.q M400.q"
                     : : "r"(scale));
}


/* Vector unit helpers for placing the model. They only take their pointers in,
   with no outputs or clobbers: retail forms every address again after each of them, which
   cse does after such a statement. */

/* Loads a matrix into M300. */
static inline void cmd01LoadBody(const Mat *m)
{
    __asm__ volatile(
        "lv.q C300.q, 0(%0)\n"
        "\tlv.q C310.q, 16(%0)\n"
        "\tlv.q C320.q, 32(%0)\n"
        "\tlv.q C330.q, 48(%0)"
        : : "r"(m));
}

/* Copies a matrix, leaving it in M300. */
static inline void cmd01CopyBody(Mat *out, const Mat *m)
{
    __asm__ volatile(
        "lv.q C300.q, 0(%1)\n"
        "\tlv.q C310.q, 16(%1)\n"
        "\tlv.q C320.q, 32(%1)\n"
        "\tlv.q C330.q, 48(%1)\n"
        "\tsv.q C300.q, 0(%0)\n"
        "\tsv.q C310.q, 16(%0)\n"
        "\tsv.q C320.q, 32(%0)\n"
        "\tsv.q C330.q, 48(%0)"
        : : "r"(out), "r"(m));
}

/* Multiplies a matrix by M300 and stores the product. */
static inline void cmd01StoreProduct(const Mat *a, Mat *out)
{
    __asm__ volatile(
        "lv.q C200.q, 0(%0)\n"
        "\tlv.q C210.q, 16(%0)\n"
        "\tlv.q C220.q, 32(%0)\n"
        "\tlv.q C230.q, 48(%0)\n"
        "\tvmmul.q M100.q, M200.q, M300.q\n"
        "\tsv.q C100.q, 0(%1)\n"
        "\tsv.q C110.q, 16(%1)\n"
        "\tsv.q C120.q, 32(%1)\n"
        "\tsv.q C130.q, 48(%1)"
        : : "r"(a), "r"(out));
}

/* Stores the inverse of the rigid matrix M300. */
static inline void cmd01StoreInverse(Mat *out)
{
    __asm__ volatile(
        "vmmov.t M200.t, E300.t\n"
        "\tvtfm3.t C230.t, M300.t, C330.t\n"
        "\tvneg.t C230.t, C230.t\n"
        "\tsv.q C200.q, 0(%0)\n"
        "\tsv.q C210.q, 16(%0)\n"
        "\tsv.q C220.q, 32(%0)\n"
        "\tsv.q C230.q, 48(%0)"
        : : "r"(out));
}

/* Moves the light's place ahead along its velocity. */
static inline void cmd01LeadLight(Vec4 *pos, const Vec4 *vel)
{
    __asm__ volatile(
        "lv.q C210.q, 0(%0)\n"
        "\tlv.s S220.s, %2\n"
        "\tlv.q C200.q, 0(%1)\n"
        "\tvscl.t C210.t, C210.t, S220.s\n"
        "\tvadd.t C200.t, C200.t, C210.t\n"
        "\tsv.q C200.q, 0(%1)"
        : : "r"(vel), "r"(pos), "m"(kLightLead));
}

/* How far x is above the start of a range. */
static inline float cmd01Above(float x, float from)
{
    return x - from;
}

/* How the flares look: the sharpness and gain of their strength over the angle to the camera,
   and the full strengths of the small and the large flare. */
struct cmd01FlareLook {
    float sharpness;
    float gain;
    float small;
    float large;
};

/* Sets the small flare's full strength. */
static inline void cmd01SetSmall(cmd01FlareLook *look, float strength)
{
    look->small = strength;
}

/* @implements 0x01e14c us PlaceModelWithLights
   WHAT IT DOES: Places the model for drawing. It clears the hidden flags, saves the current
   matrix, computes the model's world matrix and its inverse, builds the light matrices from
   the given position, velocity and lighting, then builds every wheel's matrices (the front
   wheels steer; how much depends on the model's steering mode) and the two steering
   knuckles, the shadow vectors, and restores the matrix.
   HOW: matrix work on the vector unit. In mode 1 only a wheel's third angle turns it and the
   knuckle opens by twice its second angle, up to 40 degrees; in mode 2 the second angle is
   dropped and the knuckle follows the first; otherwise the knuckles follow the pop-up angle.
   WAITS: no
   entry: world = the camera matrix, p, v = the light's place and direction, c = the lighting;
   exit: nothing. */
void CCarModel::PlaceModelWithLights(Mat *world, void *p, void *v, void *c)
{
    Vec4 tmp;
    Mat save;
    Vec4 wpos;
    Vec4 wrot;

    hiddenBits = 0;
    inJump = 0;
    StoreTransform(&save);
    cmd01LoadBody(&model.part[0]);
    cmd01StoreProduct(world, &model.world);
    cmd01StoreInverse(&model.inverse);
    PlaneFromPointNormal(&tmp, p, v);
    LoadTransform(&model.inverse);
    ApplyShadowProjection(&tmp, c);
    MultiplyTransform(&model.part[0]);
    VScaleTranslation();
    StoreTransform(&model.part[16]);
    LoadTransform(&model.inverse);
    ApplyShadowProjection(&tmp, &g_modelDownLight);
    MultiplyTransform(&model.part[0]);
    VScaleTranslation();
    StoreTransform(&model.part[15]);
    VWheelScale(&g_modelWheelScale);

    wpos.x = wheel[0].x;
    wpos.y = wheel[0].y;
    wpos.z = wheel[0].z;
    if (mode == 1) {
        wrot.x = 0;
        wrot.y = 0;
        wrot.z = wheelRot[0].z;
    } else if (mode == 2) {
        wrot.x = wheelRot[0].x;
        wrot.y = 0;
        wrot.z = wheelRot[0].z;
    } else {
        wrot.x = wheelRot[0].x;
        wrot.y = wheelRot[0].y;
        wrot.z = wheelRot[0].z;
    }
    BuildFrontWheelMatrices(&wpos, &wheel[0], &wrot, Part(5), Part(1), Part(9));
    wpos.x = wheel[1].x;
    wpos.y = wheel[1].y;
    wpos.z = wheel[1].z;
    if (mode == 1) {
        wrot.x = 0;
        wrot.y = 0;
        wrot.z = wheelRot[1].z;
    } else if (mode == 2) {
        wrot.x = wheelRot[1].x;
        wrot.y = 0;
        wrot.z = wheelRot[1].z;
    } else {
        wrot.x = wheelRot[1].x;
        wrot.y = wheelRot[1].y;
        wrot.z = wheelRot[1].z;
    }
    BuildFrontWheelMatrices(&wpos, &wheel[1], &wrot, Part(6), Part(2), Part(10));
    wpos.x = wheel[2].x;
    wpos.y = wheel[2].y;
    wpos.z = wheel[2].z;
    BuildRearWheelMatrices(&wpos, &wheel[2], &wheelRot[2], Part(7), Part(3), Part(11));
    wpos.x = wheel[3].x;
    wpos.y = wheel[3].y;
    wpos.z = wheel[3].z;
    BuildRearWheelMatrices(&wpos, &wheel[3], &wheelRot[3], Part(8), Part(4), Part(12));

    {
        float angle;
        if (mode == 1) {
            float y = wheelRot[0].y;
            angle = 0.0f;
            if (!(y <= angle)) {
                angle = y * 2.0f;
                if (0.69813174f < angle)
                    angle = 0.69813174f;
            }
        } else if (mode == 2) {
            angle = wheelRot[0].x;
        } else {
            angle = steer;
        }
        BuildKnuckleMatrix(&pivot[0], &knuckle[0], Part(13), angle);
    }
    {
        float angle;
        if (mode == 1) {
            float y = wheelRot[1].y;
            angle = 0.0f;
            if (!(angle <= y)) {
                angle = -y * 2.0f;
                if (0.69813174f < angle)
                    angle = 0.69813174f;
            }
        } else if (mode == 2) {
            angle = wheelRot[1].x;
        } else {
            angle = steer;
        }
        BuildKnuckleMatrix(&pivot[1], &knuckle[1], Part(14), angle);
    }
    ComputeShadowVectors();
    LoadTransform(&save);
}

/* @implements 0x01e500 us PlaceModelDefaultLight
   WHAT IT DOES: Places the model for drawing with the default lighting and no velocity. */
void CCarModel::PlaceModelDefaultLight(Mat *world)
{
    PlaceModelWithLights(world, &model.part[0].m[12], &model.part[0].m[4], g_defaultLight);
}

/* @implements 0x01e528 us PlaceModelFromBody
   WHAT IT DOES: Builds the model's own matrix from its position and rotation, stores it as the
   body matrix, and places the model for drawing. */
void CCarModel::PlaceModelFromBody(Mat *world, void *p, void *v, void *c)
{
    Mat save;

    StoreTransform(&save);
    SetIdentityTransform();
    Translate(pos.x, pos.y, pos.z);
    RotateEulerZYX(rot.x, rot.y, rot.z);
    StoreTransform(&model.part[0]);
    LoadTransform(&save);
    PlaceModelWithLights(world, p, v, c);
}

/* @implements 0x01e5d0 us _ZN9CCarModel17PlaceDefaultLightEP3Mat
   WHAT IT DOES: Builds the model's own matrix from its position and rotation, stores it as the
   body matrix, and places the model with the default lighting. */
void CCarModel::PlaceDefaultLight(Mat *world)
{
    Mat save;

    StoreTransform(&save);
    SetIdentityTransform();
    Translate(pos.x, pos.y, pos.z);
    RotateEulerZYX(rot.x, rot.y, rot.z);
    StoreTransform(&model.part[0]);
    LoadTransform(&save);
    PlaceModelDefaultLight(world);
}

/* Converts a level from 0 to 255 to a byte, as the game does (through an unsigned int). */
static inline unsigned char Level(float f)
{
    return (unsigned int)f;
}

/* @implements 0x01e648 us PlaceModelFromCar
   WHAT IT DOES: Updates the model from the car's physics state each frame: whether the car is
   hidden or braking, the drift light level (from the slip angle), the brake, head and reverse
   light levels, the steering in one mode and the engine glow in another, the body and inverse
   matrices, the light matrices (moving the light along the velocity), then every wheel's
   matrices and the steering knuckles.
   HOW: the slip angle fades one level into another between 15 and 70 degrees. The car's
   wheels 1, 0, 3 and 2 are the model's wheels 0 to 3. The steering modes work as in
   PlaceModelWithLights, but in mode 2 the knuckles turn with the rotating light.
   WAITS: no
   entry: s = the car, world = the camera matrix, p, v = the light's place and direction (p is
   moved ahead), c = the lighting; exit: nothing. */
void CCarModel::PlaceModelFromCar(CCarState *s, Mat *world, Vec4 *p, Vec4 *v, void *c)
{
    Vec4 tmp;
    Mat save;
    Vec4 wrot;

    int hidden = s->hidden;
    hiddenBits = hidden;
    if ((signed char)hidden != 0)
        return;
    inJump = s->jumpEvent != 0;
    int lightsOn = s->lamp;
    this->lightsOn = lightsOn;
    double d = s->wheelTurn;
    if (!(d >= 0.0))
        d = -d;
    {
        float slip = (float)d;
        if (slip < 0.2617994f)
            slip = 0.0f;
        else if (slip < 1.2217306f)
            slip = (slip - 0.2617994f) / 0.9599312f;
        else
            slip = 1.0f;
        slip = slip * 255.0f;
        model.SetLevel(9, (unsigned int)(255.0f - slip));
        model.SetLevel(10, (unsigned int)slip);
    }
    model.SetLevel(1, (unsigned int)(s->brakeDiscGlow * 255.0f));
    model.SetLevel(2, (unsigned int)(s->brakeDiscGlow * 255.0f));
    {
        float scaled = s->brakeGlow * 255.0f;
        model.SetLevel(3, (unsigned int)scaled);
        brakeGlowLevel = scaled;
    }
    {
        float scaled = s->braking * 255.0f;
        model.SetLevel(4, (unsigned int)scaled);
        brakeLightLevel = scaled;
    }
    if (mode == 2)
        wheelTurn = s->wheelTurn * 0.2f;
    if (mode == 3) {
        float glow = s->rpm;
        float lamp = s->boostShare * 255.0f;
        if (glow < -10000.0f)
            glow = 0.0f;
        else if (glow < 14000.0f)
            glow = cmd01Above(glow, -10000.0f) / 24000.0f * 255.0f;
        else
            glow = 255.0f;
        float brightest = glow;
        if (glow < lamp)
            brightest = lamp;
        model.SetLevel(7, (unsigned int)brightest);
        model.SetLevel(5, (unsigned int)lamp);
    }
    StoreTransform(&save);
    cmd01CopyBody(&model.part[0], &s->world);
    cmd01StoreProduct(world, &model.world);
    cmd01StoreInverse(&model.inverse);
    cmd01LeadLight(p, v);
    PlaneFromPointNormal(&tmp, p, v);
    LoadTransform(&model.inverse);
    ApplyShadowProjection(&tmp, c);
    MultiplyTransform(&model.part[0]);
    VScaleTranslation();
    StoreTransform(&model.part[16]);
    LoadTransform(&model.inverse);
    ApplyShadowProjection(&tmp, &g_carDownLight);
    MultiplyTransform(&model.part[0]);
    VScaleTranslation();
    StoreTransform(&model.part[15]);
    VWheelScale(&g_carWheelScale);

    if (mode == 1) {
        wrot.x = 0;
        wrot.y = 0;
        wrot.z = s->wheelRot[1].z;
        BuildFrontWheelMatrices(s->WheelPos(1), &wheel[0], &wrot, Part(5), Part(1),
                                Part(9));
    } else if (mode == 2) {
        wrot.x = s->wheelRot[1].x;
        wrot.y = 0;
        wrot.z = s->wheelRot[1].z;
        BuildFrontWheelMatrices(s->WheelPos(1), &wheel[0], &wrot, Part(5), Part(1),
                                Part(9));
    } else {
        BuildFrontWheelMatrices(s->WheelPos(1), &wheel[0], s->WheelRot(1), Part(5), Part(1),
                                Part(9));
    }
    if (mode == 1) {
        wrot.x = 0;
        wrot.y = 0;
        wrot.z = s->wheelRot[0].z;
        BuildFrontWheelMatrices(s->WheelPos(0), &wheel[1], &wrot, Part(6), Part(2),
                                Part(10));
    } else if (mode == 2) {
        wrot.x = s->wheelRot[0].x;
        wrot.y = 0;
        wrot.z = s->wheelRot[0].z;
        BuildFrontWheelMatrices(s->WheelPos(0), &wheel[1], &wrot, Part(6), Part(2),
                                Part(10));
    } else {
        BuildFrontWheelMatrices(s->WheelPos(0), &wheel[1], s->WheelRot(0), Part(6), Part(2),
                                Part(10));
    }
    BuildRearWheelMatrices(s->WheelPos(3), &wheel[2], s->WheelRot(3), Part(7), Part(3),
             Part(11));
    BuildRearWheelMatrices(s->WheelPos(2), &wheel[3], s->WheelRot(2), Part(8), Part(4),
             Part(12));

    float turn, angle;
    {
        if (mode == 1) {
            turn = s->wheelRot[1].y;
            angle = 0.0f;
            if (!(turn <= angle)) {
                angle = turn * 2.0f;
                if (0.69813174f < angle)
                    angle = 0.69813174f;
            }
        } else if (mode == 2) {
            turn = wheelAngle;
            angle = -turn;
        } else {
            angle = steer;
        }
        BuildKnuckleMatrix(&pivot[0], &knuckle[0], Part(13), angle);
    }
    {
        if (mode == 1) {
            turn = s->wheelRot[0].y;
            angle = 0.0f;
            if (!(angle <= turn)) {
                angle = -turn * 2.0f;
                if (0.69813174f < angle)
                    angle = 0.69813174f;
            }
        } else if (mode == 2) {
            turn = wheelAngle;
            angle = -turn;
        } else {
            angle = steer;
        }
        BuildKnuckleMatrix(&pivot[1], &knuckle[1], Part(14), angle);
    }
    ComputeShadowVectors();
    LoadTransform(&save);
}

/* @implements 0x01ed64 us _ZN9CCarModel17UpdateWorldMatrixEP3Mat
   WHAT IT DOES: Unless the model is hidden, recomputes its world matrix from the given matrix
   and its body matrix. */
void CCarModel::UpdateWorldMatrix(Mat *world)
{
    hiddenBits &= 1;
    if (!hiddenBits) {
        VLoadM300(&model.part[0]);
        VMulStore(world, &model.world);
    }
}

/* @implements 0x01edb8 us TransformShadowVectors
   WHAT IT DOES: Transforms the two shadow vectors (left on the vector unit) by a matrix's
   rotation and stores the six results interleaved. */
void TransformShadowVectors(float *out, Mat *m)
{
    __asm__ volatile(
        "lv.q C300.q, 0(%1)\n"
        "\tvdot.t S303.s, C400.t, C300.t\n"
        "\tlv.q C310.q, 16(%1)\n"
        "\tvdot.t S313.s, C400.t, C310.t\n"
        "\tlv.q C320.q, 32(%1)\n"
        "\tvdot.t S323.s, C400.t, C320.t\n"
        "\tsv.s S303.s, 0(%0)\n"
        "\tsv.s S313.s, 8(%0)\n"
        "\tsv.s S323.s, 16(%0)\n"
        "\tvdot.t S303.s, C410.t, C300.t\n"
        "\tvdot.t S313.s, C410.t, C310.t\n"
        "\tvdot.t S323.s, C410.t, C320.t\n"
        "\tsv.s S303.s, 4(%0)\n"
        "\tsv.s S313.s, 12(%0)\n"
        "\tsv.s S323.s, 20(%0)\n"
        "1:"
        : : "r"(out), "r"(m) : "memory");
}

/* @implements 0x01edfc us ComputeShadowVectors
   WHAT IT DOES: Computes the shadow vectors: the world matrix's first two columns, negated,
   stored for the body and transformed into each steering knuckle's frame. */
void CCarModel::ComputeShadowVectors()
{
    __asm__ volatile(
        "lv.s S400.s, 0(%0)\n"
        "\tlv.s S401.s, 16(%0)\n"
        "\tlv.s S402.s, 32(%0)\n"
        "\tlv.s S410.s, 4(%0)\n"
        "\tlv.s S411.s, 20(%0)\n"
        "\tlv.s S412.s, 36(%0)\n"
        "\tvneg.t C400.t, C400.t\n"
        "\tvneg.t C410.t, C410.t"
        : : "r"(&model.world) : "memory");
    __asm__ volatile(
        "sv.s S400.s, 0(%0)\n"
        "\tsv.s S410.s, 4(%0)\n"
        "\tsv.s S401.s, 8(%0)\n"
        "\tsv.s S411.s, 12(%0)\n"
        "\tsv.s S402.s, 16(%0)\n"
        "\tsv.s S412.s, 20(%0)"
        : : "r"(model.envMat[0]) : "memory");
    TransformShadowVectors(model.envMat[13], &model.part[13]);
    TransformShadowVectors(model.envMat[14], &model.part[14]);
}

/* @implements 0x01ee78 us _ZN9CCarModel4DrawEv
   WHAT IT DOES: Draws the model's parts for the current detail level. */
void CCarModel::Draw()
{
    DrawPart(&model, detail);
}

/* @implements 0x01ee98 us _ZN9CCarModel13DrawFirstPassEv
   WHAT IT DOES: Draws the second pass of the model's parts for the current detail level. */
void CCarModel::DrawFirstPass()
{
    DrawPart(&model, detail + 4);
}

/* @implements 0x01eebc us _ZN9CCarModel9DrawFadedEi
   WHAT IT DOES: Draws the model's parts for the current detail level with a fade value. */
void CCarModel::DrawFaded(int arg)
{
    DrawPartFaded(&model, detail, arg);
}

/* @implements 0x01eee4 us _ZN9CCarModel10StepLightsEv
   WHAT IT DOES: Steps the light levels each frame. While the lights are on, the head light
   brightens and the pop-up lights rise (the other two lights brighten once they are fully
   up); while off, everything dims and the pop-up lights fold away once dark. It then writes
   the levels to the model (and keeps the scaled values), sets the indicator lamp, steps the
   model's animation table and, for a rotating light, turns it towards its target speed. */
void CCarModel::StepLights()
{
    float f;

    if (lightsOn) {
        lampLevel = LightRiseFifth(lampLevel);
        if (steerMax != 0.0f) {
            steer = steer + 0.017453292f;
            if (!(steerMax <= steer))
                goto levels;
            steer = steerMax;
        }
        headLightLevel = LightRiseFifth(headLightLevel);
        headLightBright = LightBrighten(headLightBright);
    } else {
        lampLevel = LightFallFifth(lampLevel);
        float g = headLightLevel = LightFadeTenth(headLightLevel);
        float dark = headLightBright = LightDim(headLightBright);
        if (!headLightFlag)
            dark = g;
        if (dark == 0.0f && steerMax != 0.0f) {
            steer = steer - 0.017453292f;
            if (steer < 0.0f)
                steer = 0.0f;
        }
    }
levels:
    f = lampLevel * 255.0f;
    model.SetLevel(5, (unsigned int)(f));
    light5Level = f;
    f = headLightLevel * 255.0f;
    model.SetLevel(7, (unsigned int)(f));
    light7Level = f;
    f = headLightBright * 255.0f;
    model.SetLevel(8, (unsigned int)(f));
    light8Level = f;
    if (lightsOn) {
        model.SetLevel(6, 255);
        light6Level = 255.0f;
    } else {
        model.SetLevel(6, 0);
        light6Level = 0;
    }
    FadeLights(&table);
    if (mode == 2) {
        float target = 0.06981317f;
        float speed = wheelTurn;
        if (speed < target) {
            speed = target;
        } else if (speed < 0.34906587f) {
            target = speed;
        } else {
            target = speed - 0.34906587f;
            target = (float)fmod(target, 0.34906587f) + 0.34906587f;
        }
        if (target < 0.34906587f) {
            if (wheelSpeed < target)
                wheelSpeed = wheelSpeed + 0.0034906587f;
            else if (target < wheelSpeed)
                wheelSpeed = wheelSpeed - 0.0069813174f;
        } else {
            if (wheelSpeed < target)
                wheelSpeed = wheelSpeed + 0.0034906587f;
            else if (target < wheelSpeed)
                wheelSpeed = wheelSpeed - 0.0034906587f;
        }
        wheelAngle = wheelAngle + wheelSpeed;
        if (6.2831855f < wheelAngle)
            wheelAngle = wheelAngle - 6.2831855f;
    }
}

/* @implements 0x01f234 us _ZN9CCarModel10SetTextureEi
   WHAT IT DOES: Sets the model's animation set from the given animation data. */
void CCarModel::SetTexture(int a)
{
    CModel *m = &model;
    m->texture = FindTextureInfo(a);
}

/* @implements 0x01f264 us BeginFlarePass
   WHAT IT DOES: Prepares the flare drawing: loads the matrix stored at the model's +64,
   folds the depth into the flare size on the vector unit (size * -0.5 + depth * 0.5),
   records half the flare viewport size and starts the flare pass. */
unsigned int *CCarModel::BeginFlarePass(unsigned int *p)
{
    LoadTransform((char *)&model + 64);
    __asm__ volatile(
        "lv.s S400.s, %0\n"
        "\tlv.s S401.s, %1\n"
        "\tvmul.s S722.s, S722.s, S400.s\n"
        "\tvmul.s S402.s, S723.s, S401.s\n"
        "\tvmul.s S732.s, S732.s, S400.s\n"
        "\tvadd.s S722.s, S722.s, S402.s"
        : : "m"(kFlareSize), "m"(kFlareDepth));
    int *raw = (int *)this;
    int w = raw[126] / 2;
    int h = raw[127] / 2;
    g_flareHalfWidth = w;
    g_flareHalfHeight = h;
    return WriteDitherAlternating(p);
}

/* A flare vertex: texture, colour and screen position. */
struct FlareVertex {
    short u, v;
    unsigned int color;
    short x, y, z;
    short pad;
} __attribute__((packed));

/* The strengths of the two lights' flares (0 to 255). */
struct FlareLevels {
    unsigned char small[2];
    unsigned char large[2];
};

/* Builds one flare in a new fan of fourteen vertices and draws it: the centre PT in full
   colour, the rim of thirteen outline points in transparent colour. Written out in place:
   retail reads PT from its own slot for every point and steps LIST after every word. */
#define DRAW_FLARE(LIST, COLOUR, PT, SHAPE, SIZE)                                          \
    do {                                                                                   \
        v = (FlareVertex *)AllocFrameData(14 * sizeof(FlareVertex));                       \
        float scale = SIZE;                                                                \
        v->x = PT[0];                                                                      \
        v->y = PT[1];                                                                      \
        v->z = 0;                                                                          \
        v->color = COLOUR | 0xff000000;                                                    \
        v->u = 0;                                                                          \
        v->v = 0;                                                                          \
        for (int i = 0; i < 13; i++) {                                                     \
            v[i + 1].x = PT[0] + (int)(SHAPE[i].x * scale);                                \
            v[i + 1].y = PT[1] + (int)(SHAPE[i].y * scale);                                \
            v[i + 1].z = 0;                                                                \
            v[i + 1].color = COLOUR;                                                       \
            v[i + 1].u = 0;                                                                \
            v[i + 1].v = 0;                                                                \
        }                                                                                  \
        *LIST++ = 0x1e000001;                                                              \
        *LIST++ = 0x1280011e;                                                              \
        *LIST++ = (((unsigned int)v >> 24) & 0xf) << 16 | 0x10000000;                      \
        *LIST++ = ((unsigned int)v & 0xffffff) | 0x01000000;                               \
        *LIST++ = 0x0405000e;                                                              \
    } while (0)

/* @implements 0x01f2f0 us _ZN9CCarModel19DrawHeadLightFlaresEPj
   WHAT IT DOES: Draws the head light flares into the display list. The flare strength is the
   pop-up or the main light level; nothing is drawn when the car faces away or the lights are
   off. On the vector unit it projects both lights to the screen, works out each light's
   strength from how directly it faces the camera and its distance, and the flare sizes. Each
   visible light gets a small flare (with the drawing state set up first) and a large one.
   HOW: M400 is the model's world matrix, C320 and C330 the two lights in view space, M700 the
   projection BeginFlarePass loaded. Every flare is a fan of fourteen vertices.
   WAITS: no
   entry: list = display list; exit: the list's new end. */
unsigned int *CCarModel::DrawHeadLightFlares(unsigned int *list)
{
    Vec4 scr[2];
    float size[4];
    FlareLevels level;
    short pt[3];
    FlareVertex *v;

    cmd01SetSmall((cmd01FlareLook *)g_flareLook, headLightFlag ? headLightBright : headLightLevel);
    const Mat *place = &model.world;
    if (place->m[10] < 0.0f) {
        cmd01FlareLook *look = (cmd01FlareLook *)g_flareLook;
        if (0.0f < look->small) {
            look->large = look->small * 0.8f;
            __asm__ volatile(
                "lv.q C400.q, 0(%0)\n"
                "\tlv.q C410.q, 16(%0)\n"
                "\tlv.q C420.q, 32(%0)\n"
                "\tlv.q C430.q, 48(%0)"
                : : "r"(place));
            unsigned char *small = level.small;
            __asm__ volatile(
                "lv.q C300.q, 0(%2)\n"
                "\tlv.q C310.q, 16(%2)\n"
                "\tvtfm3.t C320.t, E400.t, C300.t\n"
                "\tvtfm3.t C330.t, E400.t, C310.t\n"
                "\tvadd.t C320.t, C430.t, C320.t\n"
                "\tvadd.t C330.t, C430.t, C330.t\n"
                "\tvdot.t S303.s, C320.t, C320.t\n"
                "\tvdot.t S313.s, C330.t, C330.t\n"
                "\tvrsq.p R303.p, R303.p\n"
                "\tvscl.t C300.t, C320.t, S303.s\n"
                "\tvscl.t C310.t, C330.t, S313.s\n"
                "\tvdot.t S303.s, C420.t, C300.t\n"
                "\tvdot.t S313.s, C420.t, C310.t\n"
                "\tlv.q C200.q, 0(%0)\n"
                "\tvmul.s S303.s, S303.s, S202.s\n"
                "\tvmul.s S313.s, S313.s, S202.s\n"
                "\tvmul.p R323.p, R303.p, R303.p\n"
                "\tvmul.p R323.p, R323.p, R323.p\n"
                "\tvmul.p R323.p, R323.p, R323.p\n"
                "\tvmul.p R303.p, R303.p, C200.p\n"
                "\tvsat0.q R303.q, R303.q\n"
                "\tvmul.s S303.s, S303.s, S203.s\n"
                "\tvmul.s S313.s, S313.s, S203.s\n"
                "\tvf2iz.q R303.q, R303.q, 31\n"
                "\tvi2uc.q S203.s, R303.q\n"
                "\tsv.s S203.s, 0(%1)"
                : : "r"(g_flareLook), "r"(small), "r"(&light[0]));
            __asm__ volatile(
                "vone.p R323.p\n"
                "\tlv.s S203.s, %1\n"
                "\tvneg.p R200.p, R322.p\n"
                "\tvadd.s S322.s, S322.s, S203.s\n"
                "\tvadd.s S332.s, S332.s, S203.s\n"
                "\tvtfm4.q C300.q, E700.q, C320.q\n"
                "\tvtfm4.q C310.q, E700.q, C330.q\n"
                "\tvrcp.p R200.p, R200.p\n"
                "\tvrcp.p R303.p, R303.p\n"
                "\tvscl.p C300.p, C300.p, S200.s\n"
                "\tvscl.p C310.p, C310.p, S210.s\n"
                "\tvmul.p R302.p, R302.p, R303.p\n"
                "\tsv.q C300.q, %0\n"
                "\tsv.q C310.q, 16+%0"
                : "=m"(scr) : "m"(kFlareDepthScale));
            __asm__ volatile(
                "lv.s S103.s, %1\n"
                "\tvmul.s S102.s, S711.s, S103.s\n"
                "\tvmul.s S100.s, S102.s, S200.s\n"
                "\tvmul.s S101.s, S102.s, S210.s\n"
                "\tsv.q C100.q, %0"
                : "=m"(size) : "m"(flareSize));
            int k = 0;
            unsigned char *large = level.large;
            for (; k < 2; k++) {
                int tint = small[k];
                if (tint > 0) {
                    tint = FlareColour(tint);
                    float cy = g_flareHalfHeight;
                    int cx = g_flareHalfWidth;
                    pt[0] = (int)(scr[k].x * (float)cx + (float)__builtin_abs(cx));
                    pt[1] = (int)(cy - scr[k].y * cy);
                    pt[2] = (int)(scr[k].z * 65535.0f);
                    list = WriteScreenSampleSum(pt, 0, list);
                    *list++ = 0xdf0000a6;
                    *list++ = 0xe1ffffff;
                    *list++ = 0x21000001;
                    *list++ = 0x23000000;
                    *list++ = 0xe7000001;
                    *list++ = 0xc6000000;
                    *list++ = 0xc7000101;
                    DRAW_FLARE(list, tint, pt, g_flareStarOutline, size[k]);
                }
                tint = large[k];
                if (tint > 0) {
                    tint = FlareColour(tint);
                    DRAW_FLARE(list, tint, pt, g_flareCircleOutline, size[k]);
                }
            }
            *list++ = 0x23000001;
            *list++ = 0xe7000000;
        }
    }
    return list;
}

/* @implements 0x01f9a0 us _Z12EndFlarePassv
   WHAT IT DOES: Ends the flare pass. */
void EndFlarePass(void)
{
    WriteDither();
}

/* @implements 0x01f9bc us _Z16GetBodyColourRedi
   WHAT IT DOES: Returns the red part of one of the body colours. */
unsigned char GetBodyColourRed(int i)
{
    return g_bodyColours[i][0];
}

/* @implements 0x01f9d8 us _Z18GetBodyColourGreeni
   WHAT IT DOES: Returns the green part of one of the body colours. */
unsigned char GetBodyColourGreen(int i)
{
    return g_bodyColours[i][1];
}

/* @implements 0x01f9f4 us _Z17GetBodyColourBluei
   WHAT IT DOES: Returns the blue part of one of the body colours. */
unsigned char GetBodyColourBlue(int i)
{
    return g_bodyColours[i][2];
}

/* @implements 0x01fa10 us _Z19GetBodyColourPackedi
   WHAT IT DOES: Returns one of the body colours as a packed red, green, blue value. */
unsigned int GetBodyColourPacked(int i)
{
    unsigned int r = GetBodyColourRed(i);
    unsigned int g = GetBodyColourGreen(i);
    unsigned int b = GetBodyColourBlue(i);
    return r | g << 8 | b << 16;
}

/* @implements 0x01fa70 us LightColourRed
   WHAT IT DOES: Returns the red part of one of the light colours. */
unsigned char LightColourRed(int i)
{
    return g_lightColours[i].r;
}

/* @implements 0x01fa90 us LightColourGreen
   WHAT IT DOES: Returns the green part of one of the light colours. */
unsigned char LightColourGreen(int i)
{
    return g_lightColours[i].g;
}

/* @implements 0x01fab0 us LightColourBlue
   WHAT IT DOES: Returns the blue part of one of the light colours. */
unsigned char LightColourBlue(int i)
{
    return g_lightColours[i].b;
}

/* @implements 0x01fad0 us _Z20GetLightColourPackedi
   WHAT IT DOES: Returns one of the light colours as a packed red, green, blue value. */
unsigned int GetLightColourPacked(int i)
{
    unsigned int r = LightColourRed(i);
    unsigned int g = LightColourGreen(i);
    unsigned int b = LightColourBlue(i);
    return r | g << 8 | b << 16;
}

/* @implements 0x01fb30 us LightColour24
   WHAT IT DOES: Returns light colour 24 packed. */
unsigned int LightColour24(void)
{
    return GetLightColourPacked(24);
}

/* @implements 0x01fb4c us LightColour25
   WHAT IT DOES: Returns light colour 25 packed. */
unsigned int LightColour25(void)
{
    return GetLightColourPacked(25);
}

/* The outlines of the two flare shapes, thirteen points each (the last closing the shape): a
   six-pointed star (the even points pulled in to 0.15 of the radius) and a circle. */
FlarePoint g_flareStarOutline[13] = {
    { cosf(0.0f) * 0.5f * 0.15f, sinf(0.0f) * 0.5f * 0.15f },
    { cosf(0.5235988f) * 0.5f, sinf(0.5235988f) * 0.5f },
    { cosf(1.0471976f) * 0.5f * 0.15f, sinf(1.0471976f) * 0.5f * 0.15f },
    { cosf(1.5707964f) * 0.5f, sinf(1.5707964f) * 0.5f },
    { cosf(2.0943952f) * 0.5f * 0.15f, sinf(2.0943952f) * 0.5f * 0.15f },
    { cosf(2.617994f) * 0.5f, sinf(2.617994f) * 0.5f },
    { cosf(3.1415927f) * 0.5f * 0.15f, sinf(3.1415927f) * 0.5f * 0.15f },
    { cosf(3.6651917f) * 0.5f, sinf(3.6651917f) * 0.5f },
    { cosf(4.1887903f) * 0.5f * 0.15f, sinf(4.1887903f) * 0.5f * 0.15f },
    { cosf(4.712389f) * 0.5f, sinf(4.712389f) * 0.5f },
    { cosf(5.235988f) * 0.5f * 0.15f, sinf(5.235988f) * 0.5f * 0.15f },
    { cosf(5.759587f) * 0.5f, sinf(5.759587f) * 0.5f },
    { cosf(6.2831855f) * 0.5f * 0.15f, sinf(6.2831855f) * 0.5f * 0.15f },
};
FlarePoint g_flareCircleOutline[13] = {
    { cosf(0.0f) * 0.5f * 9.0f / 15.0f, sinf(0.0f) * 0.5f * 9.0f / 15.0f },
    { cosf(0.5235988f) * 0.5f * 9.0f / 15.0f, sinf(0.5235988f) * 0.5f * 9.0f / 15.0f },
    { cosf(1.0471976f) * 0.5f * 9.0f / 15.0f, sinf(1.0471976f) * 0.5f * 9.0f / 15.0f },
    { cosf(1.5707964f) * 0.5f * 9.0f / 15.0f, sinf(1.5707964f) * 0.5f * 9.0f / 15.0f },
    { cosf(2.0943952f) * 0.5f * 9.0f / 15.0f, sinf(2.0943952f) * 0.5f * 9.0f / 15.0f },
    { cosf(2.617994f) * 0.5f * 9.0f / 15.0f, sinf(2.617994f) * 0.5f * 9.0f / 15.0f },
    { cosf(3.1415927f) * 0.5f * 9.0f / 15.0f, sinf(3.1415927f) * 0.5f * 9.0f / 15.0f },
    { cosf(3.6651917f) * 0.5f * 9.0f / 15.0f, sinf(3.6651917f) * 0.5f * 9.0f / 15.0f },
    { cosf(4.1887903f) * 0.5f * 9.0f / 15.0f, sinf(4.1887903f) * 0.5f * 9.0f / 15.0f },
    { cosf(4.712389f) * 0.5f * 9.0f / 15.0f, sinf(4.712389f) * 0.5f * 9.0f / 15.0f },
    { cosf(5.235988f) * 0.5f * 9.0f / 15.0f, sinf(5.235988f) * 0.5f * 9.0f / 15.0f },
    { cosf(5.759587f) * 0.5f * 9.0f / 15.0f, sinf(5.759587f) * 0.5f * 9.0f / 15.0f },
    { cosf(6.2831855f) * 0.5f * 9.0f / 15.0f, sinf(6.2831855f) * 0.5f * 9.0f / 15.0f },
};

/* @implements 0x0201d4 us CCarModelC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The car model's constructor: builds the model, clears the animation table
   and the wheel rotations, and clears the light levels and flags. */

/* @implements 0x0202b4 us CModelC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The model's constructor: identity matrices, cleared shadow vectors and light
   levels, full colour and the default light settings.
   The 0xffffff store to envColour is last in the source: sched1 prefers the store where the
   constant's register dies, which pulls it up beside the other one-use constant stores. */

/* @implements 0x01fb68 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, computes the two flare outlines (the star and the circle). */

/* @implements 0x0201b4 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

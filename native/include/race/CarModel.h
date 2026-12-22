/* CarModel.h: CCarModel, a car's body as the race draws it: the model, its paint, its four wheels and
 * steering knuckles, its lights and their flares.
 */
#ifndef RACE_CARMODEL_H
#define RACE_CARMODEL_H

#include "race/CarLights.h"
#include "race/CarPalette.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"
#include "system/Model.h"

typedef struct CCarBufferPSP CCarBufferPSP;     /* race/CarBuffer.h */
typedef struct CView CView;                     /* system/CameraView.h */

/* What the model's special parts do (CCarModel.mode). */
enum {
    CAR_FRONT_PLAIN = 0,
    CAR_FRONT_SPREAD = 1,       /* the knuckles open by twice the steering angle, up to 40 degrees */
    CAR_FRONT_ROTOR = 2,        /* they are a rotor that turns with the wheels' speed */
    CAR_FRONT_GLOW = 3          /* the engine glows with its speed */
};

/* The names of a car for gfx_object: the owner is its CCarModel, which stays in the car's record, and the
   part is ModelObjectPart(pass, ...) of a bone (system/Model.h: the body, each wheel, each knuckle, the
   two shadows), or of one of these. A car that jumps is announced with gfx_object_cut(&car->model). */
enum {
    CAR_OBJ_TRAIL = 32,         /* + lamp, 0 to CAR_LAMPS - 1 */
    CAR_OBJ_FLARE = 48          /* + light * 2, + 1 for its second shape */
};

typedef struct CCarModel {
    Vec4 pos;
    Vec4 rot;                   /* angles */
    Vec4 wheel[4];
    Vec4 light[2];
    Vec4 pivot[2];              /* left and right */
    Vec4 knuckle[2];
    float steerMax;             /* how far the pop-up lights open, and how far they are open */
    float steer;
    float wheelTurn;            /* the wheels' speed, for the rotor */
    float wheelSpeed;           /* the rotor's speed and angle */
    float wheelAngle;
    int32_t unread_d4[3];
    Vec4 wheelRot[4];
    CModel model;
    CPalette res;
    uint8_t unk_7d8[8];
    LightTable table;           /* bright[]: 0 brake glow, 1 brake light, 2 lamps, 3 lights on, 4 head
                                   lights, 5 main beam; 0 to 255 */
    float lampLevel;            /* the lights' levels, 0 to 1 */
    float headLightLevel;
    float headLightBright;
    float flareSize;
    uint8_t col[3];             /* the flares' colour */
    int8_t headLightFlag;
    int8_t mode;                /* CAR_FRONT_* */
    int8_t lightsOn;
    int8_t detail;              /* the parts to draw, 0 to 3 */
    uint8_t hiddenBits;         /* not drawn: 1 out of the view, others hidden by the race */
    uint8_t inJump;
    uint8_t unk_aa9[7];
} CCarModel;
RR_SIZE32(CCarModel, 0xab0);
RR_OFF32(CCarModel, steerMax, 0xc0);
RR_OFF32(CCarModel, model, 0x120);
RR_OFF32(CCarModel, res, 0x7d0);
RR_OFF32(CCarModel, table, 0x7e0);
RR_OFF32(CCarModel, lampLevel, 0xa90);
RR_OFF32(CCarModel, hiddenBits, 0xaa7);

/* What a flare of a given strength looks like; the small and large flares are set up apart. */
typedef struct FlareLook {
    float sharpness;            /* how directly the light must face the camera */
    float gain;
    float small, large;         /* the two sizes, set for each car */
} FlareLook;
RR_SIZE32(FlareLook, 0x10);
typedef struct FlareLevels {
    uint8_t small[2], large[2]; /* of the two head lights */
} FlareLevels;
RR_SIZE32(FlareLevels, 0x4);

/* A light colour as the table holds it: a byte in each word. */
typedef struct CColour12 {
    uint8_t r, unk_1[3];
    uint8_t g, unk_5[3];
    uint8_t b, unk_9[3];
} CColour12;
RR_SIZE32(CColour12, 0xc);

extern const Vec4 g_modelDownLight RR_DATA(0x1d1750);
extern const Vec4 g_modelWheelScale RR_DATA(0x1d1760);      /* x: the wheels' size, y: radians to quarter turns */
extern const Vec4 g_defaultLight RR_DATA(0x1d1770);
extern const Vec4 g_carDownLight RR_DATA(0x1d1780);
extern const Vec4 g_carWheelScale RR_DATA(0x1d1790);
extern FlareLook g_flareLook;                               /* starts as { 1.5, 1.5, 0, 0 } */
extern const uint8_t g_bodyColours[26][3] RR_DATA(0x1d17b0);
extern const CColour12 g_lightColours[26] RR_DATA(0x1d1800);
extern float g_flareHalfWidth, g_flareHalfHeight;           /* half the view, in game pixels: the whole window's
                                                               (rr_view) for the player's view; width below 0: mirrored */
/* The rims of the two flare shapes, worked out at start-up. */
extern Vec2 g_flareStarOutline[13];
extern Vec2 g_flareCircleOutline[13];
void InitFlareOutlines(void);                               /* 0x01fb68, 0x0201b4 */

void CModel_Init(CModel *self);         /* 0x0202b4, in this file */
void CCarModel_Init(CCarModel *self);
/* area: where the paint's palettes went on the PSP. Returns 0 when something of it cannot be set up. */
int CCarModel_SetupCarModel(CCarModel *self, CModelHeader *data, int area, PalFile *clut, int colour);
void CCarModel_Release(CCarModel *self);
/* The ways to place the model for this frame. view: the view matrix; ground and normal: a point of the
   road under the car and the road's normal, for the shadow; light: the direction the light comes from.
   Without them the shadow falls straight down on the model's own ground. */
void CCarModel_PlaceModelWithLights(CCarModel *self, const Mat44 *view, const Vec4 *ground,
                                    const Vec4 *normal, const Vec4 *light);
void CCarModel_PlaceModelDefaultLight(CCarModel *self, const Mat44 *view);
/* The same two at the model's own pos and rot. */
void CCarModel_PlaceModelFromBody(CCarModel *self, const Mat44 *view, const Vec4 *ground,
                                  const Vec4 *normal, const Vec4 *light);
void CCarModel_PlaceDefaultLight(CCarModel *self, const Mat44 *view);
/* Where the car is, with its lights and wheels as its state has them. *ground is moved on along normal. */
void CCarModel_PlaceModelFromCar(CCarModel *self, const CCarBufferPSP *car, const Mat44 *view,
                                 Vec4 *ground, const Vec4 *normal, const Vec4 *light);
void CCarModel_UpdateWorldMatrix(CCarModel *self, const Mat44 *view);
void CCarModel_ComputeShadowVectors(CCarModel *self);
/* pass: MODEL_PASS_*, the view it is drawn in. */
void CCarModel_Draw(CCarModel *self, int pass, GfxList *l);
void CCarModel_DrawFirstPass(CCarModel *self, int pass, GfxList *l);      /* the parts of the second pass */
void CCarModel_DrawFaded(CCarModel *self, int alpha, int pass, GfxList *l);
void CCarModel_StepLights(CCarModel *self);
void CCarModel_SetTexture(CCarModel *self, uint32_t texId);     /* what the paint reflects */
void CCarModel_DrawHeadLightFlares(CCarModel *self, int pass, GfxList *l);
void BeginFlarePass(CView *view, GfxList *l);
void EndFlarePass(GfxList *l);

/* A light level a frame on. */
float LightRiseFifth(float x);
float LightFallFifth(float x);
float LightFadeTenth(float x);
float LightBrighten(float x);
float LightDim(float x);

/* A wheel's three matrices: a its position, b its turn, c where it is mounted. rot: three angles. */
void BuildFrontWheelMatrices(const Vec4 *pos, const Vec4 *at, const float *rot, Mat44 *a, Mat44 *b, Mat44 *c);
void BuildRearWheelMatrices(const Vec4 *pos, const Vec4 *at, const float *rot, Mat44 *a, Mat44 *b, Mat44 *c);
void BuildKnuckleMatrix(const Vec4 *pivot, const Vec4 *at, Mat44 *out, float angle);
/* The two shadow vectors in m's axes, as three rows of two. The vectors were left in the vector unit's
   registers by the caller: here they are arguments. */
void TransformShadowVectors(float out[6], const Mat44 *m, const Vec3 *u, const Vec3 *v);

/* The colours one can choose, by number; packed ones have red in the low byte. */
uint8_t GetBodyColourRed(int i);
uint8_t GetBodyColourGreen(int i);
uint8_t GetBodyColourBlue(int i);
uint32_t GetBodyColourPacked(int i);
uint8_t LightColourRed(int i);
uint8_t LightColourGreen(int i);
uint8_t LightColourBlue(int i);
uint32_t GetLightColourPacked(int i);
uint32_t LightColour24(void);
uint32_t LightColour25(void);

#endif

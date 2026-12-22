/* RcoViewer.h: RcoViewer, the scene in which a new car is shown: a small course, the car and the camera
 * each moved by an animation, and two spot lights. */
#ifndef RACE_RCOVIEWER_H
#define RACE_RCOVIEWER_H

#include "race/AnimData.h"
#include "race/CarModel.h"
#include "race/MapManager.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "sequence/RaceView.h"

/* An animation being played, and what it gives at a time. */
typedef struct Motion {
    AnimData anim;
    float wantedTime;           /* anim.time is at most the last key's */
    uint8_t unk_28[8];
    Vec4 pos;
    Vec4 rot;                   /* radians */
} Motion;
RR_SIZE32(Motion, 0x50);
RR_OFF32(Motion, pos, 0x30);

typedef struct SpotLight {
    float exponent, cutoff;
    float constant, linear, quadratic;      /* its attenuation */
    float x, y, z;              /* thousands */
    float dirX, dirY, dirZ;
    int32_t diffuseR, diffuseG, diffuseB;
    int32_t ambientR, ambientG, ambientB;
    int32_t specularR, specularG, specularB;
} SpotLight;
RR_SIZE32(SpotLight, 0x50);

typedef struct RcoViewer {
    RaceView base;              /* a full-screen camera: its lens goes through rr_view_lens */
    CCarModel *scene;
    uint8_t unk_2f4[12];
    Motion camera;
    Motion car;
    float wheelTurn0;           /* how far the front and the rear wheels have turned */
    float wheelTurn1;
    uint8_t unk_3a8[8];
    Vec4 lastCarPos;
    uint32_t envMap;            /* the number of the texture the paint reflects, 0: none */
    SpotLight spot1, spot2;
    uint8_t unk_464[12];
} RcoViewer;
RR_SIZE32(RcoViewer, 0x470);
RR_OFF32(RcoViewer, camera, 0x300);
RR_OFF32(RcoViewer, wheelTurn0, 0x3a0);
RR_OFF32(RcoViewer, spot1, 0x3c4);

void RcoViewer_Init(RcoViewer *self);
void RcoViewer_Fini(RcoViewer *self);

/* Sets the scene up from the files of the car (its model, textures and paint) and of its course; colour:
   the paint. */
void RcoViewerInit(RcoViewer *v, CModelHeader *carModel, TexFile *carTextures, PalFile *clut,
                   CourseModelPack *model, TexFile *texVram, TexFile *texMem, CourseEventsFile *mapClip,
                   EventFile *event, const void *envC, const void *envD, const ExcelFile *motion,
                   const RoadPoint *roadArea, const Danmen *danmen, int32_t roadSize,
                   const void *carMotion, const void *cameraMotion, int32_t colour);
void RcoViewerFree(RcoViewer *v);
void RcoViewerDraw(RcoViewer *v, float t);      /* t: the frame */
void RcoViewerResetCamera(RcoViewer *unused, RcoViewer *v);
void RcoViewerPlaceCamera(RcoViewer *v, RcoViewer *c, float t);     /* v from c's camera motion */
float RcoViewerLength(RcoViewer *v);            /* frames of the longer motion */
void MotionClear(Motion *p, const void *data);
void MotionSeek(Motion *s);                     /* to wantedTime */
float MotionLength(Motion *s);
void SetupSpotLight(SpotLight *l, int32_t idx, int32_t cls);        /* cls: CMapEnv.cls */
/* idx: the renderer's light; m turns and moves it, or NULL. */
void SendSpotLight(SpotLight *l, int32_t idx, const Mat44 *m);

#endif

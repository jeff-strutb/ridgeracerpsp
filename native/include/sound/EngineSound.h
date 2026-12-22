/* EngineSound.h: what is heard of one car: its engine, tyres, and the walls beside it
   (src/sound/EngineSound.cpp). */
#ifndef RR_SOUND_ENGINESOUND_H
#define RR_SOUND_ENGINESOUND_H

#include "rr/rr_math.h"
#include "sound/SoundEmitter.h"

typedef struct CRidgeCar CRidgeCar;             /* race/RidgeCarBase.h */

/* The tone of a tyre noise. */
typedef struct SurfaceTone {
    int16_t tone;
    uint8_t unk_02[2];
} SurfaceTone;
RR_SIZE32(SurfaceTone, 4);

/* CEngineSound.run */
enum { ENGINE_RUNNING = 1, ENGINE_STOPPING = 2 };

typedef struct CEngineSound {
    CRidgeCar *car;
    int32_t id;                 /* its place among g_engineSounds and g_carEmitters */
    int32_t flags;              /* the car's kind; bit 0: the player's own car */
    uint32_t view;              /* the camera's */
    int32_t gasHist[8];
    int32_t gasLevel;           /* 0 to 127, a mean over the frames before, as is brakeLevel */
    int32_t brakeLevel;
    int32_t gear;
    int32_t revHist[4];
    int32_t revIndex;           /* the revs, 1000 at the car's highest */
    int32_t speedIndex;
    SurfaceTone surfaceTone[2]; /* the two tyre noises, which sound mixed */
    int32_t surface[2];         /* under the rear wheels */
    uint8_t unk_64[8];
    float   toneMix;
    int32_t wallIndex;          /* where on the course: in the wall tables, two metres an entry */
    RR_ALIGN(16) Vec4 pos;      /* metres */
    float   distance;           /* to the listener */
    float   nearScale;          /* louder close by */
    int32_t started;            /* voices started this frame, four at most */
    int16_t idling;             /* which idling sound it makes before the start */
    uint8_t unk_9e[2];
    int32_t clearedOnSetup160;
    int16_t hold;               /* 0 running, 1 held, 2 just released */
    int16_t mute;               /* the same, asked for this car alone */
    int32_t pitchRise;          /* the boost's sound climbs while it plays */
    float   revScale;
    float   lastBoost;          /* the turbo's pressure, */
    float   boostBlowLevel;     /* and how loud it blows off */
    int32_t wallPan;
    int32_t wallSide;           /* 0 none near, 1 right, 2 left */
    float   wallVolume;
    int16_t run;                /* ENGINE_... */
    uint8_t unk_c6[2];
    Slot    slot[2][16];        /* the engine's sounds, and the shared ones */
    int32_t lastGear;
    int32_t lastGasLevel;
    int32_t lastView;
    uint8_t unk_754[12];
    RR_ALIGN(16) Vec4 last;     /* where it was a frame ago */
} CEngineSound;
RR_SIZE32(CEngineSound, 0x770);
RR_OFF32(CEngineSound, revHist, 0x3c);
RR_OFF32(CEngineSound, toneMix, 0x6c);
RR_OFF32(CEngineSound, pos, 0x80);
RR_OFF32(CEngineSound, hold, 0xa4);
RR_OFF32(CEngineSound, run, 0xc4);
RR_OFF32(CEngineSound, slot, 0xc8);
RR_OFF32(CEngineSound, lastGear, 0x748);
RR_OFF32(CEngineSound, last, 0x760);

extern CEngineSound g_engineSounds[12];
/* Per surface: the tones of the two tyre noises; and of the noise on either side of the road. */
extern const uint8_t g_surfaceToneR[8] RR_DATA(0x1d4a48);
extern const uint8_t g_surfaceToneS[8] RR_DATA(0x1d4a50);
extern const uint8_t g_sideNoiseTone[8] RR_DATA(0x1d4a58);

int CEngineSound_StartVoice(CEngineSound *self, float vol, uint16_t name, uint8_t tone, int16_t pan, int16_t pitch, int i, int j);
int CEngineSound_StartFlatVoice(CEngineSound *self, float vol, uint16_t name, uint8_t tone, int16_t pan, int16_t pitch, int i, int j);
int CEngineSound_StopVoice(CEngineSound *self, int i, int j);
int CEngineSound_UpdateVoice(CEngineSound *self, float vol, int16_t pan, int16_t pitch, int i, int j, int force);
int CEngineSound_ReapVoice(CEngineSound *self, int i, int j);
float CEngineSound_ViewVolume(CEngineSound *self, int sel, const Sample *s);
float CEngineSound_SampleStrength(CEngineSound *self, int ended, const Sample *s, int i, int16_t *pan);
void CEngineSound_StepRow(CEngineSound *self, int row, int add, int start);
void CEngineSound_Setup(CEngineSound *self, CRidgeCar *car);
void CEngineSound_Step(CEngineSound *self, int start);
void CEngineSound_StepHold(CEngineSound *self);
void CEngineSound_SetMute(CEngineSound *self, int16_t on);
void CEngineSound_Stop(CEngineSound *self);
void CEngineSound_StepSurfaceTones(CEngineSound *self);
void CEngineSound_StepWall(CEngineSound *self);
void CEngineSound_StepSideNoise(CEngineSound *self);

#endif

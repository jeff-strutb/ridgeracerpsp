/* SoundEmitter.h: a car's or the course's set of driven sounds (src/sound/SoundEmitter.cpp), and the
   curves they follow (EngineCurve.c; SoundMath.h reads them). */
#ifndef RR_SOUND_SOUNDEMITTER_H
#define RR_SOUND_SOUNDEMITTER_H

#include "sound/NuSound.h"
#include "sound/SoundFiles.h"

/* Slot.state */
enum { SLOT_FREE, SLOT_2D, SLOT_3D };

/* One sound of a set: its voice, and its pitch and volume over the revs or the speed, a value for
   every tenth of 0 to 1270. */
typedef struct Slot {
    int32_t  wait;              /* milliseconds since it could have started */
    int32_t  state;             /* SLOT_... */
    SoundReq req;
    float   *pitchCurve;
    float   *volumeCurve;
} Slot;
RR_SIZE32(Slot, 0x34);
RR_OFF32(Slot, pitchCurve, 0x2c);

typedef struct CEmitter {
    SampleSet *set;
    Slot slot[16];              /* only the curves are used here */
} CEmitter;
RR_SIZE32(CEmitter, 0x344);

extern CEmitter g_carEmitters[12];              /* the cars' engines */
extern CEmitter g_mapEmitter;                   /* the sounds every car makes: tyres, walls, wind */

/* rec: the set; its tones are given here for the shared one (kind not 0), so it is written to. */
void CEmitter_BuildCurves(CEmitter *self, int kind, SampleSet *rec);
void CEmitter_FreeCurves(CEmitter *self);

/* EngineCurve.c: a curve through ten points (a, b), and its value where a is xi. */
extern float g_engineCurvePoints[2][10];
void EvaluateEngineCurve(int step, float *a, float *b);
float InvertEngineCurve(int xi, const int16_t *a, const int16_t *b);
#endif

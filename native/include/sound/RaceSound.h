/* RaceSound.h: the sounds of a race: every car's, and where they are heard from
   (src/sound/RaceSound.cpp). */
#ifndef RR_SOUND_RACESOUND_H
#define RR_SOUND_RACESOUND_H

#include "sound/EngineSound.h"

typedef struct RaceView RaceView;               /* sequence/RaceView.h */

/* A step of an idling sound, three frames long (the file "Data" of the package "Idling" holds six
   sounds of 160 steps). */
typedef struct IdlingStep {
    int8_t revs;                /* hundreds */
    int8_t level;
} IdlingStep;
typedef struct Idling {
    IdlingStep step[160];
} Idling;
RR_SIZE32(Idling, 0x140);

/* CRaceSound.wall: what stands beside the course, a value for every two metres. */
enum {
    WALL_LEFT, WALL_RIGHT, WALL_COURSE_NOISE, WALL_ECHO_LEFT = 4, WALL_ECHO_RIGHT,
    WALL_SIDE_TONE = 8,         /* left, right */
    WALL_SIDE_VOLUME = 10,
    WALL_TABLES = 12
};

typedef struct CRaceSound {
    const char *sequenceRow;    /* the race's row of the race table */
    int32_t count;              /* cars */
    uint8_t unk_08[8];
    int16_t hold;               /* 0 running, 1 held, 2 just released */
    int32_t wallSize;           /* bytes of one wall table */
    uint8_t unk_18[60];
    int32_t frames;
    const int8_t *wall[WALL_TABLES];
    const RaceView *camera;     /* the listener's */
    RR_ALIGN(16) Vec4 listener; /* metres, as of the last frame */
    uint8_t unk_a0[96];
    int32_t sample[64];         /* the engine samples in use */
    int32_t nSample;
    int32_t nEmitter;
    int32_t busRoom[4];         /* voices left in the first four voice groups */
    int32_t busRoomTotal;
    uint8_t unk_21c[4];
    int32_t startArgument;
    float   fade;               /* a wireless race's sound going out; below 1 it falls */
    const Idling *idling[6];
} CRaceSound;
RR_SIZE32(CRaceSound, 0x240);
RR_OFF32(CRaceSound, frames, 0x54);
RR_OFF32(CRaceSound, camera, 0x88);
RR_OFF32(CRaceSound, listener, 0x90);
RR_OFF32(CRaceSound, sample, 0x100);
RR_OFF32(CRaceSound, busRoom, 0x208);
RR_OFF32(CRaceSound, startArgument, 0x220);
RR_OFF32(CRaceSound, idling, 0x228);

extern CRaceSound g_raceSound;

void CRaceSound_UnusedSoundHook(CRaceSound *self);
void CRaceSound_PlanEngineSamples(CRaceSound *self);
void CRaceSound_RequestFreeScenes(CRaceSound *self);
void CRaceSound_RequestScenes(CRaceSound *self);
void CRaceSound_LoadBanks(CRaceSound *self);
int CRaceSound_IsReady(CRaceSound *self);
/* sequenceRow, carCount and argument are not read; cars: the player's first, as they stand. */
void CRaceSound_Start(CRaceSound *self, const char *sequenceRow, int carCount, CRidgeCar *const *cars,
                      const RaceView *camera, int argument);
void CRaceSound_Update(CRaceSound *self, int flags);    /* once a frame; bit 0: hold the sound */
void CRaceSound_StopEngines(CRaceSound *self);
void CRaceSound_End(CRaceSound *self);
void CRaceSound_StepHold(CRaceSound *self, int hold);

#endif

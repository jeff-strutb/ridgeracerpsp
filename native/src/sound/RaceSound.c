/* The sounds of a race: works out which engine samples its cars need, loads their banks, starts every
   car's sound, and each frame moves the listener with the camera, mutes all but the nearest rivals of
   a big wireless race, and fades that race's sound out at its end. */
#include <stdio.h>

#include "race/MapManager.h"
#include "sequence/InfoBase.h"
#include "sequence/RacePace.h"
#include "sequence/RaceView.h"
#include "sequence/SequenceManager.h"
#include "sound/EngineSound.h"
#include "sound/RaceSound.h"
#include "sound/SasVoice.h"
#include "sound/Sound.h"
#include "sound/Sound3D.h"
#include "sound/SoundBus.h"
#include "system/DataBase.h"
#include "system/MainLoopJob.h"

CRaceSound g_raceSound;

/* The sound stays held while the race is paused. */
static int Busy(void)
{
    return g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused;
}

/* The file with the engine sounds of car i, 0 the player's. */
static SampleSet *CarSamples(int i)
{
    DbRow car = i == 0 ? CSequence_GetPlayerCar(&g_sequence, 0) : CSequence_GetRival(&g_sequence, i - 1);
    char name[48];

    snprintf(name, sizeof name, "%s%s", i == 0 ? "" : "com_", CDataBase_Get(&g_carDataBase, "CarName", car.name, 0, 0));
    return CPackage_FindFile(&g_engineSound, name);
}

static void CountFreeVoices(CRaceSound *self)
{
    int i;

    for (i = 0; i < 4; i++)
        self->busRoom[i] = BusLevel2(i) - BusLevel1(i);
    self->busRoomTotal = self->busRoom[0] + self->busRoom[1] + self->busRoom[2] + self->busRoom[3];
}

/* @from 0x01ca78
   Does nothing. */
void CRaceSound_UnusedSoundHook(CRaceSound *self)
{
}

/* @from 0x01ca80
   Lists the engine samples the race's cars use, each once and in order. */
void CRaceSound_PlanEngineSamples(CRaceSound *self)
{
    int i, j, k;

    self->nSample = 0;
    self->count = g_rivalCars.rivalCount + 1;
    for (i = 0; i < self->count; i++) {
        const SampleSet *list = CarSamples(i);

        for (j = 0; j < list->count; j++) {
            for (k = 0; k < self->nSample; k++)
                if (self->sample[k] == list->samples[j].name)
                    break;
            if (k == self->nSample && k < (int)RR_COUNT(self->sample))
                self->sample[self->nSample++] = list->samples[j].name;
        }
    }
    for (i = 0; i < self->nSample; i++) {
        for (j = 0; j < self->nSample; j++) {
            int other = self->sample[j], mine = self->sample[i];

            if (other > mine) {
                self->sample[i] = other;
                self->sample[j] = mine;
            }
        }
    }
}

/* @from 0x01cd54
   Asks for the packages with the samples themselves: the race's and every engine's. */
void CRaceSound_RequestFreeScenes(CRaceSound *self)
{
    char name[48];
    int i;

    CSequence_RequestScene(&g_sequence, "Sound_Race_Free");
    for (i = 0; i < self->nSample; i++) {
        snprintf(name, sizeof name, "EngineSampleE%03d_Free", self->sample[i] + 1);
        CSequence_RequestScene(&g_sequence, name);
    }
}

/* @from 0x01cdf4
   Asks for the packages with the course's wall tables, the idling sounds and the engine banks'
   headers. */
void CRaceSound_RequestScenes(CRaceSound *self)
{
    char name[48];
    int i;

    snprintf(name, sizeof name, "WallSound_%s", CSequence_GetCourse(&g_sequence).name);
    CSequence_RequestScene(&g_sequence, name);
    CSequence_RequestScene(&g_sequence, "Idling");
    for (i = 0; i < self->nSample; i++) {
        snprintf(name, sizeof name, "EngineSampleE%03d", self->sample[i] + 1);
        CSequence_RequestScene(&g_sequence, name);
    }
}

/* @from 0x01cec4
   Loads the race's bank and the engines', and builds the curves of every car's sounds and of the
   shared ones. */
void CRaceSound_LoadBanks(CRaceSound *self)
{
    char name[48];
    BankHeader *hd;
    int i;

    hd = CPackage_FindFile(&g_soundCommonPackage, "Race");
    CSound_PushBank(&g_sound, hd, CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, "Sound_Race_Free"), "RaceBd"), 1, NULL);
    for (i = 0; i < self->nSample; i++) {
        snprintf(name, sizeof name, "EngineSampleE%03d", self->sample[i] + 1);
        hd = CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, name), "Hd");
        snprintf(name, sizeof name, "EngineSampleE%03d_Free", self->sample[i] + 1);
        CSound_PushBank(&g_sound, hd, CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, name), "Bd"), 1, NULL);
    }
    for (i = 0; i < self->count; i++) {
        CEmitter_BuildCurves(&g_carEmitters[i], 0, CarSamples(i));
        self->nEmitter++;
    }
    CEmitter_BuildCurves(&g_mapEmitter, 1, CPackage_FindFile(&g_soundCommonPackage, "MapDat"));
    ResetSasVoices();
}

/* @from 0x01d174
   Whether the race's sound is ready: always. */
int CRaceSound_IsReady(CRaceSound *self)
{
    return 1;
}

/* @from 0x01d17c
   Starts the race's sound: sets every car's up, finds the idling sounds and the wall tables, counts
   the free voices and sets the effects' volumes, lower in a replay of the second kind. */
void CRaceSound_Start(CRaceSound *self, const char *sequenceRow, int carCount, CRidgeCar *const *cars,
                      const RaceView *camera, int argument)
{
    const Idling *idling;
    const int8_t *wall;
    int i, percent;

    self->sequenceRow = sequenceRow;
    if (camera)
        self->camera = camera;
    self->startArgument = argument;
    self->frames = 0;
    self->fade = 1.0f;
    for (i = 0; i < self->count; i++) {
        g_engineSounds[i].id = i;
        CEngineSound_Setup(&g_engineSounds[i], cars[i]);
    }
    self->hold = Busy();
    idling = CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, "Idling"), "Data");
    for (i = 0; i < 6; i++)
        self->idling[i] = idling + i;
    CountFreeVoices(self);
    self->wallSize = (g_courseLength / 2 + 15) / 16 * 16;
    wall = CPackage_FindFile(CSequence_FindScenePlayer(&g_sequence, "WallSound_"), "Dat");
    for (i = 0; i < WALL_TABLES; i++)
        self->wall[i] = wall + i * self->wallSize;
    percent = g_raceInfo->replay == 2 ? 70 : 100;
    for (i = VOLUME_BUS_10; i <= VOLUME_BUS_15; i++)
        CSound_SetVolumePercent(&g_sound, i, percent);
    SetBusPanVolume(1, 64, 0.0f);
}

/* Of the rivals 1 to count - 1 leaves the three nearest to the listener sounding. */
static void MuteFarRivals(CRaceSound *self)
{
    int sel[3] = {1, 2, 3};
    float max = 0.0f;           /* the farthest of the three */
    int far = 0;
    int i, k;

    for (i = 1; i < 4; i++) {
        if (max < g_engineSounds[i].distance) {
            max = g_engineSounds[i].distance;
            far = i;
        }
    }
    for (i = 4; i < self->count; i++) {
        if (max < g_engineSounds[i].distance)
            continue;
        for (k = 0; k < 3; k++)
            if (far == sel[k])
                sel[k] = i;
        max = 0.0f;
        far = 0;
        for (k = 0; k < 3; k++) {
            if (max < g_engineSounds[sel[k]].distance) {
                max = g_engineSounds[sel[k]].distance;
                far = sel[k];
            }
        }
    }
    for (i = 1; i < self->count; i++)
        CEngineSound_SetMute(&g_engineSounds[i], 1);
    for (i = 0; i < 3; i++)
        CEngineSound_SetMute(&g_engineSounds[sel[i]], 0);
}

/* @from 0x01d4b8
   The step of a frame: places the listener at the camera, with its speed since the last frame (none
   when the camera cuts) and the way it looks. A wireless race's sound fades out over a hundred frames
   once fade is below 1, and is then held; any other is held by bit 0 of flags. Then every car's sound
   steps, and the free voices are counted again. */
void CRaceSound_Update(CRaceSound *self, int flags)
{
    const RaceView *cam = self->camera;
    Vec4 pos = v4_make(cam->base.pos.x / 1000.0f, cam->base.pos.y / 1000.0f, cam->base.pos.z / 1000.0f, 1.0f);
    Vec4 vel = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
    Vec4 front = v4_make(0.0f, 0.0f, -1.0f, 1.0f);
    Vec4 up = v4_make(0.0f, 1.0f, 0.0f, 1.0f);
    Angle a = { cam->angleY };
    int i;

    if (!cam->cameraCut)
        vel = v4_make(pos.x - self->listener.x, pos.y - self->listener.y, pos.z - self->listener.z, 0.0f);
    WrapAngleSplitTurn(&a);
    RotatePair(a, &front.z, &front.x);
    Sound3DSetListener(&pos, &vel, &front, &up);
    if (g_raceInfo->sequenceNumber == 3) {
        if (self->fade < 1.0f && 0.0f <= self->fade) {
            CSound_SetVolumePercent(&g_sound, VOLUME_MASTER, (int)(self->fade * 100.0f));
            SetBusPanVolume(1, 64, self->fade);
            self->fade = self->fade - 0.01f;
        } else if (self->fade <= 0.0f) {
            CRaceSound_StepHold(self, 1);
        }
        if (self->count >= 4)
            MuteFarRivals(self);
    } else {
        CRaceSound_StepHold(self, flags & 1);
    }
    CEngineSound_Step(&g_engineSounds[0], 3);
    for (i = 1; i < self->count; i++)
        CEngineSound_Step(&g_engineSounds[i], 3);
    self->frames++;
    CountFreeVoices(self);
    self->listener = pos;
}

/* @from 0x01d934
   Stops every car's sound. */
void CRaceSound_StopEngines(CRaceSound *self)
{
    int i;

    for (i = 0; i < self->count; i++)
        CEngineSound_Stop(&g_engineSounds[i]);
}

/* @from 0x01d994
   Ends the race's sound: frees the curves and the banks, silences the effects' buses and gives the
   master volume back. */
void CRaceSound_End(CRaceSound *self)
{
    int i;

    while (self->nEmitter > 0) {
        self->nEmitter--;
        CEmitter_FreeCurves(&g_carEmitters[self->nEmitter]);
    }
    while (self->nSample > 0) {
        self->nSample--;
        CSound_PopBank(&g_sound);
    }
    for (i = 0; i < 6; i++)
        self->idling[i] = NULL;
    CEmitter_FreeCurves(&g_mapEmitter);
    CSound_PopBank(&g_sound);
    for (i = VOLUME_BUS_10; i <= VOLUME_BUS_15; i++)
        CSound_SetVolumePercent(&g_sound, i, 0);
    CSound_SetVolumePercent(&g_sound, VOLUME_MASTER, 100);
    SetBusPanVolume(1, 64, 0.8f);
    nuSoundKeyAllOff();
}

/* @from 0x01dac0
   Steps the hold: held while the race is paused or when asked to be, released for a frame after it,
   and held before the first frame. */
void CRaceSound_StepHold(CRaceSound *self, int hold)
{
    if (self->hold == 0) {
        self->hold = Busy() | hold;
    } else if (self->hold == 1) {
        self->hold = Busy() | hold;
        if (self->hold == 0)
            self->hold = 2;
    } else {
        self->hold = 0;
    }
    if (self->frames == 0)
        self->hold = 1;
}

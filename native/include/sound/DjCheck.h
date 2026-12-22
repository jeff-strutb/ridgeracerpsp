/* DjCheck.h: the single sounds of a race: hits, jumps, gear changes, the nitro and what flies about
   the course (src/sound/DjCheck.cpp). */
#ifndef RR_SOUND_DJCHECK_H
#define RR_SOUND_DJCHECK_H

#include "rr/rr_math.h"
#include "sound/NuSound.h"

typedef struct CRidgeCar CRidgeCar;             /* race/RidgeCarBase.h */

typedef struct CDjCheck {
    SoundReq ambient[4];        /* the helicopter, the jet, the fireworks, the plane */
    int32_t  boostStarted;
    int32_t  fullGauges;
    int32_t  wallWait;          /* frames until the next hit is heard */
    int32_t  carWait;
} CDjCheck;
RR_SIZE32(CDjCheck, 0xa0);

extern float g_djWallHitPan;
extern float g_djWallHitDamage;
extern float g_djCarHitPan;
extern float g_djCarHitDamage;
extern SoundReq g_djBoostSound;

void CDjCheck_Init(CDjCheck *self);
void DjClearCheckState(CDjCheck *self);
void DjCheckStep(CDjCheck *self);               /* once a frame */
void DjCheckWallHit(CDjCheck *self);
void DjCheckCarHit(CDjCheck *self);
void DjCheckCarSound3(CDjCheck *self);          /* landing after a jump */
void DjCheckCarSound4(CDjCheck *self);          /* the gear change */
void DjCheckBoostStart(CDjCheck *self);
void DjCheckAmbient(CDjCheck *self);
void DjCheckBoostGauges(CDjCheck *self);
void DjCheckFinalLap(CDjCheck *self);
CRidgeCar *DjGetPlayerCar(CDjCheck *self);
int DjCountRaceCars(CDjCheck *self);
CRidgeCar *DjGetCar(CDjCheck *self, int i);
CRidgeCar *DjGetNthRaceCar(CDjCheck *self, int n);
float DjDistanceToPlayer(CDjCheck *self, CRidgeCar *c);
int DjIsRaceState0(CDjCheck *self);
int DjIsRaceState5(CDjCheck *self);
int DjIsRacing(CDjCheck *self);
int DjIsRaceMode2(CDjCheck *self);
int DjIsRaceMode3(CDjCheck *self);
int DjRandomPositive(CDjCheck *self);
/* id: 0 to 13, see DjCheckSoundNumber. Positions are the course's, 1000 to a metre. */
void DjPlayFlatCheckSound(CDjCheck *self, int id, float vol, float pan, SoundReq *h);
void DjPlayCheckSound3D(CDjCheck *self, int id, float vol, Vec3 p, Vec3 v, SoundReq *h);
void DjMoveSound3D(CDjCheck *self, Vec3 p, Vec3 v, SoundReq *h);
void DjStopSound(CDjCheck *self, SoundReq *h);
/* The original's name; it is not 0 when the sound does not play any more. */
int DjIsSoundPlaying(CDjCheck *self, SoundReq *h);
int DjCheckSoundNumber(CDjCheck *self, int id);

#endif

/* CheckRanking.h: CCheckRanking, the order of a race: by laps and distance while the cars drive, by time once
 * they have finished.
 */
#ifndef RACE_CHECKRANKING_H
#define RACE_CHECKRANKING_H

#include "race/RidgeCarBase.h"
#include "rr/rr_types.h"

typedef struct CCarJobCtrlPSP CCarJobCtrlPSP;   /* race/CarJobCtrl.h */

typedef struct LapPair {
    int32_t a, b;
} LapPair;
RR_SIZE32(LapPair, 0x8);

/* A car's record (the decomp's Component::Entry). */
typedef struct CheckRankingEntry {
    CRidgeCar *car;
    int32_t lap;                /* 0 when the ranking is not by laps */
    float dist;                 /* along the lap */
    int32_t time;               /* its finishing time in the first order, */
    int32_t time2;              /* and in the second */
    int32_t done;
    int32_t index;              /* its number in the controller */
} CheckRankingEntry;
RR_SIZE32(CheckRankingEntry, 0x1c);

typedef struct CCheckRanking {
    CheckRankingEntry *m_pSortBuffers;
    int32_t count;
    CRidgeCar *playerCar;
    LapPair lapPair;            /* kept from the start, not read */
    int32_t carFinished;        /* a car has finished: the others get their times worked out */
    CRidgeCar **m_pStandingCarBuffer;
    CCarJobCtrlPSP *carCtrl;
    float courseLength;
} CCheckRanking;
RR_SIZE32(CCheckRanking, 0x24);

extern int32_t g_lapOffset;             /* added to every car's laps */
extern int32_t g_rankByLaps;

/* Not 0 when b is ahead of a. */
int CompareFirstOrder(const CheckRankingEntry *a, const CheckRankingEntry *b);
int CompareSecondOrder(const CheckRankingEntry *a, const CheckRankingEntry *b);
int CheckRankingEntry_IsBehind(const CheckRankingEntry *self, int lap, int time, int done, float dist);
int CheckRankingEntry_IsBehindSecondOrder(const CheckRankingEntry *self, int lap, int time, int done, float dist);
void CheckRankingEntry_Refresh(CheckRankingEntry *self);

void CCheckRanking_Init(CCheckRanking *self);           /* the constructor; a race starts with InitCheckRanking */
void CCheckRanking_Fini(CCheckRanking *self);
/* single: only the player's second car, the ghost, is ranked beside the player's; else the other cars. */
void CCheckRanking_InitCheckRanking(CCheckRanking *self, CCarJobCtrlPSP *ctrl, LapPair laps, int single,
                                    float courseLength);
void CCheckRanking_RefreshAll(CCheckRanking *self);
void CCheckRanking_SortFirstOrder(CCheckRanking *self, int from);
void CCheckRanking_SortSecondOrder(CCheckRanking *self);
void CCheckRanking_WriteResult(CCheckRanking *self);    /* to g_raceResult */
void CCheckRanking_FreeRecords(CCheckRanking *self);
int CCheckRanking_GetPlayerPlace(CCheckRanking *self);  /* -1 when it is not there */
CRidgeCar *CCheckRanking_GetPlayerCar(CCheckRanking *self);
void CCheckRanking_MarkPlayerFinished(CCheckRanking *self, int time, int time2);
void CCheckRanking_UpdateRace(CCheckRanking *self);
void CCheckRanking_UpdateTimeAttack(CCheckRanking *self);
void CCheckRanking_UpdateRaceRanking(CCheckRanking *self);
void CCheckRanking_UpdateTimeAttackRanking(CCheckRanking *self);

/* x * 10800 * n / count * 1.024; 0 when count is not positive. */
float SectorDistanceToTime(int count, int n, float x);

#endif

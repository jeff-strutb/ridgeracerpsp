/* GameModeJob.h: the jobs' base class, and the job the main loop steps, which owns one job per game
 * mode and switches between them. */
#ifndef SYSTEM_GAMEMODEJOB_H
#define SYSTEM_GAMEMODEJOB_H

#include "rr/rr_types.h"

/* Ng::CJob: something started, stepped once a frame until it says it is over, and ended. */
typedef struct CJob CJob;
typedef struct CJobVtbl {
    void (*Begin)(CJob *self);
    int  (*Step)(CJob *self);           /* not 0: it is over */
    void (*End)(CJob *self);
} CJobVtbl;
RR_SIZE32(CJobVtbl, 0xc);
struct CJob {
    const CJobVtbl *vt;
};
RR_SIZE32(CJob, 0x4);

static inline void CJob_Begin(CJob *j) { j->vt->Begin(j); }
static inline int  CJob_Step(CJob *j)  { return j->vt->Step(j); }
static inline void CJob_End(CJob *j)   { j->vt->End(j); }

typedef struct CModeJob CModeJob;       /* sequence/ModeJobScript.h; its first member is a CJob */

/* System::CGameModeJob. */
typedef struct CGameModeJob {
    CJob base;
    int32_t mode;
    int32_t nextMode;
    CModeJob *job;                      /* the running mode's, NULL before the first */
    uint32_t seed;                      /* the random number generator, stepped every frame */
    int32_t frames;                     /* play time */
    uint8_t clearedAtStart24;
} CGameModeJob;
RR_SIZE32(CGameModeJob, 0x1c);
RR_OFF32(CGameModeJob, job, 0xc);

extern CGameModeJob g_gameModeJob;
extern const CJobVtbl g_CGameModeJobVtbl;

void CGameModeJob_Init(CGameModeJob *self);
void CGameModeJob_Begin(CGameModeJob *self);
int  CGameModeJob_Step(CGameModeJob *self);             /* always 0 */
void CGameModeJob_End(CGameModeJob *self);
CModeJob *CGameModeJob_SelectJob(CGameModeJob *self, int mode);
void CGameModeJob_RequestMode(CGameModeJob *self, int mode);   /* done at the end of the frame */
void CGameModeJob_SwitchMode(CGameModeJob *self);
/* Makes the mode jobs and the game mode job (the original's static constructors); call it once
   before the main loop starts. The mode jobs themselves (g_titleModeJob ...) are declared in their
   own headers in sequence/. */
void GameModeJob_InitStatics(void);

#endif

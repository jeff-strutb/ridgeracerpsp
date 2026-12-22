/* Environ.h: the sound that surrounds a course (src/sound/Environ.cpp). */
#ifndef RR_SOUND_ENVIRON_H
#define RR_SOUND_ENVIRON_H

#include "sound/EnvBank.h"
#include "sound/Voice.h"

typedef struct CEnviron {
    CEnvBank *bank;             /* what the sequence manager calls g_envBank */
    CVoice    player;
} CEnviron;
RR_SIZE32(CEnviron, 0x28);

extern CEnviron g_environ;

void CEnviron_Init(CEnviron *self);
void CEnviron_Fini(CEnviron *self);
int CEnviron_Start(CEnviron *self);
void CEnviron_Stop(CEnviron *self);

#endif

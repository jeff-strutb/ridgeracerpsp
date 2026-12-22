/* VoiceGroups.h: how many voices each kind of sound may take (src/sound/VoiceGroups.cpp). */
#ifndef RR_SOUND_VOICEGROUPS_H
#define RR_SOUND_VOICEGROUPS_H

#include "rr/rr_types.h"

typedef struct VoiceGroup {
    int32_t max;
    int32_t count;
    int32_t ch[32];             /* -1 for a free slot */
    int32_t prio[32];
} VoiceGroup;
RR_SIZE32(VoiceGroup, 0x108);

typedef struct CVoiceGroups {
    VoiceGroup m[32];
} CVoiceGroups;
RR_SIZE32(CVoiceGroups, 0x2100);

extern CVoiceGroups *g_voiceGroups;

void CVoiceGroups_SetUp(CVoiceGroups *self);
void CVoiceGroups_ShutDown(CVoiceGroups *self);
void CVoiceGroups_FreeVoice(CVoiceGroups *self, int ch);
void CVoiceGroups_StopGroup(CVoiceGroups *self, int grp);
int CVoiceGroups_FreeSlots(CVoiceGroups *self, int grp);
int CVoiceGroups_VoiceLimit(CVoiceGroups *self, int grp);
int CVoiceGroups_FindSlot(CVoiceGroups *self, int prio, int *slot, int grp);
void CVoiceGroups_PutVoice(CVoiceGroups *self, int prio, int slot, int grp, int ch);

void CreateVoiceGroups(void);
void DeleteVoiceGroups(void);
void FreeGroupVoice(int ch);
void StopVoiceGroup(int grp);
int GroupFreeSlots(int grp);
int GroupVoiceLimit(int grp);
int FindGroupSlot(int prio, int *slot, int grp);
void PutGroupVoice(int prio, int slot, int grp, int ch);

#endif

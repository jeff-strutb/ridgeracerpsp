/* The voice groups: 32 groups set up from the mixer configuration's GROUP rows, each with a voice
   limit and a table of its voices and their priorities. A sound starting on a full group takes the
   slot of the lowest priority voice (the older one on a tie), stopping it. One global instance
   (g_voiceGroups). */
#include <stdlib.h>

#include "sound/NuSound.h"
#include "sound/SasVoice.h"
#include "sound/SasVoiceTable.h"
#include "sound/SoundBus.h"
#include "sound/VoiceGroups.h"

CVoiceGroups *g_voiceGroups;

/* @from 0x110790
   Sets every configured group up empty with its voice limit. */
void CVoiceGroups_SetUp(CVoiceGroups *self)
{
    GroupRow *row = GetBusGroups();
    int i, j;

    for (i = 0; i < 32; i++) {
        if (row[i].used) {
            self->m[i].max = row[i].value;
            self->m[i].count = 0;
            for (j = 0; j < self->m[i].max; j++) {
                self->m[i].ch[j] = -1;
                self->m[i].prio[j] = -1;
            }
        }
    }
}

/* @from 0x110818
   Does nothing (the groups need no shutdown). */
void CVoiceGroups_ShutDown(CVoiceGroups *self)
{
}

/* @from 0x110820
   Frees voice ch's slot in its group. */
void CVoiceGroups_FreeVoice(CVoiceGroups *self, int ch)
{
    SasVoice *v = GetSasVoice(0, ch);
    int i;

    for (i = 0; i < self->m[v->bus].max; i++) {
        if (self->m[v->bus].ch[i] == ch) {
            self->m[v->bus].ch[i] = -1;
            self->m[v->bus].prio[i] = -1;
            self->m[v->bus].count--;
        }
    }
}

/* @from 0x110918
   Stops every voice of group grp and frees its slots. */
void CVoiceGroups_StopGroup(CVoiceGroups *self, int grp)
{
    int i;

    for (i = 0; i < self->m[grp].max; i++) {
        if (self->m[grp].ch[i] != -1) {
            StopSasVoice(self->m[grp].ch[i]);
            self->m[grp].ch[i] = -1;
            self->m[grp].prio[i] = -1;
            self->m[grp].count--;
        }
    }
}

/* @from 0x1109cc
   Returns group grp's free slots. */
int CVoiceGroups_FreeSlots(CVoiceGroups *self, int grp)
{
    return self->m[grp].max - self->m[grp].count;
}

/* @from 0x1109ec
   Returns group grp's voice limit. */
int CVoiceGroups_VoiceLimit(CVoiceGroups *self, int grp)
{
    return self->m[grp].max;
}

/* @from 0x110a04
   Finds a slot in group grp for a sound of priority prio: the first free one,
   or else the lowest priority voice's (the older on a tie), whose voice is stopped. */
int CVoiceGroups_FindSlot(CVoiceGroups *self, int prio, int *slot, int grp)
{
    int i;
    SasVoice *v;

    *slot = 0;
    if (self->m[grp].max <= 0)
        return NUSOUND_GROUP_EMPTY;
    if (self->m[grp].count >= self->m[grp].max) {
        for (i = 1; i < self->m[grp].max; i++) {
            if (self->m[grp].prio[i] < self->m[grp].prio[*slot]) {
                *slot = i;
                continue;
            }
            if (self->m[grp].prio[i] == self->m[grp].prio[*slot]) {
                if (self->m[grp].prio[i] == -1) {
                    *slot = i;
                } else {
                    SasVoice *a = GetSasVoice(0, self->m[grp].ch[i]);
                    v = GetSasVoice(0, self->m[grp].ch[*slot]);
                    if (v->age < a->age)
                        *slot = i;
                }
            }
        }
        if (prio < self->m[grp].prio[*slot] || self->m[grp].prio[*slot] == -1)
            return NUSOUND_OUTRANKED;
        v = GetSasVoice(0, self->m[grp].ch[*slot]);
        if (v->state == SAS_STARTING) {
            v->state = SAS_FREE;
            UnmarkSasVoiceKeyOn(self->m[grp].ch[*slot]);
        } else {
            MarkSasVoiceKeyOff(self->m[grp].ch[*slot]);
        }
        self->m[grp].ch[*slot] = -1;
        self->m[grp].prio[*slot] = -1;
        self->m[grp].count--;
    } else {
        for (i = 0; i < self->m[grp].max; i++) {
            if (self->m[grp].ch[i] == -1) {
                *slot = i;
                break;
            }
        }
    }
    return 0;
}

/* @from 0x110c74
   Puts voice ch with priority prio into slot of group grp. */
void CVoiceGroups_PutVoice(CVoiceGroups *self, int prio, int slot, int grp, int ch)
{
    self->m[grp].count++;
    self->m[grp].ch[slot] = ch;
    self->m[grp].prio[slot] = prio;
}

/* @from 0x110cac
   Creates the global voice groups and sets them up. */
void CreateVoiceGroups(void)
{
    g_voiceGroups = calloc(1, sizeof *g_voiceGroups);
    CVoiceGroups_SetUp(g_voiceGroups);
}

/* @from 0x110cd8
   Shuts the global voice groups down and deletes them. */
void DeleteVoiceGroups(void)
{
    if (!g_voiceGroups)
        return;
    CVoiceGroups_ShutDown(g_voiceGroups);
    free(g_voiceGroups);
    g_voiceGroups = NULL;
}

/* @from 0x110d24
   Frees voice ch's slot in the global groups. */
void FreeGroupVoice(int ch)
{
    CVoiceGroups_FreeVoice(g_voiceGroups, ch);
}

/* @from 0x110d4c
   Stops every voice of group grp. */
void StopVoiceGroup(int grp)
{
    CVoiceGroups_StopGroup(g_voiceGroups, grp);
}

/* @from 0x110d74
   Returns group grp's free slots. */
int GroupFreeSlots(int grp)
{
    return CVoiceGroups_FreeSlots(g_voiceGroups, grp);
}

/* @from 0x110d98
   Returns group grp's voice limit. */
int GroupVoiceLimit(int grp)
{
    return CVoiceGroups_VoiceLimit(g_voiceGroups, grp);
}

/* @from 0x110dbc
   Finds a slot in group grp for a sound of priority prio. */
int FindGroupSlot(int prio, int *slot, int grp)
{
    return CVoiceGroups_FindSlot(g_voiceGroups, prio, slot, grp);
}

/* @from 0x110df0
   Puts voice ch into a slot of group grp. */
void PutGroupVoice(int prio, int slot, int grp, int ch)
{
    CVoiceGroups_PutVoice(g_voiceGroups, prio, slot, grp, ch);
}

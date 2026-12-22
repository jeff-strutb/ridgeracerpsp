/* The voice groups (retail 0x110790 to 0x110e2c): 32 polyphony groups set up from the mixer
   configuration's GROUP rows (0x10e198), each with a voice limit and a slot table of voices
   and their priorities. A sound starting on a full group takes the slot of the lowest
   priority voice (the older one on a tie), stopping it. One global instance (g_voiceGroups).
   Errors: 0x80000013 for a group with no slots, 0x80000019 when every voice outranks the new
   sound. */

struct VoiceGroup {
    int max;
    int count;
    int ch[32];             /* -1 for a free slot */
    int prio[32];
};

/* A group row of the configuration (0x10e180). */
struct GroupRow {
    int used;
    int value;
};

/* The part of a SAS voice's state used here (0x10d160). */
struct SasVoice {
    unsigned char on;
    char m1[3];
    int age;
    char m8;
    unsigned char group;
};

extern "C" {
GroupRow *GetBusGroups(void);
SasVoice *GetSasVoice(int a, int ch);
void UnmarkSasVoiceKeyOn(int ch);
void MarkSasVoiceKeyOff(int ch);
int StopSasVoice(int ch);
}

class CVoiceGroups {
public:
    VoiceGroup m[32];

    void SetUp();
    void ShutDown();
    void FreeVoice(int ch);
    void StopGroup(int grp);
    int FreeSlots(int grp);
    int VoiceLimit(int grp);
    int FindSlot(int prio, int *slot, int grp);
    void PutVoice(int prio, int slot, int grp, int ch);
};

extern CVoiceGroups *g_voiceGroups;

/* @implements 0x110790 us _ZN12CVoiceGroups5SetUpEv
   WHAT IT DOES: Sets every configured group up empty with its voice limit. */
void CVoiceGroups::SetUp()
{
    GroupRow *row = GetBusGroups();
    int i, j;

    for (i = 0; i < 32; i++) {
        if (row[i].used) {
            m[i].max = row[i].value;
            m[i].count = 0;
            for (j = 0; j < m[i].max; j++) {
                m[i].ch[j] = -1;
                m[i].prio[j] = -1;
            }
        }
    }
}

/* @implements 0x110818 us _ZN12CVoiceGroups8ShutDownEv
   WHAT IT DOES: Does nothing (the groups need no shutdown). */
void CVoiceGroups::ShutDown()
{
}

/* @implements 0x110820 us _ZN12CVoiceGroups9FreeVoiceEi
   WHAT IT DOES: Frees voice ch's slot in its group. */
void CVoiceGroups::FreeVoice(int ch)
{
    SasVoice *v = GetSasVoice(0, ch);
    int i;

    for (i = 0; i < m[v->group].max; i++) {
        if (m[v->group].ch[i] == ch) {
            m[v->group].ch[i] = -1;
            m[v->group].prio[i] = -1;
            m[v->group].count--;
        }
    }
}

/* @implements 0x110918 us _ZN12CVoiceGroups9StopGroupEi
   WHAT IT DOES: Stops every voice of group grp (0x10f608) and frees its slots. */
void CVoiceGroups::StopGroup(int grp)
{
    int i;

    for (i = 0; i < m[grp].max; i++) {
        if (m[grp].ch[i] != -1) {
            StopSasVoice(m[grp].ch[i]);
            m[grp].ch[i] = -1;
            m[grp].prio[i] = -1;
            m[grp].count--;
        }
    }
}

/* @implements 0x1109cc us _ZN12CVoiceGroups9FreeSlotsEi
   WHAT IT DOES: Returns group grp's free slots. */
int CVoiceGroups::FreeSlots(int grp)
{
    return m[grp].max - m[grp].count;
}

/* @implements 0x1109ec us _ZN12CVoiceGroups10VoiceLimitEi
   WHAT IT DOES: Returns group grp's voice limit. */
int CVoiceGroups::VoiceLimit(int grp)
{
    return m[grp].max;
}

/* @draft 0x110a04 us _ZN12CVoiceGroups8FindSlotEiPii
   WHAT IT DOES: Finds a slot in group grp for a sound of priority prio: the first free one,
   or else the lowest priority voice's (the older on a tie), whose voice is stopped.
   DRAFT: 4 words: on a tie retail has the best voice's age in v0 and the other's in v1, here the other
   way round: the age loaded last has the shorter life and is given v0 first. */
int CVoiceGroups::FindSlot(int prio, int *slot, int grp)
{
    int i;

    *slot = 0;
    if (m[grp].max <= 0)
        return 0x80000013;
    if (m[grp].count >= m[grp].max) {
        for (i = 1; i < m[grp].max; i++) {
            if (m[grp].prio[i] < m[grp].prio[*slot]) {
                *slot = i;
                continue;
            }
            if (m[grp].prio[i] == m[grp].prio[*slot]) {
                if (m[grp].prio[i] == -1) {
                    *slot = i;
                } else {
                    SasVoice *a = GetSasVoice(0, m[grp].ch[i]);
                    SasVoice *b = GetSasVoice(0, m[grp].ch[*slot]);
                    if (b->age < a->age)
                        *slot = i;
                }
            }
        }
        if (prio < m[grp].prio[*slot] || m[grp].prio[*slot] == -1)
            return 0x80000019;
        SasVoice *v = GetSasVoice(0, m[grp].ch[*slot]);
        if (v->on == 1) {
            v->on = 0;
            UnmarkSasVoiceKeyOn(m[grp].ch[*slot]);
        } else {
            MarkSasVoiceKeyOff(m[grp].ch[*slot]);
        }
        m[grp].ch[*slot] = -1;
        m[grp].prio[*slot] = -1;
        m[grp].count--;
    } else {
        for (i = 0; i < m[grp].max; i++) {
            if (m[grp].ch[i] == -1) {
                *slot = i;
                break;
            }
        }
    }
    return 0;
}

/* @implements 0x110c74 us _ZN12CVoiceGroups8PutVoiceEiiii
   WHAT IT DOES: Puts voice ch with priority prio into slot of group grp. */
void CVoiceGroups::PutVoice(int prio, int slot, int grp, int ch)
{
    m[grp].count++;
    m[grp].ch[slot] = ch;
    m[grp].prio[slot] = prio;
}

extern "C" {
/* @implements 0x110cac us CreateVoiceGroups
   WHAT IT DOES: Creates the global voice groups and sets them up. */
void CreateVoiceGroups(void)
{
    g_voiceGroups = new CVoiceGroups;
    g_voiceGroups->SetUp();
}

/* @implements 0x110cd8 us DeleteVoiceGroups
   WHAT IT DOES: Shuts the global voice groups down and deletes them. */
void DeleteVoiceGroups(void)
{
    g_voiceGroups->ShutDown();
    if (g_voiceGroups)
        delete g_voiceGroups;
    g_voiceGroups = 0;
}

/* @implements 0x110d24 us FreeGroupVoice
   WHAT IT DOES: Frees voice ch's slot in the global groups. */
void FreeGroupVoice(int ch)
{
    g_voiceGroups->FreeVoice(ch);
}

/* @implements 0x110d4c us StopVoiceGroup
   WHAT IT DOES: Stops every voice of group grp. */
void StopVoiceGroup(int grp)
{
    g_voiceGroups->StopGroup(grp);
}

/* @implements 0x110d74 us GroupFreeSlots
   WHAT IT DOES: Returns group grp's free slots. */
int GroupFreeSlots(int grp)
{
    return g_voiceGroups->FreeSlots(grp);
}

/* @implements 0x110d98 us GroupVoiceLimit
   WHAT IT DOES: Returns group grp's voice limit. */
int GroupVoiceLimit(int grp)
{
    return g_voiceGroups->VoiceLimit(grp);
}

/* @implements 0x110dbc us FindGroupSlot
   WHAT IT DOES: Finds a slot in group grp for a sound of priority prio (0x110a04). */
int FindGroupSlot(int prio, int *slot, int grp)
{
    return g_voiceGroups->FindSlot(prio, slot, grp);
}

/* @implements 0x110df0 us PutGroupVoice
   WHAT IT DOES: Puts voice ch into a slot of group grp (0x110c74). */
void PutGroupVoice(int prio, int slot, int grp, int ch)
{
    g_voiceGroups->PutVoice(prio, slot, grp, ch);
}
}

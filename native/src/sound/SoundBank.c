/* The sound bank list: up to 64 sound banks, each slot holding the bank's name, its samples and
   its header, and a table of every bank's tones. One global instance (g_bankList), used through
   the plain functions at the end of the file. Banks are released last in, first out.

   The samples of a bank stay where the data file has them; what a bank took in the original's
   sound buffer is still counted, so that a bank too many is refused as before. */
#include <stdlib.h>

#include "sound/SoundBank.h"
#include "sound/NuSound.h"
#include "sound/SasVoice.h"

CBankList *g_bankList;

/* The sample a tone plays: the one that begins where the tone says. */
static const BankSample *FindSample(const BankData *data, uint32_t start)
{
    int lo = 0, hi = data->count - 1;

    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (data->samples[mid].start == start)
            return &data->samples[mid];
        if (data->samples[mid].start < start)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return NULL;
}

/* @from 0x10d44c
   Sets the size of the sound buffer and frees every slot. */
void CBankList_AllocBuffer(CBankList *self, uint32_t size)
{
    int i;

    self->cap = size;
    self->used = 0;
    for (i = 0; i < BANK_SLOTS; i++) {
        self->slot[i].name = -1;
        self->slot[i].data = NULL;
        self->slot[i].hdr = NULL;
    }
}

/* @from 0x10d4b0
   Gives the sound buffer back: there is none to free, the samples lie in the data file. */
void CBankList_FreeBuffer(CBankList *self)
{
    self->used = 0;
}

/* @from 0x10d4d4
   Takes the first free slot for a bank (its index returned in *id) and notes where each of its
   tones is; tones made for 48 kHz have their pitch words brought to 44.1 kHz, once. */
int CBankList_AddBank(CBankList *self, BankHeader *h, const BankData *data, uint16_t *id)
{
    BankTone *t;
    int i, j, rescale;

    if (self->cap < self->used + h->size)
        return NUSOUND_BUFFER_FULL;
    for (i = 0; i < BANK_SLOTS; i++) {
        if (self->slot[i].name == -1) {
            self->slot[i].name = h->name;
            *id = (uint16_t)i;
            self->slot[i].data = data;
            self->slot[i].hdr = h;
            break;
        }
    }
    if (i == BANK_SLOTS)
        return NUSOUND_BANKS_FULL;
    self->flag[*id] = h->kind == '3';
    self->used += h->size;
    rescale = 0;
    if (h->rate == 'p') {
        h->rate = 'P';
        rescale = 1;
    }
    t = BankHeader_Tones(h);
    for (j = 0; j < h->count; j++, t++) {
        self->tone[*id][j] = t;
        t->sample = FindSample(data, t->start);
        if (rescale)
            t->rate = (uint16_t)rr_f2i(t->rate * 48.0f / 44.1f + 1.0f);
    }
    return 0;
}

/* @from 0x10d6f8
   Releases the bank in the last slot in use and its space in the buffer. */
int CBankList_ReleaseLast(CBankList *self)
{
    BankHeader *h = NULL;
    int i;

    for (i = BANK_SLOTS - 1; i >= 0; i--) {
        if (self->slot[i].name != -1) {
            h = self->slot[i].hdr;
            self->slot[i].name = -1;
            self->slot[i].data = NULL;
            self->slot[i].hdr = NULL;
            break;
        }
    }
    if (i == -1)
        return NUSOUND_NO_BANKS;
    self->used -= h->size;
    return 0;
}

/* @from 0x10d76c
   The number of tones in slot i's bank. */
uint16_t CBankList_GetToneCount(CBankList *self, int i)
{
    return self->slot[i].hdr->count;
}

/* @from 0x10d788
   The slot holding the bank with this name. */
int CBankList_FindBank(CBankList *self, uint16_t name)
{
    int i;

    for (i = 0; i < BANK_SLOTS; i++)
        if ((uint16_t)self->slot[i].name == name && self->slot[i].hdr)
            return i;
    return NUSOUND_BAD_NAME;
}

/* @from 0x10d7c0
   Returns 0 when slot i holds a bank. */
int CBankList_CheckSlot(CBankList *self, uint16_t i)
{
    if (i >= BANK_SLOTS)
        return NUSOUND_BAD_BANK;
    if (self->slot[i].name == -1 || self->slot[i].hdr == NULL)
        return NUSOUND_BAD_BANK;
    return 0;
}

/* @from 0x10d810
   Releases every bank. */
void CBankList_ReleaseAll(CBankList *self)
{
    int i;

    for (i = 0; i < BANK_SLOTS; i++)
        if (CBankList_ReleaseLast(self) < 0)
            break;
}

/* @from 0x10d858
   Nothing: the id is left as it was. */
void CBankList_SetNothing(CBankList *self, uint16_t i, int32_t *id)
{
    (void)self;
    (void)i;
    (void)id;
}

/* @from 0x10d860
   Tone n of slot i's bank, or NULL. */
BankTone *CBankList_GetTone(CBankList *self, uint16_t i, uint16_t n)
{
    if (CBankList_CheckSlot(self, i) == 0 && n < CBankList_GetToneCount(self, i))
        return self->tone[i][n];
    return NULL;
}

/* @from 0x10d8e4
   Whether slot i's bank is a 3D bank. */
int CBankList_Is3DBank(CBankList *self, uint16_t i)
{
    return self->flag[i];
}

/* @from 0x10d900
   Creates the bank list with a buffer of this size. */
void CreateBankList(uint32_t size)
{
    g_bankList = calloc(1, sizeof *g_bankList);
    CBankList_AllocBuffer(g_bankList, size);
}

/* @from 0x10d93c
   Deletes the bank list. */
void DeleteBankList(void)
{
    if (!g_bankList)
        return;
    CBankList_FreeBuffer(g_bankList);
    free(g_bankList);
    g_bankList = NULL;
}

/* @from 0x10d988
   Loads a bank. */
int LoadBank(BankHeader *h, const BankData *data, uint16_t *id)
{
    return CBankList_AddBank(g_bankList, h, data, id);
}

/* @from 0x10d9bc
   Releases the most recently loaded bank. */
int ReleaseLastBank(void)
{
    return CBankList_ReleaseLast(g_bankList);
}

/* @from 0x10d9dc
   Nothing (the bank list's empty method). */
void BankListSetNothing(uint16_t i, int32_t *id)
{
    CBankList_SetNothing(g_bankList, i, id);
}

/* @from 0x10da0c
   Releases every bank. */
void ReleaseAllBanks(void)
{
    CBankList_ReleaseAll(g_bankList);
}

/* @from 0x10da30
   Returns 0 when slot i holds a bank. */
int IsBankSlotFree(uint16_t i)
{
    return CBankList_CheckSlot(g_bankList, i);
}

/* @from 0x10da58
   The number of tones in slot i's bank. */
uint16_t BankToneCount(int i)
{
    return CBankList_GetToneCount(g_bankList, i);
}

/* @from 0x10da7c
   The slot holding the bank with this name. */
int FindBankByName(uint16_t name)
{
    return CBankList_FindBank(g_bankList, name);
}

/* @from 0x10daa4
   Tone n of slot i's bank, or NULL. */
BankTone *GetBankTone(uint16_t i, uint16_t n)
{
    return CBankList_GetTone(g_bankList, i, n);
}

/* @from 0x10dad4
   Whether slot i's bank is a 3D bank. */
int IsBank3D(uint16_t i)
{
    return CBankList_Is3DBank(g_bankList, i);
}

/* @from 0x10dafc
   Creates the bank list; returns 0. */
int StartBankList(uint32_t size)
{
    CreateBankList(size);
    return 0;
}

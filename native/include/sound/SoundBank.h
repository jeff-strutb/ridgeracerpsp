/* SoundBank.h: the sound banks (src/sound/SoundBank.cpp).

   A bank is a header with its tones, and the sampled sounds they play. Both come out of
   rrdata.bin in this form (convert/conv_sound.c); the samples are the disc's own, decoded to
   16 bit and otherwise untouched. */
#ifndef RR_SOUND_SOUNDBANK_H
#define RR_SOUND_SOUNDBANK_H

#include "rr/rr_types.h"

/* One sampled sound of a bank. */
typedef struct BankSample {
    uint32_t start;             /* where it began in the disc's file: the tones' `start` */
    uint32_t length;            /* samples from the first to the end or the jump back */
    int32_t  loopPoint;         /* where the disc's data jumps back to, -1: it plays once */
    /* What to play. The disc's coding carries the decoder's state over the jump back, so the first
       samples after a jump differ from those after the start: that passage is stored once more
       behind `length`, and the loop closes after it. */
    uint32_t frames;            /* samples stored */
    int32_t  loopStart;         /* loopPoint + the passage, -1: plays once */
    uint32_t loopEnd;           /* length + the passage */
    const int16_t *pcm;
} BankSample;

/* The samples of a bank: the root of an RR_KIND_SOUND_DATA file. */
typedef struct BankData {
    uint32_t size;              /* bytes the bank took in the sound buffer */
    int32_t  count;
    const BankSample *samples;  /* by start */
} BankData;

/* A tone: how a sample is played (80 bytes). */
typedef struct BankTone {
    uint8_t  unk_00[2];
    uint8_t  flags;             /* bit 0: loops; bit 2: see SoundReq.flagBit2 */
    int8_t   bus;               /* voice group */
    uint8_t  priority;
    uint8_t  chance;            /* percent */
    uint8_t  rnd;               /* random variation: pitch bits 0-1, volume 2-3, pan 4-5 */
    uint8_t  curve;             /* volume curve */
    int16_t  linkIdx;           /* tone started along with it, -1 for none */
    uint16_t word10;
    int16_t  linkKind;
    int16_t  unk_0e;
    uint8_t  bus0;              /* mixer bus */
    uint8_t  bus1;              /* effect bus */
    uint8_t  send;              /* how much goes to it, of 127 */
    uint8_t  unk_13;
    int32_t  delay;
    uint16_t rate;              /* pitch word of the sample's own rate: 4096 is 44.1 kHz */
    uint16_t pitch;             /* cents */
    int16_t  pitchRange;
    uint8_t  vol;               /* of 127 */
    int8_t   volRange;
    int8_t   pan;
    int8_t   unk_21;
    int8_t   panRange;
    int8_t   unk_23;
    float    volBase;
    float    minVol;            /* the tone starts only between these volumes */
    float    maxVol;
    uint16_t adsr1;             /* envelope */
    uint16_t adsr2;
    const BankSample *sample;   /* set when the bank is loaded */
    int32_t  size;              /* bytes on the disc */
    uint32_t start;             /* the sample's place in the disc's file */
    float    unk_40[2];
    int32_t  unk_48[2];
} BankTone;
RR_SIZE32(BankTone, 0x50);
RR_OFF32(BankTone, delay, 0x14);
RR_OFF32(BankTone, volBase, 0x24);
RR_OFF32(BankTone, sample, 0x34);

/* How a tone of a 3D bank fades with distance (24 bytes); one per tone, behind the tones. */
typedef struct Sound3DParams {
    float   unk_00[3];
    float   farDist;            /* silent from here */
    float   nearDist;           /* full volume up to here */
    float   midDist;
} Sound3DParams;
RR_SIZE32(Sound3DParams, 0x18);

/* A bank's header; its tones follow it, and in a 3D bank their Sound3DParams. The root of an
   RR_KIND_SOUND_HEADER bank. */
typedef struct BankHeader {
    char     c0;
    char     kind;              /* '3' marks a 3D bank */
    char     c2;
    char     rate;              /* 'p': pitch words made for 48 kHz, brought to 44.1 kHz once,
                                   which leaves 'P' */
    uint8_t  unk_04[2];
    uint16_t name;
    uint16_t count;
    uint8_t  unk_0a[2];
    uint32_t size;              /* of its sample data on the disc */
} BankHeader;
RR_SIZE32(BankHeader, 0x10);

/* Where the tones begin: behind the header, on a tone's own alignment. */
static inline BankTone *BankHeader_Tones(BankHeader *h) { return (BankTone *)(void *)(h + 1); }
static inline Sound3DParams *BankHeader_Params3D(BankHeader *h)
{
    return (Sound3DParams *)(void *)(BankHeader_Tones(h) + h->count);
}

typedef struct BankSlot {
    int32_t name;               /* -1 for a free slot */
    const BankData *data;
    BankHeader *hdr;
} BankSlot;
RR_SIZE32(BankSlot, 0xc);

enum { BANK_SLOTS = 64, BANK_TONES = 196 };

typedef struct CBankList {
    BankSlot  slot[BANK_SLOTS];
    BankTone *tone[BANK_SLOTS][BANK_TONES];
    uint32_t  cap;              /* bytes of sample data allowed, and in use */
    uint32_t  used;
    uint8_t   unk_c708[4];      /* the buffer the PSP copied the samples to */
    int32_t   flag[BANK_SLOTS]; /* it is a 3D bank */
} CBankList;
RR_SIZE32(CBankList, 0xc80c);
RR_OFF32(CBankList, cap, 0xc700);

extern CBankList *g_bankList;

void CBankList_AllocBuffer(CBankList *self, uint32_t size);
void CBankList_FreeBuffer(CBankList *self);
int CBankList_AddBank(CBankList *self, BankHeader *h, const BankData *data, uint16_t *id);
int CBankList_ReleaseLast(CBankList *self);
uint16_t CBankList_GetToneCount(CBankList *self, int i);
int CBankList_FindBank(CBankList *self, uint16_t name);
int CBankList_CheckSlot(CBankList *self, uint16_t i);
void CBankList_ReleaseAll(CBankList *self);
void CBankList_SetNothing(CBankList *self, uint16_t i, int32_t *id);
BankTone *CBankList_GetTone(CBankList *self, uint16_t i, uint16_t n);
int CBankList_Is3DBank(CBankList *self, uint16_t i);

void CreateBankList(uint32_t size);
void DeleteBankList(void);
int LoadBank(BankHeader *h, const BankData *data, uint16_t *id);
int ReleaseLastBank(void);
void BankListSetNothing(uint16_t i, int32_t *id);
void ReleaseAllBanks(void);
int IsBankSlotFree(uint16_t i);         /* 0 when the slot holds a bank */
uint16_t BankToneCount(int i);
int FindBankByName(uint16_t name);
BankTone *GetBankTone(uint16_t i, uint16_t n);
int IsBank3D(uint16_t i);
int StartBankList(uint32_t size);

#endif

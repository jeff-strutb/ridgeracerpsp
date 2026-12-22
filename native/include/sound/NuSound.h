/* NuSound.h: the NU Sound library's sound handle and its C interface (src/sound/NuSound.c,
   SoundBankApi.c, SoundBankRelease.c).

   A sound handle is one record, SoundReq, whichever part of the game holds it: a voice object, a
   bank's effect channel, a delayed start, an engine tone. */
#ifndef RR_SOUND_NUSOUND_H
#define RR_SOUND_NUSOUND_H

#include "rr/rr_types.h"

struct BankHeader;
struct BankData;

/* What the library answers instead of 0 when something is wrong. */
enum {
    NUSOUND_ERROR          = (int)0x80000000,
    NUSOUND_BAD_NAME       = (int)0x8000000f,   /* no bank of that name is loaded */
    NUSOUND_BAD_BANK       = (int)0x80000010,   /* an empty or impossible bank slot */
    NUSOUND_BAD_TONE       = (int)0x80000011,   /* past the bank's last tone */
    NUSOUND_NO_VOICE       = (int)0x80000012,
    NUSOUND_GROUP_EMPTY    = (int)0x80000013,   /* the voice group has no slots */
    NUSOUND_OUT_OF_RANGE   = (int)0x80000017,   /* rejected by its volume range */
    NUSOUND_CHANCE         = (int)0x80000018,   /* rejected by its chance */
    NUSOUND_OUTRANKED      = (int)0x80000019,   /* every voice of the group has more priority */
    NUSOUND_BAD_HANDLE     = (int)0x8000001a,
    NUSOUND_BANKS_FULL     = (int)0x8000001c,
    NUSOUND_NO_BANKS       = (int)0x8000001d,
    NUSOUND_BANK_NUMBER    = (int)0x8000001f,
    NUSOUND_BUFFER_FULL    = (int)0x80000021,
    NUSOUND_NO_ID_POINTER  = (int)0x80000023,
    NUSOUND_NO_STATUS_POINTER = (int)0x80000024,
    NUSOUND_NEGATIVE_VOLUME = (int)0x80000030
};

/* A sound that was started (36 bytes): the voice it plays on and what it was started with. */
typedef struct SoundReq {
    int32_t  ch;            /* its voice, or a negative value or 32 and up for none; in the delay
                               queue the entry's state: -1 free, 0 waiting */
    uint16_t idx;           /* tone */
    uint16_t bank;          /* bank slot */
    int32_t  key;           /* number of this start; the voice holds the same while it is its own */
    int32_t  entryWord10;   /* the tone's word10 */
    float    vol;
    int16_t  pan;
    uint8_t  unk_16[2];
    int32_t  delay;         /* ticks until it starts */
    int16_t  pitch;         /* cents */
    int16_t  bus;
    int32_t  flagBit2;      /* bit 2 of the tone's flags */
} SoundReq;
RR_SIZE32(SoundReq, 0x24);
RR_OFF32(SoundReq, vol, 0x10);
RR_OFF32(SoundReq, flagBit2, 0x20);

/* A tone linked to another: it starts after it (12 bytes). */
typedef struct SoundVoice {
    int32_t id;             /* the linked tone, -1 for none */
    int32_t kind;           /* when it starts */
    int32_t delay;
} SoundVoice;
RR_SIZE32(SoundVoice, 0xc);

extern int32_t g_soundPaused;
extern const char g_productCode[] RR_DATA(0x1d77a8);

int GetRegion(void);
const char *GetProductCode(void);

int StartNuSound(uint32_t bankBytes, const void *config);
int EndNuSound(void);
/* Moves the sound system on by t milliseconds. */
int StepNuSound(int t);
int nuSoundSetPauseMode(int pause);
int NuSoundEmptyCall1(void);
int NuSoundSetOutputMode(int16_t mode);
int16_t NuSoundGetOutputMode(void);
int NuSoundSetMasterVolume(float vol);
float NuSoundGetMasterVolume(void);
int NuSoundEmptyCall2(void);
int NuSoundEmptyCall3(void);
int NuSoundEmptyCall4(void);

/* Starting a tone: by the bank's name (ID) or by its slot (Handle), at full volume or "Set" with
   pan, pitch (cents) and volume, on the tone's own bus or on a given one. */
int nuSoundKeyOnID(uint16_t name, uint16_t tone, SoundReq *r);
int nuSoundKeySetOnID(uint16_t name, uint16_t tone, int16_t pan, int16_t pitch, SoundReq *r, float vol);
int nuSoundKeyOnHandle(uint16_t bank, uint16_t tone, SoundReq *r);
int nuSoundKeySetOnHandle(uint16_t bank, uint16_t tone, int16_t pan, int16_t pitch, SoundReq *r, float vol);
int SoundKeyOnBusPlain(uint16_t name, uint16_t tone, int8_t bus, SoundReq *r);
int SoundKeyOnBus(uint16_t name, uint16_t tone, int8_t bus, int16_t pan, int16_t pitch, SoundReq *r, float vol);
int SoundKeyOnBusHandlePlain(uint16_t bank, uint16_t tone, int8_t bus, SoundReq *r);
int SoundKeyOnBusHandle(uint16_t bank, uint16_t tone, int8_t bus, int16_t pan, int16_t pitch, SoundReq *r, float vol);

int nuSoundKeyOff(SoundReq *r);
int StopVoice(int8_t ch);
int nuSoundKeyAllOff(void);
float SoundVolume(SoundReq *r);
int SoundPan(SoundReq *r);
int SoundPitch(SoundReq *r);
int nuSoundSetVolPanPitch(SoundReq *r, int16_t pan, int16_t pitch, float vol);
int nuSoundSetVol(SoundReq *r, float vol);
int nuSoundSetPan(int16_t pan, SoundReq *r);
int nuSoundSetPitch(int16_t pitch, SoundReq *r);
/* Not 0 when the sound no longer plays. */
int SoundHasEnded(SoundReq *r);
int BusLevel1(int8_t ch);
int BusLevel2(int8_t ch);
int VoicesInUse(void);

/* Banks (SoundBankApi.c, SoundBankRelease.c). */
int NuSoundLoadBank(struct BankHeader *h, const struct BankData *data, uint16_t *id);
int NuSoundReleaseLastBank(void);
int NuSoundGetBankStatus(uint16_t bank, uint16_t *status);      /* 3: loaded, 0: not */
int NuSoundFreeBanks(void);
int GetBankIdByHandle(uint16_t bank, int32_t *id);
int NuSoundReleaseBanks(void);

#endif

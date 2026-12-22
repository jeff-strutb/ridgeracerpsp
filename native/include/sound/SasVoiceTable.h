/* SasVoiceTable.h: the state of the 32 sound voices (src/sound/SasVoiceTable.cpp). */
#ifndef RR_SOUND_SASVOICETABLE_H
#define RR_SOUND_SASVOICETABLE_H

#include "rr/rr_types.h"

enum { SAS_FREE, SAS_STARTING, SAS_PLAYING, SAS_ENDING };

/* A voice (76 bytes). */
typedef struct SasVoice {
    uint8_t  state;             /* SAS_... */
    int32_t  age;               /* frames in this state */
    uint8_t  unk_08;
    uint8_t  bus;               /* voice group */
    uint8_t  curve;
    uint8_t  bus0;              /* mixer bus */
    uint8_t  bus1;              /* effect bus */
    uint8_t  send;
    uint8_t  unk_0e;
    uint8_t  flagBit2;
    int32_t  unk_10;
    int32_t  unk_14;
    float    volBase;
    uint16_t rate;
    int32_t  key;               /* the start it plays, SoundReq.key */
    float    vol;               /* the tone's own volume, pan and pitch */
    int16_t  pan;
    int16_t  pitch;
    float    gain;              /* fading with distance */
    float    pitchScale;        /* Doppler */
    float    setVol;            /* what the game asked for on top */
    int16_t  setPan;
    int16_t  setPitch;
    int16_t  last[4];           /* volumes in use: left, right, and to the effect */
    int16_t  level;
    int16_t  pan2;
    uint16_t sasPitch;
} SasVoice;
RR_SIZE32(SasVoice, 0x4c);
RR_OFF32(SasVoice, volBase, 0x18);
RR_OFF32(SasVoice, gain, 0x2c);
RR_OFF32(SasVoice, sasPitch, 0x48);

typedef struct CSasVoices {
    SasVoice voice[32];
    SasVoice ext[8];
    uint32_t pitchMask;         /* voices waiting for a new pitch, */
    uint32_t onMask;            /* to be keyed on, */
    uint32_t endMask;           /* to be keyed off */
} CSasVoices;
RR_SIZE32(CSasVoices, 0xbec);

extern CSasVoices *g_sasVoices;

void CSasVoices_ClearVoices(CSasVoices *self);
void CSasVoices_TermVoices(CSasVoices *self);
int CSasVoices_UpdateVoices(CSasVoices *self);
SasVoice *CSasVoices_GetVoice(CSasVoices *self, int ext, int ch);
int CSasVoices_FindVoiceByKey(CSasVoices *self, int ext, int key);
int CSasVoices_FindFreeVoice(CSasVoices *self, int ext);
void CSasVoices_StepVoiceStates(CSasVoices *self, uint32_t endFlags);
void CSasVoices_CopyVoiceStates(CSasVoices *self, uint8_t *out);
void CSasVoices_MarkVoicePitch(CSasVoices *self, int ch);
void CSasVoices_SetMarkedVoicePitches(CSasVoices *self);
void CSasVoices_MarkVoiceKeyOn(CSasVoices *self, int ch);
void CSasVoices_UnmarkVoiceKeyOn(CSasVoices *self, int ch);
void CSasVoices_KeyOnVoices(CSasVoices *self);
void CSasVoices_MarkVoiceKeyOff(CSasVoices *self, int ch);
void CSasVoices_KeyOffVoices(CSasVoices *self);

void CreateSasVoices(void);
void ClearSasVoices(void);
void DeleteSasVoices(void);
int UpdateSasVoices(void);
SasVoice *GetSasVoice(int ext, int ch);
int FindSasVoiceByKey(int ext, int key);
int FindFreeSasVoice(int ext);
void CopySasVoiceStates(uint8_t *out);
/* endFlags: the voices not sounding, one bit each. */
void StepSasVoiceStates(uint32_t endFlags);
void MarkSasVoicePitch(int ch);
void SetMarkedPitches(void);
void MarkSasVoiceKeyOn(int ch);
void UnmarkSasVoiceKeyOn(int ch);
void KeyOnMarkedVoices(void);
void MarkSasVoiceKeyOff(int ch);
void KeyOffMarkedVoices(void);

#endif

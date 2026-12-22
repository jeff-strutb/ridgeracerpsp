/* SoundBus.h: the mixer's buses and their configuration (src/sound/SoundBus.cpp,
   SoundBusConfig.cpp). */
#ifndef RR_SOUND_SOUNDBUS_H
#define RR_SOUND_SOUNDBUS_H

#include "rr/rr_types.h"

/* A bus as the configuration describes it (16 bytes). */
typedef struct BusDef {
    int32_t used;
    int16_t parent;             /* -1 at the root */
    uint8_t unk_06[2];
    float   vol;
    int16_t pan;                /* 64 is the centre */
    int16_t fx;                 /* effect it sends to, -1 for none */
} BusDef;
RR_SIZE32(BusDef, 0x10);

/* An effect (136 bytes): up to 32 values, whole numbers or fractions as they were written. */
typedef struct FxDef {
    int32_t used;
    int32_t size;               /* bytes of values */
    union {
        struct {
            int32_t type;       /* reverb type, from 1; 0 none */
            int32_t volL;       /* how much of it is heard, of 4096 */
            int32_t volR;
        };
        int32_t i[32];
        float   f[32];
    } v;
} FxDef;
RR_SIZE32(FxDef, 0x88);

/* A voice group's limit. */
typedef struct GroupRow {
    int32_t used;
    int32_t value;
} GroupRow;
RR_SIZE32(GroupRow, 8);

typedef struct Sound3DConfig {
    float distanceRange;
    float distance;
    float dopplerRange;
    float dopplerLimit;
    float priorityRate;
    float attenuationRange;
} Sound3DConfig;
RR_SIZE32(Sound3DConfig, 0x18);

typedef struct SoundConfig {
    BusDef   bus[32];
    FxDef    fx[32];
    GroupRow group[32];
    Sound3DConfig sound3d;
} SoundConfig;
RR_SIZE32(SoundConfig, 0x1418);

/* A live bus (32 bytes). */
typedef struct Bus {
    BusDef *def;
    float   vol;
    int16_t pan;
    int16_t fx;
    int8_t  state;              /* 0 unused, 1 active, 2 fading */
    int32_t count;              /* fade ticks left */
    float   target;
    float   step;
    int32_t dirty;              /* the effect it sends to has changed */
} Bus;
RR_SIZE32(Bus, 0x20);

typedef struct FxSlot {
    FxDef  *def;
    int32_t dirty;
} FxSlot;
RR_SIZE32(FxSlot, 8);

/* What a chain of buses does to a sound (72 bytes): volume, pan and the effects on its way. */
typedef struct BusMix {
    float    vol;
    int16_t  pan;
    uint16_t n;
    uint8_t  fx[32];
    uint8_t  bus[32];
} BusMix;
RR_SIZE32(BusMix, 0x48);

extern SoundConfig g_soundConfig;
extern Bus g_buses[32];
extern FxSlot g_fxSlots[32];

int InitBuses(void);
int BuildBuses(void);
int BusEmptyCall(void);
int ResetBus(uint8_t i);                /* 255: all of them */
int SetBusFxSend(uint8_t i, int16_t fx);
int TakeBusDirty(int i);
int SetBusPanVolume(uint8_t i, int16_t pan, float vol);
int SetBusVolume(uint8_t i, float vol);
int SetBusPan(uint8_t i, int16_t pan);
int FadeBusVolume(uint8_t i, int n, float target);
int StepBusFades(int dt);
int MixBusChain(int16_t id, BusMix *m);
FxDef *GetFxDef(int i);
int TakeFxDirty(int i);
int16_t GetBusPan(uint8_t i);
float GetBusVolume(uint8_t i);
int IsBusInUse(int i);
BusDef *GetBusDefs(void);
FxDef *GetFxDefs(void);
GroupRow *GetBusGroups(void);
Sound3DConfig *GetSound3DParams(void);

/* Reads the mixer configuration, a text (SoundBusConfig.cpp). */
int ParseMixerConfig(const char *text);

#endif

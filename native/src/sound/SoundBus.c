/* The sound mixer's buses: 32 volume buses built from the definitions the mixer configuration
   loads (SoundBusConfig.c), each with a volume, a pan, an effect it sends to and a parent bus, and
   a table of the 32 effects in use. A bus can fade its volume to a target over a number of ticks,
   and a sound's final volume and pan come from walking its bus chain up to the root. */
#include "sound/SoundBus.h"

/* An invalid or unused bus. */
enum { BUS_INVALID = (int)0x80000007 };

SoundConfig g_soundConfig;
Bus g_buses[32];
FxSlot g_fxSlots[32];

/* @from 0x10db3c
   Sets up the buses. */
int InitBuses(void)
{
    return BuildBuses();
}

/* @from 0x10db58
   Builds the 32 live buses from the loaded definitions: a used definition
   makes an active bus that copies its settings, an unused one leaves the bus
   free; every bus is marked dirty. Then records which of the 32 FX definitions are in use. */
int BuildBuses(void)
{
    BusDef *def = GetBusDefs();
    FxDef *fx = GetFxDefs();
    int i;

    for (i = 0; i < 32; i++) {
        Bus *b = &g_buses[i];
        if (def[i].used) {
            b->state = 1;
            b->def = &def[i];
            ResetBus((uint8_t)i);
        } else {
            b->state = 0;
            b->def = NULL;
        }
        b->dirty = 1;
    }
    for (i = 0; i < 32; i++) {
        FxSlot *s = &g_fxSlots[i];
        if (fx[i].used) {
            s->def = &fx[i];
            s->dirty = 1;
        } else {
            s->def = NULL;
            s->dirty = 0;
        }
    }
    return 0;
}

/* @from 0x10dc48
   Does nothing and returns 0. */
int BusEmptyCall(void)
{
    return 0;
}

/* @from 0x10dc50
   Resets bus i to its definition: active, the definition's pan and volume, and
   its FX send, marking the bus dirty when the send changes. Bus 255 resets every bus that is
   in use. Returns BUS_INVALID for an invalid bus. */
int ResetBus(uint8_t i)
{
    if (i == 255) {
        int j;
        for (j = 0; j < 32; j++)
            if (g_buses[j].state)
                ResetBus((uint8_t)j);
        return 0;
    }
    if (!IsBusInUse(i))
        return BUS_INVALID;
    Bus *b = &g_buses[i];
    BusDef *d = b->def;
    b->pan = d->pan;
    b->vol = d->vol;
    b->state = 1;
    if (b->fx != d->fx) {
        b->dirty = 1;
        b->fx = d->fx;
    }
    return 0;
}

/* @from 0x10dd2c
   Sets bus i's FX send and marks the bus dirty; BUS_INVALID for an invalid bus. */
int SetBusFxSend(uint8_t i, int16_t fx)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return BUS_INVALID;
    b->fx = fx;
    b->dirty = 1;
    return 0;
}

/* @from 0x10dd90
   Returns and clears bus i's dirty flag. */
int TakeBusDirty(int i)
{
    int d = g_buses[i].dirty;
    g_buses[i].dirty = 0;
    return d;
}

/* @from 0x10ddac
   Sets bus i's pan and volume; BUS_INVALID for an invalid bus. */
int SetBusPanVolume(uint8_t i, int16_t pan, float vol)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return BUS_INVALID;
    b->vol = vol;
    b->pan = pan;
    return 0;
}

/* @from 0x10de18
   Sets bus i's volume; BUS_INVALID for an invalid bus. */
int SetBusVolume(uint8_t i, float vol)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return BUS_INVALID;
    b->vol = vol;
    return 0;
}

/* @from 0x10de74
   Sets bus i's pan; BUS_INVALID for an invalid bus. */
int SetBusPan(uint8_t i, int16_t pan)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return BUS_INVALID;
    b->pan = pan;
    return 0;
}

/* @from 0x10ded0
   Starts a fade of bus i's volume to a target over n ticks; 0x80000007 for an
   invalid bus. */
int FadeBusVolume(uint8_t i, int n, float target)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return BUS_INVALID;
    b->state = 2;
    b->count = n;
    b->target = target;
    b->step = (target - b->vol) / (float)n;
    return 0;
}

/* @from 0x10df5c
   Advances every fading bus by dt ticks, landing on the target and going back
   to active when the fade runs out. */
int StepBusFades(int dt)
{
    int i;

    for (i = 0; i < 32; i++) {
        Bus *b = &g_buses[i];
        if (b->state == 2) {
            b->count -= dt;
            if (b->count > 0) {
                b->vol = b->vol + b->step * (float)dt;
            } else {
                b->state = 1;
                b->vol = b->target;
            }
        }
    }
    return 0;
}

/* @from 0x10dfcc
   Mixes bus id up its chain to the root: the volumes multiply, the pans add
   about the centre 64, and every bus with an FX send adds that send and the bus to the
   result's lists. Returns BUS_INVALID if a bus on the way is invalid. */
int MixBusChain(int16_t id, BusMix *m)
{
    float vol;
    int pan = 0;

    m->n = 0;
    vol = 1.0f;
    do {
        Bus *b;

        if (!IsBusInUse(id))
            return BUS_INVALID;
        b = &g_buses[id];
        if (b->fx != -1) {
            m->fx[m->n] = (uint8_t)b->fx;
            m->bus[m->n] = (uint8_t)id;
            m->n++;
        }
        pan += b->pan - 64;
        vol *= b->vol;
        id = b->def->parent;
    } while (id >= 0);
    m->vol = vol;
    m->pan = (int16_t)(pan + 64);
    return 0;
}

/* @from 0x10e0b4
   Returns FX slot i's definition (0 when unused). */
FxDef *GetFxDef(int i)
{
    return g_fxSlots[i].def;
}

/* @from 0x10e0cc
   Returns and clears FX slot i's flag. */
int TakeFxDirty(int i)
{
    int d = g_fxSlots[i].dirty;
    g_fxSlots[i].dirty = 0;
    return d;
}

/* @from 0x10e0e8
   Returns bus i's pan. */
int16_t GetBusPan(uint8_t i)
{
    return g_buses[i].pan;
}

/* @from 0x10e104
   Returns bus i's volume. */
float GetBusVolume(uint8_t i)
{
    return g_buses[i].vol;
}

/* @from 0x10e120
   Returns 1 if i names a bus in use (0 to 31, not free), else 0. */
int IsBusInUse(int i)
{
    if (i >= 32 || i < 0 || g_buses[i].state == 0)
        return 0;
    return 1;
}

/* @from 0x10e168
   Returns the bus definition table. */
BusDef *GetBusDefs(void)
{
    return g_soundConfig.bus;
}

/* @from 0x10e174
   Returns the FX definition table. */
FxDef *GetFxDefs(void)
{
    return g_soundConfig.fx;
}

/* @from 0x10e180
   Returns the group table the configuration loads. */
GroupRow *GetBusGroups(void)
{
    return g_soundConfig.group;
}

/* @from 0x10e18c
   Returns the 3D sound parameters the configuration loads. */
Sound3DConfig *GetSound3DParams(void)
{
    return &g_soundConfig.sound3d;
}

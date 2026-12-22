/* The sound mixer's buses (retail 0x10db3c to 0x10e198): 32 volume buses built from the bus
   definitions the mixer configuration loads (0x10e198, the next object file), each with a
   volume, a pan, an FX send and a parent bus, plus a table of the 32 FX definitions in use.
   A bus can fade its volume to a target over a number of ticks, and a sound's final volume
   and pan come from walking its bus chain up to the root. Error 0x80000007 means an invalid
   or unused bus. */

/* A bus definition as the configuration loads it (16 bytes, 32 of them at g_busDefs). */
struct BusDef {
    int used;
    short parent;   /* -1 at the root */
    short pad6;
    float vol;
    short pan;
    short fx;       /* FX send, -1 for none */
};

/* An FX definition (136 bytes, 32 of them at g_fxDefs). */
struct FxDef {
    int used;
    int m4[33];
};

/* A live bus (32 bytes). */
struct Bus {
    BusDef *def;
    float vol;
    short pan;
    short fx;
    signed char state;  /* 0 unused, 1 active, 2 fading */
    char pad13[3];
    int count;          /* fade ticks left */
    float target;
    float step;
    int dirty;          /* the FX send changed */
};

/* An FX slot in use. */
struct FxSlot {
    FxDef *def;
    int dirty;
};

/* A sound's mix result: volume, pan and the FX sends along its bus chain. */
struct BusMix {
    float vol;
    short pan;
    unsigned short n;
    unsigned char fx[32];
    unsigned char bus[32];

    void Add(unsigned char b, unsigned char f)
    {
        fx[n] = f;
        bus[n] = b;
        n++;
    }
};

extern "C" {
extern Bus g_buses[32];
extern FxSlot g_fxSlots[32];
extern BusDef g_busDefs[32];
extern FxDef g_fxDefs[32];
extern int g_busGroups[64];
extern float g_sound3DParams[6];

int BuildBuses(void);
int ResetBus(unsigned char i);
int IsBusInUse(int i);
BusDef *GetBusDefs(void);
FxDef *GetFxDefs(void);

/* @implements 0x10db3c us InitBuses
   WHAT IT DOES: Sets up the buses (0x10db58). */
int InitBuses(void)
{
    return BuildBuses();
}

/* @implements 0x10db58 us BuildBuses
   WHAT IT DOES: Builds the 32 live buses from the loaded definitions: a used definition
   makes an active bus that copies its settings (0x10dc50), an unused one leaves the bus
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
            ResetBus(i);
        } else {
            b->state = 0;
            b->def = 0;
        }
        b->dirty = 1;
    }
    for (i = 0; i < 32; i++) {
        FxSlot *s = &g_fxSlots[i];
        if (fx[i].used) {
            s->def = &fx[i];
            s->dirty = 1;
        } else {
            s->def = 0;
            s->dirty = 0;
        }
    }
    return 0;
}

/* @implements 0x10dc48 us BusEmptyCall
   WHAT IT DOES: Does nothing and returns 0. */
int BusEmptyCall(void)
{
    return 0;
}

/* @implements 0x10dc50 us ResetBus
   WHAT IT DOES: Resets bus i to its definition: active, the definition's pan and volume, and
   its FX send, marking the bus dirty when the send changes. Bus 255 resets every bus that is
   in use. Returns 0x80000007 for an invalid bus. */
int ResetBus(unsigned char i)
{
    if (i == 255) {
        int j;
        for (j = 0; j < 32; j++)
            if (g_buses[j].state)
                ResetBus(j);
        return 0;
    }
    if (!IsBusInUse(i))
        return 0x80000007;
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

/* @implements 0x10dd2c us SetBusFxSend
   WHAT IT DOES: Sets bus i's FX send and marks the bus dirty; 0x80000007 for an invalid bus. */
int SetBusFxSend(unsigned char i, short fx)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return 0x80000007;
    b->fx = fx;
    b->dirty = 1;
    return 0;
}

/* @implements 0x10dd90 us TakeBusDirty
   WHAT IT DOES: Returns and clears bus i's dirty flag. */
int TakeBusDirty(int i)
{
    int d = g_buses[i].dirty;
    g_buses[i].dirty = 0;
    return d;
}

/* @implements 0x10ddac us SetBusPanVolume
   WHAT IT DOES: Sets bus i's pan and volume; 0x80000007 for an invalid bus. */
int SetBusPanVolume(unsigned char i, short pan, float vol)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return 0x80000007;
    b->vol = vol;
    b->pan = pan;
    return 0;
}

/* @implements 0x10de18 us SetBusVolume
   WHAT IT DOES: Sets bus i's volume; 0x80000007 for an invalid bus. */
int SetBusVolume(unsigned char i, float vol)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return 0x80000007;
    b->vol = vol;
    return 0;
}

/* @implements 0x10de74 us SetBusPan
   WHAT IT DOES: Sets bus i's pan; 0x80000007 for an invalid bus. */
int SetBusPan(unsigned char i, short pan)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return 0x80000007;
    b->pan = pan;
    return 0;
}

/* @implements 0x10ded0 us FadeBusVolume
   WHAT IT DOES: Starts a fade of bus i's volume to a target over n ticks; 0x80000007 for an
   invalid bus. */
int FadeBusVolume(unsigned char i, int n, float target)
{
    Bus *b = &g_buses[i];
    if (!IsBusInUse(i))
        return 0x80000007;
    b->state = 2;
    b->count = n;
    b->target = target;
    b->step = (target - b->vol) / (float)n;
    return 0;
}

/* @implements 0x10df5c us StepBusFades
   WHAT IT DOES: Advances every fading bus by dt ticks, landing on the target and going back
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

/* @implements 0x10dfcc us MixBusChain
   WHAT IT DOES: Mixes bus id up its chain to the root: the volumes multiply, the pans add
   about the centre 64, and every bus with an FX send adds that send and the bus to the
   result's lists. Returns 0x80000007 if a bus on the way is invalid. */
int MixBusChain(short id, BusMix *m)
{
    float vol;
    int pan = 0;

    m->n = 0;
    vol = 1.0f;
    do {
        Bus *b = &g_buses[id];
        if (!IsBusInUse(id))
            return 0x80000007;
        if (b->fx != -1)
            m->Add(id, b->fx);
        pan += b->pan - 64;
        vol *= b->vol;
        id = b->def->parent;
    } while (id >= 0);
    m->vol = vol;
    m->pan = pan + 64;
    return 0;
}

/* @implements 0x10e0b4 us GetFxDef
   WHAT IT DOES: Returns FX slot i's definition (0 when unused). */
FxDef *GetFxDef(int i)
{
    return g_fxSlots[i].def;
}

/* @implements 0x10e0cc us TakeFxDirty
   WHAT IT DOES: Returns and clears FX slot i's flag. */
int TakeFxDirty(int i)
{
    int d = g_fxSlots[i].dirty;
    g_fxSlots[i].dirty = 0;
    return d;
}

/* @implements 0x10e0e8 us GetBusPan
   WHAT IT DOES: Returns bus i's pan. */
short GetBusPan(unsigned char i)
{
    return g_buses[i].pan;
}

/* @implements 0x10e104 us GetBusVolume
   WHAT IT DOES: Returns bus i's volume. */
float GetBusVolume(unsigned char i)
{
    return g_buses[i].vol;
}

/* @implements 0x10e120 us IsBusInUse
   WHAT IT DOES: Returns 1 if i names a bus in use (0 to 31, not free), else 0. */
int IsBusInUse(int i)
{
    if (g_buses[i].state == 0 || i >= 32 || i < 0)
        return 0;
    return 1;
}

/* @implements 0x10e168 us GetBusDefs
   WHAT IT DOES: Returns the bus definition table. */
BusDef *GetBusDefs(void)
{
    return g_busDefs;
}

/* @implements 0x10e174 us GetFxDefs
   WHAT IT DOES: Returns the FX definition table. */
FxDef *GetFxDefs(void)
{
    return g_fxDefs;
}

/* @implements 0x10e180 us GetBusGroups
   WHAT IT DOES: Returns the group table the configuration loads. */
int *GetBusGroups(void)
{
    return g_busGroups;
}

/* @implements 0x10e18c us GetSound3DParams
   WHAT IT DOES: Returns the 3D sound parameters the configuration loads. */
float *GetSound3DParams(void)
{
    return g_sound3DParams;
}
}

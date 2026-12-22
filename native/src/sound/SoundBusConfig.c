/* The mixer's configuration, a text: the rows Bus0 to Bus31, FX1 to FX32, GROUP0 to GROUP31 and 3D_...,
   up to the line "//end of". SoundBus.c builds the buses from it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sound/SoundBus.h"
#include "sound/TextTable.h"

enum {
    BAD_ROOT        = (int)0x80000004,
    BAD_PARENT      = (int)0x80000005,
    BAD_ROOT_EFFECT = (int)0x80000006
};

/* A value is a float when it has a '.' or an 'f' in it. */
static int IsFloat(const char *s)
{
    return strpbrk(s, "f.") != NULL;
}

/* A row's first value, or def when there is no such row. */
static float FloatRow(CReader *r, const char *key, float def)
{
    return CReader_HasRow(r, key) ? (float)atof(CReader_GetString(r, key, 0)) : def;
}

/* @from 0x10e198
   Reads the configuration. BusN rows give the bus it goes into ("None" or BusK; bus 0 must be the
   root), the volume of 127, the pan and the effect it sends to ("None" or FXK); FXN rows give a list
   of whole or fractional values; GROUPN rows one number; the 3D_ rows the settings of the 3D sounds,
   with defaults when absent. Returns 0, or an error for a bad parent or effect. */
int ParseMixerConfig(const char *text)
{
    char name[16];
    CReader r;
    SoundConfig *c = &g_soundConfig;
    const char *s;
    int i;

    CReader_Init(&r, text, "//end of");
    memset(c->bus, 0, sizeof c->bus);
    memset(c->fx, 0, sizeof c->fx);
    memset(c->group, 0, sizeof c->group);

    for (i = 0; i < 32; i++) {
        BusDef *b = &c->bus[i];
        snprintf(name, sizeof name, "Bus%d", i);
        if (CReader_HasRow(&r, name)) {
            s = CReader_GetString(&r, name, 0);
            if (i == 0) {
                if (strcmp(s, "None") != 0)
                    return BAD_ROOT;
                b->parent = -1;
            } else if (strcmp(s, "None") == 0) {
                b->parent = -1;
            } else {
                if (strncmp(s, "Bus", 3) != 0)
                    return BAD_PARENT;
                b->parent = atoi(s + 3);
                if ((uint16_t)b->parent >= 32)
                    return BAD_PARENT;
            }
            b->vol = CReader_GetInt(&r, name, 1) / 127.0f;
            b->pan = CReader_GetInt(&r, name, 2);
            s = CReader_GetString(&r, name, 3);
            if (i == 0) {
                if (strncmp(s, "None", 4) != 0)
                    return BAD_ROOT_EFFECT;
                b->fx = -1;
            } else if (strncmp(s, "FX", 2) == 0) {
                b->fx = atoi(s + 2) - 1;
            } else {
                b->fx = -1;
            }
            b->used = 1;
        } else {
            b->used = 0;
        }
    }

    for (i = 0; i < 32; i++) {
        FxDef *f = &c->fx[i];
        snprintf(name, sizeof name, "FX%d", i + 1);
        if (CReader_HasRow(&r, name)) {
            int n = CReader_ValueCount(&r, name);
            int j;
            f->size = n * 4;
            float *fv = f->v.f;
            int *iv = f->v.i;
            for (j = 0; j < n; j++) {
                s = CReader_GetString(&r, name, j);
                if (IsFloat(s))
                    fv[j] = (float)atof(s);
                else
                    iv[j] = atoi(s);
            }
            f->used = 1;
        } else {
            f->used = 0;
        }
    }

    for (i = 0; i < 32; i++) {
        GroupRow *g = &c->group[i];
        snprintf(name, sizeof name, "GROUP%d", i);
        if (CReader_HasRow(&r, name)) {
            g->used = 1;
            g->value = atoi(CReader_GetString(&r, name, 0));
        } else {
            g->used = 0;
        }
    }

    c->sound3d.distanceRange = FloatRow(&r, "3D_DISTANCE_RANGE", 1.0f);
    c->sound3d.distance = FloatRow(&r, "3D_DISTANCE", 8000.0f);
    c->sound3d.dopplerRange = FloatRow(&r, "3D_DOPPLER_RANGE", 1.0f);
    c->sound3d.dopplerLimit = FloatRow(&r, "3D_DOPPLER_LIMIT", 6.0f);
    c->sound3d.priorityRate = FloatRow(&r, "3D_PRIORITY_RATE", 80.0f);
    c->sound3d.attenuationRange = FloatRow(&r, "3D_ATTENUATION_RANGE", 1.0f);
    return 0;
}

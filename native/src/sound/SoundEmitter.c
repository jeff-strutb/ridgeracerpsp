/* The curves of a set of driven sounds: for each sound its pitch and its volume over the revs or the
   speed, read off its ten control points. */
#include <stdlib.h>

#include "sound/SoundEmitter.h"

CEmitter g_carEmitters[12];
CEmitter g_mapEmitter;

/* @from 0x0ca584
   Takes the set rec and makes its sounds' curves, a value for every tenth of 0 to 1270. With kind
   not 0, for the sounds all cars share, the tones and their bank are given here. */
void CEmitter_BuildCurves(CEmitter *self, int kind, SampleSet *rec)
{
    static const uint8_t sharedTone[10] = {17, 18, 32, 6, 6, 1, 1, 11, 29, 30};
    int i, j;

    self->set = rec;
    for (i = 0; i < rec->count; i++) {
        Sample *s = &rec->samples[i];
        Slot *slot = &self->slot[i];

        slot->volumeCurve = malloc(128 * sizeof(float));
        slot->pitchCurve = malloc(128 * sizeof(float));
        for (j = 0; j < 128; j++) {
            slot->volumeCurve[j] = InvertEngineCurve(j * 10, s->c, s->d) / 127.0f;
            slot->pitchCurve[j] = InvertEngineCurve(j * 10, s->a, s->b) + 0.001f;
        }
        s->tone = 0;
    }
    if (kind) {
        /* the original gives a tenth sound its tone too, past the nine of the file */
        for (i = 0; i < 10 && i < rec->count; i++) {
            rec->samples[i].name = 562;
            rec->samples[i].tone = sharedTone[i];
        }
    }
}

/* @from 0x0ca77c
   Frees the curves. */
void CEmitter_FreeCurves(CEmitter *self)
{
    int i;

    for (i = 0; i < self->set->count; i++) {
        free(self->slot[i].pitchCurve);
        free(self->slot[i].volumeCurve);
        self->slot[i].pitchCurve = NULL;
        self->slot[i].volumeCurve = NULL;
    }
}

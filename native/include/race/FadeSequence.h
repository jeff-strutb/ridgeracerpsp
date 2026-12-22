/* FadeSequence.h: CFadeSequence, the passes over a whole race picture: the sun, and the glow or, with the
 * nitro, the picture before blended back over this one. */
#ifndef RACE_FADESEQUENCE_H
#define RACE_FADESEQUENCE_H

#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

typedef struct CView CView;             /* system/CameraView.h */

typedef struct CFadeSequence {
    int32_t frames;             /* in this state */
    int32_t state;              /* 0 the glow; the picture before: 1 coming in, 2 full, 3 by tintLevel */
    int32_t lastState;          /* at the tick before: CFadeSequence_Set */
    float pictureLevel;
    float tintLevel;
    int8_t fadedIn;
} CFadeSequence;
RR_SIZE32(CFadeSequence, 0x18);

extern CFadeSequence g_fadeSequence;
extern int32_t g_sunFlareOn RR_DATA(0x1d5e08);
extern uint8_t g_pictureFadeOn RR_DATA(0x1d5a88);       /* state 0 fades the picture; RcoViewerInit sets it */

void CFadeSequence_Init(CFadeSequence *self);           /* nothing */
void CFadeSequence_Fini(CFadeSequence *self);           /* nothing */
void CFadeSequence_Start(CFadeSequence *self);
void CFadeSequence_Stop(CFadeSequence *self);
void CFadeSequence_Draw(CFadeSequence *self, CView *view, GfxList *l);
void CFadeSequence_Update(CFadeSequence *self);
/* Before every Draw: the race's sequence sets the followed car's nitro. */
static inline void CFadeSequence_Set(CFadeSequence *self, int32_t state, float level)
{
    self->lastState = self->state;
    self->state = state;
    self->tintLevel = level;
}

#endif

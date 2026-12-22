/* The passes over a whole race picture: the sun's glare, then either the picture before blended back over this
 * one, by state (a timed way in, a fixed strength, a strength by level: the nitro), or the glow. */
#include "race/FadeSequence.h"

#include "race/ScreenFade.h"
#include "race/SunFlare.h"
#include "sequence/FadeColourState.h"
#include "sequence/FadeDisplayList.h"
#include "sequence/FadeStateReaders.h"

CFadeSequence g_fadeSequence;

/* @from 0x0ff778 0x0ff780 */
void CFadeSequence_Init(CFadeSequence *self)
{
    (void)self;
}

/* @from 0x0ff788 0x0ff790 */
void CFadeSequence_Fini(CFadeSequence *self)
{
    (void)self;
}

/* @from 0x0ff798 */
void CFadeSequence_Start(CFadeSequence *self)
{
    PictureFadeStart(1);
    SunFlareStart();
    ResetFade();
    self->state = 0;
    self->lastState = 0;
    self->pictureLevel = 1.0f;
    self->tintLevel = 0.0f;
    self->fadedIn = 0;
    self->frames = 0;
}

/* @from 0x0ff7f0 */
void CFadeSequence_Stop(CFadeSequence *self)
{
    (void)self;
    StopFade();
    PictureFadeStop();
    SunFlareStep();
}

/* The tint once the way in has ended. */
static void HoldTint(void)
{
    g_fadeLevel = 150;
    g_fadeInset = 7;
    g_fadeGrey = 37;
    g_fadeCentreAlpha = 0;
}

/* @from 0x0ff81c
   One tick. State 1 comes in over 30 frames from when CFadeSequence_Set changed to it. In state 0 the glow
   comes up by a 300th of its strength per frame. */
void CFadeSequence_Draw(CFadeSequence *self, CView *view, GfxList *l)
{
    if (g_sunFlareOn)
        SunFlareDraw(view, l);
    if (self->state != self->lastState && self->state == 1) {
        self->pictureLevel = 0.0f;
        self->fadedIn = 0;
        self->frames = 0;
    }
    if (self->state != 0) {
        if (self->state == 1) {
            if (!self->fadedIn) {
                if (self->frames >= 30)
                    self->fadedIn = 1;
                float t = (float)self->frames / 30.0f;
                g_fadeInset = 7;
                g_fadeGrey = 37;
                g_fadeLevel = rr_f2i((1.0f - t) * 145.0f + t * 150.0f);
                g_fadeCentreAlpha = rr_f2i((1.0f - t) * 110.0f + t * 0.0f);
            } else {
                HoldTint();
            }
        } else if (self->state == 2) {
            HoldTint();
        } else if (self->state == 3) {
            g_fadeCentreAlpha = rr_f2i(self->tintLevel * 0.0f);
            g_fadeLevel = rr_f2i(self->tintLevel * 150.0f);
            g_fadeInset = rr_f2i(self->tintLevel * 7.0f);
            g_fadeGrey = 37;
        }
        WriteFadeFan(l);
        self->frames++;
    } else if (g_pictureFadeOn) {
        if (self->pictureLevel < 1.0f) {
            WriteGlowAtLevel(l, self->pictureLevel);
            self->pictureLevel += 0.0033333334f;
        } else {
            WriteGlowList(l);
        }
    }
}

/* @from 0x0ffa44 */
void CFadeSequence_Update(CFadeSequence *self)
{
    (void)self;
    PictureFadeUpdate();
    SunFlareEnd();
    UpdateFade();
}

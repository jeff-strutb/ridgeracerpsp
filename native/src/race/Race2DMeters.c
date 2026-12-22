/* The meters of the race's panel. Where their parts are is in g_meterLayouts, by the car's meter type. */
#include "race/Race2DMeters.h"

#include "race/RidgeCarBase.h"
#include "rr/rr_math.h"
#include "sequence/InfoBase.h"
#include "sequence/PauseMenuName.h"

const char *g_spriteSetMeterAnalog = "meter1";
const char *g_spriteSetMeterDigital = "meter1";
const char *g_spriteSetMeterPacman = "meter";
const char *g_spriteSetMeterRallyX = "meter";

/* The corner the meters sit in. */
#define ANCHOR_METER (GFX_ANCHOR_RACE | GFX_ANCHOR_BOTTOM | GFX_ANCHOR_RIGHT)

/* ---- what the meters do with their sprites ---- */
static int32_t Handle(C2DDecorationBase *self, int32_t i)
{
    return self->vt->SpriteHandle(self, i);
}
static void Show(C2DDecorationBase *self, int32_t i, int32_t on)
{
    SpriteGroupShow(self->group, Handle(self, i), on);
}
static void Fade(C2DDecorationBase *self, int32_t i, float alpha)
{
    SpriteGroupSetColor(self->group, Handle(self, i), 1.0f, 1.0f, 1.0f, alpha);
}
static void Tint(C2DDecorationBase *self, int32_t i, float v)
{
    SpriteGroupSetColor(self->group, Handle(self, i), v, v, v, 1.0f);
}
static void Cell(C2DDecorationBase *self, int32_t i, int32_t cell)
{
    SpriteGroupSetCell(self->group, Handle(self, i), cell);
}
static void Corners(C2DDecorationBase *self, int32_t i, const SwgCorner c[4])
{
    SpriteGroupSetCorners(self->group, Handle(self, i), c);
}
/* A rectangle of w x h at (x, y) with the texture from (u, v) on. */
static void Place(C2DDecorationBase *self, int32_t i, float x, float y, float w, float h, float u, float v)
{
    const SwgCorner c[4] = {
        { x, y, u, v }, { x + w, y, u + w, v }, { x, y + h, u, v + h }, { x + w, y + h, u + w, v + h }
    };

    Corners(self, i, c);
}

static const MeterLayout *Layout(const C2DMeterBase *self)
{
    return &g_meterLayouts[self->type];
}
/* A sprite over a rectangle of the meter's layout. */
static void PlacePart(C2DMeterBase *self, int32_t i, int32_t rect)
{
    SwgCorner c[4];

    C2DDecorationBase_MakeCorners(&self->base, c, &Layout(self)->r[rect]);
    Corners(&self->base, i, c);
}

/* The lamp of the automatic gearbox. */
static int32_t IsAutomatic(void)
{
    return g_raceInfo && g_raceInfo->playerCar->engine.manual == TRANSMISSION_AUTOMATIC;
}
/* The speed as the meter shows it, in the units of the language. */
static int32_t ShownSpeed(void)
{
    float k = 0.216f;

    if (IsAmericanEnglish())
        k *= 0.6213712f;
    return rr_f2i(g_raceInfo->speed * k);
}
/* The engine speed as a part of the highest. */
static float RevPart(void)
{
    return rr_minf(rr_maxf(g_raceInfo->rpm * (1.0f / g_raceInfo->topRevs), 0.0f), 1.0f);
}

/* The light of the red zone: it blinks from the red zone on, beginning bright. */
static void StepRedZone(C2DMeterBase *self, int32_t sprite)
{
    if (g_raceInfo->rpm >= g_raceInfo->redZone) {
        int32_t lit = (self->base.race->blink.time / 50 & 8) == 0;

        if (!self->blinkStarted) {
            if (lit)
                self->blinkStarted = 1;
            lit = 1;
        }
        Tint(&self->base, sprite, lit ? 1.0f : 0.1f);
    } else {
        Tint(&self->base, sprite, 0.1f);
        self->blinkStarted = 0;
    }
}

/* @from 0x107edc
   A lamp, dark or lit: the second picture lies beside the first. */
void C2DMeterBase_ShowLamp(C2DMeterBase *self, int32_t s, int32_t on)
{
    const C2DRect *r = &Layout(self)->r[2 + on];

    Place(&self->base, s, r->x, r->y, r->w, r->h, r->w * (float)on, 0.0f);
}

/* @from 0x107fb0
   The gear: each figure has a place of its own. */
void C2DMeterBase_ShowDigit(C2DMeterBase *self, int32_t s, int32_t n)
{
    const C2DRect *r;

    n %= 10;
    if (n < 0)
        return;
    r = &Layout(self)->r[3 + n];
    Place(&self->base, s, r->x, r->y, r->w, r->h, 0.0f, r->h * (float)n);
}

/* @from 0x1080d8
   Three figures of 16 pixels, step apart, in the sprites from s on. */
void C2DMeterBase_ShowNumber(C2DMeterBase *self, int32_t s, int32_t n, float step)
{
    const C2DRect *r = &Layout(self)->r[1];
    int32_t d[3];

    n %= 1000;
    d[0] = n / 100;
    d[1] = n % 100 / 10;
    d[2] = n % 10;
    for (int32_t i = 0; i < 3; i++)
        Place(&self->base, s + i, r->x + (float)i * step, r->y, 16.0f, 16.0f, 0.0f, (float)d[i] * 16.0f);
}

/* The slots every meter has. */
#define METER_CLASS(T, COUNT, KIND, NAME, MOVING) \
    int32_t T##_SpriteCount(C2DDecorationBase *self) { (void)self; return COUNT; } \
    int32_t *T##_SpriteSlot(C2DDecorationBase *self, int32_t i) { return &((T *)self)->sprite[i]; } \
    const char *T##_SpriteSetName(C2DDecorationBase *self) { (void)self; return NAME; } \
    int32_t T##_PieceKind(C2DDecorationBase *self) { (void)self; return KIND; } \
    int32_t T##_Draw(C2DDecorationBase *self) { (void)self; return 1; } \
    void T##_SlideIn(C2DDecorationBase *self, float t) \
    { \
        for (int32_t i = 0; i < COUNT; i++) \
            Fade(self, i, t); \
    } \
    const C2DDecorationBaseVtbl T##_vtbl = { \
        .Fini = C2DDecorationBase_Fini, .Delete = C2DDecorationBase_Delete, .PieceKind = T##_PieceKind, \
        .SpriteCount = T##_SpriteCount, .SpriteHandle = C2DPiece_SpriteHandle, .BindPiece = T##_BindPiece, \
        .Draw = T##_Draw, .StepPiece = T##_StepPiece, .DrawOverlay = C2DDecorationBase_DrawOverlay, \
        .SpriteSlot = T##_SpriteSlot, .SpriteSetName = T##_SpriteSetName, .SlideIn = T##_SlideIn, \
        .anchor = ANCHOR_METER, .moving = MOVING, \
    }; \
    void T##_Init(T *self) \
    { \
        C2DDecorationBase_Init(&self->base.base); \
        self->base.base.vt = &T##_vtbl; \
        self->base.type = 0; \
        self->base.blinkStarted = 0; \
    }

/* ---- needles ---- */
/* @from 0x1082c4
   Sprites: 0 the dial, 1 not shown, 2 the needle of the turbo's pressure, 3 the red zone's light, 4 the gear,
   5 the gearbox lamp, 6 the needle, 7 to 9 the speed. */
int32_t C2DAnalogMeter_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    meter->type = C2DList_GetPanelType(self->race);
    PlacePart(meter, 3, 0);
    PlacePart(meter, 6, 11);
    if (!Layout(meter)->flag)
        Show(self, 2, 0);
    else
        PlacePart(meter, 2, 13);
    C2DMeterBase_ShowLamp(meter, 5, IsAutomatic());
    C2DMeterBase_ShowDigit(meter, 4, 1);
    C2DMeterBase_ShowNumber(meter, 7, 0, 10.0f);
    Show(self, 1, 0);
    return 1;
}

/* Turns a needle to an angle of its dial. */
static void TurnNeedle(C2DAnalogMeter *self, int32_t sprite, int32_t rect, float degrees)
{
    SwgCorner c[4];

    if (degrees < 0)
        degrees += 360.0f;
    C2DAnalogMeter_BuildNeedle(self, c, &Layout(&self->base)->r[rect], degrees * 0.017453292f);
    Corners(&self->base.base, sprite, c);
}

/* @from 0x1084b8
   The scale begins at 1000 revolutions; on dials of kind 2 half as wide below it. */
int32_t C2DAnalogMeter_StepPiece(C2DDecorationBase *self)
{
    C2DAnalogMeter *analog = (C2DAnalogMeter *)self;
    C2DMeterBase *meter = &analog->base;
    const MeterLayout *m = Layout(meter);

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    if (m->flag >= 0) {
        float lo = m->r[12].w, hi = m->r[12].h;
        float v = g_raceInfo->rpm - 1000.0f;
        float a;

        if (m->flag == 2 && v < 0)
            v *= 0.5f;
        a = 1.0f / (g_raceInfo->topRevs - 1000.0f) * (hi - lo);
        TurnNeedle(analog, 6, 11, lo + a * v);
        if (m->flag == 1) {
            float t = rr_minf(rr_maxf((g_raceInfo->boostPressure + 1.0f) * 0.33333334f, 0.0f), 1.0f);

            lo = m->r[14].w;
            hi = m->r[14].h;
            TurnNeedle(analog, 2, 13, t * (hi - lo) + lo);
        }
    }
    /* The dial is lit with the car's lamps. */
    Cell(self, 0, g_raceInfo->playerCar->base.lamp ? 34 : 35);
    C2DMeterBase_ShowNumber(meter, 7, ShownSpeed(), 10.0f);
    C2DMeterBase_ShowDigit(meter, 4, g_raceInfo->gear);
    StepRedZone(meter, 3);
    return 0;
}

/* @from 0x1088ec
   The corners of the needle's rectangle r[0], turned by a radians about its own point (r[1].x, r[1].y), which
   lies at (r[0].x, r[0].y). */
void C2DAnalogMeter_BuildNeedle(C2DAnalogMeter *self, SwgCorner c[4], const C2DRect *r, float a)
{
    float left = -r[1].x, right = r[0].w - r[1].x;
    float top = -r[1].y, bottom = r[0].h - r[1].y;
    float s, co;

    (void)self;
    a *= 0.63661975f;
    s = rr_vsin(a);
    co = rr_vcos(a);
    for (int32_t i = 0; i < 4; i++) {
        float x = i & 1 ? right : left;
        float y = i & 2 ? bottom : top;

        c[i].x = x * co - y * s + r[0].x;
        c[i].y = x * s + y * co + r[0].y;
        c[i].u = i & 1 ? r[0].w : 0;
        c[i].v = i & 2 ? r[0].h : 0;
    }
}

/* The two needles move.
   @from 0x10977c 0x109784 0x109794 0x109774 0x1084b0 0x1089ec 0x1097a0 */
METER_CLASS(C2DAnalogMeter, 10, PIECE_ANALOG_METER, g_spriteSetMeterAnalog, 1u << 6 | 1u << 2)

/* ---- a bar ---- */
/* @from 0x108a80
   Sprites as the analog meter's, with the bar on the dial's picture, sprite 0. */
int32_t C2DDigitalMeter_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    meter->type = C2DList_GetPanelType(self->race);
    PlacePart(meter, 3, 0);
    C2DMeterBase_ShowLamp(meter, 5, IsAutomatic());
    C2DMeterBase_ShowDigit(meter, 4, 1);
    C2DMeterBase_ShowNumber(meter, 7, 0, 10.0f);
    if (Layout(meter)->flag == -1)
        PlacePart(meter, 6, 11);
    else
        Show(self, 6, 0);
    Show(self, 2, 0);
    Show(self, 1, 0);
    return 1;
}

/* @from 0x108c54 */
int32_t C2DDigitalMeter_StepPiece(C2DDecorationBase *self)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;
    int32_t lit;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    lit = g_raceInfo->playerCar->base.lamp != 0;
    Cell(self, 0, lit ? 34 : 35);
    C2DDigitalMeter_FillBar((C2DDigitalMeter *)self, lit, RevPart());
    C2DMeterBase_ShowNumber(meter, 7, ShownSpeed(), 10.0f);
    C2DMeterBase_ShowDigit(meter, 4, g_raceInfo->gear);
    StepRedZone(meter, 3);
    return 0;
}

/* @from 0x108f64
   The bar is drawn by the picture's palette: its first entries up to the level are lit. */
void C2DDigitalMeter_FillBar(C2DDigitalMeter *self, int32_t on, float t)
{
    C2DDecorationBase *base = &self->base.base;
    const SwgRampPoint *bar = (on ? g_barCellsLit : g_barCellsDark)[g_barStripOfType[self->base.type]];

    SpriteGroupSetBarCells(base->group, Handle(base, 0), bar, rr_f2i(t * (float)bar[1].x));
}

/* @from 0x109808 0x109810 0x109820 0x109800 0x108c4c 0x108ed0 0x10982c */
METER_CLASS(C2DDigitalMeter, 10, PIECE_DIGITAL_METER, g_spriteSetMeterDigital, 0)

/* ---- the Pac-Man car ---- */
/* @from 0x10902c
   Sprites: 1 and 2 the markers at the sides, which rise with the engine speed, 4 the red zone's light, 5 the
   gear, 6 to 8 the speed, 9 the gearbox lamp. */
int32_t C2DPacmanMeter_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;

    /* The original binds it twice; the second time changes nothing. */
    C2DDecorationBase_BindPiece(self, group, race);
    meter->type = C2DList_GetPanelType(self->race);
    PlacePart(meter, 4, 0);
    C2DMeterBase_ShowLamp(meter, 9, IsAutomatic());
    C2DMeterBase_ShowDigit(meter, 5, 1);
    C2DMeterBase_ShowNumber(meter, 6, 0, 10.0f);
    return 1;
}

/* @from 0x109134 */
int32_t C2DPacmanMeter_StepPiece(C2DDecorationBase *self)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;
    const C2DRect *r = &Layout(meter)->r[11];
    float y;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    y = r->y - RevPart() * 75.0f;
    SpriteGroupMoveTo(self->group, Handle(self, 1), r->x, y);
    SpriteGroupMoveTo(self->group, Handle(self, 2), r->x + 82.0f, y);
    C2DMeterBase_ShowNumber(meter, 6, ShownSpeed(), 10.0f);
    C2DMeterBase_ShowDigit(meter, 5, g_raceInfo->gear);
    StepRedZone(meter, 4);
    return 0;
}

/* @from 0x109894 0x10989c 0x1098ac 0x10988c 0x10912c 0x1093e8 0x1098b8 */
METER_CLASS(C2DPacmanMeter, 10, PIECE_ANALOG_METER, g_spriteSetMeterPacman, 1u << 1 | 1u << 2)

/* ---- the Rally-X car ---- */
/* @from 0x10947c
   Sprites: 1 the gauge, 2 to 4 the speed. */
int32_t C2DRallyXMeter_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;

    C2DDecorationBase_BindPiece(self, group, race);
    meter->type = C2DList_GetPanelType(self->race);
    C2DMeterBase_ShowNumber(meter, 2, 0, 16.0f);
    return 1;
}

/* @from 0x1094f8 */
int32_t C2DRallyXMeter_StepPiece(C2DDecorationBase *self)
{
    C2DMeterBase *meter = (C2DMeterBase *)self;

    if (!C2DDecorationBase_StepPiece(self))
        return 0;
    C2DRallyXMeter_ShowGauge((C2DRallyXMeter *)self, Layout(meter)->r[11].x, Layout(meter)->r[11].y, RevPart());
    C2DMeterBase_ShowNumber(meter, 2, ShownSpeed(), 16.0f);
    return 0;
}

/* @from 0x1095fc
   A window of 126 pixels on a picture that runs past behind it. */
void C2DRallyXMeter_ShowGauge(C2DRallyXMeter *self, float x, float y, float t)
{
    Place(&self->base.base, 1, x, y, 126.0f, 32.0f, t * 315.0f, 0.0f);
}

/* @from 0x109920 0x109928 0x109938 0x109918 0x1094f0 0x1096a8 0x109944 */
METER_CLASS(C2DRallyXMeter, 5, PIECE_ANALOG_METER, g_spriteSetMeterRallyX, 1u << 1)

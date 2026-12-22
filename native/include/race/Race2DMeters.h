/* Race2DMeters.h: the speed and engine meters of the race's panel, one class per way they are drawn. */
#ifndef RACE_RACE2DMETERS_H
#define RACE_RACE2DMETERS_H

#include "race/Decoration2D.h"
#include "race/Race2DParts.h"
#include "rr/rr_types.h"

enum { METER_TYPES = 22 };              /* CRace2DBase.panelType */

/* Where a meter's parts are. */
typedef struct MeterLayout {
    int32_t flag;               /* analog: its second needle; digital: -1 without a bar */
    C2DRect r[15];              /* 0 the needle, 1 its pivot, 2 the readout, 3..12 a digit each, ... */
} MeterLayout;
RR_SIZE32(MeterLayout, 0xf4);

typedef struct C2DMeterBase {
    C2DDecorationBase base;
    int32_t type;
    uint8_t blinkStarted;
} C2DMeterBase;
RR_SIZE32(C2DMeterBase, 0x20);
void C2DMeterBase_ShowLamp(C2DMeterBase *self, int32_t s, int32_t on);
void C2DMeterBase_ShowDigit(C2DMeterBase *self, int32_t s, int32_t n);
void C2DMeterBase_ShowNumber(C2DMeterBase *self, int32_t s, int32_t n, float step);

typedef struct C2DAnalogMeter {
    C2DMeterBase base;
    int32_t sprite[10];
} C2DAnalogMeter;
RR_SIZE32(C2DAnalogMeter, 0x48);
C2D_PIECE_COMMON(C2DAnalogMeter);
C2D_PIECE_SPRITES(C2DAnalogMeter);
void C2DAnalogMeter_SlideIn(C2DDecorationBase *self, float t);
void C2DAnalogMeter_BuildNeedle(C2DAnalogMeter *self, SwgCorner c[4], const C2DRect *r, float a);

typedef struct C2DDigitalMeter {
    C2DMeterBase base;
    int32_t sprite[10];
} C2DDigitalMeter;
RR_SIZE32(C2DDigitalMeter, 0x48);
C2D_PIECE_COMMON(C2DDigitalMeter);
C2D_PIECE_SPRITES(C2DDigitalMeter);
void C2DDigitalMeter_SlideIn(C2DDecorationBase *self, float t);
void C2DDigitalMeter_FillBar(C2DDigitalMeter *self, int32_t on, float t);

typedef struct C2DPacmanMeter {
    C2DMeterBase base;
    int32_t sprite[10];
} C2DPacmanMeter;
RR_SIZE32(C2DPacmanMeter, 0x48);
C2D_PIECE_COMMON(C2DPacmanMeter);
C2D_PIECE_SPRITES(C2DPacmanMeter);
void C2DPacmanMeter_SlideIn(C2DDecorationBase *self, float t);

typedef struct C2DRallyXMeter {
    C2DMeterBase base;
    int32_t sprite[5];
} C2DRallyXMeter;
RR_SIZE32(C2DRallyXMeter, 0x34);
C2D_PIECE_COMMON(C2DRallyXMeter);
C2D_PIECE_SPRITES(C2DRallyXMeter);
void C2DRallyXMeter_SlideIn(C2DDecorationBase *self, float t);
void C2DRallyXMeter_ShowGauge(C2DRallyXMeter *self, float x, float y, float t);

extern const MeterLayout g_meterLayouts[METER_TYPES] RR_DATA(0x1d5fe8);
/* The digital meters' bars: colours by the level. The second entry's x is the bar's length. */
extern const SwgRampPoint g_barCellsDark[8][3] RR_DATA(0x1d74e0);
extern const SwgRampPoint g_barCellsLit[8][3] RR_DATA(0x1d7600);
extern const int32_t g_barStripOfType[METER_TYPES] RR_DATA(0x1d7720);
extern const char *g_spriteSetMeterAnalog;
extern const char *g_spriteSetMeterDigital;
extern const char *g_spriteSetMeterPacman;
extern const char *g_spriteSetMeterRallyX;

#endif

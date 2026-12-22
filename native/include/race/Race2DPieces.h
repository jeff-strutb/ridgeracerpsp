/* Race2DPieces.h: the pieces of the race's panel: the course map, the times, the nitro gauge, the
 * position and lap counters, the messages and the table of times. */
#ifndef RACE_RACE2DPIECES_H
#define RACE_RACE2DPIECES_H

#include "race/Decoration2D.h"
#include "race/Race2DParts.h"
#include "rr/rr_types.h"

/* ---- the course map ---- */
/* From the course to its picture. */
typedef struct MapInfo {
    float rot;                  /* degrees */
    float scale;                /* course units per pixel */
    float cx, cy;               /* the middle, on the course, */
    float mx, my;               /* and on the picture */
} MapInfo;
RR_SIZE32(MapInfo, 0x18);

typedef struct C2DCourseMap {
    C2DDecorationBase base;
    int32_t flip;               /* the course runs the other way */
    int32_t course;
    int32_t sprite[10];         /* the map, and nine cars */
} C2DCourseMap;
RR_SIZE32(C2DCourseMap, 0x48);
typedef struct C2DCourseMapNormal {
    C2DCourseMap base;
    uint8_t blink;
} C2DCourseMapNormal;
RR_SIZE32(C2DCourseMapNormal, 0x4c);
typedef struct C2DCourseMapWbattle {
    C2DCourseMap base;
} C2DCourseMapWbattle;
RR_SIZE32(C2DCourseMapWbattle, 0x48);

C2D_PIECE_SPRITES(C2DCourseMap);
void C2DCourseMap_SlideIn(C2DDecorationBase *self, float t);
void C2DCourseMap_WorldToMap(C2DCourseMap *self, float x, float z, float *outX, float *outY);
void C2DCourseMap_PlaceMapSprite(C2DCourseMap *self);
void C2DCourseMap_PlaceMarker(C2DCourseMap *self, int32_t s, int32_t rect, uint8_t show, float x, float y);
int32_t C2DCourseMap_FindCourse(C2DCourseMap *self);
C2D_PIECE_COMMON(C2DCourseMapNormal);
C2D_PIECE_COMMON(C2DCourseMapWbattle);

/* ---- the times ---- */
typedef struct C2DTimeLimit {
    C2DDecorationBase base;
    int32_t sprite[1];
    uint8_t shown;
} C2DTimeLimit;
RR_SIZE32(C2DTimeLimit, 0x20);
C2D_PIECE_COMMON(C2DTimeLimit);
C2D_PIECE_SPRITES(C2DTimeLimit);

/* A label: one sprite. */
typedef struct C2DLapTime {
    C2DDecorationBase base;
    int32_t sprite[1];
} C2DLapTime;
RR_SIZE32(C2DLapTime, 0x1c);
C2D_PIECE_COMMON(C2DLapTime);
C2D_PIECE_SPRITES(C2DLapTime);
void C2DLapTime_SlideIn(C2DDecorationBase *self, float t);

typedef struct C2DTotalTime {
    C2DDecorationBase base;
    int32_t sprite[1];
} C2DTotalTime;
RR_SIZE32(C2DTotalTime, 0x1c);
C2D_PIECE_COMMON(C2DTotalTime);
C2D_PIECE_SPRITES(C2DTotalTime);
void C2DTotalTime_SlideIn(C2DDecorationBase *self, float t);

typedef struct C2DRecordTime {
    C2DDecorationBase base;
    int32_t sprite[1];
} C2DRecordTime;
RR_SIZE32(C2DRecordTime, 0x1c);
C2D_PIECE_COMMON(C2DRecordTime);
C2D_PIECE_SPRITES(C2DRecordTime);
void C2DRecordTime_SlideIn(C2DDecorationBase *self, float t);

/* The digits of all the times: six rows of nine. */
typedef struct C2DAllTime {
    C2DDecorationBase base;
    int32_t sprite[54];
    int32_t bestTimeStart;
    int32_t lastLap;
    uint8_t bestTimeShown;
    int32_t bestTime;
    int32_t bestRow;
    int32_t lapTime[3];
} C2DAllTime;
RR_SIZE32(C2DAllTime, 0x110);
RR_OFF32(C2DAllTime, bestTime, 0xfc);
C2D_PIECE_COMMON(C2DAllTime);
C2D_PIECE_SPRITES(C2DAllTime);
void C2DAllTime_SlideIn(C2DDecorationBase *self, float t);
void C2DAllTime_ShowRow(C2DAllTime *self, int32_t row, int32_t mn, int32_t sc, int32_t ms, int32_t color,
                        uint8_t show);

/* ---- the nitro gauge ---- */
typedef struct C2DNitro {
    C2DDecorationBase base;
    int32_t sprite[9];          /* three for each of the three tanks */
    int32_t stockState[3];
} C2DNitro;
RR_SIZE32(C2DNitro, 0x48);
C2D_PIECE_COMMON(C2DNitro);
C2D_PIECE_SPRITES(C2DNitro);
void C2DNitro_SlideIn(C2DDecorationBase *self, float t);
void C2DNitro_ShowStock(C2DNitro *self, int32_t i, float scale, float alpha, float dy);

/* ---- the position and the laps ---- */
typedef struct C2DPosition {
    C2DDecorationBase base;
    int32_t sprite[6];
} C2DPosition;
RR_SIZE32(C2DPosition, 0x30);
C2D_PIECE_COMMON(C2DPosition);
C2D_PIECE_SPRITES(C2DPosition);
void C2DPosition_SlideIn(C2DDecorationBase *self, float t);
void C2DPosition_ShowPosition(C2DPosition *self, int32_t n, int32_t of, int32_t m);

typedef struct C2DPositionTour {        /* also the place that wins the race */
    C2DPosition base;
} C2DPositionTour;
RR_SIZE32(C2DPositionTour, 0x30);
C2D_PIECE_COMMON(C2DPositionTour);

typedef struct C2DLap {
    C2DPosition base;
} C2DLap;
RR_SIZE32(C2DLap, 0x30);
C2D_PIECE_COMMON(C2DLap);
void C2DLap_ShowLapCount(C2DLap *self, int32_t n, int32_t of, float x);

/* ---- messages ---- */
typedef struct C2DFlag {
    C2DDecorationBase base;
    int32_t sprite[1];
    int32_t clearedAtBind;
} C2DFlag;
RR_SIZE32(C2DFlag, 0x20);
C2D_PIECE_COMMON(C2DFlag);
C2D_PIECE_SPRITES(C2DFlag);

typedef struct C2DRaceInfo {
    C2DDecorationBase base;
    int32_t sprite[1];
    uint8_t shown;
} C2DRaceInfo;
RR_SIZE32(C2DRaceInfo, 0x20);
C2D_PIECE_COMMON(C2DRaceInfo);
C2D_PIECE_SPRITES(C2DRaceInfo);
void C2DRaceInfo_ShowComment(C2DRaceInfo *self, int32_t kind);

typedef struct C2DRaceInfoStart {       /* 3, 2, 1, go */
    C2DDecorationBase base;
    int32_t sprite[4];
} C2DRaceInfoStart;
RR_SIZE32(C2DRaceInfoStart, 0x28);
C2D_PIECE_COMMON(C2DRaceInfoStart);
C2D_PIECE_SPRITES(C2DRaceInfoStart);

typedef struct C2DRaceInfoFinish {
    C2DDecorationBase base;
    int32_t sprite[1];
} C2DRaceInfoFinish;
RR_SIZE32(C2DRaceInfoFinish, 0x1c);
C2D_PIECE_COMMON(C2DRaceInfoFinish);
C2D_PIECE_SPRITES(C2DRaceInfoFinish);

/* The window that shows the times at the end of a sector and of a lap. */
typedef struct ScreenPlace {
    float x, y;
} ScreenPlace;
RR_SIZE32(ScreenPlace, 0x8);
typedef struct C2DInfoWin {
    C2DDecorationBase base;
    int32_t sprite[30];
    int32_t scroll;
    int32_t step;
    int32_t lastTick;
    int32_t elapsed;
    int32_t lap;
    int32_t split;
    int32_t time;
    int32_t rivalTime;
    int32_t changed;
    int32_t layout;
    uint8_t placeShown;
    int32_t lastTime;
    int32_t bestSplit[3];
    int32_t firstChanged;
    ScreenPlace panel0, panel1;
} C2DInfoWin;
RR_SIZE32(C2DInfoWin, 0xe0);
RR_OFF32(C2DInfoWin, placeShown, 0xb8);
RR_OFF32(C2DInfoWin, panel0, 0xd0);
C2D_PIECE_COMMON(C2DInfoWin);
C2D_PIECE_SPRITES(C2DInfoWin);
void C2DInfoWin_ScrollStrip(C2DInfoWin *self, float x, float y);
void C2DInfoWin_PlacePanel(C2DInfoWin *self, int32_t sprite, int32_t n, float x, float y);
void C2DInfoWin_ShowNameTag(C2DInfoWin *self, float x, float y, int32_t a, int32_t b);
void C2DInfoWin_ShowTime(C2DInfoWin *self, int32_t slot, int32_t value, float *p, int32_t flag);

/* ---- tables ---- */
extern const MapInfo g_courseMaps[25];                          /* values in Race2DPieces.cpp, */
extern const float g_digitTints[2][4];                          /* as of these four */
extern const SwgRect g_infoDigitRects[12];
extern const float g_commentRects[5][4];
extern const SwgRect g_smallDigitRects[10] RR_DATA(0x1b071c);
extern const SwgRect g_bigDigitRects[14] RR_DATA(0x1b07bc);     /* the digits, then "1st" to "4th" */
#define g_bigDigitRectsAlt  (g_bigDigitRects + 9)               /* by place, 1..4 */
extern const SwgCorner g_markerRects[19] RR_DATA(0x1d5e44);     /* x, y, u, v: left, top, width, height */
extern const float g_nameTagRects[4][4] RR_DATA(0x1d5f74);
/* The clips of the pieces' sprites. */
extern const char *g_spriteSetCourse;
extern const char *g_spriteSetTimeLimit;
extern const char *g_spriteSetLapTime;
extern const char *g_spriteSetNitro;
extern const char *g_spriteSetTotalTime;
extern const char *g_spriteSetRecordTime;
extern const char *g_spriteSetPosition;
extern const char *g_spriteSetFlag;
extern const char *g_spriteSetRaceInfo;
extern const char *g_spriteSetRaceStart;
extern const char *g_spriteSetRaceFinish;
extern const char *g_spriteSetInfoWindow;
extern const char *g_spriteSetAllTime;

#endif

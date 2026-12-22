/* Race2DBeforeRace.h: the pieces that draw their own bars and texts: the panel before a race with the
 * choice of the music, the replay's, and the movie player's. */
#ifndef RACE_RACE2DBEFORERACE_H
#define RACE_RACE2DBEFORERACE_H

#include "race/Decoration2D.h"
#include "race/Race2DParts.h"
#include "rr/rr_types.h"

typedef struct C2DBeforeRace {
    C2DDecorationBase base;
    int32_t step;               /* 0 waiting, 1..5 the labels slide in, 6, 7 done */
    int32_t time;               /* the race clock when the step began */
    int32_t course;
    int32_t setting;
    int32_t track;
    int32_t mode;               /* 2 a wireless battle, 1 a time attack */
    float pos[13];              /* the texts' places, negative: hidden */
    float rate[13];
    float fade[4];              /* the bars' widths */
} C2DBeforeRace;
RR_SIZE32(C2DBeforeRace, 0xa8);
C2D_PIECE_COMMON(C2DBeforeRace);
void C2DBeforeRace_DrawOverlay(C2DDecorationBase *self);

typedef struct C2DReplay {
    C2DDecorationBase base;
} C2DReplay;
RR_SIZE32(C2DReplay, 0x18);
C2D_PIECE_COMMON(C2DReplay);
void C2DReplay_DrawOverlay(C2DDecorationBase *self);

typedef struct C2DAvPlayer {
    C2DDecorationBase base;
} C2DAvPlayer;
RR_SIZE32(C2DAvPlayer, 0x18);
C2D_PIECE_COMMON(C2DAvPlayer);
void C2DAvPlayer_DrawOverlay(C2DDecorationBase *self);

/* A text: where, and its message. base: the first of a row of messages that a number (the setting, the
   tour, the track) picks from in its place; -1 none. */
typedef struct OverlayText {
    int32_t x, y;
    int32_t text;
    int32_t base;
    int32_t unread10;
} OverlayText;
RR_SIZE32(OverlayText, 0x14);
typedef struct ScreenPos {
    int32_t x, y;
} ScreenPos;
RR_SIZE32(ScreenPos, 0x8);

extern const OverlayText g_beforeRaceTexts[13] RR_DATA(0x1b189c);
extern const int32_t g_raceNumberTexts[24] RR_DATA(0x1b1aa0);
extern const int32_t g_replayTextIds[4] RR_DATA(0x1b1c2c);
extern const OverlayText g_avPlayerTextsEnglish[16] RR_DATA(0x1b1dcc);
extern const OverlayText g_avPlayerTextsLanguage2[16] RR_DATA(0x1b1f0c);
extern const OverlayText g_avPlayerTextsLanguage3[16] RR_DATA(0x1b204c);
extern const OverlayText g_avPlayerTextsLanguage4[16] RR_DATA(0x1b218c);
extern const OverlayText g_avPlayerTextsLanguage5[16] RR_DATA(0x1b22cc);
/* Values of these in Race2DBeforeRace.cpp. Colours are red, green, blue, alpha of four corners. */
extern const int32_t g_courseNameTexts[25];
extern ScreenPos g_replayTextPlaces[4];                 /* the last three move with the language */
extern const C2DRect g_beforeRaceBars[4];
extern const float g_beforeRaceBarColours[4][4][4];
extern const C2DRect g_replayBars[3];
extern const float g_replayBarColours[3][4][4];
extern const C2DRect g_avPlayerBars[5];
extern const float g_avPlayerBarColours[5][4][4];

#endif

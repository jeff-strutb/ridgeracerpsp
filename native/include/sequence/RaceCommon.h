/* RaceCommon.h: the drawing every kind of race shares: the views, the mirror, the cars.
 *
 * The player's view fills a window of any shape: CView_Update opens its lens. The mirror in its
 * frame and the race's small texture keep their own shape and lens. All this runs once a tick; the
 * picture between two ticks is the drawing layer's (gfx_object, gfx_cut). */
#ifndef SEQUENCE_RACECOMMON_H
#define SEQUENCE_RACECOMMON_H

#include "rr/rr_types.h"
#include "rr/rr_gfx.h"
#include "sequence/RaceView.h"

typedef struct CRidgeCar CRidgeCar;     /* race/RidgeCarBase.h */
typedef struct CCarJobCtrlPSP CCarJobCtrlPSP;   /* race/CarJobCtrl.h */

extern int32_t g_defaultLens;           /* starts as 1: the view is from the car itself */
extern int32_t g_raceMirrored;          /* the course is driven the other way round */
extern int32_t g_raceMirroredCopy;
extern int32_t g_showRivalNames;        /* a wireless race */
extern int8_t g_viewsStepped;           /* the views were stepped since the last draw */
extern int8_t g_overlayHideMode;        /* 0 to 2, stepped by a button: what of the 2D display shows */
extern int8_t g_overlayPeek;            /* the button is held: the display is shown for as long */
extern uint8_t g_overlayPeekFrames;
extern int32_t g_subScreenBorderRed;    /* the mirror's frame */
extern int32_t g_subScreenBorderGreen;
extern int32_t g_subScreenBorderBlue;
extern uint16_t g_subScreenBorderWidth; /* starts as 1 */
extern void *g_raceSequenceObject;      /* the race's cameras, as given to BeginRaceSequence */

/* The race's small texture: 64 by 64, the course seen from the player's car, reflected in the cars.
   It takes the place of the decomp's g_raceTextureFormat, Id, Offset and Depth. */
extern GfxTarget *g_raceTexture;
void SetUpRaceTexture(void);
void ReleaseRaceTexture(void);
GfxTarget *GetRaceTexture(void);

/* Once a race: mirrored as above, and the race's CCamCtrl, which nobody reads. The camera starts anew: gfx_cut. */
void BeginRaceSequence(CCarJobCtrlPSP *cars, int mirrored, void *sequence);
void EndRaceSequence(void);
/* A tick of the player's view and the mirror's: the lens, the mirrored drawing and the buttons
   that hide the display. resultPulse: CInfoRace.resultPulse. */
void StepViews(int unused, RaceView *view, RaceView *mirror, int resultPulse);

/* The drawing goes to the frame's own list (system/CallList.h). DrawRaceView draws the whole race
   seen by a view, with the others; car is the player's when NULL. */
void DrawRaceView(int player, RaceView *view, RaceView *mirror, CCarJobCtrlPSP *cars, CRidgeCar *car);
void DrawRaceCars(int unused, RaceView *view, CCarJobCtrlPSP *cars, CRidgeCar *unusedCar);
void DrawRaceTexture(RaceView *view, CRidgeCar *car);
/* The mirror, in its frame at the window's upper edge; then the main view's viewport again. */
void DrawSubScreen(RaceView *mirror, RaceView *view, int unused);
void DrawRaceOverlay(void);             /* the 2D display, each piece at its own anchor */

int  RaceCommonReturnZero(void);
void RaceCommonEmptyHook(void);

#endif

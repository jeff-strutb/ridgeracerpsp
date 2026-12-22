/* Race2DParts.h: C2DList, the pieces of a race overlay (or of the movie player's), and what the pieces
 * ask of the overlay. */
#ifndef RACE_RACE2DPARTS_H
#define RACE_RACE2DPARTS_H

#include "race/Decoration2D.h"
#include "rr/rr_types.h"

typedef struct CRace2DBase CRace2DBase;         /* race/Race2DBase.h */

/* The pieces, by PieceKind and the number CreatePiece takes. */
enum {
    PIECE_COURSE_MAP = 1,
    PIECE_COURSE_MAP_WBATTLE = 2,
    PIECE_TIME_LIMIT = 3,
    PIECE_LAP_TIME = 4,
    PIECE_NITRO = 5,
    PIECE_TOTAL_TIME = 6,
    PIECE_RECORD_TIME = 7,
    PIECE_POSITION = 8,
    PIECE_POSITION_TOUR = 9,
    PIECE_LAP = 10,
    PIECE_FLAG = 11,
    PIECE_RACE_INFO = 12,
    PIECE_RACE_INFO_START = 13,
    PIECE_RACE_INFO_FINISH = 14,
    PIECE_INFO_WINDOW = 15,
    PIECE_ANALOG_METER = 16,
    PIECE_DIGITAL_METER = 17,
    PIECE_PACMAN_METER = 18,            /* its PieceKind is PIECE_ANALOG_METER, */
    PIECE_RALLYX_METER = 19,            /* and so is this one's */
    PIECE_BEFORE_RACE = 20,
    PIECE_REPLAY = 21,
    PIECE_AV_PLAYER = 22,
    PIECE_ALL_TIME = 23
};
enum { C2D_LIST_PIECES = 32 };

struct C2DList {
    C2DDecorationBase *piece[C2D_LIST_PIECES];
    int32_t count;
    CRace2DBase *owner;
    Blink blink;
};
RR_SIZE32(C2DList, 0x9c);
RR_OFF32(C2DList, blink, 0x88);


void C2DList_Init(C2DList *self);
/* kind 0..3: the race overlays (normal, by laps, wireless battle, tour), 4: the movie player's,
   5: the replay's. */
int32_t C2DList_Build(C2DList *self, int32_t kind, CRace2DBase *o);
int32_t C2DList_CreateNormalPieces(C2DList *self, CRace2DBase *o);
int32_t C2DList_CreateLapPieces(C2DList *self, CRace2DBase *o);
int32_t C2DList_CreateWirelessBattlePieces(C2DList *self, CRace2DBase *o);
int32_t C2DList_CreateTourPieces(C2DList *self, CRace2DBase *o);
int32_t C2DList_CreateReplayPieces(C2DList *self, CRace2DBase *o);
int32_t C2DList_CreateAvPlayerPieces(C2DList *self, CRace2DBase *o);
int32_t C2DList_FreePieces(C2DList *self);
int32_t C2DList_StepPieces(C2DList *self);
void C2DList_DrawPieces(C2DList *self);
void C2DList_Clear(C2DList *self);
void C2DList_BindPieces(C2DList *self);
int32_t C2DList_CreatePiece(C2DList *self, int32_t id);
int32_t C2DList_AddPiece(C2DList *self, C2DDecorationBase *p);
void C2DList_ShowPieceKind(C2DList *self, int32_t id, uint8_t on);
/* The overlay's numbers; 0 without an overlay. */
int32_t C2DList_GetStartLevel(C2DList *self);
int32_t C2DList_GetPanelType(C2DList *self);
int32_t C2DList_GetCourseIndex(C2DList *self);
int32_t C2DList_GetTourNum(C2DList *self);
int32_t C2DList_GetTourSubNum(C2DList *self);
int32_t C2DList_GetQualifyPosition(C2DList *self);
int32_t C2DList_GetRaceKind(C2DList *self);
int32_t C2DList_IsCourseMirrored(C2DList *self);
int32_t C2DList_IsReplay(C2DList *self);
int32_t C2DList_IsMovieReplay(C2DList *self);
void C2DList_SetRaceMusicMenu(C2DList *self, int32_t v);
int32_t C2DList_GetRaceMusicMenu(C2DList *self);        /* 1 without an overlay */
void C2DList_SetRecordsShown(C2DList *self, int32_t v);
int32_t C2DList_GetRecordsShown(C2DList *self);
void C2DList_ClearRecordsShown(C2DList *self);

#endif

/* Decoration2D.h: C2DDecorationBase, the base of the race panel's pieces (the lap counter, the position,
 * the times, the map, the meters): it binds a piece to its sprites and slides it in as the race
 * begins. Also the pulse of the pieces that blink. */
#ifndef RACE_DECORATION2D_H
#define RACE_DECORATION2D_H

#include "rr/rr_gfx.h"
#include "rr/rr_types.h"
#include "swg/Swg.h"                    /* SwgPlayer, SwgCorner */

typedef struct C2DList C2DList;         /* race/Race2DParts.h */

/* Two brightness levels between 0.4 and 1, one cycling every 1.8 s, the other every 1.2 s. */
typedef struct Blink {
    int32_t time;
    int32_t phase;
    int32_t clock;              /* the race clock it last saw */
    float slow;
    float fast;
} Blink;
RR_SIZE32(Blink, 0x14);
void ResetBlink(Blink *b);
void StepBlink(Blink *b);

typedef struct C2DRect {
    float x, y, w, h;
} C2DRect;
RR_SIZE32(C2DRect, 0x10);

typedef struct C2DDecorationBase C2DDecorationBase;
typedef struct C2DDecorationBaseVtbl {
    void (*Fini)(C2DDecorationBase *self);
    void (*Delete)(C2DDecorationBase *self);
    int32_t (*PieceKind)(C2DDecorationBase *self);              /* PIECE_*, race/Race2DParts.h */
    int32_t (*SpriteCount)(C2DDecorationBase *self);
    int32_t (*SpriteHandle)(C2DDecorationBase *self, int32_t i);
    int32_t (*BindPiece)(C2DDecorationBase *self, SwgPlayer *group, C2DList *race);
    int32_t (*Draw)(C2DDecorationBase *self);                   /* pure */
    int32_t (*StepPiece)(C2DDecorationBase *self);
    void (*DrawOverlay)(C2DDecorationBase *self);
    int32_t *(*SpriteSlot)(C2DDecorationBase *self, int32_t i);
    const char *(*SpriteSetName)(C2DDecorationBase *self);      /* the clip its sprites come from */
    void (*SlideIn)(C2DDecorationBase *self, float t);
    int32_t anchor;             /* GFX_ANCHOR_*: the edge or corner of the window the piece sits by */
    int32_t (*SpriteAnchor)(C2DDecorationBase *self, int32_t i);        /* that of one sprite, for a piece
                                                                           in several places; NULL: anchor */
    uint32_t moving;            /* bit i: sprite i moves smoothly between ticks (gfx_object). A digit or a
                                   lamp that changes from one picture to the next must not. */
} C2DDecorationBaseVtbl;

struct C2DDecorationBase {
    const C2DDecorationBaseVtbl *vt;
    C2DList *race;              /* the list it is in, with the race's numbers */
    SwgPlayer *group;           /* the sprites */
    uint8_t on;
    int32_t state;              /* 0 waiting, 1 to start, 2 sliding in, 3 in */
    int32_t start;              /* the race clock then */
};
RR_SIZE32(C2DDecorationBase, 0x18);
RR_OFF32(C2DDecorationBase, state, 0x10);

/* The base's own slots; the pieces use those they do not replace. */
void C2DDecorationBase_Init(C2DDecorationBase *self);
void C2DDecorationBase_Fini(C2DDecorationBase *self);
void C2DDecorationBase_Delete(C2DDecorationBase *self);
int32_t C2DDecorationBase_PieceKind(C2DDecorationBase *self);           /* 0 */
int32_t C2DDecorationBase_SpriteCount(C2DDecorationBase *self);         /* 0 */
int32_t C2DDecorationBase_SpriteHandle(C2DDecorationBase *self, int32_t i);     /* 0 */
int32_t C2DDecorationBase_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race);
int32_t C2DDecorationBase_StepPiece(C2DDecorationBase *self);           /* 1 once it slides in */
void C2DDecorationBase_DrawOverlay(C2DDecorationBase *self);            /* nothing */
int32_t *C2DDecorationBase_SpriteSlot(C2DDecorationBase *self, int32_t i);      /* NULL */
const char *C2DDecorationBase_SpriteSetName(C2DDecorationBase *self);   /* NULL */
void C2DDecorationBase_SlideIn(C2DDecorationBase *self, float t);       /* nothing */

void C2DDecorationBase_ShowAllSprites(C2DDecorationBase *self, uint8_t show);
/* t: thirds of a millisecond. */
void C2DDecorationBase_SplitTime(C2DDecorationBase *self, int32_t t, int32_t *min, int32_t *sec,
                                 int32_t *ms);
void C2DDecorationBase_MakeCorners(C2DDecorationBase *self, SwgCorner c[4], const C2DRect *r);
int32_t C2DDecorationBase_AllocSprites(C2DDecorationBase *self);

/* Where sprite i sits in the window, and what it is named with for gfx_object (NULL: it does not move
   between ticks). gfx_object_cut(SpriteSlot(i)) keeps a sprite from sliding when it jumps. */
int32_t C2DDecorationBase_GetSpriteAnchor(C2DDecorationBase *self, int32_t i);
const void *C2DDecorationBase_GetSpriteOwner(C2DDecorationBase *self, int32_t i);

/* The SpriteHandle of every piece that has sprites: *SpriteSlot(i). */
int32_t C2DPiece_SpriteHandle(C2DDecorationBase *self, int32_t i);

/* The slots each piece fills itself. All take the base, as the table does. */
#define C2D_PIECE_COMMON(T) \
    extern const C2DDecorationBaseVtbl T##_vtbl; \
    void T##_Init(T *self); \
    int32_t T##_PieceKind(C2DDecorationBase *self); \
    int32_t T##_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race); \
    int32_t T##_Draw(C2DDecorationBase *self); \
    int32_t T##_StepPiece(C2DDecorationBase *self)
#define C2D_PIECE_SPRITES(T) \
    int32_t T##_SpriteCount(C2DDecorationBase *self); \
    int32_t *T##_SpriteSlot(C2DDecorationBase *self, int32_t i); \
    const char *T##_SpriteSetName(C2DDecorationBase *self)

#endif

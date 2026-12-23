/* SwgPlayer.h: what a screen holds of the menu movie player: the player itself, the text drawer and
 * the sprite groups. Included by Swg.h.
 *
 * The functions keep their names. SwgMovie* work on a player whose movie draws itself (the menus);
 * Movie* and SpriteGroup* on one whose sprites the screen draws and moves (the race's panel). */
#ifndef SWG_PLAYER_H
#define SWG_PLAYER_H

#include "swg/Swg.h"

struct CMessageText;                    /* system/MessageText: the message file and its fonts */

/* ---- laid out text ---- */
/* What LayOutMessage writes: lines of glyphs, each with its place and its two corners in the font's
   texture. The thousands of v number the texture page. */
typedef struct SwgGlyph { int16_t x, y, u0, v0, u1, v1; int32_t unk_0c; } SwgGlyph;
RR_SIZE32(SwgGlyph, 0x10);
enum { SWG_TEXT_LINES = 7, SWG_TEXT_GLYPHS = 400, SWG_TEXT_RING = 20, SWG_TEXT_REFS = 8 };
typedef struct SwgTextLine { int32_t count; SwgGlyph glyph[SWG_TEXT_GLYPHS]; } SwgTextLine;
RR_SIZE32(SwgTextLine, 0x1904);
typedef struct SwgTextRecord { int32_t groups; SwgTextLine group[SWG_TEXT_LINES]; } SwgTextRecord;
RR_SIZE32(SwgTextRecord, 0xaf20);

/* Draws messages of the message file. A screen draws the same texts in the same order each frame:
   the drawer keeps the last 20 laid out, by their place in that order. */
typedef struct SwgTextDrawer {
    struct CMessageText *source;
    SwgTextRecord *measured;            /* the text SwgMeasureText laid out last */
    int32_t page;                       /* the first texture of the text in hand */
    int32_t measuredKey, measuredWidth;
    int32_t next;                       /* the kept text whose turn it is */
    SwgTextRecord *records;             /* SWG_TEXT_RING of them */
    int32_t key[SWG_TEXT_RING];
    int32_t refs[SWG_TEXT_REFS][SWG_TEXT_RING];
    int32_t width[SWG_TEXT_RING];
    int32_t pages[SWG_TEXT_RING];
    uint8_t dirty;                      /* an argument has changed: the next text is laid out anew */
} SwgTextDrawer;
RR_SIZE32(SwgTextDrawer, 0x390);
RR_OFF32(SwgTextDrawer, width, 0x2ec);

extern SwgTextDrawer g_swgTextDrawer;   /* the one all the movies share */
/* Makes and releases it (the original does so before and after main). */
void SwgPlayerStaticConstruct(void);
void SwgPlayerStaticDestroy(void);

void SwgTextDrawerConstruct(SwgTextDrawer *self);
void SwgTextDrawerDestruct(SwgTextDrawer *self);
void SwgTextDrawerInit(SwgTextDrawer *self);
void SwgTextDrawerRelease(SwgTextDrawer *self);
void SwgSetWrapLimit(SwgTextDrawer *self, int v);
void SwgAttachMessageFile(SwgTextDrawer *self, void *file);
/* The arguments of a message (0..7): the number of another message, or a text. */
void SwgSetTextRef(SwgTextDrawer *self, int index, int ref);
void SwgSetText(SwgTextDrawer *self, int index, const char *text, int unused);
void SwgSetTextSjis(SwgTextDrawer *self, int index, const char *text, int unused);
void SwgSetTextWide(SwgTextDrawer *self, int index, const uint16_t *text, int unused);
void SwgLayOutText(SwgTextDrawer *self, SwgTextRecord *rec, int *page, int key, int width);
void SwgResetTextRing(SwgTextDrawer *self);
int SwgGetTextRingSlot(const SwgTextDrawer *self);
int SwgMeasureText(SwgTextDrawer *self, int key, int width);
int SwgCountTextLines(SwgTextDrawer *self, int key, int width);

/* The drawers. x, y: the text's corner (or the middle of its lines); r, g, b, a: 0..1; key: the
   message; width: where lines wrap; textures: the font's texture files by page. Each returns 1, or 0
   when there was nothing to draw. */
int SwgDrawLaidOutText(void *unused, int x, int y, const SwgTextRecord *rec, int page, void *const *textures,
                       float r, float g, float b, float a);
int SwgDrawText(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                void *const *textures);
int SwgDrawTextCentred(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                       void *const *textures);
int SwgDrawTextScaled(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a,
                      int key, int width, void *const *textures);
int SwgDrawTextLineOffsets(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key,
                           const int *offsets, int width, void *const *textures);
int SwgDrawTextScaledLeft(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a,
                          int key, int width, void *const *textures);
int SwgDrawTextFading(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                      void *const *textures, float from, float step);
int SwgDrawTextScaledFading(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b, float a,
                            int key, int width, void *const *textures, float from, float step);
/* These run round and round in a window; *scroll is how far, kept within one round. */
int SwgDrawTextScrolling(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key, int width,
                         int gap, void *const *textures, float *scroll);
int SwgDrawTextScrollingLine(SwgTextDrawer *self, int x, int y, float r, float g, float b, float a, int key,
                             int left, int width, int gap, void *const *textures, float *scroll);
int SwgDrawTextScaledScrolling(SwgTextDrawer *self, int x, int y, float sx, float sy, float r, float g, float b,
                               float a, int key, int width, int gap, void *const *textures, float *scroll);

/* ---- names for what is drawn by hand ---- */
/* Names what the text drawers, SwgDrawTexturedQuad, DrawColorStrip and DrawColorLines draw from here on
   (gfx_object): each text and quad moves smoothly between ticks from where the same one was, and one that
   shows something else than a tick ago does not. NULL ends it. While a movie draws one of its pictures
   (CSwgSub's drawItem) that is already done, with the picture's clip. Without a name they draw under the
   gfx_object of the caller. */
void SwgNameDrawing(const void *owner, int part);
/* The same, with what the place has beyond the whole pixels the drawers take. */
void SwgNameDrawingAt(const void *owner, int part, float dx, float dy);

/* ---- drawing state and plain quads ---- */
/* What the last quads left set, so that it is only sent when it changes. */
typedef struct SwgDrawState { const void *texture; int32_t blend; } SwgDrawState;

void SwgBeginQuadState(SwgDrawState *s);
void SwgBeginDrawState(SwgDrawState *s);
void SwgEndQuadState(void);
void SwgClearDepth(void);
void SwgSetBlendMode(int mode);         /* 1 adds, 2 subtracts, else blends by alpha */
void SwgSendTexture(void *file);
/* Four corners with x, y and texel coordinates, in the order of a strip's 0, 1, 3, 2. */
int SwgDrawTexturedQuad(const int x[4], const int y[4], const int u[4], const int v[4], void *texture,
                        float r, float g, float b, float a);
int DrawColorStrip(const float x[4], const float y[4], const float z[4], const float r[4], const float g[4],
                   const float b[4], const float a[4], int ret);
int DrawColorLines(const float x[2], const float y[2], const float z[2], const float r[2], const float g[2],
                   const float b[2], const float a[2], int ret);

/* ---- a sprite group's quads ---- */
typedef struct SwgQuadVtx { uint16_t u, v; GfxColor color; float x, y, z; } SwgQuadVtx;
RR_SIZE32(SwgQuadVtx, 0x14);
/* A point of a bar's colours: they hold up to palette entry x, c0 below the bar's level and c1
   above it. A list ends with x = -1. */
typedef struct SwgRampPoint { int32_t x; GfxColor c0, c1; } SwgRampPoint;
RR_SIZE32(SwgRampPoint, 0xc);

typedef struct SwgQuad {
    SwgQuadVtx vertex[4];
    int32_t firstColumn, lastColumn;    /* the 64 pixel columns it covers */
    GfxColor color;
    float x[4], y[4];                   /* the corners before any movement */
    const GfxTexture *texture;
    int32_t id;                         /* the name of the clip it came from */
    int32_t cell;                       /* a texture of the group whose palette it takes, 0 its own */
    uint8_t visible, clipped;
    int32_t clip[4];                    /* x0, y0, x1, y1 inclusive */
    const SwgRampPoint *bar;            /* colours written into the palette before it is drawn */
    int32_t barLevel;
    uint8_t mask;                       /* 1 starts the round mask of the map disc, 2 ends it */
    int32_t blend;
} SwgQuad;
RR_SIZE32(SwgQuad, 0xac);
RR_OFF32(SwgQuad, texture, 0x7c);
RR_OFF32(SwgQuad, visible, 0x88);
RR_OFF32(SwgQuad, blend, 0xa8);

typedef struct SwgRect { int32_t u0, v0, u1, v1; } SwgRect;
typedef struct SwgCorner { float x, y, u, v; } SwgCorner;

/* Draws one quad with the state in s; textures: the group's texture numbers, for its cell. */
void SwgWriteQuad(GfxList *l, SwgDrawState *s, const SwgQuad *quad, const int32_t *textures);
int SwgDrawQuad(GfxList *l, SwgDrawState *s, const SwgQuad *quad);

/* ---- the renderers, the sound controller and the callback of the game ---- */
typedef int (*SwgSoundFn)(const char *name);
typedef struct CSwgRenderer {
    SwgRenderer base;
    int32_t blend;                      /* the mode in force, -1 not known */
    SwgDrawState state;
    void *const *textures;              /* the font's texture files by page */
    SwgTextDrawer *drawer;
    CSwgSub *hook;
} CSwgRenderer;
typedef struct CSwgRenderer2 {          /* collects the movie's sprites instead of drawing them */
    SwgRenderer base;
    void *const *textures;
    SwgTextDrawer *drawer;
    SwgQuad *quads;                     /* NULL: only count */
    int32_t count;
} CSwgRenderer2;
typedef struct CSwgSoundController { SwgSound base; SwgSoundFn play, stop; } CSwgSoundController;
typedef struct CSwgCallBack {
    SwgCallback base;
    const SwgNameList *pictures;        /* the file's picture names */
    const SwgNameList *commands;        /* and its command names */
    CSwgSub *hook;
    int32_t *state;                     /* the player's, set by the command _SWGEND */
    uint8_t *repeats;
} CSwgCallBack;

CSwgRenderer *CSwgRenderer_New(CSwgSub *hook);
CSwgRenderer2 *CSwgRenderer2_New(void);
CSwgSoundController *CSwgSoundController_New(void);
CSwgCallBack *CSwgCallBack_New(CSwgSub *hook);

/* ---- the player ---- */
typedef struct SwgPlayer {
    Movie *movie;
    int32_t ownsRenderer, ownsSound, ownsCallBack;
    int32_t state;                      /* 1: the movie has said it is over */
    int32_t unk_14;
    uint8_t repeats;                    /* a direction that is held is sent again and again */
    CSwgSub *hook;                      /* the game's object behind the movie; set before Create */
    int32_t quadCount;
    SwgQuad *quads;
    const SwgRect *rects;               /* rectangles SpriteGroupSetRectIndex picks from */
    int32_t unk_2c, unk_30;
    const int32_t *textures;            /* the texture numbers a quad's cell names */
    const GfxTexture **loaded;          /* the group's textures, one per sprite of the movie */
} SwgPlayer;

void SwgMovieConstruct(SwgPlayer *self);
void SwgMovieDestruct(SwgPlayer *self);
void SwgMovieInit(SwgPlayer *self);
/* Opens a movie in place of the one the player had; 1, or 0 when the file is no movie. textures:
   a texture file for each sprite. The renderer, sound controller and callback may be NULL: the
   player makes its own. */
int SwgMovieCreate(SwgPlayer *self, const SwgData *file, void *const *textures, int unused, SwgCallback *callBack,
                   SwgSound *sound, SwgRenderer *renderer);
void SwgMovieRelease(SwgPlayer *self);
void SwgMovieRestart(SwgPlayer *self);
void SwgMovieSendPad(SwgPlayer *self);
void SwgMovieSendPadRepeating(SwgPlayer *self);
void SwgMovieSendKey(SwgPlayer *self, char key);        /* one of the letters the pad has for a movie */
void SwgMovieDoNothing(SwgPlayer *self);
void SwgMovieSetTextureTable(SwgPlayer *self, void *const *textures);
void *const *SwgMovieGetTextureTable(SwgPlayer *self);
void SwgMovieAttachMessageText(SwgPlayer *self, void *file);
SwgTextDrawer *SwgMovieGetTextDrawer(SwgPlayer *self);
void SwgMovieStep(SwgPlayer *self);
void SwgMovieDraw(SwgPlayer *self);
void SwgMovieMeasure(SwgPlayer *self);  /* where everything lies now, without drawing it */
/* What the movie drew last, in its order, for whoever wants to know what lies where: valid until the movie's next
   step. text is a text's name ("TEXT003001004"), NULL for a sprite; what has never been drawn has no size. */
typedef struct SwgDrawn {
    const MovieController *clip;
    const char *text;
    int32_t sprite;                     /* -1: a text */
    float alpha;
    float x0, y0, x1, y1;               /* on the screen: beside 480 x 272 in a window of another shape; in an
                                           upright one where the page has it, see SwgMoviePoint */
} SwgDrawn;
int SwgMovieDrawnCount(const SwgPlayer *self);
void SwgMovieGetDrawn(const SwgPlayer *self, int i, SwgDrawn *out);
/* A point of the window as the page has it: in an upright window its parts lie elsewhere, and larger. */
void SwgMoviePoint(const SwgPlayer *self, float *x, float *y);
/* The line of help is this much larger in an upright window. */
#define SWG_HELP_SCALE 1.5f
const char *SwgClipName(const MovieController *clip);      /* "" when it has none */
const MovieController *SwgMovieKeyClip(const SwgPlayer *self, char key);     /* whose button waits for the key now */
/* A movie is fitted to a window of any shape around the original's screen in its middle. Say 1 when it
   is to be drawn under a gfx_anchor of the caller's instead: then it is left as it is laid out. */
void SwgMovieSetAnchored(SwgPlayer *self, int anchored);
void SwgMovieSetPaused(SwgPlayer *self, int paused);
void SwgMovieSetPointer(SwgPlayer *self, float x, float y);
void SwgMovieSetCallback(SwgPlayer *self, SwgSoundFn play, SwgSoundFn stop);
int SwgMovieFindClip(SwgPlayer *self, const char *clip);
void SwgMovieSetPositionById(SwgPlayer *self, int id, float x, float y);
void SwgMovieSetPosition(SwgPlayer *self, const char *clip, float x, float y);
void SwgMovieGetPosition(SwgPlayer *self, const char *clip, float *x, float *y);
void SwgMovieRotateById(SwgPlayer *self, int id, float degrees);
void SwgMovieRotate(SwgPlayer *self, const char *clip, float degrees);
void SwgMovieSetVisibleById(SwgPlayer *self, int id, int visible);
void SwgMovieSetVisible(SwgPlayer *self, const char *clip, int visible);
/* keep: the action is done again when the clip is made anew. */
void SwgMovieGotoFrameById(SwgPlayer *self, int id, int frame, int keep);
void SwgMovieGotoFrame(SwgPlayer *self, const char *clip, int frame, int keep);
void SwgMovieGotoLabelById(SwgPlayer *self, int id, int label, int keep);
void SwgMovieGotoLabel(SwgPlayer *self, const char *clip, const char *label, int keep);
void SwgMoviePlayById(SwgPlayer *self, int id, int keep);
void SwgMoviePlay(SwgPlayer *self, const char *clip, int keep);
void SwgMovieStopById(SwgPlayer *self, int id, int keep);
void SwgMovieStop(SwgPlayer *self, const char *clip, int keep);

/* ---- sprite groups ---- */
void MovieConstruct(SwgPlayer *self);
void MovieDestruct(SwgPlayer *self);
void MovieInit(SwgPlayer *self);
/* textures: a texture number for each sprite; cells: the numbers SpriteGroupSetCell names. */
int MovieLoad(SwgPlayer *self, const SwgData *file, const int32_t *textures, const SwgRect *rects,
              const int32_t *cells);
void MovieMakeEntries(SwgPlayer *self);
void MovieFreeBlock(SwgPlayer *self);
void MovieDrawEntries(SwgPlayer *self);
void MovieDrawEntriesDirect(SwgPlayer *self);
void MovieDrawBegin(void);
void MovieDrawState(void);              /* ends what MovieDrawBegin began */

/* The first quad of a clip, or -1; *count how many follow one another. */
int SpriteGroupAlloc(SwgPlayer *self, const char *clip, int *count);
void SpriteGroupSetCorners(SwgPlayer *self, int index, const SwgCorner corner[4]);
void SpriteGroupSetBlend(SwgPlayer *self, int index, int blend);
void SpriteGroupSetWindow(SwgPlayer *self, int index, int x0, int y0, int x1, int y1);
void SpriteGroupSetCell(SwgPlayer *self, int index, int cell);
void SpriteGroupSetBarCells(SwgPlayer *self, int index, const SwgRampPoint *points, int level);
void SpriteGroupSetRectIndex(SwgPlayer *self, int index, int rect);
void SpriteGroupSetRect(SwgPlayer *self, int index, SwgRect r);
void SpriteGroupShow(SwgPlayer *self, int index, int visible);
void SpriteGroupMoveTo(SwgPlayer *self, int index, float x, float y);
void SpriteGroupGetPosition(SwgPlayer *self, int index, float *x, float *y);
void SpriteGroupMove(SwgPlayer *self, int index, float x, float y);
void SpriteGroupRotate(SwgPlayer *self, int index, float cx, float cy, float angle);
void SpriteGroupSetColor(SwgPlayer *self, int index, float r, float g, float b, float a);
void SpriteGroupSetCornerColors(SwgPlayer *self, int index, const float r[4], const float g[4], const float b[4],
                                const float a[4]);
void SpriteGroupScale(SwgPlayer *self, int index, float fx, float fy);
void SpriteGroupScaleMove(SwgPlayer *self, int index, float sx, float sy, float dx, float dy);
void SpriteGroupScaleRotate(SwgPlayer *self, int index, float cx, float cy, float angle, float sx, float sy);
void SpriteGroupScaleRotateMove(SwgPlayer *self, int index, float cx, float cy, float angle, float sx, float sy,
                                float x, float y);
void SpriteGroupSetTexture(SwgPlayer *self, int index, const GfxTexture *texture);
const GfxTexture *SpriteGroupGetTexture(SwgPlayer *self, int index);
void SpriteGroupSetMode1(SwgPlayer *self, int index);
void SpriteGroupSetMode2(SwgPlayer *self, int index);
void SpriteGroupGetSize(SwgPlayer *self, int index, float *width, float *height);
/* Four corners (two for the line), each x, y, red, green, blue, alpha. */
void SpriteGroupDrawBar(float x0, float y0, float r0, float g0, float b0, float a0,
                        float x1, float y1, float r1, float g1, float b1, float a1,
                        float x2, float y2, float r2, float g2, float b2, float a2,
                        float x3, float y3, float r3, float g3, float b3, float a3);
void SpriteGroupDrawLine(float x0, float y0, float r0, float g0, float b0, float a0,
                         float x1, float y1, float r1, float g1, float b1, float a1);

#endif

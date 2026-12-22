/* Swg.h: the menu movie player.
 *
 * A Movie plays one converted file (SwgData): a tree of MovieControllers (clips), each running the
 * opcodes of its current frame. A SwgPlayer is what a screen holds: the movie, its text drawer and
 * the hooks to the game. A sprite group (Movie*, SpriteGroup*) is a movie of plain sprites whose
 * quads the screen moves by itself. */
#ifndef SWG_H
#define SWG_H

#include "rr/rr_gfx.h"
#include "swg/SwgContext.h"


extern SwgMatrix g_movieIdentityMatrix;
extern SwgCxform g_movieIdentityCxform;

/* ---- the player's heap ---- */
/* Its arena is the host's heap here; the names stay for the screens that open and close it. */
int SwgHeapInit(uint32_t size);
void SwgHeapReset(void);
void SwgHeapTerm(void);
void SwgHeapDump(void);
void SwgHeapDumpIfReady(void);
void *SwgHeapAlloc(size_t n);
void SwgHeapFree(void *p);

/* ---- input ---- */
enum { SWG_EV_NONE = 0, SWG_EV_POINT = 1, SWG_EV_DOWN = 5, SWG_EV_UP = 6 };
struct SwgEvent {
    int32_t type;
    union { float x; int8_t key; int32_t id; } a;   /* where the pointer is; the key; the item, or the
                                           direction from 1 on (0: none) */
    float y;
    uint8_t taken;                      /* an item has answered the pointer */
};
RR_SIZE32(SwgEvent, 0x10);

/* ---- controllers: clips and buttons ---- */
enum { SWG_CONTROLLER_CLIP, SWG_CONTROLLER_BUTTON };
typedef struct SwgController SwgController;
typedef struct SwgControllerVtbl {
    void (*fini)(SwgController *self);
    int type;                           /* SWG_CONTROLLER_*: the original's class test */
} SwgControllerVtbl;
struct SwgController { const SwgControllerVtbl *vt; };

typedef struct ButtonController ButtonController;
struct ButtonController {
    SwgController base;
    const SwgPlace *command;            /* what placed it */
    const SwgPlace *cursor;
    const SwgButton *shape;
    const SwgTrigger *triggers;
    int32_t ntriggers;
    uint32_t state;                     /* bit 0 up; bit 1 set: silent (FireEventTable) */
    MovieController *parent;
    ButtonController *prev, *next;
};
extern const SwgControllerVtbl g_buttonControllerVtbl;
void ButtonController_Init(ButtonController *self, const SwgButton *shape);
void FireEventTable(ButtonController *b, unsigned event);           /* system/WidgetHit */

/* The event scripts a clip can have. */
enum { SWG_SLOT_LOAD, SWG_SLOT_UNLOAD, SWG_SLOT_FRAME, SWG_SLOT_KEYDOWN, SWG_SLOT_KEYUP, SWG_SLOTS };

typedef struct MovieMemory MovieMemory;
typedef struct SwgMemory SwgMemory;
struct MovieController {
    SwgController base;
    const SwgPlace *placedBy;           /* the command that made it */
    const SwgPlace *placedAt;           /* the record that moves it, when not the command itself */
    Movie *owner;
    MovieMemory *memory;
    MovieController *parentClip;
    MovieController *next, *prev;
    const SwgData *file;
    const SwgClipDef *def;
    struct {                            /* the clip's own transform, on top of where it is placed */
        SwgMatrix matrix;
        SwgCxform cxform;
        float angle;                    /* degrees, as last set */
    } xf;
    int32_t id;                         /* its name in SWG_NAMES_CLIP, -1 none */
    uint8_t started, playing, jumped, visible;
    int32_t frame, shownFrame, scriptedFrame;
    MovieController *children, *childTail;
    ButtonController *buttonTail, *buttons;
    MovieController *oldChildren;       /* last frame's, while a frame is being built */
    const SwgOp *cursor;
    const SwgMatrix *current;           /* the matrix it is placed with */
    SwgPlacement world;
    int32_t slots[SWG_SLOTS];           /* scripts, -1 none */
    ASVariable *attachment;             /* its script object */
    Movie *child;                       /* a movie loaded into it */
    uint8_t dying;
    struct SwgSeen *seen;               /* what it drew last, for the motion between ticks */
    int32_t nseen, seenCapacity;
};
extern const SwgControllerVtbl g_movieControllerVtbl;

MovieController *SwgController_AsClip(SwgController *c);
ButtonController *SwgController_AsButton(SwgController *c);

void MovieController_Init(MovieController *self, Movie *owner, MovieMemory *memory, MovieController *parent,
                          const SwgData *file, const SwgClipDef *def, int id);
void MovieController_Fini(MovieController *self);
int MovieController_IsPlaying(const MovieController *self);
int MovieController_GetLabelFrame(MovieController *self, const char *label);
int MovieController_FindFrame(MovieController *self, int label);
int MovieController_GetShownFrame(const MovieController *self);
int MovieController_GetFrameCount(const MovieController *self);
MovieController *MovieController_FindChild(MovieController *self, int id, int deep);
void MovieController_OnEvent(MovieController *self, const SwgEvent *event);
void MovieController_Update(MovieController *self, const SwgPlacement *parent);
void MovieController_UpdateChild(MovieController *self, MovieController *child);
void MovieController_SetSlot(MovieController *self, int slot, int script);
int MovieController_GetSlot(const MovieController *self, int slot);
void MovieController_RunSlot(MovieController *self, int slot);
void MovieController_GetPosition(const MovieController *self, float *x, float *y);
void MovieController_ToWorld(const MovieController *self, float *x, float *y);
void MovieController_ToLocal(const MovieController *self, float *x, float *y);
/* A screen point into the space of a shape placed in the clip. */
void MovieController_ToPlaced(MovieController *self, float *x, float *y, const SwgMatrix *shape,
                              const SwgPlace *command, const SwgPlace *cursor);
MovieController *MovieController_Clone(MovieController *self, MovieController *parent);
MovieController *MovieController_CreateNested(MovieController *self, int i);
void MovieController_Release(MovieController *self, int defer);
void MovieController_LoadMovie(MovieController *self, const char *name);
void MovieController_Draw(MovieController *self);
void MovieController_DrawSubClip(MovieController *self, MovieController *clip);
/* The actions a movie can queue (they take their arguments by address there). */
void MovieController_SetPosition(MovieController *self, float x, float y);
void MovieController_Translate(MovieController *self, float dx, float dy);
void MovieController_Rotate(MovieController *self, float degrees);
void MovieController_Scale(MovieController *self, float sx, float sy);
void MovieController_SetScale(MovieController *self, float sx, float sy);
void MovieController_SetMatrix(MovieController *self, const SwgMatrix *m);
void MovieController_SetAlpha(MovieController *self, float a);
void MovieController_SetCxform(MovieController *self, const SwgCxform *c);
void MovieController_SetVisible(MovieController *self, int v);
void MovieController_Stop(MovieController *self);
void MovieController_Play(MovieController *self);
void MovieController_GotoFrame(MovieController *self, int frame);
void MovieController_NextFrame(MovieController *self);
void MovieController_PrevFrame(MovieController *self);
void MovieController_GotoLabel(MovieController *self, int label);

/* ---- the button cursor and the script player (src/system/ItemTable.cpp and ReplayStream.cpp) ---- */
/* The cursor over the buttons of one group: the hot item is the one that shines. */
typedef struct ItemSelector {
    Movie *owner;
    SwgMemory *memory;
    const SwgSelectorDef *def;
    const SwgSelectorItem *items;
    int32_t nitems;
    int32_t index;                      /* its number in the movie */
    int32_t current;                    /* the item that is hot when the cursor comes back */
    int32_t hot;                        /* -1 none */
    MovieController *clip;              /* the clip whose frame asked for the selector, */
    int32_t clipFrame;                  /* and that frame */
    int32_t cantPressName, cantPassName, noFocusName;   /* the commands its sounds are played with */
} ItemSelector;
void ItemSelector_Init(ItemSelector *self, Movie *owner, SwgMemory *memory, const SwgData *file, int index,
                       const SwgSelectorDef *def);
/* A command of the movie: a pointer, a press, a release, a move. The event is SwgEvent. */
void ItemSelector_RunCommand(ItemSelector *self, SwgEvent *event);
void RefreshHotItem(ItemSelector *self);

/* Plays a movie's byte code: each opcode is one call of the script machine. */
typedef struct Replay {
    Movie *owner;
    MovieController *seed;              /* the clip whose script runs */
    void *provider;                     /* the button it belongs to, or NULL */
    ASContext *target;                  /* NULL: the movie has no machine */
    const uint8_t *base, *cursor;
    MovieController *handler;           /* the clip the actions act on */
} Replay;
void ReplayAttach(Replay *self, Movie *owner);
void RunReplayScript(Replay *self, int start, MovieController *seed);
void RunReplayProviderScript(Replay *self, int start, ButtonController *button);
/* Calls a function of a clip by name with one text; its answer goes into out. 0, or -1: not there. */
int PlayReplayStream(Replay *self, MovieController *seed, const char *name, const char *arg, char *out, int size);
void ReplayKeyDown(Replay *self);
void ReplayKeyUp(Replay *self);

/* ---- what a movie calls ---- */
/* Base classes: the renderer draws, the sound controller plays, the callback runs commands. */
typedef struct SwgRenderer SwgRenderer;
typedef struct SwgRendererVtbl {
    void (*destroy)(SwgRenderer *self);
    void (*attach)(SwgRenderer *self, Movie *movie);
    void (*beginDraw)(SwgRenderer *self);
    void (*enterMode1)(SwgRenderer *self);
    void (*leaveMode1)(SwgRenderer *self);
    void (*enterMode2)(SwgRenderer *self);
    void (*enterMode0)(SwgRenderer *self);
    void (*drawSprite)(SwgRenderer *self, const SwgShape *shape, const SwgPlacement *at);
    void (*drawPlainShape)(SwgRenderer *self, const SwgShape *shape, const SwgPlacement *at);
    void (*drawText)(SwgRenderer *self, const SwgTextItem *item, const SwgPlacement *at);
    void (*endDraw)(SwgRenderer *self);
} SwgRendererVtbl;
/* layout: how the movie is fitted to the window (src/swg/SwgLayout.c); NULL: it is drawn as it is laid out. */
struct SwgRenderer { const SwgRendererVtbl *vt; Movie *movie; struct SwgLayout *layout; };

typedef struct SwgSound SwgSound;
typedef struct SwgSoundVtbl {
    void (*destroy)(SwgSound *self);
    void (*attach)(SwgSound *self, Movie *movie);
    int (*play)(SwgSound *self, const char *name, int loops, float at);
    int (*stop)(SwgSound *self, const char *name);
    int (*getPan)(SwgSound *self);
    void (*setPan)(SwgSound *self, int pan);
    int (*getVolume)(SwgSound *self);
    void (*setVolume)(SwgSound *self, int volume);
} SwgSoundVtbl;
struct SwgSound { const SwgSoundVtbl *vt; Movie *movie; };

typedef struct SwgCallback SwgCallback;
typedef struct SwgCallbackVtbl {
    void (*destroy)(SwgCallback *self);
    void (*attach)(SwgCallback *self, Movie *movie);
    void (*onLoad)(SwgCallback *self);
    void (*onRestart)(SwgCallback *self);
    void (*beginUpdate)(SwgCallback *self);
    void (*endUpdate)(SwgCallback *self);
    void (*runCommand)(SwgCallback *self, int name, MovieController *clip, void *provider);
    void (*passActionData)(SwgCallback *self, const uint8_t *data, MovieController *clip, void *provider);
    void (*drawButton)(SwgCallback *self, SwgRenderer *r, ButtonController *b, const SwgPlacement *at);
    void (*drawPicture)(SwgCallback *self, SwgRenderer *r, MovieController *clip, const SwgPictureItem *item,
                        const SwgPlacement *at);
    Movie *(*loadMovie)(SwgCallback *self, const char *name);
    void (*unloadMovie)(SwgCallback *self, Movie *movie);
} SwgCallbackVtbl;
struct SwgCallback { const SwgCallbackVtbl *vt; Movie *movie; };

/* The game's object behind a movie (An::CSwgSub): it answers the scripts' "SWG" functions, draws
   the named pictures and models, and hears the movie's commands. */
typedef struct CSwgSub CSwgSub;
typedef struct CSwgSubVtbl {
    void (*destroy)(CSwgSub *self);
    int (*answerQuery)(CSwgSub *self, int id);
    int (*answerIndexedQuery)(CSwgSub *self, int id, int index);
    float (*answerFloatQuery)(CSwgSub *self, int id);
    void (*handleEvent)(CSwgSub *self, int id, int value);
    void (*handleFloatEvent)(CSwgSub *self, int id, float value);
    void (*drawModel)(CSwgSub *self, int number);
    void (*emptySlot8)(CSwgSub *self);
    int (*drawItem)(CSwgSub *self, const char *picture, float x, float y, float r, float g, float b, float a);
    void (*handleCommand)(CSwgSub *self, const char *name);
} CSwgSubVtbl;
RR_SIZE32(CSwgSubVtbl, 10 * 4);
struct CSwgSub {
    const CSwgSubVtbl *vt;
    int32_t blend;                      /* of the picture being offered to drawItem */
    int32_t depth;
};
RR_SIZE32(CSwgSub, 0xc);
extern const CSwgSubVtbl g_CSwgSubVtbl; /* the base: answers 0 and draws nothing */
void CSwgSub_Init(CSwgSub *self);

/* ---- queued actions ---- */
/* An action for a clip that is not there yet, or that shall be repeated when the clip is made. */
typedef enum SwgAction {
    SWG_DO_TRANSLATE, SWG_DO_SET_POSITION, SWG_DO_ROTATE, SWG_DO_SCALE, SWG_DO_SET_SCALE, SWG_DO_SET_MATRIX,
    SWG_DO_SET_ALPHA, SWG_DO_SET_CXFORM, SWG_DO_STOP, SWG_DO_PLAY, SWG_DO_GOTO_FRAME, SWG_DO_NEXT_FRAME,
    SWG_DO_PREV_FRAME, SWG_DO_GOTO_LABEL, SWG_DO_SET_VISIBLE
} SwgAction;
typedef struct MovieCommand {
    struct MovieCommand *next, *prev;
    int32_t id;                         /* the clip's name */
    uint8_t immediate;                  /* it also ran when it was queued; it stays queued */
    SwgAction action;
    union { float f[2]; int32_t i; SwgMatrix matrix; SwgCxform cxform; } arg;
} MovieCommand;
void MovieCommand_Execute(const MovieCommand *c, MovieController *clip);

/* ---- a movie's objects ---- */
struct SwgMemory {
    Movie *movie;
    const SwgData *file;
    ButtonController *buttons;
    int32_t nbuttons;
    ItemSelector *selectors;     /* SwgData.nselectors of them */
    MovieCommand commands;              /* the head of the queue */
    Replay *replay;
};
SwgMemory *SwgMemory_New(void);
void SwgMemory_Delete(SwgMemory *m);
void SwgMemorySetUpMovie(SwgMemory *m, Movie *owner, const SwgData *file);
MovieController *SwgMemoryNewMovieController(SwgMemory *m, MovieController *parent, const SwgData *file,
                                             const SwgClipDef *def, int id, int quiet);
void SwgMemoryDeleteMovieController(SwgMemory *m, MovieController *c);
ButtonController *SwgMemoryGetButtonController(SwgMemory *m, int i);
ItemSelector *SwgMemoryGetItemSelector(SwgMemory *m, int i);
Replay *SwgMemoryGetReplayer(SwgMemory *m);
void SwgMemorySubmitCommand(SwgMemory *m, MovieCommand *c);
void SwgMemoryClearCommands(SwgMemory *m);
void SwgMemoryRemoveCommands(SwgMemory *m, int id);
void SwgMemory_RunCommands(SwgMemory *m, MovieController *clip);

/* A clip's own: the controllers its frames place, this frame and the last, by key, and the
   scripts the current frame has queued. */
struct MovieMemory {
    SwgMemory *memory;
    int32_t count;                      /* SwgClipDef.nkeys */
    SwgController **current, **previous;
    int32_t *scripts;
    int32_t nscripts, scriptCapacity;
};
MovieMemory *MovieMemory_New(SwgMemory *memory, int count);
void MovieMemory_Delete(MovieMemory *m);
void MovieMemory_SwapControllers(MovieMemory *m);
SwgController *MovieMemory_GetController(const MovieMemory *m, int key);
SwgController *MovieMemory_GetPreviousController(const MovieMemory *m, int key);
void MovieMemory_SetController(MovieMemory *m, int key, SwgController *c);
void MovieMemory_QueueScript(MovieMemory *m, int script);
void MovieMemory_ClearQueuedScripts(MovieMemory *m);

/* ---- the movie ---- */
struct Movie {
    uint8_t stopped, paused, takesEvents;
    float elapsed;
    const SwgData *data;
    SwgMemory *memory;
    SwgRenderer *renderer;
    SwgSound *sound;
    ASContext *context;
    SwgCallback *callback;
    void *const *textures;              /* the texture of each sprite: texture files (TexFile *) in a menu,
                                           loaded textures (GfxTexture *) in a sprite group */
    MovieController *root;
    int32_t rootName;
    ItemSelector *selector;      /* the one in use */
    int32_t selectorId;
    int32_t frameLength;
    float frameClock;
    uint8_t currentFollowsHot;
    MovieController *selectorClip;
    int32_t selectorFrame;
    uint8_t modesEnabled;
    int32_t mode;
    float pointerX, pointerY;
    uint32_t bits[8];                   /* the keys that are down */
    int8_t lastKey;
};

void Movie_Init(Movie *self, SwgMemory *memory, const SwgData *file, SwgRenderer *r, SwgSound *s,
                ASContext *context, SwgCallback *cb, int frameLength, int currentFollowsHot);
void Movie_Fini(Movie *self);
void Movie_LoadFile(Movie *self, const SwgData *file);
void Movie_Restart(Movie *self);
void Movie_OnEvent(Movie *self, SwgEvent *e);
void Movie_Update(Movie *self, float dt);
void Movie_DrawWithMode(Movie *self, int mode);
void Movie_ApplyMode(Movie *self, SwgPlacement *to, const SwgPlacement *from, int fallback);
int Movie_GetMovieNameId(const Movie *self, int i);
const char *Movie_GetString(const Movie *self, int list, int i);
int Movie_FindName(const Movie *self, int list, const char *name);
MovieController *Movie_FindController(Movie *self, int id);
ButtonController *Movie_FindObject(Movie *self, int id);
ItemSelector *Movie_GetSelector(Movie *self, int id);
int Movie_GetSelectorId(const Movie *self);
void Movie_CallFunction(Movie *self, int name, MovieController *clip, void *provider);
void Movie_PassActionData(Movie *self, const uint8_t *data, MovieController *clip, void *provider);
void Movie_ClearQueuedCommands(Movie *self);
void Movie_RemoveQueuedCommands(Movie *self, int id);
void Movie_SetSelector(Movie *self, int id, MovieController *clip);
void Movie_RefreshSelector(Movie *self);
int Movie_TestBit(const Movie *self, int8_t key);
/* Calls a function of the root clip by name; its answer goes into out. 0, or -1: there is none. */
int Movie_PlayStream(Movie *self, const char *name, const char *arg, char *out, int size);
void Movie_SetMemory(Movie *self, SwgMemory *m);
void Movie_SetRenderer(Movie *self, SwgRenderer *r);
void Movie_SetSound(Movie *self, SwgSound *s);
void Movie_SetScriptContext(Movie *self, ASContext *vm);
void Movie_SetCallback(Movie *self, SwgCallback *cb);
void Movie_SetFrameLength(Movie *self, int v);
void Movie_SetCurrentFollowsHot(Movie *self, int v);

/* Each returns whether the clip was there; now: queue it as well when it was. */
int Movie_QueueTranslate(Movie *m, int id, float x, float y, int now);
int Movie_QueueSetPosition(Movie *m, int id, float x, float y, int now);
int Movie_QueueRotate(Movie *m, int id, float degrees, int now);
int Movie_QueueScale(Movie *m, int id, float x, float y, int now);
int Movie_QueueSetScale(Movie *m, int id, float x, float y, int now);
int Movie_QueueSetMatrix(Movie *m, int id, const SwgMatrix *mtx, int now);
int Movie_QueueSetAlpha(Movie *m, int id, float a, int now);
int Movie_QueueSetCxform(Movie *m, int id, const SwgCxform *c, int now);
int Movie_QueueStop(Movie *m, int id, int now);
int Movie_QueuePlay(Movie *m, int id, int now);
int Movie_QueueGotoFrame(Movie *m, int id, int frame, int now);
int Movie_QueueNextFrame(Movie *m, int id, int now);
int Movie_QueuePrevFrame(Movie *m, int id, int now);
int Movie_QueueGotoLabel(Movie *m, int id, int label, int now);
int Movie_QueueSetVisible(Movie *m, int id, int visible, int now);

#include "swg/SwgPlayer.h"
#endif

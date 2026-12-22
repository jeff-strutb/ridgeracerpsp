/* SwgFiles.h: a SWG movie's data: as the disc holds it, and as the player uses it.
 *
 * On the disc a movie is one block; tables and records name each other by byte offsets from its
 * start. SwgData_Convert (convert/conv_swg.c, declared in rr_pack.h) builds the native form: every offset becomes a
 * pointer, and each record already names the matrix and colour transform it stands for. */
#ifndef SWG_FILES_H
#define SWG_FILES_H

#include "rr/rr_types.h"

/* ---- shared by both forms ---- */
/* A 4 x 4 matrix of which the movies use the two-dimensional part. The player keeps a clip's id
   or a draw order in depth while an item is drawn. */
typedef struct SwgMatrix {
    float a, b, m2, depth;
    float c, d, m6, m7;
    float m8, m9, m10, m11;
    float tx, ty, m14, m15;
} SwgMatrix;
RR_SIZE32(SwgMatrix, 0x40);
RR_OFF32(SwgMatrix, tx, 0x30);

/* A colour transform: factors, then what is added. */
typedef struct SwgCxform {
    float rm, gm, bm, am;
    float ra, ga, ba, aa;
} SwgCxform;
RR_SIZE32(SwgCxform, 0x20);

/* A placement under composition: matrix, colours, and the blend mode it is drawn in. */
typedef struct SwgPlacement {
    SwgMatrix matrix;
    SwgCxform cxform;
    int32_t mode;
} SwgPlacement;
RR_SIZE32(SwgPlacement, 0x64);

/* What an entry of the command table is. */
enum { SWG_ITEM_SHAPES, SWG_ITEM_BUTTON, SWG_ITEM_TEXTS, SWG_ITEM_PICTURES, SWG_ITEM_SOUND, SWG_ITEM_CLIP };

/* The eight sorted name lists. */
enum { SWG_NAMES_LABEL = 0, SWG_NAMES_BUTTON = 1, SWG_NAMES_PICTURE = 2, SWG_NAMES_CLIP = 3,
       SWG_NAMES_SYMBOL = 4,        /* the clips scripts attach; a name's place is its number in nested */
       SWG_NAMES_COMMAND = 5,
       SWG_NAMES_MEMBER = 7, SWG_NAME_LISTS = 8 };

/* The opcodes of a frame's stream. */
enum {
    SWG_OP_REF_REF, SWG_OP_REF_INDEX, SWG_OP_INDEX_REF, SWG_OP_INDEX_INDEX, /* place, 4 words */
    SWG_OP_INLINE, SWG_OP_INLINE_CXFORM,    /* place what the record itself holds: 6 and 7 words */
    SWG_OP_SCRIPT,                          /* queue a script */
    SWG_OP_SET_SLOT,                        /* give a placed clip an event script */
    SWG_OP_START_SOUND, SWG_OP_STOP_SOUND,
    SWG_OP_COUNT
};

/* ---- on the disc ---- */
#define SWG_VERSION 0x77731e58u

typedef struct DiscSwgTable { uint32_t offset, count; } DiscSwgTable;
typedef struct DiscSwgList { uint32_t count, offset; } DiscSwgList;

typedef struct DiscSwgHeader {
    char tag[4];                    /* "SWG" and a zero */
    uint32_t version;
    uint32_t unk_08[8];
    uint32_t flags;                 /* 1 has scripts, 2 uses blend modes, 8 a complete file */
    uint32_t frameRate;
    uint32_t unk_30;
    DiscSwgTable matrices, cxforms, sprites, records40, selectors, commands, buttons, names, nested;
    uint32_t unk_7c;
    DiscSwgList lists[SWG_NAME_LISTS];
    uint32_t rootEntry;             /* the command that is the root clip */
} DiscSwgHeader;
RR_SIZE32(DiscSwgHeader, 0xc4);
RR_OFF32(DiscSwgHeader, matrices, 0x34);
RR_OFF32(DiscSwgHeader, lists, 0x80);

typedef struct DiscSwgCommand { uint32_t kind, offset; } DiscSwgCommand;

/* A clip definition: its keys, its label table (label id, frame) and frame table (stream, opcodes). */
typedef struct DiscSwgClip {
    uint32_t keys;                  /* how many keys its frames place controllers under */
    uint32_t labelsOffset, labelsCount;
    uint32_t framesOffset, framesCount;
} DiscSwgClip;
RR_SIZE32(DiscSwgClip, 0x14);
typedef struct DiscSwgFrame { uint32_t offset, count; } DiscSwgFrame;

/* The sprite table: a picture's size, and the blend mode it is drawn with. */
typedef struct SwgSprite {
    uint32_t unk_00;
    int16_t width, height;
    int8_t blend;
    uint8_t unk_09[3];
} SwgSprite;
RR_SIZE32(SwgSprite, 0xc);

typedef struct SwgByteColor { uint8_t r, g, b, a; } SwgByteColor;

/* ---- the native form ---- */
/* One picture of a shape list. */
typedef struct SwgShape {
    int32_t kind;                   /* 0 drawn by the renderer's sprite slot, 1 by its plain shape slot */
    const SwgMatrix *matrix;
    int32_t sprite;                 /* in SwgData.sprites, and in the movie's texture table */
} SwgShape;

/* One text: a message key and how it is set. */
/* Any other number: every line centred by itself. */
enum { SWG_ALIGN_LEFT = 0, SWG_ALIGN_RIGHT = 20, SWG_ALIGN_CENTRE = 40 };
typedef struct SwgTextItem {
    int32_t key;
    int16_t unk_04;
    uint16_t align;
    SwgByteColor color;
} SwgTextItem;

/* A picture the game draws itself, named in the movie's picture list. */
typedef struct SwgPictureItem {
    int32_t index;
    uint16_t blend;
    SwgByteColor color;
} SwgPictureItem;

/* A button: its name, and pairs of a trigger (key, with 0x1000 for a press) and a script. */
typedef struct SwgTrigger { int32_t event, script; } SwgTrigger;
typedef struct SwgButton {
    int32_t name;                   /* in the list SWG_NAMES_BUTTON; also its place in SwgData.buttons */
    int32_t ntriggers;
    float width, height;            /* the part of its own space that takes the pointer */
    const SwgMatrix *matrix;
    const SwgTrigger *triggers;
} SwgButton;

typedef struct SwgClipDef SwgClipDef;

/* An entry of the command table, by kind. */
typedef struct SwgItem {
    int32_t kind;                   /* SWG_ITEM_* */
    int32_t count;                  /* entries of a list */
    const SwgMatrix *matrix;        /* SWG_ITEM_TEXTS: one matrix for the list */
    union {
        const SwgShape *shapes;
        const SwgTextItem *texts;
        const SwgPictureItem *picture;
        const SwgButton *button;
        const SwgClipDef *clip;
        int32_t sound;              /* its name in the list SWG_NAMES_MEMBER */
    } u;
} SwgItem;

/* A record that puts an item into a clip. The matrix and colours are those its references lead to. */
typedef struct SwgPlace {
    int32_t kind;                   /* SWG_OP_REF_REF .. SWG_OP_INLINE_CXFORM */
    int32_t key;                    /* the controller's number within the clip: a clip placed under the
                                       same key in the next frame goes on */
    int32_t item;                   /* in SwgData.items */
    int32_t id;                     /* the clip's instance name, -1 none */
    int32_t mode;                   /* the blend mode it asks for */
    const SwgMatrix *matrix;
    const SwgCxform *cxform;
} SwgPlace;

/* One opcode of a frame. */
typedef struct SwgOp {
    int32_t op;
    const SwgPlace *command;        /* 0..5: what is placed */
    const SwgPlace *cursor;         /* 0..3: the record that moves it; NULL when command is its own */
    int32_t arg[3];                 /* script; key, slot, script; item */
} SwgOp;

typedef struct SwgFrame { const SwgOp *ops; int32_t nops; } SwgFrame;
typedef struct SwgLabel { int32_t label, frame; } SwgLabel;

struct SwgClipDef {
    const SwgFrame *frames;
    const SwgLabel *labels;         /* sorted by label */
    int32_t nframes, nlabels;
    int32_t nkeys;                  /* SwgPlace.key is below this */
};

typedef struct SwgNameList { const char *const *names; int32_t count; } SwgNameList;
/* An entry of an item selector: a button's number and, for each direction, where it leads. */
typedef struct SwgLink { int32_t next, sound; } SwgLink;
typedef struct SwgSelectorItem { int32_t id; SwgLink link[4]; } SwgSelectorItem;
RR_SIZE32(SwgSelectorItem, 0x24);
typedef struct SwgSelectorDef {
    const SwgSelectorItem *items;
    int32_t count;
    int32_t start;                  /* the item that is hot at first */
} SwgSelectorDef;

/* A whole movie. */
typedef struct SwgData {
    uint32_t flags;                 /* SWG_HAS_SCRIPTS ... */
    int32_t frameRate;
    int32_t rootItem;
    const SwgMatrix *matrices;
    const SwgCxform *cxforms;
    const SwgSprite *sprites;
    const SwgItem *items;
    const SwgSelectorDef *selectors;
    const int32_t *buttons;         /* the items that are the movie's buttons */
    const int32_t *memberNames;     /* a clip name's number in SWG_NAMES_CLIP to one in SWG_NAMES_MEMBER */
    const int32_t *nested;          /* the clip items scripts can attach, by number */
    int32_t nmatrices, ncxforms, nsprites, nitems, nselectors, nbuttons, nmemberNames, nnested;
    SwgNameList lists[SWG_NAME_LISTS];
    const uint8_t *code;            /* the scripts' byte code; a position in it is a script's address */
    uint32_t codeSize;
} SwgData;

enum { SWG_HAS_SCRIPTS = 1, SWG_USES_MODES = 2, SWG_COMPLETE = 8 };

/* Whether a movie is there and complete. */
int SwgDataIsValid(const SwgData *d);
/* The position of a name in one of the sorted lists, or -1. */
int SwgFindName(const SwgData *d, int list, const char *name);
/* The frame of a label, or -1. */
int SwgClipDef_FindFrame(const SwgClipDef *d, int label);

#endif

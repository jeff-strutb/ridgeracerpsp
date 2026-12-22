/* DiscFiles.h: the files of RRP.DAT that the system code reads, as they are on the disc. The course's
 * files, the course models and the pack files among them, are in race/CourseFiles.h.
 *
 *   file                  package          on the disc        native record            reader
 *   Tex,                  cars, courses,   DiscTexFile        TexFile                  LoadTexturesIntoArea,
 *   meter_*, pictures     menus                               (TextureManager.h)       EnterTextureFile
 *   SwgTex, TextTex       menus            "PACK" of          TexPack                  the menus' movies
 *                                          DiscTexFile
 *   TexVram, TexMem       Course*_Free     a pack file of     one TexFile of all       MapManager_AllocateFree
 *                                          DiscTexFile
 *   Clut*                 cars             DiscPaletteFile    PalFile                  SetupPalettes
 *                                                             (race/CarPalette.h)
 *   Mdl                   cars             DiscModel          CModelHeader (Model.h)   SetupModel
 *   Model                 Course*          DiscCourseModel    CourseModel              RelocatePackage
 *   the tables            DB               DiscDataBase       (same bytes)             CDataBase_Set
 *   Text                  MsgList*         DiscMessageFile    (same bytes)             AttachMessageFile
 *   Hardsub               MovieHardSub     text               (same bytes)             CMovieHardSub_Load
 *
 * All numbers are little-endian. A name ending in Cmd is the offset of a list of 32-bit graphics
 * commands: the command in the top byte, its argument below. */
#ifndef SYSTEM_DISCFILES_H
#define SYSTEM_DISCFILES_H

#include "rr/rr_types.h"

#define DISC_CHECK(T, n) _Static_assert(sizeof(T) == (n), #T " size")

/* ---- textures ---- */
typedef struct DiscTexFile {
    char tag[4];                /* ".RTS" */
    uint16_t version;           /* 1 */
    uint16_t count;
    uint32_t unk_8, unk_c;      /* 0 */
    /* DiscTexture tex[count] */
} DiscTexFile;
DISC_CHECK(DiscTexFile, 16);

/* Pixels are in blocks of 16 bytes by 8 rows ("swizzled"), the blocks from left to right, then down;
   a level is ((width + n - 1) / n) * ((height + 7) / 8) blocks, with n texels to 16 bytes, and the
   levels follow one another, each half as wide and high (rounded down). The width and height need
   not be powers of two: the texture coordinates count in the next power of two up. */
typedef struct DiscTexture {
    uint32_t id;
    uint16_t ncolors;           /* of the palette, over all levels: 16 a level for format 4, 256 for 5 */
    uint8_t paletteFormat;      /* 0 5650, 1 5551, 2 4444, 3 8888 (red in the low bits); always 3 so far */
    uint8_t levels;             /* besides the first: 0 .. 4 */
    uint16_t width, height;
    uint8_t levelPalettes;      /* 1: each level has a palette of its own, one after another */
    uint8_t format;             /* 0 5650, 1 5551, 2 4444 (n = 8), 3 8888 (n = 4), 4 four bits a
                                   texel, low half first (n = 32), 5 eight bits (n = 16) */
    uint16_t flags;             /* 0; bit 0 marks a header the loader has set up */
    uint32_t palette;           /* from this header; 0 none */
    uint32_t palette2;          /* 0: the loader fills it */
    uint32_t image;             /* from this header; 0 none */
    uint32_t unk_1c;            /* 0 */
} DiscTexture;
DISC_CHECK(DiscTexture, 32);

/* SwgTex and TextTex: "PACK", a uint32_t count, then from 8 (an odd count) or 16 (an even one) an offset
   from the start of the file and a slot of the movie's texture table for each DiscTexFile. */

/* ---- a car's paint ---- */
typedef struct DiscPaletteFile {
    char tag[4];                /* ".RCS" */
    uint8_t version;            /* 1 */
    uint8_t done;               /* 0 */
    uint16_t count;
    /* uint32_t entry[count]: DiscPalette, from the start of the file */
} DiscPaletteFile;
DISC_CHECK(DiscPaletteFile, 8);
typedef struct DiscPalette {
    uint32_t texture;           /* the number of the body texture it is for */
    uint32_t n;
    uint32_t format;            /* 0 5650, 1 5551, 2 4444, 3 8888 */
    uint32_t unk_c;
    /* n base colours, then n mask colours: 2 bytes each, 4 for format 3 */
} DiscPalette;
DISC_CHECK(DiscPalette, 16);

/* ---- a car's model ---- */
typedef struct DiscModel {
    char tag[4];                /* ".RCO" */
    uint8_t version;            /* 3 */
    uint8_t done;               /* 0 */
    int16_t angle;
    uint32_t part[8];           /* DiscModelPart, from the start of the file; 0 none */
    uint32_t lamps;             /* a LampSet (Model.h), from the start of the file; 0 none */
    float wheelbase;
    float frontTrack, frontRadius, unk_38;
    float rearTrack, rearRadius, unk_44;
    float axle[3], knuckle[3];
    float unk_60[8];
    float light[3];
    float flareWidth;
    uint8_t flareColour[3];
    uint8_t npipes;
    uint8_t colour[3][4];
    uint32_t colour2[3];
    uint8_t envAlpha[3];
    int8_t flags;
} DiscModel;
DISC_CHECK(DiscModel, 176);

/* A part: uint32_t count, then its entries. */
typedef struct DiscModelEntry {
    uint16_t bone;
    uint16_t kind;
    uint32_t mesh;              /* DiscModelMesh, from the start of the part */
    uint8_t flags;
    uint8_t alpha;
    int16_t unk_a;
} DiscModelEntry;
DISC_CHECK(DiscModelEntry, 12);
/* The state commands seen in a mesh's list: 0x1d cull on or off; 0xdf blend: the operation in bits 8
   to 11 (0 add), the destination factor in 4 to 7, the source factor in 0 to 3; 0x17 lighting; 0xe7
   1 no depth writes; 0x55, 0x56, 0x57 the material's ambient, diffuse and specular colour; 0x47 the
   viewport's depth centre, the top 24 bits of a float; 0x0b the end. */
typedef struct DiscModelMesh {
    uint32_t stateCmd;          /* from this mesh */
    uint32_t count;
    /* uint32_t prim[count]: DiscModelPrim, from this mesh */
} DiscModelMesh;
DISC_CHECK(DiscModelMesh, 8);
/* The commands follow the record: 0xc6 the filters (minifying in bits 0 to 7, magnifying in 8 to
   15), 0xc7 clamping (u in bits 0 to 7, v in 8 to 15), 0x12 the vertex type, then for each strip 0x01
   with the offset of its vertices from this primitive's start and 0x04 with 4 << 16 and the number of
   vertices; 0x0b the end.
   Vertex types seen: 0x100 position, 0x102 uv 16-bit, position, 0x142 uv 16-bit, normal 16-bit,
   position, 0x143 the same with float uv. (GE bits: uv 0 to 1, colour 2 to 4, normal 5 to 6, position
   7 to 8; 1 a byte, 2 two bytes, 3 a float; a vertex is aligned to its largest part. 8- and 16-bit
   positions and normals are fractions of 128 and 32768, as are the coordinates.) */
typedef struct DiscModelPrim {
    uint32_t texture[3];        /* texture numbers, one per colour set; 0 none */
    uint32_t unk_c;             /* 0 */
    /* uint32_t cmd[] */
} DiscModelPrim;
DISC_CHECK(DiscModelPrim, 16);

/* ---- database tables ---- */
/* The offsets are from the start of the file. Column c's cells start at offset[c] and are 4, 1, 2, 4,
   4, 4 or 4 bytes for the types 0 to 6; a cell of type 5 or 6 is the offset of a string. */
typedef struct DiscDataBase {
    uint32_t cols, rows;
    uint32_t type;              /* int32_t per column */
    uint32_t offset;            /* int32_t per column */
    uint32_t colName;           /* uint32_t offset of a string per column */
    uint32_t rowName;           /* the same per row */
    uint32_t fifthList, sixthList;
} DiscDataBase;
DISC_CHECK(DiscDataBase, 32);

/* ---- messages ---- */
typedef struct DiscMsgFont {
    int32_t unk_0;
    uint32_t glyphs;            /* DiscMsgGlyph[], from the start of the file, as the two below */
    uint32_t map16;             /* DiscMsgMap[]: 16-bit character codes */
    uint32_t map8;              /* DiscMsgMap[]: Shift-JIS */
    int32_t map16Num, map8Num;
    int32_t unk_18, unk_1c;
} DiscMsgFont;
DISC_CHECK(DiscMsgFont, 32);
typedef struct DiscMsgGlyph {
    int32_t x0, y0, x1, y1;     /* its rectangle in the font's texture */
} DiscMsgGlyph;
DISC_CHECK(DiscMsgGlyph, 16);
typedef struct DiscMsgMap {
    uint16_t code;
    uint16_t glyph;
} DiscMsgMap;
DISC_CHECK(DiscMsgMap, 4);
typedef struct DiscMsgId {
    int32_t id;
    int32_t off;                /* of its text, in int16_t from the end of the id table */
} DiscMsgId;
DISC_CHECK(DiscMsgId, 8);
typedef struct DiscMessageFile {
    int32_t nfont;
    int32_t nmsg;
    uint32_t ids;               /* DiscMsgId[nmsg], from the start of the file; the texts follow them:
                                   int16_t codes, the font first, ending with 0 */
    int32_t unk_c;
    DiscMsgFont font[];
} DiscMessageFile;
DISC_CHECK(DiscMessageFile, 16);

#endif

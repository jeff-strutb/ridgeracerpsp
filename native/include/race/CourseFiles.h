/* CourseFiles.h: the course's files as they are on the disc.
 *
 * Package "Course<name>" of RRP.DAT (course names are the records of the course database, such as
 * City_N) holds a course's files; package "Course<name>_Free" holds its textures (TexVram, a pack
 * file of textures). LoadCourse and LoadFreeTextures (race/CourseData.h) read them. Only the disc
 * converter uses the structs here: the game sees the native records, which the converter builds.
 *
 *   file         on the disc                    native record                    reader
 *   RoadArea     DiscRoadPoint[]                RoadPoint[]      (same bytes)    CourseAreas_Setup
 *   Danmen       DiscDanmen[]                   Danmen[]         (same bytes)    CourseAreas_Setup
 *   RunOffArea   DiscRunOffPoint[]              RunOffPoint[]    (same bytes)    CourseAreas_Setup
 *   RoadPoly     lists, see DiscPolySetBox      PolySetFile                      PolySetLoad
 *   RunOffPoly   as RoadPoly                    PolySetFile                      PolySetLoad
 *   WallHit      DiscPolyTree, wall records     PolyTreeFile                     PolyTreeLoad
 *   ShadePoly    DiscPolyTree, DiscLightPoly    PolyTreeFile                     LoadLightPolygons
 *   LightPoint   as ShadePoly; 4 zero bytes     PolyTreeFile, or NULL            LoadLightPolygons
 *                when the course has none
 *   MapClip      DiscCourseMap                  CourseEventsFile                 CourseEvents_Setup
 *   Event        DiscEventFile, DiscEvent       EventFile                        LoadEventBlock
 *   Motion       DiscExcelFile of animations    (same bytes)                     CExcelData_Set
 *   MapEnvC, D   database tables                (same bytes)                     CMapEnv_Load
 *   Model        a pack file of DiscCourseModel CourseModelPack                  MapManager_Allocate
 *   TexMem       a pack file of textures        (textures; empty on every course)
 *   Replay       DiscReplay                     ReplayFile                       CCamCtrl, CCamTV,
 *                                                                                CCamBurial, CCamScenery
 *   ComCarLine   DiscComCarLine[]               (same bytes)                     CRidgeComcar
 *   Course2D     a menu movie                                                    CRace2DNormal
 *
 * Packages "CourseCarGet_<n>_<maker>" (the scenes where a car is won) have no polygons, but add
 * CarMotion and CameraMotion: animations (DiscAnimHeader). RoadArea and Danmen are empty there.
 *
 * Every offset is a byte count from the start of the file unless the comment says otherwise. All
 * numbers are little-endian; lengths are in the game's units (1000 to a metre).
 */
#ifndef RACE_COURSEFILES_H
#define RACE_COURSEFILES_H

#include "rr/rr_types.h"

#define DISC_CHECK(T, n) _Static_assert(sizeof(T) == (n), #T " size")

/* ---- pack files (Model, TexMem, TexVram): system/PackFile.cpp ---- */
typedef struct DiscPackEntry {
    uint32_t offset, size;
} DiscPackEntry;
typedef struct DiscPackHeader {
    int32_t count;
    int32_t word4;              /* 16 */
    uint32_t names;             /* the entries' names, zero-terminated, one after another; 0 */
    int32_t unk_c;              /* -1 */
    /* DiscPackEntry entry[count] */
} DiscPackHeader;
DISC_CHECK(DiscPackHeader, 16);

/* ---- the road: RoadArea, Danmen, RunOffArea. The first point is repeated at the end. ---- */
typedef struct DiscRoadPoint {
    float x, z;
    float y;
    int16_t angle;              /* the road's heading, 65536 to a turn */
    int16_t widthPos;           /* the road's half widths to either side */
    int16_t widthNeg;
    uint16_t section;           /* its cross section in Danmen */
    uint8_t unk_14[2];
    int8_t hiKind, loKind;
} DiscRoadPoint;
DISC_CHECK(DiscRoadPoint, 24);

typedef struct DiscDanmen {     /* "danmen": a cross section */
    int16_t h[64];              /* heights across the road */
} DiscDanmen;
DISC_CHECK(DiscDanmen, 128);

typedef struct DiscRunOffPoint {
    uint32_t v[10];             /* the words of RunOffPoint (race/CourseAreas.h) */
} DiscRunOffPoint;
DISC_CHECK(DiscRunOffPoint, 40);

/* ---- polygon sets: RoadPoly, RunOffPoly. A run of lists, each its int32 count and its entries:
        int32 n;      int32 listA[n]; int32 listB[n];       (one count for both)
        int32 nverts; float vertex[nverts][3];
        int32 ntris;  DiscPolySetTri tri[ntris];
        DiscPolySetBox box;                                 (no count)
        int32 nblocks; uint16 id[nblocks][16];
        int32 nrecs;  DiscPolySetCell rec[nrecs];           (6 bytes each)
   The file has no padding, so nothing is aligned after a list of an odd size. ---- */
typedef struct DiscPolySetTri {
    uint16_t i0, i1, i2;
    uint16_t i3;                /* 0xffff, or the fourth corner of a quad */
    float minx, minz, maxx, maxz;
} DiscPolySetTri;
DISC_CHECK(DiscPolySetTri, 24);
typedef struct DiscPolySetBox {
    float lo[3], size[3];
} DiscPolySetBox;
DISC_CHECK(DiscPolySetBox, 24);
typedef struct DiscPolySetCell {
    int8_t nsub;                /* sub-cells (0: a leaf) */
    int8_t ntris;               /* triangles of a leaf */
    uint16_t block;
    uint16_t base;              /* added to the block's ids */
} DiscPolySetCell;
DISC_CHECK(DiscPolySetCell, 6);

/* ---- polygon trees: ShadePoly, LightPoint, WallHit.
        DiscPolyTree header; DiscPolyTreeNode node[nodes]; int16 block[blocks][16];
        then the polygon records, idScale bytes each.
   All of the game's files have magic 512. (Another magic would mean nodes with a level byte, a block
   byte and a child halfword; the loader knows that form too, and no file has it.) ---- */
typedef struct DiscPolyTree {
    int32_t magic;              /* 512; 0: no tree (the file is only this word) */
    float x, z, w, h;           /* the rectangle covered */
    int16_t nodes, blocks;
    int8_t unk_18, unk_19;
    int8_t idScale;             /* bytes in a polygon record */
    int8_t roots;               /* root nodes, 0 for one */
} DiscPolyTree;
DISC_CHECK(DiscPolyTree, 28);
typedef struct DiscPolyTreeNode {
    uint16_t v;                 /* block: low 10 bits; level: top 6 bits, signed */
    uint16_t child;
} DiscPolyTreeNode;
DISC_CHECK(DiscPolyTreeNode, 4);

/* A polygon of ShadePoly and LightPoint: a parallelogram seen from above, a colour per corner. */
typedef struct DiscLightPoly {
    uint32_t flags;
    float x, y, z;
    float e1x, e1z, e2x, e2z;   /* its two edges */
    uint8_t col[3][4];
} DiscLightPoly;
DISC_CHECK(DiscLightPoly, 44);

/* ---- the course map: MapClip ---- */
typedef struct DiscCourseMap {
    uint32_t objects;           /* DiscCourseObject[nObjects]; the same order as Model's entries */
    int32_t nObjects;
    uint32_t entries;           /* DiscCourseEntry[nEntries] */
    int32_t nEntries;
    uint32_t sections;          /* DiscCourseSection[nSections] */
    int32_t nSections;
    uint32_t firstRefs;         /* DiscCourseRef[]: the objects drawn first, before the course */
    int32_t nFirstRefs;
    uint32_t boxedRefs;         /* DiscCourseRef[]: the same, but with the pieces out of view left out */
    int32_t nBoxedRefs;
    uint32_t order;             /* DiscCourseRef[nOrder]: the order the course is drawn in */
    int32_t unk_2c;
    int32_t nOrder;             /* fewer than there are objects */
    uint32_t names;             /* the objects' names, zero-terminated, one after another */
    uint32_t groups;            /* DiscCourseGroup[nGroups] */
    int32_t nGroups;
    uint32_t innerRefs;         /* DiscCourseRef[]: drawn once the objects of type 1 are done */
    int32_t nInnerRefs;
    float cellW, cellD;         /* a grid cell's size */
    int32_t unk_50, unk_54;
    int32_t originX, originZ;   /* the grid's first cell */
    uint8_t unk_60[16];
} DiscCourseMap;
DISC_CHECK(DiscCourseMap, 112);
typedef struct DiscCourseObject {
    uint32_t name;              /* 0; set when loaded */
    uint32_t flags;             /* COURSE_OBJ_*, race/CourseEvents.h */
    int32_t fogOff;
    int32_t type;
    uint32_t data;              /* 0; its model when loaded */
    int32_t nBoxes;
    uint32_t boxes;             /* float[nBoxes][4]: spheres, one per piece of the model */
    uint8_t unk_1c[16];
    float dist;                 /* how far it is seen */
    uint8_t unk_30[8];
    int32_t loaded;
    float radius;
} DiscCourseObject;
DISC_CHECK(DiscCourseObject, 64);
typedef struct DiscCourseEntry {
    int32_t unk_0, unk_4;
    int32_t x, z;
} DiscCourseEntry;
DISC_CHECK(DiscCourseEntry, 16);
typedef struct DiscCourseSection {
    int32_t start;              /* the course point it starts at */
    int32_t first, count;       /* its entries */
    int32_t unk_c;
} DiscCourseSection;
DISC_CHECK(DiscCourseSection, 16);
typedef struct DiscCourseRef {
    int32_t obj;
    int32_t unk_4;
} DiscCourseRef;
DISC_CHECK(DiscCourseRef, 8);
typedef struct DiscCourseGroup {
    uint32_t first, inner, boxed;   /* int32 lists of indices into the refs of that name, ended by -1 */
    uint32_t runs;              /* uint32[nEntries]: for each entry, the offset of the pieces to draw:
                                   for each object in draw order, byte pairs (pieces to skip, pieces
                                   to draw) ended by 255 */
    uint32_t zero[4];           /* the loader's pointers */
} DiscCourseGroup;  /* four of them: what is drawn for each way of looking at the course */
DISC_CHECK(DiscCourseGroup, 32);

/* ---- Event: what moves, lights up or is thrown along the course ---- */
typedef struct DiscEventFile {
    char magic[4];              /* "EVE" */
    int32_t count;
    uint32_t unk_8[2];          /* 0xcdcdcdcd */
    /* uint32 event[count]: offsets of DiscEvent */
} DiscEventFile;
DISC_CHECK(DiscEventFile, 16);
typedef struct DiscEvent {
    int16_t type;               /* the handler, 0..35 (race/EventJob.h) */
    uint16_t scene;
    uint32_t flags;             /* which parameters follow: g_eventParams, race/EventData.h */
    int32_t rzpBegin, rzpEnd;   /* the road points it is active between */
    float pos[3];
    int32_t obj;                /* the course object it moves, or -1 */
    /* the parameters in the order of g_eventParams, four bytes a number */
} DiscEvent;
DISC_CHECK(DiscEvent, 32);

/* ---- Motion: animations by column. Animations themselves have no pointers (DiscAnimHeader). ---- */
typedef struct DiscExcelFile {
    int32_t count;
    uint32_t data;              /* the columns' data */
    int32_t names;              /* a type letter and a name per column; -1: none */
    int32_t unk_c;
    /* uint32 column[count]: offsets from data */
} DiscExcelFile;
DISC_CHECK(DiscExcelFile, 16);

/* An animation: this header, then four words (AnimData.head: the offsets of the records, of the node
   stream and of the frame data, and the size of a still frame) and more. race/AnimData.h has the
   parts; the game reads the disc's bytes in place. */
typedef struct DiscAnimHeader {
    uint16_t flags, count;
    uint16_t frames, frameSize;
    float unread8;
    uint32_t mode;
} DiscAnimHeader;
DISC_CHECK(DiscAnimHeader, 16);

/* ---- Replay: the replay's cameras ---- */
typedef struct DiscReplay {
    int32_t length0;            /* the opening's length, in frames */
    uint32_t opening;           /* DiscReplayEvent list */
    int32_t raceEnd;
    uint32_t events2;           /* a second DiscReplayEvent list, or 0 */
    int32_t length;
    uint32_t spots;             /* DiscBurialPoint[] */
    uint32_t zones;             /* DiscSceneryPoint[] */
    struct {
        uint32_t events;        /* DiscReplayEvent list */
        uint32_t track;         /* DiscReplayTrackRef list; its shots are at offsets from the file */
    } lap[7];                   /* 0: before the race, 1..6: the laps */
} DiscReplay;
DISC_CHECK(DiscReplay, 84);
typedef struct DiscReplayEvent {
    float time;                 /* negative: the last one */
    int32_t mode;               /* the camera, */
    int32_t sub;                /* and which of its points */
} DiscReplayEvent;
DISC_CHECK(DiscReplayEvent, 12);
typedef struct DiscReplayTrackRef {
    float time;                 /* until when the shot is shown; negative: the last one */
    uint32_t shot;              /* DiscTVShot */
} DiscReplayTrackRef;
DISC_CHECK(DiscReplayTrackRef, 8);
/* These three hold numbers only: TVShot (race/CamTV.h), BurialPoint (race/CamBurial.h) and
   SceneryPoint (race/CamScenery.h) are the same bytes. */
enum { DISC_TV_SHOT_SIZE = 312, DISC_BURIAL_POINT_SIZE = 60, DISC_SCENERY_POINT_SIZE = 152 };

/* ---- ComCarLine: the line the computer's cars follow, one entry per road point and line ---- */
typedef struct DiscComCarLine {
    float pos;                  /* across the road */
    uint32_t angle;             /* 65536 to a turn, in the low half */
} DiscComCarLine;
DISC_CHECK(DiscComCarLine, 8);

/* ---- Model: one DiscCourseModel per object of MapClip. Inside a model an offset counts from the
        start of the record that holds it. ---- */
typedef struct DiscCourseModel {
    char magic[4];              /* ".RMO" */
    int16_t unk_4;              /* 6 */
    uint16_t npieces;
    /* uint32 piece[npieces]: DiscCoursePiece, one per sphere of the object */
} DiscCourseModel;
DISC_CHECK(DiscCourseModel, 8);
typedef struct DiscCoursePiece {
    uint32_t ngroups;
    /* uint32 group[ngroups]: DiscCourseGroupMesh */
} DiscCoursePiece;
/* A material group. Its state list is GE command words (parameter in the low 24 bits, a float's top
   24 bits for the ones marked f) ended by 0x0b; the only ones in the game's files are
     0x17 lighting on, 0x18/19/1a lights 0..2 on, 0x1c clipping on, 0x1d backface culling on,
     0x21 blending on, 0xdf blend factors, 0xe7 depth writes off, 0x47 f depth centre,
     0x53 material colours taken from the vertices, 0x5c ambient light,
     0x57 material specular colour, 0x5b f specular power. */
typedef struct DiscCourseGroupMesh {
    uint32_t state;
    uint32_t anim;              /* DiscCourseTexAnim, or 0 */
    int32_t group;              /* the texture group it is drawn in, in order */
    uint32_t nmeshes;
    /* uint32 mesh[nmeshes]: DiscCourseMesh */
} DiscCourseGroupMesh;
DISC_CHECK(DiscCourseGroupMesh, 16);
typedef struct DiscCourseTexAnim {
    uint32_t type;              /* CourseTexAnimKind, race/CourseModel.h */
    float u, v;                 /* type 1: per second here, per frame once loaded */
    float periodU, periodV;
} DiscCourseTexAnim;
DISC_CHECK(DiscCourseTexAnim, 20);
/* A mesh: this record, nstrips spheres (float[4] each), then its command list at 96 + 16 * nstrips:
     0xc6 texture filter, 0xc7 texture wrap, 0xdb alpha test, 0x12 vertex type,
     then per strip  0x01 vertex address (upper byte in bits 16..23), a word with the low 24 bits
     (offset from this record), 0x04 draw (primitive 4 in bits 16..18, count in the low 16 bits),
     and 0x0b at the end.
   Vertex types in use: 0x19f (float u v, colour, float x y z), 0x1fc, 0x11e, 0x1df, 0x1dc, 0x15e. */
typedef struct DiscCourseMesh {
    uint32_t texture;           /* the texture's number, or 0 */
    float lodBias;
    uint32_t unk_8;             /* 0 */
    uint16_t nstrips;
    uint16_t flags;             /* 1: drawn again without depth writes for its soft edges */
    float sphere[4];
    float box[4][4];            /* three axes, then the centre */
    /* float stripSphere[nstrips][4] */
} DiscCourseMesh;
DISC_CHECK(DiscCourseMesh, 96);

#endif

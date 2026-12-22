/* AnimData.h: animations: a header, a list of records (what moves), a stream of nodes that says how the
 * records make up the parts' matrices, and the records' data for each frame. The files (the columns of
 * a course's Motion file, CameraMotion and CarMotion) hold no pointers and are read in place.
 *
 * SetupParamBlock and the GetRecordData functions are in race/EventData.h; the functions that build
 * matrices and pose keys in race/RecordTable.h.
 */
#ifndef RACE_ANIMDATA_H
#define RACE_ANIMDATA_H

#include "rr/rr_types.h"

enum {                          /* AnimHdr.flags */
    ANIM_SWITCHED = 2,          /* records may be off (ANIM_REC_OFF) */
    ANIM_KEYED = 4,             /* frame 0 in full, then a block of frameSize bytes per frame */
    ANIM_TABLE = 8              /* found through the frame table */
};
enum { ANIM_REC_OFF = 2, ANIM_REC_STILL = 4 };  /* AnimRec.flags */

typedef struct AnimHdr {
    uint16_t flags;
    uint16_t count;             /* records */
    uint16_t frames;
    uint16_t frameSize;
    float unread8;
    uint32_t mode;              /* the top four bits: how many frames share one block of data */
} AnimHdr;
RR_SIZE32(AnimHdr, 0x10);

/* What follows the header: where the rest is, from the header's start. */
typedef struct AnimHead {
    int32_t recs;
    int32_t nodes;
    int32_t data;
    int32_t stillSize;          /* bytes of a still frame */
    int32_t unk_10[2];
    int32_t segments;           /* the segment table */
} AnimHead;
RR_OFF32(AnimHead, segments, 0x18);

typedef struct AnimRec {
    int16_t unk_0;
    int16_t parent;             /* -1: a node with a pose key of its own */
    uint8_t kind;               /* scale, turn or move, and which axes: g_recordKindFrameSize */
    uint8_t unk_5;
    uint8_t key;                /* its place in the pose keys */
    uint8_t flags;
    int32_t start;              /* where its data is in a keyed frame, */
    int32_t still;              /* and in a still one */
} AnimRec;
RR_SIZE32(AnimRec, 0x10);

/* The frame table (ANIM_TABLE), which lies at the start of the data. */
typedef struct AnimTab {
    uint8_t unk_0[12];
    int32_t stride;             /* words per record */
    uint32_t n;                 /* frames per word */
    uint8_t unk_14[44];
    uint32_t w[1];              /* low 24 bits: an offset from the table; high bits set: the n frames
                                   follow one another there */
} AnimTab;
RR_OFF32(AnimTab, w, 0x40);

/* An animation being played. */
typedef struct AnimData {
    AnimHdr *hdr;
    AnimHead *head;
    AnimRec *recs;
    uint8_t *nodes;             /* little-endian halfwords: a record, -1 back to the root, -2 the end */
    AnimTab *tab;               /* the data; the frame table when the header says so */
    int32_t unk_14;
    int32_t frame;
    float time;                 /* the frame shown, with its fraction */
    int32_t unk_20;
} AnimData;
RR_SIZE32(AnimData, 0x24);
RR_OFF32(AnimData, frame, 0x18);

#endif

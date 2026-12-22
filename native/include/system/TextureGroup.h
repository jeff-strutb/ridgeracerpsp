/* TextureGroup.h: the frame's draws of a course model sorted by texture, so that all draws of one
 * texture go out together. The model itself is in race/CourseModel.h. */
#ifndef SYSTEM_TEXTUREGROUP_H
#define SYSTEM_TEXTUREGROUP_H

#include "race/CourseModel.h"
#include "rr/rr_types.h"

/* One queued draw. */
typedef struct DrawRec {
    CourseMesh *obj;
    int8_t reflect;             /* its texture coordinates are worked out for the camera (water) */
    int8_t mode;                /* always 0 now: how the original cut it at the sides of the view */
    struct DrawRec *next;
} DrawRec;
RR_SIZE32(DrawRec, 0xc);

/* One texture and the draws queued for it. */
struct TexBucket {
    CInfo *key;                 /* CourseMesh.texture; NULL: no texture */
    DrawRec *head, *tail;
};
RR_SIZE32(TexBucket, 0xc);

typedef struct TexGroup {
    CourseMeshGroup *owner;             /* the first mesh group with this number: its state is the group's */
    int32_t n;                          /* textures in use */
    TexBucket *b;
    int32_t pri;
    int32_t cap;
    int32_t uses;
} TexGroup;
RR_SIZE32(TexGroup, 0x18);

struct CTexGroupTable {
    TexGroup *groups;
    int32_t n;
    int32_t cap;
};
RR_SIZE32(CTexGroupTable, 0xc);

/* The queue has no limit: with everything on the course in view a wide window can queue every mesh of a
   model. The records come from blocks that are kept and grow as needed. CTexGroupTable_Reset empties a
   table's buckets and takes ALL records back, so a table is reset, filled and drawn before the next one. */

void CTexGroupTable_Init(CTexGroupTable *self, int n);
void CTexGroupTable_Fini(CTexGroupTable *self);
TexBucket *CTexGroupTable_Get(CTexGroupTable *self, TexGroup *g, CInfo *key);
void CTexGroupTable_Reset(CTexGroupTable *self);
/* Queues a draw at the end of its texture's bucket. */
void CTexGroupTable_Add(CTexGroupTable *self, CourseMesh *d, int mode, int reflect);
void CTexGroupTable_Dump(CTexGroupTable *self);
TexGroup *CTexGroupTable_Open(CTexGroupTable *self, CourseMeshGroup *owner, int idx, int count);

/* Makes a model's table and gives every mesh its bucket; frees it. The texture groups are numbers from 0 on;
   one that no mesh group has keeps a NULL owner and no buckets. */
void BuildTexGroups(CourseModel *m);
void FreeTexGroups(CourseModel *m);

/* Setting a loaded model up: finds each mesh's texture, again at every load, since the models stay in memory
   and the textures do not. The converter has already made the scroll speeds per frame. */
void *TexFileData(void *p);
void RelocTexFile(CoursePiece *f);
void RelocTexEntry(CourseMeshGroup *e);
void ScaleTexAnim(CourseTexAnim *a);            /* nothing left to do */
void RelocTexRecord(CourseMesh *r);
void TexInit0(void);                            /* these three are empty */
void TexInit1(void);
void TexInit2(void);
void TexSetup(void);

#endif

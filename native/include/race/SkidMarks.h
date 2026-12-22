/* SkidMarks.h: the marks tyres leave on the road. Each car has four tracks; a track keeps the last two
 * points its tyre passed and, while the tyre slides, a strip of quads behind it out of a shared pool.
 *
 * The object is called CSkidMarks here (a part of CRaceEffects): SkidMarks is a function of
 * race/CarWheelEffects.h.
 */
#ifndef RACE_SKIDMARKS_H
#define RACE_SKIDMARKS_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CView CView;             /* system/CameraView.h */
typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */

/* A strip in the pool. A full strip is closed; a closed one fades with distance and is taken back once
   the pool runs low. */
typedef struct SkidRec {
    uint16_t count;             /* vertices */
    uint16_t state;
    float start, end;           /* the course marks of its two ends */
    GfxVtx *verts;
} SkidRec;
RR_SIZE32(SkidRec, 0x10);

typedef struct SkidPool {
    SkidRec *recs;
    uint32_t stride;            /* vertices per strip */
    int32_t count;
    int32_t used;
    uint32_t next;              /* where the search for a free strip goes on */
} SkidPool;
RR_SIZE32(SkidPool, 0x14);

typedef struct SkidPoint {
    Vec4 p;                     /* where the tyre was */
    Vec4 d;                     /* half the width across it */
    Vec4 unread20;
    float mark;                 /* the course mark there */
    uint8_t alpha;
    uint8_t unk_35[11];
} SkidPoint;
RR_SIZE32(SkidPoint, 0x40);

typedef struct SkidTrack {
    SkidPoint pt[2];
    uint16_t cur;               /* the newer of the two */
    uint16_t count;
    SkidRec *rec;
    uint8_t unk_88[8];
} SkidTrack;
RR_SIZE32(SkidTrack, 0x90);
RR_OFF32(SkidTrack, cur, 0x80);

typedef struct SkidCar {
    SkidTrack t[4];
} SkidCar;
RR_SIZE32(SkidCar, 0x240);

typedef struct CSkidMarks {
    CInfo *tex;
    int32_t setAtInit4;
    int32_t nrec;
    int32_t nvert;
    int32_t keep;               /* free strips to keep */
    int32_t ncars;
    SkidPool pool;
    SkidCar *cars;
    void *buf;
} CSkidMarks;
RR_SIZE32(CSkidMarks, 0x34);
RR_OFF32(CSkidMarks, pool, 0x18);

extern const float g_skidMinStepSquared RR_DATA(0x1d1bd4);
extern const float g_skidHalfWidth RR_DATA(0x1d1bd8);
extern const uint8_t g_skidTexU[4] RR_DATA(0x1d1be0);
extern const uint8_t g_skidTexV[4] RR_DATA(0x1d1be4);

/* ---- the pool. nvert: points per strip, two vertices each ---- */
uint32_t SkidPoolBytes(SkidPool *p, int nvert, int nrec);
void SkidPoolInit(SkidPool *p, void *buf, int nvert, int nrec);
SkidRec *SkidPoolTake(SkidPool *p);                     /* NULL: none is free */
void SkidPoolFree(SkidPool *p, SkidRec *r);
void SkidStripAddPoint(SkidPool *p, SkidRec *r, const SkidPoint *s, int alpha);
void SkidStripStart(SkidPool *p, SkidRec *r, const SkidPoint *s);
int SkidStripExtend(SkidPool *p, SkidRec *r, const SkidPoint *s);       /* 0: it was full and is closed */
void SkidStripClose(SkidPool *p, SkidRec *r, const SkidPoint *s);

/* ---- a tyre's track ---- */
void SkidTrackClear(SkidTrack *t);
void SkidTrackStart(SkidTrack *t, const Vec4 *pos, const Vec4 *dir, float mark, float alpha);
/* The tyre slides on to pos. SkidTrackFeed takes a strip first if the track has none. Both return 0 when
   the track has none afterwards. */
int SkidTrackFeed(SkidTrack *t, SkidPool *pool, const Vec4 *pos, const Vec4 *ofs, float mark, float alpha);
int SkidTrackMove(SkidTrack *t, SkidPool *pool, const Vec4 *pos, const Vec4 *up, float mark, float alpha);
void SkidTrackEnd(SkidTrack *t, SkidPool *pool);

/* ---- all of them ---- */
uint32_t SkidMarksInit(CSkidMarks *m, int ncars, int nrec, int nvert, int keep);    /* returns the pool's bytes */
void SkidMarksFree(CSkidMarks *m);
/* mark: the course mark of the view, by which strips fade out over 700; lo and hi, 200 to either side of
   it, are not read. The strips lie still in the world; the last piece of a track, up to the tyre, moves
   with it and is named by gfx_object with its SkidTrack and ModelObjectPart(pass, 0) (system/Model.h). */
void SkidMarksDraw(CSkidMarks *m, CView *view, int pass, GfxList *l, float lo, float hi, float mark);
void SkidPoolDraw(CSkidMarks *m, GfxList *l, float lo, float hi, float mark);
void SkidTrackDraw(CSkidMarks *m, const SkidTrack *t, int pass, GfxList *l);

#endif

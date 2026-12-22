/* RecordTable.h: the poses of an animation (race/AnimData.h): the matrices of its nodes, or a pose key per
 * record, at a frame or between two, and blends of two animations. "Translation anim": a second animation
 * that gives the places the first one's records move to; it may be NULL.
 *
 * Angles are halfwords, 65536 to a turn. AngleLerp and PoseKey are in rr/rr_math.h.
 */
#ifndef RACE_RECORDTABLE_H
#define RACE_RECORDTABLE_H

#include "race/AnimData.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

/* A key of a spline track. */
typedef struct HKey {
    float v;
    float tan;
    uint16_t time;              /* a frame */
    int16_t unread_a;
} HKey;
RR_SIZE32(HKey, 0xc);

/* The segment table (AnimHead.segments): an animation of parts that do not blend into one another. */
typedef struct SegTab {
    uint16_t end[32];
    uint16_t len[32];
    uint16_t n;
} SegTab;
RR_SIZE32(SegTab, 0x82);

/* ---- matrices, one per node ---- */
void BuildNodeMatrices(AnimData *pb, Matrix *out, int useBase, const Matrix *base);
void BuildNodeMatricesPlain(AnimData *a, Matrix *out);
void BuildNodeMatricesOnBase(AnimData *a, Matrix *out, const Matrix *base);
void BuildNodeMatricesWithTranslationAnim(AnimData *pb, AnimData *pos, Matrix *out);
/* t, blend, weights (one per node): 0 is from, 1 is to. */
void BlendNodesAtFrame(AnimData *from, AnimData *to, Matrix *out, float t);
void BlendNodesWithTranslationAnim(AnimData *from, AnimData *to, AnimData *pos, Matrix *out, float blend);
void BlendNodesByNodeWeight(AnimData *from, AnimData *to, AnimData *pos, Matrix *out, const float *weights);
void ChooseShorterAngleTriple(AngleLerp *a);    /* sets to, delta and dist */

/* ---- pose keys, one per record ---- */
void BuildDividedFrameKeys(PoseKey *keys, AnimData *pb, AnimData *pos);
void BuildKeysWithTranslationAnim(PoseKey *keys, AnimData *pb, AnimData *pos);
void WriteKeyWithTranslationAnim(PoseKey *k, AnimData *pb, AnimData *pos, int i);
void WriteKeyFromRecord(PoseKey *k, AnimData *pb, int i);
void WriteKeysForKeyIndex(PoseKey *k, AnimData *pb, int key);           /* the records whose key it is */
uint32_t GetAnimFormat(const AnimData *a);
/* From spline tracks (header flag 0x100). */
float EvalHermite(const HKey *e, int n, float t);
int16_t EvalHermiteAngle(const HKey *e, int n, float t);
void BuildKeyFromSplines(AnimData *pb, PoseKey *k, int idx);
void BuildKeysFromSplines(PoseKey *keys, AnimData *pb, AnimData *pos);
/* At AnimData.time, between two frames. */
int SplitTime(AnimData *pb, int *f0, int *f1, float *frac);             /* 0: fewer than two segments */
void BuildKeysAtTime(PoseKey *keys, AnimData *pb, AnimData *pos);
void BuildKeysAtWholeFrame(PoseKey *keys, AnimData *pb, AnimData *pos);
void BuildKeyAtTime(PoseKey *out, AnimData *pb, AnimData *pos, int idx);
void BuildKeysAtTimeForKey(PoseKey *out, AnimData *pb, int key);

/* ---- matrices from pose keys ---- */
/* One per node. mode 1: starts from base. */
void BuildMatricesFromKeys(Matrix *out, const PoseKey *keys, AnimData *pb, int mirror, int mode, const Matrix *base);
void BuildMatricesFromKeysMirrored(Matrix *out, const PoseKey *keys, AnimData *pb);
void BuildMatricesFromKeysPlain(Matrix *out, const PoseKey *keys, AnimData *pb);
void BuildMatricesFromKeysOnBase(Matrix *out, const PoseKey *keys, AnimData *pb, const Matrix *base);
/* One per key. */
void BuildKeyMatrices(Matrix *out, const PoseKey *keys, AnimData *pb, int mode, const Matrix *base);
void BuildKeyMatricesPlain(Matrix *out, const PoseKey *keys, AnimData *pb);
void BuildKeyMatricesOnBase(Matrix *out, const PoseKey *keys, AnimData *pb, const Matrix *base);

#endif

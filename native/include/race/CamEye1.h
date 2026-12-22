/* CamEye1.h: CCamEye1, the first person (driver's eye) camera. */
#ifndef RACE_CAMEYE1_H
#define RACE_CAMEYE1_H

#include "race/CamProto.h"
#include "race/CamShake.h"

typedef struct ReplayFile ReplayFile;       /* race/CamTV.h */

/* The whole block every camera is given: the replay cameras read the file (as CamReplayParam, its
   beginning), the two driving ones the shake. */
typedef struct CamEyeParam {
    CamParam base;
    const ReplayFile *replay;
    int32_t unread28;
    CCamShake *shake;
} CamEyeParam;
RR_SIZE32(CamEyeParam, 0x24);

typedef struct CCamEye1 {
    CCamProto base;
    int32_t unread28;
    Vec4 ofs;                   /* the eye from the car's centre, in the car's axes */
    CCamShake *shake;
    uint8_t unk_34[12];
} CCamEye1;
RR_SIZE32(CCamEye1, 0x40);
RR_OFF32(CCamEye1, ofs, 0x20);

extern const CCamProtoVtbl CCamEye1_vtbl;

void CCamEye1_Fini(CCamEye1 *self);
void CCamEye1_Delete(CCamEye1 *self);
void CCamEye1_Set(CCamEye1 *self, const CamParam *p);       /* a CamEyeParam */
void CCamEye1_Reset(CCamEye1 *self);
void CCamEye1_Start(CCamEye1 *self, int32_t *arg);
void CCamEye1_ApplyToView(CCamEye1 *self);
void CCamEye1_Stop(CCamEye1 *self);

/* Makes p->prev the back mirror's view of p->view: the same eye raised, looking back at the pitch
   angleX, with the lens, shape and place of g_mapReflect. */
void SetMirrorView(const CamParam *p, float angleX);

#endif

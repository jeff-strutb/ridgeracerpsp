/* CamEye3.h: CCamEye3, the third person (chase) camera. */
#ifndef RACE_CAMEYE3_H
#define RACE_CAMEYE3_H

#include "race/CamEye1.h"
#include "race/CarPhysics.h"
#include "race/TrackGeometry.h"

typedef struct CCamEye3 {
    CCamProto base;
    int32_t unread28;
    CarPhys motion;             /* the camera moves as a body of its own on the course */
    Vec4 ofs;                   /* from the car to the eye, in the car's axes */
    float dist;                 /* its length */
    float ang;                  /* its pitch */
    int32_t pitchState;
    int32_t pitchRising;
    float eyePitch;
    uint8_t unk_2b4[12];
    Vec4 carPos;                /* the car's position at the last step */
    float swayCut;
    float sideSway;             /* sway terms, eased toward the car's speeds */
    float turnSway;
    float turnSwayFast;
    int32_t clearedAtStart;
    float setAtStart;
    float slipSway;
    float maxPitchRise;
    float maxPitchFall;
    float offsetAngle;
    Euler look;
    uint8_t unk_308[8];
    Vec4 eyePos;
    Vec4 push;                  /* how far the walls push the eye */
    CCamShake *shake;
    uint8_t unk_334[12];
    Vec4 lastEye;
    PlaneList planes;           /* the walls near the eye */
} CCamEye3;
RR_SIZE32(CCamEye3, 0x460);
RR_OFF32(CCamEye3, motion, 0x20);
RR_OFF32(CCamEye3, ofs, 0x290);
RR_OFF32(CCamEye3, eyePitch, 0x2b0);
RR_OFF32(CCamEye3, look, 0x2f8);
RR_OFF32(CCamEye3, planes, 0x350);

extern const CCamProtoVtbl CCamEye3_vtbl;

void CCamEye3_Fini(CCamEye3 *self);
void CCamEye3_Delete(CCamEye3 *self);
void CCamEye3_Set(CCamEye3 *self, const CamParam *p);       /* a CamEyeParam */
void CCamEye3_Reset(CCamEye3 *self);
void CCamEye3_Start(CCamEye3 *self, int32_t *arg);
void CCamEye3_ApplyToView(CCamEye3 *self);
void CCamEye3_Step(CCamEye3 *self);
void CCamEye3_Stop(CCamEye3 *self);
void CCamEye3_PlaceEyes(CCamEye3 *self);    /* puts the camera behind the car, at rest */

#endif

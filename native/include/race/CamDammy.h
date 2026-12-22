/* CamDammy.h: the stand-in cameras: one that does nothing, and two simple driving eyes. The name is
 * the game's own spelling. */
#ifndef RACE_CAMDAMMY_H
#define RACE_CAMDAMMY_H

#include "race/CamProto.h"

typedef struct CCamDammy { CCamProto base; } CCamDammy;
typedef struct CCamDammyEye1 { CCamProto base; } CCamDammyEye1;
typedef struct CCamDammyEye3 { CCamProto base; } CCamDammyEye3;
RR_SIZE32(CCamDammy, 0x1c);
RR_SIZE32(CCamDammyEye1, 0x1c);
RR_SIZE32(CCamDammyEye3, 0x1c);

extern const CCamProtoVtbl CCamDammy_vtbl;
extern const CCamProtoVtbl CCamDammyEye1_vtbl;
extern const CCamProtoVtbl CCamDammyEye3_vtbl;

void CCamDammy_Fini(CCamDammy *self);
void CCamDammy_Delete(CCamDammy *self);
void CCamDammy_Set(CCamDammy *self, const CamParam *p);
void CCamDammy_Reset(CCamDammy *self);
void CCamDammy_Start(CCamDammy *self, int32_t *arg);        /* nothing, as the next two */
void CCamDammy_ApplyToView(CCamDammy *self);
void CCamDammy_Stop(CCamDammy *self);

void CCamDammyEye1_Fini(CCamDammyEye1 *self);
void CCamDammyEye1_Delete(CCamDammyEye1 *self);
void CCamDammyEye1_Start(CCamDammyEye1 *self, int32_t *arg);
void CCamDammyEye1_ApplyToView(CCamDammyEye1 *self);        /* 0.9 of the car's height, 100 back */

void CCamDammyEye3_Fini(CCamDammyEye3 *self);
void CCamDammyEye3_Delete(CCamDammyEye3 *self);
void CCamDammyEye3_Start(CCamDammyEye3 *self, int32_t *arg);
void CCamDammyEye3_ApplyToView(CCamDammyEye3 *self);        /* 800 above the car, 5000 along it */

#endif

/* CamProto.h: CCamProto, the base of every replay and driving camera.
 *
 * A camera is set up with a block of parameters (Set), started on a view (Start), stepped once a
 * frame (Step) and put on its view (ApplyToView). Whenever a camera takes over or its picture jumps
 * (Start, a new shot) it calls gfx_cut, so that the picture is not blended across the jump.
 */
#ifndef RACE_CAMPROTO_H
#define RACE_CAMPROTO_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct RaceView RaceView;               /* sequence/RaceView.h */
typedef struct CRidgeCar CRidgeCar;     /* race/RidgeCarBase.h */

/* What a camera is given. Cameras that need more have their own block that starts with this one. */
typedef struct CamParam {
    RaceView *view;                /* the view the camera drives */
    RaceView *prev;                /* the view of the camera shown before (or of the mirror) */
    CRidgeCar *car;         /* the car followed */
    CRidgeCar **cars;       /* every car of the race */
    int32_t carCount;
    int32_t kind;               /* the kind of replay */
} CamParam;
RR_SIZE32(CamParam, 0x18);

typedef struct CCamProto CCamProto;

typedef struct CCamProtoVtbl {
    void (*Fini)(CCamProto *self);
    void (*Delete)(CCamProto *self);
    void (*Set)(CCamProto *self, const CamParam *p);
    void (*Reset)(CCamProto *self);
    void (*Start)(CCamProto *self, int32_t *arg);   /* *arg: which point or shot to start with */
    void (*ApplyToView)(CCamProto *self);
    void (*Step)(CCamProto *self);
    void (*Stop)(CCamProto *self);
} CCamProtoVtbl;

struct CCamProto {
    const CCamProtoVtbl *vt;
    CamParam param;
};
RR_SIZE32(CCamProto, 0x1c);
RR_OFF32(CCamProto, param, 0x4);

extern const CCamProtoVtbl CCamProto_vtbl;

void CCamProto_Fini(CCamProto *self);
void CCamProto_Delete(CCamProto *self);
void CCamProto_Set(CCamProto *self, const CamParam *p);
void CCamProto_Reset(CCamProto *self);                  /* clears the view, the car and the kind */
void CCamProto_Start(CCamProto *self, int32_t *arg);    /* the base camera's last four do nothing */
void CCamProto_ApplyToView(CCamProto *self);
void CCamProto_Step(CCamProto *self);
void CCamProto_Stop(CCamProto *self);

#endif

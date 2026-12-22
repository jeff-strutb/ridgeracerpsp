/* EventJob.h: what each type of course event does (its handlers), and the work objects that the events
 * of some types share: the moving models, the helicopter, the cyclists, the flashes, the fireworks,
 * the leaves, the pigeons and the cows. */
#ifndef RACE_EVENTJOB_H
#define RACE_EVENTJOB_H

#include "race/AnimData.h"
#include "race/EventBuffer.h"
#include "race/LeafLoop.h"
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

/* ---- handlers, by Event.type ---- */
typedef float (*EventEvalFn)(CEventBuffer *w);              /* its score this frame; 0 or below: not drawn */
typedef void (*EventRunFn)(CEventBuffer *w, GfxList *l);    /* draws it, named by gfx_object(ev) */
typedef void (*EventReleaseFn)(CEventBuffer *w);
typedef int32_t (*EventFlagFn)(void);                       /* 1 for every type */

enum { EVENT_TYPE_COUNT = 36 };
extern const EventEvalFn g_eventEvalHandlers[EVENT_TYPE_COUNT];     /* CEventHandler's for the types */
extern const EventRunFn g_eventRunHandlers[EVENT_TYPE_COUNT];       /* that do not exist */
extern const EventReleaseFn g_eventReleaseHandlers[EVENT_TYPE_COUNT];
extern const EventFlagFn g_eventFlagHandlers[EVENT_TYPE_COUNT];

#define EVENT_HANDLER(C) \
    float C##_Eval(CEventBuffer *w); \
    void C##_Run(CEventBuffer *w, GfxList *l); \
    void C##_Release(CEventBuffer *w); \
    int32_t C##_Flag(void)

EVENT_HANDLER(CEventHandler);   /* never runs */
EVENT_HANDLER(CEvent00);        /* an object standing at its place */
EVENT_HANDLER(CEvent01);        /* facing the camera */
EVENT_HANDLER(CEvent02);        /* facing the camera, but upright */
EVENT_HANDLER(CEvent03);        /* nothing */
EVENT_HANDLER(CEvent04);        /* facing the camera, turned about its place */
EVENT_HANDLER(CEvent05);        /* nothing */
EVENT_HANDLER(CEvent06);        /* moved by an animation (CMotWork) */
EVENT_HANDLER(CEvent12);        /* nothing; scores 0 */
EVENT_HANDLER(CEvent16);        /* turned by a cyclist's or a wheel's angle (CCycleWork) */
EVENT_HANDLER(CEvent17);        /* pigeons (CHatoWork) */
EVENT_HANDLER(CEvent18);        /* flashes in a crowd (CFlashWork) */
EVENT_HANDLER(CEvent19);        /* fades with the distance, by keys */
EVENT_HANDLER(CEvent20);        /* fades in and out over a period */
EVENT_HANDLER(CEvent21);        /* the helicopter and its rotors (CHeliWork) */
EVENT_HANDLER(CEvent23);        /* a cycle of models blended one into the next */
EVENT_HANDLER(CEvent24);        /* a cycle of models */
EVENT_HANDLER(CEvent32);        /* the fireworks */
EVENT_HANDLER(CEvent33);        /* blown leaves (CLeafWork) */
EVENT_HANDLER(CEvent34);        /* cows that cross as the camera nears (CUshiWork) */
#undef EVENT_HANDLER

/* The frame's camera, for the handlers. Mode 4 draws to the replay's small picture. */
extern RaceView *g_eventView;
extern EventList *g_eventShade;
extern int32_t g_eventMode;
extern Matrix g_eventViewTranspose;         /* the camera's turn undone */
extern Matrix g_eventBillboardMatrix;       /* the same, facing the camera */
void BeginEventFrame(RaceView *view, EventList *shade, int32_t mode);

/* ---- work objects ---- */
typedef struct CEventJobWorkBase CEventJobWorkBase;
typedef struct CEventJobWorkBaseVtbl {
    void (*Update)(CEventJobWorkBase *self);
    void (*Setup)(CEventJobWorkBase *self, Event *e);
    void (*Stop)(CEventJobWorkBase *self);
    void (*Reset)(CEventJobWorkBase *self);     /* after a camera cut */
} CEventJobWorkBaseVtbl;
struct CEventJobWorkBase {
    const CEventJobWorkBaseVtbl *vt;
    Event *ev;
    int32_t ref;                /* running events that use it */
};
RR_SIZE32(CEventJobWorkBase, 0xc);
void CEventJobWorkBase_Reset(CEventJobWorkBase *self);

/* Type 6: a model moved by an animation. */
typedef struct CMotWork {
    CEventJobWorkBase base;
    AnimData anim;
    Matrix matrix;
    int32_t unk_70[256];
    float animTime;             /* in sixtieths of a frame */
    float animSpeed;
    int8_t loop;
    int32_t cam;                /* counts camera cuts */
} CMotWork;
RR_SIZE32(CMotWork, 0x480);
RR_OFF32(CMotWork, matrix, 0x30);
RR_OFF32(CMotWork, animTime, 0x470);
extern const CEventJobWorkBaseVtbl CMotWork_vtbl;
void CMotWork_Setup(CMotWork *self, Event *e);
void CMotWork_Init(CMotWork *self);
void CMotWork_Update(CMotWork *self);
void CMotWork_Stop(CMotWork *self);
void CMotWork_Reset(CMotWork *self);

/* Type 21: the helicopter. */
typedef struct CHeliWork {
    CMotWork base;
    int32_t rotorAngle, spareAngle, swayAngle, bobAngle;
} CHeliWork;
RR_SIZE32(CHeliWork, 0x490);
extern const CEventJobWorkBaseVtbl CHeliWork_vtbl;
void CHeliWork_Update(CHeliWork *self);

/* Type 16: a row of cyclists that pass one after another. */
typedef struct CCycleWork {
    CEventJobWorkBase base;
    int32_t *intervals;         /* per cyclist */
    int32_t *carried;           /* per cyclist: what the one before passed on, or 0 */
    int32_t count;
    int32_t cur;                /* the cyclist due next */
    int32_t time;
    int32_t position;
} CCycleWork;
RR_SIZE32(CCycleWork, 0x24);
extern const CEventJobWorkBaseVtbl CCycleWork_vtbl;
void CCycleWork_Setup(CCycleWork *self, Event *e);
void CCycleWork_Stop(CCycleWork *self);
void CCycleWork_Update(CCycleWork *self);

/* Type 18: camera flashes in the crowd. */
typedef struct Flash {
    float x, y;                 /* its place about the event */
    float time;
    float level;
} Flash;
RR_SIZE32(Flash, 0x10);
typedef struct CFlashWork {
    CEventJobWorkBase base;
    int32_t flashCount;
    int32_t *periods;
    Flash *flashes;
} CFlashWork;
RR_SIZE32(CFlashWork, 0x18);
extern const CEventJobWorkBaseVtbl CFlashWork_vtbl;
void CFlashWork_Setup(CFlashWork *self, Event *e);
void CFlashWork_Stop(CFlashWork *self);
void CFlashWork_Update(CFlashWork *self);

/* Type 32: the fireworks ("hanabi"). */
typedef struct CHanabiWork {
    CEventJobWorkBase base;
    int32_t active;
} CHanabiWork;
RR_SIZE32(CHanabiWork, 0x10);
extern const CEventJobWorkBaseVtbl CHanabiWork_vtbl;
void CHanabiWork_Setup(CHanabiWork *self, Event *e);
void CHanabiWork_Stop(CHanabiWork *self);
void CHanabiWork_Update(CHanabiWork *self);

/* Type 33: blown leaves. */
typedef struct CLeafWork {
    CEventJobWorkBase base;
    int32_t active;
    LeafLoop loop;
} CLeafWork;
RR_SIZE32(CLeafWork, 0x38);
extern const CEventJobWorkBaseVtbl CLeafWork_vtbl;
void CLeafWork_Setup(CLeafWork *self, Event *e);
void CLeafWork_Stop(CLeafWork *self);
void CLeafWork_Update(CLeafWork *self);

/* Type 17: a flock of pigeons ("hato") that take off as the cars come. */
typedef struct HatoBird {
    int32_t state;              /* 0 perched, 1 taking off, 2 flying, 3 gone */
    float x, z;                 /* its place about the event */
    float speed;                /* the time until it flies while negative, then its frame */
    float range;
    float rate;
    AnimData anim;
    int32_t unk_3c;
    Matrix m;
} HatoBird;
RR_SIZE32(HatoBird, 0x80);
RR_OFF32(HatoBird, m, 0x40);
void HatoBird_Scatter(HatoBird *self);  /* back to rest, at a random place */
void HatoBird_Update(HatoBird *self);
typedef struct CHatoWork {
    CEventJobWorkBase base;
    int32_t count;
    HatoBird *birds;
    int32_t cam;
} CHatoWork;
RR_SIZE32(CHatoWork, 0x18);
extern const CEventJobWorkBaseVtbl CHatoWork_vtbl;
void CHatoWork_Setup(CHatoWork *self, Event *e);
void CHatoWork_Stop(CHatoWork *self);
void CHatoWork_Update(CHatoWork *self);

/* Type 34: cows ("ushi") on the road. */
typedef struct CUshiWork {
    CEventJobWorkBase base;
    int32_t period;
    int32_t count;              /* models in the animation */
    int32_t time;
    int32_t state;              /* 0 rest, 1 forwards, 2 back, 3 held until a camera cut */
    int32_t length;
    int32_t cam;
    int32_t clearedAtReset;
    int32_t frame;
} CUshiWork;
RR_SIZE32(CUshiWork, 0x2c);
extern const CEventJobWorkBaseVtbl CUshiWork_vtbl;
void CUshiWork_Setup(CUshiWork *self, Event *e);
void CUshiWork_Stop(CUshiWork *self);
void CUshiWork_Update(CUshiWork *self);
void CUshiWork_Reset(CUshiWork *self);

/* All work objects of a kind. */
#define EVENT_WORK_LIST(T) typedef struct T##List { T *arr; int32_t count; } T##List
EVENT_WORK_LIST(CMotWork);
EVENT_WORK_LIST(CHeliWork);
EVENT_WORK_LIST(CCycleWork);
EVENT_WORK_LIST(CFlashWork);
EVENT_WORK_LIST(CHanabiWork);
EVENT_WORK_LIST(CLeafWork);
EVENT_WORK_LIST(CHatoWork);
EVENT_WORK_LIST(CUshiWork);
#undef EVENT_WORK_LIST
extern CMotWorkList g_motWorks;
extern CHeliWorkList g_heliWorks;
extern CCycleWorkList g_cycleWorks;
extern CFlashWorkList g_flashWorks;
extern CHanabiWorkList g_hanabiWorks;
extern CLeafWorkList g_leafWorks;
extern CHatoWorkList g_hatoWorks;
extern CUshiWorkList g_ushiWorks;

void CreateEventWorks(EventBlock *b);
void StopEventWorks(void);
void UpdateEventWorks(int32_t a, RaceView *view, CourseAreas *areas);
void ResetEventWorkCameraCuts(void);

#endif

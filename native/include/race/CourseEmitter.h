/* CourseEmitter.h: the course's four sound emitters (CourseEmitterFind.c, CourseEmitterReset.c and
 * CourseEmitterStart.cpp): places along the course that something is heard from. */
#ifndef RACE_COURSEEMITTER_H
#define RACE_COURSEEMITTER_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

enum { COURSE_EMITTER_COUNT = 4 };          /* one per kind of sound */

typedef struct Emitter {
    int32_t id;                 /* g_frameCounter when it was last started; -9999: never */
    int32_t unk_4[3];
    Vec4 prev;                  /* where it was started before, */
    Vec4 cur;                   /* where it was started last, */
    Vec4 step;                  /* and the way between */
} Emitter;
RR_SIZE32(Emitter, 0x40);

extern Emitter g_courseEmitters[COURSE_EMITTER_COUNT];

void ResetCourseEmitters(Emitter *emitters);
void ReleaseCourseEmitters(Emitter *emitters);      /* nothing */
void StepCourseEmitters(Emitter *emitters);         /* nothing */
void StartCourseEmitter(Emitter *emitters, int32_t kind, float x, float y, float z);
/* The emitter, when it was started this frame (kind 2: the frame before), else NULL. */
Emitter *FindLiveEmitter(Emitter *emitters, int32_t kind);

#endif

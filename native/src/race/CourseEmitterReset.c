/* The course's four sound emitters, one per kind of sound: their list, and the hooks for the course's
 * start, stop and frame. */
#include "race/CourseEmitter.h"

Emitter g_courseEmitters[COURSE_EMITTER_COUNT];

/* @from 0x0e764c
   Marks all four emitters as never started. */
void ResetCourseEmitters(Emitter *emitters)
{
    for (int i = 0; i < COURSE_EMITTER_COUNT; i++)
        emitters[i].id = -9999;
}

/* @from 0x0e766c
   The course's stop: nothing to release. */
void ReleaseCourseEmitters(Emitter *emitters)
{
    (void)emitters;
}

/* @from 0x0e7674
   The course's frame: nothing to do. */
void StepCourseEmitters(Emitter *emitters)
{
    (void)emitters;
}

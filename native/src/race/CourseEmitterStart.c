/* The start of a course sound emitter at a place. */
#include "race/CourseEmitter.h"
#include "race/MapManager.h"

/* @from 0x0e767c
   Starts the emitter of a kind at a place and stamps it with the frame. How far it came since it was last
   started is kept when that was in this frame or the one before, else it is 0. */
void StartCourseEmitter(Emitter *emitters, int32_t kind, float x, float y, float z)
{
    Emitter *e = &emitters[kind];
    int32_t n = g_frameCounter;

    e->cur.x = x;
    e->cur.y = y;
    e->cur.z = z;
    if (e->id < n - 1) {
        e->step.x = 0.0f;
        e->step.y = 0.0f;
        e->step.z = 0.0f;
    } else {
        Vec3Sub(&e->step, &e->cur, &e->prev);
    }
    e->prev = e->cur;
    e->id = n;
}

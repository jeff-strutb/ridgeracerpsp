/* The lookup of a course sound emitter that is sounding now. */
#include "race/CourseEmitter.h"
#include "race/MapManager.h"

/* @from 0x0e7718
   The emitter of a kind when it was started this frame, or for kind 2 the frame before; else NULL. */
Emitter *FindLiveEmitter(Emitter *emitters, int32_t kind)
{
    Emitter *e = &emitters[kind];

    return e->id + (kind == 2) == g_frameCounter ? e : NULL;
}

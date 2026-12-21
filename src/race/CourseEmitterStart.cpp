/* A course sound emitter is started at a position (retail 0x0e767c to 0x0e7718). The emitter
   list (g_courseEmitters) is the one reset by 0x0e764c: four emitters of 64 bytes, one per sound kind.
   Starting one moves its current position to the previous one, stores the new position and
   stamps the emitter with the global count g_frameCounter. */

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Emitter {
    int id;                 /* the stamp: the count when the emitter was last started */
    int m4[3];
    Vec4 prev;              /* the position of the last start (+16) */
    Vec4 cur;               /* the position given to the start (+32) */
    int step[4];            /* how far it moved since the last start (a vector) */
};

extern "C" Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);

extern int g_frameCounter;        /* the count stamped into an emitter */

/* @implements 0x0e767c us StartCourseEmitter
   WHAT IT DOES: Starts the emitter of the given kind at (x, y, z). Its previous position
   becomes the old current one, and the new position is stored with its w word; the
   stamp is the count. Unless the stamp is below the count less one, the three words after
   the position are cleared first (otherwise Vec3Sub runs).
   HOW: the copy of the position comes before the stamp store in the source: the base register
   then dies at the stamp store, not at the last word of the copy, so sched1 does not issue the w
   store first (REG_DEAD rule) and the four copy registers are taken in x, y, z, w order.
   WAITS: no
   entry: a0 emitters, a1 kind, f12-f14 position; exit: none */
extern "C" void StartCourseEmitter(void *emitters, int kind, float x, float y, float z)
{
    Emitter *e = (Emitter *)emitters + kind;
    int n = g_frameCounter;

    e->cur.x = x;
    e->cur.y = y;
    e->cur.z = z;
    if (e->id < n - 1) {
        e->step[0] = 0;
        e->step[1] = 0;
        e->step[2] = 0;
    } else {
        Vec3Sub((Vec4 *)e->step, &e->cur, &e->prev);
    }
    e->prev = e->cur;
    e->id = n;
}

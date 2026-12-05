/* A course sound emitter is started at a position (retail 0x0e767c to 0x0e7718). The emitter
   list (D_27eac0) is the one reset by 0x0e764c: four emitters of 64 bytes, one per sound kind.
   Starting one moves its current position to the previous one, stores the new position and
   stamps the emitter with the global count D_23faec. */

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Emitter {
    int id;                 /* the stamp: the count when the emitter was last started */
    int m4[3];
    Vec4 prev;              /* the position of the last start (+16) */
    Vec4 cur;               /* the position given to the start (+32) */
    int m48[4];
};

extern "C" Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);

extern int D_23faec;        /* the count stamped into an emitter */

/* @draft 0x0e767c us f_0e767c
   DRAFT: 9 words differ, all in the final copy `prev = cur`: retail loads x, y, z, w into v0, v1,
   a0, a1 and stores them in order; here the loads land in v1, a0, a1, v0 and the stores go w,
   x, y, z. The else path calls Vec3Sub (0x027e0c) with (velocity, cur, prev), as the three
   address moves in retail show; the draft used to call it with no arguments (156 against 144
   bytes). Cause not named: sched2's memory-unit blockage orders the stores after the copy loads
   and the x load sits in the join's two predecessors.
   WHAT IT DOES: Starts the emitter of the given kind at (x, y, z). Its previous position
   becomes the old current one, and the new position is stored with its w word; the
   stamp is the count. Unless the stamp is below the count less one, the three words after
   the position are cleared first (otherwise Vec3Sub runs). */
extern "C" void f_0e767c(void *emitters, int kind, float x, float y, float z)
{
    Emitter *e = (Emitter *)emitters + kind;
    int n = D_23faec;

    e->cur.x = x;
    e->cur.y = y;
    e->cur.z = z;
    if (e->id < n - 1) {
        e->m48[0] = 0;
        e->m48[1] = 0;
        e->m48[2] = 0;
    } else {
        Vec3Sub((Vec4 *)e->m48, &e->cur, &e->prev);
    }
    e->id = n;
    e->prev = e->cur;
}

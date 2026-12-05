/* The course sound emitter lookup (retail 0x0e7718 to 0x0e7768). The emitter list (g_courseEmitters)
   holds four emitters of 64 bytes, each stamped with a count when it is started (see
   0x0e767c). The lookup returns the emitter of a kind when its stamp is the current count,
   or NULL. The third kind (index 2) is looked up one count behind. */

struct Emitter {
    int id;                 /* the stamp: the count when the emitter was last started */
    int m4[3];
    float prev[4];
    float cur[4];
    int m48[4];
};

extern int g_frameCounter;       /* the current count */

/* @implements 0x0e7718 us FindLiveEmitter
   WHAT IT DOES: Returns the emitter of the given kind if its stamp equals the count (for
   kind 2, if its stamp plus one does), or NULL otherwise.
   WAITS: no
   entry: emitters, kind; exit: the emitter or 0 */
struct Emitter *FindLiveEmitter(void *emitters, int kind)
{
    struct Emitter *e = (struct Emitter *)emitters + kind;

    if (kind != 2) {
        if (e->id != g_frameCounter)
            return 0;
    } else {
        if (e->id + 1 != g_frameCounter)
            return 0;
    }
    return e;
}

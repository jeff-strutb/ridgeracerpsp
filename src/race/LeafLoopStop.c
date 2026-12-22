/* The looping leaf-blow sound's stop (retail 0x0ec35c). The loop has nothing to release when
   the event ends. */

struct LeafLoop;

/* @implements 0x0ec35c us LeafLoopStop
   WHAT IT DOES: Nothing (the loop's stop hook). */
void LeafLoopStop(struct LeafLoop *s)
{
}

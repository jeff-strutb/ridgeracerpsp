/* Helper methods of the filebuf object at retail 0x15572c to 0x158bf8 (object 429). The
   stream buffer base keeps its get area at +20/+24/+28 and its put area at +32/+36/+40, the
   open mode at +44. */

struct StreamBuf {
    int vptr;
    int m4;
    int m8;
    int m12;
    char m16;
    char *in_beg;       /* +20 */
    char *in_cur;       /* +24 */
    char *in_end;       /* +28 */
    char *out_beg;      /* +32 */
    char *out_cur;      /* +36 */
    char *out_end;      /* +40 */
    unsigned mode;      /* +44 */
};

/* @draft 0x156e4c us _M_is_indeterminate
   WHAT IT DOES: tells whether the buffer has nothing in it: true when the object is set up
   (+4 not zero) and every area that the open mode uses (in: bit 3, out: bit 4) is empty,
   that is its beginning, current and end pointers are equal.
   HOW: the put area test, when the mode has it, decides the result alone; else the get area.
   WAITS: no
   entry: a0 = buffer; exit: 1 when empty, else 0
   Remaining difference: same branch tree, but ours keeps a second copy of the result in a2
   and is 4 bytes longer; retail uses v1 only. Cause not found. */
extern "C" int _M_is_indeterminate(StreamBuf *self)
{
    int r = 0;
    if (self->m4 == 0)
        return 0;
    unsigned mode = self->mode;
    int out = mode & 0x10;
    if (mode & 8) {
        if (self->in_beg == self->in_cur) {
            if (self->in_beg == self->in_end)
                r = 1;
        }
    }
    if (out) {
        r = 0;
        if (self->out_beg == self->out_cur) {
            if (self->out_beg == self->out_end)
                r = 1;
        }
    }
    return r;
}

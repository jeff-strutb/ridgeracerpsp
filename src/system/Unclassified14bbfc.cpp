/* A libstdc++ iostream helper (retail object 0x14bbb0 to 0x14bc80, class unknown): sets the number base
   of a stream through the formatting flag word of its virtual ios base (octal 64, decimal 2,
   hexadecimal 8, any other base clears the field). Keeps its address name: the object's other
   functions are the stream manipulators it serves. */

struct IosFields {
    int pad[2];
    unsigned flags;
};

extern "C" {

/* @implements 0x14bbfc us f_14bbfc
   WHAT IT DOES: Replaces the base bits (mask 0x4a) of the stream's format flags by the bits for the
   requested base.
   HOW: the ios base is found through the virtual base offset stored before the vtable (-12);
   its flag word is at +8 of that.
   WAITS: no
   entry: a0 stream, a1 base (8, 10, 16 or other); exit: v0 the stream */
int *f_14bbfc(int *stream, int base)
{
    int off = (*(int **)stream)[-3] + 4;
    IosFields *ios = (IosFields *)((char *)stream + off);
    unsigned f = base == 8 ? 64 : base == 10 ? 2 : base == 16 ? 8 : 0;
    ios->flags = (ios->flags & ~0x4a) | f;
    return stream;
}

}

/* The encoded value readers of the frame description registry's object (libgcc unwind-pe.h as
   linked at retail 0x1675e8 to 0x1677fc, object 451): another out-of-line copy of the
   routines the unwinder object before it and libsupc++'s personality also carry. The registry
   (UnwindFde.c) calls them. */

typedef unsigned int _Unwind_Word;
typedef int _Unwind_Sword;
typedef unsigned int _Unwind_Ptr;

extern void abort(void);

/* @implements 0x1675e8 us read_uleb128_fde
   WHAT IT DOES: reads an unsigned LEB128 number.
   HOW: seven bits per byte, low group first, until a byte without the high bit.
   WAITS: no
   entry: a0 = cursor, a1 = result; exit: the cursor past the number, *a1 = the value */
const unsigned char *read_uleb128_fde(const unsigned char *p, _Unwind_Word *val)
{
    unsigned int shift = 0;
    unsigned char byte;
    _Unwind_Word result = 0;

    do {
        byte = *p++;
        result |= (byte & 0x7f) << shift;
        shift += 7;
    } while (byte & 0x80);

    *val = result;
    return p;
}

/* @implements 0x16761c us read_sleb128_fde
   WHAT IT DOES: reads a signed LEB128 number.
   HOW: like read_uleb128, then sign extends when bit 6 of the last byte is set.
   WAITS: no
   entry: a0 = cursor, a1 = result; exit: the cursor past the number, *a1 = the value */
const unsigned char *read_sleb128_fde(const unsigned char *p, _Unwind_Sword *val)
{
    unsigned int shift = 0;
    unsigned char byte;
    _Unwind_Word result = 0;

    do {
        byte = *p++;
        result |= (byte & 0x7f) << shift;
        shift += 7;
    } while (byte & 0x80);

    if (shift < 8 * sizeof(result) && (byte & 0x40) != 0)
        result |= -1 << shift;

    *val = (_Unwind_Sword)result;
    return p;
}

union unaligned {
    void *ptr;
    unsigned u2 __attribute__((mode(HI)));
    unsigned u4 __attribute__((mode(SI)));
    unsigned u8 __attribute__((mode(DI)));
    signed s2 __attribute__((mode(HI)));
    signed s4 __attribute__((mode(SI)));
    signed s8 __attribute__((mode(DI)));
} __attribute__((__packed__));

/* @implements 0x167674 us read_encoded_value_with_base_fde
   WHAT IT DOES: reads one DWARF encoded pointer: the format in the low nibble, the base in
   the next, a flag in bit 7 for one more indirection.
   HOW: aligned (0x50) rounds up to 4; otherwise a 13 way switch on the format reads 4, 2 or 8
   byte values or LEB128 numbers (8 byte values are cut to 32 bits); a non zero result gets the
   base (or the cursor position for pc relative) added and, when bit 7 is set, is loaded through.
   WAITS: no
   entry: a0 = encoding, a1 = base, a2 = cursor, a3 = result; exit: cursor past the value */
const unsigned char *read_encoded_value_with_base_fde(unsigned char encoding, _Unwind_Ptr base,
                                                      const unsigned char *p, _Unwind_Ptr *val)
{
    union unaligned *u = (union unaligned *)p;
    _Unwind_Ptr result;

    if (encoding == 0x50) {
        _Unwind_Ptr a = (_Unwind_Ptr)p;
        a = (a + sizeof(void *) - 1) & -sizeof(void *);
        result = *(_Unwind_Ptr *)a;
        p = (const unsigned char *)(a + sizeof(void *));
    } else {
        switch (encoding & 0x0f) {
        case 0x00:
            result = (_Unwind_Ptr)u->ptr;
            p += sizeof(void *);
            break;
        case 0x01: {
            _Unwind_Word tmp;
            p = read_uleb128_fde(p, &tmp);
            result = (_Unwind_Ptr)tmp;
        } break;
        case 0x09: {
            _Unwind_Sword tmp;
            p = read_sleb128_fde(p, &tmp);
            result = (_Unwind_Ptr)tmp;
        } break;
        case 0x02:
            result = u->u2;
            p += 2;
            break;
        case 0x03:
            result = u->u4;
            p += 4;
            break;
        case 0x04:
            result = u->u8;
            p += 8;
            break;
        case 0x0a:
            result = u->s2;
            p += 2;
            break;
        case 0x0b:
            result = u->s4;
            p += 4;
            break;
        case 0x0c:
            result = u->s8;
            p += 8;
            break;
        default:
            abort();
        }

        if (result != 0) {
            result += ((encoding & 0x70) == 0x10 ? (_Unwind_Ptr)u : base);
            if (encoding & 0x80)
                result = *(_Unwind_Ptr *)result;
        }
    }

    *val = result;
    return p;
}

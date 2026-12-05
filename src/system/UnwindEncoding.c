/* The exception unwinder's encoded-value size (retail 0x15267c, libgcc unwind-pe.h size_of_encoded_value): how many
   bytes a DWARF exception-header pointer encoding occupies. */

extern void abort(void);

/* @implements 0x15267c us size_of_encoded_value
   WHAT IT DOES: the size in bytes of a value stored with a DW_EH_PE encoding byte: 0 for
   DW_EH_PE_omit (0xff), then by the low three bits 4 (absptr), 2 (udata2), 4 (udata4), 8
   (udata8); any other encoding aborts.
   HOW: a compare chain on the low bits.
   WAITS: no
   entry: the encoding byte; exit: the size (abort for an unknown encoding) */
int size_of_encoded_value(unsigned char encoding)
{
    if (encoding == 0xff)
        return 0;
    switch (encoding & 0x07) {
    case 0:
        return 4;
    case 2:
        return 2;
    case 3:
        return 4;
    case 4:
        return 8;
    }
    abort();
}

/* @implements 0x164ff8 us eh_encoded_size
   WHAT IT DOES: the same function again, as another libgcc unwinder object file carries its own
   copy of the unwind-pe.h routine (size_of_encoded_value) in the soft-float object range. */
int eh_encoded_size(unsigned char encoding)
{
    if (encoding == 0xff)
        return 0;
    switch (encoding & 0x07) {
    case 0:
        return 4;
    case 2:
        return 2;
    case 3:
        return 4;
    case 4:
        return 8;
    }
    abort();
}

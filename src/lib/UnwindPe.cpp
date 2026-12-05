/* Methods of an unnamed class (retail object 0x167270 to 0x1677fc, class unknown): an array of
   pointers to words at +0 and a word at +712. The class has no RTTI of its own (a jump table at
   0x1b8188 belongs to a later function of the object), so the functions keep address names. */

extern "C" {

/* @implements 0x167270 us f_167270
   WHAT IT DOES: Returns the word the pointer in slot i of the array at the start of the object points to.
   HOW: two loads.
   WAITS: no
   entry: a0 this, a1 slot; exit: v0 the word
   (unreached: nothing in the static map is known to call it as data; its callers are in the unknown class) */
int f_167270(int **self, int i)
{
    return *self[i];
}

/* @implements 0x167284 us f_167284
   WHAT IT DOES: Stores a word through the pointer in slot i of the array at the start of the object.
   HOW: slot load, store.
   WAITS: no
   entry: a0 this, a1 slot, a2 value; exit: none */
void f_167284(int **self, int i, int v)
{
    *self[i] = v;
}

/* @implements 0x167298 us f_167298
   WHAT IT DOES: Returns the word at +712 of the object.
   HOW: one load.
   WAITS: no
   entry: a0 this; exit: v0 the word */
int f_167298(char *self)
{
    return *(int *)(self + 712);
}

/* @implements 0x1672a0 us f_1672a0
   WHAT IT DOES: Sets the word at +712 of the object.
   HOW: one store.
   WAITS: no
   entry: a0 this, a1 value; exit: none */
void f_1672a0(char *self, int v)
{
    *(int *)(self + 712) = v;
}


extern void abort(void);

static unsigned char dwarf_reg_size_table[176];

/* @implements 0x1672a8 us init_dwarf_reg_size_table
   WHAT IT DOES: fills the table of register sizes the unwinder uses when it copies registers:
   every register of this target is 4 bytes.
   HOW: the compiler's own __builtin_init_dwarf_reg_size_table writes the sizes.
   WAITS: no
   entry: nothing; exit: nothing */
void init_dwarf_reg_size_table(void)
{
    __builtin_init_dwarf_reg_size_table(dwarf_reg_size_table);
}

/* @implements 0x167578 us f_167578
   WHAT IT DOES: Size in bytes of a value stored in an exception-table encoding: 0 for "omitted" (0xff),
   otherwise by the low three bits (0 pointer 4, 2 -> 2, 3 -> 4, 4 -> 8), anything else aborts.
   HOW: compare, switch, abort. This is libgcc's size_of_encoded_value (unwind-pe.h).
   WAITS: no
   entry: a0 encoding byte; exit: v0 size */
unsigned f_167578(unsigned char encoding)
{
    if (encoding == 0xff)
        return 0;
    switch (encoding & 7) {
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

}

/* The global operator delete and operator delete[] of libsupc++ (retail 0x152190-0x1521e4 object). */

extern "C" void free(void *);

/* @implements 0x1521a8 us _ZdlPv
   WHAT IT DOES: operator delete(void*): releases the block when the pointer is non-null.
   HOW: calls free (0x125e38) after a null test.
   WAITS: no
   entry: a0 = pointer; exit: nothing */
void operator delete(void *p) throw()
{
    if (p)
        free(p);
}

/* @implements 0x1521c8 us _ZdaPv
   WHAT IT DOES: operator delete[](void*): the array form, same as the scalar form.
   HOW: calls operator delete.
   WAITS: no
   entry: a0 = pointer; exit: nothing */
void operator delete[](void *p) throw()
{
    ::operator delete(p);
}

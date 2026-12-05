/* The global operator delete and operator delete[] of libsupc++ (retail 0x152190-0x1521e4 object). */

extern "C" void free(void *);

namespace std {
class locale {
public:
    class facet {
    public:
        static void _S_create_c_locale(int *&cloc, const char *s, int *old);
        static int *_S_clone_c_locale(int *&cloc);
        static void _S_destroy_c_locale(int *&cloc);
    };
};

/* @implements 0x152190 us _ZNSt6locale5facet18_S_create_c_localeERPiPKcS1_
   WHAT IT DOES: makes the C library's locale object for a facet: this build has none, so it stores null.
   WAITS: no
   entry: a0 = reference to the locale pointer; exit: nothing */
void locale::facet::_S_create_c_locale(int *&cloc, const char *, int *)
{
    cloc = 0;
}

/* @implements 0x152198 us _ZNSt6locale5facet19_S_destroy_c_localeERPi
   WHAT IT DOES: releases the C library's locale object: there is none, so it stores null.
   WAITS: no
   entry: a0 = reference to the locale pointer; exit: nothing */
void locale::facet::_S_destroy_c_locale(int *&cloc)
{
    cloc = 0;
}

/* @implements 0x1521a0 us _ZNSt6locale5facet17_S_clone_c_localeERPi
   WHAT IT DOES: copies the C library's locale object: there is none, so it answers null.
   WAITS: no
   entry: a0 = reference to the locale pointer; exit: v0 = null */
int *locale::facet::_S_clone_c_locale(int *&)
{
    return 0;
}
}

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

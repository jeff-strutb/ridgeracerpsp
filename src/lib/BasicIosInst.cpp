/* libstdc++ 3.3.3 std::basic_ios<char> (retail 0x158bf8 to 0x15988c, object 428): the stream
   state base class, written as the whole-class instantiation through the toolchain's own <ios>.
   Only the members the library fingerprints do not name are tagged here. */

#define _IN_GCC_LIB
#include <ios>

/* @implements 0x158cb4 us _ZNKSt9basic_iosIcSt11char_traitsIcEE7rdstateEv
   WHAT IT DOES: basic_ios::rdstate: the stream state bits.
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158d00 us _ZNKSt9basic_iosIcSt11char_traitsIcEE10exceptionsEv
   WHAT IT DOES: basic_ios::exceptions: the exception mask.
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158cbc us _ZNKSt9basic_iosIcSt11char_traitsIcEE4failEv
   WHAT IT DOES: basic_ios::fail: failbit or badbit set.
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158ce8 us _ZNKSt9basic_iosIcSt11char_traitsIcEEntEv
   WHAT IT DOES: basic_ios::operator!: true when the stream has failed.
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158ccc us _ZNKSt9basic_iosIcSt11char_traitsIcEEcvPvEv
   WHAT IT DOES: basic_ios::operator void*: null when the stream has failed.
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158eec us _ZNSt9basic_iosIcSt11char_traitsIcEED2Ev
   WHAT IT DOES: basic_ios destructor (base object).
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158f14 us _ZNSt9basic_iosIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: basic_ios destructor (complete object).
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158f3c us _ZNSt9basic_iosIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: basic_ios deleting destructor.
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158dfc us _ZNSt9basic_iosIcSt11char_traitsIcEEC2EPSt15basic_streambufIcS1_E
   WHAT IT DOES: basic_ios constructor from a stream buffer (base object).
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x158e74 us _ZNSt9basic_iosIcSt11char_traitsIcEEC1EPSt15basic_streambufIcS1_E
   WHAT IT DOES: the same constructor (complete object).
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x159474 us _ZNSt9basic_iosIcSt11char_traitsIcEEC2Ev
   WHAT IT DOES: basic_ios default constructor (base object).
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */
/* @implements 0x1594a8 us _ZNSt9basic_iosIcSt11char_traitsIcEEC1Ev
   WHAT IT DOES: basic_ios default constructor (complete object).
   HOW: the library template body from the compiler's own <ios>, instantiated whole.
   WAITS: no */

/* The start-up object of <iostream>'s `static ios_base::Init __ioinit;` at D_2912f8 (this object
   carries its own copy): constructed by f_131e60 when the program starts, destroyed by f_131ee4
   when it ends. */
extern char D_2912f8[];
extern "C" void f_131e60(void *obj);
extern "C" void f_131ee4(void *obj);

static void ios_init_static_initialization(int initialize_p, int priority) __asm__("ios_init_sinit_158bf8");

/* @implements 0x158bf8 us ios_init_sinit_158bf8
   WHAT IT DOES: constructs or destroys the static ios_base::Init object at D_2912f8.
   HOW: acts only for priority 0xffff: initialize_p 1 runs the constructor, 0 the destructor.
   WAITS: no
   entry: a0 = initialize_p, a1 = priority; exit: none */
static void ios_init_static_initialization(int initialize_p, int priority)
{
    if (priority == 0xffff && initialize_p == 1)
        f_131e60(D_2912f8);
    if (priority == 0xffff && initialize_p == 0)
        f_131ee4(D_2912f8);
}

/* @implements 0x158c74 us ios_init_ctor_entry
   WHAT IT DOES: the global constructor entry (.ctors): runs the static initialisation.
   WAITS: no */
extern "C" void ios_init_ctor_entry(void)
{
    ios_init_static_initialization(1, 0xffff);
}

/* @implements 0x158c94 us ios_init_dtor_entry
   WHAT IT DOES: the global destructor entry (.dtors): runs the static destruction.
   WAITS: no */
extern "C" void ios_init_dtor_entry(void)
{
    ios_init_static_initialization(0, 0xffff);
}

namespace std {
template class basic_ios<char>;
}

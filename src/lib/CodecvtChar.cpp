/* libstdc++ 3.3.3 codecvt.cc: the required specialization codecvt<char, char, mbstate_t>
   (retail 0x154598 to 0x154734, objects 421-422): constructor, destructors, the seven
   do_* conversions (a no-op, since char to char needs none), and the static locale::id. */

#define _IN_GCC_LIB
#include <locale>

namespace std {
  locale::id codecvt<char, char, mbstate_t>::id;

/* @implements 0x154598 us _ZNSt7codecvtIcc9mbstate_tEC2Ej
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: constructor (base object).
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
/* @implements 0x1545c8 us _ZNSt7codecvtIcc9mbstate_tEC1Ej
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: constructor (complete object).
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  codecvt<char, char, mbstate_t>::codecvt(size_t __refs)
  : __codecvt_abstract_base<char, char, mbstate_t>(__refs) { }

/* @implements 0x1545f8 us _ZNSt7codecvtIcc9mbstate_tED2Ev
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: destructor (base object).
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
/* @implements 0x154620 us _ZNSt7codecvtIcc9mbstate_tED1Ev
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: destructor (complete object).
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
/* @implements 0x154648 us _ZNSt7codecvtIcc9mbstate_tED0Ev
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: deleting destructor.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  codecvt<char, char, mbstate_t>::~codecvt() { }

/* @implements 0x154680 us _ZNKSt7codecvtIcc9mbstate_tE6do_outERS0_PKcS4_RS4_PcS6_RS6_
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_out: no conversion, copies the pointers, returns noconv.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  codecvt_base::result
  codecvt<char, char, mbstate_t>::do_out(state_type&, const intern_type* __from,
          const intern_type*, const intern_type*& __from_next,
          extern_type* __to, extern_type*, extern_type*& __to_next) const
  {
    __from_next = __from;
    __to_next = __to;
    return noconv;
  }

/* @implements 0x154690 us _ZNKSt7codecvtIcc9mbstate_tE10do_unshiftERS0_PcS3_RS3_
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_unshift: returns noconv.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  codecvt_base::result
  codecvt<char, char, mbstate_t>::do_unshift(state_type&, extern_type* __to,
          extern_type*, extern_type*& __to_next) const
  {
    __to_next = __to;
    return noconv;
  }

/* @implements 0x15469c us _ZNKSt7codecvtIcc9mbstate_tE5do_inERS0_PKcS4_RS4_PcS6_RS6_
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_in: no conversion, copies the pointers, returns noconv.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  codecvt_base::result
  codecvt<char, char, mbstate_t>::do_in(state_type&, const extern_type* __from,
          const extern_type*, const extern_type*& __from_next,
          intern_type* __to, intern_type*, intern_type*& __to_next) const
  {
    __from_next = __from;
    __to_next = __to;
    return noconv;
  }

/* @implements 0x1546ac us _ZNKSt7codecvtIcc9mbstate_tE11do_encodingEv
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_encoding: 1.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  int codecvt<char, char, mbstate_t>::do_encoding() const throw()
  { return 1; }

/* @implements 0x1546b4 us _ZNKSt7codecvtIcc9mbstate_tE16do_always_noconvEv
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_always_noconv: true.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  bool codecvt<char, char, mbstate_t>::do_always_noconv() const throw()
  { return true; }

/* @implements 0x1546bc us _ZNKSt7codecvtIcc9mbstate_tE9do_lengthERKS0_PKcS5_j
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_length: min(end - from, max).
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  int codecvt<char, char, mbstate_t>::do_length(const state_type&, const extern_type* __from,
          const extern_type* __end, size_t __max) const
  { return std::min(__max, static_cast<size_t>(__end - __from)); }

/* @implements 0x1546e8 us _ZNKSt7codecvtIcc9mbstate_tE13do_max_lengthEv
   WHAT IT DOES: libstdc++ 3.3.3 codecvt.cc, codecvt<char, char, mbstate_t>: do_max_length: 1.
   HOW: the library's own source through the toolchain's <locale>.
   WAITS: no
   entry: this in a0, see the library; exit: see the library */
  int codecvt<char, char, mbstate_t>::do_max_length() const throw()
  { return 1; }
}

/* @implements 0x1546f0 us _Z41__static_initialization_and_destruction_0ii
   WHAT IT DOES: static initialisation of codecvt<char, char, mbstate_t>::id.
   HOW: for priority 0xffff and initialize_p 1, runs locale::id's (empty) constructor on it.
   WAITS: no
   entry: a0 = initialize_p, a1 = priority; exit: none */

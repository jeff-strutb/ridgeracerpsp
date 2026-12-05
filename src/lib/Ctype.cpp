/* libstdc++ 3.3.3 ctype.cc: the char specialization of std::ctype, written from the library's
   source through the toolchain's own <locale> and the PSP port's ctype_noninline.h. */

#define _IN_GCC_LIB
#include <locale>
#include <cstring>

/* @implements 0x154754 us _ZNSt5ctypeIcE13classic_tableEv */
/* @implements 0x154760 us _ZNSt5ctypeIcEC2EPiPKcbj */
/* @implements 0x1547e4 us _ZNSt5ctypeIcEC1EPiPKcbj */
/* @implements 0x154868 us _ZNSt5ctypeIcEC2EPKcbj */
/* @implements 0x1548ec us _ZNSt5ctypeIcEC1EPKcbj */
/* @implements 0x154970 us _ZNKSt5ctypeIcE10do_toupperEc */
/* @implements 0x1549a0 us _ZNKSt5ctypeIcE10do_toupperEPcPKc */
/* @implements 0x154a14 us _ZNKSt5ctypeIcE10do_tolowerEc */
/* @implements 0x154a44 us _ZNKSt5ctypeIcE10do_tolowerEPcPKc */
/* @implements 0x154ab8 us _ZSt9use_facetISt5ctypeIcEERKT_RKSt6locale */
/* @implements 0x154b44 us _ZNSt5ctypeIcED2Ev */
/* @implements 0x154bd4 us _ZNSt5ctypeIcED1Ev */
/* @implements 0x154c64 us _ZNSt5ctypeIcED0Ev */
/* @implements 0x154cfc us _ZNKSt5ctypeIcE5do_isEcc */
/* @implements 0x154d04 us _ZNKSt5ctypeIcE5do_isEPKcS2_Pc */
/* @implements 0x154d0c us _ZNKSt5ctypeIcE10do_scan_isEcPKcS2_ */
/* @implements 0x154d14 us _ZNKSt5ctypeIcE11do_scan_notEcPKcS2_ */
/* @implements 0x154d1c us _ZNKSt5ctypeIcE8do_widenEc */
/* @implements 0x154d24 us _ZNKSt5ctypeIcE8do_widenEPKcS2_Pc */
/* @implements 0x154d54 us _ZNKSt5ctypeIcE9do_narrowEcc */
/* @implements 0x154d5c us _ZNKSt5ctypeIcE9do_narrowEPKcS2_cPc */
/* @implements 0x154d8c us _Z41__static_initialization_and_destruction_0ii */
/* @implements 0x154dd0 us _GLOBAL__I__ZNSt5ctypeIcE13classic_tableEv */

namespace std {

#include <bits/ctype_noninline.h>

const size_t ctype<char>::table_size;

locale::id ctype<char>::id;

template <>
const ctype<char> &use_facet<ctype<char> >(const locale &__loc)
{
    size_t __i = ctype<char>::id._M_id();
    const locale::_Impl *__tmp = __loc._M_impl;
    return static_cast<const ctype<char> &>(*(__tmp->_M_facets[__i]));
}

ctype<char>::~ctype()
{
    _S_destroy_c_locale(_M_c_locale_ctype);
    if (_M_del)
        delete[] this->table();
}

// These virtual members are never called through ctype<char>; they are placeholders.
bool ctype<char>::do_is(mask, char_type) const { return false; }

const char *ctype<char>::do_is(const char *__lo, const char *, mask *) const { return __lo; }

const char *ctype<char>::do_scan_is(mask, const char *__lo, const char *) const { return __lo; }

const char *ctype<char>::do_scan_not(mask, const char *__lo, const char *) const { return __lo; }

char ctype<char>::do_widen(char __c) const { return __c; }

const char *ctype<char>::do_widen(const char *__lo, const char *__hi, char *__dest) const
{
    memcpy(__dest, __lo, __hi - __lo);
    return __hi;
}

char ctype<char>::do_narrow(char_type __c, char) const { return __c; }

const char *ctype<char>::do_narrow(const char *__lo, const char *__hi, char, char *__dest) const
{
    memcpy(__dest, __lo, __hi - __lo);
    return __hi;
}

}

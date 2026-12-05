/* libstdc++ 3.3.3 string-inst.cc: the explicit instantiation of std::string. This file carries the
   members the library fingerprints identify (retail 0x14d318 to 0x151460), the same whole-class
   instantiation as StdString.cpp, which carries the members the program itself used. */
#define _IN_GCC_LIB
#include <string>

template class std::basic_string<char>;

/* The template members the program's own code used. They are not part of the class
   instantiation, so they are named here: the iterator range constructors over the four
   iterator kinds, and the _M_replace they reach. */
typedef std::string S;
template S::basic_string(char*, char*, const std::allocator<char>&);
template S::basic_string(const char*, const char*, const std::allocator<char>&);
template S::basic_string(S::iterator, S::iterator, const std::allocator<char>&);
template S::basic_string(S::const_iterator, S::const_iterator, const std::allocator<char>&);
template S& S::_M_replace<S::iterator>(S::iterator, S::iterator, S::iterator, S::iterator, std::input_iterator_tag);
template S& S::_M_replace<S::const_iterator>(S::iterator, S::iterator, S::const_iterator, S::const_iterator, std::input_iterator_tag);
template S& S::_M_replace<char*>(S::iterator, S::iterator, char*, char*, std::input_iterator_tag);
template S& S::_M_replace<const char*>(S::iterator, S::iterator, const char*, const char*, std::input_iterator_tag);
template S& S::_M_replace_safe<S::iterator>(S::iterator, S::iterator, S::iterator, S::iterator);
template S& S::_M_replace_safe<S::const_iterator>(S::iterator, S::iterator, S::const_iterator, S::const_iterator);
template S& S::_M_replace_safe<char*>(S::iterator, S::iterator, char*, char*);
template S& S::_M_replace_safe<const char*>(S::iterator, S::iterator, const char*, const char*);

/* The two iterator equality tests the program's code left out of line. */
template bool __gnu_cxx::operator==<char*, const char*, S>(const __gnu_cxx::__normal_iterator<char*, S>&, const __gnu_cxx::__normal_iterator<const char*, S>&);
template bool __gnu_cxx::operator==<char*, S>(const __gnu_cxx::__normal_iterator<char*, S>&, const __gnu_cxx::__normal_iterator<char*, S>&);

template S std::operator+ <char, std::char_traits<char>, std::allocator<char> >(const char *, const S &);
template S std::operator+ <char, std::char_traits<char>, std::allocator<char> >(char, const S &);
template S std::operator+ <char, std::char_traits<char>, std::allocator<char> >(const S &, const S &);

template void std::__destroy_aux<S *>(S *, S *, __false_type);

/* @implements 0x14d318 us _ZNSs7_M_dataEPc */
/* @implements 0x14d324 us _ZNKSs6_M_repEv */
/* @implements 0x14d354 us _ZNKSs4_Rep12_M_is_leakedEv */
/* @implements 0x14d360 us _ZNSs7_M_leakEv */
/* @implements 0x14d394 us _ZNKSs8_M_checkEj */
/* @implements 0x14d4b8 us _ZNKSs8capacityEv */
/* @implements 0x14d4c4 us _ZNKSs4_Rep12_M_is_sharedEv */
/* @implements 0x14d4e0 us _ZNSs4_Rep10_M_disposeERKSaIcE */
/* @implements 0x14d6f8 us _ZNSs4_Rep13_M_set_leakedEv */
/* @implements 0x14d770 us _ZNSs4_Rep10_M_refcopyEv */
/* @implements 0x14d7cc us _ZNSsC2Ev */
/* @implements 0x14d844 us _ZNSsC1Ev */
/* @implements 0x14d918 us _ZNSs4_Rep7_M_grabERKSaIcES2_ */
/* @implements 0x14e034 us _ZNSs6assignEjc */
/* @implements 0x14e0f8 us _ZNSs5beginEv */
/* @implements 0x14e128 us _ZNSs3endEv */
/* @implements 0x14e234 us _ZNKSs8max_sizeEv */
/* @implements 0x14e2b8 us _ZNSs5eraseEjj */
/* @implements 0x14e340 us _ZNSs6resizeEjc */
/* @implements 0x14e548 us _ZNSs5clearEv */
/* @implements 0x14e570 us _ZNKSs5emptyEv */
/* @implements 0x14e580 us _ZNKSsixEj */
/* @implements 0x14e58c us _ZNSsixEj */
/* @implements 0x14e5c4 us _ZNKSs2atEj */
/* @implements 0x14e61c us _ZNSs2atEj */
/* @implements 0x14e724 us _ZNSspLEc */
/* @implements 0x14e748 us _ZNSs6appendERKSs */
/* @implements 0x14e8f4 us _ZNSs6appendEPKcj */
/* @implements 0x14e988 us _ZNSs6appendEjc */
/* @implements 0x14ea78 us _ZNSs6assignERKSs */
/* @implements 0x14ebe4 us _ZNSs6assignEPKcj */
/* @implements 0x14ecf8 us _ZNSs6insertEN9__gnu_cxx17__normal_iteratorIPcSsEEjc */
/* @implements 0x14ed20 us _ZNSs6insertEjRKSs */
/* @implements 0x14edec us _ZNSs6insertEjPKcj */
/* @implements 0x14ef58 us _ZNSs6insertEjPKc */
/* @implements 0x14efac us _ZNSs6insertEjjc */
/* @implements 0x14f004 us _ZNSs6insertEN9__gnu_cxx17__normal_iteratorIPcSsEEc */
/* @implements 0x14f080 us _ZNSs5eraseEN9__gnu_cxx17__normal_iteratorIPcSsEE */
/* @implements 0x14f0e4 us _ZNSs5eraseEN9__gnu_cxx17__normal_iteratorIPcSsEES2_ */
/* @implements 0x14f3e8 us _ZNSs7replaceEjjjc */
/* @implements 0x14f470 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_PKcj */
/* @implements 0x14f568 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_jc */
/* @implements 0x14f798 us _ZNSs12_S_constructEjcRKSaIcE */
/* @implements 0x14f954 us _ZNSs4swapERSs */
/* @implements 0x14f990 us _ZNKSs5c_strEv */
/* @implements 0x14f9b8 us _ZNKSs4findEPKcjj */
/* @implements 0x14fb44 us _ZNKSs5rfindEPKcjj */
/* @implements 0x14fcc4 us _ZNKSs13find_first_ofEPKcjj */
/* @implements 0x14fdf4 us _ZNKSs12find_last_ofEPKcjj */
/* @implements 0x14ff28 us _ZNKSs17find_first_not_ofEPKcjj */
/* @implements 0x15000c us _ZNKSs17find_first_not_ofEcj */
/* @implements 0x150080 us _ZNKSs16find_last_not_ofEPKcjj */
/* @implements 0x1501c8 us _ZNKSs6substrEjj */
/* @implements 0x15067c us _ZNSs4_RepixEj */
/* @implements 0x150688 us _ZNSs4_Rep9_S_createEjRKSaIcE */
/* @implements 0x15075c us _ZNSs4_Rep10_M_destroyERKSaIcE */
/* @draft 0x15083c us _ZStplIcSt11char_traitsIcESaIcEESbIT_T0_T1_EPKS3_RKS6_
   Bytes match; the one relocation (its replace call) names the const char* overload of replace, which the compiler places at 0x14e240 (tagged so in StdString.cpp) but retail calls 0x14f630. Retail 0x14e240 is the iterator overload (erase calls it). StdString.cpp's tag naming 0x14e240 as the const char* overload needs swapping with 0x14f630 (unknown, untagged), by the callers' evidence. */
/* @implements 0x150900 us _ZStplIcSt11char_traitsIcESaIcEESbIT_T0_T1_ES3_RKS6_ */
/* @implements 0x150984 us _ZStplIcSt11char_traitsIcESaIcEESbIT_T0_T1_ERKS6_S8_ */
/* @implements 0x151460 us _ZSt13__destroy_auxIPSsEvT_S1_12__false_type */

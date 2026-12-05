/* libstdc++ 3.3.3 ostream-inst.cc: the explicit instantiation of std::basic_ostream<char> and its
   free operators (retail 0x1499d8 to 0x14b934), from the toolchain's <ostream>. */

#define _IN_GCC_LIB
#include <ostream>

/* @implements 0x1499d8 us _ZNSoC2EPSt15basic_streambufIcSt11char_traitsIcEE */
/* @implements 0x149a24 us _ZNSoC1EPSt15basic_streambufIcSt11char_traitsIcEE */
/* @implements 0x149aa4 us _ZNSoD2Ev */
/* @implements 0x149ac0 us _ZNSoD1Ev */
/* @implements 0x149b1c us _ZNSoD0Ev */
/* @implements 0x149d68 us _ZNSolsEl */
/* @implements 0x14a074 us _ZNSolsEm */
/* @implements 0x14a21c us _ZNSolsEb */
/* @implements 0x14a3c8 us _ZNSolsEs */
/* @implements 0x14a420 us _ZNSolsEt */
/* @implements 0x14a43c us _ZNSolsEi */
/* @implements 0x14a4ac us _ZNSolsEx */
/* @implements 0x14a6d0 us _ZNSolsEy */
/* @implements 0x14a888 us _ZNSolsEd */
/* @implements 0x14aa40 us _ZNSolsEf */
/* @implements 0x14aa74 us _ZNSolsEe */
/* @implements 0x14ac2c us _ZNSolsEPKv */
/* @implements 0x14add4 us _ZNSolsEPSt15basic_streambufIcSt11char_traitsIcEE */
/* @implements 0x14aee0 us _ZNSo3putEc */
/* @implements 0x14afe4 us _ZNSo5writeEPKci */
/* @implements 0x14b0f0 us _ZNSo5flushEv */
/* @implements 0x14b1cc us _ZNSo5tellpEv */
/* @implements 0x14b2fc us _ZNSo5seekpESt4fposI9mbstate_tE */
/* @implements 0x14b478 us _ZNSo5seekpElSt12_Ios_Seekdir */
/* @implements 0x14b6e0 us _ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_ */
/* @implements 0x14b760 us _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_c */
/* @implements 0x14b934 us _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc */
/* @implements 0x149af8 us _ZTv0_n12_NSoD1Ev */
/* @implements 0x149b64 us _ZTv0_n12_NSoD0Ev */
/* @implements 0x149b88 us _ZNSolsEPFRSoS_E */
/* @implements 0x149ba4 us _ZNSolsEPFRSt9basic_iosIcSt11char_traitsIcEES3_E */
/* @implements 0x149bd8 us _ZNSolsEPFRSt8ios_baseS0_E */
/* @implements 0x149c10 us _ZNSo6sentryD2Ev */
/* @implements 0x149cb8 us _ZNSo6sentryD1Ev */
/* @implements 0x149d60 us _ZNSo6sentrycvbEv */
/* @implements 0x14b5a8 us _ZNSo6sentryC2ERSo */
/* @implements 0x14b644 us _ZNSo6sentryC1ERSo */

namespace std {
template class basic_ostream<char>;
template ostream &endl(ostream &);
template ostream &operator<<(ostream &, char);
template ostream &operator<<(ostream &, const char *);
}

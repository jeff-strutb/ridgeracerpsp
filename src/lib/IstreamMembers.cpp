/* libstdc++ 3.3.3 istream-inst.cc: the explicit instantiation of std::basic_istream<char> and its
   free operators. This file carries the members the library fingerprints identify (retail
   0x13253c to 0x1353e8); IstreamInst.cpp has the same instantiation and the members the program used. */

#define _IN_GCC_LIB
#include <istream>
#include <iomanip>

/* @implements 0x13253c us _ZNSiC2EPSt15basic_streambufIcSt11char_traitsIcEE */
/* @implements 0x132598 us _ZNSiC1EPSt15basic_streambufIcSt11char_traitsIcEE */
/* @implements 0x13261c us _ZNSiD2Ev */
/* @implements 0x13263c us _ZNSiD1Ev */
/* @implements 0x13269c us _ZNSiD0Ev */
/* @implements 0x13279c us _ZNSirsERb */
/* @implements 0x1328e8 us _ZNSirsERs */
/* @implements 0x132a74 us _ZNSirsERt */
/* @implements 0x132bc0 us _ZNSirsERi */
/* @implements 0x132d50 us _ZNSirsERj */
/* @implements 0x132e9c us _ZNSirsERl */
/* @implements 0x132fe8 us _ZNSirsERm */
/* @implements 0x133134 us _ZNSirsERx */
/* @implements 0x133280 us _ZNSirsERy */
/* @implements 0x1333cc us _ZNSirsERf */
/* @implements 0x133518 us _ZNSirsERd */
/* @implements 0x133664 us _ZNSirsERe */
/* @implements 0x1337b0 us _ZNSirsERPv */
/* @implements 0x1338fc us _ZNSirsEPSt15basic_streambufIcSt11char_traitsIcEE */
/* @implements 0x134454 us _ZNSi4peekEv */
/* @implements 0x134580 us _ZNSi4readEPci */
/* @implements 0x13481c us _ZNSi7putbackEc */
/* @implements 0x13491c us _ZNSi5ungetEv */
/* @implements 0x134a0c us _ZNSi4syncEv */
/* @implements 0x134b10 us _ZNSi5tellgEv */
/* @implements 0x134c40 us _ZNSi5seekgESt4fposI9mbstate_tE */
/* @implements 0x134dbc us _ZNSi5seekgElSt12_Ios_Seekdir */
/* @implements 0x1352bc us _ZSt2wsIcSt11char_traitsIcEERSt13basic_istreamIT_T0_ES6_ */
/* @implements 0x1353e8 us _ZStrsIcSt11char_traitsIcEERSt13basic_istreamIT_T0_ES6_RS3_ */

namespace std {
template class basic_istream<char>;
template istream &operator>>(istream &, char *);
template istream &ws(istream &);
template istream &operator>>(istream &, _Setfill<char>);
template istream &operator>>(istream &, char &);
template istream &operator>>(istream &, unsigned char &);
template istream &operator>>(istream &, signed char &);
template istream &operator>>(istream &, unsigned char *);
template istream &operator>>(istream &, signed char *);
}

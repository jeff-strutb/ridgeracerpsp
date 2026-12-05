/* libstdc++ 3.3.3 locale-inst.cc: the same char facet instantiations as LocaleInst.cpp, carrying
   the members the library fingerprints identify (retail 0x137964 to 0x147880). */

#define _IN_GCC_LIB
#include <locale>
#include <istream>
#include <ostream>
namespace std {
  template class moneypunct<char, false>;
  template class moneypunct<char, true>;
  template class moneypunct_byname<char, false>;
  template class moneypunct_byname<char, true>;
  template class money_get<char, istreambuf_iterator<char> >;
  template class money_put<char, ostreambuf_iterator<char> >;
  template class numpunct<char>;
  template class __locale_cache<numpunct<char> >;
  template class numpunct_byname<char>;
  template class num_get<char, istreambuf_iterator<char> >;
  template class num_put<char, ostreambuf_iterator<char> >;
  template class __timepunct<char>;
  template class time_put<char, ostreambuf_iterator<char> >;
  template class time_put_byname<char, ostreambuf_iterator<char> >;
  template class time_get<char, istreambuf_iterator<char> >;
  template class time_get_byname<char, istreambuf_iterator<char> >;
  template class messages<char>;
  template class messages_byname<char>;
  template class ctype_byname<char>;
  template class codecvt_byname<char, char, mbstate_t>;
  template class collate<char>;
  template class collate_byname<char>;
  template const codecvt<char,char,mbstate_t>& use_facet<codecvt<char,char,mbstate_t> >(const locale&);
  template const collate<char>& use_facet<collate<char> >(const locale&);
  template const numpunct<char>& use_facet<numpunct<char> >(const locale&);
  template const num_put<char,ostreambuf_iterator<char> >& use_facet<num_put<char,ostreambuf_iterator<char> > >(const locale&);
  template const num_get<char,istreambuf_iterator<char> >& use_facet<num_get<char,istreambuf_iterator<char> > >(const locale&);
  template const moneypunct<char,true>& use_facet<moneypunct<char,true> >(const locale&);
  template const moneypunct<char,false>& use_facet<moneypunct<char,false> >(const locale&);
  template const money_put<char,ostreambuf_iterator<char> >& use_facet<money_put<char,ostreambuf_iterator<char> > >(const locale&);
  template const money_get<char,istreambuf_iterator<char> >& use_facet<money_get<char,istreambuf_iterator<char> > >(const locale&);
  template const __timepunct<char>& use_facet<__timepunct<char> >(const locale&);
  template const time_put<char,ostreambuf_iterator<char> >& use_facet<time_put<char,ostreambuf_iterator<char> > >(const locale&);
  template const time_get<char,istreambuf_iterator<char> >& use_facet<time_get<char,istreambuf_iterator<char> > >(const locale&);
  template const messages<char>& use_facet<messages<char> >(const locale&);
  template bool has_facet<ctype<char> >(const locale&);
  template bool has_facet<codecvt<char,char,mbstate_t> >(const locale&);
  template bool has_facet<collate<char> >(const locale&);
  template bool has_facet<numpunct<char> >(const locale&);
  template bool has_facet<num_put<char,ostreambuf_iterator<char> > >(const locale&);
  template bool has_facet<num_get<char,istreambuf_iterator<char> > >(const locale&);
  template bool has_facet<moneypunct<char,false> >(const locale&);
  template bool has_facet<money_put<char,ostreambuf_iterator<char> > >(const locale&);
  template bool has_facet<money_get<char,istreambuf_iterator<char> > >(const locale&);
  template bool has_facet<__timepunct<char> >(const locale&);
  template bool has_facet<time_put<char,ostreambuf_iterator<char> > >(const locale&);
  template bool has_facet<time_get<char,istreambuf_iterator<char> > >(const locale&);
  template bool has_facet<messages<char> >(const locale&);
}

/* @implements 0x137964 us _Z41__static_initialization_and_destruction_0ii */
/* @implements 0x138ef0 us _ZNKSt9money_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_bRSt8ios_baseRSt12_Ios_IostateRe */
/* @implements 0x138f4c us _ZNKSt9money_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_bRSt8ios_baseRSt12_Ios_IostateRSs */
/* @implements 0x139030 us _ZNKSt9money_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE6do_getES3_S3_bRSt8ios_baseRSt12_Ios_IostateRe */
/* @implements 0x13a22c us _ZNKSt9money_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_bRSt8ios_basece */
/* @implements 0x13a268 us _ZNKSt9money_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_bRSt8ios_basecRKSs */
/* @implements 0x13a32c us _ZNKSt9money_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_bRSt8ios_basece */
/* @implements 0x13a53c us _ZNKSt9money_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_bRSt8ios_basecRKSs */
/* @implements 0x13b69c us _ZNKSt8numpunctIcE16do_decimal_pointEv */
/* @implements 0x13b6c8 us _ZNKSt8numpunctIcE16do_thousands_sepEv */
/* @implements 0x13b7c4 us _ZNKSt8numpunctIcE11do_groupingEv */
/* @draft 0x13b82c us _ZNSt14__locale_cacheISt8numpunctIcEEC2ERKSt6locale
   Not exact: retail's C2 has numpunct::grouping() inlined (984 bytes) while its C1 at 0x13bc04 calls it out of line (960, exact here). Both clones of one source ctor, so the difference is the inliner's state when each was expanded (callee body still available or already emitted). Which source order or instantiation order reproduces that state is not named. */
/* @implements 0x13bc04 us _ZNSt14__locale_cacheISt8numpunctIcEEC1ERKSt6locale */
/* @implements 0x13c224 us _ZNSt14__locale_cacheISt8numpunctIcEED0Ev */
/* @implements 0x13c610 us _ZNSt15numpunct_bynameIcED0Ev */
/* @implements 0x13c6d0 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_RSt8ios_baseRSt12_Ios_IostateRb */
/* @implements 0x13c910 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_RSt8ios_baseRSt12_Ios_IostateRy */
/* @implements 0x13c970 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_RSt8ios_baseRSt12_Ios_IostateRf */
/* @implements 0x13c9d0 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_RSt8ios_baseRSt12_Ios_IostateRd */
/* @implements 0x13ca30 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_RSt8ios_baseRSt12_Ios_IostateRe */
/* @implements 0x13ca90 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE3getES3_S3_RSt8ios_baseRSt12_Ios_IostateRPv */
/* @implements 0x13cb78 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE16_M_extract_floatES3_S3_RSt8ios_baseRSt12_Ios_IostateRSs */
/* @implements 0x13dd30 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE6do_getES3_S3_RSt8ios_baseRSt12_Ios_IostateRb */
/* @implements 0x13e4bc us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE6do_getES3_S3_RSt8ios_baseRSt12_Ios_IostateRt */
/* @implements 0x13e6e4 us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE6do_getES3_S3_RSt8ios_baseRSt12_Ios_IostateRj */
/* @implements 0x13f4fc us _ZNKSt7num_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE6do_getES3_S3_RSt8ios_baseRSt12_Ios_IostateRPv */
/* @implements 0x13f790 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecb */
/* @implements 0x13f7cc us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecl */
/* @implements 0x13f814 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecm */
/* @implements 0x13f85c us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecx */
/* @implements 0x13f8a4 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecy */
/* @implements 0x13f8ec us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecd */
/* @implements 0x13f934 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basece */
/* @implements 0x13f97c us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecPKv */
/* @implements 0x13f9c4 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE14_M_group_floatERKSscPKcPcS9_Ri */
/* @implements 0x13fa98 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE12_M_group_intERKSscRSt8ios_basePcS9_Ri */
/* @implements 0x13fb84 us _ZNSt5__padIcSt11char_traitsIcEE6_S_padERSt8ios_basecPcPKciib */
/* @implements 0x13fd88 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6_M_padEciRSt8ios_basePcPKcRi */
/* @implements 0x1400c0 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE12_M_widen_intES3_RSt8ios_basecPci */
/* @implements 0x140370 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE9_M_insertES3_RSt8ios_basecPKci */
/* @implements 0x140504 us _ZSt11__use_cacheISt8numpunctIcEERKSt14__locale_cacheIT_ERKSt6locale */
/* @draft 0x140610 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_RSt8ios_basecb
   Not exact: retail inlines __use_cache<numpunct<char> > (908 bytes); ours calls it out of line (716), because our compile emits __use_cache after every user while retail has it at 0x140504, between _M_insert and this function. Same inliner-state cause as the C2 constructor above; the emission order that reproduces it is not named. */
/* @implements 0x140a9c us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_RSt8ios_basecd */
/* @implements 0x140ae8 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_RSt8ios_basece */
/* @implements 0x140b34 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_RSt8ios_basecPKv */
/* @implements 0x140bf4 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE14_M_convert_intIlEES3_S3_RSt8ios_basecT_ */
/* @implements 0x140e60 us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE14_M_convert_intImEES3_S3_RSt8ios_basecT_ */
/* @implements 0x1410bc us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE14_M_convert_intIxEES3_S3_RSt8ios_basecT_ */
/* @implements 0x14133c us _ZNKSt7num_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE14_M_convert_intIyEES3_S3_RSt8ios_basecT_ */
/* @implements 0x1421d8 us _ZNKSt11__timepunctIcE15_M_date_formatsEPPKc */
/* @implements 0x1421ec us _ZNKSt11__timepunctIcE15_M_time_formatsEPPKc */
/* @implements 0x142200 us _ZNKSt11__timepunctIcE7_M_ampmEPPKc */
/* @implements 0x142214 us _ZNKSt11__timepunctIcE20_M_date_time_formatsEPPKc */
/* @implements 0x142228 us _ZNKSt11__timepunctIcE7_M_daysEPPKc */
/* @implements 0x142264 us _ZNKSt11__timepunctIcE19_M_days_abbreviatedEPPKc */
/* @implements 0x1422a0 us _ZNKSt11__timepunctIcE9_M_monthsEPPKc */
/* @implements 0x142304 us _ZNKSt11__timepunctIcE21_M_months_abbreviatedEPPKc */
/* @implements 0x142468 us _ZNSt11__timepunctIcED0Ev */
/* @implements 0x142550 us _ZNKSt8time_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecPK2tmPKcSB_ */
/* @implements 0x142728 us _ZNKSt8time_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE3putES3_RSt8ios_basecPK2tmcc */
/* @implements 0x1427f0 us _ZNKSt8time_putIcSt19ostreambuf_iteratorIcSt11char_traitsIcEEE6do_putES3_RSt8ios_basecPK2tmcc */
/* @implements 0x143074 us _ZNKSt8time_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE14do_get_weekdayES3_S3_RSt8ios_baseRSt12_Ios_IostateP2tm */
/* @implements 0x14335c us _ZNKSt8time_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE16do_get_monthnameES3_S3_RSt8ios_baseRSt12_Ios_IostateP2tm */
/* @implements 0x143a00 us _ZNKSt8time_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE14_M_extract_numERS3_S5_RiiijRKSt5ctypeIcERSt12_Ios_Iostate */
/* @implements 0x143fdc us _ZNKSt8time_getIcSt19istreambuf_iteratorIcSt11char_traitsIcEEE21_M_extract_via_formatERS3_S5_RSt8ios_baseRSt12_Ios_IostateP2tmPKc */
/* @implements 0x1449b8 us _ZNKSt8messagesIcE5closeEi */
/* @implements 0x144afc us _ZNKSt8messagesIcE18_M_convert_to_charERKSs */
/* @implements 0x14500c us _ZNKSt7collateIcE4hashEPKcS2_ */
/* @implements 0x145140 us _ZNKSt7collateIcE10do_compareEPKcS2_S2_S2_ */
/* @implements 0x145560 us _ZNKSt7collateIcE12do_transformEPKcS2_ */
/* @implements 0x145800 us _ZNKSt7collateIcE7do_hashEPKcS2_ */
/* @implements 0x146d4c us _ZSt14__add_groupingIcEPT_S1_S0_PKcS3_PKS0_S5_ */
/* @implements 0x147880 us _ZNKSt19istreambuf_iteratorIcSt11char_traitsIcEE6_M_getEv */

/* libstdc++ 3.3.3 streambuf-inst.cc: the explicit instantiation of std::basic_streambuf<char>
   (retail 0x14c4e8 to 0x14d1f0) and __copy_streambufs, from the toolchain's <streambuf>. */

#define _IN_GCC_LIB
#include <streambuf>
#include <ostream>

/* @implements 0x14c4e8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE4setgEPcS3_S3_ */
/* @implements 0x14c654 us _ZNSt15basic_streambufIcSt11char_traitsIcEE14_M_in_cur_moveEl */
/* @implements 0x14c680 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_out_cur_moveEl */
/* @implements 0x14c6d8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_out_buf_sizeEv */
/* @implements 0x14c788 us _ZNSt15basic_streambufIcSt11char_traitsIcEED0Ev */
/* @implements 0x14c7d4 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE6getlocEv */
/* @implements 0x14c808 us _ZNSt15basic_streambufIcSt11char_traitsIcEE8pubimbueERKSt6locale */
/* @implements 0x14c8b8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE7seekoffElSt12_Ios_SeekdirSt13_Ios_Openmode */
/* @implements 0x14c918 us _ZNSt15basic_streambufIcSt11char_traitsIcEE7seekposESt4fposI9mbstate_tESt13_Ios_Openmode */
/* @implements 0x14c948 us _ZNSt15basic_streambufIcSt11char_traitsIcEE10pubseekposESt4fposI9mbstate_tESt13_Ios_Openmode */
/* @implements 0x14c9bc us _ZNSt15basic_streambufIcSt11char_traitsIcEE7pubsyncEv */
/* @implements 0x14c9f8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE8in_availEv */
/* @implements 0x14ca6c us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sgetcEv */
/* @implements 0x14cab8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE6snextcEv */
/* @implements 0x14cb9c us _ZNSt15basic_streambufIcSt11char_traitsIcEE6sbumpcEv */
/* @implements 0x14cc3c us _ZNSt15basic_streambufIcSt11char_traitsIcEE9sputbackcEc */
/* @implements 0x14cd3c us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sputcEc */
/* @implements 0x14cda0 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sputnEPKci */
/* @implements 0x14ceec us _ZNSt15basic_streambufIcSt11char_traitsIcEE5gbumpEi */
/* @implements 0x14cf14 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5pbumpEi */
/* @implements 0x14cf24 us _ZNSt15basic_streambufIcSt11char_traitsIcEE4setpEPcS3_ */
/* @implements 0x14d1f0 us _ZSt17__copy_streambufsIcSt11char_traitsIcEEiRSt9basic_iosIT_T0_EPSt15basic_streambufIS3_S4_ES9_ */

namespace std {
template class basic_streambuf<char>;
template streamsize __copy_streambufs(basic_ios<char> &, basic_streambuf<char> *, basic_streambuf<char> *);
}

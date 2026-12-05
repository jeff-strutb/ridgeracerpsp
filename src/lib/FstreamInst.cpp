/* libstdc++ 3.3.3 fstream-inst.cc: the explicit instantiation of std::basic_filebuf,
   basic_ifstream, basic_ofstream and basic_fstream for char (retail 0x155b58 to 0x1589d0), from the
   toolchain's <fstream>. FstreamMethods.cpp and FstreamThunks.cpp carry the members the program used. */

#define _IN_GCC_LIB
#include "gthr-psp151.h"
#include <fstream>

/* @implements 0x155b58 us _ZNKSt13basic_filebufIcSt11char_traitsIcEE7is_openEv */
/* @implements 0x155b90 us _ZNSt13basic_filebufIcSt11char_traitsIcEE20_M_set_indeterminateEv */
/* @implements 0x155bcc us _ZNSt13basic_filebufIcSt11char_traitsIcEE4openEPKcSt13_Ios_Openmode */
/* @implements 0x155ea4 us _ZNSt13basic_filebufIcSt11char_traitsIcEE27_M_allocate_internal_bufferEv */
/* @implements 0x155ef0 us _ZNSt13basic_filebufIcSt11char_traitsIcEE26_M_destroy_internal_bufferEv */
/* @implements 0x155f54 us _ZNSt13basic_filebufIcSt11char_traitsIcEE9showmanycEv */
/* @implements 0x15605c us _ZNSt13basic_filebufIcSt11char_traitsIcEE5uflowEv */
/* @implements 0x1567b0 us _ZNSt13basic_filebufIcSt11char_traitsIcEE6setbufEPci */
/* @implements 0x156b98 us _ZNSt13basic_filebufIcSt11char_traitsIcEE7seekposESt4fposI9mbstate_tESt13_Ios_Openmode */
/* @implements 0x156c0c us _ZNSt13basic_filebufIcSt11char_traitsIcEE4syncEv */
/* @implements 0x156cb0 us _ZNSt13basic_filebufIcSt11char_traitsIcEE5imbueERKSt6locale */
/* @implements 0x156cb8 us _ZNSt13basic_filebufIcSt11char_traitsIcEE6xsgetnEPci */
/* @implements 0x156d8c us _ZNSt13basic_filebufIcSt11char_traitsIcEE6xsputnEPKci */
/* @implements 0x156de0 us _ZNSt13basic_filebufIcSt11char_traitsIcEE18_M_set_determinateEl */
/* @implements 0x156ec0 us _ZNSt14basic_ifstreamIcSt11char_traitsIcEEC2Ev */
/* @implements 0x156fb0 us _ZNSt14basic_ifstreamIcSt11char_traitsIcEEC1Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x1570cc us _ZNSt14basic_ifstreamIcSt11char_traitsIcEE4openEPKcSt13_Ios_Openmode */
/* @implements 0x15711c us _ZNSt14basic_ifstreamIcSt11char_traitsIcEEC2EPKcSt13_Ios_Openmode */
/* @implements 0x157250 us _ZNSt14basic_ifstreamIcSt11char_traitsIcEEC1EPKcSt13_Ios_Openmode
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x157394 us _ZNSt14basic_ifstreamIcSt11char_traitsIcEED2Ev */
/* @implements 0x15741c us _ZNSt14basic_ifstreamIcSt11char_traitsIcEED1Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x157504 us _ZNSt14basic_ifstreamIcSt11char_traitsIcEED0Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x1575fc us _ZNSt14basic_ifstreamIcSt11char_traitsIcEE7is_openEv */
/* @implements 0x157638 us _ZNSt14basic_ifstreamIcSt11char_traitsIcEE5closeEv */
/* @implements 0x157684 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEEC2Ev */
/* @implements 0x15776c us _ZNSt14basic_ofstreamIcSt11char_traitsIcEEC1Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x157880 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEE4openEPKcSt13_Ios_Openmode */
/* @implements 0x1578d0 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEEC2EPKcSt13_Ios_Openmode */
/* @implements 0x1579fc us _ZNSt14basic_ofstreamIcSt11char_traitsIcEEC1EPKcSt13_Ios_Openmode
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x157b38 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEED2Ev */
/* @implements 0x157bb8 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEED1Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x157c98 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEED0Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x157d88 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEE7is_openEv */
/* @implements 0x157dc4 us _ZNSt14basic_ofstreamIcSt11char_traitsIcEE5closeEv */
/* @implements 0x157e10 us _ZNSt13basic_fstreamIcSt11char_traitsIcEEC2Ev */
/* @implements 0x157fb8 us _ZNSt13basic_fstreamIcSt11char_traitsIcEEC1Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x1581dc us _ZNSt13basic_fstreamIcSt11char_traitsIcEEC2EPKcSt13_Ios_Openmode */
/* @implements 0x1583c8 us _ZNSt13basic_fstreamIcSt11char_traitsIcEEC1EPKcSt13_Ios_Openmode
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x1585c0 us _ZNSt13basic_fstreamIcSt11char_traitsIcEED2Ev */
/* @implements 0x1586c8 us _ZNSt13basic_fstreamIcSt11char_traitsIcEED1Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x158844 us _ZNSt13basic_fstreamIcSt11char_traitsIcEED0Ev
   Every word matches; the vtable reference differs only because config/us/rtti.csv places this class's vtable 4 bytes late (0x1b7664 for ifstream, real start 0x1b7660: vbase offset, offset-to-top, typeinfo, then the functions). Not a source difference; exact once rtti.csv is corrected. */
/* @implements 0x1589d0 us _ZNSt13basic_fstreamIcSt11char_traitsIcEE7is_openEv */
/* @implements 0x1575f4 us _ZNKSt14basic_ifstreamIcSt11char_traitsIcEE5rdbufEv */

namespace std {
template class basic_filebuf<char>;
template class basic_ifstream<char>;
template class basic_ofstream<char>;
template class basic_fstream<char>;
}

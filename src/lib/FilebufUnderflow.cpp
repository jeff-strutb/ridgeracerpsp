/* libstdc++ 3.3.3 src/fstream.cc (retail 0x15a4a0, object 434): the char specialization of
   basic_filebuf::_M_underflow_common, which underflow() and uflow() of the header call with
   false and true. */

#define _IN_GCC_LIB
/* The library was built with the single-thread mutex type (see FilebufInst.cpp). */
#define _GLIBCPP_GCC_GTHR_PSP_H
extern "C" {
int sceKernelCpuSuspendIntr(void);
int sceKernelCpuResumeIntr(int);
}
#include <bits/gthr-single.h>
#include <fstream>

namespace std {

/* @implements 0x15a4a0 us _ZNSt13basic_filebufIcSt11char_traitsIcEE19_M_underflow_commonEb
   WHAT IT DOES: reads the next buffer of characters from the file when the get area is used up, and returns the next character (or EOF); with bump false the character stays in the get area
   HOW: libstdc++ fstream.cc: puts back-buffers away, flushes or repositions the file when the buffer is in use for output, reads a buffer with xsgetn and resets the get and put areas; an unbuffered stream gives the character back to stdio
   WAITS: no
   entry: a0 = this, a1 = bump; exit: the character or -1 */
template <>
basic_filebuf<char>::int_type basic_filebuf<char>::_M_underflow_common(bool __bump)
{
    int_type __ret = traits_type::eof();
    bool __testin = _M_mode & ios_base::in;
    bool __testout = _M_mode & ios_base::out;

    if (__testin) {
        if (_M_pback_init)
            _M_pback_destroy();
        if (_M_in_cur && _M_in_cur < _M_in_end) {
            __ret = traits_type::to_int_type(*_M_in_cur);
            if (__bump)
                _M_in_cur_move(1);
            return __ret;
        }

        bool __testget = _M_in_cur && _M_in_beg < _M_in_cur;
        bool __testinit = _M_is_indeterminate();
        if (__testget) {
            if (__testout)
                _M_really_overflow();
            else if (_M_in_cur != _M_filepos)
                _M_file.seekoff(_M_in_cur - _M_filepos, ios_base::cur, ios_base::in);
        }

        if (__testinit || __testget) {
            streamsize __elen = _M_file.xsgetn(_M_in_beg, _M_buf_size);
            if (0 < __elen) {
                _M_set_determinate(__elen);
                if (__testout)
                    _M_out_cur = _M_in_cur;
                __ret = traits_type::to_int_type(*_M_in_cur);
                if (__bump)
                    _M_in_cur_move(1);
                else if (_M_buf_size == 1) {
                    _M_file.sys_ungetc(__ret);
                    _M_set_indeterminate();
                }
            }
        }
    }
    _M_last_overflowed = false;
    return __ret;
}

}

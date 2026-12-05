/* libstdc++ 3.3.3 basic_file.cc (the stdio flavour, config/io/basic_file_stdio.cc): the
   __basic_file<char> wrapper over a newlib FILE that std::basic_filebuf uses, and the
   fopen_mode table. */

#define _IN_GCC_LIB
#include "gthr-psp151.h"
#include <bits/basic_file.h>
#include <cstdio>
#include <cstring>

namespace __gnu_internal {

using namespace std;

/* @implements 0x15a024 us _ZN14__gnu_internal10fopen_modeESt13_Ios_Openmode */
const char *fopen_mode(ios_base::openmode mode)
{
    enum {
        in = ios_base::in,
        out = ios_base::out,
        trunc = ios_base::trunc,
        app = ios_base::app,
        binary = ios_base::binary
    };

    // _GLIBCPP_STDIO_PRIVATE ensures that 'mode' is always masked
    switch (mode & (in | out | trunc | app | binary)) {
    case (out | app):
        return "a";
    case (in):
        return "r";
    case (in | binary):
        return "rb";
    case (out | app | binary):
        return "ab";
    case (in | out):
        return "r+";
    case (in | out | binary):
        return "r+b";
    case (out):
        return "w";
    case (out | binary):
        return "wb";
    case (out | trunc):
        return "w";
    case (out | trunc | binary):
        return "wb";
    case (in | out | trunc):
        return "w+";
    case (in | out | trunc | binary):
        return "w+b";

    default:
        return 0; // invalid
    }
}

}

namespace std {

/* @implements 0x15a0d0 us _ZNSt12__basic_fileIcEC2EP15__gthread_mutex */
/* @implements 0x15a0dc us _ZNSt12__basic_fileIcEC1EP15__gthread_mutex */
__basic_file<char>::__basic_file(__c_lock *) : _M_cfile(NULL), _M_cfile_created(false) {}

/* @implements 0x15a0e8 us _ZNSt12__basic_fileIcED2Ev */
/* @implements 0x15a104 us _ZNSt12__basic_fileIcED1Ev */
__basic_file<char>::~__basic_file() { this->close(); }

/* @implements 0x15a120 us _ZNSt12__basic_fileIcE12_M_open_modeESt13_Ios_OpenmodeRiS2_Pc */
void __basic_file<char>::_M_open_mode(ios_base::openmode __mode, int &, int &, char *__c_mode)
{
    const char *__c_mode_tmp = __gnu_internal::fopen_mode(__mode);
    if (__c_mode_tmp)
        strcpy(__c_mode, __c_mode_tmp);
}

/* @implements 0x15a15c us _ZNSt12__basic_fileIcE8sys_openEP7__sFILESt13_Ios_Openmode */
__basic_file<char> *__basic_file<char>::sys_open(__c_file *__file, ios_base::openmode)
{
    __basic_file *__ret = static_cast<__basic_file *>(NULL);
    if (!this->is_open() && __file) {
        _M_cfile = __file;
        _M_cfile_created = false;
        __ret = this;
    }
    return __ret;
}

/* @implements 0x15a1ac us _ZNSt12__basic_fileIcE8sys_openEiSt13_Ios_Openmodeb */
__basic_file<char> *__basic_file<char>::sys_open(int __fd, ios_base::openmode __mode, bool __del)
{
    __basic_file *__ret = static_cast<__basic_file *>(NULL);
    const char *__c_mode = __gnu_internal::fopen_mode(__mode);
    if (__c_mode && !this->is_open() && (_M_cfile = fdopen(__fd, __c_mode))) {
        _M_cfile_created = __del;
        if (__fd == 0)
            setvbuf(_M_cfile, 0, _IONBF, 0);
        __ret = this;
    }
    return __ret;
}

/* @implements 0x15a260 us _ZNSt12__basic_fileIcE8sys_getcEv */
int __basic_file<char>::sys_getc() { return getc(_M_cfile); }

/* @implements 0x15a27c us _ZNSt12__basic_fileIcE10sys_ungetcEi */
int __basic_file<char>::sys_ungetc(int __s) { return ungetc(__s, _M_cfile); }

/* @implements 0x15a2a0 us _ZNSt12__basic_fileIcE4openEPKcSt13_Ios_Openmodei */
__basic_file<char> *__basic_file<char>::open(const char *__name, ios_base::openmode __mode, int)
{
    __basic_file *__ret = NULL;
    const char *__c_mode = __gnu_internal::fopen_mode(__mode);
    if (__c_mode && !this->is_open()) {
        if ((_M_cfile = fopen(__name, __c_mode))) {
            _M_cfile_created = true;
            __ret = this;
        }
    }
    return __ret;
}

/* @implements 0x15a32c us _ZNKSt12__basic_fileIcE7is_openEv */
bool __basic_file<char>::is_open() const { return _M_cfile != 0; }

/* @implements 0x15a338 us _ZNSt12__basic_fileIcE2fdEv */
int __basic_file<char>::fd() { return fileno(_M_cfile); }

/* @implements 0x15a354 us _ZNSt12__basic_fileIcE5closeEv */
__basic_file<char> *__basic_file<char>::close()
{
    __basic_file *__retval = static_cast<__basic_file *>(NULL);
    if (this->is_open()) {
        if (_M_cfile_created)
            fclose(_M_cfile);
        else
            fflush(_M_cfile);
        _M_cfile = 0;
        __retval = this;
    }
    return __retval;
}

/* @implements 0x15a3b0 us _ZNSt12__basic_fileIcE6xsgetnEPci */
streamsize __basic_file<char>::xsgetn(char *__s, streamsize __n)
{
    return fread(__s, 1, __n, _M_cfile);
}

/* @implements 0x15a3d4 us _ZNSt12__basic_fileIcE6xsputnEPKci */
streamsize __basic_file<char>::xsputn(const char *__s, streamsize __n)
{
    return fwrite(__s, 1, __n, _M_cfile);
}

/* @implements 0x15a3f8 us _ZNSt12__basic_fileIcE7seekoffElSt12_Ios_SeekdirSt13_Ios_Openmode */
streamoff __basic_file<char>::seekoff(streamoff __off, ios_base::seekdir __way, ios_base::openmode)
{
    return fseek(_M_cfile, __off, __way) ? streamoff(-1) : ftell(_M_cfile);
}

/* @implements 0x15a438 us _ZNSt12__basic_fileIcE7seekposElSt13_Ios_Openmode */
streamoff __basic_file<char>::seekpos(streamoff __pos, ios_base::openmode)
{
    return fseek(_M_cfile, __pos, SEEK_SET) ? streamoff(-1) : ftell(_M_cfile);
}

/* @implements 0x15a47c us _ZNSt12__basic_fileIcE4syncEv */
int __basic_file<char>::sync() { return fflush(_M_cfile); }

/* @implements 0x15a498 us _ZNSt12__basic_fileIcE16showmanyc_helperEv */
streamsize __basic_file<char>::showmanyc_helper() { return 0; }

}

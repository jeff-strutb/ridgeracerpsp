/* libsupc++ 3.3.3 unwind-cxx.h: the C++ exception header placed before each thrown object,
   the per-thread handler chain and the handler globals, as the library's own sources use them. */

#ifndef _UNWIND_CXX_H
#define _UNWIND_CXX_H 1

#define _IN_GCC_LIB
#include <typeinfo>
#include <exception>
#include <cstddef>
#include <unwind.h>

namespace __cxxabiv1 {

struct __cxa_exception {
    std::type_info *exceptionType;
    void (*exceptionDestructor)(void *);
    std::unexpected_handler unexpectedHandler;
    std::terminate_handler terminateHandler;
    __cxa_exception *nextException;
    int handlerCount;
    int handlerSwitchValue;
    const unsigned char *actionRecord;
    const unsigned char *languageSpecificData;
    void *catchTemp;
    void *adjustedPtr;
    _Unwind_Exception unwindHeader;
};

struct __cxa_eh_globals {
    __cxa_exception *caughtExceptions;
    unsigned int uncaughtExceptions;
};

extern "C" __cxa_eh_globals *__cxa_get_globals(void) throw();
extern "C" __cxa_eh_globals *__cxa_get_globals_fast(void) throw();
extern "C" void *__cxa_allocate_exception(std::size_t);
extern "C" void __cxa_free_exception(void *);
extern "C" void __cxa_throw(void *, std::type_info *, void (*)(void *))
    __attribute__((noreturn));
extern "C" void *__cxa_begin_catch(void *);
extern "C" void __cxa_end_catch(void);
extern "C" void __cxa_rethrow(void) __attribute__((noreturn));

extern std::terminate_handler __terminate_handler;
extern std::unexpected_handler __unexpected_handler;

void __terminate(std::terminate_handler) __attribute__((noreturn));
void __unexpected(std::unexpected_handler) __attribute__((noreturn));

// This is the exception class we report -- "GNUCC++\0".
const _Unwind_Exception_Class __gxx_exception_class
    = ((((((((_Unwind_Exception_Class)'G' << 8 | (_Unwind_Exception_Class)'N')
            << 8 | (_Unwind_Exception_Class)'U')
           << 8 | (_Unwind_Exception_Class)'C')
          << 8 | (_Unwind_Exception_Class)'C')
         << 8 | (_Unwind_Exception_Class)'+')
        << 8 | (_Unwind_Exception_Class)'+')
       << 8 | (_Unwind_Exception_Class)'\0');

static inline bool __is_gxx_exception_class(_Unwind_Exception_Class c)
{
    return c == __gxx_exception_class;
}

static inline __cxa_exception *__get_exception_header_from_obj(void *ptr)
{
    return reinterpret_cast<__cxa_exception *>(ptr) - 1;
}

static inline __cxa_exception *__get_exception_header_from_ue(_Unwind_Exception *exc)
{
    return reinterpret_cast<__cxa_exception *>(exc + 1) - 1;
}

}

#endif

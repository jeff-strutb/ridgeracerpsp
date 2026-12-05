/* libsupc++ 3.3.3 eh_exception.cc, eh_terminate.cc, eh_throw.cc, new_handler.cc, new_opv.cc and
   pure.cc: the exception base classes, terminate/unexpected and their handlers, throw and
   rethrow, set_new_handler, bad_alloc's destructor, operator new[] and __cxa_pure_virtual. */

#include "unwind-cxx.h"
#include <new>
#include <cstdio>
#include <cstdlib>

using namespace __cxxabiv1;

/* ---- eh_exception.cc ---- */
namespace std {

/* @implements 0x1524c4 us _ZNSt9exceptionD2Ev */
/* @implements 0x1524d4 us _ZNSt9exceptionD1Ev */
/* @implements 0x1524e4 us _ZNSt9exceptionD0Ev */
exception::~exception() throw() {}

/* @implements 0x15250c us _ZNSt13bad_exceptionD2Ev */
/* @implements 0x152534 us _ZNSt13bad_exceptionD1Ev */
/* @implements 0x15255c us _ZNSt13bad_exceptionD0Ev */
bad_exception::~bad_exception() throw() {}

/* @implements 0x152594 us _ZNKSt9exception4whatEv */
const char *exception::what() const throw() { return typeid(*this).name(); }

}

/* ---- eh_terminate.cc ---- */

/* @implements 0x153234 us _ZN10__cxxabiv111__terminateEPFvvE */
void __cxxabiv1::__terminate(std::terminate_handler handler)
{
    try {
        handler();
        std::abort();
    } catch (...) {
        std::abort();
    }
}

/* @implements 0x15325c us _ZSt9terminatev */
void std::terminate()
{
    __terminate(__terminate_handler);
}

/* @implements 0x153274 us _ZN10__cxxabiv112__unexpectedEPFvvE */
void __cxxabiv1::__unexpected(std::unexpected_handler handler)
{
    handler();
    std::terminate();
}

/* @implements 0x15328c us _ZSt10unexpectedv */
void std::unexpected()
{
    __unexpected(__unexpected_handler);
}

/* @implements 0x1532a4 us _ZSt13set_terminatePFvvE */
std::terminate_handler std::set_terminate(std::terminate_handler func) throw()
{
    std::terminate_handler old = __terminate_handler;
    __terminate_handler = func;
    return old;
}

/* @implements 0x1532b4 us _ZSt14set_unexpectedPFvvE */
std::unexpected_handler std::set_unexpected(std::unexpected_handler func) throw()
{
    std::unexpected_handler old = __unexpected_handler;
    __unexpected_handler = func;
    return old;
}

/* ---- eh_throw.cc ---- */

/* @implements 0x1532c4 us _Z23__gxx_exception_cleanup19_Unwind_Reason_CodeP17_Unwind_Exception */
static void __gxx_exception_cleanup(_Unwind_Reason_Code code, _Unwind_Exception *exc)
{
    __cxa_exception *header = __get_exception_header_from_ue(exc);

    // If we haven't been caught by a foreign handler, then this is
    // some sort of unwind error.  In that case just die immediately.
    if (code != _URC_FOREIGN_EXCEPTION_CAUGHT && code != _URC_NO_REASON)
        __terminate(header->terminateHandler);

    if (header->exceptionDestructor)
        header->exceptionDestructor(header + 1);

    __cxa_free_exception(header + 1);
}

/* @implements 0x153318 us __cxa_throw */
extern "C" void __cxa_throw(void *obj, std::type_info *tinfo, void (*dest)(void *))
{
    __cxa_exception *header = __get_exception_header_from_obj(obj);
    header->exceptionType = tinfo;
    header->exceptionDestructor = dest;
    header->unexpectedHandler = __unexpected_handler;
    header->terminateHandler = __terminate_handler;
    header->unwindHeader.exception_class = __gxx_exception_class;
    header->unwindHeader.exception_cleanup = __gxx_exception_cleanup;

    __cxa_eh_globals *globals = __cxa_get_globals();
    globals->uncaughtExceptions += 1;

    _Unwind_RaiseException(&header->unwindHeader);

    // Some sort of unwinding error.  Note that terminate is a handler.
    __cxa_begin_catch(&header->unwindHeader);
    std::terminate();
}

/* @implements 0x153398 us __cxa_rethrow */
extern "C" void __cxa_rethrow()
{
    __cxa_eh_globals *globals = __cxa_get_globals();
    __cxa_exception *header = globals->caughtExceptions;

    // Watch for luser rethrowing with no active exception.
    if (header) {
        // Tell __cxa_end_catch this is a rethrow.
        if (header->unwindHeader.exception_class == __gxx_exception_class)
            header->handlerCount = -header->handlerCount;
        else
            globals->caughtExceptions = 0;

        _Unwind_Resume_or_Rethrow(&header->unwindHeader);

        // Some sort of unwinding error.  Note that terminate is a handler.
        __cxa_begin_catch(&header->unwindHeader);
    }
    std::terminate();
}

/* ---- new_handler.cc ---- */

std::new_handler __new_handler;

/* @implements 0x15340c us _ZSt15set_new_handlerPFvvE */
std::new_handler std::set_new_handler(std::new_handler handler) throw()
{
    std::new_handler prev_handler = __new_handler;
    __new_handler = handler;
    return prev_handler;
}

/* @implements 0x15341c us _ZNSt9bad_allocD2Ev */
/* @implements 0x153444 us _ZNSt9bad_allocD1Ev */
/* @implements 0x15346c us _ZNSt9bad_allocD0Ev */
std::bad_alloc::~bad_alloc() throw() {}

/* ---- new_opv.cc ---- */

/* @implements 0x153558 us _Znaj */
void *operator new[](std::size_t sz) throw(std::bad_alloc)
{
    return ::operator new(sz);
}

/* ---- pure.cc ---- */

/* @implements 0x153590 us __cxa_pure_virtual */
extern "C" void __cxa_pure_virtual(void)
{
    std::fputs("pure virtual method called\n", stderr);
    std::terminate();
}

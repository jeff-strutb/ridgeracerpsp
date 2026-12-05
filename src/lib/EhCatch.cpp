/* libsupc++ 3.3.3 eh_catch.cc: entering and leaving a catch handler, and uncaught_exception. */

#include "unwind-cxx.h"

using namespace __cxxabiv1;

/* @draft 0x152344 us __cxa_begin_catch
   Not exact: retail copies a0 to s0 and subtracts 48 in the jal delay slot (header formed before the call from a separate copy), and splits the negative-count path through a shared subu; ours folds the subtract into one addiu after the prologue stores. Cause not named. */
extern "C" void *__cxa_begin_catch(void *exc_obj_in)
{
    _Unwind_Exception *exceptionObject = reinterpret_cast<_Unwind_Exception *>(exc_obj_in);
    __cxa_exception *header = __get_exception_header_from_ue(exceptionObject);
    __cxa_eh_globals *globals = __cxa_get_globals();
    __cxa_exception *prev = globals->caughtExceptions;

    if (header->unwindHeader.exception_class == __gxx_exception_class) {
        int count = header->handlerCount;
        if (count < 0)
            count = -count + 1;
        else
            count += 1;
        header->handlerCount = count;
        globals->uncaughtExceptions -= 1;

        if (header != prev) {
            header->nextException = prev;
            globals->caughtExceptions = header;
        }

        return header->adjustedPtr;
    }

    // Foreign exceptions can't be stacked here.  If there are any
    // current exceptions on the stack, then this is an unexpected
    // situation.
    if (prev != 0)
        std::terminate();

    globals->caughtExceptions = header;
    return 0;
}

/* @draft 0x1523e8 us __cxa_end_catch
   Not exact: 3 words. In the foreign-exception block retail puts `addiu a0,a0,48` before `sw zero,0(a1)`; sched1 here ranks the store first (-da -fsched-verbose=7: the store has priority 4, its memory dependence on the call costing 3, the addiu 3, luid order 124 then 128 would only decide a tie). What gives the addiu an equal or higher priority is not named. */
extern "C" void __cxa_end_catch()
{
    __cxa_eh_globals *globals = __cxa_get_globals_fast();
    __cxa_exception *header = globals->caughtExceptions;

    // A rethrow of a foreign exception will also return NULL.
    if (header == 0)
        return;

    if (header->unwindHeader.exception_class == __gxx_exception_class) {
        int count = header->handlerCount;
        if (count < 0) {
            // This exception was rethrown.  Decrement the (inverted) catch
            // count and remove it from the chain when it reaches zero.
            if (++count == 0) {
                globals->uncaughtExceptions += 1;
                globals->caughtExceptions = header->nextException;
            }
        } else if (--count == 0) {
            // Handling for this exception is complete.  Destroy the object.
            globals->caughtExceptions = header->nextException;
            _Unwind_DeleteException(&header->unwindHeader);
            return;
        } else if (count < 0)
            // A bug in the exception handling library or compiler.
            std::terminate();

        header->handlerCount = count;
    } else {
        // Foreign exception.
        _Unwind_Exception *ue = &header->unwindHeader;
        globals->caughtExceptions = 0;
        _Unwind_DeleteException(ue);
    }
}

/* @implements 0x1524a0 us _ZSt18uncaught_exceptionv */
bool std::uncaught_exception() throw()
{
    __cxa_eh_globals *globals = __cxa_get_globals();
    return globals->uncaughtExceptions != 0;
}

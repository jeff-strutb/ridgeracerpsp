/* libstdc++ 3.3.3 functexcept.cc: the __throw_* helpers the headers call to report errors.
   Each constructs the standard exception and throws it. */

#define _IN_GCC_LIB
#include <bits/functexcept.h>
#include <exception>
#include <new>
#include <typeinfo>
#include <stdexcept>
#include <ios>

namespace std {

/* @implements 0x131018 us _ZSt21__throw_bad_exceptionv */
void __throw_bad_exception(void) { throw bad_exception(); }

/* @implements 0x13104c us _ZSt17__throw_bad_allocv */
void __throw_bad_alloc(void) { throw bad_alloc(); }

/* @implements 0x131080 us _ZSt16__throw_bad_castv */
void __throw_bad_cast(void) { throw bad_cast(); }

/* @implements 0x1310b4 us _ZSt18__throw_bad_typeidv */
void __throw_bad_typeid(void) { throw bad_typeid(); }

/* @implements 0x1310e8 us _ZSt19__throw_logic_errorPKc */
void __throw_logic_error(const char *s) { throw logic_error(s); }

/* @implements 0x13118c us _ZSt20__throw_domain_errorPKc */
void __throw_domain_error(const char *s) { throw domain_error(s); }

/* @implements 0x131230 us _ZSt24__throw_invalid_argumentPKc */
void __throw_invalid_argument(const char *s) { throw invalid_argument(s); }

/* @implements 0x1312d4 us _ZSt20__throw_length_errorPKc */
void __throw_length_error(const char *s) { throw length_error(s); }

/* @implements 0x131378 us _ZSt20__throw_out_of_rangePKc */
void __throw_out_of_range(const char *s) { throw out_of_range(s); }

/* @implements 0x13141c us _ZSt21__throw_runtime_errorPKc */
void __throw_runtime_error(const char *s) { throw runtime_error(s); }

/* @implements 0x1314c0 us _ZSt19__throw_range_errorPKc */
void __throw_range_error(const char *s) { throw range_error(s); }

/* @implements 0x131564 us _ZSt22__throw_overflow_errorPKc */
void __throw_overflow_error(const char *s) { throw overflow_error(s); }

/* @implements 0x131608 us _ZSt23__throw_underflow_errorPKc */
void __throw_underflow_error(const char *s) { throw underflow_error(s); }

/* @implements 0x1316ac us _ZSt19__throw_ios_failurePKc */
void __throw_ios_failure(const char *s) { throw ios_base::failure(s); }

}

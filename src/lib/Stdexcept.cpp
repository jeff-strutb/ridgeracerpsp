/* libstdc++ 3.3.3 stdexcept.cc: the standard exception classes' constructors, the logic_error
   and runtime_error destructors and what(). Written through the toolchain's own <stdexcept>. */

#define _IN_GCC_LIB
#include <stdexcept>

namespace std {

/* @implements 0x14bc80 us _ZNSt11logic_errorC2ERKSs */
/* @implements 0x14bcd0 us _ZNSt11logic_errorC1ERKSs */
logic_error::logic_error(const string &__arg) : _M_msg(__arg) {}

/* @implements 0x14bd20 us _ZNSt11logic_errorD2Ev */
/* @implements 0x14bdd4 us _ZNSt11logic_errorD1Ev */
/* @implements 0x14be88 us _ZNSt11logic_errorD0Ev */
logic_error::~logic_error() throw() {}

/* @implements 0x14bf44 us _ZNKSt11logic_error4whatEv */
const char *logic_error::what() const throw() { return _M_msg.c_str(); }

/* @implements 0x14bf64 us _ZNSt12domain_errorC2ERKSs */
/* @implements 0x14bf94 us _ZNSt12domain_errorC1ERKSs */
domain_error::domain_error(const string &__arg) : logic_error(__arg) {}

/* @implements 0x14bfc4 us _ZNSt16invalid_argumentC2ERKSs */
/* @implements 0x14bff4 us _ZNSt16invalid_argumentC1ERKSs */
invalid_argument::invalid_argument(const string &__arg) : logic_error(__arg) {}

/* @implements 0x14c024 us _ZNSt12length_errorC2ERKSs */
/* @implements 0x14c054 us _ZNSt12length_errorC1ERKSs */
length_error::length_error(const string &__arg) : logic_error(__arg) {}

/* @implements 0x14c084 us _ZNSt12out_of_rangeC2ERKSs */
/* @implements 0x14c0b4 us _ZNSt12out_of_rangeC1ERKSs */
out_of_range::out_of_range(const string &__arg) : logic_error(__arg) {}

/* @implements 0x14c0e4 us _ZNSt13runtime_errorC2ERKSs */
/* @implements 0x14c134 us _ZNSt13runtime_errorC1ERKSs */
runtime_error::runtime_error(const string &__arg) : _M_msg(__arg) {}

/* @implements 0x14c184 us _ZNSt13runtime_errorD2Ev */
/* @implements 0x14c238 us _ZNSt13runtime_errorD1Ev */
/* @implements 0x14c2ec us _ZNSt13runtime_errorD0Ev */
runtime_error::~runtime_error() throw() {}

/* @implements 0x14c3a8 us _ZNKSt13runtime_error4whatEv */
const char *runtime_error::what() const throw() { return _M_msg.c_str(); }

/* @implements 0x14c3c8 us _ZNSt11range_errorC2ERKSs */
/* @implements 0x14c3f8 us _ZNSt11range_errorC1ERKSs */
range_error::range_error(const string &__arg) : runtime_error(__arg) {}

/* @implements 0x14c428 us _ZNSt14overflow_errorC2ERKSs */
/* @implements 0x14c458 us _ZNSt14overflow_errorC1ERKSs */
overflow_error::overflow_error(const string &__arg) : runtime_error(__arg) {}

/* @implements 0x14c488 us _ZNSt15underflow_errorC2ERKSs */
/* @implements 0x14c4b8 us _ZNSt15underflow_errorC1ERKSs */
underflow_error::underflow_error(const string &__arg) : runtime_error(__arg) {}

}

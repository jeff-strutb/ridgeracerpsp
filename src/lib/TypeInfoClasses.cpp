/* The run-time type information classes' destructors (retail 0x1535c0 to 0x1538dc), as
   libsupc++ 3.3 compiled them: std::type_info, std::bad_cast, std::bad_typeid and the three
   __cxxabiv1 class_type_info kinds. Each has the base-object (D2), complete-object (D1) and
   deleting (D0) form; the first two are the same code. The classes come from the toolchain's
   own <typeinfo> and <cxxabi.h>; each destructor resets the vtable pointer to the class's own
   table and then runs the base class destructor (D0 also calls operator delete). */
#include <typeinfo>
#include <cxxabi.h>

std::type_info::~type_info() { }
std::bad_cast::~bad_cast() throw() { }
std::bad_typeid::~bad_typeid() throw() { }
bool std::type_info::__is_pointer_p() const { return false; }
bool std::type_info::__is_function_p() const { return false; }
bool std::type_info::__do_catch(const type_info *thr_type, void **, unsigned) const { return *this == *thr_type; }
bool std::type_info::__do_upcast(const __cxxabiv1::__class_type_info *, void **) const { return false; }
namespace __cxxabiv1 {
__class_type_info::~__class_type_info() { }
__si_class_type_info::~__si_class_type_info() { }
__vmi_class_type_info::~__vmi_class_type_info() { }
}

/* @implements 0x1535d0 us _ZNSt9type_infoD1Ev
   WHAT IT DOES: type_info destructor (complete object): same code as D2.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x153630 us _ZNSt8bad_castD1Ev
   WHAT IT DOES: bad_cast destructor (complete object): same code as D2.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x1536b8 us _ZNSt10bad_typeidD1Ev
   WHAT IT DOES: bad_typeid destructor (complete object): same code as D2.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x15376c us _ZN10__cxxabiv117__class_type_infoD1Ev
   WHAT IT DOES: __class_type_info destructor (complete object): same code as D2.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x1537f4 us _ZN10__cxxabiv120__si_class_type_infoD1Ev
   WHAT IT DOES: __si_class_type_info destructor (complete object): same code as D2.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x15387c us _ZN10__cxxabiv121__vmi_class_type_infoD1Ev
   WHAT IT DOES: __vmi_class_type_info destructor (complete object): same code as D2.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x153718 us _ZNKSt9type_info14__is_pointer_pEv
   WHAT IT DOES: type_info::__is_pointer_p: false for a plain type.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x153720 us _ZNKSt9type_info15__is_function_pEv
   WHAT IT DOES: type_info::__is_function_p: false for a plain type.
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x153728 us _ZNKSt9type_info10__do_catchEPKS_PPvj
   WHAT IT DOES: type_info::__do_catch: a plain type catches only its own type (the names are the same object).
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x15373c us _ZNKSt9type_info11__do_upcastEPKN10__cxxabiv117__class_type_infoEPPv
   WHAT IT DOES: type_info::__do_upcast: a plain type cannot be upcast to a class (false).
   HOW: libsupc++ tinfo.cc from the toolchain's own <typeinfo>.
   WAITS: no */
/* @implements 0x1535c0 us _ZNSt9type_infoD2Ev
   WHAT IT DOES: base-object destructor of std::type_info: points the vtable pointer at type_info's own vtable.
   HOW: stores the vtable address (rodata 0x1b7210) into this.
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x1535e0 us _ZNSt9type_infoD0Ev
   WHAT IT DOES: deleting destructor of std::type_info.
   HOW: stores the vtable pointer, then calls operator delete(this).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x153608 us _ZNSt8bad_castD2Ev
   WHAT IT DOES: base-object destructor of std::bad_cast.
   HOW: stores bad_cast's vtable pointer, then runs std::exception's destructor.
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x153658 us _ZNSt8bad_castD0Ev
   WHAT IT DOES: deleting destructor of std::bad_cast.
   HOW: stores the vtable pointer, runs std::exception's destructor, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x153690 us _ZNSt10bad_typeidD2Ev
   WHAT IT DOES: base-object destructor of std::bad_typeid.
   HOW: stores bad_typeid's vtable pointer, then runs std::exception's destructor.
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x1536e0 us _ZNSt10bad_typeidD0Ev
   WHAT IT DOES: deleting destructor of std::bad_typeid.
   HOW: stores the vtable pointer, runs std::exception's destructor, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x153744 us _ZN10__cxxabiv117__class_type_infoD2Ev
   WHAT IT DOES: base-object destructor of __class_type_info.
   HOW: stores its vtable pointer, then runs type_info's destructor (0x1535c0).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x153794 us _ZN10__cxxabiv117__class_type_infoD0Ev
   WHAT IT DOES: deleting destructor of __class_type_info.
   HOW: stores the vtable pointer, runs type_info's destructor, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x1537cc us _ZN10__cxxabiv120__si_class_type_infoD2Ev
   WHAT IT DOES: base-object destructor of __si_class_type_info.
   HOW: stores its vtable pointer, then runs __class_type_info's destructor (0x153744).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x15381c us _ZN10__cxxabiv120__si_class_type_infoD0Ev
   WHAT IT DOES: deleting destructor of __si_class_type_info.
   HOW: stores the vtable pointer, runs __class_type_info's destructor, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x153854 us _ZN10__cxxabiv121__vmi_class_type_infoD2Ev
   WHAT IT DOES: base-object destructor of __vmi_class_type_info.
   HOW: stores its vtable pointer, then runs __class_type_info's destructor (0x153744).
   WAITS: no
   entry: a0 = this; exit: none */

/* @implements 0x1538a4 us _ZN10__cxxabiv121__vmi_class_type_infoD0Ev
   WHAT IT DOES: deleting destructor of __vmi_class_type_info.
   HOW: stores the vtable pointer, runs __class_type_info's destructor, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: none */

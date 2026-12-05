/* The base class of the C++ locale's facets (retail 0x137680 to 0x1376f8): std::locale::facet's
   constructor and destructors. The locale headers need the PSP SDK, so the class is declared
   here. */

typedef unsigned int size_t;

extern "C" {
int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(int);
}

/* libstdc++'s atomic add on the PSP: interrupts are off around the update. */
static inline int __exchange_and_add(volatile int *mem, int val)
{
    int intr = sceKernelCpuSuspendIntr();
    int result = *mem;
    *mem += val;
    sceKernelCpuResumeIntr(intr);
    return result;
}

static inline void __atomic_add(volatile int *mem, int val)
{
    __exchange_and_add(mem, val);
}

namespace std {

class locale {
public:
    class _Impl {
    public:
        mutable int _M_references;
        void _M_add_reference() const throw() { __atomic_add(&_M_references, 1); }
    };
    locale() throw();
    locale(const locale &other) throw();
    static void _S_initialize();
    class facet {
    public:
        explicit facet(size_t refs = 0);
        virtual ~facet();
        void _M_add_reference() const throw();
        void _M_remove_reference() const throw();
    private:
        mutable int references;
    };

private:
    _Impl *_M_impl;
    static _Impl *_S_classic;
    static _Impl *_S_global;
};

locale::_Impl *locale::_S_classic;
locale::_Impl *locale::_S_global;

/* @implements 0x137680 us _ZNSt6locale5facetD2Ev
   WHAT IT DOES: the facet destructor (base object version): only resets the vtable pointer. */
/* @implements 0x137690 us _ZNSt6locale5facetD1Ev
   WHAT IT DOES: the same destructor (complete object version). */
/* @implements 0x1376a0 us _ZNSt6locale5facetD0Ev
   WHAT IT DOES: the same destructor, then frees the object (deleting version). */
locale::facet::~facet()
{
}

/* @implements 0x1376c8 us _ZNSt6locale5facetC2Ej
   WHAT IT DOES: constructs a facet: stores its vtable pointer and the reference count, which is
   1 when the request is non-zero and 0 otherwise (a zero request lets the locale delete the
   facet itself).
   WAITS: no
   entry: this, refs; exit: nothing */
/* @implements 0x1376e0 us _ZNSt6locale5facetC1Ej
   WHAT IT DOES: the same constructor (complete object version). */
locale::facet::facet(size_t refs) : references(refs ? 1 : 0)
{
}

/* @implements 0x1376f8 us _ZNKSt6locale5facet16_M_add_referenceEv
   WHAT IT DOES: adds one to the facet's reference count with interrupts off.
   HOW: the PSP's atomic add: suspend interrupts, read and update the count, resume.
   WAITS: no
   entry: this; exit: nothing */
void locale::facet::_M_add_reference() const throw()
{
    __atomic_add(&references, 1);
}

/* @implements 0x137750 us _ZNKSt6locale5facet19_M_remove_referenceEv
   WHAT IT DOES: drops one reference from the facet's count with interrupts off; when the last one
   goes, deletes the facet through its virtual deleting destructor, swallowing any exception.
   HOW: the PSP's interrupt-safe add of -1; the old count 1 means this was the last reference.
   WAITS: no
   entry: this; exit: nothing */
void locale::facet::_M_remove_reference() const throw()
{
    if (__exchange_and_add(&references, -1) == 1) {
        try {
            delete this;
        } catch (...) {
        }
    }
}

/* @implements 0x1358e4 us _ZNSt6localeC2Ev
   WHAT IT DOES: the default locale: shares the current global locale's implementation and adds a
   reference to it (building the classic locale first when nothing exists yet).
   HOW: the reference count update is the PSP's interrupt-safe add.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x135980 us _ZNSt6localeC1Ev
   WHAT IT DOES: the same constructor (complete object version). */
locale::locale() throw()
{
    if (!_S_classic)
        _S_initialize();
    (_M_impl = _S_global)->_M_add_reference();
}

/* @implements 0x135a1c us _ZNSt6localeC2ERKS_
   WHAT IT DOES: the copy constructor: shares the other locale's implementation and adds a
   reference to it. */
/* @implements 0x135a94 us _ZNSt6localeC1ERKS_
   WHAT IT DOES: the same constructor (complete object version). */
locale::locale(const locale &other) throw() : _M_impl(other._M_impl)
{
    _M_impl->_M_add_reference();
}

}

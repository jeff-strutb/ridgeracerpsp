/* The pool allocator's lock (retail 0x159934 and 0x15997c): the PSP library builds it from the
   kernel's interrupt suspend and resume, the saved interrupt state kept in the allocator's one
   static word. Declared here because the toolchain header's own _Lock is a different design. */

extern "C" int sceKernelCpuSuspendIntr(void);
extern "C" int sceKernelCpuResumeIntr(int);

namespace std {

template <bool threads, int inst>
class __default_alloc_template {
public:
    static int _S_node_allocator_lock;
    class _Lock {
    public:
        _Lock();
        ~_Lock();
    };
};

template <bool threads, int inst>
int __default_alloc_template<threads, inst>::_S_node_allocator_lock;

/* @implements 0x159934 us _ZNSt24__default_alloc_templateILb1ELi0EE5_LockC2Ev
   @implements 0x159958 us _ZNSt24__default_alloc_templateILb1ELi0EE5_LockC1Ev
   WHAT IT DOES: takes the pool allocator lock: suspends interrupts and remembers the old state.
   HOW: stores sceKernelCpuSuspendIntr's result in _S_node_allocator_lock.
   WAITS: no
   entry: none; exit: nothing */
template <bool threads, int inst>
__default_alloc_template<threads, inst>::_Lock::_Lock()
{
    _S_node_allocator_lock = sceKernelCpuSuspendIntr();
}

/* @implements 0x15997c us _ZNSt24__default_alloc_templateILb1ELi0EE5_LockD2Ev
   @implements 0x15999c us _ZNSt24__default_alloc_templateILb1ELi0EE5_LockD1Ev
   WHAT IT DOES: releases the pool allocator lock: restores the interrupt state saved by the lock.
   HOW: passes _S_node_allocator_lock to sceKernelCpuResumeIntr.
   WAITS: no
   entry: none; exit: nothing */
template <bool threads, int inst>
__default_alloc_template<threads, inst>::_Lock::~_Lock()
{
    sceKernelCpuResumeIntr(_S_node_allocator_lock);
}

template class __default_alloc_template<true, 0>::_Lock;

}

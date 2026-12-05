/* The SGI pool allocator and std::allocator<char>/<wchar_t> as instantiated from libstdc++
   3.3.3's <memory> (retail 0x159934 to 0x15a024). */

#define _IN_GCC_LIB
#include <memory>

namespace std {
template class __default_alloc_template<true, 0>;
template class allocator<char>;
template class allocator<wchar_t>;
}

/* @implements 0x159c00 us _ZNSaIcE10deallocateEPcj
   WHAT IT DOES: std::allocator<char>::deallocate(p, n): returns a string block to the pool.
   HOW: calls the pool allocator's deallocate with the pointer and the size.
   WAITS: no
   entry: a0 = this, a1 = pointer, a2 = size; exit: nothing */

/* @implements 0x159f5c us _ZNSt24__default_alloc_templateILb1ELi0EE10reallocateEPvjj
   WHAT IT DOES: pool allocator reallocate(p, old, new): resizes a block.
   HOW: big blocks go to realloc; equal rounded sizes keep the block; otherwise allocate, copy the
   smaller size, deallocate the old block.
   WAITS: no
   entry: a0 = pointer, a1 = old size, a2 = new size; exit: v0 = block */

/* operator new (retail 0x1534a4 to 0x153558, libstdc++ new_op.cc): allocates with malloc, calls
   the new handler while that fails and throws std::bad_alloc when there is none. The libstdc++
   headers need the PSP SDK, so the two names involved are declared here. */

extern "C" void *malloc(unsigned int);

namespace std {

class bad_alloc {
public:
    bad_alloc() throw() {}
    virtual ~bad_alloc() throw();
    virtual const char *what() const throw();
};

typedef void (*new_handler)();
extern new_handler __new_handler;

}

/* @implements 0x1534a4 us _Znwj
   WHAT IT DOES: allocates size bytes (at least 1) with malloc; when malloc fails it calls the
   installed new handler and tries again, and throws std::bad_alloc when no handler is installed.
   HOW: the standard loop; the declared exception specification adds the unexpected-exception
   landing pad.
   WAITS: no
   entry: the size; exit: the block */
void *operator new(unsigned int sz) throw(std::bad_alloc)
{
    void *p;
    if (sz == 0)
        sz = 1;
    p = malloc(sz);
    while (p == 0) {
        std::new_handler handler = std::__new_handler;
        if (!handler)
            throw std::bad_alloc();
        handler();
        p = malloc(sz);
    }
    return p;
}

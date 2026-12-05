/* The standard exception classes' destructors and the ios_base::failure members that the
   libstdc++ build linked into the game (retail 0x131750 to 0x131b30). The base destructors
   (logic_error, runtime_error, exception) are the library's; each class here only resets its
   vtable pointer, runs the base destructor and, for the deleting form, frees the object. */

extern "C" char *strncpy(char *, const char *, unsigned) throw();

namespace std {

template <class C> struct char_traits {
    static void assign(C &a, const C &b) { a = b; }
};
template <class T> class allocator;

template <class C, class T = char_traits<C>, class A = allocator<C> >
class basic_string {
public:
    struct _Rep {
        unsigned length;
        unsigned capacity;
        int refcount;
        static const C _S_terminal;
    };
    const C *c_str() const
    {
        _Rep *r = reinterpret_cast<_Rep *>(p) - 1;
        T::assign(p[r->length], _Rep::_S_terminal);
        return p;
    }
    mutable C *p;
};
typedef basic_string<char> string;

class exception {
public:
    virtual ~exception() throw();
    virtual const char *what() const throw();
};

class logic_error : public exception {
public:
    virtual ~logic_error() throw();
    string _M_msg;
};
class domain_error : public logic_error {
public:
    virtual ~domain_error() throw();
};
class invalid_argument : public logic_error {
public:
    virtual ~invalid_argument() throw();
};
class length_error : public logic_error {
public:
    virtual ~length_error() throw();
};
class out_of_range : public logic_error {
public:
    virtual ~out_of_range() throw();
};
class runtime_error : public exception {
public:
    virtual ~runtime_error() throw();
    string _M_msg;
};
class range_error : public runtime_error {
public:
    virtual ~range_error() throw();
};
class overflow_error : public runtime_error {
public:
    virtual ~overflow_error() throw();
};
class underflow_error : public runtime_error {
public:
    virtual ~underflow_error() throw();
};

class ios_base {
public:
    class failure : public exception {
    public:
        explicit failure(const string &str);
        virtual ~failure() throw();
        virtual const char *what() const throw();
        char _M_name[256];
    };
};

/* @implements 0x131750 us _ZNSt12domain_errorD2Ev
   WHAT IT DOES: base-object destructor of std::domain_error.
   HOW: points the vtable at std::domain_error's, then runs std::logic_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
domain_error::~domain_error() throw() {}

/* @implements 0x131778 us _ZNSt16invalid_argumentD2Ev
   WHAT IT DOES: base-object destructor of std::invalid_argument.
   HOW: points the vtable at std::invalid_argument's, then runs std::logic_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
invalid_argument::~invalid_argument() throw() {}

/* @implements 0x1317a0 us _ZNSt12length_errorD2Ev
   WHAT IT DOES: base-object destructor of std::length_error.
   HOW: points the vtable at std::length_error's, then runs std::logic_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
length_error::~length_error() throw() {}

/* @implements 0x1317c8 us _ZNSt12out_of_rangeD2Ev
   WHAT IT DOES: base-object destructor of std::out_of_range.
   HOW: points the vtable at std::out_of_range's, then runs std::logic_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
out_of_range::~out_of_range() throw() {}

/* @implements 0x1317f0 us _ZNSt11range_errorD2Ev
   WHAT IT DOES: base-object destructor of std::range_error.
   HOW: points the vtable at std::range_error's, then runs std::runtime_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
range_error::~range_error() throw() {}

/* @implements 0x131818 us _ZNSt14overflow_errorD2Ev
   WHAT IT DOES: base-object destructor of std::overflow_error.
   HOW: points the vtable at std::overflow_error's, then runs std::runtime_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
overflow_error::~overflow_error() throw() {}

/* @implements 0x131840 us _ZNSt15underflow_errorD2Ev
   WHAT IT DOES: base-object destructor of std::underflow_error.
   HOW: points the vtable at std::underflow_error's, then runs std::runtime_error's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */
underflow_error::~underflow_error() throw() {}

/* @implements 0x131868 us _ZNSt12domain_errorD0Ev
   WHAT IT DOES: deleting destructor of std::domain_error.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x1318a0 us _ZNSt16invalid_argumentD0Ev
   WHAT IT DOES: deleting destructor of std::invalid_argument.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x1318d8 us _ZNSt12length_errorD0Ev
   WHAT IT DOES: deleting destructor of std::length_error.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x131910 us _ZNSt12out_of_rangeD0Ev
   WHAT IT DOES: deleting destructor of std::out_of_range.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x131948 us _ZNSt11range_errorD0Ev
   WHAT IT DOES: deleting destructor of std::range_error.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x131980 us _ZNSt14overflow_errorD0Ev
   WHAT IT DOES: deleting destructor of std::overflow_error.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x1319b8 us _ZNSt15underflow_errorD0Ev
   WHAT IT DOES: deleting destructor of std::underflow_error.
   HOW: the compiler's own form of the destructor above: runs it, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x1319f0 us _ZNSt8ios_base7failureC2ERKSs
   WHAT IT DOES: builds an ios_base::failure from a message string.
   HOW: copies c_str() (which writes the terminator) into the 256-byte name, then ends it with 0.
   WAITS: no
   entry: a0 = this, a1 = message string; exit: nothing */
/* @implements 0x131a48 us _ZNSt8ios_base7failureC1ERKSs
   WHAT IT DOES: the same constructor (complete object version). */
ios_base::failure::failure(const string &str)
{
    strncpy(_M_name, str.c_str(), 256);
    _M_name[255] = 0;
}
/* @implements 0x131aa0 us _ZNSt8ios_base7failureD2Ev
   WHAT IT DOES: base-object destructor of ios_base::failure.
   HOW: points the vtable at failure's, then runs std::exception's destructor.
   WAITS: no
   entry: a0 = this; exit: nothing */

/* @implements 0x131ac8 us _ZNSt8ios_base7failureD1Ev
   WHAT IT DOES: the same destructor (complete object version). */
/* @implements 0x131af0 us _ZNSt8ios_base7failureD0Ev
   WHAT IT DOES: deleting destructor of ios_base::failure.
   HOW: the destructor above, then operator delete(this).
   WAITS: no
   entry: a0 = this; exit: nothing */
ios_base::failure::~failure() throw() {}

/* @implements 0x131b28 us _ZNKSt8ios_base7failure4whatEv
   WHAT IT DOES: returns the message text (the name buffer at +4).
   WAITS: no
   entry: a0 = this; exit: v0 = message */
const char *ios_base::failure::what() const throw() { return _M_name; }

}

/* The C++ standard streams' start-up object (retail 0x131b30 to 0x13253c, libstdc++ ios_init.cc):
   std::ios_base::Init counts its users and builds the standard streams when the first one is made
   and takes them down when the last one goes. The libstdc++ headers need the PSP SDK, so the
   classes involved are declared here. */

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

namespace __gnu_cxx {

/* The stdio-backed stream buffer of the standard streams (one of three, 168 bytes each). */
class stdio_filebuf {
public:
    ~stdio_filebuf();
};

}

namespace std {

void __throw_ios_failure(const char *);

class locale {
public:
    locale() throw();
    locale(const locale &other) throw();
    ~locale() throw();
    const locale &operator=(const locale &other) throw();
private:
    void *_M_impl;
};

class ios_base {
public:
    struct _Words {
        void *_M_pword;
        long _M_iword;
        _Words() : _M_pword(0), _M_iword(0) {}
    };
    enum event {
        erase_event,
        imbue_event,
        copyfmt_event
    };
    typedef void (*event_callback)(event, ios_base &, int);
    enum {
        skipws = 1 << 12,
        dec = 1 << 1
    };
    ios_base() throw();
    ~ios_base();
    void _M_init();
    void _M_dispose_callbacks();
    locale imbue(const locale &loc);
    void _M_call_callbacks(event ev) throw();
    void register_callback(event_callback fn, int index);
    static bool sync_with_stdio(bool sync);
    _Words &_M_grow_words(int ix);
    static int xalloc() throw();
    struct _Callback_list {
        _Callback_list *_M_next;
        event_callback _M_fn;
        int _M_index;
        int _M_refcount;
        _Callback_list(event_callback fn, int index, _Callback_list *cb)
            : _M_next(cb), _M_fn(fn), _M_index(index), _M_refcount(0)
        {
        }
        int _M_remove_reference() { return __exchange_and_add(&_M_refcount, -1); }
    };
    class Init {
    public:
        Init();
        ~Init();
        static void _S_ios_create(bool sync);
        static void _S_ios_destroy();
    public:
        static int _S_refcount;
        static bool _S_synced_with_stdio;
    };

private:
    enum { _S_local_word_size = 8 };
    int _M_precision;
    int _M_width;
    int _M_flags;
    int _M_exception;
    int _M_streambuf_state;
    _Callback_list *_M_callbacks;
    _Words _M_word_zero;
    _Words _M_local_word[_S_local_word_size];
    int _M_word_size;
    _Words *_M_word;
    locale _M_ios_locale;
};

static char buf_cout[168] __attribute__((aligned(8)));
static char buf_cin[168] __attribute__((aligned(8)));
static char buf_cerr[168] __attribute__((aligned(8)));

int ios_base::Init::_S_refcount;
bool ios_base::Init::_S_synced_with_stdio = true;

/* @implements 0x131ddc us _ZNSt8ios_base4Init14_S_ios_destroyEv
   WHAT IT DOES: takes down the three standard stream buffers (output, input, error) with their
   destructors, without freeing their storage.
   WAITS: no
   entry: nothing; exit: nothing */
void ios_base::Init::_S_ios_destroy()
{
    ((__gnu_cxx::stdio_filebuf *)buf_cout)->~stdio_filebuf();
    ((__gnu_cxx::stdio_filebuf *)buf_cin)->~stdio_filebuf();
    ((__gnu_cxx::stdio_filebuf *)buf_cerr)->~stdio_filebuf();
}

/* @implements 0x131e14 us _ZNSt8ios_base4InitC2Ev
   WHAT IT DOES: counts one more user of the standard streams; the first user marks the streams
   as synchronised with stdio and builds them.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x131e60 us _ZNSt8ios_base4InitC1Ev
   WHAT IT DOES: the same constructor (complete object version). */
ios_base::Init::Init()
{
    if (_S_refcount == 0) {
        _S_synced_with_stdio = true;
        _S_ios_create(true);
    }
    ++_S_refcount;
}

/* @implements 0x131eac us _ZNSt8ios_base4InitD2Ev
   WHAT IT DOES: drops one user of the standard streams; the last one takes them down.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x131ee4 us _ZNSt8ios_base4InitD1Ev
   WHAT IT DOES: the same destructor (complete object version). */
ios_base::Init::~Init()
{
    if (--_S_refcount == 0)
        _S_ios_destroy();
}

/* @implements 0x131f1c us _ZNSt8ios_base6xallocEv
   WHAT IT DOES: hands out the next free index of a stream's user-defined word array (the first
   4 are reserved for the standard streams' own use), counting up from 4.
   HOW: an interrupt-safe add on a counter local to the function.
   WAITS: no
   entry: nothing; exit: the new index */
int ios_base::xalloc() throw()
{
    static int _S_top = 0;
    return __exchange_and_add(&_S_top, 1) + 4;
}

/* @draft 0x131f80 us _ZNSt8ios_base13_M_grow_wordsEi
   WHAT IT DOES: makes the stream's user-defined word array big enough for an index and returns
   that word. Up to 8 words live inside the stream; more are allocated, the old ones copied over
   and the old array freed. A failure to allocate, or an index of INT_MAX or over, sets the bad
   bit (and throws ios_base::failure when the exception mask asks for it) and answers the dummy
   word.
   HOW: new[] inside a catch-all.
   WAITS: no
   entry: this, the index; exit: the word
   Not exact (86 of 101 words; 400 against 404 bytes): the statements and calls match but the
   block order does not. Retail tests ix < INT_MAX and branches forward to the allocation
   (placed after the shared tail), with the bad-bit error block falling through; ours places the
   allocation first. No source shape found yet. */
ios_base::_Words &ios_base::_M_grow_words(int ix)
{
    int newsize = _S_local_word_size;
    _Words *words = _M_local_word;
    if (ix > _S_local_word_size - 1) {
        if (ix < 0x7fffffff) {
            newsize = ix + 1;
            try {
                words = new _Words[newsize];
            } catch (...) {
                _M_streambuf_state |= 1;
                if (_M_streambuf_state & _M_exception)
                    __throw_ios_failure("ios_base::_M_grow_words failure");
                return _M_word_zero;
            }
            for (int i = 0; i < _M_word_size; i++)
                words[i] = _M_word[i];
            if (_M_word && _M_word != _M_local_word) {
                delete[] _M_word;
                _M_word = 0;
            }
        } else {
            _M_streambuf_state |= 1;
            if (_M_streambuf_state & _M_exception)
                __throw_ios_failure("ios_base::_M_grow_words failure");
            return _M_word_zero;
        }
    }
    _M_word = words;
    _M_word_size = newsize;
    return _M_word[ix];
}

/* @implements 0x132114 us _ZNSt8ios_base7_M_initEv
   WHAT IT DOES: puts the stream's formatting state at its defaults: precision 6, width 0, flags
   skip-white-space and decimal, and the default locale.
   WAITS: no
   entry: this; exit: nothing */
void ios_base::_M_init()
{
    _M_precision = 6;
    _M_width = 0;
    _M_flags = skipws | dec;
    _M_ios_locale = locale();
}

/* @implements 0x132168 us _ZNSt8ios_base5imbueERKSt6locale
   WHAT IT DOES: gives the stream a new locale, tells the registered callbacks, and returns the
   old locale.
   WAITS: no
   entry: this, the new locale; exit: the old locale (returned through the hidden result) */
locale ios_base::imbue(const locale &loc)
{
    locale old = _M_ios_locale;
    _M_ios_locale = loc;
    _M_call_callbacks(imbue_event);
    return old;
}

/* @implements 0x1321d0 us _ZNSt8ios_baseC1Ev
   WHAT IT DOES: the stream base constructor: no callbacks, the dummy word cleared, the 8 local
   words cleared and in use, and the stream's locale set to the default locale.
   WAITS: no
   entry: this; exit: nothing */
ios_base::ios_base() throw()
    : _M_callbacks(0), _M_word_size(_S_local_word_size), _M_word(_M_local_word)
{
}

/* @implements 0x132288 us _ZNSt8ios_baseD2Ev
   WHAT IT DOES: takes a stream down: tells the callbacks (erase event), frees them, frees the
   user word array when it is not the one inside the stream, and releases the locale.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x132304 us _ZNSt8ios_baseD1Ev
   WHAT IT DOES: the same destructor (complete object version). */
ios_base::~ios_base()
{
    _M_call_callbacks(erase_event);
    _M_dispose_callbacks();
    if (_M_word != _M_local_word) {
        delete[] _M_word;
        _M_word = 0;
    }
}

/* @implements 0x132380 us _ZNSt8ios_base17register_callbackEPFvNS_5eventERS_iEi
   WHAT IT DOES: adds an event callback (with its index) at the head of the stream's callback
   list.
   WAITS: no
   entry: this, the callback, the index; exit: nothing */
void ios_base::register_callback(event_callback fn, int index)
{
    _M_callbacks = new _Callback_list(fn, index, _M_callbacks);
}

/* @implements 0x1323d8 us _ZNSt8ios_base17_M_call_callbacksENS_5eventE
   WHAT IT DOES: calls every registered callback with the event, the stream and the callback's
   index; an exception from a callback is swallowed.
   WAITS: no
   entry: this, the event; exit: nothing */
void ios_base::_M_call_callbacks(event ev) throw()
{
    _Callback_list *p = _M_callbacks;
    while (p) {
        try {
            (*p->_M_fn)(ev, *this, p->_M_index);
        } catch (...) {
        }
        p = p->_M_next;
    }
}

/* @implements 0x132468 us _ZNSt8ios_base20_M_dispose_callbacksEv
   WHAT IT DOES: drops the stream's reference on each callback in the list, freeing each one that
   had no other users, and empties the list.
   WAITS: no
   entry: this; exit: nothing */
void ios_base::_M_dispose_callbacks()
{
    _Callback_list *p = _M_callbacks;
    while (p && p->_M_remove_reference() == 0) {
        _Callback_list *next = p->_M_next;
        delete p;
        p = next;
    }
    _M_callbacks = 0;
}

/* @implements 0x1324e4 us _ZNSt8ios_base15sync_with_stdioEb
   WHAT IT DOES: tells whether the standard streams are synchronised with stdio and, when asked
   to stop (sync false) while they are, takes them down and builds them again unsynchronised.
   HOW: uses the start-up object's functions and flag.
   WAITS: no
   entry: sync; exit: the previous state */
bool ios_base::sync_with_stdio(bool sync)
{
    bool ret = Init::_S_synced_with_stdio;
    if (!sync && ret) {
        Init::_S_synced_with_stdio = false;
        Init::_S_ios_destroy();
        Init::_S_ios_create(Init::_S_synced_with_stdio);
    }
    return ret;
}

}

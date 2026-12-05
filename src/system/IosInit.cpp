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

class ios_base {
public:
    struct _Words {
        void *_M_pword;
        long _M_iword;
        _Words() : _M_pword(0), _M_iword(0) {}
    };
    _Words &_M_grow_words(int ix);
    static int xalloc() throw();
    class Init {
    public:
        Init();
        ~Init();
        static void _S_ios_create(bool sync);
        static void _S_ios_destroy();
    private:
        static int _S_refcount;
        static bool _S_synced_with_stdio;
    };

private:
    enum { _S_local_word_size = 8 };
    void *m_vptr;
    int m_precision;
    int m_width;
    int _M_exception;
    int _M_streambuf_state;
    void *_M_callbacks;
    _Words _M_word_zero;
    _Words _M_local_word[_S_local_word_size];
    int _M_word_size;
    _Words *_M_word;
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

}

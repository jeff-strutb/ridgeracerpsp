/* The C++ standard streams' start-up object (retail 0x131b30 to 0x13253c, libstdc++ ios_init.cc
   and ios.cc): std::ios_base::Init counts its users and builds the standard streams when the first
   one is made and takes them down when the last one goes; the ios_base members. Written through the
   toolchain's own headers (the real classes, rule 28 of the handbook). */

#define _IN_GCC_LIB
#include <ostream>
#include <istream>
#include <ext/stdio_filebuf.h>
#include <cstdio>
#include <new>
#include <limits>

namespace __gnu_cxx {
extern template class stdio_filebuf<char>;
}

namespace std {
extern istream cin;
extern ostream cout, cerr, clog;
}

namespace std {

using std::locale;

typedef char stdio_filebuf_storage[sizeof(__gnu_cxx::stdio_filebuf<char>)] __attribute__((aligned(8)));
static stdio_filebuf_storage buf_cout, buf_cin, buf_cerr;

int ios_base::Init::_S_ios_base_init;
bool ios_base::Init::_S_synced_with_stdio = true;

/* @implements 0x131ddc us _ZNSt8ios_base4Init14_S_ios_destroyEv
   WHAT IT DOES: takes down the three standard stream buffers (output, input, error) with their
   destructors, without freeing their storage.
   WAITS: no
   entry: nothing; exit: nothing */
void ios_base::Init::_S_ios_destroy()
{
    reinterpret_cast<__gnu_cxx::stdio_filebuf<char> *>(&buf_cout)->__gnu_cxx::stdio_filebuf<char>::~stdio_filebuf();
    reinterpret_cast<__gnu_cxx::stdio_filebuf<char> *>(&buf_cin)->__gnu_cxx::stdio_filebuf<char>::~stdio_filebuf();
    reinterpret_cast<__gnu_cxx::stdio_filebuf<char> *>(&buf_cerr)->__gnu_cxx::stdio_filebuf<char>::~stdio_filebuf();
}

/* @implements 0x131b30 us _ZNSt8ios_base4Init13_S_ios_createEb
   WHAT IT DOES: builds the standard streams: the three stdio-backed stream buffers (output and
   error unbuffered when synchronised with stdio, else BUFSIZ-sized; input with size 1), then cout,
   cin, cerr and clog on them, ties cin to cout and makes cerr unit-buffered.
   HOW: placement new into static storage, twice for each stream (the constructor and then
   init, as libstdc++ 3.3.3 does).
   WAITS: no
   entry: sync; exit: nothing */
void ios_base::Init::_S_ios_create(bool __sync)
{
    int __bufsize = __sync ? 0 : static_cast<int>(BUFSIZ);
    new (&buf_cout) __gnu_cxx::stdio_filebuf<char>(stdout, ios_base::out, __bufsize);
    new (&buf_cin) __gnu_cxx::stdio_filebuf<char>(stdin, ios_base::in, 1);
    new (&buf_cerr) __gnu_cxx::stdio_filebuf<char>(stderr, ios_base::out, __bufsize);
    new (&cout) ostream(reinterpret_cast<streambuf *>(&buf_cout));
    new (&cin) istream(reinterpret_cast<streambuf *>(&buf_cin));
    new (&cerr) ostream(reinterpret_cast<streambuf *>(&buf_cerr));
    new (&clog) ostream(reinterpret_cast<streambuf *>(&buf_cerr));
    cout.init(reinterpret_cast<streambuf *>(&buf_cout));
    cin.init(reinterpret_cast<streambuf *>(&buf_cin));
    cerr.init(reinterpret_cast<streambuf *>(&buf_cerr));
    clog.init(reinterpret_cast<streambuf *>(&buf_cerr));
    cin.tie(&cout);
    cerr.flags(ios_base::unitbuf);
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
    if (_S_ios_base_init == 0) {
        _S_synced_with_stdio = true;
        _S_ios_create(true);
    }
    ++_S_ios_base_init;
}

/* @implements 0x131eac us _ZNSt8ios_base4InitD2Ev
   WHAT IT DOES: drops one user of the standard streams; the last one takes them down.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x131ee4 us _ZNSt8ios_base4InitD1Ev
   WHAT IT DOES: the same destructor (complete object version). */
ios_base::Init::~Init()
{
    if (--_S_ios_base_init == 0)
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

/* @implements 0x131f80 us _ZNSt8ios_base13_M_grow_wordsEi
   WHAT IT DOES: makes the stream's user-defined word array big enough for an index and returns
   that word. Up to 8 words live inside the stream; more are allocated, the old ones copied over
   and the old array freed. A failure to allocate, or an index of INT_MAX or over, sets the bad
   bit (and throws ios_base::failure when the exception mask asks for it) and answers the dummy
   word.
   HOW: new[] inside a catch-all; the limit is numeric_limits<int>::max() (a call to the inline
   function keeps retail's run-time slt; the bare constant folds to a compare for equality).
   WAITS: no
   entry: this, the index; exit: the word*/
ios_base::_Words &ios_base::_M_grow_words(int ix)
{
    int newsize = _S_local_word_size;
    _Words *words = _M_local_word;
    if (ix > _S_local_word_size - 1) {
        if (ix < numeric_limits<int>::max()) {
            newsize = ix + 1;
            try {
                words = new _Words[newsize];
            } catch (...) {
                _M_streambuf_state |= badbit;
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
            _M_streambuf_state |= badbit;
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

/* @implements 0x1321d0 us _ZNSt8ios_baseC2Ev
   WHAT IT DOES: the stream base constructor: no callbacks, the dummy word cleared, the 8 local
   words cleared and in use, and the stream's locale set to the default locale.
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x13222c us _ZNSt8ios_baseC1Ev
   WHAT IT DOES: the same constructor (complete object version). */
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

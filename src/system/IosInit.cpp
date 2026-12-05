/* The C++ standard streams' start-up object (retail 0x131b30 to 0x13253c, libstdc++ ios_init.cc):
   std::ios_base::Init counts its users and builds the standard streams when the first one is made
   and takes them down when the last one goes. The libstdc++ headers need the PSP SDK, so the
   classes involved are declared here. */

namespace __gnu_cxx {

/* The stdio-backed stream buffer of the standard streams (one of three, 168 bytes each). */
class stdio_filebuf {
public:
    ~stdio_filebuf();
};

}

namespace std {

class ios_base {
public:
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

}

/* The char to char code conversion facet of the C++ locale (retail 0x154598 to 0x1545f8):
   std::codecvt<char, char, mbstate_t>'s constructor, built on the abstract conversion base.
   The locale headers need the PSP SDK, so the few classes involved are declared here. */

typedef unsigned int size_t;
struct mbstate_t {
    int count;
    int value;
};

namespace std {

class locale {
public:
    class facet {
    public:
        virtual ~facet();
    protected:
        explicit facet(size_t refs = 0) : references(refs ? 1 : 0) {}
    private:
        int references;
    };
};

template<typename I, typename E, typename S>
class __codecvt_abstract_base : public locale::facet {
protected:
    explicit __codecvt_abstract_base(size_t refs = 0);
    virtual ~__codecvt_abstract_base();
};

template<typename I, typename E, typename S>
class codecvt;

template<>
class codecvt<char, char, mbstate_t> : public __codecvt_abstract_base<char, char, mbstate_t> {
public:
    explicit codecvt(size_t refs = 0);
    virtual ~codecvt();
};

/* @implements 0x154598 us _ZNSt7codecvtIcc9mbstate_tEC2Ej
   WHAT IT DOES: constructs the facet: the abstract base takes the reference count request
   (stored as 0 or 1) and the object gets the facet's vtable.
   HOW: calls the base constructor with the request, then stores the vtable pointer.
   WAITS: no
   entry: this, refs; exit: nothing */
/* @implements 0x1545c8 us _ZNSt7codecvtIcc9mbstate_tEC1Ej
   WHAT IT DOES: the same constructor (complete object version). */
codecvt<char, char, mbstate_t>::codecvt(size_t refs) : __codecvt_abstract_base<char, char, mbstate_t>(refs)
{
}

}

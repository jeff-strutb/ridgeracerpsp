/* libstdc++ 3.3.3 locale.cc: the locale::_Impl implementation object (retail 0x1479c8 to
   0x1499d8, object 388). */

#define _IN_GCC_LIB
#include <locale>
#include <cstring>
#include <new>
#include <istream>
#include <ostream>

namespace std {
extern template class __locale_cache<numpunct<char> >;
namespace {
typedef char fake_facet_vec_t[28 * sizeof(void *)] __attribute__((aligned(4)));
fake_facet_vec_t facet_vec;
char name_vec[6][4];
template <class T> struct Raw { union { char b[sizeof(T)]; double d; }; };
typedef codecvt<char, char, mbstate_t> codecvt_char;
Raw<std::ctype<char> > ctype_c;
Raw<std::collate<char> > collate_c;
Raw<numpunct<char> > numpunct_c;
Raw<num_get<char> > num_get_c;
Raw<num_put<char> > num_put_c;
Raw<codecvt_char> codecvt_c;
Raw<moneypunct<char, true> > moneypunct_tc;
Raw<moneypunct<char, false> > moneypunct_fc;
Raw<money_get<char> > money_get_c;
Raw<money_put<char> > money_put_c;
Raw<__timepunct<char> > timepunct_c;
Raw<time_get<char> > time_get_c;
Raw<time_put<char> > time_put_c;
Raw<std::messages<char> > messages_c;
Raw<__locale_cache<numpunct<char> > > numpunct_cache_c;
}
}

namespace std {

/* @implements 0x1479c8 us _ZNSt6locale5_ImplD2Ev
   WHAT IT DOES: locale::_Impl destructor: drops every facet reference, deletes the cache objects, the facet array and the category names.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
/* @implements 0x147af4 us _ZNSt6locale5_ImplD1Ev
   WHAT IT DOES: locale::_Impl destructor: drops every facet reference, deletes the cache objects, the facet array and the category names.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
locale::_Impl::~_Impl() throw()
{
    if (_M_facets) {
        for (size_t __i = 0; __i < _M_facets_size; ++__i)
            if (_M_facets[__i])
                _M_facets[__i]->_M_remove_reference();
        for (size_t __i = _M_facets_size; __i < 2 * _M_facets_size; ++__i)
            delete (__locale_cache_base *)_M_facets[__i];
    }
    delete[] _M_facets;
    for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i)
        delete[] _M_names[__i];
}

/* @implements 0x147c20 us _ZNSt6locale5_ImplC2ERKS0_j
   WHAT IT DOES: locale::_Impl copy-with-refs constructor: copies the facet array (adding a reference to each) and duplicates the category names.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
/* @implements 0x147d80 us _ZNSt6locale5_ImplC1ERKS0_j
   WHAT IT DOES: locale::_Impl copy-with-refs constructor: copies the facet array (adding a reference to each) and duplicates the category names.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
locale::_Impl::_Impl(const _Impl &__imp, size_t __refs)
    : _M_references(__refs), _M_facets(0), _M_facets_size(__imp._M_facets_size)
{
    for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i)
        _M_names[__i] = 0;
    try {
        _M_facets = new facet *[_M_facets_size * 2];
        for (size_t __i = 0; __i < _M_facets_size * 2; ++__i)
            _M_facets[__i] = 0;
        for (size_t __i = 0; __i < _M_facets_size; ++__i) {
            _M_facets[__i] = __imp._M_facets[__i];
            if (_M_facets[__i])
                _M_facets[__i]->_M_add_reference();
        }
        for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
            char *__new = new char[strlen(__imp._M_names[__i]) + 1];
            strcpy(__new, __imp._M_names[__i]);
            _M_names[__i] = __new;
        }
    } catch (...) {
        this->~_Impl();
        __throw_exception_again;
    }
}

/* @implements 0x1495b8 us _ZNSt6locale5_Impl21_M_replace_categoriesEPKS0_j
   WHAT IT DOES: locale::_Impl::_M_replace_categories: for each category in the mask, takes the other locale's facets and name.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
void locale::_Impl::_M_replace_categories(const _Impl *__imp, category __cat)
{
    for (size_t __ix = 0; __ix < _S_categories_size + _S_extra_categories_size; ++__ix) {
        if ((1 << __ix) & __cat) {
            _M_replace_category(__imp, _S_facet_categories[__ix]);
            if (strcmp(_M_names[__ix], "*") != 0
                && strcmp(__imp->_M_names[__ix], "*") != 0) {
                char *__new = new char[strlen(__imp->_M_names[__ix]) + 1];
                strcpy(__new, __imp->_M_names[__ix]);
                delete[] _M_names[__ix];
                _M_names[__ix] = __new;
            }
        }
    }
}

/* @implements 0x1496e0 us _ZNSt6locale5_Impl19_M_replace_categoryEPKS0_PKPKNS_2idE
   WHAT IT DOES: locale::_Impl::_M_replace_category: replaces each facet of a null-terminated id list.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
void locale::_Impl::_M_replace_category(const _Impl *__imp, const locale::id *const *__idpp)
{
    for (; *__idpp; ++__idpp)
        _M_replace_facet(__imp, *__idpp);
}

/* @implements 0x149748 us _ZNSt6locale5_Impl16_M_replace_facetEPKS0_PKNS_2idE
   WHAT IT DOES: locale::_Impl::_M_replace_facet: copies one facet from the other locale, throwing runtime_error if it has none.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
void locale::_Impl::_M_replace_facet(const _Impl *__imp, const locale::id *__idp)
{
    size_t __index = __idp->_M_id();
    if ((__index > (__imp->_M_facets_size - 1)) || !__imp->_M_facets[__index])
        __throw_runtime_error("no locale facet");
    _M_install_facet(__idp, __imp->_M_facets[__index]);
}

/* @implements 0x14981c us _ZNSt6locale5_Impl16_M_install_facetEPKNS_2idEPNS_5facetE
   WHAT IT DOES: locale::_Impl::_M_install_facet: stores a facet by id, growing the facet and cache arrays when the id is past the end.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
void locale::_Impl::_M_install_facet(const locale::id *__idp, facet *__fp)
{
    if (__fp) {
        size_t __index = __idp->_M_id();
        if (__index > _M_facets_size - 1) {
            const size_t __new_size = __index + 4;
            facet **__oldf = _M_facets;
            facet **__newf = new facet *[2 * __new_size];
            for (size_t __i = 0; __i < _M_facets_size; ++__i)
                __newf[__i] = _M_facets[__i];
            for (size_t __i2 = _M_facets_size; __i2 < __new_size; ++__i2)
                __newf[__i2] = 0;
            for (size_t __i3 = 0; __i3 < _M_facets_size; ++__i3)
                __newf[__new_size + __i3] = _M_facets[_M_facets_size + __i3];
            for (size_t __i4 = _M_facets_size; __i4 < __new_size; ++__i4)
                __newf[__new_size + __i4] = 0;
            _M_facets_size = __new_size;
            _M_facets = __newf;
            delete[] __oldf;
        }
        __fp->_M_add_reference();
        facet *&__fpr = _M_facets[__index];
        if (__fpr)
            __fpr->_M_remove_reference();
        __fpr = __fp;
    }
}

/* @implements 0x147ee0 us _ZNSt6locale5_ImplC2EPKcj
   WHAT IT DOES: locale::_Impl named-locale constructor: names every category and builds the 14 standard facets of a locale named S.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
/* @implements 0x1484b0 us _ZNSt6locale5_ImplC1EPKcj
   WHAT IT DOES: locale::_Impl named-locale constructor: names every category and builds the 14 standard facets of a locale named S.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
locale::_Impl::_Impl(const char *__s, size_t __refs)
    : _M_references(__refs), _M_facets_size(14)
{
    __c_locale __cloc;
    locale::facet::_S_create_c_locale(__cloc, __s);
    _M_facets = 0;
    for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i)
        _M_names[__i] = 0;

    try {
        _M_facets = new facet *[_M_facets_size * 2];
        for (size_t __i = 0; __i < _M_facets_size * 2; ++__i)
            _M_facets[__i] = 0;

        size_t __len = strlen(__s);
        if (!strchr(__s, ';')) {
            for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
                _M_names[__i] = new char[__len + 1];
                strcpy(_M_names[__i], __s);
            }
        } else {
            const char *__beg = __s;
            for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
                __beg = strchr(__beg, '=') + 1;
                const char *__end = strchr(__beg, ';');
                if (!__end)
                    __end = __s + __len;
                char *__new = new char[__end - __beg + 1];
                memcpy(__new, __beg, __end - __beg);
                __new[__end - __beg] = '\0';
                _M_names[__i] = __new;
            }
        }

        _M_init_facet(new std::ctype<char>(__cloc, 0, false));
        _M_init_facet(new codecvt<char, char, mbstate_t>);
        _M_init_facet(new numpunct<char>(__cloc));
        _M_init_facet(new num_get<char>);
        _M_init_facet(new num_put<char>);
        _M_init_facet(new std::collate<char>(__cloc));
        _M_init_facet(new moneypunct<char, false>(__cloc, __s));
        _M_init_facet(new moneypunct<char, true>(__cloc, __s));
        _M_init_facet(new money_get<char>);
        _M_init_facet(new money_put<char>);
        _M_init_facet(new __timepunct<char>(__cloc, __s, 0));
        _M_init_facet(new time_get<char>);
        _M_init_facet(new time_put<char>);
        _M_init_facet(new std::messages<char>(__cloc, __s, 0));
        locale::facet::_S_destroy_c_locale(__cloc);
    } catch (...) {
        locale::facet::_S_destroy_c_locale(__cloc);
        this->~_Impl();
        __throw_exception_again;
    }
}

/* @implements 0x148a80 us _ZNSt6locale5_ImplC2EPPNS_5facetEjb
   WHAT IT DOES: locale::_Impl classic-locale constructor: builds the "C" locale's facets in static storage.
   HOW: libstdc++ 3.3.3 locale_init.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
/* @implements 0x14901c us _ZNSt6locale5_ImplC1EPPNS_5facetEjb
   WHAT IT DOES: locale::_Impl classic-locale constructor: builds the "C" locale's facets in static storage.
   HOW: libstdc++ 3.3.3 locale_init.cc written from the library source.
   WAITS: no
   entry/exit: see the library source */
locale::_Impl::_Impl(facet **, size_t __refs, bool) : _M_references(__refs), _M_facets_size(14)
{
    facet::_S_c_name[1] = '\0';
    facet::_S_c_name[0] = 'C';
    facet::_S_create_c_locale(facet::_S_c_locale, facet::_S_c_name);
    _M_facets = new (&facet_vec) facet *[_M_facets_size * 2];
    for (size_t __i = 0; __i < _M_facets_size * 2; ++__i)
        _M_facets[__i] = 0;

    for (size_t __i = 0; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
        _M_names[__i] = name_vec[__i];
        strcpy(_M_names[__i], facet::_S_c_name);
    }

    _M_init_facet(new (&ctype_c) std::ctype<char>(0, false, 1));
    _M_init_facet(new (&codecvt_c) codecvt<char, char, mbstate_t>(1));
    _M_init_facet(new (&numpunct_c) numpunct<char>(1));
    _M_init_facet(new (&num_get_c) num_get<char>(1));
    _M_init_facet(new (&num_put_c) num_put<char>(1));
    _M_init_facet(new (&collate_c) std::collate<char>(1));
    _M_init_facet(new (&moneypunct_fc) moneypunct<char, false>(1));
    _M_init_facet(new (&moneypunct_tc) moneypunct<char, true>(1));
    _M_init_facet(new (&money_get_c) money_get<char>(1));
    _M_init_facet(new (&money_put_c) money_put<char>(1));
    _M_init_facet(new (&timepunct_c) __timepunct<char>(1));
    _M_init_facet(new (&time_get_c) time_get<char>(1));
    _M_init_facet(new (&time_put_c) time_put<char>(1));
    _M_init_facet(new (&messages_c) std::messages<char>(1));

    locale __loc(this);
    _M_add_reference();
    __locale_cache<numpunct<char> > *__npc =
        new (&numpunct_cache_c) __locale_cache<numpunct<char> >(__loc, true);
    _M_install_cache(__npc, numpunct<char>::id._M_id());
}

}

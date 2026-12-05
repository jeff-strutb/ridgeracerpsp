/* libstdc++ 3.3.3 locale.cc and locale_init.cc, the std::locale class itself (retail 0x135b0c to
   0x137800, object 385): the constructors that take a name or a pair of locales, the destructor,
   assignment, name, comparison, global and classic, and the reference-count release of a facet.
   Written from the library source through the toolchain's own headers. */

#define _IN_GCC_LIB
#include <locale>
#include <cstring>
#include <cstdlib>
#include <clocale>
#include <new>
#include <string>
#include <stdexcept>

namespace std {

namespace {
template <class T> struct Raw { union { char b[sizeof(T)]; double d; }; };
Raw<locale::_Impl> c_locale_impl;
Raw<locale> c_locale;
}

/* @implements 0x135b0c us _ZNSt6localeC2EPNS_5_ImplE
   WHAT IT DOES: locale(_Impl*), base object: wraps an implementation object without adding a reference (used for the classic and global locales).
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
/* @implements 0x135b14 us _ZNSt6localeC1EPNS_5_ImplE
   WHAT IT DOES: the same constructor (complete object version).
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
locale::locale(_Impl *__ip) throw() : _M_impl(__ip)
{
}

/* @draft 0x135b1c us _ZNSt6localeC2EPKc
   WHAT IT DOES: locale(const char*): "C"/"POSIX" share the classic locale, a name builds a new
   implementation, "" builds one from the environment (LC_ALL, LANG, then each LC_* variable);
   a null name throws runtime_error.
   Not exact (120 of 503 words, same size): instructions, order and control flow agree; only the
   register numbers differ. Retail keeps getenv's result in s0, where the parameter lived; ours
   puts it in a register of its own (s3), which moves every later saved register. Cause not found. */
/* @draft 0x1362f8 us _ZNSt6localeC1EPKc
   WHAT IT DOES: the same constructor (complete object version). */
locale::locale(const char *__s)
{
    if (__s) {
        _S_initialize();
        if (strcmp(__s, "C") == 0 || strcmp(__s, "POSIX") == 0)
            (_M_impl = _S_classic)->_M_add_reference();
        else if (strcmp(__s, "") != 0)
            _M_impl = new _Impl(__s, 1);
        else {
            char *__env = getenv("LC_ALL");
            if (__env && strcmp(__env, "") != 0) {
                if (strcmp(__env, "C") == 0 || strcmp(__env, "POSIX") == 0)
                    (_M_impl = _S_classic)->_M_add_reference();
                else
                    _M_impl = new _Impl(__env, 1);
            } else {
                string __lang;
                __env = getenv("LANG");
                if (!__env || strcmp(__env, "") == 0 || strcmp(__env, "C") == 0
                    || strcmp(__env, "POSIX") == 0)
                    __lang = "C";
                else
                    __lang = __env;

                size_t __i = 0;
                if (__lang == "C") {
                    for (; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
                        __env = getenv(_S_categories[__i]);
                        if (__env && strcmp(__env, "") != 0 && strcmp(__env, "C") != 0
                            && strcmp(__env, "POSIX") != 0)
                            break;
                    }
                } else {
                    for (; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
                        __env = getenv(_S_categories[__i]);
                        if (__env && strcmp(__env, "") != 0 && __lang != __env)
                            break;
                    }
                }

                if (__i < _S_categories_size + _S_extra_categories_size) {
                    string __str;
                    for (size_t __j = 0; __j < __i; ++__j) {
                        __str += _S_categories[__j];
                        __str += '=';
                        __str += __lang;
                        __str += ';';
                    }
                    __str += _S_categories[__i];
                    __str += '=';
                    __str += __env;
                    __str += ';';
                    ++__i;
                    for (; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
                        __env = getenv(_S_categories[__i]);
                        if (!__env || strcmp(__env, "") == 0) {
                            __str += _S_categories[__i];
                            __str += '=';
                            __str += __lang;
                            __str += ';';
                        } else if (strcmp(__env, "C") == 0 || strcmp(__env, "POSIX") == 0) {
                            __str += _S_categories[__i];
                            __str += "=C;";
                        } else {
                            __str += _S_categories[__i];
                            __str += '=';
                            __str += __env;
                            __str += ';';
                        }
                    }
                    __str.erase(__str.end() - 1);
                    _M_impl = new _Impl(__str.c_str(), 1);
                } else if (__lang == "C")
                    (_M_impl = _S_classic)->_M_add_reference();
                else
                    _M_impl = new _Impl(__lang.c_str(), 1);
            }
        }
    } else
        __throw_runtime_error("attempt to create locale from NULL name");
}


/* @implements 0x136ad4 us _ZNSt6localeC2ERKS_PKcj
   WHAT IT DOES: locale(base, name, category): builds the named locale, then takes the categories from it over a copy of base.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
/* @implements 0x136b48 us _ZNSt6localeC1ERKS_PKcj
   WHAT IT DOES: the same constructor (complete object version).
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
locale::locale(const locale &__base, const char *__s, category __cat)
{
    locale __add(__s);
    _M_coalesce(__base, __add, __cat);
}

/* @implements 0x136bbc us _ZNSt6localeC2ERKS_S1_j
   WHAT IT DOES: locale(base, other, category): a copy of base with the categories replaced from other.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
/* @implements 0x136bd8 us _ZNSt6localeC1ERKS_S1_j
   WHAT IT DOES: the same constructor (complete object version).
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
locale::locale(const locale &__other, const locale &__one, category __cat)
{
    _M_coalesce(__other, __one, __cat);
}

/* @implements 0x136bf4 us _ZNSt6localeD2Ev
   WHAT IT DOES: ~locale: drops the reference on the implementation; the last one destroys and frees it.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
/* @implements 0x136c94 us _ZNSt6localeD1Ev
   WHAT IT DOES: the same destructor (complete object version).
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
locale::~locale() throw()
{
    _M_impl->_M_remove_reference();
}

/* @implements 0x136f2c us _ZNSt6localeaSERKS_
   WHAT IT DOES: locale::operator=: takes a reference on the other implementation, releases its own, copies the pointer.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
const locale &locale::operator=(const locale &__other) throw()
{
    __other._M_impl->_M_add_reference();
    _M_impl->_M_remove_reference();
    _M_impl = __other._M_impl;
    return *this;
}

/* @implements 0x136d34 us _ZNKSt6localeeqERKS_
   WHAT IT DOES: locale::operator==: same implementation, or both have the same (non-"*") name.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
bool locale::operator==(const locale &__rhs) const throw()
{
    string __name = this->name();
    return (_M_impl == __rhs._M_impl || (__name != "*" && __name == __rhs.name()));
}

/* @implements 0x137010 us _ZNSt6locale6globalERKS_
   WHAT IT DOES: locale::global: makes the argument the global locale (and the C library locale when it has one name) and returns the previous one.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
locale locale::global(const locale &__other)
{
    _S_initialize();
    _Impl *__old = _S_global;
    __other._M_impl->_M_add_reference();
    _S_global = __other._M_impl;
    if (_S_global->_M_check_same_name() && (strcmp(_S_global->_M_names[0], "*") != 0))
        setlocale(LC_ALL, __other.name().c_str());
    return locale(__old);
}

/* @implements 0x1371bc us _ZNKSt6locale4nameEv
   WHAT IT DOES: locale::name: the single name when all categories agree, else "LC_CTYPE=x;LC_NUMERIC=y;..." for the categories.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
string locale::name() const
{
    string __ret;
    if (_M_impl->_M_check_same_name())
        __ret = _M_impl->_M_names[0];
    else {
        __ret += _S_categories[0];
        __ret += '=';
        __ret += _M_impl->_M_names[0];
        for (size_t __i = 1; __i < _S_categories_size + _S_extra_categories_size; ++__i) {
            __ret += ';';
            __ret += _S_categories[__i];
            __ret += '=';
            __ret += _M_impl->_M_names[__i];
        }
    }
    return __ret;
}

/* @implements 0x1373e0 us _ZNSt6locale7classicEv
   WHAT IT DOES: locale::classic: builds the classic ("C") locale on first use and returns it; it is also the first global locale.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
const locale &locale::classic()
{
    if (!_S_classic) {
        try {
            _S_classic = new (&c_locale_impl) _Impl(0, 2, true);
            _S_global = _S_classic;
            new (&c_locale) locale(_S_classic);
        } catch (...) {
            if (_S_classic)
                _S_classic->~_Impl();
            _S_classic = _S_global = 0;
            __throw_exception_again;
        }
    }
    return *reinterpret_cast<locale *>(&c_locale);
}

/* @implements 0x1374bc us _ZNSt6locale11_M_coalesceERKS_S1_j
   WHAT IT DOES: locale::_M_coalesce: the implementation becomes a copy of base with the categories in the mask taken from add.
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
void locale::_M_coalesce(const locale &__base, const locale &__add, category __cat)
{
    __cat = _S_normalize_category(__cat);
    _M_impl = new _Impl(*__base._M_impl, 1);
    try {
        _M_impl->_M_replace_categories(__add._M_impl, __cat);
    } catch (...) {
        _M_impl->_M_remove_reference();
        __throw_exception_again;
    }
}

/* @implements 0x1375d4 us _ZNSt6locale21_S_normalize_categoryEj
   WHAT IT DOES: locale::_S_normalize_category: turns a C LC_* value into the C++ category mask, or throws "bad locale category".
   HOW: libstdc++ 3.3.3 locale.cc written from the library source.
   WAITS: no */
locale::category locale::_S_normalize_category(category __cat)
{
    int __ret = 0;
    if (__cat == none || (__cat && (__cat & all) && !(__cat & ~all)))
        __ret = __cat;
    else {
        switch (__cat) {
        case LC_COLLATE:
            __ret = collate;
            break;
        case LC_CTYPE:
            __ret = ctype;
            break;
        case LC_MONETARY:
            __ret = monetary;
            break;
        case LC_NUMERIC:
            __ret = numeric;
            break;
        case LC_TIME:
            __ret = time;
            break;
        case LC_ALL:
            __ret = all;
            break;
        default:
            __throw_runtime_error("bad locale category");
        }
    }
    return __ret;
}

}

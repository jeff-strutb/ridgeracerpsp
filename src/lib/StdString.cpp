/* std::string (std::basic_string<char>) as the game's libstdc++ 3.3 left it in the link: the
   out-of-line members the program uses that the library fingerprints do not cover
   (retail 0x14d310 to 0x151460). The code is the library's own template from <string>, so
   the source is one explicit instantiation of the whole class and each function below is the
   member of it that retail holds at the address in its tag; the header supplies the body.
   Instantiating one member alone compiles it differently (callees not yet emitted are
   inlined), so the class is instantiated whole. _IN_GCC_LIB makes the PSP port's thread header
   declare its own kernel calls (the SDK header is not needed). */
#define _IN_GCC_LIB
#include <string>

template class std::basic_string<char>;

/* The template members the program's own code used. They are not part of the class
   instantiation, so they are named here: the iterator range constructors over the four
   iterator kinds, and the _M_replace they reach. */
typedef std::string S;
template S::basic_string(char*, char*, const std::allocator<char>&);
template S::basic_string(const char*, const char*, const std::allocator<char>&);
template S::basic_string(S::iterator, S::iterator, const std::allocator<char>&);
template S::basic_string(S::const_iterator, S::const_iterator, const std::allocator<char>&);
template S& S::_M_replace<S::iterator>(S::iterator, S::iterator, S::iterator, S::iterator, std::input_iterator_tag);
template S& S::_M_replace<S::const_iterator>(S::iterator, S::iterator, S::const_iterator, S::const_iterator, std::input_iterator_tag);
template S& S::_M_replace<char*>(S::iterator, S::iterator, char*, char*, std::input_iterator_tag);
template S& S::_M_replace<const char*>(S::iterator, S::iterator, const char*, const char*, std::input_iterator_tag);
template S& S::_M_replace_safe<S::iterator>(S::iterator, S::iterator, S::iterator, S::iterator);
template S& S::_M_replace_safe<S::const_iterator>(S::iterator, S::iterator, S::const_iterator, S::const_iterator);
template S& S::_M_replace_safe<char*>(S::iterator, S::iterator, char*, char*);
template S& S::_M_replace_safe<const char*>(S::iterator, S::iterator, const char*, const char*);

/* The two iterator equality tests the program's code left out of line. */
template bool __gnu_cxx::operator==<char*, const char*, S>(const __gnu_cxx::__normal_iterator<char*, S>&, const __gnu_cxx::__normal_iterator<const char*, S>&);
template bool __gnu_cxx::operator==<char*, S>(const __gnu_cxx::__normal_iterator<char*, S>&, const __gnu_cxx::__normal_iterator<char*, S>&);

/* @implements 0x1509ec us _ZN9__gnu_cxxeqIPcSsEEbRKNS_17__normal_iteratorIT_T0_EES7_
   WHAT IT DOES: libstdc++ 3.3.3 operator== of two string iterators (char*): compares the underlying pointers.
   HOW: the library template body from the compiler's own <string>.
   WAITS: no */
/* @implements 0x14d310 us _ZNKSs7_M_dataEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d330 us _ZNKSs9_M_ibeginEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d4d0 us _ZNKSs13get_allocatorEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d54c us _ZNSs4_Rep15_M_set_sharableEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d760 us _ZNSs12_Alloc_hiderC2EPcRKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d768 us _ZNSs12_Alloc_hiderC1EPcRKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14e120 us _ZNKSs5beginEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14f9b0 us _ZNKSs4dataEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14e228 us _ZNKSs6lengthEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14e158 us _ZNKSs3endEv
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d464 us _ZNSs13_S_copy_charsEPcN9__gnu_cxx17__normal_iteratorIS_SsEES2_
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d480 us _ZNSs13_S_copy_charsEPcPKcS1_
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d49c us _ZNSs13_S_copy_charsEPcN9__gnu_cxx17__normal_iteratorIPKcSsEES4_
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14dff0 us _ZNSsaSEPKc
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14e6e0 us _ZNSspLEPKc
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d8cc us _ZNSsC1ERKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14dcd4 us _ZNSsC1EPKcjRKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14de5c us _ZNSsC1EjcRKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14f900 us _ZNSsC1IN9__gnu_cxx17__normal_iteratorIPcSsEEEET_S4_RKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x150a54 us _ZNSsC1IPcEET_S1_RKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x150afc us _ZNSsC1IPKcEET_S2_RKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x150ba4 us _ZNSsC1IN9__gnu_cxx17__normal_iteratorIPKcSsEEEET_S5_RKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14dd98 us _ZNSsC1EPKcRKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14f630 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_PKcS4_
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14f6a8 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_S2_S2_
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14f720 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_NS0_IPKcSsEES5_
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14dab0 us _ZNSsC1ERKSsjj
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14dbe4 us _ZNSsC1ERKSsjjRKSaIcE
   WHAT IT DOES: libstdc++ 3.3.3 std::string member, the out-of-line copy this object holds.
   HOW: the library template body from the compiler's own <string>, instantiated whole.
   WAITS: no */
/* @implements 0x14d3f4 us _ZNKSs7_M_foldEjj
   WHAT IT DOES: clamps a count to what is left of the string after pos
   HOW: returns min(n, size() - pos)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d448 us _ZNSs13_S_copy_charsEPcS_S_
   WHAT IT DOES: copies the chars k1..k2 to p (char* range form)
   HOW: memcpy of k2 - k1
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d4d8 us _ZNSs4_Rep10_M_refdataEv
   WHAT IT DOES: address of the character data that follows a string's header
   HOW: returns this + 1 (12 bytes on)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d554 us _ZNSs9_M_mutateEjjj
   WHAT IT DOES: opens a gap of len2 chars where len1 chars were at pos, reallocating when the string is shared or too small
   HOW: basic_string::_M_mutate(pos, len1, len2)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d704 us _ZNSs12_M_leak_hardEv
   WHAT IT DOES: makes the string's buffer unshared and marks it leaked, for operator[] and begin
   HOW: reserves a private copy when shared, then sets the leaked refcount
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d754 us _ZNSs12_S_empty_repEv
   WHAT IT DOES: the shared empty rep every empty string points at
   HOW: returns the address of _S_empty_rep_storage
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d880 us _ZNSsC2ERKSaIcE
   WHAT IT DOES: string(alloc): an empty string of the given allocator
   HOW: builds the empty rep through _S_construct(0, 0, a)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d950 us _ZNSsC2ERKSs
   WHAT IT DOES: copy constructor, base-object form
   HOW: shares the other string's rep (refcopy), or clones it when the rep is leaked
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14d9b4 us _ZNSsC1ERKSs
   WHAT IT DOES: copy constructor, complete-object form
   HOW: same body as the base-object form
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14da18 us _ZNSsC2ERKSsjj
   WHAT IT DOES: string(str, pos, n): a substring copy
   HOW: checks pos, folds n, constructs from the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14db48 us _ZNSsC2ERKSsjjRKSaIcE
   WHAT IT DOES: string(str, pos, n, alloc): a substring copy with an allocator
   HOW: checks pos, folds n, constructs from the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14dc80 us _ZNSsC2EPKcjRKSaIcE
   WHAT IT DOES: string(s, n, alloc): the first n chars of a C string
   HOW: constructs from the range s .. s+n
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14dd28 us _ZNSsC2EPKcRKSaIcE
   WHAT IT DOES: string(s, alloc): a C string
   HOW: constructs from the range s .. s+strlen(s)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14de08 us _ZNSsC2EjcRKSaIcE
   WHAT IT DOES: string(n, c, alloc): n copies of a char
   HOW: constructs through _S_construct(n, c, a)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14deb0 us _ZNSsD2Ev
   WHAT IT DOES: destructor, base-object form
   HOW: drops the rep's reference (atomically) and frees the rep when it was the last
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14df20 us _ZNSsD1Ev
   WHAT IT DOES: destructor, complete-object form
   HOW: same body as the base-object form
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14df90 us _ZNSsaSERKSs
   WHAT IT DOES: operator=(const string&)
   HOW: returns assign(str)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14dfac us _ZNSsaSEPKc
   WHAT IT DOES: operator=(const char*)
   HOW: returns assign(s, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e09c us _ZNSsaSEc
   WHAT IT DOES: operator=(char)
   HOW: returns replace(begin, end, 1, c)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e168 us _ZNSs6rbeginEv
   WHAT IT DOES: rbegin()
   HOW: returns reverse_iterator(end())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e198 us _ZNKSs6rbeginEv
   WHAT IT DOES: rbegin() const
   HOW: returns const_reverse_iterator(end())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e1c8 us _ZNSs4rendEv
   WHAT IT DOES: rend()
   HOW: returns reverse_iterator(begin())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e1f8 us _ZNKSs4rendEv
   WHAT IT DOES: rend() const
   HOW: returns const_reverse_iterator(begin())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e240 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_S1_S1_
   WHAT IT DOES: replace(i1, i2, k1, k2): replaces the range with the chars k1..k2
   HOW: replace(i1 - begin, i2 - i1, k1, k2 - k1)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e438 us _ZNSs6resizeEj
   WHAT IT DOES: resize(n): resize(n, char())
   HOW: calls resize(n, 0)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e454 us _ZNSs7reserveEj
   WHAT IT DOES: reserve(n): makes the capacity at least n
   HOW: clones the rep with room for n when it is shared or too small
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e680 us _ZNSspLERKSs
   WHAT IT DOES: operator+=(const string&)
   HOW: returns append(str)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e69c us _ZNSspLEPKc
   WHAT IT DOES: operator+=(const char*)
   HOW: returns append(s, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14e800 us _ZNSs6appendERKSsjj
   WHAT IT DOES: append(str, pos, n): appends a substring
   HOW: checks pos, folds n, appends the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14ea1c us _ZNSs9push_backEc
   WHAT IT DOES: appends one char
   HOW: replace(end, end, 1, c)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14eb4c us _ZNSs6assignERKSsjj
   WHAT IT DOES: assign(str, pos, n): assigns a substring
   HOW: checks pos, folds n, assigns the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14ed44 us _ZNSs6insertEjRKSsjj
   WHAT IT DOES: insert(pos1, str, pos2, n): inserts a substring of str
   HOW: checks both positions, folds n, inserts the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f154 us _ZNSs7replaceEjjRKSs
   WHAT IT DOES: replace(pos, n, str)
   HOW: replace(pos, n, str.data(), str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f174 us _ZNSs7replaceEjjRKSsjj
   WHAT IT DOES: replace(pos1, n1, str, pos2, n2): replaces with a substring of str
   HOW: checks both positions, folds both counts, calls replace(pos1, n1, data + pos2, n2)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f22c us _ZNSs7replaceEjjPKcj
   WHAT IT DOES: replace(pos, n1, s, n2): replaces n1 chars at pos with the n2 chars of s
   HOW: throws out_of_range or length_error, then replaces in place or through _M_mutate
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f384 us _ZNSs7replaceEjjPKc
   WHAT IT DOES: replace(pos, n, s)
   HOW: replace(pos, n, s, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f4e4 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_RKSs
   WHAT IT DOES: replace(i1, i2, str)
   HOW: replace(i1, i2, str.data(), str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f504 us _ZNSs7replaceEN9__gnu_cxx17__normal_iteratorIPcSsEES2_PKc
   WHAT IT DOES: replace(i1, i2, s)
   HOW: replace(i1, i2, s, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f818 us _ZNKSs4copyEPcjj
   WHAT IT DOES: copy(s, n, pos): copies up to n chars from pos into a buffer
   HOW: throws out_of_range when pos is past the end, memcpy of the clamped count
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14f8ac us _ZNSsC2IN9__gnu_cxx17__normal_iteratorIPcSsEEEET_S4_RKSaIcE
   WHAT IT DOES: string(first, last, alloc) over string iterators
   HOW: builds the rep through _S_construct for the iterator range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fa48 us _ZNKSs4findERKSsj
   WHAT IT DOES: find(str, pos)
   HOW: find(str.data(), pos, str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fa68 us _ZNKSs4findEPKcj
   WHAT IT DOES: find(s, pos)
   HOW: find(s, pos, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fabc us _ZNKSs4findEcj
   WHAT IT DOES: find(c, pos): the first c at or after pos
   HOW: scans forward for c, npos when none
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fb24 us _ZNKSs5rfindERKSsj
   WHAT IT DOES: rfind(str, pos)
   HOW: rfind(str.data(), pos, str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fbe4 us _ZNKSs5rfindEPKcj
   WHAT IT DOES: rfind(s, pos)
   HOW: rfind(s, pos, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fc38 us _ZNKSs5rfindEcj
   WHAT IT DOES: rfind(c, pos): the last c at or before pos
   HOW: scans backward for c, npos when none
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fca4 us _ZNKSs13find_first_ofERKSsj
   WHAT IT DOES: find_first_of(str, pos)
   HOW: find_first_of(str.data(), pos, str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fd64 us _ZNKSs13find_first_ofEPKcj
   WHAT IT DOES: find_first_of(s, pos)
   HOW: find_first_of(s, pos, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fdb8 us _ZNKSs13find_first_ofEcj
   WHAT IT DOES: find_first_of(c, pos)
   HOW: returns find(c, pos)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fdd4 us _ZNKSs12find_last_ofERKSsj
   WHAT IT DOES: find_last_of(str, pos)
   HOW: find_last_of(str.data(), pos, str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14fe98 us _ZNKSs12find_last_ofEPKcj
   WHAT IT DOES: find_last_of(s, pos)
   HOW: find_last_of(s, pos, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14feec us _ZNKSs12find_last_ofEcj
   WHAT IT DOES: find_last_of(c, pos)
   HOW: returns rfind(c, pos)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14ff08 us _ZNKSs17find_first_not_ofERKSsj
   WHAT IT DOES: find_first_not_of(str, pos)
   HOW: find_first_not_of(str.data(), pos, str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x14ffb8 us _ZNKSs17find_first_not_ofEPKcj
   WHAT IT DOES: find_first_not_of(s, pos)
   HOW: find_first_not_of(s, pos, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150060 us _ZNKSs16find_last_not_ofERKSsj
   WHAT IT DOES: find_last_not_of(str, pos)
   HOW: find_last_not_of(str.data(), pos, str.size())
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150118 us _ZNKSs16find_last_not_ofEPKcj
   WHAT IT DOES: find_last_not_of(s, pos)
   HOW: find_last_not_of(s, pos, strlen(s))
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x15016c us _ZNKSs16find_last_not_ofEcj
   WHAT IT DOES: find_last_not_of(c, pos)
   HOW: scans backward for a char other than c, npos when none
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x15024c us _ZNKSs7compareERKSs
   WHAT IT DOES: compare(str)
   HOW: memcmp of the common length, then the length difference
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1502a0 us _ZNKSs7compareEjjRKSs
   WHAT IT DOES: compare(pos, n, str)
   HOW: folds n after the range check, memcmp over the shorter, then the length difference
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x15036c us _ZNKSs7compareEjjRKSsjj
   WHAT IT DOES: compare(pos1, n1, str, pos2, n2)
   HOW: checks both ranges, memcmp over the shorter, then the length difference
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150474 us _ZNKSs7compareEPKc
   WHAT IT DOES: compare(s)
   HOW: memcmp against s over the shorter length, then the length difference
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1504ec us _ZNKSs7compareEjjPKc
   WHAT IT DOES: compare(pos, n, s)
   HOW: folds n after the range check, memcmp against s, then the length difference
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1505bc us _ZNKSs7compareEjjPKcj
   WHAT IT DOES: compare(pos, n1, s, n2)
   HOW: memcmp over the shorter of the folded n1 and n2, then the length difference
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150798 us _ZNSs4_Rep8_M_cloneERKSaIcEj
   WHAT IT DOES: makes a private copy of the rep with room for res more chars
   HOW: _S_create the new rep, copy the chars, set the length
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1509d8 us _ZN9__gnu_cxxeqIPcPKcSsEEbRKNS_17__normal_iteratorIT_T1_EERKNS4_IT0_S6_EE
   WHAT IT DOES: iterator == iterator across cv-qualification: whether two string iterators point at the same char
   HOW: compares the two iterators' pointers
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150a00 us _ZNSsC2IPcEET_S1_RKSaIcE
   WHAT IT DOES: string(first, last, alloc) over a char* range
   HOW: builds the rep through _S_construct for the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150aa8 us _ZNSsC2IPKcEET_S2_RKSaIcE
   WHAT IT DOES: string(first, last, alloc) over a const char* range
   HOW: builds the rep through _S_construct for the range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150b50 us _ZNSsC2IN9__gnu_cxx17__normal_iteratorIPKcSsEEEET_S5_RKSaIcE
   WHAT IT DOES: string(first, last, alloc) over const string iterators
   HOW: builds the rep through _S_construct for the iterator range
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150bf8 us _ZNSs10_M_replaceIN9__gnu_cxx17__normal_iteratorIPcSsEEEERSsS3_S3_T_S5_St18input_iterator_tag
   WHAT IT DOES: replace(i1, i2, k1, k2) over a string iterator range: builds a temporary string from the range, then replaces with it
   HOW: string tmp(k1, k2); _M_replace_safe(i1, i2, tmp.begin, tmp.end)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150ca4 us _ZNSs10_M_replaceIN9__gnu_cxx17__normal_iteratorIPKcSsEEEERSsNS1_IPcSsEES7_T_S8_St18input_iterator_tag
   WHAT IT DOES: replace(i1, i2, k1, k2) over a const string iterator range: builds a temporary string from the range, then replaces with it
   HOW: string tmp(k1, k2); _M_replace_safe(i1, i2, tmp.begin, tmp.end)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150d50 us _ZNSs10_M_replaceIPcEERSsN9__gnu_cxx17__normal_iteratorIS0_SsEES4_T_S5_St18input_iterator_tag
   WHAT IT DOES: replace(i1, i2, k1, k2) over a char* range: builds a temporary string from the range, then replaces with it
   HOW: string tmp(k1, k2); _M_replace_safe(i1, i2, tmp.begin, tmp.end)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150dfc us _ZNSs10_M_replaceIPKcEERSsN9__gnu_cxx17__normal_iteratorIPcSsEES6_T_S7_St18input_iterator_tag
   WHAT IT DOES: replace(i1, i2, k1, k2) over a const char* range: builds a temporary string from the range, then replaces with it
   HOW: string tmp(k1, k2); _M_replace_safe(i1, i2, tmp.begin, tmp.end)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150ea8 us _ZNSs15_M_replace_safeIN9__gnu_cxx17__normal_iteratorIPcSsEEEERSsS3_S3_T_S5_
   WHAT IT DOES: replace of a range by a string iterator range, safe when the source lies inside this string
   HOW: reserves through _M_mutate and copies the source chars in with _S_copy_chars
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x150f70 us _ZNSs15_M_replace_safeIN9__gnu_cxx17__normal_iteratorIPKcSsEEEERSsNS1_IPcSsEES7_T_S8_
   WHAT IT DOES: replace of a range by a const string iterator range
   HOW: reserves through _M_mutate and copies the source chars in with _S_copy_chars
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x151038 us _ZNSs15_M_replace_safeIPcEERSsN9__gnu_cxx17__normal_iteratorIS0_SsEES4_T_S5_
   WHAT IT DOES: replace of a range by a char* range
   HOW: reserves through _M_mutate and copies the source chars in with memcpy
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1510f4 us _ZNSs15_M_replace_safeIPKcEERSsN9__gnu_cxx17__normal_iteratorIPcSsEES6_T_S7_
   WHAT IT DOES: replace of a range by a const char* range
   HOW: reserves through _M_mutate and copies the source chars in with memcpy
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1511b0 us _ZNSs12_S_constructIN9__gnu_cxx17__normal_iteratorIPcSsEEEES2_T_S4_RKSaIcESt20forward_iterator_tag
   WHAT IT DOES: builds a new rep holding the chars of a string iterator range
   HOW: _S_create of the range's length, then copies the chars (the shared empty rep for an empty range)
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x151260 us _ZNSs12_S_constructIN9__gnu_cxx17__normal_iteratorIPKcSsEEEEPcT_S6_RKSaIcESt20forward_iterator_tag
   WHAT IT DOES: builds a new rep holding the chars of a const string iterator range
   HOW: _S_create of the range's length, then copies the chars
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x151310 us _ZNSs12_S_constructIPcEES0_T_S1_RKSaIcESt20forward_iterator_tag
   WHAT IT DOES: builds a new rep holding the chars of a char* range
   HOW: _S_create of the range's length, then memcpy
   WAITS: no
   entry/exit: as the C++ signature in the name. */

/* @implements 0x1513b8 us _ZNSs12_S_constructIPKcEEPcT_S3_RKSaIcESt20forward_iterator_tag
   WHAT IT DOES: builds a new rep holding the chars of a const char* range
   HOW: _S_create of the range's length, then memcpy
   WAITS: no
   entry/exit: as the C++ signature in the name. */

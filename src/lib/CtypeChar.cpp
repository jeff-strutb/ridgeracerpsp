/* libstdc++ 3.3.3 ctype.cc, the char specialization of std::ctype (retail 0x154754 to 0x1549a0,
   object 423): the classic table accessor, the two constructors (each a base object and a
   complete object copy) and the case conversion. The bodies are the toolchain's own
   <bits/ctype_noninline.h>, included in namespace std as the library's source file does. */

#define _IN_GCC_LIB
#include <locale>

namespace std {
#include <bits/ctype_noninline.h>
}

/* @draft 0x154754 us _ZNSt5ctypeIcE13classic_tableEv (a copy: placed from src/lib/Ctype.cpp)
   WHAT IT DOES: the "C" locale's character class table: the C library's table, skipping its first entry.
   WAITS: no
   entry: nothing; exit: v0 = the table */
/* @draft 0x154760 us _ZNSt5ctypeIcEC2EPiPKcbj (a copy: placed from src/lib/Ctype.cpp)
   WHAT IT DOES: ctype<char> constructor taking a C locale (unused here), a class table, a flag
   saying whether to delete the table, and the reference count (base object).
   WAITS: no
   entry: this, locale, table, del, refs */
/* @draft 0x1547e4 us _ZNSt5ctypeIcEC1EPiPKcbj (a copy: placed from src/lib/Ctype.cpp)
   WHAT IT DOES: the same constructor (complete object version). */
/* @draft 0x154868 us _ZNSt5ctypeIcEC2EPKcbj (a copy: placed from src/lib/Ctype.cpp)
   WHAT IT DOES: ctype<char> constructor taking a class table, the delete flag and the reference
   count (base object); a null table means the classic one.
   WAITS: no
   entry: this, table, del, refs */
/* @draft 0x1548ec us _ZNSt5ctypeIcEC1EPKcbj (a copy: placed from src/lib/Ctype.cpp)
   WHAT IT DOES: the same constructor (complete object version). */
/* @draft 0x154970 us _ZNKSt5ctypeIcE10do_toupperEc (a copy: placed from src/lib/Ctype.cpp)
   WHAT IT DOES: upper case of one character: letters a to z lose 32, others stay.
   HOW: tests the table's lower-case bit (mask 2) for the character.
   WAITS: no
   entry: this, character; exit: v0 = the converted character */

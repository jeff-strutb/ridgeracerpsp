/* std::string size and end-iterator accessors (retail 0x14d338 to 0x14d350): the two members
   of the library's own <string> template that this object holds out of line. Like StdString.cpp
   the class is instantiated whole, which is how the library compiled them. */
#define _IN_GCC_LIB
#include <string>

template class std::basic_string<char>;

/* @implements 0x14d338 us _ZNKSs4sizeEv
   WHAT IT DOES: the number of chars in the string.
   HOW: reads the length word in the rep header, 12 bytes before the data pointer.
   WAITS: no
   entry: this; exit: the length */

/* @implements 0x14d344 us _ZNKSs7_M_iendEv
   WHAT IT DOES: the end of the string as an iterator.
   HOW: the data pointer plus the length (data + size()).
   WAITS: no
   entry: this; exit: pointer one past the last char */

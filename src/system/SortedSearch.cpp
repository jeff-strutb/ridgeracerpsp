/* A binary search over a sorted table (retail 0x15aedc to 0x15af2c, one function in its object
   file). The table's entries are 8 bytes: a key word and a value word. */

struct KeyValue {
    int key;
    int value;
};

static inline bool KeyLess(const KeyValue &e, int key)
{
    return e.key < key;
}

/* @implements 0x15aedc us LowerBoundKeyValue
   WHAT IT DOES: Finds the first entry of the sorted table [first, last) whose key is not less
   than the given key; returns last when every key is less.
   HOW: the usual halving loop over the entry count: when the middle entry's key is below the
   given one, the search moves past it, else it keeps the lower half.
   WAITS: no
   entry: first, last (entries of 8 bytes), a word it does not use, key; exit: the entry found */
extern "C" KeyValue *LowerBoundKeyValue(KeyValue *first, KeyValue *last, int unused, int key)
{
    int len = last - first;

    while (len > 0) {
        int half = len >> 1;
        KeyValue *mid = first + half;

        if (KeyLess(*mid, key)) {
            first = mid + 1;
            len = len - half - 1;
        } else {
            len = half;
        }
    }
    return first;
}

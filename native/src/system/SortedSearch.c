/* SortedSearch.c: a binary search in a table sorted by its keys. */
#include "system/SortedSearch.h"

/* @from 0x15aedc */
const KeyValue *LowerBoundKeyValue(const KeyValue *first, const KeyValue *last, int unused, int key)
{
    ptrdiff_t len = last - first;

    (void)unused;
    while (len > 0) {
        ptrdiff_t half = len >> 1;
        const KeyValue *mid = first + half;

        if (mid->key < key) {
            first = mid + 1;
            len = len - half - 1;
        } else {
            len = half;
        }
    }
    return first;
}

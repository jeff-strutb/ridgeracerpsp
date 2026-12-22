/* SortedSearch.h: searching a table sorted by its keys. */
#ifndef SYSTEM_SORTEDSEARCH_H
#define SYSTEM_SORTEDSEARCH_H

#include "rr/rr_types.h"

typedef struct KeyValue {
    int32_t key;
    int32_t value;
} KeyValue;
RR_SIZE32(KeyValue, 0x8);

/* The first entry whose key is not less than key; last when there is none. */
const KeyValue *LowerBoundKeyValue(const KeyValue *first, const KeyValue *last, int unused, int key);

#endif

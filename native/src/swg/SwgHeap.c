/* SwgHeap.c: the menu movie player's heap.
 *
 * The original carves a fixed arena into blocks of ten size classes. Here a block is the host's; what
 * is kept is what the game relies on: the heap knows its blocks, and a reset or the end of the
 * heap lets go of every one that is still in use. */
#include "swg_int.h"

typedef struct HeapBlock {
    struct HeapBlock *next, *prev;
    size_t size;
    size_t pad;
} HeapBlock;

static HeapBlock *s_used;
static uint32_t s_requested;            /* what the game asked for: only shown */
static int s_ready;

static void free_all(void)
{
    while (s_used) {
        HeapBlock *b = s_used;
        s_used = b->next;
        free(b);
    }
}

/* @from 0x0451b4
   Opens the heap; 1 when it already was open. */
int SwgHeapInit(uint32_t size)
{
    if (s_ready)
        return 1;
    s_requested = size;
    s_ready = 1;
    return 0;
}

/* @from 0x0452cc
   Drops every block. */
void SwgHeapReset(void)
{
    if (s_ready)
        free_all();
}

/* @from 0x045378 */
void SwgHeapTerm(void)
{
    if (s_ready) {
        free_all();
        s_ready = 0;
    }
}

/* @from 0x0453d0 */
void SwgHeapDumpIfReady(void)
{
    if (s_ready)
        SwgHeapDump();
}

/* @from 0x04d8a4
   Prints the blocks in use. */
void SwgHeapDump(void)
{
    size_t used = 0;
    int n = 0;
    puts("lwalloc: dump ");
    puts("  used:");
    for (HeapBlock *b = s_used; b; b = b->next) {
        printf("\t%p %zu\n", (void *)(b + 1), b->size);
        used += b->size;
        n++;
    }
    puts("  stat: ");
    printf("     total: %u\n", (unsigned)s_requested);
    printf("      used: %zu in %d\n", used, n);
}

/* @from 0x04dfa0
   A zeroed block, 16-byte aligned; NULL with a message for none. */
void *SwgHeapAlloc(size_t n)
{
    if (n == 0) {
        puts("lwalloc: malloc size 0");
        return NULL;
    }
    HeapBlock *b = calloc(1, sizeof *b + n);
    if (!b) {
        fprintf(stderr, "swg: out of memory (%zu bytes)\n", n);
        abort();
    }
    b->size = n;
    b->next = s_used;
    if (s_used)
        s_used->prev = b;
    s_used = b;
    return b + 1;
}

/* @from 0x04e4b4 0x04e638 */
void SwgHeapFree(void *p)
{
    if (!p)
        return;
    HeapBlock *b = (HeapBlock *)p - 1;
    if (b->prev)
        b->prev->next = b->next;
    else
        s_used = b->next;
    if (b->next)
        b->next->prev = b->prev;
    free(b);
}

char *swg_strndup(const char *s, size_t n)
{
    char *d = SwgHeapAlloc(n + 1);
    memcpy(d, s, n);
    d[n] = 0;
    return d;
}

void *swg_grow(void *items, int32_t count, int32_t *capacity, int32_t n, size_t size)
{
    if (n <= *capacity)
        return items;
    int32_t cap = *capacity ? *capacity : 4;
    while (cap < n)
        cap *= 2;
    void *p = SwgHeapAlloc((size_t)cap * size);
    if (count)
        memcpy(p, items, (size_t)count * size);
    SwgHeapFree(items);
    *capacity = cap;
    return p;
}

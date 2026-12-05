/* The frame description entry registry of the exception unwinder (libgcc 3.3's
   unwind-dw2-fde.c; retail 0x1677fc to 0x168d44, the object after the unwinder proper; its
   encoded value readers are the object before, 0x167270 to 0x1677fc). Frame tables ("objects":
   one .eh_frame of the program) are registered with the registry; the unwinder asks it for the
   entry that covers a code address. The lock is the PSP's interrupt suspend (the thread
   library's mutex of the original port): lock saves the interrupt state in a global and
   unlock restores it. */

typedef unsigned int uword;
typedef int sword;
typedef unsigned char ubyte;

extern int sceKernelCpuSuspendIntr(void);
extern void sceKernelCpuResumeIntr(int);
extern void abort(void);
extern void free(void *);
extern void *malloc(unsigned int);
extern unsigned int strlen(const char *);

/* The encoded value readers of the previous object file (read_uleb128, read_sleb128,
   read_encoded_value_with_base and the others). */
extern const ubyte *f_1675e8(const ubyte *p, uword *val);
extern const ubyte *f_16761c(const ubyte *p, sword *val);
extern const ubyte *f_167674(ubyte encoding, uword base, const ubyte *p, uword *val);

#define DW_EH_PE_absptr 0x00
#define DW_EH_PE_omit 0xff
#define DW_EH_PE_pcrel 0x10
#define DW_EH_PE_textrel 0x20
#define DW_EH_PE_datarel 0x30
#define DW_EH_PE_funcrel 0x40
#define DW_EH_PE_aligned 0x50

/* A common information entry. */
struct dwarf_cie {
    uword length;
    sword CIE_id;
    ubyte version;
    unsigned char augmentation[1];
};

/* A frame description entry. */
struct dwarf_fde {
    uword length;
    sword CIE_delta;
    unsigned char pc_begin[1];
};

typedef struct dwarf_fde fde;

/* One registered frame table. */
struct object {
    void *pc_begin;
    void *tbase;
    void *dbase;
    union {
        struct dwarf_fde *single;
        struct dwarf_fde **array;
        struct fde_vector *sort;
    } u;
    union {
        struct {
            unsigned long sorted : 1;
            unsigned long from_array : 1;
            unsigned long mixed_encoding : 1;
            unsigned long encoding : 8;
            unsigned long count : 21;
        } b;
        unsigned long i;
    } s;
    struct object *next;
};

/* A sorted vector of entries; orig_data is the table it was made from. */
struct fde_vector {
    void *orig_data;
    unsigned long count;
    struct dwarf_fde *array[1];
};

/* The state of the registry. */
typedef int gthread_mutex_t;
static gthread_mutex_t object_mutex;

static inline int gthread_mutex_lock(gthread_mutex_t *mutex)
{
    *mutex = sceKernelCpuSuspendIntr();
    return 0;
}

static inline int gthread_mutex_unlock(gthread_mutex_t *mutex)
{
    sceKernelCpuResumeIntr(*mutex);
    return 0;
}

static struct object *unseen_objects;
static struct object *seen_objects;

/* @implements 0x1677fc us __register_frame_info_bases
   WHAT IT DOES: Adds a frame table to the registry's list of tables not yet looked at, with its
   text and data bases; an empty table is ignored.
   HOW: fills in the object record (no code range yet, no sort, no known encoding) and links it
   in at the head of the unseen list with interrupts suspended.
   WAITS: no
   entry: the table, the object record to use, text base, data base; exit: none */
void __register_frame_info_bases(void *begin, struct object *ob, void *tbase, void *dbase)
{
    if (*(uword *)begin == 0)
        return;

    ob->pc_begin = (void *)-1;
    ob->tbase = tbase;
    ob->u.single = begin;
    ob->dbase = dbase;
    ob->s.i = 0;
    ob->s.b.encoding = DW_EH_PE_omit;

    gthread_mutex_lock(&object_mutex);
    ob->next = unseen_objects;
    unseen_objects = ob;
    gthread_mutex_unlock(&object_mutex);
}

/* @implements 0x16786c us __register_frame_info
   WHAT IT DOES: Registers a frame table with no text or data base.
   HOW: calls __register_frame_info_bases with both bases zero.
   WAITS: no
   entry: the table, the object record; exit: none */
void __register_frame_info(void *begin, struct object *ob)
{
    __register_frame_info_bases(begin, ob, 0, 0);
}

/* @implements 0x16788c us __register_frame
   WHAT IT DOES: Registers a frame table in a freshly allocated object record (freed by
   __deregister_frame); an empty table is ignored.
   HOW: allocates 24 bytes and calls __register_frame_info.
   WAITS: no
   entry: the table; exit: none */
void __register_frame(void *begin)
{
    struct object *ob;

    if (*(uword *)begin == 0)
        return;
    ob = (struct object *)malloc(sizeof(struct object));
    __register_frame_info(begin, ob);
}

/* @implements 0x1678d4 us __register_frame_info_table_bases
   WHAT IT DOES: Registers a table that is an array of pointers to entries (rather than the
   entries themselves), with its text and data bases.
   HOW: like __register_frame_info_bases, with the from_array flag set.
   WAITS: no
   entry: the array, the object record, text base, data base; exit: none */
void __register_frame_info_table_bases(void *begin, struct object *ob, void *tbase, void *dbase)
{
    ob->pc_begin = (void *)-1;
    ob->tbase = tbase;
    ob->dbase = dbase;
    ob->u.array = begin;
    ob->s.i = 0;
    ob->s.b.from_array = 1;
    ob->s.b.encoding = DW_EH_PE_omit;

    gthread_mutex_lock(&object_mutex);
    ob->next = unseen_objects;
    unseen_objects = ob;
    gthread_mutex_unlock(&object_mutex);
}

/* @implements 0x167934 us __register_frame_info_table
   WHAT IT DOES: Registers an array table with no text or data base.
   HOW: calls __register_frame_info_table_bases with both bases zero.
   WAITS: no
   entry: the array, the object record; exit: none */
void __register_frame_info_table(void *begin, struct object *ob)
{
    __register_frame_info_table_bases(begin, ob, 0, 0);
}

/* @implements 0x167954 us __register_frame_table
   WHAT IT DOES: Registers an array table in a freshly allocated object record.
   HOW: allocates 24 bytes and calls __register_frame_info_table.
   WAITS: no
   entry: the array; exit: none */
void __register_frame_table(void *begin)
{
    struct object *ob = (struct object *)malloc(sizeof(struct object));

    __register_frame_info_table(begin, ob);
}

/* @implements 0x167988 us __deregister_frame_info_bases
   WHAT IT DOES: Removes a registered frame table and returns its object record (null for an
   empty table); a table that was never registered aborts.
   HOW: with interrupts suspended searches the unseen list, then the seen list (where a sorted
   object is matched by the table its sorted vector was made from, and the vector is freed),
   unlinking the match.
   WAITS: no
   entry: the table; exit: the object record */
void *__deregister_frame_info_bases(void *begin)
{
    struct object **p;
    struct object *ob = 0;

    if (*(uword *)begin == 0)
        return ob;

    gthread_mutex_lock(&object_mutex);

    for (p = &unseen_objects; *p; p = &(*p)->next)
        if ((*p)->u.single == begin) {
            ob = *p;
            *p = ob->next;
            goto out;
        }

    for (p = &seen_objects; *p; p = &(*p)->next)
        if ((*p)->s.b.sorted) {
            if ((*p)->u.sort->orig_data == begin) {
                ob = *p;
                *p = ob->next;
                free(ob->u.sort);
                goto out;
            }
        } else {
            if ((*p)->u.single == begin) {
                ob = *p;
                *p = ob->next;
                goto out;
            }
        }

    gthread_mutex_unlock(&object_mutex);
    abort();

out:
    gthread_mutex_unlock(&object_mutex);
    return (void *)ob;
}

/* @implements 0x167a80 us __deregister_frame_info
   WHAT IT DOES: Removes a registered frame table and returns its object record.
   HOW: calls __deregister_frame_info_bases.
   WAITS: no
   entry: the table; exit: the object record */
void *__deregister_frame_info(void *begin)
{
    return __deregister_frame_info_bases(begin);
}

/* @implements 0x167a9c us __deregister_frame
   WHAT IT DOES: Removes a frame table registered with __register_frame and frees its object
   record; an empty table is ignored.
   HOW: calls __deregister_frame_info and frees the record.
   WAITS: no
   entry: the table; exit: none */
void __deregister_frame(void *begin)
{
    if (*(uword *)begin != 0)
        free(__deregister_frame_info(begin));
}

/* The base an encoded pointer is relative to: none for absolute, pc relative and aligned
   values, the object's text base or data base for those; no value at all for omitted. */
/* @implements 0x167ad4 us base_from_object
   WHAT IT DOES: Returns the base address the object's encoding of code addresses is relative
   to; any other kind of base is a fatal error.
   HOW: switch on the base bits of the encoding.
   WAITS: no
   entry: the encoding byte, the object; exit: the base (0 for none) */
static uword base_from_object(ubyte encoding, struct object *ob)
{
    if (encoding == DW_EH_PE_omit)
        return 0;

    switch (encoding & 0x70) {
    case DW_EH_PE_absptr:
    case DW_EH_PE_pcrel:
    case DW_EH_PE_aligned:
        return 0;

    case DW_EH_PE_textrel:
        return (uword)ob->tbase;
    case DW_EH_PE_datarel:
        return (uword)ob->dbase;
    default:
        abort();
    }
}

/* @implements 0x167b48 us get_cie_encoding
   WHAT IT DOES: Returns the pointer encoding a common information entry declares for the code
   addresses of its frame entries ("R" in its augmentation); absolute when it declares none.
   HOW: skips the augmentation string, the alignment factors, the return column and the
   augmentation length, then walks the augmentation letters, stepping over the personality ("P")
   and language specific data ("L") encodings, until "R".
   WAITS: no
   entry: the entry; exit: the encoding byte */
static int get_cie_encoding(const struct dwarf_cie *cie)
{
    const ubyte *aug, *p;
    uword dummy;
    sword sdummy;
    uword pdummy;

    aug = (const ubyte *)cie->augmentation;
    if (aug[0] != 'z')
        return DW_EH_PE_absptr;

    p = aug + strlen((const char *)aug) + 1;
    p = f_1675e8(p, &dummy);
    p = f_16761c(p, &sdummy);
    p++;
    aug++;
    p = f_1675e8(p, &dummy);
    while (1) {
        if (*aug == 'R')
            return *p;
        else if (*aug == 'P')
            p = f_167674(*p & 0x7F, 0, p + 1, &pdummy);
        else if (*aug == 'L')
            p++;
        else
            return DW_EH_PE_absptr;
        aug++;
    }
}

/* @implements 0x167c28 us fde_unencoded_compare
   WHAT IT DOES: Orders two frame entries by start address when the addresses are plain words.
   HOW: compares the words.
   WAITS: no
   entry: the object (unused), the two entries; exit: 1, 0 or -1 */
static int fde_unencoded_compare(struct object *ob, const fde *x, const fde *y)
{
    uword x_ptr = *(uword *)x->pc_begin;
    uword y_ptr = *(uword *)y->pc_begin;

    if (x_ptr > y_ptr)
        return 1;
    if (x_ptr < y_ptr)
        return -1;
    return 0;
}

typedef int (*fde_compare_t)(struct object *, const fde *, const fde *);

/* @implements 0x167c4c us fde_single_encoding_compare
   WHAT IT DOES: Orders two frame entries by start address when the object uses one encoding for
   all of them.
   HOW: decodes both start addresses with the object's encoding and base, then compares.
   WAITS: no
   entry: the object, the two entries; exit: 1, 0 or -1 */
static int fde_single_encoding_compare(struct object *ob, const fde *x, const fde *y)
{
    uword base, x_ptr, y_ptr;

    base = base_from_object(ob->s.b.encoding, ob);
    f_167674(ob->s.b.encoding, base, x->pc_begin, &x_ptr);
    f_167674(ob->s.b.encoding, base, y->pc_begin, &y_ptr);

    if (x_ptr > y_ptr)
        return 1;
    if (x_ptr < y_ptr)
        return -1;
    return 0;
}

/* @implements 0x167d04 us fde_mixed_encoding_compare
   WHAT IT DOES: Orders two frame entries by start address when each may have its own encoding.
   HOW: finds each entry's common information entry, takes the encoding it declares, decodes
   the start addresses with it, then compares.
   WAITS: no
   entry: the object, the two entries; exit: 1, 0 or -1 */
static int fde_mixed_encoding_compare(struct object *ob, const fde *x, const fde *y)
{
    int x_encoding, y_encoding;
    uword x_ptr, y_ptr;

    x_encoding = get_cie_encoding((const struct dwarf_cie *)((const char *)&x->CIE_delta - x->CIE_delta));
    f_167674(x_encoding, base_from_object(x_encoding, ob), x->pc_begin, &x_ptr);

    y_encoding = get_cie_encoding((const struct dwarf_cie *)((const char *)&y->CIE_delta - y->CIE_delta));
    f_167674(y_encoding, base_from_object(y_encoding, ob), y->pc_begin, &y_ptr);

    if (x_ptr > y_ptr)
        return 1;
    if (x_ptr < y_ptr)
        return -1;
    return 0;
}

/* Moves the element at LO down the heap A[0..HI) (a max heap by the comparison) to where it
   belongs. */
static inline void frame_downheap(struct object *ob, fde_compare_t fde_compare, fde **a, unsigned long lo, unsigned long hi)
{
    unsigned long i, j;

    for (i = lo, j = 2 * i + 1; j < hi; j = 2 * i + 1) {
        if (j + 1 < hi && fde_compare(ob, a[j], a[j + 1]) < 0)
            ++j;

        if (fde_compare(ob, a[i], a[j]) < 0) {
            fde *tmp = a[i];

            a[i] = a[j];
            a[j] = tmp;
            i = j;
        } else
            break;
    }
}

/* @draft 0x167dd8 us frame_heapsort
   WHAT IT DOES: Sorts a vector of frame entries in place by the given comparison (ascending
   start address).
   HOW: the classic heap sort: first builds a heap from the back of the vector, then
   repeatedly swaps the largest to the end and restores the heap on the rest.
   WAITS: no
   DRAFT: 460 bytes against retail's 624. Retail keeps ob and the comparison in stack slots
   (sw a0,0(sp) / sw a1,4(sp) at entry) and derives a[j] from i (i*8 + 4) in a callee saved
   register; this source keeps j in a register and uses fewer. The loop shape that gives
   retail's registers is not found.
   entry: the object, the comparison, the vector; exit: the vector sorted */
static void frame_heapsort(struct object *ob, fde_compare_t fde_compare, struct fde_vector *erratic)
{
    fde **a = erratic->array;
    unsigned long n = erratic->count;
    unsigned long m;

    for (m = n; m-- > 0;)
        frame_downheap(ob, fde_compare, a, m, n);

    for (m = n - 1; m >= 1; --m) {
        fde *tmp;

        tmp = a[0];
        a[0] = a[m];
        a[m] = tmp;
        frame_downheap(ob, fde_compare, a, 0, m);
    }
}

/* @implements 0x168bf4 us fde_split
   WHAT IT DOES: Splits a vector of frame entries into those already in ascending order (kept
   in LINEAR) and the rest (moved to ERRATIC), so that only the rest need sorting.
   HOW: walks the entries; one that sorts before the end of the chain of the previous ascending
   run pops entries back off that run (linking them through ERRATIC) until it fits; then the
   vectors are compacted: entries whose ERRATIC slot is still set stay in LINEAR, those that were
   popped (slot null) move to ERRATIC.
   WAITS: no
   entry: the object, the comparison, the vector of all entries, the empty vector for the
   erratic ones; exit: both vectors' counts set */
static void fde_split(struct object *ob, fde_compare_t fde_compare, struct fde_vector *linear,
                      struct fde_vector *erratic)
{
    static fde *marker;
    unsigned long count = linear->count;
    fde **chain_end = &marker;
    unsigned long i, j, k;

    for (i = 0; i < count; i++) {
        fde **probe;

        for (probe = chain_end; probe != &marker && fde_compare(ob, linear->array[i], *probe) < 0;
             probe = chain_end) {
            chain_end = (fde **)erratic->array[probe - linear->array];
            erratic->array[probe - linear->array] = 0;
        }
        erratic->array[i] = (fde *)chain_end;
        chain_end = &linear->array[i];
    }

    for (k = 0, j = 0, i = 0; i < count; i++)
        if (erratic->array[i])
            linear->array[j++] = linear->array[i];
        else
            erratic->array[k++] = linear->array[i];
    linear->count = j;
    erratic->count = k;
}

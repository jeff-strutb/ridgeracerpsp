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
extern const ubyte *read_uleb128_fde(const ubyte *p, uword *val);
extern const ubyte *read_sleb128_fde(const ubyte *p, sword *val);
extern const ubyte *read_encoded_value_with_base_fde(ubyte encoding, uword base, const ubyte *p, uword *val);
extern unsigned int f_167578(ubyte encoding);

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
    struct dwarf_fde *array[0];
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
    p = read_uleb128_fde(p, &dummy);
    p = read_sleb128_fde(p, &sdummy);
    p++;
    aug++;
    p = read_uleb128_fde(p, &dummy);
    while (1) {
        if (*aug == 'R')
            return *p;
        else if (*aug == 'P')
            p = read_encoded_value_with_base_fde(*p & 0x7F, 0, p + 1, &pdummy);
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
    read_encoded_value_with_base_fde(ob->s.b.encoding, base, x->pc_begin, &x_ptr);
    read_encoded_value_with_base_fde(ob->s.b.encoding, base, y->pc_begin, &y_ptr);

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
    read_encoded_value_with_base_fde(x_encoding, base_from_object(x_encoding, ob), x->pc_begin, &x_ptr);

    y_encoding = get_cie_encoding((const struct dwarf_cie *)((const char *)&y->CIE_delta - y->CIE_delta));
    read_encoded_value_with_base_fde(y_encoding, base_from_object(y_encoding, ob), y->pc_begin, &y_ptr);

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

/* The start of the entry after F. */
#define next_fde(f) ((fde *)((char *)(f) + (f)->length + sizeof((f)->length)))

/* The common information entry of the frame entry F. */
#define get_cie(f) ((struct dwarf_cie *)((const char *)&(f)->CIE_delta - (f)->CIE_delta))

/* @implements 0x168048 us classify_object_over_fdes
   WHAT IT DOES: Walks all the frame entries of an object to count the usable ones, find the
   lowest start address, and note whether they share one pointer encoding (recorded in the
   object) or are mixed.
   HOW: skips common information entries; decodes each entry's start address with the encoding of
   its common entry (looked up again only when that entry changes); ignores entries whose address
   is zero (removed link-once functions).
   WAITS: no
   entry: the object, its first entry; exit: the number of usable entries */
static unsigned long classify_object_over_fdes(struct object *ob, fde *this_fde)
{
    struct dwarf_cie *last_cie = 0;
    unsigned long count = 0;
    int encoding = DW_EH_PE_absptr;
    uword base = 0;

    for (; this_fde->length != 0; this_fde = next_fde(this_fde)) {
        struct dwarf_cie *this_cie;
        uword mask, pc_begin;

        if (this_fde->CIE_delta == 0)
            continue;

        this_cie = get_cie(this_fde);
        if (this_cie != last_cie) {
            last_cie = this_cie;
            encoding = get_cie_encoding(this_cie);
            base = base_from_object(encoding, ob);
            if (ob->s.b.encoding == DW_EH_PE_omit)
                ob->s.b.encoding = encoding;
            else if (ob->s.b.encoding != encoding)
                ob->s.b.mixed_encoding = 1;
        }

        read_encoded_value_with_base_fde(encoding, base, this_fde->pc_begin, &pc_begin);

        mask = f_167578(encoding);
        if (mask < sizeof(void *))
            mask = (1L << (mask << 3)) - 1;
        else
            mask = -1;

        if ((pc_begin & mask) == 0)
            continue;

        count += 1;
        if ((void *)pc_begin < ob->pc_begin)
            ob->pc_begin = (void *)pc_begin;
    }

    return count;
}

/* The vectors the entries are collected into: the ones in ascending order, and the rest. */
struct fde_accumulator {
    struct fde_vector *linear;
    struct fde_vector *erratic;
};

/* @implements 0x1681b4 us add_fdes
   WHAT IT DOES: Adds the usable frame entries of an object to the accumulator's linear vector.
   HOW: skips common information entries; with mixed encodings looks up each entry's encoding
   (again only when its common entry changes); an entry whose decoded start address is zero is
   skipped.
   WAITS: no
   entry: the object, the accumulator, the object's first entry; exit: entries appended */
static void add_fdes(struct object *ob, struct fde_accumulator *accu, fde *this_fde)
{
    struct dwarf_cie *last_cie = 0;
    int encoding = ob->s.b.encoding;
    uword base = base_from_object(ob->s.b.encoding, ob);

    for (; this_fde->length != 0; this_fde = next_fde(this_fde)) {
        struct dwarf_cie *this_cie;

        if (this_fde->CIE_delta == 0)
            continue;

        if (ob->s.b.mixed_encoding) {
            this_cie = get_cie(this_fde);
            if (this_cie != last_cie) {
                last_cie = this_cie;
                encoding = get_cie_encoding(this_cie);
                base = base_from_object(encoding, ob);
            }
        }

        if (encoding == DW_EH_PE_absptr) {
            if (*(uword *)this_fde->pc_begin == 0)
                continue;
        } else {
            uword pc_begin, mask;

            read_encoded_value_with_base_fde(encoding, base, this_fde->pc_begin, &pc_begin);

            mask = f_167578(encoding);
            if (mask < sizeof(void *))
                mask = (1L << (mask << 3)) - 1;
            else
                mask = -1;

            if ((pc_begin & mask) == 0)
                continue;
        }

        if (accu->linear)
            accu->linear->array[accu->linear->count++] = this_fde;
    }
}

/* @implements 0x16831c us linear_search_fdes
   WHAT IT DOES: Finds the frame entry covering a code address by looking at every entry of an
   object in turn (for an object that is not sorted).
   HOW: skips common information entries; decodes each entry's start address and length with its
   encoding; ignores zero addresses; returns the first entry with start <= pc < start + length.
   WAITS: no
   entry: the object, its first entry, the address; exit: the entry or null */
static fde *linear_search_fdes(struct object *ob, fde *this_fde, void *pc)
{
    struct dwarf_cie *last_cie = 0;
    int encoding = ob->s.b.encoding;
    uword base = base_from_object(ob->s.b.encoding, ob);

    for (; this_fde->length != 0; this_fde = next_fde(this_fde)) {
        struct dwarf_cie *this_cie;
        uword pc_begin, pc_range;

        if (this_fde->CIE_delta == 0)
            continue;

        if (ob->s.b.mixed_encoding) {
            this_cie = get_cie(this_fde);
            if (this_cie != last_cie) {
                last_cie = this_cie;
                encoding = get_cie_encoding(this_cie);
                base = base_from_object(encoding, ob);
            }
        }

        if (encoding == DW_EH_PE_absptr) {
            pc_begin = ((uword *)this_fde->pc_begin)[0];
            pc_range = ((uword *)this_fde->pc_begin)[1];
            if (pc_begin == 0)
                continue;
        } else {
            uword mask;
            const ubyte *p;

            p = read_encoded_value_with_base_fde(encoding, base, this_fde->pc_begin, &pc_begin);
            read_encoded_value_with_base_fde(encoding & 0x0F, 0, p, &pc_range);

            mask = f_167578(encoding);
            if (mask < sizeof(void *))
                mask = (1L << (mask << 3)) - 1;
            else
                mask = -1;

            if ((pc_begin & mask) == 0)
                continue;
        }

        if ((uword)pc - pc_begin < pc_range)
            return this_fde;
    }

    return 0;
}

/* The object is sorted in place the first time it is looked at (below). */
static void init_object(struct object *ob);

static inline fde *binary_search_unencoded_fdes(struct object *ob, void *pc)
{
    struct fde_vector *vec = ob->u.sort;
    unsigned long lo, hi;

    for (lo = 0, hi = vec->count; lo < hi;) {
        unsigned long i = (lo + hi) / 2;
        fde *f = vec->array[i];
        void *pc_begin;
        unsigned long pc_range;

        pc_begin = ((void **)f->pc_begin)[0];
        pc_range = ((unsigned long *)f->pc_begin)[1];

        if (pc < pc_begin)
            hi = i;
        else if (pc >= pc_begin + pc_range)
            lo = i + 1;
        else
            return f;
    }

    return 0;
}

static inline fde *binary_search_single_encoding_fdes(struct object *ob, void *pc)
{
    struct fde_vector *vec = ob->u.sort;
    int encoding = ob->s.b.encoding;
    uword base = base_from_object(encoding, ob);
    unsigned long lo, hi;

    for (lo = 0, hi = vec->count; lo < hi;) {
        unsigned long i = (lo + hi) / 2;
        fde *f = vec->array[i];
        uword pc_begin, pc_range;
        const ubyte *p;

        p = read_encoded_value_with_base_fde(encoding, base, f->pc_begin, &pc_begin);
        read_encoded_value_with_base_fde(encoding & 0x0F, 0, p, &pc_range);

        if ((uword)pc < pc_begin)
            hi = i;
        else if ((uword)pc >= pc_begin + pc_range)
            lo = i + 1;
        else
            return f;
    }

    return 0;
}

static inline fde *binary_search_mixed_encoding_fdes(struct object *ob, void *pc)
{
    struct fde_vector *vec = ob->u.sort;
    unsigned long lo, hi;

    for (lo = 0, hi = vec->count; lo < hi;) {
        unsigned long i = (lo + hi) / 2;
        fde *f = vec->array[i];
        uword pc_begin, pc_range;
        const ubyte *p;
        int encoding;

        encoding = get_cie_encoding(get_cie(f));
        p = read_encoded_value_with_base_fde(encoding, base_from_object(encoding, ob), f->pc_begin, &pc_begin);
        read_encoded_value_with_base_fde(encoding & 0x0F, 0, p, &pc_range);

        if ((uword)pc < pc_begin)
            hi = i;
        else if ((uword)pc >= pc_begin + pc_range)
            lo = i + 1;
        else
            return f;
    }

    return 0;
}

/* @implements 0x1684a8 us search_object
   WHAT IT DOES: Finds the frame entry of one registered object that covers a code address.
   HOW: an object seen for the first time is sorted (init_object) and range checked; a sorted
   object is searched by binary search (by encoding kind); one that could not be sorted is
   searched entry by entry, table by table when it is an array.
   WAITS: no
   entry: the object, the address; exit: the entry or null */
static fde *search_object(struct object *ob, void *pc)
{
    if (!ob->s.b.sorted) {
        init_object(ob);

        if (pc < ob->pc_begin)
            return 0;
    }

    if (ob->s.b.sorted) {
        if (ob->s.b.mixed_encoding)
            return binary_search_mixed_encoding_fdes(ob, pc);
        else if (ob->s.b.encoding == DW_EH_PE_absptr)
            return binary_search_unencoded_fdes(ob, pc);
        else
            return binary_search_single_encoding_fdes(ob, pc);
    } else {
        if (ob->s.b.from_array) {
            fde **p;

            for (p = ob->u.array; *p; p++) {
                fde *f = linear_search_fdes(ob, *p, pc);

                if (f)
                    return f;
            }
            return 0;
        } else
            return linear_search_fdes(ob, ob->u.single, pc);
    }
}

/* Where the unwinder is told the bases of the entry it found. */
struct dwarf_eh_bases {
    void *tbase;
    void *dbase;
    void *func;
};

/* @implements 0x168774 us _Unwind_Find_FDE
   WHAT IT DOES: Finds the frame entry that covers a code address, among all registered frame
   tables, and reports the text base, data base and function start for it.
   HOW: with interrupts suspended, searches the already classified objects (kept in descending
   order of lowest address) for the one that can hold the address, then classifies and searches
   the not yet seen ones in turn, moving each to the classified list in order; afterwards
   decodes the entry's function start with its encoding.
   WAITS: no
   DRAFT: all 102 words equal retail; the grader cannot recover retail's LO16 target at +0x84
   (the unseen_objects store through a copy of its hi register: "unpaired LO16 not recovered").
   entry: the code address, where to put the bases; exit: the entry or null */
fde *_Unwind_Find_FDE(void *pc, struct dwarf_eh_bases *bases)
{
    struct object *ob;
    fde *ret = 0;

    gthread_mutex_lock(&object_mutex);

    for (ob = seen_objects; ob; ob = ob->next)
        if (pc >= ob->pc_begin) {
            ret = search_object(ob, pc);
            if (ret)
                goto fini;
            break;
        }

    while ((ob = unseen_objects)) {
        struct object **p;

        unseen_objects = ob->next;
        ret = search_object(ob, pc);

        for (p = &seen_objects; *p; p = &(*p)->next)
            if ((*p)->pc_begin < ob->pc_begin)
                break;
        ob->next = *p;
        *p = ob;

        if (ret)
            goto fini;
    }

fini:
    gthread_mutex_unlock(&object_mutex);

    if (ret) {
        int encoding;

        bases->tbase = ob->tbase;
        bases->dbase = ob->dbase;

        if (ob->s.b.mixed_encoding)
            encoding = get_cie_encoding(get_cie(ret));
        else
            encoding = ob->s.b.encoding;
        read_encoded_value_with_base_fde(encoding, base_from_object(encoding, ob), ret->pc_begin, (uword *)&bases->func);
    }

    return ret;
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

/* Merges the sorted vector V2 into the sorted vector V1 (which has room), from the back. */
static inline void fde_merge(struct object *ob, fde_compare_t fde_compare, struct fde_vector *v1,
                             struct fde_vector *v2)
{
    unsigned long i1, i2;
    fde *fde2;

    i2 = v2->count;
    if (i2 > 0) {
        i1 = v1->count;
        do {
            i2--;
            fde2 = v2->array[i2];

            while (i1 > 0 && fde_compare(ob, v1->array[i1 - 1], fde2) > 0) {
                v1->array[i1 + i2] = v1->array[i1 - 1];
                i1--;
            }

            v1->array[i1 + i2] = fde2;
        } while (i2 > 0);
        v1->count += v2->count;
    }
}

/* Gets room for the two vectors of COUNT entries; false when there is nothing to sort or no
   room at all (a missing erratic vector is allowed). */
static inline int start_fde_sort(struct fde_accumulator *accu, unsigned long count)
{
    unsigned long size;

    if (!count)
        return 0;

    size = sizeof(struct fde_vector) + sizeof(fde *) * count;
    if ((accu->linear = (struct fde_vector *)malloc(size))) {
        accu->linear->count = 0;
        if ((accu->erratic = (struct fde_vector *)malloc(size)))
            accu->erratic->count = 0;
        return 1;
    } else
        return 0;
}

/* Sorts what was collected: the ascending part is merged with the sorted rest. */
static inline void end_fde_sort(struct object *ob, struct fde_accumulator *accu, unsigned long count)
{
    fde_compare_t fde_compare;

    if (accu->linear && accu->linear->count != count)
        abort();

    if (ob->s.b.mixed_encoding)
        fde_compare = fde_mixed_encoding_compare;
    else if (ob->s.b.encoding == DW_EH_PE_absptr)
        fde_compare = fde_unencoded_compare;
    else
        fde_compare = fde_single_encoding_compare;

    if (accu->erratic) {
        fde_split(ob, fde_compare, accu->linear, accu->erratic);
        if (accu->linear->count + accu->erratic->count != count)
            abort();
        frame_heapsort(ob, fde_compare, accu->erratic);
        fde_merge(ob, fde_compare, accu->linear, accu->erratic);
        free(accu->erratic);
    } else {
        frame_heapsort(ob, fde_compare, accu->linear);
    }
}

/* @implements 0x16890c us init_object
   WHAT IT DOES: Sorts an object's frame entries by start address (the first time the object is
   looked at), so later searches can bisect; when memory runs out the object stays unsorted.
   HOW: counts the usable entries (and classifies their encodings) over every table of the
   object, allocates two vectors, collects the entries in ascending runs, sorts the rest and
   merges; the original table is kept as the key for deregistering.
   WAITS: no
   entry: the object; exit: the object sorted, or unchanged */
static void init_object(struct object *ob)
{
    struct fde_accumulator accu;
    unsigned long count;

    count = ob->s.b.count;
    if (count == 0) {
        if (ob->s.b.from_array) {
            fde **p = ob->u.array;

            for (count = 0; *p; ++p)
                count += classify_object_over_fdes(ob, *p);
        } else
            count = classify_object_over_fdes(ob, ob->u.single);

        ob->s.b.count = count;
        if (ob->s.b.count != count)
            ob->s.b.count = 0;
    }

    if (!start_fde_sort(&accu, count))
        return;

    if (ob->s.b.from_array) {
        fde **p;

        for (p = ob->u.array; *p; ++p)
            add_fdes(ob, &accu, *p);
    } else
        add_fdes(ob, &accu, ob->u.single);

    end_fde_sort(ob, &accu, count);

    accu.linear->orig_data = ob->u.single;
    ob->u.sort = accu.linear;

    ob->s.b.sorted = 1;
}

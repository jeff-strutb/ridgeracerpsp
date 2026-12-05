/* The mallocr.c (newlib 1.12, Doug Lea malloc 2.6.x) definitions shared by the allocator members
   _free_r, _malloc_trim_r, _realloc_r, _mallinfo_r, _mallopt_r, _malloc_stats_r. */
#ifndef MALLOCR_DEFS_H
#define MALLOCR_DEFS_H

#include <malloc.h>

#define SIZE_SZ 4
#define MALLOC_ALIGNMENT 16
#define MALLOC_ALIGN_MASK (MALLOC_ALIGNMENT - 1)
#define MALLOC_FAILURE_ACTION
#define PREV_INUSE 0x1
#define SIZE_BITS 0x3
#define NAV 128
#define BINBLOCKWIDTH 4
#define MAX_SMALLBIN 63
#define MAX_SMALLBIN_SIZE 512
#define SMALLBIN_WIDTH 8
#define is_small_request(nb) ((nb) < MAX_SMALLBIN_SIZE - SMALLBIN_WIDTH)
#define MORECORE_FAILURE (-1)
#define MORECORE(x) _sbrk_r(reent_ptr, (x))
#define MALLOC_LOCK __malloc_lock(reent_ptr)
#define MALLOC_UNLOCK __malloc_unlock(reent_ptr)
#define malloc_getpagesize 4096

typedef unsigned int INTERNAL_SIZE_T;

struct malloc_chunk {
    INTERNAL_SIZE_T prev_size;
    INTERNAL_SIZE_T size;
    struct malloc_chunk *fd;
    struct malloc_chunk *bk;
};

typedef struct malloc_chunk *mchunkptr;
typedef struct malloc_chunk *mbinptr;

struct _reent;

extern mbinptr __malloc_av_[NAV * 2 + 2];
extern char *__malloc_sbrk_base;
extern unsigned long __malloc_top_pad;
extern unsigned long __malloc_max_sbrked_mem;
extern unsigned long __malloc_max_total_mem;
extern unsigned long __malloc_trim_threshold;
/* current_mallinfo (0x28cb50, 40 bytes); its first field arena is sbrked_mem. */
extern struct mallinfo __malloc_sbrked_mem;

#define av_ __malloc_av_
#define sbrk_base __malloc_sbrk_base
#define top_pad __malloc_top_pad
#define current_mallinfo __malloc_sbrked_mem
#define sbrked_mem (current_mallinfo.arena)
#define trim_threshold __malloc_trim_threshold
#define max_sbrked_mem __malloc_max_sbrked_mem
#define max_total_mem __malloc_max_total_mem

void *_sbrk_r(struct _reent *, int);
void *_malloc_r(struct _reent *, size_t);
int _malloc_trim_r(struct _reent *, size_t);
void __malloc_update_mallinfo(void);
void _free_r(struct _reent *, void *);
void __malloc_lock(struct _reent *);
void __malloc_unlock(struct _reent *);

#define MINSIZE (sizeof(struct malloc_chunk))
#define chunk2mem(p) ((void *)((char *)(p) + 2 * SIZE_SZ))
#define mem2chunk(mem) ((mchunkptr)((char *)(mem) - 2 * SIZE_SZ))
#define chunksize(p) ((p)->size & ~(SIZE_BITS))
#define chunk_at_offset(p, s) ((mchunkptr)(((char *)(p)) + (s)))
#define inuse_bit_at_offset(p, s) (((mchunkptr)(((char *)(p)) + (s)))->size & PREV_INUSE)
#define next_chunk(p) ((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))
#define prev_chunk(p) ((mchunkptr)(((char *)(p)) - ((p)->prev_size)))
#define inuse(p) ((((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))->size) & PREV_INUSE)
#define prev_inuse(p) ((p)->size & PREV_INUSE)
#define request2size(req) \
    ((((req) + (SIZE_SZ + MALLOC_ALIGN_MASK)) < (MINSIZE + MALLOC_ALIGN_MASK)) ? MINSIZE : \
     (((req) + (SIZE_SZ + MALLOC_ALIGN_MASK)) & ~(MALLOC_ALIGN_MASK)))
#define set_head(p, s) ((p)->size = (s))
#define set_head_size(p, s) ((p)->size = (((p)->size & PREV_INUSE) | (s)))
#define set_foot(p, s) (((mchunkptr)((char *)(p) + (s)))->prev_size = (s))
#define set_inuse_bit_at_offset(p, s) (((mchunkptr)(((char *)(p)) + (s)))->size |= PREV_INUSE)

#define bin_at(i) ((mbinptr)((char *)&(av_[2 * (i) + 2]) - 2 * SIZE_SZ))
#define next_bin(b) ((mbinptr)((char *)(b) + 2 * sizeof(mbinptr)))
#define prev_bin(b) ((mbinptr)((char *)(b) - 2 * sizeof(mbinptr)))
#define first(b) ((b)->fd)
#define last(b) ((b)->bk)

#define top (bin_at(0)->fd)
#define initial_top ((mchunkptr)(bin_at(0)))
#define last_remainder (bin_at(1))
#define binblocks (bin_at(0)->size)

#define smallbin_index(sz) (((unsigned long)(sz)) >> 3)
#define bin_index(sz) \
    (((((unsigned long)(sz)) >> 9) == 0) ? (((unsigned long)(sz)) >> 3) : \
     ((((unsigned long)(sz)) >> 9) <= 4) ? 56 + (((unsigned long)(sz)) >> 6) : \
     ((((unsigned long)(sz)) >> 9) <= 20) ? 91 + (((unsigned long)(sz)) >> 9) : \
     ((((unsigned long)(sz)) >> 9) <= 84) ? 110 + (((unsigned long)(sz)) >> 12) : \
     ((((unsigned long)(sz)) >> 9) <= 340) ? 119 + (((unsigned long)(sz)) >> 15) : \
     ((((unsigned long)(sz)) >> 9) <= 1364) ? 124 + (((unsigned long)(sz)) >> 18) : 126)

#define idx2binblock(ix) ((unsigned long)1 << ((ix) / BINBLOCKWIDTH))
#define mark_binblock(ii) (binblocks |= idx2binblock(ii))

#define unlink(P, BK, FD) \
    { \
        BK = P->bk; \
        FD = P->fd; \
        FD->bk = BK; \
        BK->fd = FD; \
    }

#define link_last_remainder(P) \
    (last_remainder->fd = last_remainder->bk = P, P->fd = P->bk = last_remainder)
#define clear_last_remainder (last_remainder->fd = last_remainder->bk = last_remainder)

#define frontlink(P, S, IDX, BK, FD) \
    { \
        if (S < MAX_SMALLBIN_SIZE) { \
            IDX = smallbin_index(S); \
            mark_binblock(IDX); \
            BK = bin_at(IDX); \
            FD = BK->fd; \
            P->bk = BK; \
            P->fd = FD; \
            FD->bk = BK->fd = P; \
        } else { \
            IDX = bin_index(S); \
            BK = bin_at(IDX); \
            FD = BK->fd; \
            if (FD == BK) { \
                mark_binblock(IDX); \
            } else { \
                while (FD != BK && S < chunksize(FD)) \
                    FD = FD->fd; \
                BK = FD->bk; \
            } \
            P->bk = BK; \
            P->fd = FD; \
            FD->bk = BK->fd = P; \
        } \
    }


/* USE_MEMCPY: inline word copies for blocks of 5, 7, 9 or 3 words, else memcpy / memset. These are
   only invoked with (2n+1)-multiples of INTERNAL_SIZE_T units. */
void *memcpy(void *, const void *, unsigned int);
void *memset(void *, int, unsigned int);

#define MALLOC_ZERO(charp, nbytes) \
    do { \
        INTERNAL_SIZE_T mzsz = (nbytes); \
        if (mzsz <= 9 * sizeof(mzsz)) { \
            INTERNAL_SIZE_T *mz = (INTERNAL_SIZE_T *)(charp); \
            if (mzsz >= 5 * sizeof(mzsz)) { \
                *mz++ = 0; \
                *mz++ = 0; \
                if (mzsz >= 7 * sizeof(mzsz)) { \
                    *mz++ = 0; \
                    *mz++ = 0; \
                    if (mzsz >= 9 * sizeof(mzsz)) { \
                        *mz++ = 0; \
                        *mz++ = 0; \
                    } \
                } \
            } \
            *mz++ = 0; \
            *mz++ = 0; \
            *mz = 0; \
        } else \
            memset((charp), 0, mzsz); \
    } while (0)

#define MALLOC_COPY(dest, src, nbytes) \
    do { \
        INTERNAL_SIZE_T mcsz = (nbytes); \
        if (mcsz <= 9 * sizeof(mcsz)) { \
            INTERNAL_SIZE_T *mcsrc = (INTERNAL_SIZE_T *)(src); \
            INTERNAL_SIZE_T *mcdst = (INTERNAL_SIZE_T *)(dest); \
            if (mcsz >= 5 * sizeof(mcsz)) { \
                *mcdst++ = *mcsrc++; \
                *mcdst++ = *mcsrc++; \
                if (mcsz >= 7 * sizeof(mcsz)) { \
                    *mcdst++ = *mcsrc++; \
                    *mcdst++ = *mcsrc++; \
                    if (mcsz >= 9 * sizeof(mcsz)) { \
                        *mcdst++ = *mcsrc++; \
                        *mcdst++ = *mcsrc++; \
                    } \
                } \
            } \
            *mcdst++ = *mcsrc++; \
            *mcdst++ = *mcsrc++; \
            *mcdst = *mcsrc; \
        } else \
            memcpy(dest, src, mcsz); \
    } while (0)

#endif

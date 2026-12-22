/* rr_containers.h: the few containers the port needs in place of the C++ library's.
 *
 * All of them start as zeroed memory (RrStr s = {0}) and are emptied by their _free. Memory comes
 * from malloc; running out of it ends the program with a message. */
#ifndef RR_CONTAINERS_H
#define RR_CONTAINERS_H

#include "rr/rr_types.h"

/* ---- a growable string ---- */
typedef struct RrStr {
    char *s;                    /* NULL while nothing was put in: read it with rr_str_c */
    int32_t len, cap;
} RrStr;

static inline const char *rr_str_c(const RrStr *s) { return s->s ? s->s : ""; }
void rr_str_free(RrStr *s);
void rr_str_clear(RrStr *s);                            /* empties it and keeps the memory */
void rr_str_reserve(RrStr *s, int len);
void rr_str_set(RrStr *s, const char *text);
void rr_str_setn(RrStr *s, const char *text, int n);
void rr_str_add(RrStr *s, const char *text);
void rr_str_addn(RrStr *s, const char *text, int n);
void rr_str_addc(RrStr *s, char c);
void rr_str_printf(RrStr *s, const char *fmt, ...) __attribute__((format(printf, 2, 3)));  /* adds */
void rr_str_erase(RrStr *s, int at, int n);
int  rr_str_eq(const RrStr *s, const char *text);

/* ---- a vector of records ---- */
/* The records follow one another in memory, so v.p is the array: ((Rec *)v.p)[i]. A pointer into
   it holds until the vector grows. */
typedef struct RrVec {
    void *p;
    int32_t n, cap;
    int32_t size;               /* bytes of a record */
} RrVec;

#define RR_VEC(T)           ((RrVec){ .size = (int32_t)sizeof(T) })
#define RR_AT(v, T, i)      (((T *)(v)->p)[i])

void  rr_vec_init(RrVec *v, int size);
void  rr_vec_free(RrVec *v);
void  rr_vec_clear(RrVec *v);
void  rr_vec_reserve(RrVec *v, int n);
void  rr_vec_resize(RrVec *v, int n);                   /* new records are zeroed */
void *rr_vec_add(RrVec *v, const void *rec);            /* returns the copy; rec NULL: zeroed */
void *rr_vec_insert(RrVec *v, int at, const void *rec);
void  rr_vec_erase(RrVec *v, int at, int n);
void  rr_vec_pop(RrVec *v);
static inline void *rr_vec_at(const RrVec *v, int i) { return (char *)v->p + (size_t)i * (size_t)v->size; }

/* A vector of pointers. */
typedef struct RrPtrVec {
    void **p;
    int32_t n, cap;
} RrPtrVec;

void rr_ptrs_free(RrPtrVec *v);
void rr_ptrs_add(RrPtrVec *v, void *p);
void rr_ptrs_insert(RrPtrVec *v, int at, void *p);
void rr_ptrs_erase(RrPtrVec *v, int at);
int  rr_ptrs_find(const RrPtrVec *v, const void *p);    /* -1: not there */

/* ---- an ordered map ---- */
/* Records sorted by the key they begin with, each key once. The key is an int32_t, or a string
   (const char *) that the map does not own. */
typedef struct RrMap {
    RrVec v;
    int32_t text;               /* the keys are strings */
} RrMap;

#define RR_MAP_INT(T)       ((RrMap){ .v = RR_VEC(T) })
#define RR_MAP_STR(T)       ((RrMap){ .v = RR_VEC(T), .text = 1 })

void  rr_map_free(RrMap *m);
/* The first record whose key is not less than the one given. */
int   rr_map_lower(const RrMap *m, int key);
int   rr_map_lower_str(const RrMap *m, const char *key);
void *rr_map_find(const RrMap *m, int key);             /* NULL: not there */
void *rr_map_find_str(const RrMap *m, const char *key);
/* The key's record, made (zeroed but for the key) when there is none. */
void *rr_map_get(RrMap *m, int key);
void *rr_map_get_str(RrMap *m, const char *key);
int   rr_map_erase(RrMap *m, int key);                  /* 1 when it was there */
int   rr_map_erase_str(RrMap *m, const char *key);

/* ---- an intrusive list ---- */
/* A ring through a link in each record; the list is a link of its own that must be set up with
   rr_list_init. */
typedef struct RrLink {
    struct RrLink *next, *prev;
} RrLink;

/* The record a link lies in. */
#define RR_REC(link, T, field)  ((T *)(void *)((char *)(link) - offsetof(T, field)))

static inline void rr_list_init(RrLink *list) { list->next = list->prev = list; }
static inline int  rr_list_empty(const RrLink *list) { return list->next == list; }
/* Puts link in front of at; in front of the list itself is its end. */
static inline void rr_list_insert(RrLink *at, RrLink *link)
{
    link->next = at;
    link->prev = at->prev;
    at->prev->next = link;
    at->prev = link;
}
static inline void rr_list_push_back(RrLink *list, RrLink *link) { rr_list_insert(list, link); }
static inline void rr_list_push_front(RrLink *list, RrLink *link) { rr_list_insert(list->next, link); }
static inline void rr_list_remove(RrLink *link)
{
    link->prev->next = link->next;
    link->next->prev = link->prev;
    link->next = link->prev = link;
}
int rr_list_count(const RrLink *list);

#endif

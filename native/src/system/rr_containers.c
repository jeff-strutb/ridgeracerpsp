/* rr_containers.c: the string, vectors, map and list of rr_containers.h. */
#include "rr/rr_containers.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static void *grow(void *p, size_t size)
{
    void *q = realloc(p, size);
    if (!q) {
        fprintf(stderr, "out of memory (%zu bytes)\n", size);
        abort();
    }
    return q;
}

/* The capacity to grow to so that need records fit. */
static int32_t room(int32_t cap, int32_t need)
{
    int32_t n = cap < 8 ? 8 : cap;
    while (n < need)
        n = n > INT32_MAX / 2 ? need : n * 2;
    return n;
}

/* ---- the string ---- */

void rr_str_free(RrStr *s)
{
    free(s->s);
    *s = (RrStr){ 0 };
}

void rr_str_clear(RrStr *s)
{
    s->len = 0;
    if (s->s)
        s->s[0] = 0;
}

void rr_str_reserve(RrStr *s, int len)
{
    if (len + 1 <= s->cap)
        return;
    s->cap = room(s->cap, len + 1);
    s->s = grow(s->s, (size_t)s->cap);
    s->s[s->len] = 0;
}

void rr_str_addn(RrStr *s, const char *text, int n)
{
    /* text may lie in the string itself */
    ptrdiff_t inside = s->s && text >= s->s && text <= s->s + s->len ? text - s->s : -1;

    if (n <= 0)
        return;
    rr_str_reserve(s, s->len + n);
    memmove(s->s + s->len, inside >= 0 ? s->s + inside : text, (size_t)n);
    s->len += n;
    s->s[s->len] = 0;
}

void rr_str_add(RrStr *s, const char *text)
{
    rr_str_addn(s, text, (int)strlen(text));
}

void rr_str_addc(RrStr *s, char c)
{
    rr_str_addn(s, &c, 1);
}

void rr_str_setn(RrStr *s, const char *text, int n)
{
    if (n < 0)
        n = 0;
    if (s->s && text >= s->s && text <= s->s + s->len) {
        memmove(s->s, text, (size_t)n);
        s->len = n;
        s->s[n] = 0;
        return;
    }
    rr_str_clear(s);
    rr_str_addn(s, text, n);
}

void rr_str_set(RrStr *s, const char *text)
{
    rr_str_setn(s, text, (int)strlen(text));
}

void rr_str_printf(RrStr *s, const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n <= 0)
        return;
    rr_str_reserve(s, s->len + n);
    va_start(ap, fmt);
    vsnprintf(s->s + s->len, (size_t)n + 1, fmt, ap);
    va_end(ap);
    s->len += n;
}

void rr_str_erase(RrStr *s, int at, int n)
{
    if (at < 0 || at >= s->len || n <= 0)
        return;
    if (n > s->len - at)
        n = s->len - at;
    memmove(s->s + at, s->s + at + n, (size_t)(s->len - at - n) + 1);
    s->len -= n;
}

int rr_str_eq(const RrStr *s, const char *text)
{
    return strcmp(rr_str_c(s), text) == 0;
}

/* ---- the vector of records ---- */

void rr_vec_init(RrVec *v, int size)
{
    *v = (RrVec){ .size = size };
}

void rr_vec_free(RrVec *v)
{
    free(v->p);
    v->p = NULL;
    v->n = v->cap = 0;
}

void rr_vec_clear(RrVec *v)
{
    v->n = 0;
}

void rr_vec_reserve(RrVec *v, int n)
{
    if (n <= v->cap)
        return;
    v->cap = room(v->cap, n);
    v->p = grow(v->p, (size_t)v->cap * (size_t)v->size);
}

void rr_vec_resize(RrVec *v, int n)
{
    if (n > v->n) {
        rr_vec_reserve(v, n);
        memset(rr_vec_at(v, v->n), 0, (size_t)(n - v->n) * (size_t)v->size);
    }
    v->n = n;
}

void *rr_vec_insert(RrVec *v, int at, const void *rec)
{
    size_t size = (size_t)v->size;
    char *slot;
    ptrdiff_t inside = -1;

    /* rec may lie in the vector itself */
    if (rec && v->p && (const char *)rec >= (char *)v->p && (const char *)rec < (char *)v->p + (size_t)v->n * size)
        inside = (const char *)rec - (char *)v->p;
    rr_vec_reserve(v, v->n + 1);
    slot = rr_vec_at(v, at);
    memmove(slot + size, slot, (size_t)(v->n - at) * size);
    v->n++;
    if (inside >= 0) {
        if (inside >= (ptrdiff_t)((size_t)at * size))
            inside += (ptrdiff_t)size;
        rec = (char *)v->p + inside;
    }
    if (rec)
        memcpy(slot, rec, size);
    else
        memset(slot, 0, size);
    return slot;
}

void *rr_vec_add(RrVec *v, const void *rec)
{
    return rr_vec_insert(v, v->n, rec);
}

void rr_vec_erase(RrVec *v, int at, int n)
{
    if (n <= 0)
        return;
    memmove(rr_vec_at(v, at), rr_vec_at(v, at + n), (size_t)(v->n - at - n) * (size_t)v->size);
    v->n -= n;
}

void rr_vec_pop(RrVec *v)
{
    if (v->n > 0)
        v->n--;
}

/* ---- the vector of pointers ---- */

void rr_ptrs_free(RrPtrVec *v)
{
    free(v->p);
    *v = (RrPtrVec){ 0 };
}

void rr_ptrs_insert(RrPtrVec *v, int at, void *p)
{
    if (v->n + 1 > v->cap) {
        v->cap = room(v->cap, v->n + 1);
        v->p = grow(v->p, (size_t)v->cap * sizeof(void *));
    }
    memmove(v->p + at + 1, v->p + at, (size_t)(v->n - at) * sizeof(void *));
    v->p[at] = p;
    v->n++;
}

void rr_ptrs_add(RrPtrVec *v, void *p)
{
    rr_ptrs_insert(v, v->n, p);
}

void rr_ptrs_erase(RrPtrVec *v, int at)
{
    memmove(v->p + at, v->p + at + 1, (size_t)(v->n - at - 1) * sizeof(void *));
    v->n--;
}

int rr_ptrs_find(const RrPtrVec *v, const void *p)
{
    for (int i = 0; i < v->n; i++)
        if (v->p[i] == p)
            return i;
    return -1;
}

/* ---- the map ---- */

static int32_t key_at(const RrMap *m, int i)
{
    int32_t k;
    memcpy(&k, rr_vec_at(&m->v, i), sizeof k);
    return k;
}

static const char *text_at(const RrMap *m, int i)
{
    const char *k;
    memcpy(&k, rr_vec_at(&m->v, i), sizeof k);
    return k;
}

void rr_map_free(RrMap *m)
{
    rr_vec_free(&m->v);
}

int rr_map_lower(const RrMap *m, int key)
{
    int lo = 0, hi = m->v.n;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (key_at(m, mid) < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

int rr_map_lower_str(const RrMap *m, const char *key)
{
    int lo = 0, hi = m->v.n;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (strcmp(text_at(m, mid), key) < 0)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

void *rr_map_find(const RrMap *m, int key)
{
    int i = rr_map_lower(m, key);
    return i < m->v.n && key_at(m, i) == key ? rr_vec_at(&m->v, i) : NULL;
}

void *rr_map_find_str(const RrMap *m, const char *key)
{
    int i = rr_map_lower_str(m, key);
    return i < m->v.n && strcmp(text_at(m, i), key) == 0 ? rr_vec_at(&m->v, i) : NULL;
}

void *rr_map_get(RrMap *m, int key)
{
    int i = rr_map_lower(m, key);
    int32_t k = key;
    void *rec;

    if (i < m->v.n && key_at(m, i) == key)
        return rr_vec_at(&m->v, i);
    rec = rr_vec_insert(&m->v, i, NULL);
    memcpy(rec, &k, sizeof k);
    return rec;
}

void *rr_map_get_str(RrMap *m, const char *key)
{
    int i = rr_map_lower_str(m, key);
    void *rec;

    if (i < m->v.n && strcmp(text_at(m, i), key) == 0)
        return rr_vec_at(&m->v, i);
    rec = rr_vec_insert(&m->v, i, NULL);
    memcpy(rec, &key, sizeof key);
    return rec;
}

int rr_map_erase(RrMap *m, int key)
{
    int i = rr_map_lower(m, key);
    if (i >= m->v.n || key_at(m, i) != key)
        return 0;
    rr_vec_erase(&m->v, i, 1);
    return 1;
}

int rr_map_erase_str(RrMap *m, const char *key)
{
    int i = rr_map_lower_str(m, key);
    if (i >= m->v.n || strcmp(text_at(m, i), key) != 0)
        return 0;
    rr_vec_erase(&m->v, i, 1);
    return 1;
}

/* ---- the list ---- */

int rr_list_count(const RrLink *list)
{
    int n = 0;
    for (const RrLink *l = list->next; l != list; l = l->next)
        n++;
    return n;
}

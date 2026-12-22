/* rb_int.h: what the core's files share. */
#ifndef RB_INT_H
#define RB_INT_H

#include <stdio.h>
#include "rb.h"

#ifdef _WIN32
#define RB_SEP '\\'
#else
#define RB_SEP '/'
#endif

/* ---- files (util.c): UTF-8 paths on every system ---- */
FILE    *rb_fopen(const char *path, const char *mode);
int      rb_seek(FILE *f, uint64_t off);              /* 1 on success */
uint64_t rb_file_size(const char *path);              /* 0 when missing */
int      rb_is_dir(const char *path);
int      rb_exists(const char *path);
int      rb_mkdirs(const char *path);                 /* mkdir -p; 1 on success */
int      rb_rmtree(const char *path);                 /* rm -rf; 1 on success */
int      rb_rename(const char *from, const char *to);
int      rb_write_file(const char *path, const void *p, size_t n);
int rb_set_private(const char *path);           /* for its owner only */
void    *rb_read_file(const char *path, size_t *n);   /* malloc'd; NULL when unreadable */
void     rb_join(char *out, size_t n, const char *a, const char *b);
int      rb_set_exec(const char *path);               /* chmod 755 (POSIX) */
int      rb_is_exec(const char *path);
int      rb_copy_file(const char *from, const char *to);
int      rb_copy_tree(const char *from, const char *to);   /* cp -R of a folder, or a file */
/* fn for every file under dir: its path, and its name from dir on with '/' between; stops at the first 0 */
int      rb_each_file(const char *dir, const char *prefix, int (*fn)(void *ctx, const char *path, const char *name),
                      void *ctx);
uint64_t rb_free_space(const char *dir);              /* bytes; 0 when unknown */
int      rb_user_dir(char *out, size_t n);            /* where the builder keeps what is the player's; made if missing */
int      rb_random(void *p, size_t n);                /* from the system, for a key; 1 on success */

void rb_err(char *err, size_t errlen, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

/* ---- a run: who hears of it, and where errors go ---- */
typedef struct rb_run {
    rb_progress cb;
    void *ctx;
    volatile int *cancel;
    char *err;
    size_t errlen;
    double from, to;                                  /* the part of the whole that the step now running has */
} rb_run;
void rb_say(rb_run *r, double f, const char *status);  /* f of the running step */
int  rb_cancelled(rb_run *r);                         /* 1, with the error set, once the player cancels */

/* ---- zip files (zip.c): entries as they are, never compressed anew; less than 4 GB in all ---- */
typedef struct rb_zip rb_zip;
rb_zip *rb_zip_new(const char *path, rb_run *run);    /* NULL with the error set */
/* a file or memory, stored; align: a power of two that its data starts at a multiple of (0: anywhere) */
int rb_zip_add(rb_zip *z, const char *name, const char *path, int exec, uint32_t align);
int rb_zip_add_mem(rb_zip *z, const char *name, const void *p, size_t n, uint32_t align);
/* all entries of another zip, compressed ones as they are, others aligned as Android wants them */
int rb_zip_add_zip(rb_zip *z, const char *path);
/* writes the list of entries and closes; signed with key for Android (apk.c) unless that is NULL. Frees z. */
struct rb_key;
int rb_zip_finish(rb_zip *z, const struct rb_key *key);
void rb_zip_drop(rb_zip *z);
int rb_zip_has(const char *path, const char *name);   /* whether a zip lists an entry of that name */

/* ---- signing for Android (apk.c, crypto.c) ---- */
void rb_sha256(const void *p, size_t n, uint8_t out[32]);
typedef struct rb_key { uint8_t secret[32], x[32], y[32]; } rb_key;
int rb_key_make(const uint8_t secret[32], rb_key *out);   /* 0: these bytes are no key */
/* an ECDSA signature (P-256, SHA-256) of a message, as DER; returns its length, at most 72 */
size_t rb_key_sign(const rb_key *k, const void *msg, size_t n, uint8_t out[80]);
/* the player's own key: made the first time and kept, so that a later build updates the installed game */
int rb_android_key(rb_key *out, char *err, size_t errlen);
/* the block that goes between the entries (the first entries_size bytes of f) and the list; malloc'd */
uint8_t *rb_apk_block(FILE *f, uint64_t entries_size, const uint8_t *list, size_t list_size, const uint8_t *end,
                      size_t end_size, const rb_key *key, size_t *size, rb_run *run);

#endif

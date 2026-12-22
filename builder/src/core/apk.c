/* apk.c: Android's package signature, its scheme v2, which every Android from 7 on checks.
 *
 * A block between a zip's entries and its list holds, for each signer: the digest of the whole file (of three
 * parts, in pieces of 1 MB: the entries, the list, the end), the certificate, and the signature of those. The key
 * is the player's own, made here the first time and kept: Android lets a package replace an installed one, and
 * keeps its saves, only when both are signed with the same key. */
#include <stdlib.h>
#include <string.h>
#include "conv_media.h"
#include "rb_int.h"

/* ---- bytes that grow ---- */

typedef struct Bytes { uint8_t *p; size_t n, cap; } Bytes;

static void put(Bytes *b, const void *p, size_t n)
{
    if (b->n + n > b->cap) {
        b->cap = (b->n + n) * 2 + 64;
        b->p = realloc(b->p, b->cap);
        if (!b->p)
            abort();
    }
    memcpy(b->p + b->n, p, n);
    b->n += n;
}

static void put_u32(Bytes *b, uint32_t v)
{
    uint8_t p[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    put(b, p, 4);
}

static void put_u64(Bytes *b, uint64_t v)
{
    put_u32(b, (uint32_t)v);
    put_u32(b, (uint32_t)(v >> 32));
}

/* a part with its length before it; the part is freed */
static void put_part(Bytes *b, Bytes *part)
{
    put_u32(b, (uint32_t)part->n);
    put(b, part->p, part->n);
    free(part->p);
    *part = (Bytes){ 0 };
}

/* the same in DER: a tag, the length, the content */
static void put_der(Bytes *b, uint8_t tag, Bytes *part)
{
    uint8_t head[4] = { tag };
    size_t n = 2;
    if (part->n < 128) {
        head[1] = (uint8_t)part->n;
    } else if (part->n < 256) {
        head[1] = 0x81;
        head[2] = (uint8_t)part->n;
        n = 3;
    } else {
        head[1] = 0x82;
        head[2] = (uint8_t)(part->n >> 8);
        head[3] = (uint8_t)part->n;
        n = 4;
    }
    put(b, head, n);
    put(b, part->p, part->n);
    free(part->p);
    *part = (Bytes){ 0 };
}

/* ---- the certificate ---- */

/* SEQUENCE { ecdsa-with-SHA256 } */
static const uint8_t kSignedWith[] = { 0x30, 10, 6, 8, 0x2a, 0x86, 0x48, 0xce, 0x3d, 4, 3, 2 };
/* SEQUENCE { ecPublicKey, prime256v1 } */
static const uint8_t kCurve[] = { 0x30, 19, 6, 7, 0x2a, 0x86, 0x48, 0xce, 0x3d, 2, 1,
                                  6, 8, 0x2a, 0x86, 0x48, 0xce, 0x3d, 3, 1, 7 };
/* the name CN=Ridge Racer */
static const uint8_t kName[] = { 0x30, 22, 0x31, 20, 0x30, 18, 6, 3, 0x55, 4, 3, 12, 11,
                                 'R', 'i', 'd', 'g', 'e', ' ', 'R', 'a', 'c', 'e', 'r' };

static Bytes public_key(const rb_key *k)
{
    Bytes bits = { 0 }, both = { 0 }, out = { 0 };
    put(&bits, (uint8_t[]){ 0, 4 }, 2);
    put(&bits, k->x, 32);
    put(&bits, k->y, 32);
    put(&both, kCurve, sizeof kCurve);
    put_der(&both, 3, &bits);
    put_der(&out, 0x30, &both);
    return out;
}

/* Signed by itself. Everything in it is fixed or the key's, so a key always has the same certificate, which is
 * what Android compares. */
static Bytes certificate(const rb_key *k)
{
    static const uint8_t version[] = { 0xa0, 3, 2, 1, 2 }, serial[] = { 2, 1, 1 };
    static const char since[] = "\x17\x0d" "200101000000Z", until[] = "\x18\x0f" "20991231235959Z";
    Bytes inner = { 0 }, dates = { 0 }, whole = { 0 }, bits = { 0 }, out = { 0 }, key = public_key(k), tbs = { 0 };
    uint8_t sig[80];

    put(&inner, version, sizeof version);
    put(&inner, serial, sizeof serial);
    put(&inner, kSignedWith, sizeof kSignedWith);
    put(&inner, kName, sizeof kName);
    put(&dates, since, sizeof since - 1);
    put(&dates, until, sizeof until - 1);
    put_der(&inner, 0x30, &dates);
    put(&inner, kName, sizeof kName);
    put(&inner, key.p, key.n);
    free(key.p);
    put_der(&tbs, 0x30, &inner);
    put(&bits, (uint8_t[]){ 0 }, 1);
    put(&bits, sig, rb_key_sign(k, tbs.p, tbs.n, sig));
    put(&whole, tbs.p, tbs.n);
    free(tbs.p);
    put(&whole, kSignedWith, sizeof kSignedWith);
    put_der(&whole, 3, &bits);
    put_der(&out, 0x30, &whole);
    return out;
}

/* ---- the player's key ---- */

int rb_android_key(rb_key *out, char *err, size_t errlen)
{
    char dir[2048], path[2048];
    uint8_t secret[32];
    size_t n = 0;
    uint8_t *had;

    if (!rb_user_dir(dir, sizeof dir)) {
        rb_err(err, errlen, "cannot make a folder for the Android signing key");
        return 0;
    }
    rb_join(path, sizeof path, dir, "android-signing.key");
    had = rb_read_file(path, &n);
    if (had) {
        int ok = n == 32 && rb_key_make(had, out);
        free(had);
        if (!ok)
            rb_err(err, errlen, "%s is not a key this builder made; move it away and build again", path);
        return ok;
    }
    if (rb_exists(path)) {
        rb_err(err, errlen, "%s cannot be read", path);
        return 0;
    }
    do {
        if (!rb_random(secret, sizeof secret)) {
            rb_err(err, errlen, "the system gave no random numbers for a signing key");
            return 0;
        }
    } while (!rb_key_make(secret, out));
    if (!rb_write_file(path, "", 0) || !rb_set_private(path) || !rb_write_file(path, secret, sizeof secret)) {
        rb_err(err, errlen, "cannot write %s", path);
        return 0;
    }
    return 1;
}

/* ---- the digest ---- */

enum { PIECE = 1 << 20, BATCH = 64 };

typedef struct Pieces { const uint8_t *p; size_t n; uint8_t (*digest)[32]; } Pieces;

static void digest_piece(void *ctx, int i)
{
    const Pieces *a = ctx;
    size_t at = (size_t)i * PIECE, n = a->n - at < PIECE ? a->n - at : PIECE;
    uint8_t *q = malloc(n + 5);
    if (!q)
        abort();
    q[0] = 0xa5;
    for (int k = 0; k < 4; k++)
        q[1 + k] = (uint8_t)(n >> 8 * k);
    memcpy(q + 5, a->p + at, n);
    rb_sha256(q, n + 5, a->digest[i]);
    free(q);
}

static void digest_all(Bytes *digests, const uint8_t *p, size_t n)
{
    uint8_t digest[BATCH][32];
    while (n) {
        size_t part = n < (size_t)BATCH * PIECE ? n : (size_t)BATCH * PIECE;
        int count = (int)((part + PIECE - 1) / PIECE);
        media_share_out(digest_piece, &(Pieces){ p, part, digest }, count);
        put(digests, digest, (size_t)count * 32);
        p += part;
        n -= part;
    }
}

uint8_t *rb_apk_block(FILE *f, uint64_t entries_size, const uint8_t *list, size_t list_size, const uint8_t *end,
                      size_t end_size, const rb_key *key, size_t *size, rb_run *run)
{
    enum { ECDSA_SHA256 = 0x0201 };
    static const uint32_t kSchemeV2 = 0x7109871a;
    Bytes digests = { 0 }, top = { 0 }, one = { 0 }, all = { 0 }, data = { 0 }, signer = { 0 }, value = { 0 }, out = { 0 };
    uint8_t *buf = malloc((size_t)BATCH * PIECE), whole[32], sig[80];

    if (!buf || fflush(f) != 0 || !rb_seek(f, 0)) {
        free(buf);
        rb_err(run->err, run->errlen, "the package cannot be read back");
        return NULL;
    }
    for (uint64_t at = 0; at < entries_size;) {
        size_t n = entries_size - at < (uint64_t)BATCH * PIECE ? (size_t)(entries_size - at) : (size_t)BATCH * PIECE;
        int stop = rb_cancelled(run);
        if (!stop && fread(buf, 1, n, f) != n) {
            rb_err(run->err, run->errlen, "the package cannot be read back");
            stop = 1;
        }
        if (stop) {
            free(buf);
            free(digests.p);
            return NULL;
        }
        digest_all(&digests, buf, n);
        at += n;
        rb_say(run, (double)at / (double)entries_size, NULL);
    }
    free(buf);
    digest_all(&digests, list, list_size);
    digest_all(&digests, end, end_size);
    put(&top, (uint8_t[]){ 0x5a }, 1);
    put_u32(&top, (uint32_t)(digests.n / 32));
    put(&top, digests.p, digests.n);
    free(digests.p);
    rb_sha256(top.p, top.n, whole);
    free(top.p);

    /* what is signed: the digest, the certificate, and no attributes */
    put_u32(&one, ECDSA_SHA256);
    put_u32(&one, 32);
    put(&one, whole, 32);
    put_part(&all, &one);
    put_part(&data, &all);
    one = certificate(key);
    put_part(&all, &one);
    put_part(&data, &all);
    put_u32(&data, 0);

    size_t n = rb_key_sign(key, data.p, data.n, sig);
    put_part(&signer, &data);
    put_u32(&one, ECDSA_SHA256);
    put_u32(&one, (uint32_t)n);
    put(&one, sig, n);
    put_part(&all, &one);
    put_part(&signer, &all);
    one = public_key(key);
    put_part(&signer, &one);
    put_part(&all, &signer);
    put_part(&value, &all);

    uint64_t length = 8 + 4 + value.n + 8 + 16;         /* all but the length itself */
    put_u64(&out, length);
    put_u64(&out, 4 + value.n);
    put_u32(&out, kSchemeV2);
    put(&out, value.p, value.n);
    free(value.p);
    put_u64(&out, length);
    put(&out, "APK Sig Block 42", 16);
    *size = out.n;
    return out.p;
}

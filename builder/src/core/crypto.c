/* crypto.c: SHA-256 (FIPS 180-4) and ECDSA on the curve P-256 (FIPS 186-5), with which an Android package is
 * signed. The number a signature needs comes from the key and the message (RFC 6979), so the same package signed
 * with the same key is the same file. The key is the player's own and signs on the player's own machine: nothing
 * here hides how long it takes. */
#include <string.h>
#include "rb_int.h"

/* ---- SHA-256 ---- */

typedef struct Sha { uint32_t h[8]; uint64_t len; uint8_t buf[64]; } Sha;

static const uint32_t kRound[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t ror(uint32_t x, int n) { return x >> n | x << (32 - n); }

static void sha_block(uint32_t h[8], const uint8_t *p)
{
    uint32_t w[64], v[8];

    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t a = w[i - 15], b = w[i - 2];
        w[i] = w[i - 16] + (ror(a, 7) ^ ror(a, 18) ^ a >> 3) + w[i - 7] + (ror(b, 17) ^ ror(b, 19) ^ b >> 10);
    }
    memcpy(v, h, sizeof v);
    for (int i = 0; i < 64; i++) {
        uint32_t e = v[4], a = v[0];
        uint32_t x = v[7] + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & v[5]) ^ (~e & v[6])) + kRound[i] + w[i];
        uint32_t y = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & v[1]) ^ (a & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 7 * sizeof *v);
        v[4] += x;
        v[0] = x + y;
    }
    for (int i = 0; i < 8; i++)
        h[i] += v[i];
}

static void sha_begin(Sha *s)
{
    static const uint32_t start[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                       0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    memcpy(s->h, start, sizeof start);
    s->len = 0;
}

static void sha_add(Sha *s, const void *data, size_t n)
{
    const uint8_t *p = data;
    size_t have = (size_t)(s->len & 63);

    s->len += n;
    while (n) {
        if (!have && n >= 64) {
            sha_block(s->h, p);
            p += 64;
            n -= 64;
            continue;
        }
        size_t take = 64 - have < n ? 64 - have : n;
        memcpy(s->buf + have, p, take);
        p += take;
        n -= take;
        have = (have + take) & 63;
        if (!have)
            sha_block(s->h, s->buf);
    }
}

static void sha_end(Sha *s, uint8_t out[32])
{
    static const uint8_t pad[64] = { 0x80 };
    uint64_t bits = s->len * 8;
    size_t have = (size_t)(s->len & 63);
    uint8_t len[8];

    for (int i = 0; i < 8; i++)
        len[i] = (uint8_t)(bits >> (56 - 8 * i));
    sha_add(s, pad, have < 56 ? 56 - have : 120 - have);
    sha_add(s, len, 8);
    for (int i = 0; i < 32; i++)
        out[i] = (uint8_t)(s->h[i / 4] >> (24 - 8 * (i % 4)));
}

void rb_sha256(const void *p, size_t n, uint8_t out[32])
{
    Sha s;
    sha_begin(&s);
    sha_add(&s, p, n);
    sha_end(&s, out);
}

/* HMAC (RFC 2104) of up to four pieces. key and out may be the same. */
static void hmac(const uint8_t key[32], const void *const *piece, const size_t *size, int n, uint8_t out[32])
{
    uint8_t in[64], outer[64], d[32];
    Sha s;

    for (int i = 0; i < 64; i++) {
        uint8_t k = i < 32 ? key[i] : 0;
        in[i] = k ^ 0x36;
        outer[i] = k ^ 0x5c;
    }
    sha_begin(&s);
    sha_add(&s, in, 64);
    for (int i = 0; i < n; i++)
        sha_add(&s, piece[i], size[i]);
    sha_end(&s, d);
    sha_begin(&s);
    sha_add(&s, outer, 64);
    sha_add(&s, d, 32);
    sha_end(&s, out);
}

/* ---- numbers of 256 bits, the lowest 64 first, modulo a prime, in Montgomery's form ---- */

typedef struct Num { uint64_t v[4]; } Num;
typedef unsigned __int128 Wide;
typedef struct Mod {
    Num m, one, square;                 /* the prime; 2^256 and 2^512 modulo it */
    uint64_t inverse;                   /* -1/m modulo 2^64 */
} Mod;

static int less(const Num *a, const Num *b)
{
    for (int i = 3; i >= 0; i--)
        if (a->v[i] != b->v[i])
            return a->v[i] < b->v[i];
    return 0;
}

static int is_zero(const Num *a) { return !(a->v[0] | a->v[1] | a->v[2] | a->v[3]); }

static uint64_t take(Num *r, const Num *a, const Num *b)        /* r = a - b; returns the borrow */
{
    uint64_t borrow = 0;
    for (int i = 0; i < 4; i++) {
        Wide d = (Wide)a->v[i] - b->v[i] - borrow;
        r->v[i] = (uint64_t)d;
        borrow = (uint64_t)(d >> 64) & 1;
    }
    return borrow;
}

static uint64_t give(Num *r, const Num *a, const Num *b)        /* r = a + b; returns the carry */
{
    uint64_t carry = 0;
    for (int i = 0; i < 4; i++) {
        Wide s = (Wide)a->v[i] + b->v[i] + carry;
        r->v[i] = (uint64_t)s;
        carry = (uint64_t)(s >> 64);
    }
    return carry;
}

static Num add(const Num *a, const Num *b, const Mod *m)
{
    Num r;
    if (give(&r, a, b) || !less(&r, &m->m))
        take(&r, &r, &m->m);
    return r;
}

static Num sub(const Num *a, const Num *b, const Mod *m)
{
    Num r;
    if (take(&r, a, b))
        give(&r, &r, &m->m);
    return r;
}

static Num mul(const Num *a, const Num *b, const Mod *m)        /* a b / 2^256 */
{
    uint64_t t[6] = { 0 };
    Num r;

    for (int i = 0; i < 4; i++) {
        Wide c = 0;
        for (int j = 0; j < 4; j++) {
            c += (Wide)a->v[i] * b->v[j] + t[j];
            t[j] = (uint64_t)c;
            c >>= 64;
        }
        c += t[4];
        t[4] = (uint64_t)c;
        t[5] = (uint64_t)(c >> 64);
        uint64_t q = t[0] * m->inverse;
        c = ((Wide)q * m->m.v[0] + t[0]) >> 64;
        for (int j = 1; j < 4; j++) {
            c += (Wide)q * m->m.v[j] + t[j];
            t[j - 1] = (uint64_t)c;
            c >>= 64;
        }
        c += t[4];
        t[3] = (uint64_t)c;
        t[4] = t[5] + (uint64_t)(c >> 64);
    }
    memcpy(r.v, t, sizeof r.v);
    if (t[4] || !less(&r, &m->m))
        take(&r, &r, &m->m);
    return r;
}

static Mod modulus(const Num *p)
{
    Mod m = { .m = *p, .inverse = 1 };
    Num zero = { { 0 } }, x;

    for (int i = 0; i < 6; i++)
        m.inverse *= 2 - p->v[0] * m.inverse;           /* 1/m, twice as many bits right each time */
    m.inverse = -m.inverse;
    take(&x, &zero, p);                                 /* 2^256 - m: both primes are above 2^255 */
    m.one = x;
    for (int i = 0; i < 256; i++)
        x = add(&x, &x, &m);
    m.square = x;
    return m;
}

static Num into(const Num *a, const Mod *m) { return mul(a, &m->square, m); }
static Num from(const Num *a, const Mod *m)
{
    Num one = { { 1, 0, 0, 0 } };
    return mul(a, &one, m);
}

static Num inverse(const Num *a, const Mod *m)          /* a^(m - 2) */
{
    Num two = { { 2, 0, 0, 0 } }, e, r = m->one;
    take(&e, &m->m, &two);
    for (int i = 255; i >= 0; i--) {
        r = mul(&r, &r, m);
        if (e.v[i / 64] >> (i % 64) & 1)
            r = mul(&r, a, m);
    }
    return r;
}

static Num read_num(const uint8_t p[32])
{
    Num r = { { 0 } };
    for (int i = 0; i < 32; i++)
        r.v[3 - i / 8] |= (uint64_t)p[i] << (56 - 8 * (i % 8));
    return r;
}

static void write_num(const Num *a, uint8_t p[32])
{
    for (int i = 0; i < 32; i++)
        p[i] = (uint8_t)(a->v[3 - i / 8] >> (56 - 8 * (i % 8)));
}

/* ---- the curve y^2 = x^3 - 3 x + b ---- */

static const Num kP = { { 0xffffffffffffffffull, 0x00000000ffffffffull, 0, 0xffffffff00000001ull } };
static const Num kN = { { 0xf3b9cac2fc632551ull, 0xbce6faada7179e84ull, 0xffffffffffffffffull, 0xffffffff00000000ull } };
static const Num kGx = { { 0xf4a13945d898c296ull, 0x77037d812deb33a0ull, 0xf8bce6e563a440f2ull, 0x6b17d1f2e12c4247ull } };
static const Num kGy = { { 0xcbb6406837bf51f5ull, 0x2bce33576b315eceull, 0x8ee7eb4a7c0f9e16ull, 0x4fe342e2fe1a7f9bull } };

typedef struct Point { Num x, y, z; } Point;            /* x/z^2, y/z^3; z 0: the point far away */

static Point twice(const Point *p, const Mod *m)
{
    Point r;
    if (is_zero(&p->z) || is_zero(&p->y))
        return (Point){ m->one, m->one, { { 0 } } };
    Num zz = mul(&p->z, &p->z, m), yy = mul(&p->y, &p->y, m), s = mul(&p->x, &yy, m);
    Num a = sub(&p->x, &zz, m), b = add(&p->x, &zz, m), t = mul(&a, &b, m), k = add(&t, &t, m);
    k = add(&k, &t, m);                                 /* 3 (x - z^2) (x + z^2) */
    s = add(&s, &s, m);
    s = add(&s, &s, m);
    Num four = mul(&yy, &yy, m);
    for (int i = 0; i < 3; i++)
        four = add(&four, &four, m);                    /* 8 y^4 */
    r.x = mul(&k, &k, m);
    r.x = sub(&r.x, &s, m);
    r.x = sub(&r.x, &s, m);
    t = sub(&s, &r.x, m);
    r.y = mul(&k, &t, m);
    r.y = sub(&r.y, &four, m);
    r.z = mul(&p->y, &p->z, m);
    r.z = add(&r.z, &r.z, m);
    return r;
}

static Point plus(const Point *p, const Point *q, const Mod *m)
{
    Point r;
    if (is_zero(&p->z))
        return *q;
    if (is_zero(&q->z))
        return *p;
    Num pz = mul(&p->z, &p->z, m), qz = mul(&q->z, &q->z, m);
    Num u = mul(&p->x, &qz, m), v = mul(&q->x, &pz, m), s, t;
    s = mul(&p->y, &qz, m);
    s = mul(&s, &q->z, m);
    t = mul(&q->y, &pz, m);
    t = mul(&t, &p->z, m);
    Num h = sub(&v, &u, m), k = sub(&t, &s, m);
    if (is_zero(&h))
        return is_zero(&k) ? twice(p, m) : (Point){ m->one, m->one, { { 0 } } };
    Num hh = mul(&h, &h, m), hhh = mul(&hh, &h, m), a = mul(&u, &hh, m), b;
    r.x = mul(&k, &k, m);
    r.x = sub(&r.x, &hhh, m);
    r.x = sub(&r.x, &a, m);
    r.x = sub(&r.x, &a, m);
    b = sub(&a, &r.x, m);
    r.y = mul(&k, &b, m);
    b = mul(&s, &hhh, m);
    r.y = sub(&r.y, &b, m);
    r.z = mul(&p->z, &q->z, m);
    r.z = mul(&r.z, &h, m);
    return r;
}

/* k times the base point, k from 1 to n - 1 */
static void base_times(const Num *k, Num *x, Num *y)
{
    Mod m = modulus(&kP);
    Point g = { into(&kGx, &m), into(&kGy, &m), m.one }, r = { m.one, m.one, { { 0 } } };

    for (int i = 255; i >= 0; i--) {
        r = twice(&r, &m);
        if (k->v[i / 64] >> (i % 64) & 1)
            r = plus(&r, &g, &m);
    }
    Num z = inverse(&r.z, &m), zz = mul(&z, &z, &m), zzz = mul(&zz, &z, &m);
    *x = mul(&r.x, &zz, &m);
    *y = mul(&r.y, &zzz, &m);
    *x = from(x, &m);
    *y = from(y, &m);
}

int rb_key_make(const uint8_t secret[32], rb_key *out)
{
    Num d = read_num(secret), x, y;

    if (is_zero(&d) || !less(&d, &kN))
        return 0;
    base_times(&d, &x, &y);
    memcpy(out->secret, secret, 32);
    write_num(&x, out->x);
    write_num(&y, out->y);
    return 1;
}

static size_t der_number(uint8_t *out, const uint8_t v[32])
{
    int skip = 0;
    while (skip < 31 && !v[skip])
        skip++;
    int zero = v[skip] >> 7, n = 32 - skip;
    out[0] = 2;
    out[1] = (uint8_t)(n + zero);
    out[2] = 0;
    memcpy(out + 2 + zero, v + skip, (size_t)n);
    return (size_t)(2 + zero + n);
}

size_t rb_key_sign(const rb_key *key, const void *msg, size_t size, uint8_t out[80])
{
    static const uint8_t mark[2] = { 0, 1 };
    Mod m = modulus(&kN);
    uint8_t hash[32], z[32], v[32], k[32], part[32];
    Num d = read_num(key->secret), e, r, s;

    rb_sha256(msg, size, hash);
    e = read_num(hash);
    if (!less(&e, &kN))
        take(&e, &e, &kN);
    write_num(&e, z);
    memset(v, 1, sizeof v);
    memset(k, 0, sizeof k);
    for (int i = 0; i < 2; i++) {
        hmac(k, (const void *[]){ v, &mark[i], key->secret, z }, (size_t[]){ 32, 1, 32, 32 }, 4, k);
        hmac(k, (const void *[]){ v }, (size_t[]){ 32 }, 1, v);
    }
    for (;;) {
        Num t, y;
        hmac(k, (const void *[]){ v }, (size_t[]){ 32 }, 1, v);
        t = read_num(v);
        if (!is_zero(&t) && less(&t, &kN)) {
            base_times(&t, &r, &y);
            if (!less(&r, &kN))
                take(&r, &r, &kN);
            /* s = (e + r d) / t */
            Num rm = into(&r, &m), dm = into(&d, &m), em = into(&e, &m), tm = into(&t, &m);
            s = mul(&rm, &dm, &m);
            s = add(&s, &em, &m);
            tm = inverse(&tm, &m);
            s = mul(&s, &tm, &m);
            s = from(&s, &m);
            if (!is_zero(&r) && !is_zero(&s))
                break;
        }
        hmac(k, (const void *[]){ v, &mark[0] }, (size_t[]){ 32, 1 }, 2, k);
        hmac(k, (const void *[]){ v }, (size_t[]){ 32 }, 1, v);
    }
    size_t n = 2;
    write_num(&r, part);
    n += der_number(out + n, part);
    write_num(&s, part);
    n += der_number(out + n, part);
    out[0] = 0x30;
    out[1] = (uint8_t)(n - 2);
    return n;
}

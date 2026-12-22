/* d3d_shader.c: the shader variants of both Direct3D renderers.
 *
 * rdr_hlsl.h is compiled by the system's d3dcompiler_47.dll for each combination of defines that
 * a pipeline key leads to. What has been compiled is kept in memory and, in the save folder, in
 * shaders.d3d, which the next run reads at its start; pipelines.d3d lists the keys that were
 * drawn with, so that the next run can make their pipelines before they are needed. Both files
 * carry a hash of the source and are started again when it differs. */
#define COBJMACROS
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rdr_d3d_api.h"
#include "rdr_hlsl.h"
#include "host/host.h"

#define BUCKETS 512
#define MAXDEF  24

typedef HRESULT (WINAPI *CompileFn)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *,
                                    LPCSTR, LPCSTR, UINT, UINT, ID3DBlob **, ID3DBlob **);

typedef struct Code {
    struct Code *next;
    uint64_t id;                        /* the entry point, the profile and the defines, hashed */
    void *p;                            /* NULL: it does not compile */
    size_t n;
} Code;

typedef struct Head { char magic[4]; uint32_t size; uint64_t source; } Head;
typedef struct Rec { uint64_t id, check; uint32_t n, pad; } Rec;

static SRWLOCK      s_lock = SRWLOCK_INIT;
static SRWLOCK      s_file = SRWLOCK_INIT;      /* the two files */
static Code        *s_code[BUCKETS];
static uint64_t     s_source;
static D3dPipeKey  *s_keys;
static int          s_nkeys, s_capkeys, s_nknown;   /* s_nknown of them are from earlier runs */
static int          s_opened;

/* ---- the files ---- */
static void path_of(char *out, size_t n, const char *name)
{
    snprintf(out, n, "%s/%s", host_save_dir(), name);
}

/* The whole file after its head; NULL when there is none or it is of another source. */
static uint8_t *load(const char *name, const char *magic, uint32_t size, size_t *n)
{
    char path[1024];
    uint8_t *b = NULL;
    Head h;
    long end;
    FILE *f;
    *n = 0;
    path_of(path, sizeof path, name);
    if (!(f = host_fopen(path, "rb")))
        return NULL;
    if (fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.magic, magic, 4) && h.size == size && h.source == s_source &&
        !fseek(f, 0, SEEK_END) && (end = ftell(f)) > (long)sizeof h && !fseek(f, sizeof h, SEEK_SET) &&
        (b = (uint8_t *)malloc((size_t)end - sizeof h)) != NULL)
        *n = fread(b, 1, (size_t)end - sizeof h, f);
    fclose(f);
    return b;
}

static void start_file(const char *name, const char *magic, uint32_t size)
{
    char path[1024];
    Head h;
    FILE *f;
    path_of(path, sizeof path, name);
    if (!(f = host_fopen(path, "wb")))
        return;
    memcpy(h.magic, magic, 4);
    h.size = size;
    h.source = s_source;
    fwrite(&h, sizeof h, 1, f);
    fclose(f);
}

static void append(const char *name, const void *a, size_t na, const void *b, size_t nb)
{
    char path[1024];
    uint8_t *all = (uint8_t *)malloc(na + nb);
    FILE *f;
    if (!all)
        return;
    memcpy(all, a, na);
    if (nb)
        memcpy(all + na, b, nb);
    path_of(path, sizeof path, name);
    AcquireSRWLockExclusive(&s_file);
    if ((f = host_fopen(path, "ab")) != NULL) {         /* (in one piece: a record is whole or last) */
        fwrite(all, 1, na + nb, f);
        fclose(f);
    }
    ReleaseSRWLockExclusive(&s_file);
    free(all);
}

/* ---- compiled code ---- */
static Code *find(uint64_t id)
{
    Code *c;
    for (c = s_code[id % BUCKETS]; c; c = c->next)
        if (c->id == id)
            return c;
    return NULL;
}

/* Keeps a copy of p; the one already there when two threads were at it. */
static Code *keep(uint64_t id, const void *p, size_t n, int *fresh)
{
    Code *c;
    AcquireSRWLockExclusive(&s_lock);
    c = find(id);
    if (fresh)
        *fresh = c == NULL;
    if (!c && (c = (Code *)calloc(1, sizeof *c)) != NULL) {
        c->id = id;
        if (p && (c->p = malloc(n)) != NULL) {
            memcpy(c->p, p, n);
            c->n = n;
        }
        c->next = s_code[id % BUCKETS];
        s_code[id % BUCKETS] = c;
    }
    ReleaseSRWLockExclusive(&s_lock);
    return c;
}

static CompileFn compiler(void)
{
    static CompileFn fn;
    static LONG tried;
    if (!fn) {
        HMODULE m = LoadLibraryA("d3dcompiler_47.dll");
        if (m)
            fn = (CompileFn)(void *)GetProcAddress(m, "D3DCompile");
        if (!fn && !InterlockedExchange(&tried, 1))
            fprintf(stderr, "rdr: no d3dcompiler_47.dll\n");
    }
    return fn;
}

static int get(const char *entry, const char *profile, const D3D_SHADER_MACRO *def, D3dCode *out)
{
    ID3DBlob *code = NULL, *err = NULL;
    CompileFn fn;
    uint64_t id;
    Code *c;
    int i, fresh = 0;

    id = d3d_hash(entry, strlen(entry) + 1, 0);
    id = d3d_hash(profile, strlen(profile) + 1, id);
    for (i = 0; def[i].Name; i++) {
        id = d3d_hash(def[i].Name, strlen(def[i].Name) + 1, id);
        id = d3d_hash(def[i].Definition, strlen(def[i].Definition) + 1, id);
    }
    AcquireSRWLockShared(&s_lock);
    c = find(id);
    ReleaseSRWLockShared(&s_lock);
    if (!c && (fn = compiler()) != NULL) {
        const HRESULT hr = fn(k_hlsl, sizeof k_hlsl - 1, "rdr_hlsl", def, NULL, entry, profile,
                              D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
        if (FAILED(hr) || !code) {
            fprintf(stderr, "rdr: %s %s: 0x%08lx: %s\n", entry, profile, (unsigned long)hr,
                    err ? (const char *)ID3D10Blob_GetBufferPointer(err) : "");
            for (i = 0; def[i].Name; i++)
                fprintf(stderr, " %s=%s", def[i].Name, def[i].Definition);
            fprintf(stderr, "\n");
            c = keep(id, NULL, 0, NULL);                /* (not tried again) */
        } else {
            const void *p = ID3D10Blob_GetBufferPointer(code);
            const size_t n = ID3D10Blob_GetBufferSize(code);
            c = keep(id, p, n, &fresh);
            if (fresh) {
                Rec r;
                memset(&r, 0, sizeof r);
                r.id = id;
                r.n = (uint32_t)n;
                r.check = d3d_hash(p, n, 0);
                append("shaders.d3d", &r, sizeof r, p, n);
            }
        }
        if (code)
            ID3D10Blob_Release(code);
        if (err)
            ID3D10Blob_Release(err);
    }
    if (!c || !c->p)
        return 0;
    out->p = c->p;
    out->n = c->n;
    return 1;
}

/* ---- a key's defines ---- */
typedef struct Defs { D3D_SHADER_MACRO m[MAXDEF]; int n; } Defs;

static void def(Defs *d, const char *name, int v)
{
    static const char *const digit[8] = { "0", "1", "2", "3", "4", "5", "6", "7" };
    d->m[d->n].Name = name;
    d->m[d->n].Definition = digit[v & 7];
    d->n++;
}

int d3d_shaders(const D3dPipeKey *pk, int sm4, D3dCode *vs, D3dCode *ps)
{
    const RdrKey *k = &pk->k;
    const char *const vp = sm4 ? "vs_4_0" : "vs_5_0", *const pp = sm4 ? "ps_4_0" : "ps_5_0";
    const int is2d = k->is2d != 0, tex = k->textured != 0, fog = k->fog && !is2d;
    const int light = k->lighting && !is2d, c1 = light && k->separate_specular;
    const int gen = tex && !is2d ? k->tex_gen : 0;
    Defs v, p;

    ps->p = NULL;
    ps->n = 0;
    memset(&v, 0, sizeof v);
    memset(&p, 0, sizeof p);
    if (pk->kind != D3D_PIPE_DRAW) {
        def(&v, "RECT", 1);
        if (!get("vs_rect", vp, v.m, vs))
            return 0;
        return pk->kind == D3D_PIPE_COUNT || get(pk->kind == D3D_PIPE_FILL ? "ps_fill" : "ps_copy", pp, v.m, ps);
    }
    /* what both stages agree on */
    def(&v, "VERTEX", 1);
    def(&p, "PIXEL", 1);
    if (sm4) {
        def(&v, "SM4", 1);
        def(&p, "SM4", 1);
    }
    def(&v, "IS2D", is2d);
    def(&p, "IS2D", is2d);
    def(&v, "TEX", tex);
    def(&p, "TEX", tex);
    def(&v, "FOG", fog);
    def(&p, "FOG", fog);
    def(&v, "C1", c1);
    def(&p, "C1", c1);
    def(&v, "FLAT", !k->smooth);
    def(&p, "FLAT", !k->smooth);

    def(&v, "SKIN", k->skinned && !is2d);
    def(&v, "VCOL", (k->vflags & GFX_V_COLOR) != 0);
    def(&v, "VNRM", (k->vflags & GFX_V_NORMAL) != 0 && !is2d);
    def(&v, "LIGHT", light);
    def(&v, "SEPSPEC", c1);
    def(&v, "CMAT", light ? k->color_material : 0);
    def(&v, "TGEN", gen);
    def(&v, "TSRC", gen == GFX_TG_MATRIX ? k->tex_source : 0);
    def(&v, "ENVU", gen == GFX_TG_ENV ? k->env_u & 3 : 0);
    def(&v, "ENVV", gen == GFX_TG_ENV ? k->env_v & 3 : 0);

    def(&p, "FUNC", tex ? k->tex_func : 0);
    def(&p, "TALPHA", tex && k->tex_alpha);
    def(&p, "TDOUBLE", tex && k->tex_double);
    def(&p, "ATEST", k->alpha_test != 0);
    def(&p, "AFUNC", k->alpha_test ? k->alpha_func : 0);
    def(&p, "CTEST", k->color_test != 0);
    def(&p, "CFUNC", k->color_test ? k->color_func : 0);
    def(&p, "DUAL", pk->dual != 0);
    return get("vs_main", vp, v.m, vs) && get("ps_main", pp, p.m, ps);
}

/* ---- the keys of earlier runs ---- */
static int key_add(const D3dPipeKey *k)         /* s_lock held; 0 when it is there already */
{
    int i;
    for (i = 0; i < s_nkeys; i++)
        if (!memcmp(&s_keys[i], k, sizeof *k))
            return 0;
    if (s_nkeys == s_capkeys) {
        const int cap = s_capkeys ? s_capkeys * 2 : 256;
        D3dPipeKey *n = (D3dPipeKey *)realloc(s_keys, sizeof *n * (size_t)cap);
        if (!n)
            return 0;
        s_keys = n;
        s_capkeys = cap;
    }
    s_keys[s_nkeys++] = *k;
    return 1;
}

int d3d_known(int i, D3dPipeKey *k)
{
    int there;
    AcquireSRWLockShared(&s_lock);
    there = i < s_nknown;
    if (there)
        *k = s_keys[i];
    ReleaseSRWLockShared(&s_lock);
    return there;
}

void d3d_know(const D3dPipeKey *k)
{
    int added;
    AcquireSRWLockExclusive(&s_lock);
    added = key_add(k);
    ReleaseSRWLockExclusive(&s_lock);
    if (added)
        append("pipelines.d3d", k, sizeof *k, NULL, 0);
}

void d3d_shaders_open(void)
{
    uint8_t *b;
    size_t n, at;
    if (s_opened)
        return;
    s_opened = 1;
    s_source = d3d_hash(k_hlsl, sizeof k_hlsl, 0);
    b = load("shaders.d3d", "RRDS", sizeof(Rec), &n);
    for (at = 0; b && at + sizeof(Rec) <= n; ) {
        Rec r;
        memcpy(&r, b + at, sizeof r);
        if (r.n > n - at - sizeof r || d3d_hash(b + at + sizeof r, r.n, 0) != r.check)
            break;
        keep(r.id, b + at + sizeof r, r.n, NULL);
        at += sizeof r + r.n;
    }
    if (!b || at != n) {                                /* none, another source's, or cut short */
        start_file("shaders.d3d", "RRDS", sizeof(Rec));
        if (b && at)
            append("shaders.d3d", b, at, NULL, 0);
    }
    free(b);
    b = load("pipelines.d3d", "RRDP", sizeof(D3dPipeKey), &n);
    for (at = 0; b && at + sizeof(D3dPipeKey) <= n; at += sizeof(D3dPipeKey)) {
        D3dPipeKey k;
        memcpy(&k, b + at, sizeof k);
        key_add(&k);
    }
    if (!b || at != n) {
        start_file("pipelines.d3d", "RRDP", sizeof(D3dPipeKey));
        if (b && at)
            append("pipelines.d3d", b, at, NULL, 0);
    }
    free(b);
    s_nknown = s_nkeys;
}

void d3d_shaders_close(void)
{
    int i;
    for (i = 0; i < BUCKETS; i++)
        while (s_code[i]) {
            Code *c = s_code[i];
            s_code[i] = c->next;
            free(c->p);
            free(c);
        }
    free(s_keys);
    s_keys = NULL;
    s_nkeys = s_capkeys = s_nknown = 0;
    s_opened = 0;
}

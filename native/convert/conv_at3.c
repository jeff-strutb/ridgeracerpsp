/* conv_at3.c: ATRAC3plus through the ffmpeg program: "ffmpeg" on the path, or what $FFMPEG names. Build time only.
 * The builder has FFmpeg's decoder in it and this file is not part of it (builder/src/core/at3.c). */
#if !defined(_WIN32)
#define _GNU_SOURCE
#endif
#include "conv_media.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#if defined(_WIN32)
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

static void *need(RrConv *c, void *p)
{
    if (!p) rrc_fail(c, "out of memory");
    return p;
}

static void temp_name(char *out, size_t n, const char *ext)
{
    const char *dir = getenv("TMPDIR");
    static int count;

    if (!dir || !*dir) dir = getenv("TEMP");
#if defined(_WIN32)
    if (!dir || !*dir) dir = ".";
#else
    if (!dir || !*dir) dir = "/tmp";
#endif
    snprintf(out, n, "%s/rrconvert-%d-%d.%s", dir, (int)getpid(), count++, ext);
}

/* s as one word of a command line */
static void put_word(char *out, size_t n, const char *s)
{
    size_t at = strlen(out);
#if defined(_WIN32)
    snprintf(out + at, n - at, " \"%s\"", s);
#else
    if (at + 3 < n) { out[at++] = ' '; out[at++] = '\''; }
    for (; *s && at + 6 < n; s++) {
        if (*s == '\'') { memcpy(out + at, "'\\''", 4); at += 4; }
        else out[at++] = *s;
    }
    if (at + 1 < n) out[at++] = '\'';
    out[at] = 0;
#endif
}

/* ffmpeg -i in [after] out */
static int run_ffmpeg(const char *in, const char *after, const char *out)
{
    const char *program = getenv("FFMPEG");
    char cmd[4096] = "", line[4200];

    put_word(cmd, sizeof cmd, program && *program ? program : "ffmpeg");
    snprintf(cmd + strlen(cmd), sizeof cmd - strlen(cmd), " -nostdin -v error -y -i");
    put_word(cmd, sizeof cmd, in);
    snprintf(cmd + strlen(cmd), sizeof cmd - strlen(cmd), " %s", after);
    put_word(cmd, sizeof cmd, out);
#if defined(_WIN32)
    snprintf(line, sizeof line, "\"%s\"", cmd + 1);     /* cmd.exe takes the outer pair off */
#else
    snprintf(line, sizeof line, "%s", cmd + 1);
#endif
    return system(line) == 0;
}

static void write_file(RrConv *c, const char *path, const void *p, size_t n)
{
    FILE *f = fopen(path, "wb");

    if (!f || fwrite(p, 1, n, f) != n || fclose(f) != 0)
        rrc_fail(c, "%s cannot be written: is the disk full?", path);
}

static uint8_t *read_file(RrConv *c, const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    size_t cap = 1 << 20, n = 0, got;
    uint8_t *p = need(c, malloc(cap));

    if (!f) rrc_fail(c, "ffmpeg left no %s", path);
    while ((got = fread(p + n, 1, cap - n, f)) > 0) {
        n += got;
        if (n == cap) p = need(c, realloc(p, cap *= 2));
    }
    fclose(f);
    *size = n;
    return p;
}

static void no_ffmpeg(RrConv *c, const char *what)
{
    rrc_fail(c, "ffmpeg could not convert %s. The build needs the ffmpeg program for the jingles and the "
                "movies' sound: put it on the path or its place into $FFMPEG, or build with --no-media", what);
}

int16_t *media_decode_at3(RrConv *c, const char *what, const char *ext, const void *file, size_t size,
                          uint32_t channels, uint32_t units)
{
    char in[1024], out[1024];
    size_t n, count = (size_t)units * 2048 * channels;
    uint8_t *raw;
    int16_t *pcm;

    temp_name(in, sizeof in, ext);
    temp_name(out, sizeof out, "f32");
    write_file(c, in, file, size);
    /* the decoder's own float samples; they become 16-bit here, so there is no dither anywhere.
       asetpts only counts the samples anew, for the raw file's writer to be content */
    if (!run_ffmpeg(in, "-map 0:a:0 -af asetpts=N -c:a pcm_f32le -f f32le", out)) {
        remove(in);
        remove(out);
        no_ffmpeg(c, what);
    }
    raw = read_file(c, out, &n);
    remove(in);
    remove(out);
    if (n != count * sizeof(float))
        rrc_fail(c, "%s decodes to %zu samples, not the %zu it holds", what, n / sizeof(float) / channels,
                 count / channels);
    pcm = need(c, malloc(count * sizeof *pcm + 1));
    for (size_t i = 0; i < count; i++) {
        long v = lrintf(rrc_f32(raw + i * 4) * 32768.0f);
        pcm[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
    free(raw);
    return pcm;
}

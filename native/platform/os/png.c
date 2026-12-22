/* png.c: writes a picture as a PNG file, its rows stored without compression. */
#include <stdlib.h>

#include "host/host.h"
#include "os/os_int.h"

static uint8_t *put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
    return p + 4;
}

/* a chunk whose n bytes of data are at p + 8 already */
static uint8_t *chunk(uint8_t *p, const char *type, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, i;
    int k;
    put32(p, n);
    memcpy(p + 4, type, 4);
    for (i = 0; i < n + 4; i++) {
        c ^= p[4 + i];
        for (k = 0; k < 8; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return put32(p + 8 + n, ~c);
}

int os_png_write(const char *path, const uint32_t *rgba, int w, int h)
{
    size_t row = (size_t)w * 3 + 1, raw = row * (size_t)h, blocks = (raw + 65534) / 65535;
    size_t cap = raw + blocks * 5 + 128, at = 0;
    uint8_t *file = malloc(cap), *lines = malloc(raw), *p, *q;
    uint32_t a = 1, b = 0;
    int x, y, ok;
    if (!file || !lines) {
        free(file);
        free(lines);
        return 0;
    }
    for (y = 0; y < h; y++) {
        q = lines + row * (size_t)y;
        *q++ = 0;
        for (x = 0; x < w; x++) {
            uint32_t c = rgba[(size_t)y * (size_t)w + (size_t)x];
            *q++ = (uint8_t)c;
            *q++ = (uint8_t)(c >> 8);
            *q++ = (uint8_t)(c >> 16);
        }
    }
    p = file;
    memcpy(p, "\x89PNG\r\n\x1a\n", 8);
    p += 8;
    put32(p + 8, (uint32_t)w);
    put32(p + 12, (uint32_t)h);
    memcpy(p + 16, "\x08\x02\x00\x00\x00", 5);
    p = chunk(p, "IHDR", 13);
    q = p + 8;
    *q++ = 0x78;
    *q++ = 0x01;
    while (at < raw) {
        size_t n = raw - at > 65535 ? 65535 : raw - at, i;
        *q++ = at + n == raw;
        *q++ = (uint8_t)n;
        *q++ = (uint8_t)(n >> 8);
        *q++ = (uint8_t)~n;
        *q++ = (uint8_t)(~n >> 8);
        memcpy(q, lines + at, n);
        for (i = 0; i < n; i++) {
            a = (a + lines[at + i]) % 65521;
            b = (b + a) % 65521;
        }
        q += n;
        at += n;
    }
    q = put32(q, b << 16 | a);
    p = chunk(p, "IDAT", (uint32_t)(q - p - 8));
    p = chunk(p, "IEND", 0);
    ok = host_write_file(path, file, (size_t)(p - file)) == 1;
    free(file);
    free(lines);
    return ok;
}

/* newlib libc/stdio/fwrite.c: fwrite. */
#include <stdio.h>
#include <string.h>

struct __siov {
    void *iov_base;
    size_t iov_len;
};
struct __suio {
    struct __siov *uio_iov;
    int uio_iovcnt;
    int uio_resid;
};

extern int __sfvwrite(FILE *, struct __suio *);

/* @implements 0x16a580 us fwrite
   WHAT IT DOES: Writes count items of size bytes to a stream.
   HOW: one __sfvwrite of the whole block; on a short write the number of whole items that went out is size-divided from the bytes written.
   WAITS: no
   entry: buf, size, count, fp; exit: items written */
size_t fwrite(const void *buf, size_t size, size_t count, FILE *fp)
{
    size_t n;
    struct __suio uio;
    struct __siov iov;

    iov.iov_base = (void *)buf;
    uio.uio_resid = iov.iov_len = n = count * size;
    uio.uio_iov = &iov;
    uio.uio_iovcnt = 1;

    /*
     * The usual case is success (__sfvwrite returns 0);
     * skip the divide if this happens, since divides are
     * generally slow and since this occurs whenever size==0.
     */
    if (__sfvwrite(fp, &uio) == 0)
        return count;
    return ((n - uio.uio_resid) / size);
}

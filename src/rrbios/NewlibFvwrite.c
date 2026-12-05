/* The newlib __sfvwrite (retail 0x12d8d4): writes a gather list to a stream, through the stream's
   own buffering mode (unbuffered, fully buffered, line buffered, or a string stream that may
   grow). */

struct __siov {
    const void *iov_base;
    unsigned int iov_len;
};

struct __suio {
    struct __siov *uio_iov;
    int uio_iovcnt;
    int uio_resid;
};

struct __sbuf {
    unsigned char *_base;
    int _size;
};

struct __sFILE {
    unsigned char *_p;
    int _r;
    int _w;
    short _flags;
    short _file;
    struct __sbuf _bf;
    int _lbfsize;
    void *_cookie;
    int (*_read)();
    int (*_write)(void *cookie, const char *buf, int n);
};

struct _reent;
extern struct _reent *_impure_ptr;

void *memmove(void *d, const void *s, unsigned int n);
void *memchr(const void *s, int c, unsigned int n);
int fflush(struct __sFILE *fp);
int __swsetup(struct __sFILE *fp);
void *_realloc_r(struct _reent *r, void *p, unsigned int n);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define COPY(n) (void)memmove((void *)fp->_p, (void *)p, (unsigned int)(n))
#define GETIOV(extra_work)           \
    while (len == 0) {               \
        extra_work;                  \
        p = iov->iov_base;           \
        len = iov->iov_len;          \
        iov++;                       \
    }

/* @draft 0x12d8d4 us __sfvwrite
   NOTE: 6 of 251 words differ: retail hoists `lui s7,%hi(_impure_ptr)` out of the fully buffered loop (in the
   delay slot of the line buffered test) and reloads the realloc arguments around it; ours keeps the lui at
   its use. The rest (all three buffering modes) is exact.
   WHAT IT DOES: Writes every piece of a gather list to a stream.
   HOW: newlib fvwrite: returns 0 at once for an empty list and -1 if the stream cannot be written
   (__swsetup). Unbuffered (flag 2): up to 1024 bytes per write call. Fully buffered: string
   streams (0x200) are copied into their buffer (grown by _realloc_r when it is a malloc buffer,
   0x80); other streams copy what fits and flush, or write whole buffers directly. Line buffered
   (flag 1): the same, but flushes after each newline (memchr finds it). Any failure sets the
   error flag (0x40) and returns -1.
   WAITS: no
   entry: fp = stream, uio = the gather list; exit: 0 or -1 */
int __sfvwrite(struct __sFILE *fp, struct __suio *uio)
{
    unsigned int len;
    const char *p;
    struct __siov *iov;
    int w, s;
    char *nl;
    int nlknown, nldist;

    if ((len = uio->uio_resid) == 0)
        return 0;
    if (((fp->_flags & 8) == 0 || fp->_bf._base == 0) && __swsetup(fp))
        return -1;

    iov = uio->uio_iov;
    len = 0;

    if (fp->_flags & 2) {
        do {
            GETIOV(;);
            w = fp->_write(fp->_cookie, p, MIN(len, 1024));
            if (w <= 0)
                goto err;
            p += w;
            len -= w;
        } while ((uio->uio_resid -= w) != 0);
    } else if (fp->_flags & 1) {
        nlknown = 0;
        do {
            GETIOV(nlknown = 0);
            if (!nlknown) {
                nl = memchr((void *)p, '\n', len);
                nldist = nl ? nl + 1 - p : len + 1;
                nlknown = 1;
            }
            s = MIN(len, nldist);
            w = fp->_w + fp->_bf._size;
            if (fp->_p > fp->_bf._base && s > w) {
                COPY(w);
                fp->_p += w;
                if (fflush(fp))
                    goto err;
            } else if (s >= (w = fp->_bf._size)) {
                w = fp->_write(fp->_cookie, p, w);
                if (w <= 0)
                    goto err;
            } else {
                w = s;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
            }
            if ((nldist -= w) == 0) {
                if (fflush(fp))
                    goto err;
                nlknown = 0;
            }
            p += w;
            len -= w;
        } while ((uio->uio_resid -= w) != 0);
        } else {
        do {
            GETIOV(;);
            w = fp->_w;
            if (fp->_flags & 0x200) {
                if (len > w && fp->_flags & 0x80) {
                    unsigned char *str;
                    int curpos = (fp->_p - fp->_bf._base);
                    unsigned int newsize = curpos + len;
                    str = (unsigned char *)_realloc_r(_impure_ptr, fp->_bf._base, newsize);
                    if (!str)
                        goto err;
                    fp->_bf._base = str;
                    fp->_p = str + curpos;
                    fp->_bf._size = newsize;
                    w = len;
                    fp->_w = len;
                }
                if (len < w)
                    w = len;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
                w = len;
            } else if (fp->_p > fp->_bf._base && len > w) {
                COPY(w);
                fp->_p += w;
                if (fflush(fp))
                    goto err;
            } else if (len >= (w = fp->_bf._size)) {
                w = fp->_write(fp->_cookie, p, w);
                if (w <= 0)
                    goto err;
            } else {
                w = len;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
            }
            p += w;
            len -= w;
        } while ((uio->uio_resid -= w) != 0);
    }
    return 0;

err:
    fp->_flags |= 0x40;
    return -1;
}

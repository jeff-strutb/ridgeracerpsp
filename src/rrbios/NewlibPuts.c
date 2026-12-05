/* The newlib puts (retail 0x126e9c): writes a string and a newline to a stream. */

struct __siov {
    const void *iov_base;
    unsigned int iov_len;
};

struct __suio {
    struct __siov *uio_iov;
    int uio_iovcnt;
    int uio_resid;
};

struct _reent {
    int _errno;
    void *_stdin;
    void *_stdout;
};

unsigned int strlen(const char *s);
int __sfvwrite(void *fp, struct __suio *uio);

/* @implements 0x126e9c us _puts_r
   WHAT IT DOES: puts: writes the string s and a newline to the reent's stdout.
   HOW: builds a two element gather list {s, strlen(s)} and {"\\n", 1} and hands it to __sfvwrite;
   returns '\\n' on success or EOF if that fails.
   WAITS: no
   entry: r = reent, s = string; exit: '\\n' or -1 */
int _puts_r(struct _reent *r, const char *s)
{
    unsigned int c = strlen(s);
    struct __suio uio;
    struct __siov iov[2];

    iov[0].iov_base = s;
    iov[0].iov_len = c;
    iov[1].iov_base = "\n";
    iov[1].iov_len = 1;
    uio.uio_resid = c + 1;
    uio.uio_iov = &iov[0];
    uio.uio_iovcnt = 2;
    return (__sfvwrite(r->_stdout, &uio) ? -1 : '\n');
}

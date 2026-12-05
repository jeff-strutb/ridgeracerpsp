/* newlib libc/stdio/fseek.c (1.12): _fseek_r, fseek. */
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <reent.h>

extern void __sinit(struct _reent *);
extern void __smakebuf(FILE *);
extern int __srefill(FILE *);
extern fpos_t __sseek(void *, fpos_t, int);
extern int _fstat_r(struct _reent *, int, struct stat *);
extern void _free_r(struct _reent *, void *);

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)
#define HASUB(fp) ((fp)->_ub._base != NULL)
#define FREEUB(ptr, fp) \
    { \
        if ((fp)->_ub._base != (fp)->_ubuf) \
            _free_r(_REENT, (void *)(fp)->_ub._base); \
        (fp)->_ub._base = NULL; \
    }
#define POS_ERR (-(fpos_t)1)

/* @implements 0x169fb0 us _fseek_r
   WHAT IT DOES: Moves a stream to a new position (fseek).
   HOW: turns SEEK_CUR into SEEK_SET, and when the target lies inside (or on a block boundary near) the buffered region of a plain read-only file it only adjusts the buffer; otherwise flushes and calls the stream's seek function.
   WAITS: no
   entry: ptr, fp, offset, whence; exit: 0, or EOF (errno ESPIPE or EINVAL set) */
int _fseek_r(struct _reent *ptr, register FILE *fp, long offset, int whence)
{
    register fpos_t target, curoff;
    size_t n;
    struct stat st;
    int havepos;
    fpos_t (*seekfn)(void *, fpos_t, int);

    CHECK_INIT(_REENT);

    if ((fp->_flags & (__SWR | __SAPP)) == (__SWR | __SAPP))
        fflush(fp);

    if ((seekfn = fp->_seek) == NULL) {
        ptr->_errno = ESPIPE;
        return EOF;
    }

    switch (whence) {
    case SEEK_CUR:
        fflush(fp);
        if (fp->_flags & __SOFF)
            curoff = fp->_offset;
        else {
            curoff = (*seekfn)(fp->_cookie, (fpos_t)0, SEEK_CUR);
            if (curoff == -1L)
                return EOF;
        }
        if (fp->_flags & __SRD) {
            curoff -= fp->_r;
            if (HASUB(fp))
                curoff -= fp->_ur;
        } else if (fp->_flags & __SWR && fp->_p != NULL)
            curoff += fp->_p - fp->_bf._base;

        offset += curoff;
        whence = SEEK_SET;
        havepos = 1;
        break;

    case SEEK_SET:
    case SEEK_END:
        havepos = 0;
        break;

    default:
        ptr->_errno = EINVAL;
        return EOF;
    }

    if (fp->_bf._base == NULL)
        __smakebuf(fp);
    if (fp->_flags & (__SWR | __SRW | __SNBF | __SNPT))
        goto dumb;
    if ((fp->_flags & __SOPT) == 0) {
        if (seekfn != __sseek || fp->_file < 0 || _fstat_r(ptr, fp->_file, &st) ||
            (st.st_mode & S_IFMT) != S_IFREG) {
            fp->_flags |= __SNPT;
            goto dumb;
        }
        fp->_blksize = 1024;
        fp->_flags |= __SOPT;
    }

    if (whence == SEEK_SET)
        target = offset;
    else {
        if (_fstat_r(ptr, fp->_file, &st))
            goto dumb;
        target = st.st_size + offset;
    }

    if (!havepos) {
        if (fp->_flags & __SOFF)
            curoff = fp->_offset;
        else {
            curoff = (*seekfn)(fp->_cookie, (fpos_t)0, SEEK_CUR);
            if (curoff == POS_ERR)
                goto dumb;
        }
        curoff -= fp->_r;
        if (HASUB(fp))
            curoff -= fp->_ur;
    }

    if (HASUB(fp)) {
        curoff += fp->_r;
        n = fp->_up - fp->_bf._base;
        curoff -= n;
        n += fp->_ur;
    } else {
        n = fp->_p - fp->_bf._base;
        curoff -= n;
        n += fp->_r;
    }

    if ((fp->_flags & __SMOD) == 0 && target >= curoff && target < curoff + n) {
        register int o = target - curoff;

        fp->_p = fp->_bf._base + o;
        fp->_r = n - o;
        if (HASUB(fp))
            FREEUB(ptr, fp);
        fp->_flags &= ~__SEOF;
        return 0;
    }

    curoff = target & ~(fp->_blksize - 1);
    if ((*seekfn)(fp->_cookie, curoff, SEEK_SET) == POS_ERR)
        goto dumb;
    fp->_p = fp->_bf._base;
    fp->_r = 0;
    if (HASUB(fp))
        FREEUB(ptr, fp);
    fp->_flags &= ~__SEOF;
    n = target - curoff;
    if (n) {
        if (__srefill(fp) || fp->_r < n)
            goto dumb;
        fp->_p += n;
        fp->_r -= n;
    }
    return 0;

dumb:
    if (fflush(fp) || (*seekfn)(fp->_cookie, offset, whence) == POS_ERR)
        return EOF;
    if (HASUB(fp))
        FREEUB(ptr, fp);
    fp->_p = fp->_bf._base;
    fp->_r = 0;
    fp->_flags &= ~__SEOF;
    return 0;
}

/* @implements 0x16a42c us fseek
   WHAT IT DOES: _fseek_r on the current reent block.
   HOW: _fseek_r (_REENT, fp, offset, whence).
   WAITS: no
   entry: fp, offset, whence; exit: 0 or EOF */
int fseek(register FILE *fp, long offset, int whence)
{
    return _fseek_r(_REENT, fp, offset, whence);
}

/* The PSP C library's file system glue (newlib syscall layer, retail 0x16988c to 0x169a30): the
   bridge from the C library's file descriptors to the PSP IO manager. Descriptors 0, 1 and 2
   stand for the kernel's stdin, stdout and stderr handles (StdioForUser); every other
   descriptor is already an IoFileMgr handle. A negative handle gives -9 (EBADF). */

extern int sceIoOpen(const char *, int, int);
int f_169730(int, int, int);
extern int sceIoClose(int);
extern int sceIoRead(int, void *, unsigned);
extern int sceIoWrite(int, const void *, unsigned);
extern long long sceIoLseek(int, long long, int);
extern int strcmp(const char *, const char *);
extern int sceKernelStdin(void);
extern int sceKernelStdout(void);
extern int sceKernelStderr(void);

extern void *_impure_ptr;
extern int sceKernelLibcClock(void);
extern int sceKernelLibcTime(void *);
extern int sceKernelLibcGettimeofday(void *, void *);
extern int sceKernelFreePartitionMemory(int);
extern char *_strdup_r(void *, const char *);
extern void *_realloc_r(void *, void *, unsigned);
extern int f_16b7e8(void *, void *, void *, void *);
extern int f_16babc(void *, void *, void *, void *);
extern int f_16bcc4(void *, void *, void *, void *);
extern int f_16c830(void *, void *, void *, void *);
extern int D_2913d0;

/* @implements 0x1694ac us _read
   WHAT IT DOES: read(fd, buf, n)
   HOW: maps fd 0/1/2 to the kernel's stdio handles, -9 for a negative handle, else sceIoRead
   WAITS: no
   entry/exit: see the C signature. */
int _read(int fd, void *buf, unsigned n) {
    int r, h;
    switch (fd) {
    case 0: h = sceKernelStdin(); break;
    case 1: h = sceKernelStdout(); break;
    case 2: h = sceKernelStderr(); break;
    default: h = fd;
    }
    r = -9;
    if (h >= 0) r = sceIoRead(h, buf, n);
    return r;
}

/* @implements 0x169550 us _write
   WHAT IT DOES: write(fd, buf, n)
   HOW: maps fd 0/1/2 to the kernel's stdio handles, -9 for a negative handle, else sceIoWrite
   WAITS: no
   entry/exit: see the C signature. */
int _write(int fd, const void *buf, unsigned n) {
    int r, h;
    switch (fd) {
    case 0: h = sceKernelStdin(); break;
    case 1: h = sceKernelStdout(); break;
    case 2: h = sceKernelStderr(); break;
    default: h = fd;
    }
    r = -9;
    if (h >= 0) r = sceIoWrite(h, buf, n);
    return r;
}

/* @implements 0x1695f4 us f_1695f4
   WHAT IT DOES: opens a file through the IO manager
   HOW: forwards its arguments to sceIoOpen
   WAITS: no
   entry/exit: see the C signature. */
int f_1695f4(path, flags, mode)
    const char *path;
    int flags, mode;
{
    return sceIoOpen(path, flags, mode);
}

/* @draft 0x169610 us _open
   WHAT IT DOES: open(path, flags, ...)
   HOW: translates the C library's open flags (access mode, append, create, truncate, exclusive, non-blocking) to the IO manager's and calls f_1695f4
   WAITS: no
   entry/exit: see the C signature. */
/* Remaining difference: the compiler copies the flag test block after the case 1 jump (4 extra words, 172 bytes against 156) */
int _open(const char *path, int flags, ...) {
    int pf = 0;
    switch (flags & 3) {
    case 0: pf = 1; break;
    case 1: pf = 2; break;
    case 2: pf = 3; break;
    }
    if (flags & 0x8) pf |= 0x100;
    if (flags & 0x200) pf |= 0x200;
    if (flags & 0x400) pf |= 0x400;
    if (flags & 0x800) pf |= 0x800;
    if (flags & 0x4000) pf |= 0x4;
    return f_1695f4(path, pf);
}

/* @implements 0x1696ac us _close
   WHAT IT DOES: close(fd)
   HOW: maps fd 0/1/2 to the kernel's stdio handles, -9 for a negative handle, else sceIoClose
   WAITS: no
   entry/exit: see the C signature. */
int _close(int fd) {
    int r, h;
    switch (fd) {
    case 0: h = sceKernelStdin(); break;
    case 1: h = sceKernelStdout(); break;
    case 2: h = sceKernelStderr(); break;
    default: h = fd;
    }
    r = -9;
    if (h >= 0) r = sceIoClose(h);
    return r;
}

/* @implements 0x169730 us f_169730
   WHAT IT DOES: lseek on an IO manager handle
   HOW: maps fd 0/1/2 to the kernel's stdio handles, then sceIoLseek with the offset sign-extended to 64 bits
   WAITS: no
   entry/exit: see the C signature. */
int f_169730(int fd, int off, int whence) {
    int h;
    switch (fd) {
    case 0: h = sceKernelStdin(); break;
    case 1: h = sceKernelStdout(); break;
    case 2: h = sceKernelStderr(); break;
    default: h = fd;
    }
    return sceIoLseek(h, off, whence);
}

/* @implements 0x1697c8 us _lseek
   WHAT IT DOES: lseek(fd, offset, whence)
   HOW: maps fd 0/1/2 to the stdio handles, -9 for a negative handle, maps whence 0/1/2 and calls f_169730
   WAITS: no
   entry/exit: see the C signature. */
int _lseek(int fd, int off, int whence) {
    int h, w;
    switch (fd) {
    case 0: h = sceKernelStdin(); break;
    case 1: h = sceKernelStdout(); break;
    case 2: h = sceKernelStderr(); break;
    default: h = fd;
    }
    if (h < 0) return -9;
    switch (whence) {
    case 0: w = 0; break;
    case 1: w = 1; break;
    case 2: w = 2; break;
    default: w = whence;
    }
    return f_169730(h, off, w);
}

/* @implements 0x16988c us _fstat
   WHAT IT DOES: fstat for the C library: every descriptor reports as a character device
   HOW: stores S_IFCHR (0x2000) into the st_mode field and returns 0
   WAITS: no
   entry/exit: see the C signature. */
int _fstat(int fd, int *st) {
    st[1] = 0x2000;
    return 0;
}

/* @implements 0x169920 us f_169920
   WHAT IT DOES: frees the memory block whose id is kept in the global D_2913d0
   HOW: sceKernelFreePartitionMemory(D_2913d0)
   WAITS: no
   entry/exit: see the C signature. */
void f_169920(void) {
    sceKernelFreePartitionMemory(D_2913d0);
}

/* @implements 0x169a30 us clock
   WHAT IT DOES: clock(): processor time
   HOW: calls sceKernelLibcClock
   WAITS: no
   entry/exit: see the C signature. */
int clock(void) {
    return sceKernelLibcClock();
}

/* @implements 0x169a4c us time
   WHAT IT DOES: time(t): the calendar time
   HOW: calls sceKernelLibcTime
   WAITS: no
   entry/exit: see the C signature. */
int time(void *t) {
    return sceKernelLibcTime(t);
}

/* @implements 0x169a68 us gettimeofday
   WHAT IT DOES: gettimeofday(tv, tz)
   HOW: calls sceKernelLibcGettimeofday
   WAITS: no
   entry/exit: see the C signature. */
int gettimeofday(void *tv, void *tz) {
    return sceKernelLibcGettimeofday(tv, tz);
}

/* @implements 0x16a860 us realloc
   WHAT IT DOES: realloc(p, n)
   HOW: calls _realloc_r with the current reent (_impure_ptr)
   WAITS: no
   entry/exit: see the C signature. */
void *realloc(void *p, unsigned n) {
    return _realloc_r(_impure_ptr, p, n);
}

/* @implements 0x16ae70 us f_16ae70
   WHAT IT DOES: compares two strings (a strcmp that returns its result unchanged)
   HOW: calls strcmp
   WAITS: no
   entry/exit: see the C signature. */
int f_16ae70(const char *a, const char *b) {
    return strcmp(a, b);
}

/* @implements 0x16ae8c us strdup
   WHAT IT DOES: strdup(s)
   HOW: calls _strdup_r with the current reent (_impure_ptr)
   WAITS: no
   entry/exit: see the C signature. */
char *strdup(const char *s) {
    return _strdup_r(_impure_ptr, s);
}

/* @implements 0x16b7b4 us f_16b7b4
   WHAT IT DOES: C library call that passes the current reent first: f_16b7e8(_impure_ptr, a, b, c)
   HOW: loads _impure_ptr and forwards its three arguments
   WAITS: no
   entry/exit: see the C signature. */
int f_16b7b4(void *a, void *b, void *c) {
    return f_16b7e8(_impure_ptr, a, b, c);
}

/* @implements 0x16bc5c us f_16bc5c
   WHAT IT DOES: the same shape calling f_16babc(_impure_ptr, a, b, c)
   HOW: loads _impure_ptr and forwards its three arguments
   WAITS: no
   entry/exit: see the C signature. */
int f_16bc5c(void *a, void *b, void *c) {
    return f_16babc(_impure_ptr, a, b, c);
}

/* @implements 0x16bc90 us f_16bc90
   WHAT IT DOES: the same shape calling f_16bcc4(_impure_ptr, a, b, c)
   HOW: loads _impure_ptr and forwards its three arguments
   WAITS: no
   entry/exit: see the C signature. */
int f_16bc90(void *a, void *b, void *c) {
    return f_16bcc4(_impure_ptr, a, b, c);
}

/* @implements 0x16c7e0 us f_16c7e0
   WHAT IT DOES: the same shape calling f_16c830(_impure_ptr, a, b, c)
   HOW: loads _impure_ptr and forwards its three arguments
   WAITS: no
   entry/exit: see the C signature. */
int f_16c7e0(void *a, void *b, void *c) {
    return f_16c830(_impure_ptr, a, b, c);
}

/* @implements 0x16c814 us f_16c814
   WHAT IT DOES: forwards its arguments unchanged to f_16c830
   HOW: calls f_16c830
   WAITS: no
   entry/exit: see the C signature. */
int f_16c814(void *a, void *b, void *c, void *d) {
    return f_16c830(a, b, c, d);
}

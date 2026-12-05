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
extern int sceKernelAllocPartitionMemory(int, const char *, int, unsigned, void *);
extern char *sceKernelGetBlockHeadAddr(int);
extern void sceKernelExitThread(int);
extern int sceKernelSelfStopUnloadModule(int, unsigned, void *);
extern void f_169920(void);
extern unsigned sce_newlib_heap_kb_size __attribute__((weak));
/* The start-up hook is an unresolved weak reference: the linker gave it the address 0, so retail's
   test is `lui/addiu` of the constant 0 with no relocation. The label `(0)` makes it an absolute
   symbol, which the assembler folds the same way. */
extern void _exit_weak_hook(void) __asm__("(0)") __attribute__((weak));
static char *heap_cur;
static char *heap_bottom;
static char *heap_top;
static int heap_id;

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
   HOW: sceKernelFreePartitionMemory(heap_id)
   WAITS: no
   entry/exit: see the C signature. */
void f_169920(void) {
    sceKernelFreePartitionMemory(heap_id);
}

/* @implements 0x16989c us _isatty
   WHAT IT DOES: isatty(fd): every descriptor is a terminal
   HOW: returns 1
   WAITS: no
   entry/exit: see the C signature. */
int _isatty(int fd) {
    return 1;
}

/* @implements 0x1698a4 us _exit
   WHAT IT DOES: ends the program with a status
   HOW: with the weak start-up hook present, frees the heap block on status 0 and exits the thread; without it frees the heap block and stops and unloads the module
   WAITS: no
   entry/exit: a0 = status; does not return. */
void _exit(int status) {
    if (&_exit_weak_hook) {
        if (status == 0) f_169920();
        sceKernelExitThread(status);
    } else {
        f_169920();
        sceKernelSelfStopUnloadModule(1, 0, 0);
    }
}

/* @implements 0x169910 us f_169910
   WHAT IT DOES: a system call the PSP port does not support
   HOW: returns -1
   WAITS: no
   entry/exit: see the C signature. */
int f_169910(void) {
    return -1;
}

/* @implements 0x169918 us f_169918
   WHAT IT DOES: a system call the PSP port does not support
   HOW: returns -1
   WAITS: no
   entry/exit: see the C signature. */
int f_169918(void) {
    return -1;
}

/* @implements 0x169940 us _sbrk
   WHAT IT DOES: sbrk(incr): grows the program break inside one heap block
   HOW: the first call allocates the block from the user partition (sce_newlib_heap_kb_size KB, or 64 KB when the game does not define it); a request that leaves the block gives -1
   WAITS: no
   entry/exit: a0 = increment; v0 = the old break or -1. */
void *_sbrk(unsigned incr) {
    char *old, *top;
    if (!heap_bottom) {
        unsigned size = 0x10000;
        int id;
        if (&sce_newlib_heap_kb_size) size = sce_newlib_heap_kb_size << 10;
        id = sceKernelAllocPartitionMemory(2, "block", 0, size, 0);
        heap_id = id;
        if (id > 0) {
            char *h = sceKernelGetBlockHeadAddr(id);
            heap_top = h + size;
            heap_cur = h;
            heap_bottom = h;
        }
    }
    if (heap_bottom) {
        old = heap_cur;
        top = old + incr;
        if (top >= heap_bottom && top <= heap_top) {
            heap_cur = top;
            return old;
        }
    }
    return (void *)-1;
}

/* @implements 0x169a20 us f_169a20
   WHAT IT DOES: a system call the PSP port does not support
   HOW: returns -1
   WAITS: no
   entry/exit: see the C signature. */
int f_169a20(void) {
    return -1;
}

/* @implements 0x169a28 us f_169a28
   WHAT IT DOES: a system call the PSP port does not support
   HOW: returns -1
   WAITS: no
   entry/exit: see the C signature. */
int f_169a28(void) {
    return -1;
}

/* @implements 0x16bfc8 us f_16bfc8
   WHAT IT DOES: nothing (an empty hook)
   HOW: returns
   WAITS: no
   entry/exit: see the C signature. */
void f_16bfc8(void) {
}

/* @implements 0x16bfd0 us f_16bfd0
   WHAT IT DOES: nothing (an empty hook)
   HOW: returns
   WAITS: no
   entry/exit: see the C signature. */
void f_16bfd0(void) {
}

/* @implements 0x16d918 us f_16d918
   WHAT IT DOES: nothing (an empty hook)
   HOW: returns
   WAITS: no
   entry/exit: see the C signature. */
void f_16d918(void) {
}

/* @implements 0x16d920 us f_16d920
   WHAT IT DOES: nothing (an empty hook)
   HOW: returns
   WAITS: no
   entry/exit: see the C signature. */
void f_16d920(void) {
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

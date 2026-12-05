/* newlib libc/stdlib/mlock.c as the PSP port has it: the malloc lock is interrupt suspension, nestable. */
struct _reent;

extern int sceKernelCpuSuspendIntr(void);
extern void sceKernelCpuResumeIntr(int);

static int lock_count;
static int intr_state;

/* @implements 0x126cb8 us __malloc_lock
   WHAT IT DOES: Takes the allocator lock (nestable).
   HOW: suspends interrupts; the first level remembers the previous state, deeper levels only count.
   WAITS: no
   entry: reent; exit: none */
void __malloc_lock(struct _reent *ptr)
{
    int state = sceKernelCpuSuspendIntr();
    if (lock_count == 0)
        intr_state = state;
    lock_count++;
}

/* @implements 0x126cf4 us __malloc_unlock
   WHAT IT DOES: Drops one level of the allocator lock.
   HOW: the last level resumes interrupts with the state saved by the first lock.
   WAITS: no
   entry: reent; exit: none */
void __malloc_unlock(struct _reent *ptr)
{
    if (--lock_count == 0)
        sceKernelCpuResumeIntr(intr_state);
}

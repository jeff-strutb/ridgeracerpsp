/* Disc file access (retail 0x0277c4 to 0x027c84): mapping the disc device, opening data files
   by their path under the game's data folder, synchronous and asynchronous reads, seeking and
   the callback asynchronous reads report to. */

#include <string.h>
#include <stdio.h>
#include "psp/kernel.h"

extern "C" {
int iprintf(const char *fmt, ...);
int ErrorPrint(const char *fmt, ...);
int sceIoUnassign(const char *dev);
int sceIoRead(SceUID fd, void *buf, int size);
long long sceIoLseek(SceUID fd, long long offset, int whence);
SceUID sceIoOpenAsync(const char *file, int flags, int mode);
int sceIoCloseAsync(SceUID fd);
int sceIoReadAsync(SceUID fd, void *buf, int size);
int sceIoSetAsyncCallback(SceUID fd, SceUID cb, void *arg);
int sceIoWaitAsync(SceUID fd, long long *res);
int sceIoPollAsync(SceUID fd, long long *res);
}

extern SceUID g_readCallback;
extern void *g_readCallbackArg;

/* @implements 0x0277c4 us _Z9MountDiscv
   WHAT IT DOES: Maps the disc device (disc0:) onto the UMD drive's ISO file system, printing an
   error if the system refuses. Returns the system's result.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: void; exit: returns int */
int MountDisc(void)
{
    int r = sceIoAssign("disc0:", "umd0:", "isofs0:", 1, 0, 0);
    if (r < 0)
        iprintf("ERROR : sceIoAssign(%x)\n", r);
    return r;
}

/* @implements 0x027830 us _Z17RemoveDiscMappingv
   WHAT IT DOES: Removes the disc device mapping when the game shuts down.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: void; exit: none */
void RemoveDiscMapping(void)
{
    sceIoUnassign("disc0:");
}

/* @implements 0x027850 us _Z12OpenDataFilePKcii
   WHAT IT DOES: Opens a data file for reading by its path under the game's data folder on the
   disc (a leading slash is dropped and backslashes become slashes). Opening for writing is
   refused with an error and returns -1; a failed open prints the system's error code and
   returns it.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: const char *name, int write, int mode; exit: returns int */
int OpenDataFile(const char *name, int write, int mode)
{
    char path[256];
    SceUID fd;
    char *p;

    name += (name[0] == '/' || name[0] == '\\');
    memset(path, 0, strlen(path));
    sprintf(path, "disc0:/PSP_GAME/USRDIR/Data/%s", name);
    for (p = path; *p; p++)
        if (*p == '\\')
            *p = '/';
    if (write) {
        ErrorPrint("ERROR : Cannot open write file");
        return -1;
    }
    fd = sceIoOpen(path, 1, 0644);
    if (fd >= 0)
        return fd;
    iprintf("ERROR : sceIoOpen(%x)\n", fd);
    return fd;
}

/* @implements 0x02793c us _Z13CloseDataFilei
   WHAT IT DOES: Closes a data file.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd; exit: none */
void CloseDataFile(SceUID fd)
{
    sceIoClose(fd);
}

/* @implements 0x027958 us _Z12ReadDataFileiPvi
   WHAT IT DOES: Reads bytes from a data file into a buffer and waits for them.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd, void *buf, int size; exit: returns int */
int ReadDataFile(SceUID fd, void *buf, int size)
{
    return sceIoRead(fd, buf, size);
}

/* @implements 0x027974 us _Z12SeekDataFileiii
   WHAT IT DOES: Moves a data file's read position (from the start, the current position or the
   end).
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd, int offset, int whence; exit: returns int */
int SeekDataFile(SceUID fd, int offset, int whence)
{
    return sceIoLseek(fd, offset, whence);
}

/* @implements 0x02799c us _Z15GetDataFileSizei
   WHAT IT DOES: Returns a data file's size in bytes by seeking to its end, then puts the read
   position back where it was.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd; exit: returns int */
int GetDataFileSize(SceUID fd)
{
    int cur = sceIoLseek(fd, 0, 1);
    int size = sceIoLseek(fd, 0, 2);
    sceIoLseek(fd, cur, 0);
    return size;
}

/* @implements 0x027a28 us _Z17OpenDataFileAsyncPKcii
   WHAT IT DOES: The asynchronous form of the data file open: starts opening a file under the
   game's data folder and returns at once. Writing is refused; a failed request prints the
   system's error code and returns it.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: const char *name, int write, int mode; exit: returns int */
int OpenDataFileAsync(const char *name, int write, int mode)
{
    char path[256];
    SceUID fd;
    char *p;

    name += (name[0] == '/' || name[0] == '\\');
    memset(path, 0, strlen(path));
    sprintf(path, "disc0:/PSP_GAME/USRDIR/Data/%s", name);
    for (p = path; *p; p++)
        if (*p == '\\')
            *p = '/';
    if (write) {
        ErrorPrint("ERROR : Cannot open file for writing");
        return -1;
    }
    fd = sceIoOpenAsync(path, 1, 0644);
    if (fd >= 0)
        return fd;
    iprintf("ERROR : sceIoOpenAsync(%x)\n", fd);
    return fd;
}

/* @implements 0x027b14 us _Z18CloseDataFileAsynci
   WHAT IT DOES: Starts closing a data file without waiting.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd; exit: none */
void CloseDataFileAsync(SceUID fd)
{
    sceIoCloseAsync(fd);
}

/* @implements 0x027b30 us _Z17ReadDataFileAsynciPvi
   WHAT IT DOES: Starts an asynchronous read of a data file, first attaching the game's read
   completion callback to the file.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd, void *buf, int size; exit: returns int */
int ReadDataFileAsync(SceUID fd, void *buf, int size)
{
    int r = sceIoSetAsyncCallback(fd, g_readCallback, g_readCallbackArg);
    if (r < 0)
        iprintf("ERROR : sceIoSetAsyncCallback(%x)\n", r);
    return sceIoReadAsync(fd, buf, size);
}

/* @implements 0x027bac us _Z17WaitDataFileAsynciiPx
   WHAT IT DOES: Collects the result of an asynchronous file operation: mode 0 waits for it to
   finish, mode 1 only checks whether it has. Any other mode is an error and returns -1.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd, int mode, long long *res; exit: returns int */
int WaitDataFileAsync(SceUID fd, int mode, long long *res)
{
    if (mode == 0)
        return sceIoWaitAsync(fd, res);
    if (mode == 1)
        return sceIoPollAsync(fd, res);
    ErrorPrint("ERROR : Invalid mode");
    return -1;
}

/* @implements 0x027c00 us _Z24WriteDataFileUnsupportediPKvi
   WHAT IT DOES: Writing files to the disc is not possible; this reports it and returns -1.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: SceUID fd, const void *buf, int size; exit: returns int */
int WriteDataFileUnsupported(SceUID fd, const void *buf, int size)
{
    ErrorPrint("Cannot write!!");
    return -1;
}

/* @implements 0x027c24 us _Z18CreateReadCallbackPKcPFiiiPvES1_
   WHAT IT DOES: Creates the callback that asynchronous reads report their completion to and
   remembers it with its argument. Returns the callback's id.
   HOW: calls the matching sce kernel I/O function and reports failures through ErrorPrint
   WAITS: no
   entry: const char *name, SceKernelCallbackFunction func, void *arg; exit: returns SceUID */
SceUID CreateReadCallback(const char *name, SceKernelCallbackFunction func, void *arg)
{
    g_readCallback = sceKernelCreateCallback(name, func, arg);
    if (g_readCallback < 0)
        iprintf("ERROR : sceKernelCreateCallback(%x)\n", g_readCallback);
    g_readCallbackArg = arg;
    return g_readCallback;
}

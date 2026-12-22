/* FileIo.h: files under the game's data folder.
 *
 * The movies and the streamed music are blobs of rrdata.bin (rr_pack.h); a name is looked up there
 * first, then beside the program. Handles are small numbers, negative on an error. */
#ifndef SYSTEM_FILEIO_H
#define SYSTEM_FILEIO_H

#include "rr/rr_types.h"

extern char g_dataDir[256];             /* set by SetDataDir */

int  MountDisc(void);                   /* opens the data; 0, or negative */
void RemoveDiscMapping(void);
int  OpenDataFile(const char *name, int write, int mode);       /* only for reading */
void CloseDataFile(int fd);
int  ReadDataFile(int fd, void *buf, int size);
int  SeekDataFile(int fd, int offset, int whence);              /* whence: 0 start, 1 here, 2 end */
int  GetDataFileSize(int fd);
/* The same, finished when WaitDataFileAsync asks: mode 0 waits, 1 only checks. *res is what the
   operation returned. */
int  OpenDataFileAsync(const char *name, int write, int mode);
void CloseDataFileAsync(int fd);
int  ReadDataFileAsync(int fd, void *buf, int size);
int  WaitDataFileAsync(int fd, int mode, int64_t *res);
int  WriteDataFileUnsupported(int fd, const void *buf, int size);       /* -1 */

#endif

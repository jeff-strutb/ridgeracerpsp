/* The movie file reader object file (retail 0x08d2b8 to 0x08d394): the movie player's access to
   its stream file through the disc file routines (open, close, read, write and seek). */

int OpenDataFile(const char *, int, int);
int ReadDataFile(int, void *, int);
int CloseDataFile(int);
int WriteDataFileUnsupported(int, const void *, int);
int SeekDataFile(int, int, int);


class CMovieFile {
public:
    int Open(const char *name);
    int Close();
    int MovieFileReturnOne();
    int Read(void *buf, int size);
    int Write(const void *buf, int size);
    long long Seek(long long offset, int whence);

    int fd;
};

/* @implements 0x08d2b8 us _ZN10CMovieFile4OpenEPKc
   WHAT IT DOES: Opens the named file for reading. Returns 1, or -1 when it cannot be opened. */
int CMovieFile::Open(const char *name)
{
    fd = OpenDataFile(name, 0, 0);
    return fd < 0 ? -1 : 1;
}

/* @implements 0x08d2f8 us _ZN10CMovieFile5CloseEv
   WHAT IT DOES: Closes the file when it is open. Returns the close's result, or -1. */
int CMovieFile::Close()
{
    int r = -1;
    if (fd >= 0)
        r = CloseDataFile(fd);
    return r;
}

/* @implements 0x08d32c us MovieFileReturnOne
   WHAT IT DOES: Nothing (returns 1). */
int CMovieFile::MovieFileReturnOne()
{
    return 1;
}

/* @implements 0x08d334 us _ZN10CMovieFile4ReadEPvi
   WHAT IT DOES: Reads size bytes from the file. */
int CMovieFile::Read(void *buf, int size)
{
    return ReadDataFile(fd, buf, size);
}

/* @implements 0x08d350 us _ZN10CMovieFile5WriteEPKvi
   WHAT IT DOES: Writes size bytes to the file. */
int CMovieFile::Write(const void *buf, int size)
{
    return WriteDataFileUnsupported(fd, buf, size);
}

/* @implements 0x08d36c us _ZN10CMovieFile4SeekExi
   WHAT IT DOES: Moves the file position. Returns the new position. */
long long CMovieFile::Seek(long long offset, int whence)
{
    return SeekDataFile(fd, offset, whence);
}

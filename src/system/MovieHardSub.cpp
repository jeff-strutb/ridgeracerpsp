/* The movie subtitle table's object file (retail 0x08a3c0 to 0x08a71c): the introduction movies
   carry hard subtitles, a timing table read from the MovieHardSub package. MoviePlayer.cpp makes
   the table with the player and draws it over the movie. */

extern "C" {
int strcmp(const char *, const char *);
int iprintf(const char *, ...);
}

/* A data package: one archive file from the disc, whose entries are looked up by name. */
class CPackage {
public:
    CPackage() { package = -1; }
    ~CPackage() { Release(); }
    void Allocate(const char *name, void *heap, int fromTop);
    void Release();
    void Load(unsigned char noWait);
    char *FindFile(const char *name);
    int package;
    int pad4[69];
};

/* A character of the subtitle text, kept as the byte it is. */
struct TextByte {
    char c;
};

/* The hard subtitle table. */
class CMovieHardSub {
public:
    CMovieHardSub();
    ~CMovieHardSub();
    int Load();
    void Clear(char *buf, int n);
    int Draw();

    int start[15];
    int end[15];
    int id[15];
    int count;
    int x;
    int y;
    int oneLineY;
    int shadowOffset;
    float scale;
    int shadowMode;
    int fadeFrames;
    float alpha;
    float alphaStep;
};

/* @implements 0x08a3c0 us _ZN13CMovieHardSubC2Ev
   WHAT IT DOES: Empties the table and sets the subtitle drawing defaults (position 240, 236,
   width 246, scale 0.8, fade over 10 frames). */
/* @implements 0x08a41c us _ZN13CMovieHardSubC1Ev
   WHAT IT DOES: The same constructor (complete object version). */
CMovieHardSub::CMovieHardSub()
{
    x = 240;
    y = 236;
    oneLineY = 246;
    shadowOffset = 1;
    scale = 0.8f;
    shadowMode = 1;
    fadeFrames = 10;
    alpha = 1.0f;
    count = 0;
    alphaStep = alpha / fadeFrames;
}

/* @implements 0x08a478 us _ZN13CMovieHardSubD2Ev
   WHAT IT DOES: The empty destructor. */
/* @implements 0x08a480 us _ZN13CMovieHardSubD1Ev
   WHAT IT DOES: The same (complete object version). */
CMovieHardSub::~CMovieHardSub()
{
}

/* @implements 0x08a488 us _ZN13CMovieHardSub4LoadEv
   WHAT IT DOES: Opens the MovieHardSub package and parses its Hardsub text: for each "STR"
   line it reads the start, end and id numbers into the next table entry; "END" stores the
   entry count. An unknown word prints an error and returns 1; otherwise returns 0.
   Remaining difference: retail reads the third number's digits with lbu and keeps the byte
   in a register (seb at the compare and at the add, as for the word copy loop); every
   spelling tried gives lb, which shifts the register choice of all three numbers.
   `while ((ch = *p) != '\n')` compiles identically (lb). Retail's `move a1,v1` is a QImode
   register copy, so its char lives in an unpromoted temporary, not a promoted local. */
int CMovieHardSub::Load()
{
    char line[128];
    CPackage pkg;
    char word[64];
    int n = 0;

    pkg.Allocate("MovieHardSub", 0, 0);
    pkg.Load(0);
    char *p = pkg.FindFile("Hardsub");
    if (*p) {
        do {
            int i;
            int a, b, c;
            Clear(word, 64);
            for (i = 0; *p != ' ' && *p != '\n'; i++) {
                word[i] = *p;
                p++;
            }
            p++;
            if (strcmp("END", word) == 0) {
                count = n;
                break;
            }
            if (strcmp("STR", word) != 0) {
                iprintf("ERROR : (work)%s\n", word);
                pkg.Release();
                return 1;
            }
            a = 0;
            while (*p != ' ') {
                a = a * 10 + *p - '0';
                p++;
            }
            p++;
            b = 0;
            while (*p != ' ') {
                b = b * 10 + *p - '0';
                p++;
            }
            p++;
            c = 0;
            TextByte next = *(TextByte *)p;
            TextByte digit = next;
            while (next.c != '\n') {
                p++;
                next = *(TextByte *)p;
                c = c * 10 + digit.c - '0';
                digit = next;
            }
            start[n] = a;
            end[n] = b;
            id[n] = c;
            p++;
            n++;
        } while (*p);
    }
    pkg.Release();
    return 0;
}

/* @implements 0x08a6f8 us _ZN13CMovieHardSub5ClearEPci
   WHAT IT DOES: Zeroes n bytes of buf. */
void CMovieHardSub::Clear(char *buf, int n)
{
    for (int i = 0; i < n; i++)
        buf[i] = 0;
}

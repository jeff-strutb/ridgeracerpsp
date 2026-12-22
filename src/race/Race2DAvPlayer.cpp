/* The movie player race overlay object file (retail 0x08a144 to 0x08a3c0). Fj::CRace2DAvPlayer
   is the race 2D overlay used while a movie plays: it creates the movie and its subtitle
   player, steps and draws them with the fade mask, and frees them. */

extern "C" {
void SwgHeapInit(int size);
void MovieConstruct(void *movie);
void MovieDestruct(void *movie);
void MovieInit(void *movie);
void MovieDrawBegin(void *movie);
void MovieDrawState(void *movie);
void MovieFreeBlock(void *movie);
}

namespace Fj {

class COwner;

/* The movie (its own object file): constructed by MovieConstruct, which may throw. */
struct CMovie {
    CMovie() { MovieConstruct(this); }
    ~CMovie() { MovieDestruct(this); }
    char p0[56];
};

/* The list of 2D pieces that shows the movie's subtitles (Race2DParts.cpp). */
struct C2DList {
    C2DList()
    {
        count = 0;
        owner = 0;
    }
    int Build(int kind, COwner *o);
    int FreePieces();
    int StepPieces();
    void DrawPieces();
    char p0[128];
    int count;
    int owner;
    char p136[20];
};

class CFadeMask {
public:
    virtual ~CFadeMask() {}
    int Step();
    void Draw();
};

class CRace2DBase {
public:
    virtual ~CRace2DBase() {}
    virtual int Begin(int a, int b);
    virtual int End() = 0;
    virtual int Step() = 0;
    virtual void Draw() = 0;

    int mode;
    int raceKind;
    int qualifyPosition;
    int tourNum;
    int tourSubNum;
    int startLevel;
    int panelType;
    int courseIndex;
    int courseMirrored;
    int recordsShown;
    int panelPart[128];
    int partIds[128];
    int textureIds[128];
    int panelFile;
    CMovie *movie;
    CFadeMask *fade;
    C2DList *sub;
};

class CRace2DAvPlayer : public CRace2DBase {
public:
    virtual ~CRace2DAvPlayer() {}
    virtual int Begin(int a, int b);
    virtual int End();
    virtual int Step();
    virtual void Draw();
    int unread1596;
};

}

using namespace Fj;

/* @implements 0x08a144 us _ZN2Fj15CRace2DAvPlayer5BeginEii
   WHAT IT DOES: Starts the overlay: clears the tables, creates and starts the movie (-1 when
   that fails) and the subtitle player (kind 4 for mode 2, else 5). Returns 1. */
int CRace2DAvPlayer::Begin(int a, int b)
{
    CRace2DBase::Begin(a, b);
    SwgHeapInit(0x200000);
    for (int i = 0; i < 128; i++) {
        panelPart[i] = 0;
        partIds[i] = 0;
        textureIds[i] = 0;
    }
    qualifyPosition = 4;
    courseMirrored = a;
    raceKind = 1;
    panelType = 0;
    courseIndex = 0;
    tourNum = 0;
    tourSubNum = 0;
    panelFile = 0;
    movie = new CMovie;
    if (!movie)
        return -1;
    MovieInit(movie);
    sub = new C2DList;
    if (sub) {
        if (mode == 2)
            sub->Build(4, (COwner *)this);
        else
            sub->Build(5, (COwner *)this);
    }
    return 1;
}

/* @implements 0x08a244 us _ZN2Fj15CRace2DAvPlayer3EndEv
   WHAT IT DOES: Ends the overlay: frees the subtitle player and the movie. Returns 1. */
int CRace2DAvPlayer::End()
{
    if (sub) {
        sub->FreePieces();
        if (sub)
            delete sub;
        sub = 0;
    }
    if (movie) {
        MovieFreeBlock(movie);
        delete movie;
        movie = 0;
    }
    panelFile = 0;
    return 1;
}

/* @implements 0x08a2ec us _ZN2Fj15CRace2DAvPlayer4StepEv
   WHAT IT DOES: Steps the subtitles and the fade. Returns 0. */
int CRace2DAvPlayer::Step()
{
    if (sub)
        sub->StepPieces();
    fade->Step();
    return 0;
}

/* @implements 0x08a334 us _ZN2Fj15CRace2DAvPlayer4DrawEv
   WHAT IT DOES: Draws the movie, the subtitles and the fade mask. */
void CRace2DAvPlayer::Draw()
{
    MovieDrawBegin(movie);
    if (sub)
        sub->DrawPieces();
    MovieDrawState(movie);
    fade->Draw();
}

/* @implements 0x08a388 us _ZN2Fj15CRace2DAvPlayerD1Ev
   WHAT IT DOES: The overlay destructor (resets the vtable to the base one). */

/* @implements 0x08a398 us _ZN2Fj15CRace2DAvPlayerD0Ev
   WHAT IT DOES: The overlay deleting destructor. */

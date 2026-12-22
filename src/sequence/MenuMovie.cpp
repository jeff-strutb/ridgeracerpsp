/* Menu movie object file (retail 0x06b7b4 to 0x076e90, TU 119): the front end's
   menu screens drive SWG movies (the _root timeline, Navi and course frames, the option icons,
   the wireless and mini-game screens) and format the time, size and percentage strings shown
   in them. Each part below was written separately in its own namespace; the functions keep C
   linkage under their retail addresses. */

struct CSequence;
void RunSequenceUntilIdle(CSequence *);

class CPackage;
class CSequence {
public:
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};

class CPackage {
public:
    void *FindFile(const char *name);
};

/* ---- menuA ---- */
/* TU 119 fragment A (menuA): retail 0x06b7b4 to 0x075bd0, the functions of at most 256 bytes.
   The menu and sequence UI objects: vtable-setting constructors and destructors that call a base
   sub-object at offset 4, small field setters, the wireless menu setup, and a few table helpers.
   Functions are in retail address order within this fragment. */

namespace menuA {

/* Typed access to a field at a byte offset of an object. */
template <typename T>
inline T &at(void *p, unsigned int off)
{
    return *(T *)((char *)p + off);
}

extern "C" {

extern char _ZTVN6Select9CBaseMenuE[];
extern bool g_resumedFromSleep;

void SwgMovieConstruct(void *);
void SwgMovieDestruct(void *);
void SwgMovieRestart(void *);
void SwgMovieSetPaused(void *);
void *SwgMovieGetTextDrawer(void *);
void SwgSetTextRef(void *, int, int);
void SwgCountTextLines(void *, int, int);
void SwgSetText(void *, int, int, int);
void SwgMovieGotoLabel(void *, const char *, const char *, int);
void SwgMoviePlay(void *, const char *, int);
void SwgMovieStep(void *);
void ReleaseTextureArea(int);
extern "C" void _ZN9CCarModel7ReleaseEv(int);
extern "C" void _ZN6Select26CWirelessRaceEntryListData4InitEv(void *);
extern "C" void _ZN6Select21CWirelessRaceListData4InitEv(void *);

/* @implements 0x06e864 us MainMenuEmptySlot10
   WHAT IT DOES: Empty function: returns at once. */
void MainMenuEmptySlot10(void)
{
}

/* @implements 0x073198 us MenuGlyphEmptyHook
   WHAT IT DOES: Empty function: returns at once. */
void MenuGlyphEmptyHook(void)
{
}

/* @implements 0x074428 us ResultMenuEmptySlot10
   WHAT IT DOES: Empty function: returns at once. */
void ResultMenuEmptySlot10(void)
{
}

/* @implements 0x075b6c us ResultMenuStepMovie
   WHAT IT DOES: Empty function: returns at once. */
void ResultMenuStepMovie(void)
{
}

/* @implements 0x06c530 us MarkResumedFromSleep
   WHAT IT DOES: Sets the global flag at 0x2413b8 to true. */
void MarkResumedFromSleep(void)
{
    g_resumedFromSleep = true;
}

/* @implements 0x06c91c us _ZN6Select9CBaseMenu12RestartMovieEv
   WHAT IT DOES: Forwards to the routine at 0x04ad30 on the sub-object at offset 4. */
void _ZN6Select9CBaseMenu12RestartMovieEv(void *self)
{
    SwgMovieRestart((char *)self + 4);
}

/* @implements 0x06c938 us MenuSetPaused
   WHAT IT DOES: Forwards to the routine at 0x04b2d4 on the sub-object at offset 4. */
void MenuSetPaused(void *self)
{
    SwgMovieSetPaused((char *)self + 4);
}

/* @implements 0x06e86c us TourSecondLineTextId
   WHAT IT DOES: Returns the message id of the second line of a tour's name: 15001000 plus the tour,
   two further on from tour 40. */
int TourSecondLineTextId(int a)
{
    if (a >= 40)
        a += 2;
    return a + 0xe4e5a8;
}

/* @implements 0x06e888 us TourFirstLineTextId
   WHAT IT DOES: Returns the message id of the first line of a tour's name: 15002000 plus the tour,
   one further on from tour 40. */
int TourFirstLineTextId(int a)
{
    int z = a < 40;
    int r = a + (z == 0);
    return r + 0xe4e990;
}

/* @implements 0x06e8a8 us TourScrollingLineTextId
   WHAT IT DOES: Returns the scrolling form (ids above 99999999) of the tour name's first line:
   115002000 plus the tour, one further on from tour 40. */
int TourScrollingLineTextId(int a)
{
    int z = a < 40;
    int r = a + (z == 0);
    return r + 0x6dace78;
}

/* @implements 0x06c540 us _ZN6Select9CBaseMenuC2Ev
   WHAT IT DOES: Base object constructor: sets the vtable at 0x1a6568 and constructs the
   sub-object at offset 4 with the routine at 0x04a5f4. */
extern "C" void _ZN6Select9CBaseMenuC2Ev(void *self)
{
    *(void **)self = (void *)(_ZTVN6Select9CBaseMenuE + 8);
    SwgMovieConstruct((char *)self + 4);
}

/* @implements 0x06c568 us _ZN6Select9CBaseMenuC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */
void _ZN6Select9CBaseMenuC1Ev(void *self)
{
    *(void **)self = (void *)(_ZTVN6Select9CBaseMenuE + 8);
    SwgMovieConstruct((char *)self + 4);
}

/* @implements 0x06c590 us _ZN6Select9CBaseMenuD2Ev
   WHAT IT DOES: Base object destructor: restores the vtable and destroys the sub-object at
   offset 4 with the routine at 0x04a618. */
extern "C" void _ZN6Select9CBaseMenuD2Ev(void *self)
{
    *(void **)self = (void *)(_ZTVN6Select9CBaseMenuE + 8);
    SwgMovieDestruct((char *)self + 4);
}

/* @implements 0x06c5b8 us _ZN6Select9CBaseMenuD1Ev
   WHAT IT DOES: Complete object destructor, the same as the base object one. */
void _ZN6Select9CBaseMenuD1Ev(void *self)
{
    *(void **)self = (void *)(_ZTVN6Select9CBaseMenuE + 8);
    SwgMovieDestruct((char *)self + 4);
}

/* @implements 0x06c5e0 us _ZN6Select9CBaseMenuD0Ev
   WHAT IT DOES: Deleting destructor: restores the vtable, destroys the sub-object at offset 4,
   then frees the object. */
void _ZN6Select9CBaseMenuD0Ev(void *self)
{
    *(void **)self = (void *)(_ZTVN6Select9CBaseMenuE + 8);
    SwgMovieDestruct((char *)self + 4);
    ::operator delete(self);
}

/* @implements 0x073fa8 us _ZN6Select9CMainMenu15ReleaseCarModelEv
   WHAT IT DOES: Calls the routine at 0x02326c with 2, then the routine at 0x01dee4 with the
   word at offset 512. */
void _ZN6Select9CMainMenu15ReleaseCarModelEv(void *self)
{
    ReleaseTextureArea(2);
    _ZN9CCarModel7ReleaseEv(at<int>(self, 512));
}

/* @implements 0x06ca64 us _ZN10CMenuLayer10SetTextRefEii
   WHAT IT DOES: Passes the sub-object at offset 4 through 0x04b280, then calls 0x046894 with
   the result and the two arguments. */
void _ZN10CMenuLayer10SetTextRefEii(void *self, int a1, int a2)
{
    SwgSetTextRef(SwgMovieGetTextDrawer((char *)self + 4), a1, a2);
}

/* @implements 0x06caa8 us _ZN10CMenuLayer7SetTextEiii
   WHAT IT DOES: Passes the sub-object at offset 4 through 0x04b280, then calls 0x0468e8 with
   the result and the three arguments. */
void _ZN10CMenuLayer7SetTextEiii(void *self, int a1, int a2, int a3)
{
    SwgSetText(SwgMovieGetTextDrawer((char *)self + 4), a1, a2, a3);
}

/* @implements 0x06cafc us _ZN10CMenuLayer14CountTextLinesEii
   WHAT IT DOES: Returns how many lines the message lays out to (the text drawer keeps the last
   answer); the movie player places its subtitles by it. */
void _ZN10CMenuLayer14CountTextLinesEii(void *self, int a1, int a2)
{
    SwgCountTextLines(SwgMovieGetTextDrawer((char *)self + 4), a1, a2);
}

/* @implements 0x075b74 us _ZN6Select11CResultMenu10TakeResultEi
   WHAT IT DOES: Answers what the player did (kind 3 only): takes and clears the pending choice and,
   when there was one and the movie exists, advances the movie a frame. Returns the choice, or 0.
   HOW: three `return` statements (0, s0 after the early exit, s0 at the end) give the result its
   own pseudo (a2) apart from the loaded word (s0); the pointer-typed test keeps the call in line. */
int _ZN6Select11CResultMenu10TakeResultEi(void *self, int kind)
{
    if (kind == 3) {
        int s0 = at<int>(self, 4352);
        char *sub = (char *)self + 4;
        if (s0) {
            void *v2 = at<void *>(self, 4);
            at<int>(self, 4352) = 0;
            if (!v2)
                return s0;
            SwgMovieStep(sub);
        }
        return s0;
    }
    return 0;
}

/* @implements 0x0740ec us ResetWirelessMenuState
   The stores are written with the last user of the constant 1 (the byte at 7532) and the last
   user of self (the word at 2360) last: sched1 hoists the last use of a register ahead of the
   others, so they come out first.
   WHAT IT DOES: Resets the wireless part of the main menu: the two console lists, the rank, group
   and colour chosen to host with, the replies about joining and the state word. Returns 0. */
int ResetWirelessMenuState(void *self)
{
    at<int>(self, 2392) = 0;
    _ZN6Select26CWirelessRaceEntryListData4InitEv((char *)self + 7296);
    _ZN6Select21CWirelessRaceListData4InitEv((char *)self + 7468);
    int one = 1;
    at<int>(self, 2364) = one;
    at<int>(self, 2368) = one;
    at<bool>(self, 2372) = false;
    at<bool>(self, 2380) = false;
    at<bool>(self, 2388) = false;
    at<int>(self, 2376) = 0;
    at<bool>(self, 2357) = false;
    at<bool>(self, 2356) = false;
    at<bool>(self, 7532) = true;
    at<int>(self, 2360) = 0;
    return 0;
}

} /* extern "C" */

} /* namespace menuA */

/* ---- menuB ---- */
/* Object fragment menuB: retail 0x075bd0..0x076f98 of TU 119 (plus TU 120's gap at 0x076e90..0x076f98).
   The Select menu layers (CBaseMenu and its derived CLoading and CStartMenu): their constructors and
   destructors, their virtual method slots and the small accessors and loops around them. */

namespace menuB {

#define FIELD(T, p, off) (*(T *)((char *)(p) + (off)))

extern "C" {

void ReleaseTextureFile(void *p);
void SwgMovieRelease(void *p);
void SwgHeapReset(void *p);
extern "C" void _ZN6Select9CBaseMenuC2Ev(void *p);
extern "C" void _ZN6Select9CBaseMenuD2Ev(void *p);
extern "C" void _ZN2An7CSwgSubC2Ev(void *p);
extern "C" void _ZN2An7CSwgSubD2Ev(void *p);
void _ZdlPv(void *p);
extern int g_menuRandomSeed;
extern char _ZTVN6Select9CMainMenu4CSubE[];
extern char _ZTVN6Select11CResultMenu4CSubE[];
extern char _ZTVN6Select10CPauseMenu4CSubE[];
extern char _ZTVN6Select8CLoading4CSubE[];
extern char _ZTVN6Select10CStartMenu4CSubE[];
void __static_initialization_and_destruction_0(int a, int b);

/* @implements 0x075c48 us _ZN6Select10CPauseMenu4CSub11AnswerQueryEi
   WHAT IT DOES: Virtual method slot that does nothing and returns 0. */
int _ZN6Select10CPauseMenu4CSub11AnswerQueryEi(void *self) { return 0; }

/* @implements 0x075c6c us PauseMenuEmptySlot10
   WHAT IT DOES: Virtual method slot that does nothing. */
void PauseMenuEmptySlot10(void *self) { }

/* @implements 0x076280 us PauseMenuStepMovie
   WHAT IT DOES: Virtual method slot that does nothing. */
void PauseMenuStepMovie(void *self) { }

/* @implements 0x076288 us _ZN6Select10CPauseMenu10TakeResultEi
   WHAT IT DOES: Virtual method slot that returns 0. */
int _ZN6Select10CPauseMenu10TakeResultEi(void *self) { return 0; }

/* @implements 0x076320 us _ZN6Select8CLoading4CSub11HandleEventEii
   WHAT IT DOES: Virtual method slot that does nothing. */
void _ZN6Select8CLoading4CSub11HandleEventEii(void *self) { }

/* @implements 0x076a44 us _ZN6Select9CBaseMenu11SetTexturesEPv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu11SetTexturesEPv(void *self) { }

/* @implements 0x076a4c us _ZN6Select9CBaseMenu11AddTexturesEPv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu11AddTexturesEPv(void *self) { }

/* @implements 0x076a54 us _ZN6Select9CBaseMenu14RemoveTexturesEPv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu14RemoveTexturesEPv(void *self) { }

/* @implements 0x076a5c us BaseMenuStepMovie
   WHAT IT DOES: Empty virtual method slot. */
void BaseMenuStepMovie(void *self) { }

/* @implements 0x076a64 us _ZN6Select9CBaseMenu10TakeResultEi
   WHAT IT DOES: Virtual method slot that returns 0. */
int _ZN6Select9CBaseMenu10TakeResultEi(void *self) { return 0; }

/* @implements 0x076a6c us _ZN6Select9CBaseMenu20ShowWirelessLanErrorEv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu20ShowWirelessLanErrorEv(void *self) { }

/* @implements 0x076a74 us _ZN6Select9CBaseMenu26ShowWirelessSwitchOffType2Ev
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu26ShowWirelessSwitchOffType2Ev(void *self) { }

/* @implements 0x076a7c us _ZN6Select9CBaseMenu18ShowWirelessCErrorEv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu18ShowWirelessCErrorEv(void *self) { }

/* @implements 0x076a84 us BaseMenuStepTakeover
   WHAT IT DOES: Virtual method slot that returns 0. */
int BaseMenuStepTakeover(void *self) { return 0; }

/* @implements 0x076a8c us _ZN6Select9CBaseMenu7StepPadEv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu7StepPadEv(void *self) { }

/* @implements 0x076a94 us BaseMenuReleaseCarModel
   WHAT IT DOES: Empty virtual method slot. */
void BaseMenuReleaseCarModel(void *self) { }

/* @implements 0x076a9c us BaseMenuLoadingFinished
   WHAT IT DOES: Empty virtual method slot. */
void BaseMenuLoadingFinished(void *self) { }

/* @implements 0x076aa4 us BaseMenuRallyXLoaded
   WHAT IT DOES: Empty virtual method slot. */
void BaseMenuRallyXLoaded(void *self) { }

/* @implements 0x076aac us BaseMenuGetStartMenuRecord
   WHAT IT DOES: Virtual method slot that returns 0. */
int BaseMenuGetStartMenuRecord(void *self) { return 0; }

/* @implements 0x076ab4 us BaseMenuGetMusicTextTable
   WHAT IT DOES: Virtual method slot that returns 0. */
int BaseMenuGetMusicTextTable(void *self) { return 0; }

/* @implements 0x076abc us BaseMenuSetCourse
   WHAT IT DOES: Empty virtual method slot. */
void BaseMenuSetCourse(void *self) { }

/* @implements 0x076ac4 us BaseMenuGetCourse
   WHAT IT DOES: Virtual method slot that returns 0. */
int BaseMenuGetCourse(void *self) { return 0; }

/* @implements 0x076b2c us _ZN6Select9CMainMenu18GetStartMenuRecordEv
   WHAT IT DOES: Returns the settings record LoadStartMenuRecord fills (+3656). */
void *_ZN6Select9CMainMenu18GetStartMenuRecordEv(char *self) { return self + 3656; }

/* @implements 0x076b34 us _ZN6Select9CMainMenu17GetMusicTextTableEv
   WHAT IT DOES: Returns the music text table (+6736). */
void *_ZN6Select9CMainMenu17GetMusicTextTableEv(char *self) { return self + 6736; }

/* @implements 0x076b9c us _ZN6Select11CResultMenu9SetCourseEi
   WHAT IT DOES: Sets the course the result menu shows and lets the player step through (+4356). */
void _ZN6Select11CResultMenu9SetCourseEi(char *self, int v) { FIELD(int, self, 4356) = v; }

/* @implements 0x076ba4 us _ZN6Select11CResultMenu9GetCourseEv
   WHAT IT DOES: Returns the course chosen on the result menu (+4356). */
int _ZN6Select11CResultMenu9GetCourseEv(char *self) { return FIELD(int, self, 4356); }

/* @implements 0x076c0c us PauseMenuGetFlagBlock
   WHAT IT DOES: Returns the address of the byte flag block at offset 472 of the object. */
void *PauseMenuGetFlagBlock(char *self) { return self + 472; }

/* @implements 0x076d50 us _ZN6Select8CLoading11SetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: Virtual method slot that returns 0. */
int _ZN6Select8CLoading11SetSettingsEPNS_9CMenuDataEi(void *self) { return 0; }

/* @implements 0x076d58 us _ZN6Select8CLoading11GetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: Virtual method slot that returns 0. */
int _ZN6Select8CLoading11GetSettingsEPNS_9CMenuDataEi(void *self) { return 0; }

/* @implements 0x076d44 us _ZN6Select8CLoading15LoadingFinishedEv
   WHAT IT DOES: Notes that loading is over (virtual slot 17): sets the restart request the screen's
   script reads and clears. */
void _ZN6Select8CLoading15LoadingFinishedEv(char *self) { FIELD(unsigned char, self, 472) = 1; }

/* @implements 0x075c50 us _ZN6Select10CPauseMenu4CSub11HandleEventEii
   WHAT IT DOES: For message code 116, stores the value into a word of the object reached through the pointer at offset 12. */
void _ZN6Select10CPauseMenu4CSub11HandleEventEii(char *self, int code, int val)
{
    if (code == 116) {
        char *p = FIELD(char *, self, 12);
        FIELD(int, p, 952) = val;
    }
}

/* @implements 0x07649c us _ZN6Select8CLoading5CloseEv
   WHAT IT DOES: Calls the sub-object's function at offset 4 of the object. */
void _ZN6Select8CLoading5CloseEv(char *self)
{
    SwgMovieRelease(self + 4);
}

/* @implements 0x0769e0 us _ZN6Select10CStartMenu5CloseEv
   WHAT IT DOES: Calls the sub-object's function at offset 4 of the object. */
void _ZN6Select10CStartMenu5CloseEv(char *self)
{
    SwgMovieRelease(self + 4);
}

/* @implements 0x076300 us _ZN6Select8CLoading4CSub11AnswerQueryEi
   WHAT IT DOES: When the flag argument is zero, reads the flag byte at offset 472 of the object reached through the pointer at offset 12, clears it, and returns the old value; otherwise returns 0. */
int _ZN6Select8CLoading4CSub11AnswerQueryEi(char *self, int flag)
{
    int v = 0;
    if (flag == 0) {
        char *p = FIELD(char *, self, 12);
        v = FIELD(unsigned char, p, 472);
        if (v) FIELD(unsigned char, p, 472) = 0;
    }
    return v;
}

/* @implements 0x076a24 us _GLOBAL__I_
   WHAT IT DOES: Calls the shared check at 0x0769fc with the arguments 1 and 0xffff. */
void _GLOBAL__I_(void *self)
{
    __static_initialization_and_destruction_0(1, 0xffff);
}

/* @implements 0x0769b8 us _ZN6Select10CStartMenu10TakeResultEi
   WHAT IT DOES: For code 3, takes the word at offset 456 of the object, clears it and returns the old value; otherwise returns 0. */
int _ZN6Select10CStartMenu10TakeResultEi(char *self, int code)
{
    int r = 0;
    if (code == 3) {
        int v = FIELD(int, self, 456);
        if (v)
            FIELD(int, self, 456) = 0;
        r = v;
    }
    return r;
}

/* @implements 0x0769fc us __static_initialization_and_destruction_0
   WHAT IT DOES: When the arguments are 1 and 0xffff, clears a word in the static area at 0x24139c. */
void __static_initialization_and_destruction_0(int a, int b)
{
    if ((b == 0xffff) & (a == 1)) g_menuRandomSeed = 0;
}

/* @implements 0x076acc us _ZN6Select9CMainMenu4CSubD1Ev
   WHAT IT DOES: Destructor of a menu sub-object (vtable 0x1a6530): stores its vtable and destroys the animation base part. */
void _ZN6Select9CMainMenu4CSubD1Ev(char *self)
{
    *(void **)self = (_ZTVN6Select9CMainMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
}

/* @implements 0x076af4 us _ZN6Select9CMainMenu4CSubD0Ev
   WHAT IT DOES: Deleting destructor of the sub-object at 0x076acc: destroys it and frees the storage. */
void _ZN6Select9CMainMenu4CSubD0Ev(char *self)
{
    *(void **)self = (_ZTVN6Select9CMainMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
    _ZdlPv(self);
}

/* @implements 0x076b3c us _ZN6Select11CResultMenu4CSubD1Ev
   WHAT IT DOES: Destructor of a menu sub-object (vtable 0x1a6490): stores its vtable and destroys the animation base part. */
void _ZN6Select11CResultMenu4CSubD1Ev(char *self)
{
    *(void **)self = (_ZTVN6Select11CResultMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
}

/* @implements 0x076b64 us _ZN6Select11CResultMenu4CSubD0Ev
   WHAT IT DOES: Deleting destructor of the sub-object at 0x076b3c: destroys it and frees the storage. */
void _ZN6Select11CResultMenu4CSubD0Ev(char *self)
{
    *(void **)self = (_ZTVN6Select11CResultMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
    _ZdlPv(self);
}

/* @implements 0x076bac us _ZN6Select10CPauseMenu4CSubD1Ev
   WHAT IT DOES: Destructor of a menu sub-object (vtable 0x1a63f0): stores its vtable and destroys the animation base part. */
void _ZN6Select10CPauseMenu4CSubD1Ev(char *self)
{
    *(void **)self = (_ZTVN6Select10CPauseMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
}

/* @implements 0x076bd4 us _ZN6Select10CPauseMenu4CSubD0Ev
   WHAT IT DOES: Deleting destructor of the sub-object at 0x076bac: destroys it and frees the storage. */
void _ZN6Select10CPauseMenu4CSubD0Ev(char *self)
{
    *(void **)self = (_ZTVN6Select10CPauseMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
    _ZdlPv(self);
}

/* @implements 0x076ce4 us _ZN6Select8CLoading4CSubD1Ev
   WHAT IT DOES: Destructor of a menu sub-object (vtable 0x1a6350): stores its vtable and destroys the animation base part. */
void _ZN6Select8CLoading4CSubD1Ev(char *self)
{
    *(void **)self = (_ZTVN6Select8CLoading4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
}

/* @implements 0x076d0c us _ZN6Select8CLoading4CSubD0Ev
   WHAT IT DOES: Deleting destructor of the sub-object at 0x076ce4: destroys it and frees the storage. */
void _ZN6Select8CLoading4CSubD0Ev(char *self)
{
    *(void **)self = (_ZTVN6Select8CLoading4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
    _ZdlPv(self);
}

/* @implements 0x076e30 us _ZN6Select10CStartMenu4CSubD1Ev
   WHAT IT DOES: Destructor of a menu sub-object (vtable 0x1a62b0): stores its vtable and destroys the animation base part. */
void _ZN6Select10CStartMenu4CSubD1Ev(char *self)
{
    *(void **)self = (_ZTVN6Select10CStartMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
}

/* @implements 0x076e58 us _ZN6Select10CStartMenu4CSubD0Ev
   WHAT IT DOES: Deleting destructor of the sub-object at 0x076e30: destroys it and frees the storage. */
void _ZN6Select10CStartMenu4CSubD0Ev(char *self)
{
    *(void **)self = (_ZTVN6Select10CStartMenu4CSubE + 8);
    _ZN2An7CSwgSubD2Ev(self);
    _ZdlPv(self);
}

}  /* extern "C" */

}  /* namespace menuB */

/* ---- menuC ---- */
namespace menuC {

template <typename T>
inline T &at(void *p, unsigned int off)
{
    return *(T *)((char *)p + off);
}

extern "C" {
extern unsigned int g_padPressed;
extern "C" void _ZN6Select9CBaseMenuC2Ev(void *);
extern "C" void _ZN6Select9CBaseMenuD2Ev(void *);
extern "C" void _ZN2An7CSwgSubC2Ev(void *);
extern "C" void _ZN2An7CSwgSubD2Ev(void *);
extern char _ZTVN6Select10CPauseMenuE[];
extern char _ZTVN6Select10CPauseMenu4CSubE[];
extern char _ZTVN6Select11CResultMenu4CSubE[];
extern char _ZTVN6Select11CResultMenuE[];
extern "C" void _ZN6Select15CRaceResultDataD1Ev(void *);
extern "C" void _ZN6Select15CRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataC1Ev(void *);
extern "C" void _ZN6Select23CWirelessRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataD1Ev(void *);
extern "C" void _ZN6Select23CWirelessRaceResultDataD1Ev(void *);
extern char _ZTVN6Select8CLoadingE[];
extern char _ZTVN6Select8CLoading4CSubE[];
extern char _ZTVN6Select10CStartMenuE[];
extern char _ZTVN6Select10CStartMenu4CSubE[];
void _ZdlPv(void *);
}

struct MBase {
    char b[456];
    MBase() { _ZN6Select9CBaseMenuC2Ev(this); }
    ~MBase() { _ZN6Select9CBaseMenuD2Ev(this); }
};
struct MSub {
    char b[8];
    MSub() { _ZN2An7CSwgSubC2Ev(this); *(void **)this = (_ZTVN6Select10CPauseMenu4CSubE + 8); }
    ~MSub() { *(void **)this = (_ZTVN6Select10CPauseMenu4CSubE + 8); _ZN2An7CSwgSubD2Ev(this); }
};
struct MDer : MBase {
    MDer() {
        *(void **)this = (_ZTVN6Select10CPauseMenuE + 8);
        _ZN2An7CSwgSubC2Ev((char *)this + 456);
        *(void **)((char *)this + 456) = (_ZTVN6Select10CPauseMenu4CSubE + 8);
    }
    ~MDer() {
        *(void **)this = (_ZTVN6Select10CPauseMenuE + 8);
        *(void **)((char *)this + 456) = (_ZTVN6Select10CPauseMenu4CSubE + 8);
        _ZN2An7CSwgSubD2Ev((char *)this + 456);
    }
};
#define MENU_CLASS(N, VT1, VT2, OFF) \
    struct N : MBase { \
        ~N() { \
            *(void **)this = VT1; \
            *(void **)((char *)this + OFF) = VT2; \
            _ZN2An7CSwgSubD2Ev((char *)this + OFF); \
        } \
    };
MENU_CLASS(MD1, (_ZTVN6Select10CPauseMenuE + 8), (_ZTVN6Select10CPauseMenu4CSubE + 8), 456)
MENU_CLASS(MD2, (_ZTVN6Select8CLoadingE + 8), (_ZTVN6Select8CLoading4CSubE + 8), 456)
MENU_CLASS(MD3, (_ZTVN6Select10CStartMenuE + 8), (_ZTVN6Select10CStartMenu4CSubE + 8), 460)
struct MB2 : MBase {
    char b[884 - 456];
    MB2() {
        *(void **)this = (_ZTVN6Select11CResultMenuE + 8);
        char *sub = (char *)this + 456;
        _ZN2An7CSwgSubC2Ev(sub);
        *(void **)((char *)this + 456) = (_ZTVN6Select11CResultMenu4CSubE + 8);
        sub[16] = 0;
    }
    ~MB2() {
        *(void **)((char *)this + 456) = (_ZTVN6Select11CResultMenu4CSubE + 8);
        _ZN2An7CSwgSubD2Ev((char *)this + 456);
    }
};
struct NBase {
    char b[456];
    NBase() { _ZN6Select9CBaseMenuC2Ev(this); *(void **)this = (_ZTVN6Select11CResultMenuE + 8); }
    ~NBase() { _ZN6Select9CBaseMenuD2Ev(this); }
};
struct NSub {
    char b[428];
    NSub() { _ZN2An7CSwgSubC2Ev(this); *(void **)this = (_ZTVN6Select11CResultMenu4CSubE + 8); b[16] = 0; }
    ~NSub() { *(void **)this = (_ZTVN6Select11CResultMenu4CSubE + 8); _ZN2An7CSwgSubD2Ev(this); }
};
struct MM3 { char c[128]; MM3() { _ZN6Select15CRaceResultDataC1Ev(this); } ~MM3() { _ZN6Select15CRaceResultDataD1Ev(this); } };
struct MM2 { char c[24]; MM2() { _ZN6Select15CResultMenuDataC1Ev(this); } ~MM2() { _ZN6Select15CResultMenuDataD1Ev(this); } };
struct MM1 { char c[8]; MM1() { _ZN6Select23CWirelessRaceResultDataC1Ev(this); } ~MM1() { _ZN6Select23CWirelessRaceResultDataD1Ev(this); } };
struct MN : MB2 {
    MM3 raceResultData;
    MM2 resultMenuData;
    MM1 wirelessResultData;
    ~MN() { *(void **)this = (_ZTVN6Select11CResultMenuE + 8); }
};
struct MN2 : NBase, NSub {
    MM3 raceResultData;
    MM2 resultMenuData;
    MM1 wirelessResultData;
};
struct B4 { signed char c0, c1, c2, c3; };
struct B8 { B4 a; B4 b; };
inline void *operator new(unsigned int, void *p) { return p; }

extern "C" {
void *_ZN10CMenuVoice3GetEv(void);
void _ZN10CMenuVoice9PlayEventEi(void *, int);
extern "C" int _ZNK6Select9CMenuData4TypeEv(void *);
void ReleaseTextureFile(int);
void SwgMovieRelease(void *);
int RelocateTextureFile(void *);
void *SwgMovieGetTextDrawer(void *);
void GuEnable(int);
void GuDisable(int);
void *SwgDrawText(void *, int, int, float, float, float, float, int, int, void *);
void *SwgDrawTextCentred(void *, int, int, float, float, float, float, int, int, void *);
void *SwgDrawTextScaled(void *, int, int, float, float, float, float, float, float, int, int, void *);
void *SwgDrawTextFading(void *, int, int, float, float, float, float, int, int, void *, float, float);
void *SwgDrawTextScrolling(void *, int, int, float, float, float, float, int, int, int, void *, int);
int RallyXFrame(void);
void RallyXStart(int);
void RallyXStop(void);
extern bool g_rallyXStarted;
void SwgHeapReset(void);
extern "C" int _ZN10Controller17CCustomController17PressedHorizontalEv(void *);
int WasStickInserted(void);
extern char g_pad[];

/* @implements 0x076760 us _ZN6Select10CStartMenu11SetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: copies the byte at src+12 into self+522 and the word at src+8 into self+476, returning 0. */
int _ZN6Select10CStartMenu11SetSettingsEPNS_9CMenuDataEi(void *self, void *src)
{
    at<bool>(self, 522) = at<bool>(src, 12);
    at<int>(self, 476) = at<int>(src, 8);
    return 0;
}

/* @implements 0x07655c us _ZN6Select10CStartMenu4CSub11HandleEventEii
   WHAT IT DOES: handles a menu event: code 99 with value 314 sets the flag at parent+521, code 111 sets the word at parent+456 to 1. */
void _ZN6Select10CStartMenu4CSub11HandleEventEii(void *self, int a, int b)
{
    if (a == 99) {
        if (b == 314) {
            void *o = at<void *>(self, 12);
            at<char>(o, 521) = 1;
        }
    } else if (a == 111) {
        void *o = at<void *>(self, 12);
        at<int>(o, 456) = 1;
    }
}

/* @implements 0x076004 us _ZN6Select10CPauseMenu7StepPadEv
   WHAT IT DOES: if bit 3 of g_padPressed is set, sets the words at self+20 and self+952 to 1 and calls _ZN10CMenuVoice9PlayEventEi on the _ZN10CMenuVoice3GetEv object with 0. */
void _ZN6Select10CPauseMenu7StepPadEv(void *self)
{
    if (g_padPressed & 8) {
        at<int>(self, 20) = 1;
        at<int>(self, 952) = 1;
        _ZN10CMenuVoice9PlayEventEi(_ZN10CMenuVoice3GetEv(), 0);
    }
}

/* @implements 0x07604c us _ZN6Select10CPauseMenu11SetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: if _ZNK6Select9CMenuData4TypeEv(p) returns 1, copies the word at p+12 into self+956 and returns 1, else returns 0. */
int _ZN6Select10CPauseMenu11SetSettingsEPNS_9CMenuDataEi(void *self, void *p)
{
    int r = 0;
    if (_ZNK6Select9CMenuData4TypeEv(p) == 1) {
        at<int>(self, 956) = at<int>(p, 12);
        r = 1;
    }
    return r;
}

/* @implements 0x075e10 us _ZN6Select10CPauseMenuC2Ev
   WHAT IT DOES: constructs the menu object in place (base constructor _ZN6Select9CBaseMenuC2Ev, then vtables and the sub-object at +456). */
void _ZN6Select10CPauseMenuC2Ev(void *self) { new (self) MDer; }

/* @implements 0x075e70 us _ZN6Select10CPauseMenuC1Ev
   WHAT IT DOES: constructs the menu object in place (twin of _ZN6Select10CPauseMenuC2Ev). */
void _ZN6Select10CPauseMenuC1Ev(void *self) { new (self) MDer; }

/* @implements 0x075ed0 us _ZN6Select10CPauseMenuD2Ev
   WHAT IT DOES: destroys the menu object: resets the vtables, destroys the sub-object at +456 (_ZN2An7CSwgSubD2Ev), then the base (_ZN6Select9CBaseMenuD2Ev). */
void _ZN6Select10CPauseMenuD2Ev(MDer *self) { self->~MDer(); }

/* @implements 0x075f34 us _ZN6Select10CPauseMenuD1Ev
   WHAT IT DOES: destroys the menu object (twin of _ZN6Select10CPauseMenuD2Ev). */
void _ZN6Select10CPauseMenuD1Ev(MDer *self) { self->~MDer(); }

/* @implements 0x076c14 us _ZN6Select8CLoadingD1Ev
   WHAT IT DOES: destroys the menu object, storing its vtables and destroying the sub-object at +456 and the base. */
void _ZN6Select8CLoadingD1Ev(MD2 *self) { self->~MD2(); }

/* @implements 0x076d60 us _ZN6Select10CStartMenuD1Ev
   WHAT IT DOES: destroys the menu object, storing its vtables and destroying the sub-object at +460 and the base. */
void _ZN6Select10CStartMenuD1Ev(MD3 *self) { self->~MD3(); }

/* @implements 0x075f98 us _ZN6Select10CPauseMenuD0Ev
   WHAT IT DOES: destroys the menu object and then frees its memory with operator delete. */
void _ZN6Select10CPauseMenuD0Ev(MD1 *self) { self->~MD1(); _ZdlPv(self); }

/* @implements 0x076c78 us _ZN6Select8CLoadingD0Ev
   WHAT IT DOES: destroys the menu object and then frees its memory with operator delete. */
void _ZN6Select8CLoadingD0Ev(MD2 *self) { self->~MD2(); _ZdlPv(self); }

/* @implements 0x076dc4 us _ZN6Select10CStartMenuD0Ev
   WHAT IT DOES: destroys the menu object and then frees its memory with operator delete. */
void _ZN6Select10CStartMenuD0Ev(MD3 *self) { self->~MD3(); _ZdlPv(self); }

/* @implements 0x0760a0 us _ZN6Select10CPauseMenu11GetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: if _ZNK6Select9CMenuData4TypeEv(p) returns 1, stores self+956 into p+12 and self+952 into p+8 and returns 1, else returns 0. */
int _ZN6Select10CPauseMenu11GetSettingsEPNS_9CMenuDataEi(void *self, void *p)
{
    int r = 0;
    if (_ZNK6Select9CMenuData4TypeEv(p) == 1) {
        at<int>(p, 12) = at<int>(self, 956);
        at<int>(p, 8) = at<int>(self, 952);
        r = 1;
    }
    return r;
}

/* @implements 0x076290 us _ZN6Select10CPauseMenu5CloseEv
   WHAT IT DOES: releases the ten handles at self+968 that are not -1 via ReleaseTextureFile, then calls SwgMovieRelease on the sub-object at self+4. */
void _ZN6Select10CPauseMenu5CloseEv(void *self)
{
    for (int i = 0; i < 10; i++) {
        int v = at<int>(self, 968 + i * 4);
        if (v != -1)
            ReleaseTextureFile(v);
    }
    SwgMovieRelease((char *)self + 4);
}

/* @implements 0x075bd0 us _ZN6Select11CResultMenu5CloseEv
   WHAT IT DOES: releases the 101 handles at self+476 that are not -1 via ReleaseTextureFile, then calls SwgMovieRelease on self+4 and SwgHeapReset. */
void _ZN6Select11CResultMenu5CloseEv(void *self)
{
    for (int i = 0; i < 101; i++) {
        int v = at<int>(self, 476 + i * 4);
        if (v != -1)
            ReleaseTextureFile(v);
    }
    SwgMovieRelease((char *)self + 4);
    SwgHeapReset();
}

/* @implements 0x074398 us _ZN6Select11CResultMenu4CSub11HandleEventEii
   WHAT IT DOES: handles a menu event: code 112 maps values 1..4 to 2,4,1,3 stored at parent+4352, code 115 stores the value at parent+1024. */
void _ZN6Select11CResultMenu4CSub11HandleEventEii(void *self, int a, int b)
{
    switch (a) {
    case 112:
        if (b == 1)
            at<int>(at<void *>(self, 12), 4352) = 2;
        else if (b == 2)
            at<int>(at<void *>(self, 12), 4352) = 4;
        else if (b == 3)
            at<int>(at<void *>(self, 12), 4352) = 1;
        else if (b == 4)
            at<int>(at<void *>(self, 12), 4352) = 3;
        break;
    case 113:
        break;
    case 115:
        at<int>(at<void *>(self, 12), 1024) = b;
        break;
    }
}

/* @implements 0x075620 us _ZN6Select11CResultMenu7StepPadEv
   WHAT IT DOES: when self+880 is 4 and the flag at self+1020 is set, steps the selection at self+4356 by the sign of _ZN10Controller17CCustomController17PressedHorizontalEv(g_pad), wrapping it to the range 1..24. */
void _ZN6Select11CResultMenu7StepPadEv(void *self)
{
    if (at<int>(self, 880) == 4 && at<bool>(self, 1020)) {
        int r = _ZN10Controller17CCustomController17PressedHorizontalEv(g_pad);
        if (r < 0)
            at<int>(self, 4356) = at<int>(self, 4356) - 1;
        else if (r > 0)
            at<int>(self, 4356) = at<int>(self, 4356) + 1;
        int v = at<int>(self, 4356);
        if (v >= 25) {
            at<int>(self, 4356) = 1;
            v = 1;
        }
        if (v <= 0)
            at<int>(self, 4356) = 24;
    }
}

/* @implements 0x0764b8 us _ZN6Select10CStartMenu4CSub11AnswerQueryEi
   WHAT IT DOES: answers a query code: 4 returns the byte at parent+522, 5 returns and clears the flag at parent+453, 75 returns the word at parent+476, 100 returns WasStickInserted(), 111 sets parent+456 to 1; else 0. */
int _ZN6Select10CStartMenu4CSub11AnswerQueryEi(void *self, int a)
{
    int r;
    switch (a) {
    case 4:
        r = at<bool>(at<void *>(self, 12), 522);
        break;
    case 5: {
        void *o = at<void *>(self, 12);
        if (at<bool>(o, 453)) {
            r = 1;
            at<bool>(o, 453) = 0;
        } else
            r = 0;
        break;
    }
    case 75:
        r = at<int>(at<void *>(self, 12), 476);
        break;
    case 100:
        r = WasStickInserted();
        break;
    case 111:
        at<int>(at<void *>(self, 12), 456) = 1;
    default:
        r = 0;
        break;
    }
    return r;
}

/* @implements 0x0753e4 us _ZN6Select11CResultMenuD2Ev
   WHAT IT DOES: destroys the composite menu object, resetting its vtable and destroying its member sub-objects and base. */
void _ZN6Select11CResultMenuD2Ev(MN *self) { self->~MN(); }

/* @implements 0x0754a0 us _ZN6Select11CResultMenuD1Ev
   WHAT IT DOES: destroys the composite menu object (twin of _ZN6Select11CResultMenuD2Ev). */
void _ZN6Select11CResultMenuD1Ev(MN *self) { self->~MN(); }

/* @implements 0x07363c us _ZN6Select9CMainMenu14RemoveTexturesEPv
   WHAT IT DOES: reads a packed table header at p+4 and, for each entry, sets the slot at self+2396+index*4 to -1. */
void _ZN6Select9CMainMenu14RemoveTexturesEPv(void *self, char *p)
{
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    int i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        at<int>(self, 2396 + *(int *)&t.b * 4) = -1;
        i++;
    } while (i < *(int *)&t.h);
    }
}


/* @implements 0x07555c us _ZN6Select11CResultMenuD0Ev
   WHAT IT DOES: destroys the composite menu object and then frees its memory with operator delete. */
void _ZN6Select11CResultMenuD0Ev(MN *self) { self->~MN(); _ZdlPv(self); }

/* @implements 0x076904 us _ZN6Select10CStartMenu9RunRallyXEv
   WHAT IT DOES: if the flags at self+521 and 523 allow, initialises the RallyXStart helper once
   (argument 1), polls RallyXFrame() and on the pending condition calls RallyXStop, sets self+20 to 1
   and clears the flags at +520 and +521; returns 0 or 1 (1 when +523 is clear). */
int _ZN6Select10CStartMenu9RunRallyXEv(void *self)
{
    if (at<bool>(self, 521)) {
        if (!at<bool>(self, 523))
            return 1;
        if (!g_rallyXStarted) {
            RallyXStart(1);
            g_rallyXStarted = 1;
        }
        int a = RallyXFrame();
        if (at<bool>(self, 520) && ((g_padPressed & 1) || a)) {
            RallyXStop();
            at<int>(self, 20) = 1;
            at<bool>(self, 520) = 0;
            at<bool>(self, 521) = 0;
        }
    }
    return 0;
}


/* @implements 0x06cb40 us _ZN10CMenuLayer8DrawTextEiiiiffff
   WHAT IT DOES: fetches the object at self+4 with SwgMovieGetTextDrawer and, bracketed by GuEnable(9) and GuDisable(9), calls SwgDrawText with the arguments and self+44, returning its result. */
void *_ZN10CMenuLayer8DrawTextEiiiiffff(void *self, int a1, int a2, float x0, float x1, float x2, float x3, int a3, int a4)
{
    void *o = SwgMovieGetTextDrawer((char *)self + 4);
    GuEnable(9);
    void *r = SwgDrawText(o, a1, a2, x0, x1, x2, x3, a3, a4, (char *)self + 44);
    GuDisable(9);
    return r;
}

/* @implements 0x06cc1c us _ZN10CMenuLayer16DrawTextCentredEiiiiffff
   WHAT IT DOES: fetches the object at self+4 with SwgMovieGetTextDrawer and, bracketed by GuEnable(9) and GuDisable(9), calls SwgDrawTextCentred with the arguments and self+44, returning its result. */
void *_ZN10CMenuLayer16DrawTextCentredEiiiiffff(void *self, int a1, int a2, float x0, float x1, float x2, float x3, int a3, int a4)
{
    void *o = SwgMovieGetTextDrawer((char *)self + 4);
    GuEnable(9);
    void *r = SwgDrawTextCentred(o, a1, a2, x0, x1, x2, x3, a3, a4, (char *)self + 44);
    GuDisable(9);
    return r;
}

/* @implements 0x06ccf8 us _ZN10CMenuLayer14DrawTextScaledEiiiiffffff
   WHAT IT DOES: fetches the object at self+4 with SwgMovieGetTextDrawer and, bracketed by GuEnable(9) and GuDisable(9), calls SwgDrawTextScaled with the arguments and self+44, returning its result. */
void *_ZN10CMenuLayer14DrawTextScaledEiiiiffffff(void *self, int a1, int a2, float x0, float x1, float x2, float x3, float x4, float x5, int a3, int a4)
{
    void *o = SwgMovieGetTextDrawer((char *)self + 4);
    GuEnable(9);
    void *r = SwgDrawTextScaled(o, a1, a2, x0, x1, x2, x3, x4, x5, a3, a4, (char *)self + 44);
    GuDisable(9);
    return r;
}

/* @implements 0x06cdf4 us _ZN10CMenuLayer14DrawTextFadingEiiiiffffff
   WHAT IT DOES: fetches the object at self+4 with SwgMovieGetTextDrawer and, bracketed by GuEnable(9) and GuDisable(9), calls SwgDrawTextFading with the arguments and self+44, returning its result. */
void *_ZN10CMenuLayer14DrawTextFadingEiiiiffffff(void *self, int a1, int a2, float x0, float x1, float x2, float x3, int a3, int a4, float x4, float x5)
{
    void *o = SwgMovieGetTextDrawer((char *)self + 4);
    GuEnable(9);
    void *r = SwgDrawTextFading(o, a1, a2, x0, x1, x2, x3, a3, a4, (char *)self + 44, x4, x5);
    GuDisable(9);
    return r;
}

/* @implements 0x06cef0 us _ZN10CMenuLayer16DrawTextScrollingEiiiiiiffff
   WHAT IT DOES: fetches the object at self+4 with SwgMovieGetTextDrawer and, bracketed by GuEnable(9) and GuDisable(9), calls SwgDrawTextScrolling with the arguments and self+44, returning its result. */
void *_ZN10CMenuLayer16DrawTextScrollingEiiiiiiffff(void *self, int a1, int a2, float x0, float x1, float x2, float x3, int a3, int a4, int a5, int a6)
{
    void *o = SwgMovieGetTextDrawer((char *)self + 4);
    GuEnable(9);
    void *r = SwgDrawTextScrolling(o, a1, a2, x0, x1, x2, x3, a3, a4, a5, (char *)self + 44, a6);
    GuDisable(9);
    return r;
}


/* @implements 0x075224 us _ZN6Select11CResultMenuC2Ev
   WHAT IT DOES: constructs the composite menu object in place (base, sub-object, then the three member objects). */
void _ZN6Select11CResultMenuC2Ev(void *self) { new (self) MN2; }

/* @implements 0x075304 us _ZN6Select11CResultMenuC1Ev
   WHAT IT DOES: constructs the composite menu object in place (twin of _ZN6Select11CResultMenuC2Ev). */
void _ZN6Select11CResultMenuC1Ev(void *self) { new (self) MN2; }


/* @implements 0x075910 us _ZN6Select11CResultMenu11GetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: if _ZNK6Select9CMenuData4TypeEv(p) returns 3, copies 24 bytes from self+1012 to p, stores self+4356 at self+1032 and returns 1, else returns 0. */
int _ZN6Select11CResultMenu11GetSettingsEPNS_9CMenuDataEi(void *self, void *p)
{
    int r = 0;
    if (_ZNK6Select9CMenuData4TypeEv(p) == 3) {
        __builtin_memcpy(p, (char *)self + 1012, 24);
        at<int>(self, 1032) = at<int>(self, 4356);
        r = 1;
    }
    return r;
}


/* @implements 0x07354c us _ZN6Select9CMainMenu11AddTexturesEPv
   WHAT IT DOES: reads a packed table header at p+4 and, for each entry, stores the pointer p+offset into the slot at self+2396+index*4 and calls RelocateTextureFile on it. */
void _ZN6Select9CMainMenu11AddTexturesEPv(void *self, char *p)
{
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    int i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        char **slot = &at<char *>(self, 2396 + *(int *)&t.b * 4);
        *slot = e;
        RelocateTextureFile(e);
        i++;
    } while (*(int *)&t.h > i);
    }
}

/* @implements 0x074150 us _ZN6Select9CMainMenu10TakeResultEi
   WHAT IT DOES: takes and clears a pending value: a switch on the kind (1..9) returns the field it names (words at +3640, +2392, +3644, +3648, +1208, a byte at +454 and a slot indexed by +532) and zeroes it, or 2 / the word at +7232 for kind 6. */
int _ZN6Select9CMainMenu10TakeResultEi(void *self, unsigned int k)
{
    int v;
    switch (k) {
    case 1:
        v = at<int>(self, 3640);
        if (v) at<int>(self, 3640) = 0;
        return v;
    case 2:
        v = at<int>(self, 2392);
        if (v == 8) return 8;
        if (v) at<int>(self, 2392) = 0;
        return v;
    case 3:
        v = at<int>(self, 3644);
        if (v) at<int>(self, 3644) = 0;
        return v;
    case 4:
        v = at<int>(self, 3648);
        if (v) at<int>(self, 3648) = 0;
        return v;
    case 6:
        if ((unsigned)(at<int>(self, 7228) - 300) < 8) return 2;
        return at<int>(self, 7232);
    case 7:
        v = at<int>(self, 1208);
        if (v) at<int>(self, 1208) = 0;
        return v;
    case 8:
        if (at<unsigned char>(self, 864)) {
            int i = at<int>(self, 532);
            at<unsigned char>(self, 864) = 0;
            return at<int>(self, 932 + i * 4);
        }
        return 0;
    case 9:
        v = at<unsigned char>(self, 454);
        at<unsigned char>(self, 454) = 0;
        return v;
    default:
        return 0;
    }
}

void SwgMovieAttachMessageText(void *);
void SwgMovieSetTextureTable(void *, void *);
/* @implements 0x06c954 us _ZN6Select9CBaseMenu14SetMessageTextEPvS1_
   WHAT IT DOES: initialises the sub-object at self+4, reads a packed table header at p+4 and for each entry stores the pointer p+offset into the slot at self+44+index*4 and calls RelocateTextureFile on it, then calls SwgMovieSetTextureTable(self+4, self+44). */
void _ZN6Select9CBaseMenu14SetMessageTextEPvS1_(void *self, int a, char *p)
{
    SwgMovieAttachMessageText((char *)self + 4);
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    int i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 44 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
    SwgMovieSetTextureTable((char *)self + 4, (char *)self + 44);
}

/* @implements 0x07343c us _ZN6Select9CMainMenu11SetTexturesEPv
   Written as _ZN6Select9CMainMenu5SetupEPvS1_: the 8/16 select (row 249), one shared counter, a guarded do-while.
   WHAT IT DOES: sets the 300 slots at self+2396 to -1, then reads a packed table header at p+4 and for each entry stores the pointer p+offset into the slot at self+2396+index*4 and calls RelocateTextureFile on it. */
void _ZN6Select9CMainMenu11SetTexturesEPv(void *self, char *p)
{
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned o8 = (*(volatile int *)&t.h & 1) ? 8 : 16;
    int i;
    for (i = 0; i < 300; i++)
        at<int>(self, 2396 + i * 4) = -1;
    i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 2396 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
}
/* @implements 0x073fd8 us _ZN6Select9CMainMenu5CloseEv
   WHAT IT DOES: tears down the menu: calls _ZN10CRaceVoice9PlayEventEi(_ZN10CRaceVoice3GetEv(), 15) unless the state at +1224 is 3, closes StopMovie if the byte at +36 is set, releases the 300 handles at self+2396 that are not -1, clears the flag at +520 (calling ReleaseTexture first if set), shuts down the helpers and frees the object at self+524. */

void *_ZN10CRaceVoice3GetEv(void);
void _ZN10CRaceVoice9PlayEventEi(void *, int);
void StopMovie(void);
void ReleaseTexture(int);
void ReleaseTextureArea(int);
extern "C" void _ZN9CCarModel7ReleaseEv(int);
void _ZN8CMenuBgm4StopEv(void *);
void _ZN8CMenuBgm6UnloadEv(void *);
void RcoViewerRestoreScreen(void *);
extern char g_menuBgm[];
void _ZN6Select9CMainMenu5CloseEv(void *self)
{
    if (at<int>(self, 1224) != 3)
        _ZN10CRaceVoice9PlayEventEi(_ZN10CRaceVoice3GetEv(), 15);
    if (at<bool>(self, 36))
        StopMovie();
    for (int i = 0; i < 300; i++) {
        int v = at<int>(self, 2396 + i * 4);
        if (v != -1)
            ReleaseTextureFile(v);
    }
    SwgMovieRelease((char *)self + 4);
    if (at<bool>(self, 520))
        ReleaseTexture(1911);
    at<bool>(self, 520) = 0;
    ReleaseTextureArea(2);
    _ZN9CCarModel7ReleaseEv(at<int>(self, 512));
    _ZN8CMenuBgm4StopEv(g_menuBgm);
    _ZN8CMenuBgm6UnloadEv(g_menuBgm);
    void *o = at<void *>(self, 524);
    if (o) {
        RcoViewerRestoreScreen(o);
        _ZdlPv(o);
    }
    at<void *>(self, 524) = 0;
}

void SwgMovieInit(void *);
void SwgMovieCreate(void *, int, void *, int, int, int, int);
void SwgMovieSetCallback(void *, void *, int);
void PlayMenuMovieSound(void);
/* The menu object and its sub-object at +4, typed as retail's source had them: the object pointer
   stored at +468/+472 and the link stored in the sub-object are pointers of different types, so
   the two stores do not alias and sched1 keeps retail's order (void * for both made the link
   store wait two cycles behind the first). */
struct Sub { char b[28]; void *link; };
struct MenuSelf;
/* @implements 0x076328 us _ZN6Select8CLoading5SetupEPvS1_
   Written as _ZN6Select9CMainMenu5SetupEPvS1_: one shared counter, a guarded do-while, the sub-object typed so the link
   store stays off the sub register (MenuSelf and Sub pointer types do not alias); the tail stores
   are written with the last user of each register last (sched1 hoists it).
   WHAT IT DOES: initialises the menu object: sets up the sub-object at self+4 (SwgMovieInit), links self+456 and self, sets the ten slots at self+476 to -1, loads the packed table at p into those slots (calling RelocateTextureFile on each), then registers with SwgMovieCreate and SwgMovieSetCallback and clears the bytes at +36 and +472. */
void _ZN6Select8CLoading5SetupEPvS1_(void *self, int a, char *p)
{
    Sub *sub = (Sub *)((char *)self + 4);
    SwgMovieInit(sub);
    at<MenuSelf *>(self, 468) = (MenuSelf *)self;
    sub->link = (char *)self + 456;
    int i;
    for (i = 0; i < 10; i++)
        at<int>(self, 476 + i * 4) = -1;
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 476 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
    SwgMovieCreate(sub, a, (char *)self + 476, 0, 0, 0, 0);
    SwgMovieSetCallback(sub, (void *)PlayMenuMovieSound, 0);
    at<char>(self, 472) = 0;
    at<char>(self, 36) = 0;
}
/* @implements 0x0759f0 us _ZN6Select11CResultMenu5SetupEPvS1_
   Written as _ZN6Select9CMainMenu5SetupEPvS1_: one shared counter, a guarded do-while, the sub-object typed so the link
   store stays off the sub register (MenuSelf and Sub pointer types do not alias); the tail stores
   are written with the last user of each register last (sched1 hoists it).
   WHAT IT DOES: initialises the menu object: sets up the sub-object at self+4 (SwgMovieInit), links self+456 and self, sets the 101 slots at self+476 to -1, loads the packed table at p into those slots (calling RelocateTextureFile on each), registers with SwgMovieCreate and SwgMovieSetCallback, runs LoadStartMenuRecord on self+1272 and clears the bytes at +453 and +36. */

void LoadStartMenuRecord(void *);
void _ZN6Select11CResultMenu5SetupEPvS1_(void *self, int a, char *p)
{
    Sub *sub = (Sub *)((char *)self + 4);
    SwgMovieInit(sub);
    at<MenuSelf *>(self, 468) = (MenuSelf *)self;
    sub->link = (char *)self + 456;
    int i;
    for (i = 0; i < 101; i++)
        at<int>(self, 476 + i * 4) = -1;
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 476 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
    SwgMovieCreate(sub, a, (char *)self + 476, 0, 0, 0, 0);
    SwgMovieSetCallback(sub, (void *)PlayMenuMovieSound, 0);
    LoadStartMenuRecord((char *)self + 1272);
    at<char>(self, 36) = 0;
    at<char>(self, 453) = 0;
}
/* @implements 0x0760fc us _ZN6Select10CPauseMenu5SetupEPvS1_
   Written as _ZN6Select9CMainMenu5SetupEPvS1_: one shared counter, a guarded do-while, the sub-object typed so the link
   store stays off the sub register (MenuSelf and Sub pointer types do not alias); the tail stores
   are written with the last user of each register last (sched1 hoists it).
   WHAT IT DOES: initialises the menu object: sets up the sub-object at self+4 (SwgMovieInit), links self+456 and self, sets the ten slots at self+968 to -1, loads the packed table at p into those slots (calling RelocateTextureFile on each), registers with SwgMovieCreate and SwgMovieSetCallback, clears the words at +956 and +960 and the bytes at +964 and +36, and runs FillMusicTextTable on self+472. */

void FillMusicTextTable(void *);
void _ZN6Select10CPauseMenu5SetupEPvS1_(void *self, int a, char *p)
{
    Sub *sub = (Sub *)((char *)self + 4);
    SwgMovieInit(sub);
    at<MenuSelf *>(self, 468) = (MenuSelf *)self;
    sub->link = (char *)self + 456;
    int i;
    for (i = 0; i < 10; i++)
        at<int>(self, 968 + i * 4) = -1;
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 968 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
    SwgMovieCreate(sub, a, (char *)self + 968, 0, 0, 0, 0);
    SwgMovieSetCallback(sub, (void *)PlayMenuMovieSound, 0);
    at<int>(self, 956) = 0;
    at<int>(self, 960) = 0;
    at<char>(self, 964) = 0;
    at<char>(self, 36) = 0;
    FillMusicTextTable((char *)self + 472);
}
/* @implements 0x073010 us MenuGlyphCodeToChar
   WHAT IT DOES: maps a glyph code to a character: 1..26 give 'A'..'Z' (code+64), 27..52 give 'a'..'z' (code+70), 53..99 index a 48-byte table, 100..109 give '0'..'9', 255 gives a space and the rest index a 44-byte table. */

extern char kGlyphAccentedChars[];
extern char kGlyphSymbolChars[];
signed char MenuGlyphCodeToChar(void *self, int c)
{
    char t1[48];
    char t2[44];
    if ((unsigned)(c - 1) < 26)
        return c + 64;
    if ((unsigned)(c - 27) < 26)
        return c + 70;
    if ((unsigned)(c - 53) < 47) {
        __builtin_memcpy(t1, kGlyphAccentedChars, 48);
        return t1[c - 53];
    }
    if ((unsigned)(c - 100) < 10)
        return c - 52;
    if (c == 255)
        return 32;
    __builtin_memcpy(t2, kGlyphSymbolChars, 44);
    return t2[c - 110];
}

/* @implements 0x076778 us _ZN6Select10CStartMenu5SetupEPvS1_
   Written as _ZN6Select9CMainMenu5SetupEPvS1_: one shared counter, a guarded do-while, the sub-object typed so the link
   store stays off the sub register (MenuSelf and Sub pointer types do not alias); the tail stores
   are written with the last user of each register last (sched1 hoists it).
   WHAT IT DOES: initialises the menu object: sets up the sub-object at self+4 (SwgMovieInit), links self+460 and self (at +472), sets the ten slots at self+480 to -1, loads the packed table at p into those slots (calling RelocateTextureFile on each), registers with SwgMovieCreate and SwgMovieSetCallback, sets the byte at +522 to 1 and clears the flags at +523, +521, +520, +36, +453 and the word at +476. */
void _ZN6Select10CStartMenu5SetupEPvS1_(void *self, int a, char *p)
{
    Sub *sub = (Sub *)((char *)self + 4);
    SwgMovieInit(sub);
    at<MenuSelf *>(self, 472) = (MenuSelf *)self;
    sub->link = (char *)self + 460;
    int i;
    for (i = 0; i < 10; i++)
        at<int>(self, 480 + i * 4) = -1;
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned off = ((*(int *)&t.h & 1) == 0) * 8;
    unsigned o8 = off + 8;
    i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 480 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
    SwgMovieCreate(sub, a, (char *)self + 480, 0, 0, 0, 0);
    SwgMovieSetCallback(sub, (void *)PlayMenuMovieSound, 0);
    at<char>(self, 523) = 0;
    at<int>(self, 476) = 0;
    at<char>(self, 521) = 0;
    at<char>(self, 520) = 0;
    at<char>(self, 36) = 0;
    at<char>(self, 453) = 0;
    at<char>(self, 522) = 1;
}
/* @implements 0x075c74 us _ZN6Select10CPauseMenu4CSub8DrawItemEPcffffff
   WHAT IT DOES: parses the number after the first four characters of the string; if it is above 99999999, flags the parent, measures it with SwgMeasureText and, when the result reaches 480, nudges the value at parent+444 by g_menuScrollStep according to the buttons in g_padReader (or bumps the counter at +448 up to 120) and calls SwgDrawTextScrollingLine with the converted coordinates, returning 1; otherwise returns 0. */

int atoi(const char *);
int SwgMeasureText(void *, int, int);
void SwgDrawTextScrollingLine(void *, int, int, float, float, float, float, int, int, int, int, void *, void *);
extern unsigned int g_padReader;
extern float g_menuScrollStep;
int _ZN6Select10CPauseMenu4CSub8DrawItemEPcffffff(void *self, char *s, float x0, float x1, float x2, float x3, float x4, float x5)
{
    void *o = SwgMovieGetTextDrawer((char *)at<void *>(self, 12) + 4);
    int n = atoi(s + 4);
    if (n > 99999999) {
        at<char>(at<void *>(self, 12), 452) = 1;
        if (SwgMeasureText(o, n, 480) < 480)
            return 0;
        char *p = at<char *>(self, 12);
        int c = at<int>(p, 448);
        if (c > 120) {
            if (g_padReader & 0x100)
                at<float>(p, 444) += g_menuScrollStep;
            else if (g_padReader & 0x200)
                at<float>(p, 444) -= g_menuScrollStep + g_menuScrollStep;
            else
                at<float>(p, 444) -= g_menuScrollStep;
        } else
            at<int>(p, 448) = c + 1;
        SwgDrawTextScrollingLine(o, (int)x0, (int)x1, x2, x3, x4, x5, n, 0, 480, 150, p + 44, p + 444);
        return 1;
    }
    return 0;
}

extern char _ZTVN6Select9CMainMenuE[];
extern char _ZTVN6Select9CMainMenu4CSubE[];
void ReleaseTextureArea(int);
extern "C" void _ZN9CCarModel7ReleaseEv(int);
void CarListFree(int);
extern "C" void _ZN6Select21CWirelessRaceListDataD1Ev(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryListDataD1Ev(void *);
extern "C" void _ZN6Select16CMusicPlayerDataD1Ev(void *);
extern "C" void _ZN6Select17CMainMenuSetData2D1Ev(void *);
extern "C" void _ZN6Select13CSaveMenuDataD1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataD1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuDataD1Ev(void *);
extern "C" void _ZN6Select18CCarGetObjMenuDataD1Ev(void *);
struct PS { char b[80]; ~PS() { *(void **)this = (_ZTVN6Select9CMainMenu4CSubE + 8); _ZN2An7CSwgSubD2Ev(this); } };
struct PA { char b[1172 - 536]; ~PA() { _ZN6Select18CCarGetObjMenuDataD1Ev(this); } };
struct PB { char b[1216 - 1172]; ~PB() { _ZN6Select15CCarObjMenuDataD1Ev(this); } };
struct PC { char b[1508 - 1216]; ~PC() { _ZN6Select13CMainMenuDataD1Ev(this); } };
struct PD { char b[1832 - 1508]; ~PD() { _ZN6Select15COptionMenuDataD1Ev(this); } };
struct PE { char b[2156 - 1832]; ~PE() { _ZN6Select15COptionMenuDataD1Ev(this); } };
struct PF { char b[2168 - 2156]; ~PF() { _ZN6Select13CSaveMenuDataD1Ev(this); } };
struct PG { char b[2340 - 2168]; ~PG() { _ZN6Select17CMainMenuSetData2D1Ev(this); } };
struct PH { char b[7296 - 2340]; ~PH() { _ZN6Select16CMusicPlayerDataD1Ev(this); } };
struct PI { char b[7468 - 7296]; ~PI() { _ZN6Select26CWirelessRaceEntryListDataD1Ev(this); } };
struct PJ { char b[8]; ~PJ() { _ZN6Select21CWirelessRaceListDataD1Ev(this); } };
struct PBase : MBase {
    PS s;
    PA a;
    PB b;
    PC c;
    PD d;
    PE e;
    PF f;
    PG g;
    PH h;
    PI i;
    PJ j;
    __attribute__((always_inline)) ~PBase() {
        *(void **)this = (_ZTVN6Select9CMainMenuE + 8);
        ReleaseTextureArea(2);
        _ZN9CCarModel7ReleaseEv(at<int>(this, 512));
        CarListFree(at<int>(this, 508));
        _ZdlPv(at<void *>(this, 516));
        void *n1 = at<void *>(this, 512);
        at<int>(this, 516) = 0;
        _ZdlPv(n1);
        void *n2 = at<void *>(this, 508);
        at<int>(this, 512) = 0;
        _ZdlPv(n2);
        at<int>(this, 508) = 0;
    }
};
/* @implements 0x071b68 us _ZN6Select9CMainMenuD2Ev
   WHAT IT DOES: destroys the menu object: stores its vtable, shuts down the helpers, frees and clears the three buffers at +516, +512 and +508, destroys the eleven member objects (+7468 down to +536), the sub-object at +456 and the base. */
void _ZN6Select9CMainMenuD2Ev(PBase *self) { self->~PBase(); }

/* @implements 0x071d18 us _ZN6Select9CMainMenuD1Ev
   WHAT IT DOES: destroys the menu object (twin of _ZN6Select9CMainMenuD2Ev). */
void _ZN6Select9CMainMenuD1Ev(PBase *self) { self->~PBase(); }

/* @implements 0x071ec8 us _ZN6Select9CMainMenuD0Ev
   WHAT IT DOES: destroys the menu object (as _ZN6Select9CMainMenuD2Ev) and then frees its memory with operator delete. */
void _ZN6Select9CMainMenuD0Ev(PBase *self) { self->~PBase(); _ZdlPv(self); }

/* @implements 0x07659c us StartMenuDrawItem
   WHAT IT DOES: draws the start menu's line of text about the mini game, once the game is loaded or offered;
   until then the item stays blank. The line scrolls sideways when it is wider than 480 pixels. Returns 1, or 0
   for an item that is not a scrolling line and is left to the movie.
   HOW: the item's name ends in its text id; ids above 99999999 are scrolling lines. The text shown depends on the
   loaded flag, which is read a second time to pick it. The line waits 120 frames before it starts to move.
   WAITS: no
   entry: self, the item's name, its place, four text scale and colour values; exit: 0 or 1 */
struct Menu04StartMenu {
    char pad0[4];
    char movie[32];
    char pad36[44 - 36];
    char textures[400];
    float scroll;
    int scrollWait;
    bool scrolling;
    char pad453[520 - 453];
    bool miniGameLoaded;
    bool miniGameOffered;
};
/* SwgDrawTextScrollingLine returns 1 when it drew the line */
int Menu04DrawScrollingLine(void *, int, int, float, float, float, float, int, int, int, int, void *, void *)
    __asm__("SwgDrawTextScrollingLine");
#undef OWNER
/* the menu that owns this sub-object */
#define OWNER at<Menu04StartMenu *>(self, 12)
int StartMenuDrawItem(void *self, char *name, float x, float y, float xa, float xb, float xc, float xd)
{
    void *text = SwgMovieGetTextDrawer(OWNER->movie);
    int id = atoi(name + 4);
    if (id > 99999999) {
        if (!OWNER->miniGameLoaded && !OWNER->miniGameOffered)
            return 1;
        id = 104016003;
        if (OWNER->miniGameLoaded)
            id = 104016002;
        OWNER->scrolling = true;
        if (SwgMeasureText(text, id, 480) >= 480) {
            Menu04StartMenu *menu = OWNER;
            int wait = menu->scrollWait;
            if (wait > 120)
                menu->scroll -= g_menuScrollStep;
            else
                menu->scrollWait = wait + 1;
            Menu04DrawScrollingLine(text, (int)x, (int)y, xa, xb, xc, xd, id, 0, 480, 150, menu->textures, &menu->scroll);
        } else {
            int top = (int)y;
            SwgDrawText(text, (int)x - 3, top, xa, xb, xc, xd, id, 480, OWNER->textures);
        }
        return 1;
    }
    return 0;
}


extern bool g_resumedFromSleep;
extern char *g_menuEndRoll;
extern int g_movieDataReady;
extern int g_movieFramesPlayed;
extern int g_movieSubtitleMenu;
extern char g_menuBgm[];
extern "C" int GetMovieState(void);
extern "C" void _ZN8CEndRoll4StepEv(void *);
extern "C" void _ZN8CEndRoll9DrawFrameEv(void *);
extern "C" void _ZN8CEndRoll4StopEv(void *);
void StopMovie(void);
extern "C" void _Z14StartMenuMusicPvii(void *, int, int);

/* @implements 0x0736f0 us _ZN6Select9CMainMenu9StepMovieEv
   WHAT IT DOES: per-frame check of the menu movie player: when the pending state is 8 it pokes the global helper object, then decides from the input flags and the poll result whether playback ended; if so it logs, tears down the helper object and resets the flag.
   HOW: the helper methods (0x088bd4, 0x088bdc, 0x088bc8) are called with the object as this, so the loaded
   pointer is passed in a0 and sits in a0; the byte at +36 is a bool, which does not act as alias set 0, so the
   global's load is scheduled above the store and self stays live in s0 while the global's address takes s1. */
void _ZN6Select9CMainMenu9StepMovieEv(char *self)
{
    if (at<int>(self, 7528) == 8) {
        if (g_menuEndRoll) {
            _ZN8CEndRoll4StepEv(g_menuEndRoll);
            _ZN8CEndRoll9DrawFrameEv(g_menuEndRoll);
        }
    }
    unsigned flags = g_padPressed;
    int d = GetMovieState();
    if (at<int>(self, 7528) == 8 && g_menuEndRoll)
        d = (at<unsigned char>(g_menuEndRoll, 4) ? -1 : 0) | 1;
    if ((flags & 0xf008) || g_resumedFromSleep)
        d = -1;
    if (!(d == -1 && g_movieDataReady == 1 && g_movieFramesPlayed >= 30)) {
        if (!g_resumedFromSleep)
            return;
    }
    _Z14StartMenuMusicPvii(g_menuBgm, at<int>(self, 7236), at<unsigned char>(self, 7532));
    at<bool>(self, 36) = 0;
    if (g_menuEndRoll) {
        _ZN8CEndRoll4StopEv(g_menuEndRoll);
        _ZdlPv(g_menuEndRoll);
        g_menuEndRoll = 0;
    }
    StopMovie();
    g_movieSubtitleMenu = 0;
}


/* the owner's rows, as far as the query reads them */
struct ResultMenuRow {
    int value;
    char pad4[24];
};
struct ResultMenuOwner {
    char pad0[1060];
    ResultMenuRow rows[8];
};

/* @implements 0x074240 us ResultMenuAnswerQuery
   WHAT IT DOES: answers a menu state query by code (10..77) from the parent object at self+12: returns and clears a flag, indexed byte tables, a 1..12 cycling index, fields at +1024, +996, +1044 and +1030 and several equality/non-zero tests; 0 for unknown codes.
   HOW: cases 12 and 21 leave through one variable, k (the remainder, the row's number), and share only the
   final step, which the compiler joins. */
int ResultMenuAnswerQuery(void *self, int a)
{
    int r, k;
    switch (a) {
    case 10: {
        void *o = at<void *>(self, 12);
        if (at<bool>(o, 453)) {
            r = 1;
            at<bool>(o, 453) = 0;
        } else
            r = 0;
        break;
    }
    case 11: {
        void *o = at<void *>(self, 12);
        int v = at<int>(o, 904);
        if (v == 255)
            r = 0;
        else
            r = at<unsigned char>(o, v + 1993);
        break;
    }
    case 12: {
        int v = at<int>(at<void *>(self, 12), 900) - 1;
        v %= 12;
        k = v;
        r = k + 1;
        break;
    }
    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28:
        k = a - 21;
        r = at<ResultMenuOwner *>(self, 12)->rows[k].value + 1;
        break;
    case 45:
        r = at<int>(at<void *>(self, 12), 1024);
        break;
    case 46:
        r = at<int>(at<void *>(self, 12), 904) == 255;
        break;
    case 54:
        r = at<int>(at<void *>(self, 12), 912) != 0;
        break;
    case 55: {
        void *o = at<void *>(self, 12);
        int v = at<int>(o, 904);
        r = at<int>(o, 908) == at<unsigned char>(o, v + 1272);
        break;
    }
    case 56:
        r = at<int>(at<void *>(self, 12), 996);
        break;
    case 57:
        r = at<int>(at<void *>(self, 12), 1044);
        break;
    case 53:
    case 61:
        r = at<unsigned char>(at<void *>(self, 12), 1030);
        break;
    case 77:
        r = at<unsigned char>(at<void *>(self, 12), 1020) ^ 1;
        break;
    default:
        r = 0;
        break;
    }
    return r;
}


/* @implements 0x06dac0 us MainMenuAnswerEntryQuery
   WHAT IT DOES: answers a question of the main menu's movie that names one entry of a list: whether a tour, course
   or car is newly open, a tour's progress, points and car level, a car's maker, which prizes are won. Questions
   it does not know give 0.
   HOW: a switch over the question number (34 to 83); each arm reads the menu's own tables at the entry given.
   Questions 40 and 44 answer 0 only for an entry that is open and has been shown as new already.
   One i serves both loops. Unknown entries break to the shared return 0 at the end: with a return of their own in
   each arm the answer is set 18 times and is given a register before the entry is, which moves the entry out of a2.
   WAITS: no
   entry: self, the question, the entry; exit: the answer */
struct Menu01Tables {
    char pad0[1400];
    bool carUnlockShown[60];
    bool courseUnlockShown[26];
    char pad1486[1505 - 1486];
    bool gameCompleted;
    char pad1506[2176 - 1506];
    unsigned char tourProgress[48];
    char pad2224[2236 - 2224];
    bool carUnlocked[60];
    bool courseUnlocked[26];
    bool type3PrizeWon[8];
    bool type4PrizeWon[5];
    char pad2335[2336 - 2335];
    int cp;
    char pad2340[3656 - 2340];
    unsigned char tourRaces[48];
    unsigned char tourQualifyCP[48];
    unsigned char tourCarLevel[48];
    char pad3800[5661 - 3800];
    unsigned char carClass[60];
    unsigned char carMaker[60];
    char pad5781[6624 - 5781];
    unsigned char carCount;
};
#undef OWNER
/* the menu that owns this sub-object */
#define OWNER at<Menu01Tables *>(self, 12)
int MainMenuAnswerEntryQuery(void *self, int query, int entry)
{
    int i;
    switch (query) {
    case 34: /* no newly opened car of this class has been shown yet */
        if (entry >= 1 && entry <= 7) {
            for (i = 1; i < OWNER->carCount; i++)
                if (OWNER->carUnlocked[i] && OWNER->carUnlockShown[i] && OWNER->carClass[i] == entry)
                    return 0;
            return 1;
        }
        break;
    case 35: /* a tour's progress, 11 while its points are not reached */
        if (entry < 0)
            return 0;
        if (OWNER->cp < OWNER->tourQualifyCP[entry])
            return 11;
        return OWNER->tourProgress[entry];
    case 36: /* the game has a car good enough for the tour */
        for (i = 1; i < OWNER->carCount; i++)
            if (OWNER->carClass[i] >= OWNER->tourCarLevel[entry])
                return 1;
        break;
    case 40:
        if (entry >= 0)
            return !(OWNER->courseUnlocked[entry] && OWNER->courseUnlockShown[entry]);
        break;
    case 44:
        if (entry >= 0)
            return !(OWNER->carUnlocked[entry] && OWNER->carUnlockShown[entry]);
        break;
    case 64:
        if (entry >= 0)
            return OWNER->carMaker[entry] + 1;
        break;
    case 51:
    case 65:
        if (entry >= 0)
            return OWNER->tourRaces[entry];
        break;
    case 38:
    case 83: /* prizes: 1 to 6 of the third tour type, 7 to 9 of the fourth, 100 the whole game */
        if ((unsigned)entry < 7)
            return OWNER->type3PrizeWon[entry];
        if ((unsigned)(entry - 7) < 3)
            return OWNER->type4PrizeWon[entry - 6];
        if (entry == 100)
            return OWNER->gameCompleted;
        break;
    }
    return 0;
}


/* @implements 0x072e1c us _ZN6Select9CMainMenu11GetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: fills the buffer out according to the kind _ZNK6Select9CMenuData4TypeEv(out) reports: kind 5 copies the 292 bytes at self+1216, kind 10 the 324 bytes at self+1508, kind 18 two words (+7244, +2352), kind 21 three words (+2360..+2368), kind 24 one word (+2376), kind 27 the count at +928 followed by that many words from +932; returns 1 when handled, else 0.
   v is one variable shared by the kind-18 and kind-21 arms: spanning two blocks, it is left to
   global allocation and takes v1 in both, after local allocation has given the other words v0. */
int _ZN6Select9CMainMenu11GetSettingsEPNS_9CMenuDataEi(void *self, void *out)
{
    int v;
    switch (_ZNK6Select9CMenuData4TypeEv(out)) {
    case 5:
        __builtin_memcpy((char *)out, (char *)self + 1216, 292);
        break;
    case 10:
        __builtin_memcpy((char *)out, (char *)self + 1508, 324);
        break;
    case 18:
    {
        int q = at<int>(self, 2352);
        v = at<int>(self, 7244);
        at<int>(out, 8) = v;
        at<int>(out, 12) = q;
        break;
    }
    case 21:
        at<int>(out, 8) = at<int>(self, 2360);
        v = at<int>(self, 2364);
        at<int>(out, 12) = v;
        at<int>(out, 16) = at<int>(self, 2368);
        break;
    case 24:
        at<int>(out, 8) = at<int>(self, 2376);
        break;
    case 27: {
        at<int>(out, 28) = at<int>(self, 928);
        for (int i = 0; i < at<int>(self, 928); i++) {
            int o = i * 4;
            int v = at<int>((char *)(o + (unsigned)self), 932);
            at<int>((char *)(o + (unsigned)out), 8) = v;
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}
/* @implements 0x073840 us OpenNameKeyboard
   WHAT IT DOES: opens the system's on-screen keyboard for a player name: copies the title into its buffer of 64
   characters, clears the result, widens the seven characters of the present name, fills the keyboard's
   parameters (language, buffers, sizes, thread priorities) and starts it.
   HOW: the title's write pointer is set after the buffer is cleared, so it is a short-lived copy of the address
   the clear was given and stays in that register. The language is asked for again for each one it can be.
   WAITS: no
   entry: in the title, ends with 0; init the present name; exit: 0 */
void *memset(void *, int, unsigned int);
int sceUtilityOskInitStart(void *);
extern "C" int _Z11GetLanguagev(void);
extern unsigned short g_nameKeyboardTitle[];
extern int g_nameKeyboardInText[];
extern int g_nameKeyboardOutText[];
extern int g_nameKeyboardParams[];
extern int g_nameKeyboardData[];
int OpenNameKeyboard(void *unused, const unsigned short *in, const signed char *init)
{
    unsigned short *d;
    int i, x;
    memset(g_nameKeyboardTitle, 0, 128);
    d = g_nameKeyboardTitle;
    while (*in)
        *d++ = *in++;
    g_nameKeyboardOutText[0] = 0;
    g_nameKeyboardOutText[1] = 0;
    g_nameKeyboardOutText[2] = 0;
    g_nameKeyboardOutText[3] = 0;
    g_nameKeyboardInText[0] = 0;
    g_nameKeyboardInText[1] = 0;
    g_nameKeyboardInText[2] = 0;
    g_nameKeyboardInText[3] = 0;
    for (i = 0; i < 7; i++)
        ((short *)g_nameKeyboardInText)[i] = init[i];
    memset(g_nameKeyboardParams, 0, 64);
    g_nameKeyboardParams[0] = 64;
    if (_Z11GetLanguagev() == 0)
        g_nameKeyboardParams[1] = 0;
    else if ((x = _Z11GetLanguagev()) == 2)
        g_nameKeyboardParams[1] = x;
    else if ((x = _Z11GetLanguagev()) == 3)
        g_nameKeyboardParams[1] = x;
    else if ((x = _Z11GetLanguagev()) == 4)
        g_nameKeyboardParams[1] = x;
    else
        g_nameKeyboardParams[1] = 1;
    g_nameKeyboardParams[2] = 1;
    g_nameKeyboardParams[3] = 17;
    g_nameKeyboardParams[4] = 19;
    g_nameKeyboardParams[5] = 18;
    g_nameKeyboardParams[6] = 16;
    g_nameKeyboardParams[8] = 0;
    g_nameKeyboardParams[9] = 0;
    g_nameKeyboardParams[12] = 1;
    g_nameKeyboardParams[13] = (int)g_nameKeyboardData;
    g_nameKeyboardData[1] = 0;
    g_nameKeyboardData[3] = 0;
    g_nameKeyboardData[2] = 0;
    g_nameKeyboardData[5] = 1;
    g_nameKeyboardData[11] = 0;
    g_nameKeyboardData[0] = 1;
    g_nameKeyboardData[6] = 1;
    g_nameKeyboardData[4] = 13;
    g_nameKeyboardData[7] = (int)g_nameKeyboardTitle;
    g_nameKeyboardData[8] = (int)g_nameKeyboardInText;
    g_nameKeyboardData[9] = 8;
    g_nameKeyboardData[10] = (int)g_nameKeyboardOutText;
    g_nameKeyboardData[12] = 7;
    sceUtilityOskInitStart(g_nameKeyboardParams);
    return 0;
}


int sceUtilityOskGetStatus(void);
int sceUtilityOskUpdate(int);
int sceUtilityOskShutdownStart(void);
int sceCtrlSetSamplingMode(int);
extern "C" void _Z12WaitGraphicsv(void);
void MenuBgmStepReserved(void *) __asm__("_ZN8CMenuBgm12StepReservedEv");
int MenuBgmChange(void *, int, int) __asm__("_ZN8CMenuBgm6ChangeEii");
extern int g_nameKeyboardResult;
extern char g_menuBgm[];
extern int g_wirelessMenuTuneOn;
/* @implements 0x073c88 us MainMenuStepKeyboard
   WHAT IT DOES: one frame of the main menu's name keyboard. While it is open it follows the system keyboard's
   state: draws it, shuts it down, and once it is gone sets the outcome (1 entered, 2 given up) and copies up to
   seven typed characters into the name of player one or two, zeros behind them. While it is closed it asks the
   menu for its result 6, the tune that belongs to the screen, lets the music player start what it has reserved,
   and changes the menu music when the tune or its part is another one.
   HOW: every path of the open keyboard leaves the switch to one shared `return 1`. Which of the two names is
   written is read again for each character, into one variable that serves both loops.
   WAITS: no
   entry: self the main menu; exit: 1 while the keyboard is open, else 0 */
struct menu03MainMenu {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual int TakeResult(int kind);
    char pad4[1539 - 4];
    char name1[8]; /* +1539 */
    char pad1547[1863 - 1547];
    char name2[8]; /* +1863 */
    char pad1871[3652 - 1871];
    int nameSlot; /* +3652 */
    char pad3656[7236 - 3656];
    int musicMode; /* +7236 */
    char pad7240[7508 - 7240];
    int keyboardResult;         /* +7508 */
    unsigned char keyboardOpen; /* +7512 */
    char pad7513[7532 - 7513];
    unsigned char tunePart;    /* +7532 */
    unsigned char playingPart; /* +7533 */
};
int MainMenuStepKeyboard(menu03MainMenu *self)
{
    if (self->keyboardOpen) {
        int slot;
        switch (sceUtilityOskGetStatus()) {
        case 2:
            _Z12WaitGraphicsv();
            sceUtilityOskUpdate(1);
            break;
        case 0:
            self->keyboardOpen = 0;
            sceCtrlSetSamplingMode(1);
            switch (g_nameKeyboardResult) {
            case 0:
                self->keyboardResult = 2;
                break;
            case 1:
                self->keyboardResult = 2;
                break;
            case 2: {
                int n;
                self->keyboardResult = 1;
                for (n = 0; n < 7; n++) {
                    if (((unsigned short *)g_nameKeyboardOutText)[n] == 0)
                        break;
                    slot = self->nameSlot;
                    unsigned char c = (unsigned char)((unsigned short *)g_nameKeyboardOutText)[n];
                    if (slot == 1)
                        self->name2[n] = c;
                    else
                        self->name1[n] = c;
                }
                if (n != 0) {
                    for (; n < 8; n++) {
                        slot = self->nameSlot;
                        if (slot == 1)
                            self->name2[n] = 0;
                        else
                            self->name1[n] = 0;
                    }
                }
                break;
            }
            }
            break;
        case 3:
            sceUtilityOskShutdownStart();
            break;
        case 1:
        case 4:
            break;
        }
        return 1;
    }
    int tune = self->TakeResult(6);
    MenuBgmStepReserved(g_menuBgm);
    if (tune == 2)
        self->tunePart = 1;
    if (self->musicMode != tune) {
        if (self->musicMode != -1)
            MenuBgmChange(g_menuBgm, tune, self->tunePart);
        self->musicMode = tune;
        if (tune == 6)
            g_wirelessMenuTuneOn = 1;
        else
            g_wirelessMenuTuneOn = 0;
    }
    if (self->tunePart != self->playingPart) {
        MenuBgmChange(g_menuBgm, self->musicMode, self->tunePart);
        self->playingPart = self->tunePart;
    }
    return 0;
}

void SwgMovieGotoLabel(void *, const char *, const char *, int);
void SwgMoviePlay(void *, const char *, int);
/* @implements 0x073ea0 us _ZN6Select9CMainMenu20ShowWirelessLanErrorEv
   WHAT IT DOES: Sets up the WirelessMenu entry with the WirelessLanError text, then clears
   its second entry through the routine at 0x04b664. */
void _ZN6Select9CMainMenu20ShowWirelessLanErrorEv(void *self)
{
    SwgMovieGotoLabel((char *)self + 4, "WirelessMenu", "WirelessLanError", 0);
    SwgMoviePlay((char *)self + 4, "WirelessMenu", 0);
}

/* @implements 0x073ef8 us _ZN6Select9CMainMenu26ShowWirelessSwitchOffType2Ev
   WHAT IT DOES: Sets up the WirelessMenu entry with the WirelessSwitchOFFType2 text, then
   clears its second entry through the routine at 0x04b664. */
void _ZN6Select9CMainMenu26ShowWirelessSwitchOffType2Ev(void *self)
{
    SwgMovieGotoLabel((char *)self + 4, "WirelessMenu", "WirelessSwitchOFFType2", 0);
    SwgMoviePlay((char *)self + 4, "WirelessMenu", 0);
}

/* @implements 0x073f50 us _ZN6Select9CMainMenu18ShowWirelessCErrorEv
   WHAT IT DOES: Sets up the WirelessMenu entry with the WirelessCError text, then clears its
   second entry through the routine at 0x04b664. */
void _ZN6Select9CMainMenu18ShowWirelessCErrorEv(void *self)
{
    SwgMovieGotoLabel((char *)self + 4, "WirelessMenu", "WirelessCError", 0);
    SwgMoviePlay((char *)self + 4, "WirelessMenu", 0);
}


/* RallyXFrame called with no argument (a0 left as it is): declared int, as a void prototype frees v0
   at the call and changes _ZN6Select9CMainMenu7StepPadEv's register choice. */
int RallyXFrameNoArg(void) __asm__("RallyXFrame");
void RallyXStop(void);
void SwgMovieSetVisible(void *, const char *, int);
extern "C" void _Z14StartMenuMusicPvii(void *, int, int);
extern char g_menuBgm[];
extern char kPartRrm307[]; /* "rrm_307" */
extern char kPartR999Underbar[]; /* "r999_UNDERBAR" */
extern char kPartOptionIconGame[]; /* "OPTION_ICON_GAME" */
extern char kPartOptionIconAv[]; /* "OPTION_ICON_AV" */
extern char kPartCours006[]; /* "Cours006" */
extern char kPartCours005[]; /* "Cours005" */
extern char kPartCours004[]; /* "Cours004" */
extern char kPartCours003[]; /* "Cours003" */
extern char kPartCours002[]; /* "Cours002" */
extern char kPartCours001[]; /* "Cours001" */
extern char kPartMiniLogoPro[]; /* "MiniLogoPro" */
extern char kPartNavi1[]; /* "Navi1" */
extern char kPartNavi2[]; /* "Navi2" */
extern char kPartNavi3[]; /* "Navi3" */
extern char kPartNavi4[]; /* "Navi4" */
extern char kPartNavi5[]; /* "Navi5" */
extern char kPartNavi6[]; /* "Navi6" */
extern char kPartMiniLogo1[]; /* "MINI_LOGO1" */
extern char kPartNavi7[]; /* "Navi7" */
extern char kPartNavi0[]; /* "Navi0" */
extern char kLabelMiniGameEnd[]; /* "MiniGameEnd" */
/* @implements 0x073a44 us _ZN6Select9CMainMenu7StepPadEv
   WHAT IT DOES: when the screen's load flag (+7524) is set and the pad word g_padPressed has bit 0 but not bit 3, clears the flag and registers twenty named movie parts (option icons, rrm_307, the course and navigation frames, the mini logo) on the sub-object at self+4 with SwgMovieSetVisible, then names the mini-game end clip and starts it, and refreshes the pad object g_menuBgm with the stored state (+7236, +7532). */
void _ZN6Select9CMainMenu7StepPadEv(void *self)
{
    char *s = (char *)self;
    if (at<unsigned char>(s, 7524) == 0)
        return;
    RallyXFrameNoArg();
    unsigned int pad = g_padPressed;
    if ((pad & 1) == 0)
        return;
    if ((pad & 8) != 0)
        return;
    RallyXStop();
    {
        void *s0 = s + 4;
        at<unsigned char>(s, 7524) = 0;
        SwgMovieSetVisible(s0, kPartOptionIconGame, 1);
        SwgMovieSetVisible(s0, kPartOptionIconAv, 1);
        SwgMovieSetVisible(s0, kPartRrm307, 1);
        SwgMovieSetVisible(s0, kPartR999Underbar, 1);
        SwgMovieSetVisible(s0, kPartCours006, 1);
        SwgMovieSetVisible(s0, kPartCours005, 1);
        SwgMovieSetVisible(s0, kPartCours004, 1);
        SwgMovieSetVisible(s0, kPartCours003, 1);
        SwgMovieSetVisible(s0, kPartCours002, 1);
        SwgMovieSetVisible(s0, kPartCours001, 1);
        SwgMovieSetVisible(s0, kPartMiniLogoPro, 1);
        SwgMovieSetVisible(s0, kPartNavi1, 1);
        SwgMovieSetVisible(s0, kPartNavi2, 1);
        SwgMovieSetVisible(s0, kPartNavi3, 1);
        SwgMovieSetVisible(s0, kPartNavi4, 1);
        SwgMovieSetVisible(s0, kPartNavi5, 1);
        SwgMovieSetVisible(s0, kPartNavi6, 1);
        SwgMovieSetVisible(s0, kPartMiniLogo1, 1);
        SwgMovieSetVisible(s0, kPartNavi7, 1);
        SwgMovieSetVisible(s0, kPartNavi0, 1);
        SwgMovieGotoLabel(s0, kPartRrm307, kLabelMiniGameEnd, 0);
        SwgMoviePlay(s0, kPartRrm307, 0);
        _Z14StartMenuMusicPvii(g_menuBgm, at<int>(s, 7236), at<unsigned char>(s, 7532));
    }
}
/* @implements 0x072080 us PickCustomTourCourses
   WHAT IT DOES: asks SearchCustomTourCourses to fill a 96,000-byte table, a 24-entry list and a count; on the first use it copies 24 bytes from the list's words, seeds the generator g_menuRandomSeed from g_menuRandomSeedInit once, then picks a row of the table by random number modulo the count, bumps each of its 24 bytes until one wraps to zero, collects those values into X, and writes them to out in a random (Fisher-Yates style) order; returns how many were collected. */


extern int g_menuRandomSeed;
extern unsigned char g_menuRandomSeeded;
extern int g_menuRandomSeedInit;
int SearchCustomTourCourses(char *, unsigned, int, int, int *, unsigned char *, int *, unsigned, unsigned, int *, int *);
int PickCustomTourCourses(char *a0, unsigned a1, int a2, int *out)
{
    unsigned char A[96000];
    int X[24];
    int Y[24];
    int z;
    int flag;
    unsigned j, k;
    z = 0;
    flag = 0;
    SearchCustomTourCourses(a0, a1, a2, 0, X, A, &flag, 0, 0, Y, &z);
    if (flag == 0) {
        for (j = 0; j < 24; j++)
            A[j] = (unsigned char)Y[j];
        flag = 1;
    }
    if (g_menuRandomSeeded == 0) {
        g_menuRandomSeeded = 1;
        g_menuRandomSeed = g_menuRandomSeedInit;
    }
    g_menuRandomSeed = g_menuRandomSeed * 1664525 + 1013904223;
    unsigned char *row = (unsigned char *)((unsigned)g_menuRandomSeed % (unsigned)flag * 24 + (unsigned)A);
    for (j = 0; j < 24; j++) {
        int v = row[j] + 1;
        row[j] = v;
        unsigned char c = v;
        if (c == 0)
            break;
        X[j] = c;
    }
    for (k = 0; k < j; k++) {
        g_menuRandomSeed = g_menuRandomSeed * 1664525 + 1013904223;
        unsigned r = (unsigned)g_menuRandomSeed % (unsigned)(j - k);
        int t = X[r];
        X[r] = X[j - 1 - k];
        out[k] = t;
    }
    return j;
}
/* @implements 0x0756b4 us _ZN6Select11CResultMenu11SetSettingsEPNS_9CMenuDataEi
   WHAT IT DOES: loads saved state from the buffer p according to the kind _ZNK6Select9CMenuData4TypeEv(p) reports: kind 3 copies 24 bytes to self+1012, mirrors the word at +1024 into +880 (calling _ZN10CMenuVoice9PlayEventEi with 10 when it is 3 and the byte at +1030 is set) and calls SetSpeedUnitMph with the byte at +1028; kind 8 copies 128 bytes to self+884 and the word at +900 into +4356; kind 15 copies 236 bytes to self+1036 and calls _ZN6Select23CWirelessRaceResultData8SortRowsEv on it; returns 1 when handled, else 0.
   HOW: same shape as CMainMenu::GetSettings: the handled kinds break to one `return 1`. */

void SetSpeedUnitMph(int);
extern "C" void _ZN6Select23CWirelessRaceResultData8SortRowsEv(void *);
int _ZN6Select11CResultMenu11SetSettingsEPNS_9CMenuDataEi(void *self, void *p)
{
    char *s = (char *)self;
    switch ((unsigned)_ZNK6Select9CMenuData4TypeEv(p)) {
    case 3: {
        __builtin_memcpy(s + 1012, p, 24);
        int v = at<int>(s, 1024);
        at<int>(s, 880) = v;
        if (v == 3 && at<unsigned char>(s, 1030))
            _ZN10CMenuVoice9PlayEventEi(_ZN10CMenuVoice3GetEv(), 10);
        SetSpeedUnitMph(at<char>(s, 1028));
        break;
    }
    case 8:
        __builtin_memcpy(s + 884, p, 128);
        at<int>(s, 4356) = at<int>(s, 900);
        break;
    case 15:
        __builtin_memcpy(s + 1036, p, 236);
        _ZN6Select23CWirelessRaceResultData8SortRowsEv(s + 1036);
        break;
    default:
        return 0;
    }
    return 1;
}

/* @implements 0x0722bc us SearchCustomTourCourses
   WHAT IT DOES: searches the sets of courses, in rising order and at most 24 of them, whose summed cost comes
   close under a limit. Each course adds its cost (row idx of the table at +4832, 26 to a row) plus 20000. The
   best sum so far is kept with its courses in Y; a sum less than 60000 under the limit is written as a 24-byte
   row of A, filled up with 0xff.
   HOW: tries each course from depth on; a sum that is neither over the limit nor close to it goes one level
   deeper. The early return for a full pick stands before the loop, so its 0 is set before the tests. One counter
   serves all four inner loops.
   WAITS: no
   entry: base the sum so far, X the courses picked so far, n how many; exit: 1 when A holds its 3800 rows, else 0 */
struct PickCosts {
    char pad0[4832];
    int cost[1]; /* +4832, 26 per index */
};
int SearchCustomTourCourses(char *obj, unsigned limit, int idx, int base, int *X, unsigned char *A, int *cnt, unsigned depth, unsigned n, int *Y, int *best)
{
    unsigned i;
    if (n >= 24)
        return 0;
    for (; depth < 24; depth++) {
        if ((unsigned)*cnt >= 3800)
            return 1;
        unsigned total = base + ((PickCosts *)obj)->cost[idx * 26 + depth] + 20000;
        if (limit < total)
            continue;
        if (total < limit && (unsigned)*best < total) {
            *best = total;
            for (i = 0; i <= n; i++)
                Y[i] = X[i];
            for (i = n + 1; i < 24; i++)
                Y[i] = -1;
        }
        X[n] = depth;
        if (limit - 60000 < total) {
            for (i = 0; i <= n; i++)
                A[*cnt * 24 + i] = (unsigned char)X[i];
            for (i = n + 1; i < 24; i++)
                A[*cnt * 24 + i] = 0xff;
            *cnt = *cnt + 1;
        } else if (SearchCustomTourCourses(obj, limit, idx, total, X, A, cnt, depth + 1, n + 1, Y, best))
            return 1;
    }
    return 0;
}
}
}

/* ---- menuH ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* menuH fragment: TU 119 large menu movie functions. */
namespace menuH {
template <class T> inline T &at(void *p, unsigned int off) { return *(T *)((char *)p + off); }
extern "C" {
int atoi(const char *);
void *_ZN10CMenuVoice3GetEv(void);
void _ZN10CMenuVoice9PlayEventEi(void *, int);
void *_ZN10CRaceVoice3GetEv(void);
void _ZN10CRaceVoice9PlayEventEi(void *, int);

/* @implements 0x06b7b4 us PlayMenuMovieSound
   WHAT IT DOES: parses the number after the 5-char prefix of the name with atoi and
   maps it through a big switch to a table index; selects the type-A or type-B
   record getter (_ZN10CMenuVoice3GetEv / _ZN10CRaceVoice3GetEv) and passes the index to its setter
   (_ZN10CMenuVoice9PlayEventEi / _ZN10CRaceVoice9PlayEventEi); unknown numbers use type A index 1. */
void PlayMenuMovieSound(const char *name)
{
    switch (atoi(name + 5)) {
    case 100001001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 3); } return;
    case 100001002:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 4); } return;
    case 100001003:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 5); } return;
    case 100001004:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 6); } return;
    case 100001005:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 7); } return;
    case 100001006:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 8); } return;
    case 100001007:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 11); } return;
    case 100001008:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 6); } return;
    case 100001009:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 9); } return;
    case 100001011:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 2); } return;
    case 100001014:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 23); } return;
    case 110001001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 24); } return;
    case 110001002:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 25); } return;
    case 130001001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 33); } return;
    case 130001002:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 34); } return;
    case 130001003:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 28); } return;
    case 130001004:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 27); } return;
    case 130001005:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 29); } return;
    case 130001006:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 30); } return;
    case 130001007:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 31); } return;
    case 130001008:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 32); } return;
    case 130001009:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 35); } return;
    case 130001010:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 36); } return;
    case 130001011:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 25); } return;
    case 130001012:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 26); } return;
    case 130001013:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 45); } return;
    case 130001014:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 46); } return;
    case 130001015:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 40); } return;
    case 130001016:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 39); } return;
    case 130001017:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 41); } return;
    case 130001018:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 42); } return;
    case 130001019:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 43); } return;
    case 130001020:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 44); } return;
    case 130001021:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 47); } return;
    case 130001022:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 48); } return;
    case 130001023:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 37); } return;
    case 130001024:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 38); } return;
    case 140001001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 49); } return;
    case 140001002:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 50); } return;
    case 140001003:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 51); } return;
    case 140001004:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 52); } return;
    case 140001005:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 53); } return;
    case 140001006:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 54); } return;
    case 140001007:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 55); } return;
    case 140001008:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 56); } return;
    case 140001009:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 57); } return;
    case 140001010:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 58); } return;
    case 140001011:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 59); } return;
    case 140001012:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 60); } return;
    case 140001013:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 61); } return;
    case 140001014:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 62); } return;
    case 140001015:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 63); } return;
    case 140001016:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 64); } return;
    case 140001017:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 65); } return;
    case 140001018:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 66); } return;
    case 140001019:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 67); } return;
    case 140001020:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 68); } return;
    case 140001021:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 69); } return;
    case 140001022:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 70); } return;
    case 200001001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 1); } return;
    case 200001002:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 1); } return;
    case 200001006:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 0); } return;
    case 200001009:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 0); } return;
    case 200001010: case 200001011: case 200001012:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 0); } return;
    case 200001013:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 22); } return;
    case 200001014:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 23); } return;
    case 200003001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 4); } return;
    case 200006001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 10); } return;
    case 200006002:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 72); } return;
    case 200006003:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 12); } return;
    case 200007001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 9); } return;
    case 200007002:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 13); } return;
    case 200100001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 34); } return;
    case 300001001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 23); } return;
    case 300001002:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 9); } return;
    case 300001003:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 21); } return;
    case 300001004:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 5); } return;
    case 300001100:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 4); } return;
    case 300002001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 71); } return;
    case 300003001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 24); } return;
    case 300005001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 15); } return;
    case 300005002:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 16); } return;
    case 400003001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 12); } return;
    case 400003002:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 26); } return;
    case 400012001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 13); } return;
    case 400012005:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 14); } return;
    case 500001001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 22); } return;
    case 600001001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 20); } return;
    case 600002001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 17); } return;
    case 600004001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 19); } return;
    case 600005001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 27); } return;
    case 600006004:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 28); } return;
    case 600009001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 29); } return;
    case 600011001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 30); } return;
    case 600011002:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 31); } return;
    case 600012001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 32); } return;
    case 600015001:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 33); } return;
    case 800004001:
        { void *r = _ZN10CRaceVoice3GetEv(); _ZN10CRaceVoice9PlayEventEi(r, 10); } return;
    case 800004002:
        { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 14); } return;
    case 100001010:
    default:
        break;
    }
    { void *r = _ZN10CMenuVoice3GetEv(); _ZN10CMenuVoice9PlayEventEi(r, 1); }
}
/* @implements 0x074430 us ResultMenuDrawItem
   WHAT IT DOES: draws one text item of the result menu's movie: the course's and tour's names, the race number, lap
   times and speeds, the best lap and record marks, and the wireless race's table of names and times. Returns 1
   when it drew the item itself or the item is to stay blank, 0 when the movie is to draw it.
   HOW: the item's name ends in its text id. Ids above 99999999 are single lines that scroll sideways when they
   are wider than 480 pixels, moved faster or backwards with the pad; the others go through a switch. One t holds
   the value each case works on, and the owner pointer is read again at every use. Texts with numbers in
   them have the numbers set first, then the text is drawn here or left to the movie.
   WAITS: no
   entry: self, the item's name, its place, four text scale and colour values; exit: 0 or 1 */

extern char kFmtD[]; /* "%d" */
extern char kFmt03d[]; /* "%03d" */
extern char kFmt02d[]; /* "%02d" */
extern char kFmtMinSecMs[]; /* "%02d:%02d.%03d" */
extern char kFmtPlusMinSecMs[]; /* "+%02d:%02d.%03d" */
extern char kFmtPlusSecMs[]; /* "+%02d.%03d" */
extern float g_menuScrollStep;
extern unsigned int g_padReader;
int sprintf(char *, const char *, ...);
void *SwgMovieGetTextDrawer(void *);
void SwgSetTextRef(void *, int, int);
void SwgSetText(void *, int, char *, int);
int SwgMeasureText(void *, int, int);
void *SwgDrawText(void *, int, int, float, float, float, float, int, int, void *);
void *SwgDrawTextCentred(void *, int, int, float, float, float, float, int, int, void *);
int SwgDrawTextScrollingLine(void *, int, int, float, float, float, float, int, int, int, int, void *, void *);
void DrawKanaProportionalNoAlign(void *, int, int, float, float, float, float, int, void *);
int TourSecondLineTextId(int);
int TourFirstLineTextId(int);
int ConvertSpeed(int);
void ResetStyle(void *);
void SetTextures(void *, void *);
void SelectFirstGlyphSet(void *, int);

/* one row of a wireless race's table */
struct Menu04Result {
    int player;
    int car;
    int time;
    int movieAnswer;
    char name[12];
};
struct Menu04ResultMenu {
    char pad0[4];
    char movie[32];
    char pad36[44 - 36];
    char textures[400];
    float scroll;
    int scrollWait;
    bool scrolling;
    char pad453[880 - 453];
    int recordRow;
    char pad884[892 - 884];
    int place;
    int car;
    int course;
    int tour;
    int race;
    int totalTime;
    int lapTime[6];
    int totalSpeed;
    int lapSpeed[6];
    int recordTime;
    int bestLap;
    bool newRecord;
    char playerName[16];
    char pad993[1000 - 993];
    int customTourMinutes;
    int customTourRaces;
    char pad1008[1020 - 1008];
    bool isClient;
    char pad1021[1048 - 1021];
    Menu04Result row[8];
    unsigned char tourRaces[48];
    char pad1320[1368 - 1320];
    unsigned char tourCarLevel[48];
    unsigned char tourCourse[48][10];
    char pad1896[3277 - 1896];
    unsigned char carClass[60];
    char pad3337[4356 - 3337];
    int wirelessCourse;
};
#undef OWNER
/* the menu that owns this sub-object */
#define OWNER at<Menu04ResultMenu *>(self, 12)
/* a text in the item's own place and colours, and one in plain white */
#define DRAW_ITEM(id) SwgDrawText(text, (int)x, (int)y, xa, xb, xc, xd, (id), 480, OWNER->textures)
#define DRAW_ITEM_CENTRED(id) SwgDrawTextCentred(text, (int)x, (int)y, xa, xb, xc, xd, (id), 480, OWNER->textures)
#define DRAW_PLAIN(id) SwgDrawText(text, (int)x, (int)y, 1.0f, 0.0f, 0.0f, 1.0f, (id), 480, OWNER->textures)
#define DRAW_PLAIN_CENTRED(id) \
    SwgDrawTextCentred(text, (int)x, (int)y, 1.0f, 0.0f, 0.0f, 1.0f, (id), 480, OWNER->textures)

/* sets t (ms) as three texts: thousandths, seconds, minutes */
#define SET_TIME_TEXTS { \
    int sec = t / 1000; \
    sprintf(buf, kFmt03d, t % 1000); \
    SwgSetText(text, 2, buf, 0); \
    t = sec; \
    int min = t / 60; \
    sprintf(buf, kFmt02d, t % 60); \
    SwgSetText(text, 1, buf, 0); \
    sprintf(buf, kFmt02d, min); \
    SwgSetText(text, 0, buf, 0); }

int ResultMenuDrawItem(void *self, char *name, float x, float y, float xa, float xb, float xc, float xd)
{
    char buf[256];
    char style[16];
    int t;
    ResetStyle(style);
    SelectFirstGlyphSet(style, 0);
    SetTextures(style, OWNER->textures);
    void *text = SwgMovieGetTextDrawer(OWNER->movie);
    int id = atoi(name + 4);
    if (id > 99999999) {
        OWNER->scrolling = true;
        if (SwgMeasureText(text, id, 480) < 480)
            return 0;
        if (OWNER->scrollWait > 120) {
            if (g_padReader & 0x100)
                OWNER->scroll += g_menuScrollStep;
            else if (g_padReader & 0x200)
                OWNER->scroll -= g_menuScrollStep + g_menuScrollStep;
            else
                OWNER->scroll -= g_menuScrollStep;
        } else
            OWNER->scrollWait = OWNER->scrollWait + 1;
        SwgDrawTextScrollingLine(text, (int)x, (int)y, xa, xb, xc, xd, id, 0, 480, 150, OWNER->textures, &OWNER->scroll);
        return 1;
    }
    switch (id) {
    case 3001008: /* the course, without its direction */
        t = OWNER->course;
        if (t >= 25)
            t -= 24;
        t += 13001000;
        SwgSetTextRef(text, 0, t);
        return 0;
    case 5005004: /* the tour's name; a custom tour (255) has none */
        if (OWNER->tour == 255)
            return 1;
        t = TourFirstLineTextId(OWNER->tour);
        SwgSetTextRef(text, 0, t);
        return 0;
    case 5005005:
        t = OWNER->tour;
        if (t != 255) {
            t = TourSecondLineTextId(t);
            SwgSetTextRef(text, 0, t);
            return 0;
        }
        sprintf(buf, kFmtD, OWNER->customTourMinutes);
        SwgSetText(text, 0, buf, 0);
        DRAW_ITEM(15001041);
        return 1;
    case 5005009: /* the car level of the tour */
        if (OWNER->tour == 255)
            return 1;
        t = OWNER->tourCarLevel[OWNER->tour];
        t += 14004004;
        SwgSetTextRef(text, 0, t);
        return 0;
    case 5005013: /* the race's course, then "race n" or "final race" */
        if (OWNER->tour != 255) {
            t = OWNER->tourCourse[OWNER->tour][OWNER->race];
            t += 13002000;
            SwgSetTextRef(text, 0, t);
            t = OWNER->race;
            t += 5005011;
            if (OWNER->race == 1)
                t = 5005006;
            if (OWNER->race == OWNER->tourRaces[OWNER->tour])
                t = 9001006;
            DRAW_ITEM(t);
            return 1;
        } else {
            t = OWNER->course;
            t += 13002000;
            SwgSetTextRef(text, 0, t);
            t = OWNER->race;
            t += 5005011;
            if (OWNER->race == 1)
                t = 5005006;
            if ((unsigned)OWNER->race >= 7)
                t = OWNER->race + 9001045;
            if (OWNER->customTourRaces == OWNER->race)
                t = 9001006;
            DRAW_ITEM(t);
            return 1;
        }
    case 9001005:
        t = OWNER->race;
        if (t == OWNER->tourRaces[OWNER->tour]) {
            DRAW_ITEM(9001006);
            return 1;
        }
        sprintf(buf, kFmtD, t);
        SwgSetText(text, 0, buf, 0);
        return 0;
    case 9001009: /* the place; the duels (tours 19 to 21) have a winner and a loser */
        t = OWNER->place;
        if ((unsigned)(OWNER->tour - 19) < 3) {
            if (t == 1)
                DRAW_ITEM_CENTRED(9001007);
            else
                DRAW_ITEM_CENTRED(9001008);
            return 1;
        }
        t += id;
        SwgSetTextRef(text, 0, t);
        return 0;
    case 9001034:
    case 9001035:
    case 9001036:
    case 9001037:
        break;
    case 9001039: /* the car, with its class */
        t = OWNER->carClass[OWNER->car];
        t += 14004004;
        SwgSetTextRef(text, 0, t);
        t = OWNER->car;
        t += 14002000;
        SwgSetTextRef(text, 1, t);
        return 0;
    case 9001040: /* the mark of the best lap */
    case 9001041:
    case 9001042:
        t = id - 9001039;
        if (OWNER->bestLap != t)
            return 0;
        DRAW_PLAIN(id);
        return 1;
    case 9001043: /* the mark of a new record */
        if (OWNER->newRecord) {
            DRAW_PLAIN(9001043);
            return 1;
        }
        break;
    case 9001044: /* the lap times, and the total in the last row */
    case 9001045:
    case 9001046:
    case 9001047:
        t = id - 9001044;
        if (t == 3) {
            if (OWNER->recordRow == t) {
                t = OWNER->recordTime;
                SET_TIME_TEXTS
                SwgDrawText(text, 196, 136, 0.0f, 0.0f, 0.0f, 1.0f, 9001070, 240, OWNER->textures);
                SwgDrawText(text, 308, 136, 0.0f, 0.0f, 0.0f, 1.0f, id, 240, OWNER->textures);
            }
            t = OWNER->totalTime;
        } else
            t = OWNER->lapTime[t];
        if (t == 0) {
            DRAW_ITEM(9001028);
            return 1;
        }
        SET_TIME_TEXTS
        t = id - 9001043;
        if (OWNER->bestLap == t || (t == 4 && OWNER->newRecord)) {
            DRAW_PLAIN(id);
            return 1;
        }
        return 0;
    case 9001048: /* the speeds, in the same rows */
    case 9001049:
    case 9001050:
    case 9001051:
        t = id - 9001048;
        if (t == 3)
            t = OWNER->totalSpeed;
        else
            t = OWNER->lapSpeed[t];
        if (t == 0) {
            DRAW_ITEM(9001030);
            return 1;
        }
        t = ConvertSpeed(t);
        {
            int whole = t / 1000;
            sprintf(buf, kFmt03d, t % 1000);
            SwgSetText(text, 1, buf, 0);
            sprintf(buf, kFmt03d, whole);
            SwgSetText(text, 0, buf, 0);
        }
        t = id - 9001047;
        if (OWNER->bestLap == t || (t == 4 && OWNER->newRecord)) {
            DRAW_PLAIN(id);
            return 1;
        }
        return 0;
    case 9002020: /* the wireless race's table: the player's mark */
    case 9002021:
    case 9002022:
    case 9002023:
    case 9002024:
    case 9002025:
    case 9002026:
    case 9002027:
        t = id - 9002020;
        if (!OWNER->row[t].name[0])
            return 1;
        t = OWNER->row[t].player;
        t += 9002003;
        SwgSetTextRef(text, 0, t);
        return 0;
    case 9002028: /* the names */
    case 9002029:
    case 9002030:
    case 9002031:
    case 9002032:
    case 9002033:
    case 9002034:
    case 9002035:
        t = id - 9002028;
        if (OWNER->row[t].name[0])
            DrawKanaProportionalNoAlign(style, (int)x, (int)y, xa, xb, xc, xd, 0, OWNER->row[t].name);
        return 1;
    case 9002036: /* the winner's time, and how far the others were behind */
    case 9002037:
    case 9002038:
    case 9002039:
    case 9002040:
    case 9002041:
    case 9002042:
    case 9002043:
        t = id - 9002036;
        if (!OWNER->row[t].name[0])
            return 1;
        if (t == 0) {
            t = OWNER->row[0].time;
            if (t == 0) {
                SwgSetTextRef(text, 0, 9001028);
                return 0;
            }
            int ms = t % 1000;
            t = t / 1000;
            int sec = t % 60;
            int min = t / 60;
            sprintf(buf, kFmtMinSecMs, min, sec, ms);
        } else {
            t = OWNER->row[t].time;
            if (t == 0) {
                SwgSetTextRef(text, 0, 9001028);
                return 0;
            }
            int ms = t % 1000;
            t = t / 1000;
            int sec = t % 60;
            int min = t / 60;
            if (min > 0)
                sprintf(buf, kFmtPlusMinSecMs, min, sec, ms);
            else
                sprintf(buf, kFmtPlusSecMs, sec, ms);
        }
        DrawKanaProportionalNoAlign(style, (int)x, (int)y, xa, xb, xc, xd, 0, buf);
        return 1;
    case 9002050: /* the wireless race's course */
        t = OWNER->wirelessCourse + 13002000;
        SwgSetTextRef(text, 0, t);
        if (OWNER->isClient)
            DRAW_PLAIN_CENTRED(9002050);
        else
            DRAW_PLAIN_CENTRED(9002051);
        return 1;
    case 9004033:
        SwgSetText(text, 0, OWNER->playerName, 0);
        return 0;
    }
    return 0;
}
}
}

/* ---- menuG ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 119 fragment by worker menuG. */
namespace menuG {

template <typename T>
inline T &at(void *p, unsigned int off)
{
    return *(T *)((char *)p + off);
}
inline void *operator new(unsigned int, void *p) { return p; }

extern "C" {
int ResetWirelessMenuState(void *);
void _ZN8CMenuBgm4StopEv(void *);
extern char g_menuBgm[];
extern unsigned int g_padReader;
extern double kKmPerMileDouble;

struct SlotRow {
    unsigned char slot[10];
};
/* the menu object that owns the sub-object, as far as the query and command switches use it */
struct IndexStack {
    int count;
    int item[6];
};
struct MenuOwner {
    char pad0[868];
    int wonTour;
    IndexStack newCourses; /* newly met +2296 entries */
    IndexStack newTours; /* +3704 thresholds passed */
    IndexStack newCars; /* newly met +2236 entries */
    char pad956[1352 - 956];
    unsigned char tourWinShown[48];
    bool carUnlockShown[60]; /* +2236 entry already shown */
    bool courseUnlockShown[26]; /* +2296 entry already shown */
    bool distancePrizeShown[8];  /* distance prize already shown */
    char pad1494[2176 - 1494];
    unsigned char tourProgress[60];
    unsigned char carUnlocked[60];
    unsigned char courseUnlocked[40];
    int cp;
    char pad2340[3656 - 2340];
    unsigned char tourRaces[48];
    unsigned char tourQualifyCP[48];
    unsigned char tourCarLevel[48];
    SlotRow tourCourse[48];
    unsigned char tourPrize[48];
    unsigned char tourPrizeType[48];
    unsigned char tourCount;
    unsigned char tourType[5660 - 4377];
    unsigned char courseCount;
    char pad5661[7252 - 5661];
    int distancePrizeCount;
    int distancePrizeItem[10];
};
#undef OWNER
#define OWNER at<MenuOwner *>(self, 12)
#define F(T, o) at<T>(OWNER, o)

/* @implements 0x06cfec us MainMenuAnswerQuery
   WHAT IT DOES: answers a question of the main menu's movie about the menu: the mode, car, course, tour and race
   chosen, the volumes, what a tour just won has brought (its prize, courses, tours and cars newly open, points
   and distance reached), and the replies of the wireless screens. Questions it does not know give 0.
   HOW: a switch over the question number (1 to 250), each arm returning by itself. Asking whether something
   happened clears its flag. Lists are asked for in two steps: one question fills the list and marks its entries as
   shown, the next takes the last entry off it each time. One i serves the loops; the owner pointer is read
   again at each use. The tour progress sits in a record of its own at +2168: counted from the record, the
   array's address is formed in two steps, and only then does the loop of question 7 walk a stepped pointer.
   The distances of question 30 are a local table with its values: they are read only for the compiler, so the
   stores that follow do not wait for their loads, and the miles go straight into the product.
   WAITS: no
   entry: self, the question; exit: the answer */
struct Menu01List {
    int count;
    int item[6];
};
struct Menu01PrizeList {
    int count;
    int item[10];
};
struct Menu01Record {
    void *vtable;
    int type;
    unsigned char tourProgress[48];
};
struct Menu01State {
    char pad0[453];
    bool eventPending;
    char pad454[532 - 454];
    int carShowIndex;
    char pad536[864 - 536];
    bool carShowDone;
    unsigned char carShowWaiting;
    bool openedAtRrm500;
    char pad867[868 - 867];
    int wonTour;
    Menu01List newCourses;
    Menu01List newTours;
    Menu01List newCars;
    char pad956[1224 - 956];
    int mode;
    int car;
    int course;
    char pad1236[1240 - 1236];
    int tour;
    char pad1244[1348 - 1244];
    int customTourMinutes;
    unsigned char tourWinShown[48];
    bool carUnlockShown[60];
    bool courseUnlockShown[26];
    bool distancePrizeShown[10];
    char pad1496[1504 - 1496];
    bool query12Answered;
    bool gameCompleted;
    bool showGhost;
    char pad1507[1516 - 1507];
    int volume1;
    int volume0;
    int volume2;
    char pad1528[1536 - 1528];
    bool autoSave;
    bool titleMenuFlag;
    char pad1538[1584 - 1538];
    int padLayout;
    int query11Answer;
    char pad1592[2164 - 1592];
    bool dataPresent;
    char pad2165[2168 - 2165];
    Menu01Record record; /* +2168 */
    char pad2224[2228 - 2224];
    float distanceMiles;
    char pad2232[2236 - 2232];
    bool carUnlocked[60];
    bool courseUnlocked[26];
    char pad2322[2336 - 2322];
    int cp;
    char pad2340[2352 - 2340];
    int track;
    bool linkUsable;
    bool linkReported;
    char pad2358[2372 - 2358];
    bool joinReply;
    char pad2373[2376 - 2373];
    int raceRow;
    bool racePermitted;
    char pad2381[2388 - 2381];
    bool sessionClosed;
    char pad2389[3636 - 2389];
    bool carShowStarted;
    char pad3637[3656 - 3637];
    unsigned char tourRaces[48];
    unsigned char tourQualifyCP[48];
    unsigned char tourCarLevel[48];
    char pad3800[4280 - 3800];
    unsigned char tourPrize[48];
    unsigned char tourPrizeType[48];
    unsigned char tourCount;
    unsigned char tourType[48];
    char pad4425[5660 - 4425];
    unsigned char courseCount;
    char pad5661[6624 - 5661];
    unsigned char carCount;
    char pad6625[6732 - 6625];
    unsigned char minQualifyCP[3];
    char pad6735[7244 - 6735];
    int disc;
    char pad7248[7252 - 7248];
    Menu01PrizeList distancePrizes;
    char pad7296[7304 - 7296];
    int consolesFound;
    char pad7308[7476 - 7308];
    int racersListed;
    char pad7480[7500 - 7480];
    int *raceCarLevel;
    char pad7504[7508 - 7504];
    int keyboardResult;
    char pad7512[7516 - 7512];
    int carLevel;
    char pad7520[7524 - 7520];
    unsigned char miniGameRunning;
};
#undef OWNER
/* the menu that owns this sub-object */
#define OWNER at<Menu01State *>(self, 12)
int MainMenuAnswerQuery(void *self, unsigned int query)
{
    int reached[8];
    int i;
    switch (query) {
    case 1:
        return OWNER->dataPresent;
    case 2: {
        int result = OWNER->keyboardResult;
        if (!result)
            return 0;
        OWNER->keyboardResult = 0;
        return result;
    }
    case 3:
        return OWNER->mode;
    case 4:
        return OWNER->titleMenuFlag;
    case 7: /* every tour is won */
        if (!OWNER->wonTour)
            return 0;
        for (i = 1; i < OWNER->tourCount; i++)
            if (OWNER->record.tourProgress[i] != 10)
                return 0;
        return 1;
    case 8:
        return 1;
    case 9: /* a custom tour is set up */
        if (OWNER->tour == 255 && OWNER->customTourMinutes)
            return 1;
        return 0;
    case 11:
        return OWNER->query11Answer;
    case 12:
        if (OWNER->query12Answered)
            return 1;
        OWNER->query12Answered = true;
        return 0;
    case 13:
        if (!OWNER->openedAtRrm500)
            return 0;
        OWNER->openedAtRrm500 = false;
        return 1;
    case 14: /* the first tour won whose win has not been shown */
        OWNER->wonTour = 0;
        for (i = 1; i < OWNER->tourCount; i++) {
            if (OWNER->record.tourProgress[i] == 10 && !OWNER->tourWinShown[i]) {
                OWNER->tourWinShown[i] = 1;
                break;
            }
        }
        if (i == OWNER->tourCount)
            return 0;
        OWNER->wonTour = i;
        return i;
    case 15: /* the type of the tour won, when every tour of that type is */
        if (!OWNER->wonTour)
            return 0;
        for (i = 1; i < OWNER->tourCount; i++)
            if (OWNER->tourType[OWNER->wonTour] == OWNER->tourType[i] && OWNER->record.tourProgress[i] != 10)
                return 0;
        return OWNER->tourType[OWNER->wonTour];
    case 16:
        return OWNER->tourPrizeType[OWNER->wonTour] == 1;
    case 17:
        if (OWNER->tourPrizeType[OWNER->wonTour] != 1)
            return 0;
        return OWNER->tourPrize[OWNER->wonTour];
    case 18:
        return OWNER->tourPrizeType[OWNER->wonTour] == 2;
    case 19:
        if (OWNER->tourPrizeType[OWNER->wonTour] != 2)
            return 0;
        return OWNER->tourPrize[OWNER->wonTour];
    case 20:
        return OWNER->tourPrizeType[OWNER->wonTour] == 3;
    case 21:
        if (OWNER->tourPrizeType[OWNER->wonTour] != 3)
            return 0;
        return OWNER->tourPrize[OWNER->wonTour];
    case 22:
        return OWNER->tourPrizeType[OWNER->wonTour] == 4;
    case 23:
        if (OWNER->tourPrizeType[OWNER->wonTour] != 4)
            return 1;
        return OWNER->tourPrize[OWNER->wonTour];
    case 24: /* list the courses newly open */
        if (!OWNER->wonTour)
            return 0;
        OWNER->newCourses.count = 0;
        __builtin_memset(OWNER->newCourses.item, 0, sizeof OWNER->newCourses.item);
        for (i = 1; i < OWNER->courseCount; i++) {
            if (OWNER->courseUnlocked[i] && !OWNER->courseUnlockShown[i]) {
                OWNER->courseUnlockShown[i] = true;
                OWNER->newCourses.item[OWNER->newCourses.count++] = i;
            }
        }
        return OWNER->newCourses.count;
    case 25:
        if (!OWNER->wonTour)
            return 0;
        if (OWNER->newCourses.count <= 0)
            return 0;
        return OWNER->newCourses.item[--OWNER->newCourses.count];
    case 26: { /* the points of the tour won opened the second or third tour type */
        if (!OWNER->wonTour)
            return 0;
        int before = OWNER->cp - OWNER->tourRaces[OWNER->wonTour];
        if (before < OWNER->minQualifyCP[0] && OWNER->cp >= OWNER->minQualifyCP[0])
            return 1;
        if (before < OWNER->minQualifyCP[1] && OWNER->cp >= OWNER->minQualifyCP[1])
            return 1;
        return 0;
    }
    case 27: { /* which tour type they opened */
        if (!OWNER->wonTour)
            return 0;
        int before = OWNER->cp - OWNER->tourRaces[OWNER->wonTour];
        if (before < OWNER->minQualifyCP[0] && OWNER->cp >= OWNER->minQualifyCP[0])
            return 2;
        if (before < OWNER->minQualifyCP[1] && OWNER->cp >= OWNER->minQualifyCP[1])
            return 3;
        if (before < OWNER->minQualifyCP[2] && OWNER->cp >= OWNER->minQualifyCP[2])
            return 4;
        return 0;
    }
    case 28: { /* list the tours those points opened, the last one first */
        if (!OWNER->wonTour)
            return 0;
        OWNER->newTours.count = 0;
        __builtin_memset(OWNER->newTours.item, 0, sizeof OWNER->newTours.item);
        int before = OWNER->cp - OWNER->tourRaces[OWNER->wonTour];
        for (i = 1; i < OWNER->tourCount; i++) {
            if (before < OWNER->tourQualifyCP[i] && OWNER->cp >= OWNER->tourQualifyCP[i]) {
                reached[OWNER->newTours.count] = i;
                OWNER->newTours.count++;
            }
        }
        int n = OWNER->newTours.count;
        for (i = 0; i < n; i++)
            OWNER->newTours.item[n - 1 - i] = reached[i];
        return 0;
    }
    case 29:
        if (!OWNER->wonTour)
            return 0;
        if (OWNER->newTours.count <= 0)
            return 0;
        return OWNER->newTours.item[--OWNER->newTours.count];
    case 30: { /* list the distances reached that have not been shown */
        int distanceStep[8] = {50, 100, 333, 765, 1000, 1250, 1500, 2000};
        unsigned kilometres = (unsigned)(OWNER->distanceMiles * 1.609344);
        OWNER->distancePrizes.count = 0;
        for (i = 0; i < 10; i++)
            OWNER->distancePrizes.item[i] = 0;
        for (i = 0; i < 8; i++) {
            if (!OWNER->distancePrizeShown[i] && kilometres >= (unsigned)distanceStep[i]) {
                OWNER->distancePrizeShown[i] = true;
                OWNER->distancePrizes.item[OWNER->distancePrizes.count++] = i + 1;
            }
        }
        return OWNER->distancePrizes.count;
    }
    case 31:
        if (OWNER->distancePrizes.count <= 0)
            return 0;
        return OWNER->distancePrizes.item[--OWNER->distancePrizes.count];
    case 32:
        return 0;
    case 33: /* the highest tour type open */
        if (OWNER->cp >= OWNER->minQualifyCP[2])
            return 4;
        if (OWNER->cp >= OWNER->minQualifyCP[1])
            return 3;
        if (OWNER->cp >= OWNER->minQualifyCP[0])
            return 2;
        return 1;
    case 41: { /* the course without its direction: 25 and up are the reversed ones */
        unsigned course = OWNER->course;
        if (course >= 25)
            return course - 24;
        return course;
    }
    case 42:
        return OWNER->car;
    case 43:
        return OWNER->carLevel;
    case 45:
        return OWNER->mode;
    case 47:
        if ((g_padReader & 1) && OWNER->gameCompleted)
            return 1;
        return 0;
    case 48:
        return OWNER->tour;
    case 49:
        return 0;
    case 50:
        return OWNER->tourType[OWNER->tour];
    case 52:
        return OWNER->autoSave;
    case 58:
        return OWNER->padLayout;
    case 59:
        return OWNER->track;
    case 61:
        return OWNER->volume1;
    case 62:
        return OWNER->volume0;
    case 63:
        return OWNER->volume2;
    case 66:
        return !OWNER->miniGameRunning;
    case 68:
        i = OWNER->course;
        if (i >= 25)
            i -= 24;
        return i;
    case 69:
        return OWNER->showGhost;
    case 71: /* list the cars newly open; the music stops while they are shown */
        OWNER->newCars.count = 0;
        OWNER->carShowIndex = 0;
        __builtin_memset(OWNER->newCars.item, 0, sizeof OWNER->newCars.item);
        for (i = 1; i < OWNER->carCount; i++) {
            if (OWNER->carUnlocked[i] && !OWNER->carUnlockShown[i]) {
                OWNER->carUnlockShown[i] = true;
                OWNER->newCars.item[OWNER->newCars.count++] = i;
            }
        }
        if (OWNER->newCars.count)
            _ZN8CMenuBgm4StopEv(g_menuBgm);
        return OWNER->newCars.count;
    case 72:
        return !OWNER->carShowWaiting;
    case 73:
        if (!OWNER->carShowStarted)
            return 1;
        OWNER->carShowStarted = false;
        OWNER->carShowWaiting = false;
        return 0;
    case 5:
    case 74:
    case 77:
    case 78:
    case 79:
        if (!OWNER->eventPending)
            return 0;
        OWNER->eventPending = false;
        return 1;
    case 84: /* the last car is open and has not been shown */
        i = OWNER->carCount - 1;
        if (OWNER->carUnlocked[i] && !OWNER->carUnlockShown[i])
            return 1;
        return 0;
    case 85:
        return OWNER->disc;
    case 86:
        return OWNER->gameCompleted;
    case 87: /* there are more new cars to show */
        OWNER->carShowDone = true;
        if (OWNER->carShowIndex != OWNER->newCars.count)
            return 1;
        OWNER->carShowDone = false;
        return 0;
    case 201:
        ResetWirelessMenuState(OWNER);
        return 0;
    case 202:
        if (!OWNER->joinReply)
            return 0;
        OWNER->joinReply = false;
        return 1;
    case 203:
        return OWNER->racersListed;
    case 204:
        return OWNER->racePermitted;
    case 206:
        return OWNER->joinReply;
    case 207:
        return OWNER->raceCarLevel[OWNER->raceRow];
    case 208:
        return OWNER->consolesFound;
    case 209:
        return OWNER->sessionClosed;
    case 210:
        if (!OWNER->linkReported)
            return 0;
        OWNER->linkReported = false;
        return 1;
    case 211:
        return OWNER->linkUsable;
    case 222:
        return 8;
    case 250:
        return OWNER->tourCarLevel[OWNER->tour];
    }
    return 0;
}

extern int sprintf(char *, const char *, ...);
extern "C" void _ZN6Select17CMainMenuSetData24InitEv(void *);
void SoundSetVolumePercent(void *, int, int);
extern "C" void _Z19FinishStreamChanneli(int);
/* FinishStreamChannel returns a value, which this file leaves unused */
int FinishStreamChannel(int) __asm__("_Z19FinishStreamChanneli");
/* RunSequenceUntilIdle is void in SequenceManager.cpp. 0x06dcb0 matches only when the call returns a
   value (unused); as void 4 of its words differ. */
int Menu01RunSequence(CSequence *) __asm__("_Z20RunSequenceUntilIdleP9CSequence");
void StartMovie(int, int);
void *_Znwj(unsigned);
void EndRollStart(void *, void *) __asm__("_ZN8CEndRoll5StartEP10CMenuLayer");
extern "C" int _Z11GetLanguagev(void *);
void OpenNameKeyboard(void *, int, void *);
extern "C" void _ZN9CCarModel7ReleaseEv(int);
void RallyXStart(int);
void SwgMovieSetVisible(void *, const char *, int);
int RaceMusicMenuForCourse(void *, int);
int MusicTrackNumber(void *, int);
int PickCustomTourCourses(void *, int, int, void *);
extern char kDefaultPlayerNames[];
extern char kFmtPlayerName[];
extern unsigned g_menuRandomSeed;
extern unsigned char g_menuRandomSeeded;
extern unsigned g_menuRandomSeedInit;
extern char g_sound[];
extern int g_movieHasEnded;
extern int g_movieFramesPlayed;
extern char g_sequence[];
extern void *g_movieSubtitleMenu;
extern void *g_menuEndRoll;
extern int g_nameKeyboardTitles[];
extern char kPartRrm307[], kPartR999Underbar[], kPartOptionIconGame[], kPartOptionIconAv[], kPartCours006[], kPartCours005[];
extern char kPartCours004[], kPartCours003[], kPartCours002[], kPartCours001[], kPartMiniLogoPro[], kPartNavi1[];
extern char kPartNavi2[], kPartNavi3[], kPartNavi4[], kPartNavi5[], kPartNavi6[], kPartMiniLogo1[];
extern char kPartNavi7[], kPartNavi0[];

#undef PTR
#define PTR ((void *)at<int>(self, 12))
struct B324 { int w[81]; };

/* @implements 0x06dcb0 us MainMenuHandleEvent
   WHAT IT DOES: carries out a command of the main menu's movie on the menu: stores the mode, tour, race, course, car
   or volume chosen, gives the player a name, plays a movie, asks for another car model, enters a menu screen (99),
   and moves the wireless screens on.
   HOW: a switch over the command (1 to 288); most arms store the value in the menu. A new course, tour or
   race also asks the music menu which list goes with it. Command 99 has a second switch over the screen's number,
   and screen 900 starts Rally X and hides the menu's own parts behind it. The player's name with command
   1 is picked by the menu's random generator, which takes its seed on first use.
   WAITS: no
   entry: self, the command, its value; exit: none */
struct Menu01Options {
    void *vtable;
    int type;
    int volume1;
    int volume0;
    int volume2;
    int gamesPlayed;
    int gamesWon;
    bool autoSave;
    bool titleMenuFlag;
    bool saved15712;
    char playerName[45];
    int padLayout;
    int query11Answer;
    int bodyColour[60];
};
struct Menu01Choices {
    char pad0[4];
    char movie[32];
    bool moviePlaying;
    char pad37[504 - 37];
    bool screen525Entered;
    bool choiceTextsHidden;
    char pad506[512 - 506];
    int carModel;
    char pad516[1204 - 516];
    int carWanted;
    int carRequested;
    int carSelected;
    char pad1216[1224 - 1216];
    int mode;
    int car;
    int course;
    int carColor;
    int tour;
    int race;
    int customCourse[24];
    int customCourseCount;
    int customTourMinutes;
    char pad1352[1500 - 1352];
    int bgmMenuNo;
    char pad1504[1506 - 1504];
    bool showGhost;
    bool nitroEndless;
    Menu01Options options;
    Menu01Options newOptions;
    char pad2156[2168 - 2156];
    char tourData[172];
    char pad2340[2352 - 2340];
    int track;
    char pad2356[2360 - 2356];
    int raceCar;
    int raceRank;
    int raceCourse;
    bool joinReply;
    char pad2373[2376 - 2373];
    int raceRow;
    char pad2380[2384 - 2380];
    int isHost;
    char pad2388[2389 - 2388];
    bool musicChanged;
    char pad2390[2392 - 2390];
    int wirelessState;
    char pad2396[3640 - 2396];
    int result1;
    int result3;
    int result4;
    int newPlayer;
    char pad3656[3752 - 3656];
    unsigned char tourCarLevel[48];
    unsigned char tourCourse[48][10];
    char pad4280[6736 - 4280];
    char music[480];
    char pad7216[7228 - 7216];
    int screen;
    int screenGroup;
    int musicMode;
    char pad7240[7244 - 7240];
    int disc;
    int trackOnDisc;
    char pad7252[7496 - 7252];
    int *rowCar;
    int *rowCarLevel;
    int *rowCourse;
    char pad7508[7512 - 7508];
    bool keyboardOpen;
    bool carModelReady;
    char pad7514[7516 - 7514];
    int carLevel;
    int carNameRow;
    bool miniGameRunning;
    char pad7525[7528 - 7525];
    int moviePlayed;
    unsigned char musicPart;
};
#undef OWNER
/* the menu that owns this sub-object */
#define OWNER at<Menu01Choices *>(self, 12)
#define CUSTOM_CAR_LEVEL at<int>(self, 16)
#define CUSTOM_TOUR_TIME at<int>(self, 20)
#define MODEL_ANGLE at<float>(self, 36)
#define SHOW_PART(part, on) SwgMovieSetVisible(OWNER->movie, part, on)
void MainMenuHandleEvent(void *self, unsigned command, int value)
{
    char names[10][8];
    switch (command) {
    case 1:
        if (value == 0) {
            OWNER->newPlayer = 1;
            __builtin_memcpy(names, kDefaultPlayerNames, sizeof names);
            if (!(bool &)g_menuRandomSeeded) {
                (bool &)g_menuRandomSeeded = true;
                g_menuRandomSeed = g_menuRandomSeedInit;
            }
            g_menuRandomSeed = g_menuRandomSeed * 1664525 + 1013904223;
            int pick = g_menuRandomSeed % 10;
            sprintf(OWNER->newOptions.playerName, kFmtPlayerName, names[pick]);
        } else {
            OWNER->result4 = 2;
            OWNER->newPlayer = 0;
        }
        break;
    case 3:
        OWNER->mode = value;
        break;
    case 5:
        if (value != 0) {
            if (OWNER->newPlayer) {
                _ZN6Select17CMainMenuSetData24InitEv(OWNER->tourData);
                OWNER->options = OWNER->newOptions;
                OWNER->result3 = 1;
                OWNER->result4 = 1;
                OWNER->newPlayer = 0;
            }
        }
        break;
    case 9:
        OWNER->options.autoSave = value != 0;
        break;
    case 15:
        if (value == 0)
            value = 1;
        OWNER->disc = value;
        break;
    case 61:
        OWNER->options.volume1 = value;
        SoundSetVolumePercent(g_sound, 1, value);
        break;
    case 62:
        OWNER->options.volume0 = value;
        SoundSetVolumePercent(g_sound, 0, value);
        break;
    case 63:
        OWNER->options.volume2 = value;
        SoundSetVolumePercent(g_sound, 2, value);
        break;
    case 81: /* play a movie, once the last one has ended */
        if (g_movieHasEnded == 1) {
            Menu01Choices *menu = OWNER;
            g_movieHasEnded = 0;
            g_movieFramesPlayed = 0;
            menu->moviePlayed = value;
            Menu01RunSequence((CSequence *)g_sequence);
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            FinishStreamChannel(0);
            switch (value) {
            case 1:
                OWNER->moviePlaying = true;
                StartMovie(0, 1);
                break;
            case 2:
                OWNER->moviePlaying = true;
                StartMovie(1, 1);
                g_movieSubtitleMenu = OWNER;
                break;
            case 3:
                OWNER->moviePlaying = true;
                StartMovie(13, 1);
                break;
            case 4:
                OWNER->moviePlaying = true;
                StartMovie(9, 1);
                break;
            case 5:
                OWNER->moviePlaying = true;
                StartMovie(8, 1);
                break;
            case 6:
                OWNER->moviePlaying = true;
                StartMovie(7, 1);
                break;
            case 7:
                OWNER->moviePlaying = true;
                StartMovie(10, 1);
                break;
            case 8: /* the staff roll runs over its movie */
                OWNER->moviePlaying = true;
                if (!g_menuEndRoll) {
                    void *endRoll = _Znwj(32);
                    g_menuEndRoll = endRoll;
                    EndRollStart(endRoll, OWNER);
                }
                StartMovie(12, 1);
                break;
            }
        }
        break;
    case 94:
        OWNER->carNameRow = value;
        break;
    case 95: { /* show another car; the model shown is let go when there is none */
        Menu01Choices *menu = OWNER;
        MODEL_ANGLE = 1.570796f;
        int selected = menu->carSelected;
        menu->choiceTextsHidden = false;
        menu->carWanted = value;
        if (selected == value && value != 0) {
            if (selected != 0 && menu->carModelReady)
                break;
        }
        menu->carRequested = menu->carWanted;
        menu->carSelected = value;
        if (value == 0)
            _ZN9CCarModel7ReleaseEv(menu->carModel);
        OWNER->carModelReady = false;
        break;
    }
    case 99: { /* enter a screen */
        Menu01Choices *menu = OWNER;
        menu->screen = value;
        switch (value) {
        case 200:
            menu->screenGroup = 1;
            break;
        case 204: {
            menu->keyboardOpen = true;
            int language = _Z11GetLanguagev(menu);
            OpenNameKeyboard(OWNER, g_nameKeyboardTitles[language], OWNER->newOptions.playerName);
            break;
        }
        case 300:
            menu->screenGroup = 2;
            break;
        case 301:
            menu->screenGroup = 3;
            break;
        case 302:
            menu->screenGroup = 4;
            break;
        case 303:
            menu->screenGroup = 5;
            break;
        case 304:
            menu->screenGroup = 6;
            break;
        case 305:
            menu->screenGroup = 7;
            break;
        case 306:
            menu->screenGroup = 9;
            break;
        case 307:
            menu->screenGroup = 8;
            break;
        case 310: {
            menu->keyboardOpen = true;
            int language = _Z11GetLanguagev(menu);
            OpenNameKeyboard(OWNER, g_nameKeyboardTitles[language], OWNER->options.playerName);
            break;
        }
        case 319:
            menu->result3 = 8;
            break;
        case 521:
            if (menu->screen525Entered)
                menu->result1 = 7;
            menu->carRequested = -1;
            menu->carSelected = 0;
            menu->screen525Entered = false;
            break;
        case 524:
        case 527:
            menu->musicPart = 1;
            menu->musicChanged = false;
            break;
        case 525:
            menu->result1 = 6;
            menu->screen525Entered = true;
            break;
        case 550:
        case 653:
            menu->musicPart = 2;
            break;
        case 560:
            if (menu->musicMode != 3)
                menu->choiceTextsHidden = false;
            break;
        case 555:
            if (menu->musicMode != 3)
                menu->choiceTextsHidden = false;
            menu->musicChanged = false;
            /* and the music as in 662 */
        case 662:
            menu->musicPart = 3;
            break;
        case 801:
            menu->carRequested = -1;
            menu->carSelected = 0;
            menu->musicPart = 1;
            break;
        case 803:
            menu->result3 = 7;
            break;
        case 900:
            RallyXStart(0);
            OWNER->miniGameRunning = true;
            SHOW_PART(kPartRrm307, 1);
            SHOW_PART(kPartR999Underbar, 1);
            SHOW_PART(kPartOptionIconGame, 0);
            SHOW_PART(kPartOptionIconAv, 0);
            SHOW_PART(kPartCours006, 0);
            SHOW_PART(kPartCours005, 0);
            SHOW_PART(kPartCours004, 0);
            SHOW_PART(kPartCours003, 0);
            SHOW_PART(kPartCours002, 0);
            SHOW_PART(kPartCours001, 0);
            SHOW_PART(kPartMiniLogoPro, 0);
            SHOW_PART(kPartNavi1, 0);
            SHOW_PART(kPartNavi2, 0);
            SHOW_PART(kPartNavi3, 0);
            SHOW_PART(kPartNavi4, 0);
            SHOW_PART(kPartNavi5, 0);
            SHOW_PART(kPartNavi6, 0);
            SHOW_PART(kPartMiniLogo1, 0);
            SHOW_PART(kPartNavi7, 0);
            SHOW_PART(kPartNavi0, 0);
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            break;
        }
        break;
    }
    case 100:
        OWNER->tour = value;
        break;
    case 101: { /* the race of the tour */
        Menu01Choices *menu = OWNER;
        int tour = menu->tour;
        menu->race = value;
        menu->carLevel = menu->tourCarLevel[tour];
        if (tour == 21)
            menu->bgmMenuNo = 27;
        else
            menu->bgmMenuNo = RaceMusicMenuForCourse(menu->music, menu->tourCourse[tour][value]);
        break;
    }
    case 102: { /* make up a custom tour of so many minutes */
        CUSTOM_TOUR_TIME = value * 60000;
        Menu01Choices *menu = OWNER;
        menu->customCourseCount = PickCustomTourCourses(menu, CUSTOM_TOUR_TIME, CUSTOM_CAR_LEVEL, menu->customCourse);
        Menu01Choices *chosen = OWNER;
        chosen->customTourMinutes = value;
        int course = chosen->customCourse[0];
        int level = CUSTOM_CAR_LEVEL;
        chosen->tour = 255;
        chosen->carLevel = level;
        chosen->race = 1;
        chosen->bgmMenuNo = RaceMusicMenuForCourse(chosen->music, course);
        break;
    }
    case 103:
        CUSTOM_CAR_LEVEL = value;
        break;
    case 104:
        OWNER->tour = 255;
        OWNER->race = 1;
        break;
    case 105: {
        Menu01Choices *menu = OWNER;
        menu->course = value;
        menu->bgmMenuNo = RaceMusicMenuForCourse(menu->music, value);
        break;
    }
    case 106:
        OWNER->carLevel = value;
        break;
    case 107:
        OWNER->car = value;
        break;
    case 108:
        OWNER->carColor = value;
        break;
    case 109:
        if (value == 0)
            OWNER->showGhost = true;
        else
            OWNER->showGhost = false;
        break;
    case 117:
        OWNER->options.padLayout = value;
        break;
    case 119:
        if (value) {
            OWNER->result3 = 9;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
        }
        break;
    case 120:
        OWNER->options.titleMenuFlag = value != 0;
        break;
    case 121:
        if (value == 1)
            OWNER->result3 = 5;
        else if (value == 2)
            OWNER->result3 = 5;
        else if (value == 3)
            OWNER->result3 = 6;
        else if (value == 4)
            OWNER->result3 = 8;
        break;
    case 123: {
        Menu01Choices *menu = OWNER;
        int mode = menu->musicMode;
        if (mode != 3 && mode != 8)
            menu->choiceTextsHidden = true;
        break;
    }
    case 124:
        OWNER->track = value;
        break;
    case 125: {
        Menu01Choices *menu = OWNER;
        menu->bgmMenuNo = MusicTrackNumber(menu->music, menu->disc);
        break;
    }
    case 126:
        OWNER->nitroEndless = value != 0;
        break;
    case 127:
        OWNER->trackOnDisc = value;
        break;
    case 201:
        OWNER->raceRank = value;
        OWNER->carLevel = value;
        break;
    case 202:
        OWNER->raceCar = value;
        OWNER->wirelessState = 1;
        OWNER->isHost = 0;
        break;
    case 203:
        OWNER->isHost = 1;
        OWNER->wirelessState = 2;
        break;
    case 204:
        OWNER->raceRow = value;
        break;
    case 205: { /* join the race in this row of the list */
        Menu01Choices *menu = OWNER;
        menu->wirelessState = 5;
        menu->raceRow = value;
        menu->carLevel = menu->rowCarLevel[value];
        int course = menu->rowCourse[value];
        menu->course = course;
        menu->raceCar = menu->rowCar[value];
        menu->bgmMenuNo = RaceMusicMenuForCourse(menu->music, course);
        break;
    }
    case 207: {
        Menu01Choices *menu = OWNER;
        menu->joinReply = false;
        if (value)
            menu->wirelessState = 6;
        else
            menu->wirelessState = 7;
        break;
    }
    case 208: {
        Menu01Choices *menu = OWNER;
        menu->raceCourse = value;
        menu->course = value;
        menu->bgmMenuNo = RaceMusicMenuForCourse(menu->music, value);
        break;
    }
    case 209:
        OWNER->wirelessState = 8;
        break;
    case 288:
        OWNER->wirelessState = 9;
        break;
    }
}
#undef PTR
}
}

/* ---- menuI ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* menuI fragment: TU 119 large menu movie function MainMenuDrawItem. */
namespace menuI {
template <class T> inline T &at(void *p, unsigned int off) { return *(T *)((char *)p + off); }
struct Win { int w[4]; };
extern "C" {
int atoi(const char *);
int sprintf(char *, const char *, ...);
void ResetStyle(void *);
void SetTextures(void *, void *);
int SwgMovieGetTextDrawer(void *);
int SwgMeasureText(int, int, int);
int SwgDrawTextScrollingLine(int, int, int, float, float, float, float, int, int, int, int, void *, void *);
void SwgSetTextRef(int, int, int);
void SwgSetText(int, int, const char *, int);
void SwgSetTextSjis(int, int, const char *, int);
void SwgDrawTextCentred(int, int, int, float, float, float, float, int, int, void *);
void SwgDrawText(int, int, int, float, float, float, float, int, int, void *);
void SwgDrawTextScaled(int, int, int, float, float, float, float, float, float, int, int, void *);
int MusicTrackTextId(void *, int, int, int);
int MenuTrackToCourse(int);
int GetSpeedUnitMph(void);
int ConvertSpeed(int);
int TourFirstLineTextId(int);
int TourSecondLineTextId(int);
int TourScrollingLineTextId(int);
void DrawKanaProportionalNoAlign(void *, int, int, float, float, float, float, int, char *);
extern unsigned g_padReader[];
extern signed char g_rallyXAttract;
extern float g_menuScrollStep, kMetresPerMile, kMileThousandths, kRecordMilesLimit, kKmPerMile, kUnitTextScale;
extern char kRecordPointsMax[]; /* "999+" */
extern char kRecordDistanceMax[]; /* "9999K+/9999M" */
extern char kFmtMaxKmMiles[]; /* "9999K+/%04dM" */
extern char kFmtRecordCounts[]; /* "WT%02d.CS%02d.CR/%d/%d/%d/%d/%d/%d.SP.%d.PC%c." */
extern char kFmtRecordTotals[]; /* "WF%s.D%s.C%c." */
extern char kFmtKmMiles[]; /* "%04dK/%04dM" */
extern char kFmt03d[]; /* "%03d" */
extern char kFmtNamePercentPoints[]; /* "%s   %d%%(%d)" */
extern char kFmtNumberName[]; /* "%d %s" */
extern char kFmt02d[]; /* "%02d" */
struct SA { unsigned w; unsigned char b; char z[11]; };
struct SB { unsigned w0, w1, w2; unsigned char b; char z[3]; };
struct T8 { int v[8]; };
extern T8 kDistancePrizeKm;

/* Three of the functions below come earlier in the object than this one and write nothing, so the
   compiler keeps the owner pointer across their calls. */
int MenuTrackToCourse(int) __attribute__((const));
int GetSpeedUnitMph(void) __attribute__((pure));
int ConvertSpeed(int) __attribute__((pure));
int MusicTrackTextId(void *, int, int, int);
extern signed char g_rallyXAttract;

/* @implements 0x06e8c8 us MainMenuDrawItem
   WHAT IT DOES: draws one text item of the main menu's movie. The item's name ends in its text id. Ids above
   99999999 are single lines that scroll sideways when they are wider than 480 pixels, moved faster or backwards
   with the pad; the others show menu text, a tour's name, a speed, a count, or the win record (5001006).
   Returns 1 when it drew the item itself or the item is to stay blank, 0 when the movie is to draw it.
   HOW: atoi on the name past its four letter prefix, then a switch over the ids. One t holds the value being
   shown and one i the loop indexes and row numbers through the whole function; the win record counts in its own
   variables. The owner pointer is read again at every use, and each case makes its own SwgSetTextRef call.
   The ids are decimal in groups of thousands. A label whose arm only breaks leaves no compare when it sits
   at a leaf of the compare tree, but it counts in the tree's balance, which gives how many there are and
   between which ids. Those whose value is not fixed by that are marked "leaf label". With them GCC's
   balancing gives retail's tree node for node.
   The order of the cases: those of the player names (6035018, 6035026, 6054003) come before those of the race rows
   (6035007 and the 6042 ones). The registers an earlier case prefers are handed on to the later ones, and only in
   this order do the row pointers prefer a1, which sends the return value to t2.
   Cases of the second switch that leave the drawing to the movie end in `break` and share the one `return 0` at
   the end. The block of 6042004 then ends in its last call. The text address, which reads the stack pointer, is
   held back by the jump as well as by that call, one more than the line number, so it is loaded first.
   WAITS: no
   entry: self, the item's name, its place, four text scale and colour values; exit: 0 or 1 */
struct ItemSlots {
    unsigned char slot[10];
};
struct PlayerName {
    char c[8];
};
struct Menu02List {
    int count;
    int item[6];
};
struct Menu02PrizeList {
    int count;
    int item[10];
};
struct Menu02Owner {
    char pad0[4];
    char movie[40];
    char textures[444 - 44];
    float scrollX;
    int scrollWait;
    bool scrollLineShown;
    char pad453[505 - 453];
    bool choiceTextsHidden;
    char pad506[868 - 506];
    int wonTour;
    Menu02List newCourses;
    Menu02List newTours;
    char pad928[1204 - 928];
    int shownCar;
    char pad1208[1228 - 1208];
    int car;
    int course;
    int carColor;
    int tour;
    char pad1244[1344 - 1244];
    int customCourseCount;
    int customTourMinutes;
    char pad1352[1400 - 1352];
    bool carUnlockShown[60];
    bool courseUnlockShown[26];
    char pad1486[1500 - 1486];
    int bgmMenuNo;
    char pad1504[1539 - 1504];
    char savedPlayerName[8];
    char playerText1[18];
    char playerText2[1863 - 1565];
    char newPlayerName[2228 - 1863];
    float distanceMiles;
    unsigned points;
    bool carUnlocked[60];
    bool courseUnlocked[26];
    char pad2322[2336 - 2322];
    int cp;
    char pad2340[2352 - 2340];
    int track;
    char pad2356[2364 - 2356];
    int raceRank;
    char pad2368[2376 - 2368];
    int raceRow;
    char pad2380[2389 - 2380];
    bool musicChanged;
    char pad2390[3652 - 2390];
    int newPlayer;
    unsigned char tourRaces[48];
    unsigned char tourQualifyCP[48];
    unsigned char tourCarLevel[48];
    ItemSlots tourCourse[48];
    unsigned char tourPrize[48];
    unsigned char tourPrizeType[48];
    unsigned char tourCount;
    unsigned char tourType[48];
    char pad4425[4620 - 4425];
    unsigned courseLength[26];
    char pad4724[5660 - 4724];
    unsigned char courseCount;
    unsigned char carClass[60];
    unsigned char carMaker[60];
    unsigned char carGrade[60];
    unsigned char carDriftType[60];
    int carTextId[60];
    int carSpeed[60];
    int carNumber[60];
    unsigned char carCount;
    char pad6625[6732 - 6625];
    unsigned char minQualifyCP[3];
    char pad6735[1];
    char music[7236 - 6736];
    int musicMode;
    char pad7240[7244 - 7240];
    int disc;
    int trackOnDisc;
    Menu02PrizeList distancePrizes;
    char pad7296[7308 - 7296];
    PlayerName playerName[8];
    int playerPoints[8];
    int playerRank[8];
    int playerCar[8];
    char pad7468[7480 - 7468];
    char **rowName;
    int *rowPlayers;
    int *rowPercent;
    int *rowPoints;
    int *rowCar;
    int *rowCarLevel;
    int *rowCourse;
    char pad7508[7520 - 7508];
    int carNameRow;
    bool miniGameRunning;
};
/* the part of the menu that answers the movie */
struct MainMenuMovie {
    void *vtable;
    int screen;
    char pad8[4];
    Menu02Owner *owner; /* the menu that owns this sub-object */
    int customCarLevel;
    char pad20[40 - 20];
    int measuredText;
    int lineText;
};
#undef OWNER
#define MOVIE ((MainMenuMovie *)self)
#define OWNER MOVIE->owner
#define DRAW_SPRITE(id) SwgDrawText(h, (int)fx, (int)fy, f2, f3, f4, f5, (id), 480, OWNER->textures)
#define DRAW_CENTRED(id) SwgDrawTextCentred(h, (int)fx, (int)fy, f2, f3, f4, f5, (id), 480, OWNER->textures)
/* selects text t for the scrolling line and starts the scroll again when it changed */
#define SELECT_LINE_TEXT { \
    SwgSetTextRef(h, 0, t); \
    if (t != MOVIE->lineText) { \
        MOVIE->lineText = t; \
        OWNER->scrollWait = 0; \
        OWNER->scrollX = 0.0f; \
    } }
#define PRINT_COURSE_MILES { \
    float miles = (float)OWNER->courseLength[t] / 1609.344f; \
    int whole = (int)miles; \
    int thousandths = (int)((miles - (float)whole) * 1000.0f) % 1000; \
    sprintf(buf, "%d.%03d", whole, thousandths); \
    SwgSetText(h, 0, buf, 0); }
int MainMenuDrawItem(void *self, const char *name, float fx, float fy, float f2, float f3, float f4, float f5)
{
    char buf[256];
    Win w;
    int t, i;
    int mode = 3;
    ResetStyle(&w);
    if (MOVIE->screen == 0)
        mode = 1;
    else if (MOVIE->screen == 20)
        mode = 2;
    SetTextures(&w, OWNER->textures);
    int h = SwgMovieGetTextDrawer(OWNER->movie);
    int n = atoi(name + 4);
    if (n > 99999999) {
        OWNER->scrollLineShown = true;
        switch (n) {
        case 103001009:
            t = OWNER->course + 113003000;
            SELECT_LINE_TEXT
            break;
        case 103002009:
            t = OWNER->carClass[OWNER->car] + 114005000;
            SELECT_LINE_TEXT
            break;
        case 103003012:
            if (OWNER->musicMode == 6) {
                if ((OWNER->shownCar - 1) % 9 >= 3 || OWNER->shownCar == 57) {
                    if (!OWNER->carUnlocked[OWNER->shownCar])
                        return 1;
                    if (!OWNER->carUnlockShown[OWNER->shownCar])
                        return 1;
                }
            }
            t = OWNER->carTextId[OWNER->carNameRow];
            SELECT_LINE_TEXT
            break;
        case 103004007:
            t = OWNER->disc + 117005000;
            if (t == 117005006)
                t = 117005008;
            else if (t == 117005007)
                t = 117005009;
            SELECT_LINE_TEXT
            break;
        case 103004008:
            t = MusicTrackTextId(OWNER->music, OWNER->disc, OWNER->trackOnDisc, 2);
            SELECT_LINE_TEXT
            break;
        case 104010011:
            t = MenuTrackToCourse(OWNER->track);
            if (t == 255)
                t = 104010005;
            else if (t == 0)
                t = 104010003;
            else
                t += 113003000;
            SELECT_LINE_TEXT
            break;
        case 104016001:
            if (g_rallyXAttract) {
                DRAW_SPRITE(104016004);
                return 1;
            }
            break;
        case 105005007:
            t = TourScrollingLineTextId(OWNER->tour);
            SELECT_LINE_TEXT
            break;
        case 105006007: /* leaf label, above 105005007 */
            break;
        }
        int width = SwgMeasureText(h, n, 480);
        if (n != MOVIE->measuredText) {
            MOVIE->measuredText = n;
            OWNER->scrollWait = 0;
            OWNER->scrollX = 0.0f;
        }
        if (width < 480)
            return 0;
        if (g_padReader[3] & 0x100)
            OWNER->scrollWait = 121;
        if (OWNER->scrollWait > 120) {
            if (g_padReader[0] & 0x200)
                OWNER->scrollX += g_menuScrollStep;
            else if (g_padReader[0] & 0x100)
                OWNER->scrollX -= g_menuScrollStep + g_menuScrollStep;
            else
                OWNER->scrollX -= g_menuScrollStep;
        } else
            OWNER->scrollWait = OWNER->scrollWait + 1;
        SwgDrawTextScrollingLine(h, (int)fx, (int)fy, f2, f3, f4, f5, n, 0, 480, 150, OWNER->textures, &OWNER->scrollX);
        return 1;
    }
    if (OWNER->choiceTextsHidden) {
        switch (n) {
        case 3001007 ... 3001008:
        case 3002010 ... 3002016:
        case 3003007 ... 3003009:
        case 3003013:
        case 3005009:
        case 3005015:
        case 5015007:
            return 1;
        }
    }
    if (OWNER->musicChanged) {
        switch (n) {
        case 5005005 ... 5005006:
        case 5005009:
        case 5005013 ... 5005017:
        case 5006001 ... 5006003:
        case 5020001:
        case 15002001:
            return 1;
        }
    }
    if (OWNER->miniGameRunning)
        return 1;
    switch (n) {
    case 2007001:
        SwgSetTextSjis(h, 0, OWNER->newPlayer == 1 ? OWNER->newPlayerName : OWNER->savedPlayerName, 0);
        break;
    case 3001007:
        t = OWNER->course;
        if (t >= 25)
            t -= 24;
        if (GetSpeedUnitMph()) {
            PRINT_COURSE_MILES
            break;
        }
        sprintf(buf, "%d", ConvertSpeed(OWNER->courseLength[t]));
        SwgSetText(h, 0, buf, 0);
        break;
    case 3001008:
    case 6034003:
        t = OWNER->course;
        if (t >= 25)
            t -= 24;
        t += 13001000;
        SwgSetTextRef(h, 0, t);
        break;
    case 3003003:
        if (OWNER->shownCar == 58) {
            DRAW_CENTRED(3003015);
            return 1;
        }
        SwgSetTextRef(h, 0, TourFirstLineTextId(OWNER->carNumber[OWNER->shownCar]));
        SwgSetTextRef(h, 1, TourSecondLineTextId(OWNER->carNumber[OWNER->shownCar]));
        break;
    case 3003007:
        t = OWNER->carClass[OWNER->carNameRow] + 14004004;
        SwgSetTextRef(h, 0, t);
        t = OWNER->carNameRow + 14002000;
        SwgSetTextRef(h, 1, t);
        break;
    case 3003008:
        t = OWNER->carDriftType[OWNER->carNameRow] + 14004001;
        SwgSetTextRef(h, 0, t);
        break;
    case 3003009:
        sprintf(buf, "%d", ConvertSpeed(OWNER->carSpeed[OWNER->carNameRow]));
        SwgSetText(h, 0, buf, 0);
        break;
    case 3003013: /* leaf label, between 3003009 and 3004003; this id is in the first list above */
    case 3004003 ... 3004004:
    case 5005007:
    case 5006015: /* leaf label, between 5006014 and 5007005 */
    case 5007005:
    case 6004008 ... 6004009:
    case 6006001: /* leaf label, between 6004009 and 6013003 */
    case 6013003:
    case 6015001: /* four leaf labels between 6013003 and 6024001 */
    case 6016001:
    case 6017001:
    case 6018001:
    case 6024001:
        break;
    case 3004005:
        t = MusicTrackTextId(OWNER->music, OWNER->disc, OWNER->trackOnDisc, 1);
        if (t == 0)
            return 1;
        SwgSetTextRef(h, 0, t);
        break;
    case 3004006:
        t = OWNER->disc + 17002000;
        SwgSetTextRef(h, 0, t);
        break;
    case 3005008:
        t = TourSecondLineTextId(OWNER->tour);
        SwgSetTextRef(h, 0, t);
        break;
    case 3005009:
        t = OWNER->carColor + n;
        SwgSetTextRef(h, 0, t);
        break;
    case 3005015:
        if (OWNER->bgmMenuNo == 0)
            t = 17003044;
        else if (OWNER->bgmMenuNo == 255)
            t = 17007006;
        else
            t = OWNER->bgmMenuNo + 17003007;
        SwgSetTextRef(h, 0, t);
        break;
    case 4003009:
        return 1;
    case 4003010:
        return 1;
    case 4003011:
        return 1;
    case 4008004:
        t = OWNER->disc + 17001000;
        SwgSetTextRef(h, 0, t);
        break;
    case 4010009:
        t = MenuTrackToCourse(OWNER->track);
        if (t == 0)
            t = 4010002;
        else if (t == 255)
            t = 4010004;
        else
            t += 13001000;
        SwgSetTextRef(h, 0, t);
        break;
    case 4010010:
        t = MenuTrackToCourse(OWNER->track);
        if (t == 0 || t == 255)
            return 1;
        if (GetSpeedUnitMph()) {
            PRINT_COURSE_MILES
            break;
        }
        sprintf(buf, "%d", ConvertSpeed(OWNER->courseLength[t]));
        SwgSetText(h, 0, buf, 0);
        break;
    case 5001003:
    case 5002002:
        SwgSetTextSjis(h, 0, OWNER->savedPlayerName, 0);
        break;
    case 5002001:
        SwgSetTextSjis(h, 0, OWNER->savedPlayerName, 0);
        break;
    case 5001004:
        SwgSetText(h, 0, OWNER->playerText1, 0);
        break;
    case 5001005:
        SwgSetText(h, 0, OWNER->playerText2, 0);
        break;
    case 5001006: {
        int won[7] = {0, 0, 0, 0, 0, 0, 0};
        char points[16] = "999+";
        char distance[16] = "9999K+/9999M";
        int tours = 0, courses = 0;
        int complete = '-', all = '-';
        for (i = 1; i < OWNER->tourCount; i++)
            if (OWNER->cp >= OWNER->tourQualifyCP[i])
                tours++;
        for (i = 1; i < OWNER->courseCount; i++)
            if (OWNER->courseUnlocked[i] && OWNER->courseUnlockShown[i])
                courses++;
        int group = 0;
        for (i = 1; i < OWNER->carCount; i++) {
            if ((i - 1) % 9 == 0 && i != 1)
                group++;
            if (OWNER->carUnlocked[i] && OWNER->carUnlockShown[i])
                won[group]++;
        }
        if (OWNER->carUnlocked[57] && OWNER->carUnlockShown[57])
            complete = '+';
        char *pointsText = points;
        if (OWNER->points < 1000)
            sprintf(pointsText, kFmt03d, OWNER->points);
        if (OWNER->distanceMiles < 10000.0f) {
            int km = (int)(OWNER->distanceMiles * 1.609344f);
            if (km >= 10000)
                sprintf(distance, kFmtMaxKmMiles, (int)OWNER->distanceMiles);
            else
                sprintf(distance, kFmtKmMiles, km, (int)OWNER->distanceMiles);
        }
        int allTours = OWNER->tourCount - 1;
        if (tours == allTours && courses == 24 && won[0] == 9 && won[1] == 9 && won[2] == 9 &&
            won[3] == 9 && won[4] == 9 && won[5] == 9 && won[6] == 4)
            all = '+';
        sprintf(buf, kFmtRecordCounts, tours, courses, won[0], won[1], won[2], won[3], won[4], won[5], won[6], complete);
        DrawKanaProportionalNoAlign(&w, (int)fx, (int)fy, f2, f3, f4, f5, mode, buf);
        sprintf(buf, kFmtRecordTotals, pointsText, distance, all);
        DrawKanaProportionalNoAlign(&w, (int)fx, (int)fy + 10, f2, f3, f4, f5, mode, buf);
        return 1;
    }
    case 5002003:
        if (OWNER->wonTour == 0)
            return 1;
        SwgSetTextRef(h, 0, TourFirstLineTextId(OWNER->wonTour));
        SwgSetTextRef(h, 1, TourSecondLineTextId(OWNER->wonTour));
        break;
    case 5002004:
        if (OWNER->tourType[OWNER->wonTour] >= 4)
            t = 5002027;
        else
            t = OWNER->tourType[OWNER->wonTour] + n;
        SwgSetTextRef(h, 0, t);
        break;
    case 5002009:
        if (OWNER->tourPrizeType[OWNER->wonTour] != 1)
            return 1;
        if (OWNER->tourPrize[OWNER->wonTour] == 58) {
            DRAW_SPRITE(5002024);
            return 1;
        }
        t = OWNER->carClass[OWNER->tourPrize[OWNER->wonTour]] + n;
        SwgSetTextRef(h, 0, t);
        t = OWNER->tourPrize[OWNER->wonTour] + 14001000;
        SwgSetTextRef(h, 1, t);
        break;
    case 5002017:
        t = OWNER->newCourses.item[OWNER->newCourses.count] + 13001000;
        SwgSetTextRef(h, 0, t);
        break;
    case 5002018:
        t = OWNER->tourPrize[OWNER->wonTour] + 18001000;
        SwgSetTextRef(h, 0, t);
        break;
    case 5002019:
        t = OWNER->tourPrize[OWNER->wonTour];
        switch (OWNER->tourPrizeType[OWNER->wonTour]) {
        case 3:
            if (t == 1)
                t = 3;
            else if (t == 3)
                t = 4;
            else if (t == 4)
                t = 1;
            break;
        case 4:
            t += 4;
            break;
        }
        t += 18002000;
        SwgSetTextRef(h, 0, t);
        break;
    case 5002020: {
        if (OWNER->distancePrizes.item[OWNER->distancePrizes.count] <= 0)
            return 1;
        T8 tbl = kDistancePrizeKm;
        t = OWNER->distancePrizes.item[OWNER->distancePrizes.count] - 1;
        SwgSetTextRef(h, 0, tbl.v[t]);
        break;
    }
    case 5002021: {
        if (OWNER->wonTour <= 0)
            return 1;
        int before = OWNER->cp - OWNER->tourRaces[OWNER->wonTour];
        if (before < OWNER->minQualifyCP[1] && OWNER->cp >= OWNER->minQualifyCP[1]) {
            DRAW_CENTRED(5002026);
            return 1;
        }
        if (before < OWNER->minQualifyCP[2] && OWNER->cp >= OWNER->minQualifyCP[2]) {
            DRAW_CENTRED(n + 7);
            return 1;
        }
        break;
    }
    case 5002022: {
        int car = OWNER->newTours.item[OWNER->newTours.count];
        if (car <= 0)
            return 1;
        if (car < 10)
            t = 5002005;
        else if (car < 24)
            t = 5002006;
        else if (car < 40)
            t = 5002007;
        else
            t = 5002027;
        SwgSetTextRef(h, 0, t);
        SwgSetTextRef(h, 1, TourFirstLineTextId(OWNER->newTours.item[OWNER->newTours.count]));
        SwgSetTextRef(h, 2, TourSecondLineTextId(OWNER->newTours.item[OWNER->newTours.count]));
        break;
    }
    case 5002023:
        t = (int)(OWNER->distanceMiles * 1.609344f);
        if (t >= 10000)
            t = 9999;
        sprintf(buf, "%d", ConvertSpeed(t));
        SwgSetText(h, 0, buf, 0);
        break;
    case 5002025:
    case 5006004:
    case 15001041:
    case 15004040:
        t = OWNER->customTourMinutes;
        sprintf(buf, "%d", t);
        SwgSetText(h, 0, buf, 0);
        break;
    case 5005004:
        t = OWNER->tour;
        t = TourFirstLineTextId(t);
        SwgSetTextRef(h, 0, t);
        break;
    case 5005005:
        t = OWNER->tour;
        t = TourSecondLineTextId(t);
        SwgSetTextRef(h, 0, t);
        break;
    case 5005006:
        t = ((ItemSlots *)((char *)OWNER + 3800))[OWNER->tour].slot[1];
        t += 13002000;
        SwgSetTextRef(h, 0, t);
        break;
    case 5005009:
        if (OWNER->tour != 255)
            t = OWNER->tourCarLevel[OWNER->tour];
        else
            t = OWNER->carClass[OWNER->car];
        t += 14004004;
        SwgSetTextRef(h, 0, t);
        break;
    case 5005013 ... 5005017:
        t = n - 5005011;
        t = ((ItemSlots *)((char *)OWNER + 3800))[OWNER->tour].slot[t];
        t += 13002000;
        SwgSetTextRef(h, 0, t);
        break;
    case 5006005:
        t = MOVIE->customCarLevel + 3002001;
        SwgSetTextRef(h, 0, t);
        break;
    case 5006014:
        t = OWNER->customCourseCount;
        sprintf(buf, "%d", t);
        SwgSetText(h, 0, buf, 0);
        break;
    case 5015007:
        if (OWNER->car == 0)
            return 1;
        t = OWNER->car + 14002000;
        SwgSetTextRef(h, 0, t);
        break;
    case 6034002:
        t = OWNER->raceRank + 14004004;
        SwgSetTextRef(h, 0, t);
        break;
    case 6035018 ... 6035025:
        i = n - 6035018;
        if (OWNER->playerName[i].c[0] == 0)
            return 1;
        sprintf(buf, kFmtNumberName, i + 1, OWNER->playerName[i].c);
        DrawKanaProportionalNoAlign(&w, (int)fx, (int)fy, f2, f3, f4, f5, 0, buf);
        return 1;
    case 6035026 ... 6035033:
        i = n - 6035026;
        if (OWNER->playerName[i].c[0] == 0)
            return 1;
        sprintf(buf, "%d", OWNER->playerRank[i]);
        SwgSetText(h, 0, buf, 0);
        t = OWNER->playerPoints[i];
        if (t >= 1000)
            t = 999;
        sprintf(buf, kFmt03d, t);
        SwgSetText(h, 1, buf, 0);
        break;
    case 6054003 ... 6054010:
        i = n - 6054003;
        if (OWNER->playerName[i].c[0] == 0)
            return 1;
        if (OWNER->playerCar[i] == 0) {
            SwgSetTextRef(h, 0, 6054011);
            break;
        }
        t = OWNER->playerCar[i] + 14002000;
        SwgSetTextRef(h, 0, t);
        break;
    case 6035007:
        if (OWNER->rowName == 0)
            return 1;
        if (OWNER->rowPercent == 0)
            return 1;
        if (OWNER->rowPoints == 0)
            return 1;
        t = OWNER->rowPoints[OWNER->raceRow];
        if (t >= 1000)
            t = 999;
        sprintf(buf, kFmtNamePercentPoints, OWNER->rowName[OWNER->raceRow], OWNER->rowPercent[OWNER->raceRow], t);
        DrawKanaProportionalNoAlign(&w, (int)fx, (int)fy, f2, f3, f4, f5, mode, buf);
        return 1;
    case 6042004:
        if (OWNER->rowPlayers == 0)
            return 1;
        sprintf(buf, "%d", OWNER->rowPlayers[OWNER->raceRow]);
        SwgSetText(h, 0, buf, 0);
        sprintf(buf, "%d", 8 - OWNER->rowPlayers[OWNER->raceRow]);
        SwgSetText(h, 1, buf, 0);
        break;
    case 6042007:
        sprintf(buf, kFmt02d, OWNER->raceRow + 1);
        SwgSetText(h, 0, buf, 0);
        break;
    case 6042009:
        if (OWNER->rowCarLevel == 0)
            return 1;
        if (OWNER->rowCar == 0)
            return 1;
        t = OWNER->rowCarLevel[OWNER->raceRow];
        t += 14004004;
        SwgSetTextRef(h, 0, t);
        t = OWNER->rowCar[OWNER->raceRow];
        t += 6042013;
        SwgSetTextRef(h, 1, t);
        break;
    case 6042012:
        if (OWNER->rowCourse == 0)
            return 1;
        t = OWNER->rowCourse[OWNER->raceRow];
        t += 13001000;
        SwgSetTextRef(h, 0, t);
        break;
    case 6061002:
        SwgDrawTextScaled(h, (int)fx, (int)fy, 1.0f, 1.0f, f2, f3, f4, f5, 6061002, 480, OWNER->textures);
        return 1;
    case 17008001 ... 17008006:
        t = OWNER->disc;
        t = n + t * 6 - 4999;
        SwgSetTextRef(h, 0, t);
        break;
    case 17008007:
        SwgSetTextRef(h, 0, 17003045);
        break;
    }
    return 0;
}
}
}

/* ---- menuJ ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* menuJ fragment: TU 119 menu movie scene function MainMenuDrawScene. */
namespace menuJ {
template <class T> inline T &at(void *p, unsigned int off) { return *(T *)((char *)p + off); }
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"
static inline float VSin(float a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvsin.s S401, S400\n\tsv.s S401, %0" VFPU_END
                     : "=m"(r) : "m"(a) : "memory");
    return r;
}
static inline float VCos(float a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvcos.s S401, S400\n\tsv.s S401, %0" VFPU_END
                     : "=m"(r) : "m"(a) : "memory");
    return r;
}
struct V4 { float v[4]; };
struct C8 { float v[8]; };
struct V2 { float x, z; };
struct I9 { int v[9]; };
struct S4 { short v[4]; };
struct Point3 { short x, y, z; };
struct S6 { Point3 p[2]; };

extern "C" {
int sprintf(char *, const char *, ...);
void _ZdlPv(void *);
extern V4 kMenuCarCameraPosition, kMenuCarCameraAngles;
extern I9 kMakerPictureOrder;
extern S4 kMakerPictureUV;
extern S6 kMenuFullScreenRect;
extern char kFmtCarColourOf25[]; /* "%02d/25]" */
extern char kTextOpenBracket[]; /* "[" */
extern char kFmtD[]; /* "%d" */
extern unsigned int g_padPressed;
extern char g_menuBgm[];

extern "C" void _Z13BeginCallListv(void);
extern "C" void _Z11EndCallListv(void);
extern "C" int _Z17NextCallListStartv(void);
extern "C" void _Z13CloseCallListPj(int);
void CarModelSetTexture(void *, int) __asm__("_ZN9CCarModel10SetTextureEi");
void CarModelPlace(void *, void *);
extern "C" void _ZN5CView8SetEuler(void *, float, float, float);
extern "C" void _ZN5CView5Apply(void *);
float TanRational(float);
void GuSpecular(float);
void GuAmbient(int);
void GuEnable(int);
void GuDisable(int);
void GuBlendFunc(int, int, int, int, int);
void GuTexFilter(int, int);
void GuTexWrap(int, int);
void GuTexLevelMode(int, float);
int CarManagerDrawCars(int, int, void *, int) __asm__("_ZN11CCarManager8DrawCarsEiP4ViewPj");
void PaintBody(void *, int, int, int);
int GetLightColourPacked(int) __asm__("_Z20GetLightColourPackedi");
int GetBodyColourRed(int) __asm__("_Z16GetBodyColourRedi");
int GetBodyColourGreen(int) __asm__("_Z18GetBodyColourGreeni");
int GetBodyColourBlue(int) __asm__("_Z17GetBodyColourBluei");
void ResetStyle(void *);
void SetTextures(void *, void *);
void SelectFirstGlyphSet(void *, int);
void DrawKanaProportional(void *, int, int, float, float, float, float, int, char *);
extern "C" void _Z19FinishStreamChanneli(int);
void RcoViewerRestoreScreen(void *);
void RcoViewerFree(void *);
void RcoViewerDraw(void *, float);
float RcoViewerLength(void *);
extern "C" void _Z14StartMenuMusicPvii(void *, int, int);
void *SwgMovieGetTextDrawer(void *);
void SwgSetTextRef(void *, int, int);
void SwgSetText(void *, int, char *, int);
void *SwgDrawText(void *, int, int, float, float, float, float, int, int, void *);
void *SwgDrawTextFading(void *, int, int, float, float, float, float, int, int, void *, float, float);
extern "C" int _Z11GetLanguagev(void);
void *SendTextureToGe(void *, int);
extern "C" void _Z18DrawTexturedRect2DPK5Pos16PK4UV16j(void *, void *, int);
extern "C" void _Z10DrawRect2DPK5Pos16j(void *, int);
int ConvertSpeed(int);
}

static inline void geSetup(float z)
{
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuEnable(5);
    GuDisable(7);
    GuDisable(9);
    GuTexFilter(7, 1);
    GuTexWrap(1, 1);
    GuTexLevelMode(0, z);
    GuDisable(10);
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuDisable(1);
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
}

static inline void rot2(float x, float z, float a, float *o0, float *o2)
{
    *o0 = x * VCos(a) - z * VSin(a);
    *o2 = x * VSin(a) + z * VCos(a);
}

extern "C" {

/* @implements 0x0702cc us MainMenuDrawScene
   WHAT IT DOES: draws the 3D part of a main menu layer. Mode 3 plays the unlock movies one after another: it
   steps the movie's frame, draws its fades, picture, underline and texts, and frees the viewer after the last
   one. The other modes set the light and the camera (60 degrees, 45 for mode 4), turn the chosen car, paint it
   in its colour, or black it out while it is not yet won, and draw it; modes 1 and 5 add the "NN/25]" colour
   counter and step the colour with the pad.
   HOW: the menu is a record reached through self->owner, read again at each use, and its per-car tables are
   arrays of it: index plus owner is formed once and shared by the tables. The text buffer and the text style are
   records of their own, so no other local takes over their stack slots. The black-out is written in both the
   mode 1 and the mode 5 arm.
   The material's colours are an array, with the specular colour in the same record.
   Every rectangle here is one record of two points, so they share a stack slot; the underline's values are given
   at its declaration, which stores the first point's zero first.
   LEFT: nothing seen in the compiler's listing; this form has not been graded yet.
   WAITS: no
   entry: self the layer, mode 0 to 5; exit: nothing */
struct Rgba {
    unsigned char r, g, b, a;
};
struct ModelPalette {
    char pad0[148];
    Rgba tint[3]; /* +148 */
    Rgba body[3]; /* +160 */
};
struct ColourBlock {
    ModelPalette *palette;
    int unusedWord4;
    int variant; /* +8 */
    int lit;     /* +12 */
    char pad16[1612 - 16];
    int body1; /* +1612 */
    int body0; /* +1616 */
};
struct Direction {
    float x, y, z;
};
struct menu03Material {
    int colour[4]; /* 0 and 2 are used */
    int specular;  /* +16 */
};
struct menu03Model {
    C8 place; /* position, then rotation */
    char pad32[288 - 32];
    ColourBlock colour; /* +288 */
    char pad1908[1936 - 1908];
    Direction light; /* +1936 */
    char pad1948[1968 - 1948];
    menu03Material material; /* +1968 */
    char pad1988[2000 - 1988];
    char paint[4]; /* +2000 */
};
struct menu03View {
    V4 position;
    char pad16[288 - 16];
    float matrix[16]; /* +288 */
    char pad352[480 - 352];
    float halfAngle;  /* +480 */
    float aspect;     /* +484 */
    float nearPlane;  /* +488 */
    float farPlane;   /* +492 */
    float cotangent;  /* +496 */
    int widthScale;   /* +500 */
    int scaledWidth;  /* +504 */
    int height;       /* +508 */
    int originX;      /* +512 */
    int originY;      /* +516 */
    float centreX;    /* +520 */
    float centreY;    /* +524 */
};
struct menu03CarPlace {
    int unusedWord0;
    V2 position; /* +4 */
};
struct menu03Menu {
    int vtable;
    char movie[40];          /* +4 */
    char textures[508 - 44]; /* +44 */
    int carList;             /* +508 */
    menu03Model *model;      /* +512 */
    menu03View *view;        /* +516 */
    int reflectionLoaded;
    void *viewer;      /* +524, the running unlock movie */
    float viewerFrame; /* +528 */
    int viewerIndex;   /* +532 */
    char pad536[864 - 536];
    bool viewerDone;    /* +864 */
    bool viewerStopped; /* +865 */
    char pad866[928 - 866];
    int unlockCount; /* +928 */
    int unlocked[6]; /* +932 */
    char pad956[1192 - 956];
    menu03CarPlace *carPlace; /* +1192 */
    char pad1196[1204 - 1196];
    int car; /* +1204 */
    char pad1208[1228 - 1208];
    int otherCar; /* +1228 */
    char pad1232[1400 - 1232];
    bool carShown[60]; /* +1400 */
    char pad1460[1592 - 1460];
    int bodyColour[60]; /* +1592 */
    char pad1832[2236 - 1832];
    unsigned char carWon[60]; /* +2236 */
    char pad2296[2389 - 2296];
    unsigned char musicChanged; /* +2389 */
    char pad2390[2396 - 2390];
    void *pictures[8]; /* +2396 */
    char pad2428[5661 - 2428];
    unsigned char carClass[60]; /* +5661 */
    unsigned char carMaker[60]; /* +5721 */
    unsigned char carPaint[60]; /* +5781 */
    unsigned char carDrift[60]; /* +5841 */
    char pad5901[6144 - 5901];
    int carSpeed[60]; /* +6144 */
    char pad6384[7228 - 6384];
    int screen; /* +7228 */
    int screenGroup;
    int musicMode; /* +7236 */
    char pad7240[7513 - 7240];
    unsigned char sceneShown; /* +7513 */
    char pad7514[7532 - 7514];
    unsigned char tunePart; /* +7532 */
};
struct menu03Layer {
    char pad0[12];
    menu03Menu *owner; /* +12 */
    char pad16[36 - 16];
    float turn; /* +36 */
};
struct menu03Text {
    char c[256];
};
struct menu03TextStyle {
    int *textures;
    int set;
    float sx;
    float sy;
};
void MainMenuDrawScene(menu03Layer *self, int mode)
{
    if (mode == 3) {
        void *viewer = self->owner->viewer;
        if (!viewer)
            return;
        if (self->owner->viewerIndex == self->owner->unlockCount)
            return;
        if (self->owner->viewerFrame == -3.0f) {
            if (self->owner->viewerStopped)
                return;
            self->owner->viewerIndex = self->owner->viewerIndex + 1;
            self->owner->viewerStopped = true;
            _Z19FinishStreamChanneli(0);
            if (self->owner->viewerIndex != self->owner->unlockCount)
                return;
            self->owner->unlockCount = 0;
            self->owner->viewerIndex = 0;
            RcoViewerRestoreScreen(viewer);
            _ZdlPv(viewer);
            self->owner->unlocked[0] = -1;
            self->owner->viewerDone = true;
            self->owner->viewer = 0;
            _Z14StartMenuMusicPvii(g_menuBgm, self->owner->musicMode, self->owner->tunePart);
            return;
        }
        if (self->owner->viewerFrame >= 0.0f) {
            _Z11EndCallListv();
            RcoViewerDraw(viewer, self->owner->viewerFrame);
            _Z13BeginCallListv();
            geSetup(0.0f);
            int car = self->owner->unlocked[self->owner->viewerIndex];
            void *drawer = SwgMovieGetTextDrawer(self->owner->movie);
            if (self->owner->viewerFrame > 360.0f) {
                I9 pictureOfMaker = kMakerPictureOrder;
                int maker = self->owner->carMaker[car];
                int alpha = (int)((self->owner->viewerFrame - 360.0f) * 255.0f / 60.0f);
                if (alpha > 255)
                    alpha = 255;
                S6 r;
                S4 q = kMakerPictureUV;
                r.p[0].x = 0; r.p[0].y = 0; r.p[0].z = 0;
                r.p[1].y = 128; r.p[1].x = 96; r.p[1].z = 0;
                SendTextureToGe(self->owner->pictures[pictureOfMaker.v[maker]], 0);
                _Z18DrawTexturedRect2DPK5Pos16PK4UV16j(&r, &q, (alpha << 24) + 0xffffff);
            }
            if (self->owner->viewerFrame > 360.0f) {
                int width = (int)((self->owner->viewerFrame - 360.0f) * 460.0f / 90.0f);
                if (width > 460)
                    width = 460;
                S6 r = { { { 10, 250, 0 }, { width + 10, 251, 0 } } };
                _Z10DrawRect2DPK5Pos16j(&r, -1);
            }
            GuEnable(9);
            if (_Z11GetLanguagev() == 2 || _Z11GetLanguagev() == 4)
                SwgDrawText(drawer, 390, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x4c6a82, 480, self->owner->textures);
            else
                SwgDrawText(drawer, 420, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x4c6a82, 480, self->owner->textures);
            if (self->owner->viewerFrame > 30.0f) {
                float shown = (float)((double)(self->owner->viewerFrame - 30.0f) * 0.1);
                float alpha = 1.0f;
                if (self->owner->viewerFrame > 240.0f)
                    alpha -= (self->owner->viewerFrame - 240.0f) / 60.0f;
                if (alpha < 0.0f)
                    alpha = 0.0f;
                SwgDrawTextFading(drawer, 50, 70, 1.0f, 1.0f, 1.0f, alpha, 0x4c6a81, 480,
                                  self->owner->textures, shown, 0.2f);
            }
            if (self->owner->viewerFrame > 480.0f) {
                float shown = (float)((double)(self->owner->viewerFrame - 480.0f) * 0.1);
                int text = self->owner->carClass[car] + 0xd5af24;
                SwgSetTextRef(drawer, 0, text);
                text = car + 0xd5a750;
                SwgSetTextRef(drawer, 1, text);
                SwgDrawTextFading(drawer, 12, 226, 1.0f, 1.0f, 1.0f, 1.0f, 0x2dd27f, 480,
                                  self->owner->textures, shown, 0.2f);
            }
            if (self->owner->viewerFrame > 630.0f) {
                float shown = (float)((double)(self->owner->viewerFrame - 630.0f) * 0.1);
                SwgSetTextRef(drawer, 0, self->owner->carDrift[car] + 0xd5af21);
                SwgDrawTextFading(drawer, 12, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x2dd280, 480,
                                  self->owner->textures, shown, 0.2f);
            }
            if (self->owner->viewerFrame > 700.0f) {
                menu03Text text;
                float shown = (float)((double)(self->owner->viewerFrame - 700.0f) * 0.1);
                sprintf(text.c, kFmtD, ConvertSpeed(self->owner->carSpeed[car]));
                SwgSetText(drawer, 0, text.c, 0);
                SwgDrawTextFading(drawer, 150, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x2dd281, 480,
                                  self->owner->textures, shown, 0.2f);
            }
            if (self->owner->viewerFrame < 100.0f) {
                int alpha = (int)(255.0f - self->owner->viewerFrame * 255.0f / 100.0f);
                if (alpha > 255)
                    alpha = 255;
                S6 r = kMenuFullScreenRect;
                _Z10DrawRect2DPK5Pos16j(&r, alpha << 24);
            }
            if (RcoViewerLength(viewer) - 100.0f <= self->owner->viewerFrame) {
                float fadeStart = RcoViewerLength(viewer) - 100.0f;
                int alpha = (int)((self->owner->viewerFrame - fadeStart) * 255.0f / 100.0f);
                if (alpha > 255)
                    alpha = 255;
                S6 r = kMenuFullScreenRect;
                _Z10DrawRect2DPK5Pos16j(&r, alpha << 24);
            }
        } else {
            geSetup(0.0f);
            S6 r = kMenuFullScreenRect;
            _Z10DrawRect2DPK5Pos16j(&r, 0xff000000);
            GuEnable(9);
        }
        self->owner->viewerFrame = self->owner->viewerFrame + 1.0f;
        if ((g_padPressed & 0x6000) && self->owner->viewerFrame > 0.0f)
            self->owner->viewerFrame = RcoViewerLength(viewer);
        if (RcoViewerLength(viewer) <= self->owner->viewerFrame) {
            self->owner->viewerFrame = -6.0f;
            RcoViewerFree(viewer);
        }
        return;
    }

    if (!self->owner->car)
        return;
    if (!self->owner->sceneShown)
        return;
    if (mode == 1) {
        if (self->owner->screen != 555 && self->owner->musicMode == 3 && !self->owner->musicChanged) {
            menu03Menu *menu = self->owner;
            menu->tunePart = 2;
            menu->musicChanged = 1;
        }
    }
    V4 eye = kMenuCarCameraPosition;
    V4 angles = kMenuCarCameraAngles;
    C8 spot;
    spot.v[0] = 0; spot.v[1] = 0; spot.v[2] = 0; spot.v[3] = 0;
    spot.v[4] = 0; spot.v[5] = 0; spot.v[6] = 0; spot.v[7] = 0;
    int carList;
    bool won = true;
    int car = 0;
    float degrees = 60.0f;
    if (mode == 4) {
        eye.v[1] = 1500.0f;
        eye.v[2] = 5680.0f;
        angles.v[0] = -0.2f;
        degrees = 45.0f;
    }
    spot.v[5] = self->turn;
    self->turn += 0.0087266443f;
    menu03View *view = self->owner->view;
    menu03Model *model = self->owner->model;
    menu03Material *material = &model->material;
    carList = self->owner->carList;
    menu03CarPlace *place = self->owner->carPlace;
    _Z11EndCallListv();
    _Z13BeginCallListv();
    GuSpecular(50.0f);
    Direction light;
    light.x = 0.24789f;
    light.y = 0.8369f;
    light.z = -0.488006f;
    Direction *modelLight = &model->light;
    modelLight->x = light.x;
    modelLight->y = light.y;
    modelLight->z = light.z;
    material->colour[2] = 0xaaaaaa;
    model->material.colour[0] = 0xaaaaaa;
    model->material.specular = 0x8c8c8c;
    GuEnable(11);
    GuDisable(12);
    GuDisable(13);
    GuDisable(14);
    GuEnable(10);
    GuAmbient(0xff000000);
    view->position.v[0] = 0;
    view->position.v[1] = 0;
    view->position.v[2] = 0;
    float half = degrees * 3.1415927f / 180.0f * 0.5f;
    view->halfAngle = half;
    float tangent = TanRational(half);
    int width = 480, height = 272;
    view->aspect = 1.7647059f;
    view->nearPlane = 300.0f;
    view->farPlane = 2000000.0f;
    view->originX = 2048;
    view->originY = 2048;
    view->scaledWidth = view->widthScale * width;
    view->height = height;
    view->cotangent = 1.0f / tangent;
    view->centreX = (float)width * 0.5f;
    view->centreY = (float)height * 0.5f;
    view->position = eye;
    _ZN5CView8SetEuler(view, -angles.v[0], -angles.v[1], -angles.v[2]);
    _ZN5CView5Apply(view);
    _Z11EndCallListv();
    CarModelSetTexture(model, 1911);
    switch (mode) {
    case 0:
    case 3:
        break;
    case 1:
        if (!(self->owner->carWon[self->owner->car] && self->owner->carShown[self->owner->car])) {
            _Z13BeginCallListv();
            material->colour[2] = 0;
            model->material.colour[0] = 0;
            model->material.specular = 0;
            _Z11EndCallListv();
            won = false;
            ColourBlock *colour = &model->colour;
            colour->lit = 0;
        }
        car = self->owner->car;
        break;
    case 2:
        car = self->owner->car;
        break;
    case 4:
        car = self->owner->otherCar;
        break;
    case 5:
        if (((self->owner->car - 1) % 9 >= 3 || self->owner->car == 57) &&
            !(self->owner->carWon[self->owner->car] && self->owner->carShown[self->owner->car])) {
            _Z13BeginCallListv();
            material->colour[2] = 0;
            model->material.colour[0] = 0;
            model->material.specular = 0;
            _Z11EndCallListv();
            won = false;
            ColourBlock *colour = &model->colour;
            colour->lit = 0;
        }
        car = self->owner->car;
        break;
    }
    if (place) {
        V2 at = place->position;
        float x = at.x;
        at = place->position;
        float z = at.z;
        rot2(x, z, self->turn * 0.63661977f, &spot.v[0], &spot.v[2]);
    }
    model->place = spot;
    CarModelPlace(model, view->matrix);
    ColourBlock *colour = &model->colour;
    {
        int variant = self->owner->carPaint[self->owner->car];
        if (variant == 3)
            variant = 0;
        colour->variant = variant;
    }
    if (car && won) {
        int variant = self->owner->carPaint[car];
        if (variant == 3)
            variant = 0;
        if (self->owner->bodyColour[car] == 0) {
            ModelPalette *palette = model->colour.palette;
            colour->body0 = colour->body1 =
                palette->body[variant].r | (palette->body[variant].g << 8) | (palette->body[variant].b << 16);
            PaintBody(model->paint, palette->tint[variant].r, palette->tint[variant].g, palette->tint[variant].b);
        } else {
            colour->body0 = colour->body1 = GetLightColourPacked(self->owner->bodyColour[car] - 1);
            int r = GetBodyColourRed(self->owner->bodyColour[car] - 1);
            int g = GetBodyColourGreen(self->owner->bodyColour[car] - 1);
            int b = GetBodyColourBlue(self->owner->bodyColour[car] - 1);
            PaintBody(model->paint, r, g, b);
        }
    }
    {
        int start = _Z17NextCallListStartv();
        _Z13CloseCallListPj(CarManagerDrawCars(carList, 2, view, start));
    }
    _Z13BeginCallListv();
    if (mode == 1 || mode == 5) {
        if (car && won) {
            geSetup(0.0f);
            menu03Text text;
            menu03TextStyle style;
            sprintf(text.c, kFmtCarColourOf25, self->owner->bodyColour[car] + 1);
            ResetStyle(&style);
            SelectFirstGlyphSet(&style, 0);
            SetTextures(&style, self->owner->textures);
            sprintf(text.c, kFmtCarColourOf25, self->owner->bodyColour[car] + 1);
            DrawKanaProportional(&style, 474, 38, 0.0f, 0.0f, 0.0f, 1.0f, 2, text.c);
            DrawKanaProportional(&style, 428, 38, 0.0f, 0.0f, 0.0f, 1.0f, 2, kTextOpenBracket);
            if ((g_padPressed & 1) && self->owner->screen != 551) {
                self->owner->bodyColour[car]++;
                if ((unsigned)self->owner->bodyColour[car] >= 25)
                    self->owner->bodyColour[car] = 0;
            }
        }
    }
}

}
}

/* ---- menuF ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* TU 119 fragment by worker menuF. */
namespace menuF {
template <typename T>
inline T &at(void *p, unsigned int off)
{
    return *(T *)((char *)p + off);
}
struct B4 { signed char c0, c1, c2, c3; };
struct Sub { char b[28]; void *link; };
extern "C" {
extern char g_menuBgm[];
void SwgMovieInit(void *);
void SwgMovieCreate(void *, int, void *, int, int, int, int);
void SwgMovieSetCallback(void *, void *, int);
void PlayMenuMovieSound(void);
int RelocateTextureFile(void *);
extern "C" void _ZN6Select13CMainMenuData4InitEv(void *);
extern "C" void _ZN6Select17CMainMenuSetData24InitEv(void *);
extern "C" void _ZN6Select15COptionMenuData4InitEv(void *);
extern "C" void _ZN6Select15CCarObjMenuData4InitEv(void *);
extern "C" void _Z16InitSaveMenuDataPv(void *);
extern "C" void _ZN6Select18CCarGetObjMenuData4InitEv(void *);
extern "C" void _ZN6Select21CWirelessRaceListData4InitEv(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryListData4InitEv(void *);
void LoadStartMenuRecord(void *);
void FillMusicTextTable(void *);
void _ZN8CMenuBgm4LoadEv(void *);
extern "C" void _Z14StartMenuMusicPvii(void *, int, int);

/* @implements 0x0731a0 us _ZN6Select9CMainMenu5SetupEPvS1_
   The table's first entry is 8 or 16 bytes in: a select of two constants, which if-conversion
   turns into sltiu, sll and addiu with the flag in its own register.
   WHAT IT DOES: initialises the menu object: sets up the sub-object at self+4 (SwgMovieInit), links self+456 and self, sets the 300 slots at self+2396 to -1, loads the packed table at p into those slots (calling RelocateTextureFile on each), registers with SwgMovieCreate and SwgMovieSetCallback, runs the member initialisers (_ZN6Select13CMainMenuData4InitEv, _ZN6Select17CMainMenuSetData24InitEv, _ZN6Select15COptionMenuData4InitEv x2, _ZN6Select15CCarObjMenuData4InitEv, _Z16InitSaveMenuDataPv, _ZN6Select18CCarGetObjMenuData4InitEv, _ZN6Select21CWirelessRaceListData4InitEv, _ZN6Select26CWirelessRaceEntryListData4InitEv, LoadStartMenuRecord, FillMusicTextTable), clears many fields and starts the g_menuBgm object (_ZN8CMenuBgm4LoadEv, _Z14StartMenuMusicPvii). */
void _ZN6Select9CMainMenu5SetupEPvS1_(void *self, int a, char *p)
{
    Sub *sub = (Sub *)((char *)self + 4);
    SwgMovieInit(sub);
    sub->link = (char *)self + 456;
    at<void *>(self, 468) = self;
    struct { B4 h, a, b; } t;
    t.h = *(B4 *)(p + 4);
    unsigned o8 = (*(volatile int *)&t.h & 1) ? 8 : 16;
    int i;
    for (i = 0; i < 300; i++)
        at<int>(self, 2396 + i * 4) = -1;
    i = 0;
    if (*(int *)&t.h > 0) {
    char *q = (char *)(o8 + (unsigned)p);
    do {
        t.a = *(B4 *)q;
        t.b = *(B4 *)(q + 4);
        q += 8;
        char *e = p + *(int *)&t.a;
        at<char *>(self, 2396 + *(int *)&t.b * 4) = e;
        RelocateTextureFile(e);
        i++;
    } while (i < *(int *)&t.h);
    }
    SwgMovieCreate((void *)sub, a, (char *)self + 2396, 0, 0, 0, 0);
    SwgMovieSetCallback((void *)sub, (void *)PlayMenuMovieSound, 0);
    at<int>(self, 7516) = 0;
    at<char>(self, 504) = 0;
    at<char>(self, 2389) = 0;
    _ZN6Select13CMainMenuData4InitEv((char *)self + 1216);
    _ZN6Select17CMainMenuSetData24InitEv((char *)self + 2168);
    _ZN6Select15COptionMenuData4InitEv((char *)self + 1508);
    _ZN6Select15COptionMenuData4InitEv((char *)self + 1832);
    _ZN6Select15CCarObjMenuData4InitEv((char *)self + 1172);
    _Z16InitSaveMenuDataPv((char *)self + 2156);
    _ZN6Select18CCarGetObjMenuData4InitEv((char *)self + 536);
    at<int>(self, 2364) = 1;
    at<int>(self, 2368) = 1;
    at<char>(self, 866) = 0;
    at<char>(self, 36) = 0;
    at<char>(self, 453) = 0;
    at<char>(self, 454) = 0;
    at<char>(self, 7524) = 0;
    at<int>(self, 7508) = 0;
    at<char>(self, 7512) = 0;
    at<char>(self, 7513) = 0;
    at<int>(self, 444) = 0;
    at<int>(self, 448) = 0;
    at<char>(self, 3636) = 0;
    at<int>(self, 3640) = 0;
    at<char>(self, 864) = 0;
    at<int>(self, 3644) = 0;
    at<int>(self, 3648) = 0;
    at<int>(self, 3652) = 0;
    at<char>(self, 2356) = 0;
    at<char>(self, 2357) = 0;
    at<int>(self, 2360) = 0;
    at<char>(self, 2372) = 0;
    at<int>(self, 2376) = 0;
    at<char>(self, 2380) = 0;
    at<char>(self, 2388) = 0;
    at<char>(self, 520) = 0;
    at<int>(self, 2392) = 0;
    _ZN6Select21CWirelessRaceListData4InitEv((char *)self + 7468);
    _ZN6Select26CWirelessRaceEntryListData4InitEv((char *)self + 7296);
    at<int>(self, 7236) = -1;
    at<int>(self, 7232) = 1;
    at<char>(self, 7532) = 1;
    at<char>(self, 7533) = 1;
    at<int>(self, 1204) = 0;
    at<int>(self, 1208) = 0;
    at<int>(self, 1200) = 0;
    at<int>(self, 1212) = 0;
    at<int>(self, 7216) = 0;
    at<int>(self, 7220) = 0;
    at<int>(self, 7224) = 0;
    at<int>(self, 7228) = 0;
    at<int>(self, 7520) = 0;
    LoadStartMenuRecord((char *)self + 3656);
    FillMusicTextTable((char *)self + 6736);
    _ZN8CMenuBgm4LoadEv(g_menuBgm);
    _Z14StartMenuMusicPvii(g_menuBgm, 1, -1);
}
/* @implements 0x071510 us MainMenuConstructBase
   HOW: the view's constants are literals and its stores follow SetScreen in SequenceBase.cpp; the flag at +520 is a
   bool. As a char its store waits for every store into the new view, and self+516 is then written last.
   WHAT IT DOES: constructs a menu object in place: base menu constructor, vtable, the sub-object at +456, ten member objects (_ZN6Select18CCarGetObjMenuDataC1Ev, _ZN6Select15CCarObjMenuDataC1Ev, _ZN6Select13CMainMenuDataC1Ev, _ZN6Select15COptionMenuDataC1Ev x2, _ZN6Select13CSaveMenuDataC1Ev, _ZN6Select17CMainMenuSetData2C1Ev, _ZN6Select16CMusicPlayerDataC1Ev, _ZN6Select26CWirelessRaceEntryListDataC1Ev, _ZN6Select21CWirelessRaceListDataC1Ev), then allocates a 12-byte record, a 2736-byte object and a 576-byte screen-size record (480x272 scaled by kMainMenuBaseViewHalf) into fields 508/512/516 and starts them with CarListAllocate and CarListSet. */

extern "C" void _ZN6Select9CBaseMenuC2Ev(void *);
extern "C" void _ZN6Select9CBaseMenuD2Ev(void *);
extern "C" void _ZN2An7CSwgSubC2Ev(void *);
extern "C" void _ZN2An7CSwgSubD2Ev(void *);
void _ZdlPv(void *);
extern "C" void _ZN6Select18CCarGetObjMenuDataC1Ev(void *);  void _ZN6Select18CCarGetObjMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuDataC1Ev(void *);  void _ZN6Select15CCarObjMenuDataD1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataC1Ev(void *);  void _ZN6Select13CMainMenuDataD1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataC1Ev(void *);  void _ZN6Select15COptionMenuDataD1Ev(void *);
extern "C" void _ZN6Select13CSaveMenuDataC1Ev(void *);  void _ZN6Select13CSaveMenuDataD1Ev(void *);
extern "C" void _ZN6Select17CMainMenuSetData2C1Ev(void *);  void _ZN6Select17CMainMenuSetData2D1Ev(void *);
extern "C" void _ZN6Select16CMusicPlayerDataC1Ev(void *);  void _ZN6Select16CMusicPlayerDataD1Ev(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryListDataC1Ev(void *);  void _ZN6Select26CWirelessRaceEntryListDataD1Ev(void *);
extern "C" void _ZN6Select21CWirelessRaceListDataC1Ev(void *);  void _ZN6Select21CWirelessRaceListDataD1Ev(void *);
void CCarModelC1Ev(void *) throw();
float TanRational(float);
void CarListAllocate(void *, int);
void CarListSet(void *, int, int, int, int);
extern char _ZTVN6Select9CMainMenuE[];
extern char _ZTVN6Select9CMainMenu4CSubE[];

struct XBase {
    char b[456];
    XBase() { _ZN6Select9CBaseMenuC2Ev(this); *(void **)this = (_ZTVN6Select9CMainMenuE + 8); }
    ~XBase() { _ZN6Select9CBaseMenuD2Ev(this); }
};
struct XSub {
    void *vt;
    char b1[20];
    int f24, f28, f32;
    char b2[44];
    XSub() {
        _ZN2An7CSwgSubC2Ev(this);
        *(void **)this = (_ZTVN6Select9CMainMenu4CSubE + 8);
        f32 = 0;
        f28 = 0;
        f24 = 0;
    }
    ~XSub() { *(void **)this = (_ZTVN6Select9CMainMenu4CSubE + 8); _ZN2An7CSwgSubD2Ev(this); }
};
#define XMEM(N, SZ, C, D) struct N { char b[SZ]; N() { C(this); } ~N() { D(this); } };
XMEM(XM1, 636, _ZN6Select18CCarGetObjMenuDataC1Ev, _ZN6Select18CCarGetObjMenuDataD1Ev)
XMEM(XM2, 44, _ZN6Select15CCarObjMenuDataC1Ev, _ZN6Select15CCarObjMenuDataD1Ev)
XMEM(XM3, 292, _ZN6Select13CMainMenuDataC1Ev, _ZN6Select13CMainMenuDataD1Ev)
XMEM(XM4, 324, _ZN6Select15COptionMenuDataC1Ev, _ZN6Select15COptionMenuDataD1Ev)
XMEM(XM5, 324, _ZN6Select15COptionMenuDataC1Ev, _ZN6Select15COptionMenuDataD1Ev)
XMEM(XM6, 12, _ZN6Select13CSaveMenuDataC1Ev, _ZN6Select13CSaveMenuDataD1Ev)
XMEM(XM7, 172, _ZN6Select17CMainMenuSetData2C1Ev, _ZN6Select17CMainMenuSetData2D1Ev)
XMEM(XM8, 4956, _ZN6Select16CMusicPlayerDataC1Ev, _ZN6Select16CMusicPlayerDataD1Ev)
XMEM(XM9, 172, _ZN6Select26CWirelessRaceEntryListDataC1Ev, _ZN6Select26CWirelessRaceEntryListDataD1Ev)
XMEM(XM10, 8, _ZN6Select21CWirelessRaceListDataC1Ev, _ZN6Select21CWirelessRaceListDataD1Ev)
struct X12 { int a, b, c; X12() { a = 0; b = 0; c = 0; } };
struct X2736 { char b[2736]; X2736() { CCarModelC1Ev(this); } };
struct X576 {
    char b[576];
    X576() __attribute__((always_inline));
};
inline X576::X576() {
        at<int>(this, 500) = 1;
        at<int>(this, 0) = 0;
        at<int>(this, 4) = 0;
        at<int>(this, 8) = 0;
        float angle = 1.0471967f;
        float f = angle * 0.5f;
        at<float>(this, 480) = f;
        float r = TanRational(f);
        int w = 480;
        int h = 272;
        at<float>(this, 496) = 1.0f / r;
        at<float>(this, 484) = 1.7647059f;
        at<float>(this, 488) = 300.0f;
        at<float>(this, 492) = 2000000.0f;
        at<int>(this, 512) = 2048;
        at<int>(this, 516) = 2048;
        at<int>(this, 504) = at<int>(this, 500) * w;
        at<int>(this, 508) = h;
        at<float>(this, 528) = 1400.0f;
        at<float>(this, 532) = 1400.0f;
        at<float>(this, 520) = (float)w * 0.5f;
        at<float>(this, 524) = (float)h * 0.5f;
    }
struct XDer : XBase {
    XSub sub;
    XM1 carGetObjData;
    char p1[1172 - 536 - 636];
    XM2 carObjData;
    char p2[1216 - 1172 - 44];
    XM3 mainMenuData;
    char p3[1508 - 1216 - 292];
    XM4 options;
    char p4[1832 - 1508 - 324];
    XM5 newOptions;
    char p5[2156 - 1832 - 324];
    XM6 saveData;
    char p6[2168 - 2156 - 12];
    XM7 setData;
    char p7[2340 - 2168 - 172];
    XM8 musicPlayerData;
    char p8[7296 - 2340 - 4956];
    XM9 entryListData;
    char p9[7468 - 7296 - 172];
    XM10 raceListData;
    void *operator new(unsigned int, void *p) { return p; }
    XDer() __attribute__((always_inline));
};
inline XDer::XDer() {
        X12 *o12 = new X12;
        at<void *>(this, 508) = o12;
        X2736 *o27 = new X2736;
        at<void *>(this, 512) = o27;
        X576 *o57 = new X576;
        at<void *>(this, 516) = o57;
        at<bool>(this, 520) = false;
        CarListAllocate(at<void *>(this, 508), 1);
        CarListSet(at<void *>(this, 508), 0, at<int>(this, 512), 0, 0);
    }


struct Y576 {
    char b[576];
    Y576() __attribute__((always_inline));
};
inline Y576::Y576() {
        at<int>(this, 500) = 1;
        at<int>(this, 0) = 0;
        at<int>(this, 4) = 0;
        at<int>(this, 8) = 0;
        float angle = 1.0471967f;
        float f = angle * 0.5f;
        at<float>(this, 480) = f;
        float r = TanRational(f);
        int w = 480;
        int h = 272;
        at<float>(this, 496) = 1.0f / r;
        at<float>(this, 484) = 1.7647059f;
        at<float>(this, 488) = 300.0f;
        at<float>(this, 492) = 2000000.0f;
        at<int>(this, 512) = 2048;
        at<int>(this, 516) = 2048;
        at<int>(this, 504) = at<int>(this, 500) * w;
        at<int>(this, 508) = h;
        at<float>(this, 528) = 1400.0f;
        at<float>(this, 532) = 1400.0f;
        at<float>(this, 520) = (float)w * 0.5f;
        at<float>(this, 524) = (float)h * 0.5f;
    }
struct YDer : XBase {
    XSub sub;
    XM1 carGetObjData;
    char p1[1172 - 536 - 636];
    XM2 carObjData;
    char p2[1216 - 1172 - 44];
    XM3 mainMenuData;
    char p3[1508 - 1216 - 292];
    XM4 options;
    char p4[1832 - 1508 - 324];
    XM5 newOptions;
    char p5[2156 - 1832 - 324];
    XM6 saveData;
    char p6[2168 - 2156 - 12];
    XM7 setData;
    char p7[2340 - 2168 - 172];
    XM8 musicPlayerData;
    char p8[7296 - 2340 - 4956];
    XM9 entryListData;
    char p9[7468 - 7296 - 172];
    XM10 raceListData;
    void *operator new(unsigned int, void *p) { return p; }
    YDer() __attribute__((always_inline));
};
inline YDer::YDer() {
        X12 *o12 = new X12;
        at<void *>(this, 508) = o12;
        X2736 *o27 = new X2736;
        at<void *>(this, 512) = o27;
        Y576 *o57 = new Y576;
        at<void *>(this, 516) = o57;
        at<bool>(this, 520) = false;
        CarListAllocate(at<void *>(this, 508), 1);
        CarListSet(at<void *>(this, 508), 0, at<int>(this, 512), 0, 0);
    }


void MainMenuConstructBase(void *self) { new (self) XDer; }

/* @implements 0x07183c us MainMenuConstruct
   HOW: the view's constants are literals and its stores follow SetScreen in SequenceBase.cpp; the flag at +520 is a
   bool. As a char its store waits for every store into the new view, and self+516 is then written last.
   WHAT IT DOES: twin of MainMenuConstructBase using the float constants at kMainMenuViewAngle..kMainMenuViewScale: constructs the menu object in place (base, sub-object, ten members, 12-byte record, 2736-byte object, 576-byte screen record) and starts it with CarListAllocate and CarListSet. */
void MainMenuConstruct(void *self) { new (self) YDer; }

extern unsigned char *g_mainLoopJob;
extern float g_menuScrollStep;
extern const float kMenuScrollStepPerFrame;
extern unsigned g_menuRandomSeedInit;
extern union Menu01KeyStep { int value; } g_menuButtonSequenceStep; /* how far the button sequence is */
extern char g_resumedFromSleep;
extern int g_menuButtonSequenceLastPad;
extern int g_padReader;
extern char g_menuDitherOdd[];
extern char g_menuDitherEven[];
void SwgMovieStep(void *);
void SwgMovieSendPad(void *);
void SwgMovieDraw(void *);
extern "C" void _Z13BeginCallListv(void);
extern "C" void _Z11EndCallListv(void);
void GuDisable(int);
void GuEnable(int);
void GuTexWrap(int, int);
void GuSetDither(void *);
int SeBankGetInstance(void) __asm__("_ZN7CSeBank11GetInstanceEv");
int SeBankPlay(int, int) __asm__("_ZN7CSeBank4PlayEi");
#define VT(self, i) ((*(int (***)(void *, ...))(self))[i])

/* @implements 0x06c61c us _ZN6Select9CBaseMenu4StepEv
   WHAT IT DOES: per-frame update of a menu object: returns 1 if it has no sub-object; if the lock byte at +36 is set it calls virtual slot 9 and returns 0. Otherwise, when the global g_mainLoopJob flag is clear it polls the sub-object (SwgMovieStep, SwgMovieSendPad), calls virtual slot 10 with 6 and runs a button-sequence detector (state g_menuButtonSequenceStep advanced by masks 0x80, 0x10, 0x100, 0x20, 0x8000, 0x1000 and finally 0x200, which calls SeBankPlay(SeBankGetInstance(), 10) and sets byte +454). Then, unless locked, it either adds kMenuScrollStepPerFrame to the float g_menuScrollStep or calls virtual slot 14 and, if that returns 0, redraws (_Z13BeginCallListv, GuDisable, GuTexWrap, GuSetDither, SwgMovieDraw, _Z11EndCallListv, GuEnable), calls slot 15 and returns the sub-object word at +16.
   HOW: the lock byte (+36) is a bool. The store that resets the button sequence stays before the second read of the
   lock, the store of g_menuButtonSequenceLastPad does not, so only the sequence step may alias it: it is a union member here, its
   real type is not known. */
int _ZN6Select9CBaseMenu4StepEv(void *self)
{
    char *sub = (char *)self + 4;
    if (at<int>(self, 4) == 0)
        return 1;
    if (at<bool>(self, 36) != 0) {
        ((void (*)(void *))VT(self, 9))(self);
        return 0;
    }
    at<char>(self, 452) = 0;
    if (g_mainLoopJob[12] == 0)
        goto slow;
check:
    if (at<bool>(self, 36) != 0)
        return 0;
    if (g_mainLoopJob[14] != 0) {
        g_menuScrollStep += kMenuScrollStepPerFrame;
        return 0;
    }
    if (VT(self, 14)(self) != 0)
        return 0;
    _Z13BeginCallListv();
    GuDisable(1);
    GuTexWrap(0, 0);
    if (g_menuRandomSeedInit & 1)
        GuSetDither(g_menuDitherOdd);
    else
        GuSetDither(g_menuDitherEven);
    g_menuRandomSeedInit = g_menuRandomSeedInit + 1;
    SwgMovieDraw(sub);
    g_menuScrollStep = kMenuScrollStepPerFrame;
    _Z11EndCallListv();
    GuEnable(1);
    GuTexWrap(1, 1);
    VT(self, 15)(self);
    if (at<unsigned char>(self, 452) == 0) {
        at<int>(self, 444) = 0;
        at<int>(self, 448) = 0;
    }
    g_resumedFromSleep = 0;
    return at<int>(sub, 16);
slow:
    SwgMovieStep(sub);
    SwgMovieSendPad(sub);
    if (VT(self, 10)(self, 6) != 1 || at<unsigned char>(self, 454) != 0) {
        g_menuButtonSequenceStep.value = 0;
        goto check;
    }
    {
        int s3 = g_padReader;
        if ((g_menuButtonSequenceLastPad != s3) & (s3 != 0)) {
            if (g_menuButtonSequenceStep.value == 0 && (s3 & 0x80))
                g_menuButtonSequenceStep.value = 1;
            else if (g_menuButtonSequenceStep.value == 1 && (s3 & 0x10))
                g_menuButtonSequenceStep.value = 2;
            else if (g_menuButtonSequenceStep.value == 2 && (s3 & 0x100))
                g_menuButtonSequenceStep.value = 3;
            else if (g_menuButtonSequenceStep.value == 3 && (s3 & 0x20))
                g_menuButtonSequenceStep.value = 4;
            else if (g_menuButtonSequenceStep.value == 4 && (s3 & 0x8000))
                g_menuButtonSequenceStep.value = 5;
            else if (g_menuButtonSequenceStep.value == 5 && (s3 & 0x1000))
                g_menuButtonSequenceStep.value = 6;
            else if (g_menuButtonSequenceStep.value == 6 && (s3 & 0x200)) {
                g_menuButtonSequenceStep.value = 0;
                SeBankPlay(SeBankGetInstance(), 10);
                at<char>(self, 454) = 1;
            } else
                g_menuButtonSequenceStep.value = 0;
        }
        g_menuButtonSequenceLastPad = s3;
    }
    goto check;
}

extern "C" int _ZNK6Select9CMenuData4TypeEv(void *);
void SwgMovieGotoLabel(void *, const char *, const char *, int);
void SwgMoviePlay(void *, const char *, int);
void _ZN8CMenuBgm4StopEv(void *);
void SetSpeedUnitMph(int);
void _ZN6Select17CMainMenuSetData217ApplyTourProgressEP15StartMenuRecord(void *, void *);
extern "C" void _ZN9CCarModel7ReleaseEv(void *);
void ReleaseTextureArea(int);
void LoadTexturesIntoArea(int, int, int);
void *EnterTextureFile(int, int);
extern "C" void _ZN9CCarModel10SetupModelEPviS0_i(void *, int, int, int, int);
void RcoViewer_ctor(void *) __asm__("_ZN9RcoViewerC1Ev");
void RcoViewerInit(void *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
int FindFileIndex(const void *, const void *);
void StartStreamChannel(int, void *, int);
float SoundGetVolume(void *, int) __asm__("_ZN6CSound9GetVolumeEi");
int SetStreamChannelVolume(int, float);
extern char g_fileTable[];
extern char g_sequence[];
extern char g_sound[];
extern const float kUnlockMovieStartFrame;

struct X1136 { char b[1136]; X1136() { RcoViewer_ctor(this); } };

/* @implements 0x07251c us MainMenuSetSettings
   HOW: the arms of the inner switch return 1 by themselves, the outer ones break to the shared return.
   WHAT IT DOES: loads saved menu state from the record p according to the kind _ZNK6Select9CMenuData4TypeEv(p) reports (4..28): kind 5 copies 292 bytes to self+1216 and, by the mode word at p+280, loads one of the rrm_300/800/500/600 sub-menus and starts the sound state (_Z14StartMenuMusicPvii); kinds 4/11 copy 12 bytes to +2156, 10 copies 324 bytes to +1508 and calls SetSpeedUnitMph, 13 copies 40 bytes to +7468, 16/23/28 copy a byte flag, 19 copies 48 bytes and a float, 20 copies 28 bytes and restarts the menu sound, 25 copies 172 bytes to +7296, 26 copies 328 bytes to +536, creates the 1136-byte sound object if needed, starts it and plays the ATRAC SoundCarGet(Truck/Plane) sound; returns 1 when handled, else 0. */
int MainMenuSetSettings(char *self, char *p)
{
    switch (_ZNK6Select9CMenuData4TypeEv(p)) {
    case 5:
        __builtin_memcpy(self + 1216, p, 292);
        switch (at<int>(p, 280)) {
        case 2:
            at<int>(self, 7232) = 2;
            SwgMovieGotoLabel(self + 4, "_root", "rrm_300", 0);
            SwgMoviePlay(self + 4, "_root", 0);
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 2, -1);
            return 1;
        case 3:
            SwgMovieGotoLabel(self + 4, "_root", "rrm_800", 0);
            SwgMoviePlay(self + 4, "_root", 0);
            at<int>(self, 7232) = 5;
            at<int>(self, 1224) = 3;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 5, -1);
            return 1;
        case 4:
            SwgMovieGotoLabel(self + 4, "_root", "rrm_800", 0);
            SwgMoviePlay(self + 4, "_root", 0);
            at<int>(self, 7232) = 4;
            at<int>(self, 1224) = 2;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 4, -1);
            return 1;
        case 5:
            SwgMovieGotoLabel(self + 4, "_root", "rrm_500", 0);
            SwgMoviePlay(self + 4, "_root", 0);
            at<char>(self, 866) = 1;
            at<int>(self, 7232) = 3;
            at<int>(self, 1224) = 1;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 3, -1);
            return 1;
        case 6:
            SwgMovieGotoLabel(self + 4, "_root", "rrm_600", 0);
            SwgMoviePlay(self + 4, "_root", 0);
            at<int>(self, 7232) = 6;
            at<int>(self, 1224) = 4;
            _Z14StartMenuMusicPvii(g_menuBgm, 6, -1);
            return 1;
        case 0:
        case 1:
        case 7:
            break;
        }
        break;
    case 10:
        __builtin_memcpy(self + 1508, p, 324);
        SetSpeedUnitMph(at<char>(self, 1583));
        break;
    case 4:
    case 11:
        __builtin_memcpy(self + 2156, p, 12);
        break;
    case 12:
        break;
    case 13:
        at<char>(self, 2372) = 1;
        __builtin_memcpy(self + 7468, p, 40);
        break;
    case 16:
        at<char>(self, 2357) = 1;
        at<char>(self, 2356) = at<unsigned char>(p, 8);
        break;
    case 19: {
        int i = 0;
        char *d = self + 2176;
        do {
            unsigned char v = at<unsigned char>(p + i, 8);
            i++;
            *d++ = v;
        } while (i < 48);
        unsigned char b = at<unsigned char>(p, 56);
        int w = at<int>(p, 64);
        float f = at<float>(p, 60);
        at<char>(self, 2224) = b;
        at<float>(self, 2228) = f;
        at<int>(self, 2232) = w;
        _ZN6Select17CMainMenuSetData217ApplyTourProgressEP15StartMenuRecord(self + 2168, self + 3656);
        break;
    }
    case 20: {
        at<int>(self, 1212) = at<int>(self, 1204);
        at<char>(self, 7513) = 1;
        void *h = at<void *>(self, 512);
        __builtin_memcpy(self + 1172, p, 28);
        _ZN9CCarModel7ReleaseEv(h);
        ReleaseTextureArea(2);
        LoadTexturesIntoArea(2, at<int>(self, 1188), 0);
        int a = at<int>(self, 1196);
        if (a != 0 && at<unsigned char>(self, 520) == 0) {
            EnterTextureFile(a, 1911);
            at<char>(self, 520) = 1;
        }
        _ZN9CCarModel10SetupModelEPviS0_i(h, at<int>(self, 1180), 2, at<int>(self, 1184), 0);
        break;
    }
    case 23:
        at<char>(self, 2372) = 1;
        at<char>(self, 2380) = at<unsigned char>(p, 8);
        break;
    case 25:
        __builtin_memcpy(self + 7296, p, 172);
        break;
    case 26: {
        void *obj;
        void *cur = at<void *>(self, 524);
        if (cur == 0) {
            X1136 *n = new X1136;
            obj = n;
            at<void *>(self, 524) = n;
            at<int>(self, 532) = 0;
        } else
            obj = cur;
        char *e = (char *)(at<int>(self, 932 + at<int>(self, 532) * 4) + (int)self);
        int k1 = (unsigned char)e[5781];
        int k2 = (unsigned char)e[5661];
        if (k1 == 3)
            k1 = 0;
        __builtin_memcpy(self + 536, p, 328);
        at<float>(self, 528) = kUnlockMovieStartFrame;
        RcoViewerInit(obj, at<int>(self, 544), at<int>(self, 584), at<int>(self, 564), at<int>(self, 604), at<int>(self, 624),
                 at<int>(self, 644), at<int>(self, 664), at<int>(self, 684), at<int>(self, 704), at<int>(self, 724),
                 at<int>(self, 744), at<int>(self, 764), at<int>(self, 784), at<int>(self, 804), at<int>(self, 824),
                 at<int>(self, 844), k1);
        int r;
        if (k2 != 7)
            r = FindFileIndex("ATRAC", "SoundCarGetTruck");
        else
            r = FindFileIndex("ATRAC", "SoundCarGetPlane");
        int x = at<int>(g_fileTable + r * 24, 12);
        StartStreamChannel(0, ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer("SoundCarGet"))->FindFile("ATRAC"), x);
        SetStreamChannelVolume(0, SoundGetVolume(g_sound, 1));
        at<char>(self, 3636) = 1;
        SwgMovieStep(self + 4);
        break;
    }
    case 28:
        at<char>(self, 2372) = 1;
        at<char>(self, 2388) = at<unsigned char>(p, 8);
        break;
    default:
        return 0;
    }
    return 1;
}
}
}
#undef VT
#undef XMEM

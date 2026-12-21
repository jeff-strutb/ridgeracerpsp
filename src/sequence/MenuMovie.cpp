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
extern char kPartWirelessMenu[];
extern char kLabelWirelessLanError[];
extern char kLabelWirelessSwitchOFFType2[];
extern char kLabelWirelessCError[];
extern bool g_resumedFromSleep;

void SwgMovieConstruct(void *);
void SwgMovieDestruct(void *);
void SwgMovieRestart(void *);
void f_04b2d4(void *);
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

/* @implements 0x06e864 us f_06e864
   WHAT IT DOES: Empty function: returns at once. */
void f_06e864(void)
{
}

/* @implements 0x073198 us f_073198
   WHAT IT DOES: Empty function: returns at once. */
void f_073198(void)
{
}

/* @implements 0x074428 us f_074428
   WHAT IT DOES: Empty function: returns at once. */
void f_074428(void)
{
}

/* @implements 0x075b6c us f_075b6c
   WHAT IT DOES: Empty function: returns at once. */
void f_075b6c(void)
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

/* @implements 0x06c938 us f_06c938
   WHAT IT DOES: Forwards to the routine at 0x04b2d4 on the sub-object at offset 4. */
void f_06c938(void *self)
{
    f_04b2d4((char *)self + 4);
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

/* @implements 0x073ea0 us _ZN6Select9CMainMenu20ShowWirelessLanErrorEv
   WHAT IT DOES: Sets up the WirelessMenu entry with the WirelessLanError text, then clears
   its second entry through the routine at 0x04b664. */
void _ZN6Select9CMainMenu20ShowWirelessLanErrorEv(void *self)
{
    SwgMovieGotoLabel((char *)self + 4, kPartWirelessMenu, kLabelWirelessLanError, 0);
    SwgMoviePlay((char *)self + 4, kPartWirelessMenu, 0);
}

/* @implements 0x073ef8 us _ZN6Select9CMainMenu26ShowWirelessSwitchOffType2Ev
   WHAT IT DOES: Sets up the WirelessMenu entry with the WirelessSwitchOFFType2 text, then
   clears its second entry through the routine at 0x04b664. */
void _ZN6Select9CMainMenu26ShowWirelessSwitchOffType2Ev(void *self)
{
    SwgMovieGotoLabel((char *)self + 4, kPartWirelessMenu, kLabelWirelessSwitchOFFType2, 0);
    SwgMoviePlay((char *)self + 4, kPartWirelessMenu, 0);
}

/* @implements 0x073f50 us _ZN6Select9CMainMenu18ShowWirelessCErrorEv
   WHAT IT DOES: Sets up the WirelessMenu entry with the WirelessCError text, then clears its
   second entry through the routine at 0x04b664. */
void _ZN6Select9CMainMenu18ShowWirelessCErrorEv(void *self)
{
    SwgMovieGotoLabel((char *)self + 4, kPartWirelessMenu, kLabelWirelessCError, 0);
    SwgMoviePlay((char *)self + 4, kPartWirelessMenu, 0);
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

/* @implements 0x075c6c us f_075c6c
   WHAT IT DOES: Virtual method slot that does nothing. */
void f_075c6c(void *self) { }

/* @implements 0x076280 us f_076280
   WHAT IT DOES: Virtual method slot that does nothing. */
void f_076280(void *self) { }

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

/* @implements 0x076a5c us f_076a5c
   WHAT IT DOES: Empty virtual method slot. */
void f_076a5c(void *self) { }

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

/* @implements 0x076a84 us f_076a84
   WHAT IT DOES: Virtual method slot that returns 0. */
int f_076a84(void *self) { return 0; }

/* @implements 0x076a8c us _ZN6Select9CBaseMenu7StepPadEv
   WHAT IT DOES: Empty virtual method slot. */
void _ZN6Select9CBaseMenu7StepPadEv(void *self) { }

/* @implements 0x076a94 us f_076a94
   WHAT IT DOES: Empty virtual method slot. */
void f_076a94(void *self) { }

/* @implements 0x076a9c us f_076a9c
   WHAT IT DOES: Empty virtual method slot. */
void f_076a9c(void *self) { }

/* @implements 0x076aa4 us f_076aa4
   WHAT IT DOES: Empty virtual method slot. */
void f_076aa4(void *self) { }

/* @implements 0x076aac us f_076aac
   WHAT IT DOES: Virtual method slot that returns 0. */
int f_076aac(void *self) { return 0; }

/* @implements 0x076ab4 us f_076ab4
   WHAT IT DOES: Virtual method slot that returns 0. */
int f_076ab4(void *self) { return 0; }

/* @implements 0x076abc us f_076abc
   WHAT IT DOES: Empty virtual method slot. */
void f_076abc(void *self) { }

/* @implements 0x076ac4 us f_076ac4
   WHAT IT DOES: Virtual method slot that returns 0. */
int f_076ac4(void *self) { return 0; }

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

/* @implements 0x076c0c us f_076c0c
   WHAT IT DOES: Returns the address of the byte flag block at offset 472 of the object. */
void *f_076c0c(char *self) { return self + 472; }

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

/* @draft 0x07659c us f_07659c
   WHAT IT DOES: like _ZN6Select10CPauseMenu4CSub8DrawItemEPcffffff but only runs when the parent's flag at +520 or +521 is set: parses the number after the first four characters of the string and, if it is above 99999999, measures it with SwgMeasureText (code 0x6332882 or 0x6332883 by the +520 flag); on a short result draws with SwgDrawText, else steps the value at parent+444 down by g_menuScrollStep (or the counter at +448) and draws with SwgDrawTextScrollingLine; returns 1 (0 for a small number).
   HOW: the text code is set first and changed under a second read of the +520 flag; written as a select, the two
   constants one apart become one add.
   Remaining difference: 444 of 452 bytes, 79 of 113 words. Retail tests the flag at +520 again to pick
   between two whole constants (104016003 and 104016002, each built in its own arm); here the
   choice is folded to a sum (constant plus the test). */
int f_07659c(void *self, char *s, float x0, float x1, float x2, float x3, float x4, float x5)
{
    void *o = SwgMovieGetTextDrawer((char *)at<void *>(self, 12) + 4);
    int n = atoi(s + 4);
    if (n > 99999999) {
        char *p = at<char *>(self, 12);
        if (!at<bool>(p, 520) && !at<bool>(p, 521))
            return 1;
        n = 0x6332883;
        if (at<bool>(p, 520))
            n = 0x6332882;
        at<char>(p, 452) = 1;
        if (SwgMeasureText(o, n, 480) < 480) {
            int ia = (int)x0 - 3;
            int ib = (int)x1;
            SwgDrawText(o, ia, ib, x2, x3, x4, x5, n, 480, at<char *>(self, 12) + 44);
        } else {
            p = at<char *>(self, 12);
            int k = at<int>(p, 448);
            if (k > 120)
                at<float>(p, 444) -= g_menuScrollStep;
            else
                at<int>(p, 448) = k + 1;
            int ia = (int)x0;
            int ib = (int)x1;
            SwgDrawTextScrollingLine(o, ia, ib, x2, x3, x4, x5, n, 0, 480, 150, p + 44, p + 444);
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


/* @draft 0x074240 us f_074240
   WHAT IT DOES: answers a menu state query by code (10..77) from the parent object at self+12: returns and clears a flag, indexed byte tables, a 1..12 cycling index, fields at +1024, +996, +1044 and +1030 and several equality/non-zero tests; 0 for unknown codes.
   Remaining difference (2026-11-16, diagnosis only, nothing changed): global-alloc gives t
   (shared by cases 12 and 21-28 through add1) v1 where retail has a0: retail computes the
   remainder in place in a0 (subu a0,a0,v0) and loads case 21's word into a0; the index
   arithmetic of case 21 then swaps v0/v1. Folding v and k into t (`t = ...-1; t = t % 12;`,
   `t = a - 21; off = t * 28;`) gives retail's in-place remainder but ties t to a's a1
   (14 words): retail's k is not tied to a. Folding only v into t (k separate) gives the in-place
   remainder but t lands in a1 and o in a0 (13 words): t still conflicts with a's register.
   A rewrite with a row structure and the two sums written out per case graded 340 bytes, 44
   words off, so this body was put back. */
int f_074240(void *self, int a)
{
    int r, t, k, off;
    char *o;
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
        void *o = at<void *>(self, 12);
        int v = at<int>(o, 900) - 1;
        t = v % 12;
        goto add1;
    }
    case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: {
        k = a - 21;
        off = k * 28;
        t = at<int>(at<char *>(self, 12) + off, 1060);
    add1:
        r = t + 1;
        break;
    }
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


/* @draft 0x06dac0 us f_06dac0
   WHAT IT DOES: answers a menu-slot query by code (34..83) with argument b from the parent object at self+12: scans the slot flags (+2236, +1400, +5661) for a duplicate of b, compares indexed byte tables (+3704/+2336, +3752/+5662), tests slot flag pairs (+2296/+1460, +2236/+1400), returns table bytes (+2176, +5721 plus 1, +3656, +2322, +2324, +1505 for b == 100); 0 for unknown codes. 
   Remaining difference (98 words; checked against the listing): case 36 compares unsigned
   (retail sltu: c must be unsigned) and exits through the common a1 exit (found: a1 = 1; loop
   end: j exit with a1 = 0 set after the loop), not `return 1`. Making c unsigned and the
   return an `a = 1; break` gives sltu and retail's exit (move v0,a1) but 1 word short (114,
   size 492): case 36's after-loop a = 0 is missing. Retail also computes a-34 in place in a1.
   A rewrite in which every case returns by itself graded 8 bytes short, so this body was put back. */
int f_06dac0(void *self, int a, int b)
{
    switch (a) {
    case 34: {
        a = 0;
        if ((unsigned)(b - 1) < 7) {
            char *o = at<char *>(self, 12);
            int i = 1;
            int n = at<unsigned char>(o, 6624);
            if (i < n) {
                char *p = o;
                do {
                    if (at<unsigned char>(p + i, 2236) != 0 && at<unsigned char>(p + i, 1400) != 0 && at<unsigned char>(p + i, 5661) == b)
                        goto out34;
                    i++;
                } while (i < n);
            }
            a = 1;
        }
    out34:
        break;
    }
    case 35: {
        a = 0;
        if (b >= 0) {
            char *o = at<char *>(self, 12);
            char *p = o + b;
            if (at<int>(o, 2336) < at<unsigned char>(p, 3704))
                a = 11;
            else
                a = at<unsigned char>(p, 2176);
        }
        break;
    }
    case 36: {
        a = 0;
        char *o = at<char *>(self, 12);
        int n = at<unsigned char>(o, 6624);
        int i = 1;
        if (i < n) {
            int c = at<unsigned char>(b + o, 3752);
            char *p = o + 5662;
            do {
                if (!(*(unsigned char *)p < c))
                    return 1;
                i++;
                p++;
            } while (i < n);
        }
        break;
    }
    case 40: {
        a = 0;
        if (b >= 0) {
            char *p = at<char *>(self, 12) + b;
            if (at<unsigned char>(p, 2296) == 0)
                a = 1;
            else if (at<unsigned char>(p, 1460) != 0)
                a = 0;
            else
                a = 1;
        }
        break;
    }
    case 44: {
        a = 0;
        if (b >= 0) {
            char *p = at<char *>(self, 12) + b;
            if (at<unsigned char>(p, 2236) == 0)
                a = 1;
            else if (at<unsigned char>(p, 1400) != 0)
                a = 0;
            else
                a = 1;
        }
        break;
    }
    case 64:
        a = 0;
        if (b >= 0)
            a = at<unsigned char>(at<char *>(self, 12) + b, 5721) + 1;
        break;
    case 51:
    case 65:
        a = 0;
        if (b >= 0)
            a = at<unsigned char>(at<char *>(self, 12) + b, 3656);
        break;
    case 38:
    case 83:
        if ((unsigned)b < 7)
            a = at<unsigned char>(at<char *>(self, 12) + b, 2322);
        else if ((unsigned)(b - 7) < 3)
            a = at<unsigned char>(at<char *>(self, 12) + b, 2324);
        else if (b == 100)
            a = at<unsigned char>(at<char *>(self, 12), 1505);
        else
            a = 0;
        break;
    default:
        a = 0;
        break;
    }
    return a;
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
/* @draft 0x073840 us f_073840
   WHAT IT DOES: opens the on-screen keyboard: clears and fills the 64-character title buffer D_1d3320 from the zero-terminated string in, clears the result block D_241434 and the 7-character initial text D_1d3310 and fills the latter from the signed bytes of init, then builds the OSK parameter block D_2413c0 (size 64, language from _Z11GetLanguagev mapped to 0/2/3/4/1, one data block D_241400 pointing at the buffers) and calls sceUtilityOskInitStart; returns 0.
   Remaining difference (59 of 129 words, same size): the language chain now stores D_2413c0[1] in each arm, as retail. Left: global-alloc ranks the parameter `in` (183: 5 refs, freq 2774, live length 14, priority 3962) above the copy pointer `d` (185: 5 refs, same freq, length 30, priority 1849); retail needs d first, which takes a length of `in` above 30 (born at entry) or d's below 14, neither reachable from the source, so ours has in=s0, d=s1 where retail has d=s0, in=s1; a local copy `c = in` is propagated and changes nothing. The rest (the D_241434 zero stores and the D_2413c0/D_241400 store order) follows the register numbers.
   A rewrite with an indexed title loop and word by word clears graded 24 bytes long, so this
   body was put back. */


void *memset(void *, int, unsigned int);
int sceUtilityOskInitStart(void *);
extern "C" int _Z11GetLanguagev(void);
extern unsigned short D_1d3320[];
extern int D_1d3310[];
extern int D_241434[];
extern int D_2413c0[];
extern int D_241400[];
int f_073840(void *unused, const unsigned short *in, const signed char *init)
{
    unsigned short *d = D_1d3320;
    int i, x;
    memset(D_1d3320, 0, 128);
    while (*in)
        *d++ = *in++;
    D_241434[3] = 0;
    D_241434[0] = 0;
    D_241434[1] = 0;
    D_241434[2] = 0;
    D_1d3310[0] = 0;
    D_1d3310[1] = 0;
    D_1d3310[2] = 0;
    D_1d3310[3] = 0;
    for (i = 0; i < 7; i++)
        ((short *)D_1d3310)[i] = init[i];
    memset(D_2413c0, 0, 64);
    D_2413c0[0] = 64;
    if (_Z11GetLanguagev() == 0)
        D_2413c0[1] = 0;
    else if ((x = _Z11GetLanguagev()) == 2)
        D_2413c0[1] = x;
    else if ((x = _Z11GetLanguagev()) == 3)
        D_2413c0[1] = x;
    else if ((x = _Z11GetLanguagev()) == 4)
        D_2413c0[1] = x;
    else
        D_2413c0[1] = 1;
    D_241400[12] = 7;
    D_2413c0[4] = 19;
    D_2413c0[6] = 16;
    D_2413c0[3] = 17;
    D_2413c0[5] = 18;
    D_241400[4] = 13;
    D_241400[9] = 8;
    D_241400[6] = 1;
    D_241400[7] = (int)D_1d3320;
    D_241400[8] = (int)D_1d3310;
    D_241400[10] = (int)D_241434;
    D_2413c0[2] = 1;
    D_2413c0[8] = 0;
    D_2413c0[9] = 0;
    D_2413c0[12] = 1;
    D_2413c0[13] = (int)D_241400;
    D_241400[1] = 0;
    D_241400[3] = 0;
    D_241400[2] = 0;
    D_241400[5] = 1;
    D_241400[11] = 0;
    D_241400[0] = 1;
    sceUtilityOskInitStart(D_2413c0);
    return 0;
}


int sceUtilityOskGetStatus(void);
int sceUtilityOskUpdate(int);
int sceUtilityOskShutdownStart(void);
int sceCtrlSetSamplingMode(int);
extern "C" void _Z12WaitGraphicsv(void);
int f_097524(void *);
void f_097878(void *, int, int);
extern int D_24142c;
extern char g_menuBgm[];
extern int D_2413a8;
/* @draft 0x073c88 us f_073c88
   WHAT IT DOES: per-frame update of the on-screen keyboard screen: while the keyboard is open (flag at +7512) it follows sceUtilityOskGetStatus (running: update; finished: close it, pick the result mode from D_24142c and copy up to seven result characters into the first option record's name (+1539), or the second's (+1863) when +3652 is 1, padding with zero up to eight; shutting down: start the shutdown); otherwise it polls the pad type, tracks the button state at +7236 and +7532/+7533 and tells the pad object when it changes. Returns 1 while the keyboard is up, 0 otherwise.
   HOW: every path of the open keyboard leaves the switch to one shared `return 1`.
   Remaining difference: 29 of 134 words, same size; the first is the reference to the status switch's
   jump table. Up to it the code is the same; the rest was not analysed. */
struct OptionRecord {
    char m0[31];
    char name[293]; /* +31, eight characters used */
};
struct KeyboardOwner {
    char pad0[1508];
    OptionRecord option[2]; /* +1508, +1832 */
    char pad2156[3652 - 2156];
    int nameSlot; /* +3652 */
};
int f_073c88(void *self)
{
    char *s = (char *)self;
    int p, v;
    if (at<unsigned char>(s, 7512)) {
        switch (sceUtilityOskGetStatus()) {
        case 2:
            _Z12WaitGraphicsv();
            sceUtilityOskUpdate(1);
            break;
        case 0:
            at<unsigned char>(s, 7512) = 0;
            sceCtrlSetSamplingMode(1);
            switch (D_24142c) {
            case 0:
                at<int>(s, 7508) = 2;
                break;
            case 1:
                at<int>(s, 7508) = 2;
                break;
            case 2: {
                KeyboardOwner *o = (KeyboardOwner *)self;
                int n;
                at<int>(s, 7508) = 1;
                for (n = 0; n < 7; n++) {
                    if (((unsigned short *)D_241434)[n] == 0)
                        break;
                    char c = (char)((unsigned short *)D_241434)[n];
                    if (o->nameSlot == 1)
                        o->option[1].name[n] = c;
                    else
                        o->option[0].name[n] = c;
                }
                if (n != 0) {
                    for (; n < 8; n++) {
                        if (o->nameSlot == 1)
                            o->option[1].name[n] = 0;
                        else
                            o->option[0].name[n] = 0;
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
    {
        int (*fn)(void *, int) = (int (*)(void *, int))at<void **>(*(void **)self, 40);
        fn(self, 6);
    }
    p = f_097524(g_menuBgm);
    if (p == 2)
        at<unsigned char>(s, 7532) = 1;
    v = at<int>(s, 7236);
    if (v != p) {
        if (v != -1)
            f_097878(g_menuBgm, p, at<unsigned char>(s, 7532));
        at<int>(s, 7236) = p;
        if (p == 6)
            D_2413a8 = 1;
        else
            D_2413a8 = 0;
    }
    if (at<unsigned char>(s, 7532) != at<unsigned char>(s, 7533)) {
        f_097878(g_menuBgm, at<int>(s, 7236), at<unsigned char>(s, 7532));
        at<unsigned char>(s, 7533) = at<unsigned char>(s, 7532);
    }
    return 0;
}


/* RallyXFrame called with no argument (a0 left as it is): declared int, as a void prototype frees v0
   at the call and changes _ZN6Select9CMainMenu7StepPadEv's register choice. */
int RallyXFrameNoArg(void) __asm__("RallyXFrame");
void RallyXStop(void);
void SwgMovieSetVisible(void *, const char *, int);
void SwgMovieGotoLabel(void *, const char *, const char *, int);
void SwgMoviePlay(void *, const char *, int);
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

/* @draft 0x0722bc us SearchCustomTourCourses
   WHAT IT DOES: a recursive search for ordered picks of up to 24 entries: for each candidate depth it adds the entry at obj+(idx*26+depth)*4+4832 to a running total (base), skips totals above the limit, records the best total below it with its choice list in Y, and when the total is more than 60000 below the limit appends the choice list as a 24-byte row of table A (padded with 0xff, counter *cnt up to 3800); otherwise recurses one level deeper; returns 1 as soon as the row count is exhausted or a deeper call succeeds.
   Remaining difference: 604 of 608 bytes, 150 of 152 words. Retail clears the result register on entry
   (move v1,zero before the depth tests), so one variable holds the result through both early
   exits; here it is set later and every following word is one place early. */
struct PickCosts {
    char pad0[4832];
    int cost[1]; /* +4832, 26 per index */
};
int SearchCustomTourCourses(char *obj, unsigned limit, int idx, int base, int *X, unsigned char *A, int *cnt, unsigned depth, unsigned n, int *Y, int *best)
{
    if (n < 24) {
        for (; depth < 24; depth++) {
            if ((unsigned)*cnt >= 3800)
                return 1;
            unsigned total = base + ((PickCosts *)obj)->cost[idx * 26 + depth] + 20000;
            if (limit < total)
                continue;
            if (total < limit && (unsigned)*best < total) {
                unsigned i;
                *best = total;
                for (i = 0; i <= n; i++)
                    Y[i] = X[i];
                for (i = n + 1; i < 24; i++)
                    Y[i] = -1;
            }
            X[n] = depth;
            if (limit - 60000 < total) {
                unsigned i;
                for (i = 0; i <= n; i++)
                    A[*cnt * 24 + i] = (unsigned char)X[i];
                for (i = n + 1; i < 24; i++)
                    A[*cnt * 24 + i] = 0xff;
                *cnt = *cnt + 1;
            } else if (SearchCustomTourCourses(obj, limit, idx, total, X, A, cnt, depth + 1, n + 1, Y, best))
                return 1;
        }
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
/* @draft 0x074430 us f_074430
   WHAT IT DOES: menu movie text/sprite dispatcher: parses the number after the first four
   characters of the name and, depending on it, prints strings from the parent's
   records (results, lap times as mm:ss.ms, ids), selects a glyph with SwgSetTextRef or draws a sprite
   with SwgDrawText / SwgDrawTextCentred / the text style DrawKanaProportionalNoAlign; numbers above 99999999 run the
   SwgDrawTextScrollingLine scroll path. Returns 1 when something was drawn, 0 otherwise.
   HOW: one function-wide t holds the value each case works on; the parent pointer is read again at every use.
   Remaining difference: 432 of 893 words, same size. Global allocation puts the text style's address and
   the object in s2 and s4 where retail has s1 and s3, and saves one more register (s5); most of
   the words are those names. */

extern char kFmtD[]; /* "%d" */
extern char kFmt03d[]; /* "%03d" */
extern char kFmt02d[]; /* "%02d" */
extern char kFmtMinSecMs[]; /* "%02d:%02d.%03d" */
extern char kFmtPlusMinSecMs[]; /* "+%02d:%02d.%03d" */
extern char kFmtPlusSecMs[]; /* "+%02d.%03d" */
extern float D_1a52a4;
extern float g_menuScrollStep;
extern unsigned int g_padReader;
int sprintf(char *, const char *, ...);
void *SwgMovieGetTextDrawer(void *);
void SwgSetTextRef(void *, int, int);
void SwgSetText(void *, int, char *, int);
int SwgMeasureText(void *, int, int);
void *SwgDrawText(void *, int, int, float, float, float, float, int, int, void *);
void *SwgDrawTextCentred(void *, int, int, float, float, float, float, int, int, void *);
void SwgDrawTextScrollingLine(void *, int, int, float, float, float, float, int, int, int, int, void *, void *);
void DrawKanaProportionalNoAlign(void *, int, int, float, float, float, float, int, void *);
int TourSecondLineTextId(int);
int TourFirstLineTextId(int);
int ConvertSpeed(int);
void ResetStyle(void *);
void SetTextures(void *, int);
void SelectFirstGlyphSet(void *, int);

struct RankRow {
    int id;
    int m4;
    int time; /* +8 */
    int m12;
    char name[12]; /* +16 */
};
struct SlotRow {
    unsigned char slot[10];
};

#undef OWNER
/* the menu object that owns this sub-object */
#define OWNER at<char *>(self, 12)
#define RANK(i) (((RankRow *)(OWNER + 1048))[i])
#define D77(id) SwgDrawText(o, (int)x, (int)y, xa, xb, xc, xd, (id), 480, OWNER + 44)
#define D46(id) SwgDrawTextCentred(o, (int)x, (int)y, xa, xb, xc, xd, (id), 480, OWNER + 44)
#define DZ77(id) SwgDrawText(o, (int)x, (int)y, D_1a52a4, 0.0f, 0.0f, D_1a52a4, (id), 480, OWNER + 44)
#define DZ46(id) SwgDrawTextCentred(o, (int)x, (int)y, D_1a52a4, 0.0f, 0.0f, D_1a52a4, (id), 480, OWNER + 44)

/* prints t (ms) as three texts: ms, seconds, minutes */
#define SET_TIME_TEXTS { \
    int sec = t / 1000; \
    sprintf(buf, kFmt03d, t % 1000); \
    SwgSetText(o, 2, buf, 0); \
    t = sec; \
    int min = t / 60; \
    sprintf(buf, kFmt02d, t % 60); \
    SwgSetText(o, 1, buf, 0); \
    sprintf(buf, kFmt02d, min); \
    SwgSetText(o, 0, buf, 0); }

int f_074430(void *self, char *name, float x, float y, float xa, float xb, float xc, float xd)
{
    char buf[256];
    char ts[16];
    int t;
    ResetStyle(ts);
    SelectFirstGlyphSet(ts, 0);
    SetTextures(ts, (int)OWNER + 44);
    void *o = SwgMovieGetTextDrawer(OWNER + 4);
    int n = atoi(name + 4);
    if (n > 99999999) {
        at<char>(OWNER, 452) = 1;
        if (SwgMeasureText(o, n, 480) < 480)
            return 0;
        if (at<int>(OWNER, 448) > 120) {
            if (g_padReader & 0x100)
                at<float>(OWNER, 444) += g_menuScrollStep;
            else if (g_padReader & 0x200)
                at<float>(OWNER, 444) -= g_menuScrollStep + g_menuScrollStep;
            else
                at<float>(OWNER, 444) -= g_menuScrollStep;
        } else
            at<int>(OWNER, 448) = at<int>(OWNER, 448) + 1;
        SwgDrawTextScrollingLine(o, (int)x, (int)y, xa, xb, xc, xd, n, 0, 480, 150, OWNER + 44, OWNER + 444);
        return 1;
    }
    switch (n) {
    case 0x2dcab0:
        t = at<int>(OWNER, 900);
        if (t >= 25)
            t -= 24;
        t += 0xc66128;
        SwgSetTextRef(o, 0, t);
        return 0;
    case 0x4c5ecc:
        if (at<int>(OWNER, 904) == 255)
            return 1;
        t = TourFirstLineTextId(at<int>(OWNER, 904));
        SwgSetTextRef(o, 0, t);
        return 0;
    case 0x4c5ecd:
        t = at<int>(OWNER, 904);
        if (t != 255) {
            t = TourSecondLineTextId(t);
            SwgSetTextRef(o, 0, t);
            return 0;
        }
        sprintf(buf, kFmtD, at<int>(OWNER, 1000));
        SwgSetText(o, 0, buf, 0);
        D77(0xe4e5d1);
        return 1;
    case 0x4c5ed1:
        if (at<int>(OWNER, 904) == 255)
            return 1;
        t = at<unsigned char>(OWNER, at<int>(OWNER, 904) + 1368);
        t += 0xd5af24;
        SwgSetTextRef(o, 0, t);
        return 0;
    case 0x4c5ed5:
        if (at<int>(OWNER, 904) != 255) {
            t = ((SlotRow *)(OWNER + 1416))[at<int>(OWNER, 904)].slot[at<int>(OWNER, 908)];
            t += 0xc66510;
            SwgSetTextRef(o, 0, t);
            t = at<int>(OWNER, 908);
            t += 0x4c5ed3;
            if (at<int>(OWNER, 908) == 1)
                t = 0x4c5ece;
            if (at<int>(OWNER, 908) == at<unsigned char>(OWNER, at<int>(OWNER, 904) + 1272))
                t = 0x89582e;
        } else {
            t = at<int>(OWNER, 900);
            t += 0xc66510;
            SwgSetTextRef(o, 0, t);
            t = at<int>(OWNER, 908);
            t += 0x4c5ed3;
            if (at<int>(OWNER, 908) == 1)
                t = 0x4c5ece;
            if ((unsigned)at<int>(OWNER, 908) >= 7)
                t = at<int>(OWNER, 908) + 0x895855;
            if (at<int>(OWNER, 1004) == at<int>(OWNER, 908))
                t = 0x89582e;
        }
        D77(t);
        return 1;
    case 0x89582d:
        t = at<int>(OWNER, 908);
        if (t == at<unsigned char>(OWNER, at<int>(OWNER, 904) + 1272)) {
            D77(0x89582e);
            return 1;
        }
        sprintf(buf, kFmtD, t);
        SwgSetText(o, 0, buf, 0);
        return 0;
    case 0x895831:
        t = at<int>(OWNER, 892);
        if ((unsigned)(at<int>(OWNER, 904) - 19) < 3) {
            if (t == 1)
                D46(0x89582f);
            else
                D46(0x895830);
            return 1;
        }
        t += n;
        SwgSetTextRef(o, 0, t);
        return 0;
    case 0x89584a:
    case 0x89584b:
    case 0x89584c:
    case 0x89584d:
        break;
    case 0x89584f:
        t = at<unsigned char>(OWNER, at<int>(OWNER, 896) + 3277);
        t += 0xd5af24;
        SwgSetTextRef(o, 0, t);
        t = at<int>(OWNER, 896);
        t += 0xd5a750;
        SwgSetTextRef(o, 1, t);
        return 0;
    case 0x895850:
    case 0x895851:
    case 0x895852:
        t = n - 0x89584f;
        if (at<int>(OWNER, 972) != t)
            return 0;
        DZ77(n);
        return 1;
    case 0x895853:
        if (!at<unsigned char>(OWNER, 976))
            return 0;
        DZ77(0x895853);
        return 1;
    case 0x895854:
    case 0x895855:
    case 0x895856:
    case 0x895857:
        t = n - 0x895854;
        if (t == 3) {
            if (at<int>(OWNER, 880) == t) {
                t = at<int>(OWNER, 968);
                SET_TIME_TEXTS
                SwgDrawText(o, 196, 136, 0.0f, 0.0f, 0.0f, D_1a52a4, 0x89586e, 240, OWNER + 44);
                SwgDrawText(o, 308, 136, 0.0f, 0.0f, 0.0f, D_1a52a4, n, 240, OWNER + 44);
            }
            t = at<int>(OWNER, 912);
        } else
            t = at<int>(OWNER, t * 4 + 916);
        if (t == 0) {
            D77(0x895844);
            return 1;
        }
        SET_TIME_TEXTS
        t = n - 0x895853;
        if (at<int>(OWNER, 972) == t || (t == 4 && at<unsigned char>(OWNER, 976))) {
            DZ77(n);
            return 1;
        }
        return 0;
    case 0x895858:
    case 0x895859:
    case 0x89585a:
    case 0x89585b:
        t = n - 0x895858;
        if (t == 3)
            t = at<int>(OWNER, 940);
        else
            t = at<int>(OWNER, t * 4 + 944);
        if (t == 0) {
            D77(0x895846);
            return 1;
        }
        t = ConvertSpeed(t);
        {
            int whole = t / 1000;
            sprintf(buf, kFmt03d, t % 1000);
            SwgSetText(o, 1, buf, 0);
            sprintf(buf, kFmt03d, whole);
            SwgSetText(o, 0, buf, 0);
        }
        t = n - 0x895857;
        if (at<int>(OWNER, 972) == t || (t == 4 && at<unsigned char>(OWNER, 976))) {
            DZ77(n);
            return 1;
        }
        return 0;
    case 0x895c24:
    case 0x895c25:
    case 0x895c26:
    case 0x895c27:
    case 0x895c28:
    case 0x895c29:
    case 0x895c2a:
    case 0x895c2b:
        t = n - 0x895c24;
        if (!RANK(t).name[0])
            return 1;
        t = RANK(t).id;
        t += 0x895c13;
        SwgSetTextRef(o, 0, t);
        return 0;
    case 0x895c2c:
    case 0x895c2d:
    case 0x895c2e:
    case 0x895c2f:
    case 0x895c30:
    case 0x895c31:
    case 0x895c32:
    case 0x895c33:
        t = n - 0x895c2c;
        if (!RANK(t).name[0])
            return 1;
        DrawKanaProportionalNoAlign(ts, (int)x, (int)y, xa, xb, xc, xd, 0, RANK(t).name);
        return 1;
    case 0x895c34:
    case 0x895c35:
    case 0x895c36:
    case 0x895c37:
    case 0x895c38:
    case 0x895c39:
    case 0x895c3a:
    case 0x895c3b:
        t = n - 0x895c34;
        if (!RANK(t).name[0])
            return 1;
        if (t == 0) {
            t = RANK(0).time;
            if (t == 0) {
                SwgSetTextRef(o, 0, 0x895844);
                return 0;
            }
            int ms = t % 1000;
            t = t / 1000;
            int sec = t % 60;
            int min = t / 60;
            sprintf(buf, kFmtMinSecMs, min, sec, ms);
        } else {
            t = RANK(t).time;
            if (t == 0) {
                SwgSetTextRef(o, 0, 0x895844);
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
        DrawKanaProportionalNoAlign(ts, (int)x, (int)y, xa, xb, xc, xd, 0, buf);
        return 1;
    case 0x895c42:
        t = at<int>(OWNER, 4356) + 0xc66510;
        SwgSetTextRef(o, 0, t);
        if (at<unsigned char>(OWNER, 1020))
            DZ46(0x895c42);
        else
            DZ46(0x895c43);
        return 1;
    case 0x896401:
        SwgSetText(o, 0, OWNER + 977, 0);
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
extern double D_1a6230;
extern int D_1a52d4[];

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
    int m868;
    IndexStack m872; /* newly met +2296 entries */
    IndexStack m900; /* +3704 thresholds passed */
    IndexStack m928; /* newly met +2236 entries */
    char pad956[1352 - 956];
    unsigned char m1352[48];
    bool m1400[60]; /* +2236 entry already shown */
    bool m1460[26]; /* +2296 entry already shown */
    bool m1486[8];  /* distance prize already shown */
    char pad1494[2176 - 1494];
    unsigned char m2176[60];
    unsigned char m2236[60];
    unsigned char m2296[40];
    int m2336;
    char pad2340[3656 - 2340];
    unsigned char m3656[48];
    unsigned char m3704[48];
    unsigned char m3752[48];
    SlotRow m3800[48];
    unsigned char m4280[48];
    unsigned char m4328[48];
    unsigned char m4376;
    unsigned char m4377[5660 - 4377];
    unsigned char m5660;
    char pad5661[7252 - 5661];
    int m7252;
    int m7256[10];
};
#undef OWNER
#define OWNER at<MenuOwner *>(self, 12)
#define F(T, o) at<T>(OWNER, o)

/* @draft 0x06cfec us f_06cfec
   WHAT IT DOES: answers a query code (0..250) about the owner object at self+12: a switch returning (and for many codes consuming or clearing) fields of it: flags, list counts and the stacked index lists at +872/+900/+928/+7252, bracket tests of the value at +2336 against three thresholds, and a float scaled to a threshold table; unknown codes return 0.
   HOW: every arm returns by itself; one counter i serves the list loops, and a list is emptied by clearing its
   count and then its items.
   Remaining difference: 2736 of 2772 bytes, 637 of 693 words. The first cases agree; in case 7 retail walks
   the progress table with a pointer (loop strength reduction of owner + i + 2176) and this
   indexes it each time, and the words after it are displaced. */
int f_06cfec(void *self, unsigned int cmd)
{
    int tmp[8];
    int tbl[8];
    int i;
    switch (cmd) {
    case 1:
        return F(unsigned char, 2164);
    case 2: {
        int v = F(int, 7508);
        if (!v)
            return 0;
        F(int, 7508) = 0;
        return v;
    }
    case 3:
        return F(int, 1224);
    case 4:
        return F(unsigned char, 1537);
    case 7: {
        if (!OWNER->m868)
            return 0;
        int n = OWNER->m4376;
        for (i = 1; i < n; i++)
            if (OWNER->m2176[i] != 10)
                return 0;
        return 1;
    }
    case 8:
        return 1;
    case 9:
        if (F(int, 1240) != 255)
            return 0;
        if (F(int, 1348))
            return 1;
        return 0;
    case 11:
        return F(int, 1588);
    case 12:
        if (F(unsigned char, 1504))
            return 1;
        F(unsigned char, 1504) = 1;
        return 0;
    case 13:
        if (!F(unsigned char, 866))
            return 0;
        F(unsigned char, 866) = 0;
        return 1;
    case 14: {
        OWNER->m868 = 0;
        int n = OWNER->m4376;
        for (i = 1; i < n; i++) {
            if (OWNER->m2176[i] == 10 && !OWNER->m1352[i]) {
                OWNER->m1352[i] = 1;
                break;
            }
        }
        if (i == OWNER->m4376)
            return 0;
        OWNER->m868 = i;
        return i;
    }
    case 15:
        if (!OWNER->m868)
            return 0;
        for (i = 1; i < OWNER->m4376; i++)
            if (OWNER->m4377[OWNER->m868] == OWNER->m4377[i] && OWNER->m2176[i] != 10)
                return 0;
        return OWNER->m4377[OWNER->m868];
    case 16:
        return OWNER->m4328[OWNER->m868] == 1;
    case 17:
        if (OWNER->m4328[OWNER->m868] != 1)
            return 0;
        return OWNER->m4280[OWNER->m868];
    case 18:
        return OWNER->m4328[OWNER->m868] == 2;
    case 19:
        if (OWNER->m4328[OWNER->m868] != 2)
            return 0;
        return OWNER->m4280[OWNER->m868];
    case 20:
        return OWNER->m4328[OWNER->m868] == 3;
    case 21:
        if (OWNER->m4328[OWNER->m868] != 3)
            return 0;
        return OWNER->m4280[OWNER->m868];
    case 22:
        return OWNER->m4328[OWNER->m868] == 4;
    case 23:
        if (OWNER->m4328[OWNER->m868] != 4)
            return 1;
        return OWNER->m4280[OWNER->m868];
    case 24: {
        if (!OWNER->m868)
            return 0;
        OWNER->m872.count = 0;
        __builtin_memset(OWNER->m872.item, 0, 24);
        int n = OWNER->m5660;
        for (i = 1; i < n; i++) {
            if (OWNER->m2296[i] && !OWNER->m1460[i]) {
                OWNER->m1460[i] = true;
                OWNER->m872.item[OWNER->m872.count++] = i;
            }
        }
        return OWNER->m872.count;
    }
    case 25:
        if (!OWNER->m868)
            return 0;
        if (OWNER->m872.count <= 0)
            return 0;
        return OWNER->m872.item[--OWNER->m872.count];
    case 26: {
        if (!OWNER->m868)
            return 0;
        int d = OWNER->m2336 - OWNER->m3656[OWNER->m868];
        if (d < F(unsigned char, 6732) && OWNER->m2336 >= F(unsigned char, 6732))
            return 1;
        if (d < F(unsigned char, 6733) && OWNER->m2336 >= F(unsigned char, 6733))
            return 1;
        return 0;
    }
    case 27: {
        if (!OWNER->m868)
            return 0;
        int d = OWNER->m2336 - OWNER->m3656[OWNER->m868];
        if (d < F(unsigned char, 6732) && OWNER->m2336 >= F(unsigned char, 6732))
            return 2;
        if (d < F(unsigned char, 6733) && OWNER->m2336 >= F(unsigned char, 6733))
            return 3;
        if (d < F(unsigned char, 6734) && OWNER->m2336 >= F(unsigned char, 6734))
            return 4;
        return 0;
    }
    case 28: {
        if (!OWNER->m868)
            return 0;
        OWNER->m900.count = 0;
        __builtin_memset(OWNER->m900.item, 0, 24);
        int d = OWNER->m2336 - OWNER->m3656[OWNER->m868];
        for (i = 1; i < OWNER->m4376; i++) {
            int limit = OWNER->m3704[i];
            if (d < limit && OWNER->m2336 >= limit) {
                tmp[OWNER->m900.count] = i;
                OWNER->m900.count++;
            }
        }
        int n = OWNER->m900.count;
        for (int j = 0; j < n; j++)
            OWNER->m900.item[n - 1 - j] = tmp[j];
        return 0;
    }
    case 29:
        if (!OWNER->m868)
            return 0;
        if (OWNER->m900.count <= 0)
            return 0;
        return OWNER->m900.item[--OWNER->m900.count];
    case 30: {
        __builtin_memcpy(tbl, D_1a52d4, 32);
        unsigned distance = (unsigned)((double)F(float, 2228) * D_1a6230);
        OWNER->m7252 = 0;
        for (int j = 0; j < 10; j++)
            OWNER->m7256[j] = 0;
        for (i = 0; i < 8; i++) {
            if (!OWNER->m1486[i] && distance >= (unsigned)tbl[i]) {
                OWNER->m1486[i] = true;
                OWNER->m7256[OWNER->m7252++] = i + 1;
            }
        }
        return OWNER->m7252;
    }
    case 31:
        if (OWNER->m7252 <= 0)
            return 0;
        return OWNER->m7256[--OWNER->m7252];
    case 32:
        return 0;
    case 33:
        if (OWNER->m2336 >= F(unsigned char, 6734))
            return 4;
        if (OWNER->m2336 >= F(unsigned char, 6733))
            return 3;
        return 2 - (OWNER->m2336 < F(unsigned char, 6732));
    case 41: {
        unsigned v = F(unsigned, 1232);
        if (v < 25)
            return v;
        return v - 24;
    }
    case 42:
        return F(int, 1228);
    case 43:
        return F(int, 7516);
    case 45:
        return F(int, 1224);
    case 47:
        if (!(g_padReader & 1))
            return 0;
        if (F(unsigned char, 1505))
            return 1;
        return 0;
    case 48:
        return F(int, 1240);
    case 49:
        return 0;
    case 50:
        return OWNER->m4377[F(int, 1240)];
    case 52:
        return F(unsigned char, 1536);
    case 58:
        return F(int, 1584);
    case 59:
        return F(int, 2352);
    case 61:
        return F(int, 1516);
    case 62:
        return F(int, 1520);
    case 63:
        return F(int, 1524);
    case 66:
        return F(unsigned char, 7524) == 0;
    case 68:
        i = F(int, 1232);
        if (i >= 25)
            i -= 24;
        return i;
    case 69:
        return F(unsigned char, 1506);
    case 71: {
        OWNER->m928.count = 0;
        F(int, 532) = 0;
        __builtin_memset(OWNER->m928.item, 0, 24);
        int n = F(unsigned char, 6624);
        for (i = 1; i < n; i++) {
            if (OWNER->m2236[i] && !OWNER->m1400[i]) {
                OWNER->m1400[i] = true;
                OWNER->m928.item[OWNER->m928.count++] = i;
            }
        }
        if (OWNER->m928.count)
            _ZN8CMenuBgm4StopEv(g_menuBgm);
        return OWNER->m928.count;
    }
    case 72:
        return F(unsigned char, 865) == 0;
    case 73:
        if (!F(unsigned char, 3636))
            return 1;
        F(unsigned char, 865) = 0;
        F(unsigned char, 3636) = 0;
        return 0;
    case 5:
    case 74:
    case 77:
    case 78:
    case 79:
        if (!F(unsigned char, 453))
            return 0;
        F(unsigned char, 453) = 0;
        return 1;
    case 84:
        i = F(unsigned char, 6624) - 1;
        if (OWNER->m2236[i] && !OWNER->m1400[i])
            return 1;
        return 0;
    case 85:
        return F(int, 7244);
    case 86:
        return F(unsigned char, 1505);
    case 87:
        F(unsigned char, 864) = 1;
        if (F(int, 532) != OWNER->m928.count)
            return 1;
        F(unsigned char, 864) = 0;
        return 0;
    case 201:
        ResetWirelessMenuState(OWNER);
        return 0;
    case 202:
        if (!F(unsigned char, 2372))
            return 0;
        F(unsigned char, 2372) = 0;
        return 1;
    case 203:
        return F(int, 7476);
    case 204:
        return F(unsigned char, 2380);
    case 206:
        return F(unsigned char, 2372);
    case 207:
        return F(int *, 7500)[F(int, 2376)];
    case 208:
        return F(int, 7304);
    case 209:
        return F(unsigned char, 2388);
    case 210:
        if (!F(unsigned char, 2357))
            return 0;
        F(unsigned char, 2357) = 0;
        return 1;
    case 211:
        return F(unsigned char, 2356);
    case 222:
        return 8;
    case 250:
        return OWNER->m3752[F(int, 1240)];
    }
    return 0;
}

extern int sprintf(char *, const char *, ...);
extern "C" void _ZN6Select17CMainMenuSetData24InitEv(void *);
void SoundSetVolumePercent(void *, int, int);
extern "C" void _Z19FinishStreamChanneli(int);
void f_08a71c(int, int);
void *_Znwj(unsigned);
void f_088b58(void *, void *);
extern "C" int _Z11GetLanguagev(void *);
void f_073840(void *, int, void *);
extern "C" void _ZN9CCarModel7ReleaseEv(int);
void RallyXStart(int);
void SwgMovieSetVisible(void *, const char *, int);
int RaceMusicMenuForCourse(void *, int);
int MusicTrackNumber(void *, int);
int PickCustomTourCourses(void *, int, int, void *);
extern char D_1a57a8[];
extern char D_1a57f8[];
extern unsigned g_menuRandomSeed;
extern unsigned char g_menuRandomSeeded;
extern unsigned g_menuRandomSeedInit;
extern char g_sound[];
extern int D_1d46f4;
extern int g_movieFramesPlayed;
extern char g_sequence[];
extern void *g_movieSubtitleMenu;
extern void *g_menuEndRoll;
extern int D_1d326c[];
extern char kPartRrm307[], kPartR999Underbar[], kPartOptionIconGame[], kPartOptionIconAv[], kPartCours006[], kPartCours005[];
extern char kPartCours004[], kPartCours003[], kPartCours002[], kPartCours001[], kPartMiniLogoPro[], kPartNavi1[];
extern char kPartNavi2[], kPartNavi3[], kPartNavi4[], kPartNavi5[], kPartNavi6[], kPartMiniLogo1[];
extern char kPartNavi7[], kPartNavi0[];

#undef PTR
#define PTR ((void *)at<int>(self, 12))
struct B324 { int w[81]; };

/* @draft 0x06dcb0 us f_06dcb0
   WHAT IT DOES: applies a menu command (code 0..288, with a value) to the owner object at self+12: a switch that stores the value into fields of it (+1224, +1240, +1232, +2360..+2392, ...), picks a random banner string with a linear congruential generator and prints it with sprintf, starts the sub-menu action via f_08a71c for values 1..8 of command 81, loads the resource names for value 900 of command 99, and for command 99 maps a second switch on the value to state bytes and words (+7232, +7532, +3644, ...).
   Remaining difference: instruction scheduling and register choice in the small arms; the RaceMusicMenuForCourse calls are not tail-merged as in retail (28 bytes shorter overall).
   A rewrite that reads the owner again at each use graded 24 bytes short with nearly every word
   moved, so this body was put back; it did show that arms 101, 102, 105, 125, 205 and 208 end
   in the same RaceMusicMenuForCourse tail in retail. */
void f_06dcb0(void *self, unsigned cmd, int v)
{
    char str[80];
    switch (cmd) {
    case 1:
        if (v == 0) {
            void *p = PTR;
            at<int>(p, 3652) = 1;
            __builtin_memcpy(str, D_1a57a8, 80);
            if (!g_menuRandomSeeded) {
                g_menuRandomSeeded = 1;
                g_menuRandomSeed = g_menuRandomSeedInit;
            }
            g_menuRandomSeed = g_menuRandomSeed * 0x19660d + 0x3c6ef35f;
            sprintf((char *)p + 1863, D_1a57f8, str + (g_menuRandomSeed % 10) * 8);
        } else {
            void *q = PTR;
            at<int>(q, 3648) = 2;
            at<int>(q, 3652) = 0;
        }
        break;
    case 3:
        at<int>(PTR, 1224) = v;
        break;
    case 5:
        if (v != 0) {
            void *p = PTR;
            if (at<int>(p, 3652)) {
                _ZN6Select17CMainMenuSetData24InitEv((char *)p + 2168);
                *(B324 *)((char *)PTR + 1508) = *(B324 *)((char *)PTR + 1832);
                void *q = PTR;
                at<int>(q, 3644) = 1;
                at<int>(q, 3648) = 1;
                at<int>(q, 3652) = 0;
            }
        }
        break;
    case 9:
        at<unsigned char>(PTR, 1536) = v != 0;
        break;
    case 15:
        if (v == 0)
            v = 1;
        at<int>(PTR, 7244) = v;
        break;
    case 61:
        at<int>(PTR, 1516) = v;
        SoundSetVolumePercent(g_sound, 1, v);
        break;
    case 62:
        at<int>(PTR, 1520) = v;
        SoundSetVolumePercent(g_sound, 0, v);
        break;
    case 63:
        at<int>(PTR, 1524) = v;
        SoundSetVolumePercent(g_sound, 2, v);
        break;
    case 81:
        if (D_1d46f4 == 1) {
            void *p = PTR;
            D_1d46f4 = 0;
            g_movieFramesPlayed = 0;
            at<int>(p, 7528) = v;
            RunSequenceUntilIdle((CSequence *)g_sequence);
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z19FinishStreamChanneli(0);
            if ((unsigned)v < 9) {
                switch (v) {
                case 1:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(0, 1);
                    break;
                case 2:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(1, 1);
                    g_movieSubtitleMenu = PTR;
                    break;
                case 3:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(13, 1);
                    break;
                case 4:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(9, 1);
                    break;
                case 5:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(8, 1);
                    break;
                case 6:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(7, 1);
                    break;
                case 7:
                    at<unsigned char>(PTR, 36) = 1;
                    f_08a71c(10, 1);
                    break;
                case 8:
                    at<unsigned char>(PTR, 36) = 1;
                    if (!g_menuEndRoll) {
                        void *o = _Znwj(32);
                        g_menuEndRoll = o;
                        f_088b58(o, PTR);
                    }
                    f_08a71c(12, 1);
                    break;
                }
            }
        }
        break;
    case 94:
        at<int>(PTR, 7520) = v;
        break;
    case 95: {
        void *p = PTR;
        at<float>(self, 36) = 1.5707964f;
        int old = at<int>(p, 1212);
        at<unsigned char>(p, 505) = 0;
        at<int>(p, 1204) = v;
        if (old == v && v != 0) {
            if (old != 0 && at<unsigned char>(p, 7513))
                break;
        }
        at<int>(p, 1208) = at<int>(p, 1204);
        at<int>(p, 1212) = v;
        if (v == 0)
            _ZN9CCarModel7ReleaseEv(at<int>(p, 512));
        at<unsigned char>(PTR, 7513) = 0;
        break;
    }
    case 99: {
        void *p = PTR;
        at<int>(p, 7228) = v;
        switch (v) {
        case 200:
            at<int>(p, 7232) = 1;
            break;
        case 204: {
            at<unsigned char>(p, 7512) = 1;
            int r = _Z11GetLanguagev(p);
            f_073840(PTR, D_1d326c[r], (char *)PTR + 1863);
            break;
        }
        case 300:
            at<int>(p, 7232) = 2;
            break;
        case 301:
            at<int>(p, 7232) = 3;
            break;
        case 302:
            at<int>(p, 7232) = 4;
            break;
        case 303:
            at<int>(p, 7232) = 5;
            break;
        case 304:
            at<int>(p, 7232) = 6;
            break;
        case 305:
            at<int>(p, 7232) = 7;
            break;
        case 306:
            at<int>(p, 7232) = 9;
            break;
        case 307:
            at<int>(p, 7232) = 8;
            break;
        case 310: {
            at<unsigned char>(p, 7512) = 1;
            int r = _Z11GetLanguagev(p);
            f_073840(PTR, D_1d326c[r], (char *)PTR + 1539);
            break;
        }
        case 319:
            at<int>(p, 3644) = 8;
            break;
        case 521:
            if (at<unsigned char>(p, 504))
                at<int>(p, 3640) = 7;
            at<int>(p, 1208) = -1;
            at<int>(p, 1212) = 0;
            at<unsigned char>(p, 504) = 0;
            break;
        case 524:
        case 527:
            at<unsigned char>(p, 7532) = 1;
            at<unsigned char>(p, 2389) = 0;
            break;
        case 525:
            at<int>(p, 3640) = 6;
            at<unsigned char>(p, 504) = 1;
            break;
        case 550:
        case 653:
            at<unsigned char>(p, 7532) = 2;
            break;
        case 555:
            if (at<int>(p, 7236) != 3)
                at<unsigned char>(p, 505) = 0;
            at<unsigned char>(p, 2389) = 0;
            at<unsigned char>(p, 7532) = 3;
            break;
        case 560:
            if (at<int>(p, 7236) != 3)
                at<unsigned char>(p, 505) = 0;
            break;
        case 662:
            at<unsigned char>(p, 7532) = 3;
            break;
        case 801:
            at<unsigned char>(p, 7532) = 1;
            at<int>(p, 1208) = -1;
            at<int>(p, 1212) = 0;
            at<unsigned char>(p, 504) = 0;
            break;
        case 803:
            at<int>(p, 3644) = 7;
            break;
        case 900:
            RallyXStart(0);
            at<unsigned char>(PTR, 7524) = 1;
            SwgMovieSetVisible((char *)PTR + 4, kPartRrm307, 1);
            SwgMovieSetVisible((char *)PTR + 4, kPartR999Underbar, 1);
            SwgMovieSetVisible((char *)PTR + 4, kPartOptionIconGame, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartOptionIconAv, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartCours006, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartCours005, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartCours004, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartCours003, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartCours002, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartCours001, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartMiniLogoPro, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi1, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi2, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi3, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi4, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi5, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi6, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartMiniLogo1, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi7, 0);
            SwgMovieSetVisible((char *)PTR + 4, kPartNavi0, 0);
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            break;
        }
        break;
    }
    case 100:
        at<int>(PTR, 1240) = v;
        break;
    case 101: {
        void *p = PTR;
        int sel = at<int>(p, 1240);
        at<int>(p, 1244) = v;
        at<int>(p, 7516) = at<unsigned char>(p, 3752 + sel);
        if (sel == 21)
            at<int>(p, 1500) = 27;
        else
            at<int>(p, 1500) = RaceMusicMenuForCourse((char *)p + 6736, at<unsigned char>(p, 3800 + sel * 10 + v));
        break;
    }
    case 102: {
        at<int>(self, 20) = v * 60000;
        void *p = PTR;
        at<int>(p, 1344) = PickCustomTourCourses(p, at<int>(self, 20), at<int>(self, 16), (char *)p + 1248);
        void *q = PTR;
        at<int>(q, 1348) = v;
        int a1 = at<int>(q, 1248);
        int w = at<int>(self, 16);
        at<int>(q, 1240) = 255;
        at<int>(q, 7516) = w;
        at<int>(q, 1244) = 1;
        at<int>(q, 1500) = RaceMusicMenuForCourse((char *)q + 6736, a1);
        break;
    }
    case 103:
        at<int>(self, 16) = v;
        break;
    case 104: {
        void *p = PTR;
        at<int>(p, 1240) = 255;
        at<int>(p, 1244) = 1;
        break;
    }
    case 105: {
        void *p = PTR;
        at<int>(p, 1232) = v;
        at<int>(p, 1500) = RaceMusicMenuForCourse((char *)p + 6736, v);
        break;
    }
    case 106:
        at<int>(PTR, 7516) = v;
        break;
    case 107:
        at<int>(PTR, 1228) = v;
        break;
    case 108:
        at<int>(PTR, 1236) = v;
        break;
    case 109:
        if (v == 0)
            at<unsigned char>(PTR, 1506) = 1;
        else
            at<unsigned char>(PTR, 1506) = 0;
        break;
    case 117:
        at<int>(PTR, 1584) = v;
        break;
    case 119:
        if (v) {
            at<int>(PTR, 3644) = 9;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
        }
        break;
    case 120:
        at<unsigned char>(PTR, 1537) = v != 0;
        break;
    case 121:
        if (v == 1)
            at<int>(PTR, 3644) = 5;
        else if (v == 2)
            at<int>(PTR, 3644) = 5;
        else if (v == 3)
            at<int>(PTR, 3644) = 6;
        else if (v == 4)
            at<int>(PTR, 3644) = 8;
        break;
    case 123: {
        void *p = PTR;
        int a = at<int>(p, 7236);
        if (a != 8 && a != 3)
            at<unsigned char>(p, 505) = 1;
        break;
    }
    case 124:
        at<int>(PTR, 2352) = v;
        break;
    case 125: {
        void *p = PTR;
        at<int>(p, 1500) = MusicTrackNumber((char *)p + 6736, at<int>(p, 7244));
        break;
    }
    case 126:
        at<unsigned char>(PTR, 1507) = v != 0;
        break;
    case 127:
        at<int>(PTR, 7248) = v;
        break;
    case 201: {
        void *p = PTR;
        at<int>(p, 2364) = v;
        at<int>(p, 7516) = v;
        break;
    }
    case 202: {
        void *p = PTR;
        at<int>(p, 2360) = v;
        at<int>(p, 2392) = 1;
        at<int>(p, 2384) = 0;
        break;
    }
    case 203: {
        void *p = PTR;
        at<int>(p, 2384) = 1;
        at<int>(p, 2392) = 2;
        break;
    }
    case 204:
        at<int>(PTR, 2376) = v;
        break;
    case 205: {
        void *p = PTR;
        int k = v * 4;
        at<int>(p, 2392) = 5;
        at<int>(p, 2376) = v;
        at<int>(p, 7516) = *(int *)(at<int>(p, 7500) + k);
        int a1 = *(int *)(at<int>(p, 7504) + k);
        at<int>(p, 1232) = a1;
        at<int>(p, 2360) = *(int *)(at<int>(p, 7496) + k);
        at<int>(p, 1500) = RaceMusicMenuForCourse((char *)p + 6736, a1);
        break;
    }
    case 207: {
        void *p = PTR;
        int k = 6;

        at<unsigned char>(p, 2372) = 0;
        if (!v)
            k = 7;
        at<int>(p, 2392) = k;
        break;
    }
    case 208: {
        void *p = PTR;
        at<int>(p, 2368) = v;
        at<int>(p, 1232) = v;
        at<int>(p, 1500) = RaceMusicMenuForCourse((char *)p + 6736, v);
        break;
    }
    case 209:
        at<int>(PTR, 2392) = 8;
        break;
    case 288:
        at<int>(PTR, 2392) = 9;
        break;
    }
}
#undef PTR
}
}

/* ---- menuJ ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* menuJ fragment: TU 119 menu movie scene function f_0702cc. */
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
struct S6 { short v[6]; };

extern "C" {
int sprintf(char *, const char *, ...);
void _ZdlPv(void *);
extern V4 D_1a5e70, D_1a5e80;
extern I9 D_1a5e30;
extern S4 D_1a5e54;
extern S6 D_1a5e5c;
extern char D_1a5e90[]; /* "%02d/25]" */
extern char D_1a5e9c[]; /* "[" */
extern char kFmtD[]; /* "%d" */
extern unsigned int g_padPressed;
extern char g_menuBgm[];

extern "C" void _Z13BeginCallListv(void);
extern "C" void _Z11EndCallListv(void);
extern "C" int _Z17NextCallListStartv(void);
extern "C" void _Z13CloseCallListPj(int);
void f_01f234(void *, int);
void f_01e5d0(void *, void *);
extern "C" void _ZN5CView8SetEuler(float, float, float);
extern "C" void _ZN5CView5Apply(void *);
float TanRational(float);
void f_118380(float);
void f_11817c(int);
void GuEnable(int);
void GuDisable(int);
void GuBlendFunc(int, int, int, int, int);
void f_118738(int, int);
void f_1187d8(int, int);
void f_1187fc(int, float);
int f_0cac88(int, int, void *, int);
void f_026bc8(void *, int, int, int);
int f_01fad0(int);
int f_01f9bc(int);
int f_01f9d8(int);
int f_01f9f4(int);
void ResetStyle(void *);
void SetTextures(void *, void *);
void SelectFirstGlyphSet(void *, int);
void DrawKanaProportional(void *, int, int, float, float, float, float, int, char *);
extern "C" void _Z19FinishStreamChanneli(int);
void RcoViewerRestoreScreen(void *);
void f_0e5a1c(void *);
void f_0e5a60(void *, float);
float f_0e62d0(void *);
extern "C" void _Z14StartMenuMusicPvii(void *, int, int);
void *SwgMovieGetTextDrawer(void *);
void SwgSetTextRef(void *, int, int);
void SwgSetText(void *, int, char *, int);
void *SwgDrawText(void *, int, int, float, float, float, float, int, int, void *);
void *SwgDrawTextFading(void *, int, int, float, float, float, float, int, int, void *, float, float);
extern "C" int _Z11GetLanguagev(void);
void SendTextureToGe(void *, int);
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
    f_118738(7, 1);
    f_1187d8(1, 1);
    f_1187fc(0, z);
    GuDisable(10);
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuDisable(1);
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
}

static inline void rot2(V2 v, float a, float *o0, float *o2)
{
    *o0 = v.x * VCos(a) - v.z * VSin(a);
    *o2 = v.x * VSin(a) + v.z * VCos(a);
}

extern "C" {

/* @draft 0x0702cc us f_0702cc
   WHAT IT DOES: menu movie 3D scene step for mode (0..5) of the parent record: mode 3 advances the
   intro fade/transition object (counter at +532, timer float at +528) drawing the fade rectangles,
   progress sprites and labels and releasing the object at the end; the other modes set up the
   camera and light (fov 60, or 45 in mode 4), project the selected model with the colour pair
   chosen from the per-slot tables, and for modes 1 and 5 draw the "NN/25]" page counter.
   HOW: the owner pointer is read again at each use; a locked entry is blacked out by code written in both the
   mode 1 and the mode 5 arm, and the model's colour block (+288) is a pointer local to each place that uses it.
   Remaining difference: 4692 of 4676 bytes, 1050 of 1173 words. Retail holds the mode in s4 and the object
   in s5, here s5 and s6: one more value ahead of them in global allocation. */
struct Rgba {
    unsigned char r, g, b, a;
};
struct ModelPalette {
    char pad0[148];
    Rgba tint[3]; /* +148 */
    Rgba body[3]; /* +160 */
};
struct ColourBlock {
    int m0;
    int m4;
    int variant; /* +8 */
    int lit;     /* +12 */
    char pad16[1612 - 16];
    int body1; /* +1612 */
    int body0; /* +1616 */
};
struct Direction {
    float x, y, z;
};
#undef OWNER
#define OWNER at<char *>(self, 12)
void f_0702cc(void *self, int mode)
{
    if (mode == 3) {
        void *obj = at<void *>(OWNER, 524);
        if (!obj)
            return;
        if (at<int>(OWNER, 532) == at<int>(OWNER, 928))
            return;
        if (at<float>(OWNER, 528) == -3.0f) {
            if (at<bool>(OWNER, 865))
                return;
            at<int>(OWNER, 532) = at<int>(OWNER, 532) + 1;
            at<bool>(OWNER, 865) = true;
            _Z19FinishStreamChanneli(0);
            if (at<int>(OWNER, 532) != at<int>(OWNER, 928))
                return;
            at<int>(OWNER, 532) = 0;
            at<int>(OWNER, 928) = 0;
            RcoViewerRestoreScreen(obj);
            _ZdlPv(obj);
            at<int>(OWNER, 932) = -1;
            at<bool>(OWNER, 864) = true;
            at<int>(OWNER, 524) = 0;
            _Z14StartMenuMusicPvii(g_menuBgm, at<int>(OWNER, 7236), at<unsigned char>(OWNER, 7532));
            return;
        }
        if (at<float>(OWNER, 528) >= 0.0f) {
            _Z11EndCallListv();
            f_0e5a60(obj, at<float>(OWNER, 528));
            _Z13BeginCallListv();
            geSetup(0.0f);
            int sel = at<int>(OWNER, at<int>(OWNER, 532) * 4 + 932);
            void *o = SwgMovieGetTextDrawer(OWNER + 4);
            if (at<float>(OWNER, 528) > 360.0f) {
                I9 tbl = D_1a5e30;
                int a = (int)((at<float>(OWNER, 528) - 360.0f) * 255.0f / 60.0f);
                if (a > 255)
                    a = 255;
                S6 r;
                S4 q = D_1a5e54;
                r.v[0] = 0; r.v[1] = 0; r.v[2] = 0; r.v[3] = 96; r.v[4] = 128; r.v[5] = 0;
                SendTextureToGe(at<void *>(OWNER, tbl.v[at<unsigned char>(OWNER, sel + 5721)] * 4 + 2396), 0);
                _Z18DrawTexturedRect2DPK5Pos16PK4UV16j(&r, &q, (a << 24) + 0xffffff);
            }
            if (at<float>(OWNER, 528) > 360.0f) {
                int w = (int)((at<float>(OWNER, 528) - 360.0f) * 460.0f / 90.0f);
                if (w > 460)
                    w = 460;
                w += 10;
                S6 r;
                r.v[0] = 10; r.v[1] = 250; r.v[2] = 0; r.v[3] = w; r.v[4] = 251; r.v[5] = 0;
                _Z10DrawRect2DPK5Pos16j(&r, -1);
            }
            GuEnable(9);
            if (_Z11GetLanguagev() == 2 || _Z11GetLanguagev() == 4)
                SwgDrawText(o, 390, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x4c6a82, 480, OWNER + 44);
            else
                SwgDrawText(o, 420, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x4c6a82, 480, OWNER + 44);
            if (at<float>(OWNER, 528) > 30.0f) {
                float shown = (float)((double)(at<float>(OWNER, 528) - 30.0f) * 0.1);
                float alpha = 1.0f;
                if (at<float>(OWNER, 528) > 240.0f)
                    alpha -= (at<float>(OWNER, 528) - 240.0f) / 60.0f;
                if (alpha < 0.0f)
                    alpha = 0.0f;
                SwgDrawTextFading(o, 50, 70, 1.0f, 1.0f, 1.0f, alpha, 0x4c6a81, 480, OWNER + 44, shown, 0.2f);
            }
            if (at<float>(OWNER, 528) > 480.0f) {
                float shown = (float)((double)(at<float>(OWNER, 528) - 480.0f) * 0.1);
                SwgSetTextRef(o, 0, at<unsigned char>(OWNER, sel + 5661) + 0xd5af24);
                SwgSetTextRef(o, 1, sel + 0xd5a750);
                SwgDrawTextFading(o, 12, 226, 1.0f, 1.0f, 1.0f, 1.0f, 0x2dd27f, 480, OWNER + 44, shown, 0.2f);
            }
            if (at<float>(OWNER, 528) > 630.0f) {
                float shown = (float)((double)(at<float>(OWNER, 528) - 630.0f) * 0.1);
                SwgSetTextRef(o, 0, at<unsigned char>(OWNER, sel + 5841) + 0xd5af21);
                SwgDrawTextFading(o, 12, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x2dd280, 480, OWNER + 44, shown, 0.2f);
            }
            if (at<float>(OWNER, 528) > 700.0f) {
                char buf[256];
                float shown = (float)((double)(at<float>(OWNER, 528) - 700.0f) * 0.1);
                sprintf(buf, kFmtD, ConvertSpeed(at<int>(OWNER, sel * 4 + 6144)));
                SwgSetText(o, 0, buf, 0);
                SwgDrawTextFading(o, 150, 254, 1.0f, 1.0f, 1.0f, 1.0f, 0x2dd281, 480, OWNER + 44, shown, 0.2f);
            }
            if (at<float>(OWNER, 528) < 100.0f) {
                int a = (int)(255.0f - at<float>(OWNER, 528) * 255.0f / 100.0f);
                if (a > 255)
                    a = 255;
                S6 r = D_1a5e5c;
                _Z10DrawRect2DPK5Pos16j(&r, a << 24);
            }
            if (f_0e62d0(obj) - 100.0f <= at<float>(OWNER, 528)) {
                float fadeStart = f_0e62d0(obj) - 100.0f;
                int a = (int)((at<float>(OWNER, 528) - fadeStart) * 255.0f / 100.0f);
                if (a > 255)
                    a = 255;
                S6 r = D_1a5e5c;
                _Z10DrawRect2DPK5Pos16j(&r, a << 24);
            }
        } else {
            geSetup(0.0f);
            S6 r = D_1a5e5c;
            _Z10DrawRect2DPK5Pos16j(&r, 0xff000000);
            GuEnable(9);
        }
        at<float>(OWNER, 528) = at<float>(OWNER, 528) + 1.0f;
        if ((g_padPressed & 0x6000) && at<float>(OWNER, 528) > 0.0f)
            at<float>(OWNER, 528) = f_0e62d0(obj);
        if (f_0e62d0(obj) <= at<float>(OWNER, 528)) {
            at<float>(OWNER, 528) = -6.0f;
            f_0e5a1c(obj);
        }
        return;
    }

    if (!at<int>(OWNER, 1204))
        return;
    if (!at<unsigned char>(OWNER, 7513))
        return;
    if (mode == 1) {
        if (at<int>(OWNER, 7228) != 555 && at<int>(OWNER, 7236) == 3 && !at<unsigned char>(OWNER, 2389)) {
            char *owner = OWNER;
            at<unsigned char>(owner, 7532) = 2;
            at<unsigned char>(owner, 2389) = 1;
        }
    }
    V4 cam = D_1a5e70;
    V4 rot = D_1a5e80;
    C8 c;
    c.v[0] = 0; c.v[1] = 0; c.v[2] = 0; c.v[3] = 0; c.v[4] = 0; c.v[5] = 0; c.v[6] = 0; c.v[7] = 0;
    int live = 1;
    int cur = 0;
    float fov = 60.0f;
    if (mode == 4) {
        cam.v[1] = 1500.0f;
        cam.v[2] = 5680.0f;
        rot.v[0] = -0.2f;
        fov = 45.0f;
    }
    c.v[5] = at<float>(self, 36);
    at<float>(self, 36) += 0.0087266443f;
    char *view = at<char *>(OWNER, 516);
    char *model = at<char *>(OWNER, 512);
    int *material = &at<int>(model, 1968);
    char *place = at<char *>(OWNER, 1192);
    int carList = at<int>(OWNER, 508);
    _Z11EndCallListv();
    _Z13BeginCallListv();
    f_118380(50.0f);
    Direction light;
    light.x = 0.24789f;
    light.y = 0.8369f;
    light.z = -0.488006f;
    Direction *dir = &at<Direction>(model, 1936);
    dir->x = light.x;
    dir->y = light.y;
    dir->z = light.z;
    material[0] = 0xaaaaaa;
    material[2] = 0xaaaaaa;
    at<int>(model, 1984) = 0x8c8c8c;
    GuEnable(11);
    GuDisable(12);
    GuDisable(13);
    GuDisable(14);
    GuEnable(10);
    f_11817c(0xff000000);
    at<int>(view, 0) = 0;
    at<int>(view, 4) = 0;
    at<int>(view, 8) = 0;
    float half = fov * 3.1415927f / 180.0f * 0.5f;
    at<float>(view, 480) = half;
    float tn = TanRational(half);
    int W = 480, H = 272;
    at<float>(view, 484) = 1.7647059f;
    at<float>(view, 488) = 300.0f;
    at<float>(view, 492) = 2000000.0f;
    at<int>(view, 516) = 2048;
    at<int>(view, 512) = 2048;
    at<int>(view, 504) = at<int>(view, 500) * W;
    at<int>(view, 508) = H;
    at<float>(view, 496) = 1.0f / tn;
    at<float>(view, 520) = (float)W * 0.5f;
    at<float>(view, 524) = (float)H * 0.5f;
    *(V4 *)view = cam;
    _ZN5CView8SetEuler(-rot.v[0], -rot.v[1], -rot.v[2]);
    _ZN5CView5Apply(view);
    _Z11EndCallListv();
    f_01f234(model, 1911);
    switch (mode) {
    case 0:
    case 3:
        break;
    case 1:
        if (!(at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 2236) && at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 1400))) {
            _Z13BeginCallListv();
            material[2] = 0;
            material[0] = 0;
            at<int>(model, 1984) = 0;
            _Z11EndCallListv();
            live = 0;
            ColourBlock *colour = &at<ColourBlock>(model, 288);
            colour->lit = 0;
        }
        cur = at<int>(OWNER, 1204);
        break;
    case 2:
        cur = at<int>(OWNER, 1204);
        break;
    case 4:
        cur = at<int>(OWNER, 1228);
        break;
    case 5:
        if (((at<int>(OWNER, 1204) - 1) % 9 >= 3 || at<int>(OWNER, 1204) == 57) &&
            !(at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 2236) && at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 1400))) {
            _Z13BeginCallListv();
            material[2] = 0;
            material[0] = 0;
            at<int>(model, 1984) = 0;
            _Z11EndCallListv();
            live = 0;
            ColourBlock *colour = &at<ColourBlock>(model, 288);
            colour->lit = 0;
        }
        cur = at<int>(OWNER, 1204);
        break;
    }
    if (place)
        rot2(*(V2 *)(place + 4), at<float>(self, 36) * 0.6366197f, &c.v[0], &c.v[2]);
    *(C8 *)model = c;
    f_01e5d0(model, view + 288);
    ColourBlock *colour = &at<ColourBlock>(model, 288);
    {
        int variant = at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 5781);
        colour->variant = (variant == 3) ? 0 : variant;
    }
    if (cur && live) {
        int variant = at<unsigned char>(OWNER, cur + 5781);
        variant = (variant == 3) ? 0 : variant;
        if (at<int>(OWNER, cur * 4 + 1592) == 0) {
            ModelPalette *pal = at<ModelPalette *>(model, 288);
            colour->body1 = colour->body0 = pal->body[variant].r | (pal->body[variant].g << 8) | (pal->body[variant].b << 16);
            f_026bc8(model + 2000, pal->tint[variant].r, pal->tint[variant].g, pal->tint[variant].b);
        } else {
            colour->body1 = colour->body0 = f_01fad0(at<int>(OWNER, cur * 4 + 1592) - 1);
            int r = f_01f9bc(at<int>(OWNER, cur * 4 + 1592) - 1);
            int g = f_01f9d8(at<int>(OWNER, cur * 4 + 1592) - 1);
            int b = f_01f9f4(at<int>(OWNER, cur * 4 + 1592) - 1);
            f_026bc8(model + 2000, r, g, b);
        }
    }
    {
        int start = _Z17NextCallListStartv();
        _Z13CloseCallListPj(f_0cac88(carList, 2, view, start));
    }
    _Z13BeginCallListv();
    if (mode == 1 || mode == 5) {
        if (cur && live) {
            geSetup(0.0f);
            char buf[256];
            char style[16];
            sprintf(buf, D_1a5e90, at<int>(OWNER, cur * 4 + 1592) + 1);
            ResetStyle(style);
            SelectFirstGlyphSet(style, 0);
            SetTextures(style, OWNER + 44);
            sprintf(buf, D_1a5e90, at<int>(OWNER, cur * 4 + 1592) + 1);
            DrawKanaProportional(style, 474, 38, 0.0f, 0.0f, 0.0f, 1.0f, 2, buf);
            DrawKanaProportional(style, 428, 38, 0.0f, 0.0f, 0.0f, 1.0f, 2, D_1a5e9c);
            if ((g_padPressed & 1) && at<int>(OWNER, 7228) != 551) {
                at<unsigned>(OWNER, cur * 4 + 1592)++;
                if (at<unsigned>(OWNER, cur * 4 + 1592) >= 25)
                    at<unsigned>(OWNER, cur * 4 + 1592) = 0;
            }
        }
    }
}

}
}

/* ---- menuI ---- */
#undef W
#undef B
#undef FLD
#undef DBL
/* menuI fragment: TU 119 large menu movie function f_06e8c8. */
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
void f_046910(int, int, const char *, int);
void SwgDrawTextCentred(int, int, int, float, float, float, float, int, int, void *);
void SwgDrawText(int, int, int, float, float, float, float, int, int, void *);
void SwgDrawTextScaled(int, int, int, int, int, void *, float, float, float, float, float, float);
int f_077de4(void *, int, int, int);
int f_06b748(int);
int GetSpeedUnitMph(void);
int ConvertSpeed(int);
int TourFirstLineTextId(int);
int TourSecondLineTextId(int);
int TourScrollingLineTextId(int);
void DrawKanaProportionalNoAlign(void *, int, int, int, float, float, float, float, char *);
extern unsigned g_padReader[];
extern char D_2400c5;
extern float g_menuScrollStep, D_1a51d8, D_1a51dc, D_1a51e0, D_1a51e4, D_1a51e8;
extern char kFmtDDot03d[]; /* "%d.%03d" */
extern char kFmtD[]; /* "%d" */
extern char D_1a5d8c[]; /* "999+" */
extern char D_1a5d9c[]; /* "9999K+/9999M" */
extern char D_1a5dac[]; /* "9999K+/%04dM" */
extern char D_1a5dbc[]; /* "WT%02d.CS%02d.CR/%d/%d/%d/%d/%d/%d.SP.%d.PC%c." */
extern char D_1a5dec[]; /* "WF%s.D%s.C%c." */
extern char D_1a5dfc[]; /* "%04dK/%04dM" */
extern char kFmt03d[]; /* "%03d" */
extern char D_1a5e10[]; /* "%s   %d%%(%d)" */
extern char D_1a5e20[]; /* "%d %s" */
extern char kFmt02d[]; /* "%02d" */
struct SA { unsigned w; unsigned char b; char z[11]; };
struct SB { unsigned w0, w1, w2; unsigned char b; char z[3]; };
struct T8 { int v[8]; };
extern T8 D_1a52d4;

/* @draft 0x06e8c8 us f_06e8c8
   WHAT IT DOES: menu movie item draw/update for one numbered widget. Parses the item id after the 4-char
   prefix of the name with atoi and dispatches over a large case list: ids of 100000000 and up pick a text id
   (through SwgSetTextRef) and run the common scroll update (SwgMeasureText / SwgDrawTextScrollingLine); smaller ids
   either return early or build a text id / formatted number string (sprintf) and print it with SwgSetTextRef /
   SwgSetText / f_046910, or draw a sprite with SwgDrawText / SwgDrawTextCentred / SwgDrawTextScaled; id 5000014
   builds the win-record strings (WT.. / WF..) and draws them with DrawKanaProportionalNoAlign. Returns 1 when it drew a
   sprite or finished early, 0 after printing text.
   HOW: one function-wide t holds the value being printed and one i the loop counts and row numbers; the owner
   pointer is read again at every use, and each case writes its own SwgSetTextRef.
   The ids are decimal in groups of thousands. Labels whose arm only returns 0 leave no compare when they sit
   at a leaf of the compare tree; the balance of the tree still counts them, which gives how many there are and
   between which ids. Those whose value is not fixed by that are marked "leaf label".
   Remaining difference: 6620 of 6660 bytes, 1272 of 1665 words. Retail holds the text style's address in s5
   and the constant 3 in s6, here s4 and s5; the other names follow. The case tree's hidden
   labels are inferred from its balance, not seen. */
struct ItemSlots {
    unsigned char slot[10];
};
struct PlayerName {
    char c[8];
};
#undef OWNER
#define OWNER at<char *>(self, 12)
#define OWNER_LIST(o) at<int *>(OWNER, o)[at<int>(OWNER, 2376)]
#define PLAYER(i) ((PlayerName *)(OWNER + 7308))[i]
#define DRAW_SPRITE(id) SwgDrawText(h, (int)fx, (int)fy, f2, f3, f4, f5, (id), 480, OWNER + 44)
#define DRAW_CENTRED(id) SwgDrawTextCentred(h, (int)fx, (int)fy, f2, f3, f4, f5, (id), 480, OWNER + 44)
/* selects text t for the scrolling line and starts the scroll again when it changed */
#define SELECT_LINE_TEXT { \
    SwgSetTextRef(h, 0, t); \
    if (t != at<int>(self, 44)) { \
        at<int>(self, 44) = t; \
        at<int>(OWNER, 444) = 0; \
        at<int>(OWNER, 448) = 0; \
    } }
#define PRINT_BEST_LAP_MPH { \
    float mph = (float)at<unsigned>(OWNER, t * 4 + 4620) / D_1a51d8; \
    int whole = (int)mph; \
    int part = (int)((mph - (float)whole) * D_1a51dc); \
    sprintf(buf, kFmtDDot03d, whole, part % 1000); \
    SwgSetText(h, 0, buf, 0); }
int f_06e8c8(void *self, const char *name, float fx, float fy, float f2, float f3, float f4, float f5)
{
    char buf[256];
    Win w;
    int t, i;
    int mode = 3;
    ResetStyle(&w);
    if (at<int>(self, 4) == 0)
        mode = 1;
    else if (at<int>(self, 4) == 20)
        mode = 2;
    SetTextures(&w, OWNER + 44);
    int h = SwgMovieGetTextDrawer(OWNER + 4);
    int n = atoi(name + 4);
    if (n > 99999999) {
        at<bool>(OWNER, 452) = true;
        switch (n) {
        case 103001009:
            t = at<int>(OWNER, 1232) + 113003000;
            SELECT_LINE_TEXT
            break;
        case 103002009:
            t = at<unsigned char>(OWNER, at<int>(OWNER, 1228) + 5661) + 114005000;
            SELECT_LINE_TEXT
            break;
        case 103003012:
            if (at<int>(OWNER, 7236) == 6) {
                if ((at<int>(OWNER, 1204) - 1) % 9 >= 3 || at<int>(OWNER, 1204) == 57) {
                    if (!at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 2236))
                        return 1;
                    if (!at<unsigned char>(OWNER, at<int>(OWNER, 1204) + 1400))
                        return 1;
                }
            }
            t = at<int>(OWNER, at<int>(OWNER, 7520) * 4 + 5904);
            SELECT_LINE_TEXT
            break;
        case 103004007:
            t = at<int>(OWNER, 7244) + 117005000;
            if (t == 117005006)
                t = 117005008;
            else if (t == 117005007)
                t = 117005009;
            SELECT_LINE_TEXT
            break;
        case 103004008:
            t = f_077de4(OWNER + 6736, at<int>(OWNER, 7244), at<int>(OWNER, 7248), 2);
            SELECT_LINE_TEXT
            break;
        case 104010011:
            t = f_06b748(at<int>(OWNER, 2352));
            if (t == 255)
                t = 104010005;
            else if (t == 0)
                t = 104010003;
            else
                t += 113003000;
            SELECT_LINE_TEXT
            break;
        case 104016001:
            if (D_2400c5) {
                DRAW_SPRITE(104016004);
                return 1;
            }
            break;
        case 105005007:
            t = TourScrollingLineTextId(at<int>(OWNER, 1240));
            SELECT_LINE_TEXT
            break;
        case 105006007: /* leaf label, above 105005007 */
            break;
        }
        int width = SwgMeasureText(h, n, 480);
        if (n != at<int>(self, 40)) {
            at<int>(self, 40) = n;
            at<int>(OWNER, 444) = 0;
            at<int>(OWNER, 448) = 0;
        }
        if (width < 480)
            return 0;
        if (g_padReader[3] & 0x100)
            at<int>(OWNER, 448) = 121;
        if (at<int>(OWNER, 448) > 120) {
            if (g_padReader[0] & 0x200)
                at<float>(OWNER, 444) += g_menuScrollStep;
            else if (g_padReader[0] & 0x100)
                at<float>(OWNER, 444) -= g_menuScrollStep + g_menuScrollStep;
            else
                at<float>(OWNER, 444) -= g_menuScrollStep;
        } else
            at<int>(OWNER, 448) = at<int>(OWNER, 448) + 1;
        SwgDrawTextScrollingLine(h, (int)fx, (int)fy, f2, f3, f4, f5, n, 0, 480, 150, OWNER + 44, &at<float>(OWNER, 444));
        return 1;
    }
    if (at<unsigned char>(OWNER, 505)) {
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
    if (at<unsigned char>(OWNER, 2389)) {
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
    if (at<unsigned char>(OWNER, 7524))
        return 1;
    switch (n) {
    case 2007001:
        f_046910(h, 0, at<int>(OWNER, 3652) == 1 ? OWNER + 1863 : OWNER + 1539, 0);
        return 0;
    case 3001007:
        t = at<int>(OWNER, 1232);
        if (t >= 25)
            t -= 24;
        if (GetSpeedUnitMph()) {
            PRINT_BEST_LAP_MPH
            return 0;
        }
        sprintf(buf, kFmtD, ConvertSpeed(at<int>(OWNER, t * 4 + 4620)));
        SwgSetText(h, 0, buf, 0);
        return 0;
    case 3001008:
    case 6034003:
        t = at<int>(OWNER, 1232);
        if (t >= 25)
            t -= 24;
        t += 13001000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 3003003:
        if (at<int>(OWNER, 1204) == 58) {
            DRAW_CENTRED(3003015);
            return 1;
        }
        SwgSetTextRef(h, 0, TourFirstLineTextId(at<int>(OWNER, at<int>(OWNER, 1204) * 4 + 6384)));
        SwgSetTextRef(h, 1, TourSecondLineTextId(at<int>(OWNER, at<int>(OWNER, 1204) * 4 + 6384)));
        return 0;
    case 3003007:
        t = at<unsigned char>(OWNER, at<int>(OWNER, 7520) + 5661) + 14004004;
        SwgSetTextRef(h, 0, t);
        t = at<int>(OWNER, 7520) + 14002000;
        SwgSetTextRef(h, 1, t);
        return 0;
    case 3003008:
        t = at<unsigned char>(OWNER, at<int>(OWNER, 7520) + 5841) + 14004001;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 3003009:
        sprintf(buf, kFmtD, ConvertSpeed(at<int>(OWNER, at<int>(OWNER, 7520) * 4 + 6144)));
        SwgSetText(h, 0, buf, 0);
        return 0;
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
    case 6042008: /* leaf label: the only id left between 6042007 and 6042009 */
        return 0;
    case 3004005:
        t = f_077de4(OWNER + 6736, at<int>(OWNER, 7244), at<int>(OWNER, 7248), 1);
        if (t == 0)
            return 1;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 3004006:
        t = at<int>(OWNER, 7244) + 17002000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 3005008:
        t = TourSecondLineTextId(at<int>(OWNER, 1240));
        SwgSetTextRef(h, 0, t);
        return 0;
    case 3005009:
        t = at<int>(OWNER, 1236) + n;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 3005015:
        if (at<int>(OWNER, 1500) == 0)
            t = 17003044;
        else if (at<int>(OWNER, 1500) == 255)
            t = 17007006;
        else
            t = at<int>(OWNER, 1500) + 17003007;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 4003009:
        return 1;
    case 4003010:
        return 1;
    case 4003011:
        return 1;
    case 4008004:
        t = at<int>(OWNER, 7244) + 17001000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 4010009:
        t = f_06b748(at<int>(OWNER, 2352));
        if (t == 0)
            t = 4010002;
        else if (t == 255)
            t = 4010004;
        else
            t += 13001000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 4010010:
        t = f_06b748(at<int>(OWNER, 2352));
        if (t == 0 || t == 255)
            return 1;
        if (GetSpeedUnitMph()) {
            PRINT_BEST_LAP_MPH
            return 0;
        }
        sprintf(buf, kFmtD, ConvertSpeed(at<int>(OWNER, t * 4 + 4620)));
        SwgSetText(h, 0, buf, 0);
        return 0;
    case 5001003:
    case 5002002:
        f_046910(h, 0, OWNER + 1539, 0);
        return 0;
    case 5002001:
        f_046910(h, 0, OWNER + 1539, 0);
        return 0;
    case 5001004:
        SwgSetText(h, 0, OWNER + 1547, 0);
        return 0;
    case 5001005:
        SwgSetText(h, 0, OWNER + 1565, 0);
        return 0;
    case 5001006: {
        int won[7] = {0, 0, 0, 0, 0, 0, 0};
        SA points;
        SB distance;
        points.w = *(unsigned *)D_1a5d8c;
        points.b = D_1a5d8c[4];
        __builtin_memset(points.z, 0, 11);
        distance.w0 = ((unsigned *)D_1a5d9c)[0];
        distance.w1 = ((unsigned *)D_1a5d9c)[1];
        distance.w2 = ((unsigned *)D_1a5d9c)[2];
        distance.b = D_1a5d9c[12];
        __builtin_memset(distance.z, 0, 3);
        int shown = 0;
        int complete = '-', all = '-';
        t = 0;
        for (i = 1; i < at<unsigned char>(OWNER, 4376); i++)
            if (at<int>(OWNER, 2336) >= at<unsigned char>(OWNER, i + 3704))
                t++;
        for (i = 1; i < at<unsigned char>(OWNER, 5660); i++)
            if (at<unsigned char>(OWNER, i + 2296) && at<unsigned char>(OWNER, i + 1460))
                shown++;
        int group = 0;
        for (i = 1; i < at<unsigned char>(OWNER, 6624); i++) {
            if ((i - 1) % 9 == 0 && i != 1)
                group++;
            if (at<unsigned char>(OWNER, i + 2236) && at<unsigned char>(OWNER, i + 1400))
                won[group]++;
        }
        if (at<unsigned char>(OWNER, 2293) && at<unsigned char>(OWNER, 1457))
            complete = '+';
        if (at<unsigned>(OWNER, 2232) < 1000)
            sprintf((char *)&points, kFmt03d, at<unsigned>(OWNER, 2232));
        if (at<float>(OWNER, 2228) < D_1a51e0) {
            int km = (int)(at<float>(OWNER, 2228) * D_1a51e4);
            if (km >= 10000)
                sprintf((char *)&distance, D_1a5dac, (int)at<float>(OWNER, 2228));
            else
                sprintf((char *)&distance, D_1a5dfc, km, (int)at<float>(OWNER, 2228));
        }
        if (t == at<unsigned char>(OWNER, 4376) - 1 && shown == 24 && won[0] == 9 && won[1] == 9 && won[2] == 9 &&
            won[3] == 9 && won[4] == 9 && won[5] == 9 && won[6] == 4)
            all = '+';
        int x = (int)fx, y = (int)fy;
        sprintf(buf, D_1a5dbc, t, shown, won[0], won[1], won[2], won[3], won[4], won[5], won[6], complete);
        DrawKanaProportionalNoAlign(&w, x, y, mode, f2, f3, f4, f5, buf);
        sprintf(buf, D_1a5dec, (char *)&points, (char *)&distance, all);
        DrawKanaProportionalNoAlign(&w, x, y + 10, mode, f2, f3, f4, f5, buf);
        return 1;
    }
    case 5002003:
        if (at<int>(OWNER, 868) == 0)
            return 1;
        SwgSetTextRef(h, 0, TourFirstLineTextId(at<int>(OWNER, 868)));
        SwgSetTextRef(h, 1, TourSecondLineTextId(at<int>(OWNER, 868)));
        return 0;
    case 5002004:
        if (at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4377) < 4)
            t = at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4377) + n;
        else
            t = 5002027;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5002009:
        if (at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4328) != 1)
            return 1;
        if (at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4280) == 58) {
            DRAW_SPRITE(5002024);
            return 1;
        }
        t = at<unsigned char>(OWNER, at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4280) + 5661) + n;
        SwgSetTextRef(h, 0, t);
        t = at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4280) + 14001000;
        SwgSetTextRef(h, 1, t);
        return 0;
    case 5002017:
        t = at<int>(OWNER, at<int>(OWNER, 872) * 4 + 876) + 13001000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5002018:
        t = at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4280) + 18001000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5002019: {
        int kind = at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4328);
        t = at<unsigned char>(OWNER, at<int>(OWNER, 868) + 4280);
        if (kind == 3) {
            if (t == 1)
                t = 3;
            else if (t == 3)
                t = 4;
            else if (t == 4)
                t = 1;
        } else if (kind == 4)
            t += 4;
        t += 18002000;
        SwgSetTextRef(h, 0, t);
        return 0;
    }
    case 5002020: {
        if (at<int>(OWNER, at<int>(OWNER, 7252) * 4 + 7256) <= 0)
            return 1;
        T8 tbl = D_1a52d4;
        t = at<int>(OWNER, at<int>(OWNER, 7252) * 4 + 7256) - 1;
        SwgSetTextRef(h, 0, tbl.v[t]);
        return 0;
    }
    case 5002021: {
        if (at<int>(OWNER, 868) <= 0)
            return 1;
        int before = at<int>(OWNER, 2336) - at<unsigned char>(OWNER, at<int>(OWNER, 868) + 3656);
        if (before < at<unsigned char>(OWNER, 6733) && at<int>(OWNER, 2336) >= at<unsigned char>(OWNER, 6733)) {
            DRAW_CENTRED(5002026);
            return 1;
        }
        if (before < at<unsigned char>(OWNER, 6734) && at<int>(OWNER, 2336) >= at<unsigned char>(OWNER, 6734)) {
            DRAW_CENTRED(n + 7);
            return 1;
        }
        return 0;
    }
    case 5002022: {
        int car = at<int>(OWNER, at<int>(OWNER, 900) * 4 + 904);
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
        SwgSetTextRef(h, 1, TourFirstLineTextId(at<int>(OWNER, at<int>(OWNER, 900) * 4 + 904)));
        SwgSetTextRef(h, 2, TourSecondLineTextId(at<int>(OWNER, at<int>(OWNER, 900) * 4 + 904)));
        return 0;
    }
    case 5002023:
        t = (int)(at<float>(OWNER, 2228) * D_1a51e4);
        if (t >= 10000)
            t = 9999;
        sprintf(buf, kFmtD, ConvertSpeed(t));
        SwgSetText(h, 0, buf, 0);
        return 0;
    case 5002025:
    case 5006004:
    case 15001041:
    case 15004040:
        t = at<int>(OWNER, 1348);
        sprintf(buf, kFmtD, t);
        SwgSetText(h, 0, buf, 0);
        return 0;
    case 5005004:
        t = at<int>(OWNER, 1240);
        t = TourFirstLineTextId(t);
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5005005:
        t = at<int>(OWNER, 1240);
        t = TourSecondLineTextId(t);
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5005006:
        t = ((ItemSlots *)(OWNER + 3800))[at<int>(OWNER, 1240)].slot[1];
        t += 13002000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5005009:
        if (at<int>(OWNER, 1240) != 255)
            t = at<unsigned char>(OWNER, at<int>(OWNER, 1240) + 3752);
        else
            t = at<unsigned char>(OWNER, at<int>(OWNER, 1228) + 5661);
        t += 14004004;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5005013 ... 5005017:
        t = n - 5005011;
        t = ((ItemSlots *)(OWNER + 3800))[at<int>(OWNER, 1240)].slot[t];
        t += 13002000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5006005:
        t = at<int>(self, 16) + 3002001;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 5006014:
        t = at<int>(OWNER, 1344);
        sprintf(buf, kFmtD, t);
        SwgSetText(h, 0, buf, 0);
        return 0;
    case 5015007:
        if (at<int>(OWNER, 1228) == 0)
            return 1;
        t = at<int>(OWNER, 1228) + 14002000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 6034002:
        t = at<int>(OWNER, 2364) + 14004004;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 6035007:
        if (at<int *>(OWNER, 7480) == 0)
            return 1;
        if (at<int *>(OWNER, 7488) == 0)
            return 1;
        if (at<int *>(OWNER, 7492) == 0)
            return 1;
        t = OWNER_LIST(7492);
        if (t >= 1000)
            t = 999;
        sprintf(buf, D_1a5e10, OWNER_LIST(7480), OWNER_LIST(7488), t);
        DrawKanaProportionalNoAlign(&w, (int)fx, (int)fy, mode, f2, f3, f4, f5, buf);
        return 1;
    case 6035018 ... 6035025:
        i = n - 6035018;
        if (PLAYER(i).c[0] == 0)
            return 1;
        sprintf(buf, D_1a5e20, i + 1, PLAYER(i).c);
        DrawKanaProportionalNoAlign(&w, (int)fx, (int)fy, 0, f2, f3, f4, f5, buf);
        return 1;
    case 6035026 ... 6035033:
        i = n - 6035026;
        if (PLAYER(i).c[0] == 0)
            return 1;
        sprintf(buf, kFmtD, at<int>(OWNER, i * 4 + 7404));
        SwgSetText(h, 0, buf, 0);
        t = at<int>(OWNER, i * 4 + 7372);
        if (t >= 1000)
            t = 999;
        sprintf(buf, kFmt03d, t);
        SwgSetText(h, 1, buf, 0);
        return 0;
    case 6042004:
        if (at<int *>(OWNER, 7484) == 0)
            return 1;
        sprintf(buf, kFmtD, OWNER_LIST(7484));
        SwgSetText(h, 0, buf, 0);
        sprintf(buf, kFmtD, 8 - OWNER_LIST(7484));
        SwgSetText(h, 1, buf, 0);
        return 0;
    case 6042007:
        sprintf(buf, kFmt02d, at<int>(OWNER, 2376) + 1);
        SwgSetText(h, 0, buf, 0);
        return 0;
    case 6042009:
        if (at<int *>(OWNER, 7500) == 0)
            return 1;
        if (at<int *>(OWNER, 7496) == 0)
            return 1;
        t = OWNER_LIST(7500);
        t += 14004004;
        SwgSetTextRef(h, 0, t);
        t = OWNER_LIST(7496);
        t += 6042013;
        SwgSetTextRef(h, 1, t);
        return 0;
    case 6042012:
        if (at<int *>(OWNER, 7504) == 0)
            return 1;
        t = OWNER_LIST(7504);
        t += 13001000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 6054003 ... 6054010:
        i = n - 6054003;
        if (PLAYER(i).c[0] == 0)
            return 1;
        if (at<int>(OWNER, i * 4 + 7436) == 0) {
            SwgSetTextRef(h, 0, 6054011);
            return 0;
        }
        t = at<int>(OWNER, i * 4 + 7436) + 14002000;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 6061002:
        SwgDrawTextScaled(h, (int)fx, (int)fy, 6061002, 480, OWNER + 44, D_1a51e8, D_1a51e8, f2, f3, f4, f5);
        return 1;
    case 17008001 ... 17008006:
        t = at<int>(OWNER, 7244);
        t = n + t * 6 - 4999;
        SwgSetTextRef(h, 0, t);
        return 0;
    case 17008007:
        SwgSetTextRef(h, 0, 17003045);
        return 0;
    }
    return 0;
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
/* @draft 0x071510 us f_071510
   Remaining difference (13 of 203 words): CarListAllocate takes (list, count) and is called with count 1 (the `li a1,1` that was missing, 101 words before). Allocation figures (allocpri, rule 74): block-local order is by priority, the second scale load B (302: refs 3, span 30) has priority 1 and the quotient A (253: refs 2) 0, so B takes $f2 first; A would go first only if B's span were 31 or more (its priority truncates to 0 and the earlier-born A wins), one instruction of live range the source does not control. Left: the two block-local float pseudos of the 576-byte record init, the quotient D_1a5270 / TanRational (retail $f2) and the second load of the scale (retail $f3), are given $f3 and $f2 here (local-alloc ranks the shorter three-reference scale load first); the store order of the tail follows the swapped registers.
   WHAT IT DOES: constructs a menu object in place: base menu constructor, vtable, the sub-object at +456, ten member objects (_ZN6Select18CCarGetObjMenuDataC1Ev, _ZN6Select15CCarObjMenuDataC1Ev, _ZN6Select13CMainMenuDataC1Ev, _ZN6Select15COptionMenuDataC1Ev x2, _ZN6Select13CSaveMenuDataC1Ev, _ZN6Select17CMainMenuSetData2C1Ev, _ZN6Select16CMusicPlayerDataC1Ev, _ZN6Select26CWirelessRaceEntryListDataC1Ev, _ZN6Select21CWirelessRaceListDataC1Ev), then allocates a 12-byte record, a 2736-byte object and a 576-byte screen-size record (480x272 scaled by D_1a526c) into fields 508/512/516 and starts them with CarListAllocate and CarListSet. */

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
extern const float D_1a5268, D_1a526c, D_1a5270, D_1a5274, D_1a5278, D_1a527c, D_1a5280;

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
        float f = D_1a5268 * D_1a526c;
        at<float>(this, 480) = f;
        float r = TanRational(f);
        int w = 480;
        int h = 272;
        at<float>(this, 496) = D_1a5270 / r;
        at<float>(this, 484) = D_1a5274;
        at<float>(this, 488) = D_1a5278;
        at<float>(this, 492) = D_1a527c;
        at<int>(this, 504) = at<int>(this, 500) * w;
        at<int>(this, 516) = 2048;
        at<float>(this, 532) = D_1a5280;
        at<float>(this, 528) = D_1a5280;
        at<float>(this, 520) = (float)w * D_1a526c;
        at<float>(this, 524) = (float)h * D_1a526c;
        at<int>(this, 512) = 2048;
        at<int>(this, 508) = h;
    }
struct XDer : XBase {
    XSub sub;
    XM1 m1;
    char p1[1172 - 536 - 636];
    XM2 m2;
    char p2[1216 - 1172 - 44];
    XM3 m3;
    char p3[1508 - 1216 - 292];
    XM4 m4;
    char p4[1832 - 1508 - 324];
    XM5 m5;
    char p5[2156 - 1832 - 324];
    XM6 m6;
    char p6[2168 - 2156 - 12];
    XM7 m7;
    char p7[2340 - 2168 - 172];
    XM8 m8;
    char p8[7296 - 2340 - 4956];
    XM9 m9;
    char p9[7468 - 7296 - 172];
    XM10 m10;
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
        at<char>(this, 520) = 0;
        CarListAllocate(at<void *>(this, 508), 1);
        CarListSet(at<void *>(this, 508), 0, at<int>(this, 512), 0, 0);
    }


extern const float D_1a5284, D_1a5288, D_1a528c, D_1a5290, D_1a5294, D_1a5298, D_1a529c;
struct Y576 {
    char b[576];
    Y576() __attribute__((always_inline));
};
inline Y576::Y576() {
        at<int>(this, 500) = 1;
        at<int>(this, 0) = 0;
        at<int>(this, 4) = 0;
        at<int>(this, 8) = 0;
        float f = D_1a5284 * D_1a5288;
        at<float>(this, 480) = f;
        float r = TanRational(f);
        int w = 480;
        int h = 272;
        at<float>(this, 496) = D_1a528c / r;
        at<float>(this, 484) = D_1a5290;
        at<float>(this, 488) = D_1a5294;
        at<float>(this, 492) = D_1a5298;
        at<int>(this, 504) = at<int>(this, 500) * w;
        at<int>(this, 516) = 2048;
        at<float>(this, 532) = D_1a529c;
        at<float>(this, 528) = D_1a529c;
        at<float>(this, 520) = (float)w * D_1a5288;
        at<float>(this, 524) = (float)h * D_1a5288;
        at<int>(this, 512) = 2048;
        at<int>(this, 508) = h;
    }
struct YDer : XBase {
    XSub sub;
    XM1 m1;
    char p1[1172 - 536 - 636];
    XM2 m2;
    char p2[1216 - 1172 - 44];
    XM3 m3;
    char p3[1508 - 1216 - 292];
    XM4 m4;
    char p4[1832 - 1508 - 324];
    XM5 m5;
    char p5[2156 - 1832 - 324];
    XM6 m6;
    char p6[2168 - 2156 - 12];
    XM7 m7;
    char p7[2340 - 2168 - 172];
    XM8 m8;
    char p8[7296 - 2340 - 4956];
    XM9 m9;
    char p9[7468 - 7296 - 172];
    XM10 m10;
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
        at<char>(this, 520) = 0;
        CarListAllocate(at<void *>(this, 508), 1);
        CarListSet(at<void *>(this, 508), 0, at<int>(this, 512), 0, 0);
    }


void f_071510(void *self) { new (self) XDer; }

/* @draft 0x07183c us f_07183c
   Remaining difference (13 of 203 words): CarListAllocate takes (list, count) and is called with count 1 (the `li a1,1` that was missing, 101 words before). Allocation figures (allocpri, rule 74): block-local order is by priority, the second scale load B (302: refs 3, span 30) has priority 1 and the quotient A (253: refs 2) 0, so B takes $f2 first; A would go first only if B's span were 31 or more (its priority truncates to 0 and the earlier-born A wins), one instruction of live range the source does not control. Left: the two block-local float pseudos of the 576-byte record init, the quotient D_1a5270 / TanRational (retail $f2) and the second load of the scale (retail $f3), are given $f3 and $f2 here (local-alloc ranks the shorter three-reference scale load first); the store order of the tail follows the swapped registers.
   WHAT IT DOES: twin of f_071510 using the float constants at D_1a5284..D_1a529c: constructs the menu object in place (base, sub-object, ten members, 12-byte record, 2736-byte object, 576-byte screen record) and starts it with CarListAllocate and CarListSet. */
void f_07183c(void *self) { new (self) YDer; }

extern unsigned char *g_mainLoopJob;
extern float g_menuScrollStep;
extern const float D_1a51d0;
extern unsigned g_menuRandomSeedInit;
extern int D_2413b4;
extern char g_resumedFromSleep;
extern int D_2413bc;
extern int g_padReader;
extern char D_1d3290[];
extern char D_1d32d0[];
void SwgMovieStep(void *);
void f_04ad54(void *);
void f_04b2b4(void *);
extern "C" void _Z13BeginCallListv(void);
extern "C" void _Z11EndCallListv(void);
void GuDisable(int);
void GuEnable(int);
void f_1187d8(int, int);
void f_11610c(void *);
int f_093330(void);
void f_0933f8(int, int);
#define VT(self, i) ((*(int (***)(void *, ...))(self))[i])

/* @draft 0x06c61c us _ZN6Select9CBaseMenu4StepEv
   Remaining difference (14 of 192 words, same size): the lock byte (+36) is a bool (74 -> 14 words: as a char it has alias set 0 and the lbu stayed behind the D_2413bc store).
   Left: (1) the D_1d3290/D_1d32d0 address: retail forms hi and lo in the same register a0 (`lui a0; addiu a0,a0,lo`), here the hi part is a separate pseudo in v1/v0 (if/else and ?: spellings give the same); (2) in the D_2413b4 = 0 arm retail keeps `lbu a1,36(s0)` behind the store (delay slot of the jump) while here it moves above `lui v0; sw`, but in the D_2413bc join it is above the store as in retail, so the two stores do not alias the lock byte alike in retail; the type of D_2413b4 is not known; (3) virtual slot 9: retail takes the vtable pointer in v0 and the slot in v1, here the reverse; (4) `li v0,1; sb v0,454` is v1 in retail.
   WHAT IT DOES: per-frame update of a menu object: returns 1 if it has no sub-object; if the lock byte at +36 is set it calls virtual slot 9 and returns 0. Otherwise, when the global g_mainLoopJob flag is clear it polls the sub-object (SwgMovieStep, f_04ad54), calls virtual slot 10 with 6 and runs a button-sequence detector (state D_2413b4 advanced by masks 0x80, 0x10, 0x100, 0x20, 0x8000, 0x1000 and finally 0x200, which calls f_0933f8(f_093330(), 10) and sets byte +454). Then, unless locked, it either adds D_1a51d0 to the float g_menuScrollStep or calls virtual slot 14 and, if that returns 0, redraws (_Z13BeginCallListv, GuDisable, f_1187d8, f_11610c, f_04b2b4, _Z11EndCallListv, GuEnable), calls slot 15 and returns the sub-object word at +16. */
int _ZN6Select9CBaseMenu4StepEv(void *self)
{
    char *sub = (char *)self + 4;
    char *dp;
    if (at<int>(self, 4) == 0)
        return 1;
    if (at<bool>(self, 36) != 0) {
        VT(self, 9)(self);
        return 0;
    }
    at<char>(self, 452) = 0;
    if (g_mainLoopJob[12] == 0)
        goto slow;
check:
    if (at<bool>(self, 36) != 0)
        return 0;
    if (g_mainLoopJob[14] != 0) {
        g_menuScrollStep += D_1a51d0;
        return 0;
    }
    if (VT(self, 14)(self) != 0)
        return 0;
    _Z13BeginCallListv();
    GuDisable(1);
    f_1187d8(0, 0);
    if (g_menuRandomSeedInit & 1)
        dp = D_1d3290;
    else
        dp = D_1d32d0;
    f_11610c(dp);
    g_menuRandomSeedInit = g_menuRandomSeedInit + 1;
    f_04b2b4(sub);
    g_menuScrollStep = D_1a51d0;
    _Z11EndCallListv();
    GuEnable(1);
    f_1187d8(1, 1);
    VT(self, 15)(self);
    if (at<unsigned char>(self, 452) == 0) {
        at<int>(self, 444) = 0;
        at<int>(self, 448) = 0;
    }
    g_resumedFromSleep = 0;
    return at<int>(sub, 16);
slow:
    SwgMovieStep(sub);
    f_04ad54(sub);
    if (VT(self, 10)(self, 6) != 1 || at<unsigned char>(self, 454) != 0) {
        D_2413b4 = 0;
        goto check;
    }
    {
        int s3 = g_padReader;
        if ((D_2413bc != s3) & (s3 != 0)) {
            if (D_2413b4 == 0 && (s3 & 0x80))
                D_2413b4 = 1;
            else if (D_2413b4 == 1 && (s3 & 0x10))
                D_2413b4 = 2;
            else if (D_2413b4 == 2 && (s3 & 0x100))
                D_2413b4 = 3;
            else if (D_2413b4 == 3 && (s3 & 0x20))
                D_2413b4 = 4;
            else if (D_2413b4 == 4 && (s3 & 0x8000))
                D_2413b4 = 5;
            else if (D_2413b4 == 5 && (s3 & 0x1000))
                D_2413b4 = 6;
            else if (D_2413b4 == 6 && (s3 & 0x200)) {
                D_2413b4 = 0;
                f_0933f8(f_093330(), 10);
                at<char>(self, 454) = 1;
            } else
                D_2413b4 = 0;
        }
        D_2413bc = s3;
    }
    goto check;
}

extern "C" int _ZNK6Select9CMenuData4TypeEv(void *);
void SwgMovieGotoLabel(void *, void *, void *, int);
void SwgMoviePlay(void *, void *, int);
void _ZN8CMenuBgm4StopEv(void *);
void SetSpeedUnitMph(int);
void _ZN6Select17CMainMenuSetData217ApplyTourProgressEP15StartMenuRecord(void *, void *);
extern "C" void _ZN9CCarModel7ReleaseEv(void *);
void ReleaseTextureArea(int);
void LoadTexturesIntoArea(int, int, int);
void *f_022d00(int, int);
extern "C" void _ZN9CCarModel10SetupModelEPviS0_i(void *, int, int, int, int);
void f_0e55c0(void *);
void f_0e5760(void *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
int FindFileIndex(void *, void *);
void f_113424(int, void *, int);
float f_01c858(void *, int);
int f_1135b8(int, float);
extern char kPartRoot[]; /* "_root" */
extern char D_1a5ec0[]; /* "rrm_300" */
extern char D_1a5ec8[]; /* "rrm_800" */
extern char D_1a5ed0[]; /* "rrm_500" */
extern char D_1a5ed8[]; /* "rrm_600" */
extern char D_1a5ee0[]; /* "ATRAC" */
extern char D_1a5ee8[]; /* "SoundCarGetTruck" */
extern char D_1a5efc[]; /* "SoundCarGet" */
extern char D_1a5f08[]; /* "SoundCarGetPlane" */
extern char g_fileTable[];
extern char g_sequence[];
extern char g_sound[];
extern const float D_1a52a0;

struct X1136 { char b[1136]; X1136() { f_0e55c0(this); } };

/* @draft 0x07251c us f_07251c
   Remaining difference (7 of 576 words): in case 6 retail sets up _Z14StartMenuMusicPvii's a0/a1 before the two stores (lui a0 first, the stores last) and fills the jump's delay slot with the 7232 store. Here flow2 cross-jumps the call into the shared tail before sched2, which ranks li v0/v1 (4, through the stores' cost 3) above lui a0 (2). Keeping the call in the block does not explain retail: built with -fno-crossjumping the stores rank 5 (cost 3 plus the call's 2), li v0 6 and lui 4, and the order is still li, li, sw, lui. Retail's order needs lui ranked above both li and the stores ranked last.
   WHAT IT DOES: loads saved menu state from the record p according to the kind _ZNK6Select9CMenuData4TypeEv(p) reports (4..28): kind 5 copies 292 bytes to self+1216 and, by the mode word at p+280, loads one of the rrm_300/800/500/600 sub-menus and starts the sound state (_Z14StartMenuMusicPvii); kinds 4/11 copy 12 bytes to +2156, 10 copies 324 bytes to +1508 and calls SetSpeedUnitMph, 13 copies 40 bytes to +7468, 16/23/28 copy a byte flag, 19 copies 48 bytes and a float, 20 copies 28 bytes and restarts the menu sound, 25 copies 172 bytes to +7296, 26 copies 328 bytes to +536, creates the 1136-byte sound object if needed, starts it and plays the ATRAC SoundCarGet(Truck/Plane) sound; returns 1 when handled, else 0. */
int f_07251c(char *self, char *p)
{
    switch (_ZNK6Select9CMenuData4TypeEv(p)) {
    case 5:
        __builtin_memcpy(self + 1216, p, 292);
        switch (at<int>(p, 280)) {
        case 2:
            at<int>(self, 7232) = 2;
            SwgMovieGotoLabel(self + 4, kPartRoot, D_1a5ec0, 0);
            SwgMoviePlay(self + 4, kPartRoot, 0);
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 2, -1);
            break;
        case 3:
            SwgMovieGotoLabel(self + 4, kPartRoot, D_1a5ec8, 0);
            SwgMoviePlay(self + 4, kPartRoot, 0);
            at<int>(self, 7232) = 5;
            at<int>(self, 1224) = 3;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 5, -1);
            break;
        case 4:
            SwgMovieGotoLabel(self + 4, kPartRoot, D_1a5ec8, 0);
            SwgMoviePlay(self + 4, kPartRoot, 0);
            at<int>(self, 7232) = 4;
            at<int>(self, 1224) = 2;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 4, -1);
            break;
        case 5:
            SwgMovieGotoLabel(self + 4, kPartRoot, D_1a5ed0, 0);
            SwgMoviePlay(self + 4, kPartRoot, 0);
            at<char>(self, 866) = 1;
            at<int>(self, 7232) = 3;
            at<int>(self, 1224) = 1;
            _ZN8CMenuBgm4StopEv(g_menuBgm);
            _Z14StartMenuMusicPvii(g_menuBgm, 3, -1);
            break;
        case 6:
            SwgMovieGotoLabel(self + 4, kPartRoot, D_1a5ed8, 0);
            SwgMoviePlay(self + 4, kPartRoot, 0);
            at<int>(self, 7232) = 6;
            at<int>(self, 1224) = 4;
            _Z14StartMenuMusicPvii(g_menuBgm, 6, -1);
            break;
        case 0:
        case 1:
        case 7:
            break;
        }
        goto one;
    case 10:
        __builtin_memcpy(self + 1508, p, 324);
        SetSpeedUnitMph(at<char>(self, 1583));
        goto one;
    case 4:
    case 11:
        __builtin_memcpy(self + 2156, p, 12);
        goto one;
    case 12:
        goto one;
    case 13:
        at<char>(self, 2372) = 1;
        __builtin_memcpy(self + 7468, p, 40);
        goto one;
    case 16:
        at<char>(self, 2357) = 1;
        at<char>(self, 2356) = at<unsigned char>(p, 8);
        goto one;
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
        goto one;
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
            f_022d00(a, 1911);
            at<char>(self, 520) = 1;
        }
        _ZN9CCarModel10SetupModelEPviS0_i(h, at<int>(self, 1180), 2, at<int>(self, 1184), 0);
        goto one;
    }
    case 23:
        at<char>(self, 2372) = 1;
        at<char>(self, 2380) = at<unsigned char>(p, 8);
        goto one;
    case 25:
        __builtin_memcpy(self + 7296, p, 172);
        goto one;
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
        at<float>(self, 528) = D_1a52a0;
        f_0e5760(obj, at<int>(self, 544), at<int>(self, 584), at<int>(self, 564), at<int>(self, 604), at<int>(self, 624),
                 at<int>(self, 644), at<int>(self, 664), at<int>(self, 684), at<int>(self, 704), at<int>(self, 724),
                 at<int>(self, 744), at<int>(self, 764), at<int>(self, 784), at<int>(self, 804), at<int>(self, 824),
                 at<int>(self, 844), k1);
        int r;
        if (k2 != 7)
            r = FindFileIndex(D_1a5ee0, D_1a5ee8);
        else
            r = FindFileIndex(D_1a5ee0, D_1a5f08);
        int x = at<int>(g_fileTable + r * 24, 12);
        f_113424(0, ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(D_1a5efc))->FindFile(D_1a5ee0), x);
        f_1135b8(0, f_01c858(g_sound, 1));
        at<char>(self, 3636) = 1;
        SwgMovieStep(self + 4);
        goto one;
    }
    case 28:
        at<char>(self, 2372) = 1;
        at<char>(self, 2388) = at<unsigned char>(p, 8);
        goto one;
    }
    return 0;
one:
    return 1;
}
}
}
#undef VT
#undef XMEM

/* main.c: the release builder's Windows front end (Win32, common controls 6).
 *
 *   1 what to build for: this PC, or Android (an .apk)
 *   2 the player's own disc image, checked by MD5, and the folder to build into
 *   3 the build (core/build.c), with progress
 *   4 the result: the game's folder or the .apk, or what went wrong
 *
 * The game is plain files in the folder "game" beside this program: it carries no executable inside itself.
 *
 * Arguments fill in the choices, and --build builds with no window (core/cli.c):
 *   --target windows|android  --dest DIR  --disc FILE  --build
 * A run with --build tells the terminal it was started from (without one, builder-result.txt beside the builder)
 * how it goes, and has exit code 0 on success. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rb.h"

#define WM_RB_PROGRESS (WM_APP + 1)
#define WM_RB_CHECKED  (WM_APP + 2)
#define WM_RB_DONE     (WM_APP + 3)
#define WM_RB_CHECKING (WM_APP + 4)

enum { ID_DEST = 100, ID_NEXT, ID_BACK, ID_BUILD, ID_CANCEL, ID_SHOW, ID_PLAY, ID_DONE, ID_PICK, ID_WINDOWS, ID_ANDROID };
enum { BOTTOM = 440, PATHS = 2048 };     /* the buttons' row; room for a path */

static const int kTargets[] = { RB_WINDOWS, RB_ANDROID };
static HWND s_wnd, s_bar, s_status, s_build, s_disctext;
static HFONT s_font, s_bold, s_title, s_mono;
static HWND s_ctl[64];
static int s_nctl, s_page, s_dest_chosen, s_quit;
static rb_args s_a;                         /* the choices */
static rb_check s_check;                    /* of the chosen image */
static int s_checking, s_percent;
static volatile int s_cancel;
static CRITICAL_SECTION s_lock;             /* over the next two */
static char s_status_text[256];
static double s_fraction;
static char s_err[1024], s_out[PATHS];
static int s_result;

static void to8(const wchar_t *w, char *out, int n) { WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL); }
static void to16(const char *s, wchar_t *out, int n)
{
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, out, n))
        out[n - 1] = 0;
}

/* the pieces in the game folder */
int rb_host_payload(const char *name, char *path, size_t n, char *err, size_t errlen)
{
    wchar_t src[PATHS], *s;
    const wchar_t *rel = !strcmp(name, "game") ? L"\\game\\windows" : !strcmp(name, "apk") ? L"\\game\\android\\game.apk" : NULL;
    GetModuleFileNameW(NULL, src, PATHS - 64);
    if ((s = wcsrchr(src, L'\\')) != NULL)
        *s = 0;
    if (rel)
        wcscat(src, rel);
    if (!rel || GetFileAttributesW(src) == INVALID_FILE_ATTRIBUTES) {
        snprintf(err, errlen, "the builder's game folder is missing a file (%s); unzip the whole download and run the "
                 "builder from that folder", name);
        return 0;
    }
    to8(src, path, (int)n);
    return 1;
}

/* ---- layout ---- */
static int dpi(int v) { return MulDiv(v, (int)GetDpiForWindow(s_wnd), 96); }

static void clear_page(int page)
{
    for (int i = 0; i < s_nctl; i++)
        DestroyWindow(s_ctl[i]);
    s_nctl = 0;
    s_page = page;
    s_bar = s_status = s_build = s_disctext = NULL;
}

static HWND add(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, dpi(x), dpi(y), dpi(w), dpi(h), s_wnd,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    if (s_nctl < 64)
        s_ctl[s_nctl++] = c;
    return c;
}

static HWND text(const wchar_t *s, int x, int y, int w, int h, HFONT f) { return add(L"STATIC", s, SS_LEFT | SS_NOPREFIX, x, y, w, h, 0, f); }
static HWND text8(const char *s, int x, int y, int w, int h, HFONT f)
{
    wchar_t t[2048];
    to16(s, t, 2048);
    return text(t, x, y, w, h, f);
}
static HWND path8(const char *s, int x, int y, int w, int h)
{
    wchar_t t[PATHS];
    to16(s, t, PATHS);
    return add(L"STATIC", t, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS, x, y, w, h, 0, s_mono);
}
static HWND button(const wchar_t *s, int x, int y, int w, int id, int def)
{
    HWND b = add(L"BUTTON", s, WS_TABSTOP | (def ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), x, y, w, 28, id, s_font);
    if (def)
        SetFocus(b);
    return b;
}

/* ---- pages ---- */
static void page_target(void)
{
    HWND a, b;
    clear_page(1);
    text(L"Ridge Racer Builder", 24, 20, 540, 32, s_title);
    text(L"Ridge Racer Builder makes the native game of Ridge Racer (PSP, 2005) from your own copy of the disc: the "
         L"decompilation's C, compiled for your device, with no emulator. Choose what to build it for.", 24, 60, 540, 56, s_font);
    a = add(L"BUTTON", L"Windows", WS_TABSTOP | WS_GROUP | BS_AUTORADIOBUTTON, 24, 128, 540, 24, ID_WINDOWS, s_bold);
    text(L"A program for this PC: Windows 10 or later, 64-bit, drawn with Direct3D 12 or 11; played with the keyboard or a "
         L"game controller.", 44, 154, 520, 44, s_font);
    b = add(L"BUTTON", L"Android (an .apk)", BS_AUTORADIOBUTTON, 24, 212, 540, 24, ID_ANDROID, s_bold);
    text(L"An app for Android 10 or later with Vulkan 1.1, on ARM (64-bit) or x86-64: the one .apk is for both. Played by touch or "
         L"with a game controller.",
         44, 238, 520, 44, s_font);
    SendMessageW(s_a.target == RB_ANDROID ? b : a, BM_SETCHECK, BST_CHECKED, 0);
    button(L"Continue", 464, BOTTOM, 100, ID_NEXT, 1);
}

static const char *base(const char *p) { return strrchr(p, '\\') ? strrchr(p, '\\') + 1 : p; }

static void show_check(void)
{
    char t[3072];
    wchar_t w[3072];
    if (s_build)
        EnableWindow(s_build, s_a.disc[0] && !s_checking && s_check.ok);
    if (!s_disctext)
        return;
    if (!s_a.disc[0])
        snprintf(t, sizeof t, "No file chosen");
    else if (s_checking)
        snprintf(t, sizeof t, "%s: checking, %d%%", base(s_a.disc), s_percent);
    else
        snprintf(t, sizeof t, "%s\r\nYour file's MD5  %s  %s\r\n%s", base(s_a.disc), s_check.md5[0] ? s_check.md5 : "unknown",
                 s_check.match ? "\xe2\x9c\x93 matches" : "\xe2\x9c\x97 does not match", s_check.note);
    to16(t, w, 3072);
    SetWindowTextW(s_disctext, w);
    InvalidateRect(s_disctext, NULL, TRUE);
}

static void start_check(void);

static void page_disc(void)
{
    clear_page(2);
    text(L"Your copy of the game", 24, 20, 540, 32, s_title);
    text(L"The game's data is copyrighted, so the builder cannot include it. Provide an image (.iso) of your own disc of Ridge "
         L"Racer for the USA (" RB_DISC_ID L"). The build takes its cars, courses, music and movies from it; none of its "
         L"program code is used.", 24, 58, 540, 60, s_font);
    text(L"Ridge Racer: disc image", 24, 134, 300, 22, s_bold);
    button(L"Choose...", 464, 131, 100, ID_PICK, 0);
    text(L"Expected MD5  " RB_DISC_MD5, 24, 158, 430, 18, s_mono);
    s_disctext = text(L"", 24, 178, 540, 112, s_mono);
    text(L"Build into:", 24, 304, 100, 22, s_bold);
    path8(s_a.dest, 124, 306, 330, 20);
    button(L"Choose...", 464, 300, 100, ID_DEST, 0);
    text(s_a.target == RB_ANDROID ? L"The build takes about 2 GB, and 4 GB while it is made."
                                  : L"The build takes about 2 GB, and 3.2 GB while it is made.", 24, 332, 540, 22, s_font);
    button(L"Back", 352, BOTTOM, 100, ID_BACK, 0);
    s_build = button(L"Build", 464, BOTTOM, 100, ID_BUILD, 1);
    if (s_a.disc[0] && !s_checking && !s_check.note[0])
        start_check();
    show_check();
}

static void page_build(void)
{
    clear_page(3);
    text(s_a.target == RB_ANDROID ? L"Building Ridge Racer for Android" : L"Building Ridge Racer for Windows", 24, 20, 540, 32, s_title);
    s_bar = add(PROGRESS_CLASSW, L"", 0, 24, 80, 540, 22, 0, s_font);
    SendMessageW(s_bar, PBM_SETRANGE32, 0, 1000);
    s_status = text(L"Starting", 24, 112, 540, 44, s_font);
    button(L"Cancel", 464, BOTTOM, 100, ID_CANCEL, 0);
}

static void page_result(void)
{
    clear_page(4);
    if (s_result) {
        text(L"Ridge Racer is ready", 24, 20, 540, 32, s_title);
        text(L"The build is complete. It carries everything it needs: the disc image is no longer required to play.",
             24, 60, 540, 40, s_font);
        path8(s_out, 24, 110, 540, 22);
        if (s_a.target == RB_ANDROID) {
            text(L"Copy it to your phone or tablet and open it there; Android asks once whether to allow apps from where you opened "
                 L"it. From a computer: adb install -r \"Ridge Racer.apk\".", 24, 146, 540, 60, s_font);
            text(L"It is signed with a key made for you, kept in your AppData\\Roaming\\Ridge Racer Builder folder. Builds from this "
                 L"PC go over an installed one and keep its saves.", 24, 214, 540, 60, s_font);
            button(L"Done", 352, BOTTOM, 100, ID_DONE, 0);
            button(L"Open Folder", 464, BOTTOM, 100, ID_SHOW, 1);
        } else {
            text(L"It is played with the keyboard or a game controller; Escape, or both sticks pressed in, opens the pause "
                 L"menu, where the controls can be changed. Alt+Enter switches to full screen and back.", 24, 146, 540, 60, s_font);
            text(L"Saves are in your AppData folder, not with the game, so a new build keeps them.", 24, 214, 540, 60, s_font);
            button(L"Done", 240, BOTTOM, 100, ID_DONE, 0);
            button(L"Open Folder", 352, BOTTOM, 100, ID_SHOW, 0);
            button(L"Play", 464, BOTTOM, 100, ID_PLAY, 1);
        }
    } else {
        char t[1100];
        snprintf(t, sizeof t, s_cancel ? "The build was cancelled." : "Error: %s.", s_err);
        text(s_cancel ? L"Cancelled" : L"Ridge Racer could not be built", 24, 20, 540, 32, s_title);
        text8(t, 24, 64, 540, 120, s_font);
        text(L"Nothing was left behind in the folder.", 24, 194, 540, 24, s_font);
        button(L"Quit", 352, BOTTOM, 100, ID_DONE, 0);
        button(L"Back", 464, BOTTOM, 100, ID_BACK, 1);
    }
}

/* ---- checks ---- */
typedef struct Check { char path[PATHS]; rb_check c; } Check;

static void check_progress(void *ctx, double f, const char *s)
{
    static int last = -1;
    (void)ctx, (void)s;
    if ((int)(f * 100) != last)
        PostMessageW(s_wnd, WM_RB_CHECKING, last = (int)(f * 100), 0);
}

static DWORD WINAPI check_thread(LPVOID p)
{
    Check *j = p;
    rb_check_disc(j->path, &j->c, check_progress, NULL, NULL);
    PostMessageW(s_wnd, WM_RB_CHECKED, 0, (LPARAM)j);
    return 0;
}

static void start_check(void)
{
    Check *j = calloc(1, sizeof *j);
    HANDLE h;
    snprintf(j->path, sizeof j->path, "%s", s_a.disc);
    memset(&s_check, 0, sizeof s_check);
    s_checking = 1;
    s_percent = 0;
    show_check();
    h = CreateThread(NULL, 0, check_thread, j, 0, NULL);
    if (h)
        CloseHandle(h);
}

/* ---- pickers ---- */
static int pick(int folder, char *out)
{
    IFileOpenDialog *d;
    IShellItem *it;
    PWSTR p;
    int ok = 0;
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d)))
        return 0;
    if (folder) {
        DWORD o;
        IFileOpenDialog_GetOptions(d, &o);
        IFileOpenDialog_SetOptions(d, o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    } else {
        COMDLG_FILTERSPEC f[2] = { { L"Disc image (*.iso)", L"*.iso" }, { L"All files", L"*.*" } };
        IFileOpenDialog_SetFileTypes(d, 2, f);
    }
    if (SUCCEEDED(IFileOpenDialog_Show(d, s_wnd)) && SUCCEEDED(IFileOpenDialog_GetResult(d, &it))) {
        if (SUCCEEDED(IShellItem_GetDisplayName(it, SIGDN_FILESYSPATH, &p))) {
            to8(p, out, PATHS);
            CoTaskMemFree(p);
            ok = 1;
        }
        IShellItem_Release(it);
    }
    IFileOpenDialog_Release(d);
    return ok;
}

/* ---- the build ---- */
static void progress(void *ctx, double f, const char *s)
{
    (void)ctx;
    EnterCriticalSection(&s_lock);
    s_fraction = f;
    if (s)
        snprintf(s_status_text, sizeof s_status_text, "%s", s);
    LeaveCriticalSection(&s_lock);
    PostMessageW(s_wnd, WM_RB_PROGRESS, 0, 0);
}

static DWORD WINAPI build_thread(LPVOID p)
{
    rb_job job = { s_a.target, s_a.disc, s_a.dest };
    (void)p;
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);        /* (no sleep in the middle of it) */
    s_result = rb_build(&job, progress, NULL, &s_cancel, s_err, sizeof s_err);
    SetThreadExecutionState(ES_CONTINUOUS);
    rb_output_path(&job, s_out, sizeof s_out);
    PostMessageW(s_wnd, WM_RB_DONE, 0, 0);
    return 0;
}

static void build(void)
{
    rb_job job = { s_a.target, s_a.disc, s_a.dest };
    char out[PATHS], msg[4096];
    wchar_t w[4096];
    int ours = 0;
    HANDLE h;
    if (rb_output_exists(&job, &ours)) {
        rb_output_path(&job, out, sizeof out);
        snprintf(msg, sizeof msg, ours ? "An earlier build is at %s.\r\n\r\nReplace it? Your saves are kept: they are not in what "
                                         "is replaced."
                                       : "%s already exists and was not made by " RB_BUILDER ", so it will not be replaced. Move "
                                         "it away or choose another folder.", out);
        to16(msg, w, 4096);
        if (MessageBoxW(s_wnd, w, L"" RB_BUILDER, ours ? MB_ICONQUESTION | MB_YESNO : MB_ICONWARNING | MB_OK) != IDYES)
            return;
    }
    s_cancel = 0;
    page_build();
    h = CreateThread(NULL, 0, build_thread, NULL, 0, NULL);
    if (h)
        CloseHandle(h);
}

static void open_result(int play)
{
    char what[PATHS + 64];
    wchar_t w[PATHS + 64], dir[PATHS];
    to16(s_a.target == RB_ANDROID ? s_a.dest : s_out, dir, PATHS);
    if (play) {
        snprintf(what, sizeof what, "%s\\" RB_PRODUCT ".exe", s_out);
        to16(what, w, PATHS + 64);
        ShellExecuteW(s_wnd, L"open", w, NULL, dir, SW_SHOWNORMAL);
    } else {
        ShellExecuteW(s_wnd, L"open", dir, NULL, NULL, SW_SHOWNORMAL);
    }
}

/* ---- the window ---- */
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        if ((HWND)lp == s_disctext && s_a.disc[0] && !s_checking)
            SetTextColor((HDC)wp, !s_check.ok ? RGB(192, 0, 0) : s_check.match ? RGB(0, 128, 0) : RGB(176, 96, 0));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_WINDOWS: case ID_ANDROID:
            s_a.target = LOWORD(wp) == ID_ANDROID ? RB_ANDROID : RB_WINDOWS;
            if (!s_dest_chosen)
                rb_default_dest(s_a.target, s_a.dest, sizeof s_a.dest);
            break;
        case ID_DEST:
            if (pick(1, s_a.dest)) {
                s_dest_chosen = 1;
                page_disc();
            }
            break;
        case ID_NEXT: page_disc(); break;
        case ID_BACK:
            if (s_page == 4)
                page_disc();
            else
                page_target();
            break;
        case ID_PICK:
            if (pick(0, s_a.disc))
                start_check();
            break;
        case ID_BUILD: build(); break;
        case ID_CANCEL:
            s_cancel = 1;
            EnableWindow((HWND)lp, FALSE);
            if (s_status)
                SetWindowTextW(s_status, L"Stopping...");
            break;
        case ID_SHOW: open_result(0); break;
        case ID_PLAY: open_result(1); break;
        case ID_DONE: DestroyWindow(w); break;
        }
        return 0;
    case WM_RB_CHECKING:
        if (s_checking) {
            s_percent = (int)wp;
            show_check();
        }
        return 0;
    case WM_RB_CHECKED: {
        Check *j = (Check *)lp;
        if (!strcmp(j->path, s_a.disc)) {               /* (else another was chosen since) */
            s_checking = 0;
            s_check = j->c;
            show_check();
        }
        free(j);
        return 0;
    }
    case WM_RB_PROGRESS:
        if (s_bar) {
            wchar_t t[256];
            double f;
            EnterCriticalSection(&s_lock);
            to16(s_status_text, t, 256);
            f = s_fraction;
            LeaveCriticalSection(&s_lock);
            SendMessageW(s_bar, PBM_SETPOS, (WPARAM)(f * 1000), 0);
            if (!s_cancel)
                SetWindowTextW(s_status, t);
        }
        return 0;
    case WM_RB_DONE:
        if (s_quit)
            DestroyWindow(w);
        else
            page_result();
        return 0;
    case WM_CLOSE:
        if (s_page == 3) {                              /* stop the build first; it cleans up after itself */
            s_cancel = s_quit = 1;
            SetWindowTextW(s_status, L"Stopping...");
            return 0;
        }
        DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

/* a run without a window: this is a program for the desktop, so the terminal it came from is asked for; where the
   output goes to a file or a pipe already, it stays there */
static int in_terminal(void)
{
    wchar_t p[PATHS], *s;
    int status;
    if (_fileno(stdout) < 0 || _get_osfhandle(_fileno(stdout)) == -1) {
        if (!AttachConsole(ATTACH_PARENT_PROCESS) || !freopen("CONOUT$", "w", stdout)) {
            GetModuleFileNameW(NULL, p, PATHS - 32);
            if ((s = wcsrchr(p, L'\\')) != NULL)
                wcscpy(s + 1, L"builder-result.txt");
            _wfreopen(p, L"w", stdout);
        }
    }
    status = rb_run_args(&s_a);
    fflush(stdout);
    return status;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    WNDCLASSW wc = { 0 };
    NONCLIENTMETRICSW ncm;
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES };
    LOGFONTW lf;
    RECT r = { 0, 0, 588, BOTTOM + 48 };
    MSG msg;
    UINT d;
    int argc = 0, ok;
    LPWSTR *argw = CommandLineToArgvW(GetCommandLineW(), &argc);
    char **argv = calloc((size_t)argc + 1, sizeof *argv);
    (void)prev, (void)cmd;
    for (int i = 0; argw && i < argc; i++) {
        argv[i] = malloc(PATHS);
        to8(argw[i], argv[i], PATHS);
        s_dest_chosen |= !strcmp(argv[i], "--dest");
    }
    ok = rb_read_args(argw ? argc : 0, argv, kTargets, 2, &s_a);
    if (!ok)
        return 2;
    if (s_a.build)
        return in_terminal();
    InitializeCriticalSection(&s_lock);
    InitCommonControlsEx(&icc);
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"RidgeRacerBuilder";
    RegisterClassW(&wc);
    s_wnd = CreateWindowExW(0, wc.lpszClassName, L"" RB_BUILDER, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                            CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, NULL, NULL, inst, NULL);
    d = GetDpiForWindow(s_wnd);
    r.right = MulDiv(r.right, (int)d, 96);
    r.bottom = MulDiv(r.bottom, (int)d, 96);
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, 0, d);
    SetWindowPos(s_wnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
    memset(&ncm, 0, sizeof ncm);
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0, d);
    s_font = CreateFontIndirectW(&ncm.lfMessageFont);
    lf = ncm.lfMessageFont;
    lf.lfWeight = FW_SEMIBOLD;
    s_bold = CreateFontIndirectW(&lf);
    lf.lfHeight = MulDiv(lf.lfHeight, 3, 2);
    s_title = CreateFontIndirectW(&lf);
    lf = ncm.lfMessageFont;
    wcscpy(lf.lfFaceName, L"Consolas");
    s_mono = CreateFontIndirectW(&lf);
    page_target();
    ShowWindow(s_wnd, show);
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(s_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return 0;
}

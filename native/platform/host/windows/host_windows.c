/* host_windows.c: the Windows host: a window, the keyboard, game controllers and sound out.
 * host/win32 under it supplies time, threads, files and network.
 *
 * The game keeps its own loop on the main thread: host_poll_event drains the message queue. The
 * Direct3D renderer draws into the window (host_window_handle).
 *
 *   sound     WASAPI, shared mode, 32-bit float, on its own thread; it moves to the new default
 *             device when the old one goes
 *   pads      every game controller SDL 3 knows (host/sdl/sdl_pads.c)
 *   Alt+Enter, F11   full screen: the window without its frame over its monitor
 *
 * Saves go to %APPDATA%\Ridge Racer. A GUI program has no console: what the game reports goes to
 * log.txt there, new each run (RR_LOGFILE names another file; 0 keeps the standard error output).
 */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define CINTERFACE
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <shlobj.h>
#include <stdlib.h>
#include <string.h>

#include "host/host.h"
#include "host/sdl/sdl_pads.h"

static char s_save[1024], s_res[1024], s_locale[LOCALE_NAME_MAX_LENGTH * 3];
static const char *s_app_dir = "Ridge Racer", *s_app_title = "Ridge Racer";
static HWND s_win;

void host_set_app_name(const char *dir, const char *title)
{
    if (dir)
        s_app_dir = dir;
    if (title)
        s_app_title = title;
}

/* ---- process ---- */
static void narrow(const WCHAR *w, char *out, size_t n)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)n, NULL, NULL))
        out[0] = 0;
}

static void wide(const char *s, WCHAR *out, size_t n)
{
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, out, (int)n))
        out[0] = 0;
}

static int env(const char *name, char *out, size_t n)
{
    WCHAR wn[64], w[1024];
    DWORD k;
    wide(name, wn, 64);
    k = GetEnvironmentVariableW(wn, w, 1024);
    if (!k || k >= 1024)
        return 0;
    narrow(w, out, n);
    return out[0] != 0;
}

static void log_open(void)
{
    char path[1100];
    WCHAR w[1100];
    if (!env("RR_LOGFILE", path, sizeof path))
        snprintf(path, sizeof path, "%s\\log.txt", s_save);
    else if (path[0] == '0' && !path[1])
        return;
    wide(path, w, 1100);
    if (_wfreopen(w, L"w", stderr))
        setvbuf(stderr, NULL, _IONBF, 0);
}

void host_init(int argc, char **argv)
{
    WCHAR w[1024], *s;
    (void)argc;
    (void)argv;
    if (!env("RR_RESDIR", s_res, sizeof s_res)) {
        GetModuleFileNameW(NULL, w, 1024);
        if ((s = wcsrchr(w, L'\\')) != NULL)
            *s = 0;
        narrow(w, s_res, sizeof s_res);
    }
    if (!env("RR_SAVEDIR", s_save, sizeof s_save)) {
        if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, w) == S_OK) {
            char app[900];
            narrow(w, app, sizeof app);
            snprintf(s_save, sizeof s_save, "%s\\%s", app, s_app_dir);
        } else {
            snprintf(s_save, sizeof s_save, "%.1000s\\save", s_res);
        }
    }
    host_mkdir(s_save);
    log_open();
    if (GetUserDefaultLocaleName(w, LOCALE_NAME_MAX_LENGTH))
        narrow(w, s_locale, sizeof s_locale);
    else
        snprintf(s_locale, sizeof s_locale, "en-US");
    {   /* the language Windows itself is shown in comes before the region's */
        ULONG n = 0, len = 1024;
        if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &n, w, &len) && n)
            narrow(w, s_locale, sizeof s_locale);
    }
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    sdl_pads_init(1);
}

void host_shutdown(void)
{
    host_audio_close();
    host_window_close();
    sdl_pads_quit();
}

const char *host_save_dir(void) { return s_save; }
const char *host_resource_dir(void) { return s_res; }
const char *host_locale(void) { return s_locale; }

/* ---- the event queue the window fills and host_poll_event drains ---- */
#define QMAX 256
static host_event s_q[QMAX];
static int s_qh, s_qt;
static uint8_t s_held[256];             /* by virtual key */

static void qpush(int type, int vk, int down, int ch)
{
    int n = (s_qt + 1) % QMAX;
    if (n != s_qh) {
        s_q[s_qt] = (host_event){ type, vk, down, ch };
        s_qt = n;
    }
}

static void key_event(int vk, int down)
{
    vk &= 255;
    if (s_held[vk] == down)
        return;                         /* auto-repeat */
    s_held[vk] = (uint8_t)down;
    qpush(HOST_EV_KEY, vk, down, 0);
}

/* ---- the window ---- */
static int s_full;
static int s_pointer;                   /* host_window_pointer */
static LONG_PTR s_full_style;
static WINDOWPLACEMENT s_full_place;

int host_window_is_fullscreen(void) { return s_full; }

void host_window_fullscreen(int on)
{
    if (!s_win || !on == !s_full)
        return;
    if (on) {
        MONITORINFO mi;
        mi.cbSize = sizeof mi;
        s_full_place.length = sizeof s_full_place;
        if (!GetWindowPlacement(s_win, &s_full_place) ||
            !GetMonitorInfoW(MonitorFromWindow(s_win, MONITOR_DEFAULTTONEAREST), &mi))
            return;
        s_full = 1;
        s_full_style = GetWindowLongPtrW(s_win, GWL_STYLE);
        SetWindowLongPtrW(s_win, GWL_STYLE, (s_full_style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP);
        SetWindowPos(s_win, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        s_full = 0;
        SetWindowLongPtrW(s_win, GWL_STYLE, s_full_style);
        SetWindowPlacement(s_win, &s_full_place);
        SetWindowPos(s_win, NULL, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

void host_window_pointer(int show)
{
    s_pointer = show;
    if (s_win && s_full)
        SetCursor(show ? LoadCursorW(NULL, (LPCWSTR)IDC_ARROW) : NULL);
}

static void pointer_event(LPARAM lp, int down)
{
    RECT r;
    int was = s_qt;
    if (!GetClientRect(s_win, &r) || r.right < 1 || r.bottom < 1)
        return;
    qpush(HOST_EV_MOUSE, 0, down, 0);
    if (s_qt != was) {
        s_q[was].x = (float)(short)LOWORD(lp) / (float)r.right;
        s_q[was].y = (float)(short)HIWORD(lp) / (float)r.bottom;
    }
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
    int i;
    switch (m) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if ((m == WM_SYSKEYDOWN && wp == VK_RETURN) || wp == VK_F11) {
            if (!(lp & (1 << 30)))      /* (not held down: auto-repeat) */
                host_window_fullscreen(!s_full);
            return 0;
        }
        key_event((int)wp, 1);
        if (m == WM_SYSKEYDOWN && wp != VK_F4)
            return 0;                   /* Alt alone must not open the window menu */
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        key_event((int)wp, 0);
        return 0;
    case WM_MOUSEMOVE:
        pointer_event(lp, 0);
        return 0;
    case WM_LBUTTONDOWN:
        pointer_event(lp, 1);
        return 0;
    case WM_CHAR:
        if (wp == 8 || wp == 13 || wp == 27 || (wp >= 0x20 && wp != 0x7F && (wp < 0xD800 || wp >= 0xE000)))
            qpush(HOST_EV_CHAR, 0, 1, (int)wp);
        return 0;
    case WM_SETFOCUS:
        qpush(HOST_EV_FOCUS, 0, 1, 0);
        return 0;
    case WM_KILLFOCUS:
        for (i = 0; i < 256; i++)       /* keys held when focus leaves go up */
            if (s_held[i])
                key_event(i, 0);
        qpush(HOST_EV_FOCUS, 0, 0, 0);
        return 0;
    case WM_CLOSE:
        qpush(HOST_EV_CLOSE, 0, 0, 0);
        return 0;                       /* the game ends its own loop */
#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif
    case WM_DPICHANGED:                 /* moved to a display of another density: Windows says where */
        if (!s_full) {
            const RECT *r = (const RECT *)lp;
            SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && s_full && !s_pointer) {
            SetCursor(NULL);
            return TRUE;
        }
        break;
    case WM_SYSCOMMAND:                 /* no screen saver while a pad is all that is used */
        if ((wp & 0xFFF0) == SC_SCREENSAVE || (wp & 0xFFF0) == SC_MONITORPOWER)
            return 0;
        break;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int host_window_open(int width, int height, int fullscreen, const char *title)
{
    WNDCLASSW wc;
    WCHAR wtitle[128];
    RECT r, vis;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS;
    BOOL (WINAPI *aware)(HANDLE);
    if (s_win)
        return 1;
    /* real pixels on every monitor (Windows 10 1703 on), else on the main one */
    aware = (BOOL (WINAPI *)(HANDLE))(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"),
                                                            "SetProcessDpiAwarenessContext");
    if (!aware || !aware((HANDLE)-4))
        SetProcessDPIAware();
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"RidgeRacer";
    RegisterClassW(&wc);
    if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &vis, 0)) {
        int mw = vis.right - vis.left - 16, mh = vis.bottom - vis.top - 48;
        if (width > mw || height > mh) {
            double kw = (double)mw / width, kh = (double)mh / height, k = kw < kh ? kw : kh;
            width = (int)(width * k);
            height = (int)(height * k);
        }
    }
    r.left = r.top = 0;
    r.right = width;
    r.bottom = height;
    AdjustWindowRect(&r, style, FALSE);
    wide(title ? title : s_app_title, wtitle, 128);
    s_win = CreateWindowW(L"RidgeRacer", wtitle, style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                          r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    if (!s_win)
        return 0;
    {   /* the window's icon: the program's own (game.rc) */
        HANDLE big, small;
        big = LoadImageW(wc.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON),
                         GetSystemMetrics(SM_CYICON), LR_SHARED);
        small = LoadImageW(wc.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                           GetSystemMetrics(SM_CYSMICON), LR_SHARED);
        if (big)
            SendMessageW(s_win, WM_SETICON, ICON_BIG, (LPARAM)big);
        if (small)
            SendMessageW(s_win, WM_SETICON, ICON_SMALL, (LPARAM)small);
    }
    ShowWindow(s_win, SW_SHOW);
    if (fullscreen)
        host_window_fullscreen(1);
    SetForegroundWindow(s_win);
    return 1;
}

void host_window_close(void)
{
    if (s_win) {
        DestroyWindow(s_win);
        s_win = NULL;
        s_full = 0;
    }
}

int host_window_visible(void) { return s_win && IsWindowVisible(s_win) && !IsIconic(s_win); }

double host_display_hz(void)
{
    MONITORINFOEXW mi;
    DEVMODEW dm;
    if (!s_win)
        return 0.0;
    memset(&mi, 0, sizeof mi);
    mi.cbSize = sizeof mi;
    memset(&dm, 0, sizeof dm);
    dm.dmSize = sizeof dm;
    if (!GetMonitorInfoW(MonitorFromWindow(s_win, MONITOR_DEFAULTTONEAREST), (MONITORINFO *)&mi) ||
        !EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) || dm.dmDisplayFrequency <= 1)
        return 0.0;
    /* Windows gives whole numbers, cut off: 59 is 59.94, 119 is 119.88, 143 is 143.86 */
    if ((dm.dmDisplayFrequency + 1) % 24 == 0 || (dm.dmDisplayFrequency + 1) % 30 == 0)
        return (dm.dmDisplayFrequency + 1) / 1.001;
    return dm.dmDisplayFrequency;
}

void *host_window_handle(void) { return s_win; }
void *host_win32_instance(void) { return GetModuleHandleW(NULL); }

void host_window_pixels(int *w, int *h)
{
    RECT r;
    *w = *h = 0;
    if (s_win && GetClientRect(s_win, &r)) {
        *w = r.right;
        *h = r.bottom;
    }
}

float host_window_scale(void)
{
    static UINT (WINAPI *dpi)(HWND);    /* Windows 10 1607 on */
    static int asked;
    UINT n;
    if (!asked) {
        asked = 1;
        dpi = (UINT (WINAPI *)(HWND))(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
    }
    n = s_win && dpi ? dpi(s_win) : 0;
    return n ? (float)n / 96.0f : 1.0f;
}

int host_poll_event(host_event *ev, uint32_t wait_ms)
{
    MSG m;
    while (s_qh == s_qt) {
        if (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
            continue;
        }
        if (wait_ms == 0 || MsgWaitForMultipleObjects(0, NULL, FALSE, wait_ms == 0xFFFFFFFFu ? INFINITE : wait_ms,
                                                      QS_ALLINPUT) == WAIT_TIMEOUT)
            return 0;
        wait_ms = 0;
    }
    *ev = s_q[s_qh];
    s_qh = (s_qh + 1) % QMAX;
    return 1;
}

void host_message_box(const char *text, const char *caption)
{
    WCHAR t[2048], c[128];
    fprintf(stderr, "%s: %s\n", caption ? caption : s_app_title, text ? text : "");
    wide(text ? text : "", t, 2048);
    wide(caption ? caption : s_app_title, c, 128);
    MessageBoxW(s_win, t, c, MB_OK);
}

/* ---- audio out: WASAPI ---- */
/* KSDATAFORMAT_SUBTYPE_IEEE_FLOAT (ksmedia.h), spelled here */
static const GUID k_subtype_float = { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 } };
static HANDLE        s_aev, s_athread;
static volatile LONG s_astop;
static host_audio_fn s_afn;
static void         *s_auser;
static int           s_arate;

typedef struct AudioOut {
    IAudioClient       *ac;
    IAudioRenderClient *rc;
    UINT32              frames;
    int                 ch;
} AudioOut;

static void out_close(AudioOut *o)
{
    if (o->ac)
        IAudioClient_Stop(o->ac);
    if (o->rc)
        IAudioRenderClient_Release(o->rc);
    if (o->ac)
        IAudioClient_Release(o->ac);
    memset(o, 0, sizeof *o);
}

static int out_open(AudioOut *o)
{
    IMMDeviceEnumerator *en = NULL;
    IMMDevice *dev = NULL;
    WAVEFORMATEXTENSIBLE wf;
    WAVEFORMATEX *mix = NULL;
    HRESULT hr;
    memset(o, 0, sizeof *o);
    if (FAILED(CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void **)&en)))
        return 0;
    hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &dev);
    IMMDeviceEnumerator_Release(en);
    if (FAILED(hr))
        return 0;
    hr = IMMDevice_Activate(dev, &IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&o->ac);
    IMMDevice_Release(dev);
    if (FAILED(hr)) {
        o->ac = NULL;
        return 0;
    }
    IAudioClient_GetMixFormat(o->ac, &mix);
    /* float at the mixer's rate; the shared-mode engine converts */
    memset(&wf, 0, sizeof wf);
    wf.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    wf.Format.nChannels = (WORD)(mix && mix->nChannels ? mix->nChannels : 2);
    wf.Format.nSamplesPerSec = (DWORD)s_arate;
    wf.Format.wBitsPerSample = 32;
    wf.Format.nBlockAlign = (WORD)(wf.Format.nChannels * 4);
    wf.Format.nAvgBytesPerSec = wf.Format.nSamplesPerSec * wf.Format.nBlockAlign;
    wf.Format.cbSize = 22;
    wf.Samples.wValidBitsPerSample = 32;
    wf.dwChannelMask = wf.Format.nChannels == 2 ? (SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT)
                       : mix && mix->wFormatTag == WAVE_FORMAT_EXTENSIBLE ? ((WAVEFORMATEXTENSIBLE *)mix)->dwChannelMask : 0;
    wf.SubFormat = k_subtype_float;
    if (mix)
        CoTaskMemFree(mix);
    o->ch = wf.Format.nChannels;
    if (FAILED(IAudioClient_Initialize(o->ac, AUDCLNT_SHAREMODE_SHARED,
                                       AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                                       AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
                                       400000, 0, (WAVEFORMATEX *)&wf, NULL)) ||
        FAILED(IAudioClient_GetBufferSize(o->ac, &o->frames)) ||
        FAILED(IAudioClient_GetService(o->ac, &IID_IAudioRenderClient, (void **)&o->rc)) ||
        FAILED(IAudioClient_SetEventHandle(o->ac, s_aev)) || FAILED(IAudioClient_Start(o->ac))) {
        out_close(o);
        return 0;
    }
    return 1;
}

/* fills what the device has room for; 0 when the device is lost */
static int out_fill(AudioOut *o)
{
    float tmp[2 * 1024];
    UINT32 pad = 0, n, k;
    BYTE *buf;
    if (FAILED(IAudioClient_GetCurrentPadding(o->ac, &pad)))
        return 0;
    for (n = o->frames - pad; n > 0;) {
        UINT32 m = n > 1024 ? 1024 : n;
        if (FAILED(IAudioRenderClient_GetBuffer(o->rc, m, &buf)))
            return 0;
        s_afn(tmp, (int)m, s_auser);
        /* the mixer is stereo; the device may have more channels */
        for (k = 0; k < m; k++) {
            float *f = (float *)buf + (size_t)k * (size_t)o->ch;
            int c;
            f[0] = o->ch > 1 ? tmp[2 * k] : (tmp[2 * k] + tmp[2 * k + 1]) * 0.5f;
            for (c = 1; c < o->ch; c++)
                f[c] = c == 1 ? tmp[2 * k + 1] : 0;
        }
        if (FAILED(IAudioRenderClient_ReleaseBuffer(o->rc, m, 0)))
            return 0;
        n -= m;
    }
    return 1;
}

static DWORD WINAPI audio_main(LPVOID p)
{
    AudioOut o;
    int up;
    (void)p;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    up = out_open(&o);
    while (!s_astop) {
        if (!up) {                      /* no device: another may come */
            Sleep(500);
            up = out_open(&o);
            continue;
        }
        WaitForSingleObject(s_aev, 100);
        if (!out_fill(&o)) {
            out_close(&o);
            up = 0;
        }
    }
    out_close(&o);
    CoUninitialize();
    return 0;
}

static int s_audio_off;
void host_audio_enable(int on) { s_audio_off = !on; }

int host_audio_open(int rate, host_audio_fn fn, void *user)
{
    if (s_athread)
        return 1;
    if (s_audio_off)
        return 0;
    s_arate = rate;
    s_afn = fn;
    s_auser = user;
    s_astop = 0;
    s_aev = CreateEventW(NULL, FALSE, FALSE, NULL);
    s_athread = CreateThread(NULL, 0, audio_main, NULL, 0, NULL);
    if (!s_athread) {
        CloseHandle(s_aev);
        return 0;
    }
    return 1;
}

void host_audio_close(void)
{
    if (!s_athread)
        return;
    InterlockedExchange(&s_astop, 1);
    SetEvent(s_aev);
    WaitForSingleObject(s_athread, INFINITE);
    CloseHandle(s_athread);
    CloseHandle(s_aev);
    s_athread = NULL;
}

/* ---- game controllers: SDL's (host/sdl/sdl_pads.c) ---- */
int host_pad_read(host_pad *o) { return sdl_pads_read(o); }
int host_pad_kind(char *name, int n) { return sdl_pads_kind(name, n); }
void host_pad_rumble(float heavy, float light) { sdl_pads_rumble(heavy, light); }

/* d3d_swap.c: DXGI, the same for both Direct3D renderers.
 *
 * The flip model with three buffers of the window's size, so that the display shows the game's own
 * buffer with no copy between. With vertical sync on, a frame is shown at each refresh of the
 * display, whatever its rate, and the frame latency object keeps the game at most two frames ahead
 * of it. With it off a frame is shown at once where the system allows it (tearing support). Both
 * are what a display with variable refresh needs to follow the game. */
#define COBJMACROS
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <stdio.h>
#include <string.h>
#include "d3d_swap.h"

#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = NULL; } } while (0)

IDXGIFactory1 *d3d_factory(void)
{
    static D3dFactoryFn fn;
    IDXGIFactory1 *f = NULL;
    HRESULT hr;
    if (!fn) {
        HMODULE m = LoadLibraryA("dxgi.dll");
        if (m)
            fn = (D3dFactoryFn)(void *)GetProcAddress(m, "CreateDXGIFactory1");
        if (!fn) {
            fprintf(stderr, "rdr: no dxgi.dll\n");
            return NULL;
        }
    }
    hr = fn(&IID_IDXGIFactory1, (void **)&f);
    if (FAILED(hr)) {
        fprintf(stderr, "rdr: CreateDXGIFactory1: 0x%08lx\n", (unsigned long)hr);
        return NULL;
    }
    return f;
}

IDXGIAdapter1 *d3d_adapter(IDXGIFactory1 *f, UINT i, char *gpu, int ngpu)
{
    IDXGIFactory6 *f6 = NULL;
    IDXGIAdapter1 *ad = NULL;
    DXGI_ADAPTER_DESC1 desc;
    HRESULT hr;
    gpu[0] = 0;
    if (SUCCEEDED(IDXGIFactory1_QueryInterface(f, &IID_IDXGIFactory6, (void **)&f6))) {
        hr = IDXGIFactory6_EnumAdapterByGpuPreference(f6, i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                      &IID_IDXGIAdapter1, (void **)&ad);
        REL(f6);
    } else {
        hr = IDXGIFactory1_EnumAdapters1(f, i, &ad);
    }
    if (FAILED(hr))
        return NULL;
    if (SUCCEEDED(IDXGIAdapter1_GetDesc1(ad, &desc)) && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
        if (!WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, gpu, ngpu, NULL, NULL) || !gpu[0])
            snprintf(gpu, (size_t)ngpu, "adapter %u", i);
    return ad;
}

int d3d_removed(HRESULT hr)
{
    return hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET ||
           hr == DXGI_ERROR_DEVICE_HUNG || hr == DXGI_ERROR_DRIVER_INTERNAL_ERROR;
}

static int tearing_allowed(IDXGIFactory1 *f)
{
    IDXGIFactory5 *f5 = NULL;
    BOOL allow = FALSE;
    if (FAILED(IDXGIFactory1_QueryInterface(f, &IID_IDXGIFactory5, (void **)&f5)))
        return 0;
    if (FAILED(IDXGIFactory5_CheckFeatureSupport(f5, DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allow, sizeof allow)))
        allow = FALSE;
    REL(f5);
    return allow != FALSE;
}

/* Windows 7 without its platform update: DXGI 1.1's swap chain, which copies. */
static HRESULT old_chain(D3dSwap *s, IDXGIFactory1 *f, IUnknown *dev, int w, int h)
{
    DXGI_SWAP_CHAIN_DESC d;
    memset(&d, 0, sizeof d);
    d.BufferDesc.Width = (UINT)w;
    d.BufferDesc.Height = (UINT)h;
    d.BufferDesc.Format = D3D_BACK_FORMAT;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = 1;
    d.OutputWindow = s->hwnd;
    d.Windowed = TRUE;
    d.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    /* (only the methods both interfaces have are used on it) */
    return IDXGIFactory1_CreateSwapChain(f, dev, &d, (IDXGISwapChain **)&s->chain);
}

int d3d_swap_make(D3dSwap *s, IDXGIFactory1 *f, IUnknown *dev, int w, int h)
{
    IDXGIFactory2 *f2 = NULL;
    IDXGISwapChain2 *sc2 = NULL;
    HRESULT hr = E_FAIL;
    HWND hwnd = s->hwnd;

    memset(s, 0, sizeof *s);
    s->hwnd = hwnd;
    if (!hwnd)
        return 0;
    if (SUCCEEDED(IDXGIFactory1_QueryInterface(f, &IID_IDXGIFactory2, (void **)&f2))) {
        /* Windows 10's flip model, then 8's, then the copying one; each first with everything
           and then without what an older system refuses */
        const UINT tear = tearing_allowed(f) ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
        const UINT wait = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
        const struct { DXGI_SWAP_EFFECT fx; UINT flags, n; } tries[] = {
            { DXGI_SWAP_EFFECT_FLIP_DISCARD, wait | tear, D3D_BACKS },
            { DXGI_SWAP_EFFECT_FLIP_DISCARD, wait, D3D_BACKS },
            { DXGI_SWAP_EFFECT_FLIP_DISCARD, 0, D3D_BACKS },
            { DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, wait, D3D_BACKS },
            { DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, 0, D3D_BACKS },
            { DXGI_SWAP_EFFECT_DISCARD, 0, 1 },
        };
        unsigned i;
        for (i = 0; i < sizeof tries / sizeof tries[0]; i++) {
            DXGI_SWAP_CHAIN_DESC1 d;
            memset(&d, 0, sizeof d);
            d.Width = (UINT)w;
            d.Height = (UINT)h;
            d.Format = D3D_BACK_FORMAT;
            d.SampleDesc.Count = 1;
            d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            d.BufferCount = tries[i].n;
            d.Scaling = DXGI_SCALING_STRETCH;
            d.SwapEffect = tries[i].fx;
            d.AlphaMode = tries[i].n > 1 ? DXGI_ALPHA_MODE_IGNORE : DXGI_ALPHA_MODE_UNSPECIFIED;
            d.Flags = tries[i].flags;
            hr = IDXGIFactory2_CreateSwapChainForHwnd(f2, dev, hwnd, &d, NULL, NULL, &s->chain);
            if (SUCCEEDED(hr)) {
                s->flags = d.Flags;
                s->flip = tries[i].n > 1;
                s->tearing = (d.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING) != 0;
                break;
            }
            if (d3d_removed(hr))
                break;
        }
        REL(f2);
    } else {
        hr = old_chain(s, f, dev, w, h);
    }
    if (FAILED(hr) || !s->chain) {
        fprintf(stderr, "rdr: no swap chain: 0x%08lx\n", (unsigned long)hr);
        s->chain = NULL;
        return 0;
    }
    /* Alt+Enter is the host's */
    IDXGIFactory1_MakeWindowAssociation(f, hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    if (FAILED(IDXGISwapChain1_QueryInterface(s->chain, &IID_IDXGISwapChain3, (void **)&s->chain3)))
        s->chain3 = NULL;
    if ((s->flags & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT) &&
        SUCCEEDED(IDXGISwapChain1_QueryInterface(s->chain, &IID_IDXGISwapChain2, (void **)&sc2))) {
        IDXGISwapChain2_SetMaximumFrameLatency(sc2, 2);
        s->waitable = IDXGISwapChain2_GetFrameLatencyWaitableObject(sc2);
        REL(sc2);
    }
    s->w = w;
    s->h = h;
    return 1;
}

void d3d_swap_free(D3dSwap *s)
{
    HWND hwnd = s->hwnd;
    if (s->waitable)
        CloseHandle(s->waitable);
    REL(s->chain3);
    REL(s->chain);
    memset(s, 0, sizeof *s);
    s->hwnd = hwnd;
}

int d3d_swap_resize(D3dSwap *s, int w, int h)
{
    HRESULT hr = IDXGISwapChain1_ResizeBuffers(s->chain, 0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN, s->flags);
    if (FAILED(hr)) {
        fprintf(stderr, "rdr: ResizeBuffers: 0x%08lx\n", (unsigned long)hr);
        return 0;
    }
    s->w = w;
    s->h = h;
    return 1;
}

void d3d_swap_wait(D3dSwap *s)
{
    /* exactly one wait for each present: one more or less would change how far ahead the game runs */
    if (s->waitable && !s->ready) {
        WaitForSingleObjectEx(s->waitable, 1000, FALSE);
        s->ready = 1;
    }
}

int d3d_swap_visible(D3dSwap *s)
{
    if (!s->occluded)
        return 1;
    /* covered at the last present: asks whether it still is, and shows nothing */
    if (IDXGISwapChain1_Present(s->chain, 0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        return 0;
    s->occluded = 0;
    return 1;
}

int d3d_swap_present(D3dSwap *s, int vsync)
{
    HRESULT hr;
    d3d_swap_wait(s);                                   /* (a chain made during the frame) */
    hr = IDXGISwapChain1_Present(s->chain, vsync ? 1 : 0, !vsync && s->tearing ? DXGI_PRESENT_ALLOW_TEARING : 0);
    if (hr == DXGI_STATUS_OCCLUDED)
        s->occluded = 1;
    else if (SUCCEEDED(hr))
        s->ready = 0;
    else if (d3d_removed(hr))
        return 0;
    else
        fprintf(stderr, "rdr: Present: 0x%08lx\n", (unsigned long)hr);
    return 1;
}

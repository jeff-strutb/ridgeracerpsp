/* d3d_swap.h: the window's swap chain, for both Direct3D renderers. Include after windows.h. */
#ifndef RR_D3D_SWAP_H
#define RR_D3D_SWAP_H

#include <dxgi1_6.h>

enum { D3D_BACKS = 3 };
#define D3D_BACK_FORMAT DXGI_FORMAT_R8G8B8A8_UNORM

typedef HRESULT (WINAPI *D3dFactoryFn)(REFIID, void **);

typedef struct D3dSwap {
    HWND hwnd;
    IDXGISwapChain1 *chain;             /* NULL: none yet */
    IDXGISwapChain3 *chain3;            /* where the system has it: the current buffer's number */
    int w, h;
    int flip;                           /* the flip model; else the older copying one */
    int tearing;                        /* frames may be shown without waiting for the display */
    UINT flags;
    HANDLE waitable;
    int ready;                          /* waited for since the last present: one wait each */
    int occluded;
} D3dSwap;

/* a DXGI factory; dxgi.dll is loaded the first time */
IDXGIFactory1 *d3d_factory(void);
/* the i-th display adapter, the fastest first where the system can say, NULL past the last; its
   name in gpu, "" for one that is only software */
IDXGIAdapter1 *d3d_adapter(IDXGIFactory1 *f, UINT i, char *gpu, int ngpu);
/* dev: the D3D12 command queue or the D3D11 device. 1 on success */
int  d3d_swap_make(D3dSwap *s, IDXGIFactory1 *f, IUnknown *dev, int w, int h);
void d3d_swap_free(D3dSwap *s);         /* every buffer let go first, the GPU done with them */
int  d3d_swap_resize(D3dSwap *s, int w, int h);  /* likewise */
/* keeps the game at most two frames ahead of the display: before a frame is recorded */
void d3d_swap_wait(D3dSwap *s);
/* 0 when the window is covered and the frame need not be presented */
int  d3d_swap_visible(D3dSwap *s);
/* presents; 0 when the device has been removed or reset */
int  d3d_swap_present(D3dSwap *s, int vsync);
int  d3d_removed(HRESULT hr);

#endif

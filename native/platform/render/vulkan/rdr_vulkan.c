/* rdr_vulkan.c: the renderer interface (render/rdr.h) on Vulkan 1.1: Linux's renderer, and it also
 * builds for macOS through MoltenVK.
 *
 * Every target, the screen included, is a colour image and, if it has one, a depth-stencil image
 * (both 4x multisampled where the device can) at the window's resolution, and a single-sampled copy
 * that shaders read. The copy is brought up to date only when somebody looks: when the target is used
 * as a texture, when the frame samples itself, and when the frame is shown. The picture has the
 * window's own size and shape, whatever they are. A frame that nobody can see is drawn all the same
 * and not presented, since the game draws some of its targets only once.
 *
 * The state of a draw that selects shader code or fixed function is its RdrKey: one pipeline per
 * key, made on first use from two shaders with specialisation constants. Everything else is
 * dynamic state, or lives in the uniform block. Vertices, indices, uniforms, bones and texture
 * uploads of a frame all come out of that frame's stream: chunks of mapped memory that grow
 * when a frame needs more and are used again once the GPU has finished with it.
 *
 * Presenting waits for the display (FIFO), which locks the frames to its refresh rate; no more than
 * two of them are ever queued. Two frames are in flight. What is freed while a frame may still
 * read it goes into the garbage of the newest frame and is destroyed when the GPU has finished that
 * one.
 *
 * Textures and meshes keep a copy of what they were made from. When the device is lost, everything
 * of Vulkan's is let go and made again from those copies at the next frame; the handles the game
 * holds do not change. Only what had been drawn into targets is gone: they start black.
 *
 * Two files in the save folder carry the pipelines from one session to the next: the driver's own
 * cache, and the keys met so far, whose pipelines are built at the start.
 *
 * The window's surface is the one part that differs by system: the host's window handle is an
 * SDL_Window on Linux, a CAMetalLayer on macOS and an ANativeWindow on Android, where it comes and
 * goes with the app: the surface is let go of when the host says so and made again on the next
 * window. Without a window frames are drawn and can be read back, and nothing is shown.
 *
 * A phone's GPU draws in tiles: what a pass loads and stores is what costs, four samples a pixel most
 * of all. There (s_tiled) the draws of a pass on a multisampled target are recorded apart and the pass
 * is opened when it ends, once it is known what has to be kept of it: the copy is resolved within the
 * pass, and of the screen's last pass in a frame nothing else is written. RR_VK_TILED=1 does the same
 * elsewhere, and RR_VK_BASIC=1 does without everything a device may lack: both for tests. */
#if defined(__APPLE__)
#define VK_USE_PLATFORM_METAL_EXT
#elif defined(__ANDROID__)
#define VK_USE_PLATFORM_ANDROID_KHR
#endif
#include <vulkan/vulkan.h>
#if defined(__ANDROID__)
#include <android/native_window.h>
#elif defined(__linux__)
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_vulkan.h>
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "host/host.h"
#include "render/rdr.h"
#include "rdr_vk_spv.h"

#if defined(__ANDROID__)
#define WINDOW_MAY_BE_AWAY 1            /* the surface is made when the window is back */
#else
#define WINDOW_MAY_BE_AWAY 0
#endif
#define FRAMES          2               /* in flight */
#define COLOR_FORMAT    VK_FORMAT_R8G8B8A8_UNORM
#define CHUNK_SIZE      (4u << 20)      /* one piece of a frame's stream */
#define BLOCK_SIZE      (32u << 20)     /* one piece of device memory */
#define MAX_QUERIES     512             /* visibility tests in a frame */

/* A piece of a block of device memory. */
typedef struct Mem {
    int block;                          /* -1: none */
    VkDeviceSize off, size;
    uint8_t *map;                       /* where the processor sees it, or NULL */
} Mem;

typedef struct Range { VkDeviceSize off, size; } Range;

typedef struct Block {
    VkDeviceMemory mem;                 /* VK_NULL_HANDLE: the slot is free */
    uint32_t type;
    int images;                         /* buffers and images never share a block */
    VkDeviceSize size;
    uint8_t *map;
    Range *hole;                        /* free ranges, by offset */
    int nhole, caphole;
} Block;

typedef struct Chunk {
    VkBuffer buf;
    Mem mem;
    VkDeviceSize size, used;
    int idle;                           /* frames in a row that did not need it */
    VkDescriptorSet uset, bset;         /* the uniform block and the bones, at a dynamic offset */
    int upool, bpool;
} Chunk;

/* Where something was put in the stream. */
typedef struct Slice { VkBuffer buf; VkDeviceSize off; uint8_t *map; Chunk *chunk; } Slice;

typedef enum JunkKind { JUNK_IMAGE, JUNK_VIEW, JUNK_BUFFER, JUNK_FRAMEBUFFER, JUNK_SET } JunkKind;
typedef struct Junk {
    JunkKind kind;
    union { VkImage image; VkImageView view; VkBuffer buffer; VkFramebuffer fb; VkDescriptorSet set; } h;
    int pool;
    Mem mem;
} Junk;

typedef struct Frame {
    VkCommandPool pool;
    VkCommandBuffer up, cmd;            /* the uploads, run first; the drawing */
    VkCommandBuffer *part;              /* s_tiled: the draws of one pass each */
    int npart, cappart, partused;
    int up_open, up_used;
    VkFence fence;
    int submitted;                      /* the fence is still to be waited for */
    VkSemaphore acquired;
    Chunk **chunk;
    int nchunk, capchunk;
    Junk *junk;
    int njunk, capjunk;
    VkQueryPool queries;
    int nquery;
    struct { float *result; float total; } query[MAX_QUERIES];
} Frame;

typedef struct Target Target;

typedef struct TexSet { int sampler, pool; VkDescriptorSet set; } TexSet;

typedef struct Tex {
    VkImage image;
    VkImageView view;
    Mem mem;
    int w, h, levels;
    uint32_t *pixels;                   /* every level, one after the other */
    uint32_t drawn;                     /* the last frame that drew with it */
    TexSet *set;                        /* a descriptor set for each sampler it was used with */
    int nset, capset;
    Target *target;                     /* it is this target's copy */
} Tex;

struct Target {
    float w, h;                         /* the game's pixels */
    int pw, ph;                         /* real pixels; 0 before the first frame */
    int fixed;                          /* its size is w x h real pixels */
    int whole;                          /* its size and shape are always the screen's */
    int zbuf;                           /* it has a depth and stencil buffer */
    VkSampleCountFlagBits samples;
    VkImage color, depth;
    Mem color_mem, depth_mem;
    VkImageView color_view, depth_view;
    VkFramebuffer fb;
    VkFramebuffer fb_resolve;           /* s_tiled: the same and the copy, which the pass resolves into */
    RdrTex tex;                         /* the single-sampled copy */
    int fresh;                          /* what is in the attachments is not wanted */
    int dirty;                          /* drawn to since the copy was made */
    int clear;                          /* GFX_CLEAR_*: to be cleared when its next pass begins */
    float clear_rgb[3], clear_depth;
    int clear_stencil;
};

typedef struct Mesh {
    VkBuffer buf;
    Mem mem;
    uint8_t *data;                      /* what buf holds: vertices, skin, indices */
    VkDeviceSize size, skin_off, idx_off;
    uint32_t nv, nidx;
    int skinned;
} Mesh;

static VkInstance s_inst;
static VkPhysicalDevice s_phys;
static VkPhysicalDeviceProperties s_props;
static VkPhysicalDeviceMemoryProperties s_memprops;
static VkPhysicalDeviceFeatures s_feat;                 /* those switched on */
static VkDevice s_dev;
static VkQueue s_queue;
static uint32_t s_qfam;
static int s_started;                                   /* between rdr_init and rdr_shutdown */
static uint32_t s_target_losses;                        /* times the targets' pictures went with a device */
static int s_lost;                                      /* the device is gone: the next frame makes a new one */
static VkFormat s_depth_format;
static VkSampleCountFlagBits s_samples;                 /* of a target that scales with the window */
static int s_tiled;                                     /* see above */

static Block *s_block;
static int s_nblock;

static Frame s_frame[FRAMES];
static Frame *s_fr = s_frame;                           /* being filled, or the last one filled */
static int s_open;                                      /* s_fr is being filled */
static int s_recording;                                 /* between rdr_frame_begin and _end */
static uint32_t s_frame_no = 1;

static VkDescriptorPool *s_dpool;
static int s_ndpool;
static VkDescriptorSetLayout s_uni_layout, s_tex_layout;
static VkPipelineLayout s_draw_layout, s_quad_layout;
static VkSampler s_sampler[2 * 2 * 2 * 2 * 3];

enum { KEEP, RESOLVE, RESOLVE_ONLY };                   /* what a pass leaves: its samples, the copy too, only that */
static VkRenderPass s_pass[2][2][8];                    /* [one sample][depth buffer][GFX_CLEAR_* to clear] */
static VkRenderPass s_rpass[2][8][2];                   /* s_tiled: [depth buffer][to clear][RESOLVE_ONLY] */

static Tex **s_tex;                                     /* [0] is the white texel */
static uint32_t s_ntex, s_captex;
static uint32_t *s_texfree;
static uint32_t s_ntexfree, s_captexfree;
static Mesh **s_mesh;
static uint32_t s_nmesh, s_capmesh;
static Target **s_target;                               /* [0] is the screen */
static uint32_t s_ntarget, s_captarget;

static void *s_window;
static VkSurfaceKHR s_surface;
static VkSwapchainKHR s_swap;
static VkFormat s_swap_format;
static VkRenderPass s_swap_pass;
static VkPipeline s_swap_pipe;
static uint32_t s_nswap, s_swap_w, s_swap_h;            /* the size as the player sees it */
static uint32_t s_image_w, s_image_h;                   /* that of the images, as the display is built */
static int s_swap_turn;                                 /* quarter turns clockwise from the first to the second */
static VkImageView *s_swap_view;
static VkFramebuffer *s_swap_fb;
static VkSemaphore *s_swap_done;                        /* one an image: a present may still hold it */
static int s_swap_stale;                                /* 1: look whether it still fits, 2: make it anew */
static int s_ask_w, s_ask_h;                            /* the window's size it was made for */
static int s_vsync = 1;
static int s_show;                                      /* this frame goes to the window */
static int s_starved;                                   /* the window gave no image the last time */
static PFN_vkWaitForPresentKHR s_wait_present;          /* NULL: the device cannot say what was shown */
static uint64_t s_present_id;                           /* of the last present to s_swap; 0: none yet */

#define VK_OK(x) vk_check((x), #x)
static int vk_check(VkResult r, const char *what)
{
    if (r >= 0)
        return 1;
    if (r == VK_ERROR_DEVICE_LOST)
        s_lost = 1;
    fprintf(stderr, "vulkan: %.80s: %d\n", what, (int)r);
    return 0;
}

/* There is a device to work with. */
static int usable(void)
{
    return s_dev && !s_lost;
}

/* Room for one more in an array that doubles. */
static void *grow(void *p, int n, int *cap, size_t size)
{
    if (n < *cap)
        return p;
    *cap = *cap ? *cap * 2 : 16;
    p = realloc(p, (size_t)*cap * size);
    if (!p) {
        fprintf(stderr, "vulkan: out of memory\n");
        abort();
    }
    return p;
}

static void *zalloc(size_t size)
{
    void *p = calloc(1, size);
    if (!p) {
        fprintf(stderr, "vulkan: out of memory\n");
        abort();
    }
    return p;
}

/* ---- device memory ------------------------------------------------------------------------- */
static uint32_t mem_type(uint32_t bits, VkMemoryPropertyFlags need, VkMemoryPropertyFlags like)
{
    for (int pass = 0; pass < 2; pass++) {
        VkMemoryPropertyFlags want = pass ? need : need | like;
        for (uint32_t i = 0; i < s_memprops.memoryTypeCount; i++)
            if (bits >> i & 1 && (s_memprops.memoryTypes[i].propertyFlags & want) == want)
                return i;
    }
    return UINT32_MAX;
}

static int block_new(uint32_t type, int images, VkDeviceSize size)
{
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    Block b = { 0 };
    int i;
    ai.allocationSize = size;
    ai.memoryTypeIndex = type;
    if (vkAllocateMemory(s_dev, &ai, NULL, &b.mem) != VK_SUCCESS)
        return -1;
    if (s_memprops.memoryTypes[type].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT && !images) {
        void *map = NULL;
        if (vkMapMemory(s_dev, b.mem, 0, VK_WHOLE_SIZE, 0, &map) != VK_SUCCESS) {
            vkFreeMemory(s_dev, b.mem, NULL);
            return -1;
        }
        b.map = map;
    }
    b.type = type;
    b.images = images;
    b.size = size;
    b.hole = grow(NULL, 0, &b.caphole, sizeof *b.hole);
    b.hole[0] = (Range){ 0, size };
    b.nhole = 1;
    for (i = 0; i < s_nblock && s_block[i].mem; i++)
        ;
    if (i == s_nblock) {
        s_block = realloc(s_block, (size_t)(s_nblock + 1) * sizeof *s_block);
        if (!s_block)
            abort();
        s_nblock++;
    }
    s_block[i] = b;
    return i;
}

/* Takes size bytes out of the first hole of the block that holds them. */
static int block_take(int bi, VkDeviceSize size, VkDeviceSize align, Mem *out)
{
    Block *b = &s_block[bi];
    for (int i = 0; i < b->nhole; i++) {
        Range r = b->hole[i];
        VkDeviceSize at = (r.off + align - 1) / align * align;
        VkDeviceSize lead = at - r.off, tail;
        if (lead + size > r.size)
            continue;
        tail = r.size - lead - size;
        if (lead && tail) {
            b->hole = grow(b->hole, b->nhole, &b->caphole, sizeof *b->hole);
            memmove(&b->hole[i + 1], &b->hole[i], (size_t)(b->nhole - i) * sizeof *b->hole);
            b->nhole++;
            b->hole[i] = (Range){ r.off, lead };
            b->hole[i + 1] = (Range){ at + size, tail };
        } else if (lead) {
            b->hole[i].size = lead;
        } else if (tail) {
            b->hole[i] = (Range){ at + size, tail };
        } else {
            b->nhole--;
            memmove(&b->hole[i], &b->hole[i + 1], (size_t)(b->nhole - i) * sizeof *b->hole);
        }
        *out = (Mem){ bi, at, size, b->map ? b->map + at : NULL };
        return 1;
    }
    return 0;
}

static int mem_alloc(const VkMemoryRequirements *rq, VkMemoryPropertyFlags need, VkMemoryPropertyFlags like,
                     int images, Mem *out)
{
    uint32_t type = mem_type(rq->memoryTypeBits, need, like);
    int bi = -1;
    out->block = -1;
    if (type == UINT32_MAX)
        return 0;
    if (rq->size <= BLOCK_SIZE / 4) {
        for (int i = 0; i < s_nblock; i++)
            if (s_block[i].mem && s_block[i].type == type && s_block[i].images == images &&
                block_take(i, rq->size, rq->alignment, out))
                return 1;
        bi = block_new(type, images, BLOCK_SIZE);
    }
    if (bi < 0)                         /* a big one has a block to itself */
        bi = block_new(type, images, rq->size);
    if (bi < 0 && like) {
        VkMemoryRequirements again = *rq;
        again.memoryTypeBits &= ~(1u << type);
        return mem_alloc(&again, need, 0, images, out);
    }
    if (bi < 0) {
        fprintf(stderr, "vulkan: no device memory for %llu bytes\n", (unsigned long long)rq->size);
        return 0;
    }
    return block_take(bi, rq->size, rq->alignment, out);
}

static void mem_free(Mem *m)
{
    Block *b;
    int i, spare = 0;
    if (m->block < 0 || !m->size)
        return;
    b = &s_block[m->block];
    for (i = 0; i < b->nhole && b->hole[i].off < m->off; i++)
        ;
    b->hole = grow(b->hole, b->nhole, &b->caphole, sizeof *b->hole);
    memmove(&b->hole[i + 1], &b->hole[i], (size_t)(b->nhole - i) * sizeof *b->hole);
    b->hole[i] = (Range){ m->off, m->size };
    b->nhole++;
    for (i = i ? i - 1 : 0; i + 1 < b->nhole && b->hole[i].off <= m->off + m->size;) {
        if (b->hole[i].off + b->hole[i].size == b->hole[i + 1].off) {
            b->hole[i].size += b->hole[i + 1].size;
            b->nhole--;
            memmove(&b->hole[i + 1], &b->hole[i + 2], (size_t)(b->nhole - i - 1) * sizeof *b->hole);
        } else {
            i++;
        }
    }
    if (b->nhole == 1 && b->hole[0].size == b->size) {  /* empty: keep one of each kind */
        for (i = 0; i < s_nblock; i++)
            spare |= i != m->block && s_block[i].mem && s_block[i].type == b->type &&
                     s_block[i].images == b->images && s_block[i].size == BLOCK_SIZE &&
                     s_block[i].nhole == 1 && s_block[i].hole[0].size == BLOCK_SIZE;
        if (spare || b->size != BLOCK_SIZE) {
            vkFreeMemory(s_dev, b->mem, NULL);
            free(b->hole);
            memset(b, 0, sizeof *b);
        }
    }
    m->block = -1;
    m->size = 0;
}

static int buffer_new(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags need,
                      VkMemoryPropertyFlags like, VkBuffer *buf, Mem *mem)
{
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    VkMemoryRequirements rq;
    bi.size = size;
    bi.usage = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    mem->block = -1;
    if (!VK_OK(vkCreateBuffer(s_dev, &bi, NULL, buf)))
        return 0;
    vkGetBufferMemoryRequirements(s_dev, *buf, &rq);
    if (mem_alloc(&rq, need, like, 0, mem) &&
        VK_OK(vkBindBufferMemory(s_dev, *buf, s_block[mem->block].mem, mem->off)))
        return 1;
    vkDestroyBuffer(s_dev, *buf, NULL);
    mem_free(mem);
    *buf = VK_NULL_HANDLE;
    return 0;
}

static int image_new(int w, int h, int levels, VkFormat format, VkSampleCountFlagBits samples,
                     VkImageUsageFlags usage, VkImageAspectFlags aspect, VkImage *image, Mem *mem,
                     VkImageView *view)
{
    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    VkMemoryRequirements rq;
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = format;
    ii.extent = (VkExtent3D){ (uint32_t)w, (uint32_t)h, 1 };
    ii.mipLevels = (uint32_t)levels;
    ii.arrayLayers = 1;
    ii.samples = samples;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = usage;
    ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    mem->block = -1;
    *view = VK_NULL_HANDLE;
    if (!VK_OK(vkCreateImage(s_dev, &ii, NULL, image)))
        return 0;
    vkGetImageMemoryRequirements(s_dev, *image, &rq);
    vi.image = *image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = format;
    vi.subresourceRange = (VkImageSubresourceRange){ aspect, 0, (uint32_t)levels, 0, 1 };
    if (mem_alloc(&rq, 0, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 1, mem) &&
        VK_OK(vkBindImageMemory(s_dev, *image, s_block[mem->block].mem, mem->off)) &&
        VK_OK(vkCreateImageView(s_dev, &vi, NULL, view)))
        return 1;
    vkDestroyImage(s_dev, *image, NULL);
    mem_free(mem);
    *image = VK_NULL_HANDLE;
    *view = VK_NULL_HANDLE;
    return 0;
}

static void barrier(VkCommandBuffer c, VkImage image, VkImageAspectFlags aspect, int levels, VkImageLayout from,
                    VkImageLayout to, VkPipelineStageFlags src_stage, VkAccessFlags src_access,
                    VkPipelineStageFlags dst_stage, VkAccessFlags dst_access)
{
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    b.srcAccessMask = src_access;
    b.dstAccessMask = dst_access;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = (VkImageSubresourceRange){ aspect, 0, (uint32_t)levels, 0, 1 };
    vkCmdPipelineBarrier(c, src_stage, dst_stage, 0, 0, NULL, 0, NULL, 1, &b);
}

/* ---- descriptor sets ----------------------------------------------------------------------- */
static VkDescriptorSet set_new(VkDescriptorSetLayout layout, int *pool)
{
    VkDescriptorSetAllocateInfo ai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    VkDescriptorPoolSize size[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1024 },
                                     { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 128 } };
    VkDescriptorPoolCreateInfo pi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    VkDescriptorSet set;
    VkDescriptorPool p;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &layout;
    for (int i = s_ndpool - 1; i >= 0; i--) {
        ai.descriptorPool = s_dpool[i];
        if (vkAllocateDescriptorSets(s_dev, &ai, &set) == VK_SUCCESS) {
            *pool = i;
            return set;
        }
    }
    pi.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    pi.maxSets = 1024 + 128;
    pi.poolSizeCount = 2;
    pi.pPoolSizes = size;
    if (!VK_OK(vkCreateDescriptorPool(s_dev, &pi, NULL, &p)))
        return VK_NULL_HANDLE;
    s_dpool = realloc(s_dpool, (size_t)(s_ndpool + 1) * sizeof *s_dpool);
    if (!s_dpool)
        abort();
    s_dpool[s_ndpool] = p;
    *pool = s_ndpool++;
    ai.descriptorPool = p;
    return VK_OK(vkAllocateDescriptorSets(s_dev, &ai, &set)) ? set : VK_NULL_HANDLE;
}

/* ---- frames -------------------------------------------------------------------------------- */
static void junk(Junk j)
{
    s_fr->junk = grow(s_fr->junk, s_fr->njunk, &s_fr->capjunk, sizeof *s_fr->junk);
    s_fr->junk[s_fr->njunk++] = j;
}

static void junk_empty(Frame *f)
{
    for (int i = 0; i < f->njunk; i++) {
        Junk *j = &f->junk[i];
        switch (j->kind) {
        case JUNK_IMAGE:        vkDestroyImage(s_dev, j->h.image, NULL); mem_free(&j->mem); break;
        case JUNK_VIEW:         vkDestroyImageView(s_dev, j->h.view, NULL); break;
        case JUNK_BUFFER:       vkDestroyBuffer(s_dev, j->h.buffer, NULL); mem_free(&j->mem); break;
        case JUNK_FRAMEBUFFER:  vkDestroyFramebuffer(s_dev, j->h.fb, NULL); break;
        case JUNK_SET:          vkFreeDescriptorSets(s_dev, s_dpool[j->pool], 1, &j->h.set); break;
        }
    }
    f->njunk = 0;
}

static void chunk_destroy(Chunk *c)
{
    if (c->uset)
        vkFreeDescriptorSets(s_dev, s_dpool[c->upool], 1, &c->uset);
    if (c->bset)
        vkFreeDescriptorSets(s_dev, s_dpool[c->bpool], 1, &c->bset);
    if (c->buf)
        vkDestroyBuffer(s_dev, c->buf, NULL);
    mem_free(&c->mem);
    free(c);
}

/* The answers of the visibility tests of a frame the GPU has finished. */
static void queries_read(Frame *f)
{
    uint64_t n[MAX_QUERIES];
    if (f->nquery && vkGetQueryPoolResults(s_dev, f->queries, 0, (uint32_t)f->nquery, sizeof n, n, sizeof n[0],
                                           VK_QUERY_RESULT_64_BIT) == VK_SUCCESS)
        for (int i = 0; i < f->nquery; i++) {
            float share = (float)n[i] / f->query[i].total;
            if (!s_feat.occlusionQueryPrecise)      /* only whether anything was seen */
                share = n[i] ? 1.0f : 0.0f;
            *f->query[i].result = share < 1.0f ? share : 1.0f;
        }
    f->nquery = 0;
}

static void frame_wait(Frame *f)
{
    if (!f->submitted)
        return;
    VK_OK(vkWaitForFences(s_dev, 1, &f->fence, VK_TRUE, UINT64_MAX));
    f->submitted = 0;
    if (!s_lost)
        queries_read(f);
}

/* Takes the older frame for filling, once the GPU has finished it. Uploads may ask for it before
   rdr_frame_begin does. */
static void frame_open(void)
{
    Frame *f;
    if (s_open)
        return;
    f = s_fr = &s_frame[(s_fr - s_frame + 1) % FRAMES];
    frame_wait(f);
    junk_empty(f);
    vkResetCommandPool(s_dev, f->pool, 0);
    f->partused = 0;
    f->up_open = 0;
    f->nquery = 0;
    for (int i = 0; i < f->nchunk; i++) {
        Chunk *c = f->chunk[i];
        c->idle = c->used ? 0 : c->idle + 1;
        c->used = 0;
        if (i && c->idle > 120) {               /* a load's worth of uploads is not kept */
            chunk_destroy(c);
            f->chunk[i--] = f->chunk[--f->nchunk];
        }
    }
    s_open = 1;
}

/* The command buffer that runs before the frame's drawing. */
static VkCommandBuffer up_begin(void)
{
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    frame_open();
    if (!s_fr->up_open) {
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(s_fr->up, &bi);
        s_fr->up_open = 1;
    }
    return s_fr->up;
}

/* size bytes of the frame's stream. */
static int stream(VkDeviceSize size, VkDeviceSize align, Slice *out)
{
    Chunk *c;
    VkDescriptorBufferInfo bi[2];
    VkWriteDescriptorSet wr[2];
    frame_open();
    for (int i = s_fr->nchunk - 1; i >= 0; i--) {
        VkDeviceSize at;
        c = s_fr->chunk[i];
        at = (c->used + align - 1) / align * align;
        if (at + size <= c->size) {
            c->used = at + size;
            *out = (Slice){ c->buf, at, c->mem.map + at, c };
            return 1;
        }
    }
    c = zalloc(sizeof *c);
    c->mem.block = -1;
    c->size = size > CHUNK_SIZE ? size : CHUNK_SIZE;
    if (!buffer_new(c->size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 0, &c->buf, &c->mem) ||
        !(c->uset = set_new(s_uni_layout, &c->upool)) || !(c->bset = set_new(s_uni_layout, &c->bpool))) {
        chunk_destroy(c);
        return 0;
    }
    memset(wr, 0, sizeof wr);
    for (int i = 0; i < 2; i++) {
        bi[i] = (VkDescriptorBufferInfo){ c->buf, 0, i ? RDR_MAX_BONES * 64 : sizeof(RdrUniforms) };
        wr[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        wr[i].dstSet = i ? c->bset : c->uset;
        wr[i].descriptorCount = 1;
        wr[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        wr[i].pBufferInfo = &bi[i];
    }
    vkUpdateDescriptorSets(s_dev, 2, wr, 0, NULL);
    s_fr->chunk = grow(s_fr->chunk, s_fr->nchunk, &s_fr->capchunk, sizeof *s_fr->chunk);
    s_fr->chunk[s_fr->nchunk++] = c;
    c->used = size;
    *out = (Slice){ c->buf, 0, c->mem.map, c };
    return 1;
}

/* ---- textures ------------------------------------------------------------------------------ */
static void pass_end(void);

static Tex *tex_get(RdrTex t)
{
    return t < s_ntex ? s_tex[t] : NULL;
}

static RdrTex tex_slot(Tex *t)
{
    uint32_t i;
    if (s_ntexfree) {
        i = s_texfree[--s_ntexfree];
    } else {
        int cap = (int)s_captex;
        s_tex = grow(s_tex, (int)s_ntex, &cap, sizeof *s_tex);
        s_captex = (uint32_t)cap;
        i = s_ntex++;
    }
    s_tex[i] = t;
    return i;
}

static int level_size(int n, int level)
{
    return n >> level > 1 ? n >> level : 1;
}

/* Puts levels first .. first + n - 1 into the texture. What is in the image already is kept when
   old says there is something. */
static int tex_upload(Tex *t, int first, int n, const uint32_t *const *level, int old)
{
    VkBufferImageCopy cp[GFX_MAX_LEVELS] = { 0 };
    VkDeviceSize size = 0;
    VkCommandBuffer c;
    Slice s;
    for (int i = 0; i < n; i++) {
        int w = level_size(t->w, first + i), h = level_size(t->h, first + i);
        cp[i].bufferOffset = size;
        cp[i].imageSubresource = (VkImageSubresourceLayers){ VK_IMAGE_ASPECT_COLOR_BIT, (uint32_t)(first + i), 0, 1 };
        cp[i].imageExtent = (VkExtent3D){ (uint32_t)w, (uint32_t)h, 1 };
        size += (VkDeviceSize)w * (VkDeviceSize)h * 4;
    }
    if (!stream(size, 16, &s))
        return 0;
    for (int i = 0; i < n; i++) {
        memcpy(s.map + cp[i].bufferOffset, level[i],
               (size_t)cp[i].imageExtent.width * cp[i].imageExtent.height * 4);
        cp[i].bufferOffset += s.off;
    }
    if (s_recording && t->drawn == s_frame_no) {        /* draws before this one keep the old texels */
        pass_end();
        c = s_fr->cmd;
    } else {
        c = up_begin();
    }
    barrier(c, t->image, VK_IMAGE_ASPECT_COLOR_BIT, t->levels,
            old ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            old ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT
                : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
            old ? VK_ACCESS_TRANSFER_WRITE_BIT : 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    vkCmdCopyBufferToImage(c, s.buf, t->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (uint32_t)n, cp);
    barrier(c, t->image, VK_IMAGE_ASPECT_COLOR_BIT, t->levels, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
    return 1;
}

/* Frees what the texture holds, once no frame can be reading it. */
static void tex_drop(Tex *t)
{
    for (int i = 0; i < t->nset; i++)
        junk((Junk){ .kind = JUNK_SET, .h.set = t->set[i].set, .pool = t->set[i].pool });
    t->nset = 0;
    if (t->view)
        junk((Junk){ .kind = JUNK_VIEW, .h.view = t->view });
    if (t->image)
        junk((Junk){ .kind = JUNK_IMAGE, .h.image = t->image, .mem = t->mem });
    t->view = VK_NULL_HANDLE;
    t->image = VK_NULL_HANDLE;
    t->mem = (Mem){ .block = -1 };
}

/* Where a level starts in the texture's own copy; the level after the last: how long it is. */
static size_t level_at(const Tex *t, int level)
{
    size_t n = 0;
    for (int i = 0; i < level; i++)
        n += (size_t)level_size(t->w, i) * (size_t)level_size(t->h, i);
    return n;
}

/* Makes the image from the texture's own copy. */
static int tex_fill(Tex *t)
{
    const uint32_t *level[GFX_MAX_LEVELS];
    for (int i = 0; i < t->levels; i++)
        level[i] = t->pixels + level_at(t, i);
    if (!image_new(t->w, t->h, t->levels, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT,
                   VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
                   &t->image, &t->mem, &t->view))
        return 0;
    if (tex_upload(t, 0, t->levels, level, 0))
        return 1;
    tex_drop(t);
    return 0;
}

RdrTex rdr_tex_new(int w, int h, int levels, const uint32_t *const *level)
{
    Tex *t;
    int most = 1;
    if (!s_started || w <= 0 || h <= 0 || levels <= 0)
        return 0;
    while (most < GFX_MAX_LEVELS && (w >> most || h >> most))
        most++;
    t = zalloc(sizeof *t);
    t->w = w;
    t->h = h;
    t->levels = levels < most ? levels : most;
    t->mem.block = -1;
    t->pixels = zalloc(level_at(t, t->levels) * sizeof *t->pixels);
    for (int i = 0; i < t->levels; i++)
        memcpy(t->pixels + level_at(t, i), level[i], (level_at(t, i + 1) - level_at(t, i)) * sizeof *t->pixels);
    if (usable() && !tex_fill(t) && !s_lost) {          /* without a device it is made with the next one */
        free(t->pixels);
        free(t);
        return 0;
    }
    return tex_slot(t);
}

void rdr_tex_update(RdrTex h, int level, const uint32_t *rgba)
{
    Tex *t = tex_get(h);
    if (!h || !t || t->target || level < 0 || level >= t->levels)
        return;
    memcpy(t->pixels + level_at(t, level), rgba, (level_at(t, level + 1) - level_at(t, level)) * sizeof *rgba);
    if (usable() && t->image)
        tex_upload(t, level, 1, &rgba, 1);
}

static void tex_release(RdrTex h)
{
    Tex *t = tex_get(h);
    int cap = (int)s_captexfree;
    if (!t)
        return;
    tex_drop(t);
    free(t->pixels);
    free(t->set);
    free(t);
    s_tex[h] = NULL;
    s_texfree = grow(s_texfree, (int)s_ntexfree, &cap, sizeof *s_texfree);
    s_captexfree = (uint32_t)cap;
    s_texfree[s_ntexfree++] = h;
}

void rdr_tex_free(RdrTex h)
{
    Tex *t = tex_get(h);
    if (h && t && !t->target)
        tex_release(h);
}

static VkSampler sampler_for(const RdrSampler *s, int *index)
{
    int mip = s->mip > 2 ? 2 : s->mip;
    int i = (!!s->clamp_u | !!s->clamp_v << 1 | !!s->min_linear << 2 | !!s->mag_linear << 3) * 3 + mip;
    VkSamplerCreateInfo ci = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    *index = i;
    if (s_sampler[i])
        return s_sampler[i];
    ci.magFilter = s->mag_linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    ci.minFilter = s->min_linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    ci.mipmapMode = mip == 2 ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
    ci.addressModeU = s->clamp_u ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
    ci.addressModeV = s->clamp_v ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
    ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    /* without mipmaps the level still has to be able to pass 0, or the minifying filter would
       never be chosen; below a half it is always level 0 */
    ci.maxLod = mip ? VK_LOD_CLAMP_NONE : 0.25f;
    if (!VK_OK(vkCreateSampler(s_dev, &ci, NULL, &s_sampler[i])))
        s_sampler[i] = VK_NULL_HANDLE;
    return s_sampler[i];
}

static VkDescriptorSet tex_set(Tex *t, const RdrSampler *s)
{
    VkDescriptorImageInfo ii;
    VkWriteDescriptorSet wr = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    TexSet n;
    ii.sampler = sampler_for(s, &n.sampler);
    for (int i = 0; i < t->nset; i++)
        if (t->set[i].sampler == n.sampler)
            return t->set[i].set;
    if (!ii.sampler || !t->view || !(n.set = set_new(s_tex_layout, &n.pool)))
        return VK_NULL_HANDLE;
    ii.imageView = t->view;
    ii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    wr.dstSet = n.set;
    wr.descriptorCount = 1;
    wr.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wr.pImageInfo = &ii;
    vkUpdateDescriptorSets(s_dev, 1, &wr, 0, NULL);
    t->set = grow(t->set, t->nset, &t->capset, sizeof *t->set);
    t->set[t->nset++] = n;
    return n.set;
}

/* ---- meshes -------------------------------------------------------------------------------- */
/* Makes the buffer from the mesh's own copy. */
static int mesh_fill(Mesh *m)
{
    VkBufferMemoryBarrier b = { VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
    VkBufferCopy cp;
    VkCommandBuffer c;
    Slice s;
    if (!stream(m->size, 16, &s) ||
        !buffer_new(m->size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                    0, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &m->buf, &m->mem))
        return 0;
    memcpy(s.map, m->data, m->size);
    c = up_begin();
    cp = (VkBufferCopy){ s.off, 0, m->size };
    vkCmdCopyBuffer(c, s.buf, m->buf, 1, &cp);
    b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.buffer = m->buf;
    b.size = VK_WHOLE_SIZE;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT, 0, 0, NULL, 1, &b,
                         0, NULL);
    return 1;
}

static void mesh_drop(Mesh *m)
{
    if (m->buf)
        junk((Junk){ .kind = JUNK_BUFFER, .h.buffer = m->buf, .mem = m->mem });
    m->buf = VK_NULL_HANDLE;
    m->mem = (Mem){ .block = -1 };
}

RdrBuf rdr_mesh_new(const GfxVtx *v, const GfxSkin *skin, uint32_t nv, const uint32_t *idx, uint32_t nidx)
{
    size_t vsize = (size_t)nv * sizeof *v, ssize = skin ? (size_t)nv * sizeof *skin : 0;
    size_t isize = idx ? (size_t)nidx * sizeof *idx : 0;
    Mesh *m;
    uint32_t i;
    if (!s_started || !v || !nv)
        return 0;
    m = zalloc(sizeof *m);
    m->mem.block = -1;
    m->nv = nv;
    m->nidx = idx ? nidx : 0;
    m->skinned = skin != NULL;
    m->skin_off = vsize;
    m->idx_off = vsize + ssize;
    m->size = vsize + ssize + isize;
    m->data = zalloc(m->size);
    memcpy(m->data, v, vsize);
    if (ssize)
        memcpy(m->data + m->skin_off, skin, ssize);
    if (isize)
        memcpy(m->data + m->idx_off, idx, isize);
    if (usable() && !mesh_fill(m) && !s_lost) {         /* without a device it is made with the next one */
        free(m->data);
        free(m);
        return 0;
    }
    for (i = 1; i < s_nmesh && s_mesh[i]; i++)
        ;
    if (i >= s_nmesh) {
        int cap = (int)s_capmesh;
        i = s_nmesh ? s_nmesh : 1;                      /* 0 means none */
        s_mesh = grow(s_mesh, (int)i, &cap, sizeof *s_mesh);
        s_capmesh = (uint32_t)cap;
        s_mesh[0] = NULL;
        s_nmesh = i + 1;
    }
    s_mesh[i] = m;
    return i;
}

void rdr_mesh_free(RdrBuf h)
{
    Mesh *m = h < s_nmesh ? s_mesh[h] : NULL;
    if (!m)
        return;
    mesh_drop(m);
    free(m->data);
    free(m);
    s_mesh[h] = NULL;
}

/* ---- targets ------------------------------------------------------------------------------- */
static Target *s_cur;                                   /* drawn to now */
static int s_in_pass;
static VkCommandBuffer s_rec;                           /* what is drawn in the pass is recorded here */
static int s_late;                                      /* the pass is opened when it ends (s_tiled) */
static int s_reads_self;                                /* the pass has drawn with its target's own copy */
static VkRenderPassBeginInfo s_begin;                   /* how it is opened then */
static VkClearValue s_begin_clear[2];
static int s_begin_flags;                               /* GFX_CLEAR_* */

/* What the command buffer has bound; zeroed when it holds nothing we can count on. */
static struct {
    VkPipeline pipe;
    VkDescriptorSet uset, tset, bset;
    uint32_t uoff, boff;
    const RdrUniforms *u;                               /* the block at uset, uoff */
    int bones;                                          /* s_bones is what bset, boff hold */
    const Target *target;                               /* the viewport and the scissor are for it */
    int scissor[4];                                     /* real pixels; w 0: none set */
    int blend_set, stencil_set;
    float blend[4];
    uint32_t stencil[3];                                /* reference, comparison mask, write mask */
} s_bound;
static float s_bones[RDR_MAX_BONES][16];

static VkImageAspectFlags depth_aspects(void)
{
    return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
}

static void target_drop(Target *t)
{
    if (t->fb)
        junk((Junk){ .kind = JUNK_FRAMEBUFFER, .h.fb = t->fb });
    if (t->fb_resolve)
        junk((Junk){ .kind = JUNK_FRAMEBUFFER, .h.fb = t->fb_resolve });
    if (t->color_view)
        junk((Junk){ .kind = JUNK_VIEW, .h.view = t->color_view });
    if (t->depth_view)
        junk((Junk){ .kind = JUNK_VIEW, .h.view = t->depth_view });
    if (t->color)
        junk((Junk){ .kind = JUNK_IMAGE, .h.image = t->color, .mem = t->color_mem });
    if (t->depth)
        junk((Junk){ .kind = JUNK_IMAGE, .h.image = t->depth, .mem = t->depth_mem });
    t->fb = t->fb_resolve = VK_NULL_HANDLE;
    t->color_view = t->depth_view = VK_NULL_HANDLE;
    t->color = t->depth = VK_NULL_HANDLE;
    if (tex_get(t->tex))
        tex_drop(tex_get(t->tex));
}

/* The real size of a target of the game's own: the screen's scale, unless it is fixed. 0 while the
   screen has no size yet. */
static int target_pixels(Target *t, int *w, int *h)
{
    const Target *screen = s_target[0];
    int most = (int)s_props.limits.maxImageDimension2D;
    if (!t->fixed && !screen->pw)
        return 0;
    if (t->whole) {
        t->w = screen->w;
        t->h = screen->h;
        *w = screen->pw;
        *h = screen->ph;
        return 1;
    }
    *w = (int)t->w;
    *h = (int)t->h;
    if (!t->fixed) {
        *w = (int)ceilf(t->w * (float)screen->pw / screen->w - 0.01f);
        *h = (int)ceilf(t->h * (float)screen->ph / screen->h - 0.01f);
    }
    *w = *w < 1 ? 1 : *w > most ? most : *w;
    *h = *h < 1 ? 1 : *h > most ? most : *h;
    return 1;
}

/* The pass a target is drawn in, clearing first what clear says. */
static VkRenderPass pass_of(const Target *t, int clear)
{
    return s_pass[t->samples == VK_SAMPLE_COUNT_1_BIT][t->zbuf][clear];
}

/* The passes on this target are opened when they end. */
static int is_late(const Target *t)
{
    return s_tiled && t->samples != VK_SAMPLE_COUNT_1_BIT;
}

/* Makes the images at pw x ph, nothing in them. */
static int target_make(Target *t, int pw, int ph)
{
    Tex *x = tex_get(t->tex);
    VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
    VkImageView views[3];
    VkCommandBuffer c;
    int late;
    target_drop(t);
    t->pw = x->w = pw;
    t->ph = x->h = ph;
    t->samples = t->fixed ? VK_SAMPLE_COUNT_1_BIT : s_samples;
    late = is_late(t);
    x->levels = 1;
    if (!image_new(pw, ph, 1, COLOR_FORMAT, t->samples,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (late ? 0 : VK_IMAGE_USAGE_TRANSFER_SRC_BIT),
                   VK_IMAGE_ASPECT_COLOR_BIT, &t->color, &t->color_mem, &t->color_view) ||
        (t->zbuf && !image_new(pw, ph, 1, s_depth_format, t->samples, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                               depth_aspects(), &t->depth, &t->depth_mem, &t->depth_view)) ||
        !image_new(pw, ph, 1, COLOR_FORMAT, VK_SAMPLE_COUNT_1_BIT,
                   VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                       (late ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : VK_IMAGE_USAGE_TRANSFER_DST_BIT),
                   VK_IMAGE_ASPECT_COLOR_BIT, &x->image, &x->mem, &x->view))
        return 0;
    views[0] = t->color_view;
    views[1] = t->depth_view;
    fi.renderPass = pass_of(t, 0);
    fi.attachmentCount = t->zbuf ? 2 : 1;
    fi.pAttachments = views;
    fi.width = (uint32_t)pw;
    fi.height = (uint32_t)ph;
    fi.layers = 1;
    if (!VK_OK(vkCreateFramebuffer(s_dev, &fi, NULL, &t->fb))) {
        t->fb = VK_NULL_HANDLE;
        return 0;
    }
    if (late) {
        views[fi.attachmentCount++] = x->view;
        fi.renderPass = s_rpass[t->zbuf][0][0];
        if (!VK_OK(vkCreateFramebuffer(s_dev, &fi, NULL, &t->fb_resolve))) {
            t->fb_resolve = VK_NULL_HANDLE;
            return 0;
        }
    }
    c = up_begin();
    barrier(c, t->color, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
    if (t->zbuf)
        barrier(c, t->depth, depth_aspects(), 1, VK_IMAGE_LAYOUT_UNDEFINED,
                VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0,
                VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    barrier(c, x->image, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
    t->fresh = 1;
    t->dirty = 1;
    return 1;
}

static VkRenderPass pass_new(VkSampleCountFlagBits samples, int zbuf, int clear, int leaves)
{
    VkAttachmentDescription at[3] = { 0 };
    VkAttachmentReference color = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkAttachmentReference depth = { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    VkAttachmentReference copy = { zbuf ? 2 : 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription sub = { 0 };
    VkSubpassDependency dep[2] = { 0 };
    VkRenderPassCreateInfo ri = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
    VkRenderPass pass;
    at[0].format = COLOR_FORMAT;
    at[0].samples = at[1].samples = samples;
    at[0].loadOp = clear & GFX_CLEAR_COLOR ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    at[0].storeOp = at[1].storeOp = at[1].stencilStoreOp =
        leaves == RESOLVE_ONLY ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
    at[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    at[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    at[0].initialLayout = at[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    at[1].format = s_depth_format;
    at[1].loadOp = clear & GFX_CLEAR_DEPTH ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    at[1].stencilLoadOp = clear & GFX_CLEAR_STENCIL ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    at[1].initialLayout = at[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &color;
    sub.pDepthStencilAttachment = zbuf ? &depth : NULL;
    /* a pass goes on where the one before it on the same images stopped */
    dep[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    dep[0].srcStageMask = dep[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                                                VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                                                VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    dep[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dep[0].dstAccessMask = dep[0].srcAccessMask | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
                           VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    ri.attachmentCount = zbuf ? 2 : 1;
    ri.pAttachments = at;
    ri.subpassCount = 1;
    ri.pSubpasses = &sub;
    ri.dependencyCount = 1;
    ri.pDependencies = dep;
    if (s_tiled) {                                      /* the same in all of them: they share their pipelines */
        dep[0].srcStageMask |= VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        dep[1].dstSubpass = VK_SUBPASS_EXTERNAL;
        dep[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dep[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dep[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        dep[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT;
        ri.dependencyCount = 2;
    }
    if (leaves != KEEP) {
        VkAttachmentDescription *a = &at[ri.attachmentCount++];
        a->format = COLOR_FORMAT;
        a->samples = VK_SAMPLE_COUNT_1_BIT;
        a->loadOp = a->stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a->storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        a->stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a->initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        a->finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        sub.pResolveAttachments = &copy;
    }
    return VK_OK(vkCreateRenderPass(s_dev, &ri, NULL, &pass)) ? pass : VK_NULL_HANDLE;
}

/* The command buffer for the draws of a pass that is opened later. */
static VkCommandBuffer part_begin(VkRenderPass pass)
{
    VkCommandBufferInheritanceInfo in = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO };
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    Frame *f = s_fr;
    if (f->partused == f->npart) {
        VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
        VkCommandBuffer c;
        ai.commandPool = f->pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
        ai.commandBufferCount = 1;
        if (!VK_OK(vkAllocateCommandBuffers(s_dev, &ai, &c)))
            return VK_NULL_HANDLE;
        f->part = grow(f->part, f->npart, &f->cappart, sizeof *f->part);
        f->part[f->npart++] = c;
    }
    in.renderPass = pass;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
    bi.pInheritanceInfo = &in;
    return VK_OK(vkBeginCommandBuffer(f->part[f->partused], &bi)) ? f->part[f->partused++] : VK_NULL_HANDLE;
}

/* Ends the pass on s_cur. leaves counts for a late one only. */
static void pass_close(int leaves)
{
    Target *t = s_cur;
    if (!s_in_pass)
        return;
    s_in_pass = 0;
    if (!s_late) {
        vkCmdEndRenderPass(s_fr->cmd);
        return;
    }
    if (leaves == KEEP && t != s_target[0] && !s_reads_self)
        leaves = RESOLVE;                               /* it is drawn to be looked at: that costs little now */
    if (leaves != KEEP) {
        s_begin.renderPass = s_rpass[t->zbuf][s_begin_flags][leaves == RESOLVE_ONLY];
        s_begin.framebuffer = t->fb_resolve;
        t->dirty = 0;
    }
    VK_OK(vkEndCommandBuffer(s_rec));
    vkCmdBeginRenderPass(s_fr->cmd, &s_begin, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS);
    vkCmdExecuteCommands(s_fr->cmd, 1, &s_rec);
    vkCmdEndRenderPass(s_fr->cmd);
    s_late = 0;
    s_rec = s_fr->cmd;
    memset(&s_bound, 0, sizeof s_bound);
}

static void pass_end(void)
{
    pass_close(KEEP);
}

/* Opens a pass on the current target, with the clears asked for since the last one. */
static int pass_begin(void)
{
    VkRenderPassBeginInfo rb = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
    VkClearValue cv[2] = { 0 };
    VkCommandBuffer part = VK_NULL_HANDLE;
    Target *t = s_cur;
    if (s_in_pass)
        return 1;
    if (!s_recording || !t || !t->fb)
        return 0;
    if (t->clear & GFX_CLEAR_COLOR)
        memcpy(cv[0].color.float32, t->clear_rgb, sizeof t->clear_rgb);
    cv[0].color.float32[3] = 1.0f;
    if (t->clear & GFX_CLEAR_DEPTH)
        cv[1].depthStencil.depth = t->clear_depth;
    if (t->clear & GFX_CLEAR_STENCIL)
        cv[1].depthStencil.stencil = (uint32_t)t->clear_stencil;
    if (t->fresh)                                       /* it starts black, far and stencil 0 */
        t->clear = GFX_CLEAR_COLOR | (t->zbuf ? GFX_CLEAR_DEPTH | GFX_CLEAR_STENCIL : 0);
    rb.renderPass = pass_of(t, t->clear);
    rb.framebuffer = t->fb;
    rb.renderArea.extent = (VkExtent2D){ (uint32_t)t->pw, (uint32_t)t->ph };
    rb.clearValueCount = t->zbuf ? 2 : 1;
    rb.pClearValues = cv;
    s_late = is_late(t);
    s_reads_self = 0;
    if (s_late) {
        if (!(part = part_begin(rb.renderPass)))
            return s_late = 0;
        memcpy(s_begin_clear, cv, sizeof cv);
        s_begin = rb;
        s_begin.pClearValues = s_begin_clear;
        s_begin_flags = t->clear;
        memset(&s_bound, 0, sizeof s_bound);
    } else {
        vkCmdBeginRenderPass(s_fr->cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
    }
    s_rec = s_late ? part : s_fr->cmd;
    t->clear = 0;
    t->fresh = 0;
    t->dirty = 1;
    s_in_pass = 1;
    return 1;
}

/* The same for a target whose passes are late. last: only the copy is wanted from now on. */
static void target_resolve(Target *t, int last)
{
    Target *cur = s_cur;
    if (s_in_pass && (cur != t || s_reads_self))
        pass_end();
    if (!t->dirty)
        return;
    s_cur = t;
    if (pass_begin())                                   /* the one that is open, or an empty one */
        pass_close(last ? RESOLVE_ONLY : RESOLVE);
    s_cur = cur;
}

/* Brings the copy that shaders read up to what has been drawn. */
static void target_sync(Target *t)
{
    VkCommandBuffer c = s_fr->cmd;
    Tex *x = tex_get(t->tex);
    if (!s_recording || !t->dirty || !t->fb)
        return;
    if (is_late(t)) {
        target_resolve(t, 0);
        return;
    }
    pass_end();
    if (t->clear || t->fresh) {
        Target *cur = s_cur;
        s_cur = t;
        pass_begin();
        pass_end();
        s_cur = cur;
    }
    barrier(c, t->color, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    barrier(c, x->image, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    if (t->samples != VK_SAMPLE_COUNT_1_BIT) {
        VkImageResolve r = { 0 };
        r.srcSubresource = r.dstSubresource = (VkImageSubresourceLayers){ VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        r.extent = (VkExtent3D){ (uint32_t)t->pw, (uint32_t)t->ph, 1 };
        vkCmdResolveImage(c, t->color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, x->image,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    } else {
        VkImageCopy r = { 0 };
        r.srcSubresource = r.dstSubresource = (VkImageSubresourceLayers){ VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        r.extent = (VkExtent3D){ (uint32_t)t->pw, (uint32_t)t->ph, 1 };
        vkCmdCopyImage(c, t->color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, x->image,
                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    }
    barrier(c, t->color, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
    barrier(c, x->image, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
    t->dirty = 0;
}

void rdr_set_target(RdrTarget h)
{
    Target *t = h < s_ntarget ? s_target[h] : NULL;
    if (!s_recording || !t || t == s_cur)
        return;
    pass_end();
    s_cur = t;
}

RdrTarget rdr_target_new(int w, int h, int fixed, int depth)
{
    Target *t;
    Tex *x;
    uint32_t i;
    int pw, ph;
    if (!s_started || w < 0 || h < 0 || (fixed && (!w || !h)))
        return 0;
    t = zalloc(sizeof *t);
    x = zalloc(sizeof *x);
    t->w = (float)w;
    t->h = (float)h;
    t->fixed = fixed != 0;
    t->whole = !w || !h;
    t->zbuf = depth != 0;
    x->target = t;
    x->mem.block = -1;
    t->tex = tex_slot(x);
    for (i = 0; i < s_ntarget && s_target[i]; i++)
        ;
    if (i == s_ntarget) {
        int cap = (int)s_captarget;
        s_target = grow(s_target, (int)s_ntarget, &cap, sizeof *s_target);
        s_captarget = (uint32_t)cap;
        s_ntarget++;
    }
    s_target[i] = t;
    /* the screen gets its size when a frame begins, and so do the others before the first */
    if (i && usable() && target_pixels(t, &pw, &ph) && !target_make(t, pw, ph) && !s_lost) {
        rdr_target_free(i);
        return 0;
    }
    return i;
}

void rdr_target_free(RdrTarget h)
{
    Target *t = h && h < s_ntarget ? s_target[h] : NULL;
    if (!t)
        return;
    if (s_cur == t) {
        pass_end();
        s_cur = s_target[0];
    }
    target_drop(t);
    tex_release(t->tex);
    free(t);
    s_target[h] = NULL;
    memset(&s_bound, 0, sizeof s_bound);
}

RdrTex rdr_target_tex(RdrTarget h)
{
    Target *t = h < s_ntarget ? s_target[h] : NULL;
    if (!t)
        return 0;
    if (usable())
        target_sync(t);
    return t->tex;
}

/* A rectangle of the current target's game pixels in real ones, cut to the target: the edges are
   rounded, so that neighbours meet. The target may be a fraction of a game pixel wider than a whole
   number can say, so a right or bottom edge within its last game pixel is the target's own edge.
   0 when nothing is left. */
static int rect_pixels(const Target *t, const int r[4], int out[4])
{
    float sx = (float)t->pw / t->w, sy = (float)t->ph / t->h;
    int x0, y0, x1, y1;
    if (!r) {
        x0 = y0 = 0;
        x1 = t->pw;
        y1 = t->ph;
    } else {
        x0 = (int)lroundf((float)r[0] * sx);
        y0 = (int)lroundf((float)r[1] * sy);
        x1 = (float)(r[0] + r[2]) > t->w - 1.0f ? t->pw : (int)lroundf((float)(r[0] + r[2]) * sx);
        y1 = (float)(r[1] + r[3]) > t->h - 1.0f ? t->ph : (int)lroundf((float)(r[1] + r[3]) * sy);
    }
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > t->pw ? t->pw : x1;
    y1 = y1 > t->ph ? t->ph : y1;
    out[0] = x0;
    out[1] = y0;
    out[2] = x1 - x0;
    out[3] = y1 - y0;
    return x1 > x0 && y1 > y0;
}

void rdr_clear(int flags, const float rgb[3], int stencil, float depth, const int scissor[4])
{
    Target *t = s_cur;
    int r[4], n = 0;
    flags &= GFX_CLEAR_COLOR | (t && t->zbuf ? GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH : 0);
    if (!s_recording || s_lost || !t || !t->fb || !flags || !rect_pixels(t, scissor, r))
        return;
    if (!s_in_pass && r[2] == t->pw && r[3] == t->ph) { /* all of it: the next pass starts with it */
        if (flags & GFX_CLEAR_COLOR)
            memcpy(t->clear_rgb, rgb, sizeof t->clear_rgb);
        if (flags & GFX_CLEAR_DEPTH)
            t->clear_depth = depth;
        if (flags & GFX_CLEAR_STENCIL)
            t->clear_stencil = stencil & 255;
        t->clear |= flags;
        t->dirty = 1;
        return;
    }
    if (pass_begin()) {
        VkClearAttachment ca[2] = { 0 };
        VkClearRect cr = { 0 };
        if (flags & GFX_CLEAR_COLOR) {
            ca[n].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            memcpy(ca[n].clearValue.color.float32, rgb, 3 * sizeof *rgb);
            ca[n++].clearValue.color.float32[3] = 1.0f;
        }
        if (flags & (GFX_CLEAR_DEPTH | GFX_CLEAR_STENCIL)) {
            ca[n].aspectMask = (flags & GFX_CLEAR_DEPTH ? VK_IMAGE_ASPECT_DEPTH_BIT : 0u) |
                               (flags & GFX_CLEAR_STENCIL ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u);
            ca[n].clearValue.depthStencil.depth = depth;
            ca[n++].clearValue.depthStencil.stencil = (uint32_t)stencil & 255;
        }
        cr.rect.offset = (VkOffset2D){ r[0], r[1] };
        cr.rect.extent = (VkExtent2D){ (uint32_t)r[2], (uint32_t)r[3] };
        cr.layerCount = 1;
        vkCmdClearAttachments(s_rec, (uint32_t)n, ca, 1, &cr);
    }
}

/* ---- pipelines ----------------------------------------------------------------------------- */
typedef struct PipeKey {
    RdrKey k;                           /* without what is dynamic state here */
    uint8_t single;                     /* one sample a pixel */
    uint8_t zbuf;                       /* the target has a depth buffer */
} PipeKey;
enum { PIPE_NONE, PIPE_WANTED, PIPE_BUILT };            /* wanted: known, but not made yet */
typedef struct Pipe { PipeKey key; VkPipeline pipe; int state; } Pipe;

enum { SPEC_COUNT = 21 };               /* the constants of shaders/state.glsl, in order */

static Pipe *s_pipe;                    /* a hash table with open addressing */
static uint32_t s_npipe, s_cappipe;     /* the capacity is a power of two */
static uint32_t s_warm;                 /* the slots before this one have no pipeline wanted */
static uint32_t s_unsaved, s_met;       /* news for the files on disk; the frame of the latest */
static int s_cold;                      /* the driver's cache started empty */
static VkPipelineCache s_cache;
static VkShaderModule s_vs[2], s_fs, s_quad_vs, s_quad_fs;  /* s_vs: plain, skinned */
static VkPipeline s_probe[2];           /* visibility tests: [one sample] */
static VkPipeline s_stretch[2];         /* a target's picture into its new size: [depth buffer] */

static const VkCompareOp k_compare[8] = {
    VK_COMPARE_OP_NEVER, VK_COMPARE_OP_ALWAYS, VK_COMPARE_OP_EQUAL, VK_COMPARE_OP_NOT_EQUAL,
    VK_COMPARE_OP_LESS, VK_COMPARE_OP_LESS_OR_EQUAL, VK_COMPARE_OP_GREATER, VK_COMPARE_OP_GREATER_OR_EQUAL
};
static const VkStencilOp k_stencil_op[8] = {
    VK_STENCIL_OP_KEEP, VK_STENCIL_OP_ZERO, VK_STENCIL_OP_REPLACE, VK_STENCIL_OP_INVERT,
    VK_STENCIL_OP_INCREMENT_AND_CLAMP, VK_STENCIL_OP_DECREMENT_AND_CLAMP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP
};
static const VkBlendOp k_blend_op[] = {
    VK_BLEND_OP_ADD, VK_BLEND_OP_SUBTRACT, VK_BLEND_OP_REVERSE_SUBTRACT, VK_BLEND_OP_MIN, VK_BLEND_OP_MAX
};
static const VkBlendFactor k_factor[] = {
    VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_SRC_COLOR, VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
    VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR, VK_BLEND_FACTOR_SRC_ALPHA,
    VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_DST_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA,
    VK_BLEND_FACTOR_CONSTANT_COLOR, VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR, VK_BLEND_FACTOR_SRC1_ALPHA,
    VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA
};

/* A device without dual source blending. The colour buffer's alpha is never written, so the
   shader's alpha is free to be the factor of one side; when the destination needs it, the shader
   multiplies the source by its own factor. The sums are the same. */
static void blend_single_source(int *src, int *dst, int32_t *src_factor, int32_t *doubled)
{
    int s1 = *src == RDR_BF_SRC1_ALPHA || *src == RDR_BF_INV_SRC1_ALPHA;
    int sa = *src == RDR_BF_SRC_ALPHA || *src == RDR_BF_INV_SRC_ALPHA;
    int d1 = *dst == RDR_BF_SRC1_ALPHA || *dst == RDR_BF_INV_SRC1_ALPHA;
    int da = *dst == RDR_BF_SRC_ALPHA || *dst == RDR_BF_INV_SRC_ALPHA;
    if (!s1 && !d1)
        return;
    if (d1 || da) {
        if (s1 || sa) {
            *src_factor = *src == RDR_BF_SRC_ALPHA ? 1 : *src == RDR_BF_INV_SRC_ALPHA ? 2 :
                          *src == RDR_BF_SRC1_ALPHA ? 3 : 4;
            *src = RDR_BF_ONE;
        }
        *doubled = d1;
        if (d1)
            *dst = *dst == RDR_BF_SRC1_ALPHA ? RDR_BF_SRC_ALPHA : RDR_BF_INV_SRC_ALPHA;
    } else {
        *doubled = 1;
        *src = *src == RDR_BF_SRC1_ALPHA ? RDR_BF_SRC_ALPHA : RDR_BF_INV_SRC_ALPHA;
    }
}

static VkPipeline pipe_make(const PipeKey *pk)
{
    const RdrKey *k = &pk->k;
    int src = k->blend_src, dst = k->blend_dst;
    int32_t src_factor = 0, doubled = 0;
    VkSpecializationMapEntry map[SPEC_COUNT];
    VkSpecializationInfo si = { SPEC_COUNT, map, SPEC_COUNT * sizeof(int32_t), NULL };
    VkPipelineShaderStageCreateInfo st[2] = { 0 };
    VkVertexInputBindingDescription vb[2] = {
        { 0, sizeof(GfxVtx), VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(GfxSkin), VK_VERTEX_INPUT_RATE_VERTEX }
    };
    VkVertexInputAttributeDescription va[6] = {
        { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(GfxVtx, x) },
        { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(GfxVtx, nx) },
        { 2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(GfxVtx, u) },
        { 3, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(GfxVtx, color) },
        { 4, 1, VK_FORMAT_R8G8B8A8_UINT, offsetof(GfxSkin, bone) },
        { 5, 1, VK_FORMAT_R8G8B8A8_UNORM, offsetof(GfxSkin, weight) }
    };
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    VkPipelineColorBlendAttachmentState ba = { 0 };
    VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    VkPipelineDynamicStateCreateInfo dy = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    VkGraphicsPipelineCreateInfo pi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    static const VkDynamicState dyn[] = {
        VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS,
        VK_DYNAMIC_STATE_STENCIL_REFERENCE, VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
        VK_DYNAMIC_STATE_STENCIL_WRITE_MASK
    };
    VkPipeline p;

    if (src >= RR_COUNT(k_factor) || dst >= RR_COUNT(k_factor) || k->blend_op >= RR_COUNT(k_blend_op))
        return VK_NULL_HANDLE;
    if (k->blend && k->blend_op < GFX_OP_MIN && !s_feat.dualSrcBlend)
        blend_single_source(&src, &dst, &src_factor, &doubled);
    if (k->blend && k->blend_op >= GFX_OP_MIN)          /* the factors are ignored */
        src = dst = RDR_BF_ONE;

    const int32_t spec[SPEC_COUNT] = {
        k->is2d, k->vflags, k->lighting, k->separate_specular, k->color_material, k->smooth, k->fog, k->textured,
        k->tex_func, k->tex_alpha, k->tex_double, k->tex_gen, k->tex_source, k->env_u & 3, k->env_v & 3,
        k->alpha_test, k->alpha_func, k->color_test, k->color_func, src_factor, doubled
    };
    for (uint32_t i = 0; i < SPEC_COUNT; i++)
        map[i] = (VkSpecializationMapEntry){ i, i * (uint32_t)sizeof(int32_t), sizeof(int32_t) };
    si.pData = spec;
    for (int i = 0; i < 2; i++) {
        st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
        st[i].module = i ? s_fs : s_vs[k->skinned != 0];
        st[i].pName = "main";
        st[i].pSpecializationInfo = &si;
    }
    vi.vertexBindingDescriptionCount = k->skinned ? 2 : 1;
    vi.pVertexBindingDescriptions = vb;
    vi.vertexAttributeDescriptionCount = k->skinned ? 6 : 4;
    vi.pVertexAttributeDescriptions = va;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    vp.viewportCount = vp.scissorCount = 1;
    rs.depthClampEnable = s_feat.depthClamp;            /* past the far plane is drawn, at depth 0 */
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    /* the viewport is upside down (y up in clip space): the winding is judged after it, in the
       finished picture */
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.cullMode = k->cull == 1 ? VK_CULL_MODE_BACK_BIT : k->cull == 2 ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    ms.rasterizationSamples = pk->single ? VK_SAMPLE_COUNT_1_BIT : s_samples;
    ds.depthTestEnable = k->depth_test || k->depth_write;
    ds.depthWriteEnable = k->depth_write != 0;
    ds.depthCompareOp = k->depth_test ? k_compare[k->depth_func & 7] : VK_COMPARE_OP_ALWAYS;
    ds.stencilTestEnable = k->stencil_test != 0;
    ds.front.failOp = k_stencil_op[k->sfail & 7];
    ds.front.depthFailOp = k_stencil_op[k->zfail & 7];
    ds.front.passOp = k_stencil_op[k->zpass & 7];
    ds.front.compareOp = k->stencil_test ? k_compare[k->stencil_func & 7] : VK_COMPARE_OP_ALWAYS;
    ds.back = ds.front;
    ba.blendEnable = k->blend != 0;
    ba.srcColorBlendFactor = k_factor[src];
    ba.dstColorBlendFactor = k_factor[dst];
    ba.colorBlendOp = k_blend_op[k->blend_op];
    ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    ba.alphaBlendOp = VK_BLEND_OP_ADD;
    ba.colorWriteMask = (k->write_rgb & 1 ? VK_COLOR_COMPONENT_R_BIT : 0u) |
                        (k->write_rgb & 2 ? VK_COLOR_COMPONENT_G_BIT : 0u) |
                        (k->write_rgb & 4 ? VK_COLOR_COMPONENT_B_BIT : 0u);
    cb.attachmentCount = 1;
    cb.pAttachments = &ba;
    dy.dynamicStateCount = RR_COUNT(dyn);
    dy.pDynamicStates = dyn;
    pi.stageCount = 2;
    pi.pStages = st;
    pi.pVertexInputState = &vi;
    pi.pInputAssemblyState = &ia;
    pi.pViewportState = &vp;
    pi.pRasterizationState = &rs;
    pi.pMultisampleState = &ms;
    pi.pDepthStencilState = &ds;
    pi.pColorBlendState = &cb;
    pi.pDynamicState = &dy;
    pi.layout = s_draw_layout;
    pi.renderPass = s_pass[pk->single != 0][pk->zbuf != 0][0];
    return VK_OK(vkCreateGraphicsPipelines(s_dev, s_cache, 1, &pi, NULL, &p)) ? p : VK_NULL_HANDLE;
}

/* The slot of a key in the table: its own, or the empty one it would go into. */
static Pipe *pipe_find(const PipeKey *key)
{
    const uint8_t *b = (const uint8_t *)key;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < sizeof *key; i++)
        h = (h ^ b[i]) * 16777619u;
    for (h ^= h >> 15;; h++) {
        Pipe *p = &s_pipe[h & (s_cappipe - 1)];
        if (p->state == PIPE_NONE || !memcmp(&p->key, key, sizeof *key))
            return p;
    }
}

/* The slot of a key, which is put in the table when it is new. */
static Pipe *pipe_slot(const PipeKey *key)
{
    Pipe *p;
    if (s_npipe * 2 >= s_cappipe) {
        Pipe *old = s_pipe;
        uint32_t n = s_cappipe;
        s_cappipe = n ? n * 2 : 256;
        s_pipe = zalloc(s_cappipe * sizeof *s_pipe);
        for (uint32_t i = 0; i < n; i++)
            if (old[i].state != PIPE_NONE)
                *pipe_find(&old[i].key) = old[i];
        free(old);
        s_warm = 0;
    }
    p = pipe_find(key);
    if (p->state == PIPE_NONE) {
        p->key = *key;
        p->state = PIPE_WANTED;
        s_npipe++;
    }
    return p;
}

static void pipe_build(Pipe *p)
{
    p->pipe = pipe_make(&p->key);
    if (!s_lost)
        p->state = PIPE_BUILT;
    if (s_cold) {
        s_unsaved = s_unsaved ? s_unsaved : 1;
        s_met = s_frame_no;
    }
}

static VkPipeline pipe_for(const RdrKey *k, const Target *t)
{
    PipeKey key;
    Pipe *p;
    uint32_t n = s_npipe;
    memset(&key, 0, sizeof key);
    key.k = *k;
    key.k.stencil_mask = key.k.write_stencil = 0;       /* dynamic state */
    key.k.dither = key.k.target_fixed = 0;
    key.k.prim = 2;
    if (!t->zbuf) {                                     /* no depth or stencil tests, and no writes */
        key.k.depth_test = key.k.depth_func = key.k.depth_write = 0;
        key.k.stencil_test = key.k.stencil_func = key.k.sfail = key.k.zfail = key.k.zpass = 0;
    }
    key.single = t->samples == VK_SAMPLE_COUNT_1_BIT;
    key.zbuf = (uint8_t)t->zbuf;
    p = pipe_slot(&key);
    if (s_npipe != n) {
        s_unsaved++;
        s_met = s_frame_no;
    }
    if (p->state == PIPE_WANTED)
        pipe_build(p);
    return p->pipe;
}

/* Builds pipelines that are known but not made, for about ns nanoseconds. */
static void pipes_warm(uint64_t ns)
{
    uint64_t start = host_ticks_ns();
    for (; s_warm < s_cappipe && !s_lost; s_warm++)
        if (s_pipe[s_warm].state == PIPE_WANTED) {
            if (host_ticks_ns() - start > ns)
                return;
            pipe_build(&s_pipe[s_warm]);
        }
}

/* ---- the pipelines on disk ----------------------------------------------------------------- */
/* Both files start with this; what follows is used only if all of it is right. */
typedef struct FileHead {
    uint32_t magic, version;
    uint64_t size, sum;                                 /* of what follows */
} FileHead;
#define CACHE_FILE      "vulkan_cache.bin"              /* the driver's cache */
#define CACHE_MAGIC     0x43565252u                     /* "RRVC" */
#define CACHE_VERSION   1u
#define KEYS_FILE       "vulkan_keys.bin"               /* PipeKeys */
#define KEYS_MAGIC      0x4b565252u                     /* "RRVK" */
#define KEYS_VERSION    (1u << 16 | (uint32_t)sizeof(PipeKey))  /* count up when a field of RdrKey moves */
#define MAX_KEYS        8192

/* What is being written, by a thread of its own: waiting for the disk would show. */
typedef struct Saving {
    VkDevice dev;
    VkPipelineCache cache;
    PipeKey *key;
    size_t nkey;
} Saving;
static Saving s_saving;
static host_thread *s_saver;

static uint64_t sum_of(const void *data, size_t n)
{
    const uint8_t *b = data;
    uint64_t h = 14695981039346656037u;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 1099511628211u;
    return h;
}

static int file_path(char *out, size_t n, const char *name)
{
    const char *dir = host_save_dir();
    int len = dir && *dir ? snprintf(out, n, "%s/%s", dir, name) : 0;
    return len > 0 && (size_t)len < n;
}

/* What follows the head of a file, malloc'd; NULL when there is no such file or it is not whole. */
static void *file_load(const char *name, uint32_t magic, uint32_t version, size_t most, size_t *size)
{
    char path[1024];
    FileHead h;
    FILE *f;
    void *data = NULL;
    if (!file_path(path, sizeof path, name) || !(f = host_fopen(path, "rb")))
        return NULL;
    if (fread(&h, sizeof h, 1, f) == 1 && h.magic == magic && h.version == version && h.size && h.size <= most &&
        (data = malloc((size_t)h.size)) != NULL &&
        (fread(data, 1, (size_t)h.size, f) != h.size || sum_of(data, (size_t)h.size) != h.sum)) {
        free(data);
        data = NULL;
    }
    fclose(f);
    if (data)
        *size = (size_t)h.size;
    return data;
}

/* data has room for the head in front. host_write_file writes beside the file and renames. */
static void file_save(const char *name, uint32_t magic, uint32_t version, uint8_t *data, size_t size)
{
    char path[1024];
    FileHead h = { magic, version, size, sum_of(data + sizeof(FileHead), size) };
    memcpy(data, &h, sizeof h);
    if (file_path(path, sizeof path, name))
        host_write_file(path, data, sizeof h + size);
}

static void *saver_run(void *arg)
{
    Saving *w = arg;
    size_t n = 0;
    uint8_t *b;
    if (vkGetPipelineCacheData(w->dev, w->cache, &n, NULL) == VK_SUCCESS && n &&
        (b = malloc(sizeof(FileHead) + n)) != NULL) {
        if (vkGetPipelineCacheData(w->dev, w->cache, &n, b + sizeof(FileHead)) == VK_SUCCESS && n)
            file_save(CACHE_FILE, CACHE_MAGIC, CACHE_VERSION, b, n);
        free(b);
    }
    n = w->nkey * sizeof *w->key;
    if (n && (b = malloc(sizeof(FileHead) + n)) != NULL) {
        memcpy(b + sizeof(FileHead), w->key, n);
        file_save(KEYS_FILE, KEYS_MAGIC, KEYS_VERSION, b, n);
        free(b);
    }
    free(w->key);
    w->key = NULL;
    return NULL;
}

static void saver_wait(void)
{
    if (s_saver)
        host_thread_join(s_saver);
    s_saver = NULL;
}

static void pipes_save(void)
{
    saver_wait();
    s_unsaved = 0;
    s_saving = (Saving){ s_dev, s_cache, zalloc((s_npipe + 1) * sizeof(PipeKey)), 0 };
    for (uint32_t i = 0; i < s_cappipe && s_saving.nkey < MAX_KEYS; i++)    /* not those that failed */
        if (s_pipe[i].state == PIPE_WANTED || (s_pipe[i].state == PIPE_BUILT && s_pipe[i].pipe))
            s_saving.key[s_saving.nkey++] = s_pipe[i].key;
    s_saver = host_thread_start(saver_run, &s_saving);
    if (!s_saver)
        saver_run(&s_saving);
}

/* The keys of the sessions before this one, into the table. */
static void keys_load(void)
{
    size_t size = 0;
    PipeKey *k = file_load(KEYS_FILE, KEYS_MAGIC, KEYS_VERSION, MAX_KEYS * sizeof *k, &size);
    for (size_t i = 0; k && i < size / sizeof *k; i++)
        pipe_slot(&k[i]);
    free(k);
}

/* The pipeline cache, with what the last session left if this device and this driver wrote it. */
static int cache_make(void)
{
    VkPipelineCacheCreateInfo ci = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
    VkPipelineCacheHeaderVersionOne h;
    size_t size = 0;
    void *data = file_load(CACHE_FILE, CACHE_MAGIC, CACHE_VERSION, 256u << 20, &size);
    s_cold = 1;
    if (data && size >= sizeof h) {
        memcpy(&h, data, sizeof h);
        if (h.headerSize >= sizeof h && h.headerSize <= size &&
            h.headerVersion == VK_PIPELINE_CACHE_HEADER_VERSION_ONE && h.vendorID == s_props.vendorID &&
            h.deviceID == s_props.deviceID && !memcmp(h.pipelineCacheUUID, s_props.pipelineCacheUUID, VK_UUID_SIZE)) {
            ci.initialDataSize = size;
            ci.pInitialData = data;
            s_cold = vkCreatePipelineCache(s_dev, &ci, NULL, &s_cache) != VK_SUCCESS;
        }
    }
    free(data);
    if (!s_cold)
        return 1;
    ci.initialDataSize = 0;
    ci.pInitialData = NULL;
    s_cache = VK_NULL_HANDLE;
    return VK_OK(vkCreatePipelineCache(s_dev, &ci, NULL, &s_cache));
}

/* The pipelines that draw quad.vert: a picture into the window or into a target, or, without
   colour, the square of a visibility test. */
static VkPipeline quad_pipe(VkRenderPass pass, VkSampleCountFlagBits samples, int probe)
{
    VkPipelineShaderStageCreateInfo st[2] = { 0 };
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    VkPipelineColorBlendAttachmentState ba = { 0 };
    VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    VkPipelineDynamicStateCreateInfo dy = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    VkGraphicsPipelineCreateInfo pi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    static const VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipeline p;
    for (int i = 0; i < 2; i++) {
        st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
        st[i].module = i ? s_quad_fs : s_quad_vs;
        st[i].pName = "main";
    }
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    vp.viewportCount = vp.scissorCount = 1;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    ms.rasterizationSamples = samples;
    ds.depthTestEnable = probe != 0;
    ds.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
    ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.colorWriteMask = probe ? 0 : VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    cb.attachmentCount = 1;
    cb.pAttachments = &ba;
    dy.dynamicStateCount = RR_COUNT(dyn);
    dy.pDynamicStates = dyn;
    pi.stageCount = probe ? 1 : 2;
    pi.pStages = st;
    pi.pVertexInputState = &vi;
    pi.pInputAssemblyState = &ia;
    pi.pViewportState = &vp;
    pi.pRasterizationState = &rs;
    pi.pMultisampleState = &ms;
    pi.pDepthStencilState = &ds;
    pi.pColorBlendState = &cb;
    pi.pDynamicState = &dy;
    pi.layout = s_quad_layout;
    pi.renderPass = pass;
    return VK_OK(vkCreateGraphicsPipelines(s_dev, s_cache, 1, &pi, NULL, &p)) ? p : VK_NULL_HANDLE;
}

/* ---- drawing ------------------------------------------------------------------------------- */
typedef struct Push { float depth; int32_t linear, turn; } Push;    /* what quad.vert and quad.frag are told */

static void viewport_set(float x, float y, float w, float h)
{
    VkViewport v = { x, y, w, h, 0.0f, 1.0f };
    vkCmdSetViewport(s_rec, 0, 1, &v);
}

static void scissor_set(const int r[4])
{
    VkRect2D v = { { r[0], r[1] }, { (uint32_t)r[2], (uint32_t)r[3] } };
    vkCmdSetScissor(s_rec, 0, 1, &v);
}

void rdr_draw(const RdrDraw *d)
{
    Target *t = s_cur;
    VkDeviceSize align = s_props.limits.minUniformBufferOffsetAlignment;
    Mesh *m = d->vbuf && d->vbuf < s_nmesh ? s_mesh[d->vbuf] : NULL;
    Tex *x = d->key.textured && tex_get(d->tex) && tex_get(d->tex)->view ? tex_get(d->tex) : s_tex[0];
    uint32_t nv = m ? m->nv : d->nv, nidx = d->idx ? d->nidx : m ? m->nidx : 0;
    int indexed = d->idx || (m && m->nidx), sc[4];
    uint32_t stencil[3] = { d->stencil_ref, d->key.stencil_mask, d->key.write_stencil };
    VkDescriptorSet tset;
    VkCommandBuffer c;
    VkPipeline p;
    VkBuffer vb[2];
    VkDeviceSize vo[2];
    Slice s;

    if (d->u != s_bound.u)                              /* said of the last draw only, drawn or not */
        s_bound.u = NULL;
    if (!s_recording || s_lost || !t || !t->fb || (d->vbuf && (!m || !m->buf)) || (!m && !d->v) || !nv || (indexed && !nidx) ||
        !d->u || !rect_pixels(t, d->scissor, sc))
        return;
    if (d->key.skinned && ((m ? !m->skinned : !d->skin) || !d->bones))
        return;
    p = pipe_for(&d->key, t);
    tset = tex_set(x, &d->samp);
    if (!p || !tset)
        return;

    /* the vertices, before anything is bound: a full stream leaves nothing half done */
    if (m) {
        vb[0] = vb[1] = m->buf;
        vo[0] = 0;
        vo[1] = m->skin_off;
    } else {
        if (!stream((VkDeviceSize)nv * sizeof *d->v, 16, &s))
            return;
        memcpy(s.map, d->v, (size_t)nv * sizeof *d->v);
        vb[0] = vb[1] = s.buf;
        vo[0] = vo[1] = s.off;
        if (d->key.skinned) {
            if (!stream((VkDeviceSize)nv * sizeof *d->skin, 16, &s))
                return;
            memcpy(s.map, d->skin, (size_t)nv * sizeof *d->skin);
            vb[1] = s.buf;
            vo[1] = s.off;
        }
    }
    if (d->idx) {
        if (!stream((VkDeviceSize)nidx * sizeof *d->idx, 16, &s))
            return;
        memcpy(s.map, d->idx, (size_t)nidx * sizeof *d->idx);
    } else if (indexed) {
        s = (Slice){ .buf = m->buf, .off = m->idx_off };
    }
    if (!pass_begin())
        return;
    c = s_rec;
    s_reads_self |= x->target == t;
    if (indexed)
        vkCmdBindIndexBuffer(c, s.buf, s.off, VK_INDEX_TYPE_UINT32);
    vkCmdBindVertexBuffers(c, 0, d->key.skinned ? 2 : 1, vb, vo);

    if (!s_bound.u) {
        if (!stream(sizeof *d->u, align, &s))
            return;
        memcpy(s.map, d->u, sizeof *d->u);
        s_bound.u = d->u;
        s_bound.uset = s.chunk->uset;
        s_bound.uoff = (uint32_t)s.off;
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, s_draw_layout, 0, 1, &s_bound.uset, 1,
                                &s_bound.uoff);
    }
    if (tset != s_bound.tset) {
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, s_draw_layout, 1, 1, &tset, 0, NULL);
        s_bound.tset = tset;
    }
    x->drawn = s_frame_no;
    if (d->key.skinned && (!s_bound.bones || memcmp(s_bones, d->bones, sizeof s_bones))) {
        if (!stream(sizeof s_bones, align, &s))
            return;
        memcpy(s_bones, d->bones, sizeof s_bones);
        memcpy(s.map, s_bones, sizeof s_bones);
        s_bound.bones = 1;
        s_bound.bset = s.chunk->bset;
        s_bound.boff = (uint32_t)s.off;
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, s_draw_layout, 2, 1, &s_bound.bset, 1,
                                &s_bound.boff);
    }
    if (p != s_bound.pipe) {
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        s_bound.pipe = p;
    }
    if (t != s_bound.target) {                          /* y up: a viewport of negative height */
        viewport_set(0, (float)t->ph, (float)t->pw, -(float)t->ph);
        s_bound.target = t;
        s_bound.scissor[2] = 0;
    }
    if (memcmp(sc, s_bound.scissor, sizeof sc)) {
        scissor_set(sc);
        memcpy(s_bound.scissor, sc, sizeof sc);
    }
    if (!s_bound.blend_set || (d->key.blend && memcmp(d->blend_const, s_bound.blend, sizeof s_bound.blend))) {
        vkCmdSetBlendConstants(c, d->blend_const);
        memcpy(s_bound.blend, d->blend_const, sizeof s_bound.blend);
        s_bound.blend_set = 1;
    }
    if (!s_bound.stencil_set || (d->key.stencil_test && memcmp(stencil, s_bound.stencil, sizeof stencil))) {
        vkCmdSetStencilReference(c, VK_STENCIL_FACE_FRONT_AND_BACK, stencil[0]);
        vkCmdSetStencilCompareMask(c, VK_STENCIL_FACE_FRONT_AND_BACK, stencil[1]);
        vkCmdSetStencilWriteMask(c, VK_STENCIL_FACE_FRONT_AND_BACK, stencil[2]);
        memcpy(s_bound.stencil, stencil, sizeof stencil);
        s_bound.stencil_set = 1;
    }
    if (indexed)
        vkCmdDrawIndexed(c, nidx, 1, 0, 0, 0);
    else
        vkCmdDraw(c, nv, 1, 0, 0);
}

void rdr_visibility(float x, float y, float size, float depth, float *result)
{
    Target *t = s_cur;
    int single, x0, y0, x1, y1, all[4], q;
    Push push = { fminf(fmaxf(depth, 0.0f), 1.0f), 0, 0 };
    float sx, sy;
    if (!s_recording || s_lost || !t || !t->fb || !result || s_fr->nquery == MAX_QUERIES)
        return;
    sx = (float)t->pw / t->w;
    sy = (float)t->ph / t->h;
    x0 = (int)lroundf((x - size / 2) * sx);
    y0 = (int)lroundf((y - size / 2) * sy);
    x1 = (int)lroundf((x + size / 2) * sx);
    y1 = (int)lroundf((y + size / 2) * sy);
    x1 = x1 > x0 ? x1 : x0 + 1;
    y1 = y1 > y0 ? y1 : y0 + 1;
    if (x1 <= 0 || y1 <= 0 || x0 >= t->pw || y0 >= t->ph || x1 - x0 > t->pw * 2 || y1 - y0 > t->ph * 2) {
        *result = 0.0f;                                 /* off the screen counts as hidden */
        return;
    }
    if (!t->zbuf) {                                     /* nothing can hide it but the edges */
        const int in_w = (x1 < t->pw ? x1 : t->pw) - (x0 > 0 ? x0 : 0);
        const int in_h = (y1 < t->ph ? y1 : t->ph) - (y0 > 0 ? y0 : 0);
        *result = (float)in_w * (float)in_h / ((float)(x1 - x0) * (float)(y1 - y0));
        return;
    }
    single = t->samples == VK_SAMPLE_COUNT_1_BIT;
    if (!s_probe[single])
        s_probe[single] = quad_pipe(pass_of(t, 0), t->samples, 1);
    if (!s_probe[single] || !pass_begin())
        return;
    q = s_fr->nquery++;
    s_fr->query[q].result = result;
    s_fr->query[q].total = (float)(x1 - x0) * (float)(y1 - y0) * (float)t->samples;
    rect_pixels(t, NULL, all);
    vkCmdBindPipeline(s_rec, VK_PIPELINE_BIND_POINT_GRAPHICS, s_probe[single]);
    vkCmdPushConstants(s_rec, s_quad_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof push, &push);
    viewport_set((float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0));
    scissor_set(all);
    vkCmdBeginQuery(s_rec, s_fr->queries, (uint32_t)q,
                    s_feat.occlusionQueryPrecise ? VK_QUERY_CONTROL_PRECISE_BIT : 0);
    vkCmdDraw(s_rec, 4, 1, 0, 0);
    vkCmdEndQuery(s_rec, s_fr->queries, (uint32_t)q);
    memset(&s_bound, 0, sizeof s_bound);
}

/* ---- the window ---------------------------------------------------------------------------- */
#if defined(__ANDROID__)
static ANativeWindow *s_held;                           /* the window s_surface is on */
#endif

static int surface_make(void)
{
    if (!s_window)
        return 0;
#if defined(__ANDROID__)
    VkAndroidSurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR };
    if (!(si.window = s_held = host_window_take()))
        return 0;                                       /* the app is not to be seen now */
    if (VK_OK(vkCreateAndroidSurfaceKHR(s_inst, &si, NULL, &s_surface)))
        return 1;
    s_surface = VK_NULL_HANDLE;
    s_held = NULL;
    host_window_give();
    return 0;
#elif defined(__APPLE__)
    VkMetalSurfaceCreateInfoEXT si = { VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT };
    si.pLayer = s_window;
    return VK_OK(vkCreateMetalSurfaceEXT(s_inst, &si, NULL, &s_surface));
#elif defined(__linux__)
    if (SDL_Vulkan_CreateSurface((SDL_Window *)s_window, s_inst, NULL, &s_surface))
        return 1;
    fprintf(stderr, "vulkan: surface: %s\n", SDL_GetError());
    s_surface = VK_NULL_HANDLE;
    return 0;
#else
    return 0;
#endif
}

static void swap_images_free(void)
{
    for (uint32_t i = 0; i < s_nswap; i++) {
        if (s_swap_fb[i])
            vkDestroyFramebuffer(s_dev, s_swap_fb[i], NULL);
        if (s_swap_view[i])
            vkDestroyImageView(s_dev, s_swap_view[i], NULL);
        if (s_swap_done[i])
            vkDestroySemaphore(s_dev, s_swap_done[i], NULL);
    }
    free(s_swap_fb);
    free(s_swap_view);
    free(s_swap_done);
    s_swap_fb = NULL;
    s_swap_view = NULL;
    s_swap_done = NULL;
    s_nswap = 0;
}

static void swap_destroy(void)
{
    if (s_dev)
        vkDeviceWaitIdle(s_dev);
    swap_images_free();
    if (s_swap)
        vkDestroySwapchainKHR(s_dev, s_swap, NULL);
    s_swap = VK_NULL_HANDLE;
}

static int format_is_srgb(VkFormat f)
{
    return f == VK_FORMAT_B8G8R8A8_SRGB || f == VK_FORMAT_R8G8B8A8_SRGB || f == VK_FORMAT_A8B8G8R8_SRGB_PACK32;
}

/* The pass and the pipeline that show the picture, for the format the window's images have. */
static int swap_pass_make(VkFormat format)
{
    VkAttachmentDescription at = { 0 };
    VkAttachmentReference color = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription sub = { 0 };
    VkSubpassDependency dep = { 0 };
    VkRenderPassCreateInfo ri = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
    if (s_swap_pipe && format == s_swap_format)
        return 1;
    if (s_swap_pipe)
        vkDestroyPipeline(s_dev, s_swap_pipe, NULL);
    if (s_swap_pass)
        vkDestroyRenderPass(s_dev, s_swap_pass, NULL);
    s_swap_pipe = VK_NULL_HANDLE;
    s_swap_pass = VK_NULL_HANDLE;
    at.format = format;
    at.samples = VK_SAMPLE_COUNT_1_BIT;
    at.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    at.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    at.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    at.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    at.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    at.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &color;
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;               /* the image is ours at the acquire's stage */
    dep.srcStageMask = dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    ri.attachmentCount = 1;
    ri.pAttachments = &at;
    ri.subpassCount = 1;
    ri.pSubpasses = &sub;
    ri.dependencyCount = 1;
    ri.pDependencies = &dep;
    if (!VK_OK(vkCreateRenderPass(s_dev, &ri, NULL, &s_swap_pass)))
        return 0;
    s_swap_format = format;
    s_swap_pipe = quad_pipe(s_swap_pass, VK_SAMPLE_COUNT_1_BIT, 0);
    return s_swap_pipe != VK_NULL_HANDLE;
}

static void surface_drop(void)
{
    swap_destroy();
    if (s_surface)
        vkDestroySurfaceKHR(s_inst, s_surface, NULL);
#if defined(__ANDROID__)
    if (s_surface) {
        s_held = NULL;
        host_window_give();
    }
#endif
    s_surface = VK_NULL_HANDLE;
}

#if defined(__ANDROID__)
/* The window is going; the host asks on the thread that draws. */
static void window_lost(void)
{
    if (s_surface && !s_recording)
        surface_drop();
}
#endif

/* How the display is turned against the way the player holds it, in quarter turns clockwise. The images are made as
   the display wants them and the picture is drawn into them turned, which spares the system a pass over each. */
static int turn_of(const VkSurfaceCapabilitiesKHR *caps)
{
#if defined(__ANDROID__)
    switch (caps->currentTransform) {
    case VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR:    return 1;
    case VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR:   return 2;
    case VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR:   return 3;
    default:                                        return 0;
    }
#else
    (void)caps;
    return 0;
#endif
}

/* The size the window's images have to have; 0 when it is minimised or cannot be asked. */
static int swap_extent(VkSurfaceCapabilitiesKHR *caps, VkExtent2D *e)
{
    VkResult r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(s_phys, s_surface, caps);
    if (r == VK_ERROR_SURFACE_LOST_KHR) {
        surface_drop();
        if (!surface_make())
            return 0;
        r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(s_phys, s_surface, caps);
    }
    if (!VK_OK(r))
        return 0;
    *e = caps->currentExtent;
    if (e->width == UINT32_MAX) {                       /* Wayland: the window is as large as we say */
        uint32_t w = (uint32_t)s_ask_w, h = (uint32_t)s_ask_h;
        const VkExtent2D lo = caps->minImageExtent, hi = caps->maxImageExtent;
        e->width = w < lo.width ? lo.width : w > hi.width ? hi.width : w;
        e->height = h < lo.height ? lo.height : h > hi.height ? hi.height : h;
    }
    return e->width && e->height;
}

static VkPresentModeKHR present_mode(void)
{
    static const VkPresentModeKHR like[] = { VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_MAILBOX_KHR,
                                             VK_PRESENT_MODE_FIFO_RELAXED_KHR };
    VkPresentModeKHR have[16];
    uint32_t n = RR_COUNT(have);
    if (s_vsync || vkGetPhysicalDeviceSurfacePresentModesKHR(s_phys, s_surface, &n, have) < 0)
        return VK_PRESENT_MODE_FIFO_KHR;
    for (int i = 0; i < RR_COUNT(like); i++)
        for (uint32_t j = 0; j < n; j++)
            if (have[j] == like[i])
                return like[i];
    return VK_PRESENT_MODE_FIFO_KHR;
}

static int swap_make(void)
{
    VkSurfaceCapabilitiesKHR caps;
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    VkSurfaceFormatKHR *formats;
    VkExtent2D size;
    VkSwapchainKHR swap;
    VkImage *image;
    uint32_t n = 0;
    int best = -1, ok = 1, turn;

    vkDeviceWaitIdle(s_dev);
    if (!swap_extent(&caps, &size)) {
        swap_destroy();
        return 0;
    }
    vkGetPhysicalDeviceSurfaceFormatsKHR(s_phys, s_surface, &n, NULL);
    if (!n)
        return 0;
    formats = zalloc(n * sizeof *formats);
    vkGetPhysicalDeviceSurfaceFormatsKHR(s_phys, s_surface, &n, formats);
    for (uint32_t i = 0; i < n; i++) {
        VkFormat f = formats[i].format;
        int score = formats[i].colorSpace != VK_COLOR_SPACE_SRGB_NONLINEAR_KHR ? 0 :
                    f == VK_FORMAT_B8G8R8A8_UNORM || f == VK_FORMAT_R8G8B8A8_UNORM ||
                    f == VK_FORMAT_A8B8G8R8_UNORM_PACK32 ? 3 : format_is_srgb(f) ? 2 : 1;
        if (score > best) {
            best = score;
            ci.imageFormat = f;
            ci.imageColorSpace = formats[i].colorSpace;
        }
    }
    free(formats);
    ci.surface = s_surface;
    ci.minImageCount = caps.minImageCount > 3 ? caps.minImageCount : 3; /* one shown, two queued */
    if (caps.maxImageCount && ci.minImageCount > caps.maxImageCount)
        ci.minImageCount = caps.maxImageCount;
    turn = turn_of(&caps);
    ci.imageExtent = turn & 1 ? (VkExtent2D){ size.height, size.width } : size;
    ci.imageArrayLayers = 1;
    ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = !turn && caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
                          ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR : caps.currentTransform;
    ci.compositeAlpha = caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
                            ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
                        : caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
                            ? VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
                        : caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR
                            ? VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR : VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR;
    ci.presentMode = present_mode();
    ci.clipped = VK_TRUE;
    ci.oldSwapchain = s_swap;
    ok = VK_OK(vkCreateSwapchainKHR(s_dev, &ci, NULL, &swap));
    swap_destroy();
    if (!ok)
        return 0;
    s_swap = swap;
    s_present_id = 0;
    s_swap_w = size.width;
    s_swap_h = size.height;
    s_image_w = ci.imageExtent.width;
    s_image_h = ci.imageExtent.height;
    s_swap_turn = turn;
    if (!swap_pass_make(ci.imageFormat)) {
        swap_destroy();
        return 0;
    }
    n = 0;
    vkGetSwapchainImagesKHR(s_dev, s_swap, &n, NULL);
    image = zalloc((n + 1) * sizeof *image);
    vkGetSwapchainImagesKHR(s_dev, s_swap, &n, image);
    s_swap_view = zalloc((n + 1) * sizeof *s_swap_view);
    s_swap_fb = zalloc((n + 1) * sizeof *s_swap_fb);
    s_swap_done = zalloc((n + 1) * sizeof *s_swap_done);
    s_nswap = n;
    for (uint32_t i = 0; i < n && ok; i++) {
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
        VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
        vi.image = image[i];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ci.imageFormat;
        vi.subresourceRange = (VkImageSubresourceRange){ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        ok = VK_OK(vkCreateImageView(s_dev, &vi, NULL, &s_swap_view[i]));
        fi.renderPass = s_swap_pass;
        fi.attachmentCount = 1;
        fi.pAttachments = &s_swap_view[i];
        fi.width = s_image_w;
        fi.height = s_image_h;
        fi.layers = 1;
        ok = ok && VK_OK(vkCreateFramebuffer(s_dev, &fi, NULL, &s_swap_fb[i])) &&
             VK_OK(vkCreateSemaphore(s_dev, &si, NULL, &s_swap_done[i]));
    }
    free(image);
    if (!ok)
        swap_destroy();
    s_swap_stale = 0;
    return ok;
}

/* A swapchain that fits the window, made anew when it has to be. 0 while there is nothing to show
   the picture in. */
static int swap_ready(int win_w, int win_h)
{
    if (win_w != s_ask_w || win_h != s_ask_h) {
        s_ask_w = win_w;
        s_ask_h = win_h;
        s_swap_stale = 2;
    }
#if defined(__ANDROID__)
    if (s_surface && host_window_handle() != (void *)s_held)
        surface_drop();
#endif
    if (!s_surface && !surface_make())
        return 0;
    if (s_swap && s_swap_stale == 1) {
        VkSurfaceCapabilitiesKHR caps;
        VkExtent2D e;
        if (!swap_extent(&caps, &e))
            return 0;                                   /* minimised */
        s_swap_stale = e.width == s_swap_w && e.height == s_swap_h && turn_of(&caps) == s_swap_turn ? 0 : 2;
    }
    return s_swap && !s_swap_stale ? 1 : swap_make();
}

void rdr_set_vsync(int on)
{
    if (!on == !s_vsync)
        return;
    s_vsync = on != 0;
    s_swap_stale = 2;
}

/* ---- a frame ------------------------------------------------------------------------------- */
static int s_shown;                                     /* the screen's copy holds a finished frame */

/* A target's copy, to be drawn as a picture. */
static VkDescriptorSet copy_set(const Target *t)
{
    static const RdrSampler samp = { .clamp_u = 1, .clamp_v = 1, .min_linear = 1, .mag_linear = 1 };
    return tex_set(tex_get(t->tex), &samp);
}

/* Draws it over a rectangle of the open pass. */
static void copy_draw(VkPipeline pipe, VkDescriptorSet set, int x, int y, int w, int h, int linear, int turn)
{
    Push push = { 0, linear, turn };
    const int r[4] = { x, y, w, h };
    if (!pipe || !set)
        return;
    vkCmdBindPipeline(s_rec, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    vkCmdBindDescriptorSets(s_rec, VK_PIPELINE_BIND_POINT_GRAPHICS, s_quad_layout, 0, 1, &set, 0, NULL);
    vkCmdPushConstants(s_rec, s_quad_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof push, &push);
    viewport_set((float)x, (float)y, (float)w, (float)h);
    scissor_set(r);
    vkCmdDraw(s_rec, 4, 1, 0, 0);
    memset(&s_bound, 0, sizeof s_bound);
}

/* Gives a target that scales with the screen its new size. The game may have drawn it once and for
   all: its picture is kept, stretched. The depth and the stencil start again. */
static void target_resize(Target *t, int pw, int ph)
{
    VkDescriptorSet old = VK_NULL_HANDLE;
    Target *cur = s_cur;
    if (t->fb && !t->fresh) {
        target_sync(t);
        old = copy_set(t);                              /* good until the frame has finished */
    }
    if (!target_make(t, pw, ph)) {
        target_drop(t);
        s_target_losses += old != VK_NULL_HANDLE;
        return;
    }
    if (!old)
        return;
    if (!s_stretch[t->zbuf])
        s_stretch[t->zbuf] = quad_pipe(pass_of(t, 0), t->samples, 0);
    s_cur = t;
    if (pass_begin())
        copy_draw(s_stretch[t->zbuf], old, 0, 0, pw, ph, 0, 0);
    pass_end();
    s_cur = cur;
}

static int gpu_revive(void);

/* Waits until no more than one present is still queued, so that with this frame's there are two: a
   longer queue would only add delay. Without the extension the number of images is the limit. */
static void present_wait(void)
{
    VkResult r;
    if (!s_wait_present || !s_swap || s_present_id < 2 || s_starved || s_swap_stale)
        return;
    r = s_wait_present(s_dev, s_swap, s_present_id - 1, 100000000u);
    if (r == VK_TIMEOUT)
        s_starved = 1;                                  /* covered, it seems: do not wait again */
    else if (r == VK_ERROR_DEVICE_LOST)
        VK_OK(r);
}

/* The picture's size in real pixels: the window's, and while that cannot be seen (0 x 0) the size it
   had. Without a window: the view's own, times RR_SCALE. */
static void picture_size(int win_w, int win_h, float view_w, float view_h, int *pw, int *ph)
{
    int most = (int)s_props.limits.maxImageDimension2D;
    float k = 1.0f;
    s_show = s_window && win_w > 0 && win_h > 0 && swap_ready(win_w, win_h);
    if (s_show) {
        *pw = (int)s_swap_w;
        *ph = (int)s_swap_h;
    } else if (win_w > 0 && win_h > 0) {
        *pw = win_w;
        *ph = win_h;
    } else if (s_window && s_target[0]->pw) {
        *pw = s_target[0]->pw;
        *ph = s_target[0]->ph;
    } else {
        const char *e = s_window ? NULL : getenv("RR_SCALE");
        if (e)
            k = (float)atof(e);
        k = !(k > 0.25f) ? 0.25f : k > 16.0f ? 16.0f : k;
        *pw = (int)(view_w * k + 0.5f);
        *ph = (int)(view_h * k + 0.5f);
    }
    *pw = *pw < 1 ? 1 : *pw > most ? most : *pw;
    *ph = *ph < 1 ? 1 : *ph > most ? most : *ph;
}

uint32_t rdr_target_losses(void) { return s_target_losses; }

int rdr_frame_begin(int win_w, int win_h, float view_w, float view_h)
{
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    int pw, ph;
    if (!s_started || s_recording || !(view_w > 0) || !(view_h > 0) || (!usable() && !gpu_revive()))
        return 0;
    for (int i = 1; i <= FRAMES; i++) {                 /* the answers that have arrived, oldest first */
        Frame *f = &s_frame[(s_fr - s_frame + i) % FRAMES];
        VkResult r = f->submitted ? vkGetFenceStatus(s_dev, f->fence) : VK_NOT_READY;
        if (r == VK_SUCCESS)
            frame_wait(f);
        else
            VK_OK(r);
    }
    if (s_lost)
        return 0;
    pipes_warm(2000000);                                /* what the start had no time for */
    if (s_unsaved && (s_unsaved >= 64 || s_frame_no - s_met > 500))
        pipes_save();
    if (win_w > 0 && win_h > 0)
        present_wait();
    picture_size(win_w, win_h, view_w, view_h, &pw, &ph);
    frame_open();
    if (s_lost)
        return 0;
    if (!s_target[0]->fb || pw != s_target[0]->pw || ph != s_target[0]->ph) {
        s_shown = 0;
        if (!target_make(s_target[0], pw, ph)) {
            target_drop(s_target[0]);
            return 0;
        }
    }
    s_target[0]->w = view_w;
    s_target[0]->h = view_h;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!VK_OK(vkBeginCommandBuffer(s_fr->cmd, &bi)))
        return 0;
    vkCmdResetQueryPool(s_fr->cmd, s_fr->queries, 0, MAX_QUERIES);
    memset(&s_bound, 0, sizeof s_bound);
    s_recording = 1;
    s_in_pass = s_late = 0;
    s_rec = s_fr->cmd;
    s_cur = s_target[0];
    s_cur->fresh = 1;                                   /* every frame starts black */
    s_cur->clear = 0;
    s_cur->dirty = 1;
    for (uint32_t i = 1; i < s_ntarget; i++) {          /* the others scale with the screen */
        Target *t = s_target[i];
        int w, h;
        if (t && target_pixels(t, &w, &h) && (!t->fb || w != t->pw || h != t->ph))
            target_resize(t, w, h);
    }
    return 1;
}

/* The next image of the window; UINT32_MAX when there is none to draw to. */
static uint32_t swap_acquire(void)
{
    for (int i = 0; i < 2 && s_swap; i++) {
        uint32_t image;
        /* a hidden window may never give one back: the frame is then drawn and not shown, and
           the next ones wait only so long that the game does not race while nothing paces it */
        VkResult r = vkAcquireNextImageKHR(s_dev, s_swap, s_starved ? 16000000u : 200000000u,
                                           s_fr->acquired, VK_NULL_HANDLE, &image);
        s_starved = r == VK_TIMEOUT || r == VK_NOT_READY;
        if (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR) {
            if (r == VK_SUBOPTIMAL_KHR && !s_swap_stale)
                s_swap_stale = 1;
            return image;
        }
        if (r != VK_ERROR_OUT_OF_DATE_KHR && r != VK_ERROR_SURFACE_LOST_KHR) {
            VK_OK(r);
            break;
        }
        if (!swap_make())
            break;
    }
    return UINT32_MAX;
}

/* The picture over the whole of the window's image. */
static void picture_draw(uint32_t image)
{
    VkRenderPassBeginInfo rb = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
    VkClearValue cv = { 0 };
    cv.color.float32[3] = 1.0f;
    rb.renderPass = s_swap_pass;
    rb.framebuffer = s_swap_fb[image];
    rb.renderArea.extent = (VkExtent2D){ s_image_w, s_image_h };
    rb.clearValueCount = 1;
    rb.pClearValues = &cv;
    vkCmdBeginRenderPass(s_fr->cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
    s_rec = s_fr->cmd;
    copy_draw(s_swap_pipe, copy_set(s_target[0]), 0, 0, (int)s_image_w, (int)s_image_h, format_is_srgb(s_swap_format),
              s_swap_turn);
    vkCmdEndRenderPass(s_fr->cmd);
}

void rdr_frame_end(void)
{
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
    VkPipelineStageFlags stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkCommandBuffer c[2];
    uint32_t image = UINT32_MAX;
    if (!s_recording)
        return;
    if (s_lost) {                                       /* thrown away with the device */
        s_recording = s_in_pass = s_open = 0;
        return;
    }
    if (is_late(s_target[0])) {
        target_resolve(s_target[0], 1);
    } else {
        pass_end();
        target_sync(s_target[0]);
    }
    if (s_show)
        image = swap_acquire();
    if (image != UINT32_MAX)
        picture_draw(image);
    VK_OK(vkEndCommandBuffer(s_fr->cmd));
    s_recording = 0;
    s_open = 0;
    if (s_fr->up_open) {
        VK_OK(vkEndCommandBuffer(s_fr->up));
        c[si.commandBufferCount++] = s_fr->up;
        s_fr->up_open = 0;
    }
    c[si.commandBufferCount++] = s_fr->cmd;
    si.pCommandBuffers = c;
    if (image != UINT32_MAX) {
        si.waitSemaphoreCount = 1;
        si.pWaitSemaphores = &s_fr->acquired;
        si.pWaitDstStageMask = &stage;
        si.signalSemaphoreCount = 1;
        si.pSignalSemaphores = &s_swap_done[image];
    }
    vkResetFences(s_dev, 1, &s_fr->fence);
    if (!VK_OK(vkQueueSubmit(s_queue, 1, &si, s_fr->fence))) {
        s_lost = 1;                                     /* nothing after this can be relied on */
        return;
    }
    s_fr->submitted = 1;
    s_frame_no++;
    s_shown = 1;
    if (image != UINT32_MAX) {
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
        VkPresentIdKHR id = { VK_STRUCTURE_TYPE_PRESENT_ID_KHR };
        VkResult r;
        if (s_wait_present) {
            s_present_id++;
            id.swapchainCount = 1;
            id.pPresentIds = &s_present_id;
            pi.pNext = &id;
        }
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &s_swap_done[image];
        pi.swapchainCount = 1;
        pi.pSwapchains = &s_swap;
        pi.pImageIndices = &image;
        r = vkQueuePresentKHR(s_queue, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_ERROR_SURFACE_LOST_KHR)
            s_swap_stale = 2;
        else if (r == VK_SUBOPTIMAL_KHR && !s_swap_stale)
            s_swap_stale = 1;
        else
            VK_OK(r);
    }
}

uint32_t *rdr_read_frame(int *w, int *h)
{
    Target *t = s_ntarget ? s_target[0] : NULL;
    VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
    VkBufferImageCopy cp = { 0 };
    VkBufferMemoryBarrier hb = { VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
    VkCommandPool pool = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkCommandBuffer c;
    VkBuffer buf;
    VkImage image;
    Mem mem;
    uint32_t *out = NULL;
    size_t n;
    if (!usable() || !s_shown)
        return NULL;
    n = (size_t)t->pw * (size_t)t->ph;
    image = tex_get(t->tex)->image;
    if (!buffer_new(n * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                    VK_MEMORY_PROPERTY_HOST_CACHED_BIT, &buf, &mem))
        return NULL;
    pi.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    pi.queueFamilyIndex = s_qfam;
    if (VK_OK(vkCreateCommandPool(s_dev, &pi, NULL, &pool)) && VK_OK(vkCreateFence(s_dev, &fi, NULL, &fence))) {
        ai.commandPool = pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = 1;
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (VK_OK(vkAllocateCommandBuffers(s_dev, &ai, &c)) && VK_OK(vkBeginCommandBuffer(c, &bi))) {
            barrier(c, image, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
            cp.imageSubresource = (VkImageSubresourceLayers){ VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            cp.imageExtent = (VkExtent3D){ (uint32_t)t->pw, (uint32_t)t->ph, 1 };
            vkCmdCopyImageToBuffer(c, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &cp);
            barrier(c, image, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
                    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
            hb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            hb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            hb.srcQueueFamilyIndex = hb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            hb.buffer = buf;
            hb.size = VK_WHOLE_SIZE;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 0, NULL, 1, &hb,
                                 0, NULL);
            si.commandBufferCount = 1;
            si.pCommandBuffers = &c;
            if (VK_OK(vkEndCommandBuffer(c)) && VK_OK(vkQueueSubmit(s_queue, 1, &si, fence)) &&
                VK_OK(vkWaitForFences(s_dev, 1, &fence, VK_TRUE, UINT64_MAX)) && (out = malloc(n * 4))) {
                memcpy(out, mem.map, n * 4);
                *w = t->pw;
                *h = t->ph;
            }
        }
    }
    if (fence)
        vkDestroyFence(s_dev, fence, NULL);
    if (pool)
        vkDestroyCommandPool(s_dev, pool, NULL);
    vkDestroyBuffer(s_dev, buf, NULL);
    mem_free(&mem);
    return out;
}

/* ---- start and end ------------------------------------------------------------------------- */
static int has_ext(const VkExtensionProperties *e, uint32_t n, const char *name)
{
    for (uint32_t i = 0; i < n; i++)
        if (!strcmp(e[i].extensionName, name))
            return 1;
    return 0;
}

static int instance_make(void)
{
    VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
    VkInstanceCreateInfo ci = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    const char *want[16];
    VkExtensionProperties *ext;
    uint32_t n = 0, nw = 0, version = VK_API_VERSION_1_0;
    int ok;
    if (vkEnumerateInstanceVersion(&version) != VK_SUCCESS || version < VK_API_VERSION_1_1) {
        fprintf(stderr, "vulkan: the system has no Vulkan 1.1\n");
        return 0;
    }
    vkEnumerateInstanceExtensionProperties(NULL, &n, NULL);
    ext = zalloc((n + 1) * sizeof *ext);
    vkEnumerateInstanceExtensionProperties(NULL, &n, ext);
    if (s_window) {
#if defined(__ANDROID__)
        want[nw++] = VK_KHR_SURFACE_EXTENSION_NAME;
        want[nw++] = VK_KHR_ANDROID_SURFACE_EXTENSION_NAME;
#elif defined(__APPLE__)
        want[nw++] = VK_KHR_SURFACE_EXTENSION_NAME;
        want[nw++] = VK_EXT_METAL_SURFACE_EXTENSION_NAME;
#elif defined(__linux__)
        Uint32 k = 0;
        const char *const *names = SDL_Vulkan_LoadLibrary(NULL) ? SDL_Vulkan_GetInstanceExtensions(&k) : NULL;
        if (!names)
            fprintf(stderr, "vulkan: %s\n", SDL_GetError());
        for (Uint32 i = 0; names && i < k && nw < 14; i++)
            want[nw++] = names[i];
#endif
    }
    if (has_ext(ext, n, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {   /* MoltenVK is only listed if asked */
        want[nw++] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
        ci.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    }
    free(ext);
    app.pApplicationName = "Ridge Racer";
    app.apiVersion = VK_API_VERSION_1_1;
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = nw;
    ci.ppEnabledExtensionNames = want;
    ok = VK_OK(vkCreateInstance(&ci, NULL, &s_inst));
    if (!ok)
        s_inst = VK_NULL_HANDLE;
    return ok;
}

/* The samples a pixel a target can have, up to 4. */
static VkSampleCountFlagBits samples_for(VkPhysicalDevice pd, VkFormat depth)
{
    VkImageFormatProperties c, d;
    if (vkGetPhysicalDeviceImageFormatProperties(pd, COLOR_FORMAT, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
                                                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                                     (s_tiled ? 0 : VK_IMAGE_USAGE_TRANSFER_SRC_BIT), 0,
                                                 &c) != VK_SUCCESS ||
        vkGetPhysicalDeviceImageFormatProperties(pd, depth, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
                                                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 0, &d) != VK_SUCCESS)
        return VK_SAMPLE_COUNT_1_BIT;
    c.sampleCounts &= d.sampleCounts;
    return c.sampleCounts & VK_SAMPLE_COUNT_4_BIT ? VK_SAMPLE_COUNT_4_BIT :
           c.sampleCounts & VK_SAMPLE_COUNT_2_BIT ? VK_SAMPLE_COUNT_2_BIT : VK_SAMPLE_COUNT_1_BIT;
}

static VkFormat depth_format_for(VkPhysicalDevice pd)
{
    static const VkFormat like[] = { VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT,
                                     VK_FORMAT_D16_UNORM_S8_UINT };
    for (int i = 0; i < RR_COUNT(like); i++) {
        VkFormatProperties fp;
        vkGetPhysicalDeviceFormatProperties(pd, like[i], &fp);
        if (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
            return like[i];
    }
    return VK_FORMAT_UNDEFINED;
}

/* The best device that can draw, and show it in the window: a card of its own before one built
   into the processor, before one in software. */
static int device_choose(int *portability)
{
    VkPhysicalDevice *pd;
    uint32_t n = 0;
    int best = -1;
    vkEnumeratePhysicalDevices(s_inst, &n, NULL);
    pd = zalloc((n + 1) * sizeof *pd);
    vkEnumeratePhysicalDevices(s_inst, &n, pd);
    for (uint32_t i = 0; i < n; i++) {
        VkPhysicalDeviceProperties pr;
        VkQueueFamilyProperties qf[32];
        VkExtensionProperties *ext;
        uint32_t nq = RR_COUNT(qf), ne = 0, fam = UINT32_MAX;
        int score, swap, port;
        vkGetPhysicalDeviceProperties(pd[i], &pr);
        vkGetPhysicalDeviceQueueFamilyProperties(pd[i], &nq, qf);
        for (uint32_t j = 0; j < nq && fam == UINT32_MAX; j++) {
            VkBool32 shows = VK_TRUE;
            if (s_surface && vkGetPhysicalDeviceSurfaceSupportKHR(pd[i], j, s_surface, &shows) != VK_SUCCESS)
                shows = VK_FALSE;
            if (qf[j].queueCount && qf[j].queueFlags & VK_QUEUE_GRAPHICS_BIT && shows)
                fam = j;
        }
        vkEnumerateDeviceExtensionProperties(pd[i], NULL, &ne, NULL);
        ext = zalloc((ne + 1) * sizeof *ext);
        vkEnumerateDeviceExtensionProperties(pd[i], NULL, &ne, ext);
        swap = has_ext(ext, ne, VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        port = has_ext(ext, ne, "VK_KHR_portability_subset");
        free(ext);
        if (fam == UINT32_MAX || (s_window && !swap) || pr.apiVersion < VK_API_VERSION_1_1 ||
            depth_format_for(pd[i]) == VK_FORMAT_UNDEFINED)
            continue;
        score = pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 4 :
                pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 3 :
                pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU ? 2 :
                pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 0 : 1;
        if (score > best) {
            best = score;
            s_phys = pd[i];
            s_qfam = fam;
            *portability = port;
        }
    }
    free(pd);
    if (best < 0)
        fprintf(stderr, "vulkan: no device can draw here\n");
    return best >= 0;
}

/* The chosen device offers an extension. */
static int device_has(const char *name)
{
    VkExtensionProperties *ext;
    uint32_t n = 0;
    int has;
    vkEnumerateDeviceExtensionProperties(s_phys, NULL, &n, NULL);
    ext = zalloc((n + 1) * sizeof *ext);
    vkEnumerateDeviceExtensionProperties(s_phys, NULL, &n, ext);
    has = has_ext(ext, n, name);
    free(ext);
    return has;
}

static int device_make(void)
{
    static const float priority = 1.0f;
    VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
    VkDeviceCreateInfo ci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
    VkPhysicalDeviceFeatures have;
    VkPhysicalDevicePresentIdFeaturesKHR pid = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR };
    VkPhysicalDevicePresentWaitFeaturesKHR pwait = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR };
    const char *want[4];
    uint32_t nw = 0;
    int portability = 0, waits = 0;
    if (!device_choose(&portability))
        return 0;
    if (s_window && device_has(VK_KHR_PRESENT_ID_EXTENSION_NAME) && device_has(VK_KHR_PRESENT_WAIT_EXTENSION_NAME)) {
        VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
        f2.pNext = &pid;
        pid.pNext = &pwait;
        vkGetPhysicalDeviceFeatures2(s_phys, &f2);
        waits = pid.presentId && pwait.presentWait;
    }
    vkGetPhysicalDeviceProperties(s_phys, &s_props);
    vkGetPhysicalDeviceMemoryProperties(s_phys, &s_memprops);
    vkGetPhysicalDeviceFeatures(s_phys, &have);
    memset(&s_feat, 0, sizeof s_feat);
    if (getenv("RR_VK_BASIC"))
        memset(&have, 0, sizeof have);
    /* the two go together: without them, as on many phones, the vertex shader keeps what is too far within reach,
       and the near side is cut where the depth range ends */
    s_feat.depthClamp = s_feat.shaderClipDistance = have.depthClamp && have.shaderClipDistance;
    s_feat.dualSrcBlend = have.dualSrcBlend;
    s_feat.occlusionQueryPrecise = have.occlusionQueryPrecise;
#if defined(__ANDROID__)
    s_tiled = 1;
#else
    s_tiled = getenv("RR_VK_TILED") != NULL;
#endif
    s_depth_format = depth_format_for(s_phys);
    s_samples = samples_for(s_phys, s_depth_format);
    if (s_window)
        want[nw++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    if (portability)
        want[nw++] = "VK_KHR_portability_subset";
    if (waits) {
        want[nw++] = VK_KHR_PRESENT_ID_EXTENSION_NAME;
        want[nw++] = VK_KHR_PRESENT_WAIT_EXTENSION_NAME;
        ci.pNext = &pid;
    }
    qi.queueFamilyIndex = s_qfam;
    qi.queueCount = 1;
    qi.pQueuePriorities = &priority;
    ci.queueCreateInfoCount = 1;
    ci.pQueueCreateInfos = &qi;
    ci.enabledExtensionCount = nw;
    ci.ppEnabledExtensionNames = want;
    ci.pEnabledFeatures = &s_feat;
    if (!VK_OK(vkCreateDevice(s_phys, &ci, NULL, &s_dev))) {
        s_dev = VK_NULL_HANDLE;
        return 0;
    }
    vkGetDeviceQueue(s_dev, s_qfam, 0, &s_queue);
    s_wait_present = waits ? (PFN_vkWaitForPresentKHR)vkGetDeviceProcAddr(s_dev, "vkWaitForPresentKHR") : NULL;
    fprintf(stderr, "renderer: Vulkan on %s, %d samples\n", s_props.deviceName, (int)s_samples);
    return 1;
}

static int shader_make(const uint32_t *code, size_t size, VkShaderModule *m)
{
    VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    mi.codeSize = size;
    mi.pCode = code;
    return VK_OK(vkCreateShaderModule(s_dev, &mi, NULL, m));
}

static int layouts_make(void)
{
    VkDescriptorSetLayoutBinding b = { 0 };
    VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    VkPushConstantRange pc = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push) };
    VkDescriptorSetLayout sets[3];
    int clip = s_feat.shaderClipDistance != 0;
    li.bindingCount = 1;
    li.pBindings = &b;
    b.descriptorCount = 1;
    b.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    b.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    if (!VK_OK(vkCreateDescriptorSetLayout(s_dev, &li, NULL, &s_uni_layout)))
        return 0;
    b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    if (!VK_OK(vkCreateDescriptorSetLayout(s_dev, &li, NULL, &s_tex_layout)))
        return 0;
    sets[0] = sets[2] = s_uni_layout;
    sets[1] = s_tex_layout;
    pl.setLayoutCount = 3;
    pl.pSetLayouts = sets;
    if (!VK_OK(vkCreatePipelineLayout(s_dev, &pl, NULL, &s_draw_layout)))
        return 0;
    pl.setLayoutCount = 1;
    pl.pSetLayouts = &s_tex_layout;
    pl.pushConstantRangeCount = 1;
    pl.pPushConstantRanges = &pc;
    if (!VK_OK(vkCreatePipelineLayout(s_dev, &pl, NULL, &s_quad_layout)))
        return 0;
    if (!cache_make())
        return 0;
    return (clip ? shader_make(k_draw_vert_clip, sizeof k_draw_vert_clip, &s_vs[0]) &&
                       shader_make(k_draw_vert_skin_clip, sizeof k_draw_vert_skin_clip, &s_vs[1])
                 : shader_make(k_draw_vert, sizeof k_draw_vert, &s_vs[0]) &&
                       shader_make(k_draw_vert_skin, sizeof k_draw_vert_skin, &s_vs[1])) &&
           (s_feat.dualSrcBlend ? shader_make(k_draw_frag_dual, sizeof k_draw_frag_dual, &s_fs)
                                : shader_make(k_draw_frag, sizeof k_draw_frag, &s_fs)) &&
           shader_make(k_quad_vert, sizeof k_quad_vert, &s_quad_vs) &&
           shader_make(k_quad_frag, sizeof k_quad_frag, &s_quad_fs);
}

static int frames_make(void)
{
    VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
    pi.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    pi.queueFamilyIndex = s_qfam;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 2;
    qi.queryType = VK_QUERY_TYPE_OCCLUSION;
    qi.queryCount = MAX_QUERIES;
    for (int i = 0; i < FRAMES; i++) {
        Frame *f = &s_frame[i];
        VkCommandBuffer c[2];
        if (!VK_OK(vkCreateCommandPool(s_dev, &pi, NULL, &f->pool)))
            return 0;
        ai.commandPool = f->pool;
        if (!VK_OK(vkAllocateCommandBuffers(s_dev, &ai, c)) || !VK_OK(vkCreateFence(s_dev, &fi, NULL, &f->fence)) ||
            !VK_OK(vkCreateSemaphore(s_dev, &si, NULL, &f->acquired)) ||
            !VK_OK(vkCreateQueryPool(s_dev, &qi, NULL, &f->queries)))
            return 0;
        f->up = c[0];
        f->cmd = c[1];
    }
    for (int i = 0; i < 2; i++)
        for (int zbuf = 0; zbuf < 2; zbuf++)
            for (int clear = 0; clear < 8; clear++)
                if (!(s_pass[i][zbuf][clear] = pass_new(i ? VK_SAMPLE_COUNT_1_BIT : s_samples, zbuf, clear, KEEP)))
                    return 0;
    if (s_tiled && s_samples != VK_SAMPLE_COUNT_1_BIT)
        for (int i = 0; i < 32; i++)
            if (!(s_rpass[i / 16][i / 2 % 8][i % 2] =
                      pass_new(s_samples, i / 16, i / 2 % 8, i % 2 ? RESOLVE_ONLY : RESOLVE)))
                return 0;
    return 1;
}

const char *rdr_name(void)
{
    return "Vulkan";
}

/* Lets go of everything of Vulkan's. The textures, meshes, targets and pipeline keys stay, with
   nothing behind them. Also right for a device that is lost, or was only half made. */
static void gpu_down(void)
{
    if (s_dev) {
        saver_wait();                                   /* it reads the cache */
        vkDeviceWaitIdle(s_dev);
        s_recording = s_in_pass = 0;
        for (uint32_t i = 0; i < s_ntarget; i++)
            if (s_target[i])
                target_drop(s_target[i]);
        for (uint32_t i = 0; i < s_ntex; i++)
            if (s_tex[i])
                tex_drop(s_tex[i]);
        for (uint32_t i = 1; i < s_nmesh; i++)
            if (s_mesh[i])
                mesh_drop(s_mesh[i]);
        for (int i = 0; i < FRAMES; i++) {
            Frame *f = &s_frame[i];
            junk_empty(f);
            for (int j = 0; j < f->nchunk; j++)
                chunk_destroy(f->chunk[j]);
            free(f->chunk);
            free(f->junk);
            free(f->part);
            if (f->queries)
                vkDestroyQueryPool(s_dev, f->queries, NULL);
            if (f->acquired)
                vkDestroySemaphore(s_dev, f->acquired, NULL);
            if (f->fence)
                vkDestroyFence(s_dev, f->fence, NULL);
            if (f->pool)
                vkDestroyCommandPool(s_dev, f->pool, NULL);
        }
        surface_drop();
        if (s_swap_pipe)
            vkDestroyPipeline(s_dev, s_swap_pipe, NULL);
        if (s_swap_pass)
            vkDestroyRenderPass(s_dev, s_swap_pass, NULL);
        for (uint32_t i = 0; i < s_cappipe; i++) {
            if (s_pipe[i].pipe)
                vkDestroyPipeline(s_dev, s_pipe[i].pipe, NULL);
            s_pipe[i].pipe = VK_NULL_HANDLE;
            if (s_pipe[i].state == PIPE_BUILT)
                s_pipe[i].state = PIPE_WANTED;
        }
        for (int i = 0; i < 2; i++) {
            if (s_probe[i])
                vkDestroyPipeline(s_dev, s_probe[i], NULL);
            if (s_vs[i])
                vkDestroyShaderModule(s_dev, s_vs[i], NULL);
            if (s_stretch[i])
                vkDestroyPipeline(s_dev, s_stretch[i], NULL);
            for (int j = 0; j < 16; j++)
                if (s_pass[i][j / 8][j % 8])
                    vkDestroyRenderPass(s_dev, s_pass[i][j / 8][j % 8], NULL);
            for (int j = 0; j < 16; j++)
                if (s_rpass[i][j / 2][j % 2])
                    vkDestroyRenderPass(s_dev, s_rpass[i][j / 2][j % 2], NULL);
        }
        if (s_fs)
            vkDestroyShaderModule(s_dev, s_fs, NULL);
        if (s_quad_vs)
            vkDestroyShaderModule(s_dev, s_quad_vs, NULL);
        if (s_quad_fs)
            vkDestroyShaderModule(s_dev, s_quad_fs, NULL);
        if (s_cache)
            vkDestroyPipelineCache(s_dev, s_cache, NULL);
        for (int i = 0; i < RR_COUNT(s_sampler); i++)
            if (s_sampler[i])
                vkDestroySampler(s_dev, s_sampler[i], NULL);
        for (int i = 0; i < s_ndpool; i++)
            vkDestroyDescriptorPool(s_dev, s_dpool[i], NULL);
        if (s_draw_layout)
            vkDestroyPipelineLayout(s_dev, s_draw_layout, NULL);
        if (s_quad_layout)
            vkDestroyPipelineLayout(s_dev, s_quad_layout, NULL);
        if (s_uni_layout)
            vkDestroyDescriptorSetLayout(s_dev, s_uni_layout, NULL);
        if (s_tex_layout)
            vkDestroyDescriptorSetLayout(s_dev, s_tex_layout, NULL);
        for (int i = 0; i < s_nblock; i++)
            if (s_block[i].mem) {
                vkFreeMemory(s_dev, s_block[i].mem, NULL);
                free(s_block[i].hole);
            }
        vkDestroyDevice(s_dev, NULL);
    }
    if (s_surface)                                      /* the device after it could not be made */
        surface_drop();
    if (s_inst)
        vkDestroyInstance(s_inst, NULL);
    free(s_dpool);
    free(s_block);
    s_dpool = NULL;
    s_block = NULL;
    s_ndpool = s_nblock = 0;
    s_inst = VK_NULL_HANDLE;
    s_phys = VK_NULL_HANDLE;
    s_dev = VK_NULL_HANDLE;
    s_surface = VK_NULL_HANDLE;
    s_swap = VK_NULL_HANDLE;
    s_swap_pipe = VK_NULL_HANDLE;
    s_swap_pass = VK_NULL_HANDLE;
    s_uni_layout = s_tex_layout = VK_NULL_HANDLE;
    s_draw_layout = s_quad_layout = VK_NULL_HANDLE;
    s_cache = VK_NULL_HANDLE;
    s_fs = s_quad_vs = s_quad_fs = VK_NULL_HANDLE;
    memset(s_frame, 0, sizeof s_frame);
    memset(s_sampler, 0, sizeof s_sampler);
    memset(s_pass, 0, sizeof s_pass);
    memset(s_rpass, 0, sizeof s_rpass);
    memset(s_probe, 0, sizeof s_probe);
    memset(s_stretch, 0, sizeof s_stretch);
    memset(s_vs, 0, sizeof s_vs);
    memset(&s_bound, 0, sizeof s_bound);
    s_fr = s_frame;
    s_cur = NULL;
    s_warm = 0;
    s_open = s_recording = s_in_pass = s_late = s_shown = s_show = 0;
    s_swap_stale = s_starved = 0;
}

/* The device and all that hangs on it, for the textures, meshes and keys there are. The targets
   get their images when the next frame begins. */
static int gpu_up(void)
{
    s_lost = 0;
    if (!instance_make() || (s_window && !surface_make() && !WINDOW_MAY_BE_AWAY) || !device_make() || !layouts_make() || !frames_make())
        return 0;
    for (uint32_t i = 0; i < s_ntex && !s_lost; i++)
        if (s_tex[i] && s_tex[i]->pixels)
            tex_fill(s_tex[i]);
    for (uint32_t i = 1; i < s_nmesh && !s_lost; i++)
        if (s_mesh[i])
            mesh_fill(s_mesh[i]);
    pipes_warm(2000000000u);
    return !s_lost;
}

/* After the device was lost: a new one, tried for once a second. */
static int gpu_revive(void)
{
    static uint64_t last;
    uint64_t now = host_ticks_ns();
    if (last && now - last < 1000000000u)
        return 0;
    last = now;
    fprintf(stderr, "vulkan: the device was lost, starting again\n");
    gpu_down();
    if (gpu_up()) {
        s_target_losses++;
        return 1;
    }
    gpu_down();
    s_lost = 1;
    return 0;
}

int rdr_init(void *window)
{
    static const uint32_t white = 0xffffffffu;
    static const uint32_t *const level[1] = { &white };
    s_window = window;
#if defined(__ANDROID__)
    host_window_on_lost(window_lost);
#endif
    keys_load();
    if (gpu_up()) {
        s_started = 1;
        rdr_tex_new(1, 1, 1, level);                    /* 0: what an untextured draw has bound */
        rdr_target_new(0, 0, 0, 1);                     /* 0: the screen */
        if (s_ntex == 2 && s_tex[0] && s_ntarget == 1)
            return 1;
    }
    rdr_shutdown();
    return 0;
}

void rdr_shutdown(void)
{
    if (s_started && usable() && s_unsaved)
        pipes_save();
    gpu_down();
    for (uint32_t i = 0; i < s_ntarget; i++)
        free(s_target[i]);
    for (uint32_t i = 0; i < s_ntex; i++)
        if (s_tex[i]) {
            free(s_tex[i]->pixels);
            free(s_tex[i]->set);
            free(s_tex[i]);
        }
    for (uint32_t i = 1; i < s_nmesh; i++)
        if (s_mesh[i]) {
            free(s_mesh[i]->data);
            free(s_mesh[i]);
        }
    free(s_target);
    free(s_tex);
    free(s_texfree);
    free(s_mesh);
    free(s_pipe);

    /* as at the start, for another rdr_init */
    s_target = NULL;
    s_tex = NULL;
    s_texfree = NULL;
    s_mesh = NULL;
    s_pipe = NULL;
    s_ntarget = s_captarget = s_ntex = s_captex = s_ntexfree = s_captexfree = s_nmesh = s_capmesh = 0;
    s_npipe = s_cappipe = s_unsaved = s_met = 0;
    s_window = NULL;
    s_started = s_lost = 0;
    s_ask_w = s_ask_h = 0;
    s_frame_no = 1;
}

/* rdr_metal.m: the renderer interface (render/rdr.h) on Metal (macOS).
 *
 * The shaders below are platform/gfx/PIPELINE.md: the GPU transforms, lights, fogs and textures. What
 * changes the shape of a shader (2D, skinning, lighting, texture, discarding, a second colour output)
 * is a function constant and every such variant is made at start; the rest of the key is read by the
 * shaders, so that a new look costs at most a new blend state.
 *
 * The screen has the window's own size and shape in pixels; it is drawn multisampled, resolved, and put
 * into the host's CAMetalLayer, which shows it at the display's refresh, whatever its rate. Passes begin when something is drawn: a clear that
 * comes first is the pass's load action. Streamed data goes into one growing buffer per frame, three
 * frames in flight: the CPU waits only when it is three ahead.
 */
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>

#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "../rdr.h"

#if !__has_feature(objc_arc)
#error "rdr_metal.m is compiled with -fobjc-arc"
#endif

enum { SAMPLES = 4, FRAMES = 3, MAX_QUERIES = 256, MAX_SIZE = 16384 };
enum { BUF_VTX, BUF_UNIFORMS, BUF_KEY, BUF_SKIN, BUF_BONES };

static const char k_shader[] =
"#include <metal_stdlib>\n"
"using namespace metal;\n"
"constant bool fc_2d [[function_constant(0)]];\n"
"constant bool fc_skin [[function_constant(1)]];\n"
"constant bool fc_light [[function_constant(2)]];\n"
"constant bool fc_tex [[function_constant(3)]];\n"
"constant bool fc_test [[function_constant(4)]];\n"
"constant bool fc_dual [[function_constant(5)]];\n"
"struct Vtx { packed_float3 p, n; packed_float2 uv; uchar4 c; };\n"
"struct Skin { uchar4 bone, weight; };\n"
"struct Light { float4 pos, dir, att, ambient, diffuse, specular; };\n"
"struct U {\n"
"  float4x4 world, view, proj, tex;\n"                 /* columns here are the rows of rdr.h: M * v */
"  Light light[4];\n"
"  float4 scene_ambient, mat_emissive, mat_ambient, mat_diffuse, mat_specular, fog_color, fog;\n"
"  float4 tex_env, uv_xform, tex_size, viewport, depth;\n"
"  int4 alpha_ref, color_ref, color_mask;\n"
"  float4 misc; };\n"
"struct Key {\n"                                       /* the start of RdrKey */
"  uchar prim, is2d, skinned, vflags, lighting, separate_specular, color_material, smooth_;\n"
"  uchar fog, textured, tex_func, tex_alpha, tex_double, tex_gen, tex_source, env_u, env_v;\n"
"  uchar alpha_test, alpha_func, color_test, color_func; };\n"
"struct VOut {\n"
"  float4 pos [[position, invariant]];\n"
"  float clip [[clip_distance]] [1];\n"
"  float4 c0; float4 f0 [[flat]]; float3 c1; float3 f1 [[flat]];\n"
"  float3 uvq; float4 lim [[flat]]; float fog; };\n"
"struct FIn {\n"
"  float4 pos [[position]];\n"
"  float4 c0; float4 f0 [[flat]]; float3 c1; float3 f1 [[flat]];\n"
"  float3 uvq; float4 lim [[flat]]; float fog; };\n"
"static float3 unit(float3 v) { float d = length(v); return d > 0.0 ? v / d : float3(0.0, 0.0, 1.0); }\n"
"static float lpow(float x, float p) { return p <= 0.0 ? 1.0 : pow(max(x, 0.0), p); }\n"
"vertex VOut vs(uint vid [[vertex_id]], const device Vtx *vb [[buffer(0)]],\n"
"               constant U &u [[buffer(1)]], constant Key &k [[buffer(2)]],\n"
"               const device Skin *skin [[buffer(3), function_constant(fc_skin)]],\n"
"               constant float4x4 *bones [[buffer(4), function_constant(fc_skin)]]) {\n"
"  Vtx v = vb[vid]; VOut o;\n"
"  float4 vc = (k.vflags & 1) ? float4(v.c) / 255.0 : u.mat_ambient;\n"
"  o.c0 = vc; o.c1 = float3(0.0); o.uvq = float3(0.0, 0.0, 1.0); o.lim = float4(-1e6, -1e6, 1e6, 1e6); o.fog = 1.0;\n"
"  if (fc_2d) {\n"
"    o.pos = float4(v.p.x * u.viewport.x + u.viewport.z, v.p.y * u.viewport.y + u.viewport.w,\n"
"                   v.p.z * u.depth.z + u.depth.w, 1.0);\n"
"    o.clip[0] = 1.0;\n"
"    if (fc_tex) {\n"
"      o.uvq = float3(v.uv, 1.0);\n"
"      if (v.n.z >= 0.0) { float a = floor(v.n.z / 4096.0);\n"
"        o.lim = float4(v.n.x, v.n.y, v.n.x + a * 0.25, v.n.y + (v.n.z - a * 4096.0) * 0.25); } }\n"
"  } else {\n"
"    float3 p = v.p, n = (k.vflags & 2) ? float3(v.n) : float3(0.0);\n"
"    if (fc_skin) {\n"
"      float4 w = float4(skin[vid].weight) / 255.0; uchar4 b = skin[vid].bone; float3 sp = float3(0.0), sn = float3(0.0);\n"
"      for (int i = 0; i < 4; i++) {\n"
"        sp += w[i] * (bones[b[i]] * float4(p, 1.0)).xyz; sn += w[i] * (bones[b[i]] * float4(n, 0.0)).xyz; }\n"
"      p = sp; n = sn; }\n"
"    float4 W = u.world * float4(p, 1.0), V = u.view * W, C = u.proj * V;\n"
"    o.pos = float4(C.x, C.y, C.z * u.depth.x + C.w * u.depth.y, C.w);\n"
"    o.clip[0] = C.z + C.w;\n"
"    o.fog = (u.fog.x + V.z) * u.fog.y;\n"
"    float3 N = unit((u.world * float4(n, 0.0)).xyz);\n"
"    if (fc_light) {\n"
"      float4 ma = (k.color_material & 1) ? vc : u.mat_ambient;\n"
"      float3 md = (k.color_material & 2) ? vc.rgb : u.mat_diffuse.rgb;\n"
"      float3 ms = (k.color_material & 4) ? vc.rgb : u.mat_specular.rgb;\n"
"      float power = u.mat_specular.w;\n"
"      float4 s0 = float4(u.mat_emissive.rgb + u.scene_ambient.rgb * ma.rgb, u.scene_ambient.a * ma.a);\n"
"      float3 s1 = float3(0.0);\n"
"      for (int i = 0; i < 4; i++) {\n"
"        constant Light &l = u.light[i];\n"
"        if (l.diffuse.w == 0.0) continue;\n"
"        float3 L = l.pos.xyz; float scale = 1.0; int type = int(l.pos.w), comp = int(l.ambient.w);\n"
"        if (type != 0) {\n"
"          L -= W.xyz; float d = length(L); L = d > 0.0 ? L / d : float3(0.0, 0.0, 1.0);\n"
"          float att = l.att.x + l.att.y * d + l.att.z * d * d;\n"
"          scale = att > 0.0 ? min(1.0 / att, 1.0) : 1.0;\n"
"          if (type == 2) { float a = dot(l.dir.xyz, L); scale *= a >= l.att.w ? lpow(a, l.dir.w) : 0.0; } }\n"
"        float dl = dot(L, N), kd = comp == 2 ? lpow(dl, power) : max(dl, 0.0);\n"
"        s0.rgb += (l.ambient.rgb * ma.rgb + l.diffuse.rgb * md * kd) * scale;\n"
"        if (comp == 1 && dl >= 0.0)\n"
"          s1 += l.specular.rgb * ms * lpow(dot(unit(L + float3(0.0, 0.0, 1.0)), N), power) * scale; }\n"
"      if (k.separate_specular) { o.c0 = saturate(s0); o.c1 = saturate(s1); }\n"
"      else o.c0 = saturate(s0 + float4(s1, 0.0)); }\n"
"    if (fc_tex) {\n"
"      if (k.tex_gen == 1) {\n"
"        float4 src = k.tex_source == 0 ? float4(p, 1.0) : k.tex_source == 1 ? float4(v.uv, 0.0, 1.0) :\n"
"                     k.tex_source == 2 ? float4(unit(n), 1.0) : float4(n, 1.0);\n"
"        o.uvq = (u.tex * src).xyz;\n"
"      } else if (k.tex_gen == 2) {\n"
"        o.uvq = float3((1.0 + dot(unit(u.light[k.env_u & 3].pos.xyz), N)) * 0.5,\n"
"                       (1.0 + dot(unit(u.light[k.env_v & 3].pos.xyz), N)) * 0.5, 1.0);\n"
"      } else o.uvq = float3(float2(v.uv) * u.uv_xform.xy + u.uv_xform.zw, 1.0); } }\n"
"  o.f0 = o.c0; o.f1 = o.c1;\n"
"  return o; }\n"
"static bool compare(int f, int a, int b) {\n"
"  switch (f) { case 0: return false; case 2: return a == b; case 3: return a != b; case 4: return a < b;\n"
"    case 5: return a <= b; case 6: return a > b; case 7: return a >= b; default: return true; } }\n"
"struct FOut { float4 c [[color(0), index(0)]]; float4 c2 [[color(0), index(1), function_constant(fc_dual)]]; };\n"
"fragment FOut fs(FIn i [[stage_in]], constant U &u [[buffer(1)]], constant Key &k [[buffer(2)]],\n"
"                 texture2d<float> t [[texture(0), function_constant(fc_tex)]],\n"
"                 sampler s [[sampler(0), function_constant(fc_tex)]]) {\n"
"  float4 p = k.smooth_ ? i.c0 : i.f0; float3 sp = k.smooth_ ? i.c1 : i.f1; float4 c = p;\n"
"  if (fc_tex) {\n"
"    float2 st = fc_2d ? clamp(i.uvq.xy, i.lim.xy, i.lim.zw) * u.tex_size.zw : i.uvq.xy / i.uvq.z;\n"
"    float4 x = u.alpha_ref.z == 1 ? t.sample(s, st, level(u.misc.x)) : t.sample(s, st, bias(u.misc.x));\n"
"    switch (k.tex_func) {\n"
"    case 0: c.rgb = p.rgb * x.rgb; break;\n"
"    case 1: c.rgb = k.tex_alpha ? mix(p.rgb, x.rgb, x.a) : x.rgb; break;\n"
"    case 2: c.rgb = mix(p.rgb, u.tex_env.rgb, x.rgb); break;\n"
"    case 3: c.rgb = x.rgb; break;\n"
"    default: c.rgb = p.rgb + x.rgb; break; }\n"
"    if (k.tex_alpha && k.tex_func != 1) c.a = k.tex_func == 3 ? x.a : p.a * x.a;\n"
"    if (k.tex_double) c.rgb *= 2.0; }\n"
"  c.rgb = saturate(c.rgb + sp);\n"
"  if (fc_test) {\n"
"    if (k.color_test) {\n"
"      int3 a = int3(c.rgb * 255.0 + 0.5) & u.color_mask.xyz, b = u.color_ref.xyz & u.color_mask.xyz;\n"
"      bool same = all(a == b);\n"
"      if (k.color_func == 0 || (k.color_func == 2 && !same) || (k.color_func == 3 && same)) discard_fragment(); }\n"
"    if (k.alpha_test && !compare(k.alpha_func, int(c.a * 255.0 + 0.5) & u.alpha_ref.y, u.alpha_ref.x & u.alpha_ref.y))\n"
"      discard_fragment(); }\n"
"  if (k.fog) c.rgb = mix(u.fog_color.rgb, c.rgb, saturate(i.fog));\n"
"  c.rgb *= u.misc.yzw;\n"
"  FOut o; o.c = c;\n"
"  if (fc_dual) o.c2 = float4(saturate(c.a * 2.0));\n"
"  return o; }\n"
"struct BOut { float4 pos [[position]]; float2 uv; };\n"
"vertex BOut bvs(uint vid [[vertex_id]]) {\n"
"  float2 p = float2((vid & 1) ? 1.0 : 0.0, (vid & 2) ? 1.0 : 0.0);\n"
"  BOut o; o.pos = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0); o.uv = p; return o; }\n"
"fragment float4 bfs(BOut i [[stage_in]], texture2d<float> t [[texture(0)]]) {\n"
"  constexpr sampler s(filter::linear); return float4(t.sample(s, i.uv).rgb, 1.0); }\n";

/* A render target; number 0 is the screen. */
typedef struct Target {
    int used, fixed, has_depth;
    int screen;                                         /* always the screen's size and shape */
    float w, h;                                         /* in the game's pixels */
    int real_w, real_h, samples;
    id<MTLTexture> ms;                                  /* multisampled colour, or nil */
    id<MTLTexture> color;                               /* what is sampled and shown */
    id<MTLTexture> depth;                               /* depth and stencil, or nil */
    id<MTLTexture> copy;                                /* color set aside while it is drawn to */
    int clear;                                          /* GFX_CLEAR_* its next pass starts with */
    float clear_rgb[3], clear_depth;
    int clear_stencil;
    RdrTex tex;
} Target;

typedef struct Mesh {
    id<MTLBuffer> vtx, skin, idx;
    uint32_t nidx;
    int used;
} Mesh;

typedef struct Query {
    float *result;
    float total;
} Query;

/* What belongs to one frame in flight. */
typedef struct Frame {
    id<MTLBuffer> ring;
    size_t used;
    id<MTLBuffer> counts;
    Query query[MAX_QUERIES];
    int nquery;
    atomic_int done;                                    /* the GPU has finished it */
} Frame;

typedef struct Pipe {
    uint64_t key;
    id<MTLRenderPipelineState> state;
} Pipe;

typedef struct DepthState {
    uint64_t key;
    id<MTLDepthStencilState> state;
} DepthState;

static id<MTLDevice> s_dev;
static id<MTLCommandQueue> s_queue;
static id<MTLFunction> s_vs[5], s_vsTex[5], s_fs[16];   /* by VertexVariant (without, with texture), PixelVariant */
static id<MTLRenderPipelineState> s_present, s_stretch; /* a picture into the window, into a target */
static id<MTLSamplerState> s_sampler[48];
static CAMetalLayer *s_layer;
static dispatch_semaphore_t s_inflight;
static int s_vsync = 1;

static Pipe s_pipe[1024];                               /* open addressing; key 0: empty */
static DepthState s_depth[1024];

static id<MTLTexture> __strong *s_tex;                  /* by RdrTex */
static uint8_t *s_texUsed;
static uint32_t s_ntex;
static Mesh *s_mesh;                                    /* by RdrBuf */
static uint32_t s_nmesh;
static Target *s_target;                                /* by RdrTarget */
static uint32_t s_ntarget;

static Frame s_frame[FRAMES];
static int s_slot;
static id<MTLCommandBuffer> s_cb, s_upload;             /* the frame's; texture updates that go before it */
static id<MTLRenderCommandEncoder> s_enc;
static RdrTarget s_cur, s_encTarget;                    /* drawn to; what s_enc draws to */
static float s_sx = 1, s_sy = 1;                        /* the screen's pixels per game pixel */
static int s_screenW = 1, s_screenH = 1;                /* the screen in real pixels */
static float s_viewW = 1, s_viewH = 1;                  /* and in the game's */
static int s_seen;                                      /* the window can be seen: present the frame */

/* What s_enc has bound. */
static struct {
    __unsafe_unretained id<MTLRenderPipelineState> pipe;
    __unsafe_unretained id<MTLDepthStencilState> depth;
    __unsafe_unretained id<MTLTexture> tex;
    __unsafe_unretained id<MTLSamplerState> samp;
    __unsafe_unretained id<MTLBuffer> vtx, uniforms;
    int cull, ref, scissor[4], has_key;
    float blend[4];
    size_t vtx_at, uniforms_at;
    RdrKey key;
} B;

/* Where the last uniforms and bones of the frame were put. */
static struct {
    const RdrUniforms *u;
    __unsafe_unretained id<MTLBuffer> buf, bones_buf;
    size_t at, bones_at;
    float bones[RDR_MAX_BONES][16];
} L;

const char *rdr_name(void)
{
    return "Metal";
}

/* A copy with room for n of an array that holds object references, the new ones empty. */
static void *GrowObjects(void *p, uint32_t old, uint32_t n, size_t size)
{
    char *q = calloc(n, size);

    if (!q)
        abort();
    if (p)
        memcpy(q, p, old * size);                       /* the references move with their bytes */
    free(p);
    return q;
}

/* ---- the fixed parts ---- */

static id<MTLFunction> MakeFunction(id<MTLLibrary> lib, NSString *name, const BOOL c[6])
{
    MTLFunctionConstantValues *v = [MTLFunctionConstantValues new];
    NSError *err = nil;
    id<MTLFunction> f;
    int i;

    for (i = 0; i < 6; i++)
        [v setConstantValue:&c[i] type:MTLDataTypeBool atIndex:(NSUInteger)i];
    f = [lib newFunctionWithName:name constantValues:v error:&err];
    if (!f)
        NSLog(@"rdr_metal: %@", err);
    return f;
}

static int VertexVariant(const RdrKey *k)
{
    return k->is2d ? 0 : 1 + (k->skinned != 0) + 2 * (k->lighting != 0);
}

static int IsDual(const RdrKey *k)
{
    return k->blend && (k->blend_src >= RDR_BF_SRC1_ALPHA || k->blend_dst >= RDR_BF_SRC1_ALPHA);
}

static int PixelVariant(const RdrKey *k)
{
    return (k->is2d != 0) | (k->textured != 0) << 1 | ((k->alpha_test | k->color_test) != 0) << 2 | IsDual(k) << 3;
}

/* The pipeline that fills a whole target from a texture. */
static id<MTLRenderPipelineState> MakeCopyPipe(id<MTLLibrary> lib, MTLPixelFormat format, int samples)
{
    MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
    NSError *err = nil;
    id<MTLRenderPipelineState> p;

    d.vertexFunction = [lib newFunctionWithName:@"bvs"];
    d.fragmentFunction = [lib newFunctionWithName:@"bfs"];
    d.colorAttachments[0].pixelFormat = format;
    d.rasterSampleCount = (NSUInteger)samples;
    p = [s_dev newRenderPipelineStateWithDescriptor:d error:&err];
    if (!p)
        NSLog(@"rdr_metal: %@", err);
    return p;
}

static int MakeFunctions(void)
{
    MTLCompileOptions *opt = [MTLCompileOptions new];
    NSError *err = nil;
    id<MTLLibrary> lib;
    int i, t;

    if (@available(macOS 11.0, *))
        opt.preserveInvariance = YES;
    lib = [s_dev newLibraryWithSource:@(k_shader) options:opt error:&err];
    if (!lib) {
        NSLog(@"rdr_metal: %@", err);
        return 0;
    }
    for (i = 0; i < 5; i++)
        for (t = 0; t < 2; t++) {
            BOOL c[6] = { i == 0, i > 0 && ((i - 1) & 1), i > 0 && ((i - 1) & 2), t != 0, NO, NO };
            id<MTLFunction> f = MakeFunction(lib, @"vs", c);

            if (!f)
                return 0;
            if (t)
                s_vsTex[i] = f;
            else
                s_vs[i] = f;
        }
    for (i = 0; i < 16; i++) {
        BOOL c[6] = { (i & 1) != 0, NO, NO, (i & 2) != 0, (i & 4) != 0, (i & 8) != 0 };

        s_fs[i] = MakeFunction(lib, @"fs", c);
        if (!s_fs[i])
            return 0;
    }
    s_present = MakeCopyPipe(lib, MTLPixelFormatBGRA8Unorm, 1);
    s_stretch = MakeCopyPipe(lib, MTLPixelFormatRGBA8Unorm, SAMPLES);
    return s_present && s_stretch;
}

static void MakeSamplers(void)
{
    int i;

    for (i = 0; i < 48; i++) {
        MTLSamplerDescriptor *d = [MTLSamplerDescriptor new];

        d.sAddressMode = i & 1 ? MTLSamplerAddressModeClampToEdge : MTLSamplerAddressModeRepeat;
        d.tAddressMode = i & 2 ? MTLSamplerAddressModeClampToEdge : MTLSamplerAddressModeRepeat;
        d.minFilter = i & 4 ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
        d.magFilter = i & 8 ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
        d.mipFilter = i >> 4 == 0 ? MTLSamplerMipFilterNotMipmapped
                    : i >> 4 == 1 ? MTLSamplerMipFilterNearest : MTLSamplerMipFilterLinear;
        s_sampler[i] = [s_dev newSamplerStateWithDescriptor:d];
    }
}

static MTLBlendFactor BlendFactor(int f)
{
    static const MTLBlendFactor t[] = {
        [RDR_BF_ZERO] = MTLBlendFactorZero,
        [RDR_BF_ONE] = MTLBlendFactorOne,
        [RDR_BF_SRC_COLOR] = MTLBlendFactorSourceColor,
        [RDR_BF_INV_SRC_COLOR] = MTLBlendFactorOneMinusSourceColor,
        [RDR_BF_DST_COLOR] = MTLBlendFactorDestinationColor,
        [RDR_BF_INV_DST_COLOR] = MTLBlendFactorOneMinusDestinationColor,
        [RDR_BF_SRC_ALPHA] = MTLBlendFactorSourceAlpha,
        [RDR_BF_INV_SRC_ALPHA] = MTLBlendFactorOneMinusSourceAlpha,
        [RDR_BF_DST_ALPHA] = MTLBlendFactorDestinationAlpha,
        [RDR_BF_INV_DST_ALPHA] = MTLBlendFactorOneMinusDestinationAlpha,
        [RDR_BF_CONST] = MTLBlendFactorBlendColor,
        [RDR_BF_INV_CONST] = MTLBlendFactorOneMinusBlendColor,
        [RDR_BF_SRC1_ALPHA] = MTLBlendFactorSource1Alpha,
        [RDR_BF_INV_SRC1_ALPHA] = MTLBlendFactorOneMinusSource1Alpha,
    };

    return t[f];
}

static uint32_t Slot(uint64_t key)
{
    return (uint32_t)(key * 0x9e3779b97f4a7c15u >> 54);
}

static id<MTLRenderPipelineState> FindPipe(const RdrKey *k, const Target *t)
{
    static const MTLBlendOperation op[] = { MTLBlendOperationAdd, MTLBlendOperationSubtract,
                                            MTLBlendOperationReverseSubtract, MTLBlendOperationMin,
                                            MTLBlendOperationMax };
    int vs = VertexVariant(k), fs = PixelVariant(k), n;
    uint64_t key = 1 | (uint64_t)vs << 1 | (uint64_t)fs << 4 | (uint64_t)(k->write_rgb & 7) << 8 |
                   (uint64_t)(t->samples > 1) << 11 | (uint64_t)(t->depth != nil) << 12;
    uint32_t i;
    MTLRenderPipelineDescriptor *d;
    MTLRenderPipelineColorAttachmentDescriptor *c;
    NSError *err = nil;

    if (k->blend)
        key |= (uint64_t)1 << 13 | (uint64_t)k->blend_op << 14 | (uint64_t)k->blend_src << 17 |
               (uint64_t)k->blend_dst << 21;
    for (i = Slot(key), n = 0; s_pipe[i].key && n < 1024; i = (i + 1) & 1023, n++)
        if (s_pipe[i].key == key)
            return s_pipe[i].state;
    if (n == 1024)                                      /* (far more looks than the game has) */
        return nil;
    d = [MTLRenderPipelineDescriptor new];
    d.vertexFunction = k->textured ? s_vsTex[vs] : s_vs[vs];
    d.fragmentFunction = s_fs[fs];
    d.rasterSampleCount = (NSUInteger)t->samples;
    c = d.colorAttachments[0];
    c.pixelFormat = MTLPixelFormatRGBA8Unorm;
    c.writeMask = (k->write_rgb & 1 ? MTLColorWriteMaskRed : 0) | (k->write_rgb & 2 ? MTLColorWriteMaskGreen : 0) |
                  (k->write_rgb & 4 ? MTLColorWriteMaskBlue : 0);
    if (k->blend) {
        c.blendingEnabled = YES;
        c.rgbBlendOperation = op[k->blend_op < 5 ? k->blend_op : 0];
        c.sourceRGBBlendFactor = BlendFactor(k->blend_src);
        c.destinationRGBBlendFactor = BlendFactor(k->blend_dst);
        c.sourceAlphaBlendFactor = MTLBlendFactorZero;
        c.destinationAlphaBlendFactor = MTLBlendFactorOne;
    }
    if (t->depth) {
        d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
        d.stencilAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
    }
    s_pipe[i].state = [s_dev newRenderPipelineStateWithDescriptor:d error:&err];
    s_pipe[i].key = key;
    if (!s_pipe[i].state)
        NSLog(@"rdr_metal: %@", err);
    return s_pipe[i].state;
}

static id<MTLDepthStencilState> FindDepthState(const RdrKey *k)
{
    static const MTLCompareFunction cmp[8] = {
        MTLCompareFunctionNever, MTLCompareFunctionAlways, MTLCompareFunctionEqual, MTLCompareFunctionNotEqual,
        MTLCompareFunctionLess, MTLCompareFunctionLessEqual, MTLCompareFunctionGreater,
        MTLCompareFunctionGreaterEqual };
    static const MTLStencilOperation op[8] = {
        MTLStencilOperationKeep, MTLStencilOperationZero, MTLStencilOperationReplace, MTLStencilOperationInvert,
        MTLStencilOperationIncrementClamp, MTLStencilOperationDecrementClamp, MTLStencilOperationKeep,
        MTLStencilOperationKeep };
    uint64_t key = 1;
    uint32_t i;
    int n;
    MTLDepthStencilDescriptor *d;

    if (k->depth_test)
        key |= 2 | (uint64_t)(k->depth_func & 7) << 2 | (uint64_t)(k->depth_write != 0) << 5;
    if (k->stencil_test)
        key |= 64 | (uint64_t)(k->stencil_func & 7) << 7 | (uint64_t)(k->sfail & 7) << 10 |
               (uint64_t)(k->zfail & 7) << 13 | (uint64_t)(k->zpass & 7) << 16 | (uint64_t)k->stencil_mask << 19 |
               (uint64_t)k->write_stencil << 27;
    for (i = Slot(key), n = 0; s_depth[i].key && n < 1024; i = (i + 1) & 1023, n++)
        if (s_depth[i].key == key)
            return s_depth[i].state;
    if (n == 1024)
        return nil;
    d = [MTLDepthStencilDescriptor new];
    d.depthCompareFunction = k->depth_test ? cmp[k->depth_func & 7] : MTLCompareFunctionAlways;
    d.depthWriteEnabled = k->depth_test && k->depth_write;
    if (k->stencil_test) {
        MTLStencilDescriptor *s = [MTLStencilDescriptor new];

        s.stencilCompareFunction = cmp[k->stencil_func & 7];
        s.stencilFailureOperation = op[k->sfail & 7];
        s.depthFailureOperation = op[k->zfail & 7];
        s.depthStencilPassOperation = op[k->zpass & 7];
        s.readMask = k->stencil_mask;
        s.writeMask = k->write_stencil;
        d.frontFaceStencil = s;
        d.backFaceStencil = s;
    }
    s_depth[i].state = [s_dev newDepthStencilStateWithDescriptor:d];
    s_depth[i].key = key;
    return s_depth[i].state;
}

/* ---- start and end ---- */

/* w, h 0, 0: the screen's size and shape. */
static uint32_t NewTarget(int w, int h, int fixed, int depth)
{
    uint32_t i;
    Target *t;

    for (i = 0; i < s_ntarget; i++)
        if (!s_target[i].used)
            break;
    if (i == s_ntarget) {
        s_target = GrowObjects(s_target, s_ntarget, s_ntarget + 8, sizeof *s_target);
        s_ntarget += 8;
    }
    t = &s_target[i];
    t->used = 1;
    t->screen = !w || !h;
    t->w = t->screen ? s_viewW : (float)w;
    t->h = t->screen ? s_viewH : (float)h;
    t->fixed = fixed && !t->screen;
    t->has_depth = depth;
    t->samples = t->fixed ? 1 : SAMPLES;
    return i;
}

int rdr_init(void *window)
{
    @autoreleasepool {
        int i;

        s_dev = MTLCreateSystemDefaultDevice();
        if (!s_dev)
            return 0;
        s_queue = [s_dev newCommandQueue];
        if (!s_queue || !MakeFunctions()) {
            rdr_shutdown();
            return 0;
        }
        MakeSamplers();
        s_inflight = dispatch_semaphore_create(FRAMES);
        for (i = 0; i < FRAMES; i++) {
            Frame *f = &s_frame[i];

            f->ring = [s_dev newBufferWithLength:4u << 20 options:MTLResourceStorageModeShared];
            f->counts = [s_dev newBufferWithLength:MAX_QUERIES * 8 options:MTLResourceStorageModeShared];
            f->used = 0;
            f->nquery = 0;
        }
        s_slot = 0;
        s_cur = 0;
        s_sx = s_sy = 1;
        NewTarget(0, 0, 0, 1);
        s_layer = (__bridge CAMetalLayer *)window;
        if (s_layer) {
            s_layer.device = s_dev;
            s_layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
            s_layer.framebufferOnly = YES;
            s_layer.maximumDrawableCount = 3;
            rdr_set_vsync(s_vsync);
        }
        return 1;
    }
}

void rdr_shutdown(void)
{
    @autoreleasepool {
        uint32_t i;
        int k;

        if (s_enc)
            [s_enc endEncoding];
        s_enc = nil;
        if (s_upload)
            [s_upload commit];
        s_upload = nil;
        if (s_cb)
            [s_cb commit];                              /* a frame never ended */
        s_cb = nil;
        if (s_inflight) {                               /* until the GPU is done with all of them */
            for (k = 0; k < FRAMES; k++)
                dispatch_semaphore_wait(s_inflight, DISPATCH_TIME_FOREVER);
            for (k = 0; k < FRAMES; k++)
                dispatch_semaphore_signal(s_inflight);
        }
        s_inflight = nil;
        for (k = 0; k < FRAMES; k++) {
            s_frame[k].ring = nil;
            s_frame[k].counts = nil;
            s_frame[k].nquery = 0;
        }
        for (i = 0; i < s_ntex; i++)
            s_tex[i] = nil;
        free((void *)s_tex);
        free(s_texUsed);
        s_tex = NULL;
        s_texUsed = NULL;
        s_ntex = 0;
        for (i = 0; i < s_nmesh; i++)
            s_mesh[i].vtx = s_mesh[i].skin = s_mesh[i].idx = nil;
        free(s_mesh);
        s_mesh = NULL;
        s_nmesh = 0;
        for (i = 0; i < s_ntarget; i++)
            s_target[i].ms = s_target[i].color = s_target[i].depth = s_target[i].copy = nil;
        free(s_target);
        s_target = NULL;
        s_ntarget = 0;
        for (k = 0; k < 1024; k++) {
            s_pipe[k].state = nil;
            s_pipe[k].key = 0;
            s_depth[k].state = nil;
            s_depth[k].key = 0;
        }
        for (k = 0; k < 48; k++)
            s_sampler[k] = nil;
        for (k = 0; k < 16; k++)
            s_fs[k] = nil;
        for (k = 0; k < 5; k++)
            s_vs[k] = s_vsTex[k] = nil;
        s_present = s_stretch = nil;
        s_layer = nil;
        s_queue = nil;
        s_dev = nil;
        memset(&L, 0, sizeof L);
        memset(&B, 0, sizeof B);
    }
}

void rdr_set_vsync(int on)
{
    s_vsync = on;
#if !TARGET_OS_IPHONE                    /* there every picture waits for the display */
    if (s_layer)
        s_layer.displaySyncEnabled = on != 0;
#endif
}

/* ---- textures and meshes ---- */

static RdrTex NewTexSlot(void)
{
    uint32_t i;

    for (i = 1; i < s_ntex; i++)
        if (!s_texUsed[i])
            break;
    if (i >= s_ntex) {
        uint32_t n = s_ntex ? s_ntex * 2 : 256;
        uint8_t *used = calloc(n, 1);

        if (!used)
            abort();
        if (s_ntex)
            memcpy(used, s_texUsed, s_ntex);
        free(s_texUsed);
        s_texUsed = used;
        s_tex = (id<MTLTexture> __strong *)GrowObjects((void *)s_tex, s_ntex, n, sizeof *s_tex);
        i = s_ntex ? s_ntex : 1;
        s_ntex = n;
    }
    s_texUsed[i] = 1;
    return i;
}

static NSUInteger LevelSize(NSUInteger size, int level)
{
    return size >> level > 1 ? size >> level : 1;
}

RdrTex rdr_tex_new(int w, int h, int levels, const uint32_t *const *level)
{
    @autoreleasepool {
        MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                     width:(NSUInteger)w
                                                                                    height:(NSUInteger)h
                                                                                 mipmapped:NO];
        id<MTLTexture> t;
        RdrTex r;
        int l, max = 1;

        while (LevelSize((NSUInteger)w, max - 1) > 1 || LevelSize((NSUInteger)h, max - 1) > 1)
            max++;
        if (levels > max)
            levels = max;
        d.mipmapLevelCount = (NSUInteger)levels;
        d.usage = MTLTextureUsageShaderRead;
#if TARGET_OS_SIMULATOR                 /* its textures are the GPU's alone: filled as rdr_tex_update does */
        d.storageMode = MTLStorageModePrivate;
        t = [s_dev newTextureWithDescriptor:d];
        if (!t)
            return 0;
        r = NewTexSlot();
        s_tex[r] = t;
        for (l = 0; l < levels; l++)
            rdr_tex_update(r, l, level[l]);
        return r;
#endif
        t = [s_dev newTextureWithDescriptor:d];
        if (!t)
            return 0;
        for (l = 0; l < levels; l++) {
            NSUInteger lw = LevelSize((NSUInteger)w, l), lh = LevelSize((NSUInteger)h, l);

            [t replaceRegion:MTLRegionMake2D(0, 0, lw, lh) mipmapLevel:(NSUInteger)l withBytes:level[l]
                 bytesPerRow:lw * 4];
        }
        r = NewTexSlot();
        s_tex[r] = t;
        return r;
    }
}

/* Through a buffer and the GPU, ahead of this frame: frames in flight still read the old texels. */
void rdr_tex_update(RdrTex tex, int level, const uint32_t *rgba)
{
    @autoreleasepool {
        id<MTLTexture> t = tex && tex < s_ntex ? s_tex[tex] : nil;
        id<MTLBuffer> buf;
        id<MTLBlitCommandEncoder> e;
        NSUInteger w, h;

        if (!t || (NSUInteger)level >= t.mipmapLevelCount)
            return;
        w = LevelSize(t.width, level);
        h = LevelSize(t.height, level);
        buf = [s_dev newBufferWithBytes:rgba length:w * h * 4 options:MTLResourceStorageModeShared];
        if (!s_upload)
            s_upload = [s_queue commandBuffer];
        e = [s_upload blitCommandEncoder];
        [e copyFromBuffer:buf sourceOffset:0 sourceBytesPerRow:w * 4 sourceBytesPerImage:w * h * 4
               sourceSize:MTLSizeMake(w, h, 1) toTexture:t destinationSlice:0 destinationLevel:(NSUInteger)level
        destinationOrigin:MTLOriginMake(0, 0, 0)];
        [e endEncoding];
    }
}

void rdr_tex_free(RdrTex tex)
{
    if (tex && tex < s_ntex) {
        if (B.tex == s_tex[tex])
            B.tex = nil;
        s_tex[tex] = nil;                               /* command buffers keep what they use */
        s_texUsed[tex] = 0;
    }
}

RdrBuf rdr_mesh_new(const GfxVtx *v, const GfxSkin *skin, uint32_t nv, const uint32_t *idx, uint32_t nidx)
{
    @autoreleasepool {
        uint32_t i;
        Mesh *m;

        if (!nv || !nidx)
            return 0;
        for (i = 1; i < s_nmesh; i++)
            if (!s_mesh[i].used)
                break;
        if (i >= s_nmesh) {
            uint32_t n = s_nmesh ? s_nmesh * 2 : 1024;

            s_mesh = GrowObjects(s_mesh, s_nmesh, n, sizeof *s_mesh);
            i = s_nmesh ? s_nmesh : 1;
            s_nmesh = n;
        }
        m = &s_mesh[i];
        m->vtx = [s_dev newBufferWithBytes:v length:nv * sizeof *v options:MTLResourceStorageModeShared];
        m->idx = [s_dev newBufferWithBytes:idx length:nidx * sizeof *idx options:MTLResourceStorageModeShared];
        m->skin = skin ? [s_dev newBufferWithBytes:skin length:nv * sizeof *skin
                                           options:MTLResourceStorageModeShared] : nil;
        m->nidx = nidx;
        if (!m->vtx || !m->idx)
            return 0;
        m->used = 1;
        return i;
    }
}

void rdr_mesh_free(RdrBuf b)
{
    if (b && b < s_nmesh) {
        if (B.vtx == s_mesh[b].vtx)
            B.vtx = nil;
        s_mesh[b].vtx = s_mesh[b].skin = s_mesh[b].idx = nil;
        s_mesh[b].used = 0;
    }
}

/* ---- targets and passes ---- */

RdrTarget rdr_target_new(int w, int h, int fixed, int depth)
{
    return NewTarget(w, h, fixed != 0, depth != 0);
}

/* A texture to draw into, of t's real size. */
static id<MTLTexture> MakeSurface(const Target *t, MTLPixelFormat format, int samples, int sampled)
{
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                                                 width:(NSUInteger)t->real_w
                                                                                height:(NSUInteger)t->real_h
                                                                             mipmapped:NO];

    if (samples > 1) {
        d.textureType = MTLTextureType2DMultisample;
        d.sampleCount = (NSUInteger)samples;
    }
    d.usage = MTLTextureUsageRenderTarget | (sampled ? MTLTextureUsageShaderRead : 0);
    d.storageMode = MTLStorageModePrivate;
    return [s_dev newTextureWithDescriptor:d];
}

/* Ends the open pass, its colour resolved in the same go: a second pass for that would read all the samples back.
   last: the picture is done, and the next one clears; only the resolved colour is kept. */
static void EndPass(int last)
{
    Target *t;

    if (!s_enc)
        return;
    t = &s_target[s_encTarget];
    if (t->ms)
        [s_enc setColorStoreAction:last ? MTLStoreActionMultisampleResolve : MTLStoreActionStoreAndMultisampleResolve
                           atIndex:0];
    if (t->depth) {
        [s_enc setDepthStoreAction:last ? MTLStoreActionDontCare : MTLStoreActionStore];
        [s_enc setStencilStoreAction:last ? MTLStoreActionDontCare : MTLStoreActionStore];
    }
    [s_enc endEncoding];
    s_enc = nil;
}

/* t's picture, in its old surfaces, stretched over its new ones. */
static void KeepPicture(const Target *t, id<MTLTexture> old)
{
    MTLRenderPassDescriptor *p;
    id<MTLRenderCommandEncoder> e;

    EndPass(0);
    p = [MTLRenderPassDescriptor renderPassDescriptor];
    p.colorAttachments[0].texture = t->ms;
    p.colorAttachments[0].resolveTexture = t->color;
    p.colorAttachments[0].loadAction = MTLLoadActionDontCare;
    p.colorAttachments[0].storeAction = MTLStoreActionStoreAndMultisampleResolve;
    e = [s_cb renderCommandEncoderWithDescriptor:p];
    [e setRenderPipelineState:s_stretch];
    [e setFragmentTexture:old atIndex:0];
    [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    [e endEncoding];
}

/* Makes t's surfaces for the screen's present scale when it has none of that size. A target of the
   game's keeps its picture, since the game may never draw it again; the screen is cleared anyway. */
static void FitTarget(Target *t)
{
    int w = (int)t->w, h = (int)t->h;                   /* (fixed ones are made once) */
    id<MTLTexture> old = t->color;

    if (t->screen) {
        w = s_screenW;
        h = s_screenH;
    } else if (!t->fixed) {
        w = (int)(t->w * s_sx + 0.5f);
        h = (int)(t->h * s_sy + 0.5f);
    }
    w = w < 1 ? 1 : w > MAX_SIZE ? MAX_SIZE : w;
    h = h < 1 ? 1 : h > MAX_SIZE ? MAX_SIZE : h;
    if (old && w == t->real_w && h == t->real_h)
        return;
    t->real_w = w;
    t->real_h = h;
    t->color = MakeSurface(t, MTLPixelFormatRGBA8Unorm, 1, 1);
    t->ms = t->samples > 1 ? MakeSurface(t, MTLPixelFormatRGBA8Unorm, t->samples, 0) : nil;
    t->depth = t->has_depth ? MakeSurface(t, MTLPixelFormatDepth32Float_Stencil8, t->samples, 0) : nil;
    t->copy = nil;
    if (!old) {
        t->clear = GFX_CLEAR_COLOR;
        memset(t->clear_rgb, 0, sizeof t->clear_rgb);
    } else if (t != &s_target[0] && !(t->clear & GFX_CLEAR_COLOR)) {
        KeepPicture(t, old);
    }
    if (t->tex)
        s_tex[t->tex] = t->color;
    t->clear |= GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH;
    t->clear_depth = 0;
    t->clear_stencil = 0;
}

static void BeginPass(RdrTarget target)
{
    Target *t = &s_target[target];
    MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor renderPassDescriptor];
    MTLRenderPassColorAttachmentDescriptor *c = p.colorAttachments[0];

    FitTarget(t);
    c.texture = t->ms ? t->ms : t->color;
    if (t->ms)
        c.resolveTexture = t->color;
    c.loadAction = t->clear & GFX_CLEAR_COLOR ? MTLLoadActionClear : MTLLoadActionLoad;
    c.clearColor = MTLClearColorMake(t->clear_rgb[0], t->clear_rgb[1], t->clear_rgb[2], 1);
    c.storeAction = t->ms ? MTLStoreActionUnknown : MTLStoreActionStore;    /* decided when it ends */
    if (t->depth) {
        p.depthAttachment.texture = t->depth;
        p.depthAttachment.loadAction = t->clear & GFX_CLEAR_DEPTH ? MTLLoadActionClear : MTLLoadActionLoad;
        p.depthAttachment.clearDepth = t->clear_depth;
        p.depthAttachment.storeAction = MTLStoreActionUnknown;
        p.stencilAttachment.texture = t->depth;
        p.stencilAttachment.loadAction = t->clear & GFX_CLEAR_STENCIL ? MTLLoadActionClear : MTLLoadActionLoad;
        p.stencilAttachment.clearStencil = (uint32_t)t->clear_stencil;
        p.stencilAttachment.storeAction = MTLStoreActionUnknown;
    }
    p.visibilityResultBuffer = s_frame[s_slot].counts;
    t->clear = 0;
    s_enc = [s_cb renderCommandEncoderWithDescriptor:p];
    s_encTarget = target;
    [s_enc setDepthClipMode:MTLDepthClipModeClamp];     /* the near plane is a clip distance */
    [s_enc setFrontFacingWinding:MTLWindingClockwise];
    [s_enc setViewport:(MTLViewport){ 0, 0, t->real_w, t->real_h, 0, 1 }];
    memset(&B, 0, sizeof B);
    B.cull = B.ref = B.scissor[0] = -1;
}

void rdr_set_target(RdrTarget t)
{
    if (!s_cb || t >= s_ntarget || t == s_cur)
        return;
    @autoreleasepool {
        EndPass(0);
        s_cur = t;
        FitTarget(&s_target[t]);
    }
}

void rdr_target_free(RdrTarget h)
{
    @autoreleasepool {
        Target *t;

        if (!h || h >= s_ntarget || !s_target[h].used)
            return;
        if (s_enc && s_encTarget == h)
            EndPass(0);
        if (s_cur == h)
            s_cur = 0;
        t = &s_target[h];
        if (t->tex)
            rdr_tex_free(t->tex);
        t->ms = t->color = t->depth = t->copy = nil;
        memset((void *)t, 0, sizeof *t);
    }
}

RdrTex rdr_target_tex(RdrTarget h)
{
    @autoreleasepool {
        Target *t;

        if (!s_cb || h >= s_ntarget || !s_target[h].used)
            return 0;
        t = &s_target[h];
        FitTarget(t);
        if (s_enc && s_encTarget == h)
            EndPass(0);
        if (t->clear & GFX_CLEAR_COLOR) {               /* a pass only to clear it */
            EndPass(0);
            BeginPass(h);
            EndPass(0);
        }
        if (!t->tex)
            t->tex = NewTexSlot();
        if (h == s_cur) {                               /* it is about to be drawn to as well */
            id<MTLBlitCommandEncoder> e;

            EndPass(0);
            if (!t->copy)
                t->copy = MakeSurface(t, MTLPixelFormatRGBA8Unorm, 1, 1);
            e = [s_cb blitCommandEncoder];
            [e copyFromTexture:t->color sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                    sourceSize:MTLSizeMake((NSUInteger)t->real_w, (NSUInteger)t->real_h, 1) toTexture:t->copy
              destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0, 0, 0)];
            [e endEncoding];
            s_tex[t->tex] = t->copy;
        } else {
            s_tex[t->tex] = t->color;
        }
        return t->tex;
    }
}

/* ---- the frame ---- */

/* Hands out the answers of the frames the GPU has finished. */
static void DeliverQueries(void)
{
    int i, q;

    for (i = 0; i < FRAMES; i++) {
        Frame *f = &s_frame[i];
        const uint64_t *count;

        if (!f->nquery || !atomic_load(&f->done))
            continue;
        count = [f->counts contents];
        for (q = 0; q < f->nquery; q++) {
            float share = f->query[q].total > 0 ? (float)count[q] / f->query[q].total : 0;

            *f->query[q].result = share < 1 ? share : 1;
        }
        f->nquery = 0;
    }
}

/* The screen's size in pixels: the window's, what it was while that cannot be seen, or RR_SCALE times
   the view's without a window. */
static void ScreenSize(int win_w, int win_h)
{
    if (s_seen) {
        s_screenW = win_w;
        s_screenH = win_h;
    } else if (!s_layer || !s_target[0].color) {
        const char *e = s_layer ? NULL : getenv("RR_SCALE");
        float k = e ? (float)atof(e) : 1.0f;

        k = k >= 0.25f && k <= 16.0f ? k : 1.0f;
        s_screenW = (int)(s_viewW * k + 0.5f);
        s_screenH = (int)(s_viewH * k + 0.5f);
    }
    s_screenW = s_screenW < 1 ? 1 : s_screenW > MAX_SIZE ? MAX_SIZE : s_screenW;
    s_screenH = s_screenH < 1 ? 1 : s_screenH > MAX_SIZE ? MAX_SIZE : s_screenH;
}

/* Metal never takes back what a target holds. */
uint32_t rdr_target_losses(void)
{
    return 0;
}

int rdr_frame_begin(int win_w, int win_h, float view_w, float view_h)
{
    if (!s_dev || s_cb || !(view_w > 0) || !(view_h > 0))
        return 0;
    @autoreleasepool {
        dispatch_semaphore_t sem = s_inflight;
        Target *t = &s_target[0];
        Frame *f;
        uint32_t i;

        dispatch_semaphore_wait(s_inflight, DISPATCH_TIME_FOREVER);
        DeliverQueries();
        s_slot = (s_slot + 1) % FRAMES;
        f = &s_frame[s_slot];
        f->used = 0;
        f->nquery = 0;
        atomic_store(&f->done, 0);
        s_cb = [s_queue commandBuffer];
        [s_cb addCompletedHandler:^(id<MTLCommandBuffer> b) {
            (void)b;
            atomic_store(&f->done, 1);
            dispatch_semaphore_signal(sem);
        }];
        s_seen = s_layer && win_w > 0 && win_h > 0;
        s_viewW = view_w;
        s_viewH = view_h;
        ScreenSize(win_w, win_h);
        s_sx = (float)s_screenW / view_w;
        s_sy = (float)s_screenH / view_h;
        for (i = 0; i < s_ntarget; i++)
            if (s_target[i].screen) {
                s_target[i].w = view_w;
                s_target[i].h = view_h;
            }
        s_cur = 0;
        FitTarget(t);
        t->clear = GFX_CLEAR_COLOR | GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH;
        memset(t->clear_rgb, 0, sizeof t->clear_rgb);
        t->clear_depth = 0;
        t->clear_stencil = 0;
        L.u = NULL;
        L.bones_buf = nil;
        return 1;
    }
}

/* Copies size bytes into the frame's buffer; where they are is *buf and the result. */
static size_t Stream(const void *p, size_t size, __unsafe_unretained id<MTLBuffer> *buf)
{
    Frame *f = &s_frame[s_slot];
    size_t at = (f->used + 255) & ~(size_t)255;         /* what constant buffers want on every GPU */

    if (at + size > f->ring.length) {
        /* a larger one: the command buffer keeps the old one for what it has */
        f->ring = [s_dev newBufferWithLength:f->ring.length * 2 + size options:MTLResourceStorageModeShared];
        at = 0;
        L.u = NULL;
        L.bones_buf = nil;
    }
    memcpy((char *)f->ring.contents + at, p, size);
    f->used = at + size;
    *buf = f->ring;
    return at;
}

/* A rectangle of game pixels as the target's own: the edges are rounded, so neighbours meet. An edge
   within the target's last game pixel, which may be a part of one, is the target's edge. */
static MTLScissorRect RealRect(const Target *t, const int r[4])
{
    float sx = (float)t->real_w / t->w, sy = (float)t->real_h / t->h;
    float right = (float)(r[0] + r[2]), bottom = (float)(r[1] + r[3]);
    int x0 = (int)((float)r[0] * sx + 0.5f), y0 = (int)((float)r[1] * sy + 0.5f);
    int x1 = right > t->w - 1 ? t->real_w : (int)(right * sx + 0.5f);
    int y1 = bottom > t->h - 1 ? t->real_h : (int)(bottom * sy + 0.5f);

    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > t->real_w ? t->real_w : x1;
    y1 = y1 > t->real_h ? t->real_h : y1;
    return (MTLScissorRect){ (NSUInteger)x0, (NSUInteger)y0, x1 > x0 ? (NSUInteger)(x1 - x0) : 0,
                             y1 > y0 ? (NSUInteger)(y1 - y0) : 0 };
}

static void SetVertexBuffer(id<MTLBuffer> buf, size_t at)
{
    if (B.vtx != buf)
        [s_enc setVertexBuffer:buf offset:at atIndex:BUF_VTX];
    else if (B.vtx_at != at)
        [s_enc setVertexBufferOffset:at atIndex:BUF_VTX];
    B.vtx = buf;
    B.vtx_at = at;
}

static void SetUniforms(const RdrUniforms *u)
{
    if (L.u != u) {
        L.at = Stream(u, sizeof *u, &L.buf);
        L.u = u;
    }
    if (B.uniforms != L.buf) {
        [s_enc setVertexBuffer:L.buf offset:L.at atIndex:BUF_UNIFORMS];
        [s_enc setFragmentBuffer:L.buf offset:L.at atIndex:BUF_UNIFORMS];
    } else if (B.uniforms_at != L.at) {
        [s_enc setVertexBufferOffset:L.at atIndex:BUF_UNIFORMS];
        [s_enc setFragmentBufferOffset:L.at atIndex:BUF_UNIFORMS];
    }
    B.uniforms = L.buf;
    B.uniforms_at = L.at;
}

static void SetBones(const float (*bones)[16], id<MTLBuffer> skin)
{
    if (!L.bones_buf || memcmp(L.bones, bones, sizeof L.bones)) {
        L.bones_at = Stream(bones, sizeof L.bones, &L.bones_buf);
        memcpy(L.bones, bones, sizeof L.bones);
    }
    [s_enc setVertexBuffer:L.bones_buf offset:L.bones_at atIndex:BUF_BONES];
    [s_enc setVertexBuffer:skin offset:0 atIndex:BUF_SKIN];
}

void rdr_draw(const RdrDraw *d)
{
    @autoreleasepool {
        const RdrKey *k = &d->key;
        const Mesh *m = NULL;
        Target *t;
        id<MTLRenderPipelineState> pipe;
        id<MTLDepthStencilState> depth;
        MTLScissorRect sc;
        MTLCullMode cull;
        __unsafe_unretained id<MTLBuffer> vb = nil, ib = nil;
        size_t at = 0;
        NSUInteger n;

        if (!s_cb || !d->u)
            return;
        if (d->vbuf) {
            if (d->vbuf >= s_nmesh || !s_mesh[d->vbuf].used)
                return;
            m = &s_mesh[d->vbuf];
            if (k->skinned && (!m->skin || !d->bones))
                return;
        } else if (!d->nidx || !d->nv || k->skinned) {
            return;
        }
        if (k->textured && (!d->tex || d->tex >= s_ntex || !s_tex[d->tex]))
            return;
        if (!s_enc)
            BeginPass(s_cur);
        t = &s_target[s_cur];
        sc = RealRect(t, d->scissor);
        if (!sc.width || !sc.height)
            return;
        pipe = FindPipe(k, t);
        depth = FindDepthState(k);
        if (!pipe || !depth)
            return;

        if (B.pipe != pipe) {
            [s_enc setRenderPipelineState:pipe];
            B.pipe = pipe;
        }
        if (t->depth && B.depth != depth) {
            [s_enc setDepthStencilState:depth];
            B.depth = depth;
        }
        if (k->stencil_test && B.ref != d->stencil_ref) {
            [s_enc setStencilReferenceValue:d->stencil_ref];
            B.ref = d->stencil_ref;
        }
        cull = k->cull == 1 ? MTLCullModeFront : k->cull == 2 ? MTLCullModeBack : MTLCullModeNone;
        if (B.cull != (int)cull) {
            [s_enc setCullMode:cull];
            B.cull = (int)cull;
        }
        if (memcmp(B.scissor, d->scissor, sizeof B.scissor)) {
            [s_enc setScissorRect:sc];
            memcpy(B.scissor, d->scissor, sizeof B.scissor);
        }
        if (k->blend && memcmp(B.blend, d->blend_const, sizeof B.blend)) {
            [s_enc setBlendColorRed:d->blend_const[0] green:d->blend_const[1] blue:d->blend_const[2]
                              alpha:d->blend_const[3]];
            memcpy(B.blend, d->blend_const, sizeof B.blend);
        }
        if (k->textured) {
            id<MTLTexture> tex = s_tex[d->tex];
            int i = (d->samp.clamp_u != 0) | (d->samp.clamp_v != 0) << 1 | (d->samp.min_linear != 0) << 2 |
                    (d->samp.mag_linear != 0) << 3 | (d->samp.mip < 3 ? d->samp.mip : 2) << 4;

            if (B.tex != tex) {
                [s_enc setFragmentTexture:tex atIndex:0];
                B.tex = tex;
            }
            if (B.samp != s_sampler[i]) {
                [s_enc setFragmentSamplerState:s_sampler[i] atIndex:0];
                B.samp = s_sampler[i];
            }
        }
        if (!B.has_key || memcmp(&B.key, k, sizeof *k)) {
            [s_enc setVertexBytes:k length:sizeof *k atIndex:BUF_KEY];
            [s_enc setFragmentBytes:k length:sizeof *k atIndex:BUF_KEY];
            B.key = *k;
            B.has_key = 1;
        }
        SetUniforms(d->u);
        if (m) {
            if (k->skinned)
                SetBones(d->bones, m->skin);
            SetVertexBuffer(m->vtx, 0);
            ib = m->idx;
            n = m->nidx;
        } else {
            at = Stream(d->v, d->nv * sizeof *d->v, &vb);
            SetVertexBuffer(vb, at);                    /* bound before a larger buffer may replace it */
            at = Stream(d->idx, d->nidx * sizeof *d->idx, &ib);
            n = d->nidx;
        }
        [s_enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32
                         indexBuffer:ib indexBufferOffset:at];
    }
}

/* A rectangle of the current target in one colour at one depth, for clears and visibility. */
static void DrawRect(RdrKey *k, float x0, float y0, float x1, float y1, float depth, const float rgb[3], int ref,
                     const int scissor[4])
{
    static const uint32_t order[6] = { 0, 1, 2, 2, 1, 3 };
    const Target *t = &s_target[s_cur];
    GfxVtx v[4];
    RdrUniforms u;
    RdrDraw d;
    int i;

    memset(v, 0, sizeof v);
    memset(&u, 0, sizeof u);
    memset(&d, 0, sizeof d);
    for (i = 0; i < 4; i++) {
        v[i].x = i & 1 ? x1 : x0;
        v[i].y = i & 2 ? y1 : y0;
        v[i].z = depth;
        v[i].nz = -1;
    }
    k->prim = 2;
    k->is2d = 1;
    k->smooth = 1;
    u.viewport[0] = 2.0f / t->w;
    u.viewport[1] = -2.0f / t->h;
    u.viewport[2] = -1;
    u.viewport[3] = 1;
    u.depth[2] = 1;
    memcpy(u.mat_ambient, rgb, 3 * sizeof(float));
    u.mat_ambient[3] = 1;
    u.misc[1] = u.misc[2] = u.misc[3] = 1;
    d.key = *k;
    d.u = &u;
    d.stencil_ref = (uint8_t)ref;
    memcpy(d.scissor, scissor, sizeof d.scissor);
    d.v = v;
    d.nv = 4;
    d.idx = order;
    d.nidx = 6;
    L.u = NULL;                                         /* u is a local: its address says nothing */
    rdr_draw(&d);
    L.u = NULL;
}

void rdr_clear(int flags, const float rgb[3], int stencil, float depth, const int scissor[4])
{
    Target *t;
    RdrKey k;

    if (!s_cb)
        return;
    t = &s_target[s_cur];
    if (!t->has_depth)
        flags &= GFX_CLEAR_COLOR;
    if (!flags)
        return;
    if (!s_enc && scissor[0] <= 0 && scissor[1] <= 0 && (float)(scissor[0] + scissor[2]) > t->w - 1 &&
        (float)(scissor[1] + scissor[3]) > t->h - 1) {
        t->clear |= flags;                              /* the next pass starts with it */
        if (flags & GFX_CLEAR_COLOR)
            memcpy(t->clear_rgb, rgb, sizeof t->clear_rgb);
        if (flags & GFX_CLEAR_STENCIL)
            t->clear_stencil = stencil;
        if (flags & GFX_CLEAR_DEPTH)
            t->clear_depth = depth;
        return;
    }
    memset(&k, 0, sizeof k);
    if (flags & GFX_CLEAR_COLOR)
        k.write_rgb = 7;
    if (flags & GFX_CLEAR_DEPTH) {
        k.depth_test = k.depth_write = 1;
        k.depth_func = GFX_ALWAYS;
    }
    if (flags & GFX_CLEAR_STENCIL) {
        k.stencil_test = 1;
        k.stencil_func = GFX_ALWAYS;
        k.stencil_mask = k.write_stencil = 255;
        k.sfail = k.zfail = k.zpass = GFX_REPLACE;
    }
    DrawRect(&k, 0, 0, t->w, t->h, depth, rgb, stencil, scissor);
}

void rdr_visibility(float x, float y, float size, float depth, float *result)
{
    static const float black[3];
    Frame *f = &s_frame[s_slot];
    Target *t;
    RdrKey k;
    int all[4], q;

    if (!s_cb || f->nquery == MAX_QUERIES)
        return;
    t = &s_target[s_cur];
    if (!t->has_depth) {                                /* nothing there can hide it */
        *result = 1;
        return;
    }
    @autoreleasepool {
        if (!s_enc)
            BeginPass(s_cur);
        all[0] = all[1] = 0;
        all[2] = (int)ceilf(t->w);
        all[3] = (int)ceilf(t->h);
        q = f->nquery++;
        ((uint64_t *)[f->counts contents])[q] = 0;
        f->query[q].result = result;
        f->query[q].total = size * (float)t->real_w / t->w * size * (float)t->real_h / t->h *
                            (float)t->samples;
        memset(&k, 0, sizeof k);
        k.depth_test = 1;
        k.depth_func = GFX_GEQUAL;
        [s_enc setVisibilityResultMode:MTLVisibilityResultModeCounting offset:(NSUInteger)q * 8];
        DrawRect(&k, x - size * 0.5f, y - size * 0.5f, x + size * 0.5f, y + size * 0.5f, depth, black, 0, all);
        [s_enc setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
    }
}

/* The screen into the window's next drawable, all of it: pixel for pixel, or stretched in the one frame
   during which the window changed. */
static void Present(void)
{
    id<CAMetalDrawable> dr = [s_layer nextDrawable];
    MTLRenderPassDescriptor *p;
    id<MTLRenderCommandEncoder> e;

    if (!dr)
        return;
    p = [MTLRenderPassDescriptor renderPassDescriptor];
    p.colorAttachments[0].texture = dr.texture;
    p.colorAttachments[0].loadAction = MTLLoadActionDontCare;
    p.colorAttachments[0].storeAction = MTLStoreActionStore;
    e = [s_cb renderCommandEncoderWithDescriptor:p];
    [e setRenderPipelineState:s_present];
    [e setFragmentTexture:s_target[0].color atIndex:0];
    [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    [e endEncoding];
    [s_cb presentDrawable:dr];
}

void rdr_frame_end(void)
{
    if (!s_cb)
        return;
    @autoreleasepool {
        Target *t = &s_target[0];

        EndPass(s_enc && s_encTarget == 0);
        if (t->clear & GFX_CLEAR_COLOR) {
            BeginPass(0);
            EndPass(1);
        }
        s_cur = 0;
        if (s_seen)
            Present();
        if (s_upload)
            [s_upload commit];                          /* goes before the frame that uses it */
        s_upload = nil;
        [s_cb commit];
        s_cb = nil;
    }
}

uint32_t *rdr_read_frame(int *w, int *h)
{
    *w = *h = 0;
    if (!s_dev || s_cb || !s_target || !s_target[0].color)
        return NULL;
    @autoreleasepool {
        const Target *t = &s_target[0];
        NSUInteger tw = (NSUInteger)t->real_w, th = (NSUInteger)t->real_h;
        id<MTLBuffer> buf = [s_dev newBufferWithLength:tw * th * 4 options:MTLResourceStorageModeShared];
        id<MTLCommandBuffer> cb = [s_queue commandBuffer];
        id<MTLBlitCommandEncoder> e;
        uint32_t *out = buf ? malloc(tw * th * 4) : NULL;

        if (!out)
            return NULL;
        e = [cb blitCommandEncoder];
        [e copyFromTexture:t->color sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
                sourceSize:MTLSizeMake(tw, th, 1) toBuffer:buf destinationOffset:0 destinationBytesPerRow:tw * 4
            destinationBytesPerImage:tw * th * 4];
        [e endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
        if (cb.status != MTLCommandBufferStatusCompleted) {
            free(out);
            return NULL;
        }
        memcpy(out, buf.contents, tw * th * 4);
        *w = (int)tw;
        *h = (int)th;
        return out;
    }
}

# The drawing pipeline

What a renderer (`platform/render/<api>/`) computes for every vertex and pixel. `gfx_exec.c` runs the
game's lists, `gfx_tick.c` gives each renderer the same reduced draws (`rdr.h`); this file defines what the
shaders do with `RdrKey` and `RdrUniforms`. The equations are the original hardware's, on floats
instead of bytes.

Notation: `clamp01(x)` limits to 0..1. Colours are 0..1 floats. `v * M` is a row vector times a matrix whose
rows are `M[0..3]`:

    v * M = v.x*M[0] + v.y*M[1] + v.z*M[2] + v.w*M[3]

(In MSL and GLSL a matrix whose *columns* are filled with the four rows gives this as `M * v`. In HLSL
declare it `row_major` and write `mul(v, M)`.)

## What reaches a renderer

- `key.prim` is always 2 (triangle lists). Strips, fans, sprites, points and lines have been expanded;
  points and lines are rectangles one game pixel wide, so no API's point or line rules matter.
- Streamed draws come with `v`, `nv`, `idx`, `nidx`; meshes with `vbuf` and `idx == NULL` (draw all of
  the buffer's own indices). `v`, `idx`, `u` and `bones` are only valid during the call: copy them.
- `bones` is always the same pointer: what is behind it may differ at every draw.
- `u` with the same pointer as the previous draw of the frame has the same contents.
- Vertex: `GfxVtx`, 36 bytes: float3 position at 0, float3 normal at 12, float2 uv at 24, colour at 32 as
  four normalised bytes, red first. `GfxSkin`, 8 bytes, second stream: four bone numbers (integers), four
  weights (normalised bytes: weight / 255).
- `viewport` is always the whole target: the game's viewport is folded into `proj`, because the original
  does not clip to it (only the scissor cuts). `scissor` is x, y, w, h in the target's game pixels, never
  empty and inside the target. Scale it by the target's real size over its game size and round the
  *edges* (x and x + w), so that neighbours meet.
- `blend_const` rgb is the blend constant. `stencil_ref` is 0..255.

## Vertex stage

### 2D (`is2d`)

    pos.x = x * viewport[0] + viewport[2]          scale and offset: the anchor and the view are in them
    pos.y = y * viewport[1] + viewport[3]
    pos.z = z * depth[2] + depth[3]                0..65535 to 0..1
    pos.w = 1
    colour0 = vflags & GFX_V_COLOR ? vertex colour : mat_ambient
    colour1 = 0
    uv = (u, v)                                    texels, NOT divided yet

No lighting, fog, texture matrix, scale or offset. A *textured* 2D vertex carries in its normal the texels its
rectangle may read, so that at more than the original's resolution a linear filter does not pull in the
neighbouring picture of a sheet:

(In whole and half texels, so the packing is exact.)

    if (nz < 0)  lim = (-1e6, -1e6, 1e6, 1e6)      no limit
    else         a = floor(nz / 4096)
                 lim = (nx, ny, nx + a * 0.25, ny + (nz - a * 4096) * 0.25)

`lim` is the same for all vertices of a rectangle (pass it flat, or interpolated). In the pixel stage:

    st = clamp(uv, lim.xy, lim.zw) * tex_size.zw

### 3D

    if skinned:  p = sum over i of weight[i] * ((x, y, z, 1) * bones[bone[i]]).xyz
                 n = sum over i of weight[i] * ((nx, ny, nz, 0) * bones[bone[i]]).xyz
    else         p = (x, y, z),  n = (nx, ny, nz)
    W = (p, 1) * world          world position
    V = W * view                view position; the viewer looks along -z
    C = V * proj                original clip space: -w <= z <= w
    pos.xy = C.xy,  pos.w = C.w
    pos.z  = C.z * depth[0] + C.w * depth[1]

`pos` is in the clip space of `rdr.h`: y up, z/w = 1 at the near plane and 0 at the far one. An API whose y
points down negates `pos.y`.

- **Clipping**: clip against the near plane only, `C.z + C.w >= 0`, with a clip distance (or `C.w > 0`
  handling by the API where there is none), and turn the API's own depth *clipping* off in favour of depth
  *clamping* (Metal `MTLDepthClipModeClamp`, Vulkan `depthClampEnable`, D3D `DepthClipEnable = FALSE`).
  Things past the far plane are drawn at depth 0, as the original does. For 2D the clip distance is 1.
- **Same mesh, same position**: the game draws a mesh twice and expects the second pass to pass
  GEQUAL. Mark the position `invariant` (MSL `[[position, invariant]]` with `preserveInvariance`, GLSL
  `invariant gl_Position`, HLSL `precise`) in every variant.

Normal: `N = normalize((n, 0) * world)`; when its length is 0, `N = (0, 0, 1)`. Without
`GFX_V_NORMAL`, n is (0, 0, 0).

### Colour without lighting

    colour0 = vflags & GFX_V_COLOR ? vertex colour : mat_ambient       (rgba)
    colour1 = 0

### Lighting (`key.lighting`)

`key.color_material` holds GFX_CM_* bits (already 0 when the vertices have no colour):

    ma = color_material & AMBIENT  ? vertex colour (rgba) : mat_ambient (rgba)
    md = color_material & DIFFUSE  ? vertex colour.rgb : mat_diffuse.rgb
    ms = color_material & SPECULAR ? vertex colour.rgb : mat_specular.rgb
    power = mat_specular.w

    sum0.rgb = mat_emissive.rgb + scene_ambient.rgb * ma.rgb
    sum0.a   = scene_ambient.a * ma.a
    sum1.rgb = 0

    lpow(x) = power <= 0 ? 1 : pow(max(x, 0), power)

    for each light with diffuse.w != 0:
        type = pos.w, comp = ambient.w
        if type == DIRECTIONAL:  L = pos.xyz (already unit length),  scale = 1
        else:
            L = pos.xyz - W.xyz,  d = length(L),  L = L / d
            scale = clamp01(1 / (att[0] + att[1] * d + att[2] * d * d))
            if type == SPOT:
                a = dot(dir.xyz, L)             (dir is unit length; points from the lit side to the lamp)
                scale *= a >= att[3] ? (dir.w <= 0 ? 1 : pow(max(a, 0), dir.w)) : 0
        dl = dot(L, N)
        k  = comp == POWERED_DIFFUSE ? lpow(dl) : max(dl, 0)
        sum0.rgb += (light.ambient.rgb * ma.rgb + light.diffuse.rgb * md * k) * scale
        if comp == DIFFUSE_SPECULAR and dl >= 0:
            H = normalize(L + (0, 0, 1))        (the original's fixed viewer, in world space)
            sum1.rgb += light.specular.rgb * ms * lpow(dot(H, N)) * scale

    separate_specular:  colour0 = clamp01(sum0),               colour1 = clamp01(sum1)
    otherwise:          colour0 = clamp01(sum0 + (sum1, 0)),   colour1 = 0

### Texture coordinates, 3D (`key.textured`)

`key.tex_gen`:

- `GFX_TG_UV`: `uvq = (u * uv_xform[0] + uv_xform[2], v * uv_xform[1] + uv_xform[3], 1)`.
- `GFX_TG_MATRIX`: a source, `key.tex_source`, through the texture matrix. No scale or offset.
  - `GFX_TS_POSITION` `(p, 1)`; `GFX_TS_UV` `(u, v, 0, 1)`;
    `GFX_TS_NORMALIZED_NORMAL` `(normalize(n), 1)` ((0,0,1) for a zero normal); `GFX_TS_NORMAL` `(n, 1)`.
    p and n are the model space ones (after skinning, before `world`).
  - `uvq = (source * tex).xyz`.
- `GFX_TG_ENV`: `uvq = ((1 + dot(unit(light[env_u].pos.xyz), N)) / 2, (1 + dot(unit(light[env_v].pos.xyz), N)) / 2, 1)`,
  whether or not those lights are enabled; `unit` normalises ((0,0,1) for a zero vector). `light[]` is filled in for
  this even when `key.lighting` is 0.

Interpolate uvq with perspective; the pixel stage uses `st = uvq.xy / uvq.z`.

### Fog (`key.fog`)

    f = clamp01((fog[0] + V.z) * fog[1])       fog[0] far, fog[1] 1 / (far - near)

1 is clear, 0 is all fog. Compute the unclamped value per vertex, interpolate, clamp per pixel.

### Flat shading (`!key.smooth`)

Colours, not coordinates, come from one vertex: the FIRST of each triangle (the triangles were turned so
that the original's deciding vertex comes first). In OpenGL-style APIs select the first-vertex rule.

## Pixel stage, in this order

1. **Texture** `t`, when `key.textured`: sampled at `st` with `samp`. `alpha_ref[2]` is the level mode:
   `GFX_LEVEL_AUTO` samples with `misc[0]` as a bias, `GFX_LEVEL_CONST` at exactly level `misc[0]`,
   `GFX_LEVEL_SLOPE` as AUTO. A texture that is a target has alpha 1.
2. **Texture function**, p = colour0, s = colour1.rgb, e = tex_env.rgb:

   | tex_func | rgb | alpha, tex_alpha | alpha, !tex_alpha |
   |---|---|---|---|
   | MODULATE | p * t | p.a * t.a | p.a |
   | DECAL, tex_alpha | mix(p, t, t.a) | p.a | |
   | DECAL, !tex_alpha | t | | p.a |
   | BLEND | mix(p, e, t) per channel | p.a * t.a | p.a |
   | REPLACE | t | t.a | p.a |
   | ADD | p + t | p.a * t.a | p.a |

   `key.tex_double`: rgb = rgb * 2 (textured pixels only). Then `rgb = clamp01(rgb + s)`. Untextured:
   `rgb = clamp01(p + s)`, alpha p.a.
3. **Colour test** (`key.color_test`): with `c = int(rgb * 255 + 0.5)`, compare `c & color_mask` with
   `color_ref & color_mask` over all three channels: `color_func` is NEVER, ALWAYS, EQUAL (all equal) or
   NOTEQUAL (any differs). Fails: discard.
4. **Alpha test** (`key.alpha_test`): `a = int(alpha * 255 + 0.5) & alpha_ref[1]`,
   `r = alpha_ref[0] & alpha_ref[1]`; `a alpha_func r` or discard. A discarded pixel changes neither
   stencil nor depth.
5. **Fog**: `rgb = mix(fog_color.rgb, rgb, f)`. Alpha is unchanged.
6. **Source fix**: `rgb = rgb * misc[1..3]` (1 unless the source factor is a fixed colour; always present).
7. **Outputs**: colour 0 = (rgb, alpha). When `blend_src` or `blend_dst` is `RDR_BF_SRC1_ALPHA` or
   `RDR_BF_INV_SRC1_ALPHA`, a second output (dual source, index 1) whose alpha is `clamp01(alpha * 2)`.

Then, in fixed function:

8. **Stencil test** (`key.stencil_test`): `(ref & stencil_mask) stencil_func (stored & stencil_mask)`: the
   reference is on the LEFT, as in every API here. `sfail`, `zfail`, `zpass` are GFX_KEEP.. (INCR and DECR
   saturate). Front and back alike.
9. **Depth test** (`key.depth_test`): `new depth_func stored`; depth is reversed, so GEQUAL is "nearer or
   equal". Without the test everything passes and nothing is written: `depth_write` is 0 then.
10. **Blending** (`key.blend`): `blend_op` ADD s*S + d*D, SUB s*S - d*D, REVSUB d*D - s*S, MIN and MAX of s
    and d (factors ignored). ABSDIFF never arrives. Colour only.
11. **Writes**: `write_rgb` bit 0 red, 1 green, 2 blue. `write_stencil` is the stencil *write mask*, 0..255
    (0 when nothing may be written). `depth_write` for depth.

Comparison numbers are the `GFX_NEVER, ALWAYS, EQUAL, NOTEQUAL, LESS, LEQUAL, GREATER, GEQUAL` of
`rr_gfx.h`.

### The stencil is the screen's alpha

The original keeps the stencil in the colour buffer's alpha. Here it is a real 8-bit stencil buffer, and
the colour buffer's alpha is ALWAYS 1: clear it to 1 and never write it (colour write mask without alpha).
So a target used as a texture samples alpha 1, and `RDR_BF_DST_ALPHA` reads 1.

### Culling

`key.cull`: 1 discards triangles that are clockwise *as seen in the finished picture* (y down), 2 those that are
counter-clockwise, 0 none. `gfx_exec.c` has already accounted for the game's front-face setting; an
API that flips y in the vertex stage must still judge by the finished picture.

### Dither

`key.dither` is always 0: targets have 8 bits a channel, where the original dithered to 5.

## RdrKey, field by field

| field | meaning |
|---|---|
| prim | 2 |
| is2d | 2D vertex stage |
| skinned | bones and the second vertex stream (meshes only) |
| vflags | GFX_V_* that are present. Data of absent parts is undefined, except the normal of a 2D textured vertex, which is always the limit above |
| lighting, separate_specular, color_material, smooth | as above; the first three are 0 for 2D |
| fog | 0 for 2D |
| textured, tex_func, tex_alpha, tex_double | as above; the others are 0 when not textured |
| tex_gen, tex_source, env_u, env_v | 0 when not textured or 2D |
| alpha_test, alpha_func; color_test, color_func | pixel tests; func is 0 when the test is off |
| blend, blend_op, blend_src, blend_dst | RDR_BF_*; 0 when off. `RDR_BF_CONST` appears as destination, or as source when the destination factor is the source's colour |
| depth_test, depth_func, depth_write | func 0 when off |
| stencil_test ... zpass | the comparison mask and operations; 0 when off |
| cull, write_rgb, write_stencil, dither | as above |
| target_fixed | the target is a `fixed` one: its sample count is 1 |

Only what a draw uses is filled in, so equal looks give equal bytes.

## RdrUniforms, field by field

| field | meaning |
|---|---|
| world, view, proj, tex | four rows each. `proj` includes the game's viewport, not its depth range |
| light[4] | `pos` xyz (unit for a directional light) and type; `dir` unit and exponent; `att` a0 a1 a2 and the cosine of the cutoff; `ambient` rgb and GFX_LC_*; `diffuse` rgb and enabled; `specular` rgb |
| scene_ambient, mat_* | as in lighting; `mat_ambient` is also the flat colour with alpha; `mat_specular.w` the power |
| fog_color, fog | rgb; far, 1 / (far - near) |
| tex_env | rgb |
| uv_xform | scale u, v, offset u, v (3D, `GFX_TG_UV`) |
| tex_size | w, h, 1/w, 1/h in the game's texels (a target: its game size; the screen: the view's), whatever the real size |
| viewport | 2D position transform: scale x, y, offset x, y. Never derive it from the target's size |
| depth | 3D scale, offset; 2D scale, offset. Both offsets include the game's depth bias (`gfx_depth_bias`, steps of 1/65535: road markings, shadows, stickers), so no renderer has a bias of its own and it is not in the key |
| alpha_ref | ref, mask, level mode, 0 |
| color_ref, color_mask | rgb 0..255 |
| misc | level bias; rgb multiplier of step 6 |

## Frame, targets, copies

**The picture and the tick.** The game steps 60 times a second and the picture is drawn once per refresh of the
display. `gfx_present` makes one renderer frame (`rdr_frame_begin` to `rdr_frame_end`) each time, so the same tick
is drawn several times on a fast display, each time with uniforms, bones and vertices a little further
on, and a tick may be drawn into its targets without the screen being drawn at all. For a renderer they are all just
frames: nothing may be counted per tick, and every frame is complete in itself.

- **The screen is the window.** `rdr_frame_begin(win_w, win_h, view_w, view_h)` makes the screen win_w x win_h
  real pixels, whatever its size and shape, and the picture fills all of the window: no bars, no scaling. In game
  pixels it is view_w x view_h, which need not be whole numbers, with (0, 0) at the window's top left corner. Without a
  window its real size is the view times `RR_SCALE` from the environment (default 1), rounded. It starts every frame
  cleared: black, stencil 0, depth 0. Draws go to it until `rdr_set_target`.
- **Between two ticks** matrices are mixed as rotation, scale and translation, vertices, colours, lights and fog
  linearly, all in `gfx_tick.c`. What a tick draws into targets either follows the picture and arrives in every frame (a
  target that starts from a clear) or is the tick's own and arrives once (fixed targets, and targets that build
  on what they held). What the last picture showed is kept in a target like any other.
- **480 x 272 does not appear in a renderer.** `gfx_exec.c` has turned the game's screen into view coordinates (anchors,
  the opened viewport, scissors) before anything arrives. The size of a target in game pixels is what it
  was made with, or view_w x view_h for the screen and for targets made with `rdr_target_new(0, 0, 0, depth)`, which always
  have the screen's size, real and in game pixels.
- **A scissor's last pixel.** `scissor` in `RdrDraw` and `rdr_clear` is in whole game pixels while the view can end in a
  part of one (483.56 wide, say). A right or bottom edge that falls within the target's last game pixel, `x + w > target_w - 1`,
  means the target's own edge, so that no strip at the window's border stays undrawn. A scissor over the whole
  screen has the view's size rounded up. All other edges are scaled and rounded.
- **A window that cannot be seen** (minimised, covered) is given as 0 x 0. The frame is drawn in full, at the size of
  the last one, and only not presented: the game draws some targets just once, and those draws must not be
  lost. The same goes for a swap chain that cannot be used at the moment. Nothing waits for the display then;
  `os_frame_wait` keeps the time. `rdr_frame_begin` returns 0 only when the device itself cannot draw.
- **Presentation** is locked to the display's refresh, at whatever rate that is, unless `rdr_set_vsync(0)`.
- **A target's size.** One that is `fixed` has exactly w x h pixels. The others have their game size times the screen's
  scale (win_w / view_w and win_h / view_h), at least 1 pixel. Contents live from frame to frame. **When the
  real size changes the picture is kept, stretched to the new size (linear), and depth and stencil are cleared
  to 0.** It never turns black, because the game may not draw it again. A new target starts black, depth and stencil 0.
- **A lost device.** Textures and meshes come back by themselves. What was drawn into targets is gone: they are black, and
  `rdr_target_losses()` has gone up when the next `rdr_frame_begin` returns 1. The executor then draws again what the
  tick it holds draws into targets, and the game asks `gfx_target_losses()` to paint again what it painted only once.
- A target without a depth buffer has no depth or stencil tests, writes or clears.
- The screen and scaled targets are multisampled (4x where possible) with resolve; fixed targets are not.
- `rdr_target_tex(t)` returns a texture with what target t (0: the screen) holds *after the draws given so
  far*. If t is the target being drawn, that is a resolve and a copy, so that a draw may sample the
  target it draws into. It is called again whenever t was drawn to in between; draws given before keep
  what they saw. The handle may be the same every time, stays valid until the target is freed, and is never
  passed to `rdr_tex_free` or `rdr_tex_update`.
- `rdr_clear` obeys its scissor (game pixels of the current target) and nothing else: no write masks. `flags` is
  GFX_CLEAR_*; `depth` is 0..1.
- Textures, meshes and targets are made, updated and freed inside a frame or between two. `rdr_tex_update` is seen by
  the draws after it; draws given before it, and frames still in flight, must not see it. Anything freed is released
  when the GPU is done with it.
- `rdr_visibility(x, y, size, depth, result)`: draws the square of `size` game pixels centred on (x, y) at
  `depth`, no colour, depth, or stencil written, depth test GEQUAL, the target's whole area as scissor, and counts
  the samples that pass. Asked for once per tick, in the tick's first frame. When the GPU has the answer (at a later `rdr_frame_begin`),
  `*result = count / (samples in the whole square)`, clamped to 0..1; parts off the screen count as
  hidden. Never wait for it.
- Texture memory is RGBA with red in the low byte, not sRGB: nothing here converts or gamma-corrects.

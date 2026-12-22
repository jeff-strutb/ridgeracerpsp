#version 450
// draw.vert: the vertex stage of platform/gfx/PIPELINE.md. Built four times: with and without
// SKINNED (bones) and CLIP (the device has clip distances and clamps depths).
#extension GL_GOOGLE_include_directive : require
#include "state.glsl"

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;
layout(location = 3) in vec4 a_color;
#ifdef SKINNED
layout(location = 4) in uvec4 a_bone;
layout(location = 5) in vec4 a_weight;
layout(std140, set = 2, binding = 0) uniform Bones { vec4 row[32 * 4]; } bones;
#endif

#ifdef CLIP
out gl_PerVertex { vec4 gl_Position; float gl_ClipDistance[1]; };
#else
out gl_PerVertex { vec4 gl_Position; };
#endif
invariant gl_Position;      // a mesh drawn twice lands on the same depths, whatever the variant

layout(location = 0) out vec4 v_color0;
layout(location = 1) out vec3 v_color1;
layout(location = 2) flat out vec4 v_flat0;
layout(location = 3) flat out vec3 v_flat1;
layout(location = 4) out vec3 v_uvq;
layout(location = 5) flat out vec4 v_lim;
layout(location = 6) out float v_fog;

// a row vector times a matrix kept as rows
vec4 mul(vec4 v, vec4 m[4])
{
    return v.x * m[0] + v.y * m[1] + v.z * m[2] + v.w * m[3];
}

vec3 unit(vec3 v)
{
    float d = dot(v, v);
    return d > 0.0 ? v * inversesqrt(d) : vec3(0.0, 0.0, 1.0);
}

float lpow(float x, float power)
{
    return power <= 0.0 ? 1.0 : pow(max(x, 0.0), power);
}

void light_vertex(vec4 vc, vec3 W, vec3 N, out vec4 c0, out vec3 c1)
{
    vec4 ma = (COLOR_MATERIAL & CM_AMBIENT) != 0 ? vc : u.mat_ambient;
    vec3 md = (COLOR_MATERIAL & CM_DIFFUSE) != 0 ? vc.rgb : u.mat_diffuse.rgb;
    vec3 ms = (COLOR_MATERIAL & CM_SPECULAR) != 0 ? vc.rgb : u.mat_specular.rgb;
    float power = u.mat_specular.w;
    vec4 sum0 = vec4(u.mat_emissive.rgb + u.scene_ambient.rgb * ma.rgb, u.scene_ambient.a * ma.a);
    vec3 sum1 = vec3(0.0);

    for (int i = 0; i < 4; i++) {
        if (u.light[i].diffuse.w == 0.0)
            continue;
        int type = int(u.light[i].pos.w), comp = int(u.light[i].ambient.w);
        vec3 L = u.light[i].pos.xyz;
        float scale = 1.0;
        if (type != LIGHT_DIRECTIONAL) {
            vec3 att = u.light[i].att.xyz;
            L -= W;
            float d = length(L);
            L = d > 0.0 ? L / d : vec3(0.0, 0.0, 1.0);
            scale = clamp(1.0 / (att.x + att.y * d + att.z * d * d), 0.0, 1.0);
            if (type == LIGHT_SPOT) {
                float a = dot(u.light[i].dir.xyz, L), e = u.light[i].dir.w;
                scale *= a >= u.light[i].att.w ? (e <= 0.0 ? 1.0 : pow(max(a, 0.0), e)) : 0.0;
            }
        }
        float dl = dot(L, N);
        float k = comp == LC_POWERED_DIFFUSE ? lpow(dl, power) : max(dl, 0.0);
        sum0.rgb += (u.light[i].ambient.rgb * ma.rgb + u.light[i].diffuse.rgb * md * k) * scale;
        if (comp == LC_DIFFUSE_SPECULAR && dl >= 0.0) {
            vec3 H = unit(L + vec3(0.0, 0.0, 1.0));
            sum1 += u.light[i].specular.rgb * ms * lpow(dot(H, N), power) * scale;
        }
    }
    if (SEPARATE_SPECULAR != 0) {
        c0 = clamp(sum0, 0.0, 1.0);
        c1 = clamp(sum1, 0.0, 1.0);
    } else {
        c0 = clamp(sum0 + vec4(sum1, 0.0), 0.0, 1.0);
        c1 = vec3(0.0);
    }
}

void main()
{
    vec4 color0 = (VFLAGS & V_COLOR) != 0 ? a_color : u.mat_ambient;
    vec3 color1 = vec3(0.0);
    vec3 uvq = vec3(0.0, 0.0, 1.0);
    vec4 lim = vec4(-1e6, -1e6, 1e6, 1e6);
    float fog = 1.0, clip = 1.0;
    vec4 pos;

    if (IS2D != 0) {
        pos = vec4(a_pos.xy * u.viewport.xy + u.viewport.zw, a_pos.z * u.depth.z + u.depth.w, 1.0);
        if (TEXTURED != 0) {
            uvq = vec3(a_uv, 1.0);
            if (a_normal.z >= 0.0) {                    // the texels the rectangle may read
                float a = floor(a_normal.z / 4096.0);
                lim = vec4(a_normal.xy, a_normal.x + a * 0.25, a_normal.y + (a_normal.z - a * 4096.0) * 0.25);
            }
        }
    } else {
        vec3 p = a_pos;
        vec3 n = (VFLAGS & V_NORMAL) != 0 ? a_normal : vec3(0.0);
#ifdef SKINNED
        vec3 sp = vec3(0.0), sn = vec3(0.0);
        for (int i = 0; i < 4; i++) {
            int b = int(a_bone[i] & 31u) * 4;
            vec3 r0 = bones.row[b].xyz, r1 = bones.row[b + 1].xyz, r2 = bones.row[b + 2].xyz;
            sp += a_weight[i] * (p.x * r0 + p.y * r1 + p.z * r2 + bones.row[b + 3].xyz);
            sn += a_weight[i] * (n.x * r0 + n.y * r1 + n.z * r2);
        }
        p = sp;
        n = sn;
#endif
        vec4 W = mul(vec4(p, 1.0), u.world);
        vec4 V = mul(W, u.view);
        vec4 C = mul(V, u.proj);
        pos = vec4(C.xy, C.z * u.depth.x + C.w * u.depth.y, C.w);
        clip = C.z + C.w;
        vec3 N = vec3(0.0, 0.0, 1.0);
        if (LIGHTING != 0 || (TEXTURED != 0 && TEX_GEN == TG_ENV))
            N = unit(mul(vec4(n, 0.0), u.world).xyz);
        if (LIGHTING != 0)
            light_vertex(a_color, W.xyz, N, color0, color1);
        if (TEXTURED != 0) {
            if (TEX_GEN == TG_MATRIX) {
                vec4 s = TEX_SOURCE == TS_POSITION ? vec4(p, 1.0)
                       : TEX_SOURCE == TS_UV ? vec4(a_uv, 0.0, 1.0)
                       : TEX_SOURCE == TS_NORMALIZED_NORMAL ? vec4(unit(n), 1.0) : vec4(n, 1.0);
                uvq = mul(s, u.tex).xyz;
            } else if (TEX_GEN == TG_ENV) {
                uvq = vec3((1.0 + dot(unit(u.light[ENV_U].pos.xyz), N)) * 0.5,
                           (1.0 + dot(unit(u.light[ENV_V].pos.xyz), N)) * 0.5, 1.0);
            } else {
                uvq = vec3(a_uv * u.uv_xform.xy + u.uv_xform.zw, 1.0);
            }
        }
        if (FOG != 0)
            fog = (u.fog.x + V.z) * u.fog.y;
    }

#ifndef CLIP
    // What lies past the far plane is drawn, at depth 0. Only triangles that cross that plane come out
    // a little nearer there than they are, by less than near / far.
    if (IS2D != 0)
        pos.z = clamp(pos.z, 0.0, 1.0);
    else if (pos.w > 0.0)
        pos.z = max(pos.z, 0.0);
#endif
    gl_Position = pos;
#ifdef CLIP
    gl_ClipDistance[0] = clip;
#endif
    v_color0 = v_flat0 = color0;
    v_color1 = v_flat1 = color1;
    v_uvq = uvq;
    v_lim = lim;
    v_fog = fog;
}

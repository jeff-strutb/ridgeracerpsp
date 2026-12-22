#version 450
// draw.frag: the pixel stage of platform/gfx/PIPELINE.md. Built twice: with DUAL, the doubled alpha
// is the second output of dual source blending.
#extension GL_GOOGLE_include_directive : require
#include "state.glsl"

layout(set = 1, binding = 0) uniform sampler2D s_tex;

layout(location = 0) in vec4 v_color0;
layout(location = 1) in vec3 v_color1;
layout(location = 2) flat in vec4 v_flat0;
layout(location = 3) flat in vec3 v_flat1;
layout(location = 4) in vec3 v_uvq;
layout(location = 5) flat in vec4 v_lim;
layout(location = 6) in float v_fog;

#ifdef DUAL
layout(location = 0, index = 0) out vec4 o_color;
layout(location = 0, index = 1) out vec4 o_alpha2;
#else
layout(location = 0) out vec4 o_color;
#endif

bool passes(int func, int a, int b)
{
    switch (func) {
    case NEVER:     return false;
    case EQUAL:     return a == b;
    case NOTEQUAL:  return a != b;
    case LESS:      return a < b;
    case LEQUAL:    return a <= b;
    case GREATER:   return a > b;
    case GEQUAL:    return a >= b;
    }
    return true;
}

vec4 texel()
{
    vec2 st = IS2D != 0 ? clamp(v_uvq.xy, v_lim.xy, v_lim.zw) * u.tex_size.zw : v_uvq.xy / v_uvq.z;
    if (u.alpha_ref.z == LEVEL_CONST)
        return textureLod(s_tex, st, u.misc.x);
    return texture(s_tex, st, u.misc.x);
}

void main()
{
    vec4 p = SMOOTH != 0 ? v_color0 : v_flat0;
    vec3 s = SMOOTH != 0 ? v_color1 : v_flat1;
    vec3 rgb = p.rgb;
    float alpha = p.a;

    if (TEXTURED != 0) {
        vec4 t = texel();
        switch (TEX_FUNC) {
        case TF_MODULATE:   rgb = p.rgb * t.rgb; break;
        case TF_DECAL:      rgb = TEX_ALPHA != 0 ? mix(p.rgb, t.rgb, t.a) : t.rgb; break;
        case TF_BLEND:      rgb = mix(p.rgb, u.tex_env.rgb, t.rgb); break;
        case TF_REPLACE:    rgb = t.rgb; break;
        case TF_ADD:        rgb = p.rgb + t.rgb; break;
        }
        if (TEX_ALPHA != 0) {
            if (TEX_FUNC == TF_REPLACE)
                alpha = t.a;
            else if (TEX_FUNC != TF_DECAL)
                alpha = p.a * t.a;
        }
        if (TEX_DOUBLE != 0)
            rgb *= 2.0;
    }
    rgb = clamp(rgb + s, 0.0, 1.0);

    if (COLOR_TEST != 0) {
        ivec3 c = ivec3(rgb * 255.0 + 0.5) & u.color_mask.rgb;
        bool same = c == (u.color_ref.rgb & u.color_mask.rgb);
        if (COLOR_FUNC == NEVER || (COLOR_FUNC == EQUAL && !same) || (COLOR_FUNC == NOTEQUAL && same))
            discard;
    }
    if (ALPHA_TEST != 0) {
        int a = int(alpha * 255.0 + 0.5) & u.alpha_ref.y;
        if (!passes(ALPHA_FUNC, a, u.alpha_ref.x & u.alpha_ref.y))
            discard;
    }
    if (FOG != 0)
        rgb = mix(u.fog_color.rgb, rgb, clamp(v_fog, 0.0, 1.0));
    rgb *= u.misc.yzw;

    float alpha2 = clamp(alpha * 2.0, 0.0, 1.0);
#ifdef DUAL
    o_color = vec4(rgb, alpha);
    o_alpha2 = vec4(alpha2);
#else
    switch (SRC_FACTOR) {
    case 1: rgb *= alpha; break;
    case 2: rgb *= 1.0 - alpha; break;
    case 3: rgb *= alpha2; break;
    case 4: rgb *= 1.0 - alpha2; break;
    }
    o_color = vec4(rgb, ALPHA_DOUBLED != 0 ? alpha2 : alpha);
#endif
}

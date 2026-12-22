// state.glsl: what a draw's shaders know of its state: the part of RdrKey that selects code, as
// specialisation constants (rdr_vulkan.c, spec_of), and RdrUniforms (render/rdr.h), std140.

layout(constant_id = 0) const int IS2D = 0;
layout(constant_id = 1) const int VFLAGS = 0;
layout(constant_id = 2) const int LIGHTING = 0;
layout(constant_id = 3) const int SEPARATE_SPECULAR = 0;
layout(constant_id = 4) const int COLOR_MATERIAL = 0;
layout(constant_id = 5) const int SMOOTH = 1;
layout(constant_id = 6) const int FOG = 0;
layout(constant_id = 7) const int TEXTURED = 0;
layout(constant_id = 8) const int TEX_FUNC = 0;
layout(constant_id = 9) const int TEX_ALPHA = 0;
layout(constant_id = 10) const int TEX_DOUBLE = 0;
layout(constant_id = 11) const int TEX_GEN = 0;
layout(constant_id = 12) const int TEX_SOURCE = 0;
layout(constant_id = 13) const int ENV_U = 0;
layout(constant_id = 14) const int ENV_V = 0;
layout(constant_id = 15) const int ALPHA_TEST = 0;
layout(constant_id = 16) const int ALPHA_FUNC = 0;
layout(constant_id = 17) const int COLOR_TEST = 0;
layout(constant_id = 18) const int COLOR_FUNC = 0;
// Only on a device without dual source blending: the source factor the shader applies itself
// (0 none, 1 a, 2 1 - a, 3 2a, 4 1 - 2a), and whether the alpha output is the doubled one.
layout(constant_id = 19) const int SRC_FACTOR = 0;
layout(constant_id = 20) const int ALPHA_DOUBLED = 0;

// rr_gfx.h
const int V_COLOR = 1, V_NORMAL = 2, V_UV = 4;
const int NEVER = 0, ALWAYS = 1, EQUAL = 2, NOTEQUAL = 3, LESS = 4, LEQUAL = 5, GREATER = 6, GEQUAL = 7;
const int LIGHT_DIRECTIONAL = 0, LIGHT_POINT = 1, LIGHT_SPOT = 2;
const int LC_DIFFUSE = 0, LC_DIFFUSE_SPECULAR = 1, LC_POWERED_DIFFUSE = 2;
const int CM_AMBIENT = 1, CM_DIFFUSE = 2, CM_SPECULAR = 4;
const int TF_MODULATE = 0, TF_DECAL = 1, TF_BLEND = 2, TF_REPLACE = 3, TF_ADD = 4;
const int LEVEL_AUTO = 0, LEVEL_CONST = 1, LEVEL_SLOPE = 2;
const int TG_UV = 0, TG_MATRIX = 1, TG_ENV = 2;
const int TS_POSITION = 0, TS_UV = 1, TS_NORMALIZED_NORMAL = 2, TS_NORMAL = 3;

struct Light {
    vec4 pos;           // w: LIGHT_*
    vec4 dir;           // w: spot exponent
    vec4 att;           // w: cosine of the cutoff
    vec4 ambient;       // w: LC_*
    vec4 diffuse;       // w: enabled
    vec4 specular;
};

layout(std140, set = 0, binding = 0) uniform Uniforms {
    vec4 world[4];
    vec4 view[4];
    vec4 proj[4];
    vec4 tex[4];
    Light light[4];
    vec4 scene_ambient;
    vec4 mat_emissive;
    vec4 mat_ambient;
    vec4 mat_diffuse;
    vec4 mat_specular;
    vec4 fog_color;
    vec4 fog;
    vec4 tex_env;
    vec4 uv_xform;
    vec4 tex_size;
    vec4 viewport;
    vec4 depth;
    ivec4 alpha_ref;
    ivec4 color_ref;
    ivec4 color_mask;
    vec4 misc;
} u;

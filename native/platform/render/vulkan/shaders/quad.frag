#version 450
// quad.frag: the finished picture. A window that only takes sRGB images encodes what it is given,
// so there the picture is decoded first and arrives as it was.
layout(push_constant) uniform Push { float depth; int linear; int turn; } pc;
layout(set = 0, binding = 0) uniform sampler2D s_tex;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

void main()
{
    vec3 c = texture(s_tex, v_uv).rgb;
    if (pc.linear != 0)
        c = mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));
    o_color = vec4(c, 1.0);
}

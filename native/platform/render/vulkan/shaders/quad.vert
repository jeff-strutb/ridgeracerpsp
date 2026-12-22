#version 450
// quad.vert: the whole viewport as a strip of four vertices: the finished picture on its way to the
// window, and the square of a visibility test.
layout(push_constant) uniform Push { float depth; int linear; } pc;
layout(location = 0) out vec2 v_uv;

void main()
{
    v_uv = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4(v_uv * 2.0 - 1.0, pc.depth, 1.0);
}

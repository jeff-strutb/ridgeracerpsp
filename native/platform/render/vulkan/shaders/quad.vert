#version 450
// quad.vert: the whole viewport as a strip of four vertices: the finished picture on its way to the
// window, and the square of a visibility test. A phone's display may be built turned against the way
// it is held: the picture is then drawn turned, by quarters clockwise.
layout(push_constant) uniform Push { float depth; int linear; int turn; } pc;
layout(location = 0) out vec2 v_uv;

void main()
{
    v_uv = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    vec2 p = v_uv * 2.0 - 1.0;
    if (pc.turn == 1)
        p = vec2(-p.y, p.x);
    else if (pc.turn == 2)
        p = -p;
    else if (pc.turn == 3)
        p = vec2(p.y, -p.x);
    gl_Position = vec4(p, pc.depth, 1.0);
}

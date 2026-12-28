#version 330 core

in vec2 v_uv;
in vec4 v_color;

uniform sampler2D u_tex;
uniform int       u_use_tex;
uniform int       u_dither_alpha;

out vec4 frag_color;

void main()
{
    if (u_dither_alpha != 0) {
        ivec2 p = ivec2(gl_FragCoord.xy * 0.5);
        if (((p.x + p.y) & 1) == 0) {
            discard;
        }
    }
    if (u_use_tex != 0) {
        frag_color = texture(u_tex, v_uv) * v_color;
    } else {
        frag_color = v_color;
    }
}

#version 330 core

layout(location = 0) in vec3 a_pos;

uniform mat4 u_mvp;
uniform vec2 u_jitter_res;

void main()
{
    vec4 clip = u_mvp * vec4(a_pos, 1.0);
    if (u_jitter_res.x > 0.0 && clip.w > 2.0) {
        vec2 grid    = u_jitter_res * 0.5;
        vec2 ndc     = clip.xy / clip.w;
        vec2 snapped = floor(ndc * grid + 0.5) / grid;
        clip.xy      = snapped * clip.w;
    }
    gl_Position = clip;
}

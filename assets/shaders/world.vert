#version 330 core

layout(location = 0) in vec3  a_pos;
layout(location = 1) in vec2  a_uv;
layout(location = 2) in float a_light;

uniform mat4 u_view_proj;
uniform vec3 u_cam_pos;
uniform vec2 u_jitter_res;

out vec2               v_uv_persp;
noperspective out vec2 v_uv_affine;
out float              v_light;
out float              v_dist;

void main()
{
    v_uv_persp  = a_uv;
    v_uv_affine = a_uv;
    v_light     = a_light;
    v_dist      = length(a_pos - u_cam_pos);

    vec4 clip = u_view_proj * vec4(a_pos, 1.0);
    if (u_jitter_res.x > 0.0 && clip.w > 2.0) {
        vec2 grid    = u_jitter_res * 0.5;
        vec2 ndc     = clip.xy / clip.w;
        vec2 snapped = floor(ndc * grid + 0.5) / grid;
        clip.xy      = snapped * clip.w;
    }
    gl_Position = clip;
}

#version 330 core

in vec2               v_uv_persp;
noperspective in vec2 v_uv_affine;
in float              v_light;
in float              v_dist;

uniform sampler2D u_atlas;
uniform vec3      u_fog_color;
uniform float     u_fog_start;
uniform float     u_fog_end;
uniform float     u_warp_strength;
uniform vec3      u_dither_params;

out vec4 frag_color;

float bayer4x4(ivec2 p)
{
    const float m[16] = float[16](
         0.0,  8.0,  2.0, 10.0,
        12.0,  4.0, 14.0,  6.0,
         3.0, 11.0,  1.0,  9.0,
        15.0,  7.0, 13.0,  5.0
    );
    int idx = (p.y & 3) * 4 + (p.x & 3);
    return (m[idx] / 16.0) - 0.5;
}

void main()
{
    /* PS1 affine texture warping wrapped cleanly inside the 8x8 atlas tile */
    vec2 tile_idx    = floor(v_uv_persp * 8.0);
    vec2 local_persp = fract(v_uv_persp * 8.0);
    vec2 delta_local = (v_uv_affine - v_uv_persp) * 8.0 * u_warp_strength;
    delta_local      = clamp(delta_local, vec2(-0.35), vec2(0.35));
    vec2 local_uv    = fract(local_persp + delta_local);
    local_uv         = clamp(local_uv, vec2(0.002), vec2(0.998));
    vec2 uv          = (tile_idx + local_uv) * 0.125;

    vec4 tex = texture(u_atlas, uv);
    if (tex.a < 0.02) {
        discard;
    }

    vec3 color = tex.rgb * v_light;

    /* Classic 1998 linear distance fog blending into the sky */
    float fog = clamp((v_dist - u_fog_start) / max(u_fog_end - u_fog_start, 0.001), 0.0, 1.0);
    color = mix(color, u_fog_color, fog);

    /* Extreme 1998 hardware ordered Bayer dithering + low-bit color quantization */
    if (u_dither_params.x > 0.0) {
        float levels   = u_dither_params.x;
        float px_scale = u_dither_params.y;
        float spread   = u_dither_params.z;
        ivec2 dp       = ivec2(floor(gl_FragCoord.xy / px_scale));
        color += vec3(bayer4x4(dp) * (spread / levels));
        color  = clamp(color, 0.0, 1.0);
        color  = floor(color * levels + 0.5) / levels;
    }

    frag_color = vec4(color, tex.a);
}

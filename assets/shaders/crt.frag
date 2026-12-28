#version 330 core

in vec2 v_uv;

uniform sampler2D u_scene;
uniform vec2      u_low_res;
uniform float     u_curvature;
uniform float     u_scanline_strength;
uniform float     u_bloom_strength;
uniform float     u_mask_strength;

out vec4 frag_color;

/* Curved 1990s CRT glass barrel distortion */
vec2 crt_curve(vec2 uv, float amount)
{
    vec2 cc = uv * 2.0 - 1.0;
    vec2 offset = abs(cc.yx) * amount;
    cc = cc + cc * offset * offset;
    return cc * 0.5 + 0.5;
}

/* Soft analog horizontal phosphor sampling (blends low-res pixels smoothly like a CRT beam) */
vec3 sample_phosphor(vec2 uv)
{
    vec2 texel = 1.0 / u_low_res;

    /* Subtle analog RGB convergence offset + horizontal beam spread */
    float chroma = texel.x * 0.35;
    vec3 c_mid = vec3(
        texture(u_scene, uv + vec2( chroma, 0.0)).r,
        texture(u_scene, uv).g,
        texture(u_scene, uv + vec2(-chroma, 0.0)).b
    );
    vec3 c_l = texture(u_scene, uv + vec2(-texel.x * 0.65, 0.0)).rgb;
    vec3 c_r = texture(u_scene, uv + vec2( texel.x * 0.65, 0.0)).rgb;
    vec3 c_u = texture(u_scene, uv + vec2(0.0, -texel.y * 0.35)).rgb;
    vec3 c_d = texture(u_scene, uv + vec2(0.0,  texel.y * 0.35)).rgb;

    return c_mid * 0.52 + (c_l + c_r) * 0.17 + (c_u + c_d) * 0.07;
}

/* Soft phosphor halation / CRT glow */
vec3 sample_bloom(vec2 uv)
{
    vec2 step_uv = 2.2 / u_low_res;
    vec3 acc = vec3(0.0);
    acc += texture(u_scene, uv + vec2(-step_uv.x, -step_uv.y)).rgb;
    acc += texture(u_scene, uv + vec2( 0.0,       -step_uv.y)).rgb;
    acc += texture(u_scene, uv + vec2( step_uv.x, -step_uv.y)).rgb;
    acc += texture(u_scene, uv + vec2(-step_uv.x,  0.0)).rgb;
    acc += texture(u_scene, uv).rgb;
    acc += texture(u_scene, uv + vec2( step_uv.x,  0.0)).rgb;
    acc += texture(u_scene, uv + vec2(-step_uv.x,  step_uv.y)).rgb;
    acc += texture(u_scene, uv + vec2( 0.0,        step_uv.y)).rgb;
    acc += texture(u_scene, uv + vec2( step_uv.x,  step_uv.y)).rgb;
    acc /= 9.0;
    /* Emphasize bright glowing phosphors */
    return max(acc - vec3(0.18), vec3(0.0)) * 1.25;
}

void main()
{
    vec2 uv = crt_curve(v_uv, u_curvature);

    /* Dark rounded CRT TV bezel outside curved tube */
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        frag_color = vec4(0.015, 0.015, 0.02, 1.0);
        return;
    }

    vec3 color = sample_phosphor(uv);
    vec3 bloom = sample_bloom(uv);
    color += bloom * u_bloom_strength;

    /* Glowing 240p horizontal scanlines (bright phosphors swell wider than dark ones) */
    float luma     = dot(color, vec3(0.299, 0.587, 0.114));
    float scan_pos = fract(uv.y * u_low_res.y) - 0.5;
    float beam_w   = mix(0.24, 0.44, clamp(luma, 0.0, 1.0));
    float scanline = exp(-(scan_pos * scan_pos) / (beam_w * beam_w));
    color *= mix(1.0, 0.52 + 0.62 * scanline, u_scanline_strength);

    /* Subtle 1990s RGB aperture grille phosphor triad mask */
    int triad = int(mod(floor(gl_FragCoord.x * 0.5), 3.0));
    vec3 mask = vec3(1.0 - u_mask_strength);
    if (triad == 0) {
        mask.r = 1.0 + u_mask_strength * 0.55;
    } else if (triad == 1) {
        mask.g = 1.0 + u_mask_strength * 0.55;
    } else {
        mask.b = 1.0 + u_mask_strength * 0.55;
    }
    color *= mask;

    /* Warm CRT tube corner vignette & subtle glass edge rolloff */
    vec2 vig_uv = uv * (1.0 - uv.yx);
    float vig   = pow(clamp(vig_uv.x * vig_uv.y * 18.0, 0.0, 1.0), 0.22);
    color *= mix(1.0, vig, 0.72);

    /* Gentle CRT gamma/brightness compensation so scanlines don't make it too dark */
    color = clamp(color * 1.12, 0.0, 1.0);
    frag_color = vec4(color, 1.0);
}

#version 330 core

const vec3 LUMA_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);

uniform sampler2D u_source_texture;
uniform vec2 u_resolution;
uniform float u_threshold;
uniform float u_soft_threshold;

out vec4 frag_color;

void main() {
    vec2 uv = gl_FragCoord.xy / u_resolution;
    vec3 color = texture(u_source_texture, uv).rgb;

    float luminance = max(dot(color, LUMA_WEIGHTS), 0.0);
    float threshold = max(u_threshold, 0.0);
    float softness = clamp(u_soft_threshold, 0.0, 1.0);

    float contribution;
    if (softness > 1.0e-5) {
        contribution = smoothstep(
            threshold - softness,
            threshold,
            luminance
        );
    } else {
        contribution = luminance >= threshold ? 1.0 : 0.0;
    }

    frag_color = vec4(color * contribution, 1.0);
}

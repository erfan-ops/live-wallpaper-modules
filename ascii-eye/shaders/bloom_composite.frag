#version 330 core

uniform sampler2D u_base_texture;
uniform sampler2D u_bloom_texture;
uniform vec2 u_resolution;
uniform float u_intensity;

out vec4 frag_color;

void main() {
    vec2 uv = gl_FragCoord.xy / u_resolution;
    vec4 base_color = texture(u_base_texture, uv);
    vec3 bloom_color = texture(u_bloom_texture, uv).rgb;
    vec3 composited = base_color.rgb
        + bloom_color * max(u_intensity, 0.0);

    frag_color = vec4(
        clamp(composited, 0.0, 1.0),
        clamp(base_color.a, 0.0, 1.0)
    );
}

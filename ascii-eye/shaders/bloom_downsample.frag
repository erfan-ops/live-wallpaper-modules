#version 330 core

uniform sampler2D u_source_texture;
uniform ivec2 u_source_resolution;
uniform int u_downsample_factor;

out vec4 frag_color;

void main() {
    int factor = clamp(u_downsample_factor, 1, 8);
    ivec2 destination_pixel = ivec2(gl_FragCoord.xy);
    ivec2 source_origin = destination_pixel * factor;

    vec3 accumulated = vec3(0.0);
    int sample_count = 0;
    for (int y = 0; y < factor; ++y) {
        for (int x = 0; x < factor; ++x) {
            ivec2 source_pixel = source_origin + ivec2(x, y);
            if (source_pixel.x < u_source_resolution.x
                && source_pixel.y < u_source_resolution.y) {
                accumulated += texelFetch(
                    u_source_texture,
                    source_pixel,
                    0
                ).rgb;
                ++sample_count;
            }
        }
    }

    vec3 average = sample_count > 0
        ? accumulated / float(sample_count)
        : vec3(0.0);
    frag_color = vec4(average, 1.0);
}

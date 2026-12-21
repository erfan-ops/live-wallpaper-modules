#version 330 core

const vec3 LUMA_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);
const float COLOR_BOOST = 0.72;
const float LUMA_GAMMA = 0.78;
const int SUPERSAMPLE = 2;

uniform sampler2D u_eye_texture;
uniform vec2 u_resolution;
uniform vec2 u_cell_size;
uniform int u_matching_resolution;
uniform float u_contrast;
uniform float u_brightness;
uniform float u_glyph_threshold;

out vec4 frag_color;

void main() {
    int resolution = clamp(u_matching_resolution, 2, 16);
    float inverse_resolution = 1.0 / float(resolution);
    float inverse_supersample = 1.0 / float(SUPERSAMPLE);
    ivec2 texel = ivec2(gl_FragCoord.xy);
    int cell_x = texel.x / resolution;
    int cell_y = texel.y / resolution;
    int sample_x = texel.x - cell_x * resolution;
    int sample_y = texel.y - cell_y * resolution;

    float accumulated = 0.0;
    for (int sy = 0; sy < SUPERSAMPLE; ++sy) {
        for (int sx = 0; sx < SUPERSAMPLE; ++sx) {
            vec2 subpixel = (
                vec2(float(sx), float(sy)) + 0.5
            ) * inverse_supersample;
            vec2 local = (
                vec2(float(sample_x), float(sample_y))
                    + subpixel
            ) * inverse_resolution;
            vec2 pixel =
                (vec2(float(cell_x), float(cell_y)) + local)
                * u_cell_size;
            pixel = clamp(pixel, vec2(0.5), u_resolution - 0.5);
            vec2 eye_uv = vec2(
                pixel.x / u_resolution.x,
                1.0 - pixel.y / u_resolution.y
            );
            vec3 color = texture(u_eye_texture, eye_uv).rgb;

            float luminance = dot(color, LUMA_WEIGHTS);
            float peak_channel = max(
                color.r,
                max(color.g, color.b)
            );
            float shaped = pow(
                max(
                    max(luminance, peak_channel * COLOR_BOOST),
                    0.0
                ),
                LUMA_GAMMA
            );
            accumulated += shaped;
        }
    }

    float average_shaped =
        accumulated / float(SUPERSAMPLE * SUPERSAMPLE);
    float mapped =
        (average_shaped - 0.5) * u_contrast
        + 0.5
        + u_brightness;
    float threshold = clamp(u_glyph_threshold, 0.0, 0.95);
    float target = clamp(
        (mapped - threshold) / max(1.0 - threshold, 0.0001),
        0.0,
        1.0
    );

    frag_color = vec4(target, 0.0, 0.0, 1.0);
}

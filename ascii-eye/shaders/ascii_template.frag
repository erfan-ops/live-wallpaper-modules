#version 330 core

const int SUPERSAMPLE = 2;

uniform sampler2D u_glyph_atlas;
uniform sampler2D u_glyph_rects;
uniform vec2 u_atlas_texel;
uniform vec4 u_glyph_crop;
uniform int u_character_count;
uniform int u_matching_resolution;

out vec4 frag_color;

void main() {
    int resolution = clamp(u_matching_resolution, 2, 16);
    float inverse_resolution = 1.0 / float(resolution);
    float inverse_supersample = 1.0 / float(SUPERSAMPLE);
    ivec2 texel = ivec2(gl_FragCoord.xy);
    int glyph_index = clamp(
        texel.x / resolution,
        0,
        max(u_character_count - 1, 0)
    );
    int sample_x = texel.x - glyph_index * resolution;
    int sample_y = texel.y;

    vec4 glyph_rect = texelFetch(
        u_glyph_rects,
        ivec2(glyph_index, 0),
        0
    );
    vec2 glyph_min = glyph_rect.xy;
    vec2 glyph_size = glyph_rect.zw - glyph_rect.xy;
    vec2 crop_min = glyph_min + u_glyph_crop.xy * glyph_size;
    vec2 crop_max = glyph_min + u_glyph_crop.zw * glyph_size;
    vec2 half_texel = 0.5 * u_atlas_texel;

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
            vec2 glyph_uv = mix(crop_min, crop_max, local);
            glyph_uv = clamp(
                glyph_uv,
                crop_min + half_texel,
                crop_max - half_texel
            );
            accumulated += texture(u_glyph_atlas, glyph_uv).r;
        }
    }

    float glyph_value =
        accumulated / float(SUPERSAMPLE * SUPERSAMPLE);
    frag_color = vec4(glyph_value, 0.0, 0.0, 1.0);
}

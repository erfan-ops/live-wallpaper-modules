#version 330 core

const vec3 LUMA_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);
const float COLOR_BOOST = 0.72;
const float LUMA_GAMMA = 0.78;
const int MATCH_BRIGHTNESS = 0;

const vec2 SAMPLE_OFFSETS[16] = vec2[16](
    vec2(0.00, 0.00),
    vec2(-0.27, -0.27),
    vec2(0.27, -0.27),
    vec2(-0.27, 0.27),
    vec2(0.27, 0.27),
    vec2(0.00, -0.32),
    vec2(-0.32, 0.00),
    vec2(0.32, 0.00),
    vec2(0.00, 0.32),
    vec2(-0.14, -0.14),
    vec2(0.14, -0.14),
    vec2(-0.14, 0.14),
    vec2(0.14, 0.14),
    vec2(-0.38, 0.00),
    vec2(0.38, 0.00),
    vec2(0.00, 0.38)
);

uniform sampler2D u_eye_texture;
uniform sampler2D u_glyph_atlas;
uniform sampler2D u_glyph_ramp;
uniform sampler2D u_glyph_rects;
uniform sampler2D u_cell_texture;

uniform vec2 u_resolution;
uniform vec2 u_cell_size;
uniform int u_sample_count;
uniform int u_matching_mode;
uniform float u_contrast;
uniform float u_brightness;
uniform float u_color_intensity;
uniform float u_glyph_threshold;
uniform float u_glyph_gain;
uniform vec4 u_background_color;
uniform vec2 u_atlas_texel;
uniform vec4 u_glyph_crop;
uniform int u_character_count;

out vec4 frag_color;

vec2 pixel_to_eye_uv(vec2 pixel) {
    return vec2(
        pixel.x / u_resolution.x,
        1.0 - pixel.y / u_resolution.y
    );
}

vec3 sample_cell_color(vec2 cell_origin, vec2 cell_size) {
    int sample_count = clamp(u_sample_count, 1, 16);
    vec3 accumulated = vec3(0.0);

    for (int index = 0; index < sample_count; ++index) {
        vec2 sample_offset = SAMPLE_OFFSETS[index] * 0.92;
        vec2 sample_pixel =
            cell_origin + (0.5 + sample_offset) * cell_size;
        sample_pixel = clamp(
            sample_pixel,
            vec2(0.5),
            u_resolution - 0.5
        );
        accumulated += texture(
            u_eye_texture,
            pixel_to_eye_uv(sample_pixel)
        ).rgb;
    }

    return accumulated / float(sample_count);
}

void main() {
    vec2 pixel = vec2(
        gl_FragCoord.x,
        u_resolution.y - gl_FragCoord.y
    );
    vec2 cell_size = max(u_cell_size, vec2(1.0));

    vec2 cell_index = floor(pixel / cell_size);
    vec2 cell_origin = cell_index * cell_size;
    vec2 local = clamp(
        (pixel - cell_origin) / cell_size,
        0.0,
        1.0
    );

    vec3 cell_color;
    int glyph_index;

    if (u_matching_mode == MATCH_BRIGHTNESS) {
        cell_color = sample_cell_color(cell_origin, cell_size);
        float cell_luminance = dot(cell_color, LUMA_WEIGHTS);
        float peak_channel = max(
            cell_color.r,
            max(cell_color.g, cell_color.b)
        );
        float shaped_luminance = max(
            cell_luminance,
            peak_channel * COLOR_BOOST
        );
        shaped_luminance = pow(
            max(shaped_luminance, 0.0),
            LUMA_GAMMA
        );

        float mapped_luminance =
            (shaped_luminance - 0.5) * u_contrast
            + 0.5
            + u_brightness;
        float threshold = clamp(u_glyph_threshold, 0.0, 0.95);
        float ramp_position = clamp(
            (mapped_luminance - threshold)
                / max(1.0 - threshold, 0.0001),
            0.0,
            1.0
        );

        int ramp_index = clamp(
            int(floor(ramp_position * 255.0 + 0.5)),
            0,
            255
        );
        glyph_index = int(
            texelFetch(u_glyph_ramp, ivec2(ramp_index, 0), 0).r + 0.5
        );
        glyph_index = clamp(
            glyph_index,
            0,
            max(u_character_count - 1, 0)
        );
    } else {
        vec4 selection = texelFetch(
            u_cell_texture,
            ivec2(cell_index),
            0
        );
        cell_color = selection.rgb;
        glyph_index = clamp(
            int(selection.a + 0.5),
            0,
            max(u_character_count - 1, 0)
        );
    }

    vec4 glyph_rect = texelFetch(
        u_glyph_rects,
        ivec2(glyph_index, 0),
        0
    );
    vec2 cell_uv_min = glyph_rect.xy;
    vec2 cell_uv_size = glyph_rect.zw - glyph_rect.xy;
    vec2 crop_min = cell_uv_min + u_glyph_crop.xy * cell_uv_size;
    vec2 crop_max = cell_uv_min + u_glyph_crop.zw * cell_uv_size;
    vec2 half_texel = 0.5 * u_atlas_texel;
    vec2 glyph_uv = mix(crop_min, crop_max, local);
    glyph_uv = clamp(
        glyph_uv,
        crop_min + half_texel,
        crop_max - half_texel
    );
    float glyph_mask = texture(u_glyph_atlas, glyph_uv).r;

    float luminance = dot(cell_color, LUMA_WEIGHTS);
    vec3 monochrome = vec3(luminance);
    vec3 tinted_color = mix(
        monochrome,
        cell_color,
        u_color_intensity
    );
    vec3 glyph_color = clamp(
        tinted_color * u_glyph_gain,
        0.0,
        1.0
    );
    vec4 final_color = mix(
        u_background_color,
        vec4(glyph_color, 1.0),
        glyph_mask
    );

    frag_color = final_color;
}

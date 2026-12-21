#version 330 core

const int MATCH_CORRELATION = 2;
const int MATCH_WEIGHTED_ERROR = 3;

const float WEIGHT_MIN = 0.4;
const float WEIGHT_MAX = 1.6;
const float CORRELATION_WEIGHT = 0.35;
const float AMPLITUDE_WEIGHT = 0.10;
const float CORRELATION_MIN_STD = 0.06;
const float CORRELATION_FULL_STD = 0.16;
const float CORRELATION_MIN_MEAN = 0.06;
const float CORRELATION_FULL_MEAN = 0.18;

uniform sampler2D u_target_texture;
uniform sampler2D u_glyph_templates;
uniform sampler2D u_eye_texture;
uniform vec2 u_resolution;
uniform vec2 u_cell_size;
uniform int u_matching_resolution;
uniform int u_matching_mode;
uniform int u_character_count;

out vec4 frag_color;

vec2 pixel_to_eye_uv(vec2 pixel) {
    return vec2(
        pixel.x / u_resolution.x,
        1.0 - pixel.y / u_resolution.y
    );
}

void main() {
    ivec2 cell = ivec2(gl_FragCoord.xy);
    int resolution = clamp(u_matching_resolution, 2, 16);
    float inverse_resolution = 1.0 / float(resolution);
    float texel_count = float(resolution * resolution);
    ivec2 target_origin = ivec2(
        cell.x * resolution,
        cell.y * resolution
    );

    vec3 color_sum = vec3(0.0);
    float sum_image = 0.0;
    float sum_image_sq = 0.0;
    float sum_weight = 0.0;

    for (int y = 0; y < resolution; ++y) {
        for (int x = 0; x < resolution; ++x) {
            float image_value = texelFetch(
                u_target_texture,
                target_origin + ivec2(x, y),
                0
            ).r;
            vec2 local =
                (vec2(float(x), float(y)) + 0.5)
                * inverse_resolution;
            vec2 pixel =
                (vec2(float(cell.x), float(cell.y)) + local)
                * u_cell_size;
            pixel = clamp(pixel, vec2(0.5), u_resolution - 0.5);
            color_sum += texture(
                u_eye_texture,
                pixel_to_eye_uv(pixel)
            ).rgb;

            float weight = mix(WEIGHT_MIN, WEIGHT_MAX, image_value);
            sum_image += image_value;
            sum_image_sq += image_value * image_value;
            sum_weight += weight;
        }
    }

    vec3 average_color = color_sum / texel_count;
    float mean_image = sum_image / texel_count;
    float variance_image = max(
        sum_image_sq / texel_count - mean_image * mean_image,
        0.0
    );
    float best_score = -1.0e20;
    int best_glyph = 0;

    if (u_matching_mode == MATCH_CORRELATION) {
        float std_image = sqrt(variance_image);
        float image_confidence =
            smoothstep(
                CORRELATION_MIN_STD,
                CORRELATION_FULL_STD,
                std_image
            )
            * smoothstep(
                CORRELATION_MIN_MEAN,
                CORRELATION_FULL_MEAN,
                mean_image
            );

        for (int glyph = 0; glyph < u_character_count; ++glyph) {
            ivec2 glyph_origin = ivec2(glyph * resolution, 0);
            float sum_glyph = 0.0;
            float sum_glyph_sq = 0.0;
            float sum_image_glyph = 0.0;
            float squared_error = 0.0;

            for (int y = 0; y < resolution; ++y) {
                for (int x = 0; x < resolution; ++x) {
                    float glyph_value = texelFetch(
                        u_glyph_templates,
                        glyph_origin + ivec2(x, y),
                        0
                    ).r;
                    float image_value = texelFetch(
                        u_target_texture,
                        target_origin + ivec2(x, y),
                        0
                    ).r;
                    float difference = image_value - glyph_value;
                    sum_glyph += glyph_value;
                    sum_glyph_sq += glyph_value * glyph_value;
                    sum_image_glyph += image_value * glyph_value;
                    squared_error += difference * difference;
                }
            }

            float mean_glyph = sum_glyph / texel_count;
            float variance_glyph = max(
                sum_glyph_sq / texel_count
                    - mean_glyph * mean_glyph,
                0.0
            );
            float std_glyph = sqrt(variance_glyph);
            float glyph_confidence = smoothstep(
                CORRELATION_MIN_STD,
                CORRELATION_FULL_STD,
                std_glyph
            );
            float covariance =
                sum_image_glyph / texel_count
                - mean_image * mean_glyph;
            float correlation = clamp(
                covariance / max(std_image * std_glyph, 1.0e-5),
                -1.0,
                1.0
            );
            float mean_squared_error = squared_error / texel_count;
            float amplitude_score =
                1.0 - abs(mean_image - mean_glyph);
            float score =
                -mean_squared_error
                + image_confidence * (
                    CORRELATION_WEIGHT
                        * correlation
                        * glyph_confidence
                    + AMPLITUDE_WEIGHT * amplitude_score
                );
            if (score > best_score) {
                best_score = score;
                best_glyph = glyph;
            }
        }
    } else if (u_matching_mode == MATCH_WEIGHTED_ERROR) {
        float inverse_weight = 1.0 / max(sum_weight, 1.0e-5);

        for (int glyph = 0; glyph < u_character_count; ++glyph) {
            ivec2 glyph_origin = ivec2(glyph * resolution, 0);
            float weighted_error = 0.0;

            for (int y = 0; y < resolution; ++y) {
                for (int x = 0; x < resolution; ++x) {
                    float glyph_value = texelFetch(
                        u_glyph_templates,
                        glyph_origin + ivec2(x, y),
                        0
                    ).r;
                    float image_value = texelFetch(
                        u_target_texture,
                        target_origin + ivec2(x, y),
                        0
                    ).r;
                    float weight = mix(
                        WEIGHT_MIN,
                        WEIGHT_MAX,
                        image_value
                    );
                    float difference = image_value - glyph_value;
                    weighted_error +=
                        weight * difference * difference;
                }
            }

            float score = -weighted_error * inverse_weight;
            if (score > best_score) {
                best_score = score;
                best_glyph = glyph;
            }
        }
    } else {
        for (int glyph = 0; glyph < u_character_count; ++glyph) {
            ivec2 glyph_origin = ivec2(glyph * resolution, 0);
            float squared_error = 0.0;

            for (int y = 0; y < resolution; ++y) {
                for (int x = 0; x < resolution; ++x) {
                    float glyph_value = texelFetch(
                        u_glyph_templates,
                        glyph_origin + ivec2(x, y),
                        0
                    ).r;
                    float image_value = texelFetch(
                        u_target_texture,
                        target_origin + ivec2(x, y),
                        0
                    ).r;
                    float difference = image_value - glyph_value;
                    squared_error += difference * difference;
                }
            }

            float score = -squared_error / texel_count;
            if (score > best_score) {
                best_score = score;
                best_glyph = glyph;
            }
        }
    }

    frag_color = vec4(average_color, float(best_glyph));
}

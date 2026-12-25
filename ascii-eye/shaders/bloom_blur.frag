#version 330 core

uniform sampler2D u_source_texture;
uniform vec2 u_resolution;
uniform vec2 u_direction;
uniform int u_radius;

out vec4 frag_color;

void main() {
    vec2 uv = gl_FragCoord.xy / u_resolution;
    int radius = clamp(u_radius, 1, 16);
    float sigma = max(float(radius) * 0.5, 0.5);
    float inverse_two_sigma_squared = 0.5 / (sigma * sigma);

    vec3 accumulated = texture(u_source_texture, uv).rgb;
    float weight_sum = 1.0;

    for (int index = 1; index <= radius; ++index) {
        float weight = exp(
            -float(index * index) * inverse_two_sigma_squared
        );
        vec2 offset = u_direction
            * (float(index) / u_resolution);
        accumulated += (
            texture(u_source_texture, uv + offset).rgb
            + texture(u_source_texture, uv - offset).rgb
        ) * weight;
        weight_sum += 2.0 * weight;
    }

    frag_color = vec4(accumulated / weight_sum, 1.0);
}

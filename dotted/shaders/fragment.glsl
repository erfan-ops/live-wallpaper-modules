
#version 330 core

uniform vec2 mouse_pos;
uniform vec2 screen_size;

uniform float time;
uniform float columns;

uniform float base_radius;
uniform float max_radius;

uniform float mouse_radius;

uniform float min_opacity;
uniform float max_opacity;

uniform vec4 bg_color;
uniform vec4 dot_color;

uniform bool noise_enabled;

out vec4 FragColor;

// Animated procedural noise

float hash(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

// Smooth 2D value noise
float valueNoise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));

    return mix(
        mix(a, b, f.x),
        mix(c, d, f.x),
        f.y
    );
}

// Fractal Brownian Motion
float fbm(vec2 p)
{
    float value = 0.0;
    float amplitude = 0.5;

    mat2 rotation = mat2(
        0.8, -0.6,
        0.6,  0.8
    );

    for (int i = 0; i < 5; i++)
    {
        value += valueNoise(p) * amplitude;

        p = rotation * p * 2.0;
        amplitude *= 0.5;
    }

    return value;
}

// Organic animated noise
float noise(vec2 p)
{
    // Large-scale domain warping
    vec2 q;

    q.x = fbm(p * 0.035 + vec2(time * 0.08, 0.0));
    q.y = fbm(p * 0.035 + vec2(5.2, time * 0.06));

    // Main noise field
    float n = fbm(
        p * 0.055 +
        q * 2.5 +
        vec2(time * 0.04, -time * 0.03)
    );

    // Increase contrast to create bold and empty regions
    return smoothstep(0.25, 0.72, n);
}


void main()
{
    // Grid
    float cell_size = screen_size.x / columns;

    vec2 p = gl_FragCoord.xy - screen_size * 0.5;
    p.y = -p.y;

    vec2 cell_pos = mod(
        p + cell_size * 0.5,
        cell_size
    ) - cell_size * 0.5;

    float cell_dist = length(cell_pos);

    // Influence
    float influence;

    if (noise_enabled)
    {
        // Noise independently controls each dot
        vec2 grid_id = floor(
            (p + cell_size * 0.5) / cell_size
        );

        influence = noise(grid_id);
    }
    else
    {
        // Mouse controls the dots
        vec2 mouse = mouse_pos - screen_size * 0.5;
        float mouse_dist = length(p - mouse);

        influence = 0.0;

        if (mouse_radius > 0.0)
        {
            influence = 1.0 - smoothstep(
                0.0,
                mouse_radius,
                mouse_dist
            );
        }
    }

    // Size and opacity use the same influence
    float radius = mix(
        base_radius,
        max_radius,
        influence
    );

    float opacity = mix(
        min_opacity,
        max_opacity,
        influence
    );

    // Circle shape
    float circle = 1.0 - smoothstep(
        radius - 0.5,
        radius + 0.5,
        cell_dist
    );

    // Final color
    float alpha = circle * opacity;

    vec4 color = mix(
        bg_color,
        dot_color,
        alpha
    );

    FragColor = color;
}

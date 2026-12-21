#version 330 core

const float TWO_PI = 6.28318530718;
const float FOV_DEGREES = 35.0;
const float EYE_DISTANCE = 5.5;
const float EYE_RADIUS = 1.25;
const float IRIS_RADIUS = 0.35;
const float PUPIL_RADIUS = 0.20;
const float PUPIL_MARGIN = 0.065;
const float GAZE_DEPTH = 2.2;
const float LID_HALF_WIDTH = 1.00;
const float UPPER_LID_HEIGHT = 0.70;
const float LOWER_LID_HEIGHT = 0.63;
const float LID_VERTICAL_FOLLOW = 0.01;

const vec3 LID_COLOR = vec3(8.0, 2.0, 3.0) / 255.0;
const vec3 EYE_COLOR = vec3(200.0, 200.0, 200.0) / 255.0;
const vec3 VEIN_COLOR = vec3(124.0, 16.0, 22.0) / 255.0;
const vec3 PUPIL_COLOR = vec3(0.0);
const vec3 CRACK_RED = vec3(0.72, 0.022, 0.026);
const vec3 CRACK_PALE = vec3(0.80, 0.62, 0.58);

const vec3 IRIS_INNER_COLOR = vec3(0.80, 0.045, 0.035);
const vec3 IRIS_MID_COLOR = vec3(0.52, 0.012, 0.022);
const vec3 IRIS_RIM_COLOR = vec3(0.055, 0.002, 0.006);

const vec3 WAVE_AMPLITUDES = vec3(0.021, 0.012, 0.008);
const vec3 WAVE_FREQUENCIES = vec3(5.0, 9.0, 13.0);
const vec3 WAVE_PHASES = vec3(0.0, 1.7, 4.2);
const vec3 WAVE_SPEEDS = vec3(0.35, -0.22, 0.18);

uniform vec2 u_resolution;
uniform vec2 u_mouse;
uniform float u_time;

out vec4 frag_color;

float iris_coverage(float local_radius, float local_aa) {
    float signed_distance = local_radius - IRIS_RADIUS;
    return clamp(0.5 - signed_distance / local_aa, 0.0, 1.0);
}

float iris_pulse() {
    return 0.86 + 0.14 * sin(u_time * 1.35);
}

vec3 iris_color(float angle, float radial, out vec3 emission) {
    vec3 color = mix(
        IRIS_INNER_COLOR,
        IRIS_MID_COLOR,
        smoothstep(0.28, 0.70, radial)
    );

    float coarse_fibers = 0.5 + 0.5 * sin(
        angle * 43.0
        + sin(angle * 7.0 + radial * 6.0) * 1.9
        + radial * 8.0
    );
    float fine_fibers = 0.5 + 0.5 * sin(
        angle * 79.0 - radial * 18.0 + 1.3
    );
    float fibers = 0.62 * coarse_fibers + 0.38 * fine_fibers;

    float collarette = smoothstep(0.34, 0.47, radial)
        * (1.0 - smoothstep(0.50, 0.64, radial));
    color += vec3(0.16, 0.025, 0.012)
        * collarette
        * (0.55 + 0.45 * coarse_fibers);
    color *= mix(0.70, 1.22, fibers);

    float inner_glow = 1.0 - smoothstep(0.42, 0.96, radial);
    float fiber_glow = smoothstep(0.24, 0.90, fibers);
    float rim_guard = 1.0 - smoothstep(0.80, 0.98, radial);
    float energy = (
        inner_glow * 0.48
        + fiber_glow * 0.55
        + collarette * 0.65
    ) * rim_guard * iris_pulse();
    vec3 hot_color = mix(
        vec3(1.00, 0.025, 0.012),
        vec3(1.00, 0.25, 0.045),
        clamp(fiber_glow * 0.70 + collarette * 0.50, 0.0, 1.0)
    );
    emission = hot_color * energy;

    float rim = smoothstep(0.82, 1.0, radial);
    return mix(color, IRIS_RIM_COLOR, rim);
}

float hash11(float value) {
    return fract(sin(value * 127.1 + 311.7) * 43758.5453);
}

float vein_layer(
    float angle,
    float radial,
    float sphere_pixel_radius,
    float frequency,
    float phase,
    float reach_min,
    float reach_max,
    float thickness
) {
    float angle_wobble =
        0.070 * sin(angle * 3.0 + radial * 7.5 + phase)
        + 0.030 * sin(angle * 7.0 - radial * 13.0 + phase * 1.7);
    float coordinate = (angle + angle_wobble) * frequency / TWO_PI + phase;
    float line_index = floor(coordinate + 0.5);
    float angular_distance =
        abs(coordinate - line_index) * TWO_PI / frequency;
    float pixel_distance =
        angular_distance * radial * sphere_pixel_radius;

    float line_hash = hash11(mod(line_index, frequency) + phase);
    float reach = mix(reach_min, reach_max, line_hash);
    float taper = smoothstep(reach, reach + 0.10, radial);
    if (taper <= 0.0) {
        return 0.0;
    }

    float width = thickness * mix(0.65, 1.0, line_hash);
    float line = 1.0 - smoothstep(width, width + 1.2, pixel_distance);
    float variation = 0.78 + 0.22 * sin(radial * 34.0 + line_hash * 18.0);
    return line * taper * variation;
}

vec3 sclera_color(
    float angle,
    float radial,
    float sphere_pixel_radius
) {
    float veins = 0.0;

    if (radial >= 0.50) {
        veins = vein_layer(
            angle, radial, sphere_pixel_radius,
            8.0, 0.4, 0.38, 0.68, 1.9
        ) * 0.85;
    }
    if (radial >= 0.52) {
        veins = max(
            veins,
            vein_layer(
                angle, radial, sphere_pixel_radius,
                17.0, 2.3, 0.52, 0.84, 1.15
            ) * 0.60
        );
    }
    if (radial >= 0.72) {
        veins = max(
            veins,
            vein_layer(
                angle, radial, sphere_pixel_radius,
                31.0, 4.6, 0.72, 0.93, 0.65
            ) * 0.34
        );
    }

    return mix(EYE_COLOR, VEIN_COLOR, veins);
}

float pupil_coverage(
    vec2 local_xy,
    float local_radius,
    float local_aa
) {
    float inner_radius = max(PUPIL_RADIUS - PUPIL_MARGIN, 0.0);
    float outer_radius = PUPIL_RADIUS + PUPIL_MARGIN + local_aa;

    if (local_radius <= inner_radius) {
        return 1.0;
    }
    if (local_radius >= outer_radius) {
        return 0.0;
    }

    float angle = atan(local_xy.y, local_xy.x);
    float deformation = dot(
        WAVE_AMPLITUDES,
        sin(
            WAVE_FREQUENCIES * angle
            + WAVE_PHASES
            + WAVE_SPEEDS * u_time
        )
    );
    float signed_distance = local_radius - (PUPIL_RADIUS + deformation);
    return clamp(0.5 - signed_distance / local_aa, 0.0, 1.0);
}

float lid_edge_jitter(float u, float phase) {
    float coarse = hash11(floor(u * 52.0) + phase) - 0.5;
    float fine = hash11(floor(u * 127.0) + phase * 2.7) - 0.5;
    return coarse * 0.014 + fine * 0.005;
}

float eyelid_opening_px(
    vec2 eye_screen,
    float sphere_pixel_radius
) {
    float u = eye_screen.x;
    float arch = max(
        1.0 - pow(abs(u) / LID_HALF_WIDTH, 1.7),
        0.0
    );
    float edge_fade = smoothstep(0.0, 0.18, arch);
    float upper = -UPPER_LID_HEIGHT * pow(arch, 0.82)
        + lid_edge_jitter(u, 7.3) * edge_fade;
    float lower = LOWER_LID_HEIGHT * pow(arch, 0.88)
        + lid_edge_jitter(u, 21.7) * edge_fade;
    float opening_units = min(
        min(eye_screen.y - upper, lower - eye_screen.y),
        LID_HALF_WIDTH - abs(u)
    );
    return opening_units * sphere_pixel_radius;
}

vec2 crack_layer(
    float angle,
    float radial,
    float sphere_pixel_radius,
    float frequency,
    float phase,
    float reach_min,
    float reach_max,
    float thickness
) {
    float spacing = TWO_PI / frequency;
    float base_coordinate = angle / spacing + phase;
    float line_index = floor(base_coordinate + 0.5);
    float base_offset = (base_coordinate - line_index) * spacing;
    float wrapped_index = mod(line_index, frequency);
    float line_hash = hash11(wrapped_index + phase);
    float reach = mix(
        reach_min,
        reach_max,
        hash11(line_hash * 37.0 + phase)
    );
    float taper = smoothstep(reach, reach + 0.12, radial);
    if (taper <= 0.0) {
        return vec2(0.0);
    }

    float t1 = radial * 5.2 + line_hash * 9.0;
    float segment1 = floor(t1);
    float kink1 = mix(
        hash11(segment1 + phase * 3.1),
        hash11(segment1 + 1.0 + phase * 3.1),
        fract(t1)
    ) - 0.5;
    float t2 = radial * 12.0 + line_hash * 5.0;
    float segment2 = floor(t2);
    float kink2 = mix(
        hash11(segment2 + 17.0 + phase),
        hash11(segment2 + 18.0 + phase),
        fract(t2)
    ) - 0.5;
    float zigzag = kink1 * 0.58 + kink2 * 0.27;
    float angular_distance = abs(base_offset - zigzag * spacing);
    float pixel_distance =
        angular_distance * radial * sphere_pixel_radius;
    float width = thickness * mix(0.65, 1.15, line_hash);
    float core = 1.0 - smoothstep(width, width + 1.0, pixel_distance);
    float glow = 1.0 - smoothstep(width, width + 9.0, pixel_distance);
    float variation = 0.74 + 0.26 * sin(
        radial * 25.0 + line_hash * 17.0
    );
    return vec2(core, glow) * taper * variation;
}

vec3 wall_color(vec2 eye_screen, float sphere_pixel_radius) {
    float radial = length(eye_screen);
    vec3 color = LID_COLOR;
    if (radial < 0.55) {
        return color;
    }

    float angle = atan(eye_screen.y, eye_screen.x);
    vec2 cracks = vec2(0.0);

    vec2 primary = crack_layer(
        angle, radial, sphere_pixel_radius,
        9.0, 0.7, 0.55, 1.08, 1.8
    );
    cracks = vec2(primary.x, primary.y);

    if (radial >= 0.78) {
        vec2 secondary = crack_layer(
            angle, radial, sphere_pixel_radius,
            21.0, 2.9, 0.78, 1.50, 1.10
        );
        cracks.x = max(cracks.x, secondary.x * 0.82);
        cracks.y = max(cracks.y, secondary.y * 0.68);
    }
    if (radial >= 1.05) {
        vec2 fine = crack_layer(
            angle, radial, sphere_pixel_radius,
            43.0, 4.7, 1.05, 1.90, 0.65
        );
        cracks.x = max(cracks.x, fine.x * 0.55);
        cracks.y = max(cracks.y, fine.y * 0.42);
    }

    float pulse = 0.5 + 0.5 * sin(radial * 17.0 + angle * 3.0 + 1.1);
    float pale = smoothstep(0.68, 0.90, pulse);
    vec3 crack_color = mix(CRACK_RED, CRACK_PALE, pale * 0.76);

    color += CRACK_RED * cracks.y * 0.14;
    return mix(color, crack_color, cracks.x * 0.92);
}

void main() {
    vec2 pixel = vec2(
        gl_FragCoord.x,
        u_resolution.y - gl_FragCoord.y
    );
    float aspect = u_resolution.x / u_resolution.y;
    float tan_half_fov = tan(radians(FOV_DEGREES * 0.5));

    vec2 ndc = vec2(
        pixel.x / u_resolution.x * 2.0 - 1.0,
        1.0 - pixel.y / u_resolution.y * 2.0
    );
    vec2 ray_xy = ndc * vec2(aspect, 1.0) * tan_half_fov;
    float pixel_tangent = 2.0 * tan_half_fov / u_resolution.y;

    float tangent_radius = EYE_RADIUS / sqrt(
        EYE_DISTANCE * EYE_DISTANCE - EYE_RADIUS * EYE_RADIUS
    );
    float sphere_pixel_radius = tangent_radius / pixel_tangent;
    vec2 screen_offset_px = pixel - u_resolution * 0.5;
    vec2 eye_screen = screen_offset_px / sphere_pixel_radius;

    float silhouette_edge_px =
        (length(eye_screen) - 1.0) * sphere_pixel_radius;
    float silhouette_mask = clamp(0.5 - silhouette_edge_px, 0.0, 1.0);
    vec2 mouse_ndc = vec2(
        u_mouse.x / u_resolution.x * 2.0 - 1.0,
        1.0 - u_mouse.y / u_resolution.y * 2.0
    );
    float lid_vertical_shift =
        -LID_VERTICAL_FOLLOW * clamp(mouse_ndc.y, -1.0, 1.0);
    vec2 opening_screen = eye_screen - vec2(0.0, lid_vertical_shift);
    float opening_px = eyelid_opening_px(
        opening_screen,
        sphere_pixel_radius
    );
    float opening_mask = clamp(0.5 + opening_px, 0.0, 1.0);
    float eye_visibility = silhouette_mask * opening_mask;

    vec3 color = LID_COLOR;
    if (eye_visibility < 1.0) {
        color = wall_color(eye_screen, sphere_pixel_radius);
    }

    if (eye_visibility > 0.0) {
        vec3 eye_center = vec3(0.0, 0.0, -EYE_DISTANCE);
        vec3 ray_direction = normalize(vec3(ray_xy, -1.0));
        vec3 oc = -eye_center;
        float b = dot(oc, ray_direction);
        float c = dot(oc, oc) - EYE_RADIUS * EYE_RADIUS;
        float intersection = max(b * b - c, 0.0);
        vec3 hit_position = ray_direction * (-b - sqrt(intersection));
        vec3 normal = normalize(hit_position - eye_center);

        float gaze_plane_scale =
            tan_half_fov * (EYE_DISTANCE - GAZE_DEPTH);
        vec3 forward = normalize(vec3(
            mouse_ndc.x * aspect * gaze_plane_scale,
            mouse_ndc.y * gaze_plane_scale,
            GAZE_DEPTH
        ));
        vec3 right = normalize(cross(vec3(0.0, 1.0, 0.0), forward));
        vec3 up = cross(forward, right);
        vec3 local_normal = vec3(
            dot(normal, right),
            dot(normal, up),
            dot(normal, forward)
        );

        float local_radius = length(local_normal.xy);
        float local_angle = atan(local_normal.y, local_normal.x);
        float local_aa = 1.0 / max(sphere_pixel_radius, 1.0);

        float iris_mask = iris_coverage(local_radius, local_aa);
        float pupil_mask = pupil_coverage(
            local_normal.xy,
            local_radius,
            local_aa
        );

        vec3 iris_emission = vec3(0.0);
        vec3 surface_color;
        if (pupil_mask >= 1.0) {
            surface_color = PUPIL_COLOR;
        } else {
            vec3 iris_glow;
            vec3 iris = iris_color(
                local_angle,
                clamp(local_radius / IRIS_RADIUS, 0.0, 1.0),
                iris_glow
            );
            iris_emission = iris_glow * iris_mask;
            if (iris_mask >= 1.0) {
                surface_color = iris;
            } else {
                vec3 sclera = sclera_color(
                    local_angle,
                    local_radius,
                    sphere_pixel_radius
                );
                sclera = mix(sclera, iris, iris_mask);
                surface_color = mix(sclera, PUPIL_COLOR, pupil_mask);
            }
        }

        float iris_halo = exp(
            -max(local_radius - IRIS_RADIUS, 0.0) * 11.0
        ) * (1.0 - iris_mask) * iris_pulse();

        vec3 light_direction = normalize(vec3(-0.42, 0.62, 0.66));
        vec3 fill_direction = normalize(vec3(0.55, -0.25, 0.80));
        float diffuse = max(dot(normal, light_direction), 0.0);
        float fill = max(dot(normal, fill_direction), 0.0);
        float limb = smoothstep(0.55, 1.0, 1.0 - normal.z);
        float shade = 0.48 + 0.48 * diffuse + 0.07 * fill;
        shade *= 1.0 - 0.34 * limb;

        vec3 view_direction = normalize(-hit_position);
        vec3 reflect_direction = reflect(-view_direction, normal);
        float ndotv = max(dot(normal, view_direction), 0.0);

        float fresnel = pow(1.0 - ndotv, 4.0);
        float env_up = clamp(reflect_direction.y * 2.2, -1.0, 1.0);
        float sky = smoothstep(-0.20, 0.90, env_up);
        vec3 env_color = mix(
            vec3(0.035, 0.015, 0.020),
            vec3(0.42, 0.50, 0.64),
            sky
        );

        vec3 eye_color = surface_color * shade;
        eye_color += env_color * (0.055 + 0.42 * fresnel);
        eye_color += vec3(1.0, 0.05, 0.02) * iris_halo * 0.26;

        float lid_shadow =
            0.48 + 0.52 * smoothstep(0.0, 30.0, opening_px);
        eye_color *= lid_shadow;
        eye_color += iris_emission * (0.72 + 0.28 * lid_shadow);
        color = mix(color, eye_color, eye_visibility);
    }

    float rim_distance = abs(opening_px);
    if (rim_distance < 12.0) {
        float rim_noise = 0.5 + 0.5 * sin(
            eye_screen.x * 41.0 + eye_screen.y * 29.0 + 0.7
        );
        float rim_wave = 0.5 + 0.5 * sin(
            eye_screen.x * 17.0
            - eye_screen.y * 19.0
            + rim_noise * 2.4
        );
        float rim_break = 0.45 + 0.55 * smoothstep(0.25, 0.65, rim_wave);
        float rim_core =
            (1.0 - smoothstep(0.6, 2.8, rim_distance)) * rim_break;
        float rim_glow =
            (1.0 - smoothstep(0.6, 11.0, rim_distance))
            * (0.35 + 0.65 * rim_break);
        vec3 rim_color = mix(
            CRACK_RED,
            CRACK_PALE,
            smoothstep(0.55, 0.85, rim_noise) * 0.80
        );
        color += CRACK_RED * rim_glow * 0.18;
        color = mix(color, rim_color, rim_core * 0.85);
    }

    frag_color = vec4(color, 1.0);
}

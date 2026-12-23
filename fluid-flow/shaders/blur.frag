#version 330 core

in vec2 vUv;
in vec2 vL;
in vec2 vR;

uniform sampler2D uTexture;

out vec4 FragColor;

void main() {
    vec4 sum = texture(uTexture, vUv) * 0.29411764;
    sum += texture(uTexture, vL) * 0.35294117;
    sum += texture(uTexture, vR) * 0.35294117;
    FragColor = sum;
}

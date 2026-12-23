#version 330 core

in vec2 vUv;

uniform sampler2D uTexture;
uniform float value;

out vec4 FragColor;

void main() {
    FragColor = value * texture(uTexture, vUv);
}

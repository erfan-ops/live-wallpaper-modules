#version 330 core
in vec2 texCoord;
out vec4 FragColor;

uniform sampler2D bgTexture;

void main() {
    FragColor = texture(bgTexture, texCoord);
}

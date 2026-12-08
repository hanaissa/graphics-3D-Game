#version 330 core

out vec4 FragColor;
in vec2 TexCoord;

uniform vec3 color;
uniform bool useTexture;
uniform sampler2D buttonTexture;

void main() {
    if (useTexture) {
        vec4 artwork = texture(buttonTexture, TexCoord);
        FragColor = vec4(artwork.rgb * color, artwork.a);
    }
    else {
        FragColor = vec4(color, 1.0);
    }
}

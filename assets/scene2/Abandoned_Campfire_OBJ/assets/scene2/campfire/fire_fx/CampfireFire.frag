#version 330 core
// Upload the PNG exactly as read (stb_image: do NOT flip rows for this texture).
in vec2 frameUV;
out vec4 FragColor;
uniform sampler2D atlas;
void main() {
    // Use the first tile, inside its four-pixel padding.
    vec2 pixel = vec2(4.5) + vec2(frameUV.x, 1.0 - frameUV.y) * vec2(175.0, 215.0);
    vec4 c = texture(atlas, pixel / vec2(1472.0, 896.0));
    if (c.a < .005) discard;
    FragColor = vec4(c.rgb * c.a, c.a);
}

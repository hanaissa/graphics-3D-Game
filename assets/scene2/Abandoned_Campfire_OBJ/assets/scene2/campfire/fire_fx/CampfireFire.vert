#version 330 core
// Unit quad vertex coordinates: (0,0) lower left .. (1,1) upper right.
layout (location=0) in vec2 corner;
uniform mat4 viewProjection;
uniform vec3 fireBase;     // Fire card bottom, world position; ~0.062 m above campfire floor.
uniform vec3 cardRight;
uniform vec3 cardSize;
out vec2 frameUV;
void main() {
    vec3 pos = fireBase + cardRight * ((corner.x - 0.5) * cardSize.x)
      + vec3(0.0, corner.y * cardSize.y, 0.0);
    gl_Position = viewProjection*vec4(pos,1.);
    frameUV = corner;
}

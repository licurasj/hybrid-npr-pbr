#version 410 core

// Shadow pass: puts each point where the light sees it
// Only the depth is kept. The texture coordinates and the vertex color go on so cut-out parts can
// leave out the same pixels as in the lighting pass.

layout(location = 0) in vec3 position;
layout(location = 2) in vec2 uv;
layout(location = 4) in vec2 uv1;
layout(location = 5) in vec4 color;

uniform mat4 uModel;
uniform mat4 uLightMatrix;
uniform vec2 uUvScale;  // how many times the textures repeat, 1 for model files

out vec2 texCoord;
out vec2 texCoord1;
out vec4 vertexColor;

void main() {
  // The texture coordinates are scaled here, so every texture of the material repeats the same way
  texCoord = uv * uUvScale;
  texCoord1 = uv1 * uUvScale;
  vertexColor = color;
  gl_Position = uLightMatrix * uModel * vec4(position, 1.0);
}

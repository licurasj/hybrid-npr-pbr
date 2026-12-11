#version 410 core

// Outline pass (inverted hull): the model drawn again, every corner pushed out along its normal
// Only the back faces of this bigger shell are drawn, so it shows as a band around the model
// Texture coordinates and vertex color go on for the alpha cutoff of cut-out parts

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 4) in vec2 uv1;
layout(location = 5) in vec4 color;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform vec2 uUvScale;        // how many times the textures repeat, 1 for model files
uniform float uOutlineWidth;  // how far each corner is pushed out, in world units

out vec2 texCoord;
out vec2 texCoord1;
out vec4 vertexColor;

void main() {
  texCoord = uv * uUvScale;
  texCoord1 = uv1 * uUvScale;
  vertexColor = color;

  // The push is done in world space, so the line grows when the camera comes closer, like the model
  vec4 world = uModel * vec4(position, 1.0);
  // Normal matrix: transpose(inverse(model))
  vec3 worldNormal = normalize(mat3(transpose(inverse(uModel))) * normal);
  world.xyz += worldNormal * uOutlineWidth;

  gl_Position = uProjection * uView * world;
}

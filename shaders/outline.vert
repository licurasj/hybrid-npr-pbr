#version 410 core

// Outline pass (inverted hull): the model is drawn a second time, every corner pushed out along
// its normal. Only the back faces of this bigger shell are drawn (the front faces are culled), so
// it shows as a dark band just outside the model's edge and hides behind the model everywhere else.
// The texture coordinates and the vertex color go on so cut-out parts leave out the pixels below
// the same alpha cutoff as in the lighting pass (without its smooth cut-out edges).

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
  vec3 worldNormal = normalize(mat3(transpose(inverse(uModel))) * normal);
  world.xyz += worldNormal * uOutlineWidth;

  gl_Position = uProjection * uView * world;
}

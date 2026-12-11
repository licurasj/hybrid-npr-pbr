#version 410 core

// Model vertices for the hybrid shader
// Position, normal and tangent go on in world space, where the lighting is done
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec4 tangent;  // xyz the way U grows, w is 1 or -1, or 0 without tangents
layout(location = 4) in vec2 uv1;
layout(location = 5) in vec4 color;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform vec2 uUvScale;  // how many times the textures repeat, 1 for model files

out vec3 worldPos;
out vec3 worldNormal;
out vec4 worldTangent;
out vec2 texCoord;
out vec2 texCoord1;
out vec4 vertexColor;

void main() {
  vec4 world = uModel * vec4(position, 1.0);
  worldPos = world.xyz;

  // Normal matrix, transpose(inverse(model)): keeps normals correct under uneven scale
  worldNormal = mat3(transpose(inverse(uModel))) * normal;
  // The tangent lies along the surface, so it turns with the model matrix itself.
  // Its fourth number is a sign, or 0 for no tangents, and stays as it is.
  worldTangent = vec4(mat3(uModel) * tangent.xyz, tangent.w);
  // The texture coordinates are scaled here, so every texture of the material repeats the same way
  texCoord = uv * uUvScale;
  texCoord1 = uv1 * uUvScale;
  vertexColor = color;

  gl_Position = uProjection * uView * world;
}

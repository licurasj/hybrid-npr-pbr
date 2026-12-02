#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

#include "texture.h"

// How the alpha (transparency) value of a material is used, as in glTF
// Opaque ignores it, Mask cuts away pixels below the cutoff and Blend mixes with what is behind.
enum AlphaMode { ALPHA_OPAQUE, ALPHA_MASK, ALPHA_BLEND };

// One texture of a material and how to read it
// The image is uploaded with these settings already, so they are kept here only to look at.
// uvSet says which set of texture coordinates of the mesh it uses: 0 or 1.
struct MaterialTexture {
  GLuint id = 0;
  int uvSet = 0;
  TextureSettings settings;
};

// Everything one material of a model file says about its surface
// These are the glTF material inputs. The renderer uses all of them: base color, metallic,
// roughness, normal map, occlusion, emissive and the alpha and double-sided settings (Blend is
// drawn like Opaque for now).
// Each texture is multiplied by its factor in the shader.
struct Material {
  // Base color and its texture (RGBA)
  glm::vec4 baseColorFactor = glm::vec4(1.0f);
  MaterialTexture baseColorTexture;

  // glTF keeps roughness in the green channel and metallic in the blue channel of one texture
  float metallicFactor = 1.0f;
  float roughnessFactor = 1.0f;
  MaterialTexture metallicRoughnessTexture;

  // Normal map, id 0 when the material has none (a white texture would bend the normals)
  // The scale multiplies the sideways part of each normal read from it (glTF normalTexture.scale).
  MaterialTexture normalTexture;
  float normalScale = 1.0f;

  // Ambient occlusion in the red channel: how much light reaches into creases
  MaterialTexture occlusionTexture;
  float occlusionStrength = 1.0f;

  // Light the surface gives off by itself
  glm::vec3 emissiveFactor = glm::vec3(0.0f);
  MaterialTexture emissiveTexture;

  // How many times the textures repeat along U and V, 1 for model files
  // Only the sphere's texture sets use other values, so their tiles are not stretched huge.
  glm::vec2 uvScale = glm::vec2(1.0f);

  AlphaMode alphaMode = ALPHA_OPAQUE;
  float alphaCutoff = 0.5f;
  bool doubleSided = false;
};

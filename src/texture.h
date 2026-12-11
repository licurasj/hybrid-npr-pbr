#pragma once

#include <glad/gl.h>

#include <string>

#include <glm/glm.hpp>

// How a texture is read, with the OpenGL values (glTF files use the same numbers)
// Wrap is for texture coordinates outside 0 to 1, filter is how pixels are blended
// The defaults are used when a file says nothing
struct TextureSettings {
  GLint wrapS = GL_REPEAT;                    // along U
  GLint wrapT = GL_REPEAT;                    // along V
  GLint minFilter = GL_LINEAR_MIPMAP_LINEAR;  // when the texture is drawn smaller than it is
  GLint magFilter = GL_LINEAR;                // when the texture is drawn larger than it is

  // True for color textures (base color, emissive), stored as sRGB and made linear by the GPU
  // Data textures (metallic-roughness, normal, occlusion) stay false
  bool srgb = false;
};

// The 2D textures below are 8 bits per channel RGBA, and images are not flipped
// Each function returns 0 if the image could not be read, after printing why

// Load an image file such as a PNG or JPEG into a texture
GLuint loadTextureFile(const std::string& path, const TextureSettings& settings);

// Load an image file that is already in memory, for example one stored inside a .glb file
// The name is only used in the printed messages
GLuint loadTextureMemory(const unsigned char* data, int size, const std::string& name,
                         const TextureSettings& settings);

// Make a texture from RGBA pixels, 4 bytes per pixel, first row first
GLuint createTexture(const unsigned char* pixels, int width, int height, const TextureSettings& settings);

// Make a 1 x 1 white texture, used when a material has no texture of some kind
// so the shader can always read a texture and multiply it by the factor
GLuint createWhiteTexture();


// Environment images

// Width and height of each cube face made from an environment image, in pixels
// A 2048 x 1024 panorama has about as many pixels around its middle as four faces of 512.
const int ENVIRONMENT_FACE_SIZE = 512;

// Number of spherical harmonics numbers for the sky's fill light: 1 + 3 + 5 for orders 0, 1, 2
// shaders/npr_terms.glsl has the same count (uSkyLight); change both together.
const int SKY_LIGHT_COUNT = 9;

// A cubemap made from an environment image, and how many mip levels it has
// GLSL 4.10 cannot ask a texture for its number of levels, so the count is kept here
// The irradiance and prefiltered maps stay 0 until made from the cubemap, see environment.h
struct EnvironmentMap {
  GLuint cubemap = 0;
  int mipCount = 0;
  GLuint irradiance = 0;       // fill light for each normal direction
  GLuint prefiltered = 0;      // reflections, one mip level per roughness step
  int prefilteredMipCount = 0;
  // The sky's fill light as 9 spherical harmonics numbers, one color each
  // Only the banded toon ambient uses them
  glm::vec3 skyLight[SKY_LIGHT_COUNT] = {};
  // Luminance of the brightest fill light in any direction, before the Intensity slider
  // The banded toon ambient divides by it
  float brightestFill = 0.0f;
};

// Load a .hdr panorama (equirectangular: 360 degrees across, 180 down) and turn it into a cubemap
// with faceSize x faceSize pixels per face and a full mip chain; values stay linear, 16-bit floats
// Returns a map with cubemap 0 if the file could not be read, after printing why
EnvironmentMap loadEnvironmentMap(const std::string& path, int faceSize);

// Make a 1 x 1 cubemap of one linear color, used when no environment image can be read
EnvironmentMap createPlainEnvironmentMap(float value);

// Free the cubemap and the maps made from it
void deleteEnvironmentMap(EnvironmentMap& map);

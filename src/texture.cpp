#include "texture.h"

#include <cmath>
#include <cstdio>
#include <vector>

#include <glm/glm.hpp>

// stb_image is a single header library. Its code is compiled here, in this one file only.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>


// Make a texture from RGBA pixels, 4 bytes per pixel, first row first
GLuint createTexture(const unsigned char* pixels, int width, int height, const TextureSettings& settings) {
  GLuint texture;
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  // Color textures are stored as sRGB and data textures as plain values
  GLint format = settings.srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
  glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

  // Smaller copies of the image for when the texture is far away
  // They are made every time, even if the filter below does not use them.
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, settings.minFilter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, settings.magFilter);

  // What happens to texture coordinates outside 0 to 1
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, settings.wrapS);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, settings.wrapT);

  glBindTexture(GL_TEXTURE_2D, 0);
  return texture;
}


// Load an image file into a texture
GLuint loadTextureFile(const std::string& path, const TextureSettings& settings) {
  // The last argument asks stb for 4 channels, so every image comes back as RGBA
  int width, height, channels;
  unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
  if (pixels == nullptr) {
    std::printf("Could not read the image %s: %s\n", path.c_str(), stbi_failure_reason());
    return 0;
  }
  std::printf("  Texture %s: %d x %d, %d channels in the file\n", path.c_str(), width, height, channels);

  GLuint texture = createTexture(pixels, width, height, settings);
  stbi_image_free(pixels);
  return texture;
}


// Load an image file that is already in memory
GLuint loadTextureMemory(const unsigned char* data, int size, const std::string& name,
                         const TextureSettings& settings) {
  int width, height, channels;
  unsigned char* pixels = stbi_load_from_memory(data, size, &width, &height, &channels, 4);
  if (pixels == nullptr) {
    std::printf("Could not read the image %s: %s\n", name.c_str(), stbi_failure_reason());
    return 0;
  }
  std::printf("  Texture %s (inside the file, %d bytes): %d x %d, %d channels\n", name.c_str(), size, width,
              height, channels);

  GLuint texture = createTexture(pixels, width, height, settings);
  stbi_image_free(pixels);
  return texture;
}


// Make a 1 x 1 white texture
GLuint createWhiteTexture() {
  unsigned char white[4] = { 255, 255, 255, 255 };
  return createTexture(white, 1, 1, TextureSettings());
}


// Environment images

// Largest value a 16-bit float can hold
// The sun in a sky image can be brighter than that, and it would turn into infinity.
const float HALF_FLOAT_MAX = 65504.0f;


// Direction through the middle of one pixel of a cube face
// a and b go from -1 to 1 across the face: a changes with the column (left to right) and b with
// the row (top to bottom).
// The face order and the signs are the OpenGL cubemap layout (the table in the OpenGL 4.1
// specification, section 3.8.10): the first row of each face is b = -1.
static glm::vec3 cubeFaceDirection(int face, float a, float b) {
  glm::vec3 d;
  if (face == 0) {
    d = glm::vec3(1.0f, -b, -a);   // +X
  } else if (face == 1) {
    d = glm::vec3(-1.0f, -b, a);   // -X
  } else if (face == 2) {
    d = glm::vec3(a, 1.0f, b);     // +Y
  } else if (face == 3) {
    d = glm::vec3(a, -1.0f, -b);   // -Y
  } else if (face == 4) {
    d = glm::vec3(a, -b, 1.0f);    // +Z
  } else {
    d = glm::vec3(-a, -b, -1.0f);  // -Z
  }
  return glm::normalize(d);
}


// Read the panorama in a direction, blending the four closest pixels
// u goes once around the horizon and v from straight up (0) to straight down (1).
// stb_image gives the top row of the image first, so v = 0 is the first row.
// Across the image the pixels wrap around, from top to bottom they stop at the edge.
static glm::vec3 samplePanorama(const float* pixels, int width, int height, glm::vec3 d) {
  const float PI = 3.14159265f;
  float u = 0.5f + std::atan2(d.z, d.x) / (2.0f * PI);
  float v = std::acos(glm::clamp(d.y, -1.0f, 1.0f)) / PI;

  // Pixel centers sit at half steps, so 0.5 is taken off before splitting into the whole
  // pixel and the part between two pixels
  float x = u * width - 0.5f;
  float y = v * height - 0.5f;
  int x0 = (int)std::floor(x);
  int y0 = (int)std::floor(y);
  float fx = x - x0;
  float fy = y - y0;

  glm::vec3 result(0.0f);
  for (int j = 0; j < 2; j++) {
    for (int i = 0; i < 2; i++) {
      int px = ((x0 + i) % width + width) % width;
      int py = glm::clamp(y0 + j, 0, height - 1);
      float weight = (i == 1 ? fx : 1.0f - fx) * (j == 1 ? fy : 1.0f - fy);
      const float* p = pixels + 3 * (py * width + px);
      result += weight * glm::vec3(p[0], p[1], p[2]);
    }
  }
  return result;
}


// Fill light of the sky as 9 numbers: a spherical harmonics fit
// From Ramamoorthi and Hanrahan 2001, "An Efficient Representation for Irradiance Environment
// Maps". Fill light changes slowly with the direction, so 9 smooth functions describe it to
// about 1 % on average (the paper). The banded toon ambient uses this smooth formula instead of
// the irradiance map, whose small sampling noise bent its band edges.

// The 9 functions at direction d (the paper's equation 3), in the order
// Y00, Y1-1, Y10, Y11, Y2-2, Y2-1, Y20, Y21, Y22
// shaders/npr_terms.glsl has the same formula in skyLightAlong; change both together.
static void skyLightBasis(glm::vec3 d, float basis[SKY_LIGHT_COUNT]) {
  basis[0] = 0.282095f;
  basis[1] = 0.488603f * d.y;
  basis[2] = 0.488603f * d.z;
  basis[3] = 0.488603f * d.x;
  basis[4] = 1.092548f * d.x * d.y;
  basis[5] = 1.092548f * d.y * d.z;
  basis[6] = 0.315392f * (3.0f * d.z * d.z - 1.0f);
  basis[7] = 1.092548f * d.x * d.z;
  basis[8] = 0.546274f * (d.x * d.x - d.y * d.y);
}

// Fill light in direction d from the 9 numbers: each number times its function, added up
// The sum can dip a little below 0 opposite a very bright sun, so it is kept at 0 or more.
static glm::vec3 skyLightAlong(const glm::vec3 skyLight[SKY_LIGHT_COUNT], glm::vec3 d) {
  float basis[SKY_LIGHT_COUNT];
  skyLightBasis(d, basis);
  glm::vec3 light(0.0f);
  for (int i = 0; i < SKY_LIGHT_COUNT; i++) {
    light += skyLight[i] * basis[i];
  }
  return glm::max(light, glm::vec3(0.0f));
}

// Fit the 9 numbers to a panorama, so they give its fill light
// First the light coming in is fitted (the paper's equation 10 as a sum): every pixel adds its
// color times each function in its direction, times the part of the sphere it covers. A pixel in
// a row at angle theta from straight up covers (pi / height) * (2 pi / width) * sin(theta), less
// toward the top and bottom. Colors are lowered to the 16-bit float limit first, like the
// cubemap, so the fit sees the same sky as the irradiance map.
// Then the numbers of order l are multiplied by A_l (equation 9: pi, 2 pi / 3 and pi / 4), which
// turns light coming in into fill light, and divided by pi, because the irradiance map stores
// fill light / pi too.
static void projectSkyLight(const float* pixels, int width, int height, glm::vec3 skyLight[SKY_LIGHT_COUNT]) {
  const float PI = 3.14159265f;
  for (int i = 0; i < SKY_LIGHT_COUNT; i++) {
    skyLight[i] = glm::vec3(0.0f);
  }
  float basis[SKY_LIGHT_COUNT];
  for (int y = 0; y < height; y++) {
    // theta is the same for the whole row, so its sine and cosine are worked out once per row
    float theta = PI * (y + 0.5f) / height;
    float sinTheta = std::sin(theta);
    float cosTheta = std::cos(theta);
    float solidAngle = (PI / height) * (2.0f * PI / width) * sinTheta;
    for (int x = 0; x < width; x++) {
      // The direction samplePanorama reads this pixel in
      float phi = 2.0f * PI * ((x + 0.5f) / width - 0.5f);
      glm::vec3 d(sinTheta * std::cos(phi), cosTheta, sinTheta * std::sin(phi));
      const float* p = pixels + 3 * (y * width + x);
      glm::vec3 color = glm::min(glm::vec3(p[0], p[1], p[2]), glm::vec3(HALF_FLOAT_MAX));
      skyLightBasis(d, basis);
      for (int i = 0; i < SKY_LIGHT_COUNT; i++) {
        skyLight[i] += color * basis[i] * solidAngle;
      }
    }
  }
  // A_l / pi is 1 for order 0 (number 0), 2 / 3 for order 1 (numbers 1 to 3) and 1 / 4 for
  // order 2 (numbers 4 to 8)
  for (int i = 0; i < SKY_LIGHT_COUNT; i++) {
    float factor = (i == 0) ? 1.0f : (i < 4) ? 2.0f / 3.0f : 0.25f;
    skyLight[i] *= factor;
  }
}

// Luminance of the brightest fill light the 9 numbers give
// It is checked in the pixel directions of a cube with 32 x 32 pixels per face, which is plenty
// for a formula this smooth. Turning the sky does not change the brightest value.
// The weights are the Rec. 709 luminance weights, the same as luminance() in npr_terms.glsl.
static float brightestSkyLight(const glm::vec3 skyLight[SKY_LIGHT_COUNT]) {
  const int size = 32;
  float brightest = 0.0f;
  for (int f = 0; f < 6; f++) {
    for (int row = 0; row < size; row++) {
      for (int column = 0; column < size; column++) {
        float a = 2.0f * (column + 0.5f) / size - 1.0f;
        float b = 2.0f * (row + 0.5f) / size - 1.0f;
        glm::vec3 light = skyLightAlong(skyLight, cubeFaceDirection(f, a, b));
        float luminance = 0.2126f * light.r + 0.7152f * light.g + 0.0722f * light.b;
        brightest = glm::max(brightest, luminance);
      }
    }
  }
  return brightest;
}


// Load a .hdr panorama and turn it into a cubemap
EnvironmentMap loadEnvironmentMap(const std::string& path, int faceSize) {
  EnvironmentMap map;

  // stbi_loadf gives linear floats for .hdr files, with no gamma step,
  // and the last argument asks for 3 channels, red, green and blue
  int width, height, channels;
  float* pixels = stbi_loadf(path.c_str(), &width, &height, &channels, 3);
  if (pixels == nullptr) {
    std::printf("Could not read the environment image %s: %s\n", path.c_str(), stbi_failure_reason());
    return map;
  }

  glGenTextures(1, &map.cubemap);
  glBindTexture(GL_TEXTURE_CUBE_MAP, map.cubemap);

  // Fill each face pixel by pixel with the panorama color in that pixel's direction
  std::vector<float> face(faceSize * faceSize * 3);
  float brightest = 0.0f;
  for (int f = 0; f < 6; f++) {
    for (int row = 0; row < faceSize; row++) {
      for (int column = 0; column < faceSize; column++) {
        float a = 2.0f * (column + 0.5f) / faceSize - 1.0f;
        float b = 2.0f * (row + 0.5f) / faceSize - 1.0f;
        glm::vec3 color = samplePanorama(pixels, width, height, cubeFaceDirection(f, a, b));
        brightest = glm::max(brightest, glm::max(color.r, glm::max(color.g, color.b)));

        // Values a 16-bit float cannot hold are lowered to its largest value
        color = glm::min(color, glm::vec3(HALF_FLOAT_MAX));
        float* p = &face[3 * (row * faceSize + column)];
        p[0] = color.r;
        p[1] = color.g;
        p[2] = color.b;
      }
    }
    // 16-bit floats like the HDR target, with an alpha channel that is not used
    // RGBA16F is also a format OpenGL 4.1 lets us draw into, which RGB16F is not sure to be.
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA16F, faceSize, faceSize, 0, GL_RGB, GL_FLOAT,
                 face.data());
  }

  // The 9 numbers of the sky's fill light, while the panorama is still in memory
  projectSkyLight(pixels, width, height, map.skyLight);
  map.brightestFill = brightestSkyLight(map.skyLight);
  stbi_image_free(pixels);

  // Smaller copies of each face, each one averaging 2 x 2 pixels of the one before, down to 1 x 1
  // A face of 512 gives 10 levels: 512, 256, ... 2, 1.
  glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
  map.mipCount = 1 + (int)std::floor(std::log2((float)faceSize));

  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

  std::printf("  Environment %s: %d x %d, cube faces %d x %d, %d levels, brightest value %.0f\n",
              path.c_str(), width, height, faceSize, faceSize, map.mipCount, brightest);
  std::printf("  Brightest fill light (9-number fit): %.3f\n", map.brightestFill);
  return map;
}


// Make a 1 x 1 cubemap of one linear color
EnvironmentMap createPlainEnvironmentMap(float value) {
  EnvironmentMap map;
  float color[3] = { value, value, value };
  glGenTextures(1, &map.cubemap);
  glBindTexture(GL_TEXTURE_CUBE_MAP, map.cubemap);
  for (int f = 0; f < 6; f++) {
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA16F, 1, 1, 0, GL_RGB, GL_FLOAT, color);
  }
  map.mipCount = 1;

  // The 9 numbers of an even gray sky, fitted to a small panorama of that gray
  std::vector<float> plain(64 * 32 * 3, value);
  projectSkyLight(plain.data(), 64, 32, map.skyLight);
  map.brightestFill = brightestSkyLight(map.skyLight);

  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
  return map;
}


// Free the cubemap and the maps made from it
// Deleting texture 0 does nothing, so maps that were never made are fine.
void deleteEnvironmentMap(EnvironmentMap& map) {
  glDeleteTextures(1, &map.cubemap);
  glDeleteTextures(1, &map.irradiance);
  glDeleteTextures(1, &map.prefiltered);
  map = EnvironmentMap();
}

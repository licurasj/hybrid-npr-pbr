#pragma once

#include <glad/gl.h>

// Samples per pixel asked for the HDR target, which smooth the jagged edges of the model
// If the driver allows fewer, we ask for that many; it may give more, as long as color and depth match
const int HDR_SAMPLES = 4;

// The HDR target the scene is drawn into
// HDR (high dynamic range) means 16 bit float colors that can go above 1
// The tone mapping pass reads every sample on its own and only then averages them
struct HdrTarget {
  GLuint framebuffer = 0;
  GLuint colorTexture = 0;  // multisample texture, RGBA16F
  GLuint depthBuffer = 0;   // multisample renderbuffer, DEPTH_COMPONENT24

  int width = 0;
  int height = 0;
  int samples = 0;  // how many samples the driver really gave the color texture
};

// Make the color texture and depth buffer for a window of this size in framebuffer pixels
// Prints what is wrong and returns false if OpenGL cannot use them
bool createHdrTarget(HdrTarget& target, int width, int height);

// Make the target again if the window size changed, otherwise do nothing
// Returns false like createHdrTarget
bool resizeHdrTarget(HdrTarget& target, int width, int height);

// Free the texture and the buffers
void deleteHdrTarget(HdrTarget& target);


// The shadow map: a depth image of the scene seen from the light
// Each texel keeps the depth of the nearest surface, from 0 (near side of the light's box) to 1
// A read with the depth compare on gives 1 where a point is lit and 0 where it is hidden
struct ShadowMap {
  GLuint framebuffer = 0;
  GLuint depthTexture = 0;  // DEPTH_COMPONENT24, size x size
  int size = 0;
};

// Make the depth texture and its framebuffer, size x size texels
// Prints what is wrong and returns false if OpenGL cannot use them
bool createShadowMap(ShadowMap& shadowMap, int size);

// Make the shadow map again if the size changed, otherwise do nothing
// Returns false like createShadowMap
bool resizeShadowMap(ShadowMap& shadowMap, int size);

// Free the texture and the framebuffer
void deleteShadowMap(ShadowMap& shadowMap);

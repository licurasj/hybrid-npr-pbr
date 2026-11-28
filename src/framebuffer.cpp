#include "framebuffer.h"

#include <algorithm>
#include <cstdio>


// Print why a framebuffer is not complete
// Returns true if it is complete.
static bool checkFramebuffer(const char* name) {
  GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  if (status == GL_FRAMEBUFFER_COMPLETE) {
    return true;
  }
  const char* reason = "unknown reason";
  if (status == GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT) {
    reason = "an attachment cannot be drawn into";
  } else if (status == GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT) {
    reason = "nothing is attached";
  } else if (status == GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE) {
    reason = "the attachments have different sample counts";
  } else if (status == GL_FRAMEBUFFER_UNSUPPORTED) {
    reason = "this format combination is not supported by the driver";
  }
  std::printf("The %s framebuffer cannot be used: %s (status 0x%x)\n", name, reason, status);
  return false;
}


// Make the multisample color texture and depth buffer
bool createHdrTarget(HdrTarget& target, int width, int height) {
  target.width = width;
  target.height = height;

  // Ask for HDR_SAMPLES, or fewer if the driver cannot make a multisample texture with that many
  GLint maxSamples = 1;
  glGetIntegerv(GL_MAX_COLOR_TEXTURE_SAMPLES, &maxSamples);
  int askedSamples = std::min(HDR_SAMPLES, (int)maxSamples);

  // Color: a multisample texture, so the tone mapping pass can read each sample
  // GL_TRUE keeps the sample positions the same in every pixel, which OpenGL needs
  // when a texture and a renderbuffer are attached together.
  glGenTextures(1, &target.colorTexture);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, target.colorTexture);
  glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, askedSamples, GL_RGBA16F, width, height, GL_TRUE);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);

  // Depth: only used while drawing, so a renderbuffer is enough
  // It needs the same number of samples as the color.
  glGenRenderbuffers(1, &target.depthBuffer);
  glBindRenderbuffer(GL_RENDERBUFFER, target.depthBuffer);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, askedSamples, GL_DEPTH_COMPONENT24, width, height);
  glBindRenderbuffer(GL_RENDERBUFFER, 0);

  glGenFramebuffers(1, &target.framebuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE,
                         target.colorTexture, 0);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, target.depthBuffer);
  bool ok = checkFramebuffer("HDR");

  // The driver may give more samples than asked for, so ask how many the color really has
  // The tone mapping pass reads that many.
  GLint colorSamples = 0;
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, target.colorTexture);
  glGetTexLevelParameteriv(GL_TEXTURE_2D_MULTISAMPLE, 0, GL_TEXTURE_SAMPLES, &colorSamples);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
  target.samples = colorSamples;

  // If it does not work, show what the driver gave each part
  if (!ok) {
    GLint depthSamples = 0;
    glBindRenderbuffer(GL_RENDERBUFFER, target.depthBuffer);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &depthSamples);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    std::printf("Asked for %d samples, got %d for color and %d for depth\n", askedSamples,
                colorSamples, depthSamples);
  }

  // Back to drawing into the window
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  return ok;
}


// Make the target again when the window has a new size
bool resizeHdrTarget(HdrTarget& target, int width, int height) {
  if (width == target.width && height == target.height) {
    return true;
  }
  deleteHdrTarget(target);
  return createHdrTarget(target, width, height);
}


// Free everything, deleting 0 is allowed and does nothing
void deleteHdrTarget(HdrTarget& target) {
  glDeleteFramebuffers(1, &target.framebuffer);
  glDeleteTextures(1, &target.colorTexture);
  glDeleteRenderbuffers(1, &target.depthBuffer);
  target = HdrTarget();
}


// Make the depth texture of the shadow map and a framebuffer that draws only into it
bool createShadowMap(ShadowMap& shadowMap, int size) {
  shadowMap.size = size;

  // OpenGL keeps an error until it is asked for it, so older ones are cleared first
  while (glGetError() != GL_NO_ERROR) {
  }

  // Without a texture name the settings below would change the default texture, so stop here
  glGenTextures(1, &shadowMap.depthTexture);
  if (shadowMap.depthTexture == 0) {
    std::printf("Could not make the texture of the shadow map\n");
    return false;
  }
  glBindTexture(GL_TEXTURE_2D, shadowMap.depthTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

  // A texture too big for the graphics card's memory gives an error instead of a texture
  bool ok = true;
  if (glGetError() == GL_OUT_OF_MEMORY) {
    std::printf("Not enough graphics memory for a %d x %d shadow map\n", size, size);
    ok = false;
  }

  // Linear filtering with the depth compare on: the card compares nearby texels and mixes the
  // results (how is up to the driver, in practice the four nearest ones), so a read near a shadow
  // edge gives a value between 0 and 1 instead of a hard step.
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  // Outside the map the border depth 1 is read, the far side of the box, so everything there is lit
  float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, white);

  // A read compares the depth it is given with the stored depth: 1 when it is nearer or equal
  // (lit), 0 when it is farther (something is in front of it)
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
  glBindTexture(GL_TEXTURE_2D, 0);

  // The framebuffer the shadow pass draws into
  glGenFramebuffers(1, &shadowMap.framebuffer);
  glBindFramebuffer(GL_FRAMEBUFFER, shadowMap.framebuffer);

  // If the framebuffer could not be made, the window's own framebuffer (number 0)
  // would still be bound here, and the calls below would change the window's settings instead.
  // So check that our framebuffer is really the bound one before going on.
  GLint bound = 0;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
  if (shadowMap.framebuffer == 0 || bound != (GLint)shadowMap.framebuffer) {
    std::printf("Could not make the framebuffer of the %d x %d shadow map\n", size, size);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return false;
  }

  // Only depth is drawn, so there is no color buffer to draw into or read from
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap.depthTexture, 0);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);
  if (!checkFramebuffer("shadow map")) {
    ok = false;
  }

  // Back to drawing into the window
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  return ok;
}


// Make the shadow map again when the map size in the panel changed
// The new map is made first and the old one is freed only once the new one works, so a size the
// graphics card cannot give leaves the old map in use.
bool resizeShadowMap(ShadowMap& shadowMap, int size) {
  if (size == shadowMap.size) {
    return true;
  }
  ShadowMap newMap;
  if (!createShadowMap(newMap, size)) {
    deleteShadowMap(newMap);
    return false;
  }
  deleteShadowMap(shadowMap);
  shadowMap = newMap;
  return true;
}


// Free everything, deleting 0 is allowed and does nothing
void deleteShadowMap(ShadowMap& shadowMap) {
  glDeleteFramebuffers(1, &shadowMap.framebuffer);
  glDeleteTextures(1, &shadowMap.depthTexture);
  shadowMap = ShadowMap();
}

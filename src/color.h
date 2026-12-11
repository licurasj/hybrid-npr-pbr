#pragma once

#include <glm/glm.hpp>

// Turn a color picked by eye (sRGB) into the linear value the shaders compute with
// The last pass turns it back into sRGB for the screen, so it comes out as picked
glm::vec3 srgbToLinear(const glm::vec3& color);

// The same for one channel
float srgbToLinear(float c);

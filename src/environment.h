#pragma once

#include <glad/gl.h>

#include <string>

#include "texture.h"

// The maps of the environment lighting, built for each environment
// Each one is drawn by a fragment shader into a texture, one face and one mip level at a time
// (OpenGL 4.1 has no compute shaders, so a full-screen triangle does the work)

// Build the irradiance map and the prefiltered map from map.cubemap
// If a shader does not load, the old maps stay; if drawing into a map fails, all maps are deleted
// With no maps the drawing code falls back to the simple method
bool buildEnvironmentLighting(EnvironmentMap& map, const std::string& shaderFolder, GLuint emptyVertexArray);

// Build the BRDF lookup table, the same for every environment (made at startup and on shader reload)
// Returns 0 if its shader does not load or OpenGL cannot draw into it
GLuint createBrdfLookupTable(const std::string& shaderFolder, GLuint emptyVertexArray);

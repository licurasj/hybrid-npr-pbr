#pragma once

#include <glad/gl.h>

#include "camera.h"
#include "framebuffer.h"
#include "mesh.h"
#include "model.h"
#include "settings.h"
#include "texture.h"

// Length of the axis lines in the corner indicator
// The indicator square goes from minus 1 to 1, and the letters sit a little past the line tips.
const float AXIS_LENGTH = 0.7f;

// Height of the floor grid
// Every model is moved so its lowest point rests on it, like the sphere with radius 1 does.
const float FLOOR_HEIGHT = -1.0f;

// Model matrix that centers a model over the middle of the grid and scales it
// so its largest side is 2 units long, the size of the sphere, with its bottom on the floor.
glm::mat4 fitModelMatrix(const Model& model);

// Half the side of the ground plane, which is as big as the floor grid
const float GROUND_HALF_SIZE = 10.0f;

// How far the ground plane sits under the grid lines
// The lines are drawn after the ground, and at the same height the two would flicker through
// each other (z-fighting). The gap is too small to see.
const float GROUND_GAP = 0.005f;

// Matrix from world space into the light's box, a cube around the shown model seen along the light
glm::mat4 lightMatrix(const Model& model, const Settings& settings);

// Draw the shown model's depth as seen from the light into the shadow map
// It binds the shadow map's framebuffer and sets the viewport to the map size. Afterwards
// framebuffer 0 is bound, and the caller binds its own target and sets its viewport again.
// The ground is not drawn: it only receives the shadow.
void drawShadowMap(GLuint depthProgram, const ShadowMap& shadowMap, const Model& model,
                   const Settings& settings);

// Draw the scene into the area left of the panel
// The area is split into one strip per view of the current view mode,
// and every strip uses the same camera and light.
// Every mesh and material pair of the model is drawn in every strip.
// environment is the environment image the physical side is lit by, with the maps made from it,
// and brdfLookupTable the table the prefiltered method reads. The sky program draws it
// behind the model on the cube mesh, unless the background is plain or a debug view is shown.
// The line program draws the floor grid and the axis indicator in every strip.
// ground is the floor plane, drawn with the model's program when its tick is on, and shadowMap
// is the depth image drawShadowMap made this frame.
// The outline program draws the outline around the model in the NPR and Hybrid strips while the
// outline is on. sampleCount is the number of samples per pixel of the HDR target.
void drawScene(GLuint program, GLuint skyProgram, GLuint lineProgram, GLuint outlineProgram,
               const Model& model,
               const Model& ground, const ShadowMap& shadowMap,
               const EnvironmentMap& environment, GLuint brdfLookupTable, const Mesh& cube,
               const LineMesh& grid, const LineMesh& axes, const Camera& camera,
               const Settings& settings, int sceneWidth, int sceneHeight, int sampleCount);

// Draw the HDR picture onto the window with exposure, the tone curve and the sRGB step
// hdrImage is the multisample HDR color texture and sampleCount its number of samples per pixel.
// The full-screen triangle has no vertex buffer, but
// OpenGL still needs a vertex array bound to draw, so an empty one is passed in.
// Each strip is drawn on its own, because PBR, Hybrid and NPR can get different amounts of
// exposure and curve. sceneWidth is the same width drawScene was given.
// Draws into whatever framebuffer is bound, which should be the window (framebuffer 0).
void drawToneMap(GLuint toneMapProgram, GLuint hdrImage, int sampleCount, GLuint emptyVertexArray,
                 const Settings& settings, int sceneWidth, int width, int height);

#include "renderer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

#include "color.h"
#include "shader.h"
#include "ui.h"


// The three kinds of view
// PBR is the physical side and uses only the physical terms,
// NPR is the stylized side and uses only the stylized terms
// and Hybrid uses the blend slider values.
const int VIEW_REALISTIC = 0;
const int VIEW_HYBRID = 1;
const int VIEW_TOON = 2;

// Marks an unused place in the table below
const int NO_VIEW = -1;

// Views drawn by each view mode, from left to right
// The rows are in the same order as the view mode menu in the panel.
const int VIEW_MODES[7][3] = {
  { VIEW_REALISTIC, VIEW_HYBRID, VIEW_TOON },  // PBR | Hybrid | NPR
  { VIEW_REALISTIC, NO_VIEW, NO_VIEW },        // PBR
  { VIEW_HYBRID, NO_VIEW, NO_VIEW },           // Hybrid
  { VIEW_TOON, NO_VIEW, NO_VIEW },             // NPR
  { VIEW_REALISTIC, VIEW_HYBRID, NO_VIEW },    // PBR | Hybrid
  { VIEW_HYBRID, VIEW_TOON, NO_VIEW },         // Hybrid | NPR
  { VIEW_REALISTIC, VIEW_TOON, NO_VIEW },      // PBR | NPR
};


// Number of views in one row of the table above
static int countViews(const int* views) {
  int count = 0;
  while (count < 3 && views[count] != NO_VIEW) {
    count++;
  }
  return count;
}


// Environment uniforms, used by both the hybrid program and the sky program
// The cubemap itself is bound to texture unit 4 by drawScene.
static void setEnvironmentUniforms(GLuint program, const EnvironmentMap& environment,
                                   const Settings& settings) {
  setUniform(program, "uEnvironment", 4);
  setUniform(program, "uEnvironmentMipCount", environment.mipCount);
  setUniform(program, "uEnvironmentRotation", glm::radians(settings.environmentRotation));
  setUniform(program, "uEnvironmentIntensity", settings.environmentIntensity);
}


// Uniforms of the prefiltered method, only the hybrid program has them
// When a map is missing because its shader did not load, the simple method is used instead.
static void setMethodUniforms(GLuint program, const EnvironmentMap& environment, GLuint brdfLookupTable,
                              const Settings& settings) {
  setUniform(program, "uIrradianceMap", 6);
  setUniform(program, "uPrefilteredMap", 7);
  setUniform(program, "uBrdfLookupTable", 8);
  setUniform(program, "uPrefilteredMipCount", environment.prefilteredMipCount);
  bool mapsReady = environment.irradiance != 0 && environment.prefiltered != 0 && brdfLookupTable != 0;
  int method = mapsReady ? settings.environmentMethod : METHOD_SIMPLE;
  setUniform(program, "uEnvironmentMethod", method);
}


// Uniforms of the toon ambient and the toon reflections, only the hybrid program has them
// Natural blend and its Softness go here too, one of each for every blend slider.
// From sky reads the irradiance map, From sky, banded the sky's 9 fill light numbers. When the
// map is missing because its shader did not load, the flat color is used for both, to keep it
// simple. Off needs no map, so it stays Off.
static void setToonEnvironmentUniforms(GLuint program, const EnvironmentMap& environment,
                                       GLuint brdfLookupTable, const Settings& settings) {
  int toonAmbient = settings.toonAmbient;
  if (environment.irradiance == 0 && toonAmbient != TOON_AMBIENT_OFF) {
    toonAmbient = TOON_AMBIENT_FLAT;
  }
  setUniform(program, "uToonAmbient", toonAmbient);
  // The ambient color is picked by eye, so it is turned into a linear value like the base color
  setUniform(program, "uAmbientColor", srgbToLinear(settings.ambientColor));
  setUniform(program, "uAmbientTakesBandColors", settings.ambientTakesBandColors ? 1 : 0);
  setUniform(program, "uBrightestFill", environment.brightestFill);
  // The 9 numbers of the sky's fill light go in as one array of 9 colors
  glUniform3fv(glGetUniformLocation(program, "uSkyLight"), SKY_LIGHT_COUNT, &environment.skyLight[0].x);

  // Toon reflections read the prefiltered map, so they are off when it is missing
  int toonReflections = (environment.prefiltered != 0) ? settings.toonReflections : TOON_REFLECTIONS_OFF;
  setUniform(program, "uToonReflections", toonReflections);
  setUniform(program, "uReflectionShare", settings.reflectionShare);
  // Edges reflect more reads the BRDF lookup table, so it is off when the table is missing
  bool reflectionEdges = settings.reflectionEdges && brdfLookupTable != 0;
  setUniform(program, "uReflectionEdges", reflectionEdges ? 1 : 0);
  // The seven ticks go in as one array of 0 and 1, the seven Softness values as one array of floats
  // (the outline's are only used by the outline pass, which reads them from settings)
  int naturalBlend[WEIGHT_COUNT];
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    naturalBlend[i] = settings.naturalBlend[i] ? 1 : 0;
  }
  glUniform1iv(glGetUniformLocation(program, "uNaturalBlend"), WEIGHT_COUNT, naturalBlend);
  glUniform1fv(glGetUniformLocation(program, "uNaturalSoftness"), WEIGHT_COUNT, settings.naturalSoftness);
}


// Uniforms that are the same in every strip
static void setSharedUniforms(GLuint program, const Model& model, const Camera& camera,
                              const Settings& settings) {
  setUniform(program, "uView", cameraView(camera));
  setUniform(program, "uCameraPos", cameraPosition(camera));

  // The light direction points from the surface toward the light
  setUniform(program, "uLightDir", directionFromAngles(settings.lightYaw, settings.lightPitch));
  setUniform(program, "uLightRadiance", glm::vec3(settings.lightIntensity));
  setUniform(program, "uHighlightThreshold", settings.highlightThreshold);
  setUniform(program, "uHighlightStrength", settings.highlightStrength);
  setUniform(program, "uHighlightFollowsRamp", settings.highlightFollowsRamp ? 1 : 0);
  setUniform(program, "uHighlightOn", settings.highlightOn ? 1 : 0);
  setUniform(program, "uShadowThreshold", settings.shadowThreshold);
  setUniform(program, "uToonShadowOn", settings.toonShadowOn ? 1 : 0);
  // Rim light; its color is picked by eye, so it is turned into a linear value
  // Whether it is on is set before each draw, because the ground never gets it.
  setUniform(program, "uRimColor", srgbToLinear(settings.rimColor));
  setUniform(program, "uRimWidth", settings.rimWidth);
  setUniform(program, "uRimStrength", settings.rimStrength);
  setUniform(program, "uRimLitSideOnly", settings.rimLitSideOnly ? 1 : 0);
  setUniform(program, "uRimUsesNormalMaps", settings.rimUsesNormalMaps ? 1 : 0);

  // Band edges, brightness and colors of the ramp picked in the panel
  // The colors are picked by eye, so they are turned into linear values like the base color.
  // With two bands the middle color is not used.
  if (settings.rampChoice == 0) {
    setUniform(program, "uBandCount", 2);
    setUniform(program, "uFirstEdge", settings.twoBandEdge);
    setUniform(program, "uSecondEdge", 1.0f);
    setUniform(program, "uBandBrightness", glm::vec3(settings.twoBandDark, settings.twoBandLit, 1.0f));
    setUniform(program, "uDarkBandColor", srgbToLinear(settings.twoBandDarkColor));
    setUniform(program, "uMiddleBandColor", glm::vec3(1.0f));
    setUniform(program, "uLitBandColor", srgbToLinear(settings.twoBandLitColor));
  } else {
    setUniform(program, "uBandCount", 3);
    setUniform(program, "uFirstEdge", settings.threeBandFirstEdge);
    setUniform(program, "uSecondEdge", settings.threeBandSecondEdge);
    setUniform(program, "uBandBrightness",
               glm::vec3(settings.threeBandDark, settings.threeBandMiddle, settings.threeBandLit));
    setUniform(program, "uDarkBandColor", srgbToLinear(settings.threeBandDarkColor));
    setUniform(program, "uMiddleBandColor", srgbToLinear(settings.threeBandMiddleColor));
    setUniform(program, "uLitBandColor", srgbToLinear(settings.threeBandLitColor));
  }
  // With Band colors off every band is white, which leaves the base color as it is. The colors
  // stay in the settings, so ticking it again brings them back.
  if (!settings.bandColorsOn) {
    setUniform(program, "uDarkBandColor", glm::vec3(1.0f));
    setUniform(program, "uMiddleBandColor", glm::vec3(1.0f));
    setUniform(program, "uLitBandColor", glm::vec3(1.0f));
  }

  // Each texture in the shader reads from its own texture unit
  // The units are set every frame, so a program made again by R gets them too.
  setUniform(program, "uBaseColorTexture", 0);
  setUniform(program, "uMetallicRoughnessTexture", 1);
  setUniform(program, "uOcclusionTexture", 9);
  setUniform(program, "uEmissiveTexture", 10);
  setUniform(program, "uNormalTexture", 2);

  // Normal maps on each side and how strong they are
  setUniform(program, "uRealisticNormalMaps", settings.realisticNormalMaps ? 1 : 0);
  setUniform(program, "uToonNormalMaps", settings.toonNormalMaps ? 1 : 0);
  setUniform(program, "uNormalStrength", settings.normalStrength);

  // Shadow of the light, read from texture unit 3
  setUniform(program, "uShadowMap", 3);
  setUniform(program, "uShadowsOn", settings.shadowsOn ? 1 : 0);
  setUniform(program, "uShadowSoftness", settings.shadowSoftness);

  // Every strip shows the same debug view
  setUniform(program, "uDebugView", settings.debugView);
}


// Model matrix that puts the model in the middle of the grid at the size of the sphere
glm::mat4 fitModelMatrix(const Model& model) {
  glm::vec3 size = model.boundsMax - model.boundsMin;
  float largest = glm::max(size.x, glm::max(size.y, size.z));

  // A model that is a single point cannot be scaled to fit, so it keeps its size
  float scale = 1.0f;
  if (largest > 0.0f) {
    scale = 2.0f / largest;
  }

  // Read from right to left: move the middle of the bottom of the box to the origin,
  // scale it, then lift or lower it onto the floor.
  // The scale is the same along every axis, so the normals keep their directions.
  glm::vec3 center = (model.boundsMin + model.boundsMax) * 0.5f;
  glm::vec3 bottomCenter(center.x, model.boundsMin.y, center.z);
  glm::mat4 matrix(1.0f);
  matrix = glm::translate(matrix, glm::vec3(0.0f, FLOOR_HEIGHT, 0.0f));
  matrix = glm::scale(matrix, glm::vec3(scale));
  matrix = glm::translate(matrix, -bottomCenter);
  return matrix;
}


// The ball around the model, in world space, that the light's box is fitted to
// The model's box is moved and scaled like the model, and the ball goes through its corners.
static void modelBall(const Model& model, glm::vec3& center, float& radius) {
  glm::mat4 matrix = fitModelMatrix(model);
  glm::vec3 low = glm::vec3(matrix * glm::vec4(model.boundsMin, 1.0f));
  glm::vec3 high = glm::vec3(matrix * glm::vec4(model.boundsMax, 1.0f));
  center = (low + high) * 0.5f;
  radius = glm::length(high - low) * 0.5f;

  // A model that is a single point still gets a box with some size
  if (radius <= 0.0f) {
    radius = 1.0f;
  }
}


// Half the side of the light's box compared with the ball's radius, a little bigger
// The room keeps points right on the ball from being cut off by rounding, and keeps the outer
// reads of the soft edge inside the map.
const float LIGHT_BOX_ROOM = 1.05f;

// Matrix from world space into the light's box, used to draw and to read the shadow map
// The light is far away, so its rays are parallel and the box is an orthographic projection
// (no perspective) looking along the light. The box is a cube around the model's ball: its near
// side is where the ball starts and its far side where the ball ends, as seen from the light.
// The ground is not inside it since it casts no shadow; shadowVisibility in common.glsl handles
// points beyond the far side.
glm::mat4 lightMatrix(const Model& model, const Settings& settings) {
  glm::vec3 center;
  float radius;
  modelBall(model, center, radius);
  float half = radius * LIGHT_BOX_ROOM;

  // The light direction points from the surface toward the light
  glm::vec3 toLight = directionFromAngles(settings.lightYaw, settings.lightPitch);
  glm::vec3 eye = center + toLight * half;

  // lookAt needs an up direction that is not along the view direction. The direction the light
  // would move to if its pitch went up by 90 degrees is always at a right angle to it, also for a
  // light from straight above, and it turns smoothly as the light moves, so the map never jumps.
  // Away from straight above it gives the same box as the Y axis would, since lookAt only keeps
  // the part of up that is at a right angle to the light.
  glm::vec3 up = directionFromAngles(settings.lightYaw, settings.lightPitch + 90.0f);
  glm::mat4 view = glm::lookAt(eye, center, up);
  glm::mat4 projection = glm::ortho(-half, half, -half, half, 0.0f, 2.0f * half);
  return projection * view;
}


// How far a point is moved along its normal before the shadow lookup, in world units
// The reads of the soft edge reach Softness texels (plus the linear filter) away from the point,
// so the move is the Softness plus the Bias margin, both in shadow map texels. One texel covers the
// box side divided by the map size.
static float shadowNormalOffset(const Model& model, const Settings& settings, int mapSize) {
  glm::vec3 center;
  float radius;
  modelBall(model, center, radius);
  float texelSize = 2.0f * radius * LIGHT_BOX_ROOM / (float)mapSize;
  return (settings.shadowBias + settings.shadowSoftness) * texelSize;
}


// Draw the model's depth as seen from the light into the shadow map
void drawShadowMap(GLuint depthProgram, const ShadowMap& shadowMap, const Model& model,
                   const Settings& settings) {
  // The shadow map has its own framebuffer and size; the lighting pass sets its own again after
  glBindFramebuffer(GL_FRAMEBUFFER, shadowMap.framebuffer);
  glViewport(0, 0, shadowMap.size, shadowMap.size);
  glClear(GL_DEPTH_BUFFER_BIT);

  glUseProgram(depthProgram);
  setUniform(depthProgram, "uLightMatrix", lightMatrix(model, settings));
  setUniform(depthProgram, "uModel", fitModelMatrix(model));
  setUniform(depthProgram, "uBaseColorTexture", 0);

  // Every face is drawn, also the back of single-sided ones: a closed model casts the same shadow
  // either way, and an open one (a leaf, a hair card) still blocks the light from behind
  glDisable(GL_CULL_FACE);

  for (const ModelPart& part : model.parts) {
    const Material& material = part.material;
    setUniform(depthProgram, "uBaseColorUVSet", material.baseColorTexture.uvSet);
    setUniform(depthProgram, "uUvScale", material.uvScale);
    setUniform(depthProgram, "uBaseColorAlpha", material.baseColorFactor.a);
    setUniform(depthProgram, "uAlphaMask", (material.alphaMode == ALPHA_MASK) ? 1 : 0);
    setUniform(depthProgram, "uAlphaCutoff", material.alphaCutoff);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material.baseColorTexture.id);
    drawMesh(part.mesh);
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


// Blend weights for one kind of view, 0 is physical and 1 is stylized
// The Hybrid view uses the given weights, which are the model-wide sliders or a material's own.
static void setViewWeights(GLuint program, int view, const float* hybridWeights) {
  float weights[WEIGHT_COUNT];
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    if (view == VIEW_REALISTIC) {
      weights[i] = 0.0f;
    } else if (view == VIEW_TOON) {
      weights[i] = 1.0f;
    } else {
      weights[i] = hybridWeights[i];
    }
  }
  setUniform(program, "uWeightShadow", weights[0]);
  setUniform(program, "uWeightDiffuse", weights[1]);
  setUniform(program, "uWeightSpecular", weights[2]);
  setUniform(program, "uWeightAmbient", weights[3]);
  setUniform(program, "uWeightReflections", weights[4]);
  setUniform(program, "uWeightRim", weights[5]);
}


// Draw every mesh of the model with its own material
// view is the kind of view of this strip. materialBlends are the per-material blend values of the
// model, or nullptr for a model without them (the sphere, the sphere grid and the ground): then
// every part uses the model-wide sliders.
static void drawModel(GLuint program, const Model& model, const Settings& settings, int view,
                      const std::vector<MaterialBlend>* materialBlends) {
  for (const ModelPart& part : model.parts) {
    const Material& material = part.material;

    // A material with its own blend values uses them, every other part the model-wide sliders.
    // Only the Hybrid view reads them; PBR stays fully physical and NPR fully stylized.
    const float* weights = settings.weights;
    bool ownMaterial = materialBlends != nullptr && part.materialIndex >= 0 &&
                       part.materialIndex < (int)materialBlends->size();
    if (ownMaterial && (*materialBlends)[part.materialIndex].own) {
      weights = (*materialBlends)[part.materialIndex].weights;
    }
    setViewWeights(program, view, weights);

    // The material picked in the panel is tinted for a moment when Flash selected is pressed
    float flash = 0.0f;
    if (ownMaterial && part.materialIndex == settings.selectedMaterial) {
      flash = settings.flashStrength;
    }
    setUniform(program, "uFlash", flash);

    setUniform(program, "uBaseColor", glm::vec3(material.baseColorFactor));
    setUniform(program, "uBaseColorAlpha", material.baseColorFactor.a);
    setUniform(program, "uMetallic", material.metallicFactor);
    setUniform(program, "uRoughness", material.roughnessFactor);
    setUniform(program, "uOcclusionStrength", material.occlusionStrength);
    setUniform(program, "uEmissiveFactor", material.emissiveFactor);

    // Each texture says which set of texture coordinates it uses, and all of them repeat the same way
    setUniform(program, "uUvScale", material.uvScale);
    setUniform(program, "uBaseColorUVSet", material.baseColorTexture.uvSet);
    setUniform(program, "uMetallicRoughnessUVSet", material.metallicRoughnessTexture.uvSet);
    setUniform(program, "uOcclusionUVSet", material.occlusionTexture.uvSet);
    setUniform(program, "uEmissiveUVSet", material.emissiveTexture.uvSet);
    setUniform(program, "uNormalUVSet", material.normalTexture.uvSet);

    // A material without a normal map has no texture for it (a white one would tilt the normals),
    // so the shader is told to keep the plain normal
    setUniform(program, "uHasNormalMap", material.normalTexture.id != 0 ? 1 : 0);
    setUniform(program, "uNormalScale", material.normalScale);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material.baseColorTexture.id);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, material.metallicRoughnessTexture.id);
    glActiveTexture(GL_TEXTURE9);
    glBindTexture(GL_TEXTURE_2D, material.occlusionTexture.id);
    glActiveTexture(GL_TEXTURE10);
    glBindTexture(GL_TEXTURE_2D, material.emissiveTexture.id);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, material.normalTexture.id);

    // Cut-out materials leave out pixels below their alpha cutoff (see hybrid_main.glsl).
    // Blend materials are drawn opaque for now, like Opaque ones.
    bool cutout = (material.alphaMode == ALPHA_MASK);
    bool smoothEdges = cutout && settings.smoothCutoutEdges;
    setUniform(program, "uAlphaMask", cutout ? 1 : 0);
    setUniform(program, "uAlphaCutoff", material.alphaCutoff);
    setUniform(program, "uSmoothCutoutEdges", smoothEdges ? 1 : 0);

    // Smooth edges: the shader's alpha output says how many of the pixel's samples are covered.
    // Alpha to one then stores alpha 1 in the covered samples, because the tone mapping pass
    // reads alpha as the mark for scene pixels.
    if (smoothEdges) {
      glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      glEnable(GL_SAMPLE_ALPHA_TO_ONE);
    }

    // As in glTF, a single-sided surface is not drawn from behind (back-face culling),
    // while a double-sided one is drawn from both sides.
    // Front faces are the ones whose corners go counterclockwise on screen, the OpenGL default
    // and the glTF rule.
    if (material.doubleSided) {
      glDisable(GL_CULL_FACE);
    } else {
      glEnable(GL_CULL_FACE);
    }

    drawMesh(part.mesh);

    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_SAMPLE_ALPHA_TO_ONE);
  }

  // Culling is only for the model, so the sky cube, the grid and the other passes are drawn
  // without it
  glDisable(GL_CULL_FACE);

  // Leave unit 0 active, which is what the panel code expects
  glActiveTexture(GL_TEXTURE0);
}


// Window height the outline width is given for, in pixels
const float OUTLINE_REFERENCE_HEIGHT = 1080.0f;

// How far the outline shell is pushed out, in world units, for a width in pixels
// The width is given as seen at the start view (the camera's starting distance) in a window 1080
// pixels high. There the scene seen at the camera's target is 2 x distance x tan(half the field
// of view) high, spread over those 1080 pixels. The shell keeps this distance in the world, so
// the line grows when zooming in, thins when zooming out and keeps the same share of the picture
// at any window size. Every model is fitted to the same size, so it fits every model the same way.
// A view narrower than it is tall widens its vertical field of view (cameraProjection), so there
// the model and the line both cover fewer pixels; the line keeps its share of the model.
static float outlineWorldWidth(float pixels) {
  Camera startView;
  float visibleHeight = 2.0f * startView.distance * glm::tan(glm::radians(CAMERA_FOV) / 2.0f);
  return pixels * visibleHeight / OUTLINE_REFERENCE_HEIGHT;
}


// Draw the outline around the model in one strip (inverted hull)
// The model is drawn again, a little bigger, with only its back faces: they stick out past the
// model's edge as a band of flat color, and the model's front hides them everywhere else. Parts
// in front of other parts get a line too, where the back faces show past them.
// view is the kind of view of this strip, never PBR. NPR draws the full line. Hybrid uses the
// Outline blend weight (the material's own one with Own blend): it scales the width, or with
// Natural blend on for Outline it keeps the full width and fades the line.
// A material with Own outline ticked gets its own color and a factor times the common width.
static void drawOutline(GLuint outlineProgram, const Model& model, const Camera& camera,
                        const glm::mat4& projection, const Settings& settings, int view,
                        const std::vector<MaterialBlend>* materialBlends, int sampleCount) {
  glUseProgram(outlineProgram);
  setUniform(outlineProgram, "uModel", fitModelMatrix(model));
  setUniform(outlineProgram, "uView", cameraView(camera));
  setUniform(outlineProgram, "uProjection", projection);
  setUniform(outlineProgram, "uBaseColorTexture", 0);
  setUniform(outlineProgram, "uSampleCount", sampleCount);

  // Only the back faces of the bigger shell are drawn
  glEnable(GL_CULL_FACE);
  glCullFace(GL_FRONT);

  for (const ModelPart& part : model.parts) {
    const Material& material = part.material;

    // This part's own material values, or nullptr when it has none (sphere, ground)
    const MaterialBlend* blend = nullptr;
    if (materialBlends != nullptr && part.materialIndex >= 0 &&
        part.materialIndex < (int)materialBlends->size()) {
      blend = &(*materialBlends)[part.materialIndex];
    }

    // The Outline weight of this part, as drawModel picks the weights
    float weight = 1.0f;
    if (view == VIEW_HYBRID) {
      weight = settings.weights[WEIGHT_OUTLINE];
      if (blend != nullptr && blend->own) {
        weight = blend->weights[WEIGHT_OUTLINE];
      }
    }

    // The common color and width, or the material's own ones with Own outline
    glm::vec3 color = settings.outlineColor;
    float width = settings.outlineWidth;
    if (blend != nullptr && blend->ownOutline) {
      color = blend->outlineColor;
      width = width * blend->outlineWidthFactor;
    }

    // Natural blend keeps the full width and fades the line, otherwise the weight thins it
    float fade = 1.0f;
    if (settings.naturalBlend[WEIGHT_OUTLINE]) {
      fade = weight;
    } else {
      width = width * weight;
    }
    // Nothing to draw for this part
    if (width <= 0.0f || fade <= 0.0f) {
      continue;
    }

    // The color is picked by eye, so it is turned into a linear value like the rim color
    setUniform(outlineProgram, "uOutlineColor", srgbToLinear(color));
    setUniform(outlineProgram, "uOutlineWidth", outlineWorldWidth(width));
    setUniform(outlineProgram, "uOutlineFade", fade);

    // Cut-out parts leave out the pixels below the same alpha cutoff as in the lighting pass,
    // without its edge smoothing
    setUniform(outlineProgram, "uUvScale", material.uvScale);
    setUniform(outlineProgram, "uBaseColorUVSet", material.baseColorTexture.uvSet);
    setUniform(outlineProgram, "uBaseColorAlpha", material.baseColorFactor.a);
    setUniform(outlineProgram, "uAlphaMask", (material.alphaMode == ALPHA_MASK) ? 1 : 0);
    setUniform(outlineProgram, "uAlphaCutoff", material.alphaCutoff);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material.baseColorTexture.id);

    drawMesh(part.mesh);
  }

  // Back to the default culled side, and no culling for the passes after it
  glCullFace(GL_BACK);
  glDisable(GL_CULL_FACE);
}


// Side of the axis indicator square before scaling for the monitor
const float AXIS_BOX_SIZE = 90.0f;

// Where the letters go along each axis, a little past the line tips
const float AXIS_LETTER_DISTANCE = AXIS_LENGTH * 1.2f;


// Draw the small axis indicator in the bottom left corner of a strip
// It uses only the turn of the camera and no perspective, so the axes keep their length
// and turn with the camera but do not move with it.
static void drawAxisIndicator(GLuint lineProgram, const LineMesh& axes, const Camera& camera,
                              int stripLeft, int stripWidth, int sceneHeight) {
  // The panel sizes are in window units, so the square is scaled to framebuffer pixels
  // which are twice as many on a Mac Retina screen.
  float framebufferScale = ImGui::GetIO().DisplayFramebufferScale.x;
  int size = (int)(AXIS_BOX_SIZE * getUiScale() * framebufferScale);

  // In a strip smaller than the square the letters would land on the next strip or the panel,
  // so the indicator is left out there.
  if (stripWidth < size || sceneHeight < size) {
    return;
  }

  glViewport(stripLeft, 0, size, size);

  // The view matrix without its move part keeps only the turn of the camera
  glm::mat4 rotation = glm::mat4(glm::mat3(cameraView(camera)));
  glm::mat4 projection = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
  setUniform(lineProgram, "uMVP", projection * rotation);

  // No depth test here so the model and the grid never hide the axes
  // Afterwards the depth test is put back the way it was.
  GLboolean depthWasOn = glIsEnabled(GL_DEPTH_TEST);
  glDisable(GL_DEPTH_TEST);
  drawLines(axes);
  if (depthWasOn) {
    glEnable(GL_DEPTH_TEST);
  }

  // The letters at the tips are drawn as panel text, which is simpler than drawing them with lines
  // Panel text is placed in window units from the top left, while the viewport counts
  // framebuffer pixels from the bottom left, so each tip is converted.
  const char* letters[3] = { "X", "Y", "Z" };
  ImU32 colors[3] = { IM_COL32(240, 100, 100, 255), IM_COL32(120, 220, 100, 255),
                      IM_COL32(110, 150, 255, 255) };
  for (int i = 0; i < 3; i++) {
    glm::vec4 axis(0.0f, 0.0f, 0.0f, 1.0f);
    axis[i] = AXIS_LETTER_DISTANCE;
    glm::vec4 tip = projection * rotation * axis;

    float pixelX = stripLeft + (tip.x * 0.5f + 0.5f) * size;
    float pixelY = (tip.y * 0.5f + 0.5f) * size;
    float windowX = pixelX / framebufferScale;
    float windowY = (sceneHeight - pixelY) / framebufferScale;

    // Center the letter on the point
    ImVec2 textSize = ImGui::CalcTextSize(letters[i]);
    ImVec2 position(windowX - textSize.x * 0.5f, windowY - textSize.y * 0.5f);
    ImGui::GetForegroundDrawList()->AddText(position, colors[i], letters[i]);
  }
}


// Name shown at the top of each strip, by kind of view
const char* const VIEW_NAMES[3] = { "PBR", "Hybrid", "NPR" };

// Space between the label text and the edge of its box, and between the box and the top of the
// strip, before scaling for the monitor
const float LABEL_PADDING = 6.0f;
const float LABEL_MARGIN = 8.0f;


// Draw the name of a strip's view centered at its top, white text on a see-through dark box
// The box keeps the name readable over a bright sky as well as a dark one. Like the axis letters
// it is panel drawing, placed in window units from the top left, while the strip edges count
// framebuffer pixels.
static void drawStripLabel(int view, int stripLeft, int stripWidth, int sceneHeight) {
  ImVec2 framebufferScale = ImGui::GetIO().DisplayFramebufferScale;
  float padding = LABEL_PADDING * getUiScale();
  float margin = LABEL_MARGIN * getUiScale();

  const char* name = VIEW_NAMES[view];
  ImVec2 textSize = ImGui::CalcTextSize(name);
  float boxWidth = textSize.x + padding * 2.0f;
  float boxHeight = textSize.y + padding * 2.0f;

  // A strip too small for the box would let it reach into the next strip or under the panel,
  // so the label is left out there.
  float stripLeftWindow = stripLeft / framebufferScale.x;
  float stripWidthWindow = stripWidth / framebufferScale.x;
  float sceneHeightWindow = sceneHeight / framebufferScale.y;
  if (boxWidth + margin * 2.0f > stripWidthWindow || boxHeight + margin * 2.0f > sceneHeightWindow) {
    return;
  }

  float boxLeft = stripLeftWindow + (stripWidthWindow - boxWidth) * 0.5f;
  ImVec2 boxMin(boxLeft, margin);
  ImVec2 boxMax(boxLeft + boxWidth, margin + boxHeight);
  ImDrawList* draw = ImGui::GetForegroundDrawList();
  draw->AddRectFilled(boxMin, boxMax, IM_COL32(0, 0, 0, 150), padding);
  draw->AddText(ImVec2(boxLeft + padding, margin + padding), IM_COL32(255, 255, 255, 255), name);
}


// Mip level of the environment shown as the blurred sky
// With faces of 512 pixels, level 4 has faces of 32 pixels: the clouds and the horizon are still
// there but soft, so the model stands out. Picked by eye.
const float BLURRED_SKY_LEVEL = 4.0f;

// Debug views in the order of the debug view menu
// Kept in step by hand with DEBUG_VIEW_NAMES in ui.cpp and the uDebugView checks in
// shaders/hybrid_main.glsl: a new view changes all three.
const int DEBUG_LIT = 0;
const int DEBUG_BASE_COLOR = 1;
const int DEBUG_EMISSIVE = 2;
const int DEBUG_SHADOW = 7;


// Draw the scene once per strip of the current view mode
void drawScene(GLuint program, GLuint skyProgram, GLuint lineProgram, GLuint outlineProgram,
               const Model& model,
               const Model& ground, const ShadowMap& shadowMap,
               const EnvironmentMap& environment, GLuint brdfLookupTable, const Mesh& cube,
               const LineMesh& grid, const LineMesh& axes, const Camera& camera,
               const Settings& settings, int sceneWidth, int sceneHeight, int sampleCount) {
  const int* views = VIEW_MODES[settings.viewMode];
  int count = countViews(views);

  // Per-material blend values of the shown model file, none for the sphere and the sphere grid
  const std::vector<MaterialBlend>* materialBlends = nullptr;
  auto found = settings.materialBlends.find(settings.shownModelFile);
  if (!settings.shownModelFile.empty() && found != settings.materialBlends.end()) {
    materialBlends = &found->second;
  }

  glUseProgram(program);
  setSharedUniforms(program, model, camera, settings);
  setUniform(program, "uLightMatrix", lightMatrix(model, settings));
  setUniform(program, "uShadowNormalOffset", shadowNormalOffset(model, settings, shadowMap.size));
  setEnvironmentUniforms(program, environment, settings);
  setMethodUniforms(program, environment, brdfLookupTable, settings);
  setToonEnvironmentUniforms(program, environment, brdfLookupTable, settings);

  // The sky is drawn only in the normal picture. Debug views keep the plain background,
  // so the values they show are not mixed up with the sky.
  bool drawSky = settings.backgroundChoice != BACKGROUND_PLAIN && settings.debugView == DEBUG_LIT;
  float skyLevel = (settings.backgroundChoice == BACKGROUND_BLURRED_SKY) ? BLURRED_SKY_LEVEL : 0.0f;
  glUseProgram(skyProgram);
  setUniform(skyProgram, "uView", cameraView(camera));
  setUniform(skyProgram, "uSkyLod", skyLevel);
  setEnvironmentUniforms(skyProgram, environment, settings);

  // The shadow map, the environment and its maps are the same for every part of the model,
  // so each is bound once on its own unit
  // Unit 0 is left active again, which is what the panel code expects.
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, shadowMap.depthTexture);
  glActiveTexture(GL_TEXTURE4);
  glBindTexture(GL_TEXTURE_CUBE_MAP, environment.cubemap);
  glActiveTexture(GL_TEXTURE6);
  glBindTexture(GL_TEXTURE_CUBE_MAP, environment.irradiance);
  glActiveTexture(GL_TEXTURE7);
  glBindTexture(GL_TEXTURE_CUBE_MAP, environment.prefiltered);
  glActiveTexture(GL_TEXTURE8);
  glBindTexture(GL_TEXTURE_2D, brdfLookupTable);
  glActiveTexture(GL_TEXTURE0);

  // The scissor test keeps each strip from drawing into its neighbours
  glEnable(GL_SCISSOR_TEST);
  for (int i = 0; i < count; i++) {
    // Strip edges are worked out from the full width so no pixel column is left over
    int left = i * sceneWidth / count;
    int right = (i + 1) * sceneWidth / count;
    int stripWidth = right - left;

    // A very narrow window can leave a strip with no pixels, and it has no shape to draw
    if (stripWidth < 1 || sceneHeight < 1) {
      continue;
    }

    glViewport(left, 0, stripWidth, sceneHeight);
    glScissor(left, 0, stripWidth, sceneHeight);

    // Each strip has its own width to height ratio so the model is not stretched
    float aspect = (float)stripWidth / (float)sceneHeight;
    glm::mat4 projection = cameraProjection(aspect);
    glUseProgram(program);
    setUniform(program, "uProjection", projection);

    setUniform(program, "uModel", fitModelMatrix(model));
    setUniform(program, "uRimOn", settings.rimOn ? 1 : 0);
    drawModel(program, model, settings, views[i], materialBlends);

    // The ground is already in place in world space, so it is not moved or scaled.
    // It always uses the model-wide blend sliders.
    // It gets no rim light: seen at a low angle, its whole far part would count as outline.
    if (settings.showGround) {
      setUniform(program, "uModel", glm::mat4(1.0f));
      setUniform(program, "uRimOn", 0);
      drawModel(program, ground, settings, views[i], nullptr);
    }

    // The outline goes after the model and the ground, so they hide the shell where it is not
    // needed, and before the sky, so the sky is not drawn where the line is.
    // The PBR view never has it, and like the sky it is left out of the debug views.
    // It is drawn only into the lighting pass, never into the shadow map, so it casts no shadow.
    if (settings.outlineOn && views[i] != VIEW_REALISTIC && settings.debugView == DEBUG_LIT) {
      drawOutline(outlineProgram, model, camera, projection, settings, views[i], materialBlends,
                  sampleCount);
    }

    // The sky goes after the model, so it is only drawn where the model left the far depth.
    // Its depth is exactly the far depth, which the usual test (less than) would reject, so
    // the test lets equal depths pass while it is drawn.
    if (drawSky) {
      glUseProgram(skyProgram);
      setUniform(skyProgram, "uProjection", projection);
      glDepthFunc(GL_LEQUAL);
      drawMesh(cube);
      glDepthFunc(GL_LESS);
    }

    // The grid is drawn after the model with the depth test on, so the model hides it.
    // It has its own shader, so the blend weights and the debug view do not change it.
    glUseProgram(lineProgram);
    if (settings.showGrid) {
      setUniform(lineProgram, "uMVP", projection * cameraView(camera));
      drawLines(grid);
    }

    // The axis indicator changes the viewport, and the next strip sets it again
    if (settings.showAxes) {
      drawAxisIndicator(lineProgram, axes, camera, left, stripWidth, sceneHeight);
    }

    // The name of the view, in every view mode and debug view
    drawStripLabel(views[i], left, stripWidth, sceneHeight);
  }

  // The panel code keeps whatever scissor state it finds,
  // so turn it off or the next clear only reaches the last strip.
  glDisable(GL_SCISSOR_TEST);

  // The shadow map is drawn into again in the next frame, so it is not left bound for reading
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(GL_TEXTURE0);
}


// How much exposure and the tone curve one kind of view gets, 1 is all and 0 none
// PBR always gets them, NPR only when its tick is on,
// and Hybrid mixes the two by the tone mapping blend slider.
static float viewToneAmount(int view, const Settings& settings) {
  float toonAmount = settings.toonUsesToneMapping ? 1.0f : 0.0f;
  if (view == VIEW_REALISTIC) {
    return 1.0f;
  } else if (view == VIEW_TOON) {
    return toonAmount;
  }
  // The shader mixes the two results by this amount, so mixing the amounts
  // gives the same picture as mixing the PBR and NPR pictures.
  float realisticAmount = 1.0f;
  float w = settings.toneMappingWeight;
  return (1.0f - w) * realisticAmount + w * toonAmount;
}


// Draw the full-screen triangle with the tone mapping shader
void drawToneMap(GLuint toneMapProgram, GLuint hdrImage, int sampleCount, GLuint emptyVertexArray,
                 const Settings& settings, int sceneWidth, int width, int height) {
  // The viewport stays the whole window so each pixel reads its own place in the HDR picture.
  // The scissor test then lets each strip be drawn with its own amount.
  glViewport(0, 0, width, height);
  glEnable(GL_SCISSOR_TEST);

  // The triangle covers everything, so there is nothing for the depth test to do
  glDisable(GL_DEPTH_TEST);

  glUseProgram(toneMapProgram);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, hdrImage);
  glBindVertexArray(emptyVertexArray);
  setUniform(toneMapProgram, "uHdrImage", 0);
  setUniform(toneMapProgram, "uSampleCount", sampleCount);
  setUniform(toneMapProgram, "uExposure", settings.exposure);
  setUniform(toneMapProgram, "uToneCurve", settings.toneCurve);

  // Base color and emissive are colors, so they get the sRGB step.
  // Metallic, roughness, normal, occlusion and shadow are data, so they are shown as stored.
  // The lit picture and the light terms are colors that can go above 1.
  int sceneToSrgb = 1;
  if (settings.debugView > DEBUG_EMISSIVE && settings.debugView <= DEBUG_SHADOW) {
    sceneToSrgb = 0;
  }
  setUniform(toneMapProgram, "uSceneToSrgb", sceneToSrgb);

  // A debug view gets exposure and the curve only when its tick is on
  bool useToneMapping = (settings.debugView == DEBUG_LIT) || settings.debugViewToneMapping;

  // One pass per strip, with the same strip edges as the scene
  const int* views = VIEW_MODES[settings.viewMode];
  int count = countViews(views);
  for (int i = 0; i < count; i++) {
    int left = i * sceneWidth / count;
    int right = (i + 1) * sceneWidth / count;
    if (right - left < 1) {
      continue;
    }

    float toneAmount = 0.0f;
    if (useToneMapping) {
      toneAmount = viewToneAmount(views[i], settings);
    }
    setUniform(toneMapProgram, "uToneAmount", toneAmount);

    glScissor(left, 0, right - left, height);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }

  // The space under the panel holds only background, which the amount does not change,
  // but it still needs a pass so nothing old is left there.
  if (sceneWidth < width) {
    setUniform(toneMapProgram, "uToneAmount", 0.0f);
    glScissor(sceneWidth, 0, width - sceneWidth, height);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }

  glDisable(GL_SCISSOR_TEST);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
  glBindVertexArray(0);
  glEnable(GL_DEPTH_TEST);
}

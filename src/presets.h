#pragma once

#include <glm/glm.hpp>

#include "settings.h"

// Built-in presets, shown as two rows of buttons in the Presets section of the panel
// A toon style sets the NPR shading settings and a mix sets the blend sliders, so any style can
// be combined with any mix. Each preset sets every value of its row and nothing else, so pressing
// it twice or after a restart gives the same values for that row.

// One toon style: every setting of the NPR shading section
struct ToonStylePreset {
  const char* name;
  const char* tip;
  int rampChoice;
  // Two-band ramp: edge, dark band, lit band
  float twoBandEdge;
  float twoBandDark;
  float twoBandLit;
  // Three-band ramp: first edge, second edge, dark band, middle band, lit band
  float threeBandFirstEdge;
  float threeBandSecondEdge;
  float threeBandDark;
  float threeBandMiddle;
  float threeBandLit;
  float shadowThreshold;
  float highlightThreshold;
  float highlightStrength;
  bool highlightFollowsRamp;
  int toonAmbient;
  glm::vec3 ambientColor;
};

// One mix: the five blend sliders and the tone mapping slider of the Blend section
struct MixPreset {
  const char* name;
  const char* tip;
  // Shadow, diffuse, specular, ambient and reflections, 0 is PBR and 1 is NPR
  float weights[WEIGHT_COUNT];
  float toneMappingWeight;
};

const int TOON_STYLE_PRESET_COUNT = 2;
const int MIX_PRESET_COUNT = 4;

extern const ToonStylePreset TOON_STYLE_PRESETS[TOON_STYLE_PRESET_COUNT];
extern const MixPreset MIX_PRESETS[MIX_PRESET_COUNT];

// Copy a toon style into the settings, every NPR shading value and nothing else
void applyToonStyle(Settings& settings, const ToonStylePreset& preset);

// Copy a mix into the settings, the blend sliders and nothing else
void applyMix(Settings& settings, const MixPreset& preset);

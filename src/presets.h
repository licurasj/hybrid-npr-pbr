#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "settings.h"

// Built-in presets, shown as two rows of buttons in the Presets section of the panel
// A toon style sets the NPR shading settings and a mix sets the blend sliders, so any style can
// be combined with any mix. Each preset sets every value of its row and nothing else, so pressing
// it twice or after a restart gives the same values for that row.

// One toon style: every setting of the NPR shading section except the toon reflections, which
// stay as they are (Toon normal maps and NPR uses tone mapping, in other sections, stay too)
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
  // Band colors, sRGB like the panel shows them: two-band dark and lit, then three-band dark,
  // middle and lit
  glm::vec3 twoBandDarkColor;
  glm::vec3 twoBandLitColor;
  glm::vec3 threeBandDarkColor;
  glm::vec3 threeBandMiddleColor;
  glm::vec3 threeBandLitColor;
  bool bandColorsOn;
  // Shadow: toon shadow on, threshold
  bool toonShadowOn;
  float shadowThreshold;
  // Highlight: on, threshold, strength, follows ramp
  bool highlightOn;
  float highlightThreshold;
  float highlightStrength;
  bool highlightFollowsRamp;
  int toonAmbient;
  glm::vec3 ambientColor;
  bool ambientTakesBandColors;
  // Rim light: on, color (sRGB), width, strength, lit side only, uses normal maps
  bool rimOn;
  glm::vec3 rimColor;
  float rimWidth;
  float rimStrength;
  bool rimLitSideOnly;
  bool rimUsesNormalMaps;
};

// One mix: the first six blend sliders and the tone mapping slider of the Blend section
// A mix leaves the Outline slider, the last one, as it is.
struct MixPreset {
  const char* name;
  const char* tip;
  // Shadow, diffuse, specular, ambient, reflections and rim, 0 is PBR and 1 is NPR
  float weights[WEIGHT_OUTLINE];
  float toneMappingWeight;
};

const int TOON_STYLE_PRESET_COUNT = 3;
const int MIX_PRESET_COUNT = 4;

extern const ToonStylePreset TOON_STYLE_PRESETS[TOON_STYLE_PRESET_COUNT];
extern const MixPreset MIX_PRESETS[MIX_PRESET_COUNT];

// Copy a toon style into the settings, every NPR shading value and nothing else
void applyToonStyle(Settings& settings, const ToonStylePreset& preset);

// Copy a mix into the settings, the first six blend sliders and Tone mapping, nothing else
void applyMix(Settings& settings, const MixPreset& preset);


// Saved presets, made with the Save current button and kept in a text file
// A saved preset holds both rows at once: every NPR shading setting (the toon reflections
// too), the outline settings, the seven blend sliders, the Tone mapping slider, the seven Natural
// blend ticks and their Softness values, Toon normal maps and NPR uses tone mapping.
// Only those settings of values are used; the rest of it stays at the defaults.
struct SavedPreset {
  std::string name;
  Settings values;
};

// Longest name a saved preset may have, so its button still fits in the panel
const int SAVED_PRESET_NAME_MAX = 32;

// Whether a name can be used for a saved preset: 1 to SAVED_PRESET_NAME_MAX bytes, no "##"
bool validPresetName(const std::string& name);

// A saved preset with this name that holds the current NPR shading and blend settings
SavedPreset makeSavedPreset(const std::string& name, const Settings& settings);

// Read the saved presets from a file
// A missing file gives an empty list. Lines that can not be read are skipped, and message then
// says how many; otherwise message is left empty. Numbers are kept in the panel's slider ranges.
std::vector<SavedPreset> loadSavedPresets(const std::string& path, std::string& message);

// Write the whole list to the file, returns false when the file can not be written
// The old file is only replaced once the new one is complete.
bool writeSavedPresets(const std::string& path, const std::vector<SavedPreset>& presets);

// Copy a saved preset into the settings, both rows and nothing else
void applySavedPreset(Settings& settings, const SavedPreset& preset);

#pragma once

#include <glm/glm.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "settings.h"

// Built-in presets: toon styles, mixes and whole-look styles (see StylePreset below)
// A toon style sets the NPR shading settings and a mix sets the blend sliders, so any toon style
// can be combined with any mix. Each preset sets every value it covers and nothing else, so
// pressing it twice or after a restart gives the same values.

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

// One style: a whole look in one click, shown in the Style part above the Presets of the Blend
// section. It sets every value a saved preset holds (see below), plus the tone curve, exposure and
// the sky, so nothing is left over from the look before. It leaves the light, the shadows, the
// view, the model, the camera, the sphere material, Realistic normal maps, Normal strength, the
// environment method and each material's Own blend and Own outline as they are.
struct StylePreset {
  const char* name;
  // What it looks like and how it blends, then what it is modelled on
  const char* tip;
  const char* inspiration;
  // Every NPR shading value, set with applyToonStyle (its name and tip are not used here)
  ToonStylePreset shading;
  // Toon reflections: menu, share, edges reflect more
  int toonReflections;
  float reflectionShare;
  bool reflectionEdges;
  // Outline: on, color (sRGB), width
  bool outlineOn;
  glm::vec3 outlineColor;
  float outlineWidth;
  // All seven blend sliders (Outline too) and the Tone mapping slider
  float weights[WEIGHT_COUNT];
  float toneMappingWeight;
  // Natural blend tick and Softness of each blend slider
  bool naturalBlend[WEIGHT_COUNT];
  float naturalSoftness[WEIGHT_COUNT];
  bool toonNormalMaps;
  bool toonUsesToneMapping;
  // Tone curve (0 Off, 1 Reinhard, 2 ACES fit), exposure and the environment menu entry
  int toneCurve;
  float exposure;
  int environmentChoice;
};

const int TOON_STYLE_PRESET_COUNT = 3;
const int MIX_PRESET_COUNT = 4;
const int STYLE_PRESET_COUNT = 5;

extern const ToonStylePreset TOON_STYLE_PRESETS[TOON_STYLE_PRESET_COUNT];
extern const MixPreset MIX_PRESETS[MIX_PRESET_COUNT];
extern const StylePreset STYLE_PRESETS[STYLE_PRESET_COUNT];

// Copy a toon style into the settings, every NPR shading value and nothing else
void applyToonStyle(Settings& settings, const ToonStylePreset& preset);

// Copy a mix into the settings, the first six blend sliders and Tone mapping, nothing else
void applyMix(Settings& settings, const MixPreset& preset);

// Copy a style into the settings: every saved preset value, the tone curve, exposure and the sky
// (rotation 0, intensity 1, Sky behind the model)
void applyStyle(Settings& settings, const StylePreset& style);

// The style whose values the settings still have (every value applyStyle sets), or -1 when none,
// so the panel can light its button. Numbers count as the same within a small tolerance, menus and
// ticks must be exactly the same. The settings are only read.
int matchingStyle(Settings& settings);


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


// The field list behind the saved presets, also used by the model setups (setups.cpp)
// One setting of a saved preset: its name in the file, where it lives, and the range a loaded
// value is kept in.
// Exactly one of the four pointers is set, the one that matches the kind of value. The ranges are
// the ranges of the panel's sliders and menus in ui.cpp, so a hand-edited file can not give a value
// the panel could not show. color is any value of three numbers (the setups also use it for the
// camera target).
struct PresetField {
  const char* key;
  float* number;
  int* choice;
  bool* flag;
  glm::vec3* color;
  float low;
  float high;
};

// The settings a saved preset holds, each pointing into s
std::vector<PresetField> presetFields(Settings& s);

// Copy the values of one field list into another list made the same way, and nothing else
void copyFields(const std::vector<PresetField>& to, const std::vector<PresetField>& from);

// Read the value of a setting line (the rest after its name) into a field
// Returns false when the value is not valid or anything but spaces follows it; the field then
// keeps its old value. Numbers are kept in the field's range.
bool readField(std::istringstream& line, const PresetField& field);

// Write one setting line, "name value", in the format readField reads
void writeField(std::ostream& file, const PresetField& field);

// A number as short text that still reads back as exactly the same float
std::string numberText(float value);

// Close a finished temporary file and put it in place of the file at path, so a failed write
// never loses the old file. Returns false, with the old file as it was, when anything went wrong.
bool replaceWithTempFile(std::ofstream& file, const std::string& tempPath, const std::string& path);

// The file to read for path: path itself, or "<path>.old" when the program stopped while
// replacing the file and only the old copy is left
std::string readableFile(const std::string& path);

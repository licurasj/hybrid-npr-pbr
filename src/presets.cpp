#include "presets.h"


// Toon styles
// The values follow the order of the fields in ToonStylePreset, one group per line.
// Soft toon is the same as the defaults in settings.h.
// The three-band first and second edges must stay at least 0.05 apart, like the sliders keep them,
// because applyToonStyle copies them as they are.
const ToonStylePreset TOON_STYLE_PRESETS[TOON_STYLE_PRESET_COUNT] = {
  {
    "Soft toon", "Two bands, sky ambient, highlight over the bands (the defaults)",
    0,                                // rampChoice: two bands
    0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
    0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
    0.5f,                             // shadowThreshold
    0.5f, 1.0f, false,                // highlight: threshold, strength, follows ramp
    TOON_AMBIENT_SKY,                 // toonAmbient
    glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
  },
  {
    "Classic toon", "Three bands, banded sky ambient, highlight dimmed by the bands",
    1,                                // rampChoice: three bands
    0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
    0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
    0.5f,                             // shadowThreshold
    0.5f, 1.0f, true,                 // highlight: threshold, strength, follows ramp
    TOON_AMBIENT_SKY_BANDED,          // toonAmbient
    glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
  },
};


// Mixes
// Weights in the order shadow, diffuse, specular, ambient, reflections; 0 is PBR and 1 is NPR.
const MixPreset MIX_PRESETS[MIX_PRESET_COUNT] = {
  //  name, tip,
  //  { shadow, diffuse, specular, ambient, reflections }, tone mapping
  { "Toon shading, real shine", "Toon shadow, diffuse and ambient with real highlights and reflections",
    { 1.0f, 1.0f, 0.0f, 1.0f, 0.0f }, 1.0f },
  { "Real shading, toon highlight", "Physical light and reflections with a toon highlight",
    { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f }, 0.0f },
  { "Half and half", "Every term halfway between PBR and NPR (the defaults)",
    { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f }, 0.5f },
  { "Toon light, real sky", "Toon light from the sun, physical fill and reflections from the sky",
    { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f }, 1.0f },
};


// Copy a toon style into the settings, every NPR shading value and nothing else
void applyToonStyle(Settings& settings, const ToonStylePreset& preset) {
  settings.rampChoice = preset.rampChoice;
  settings.twoBandEdge = preset.twoBandEdge;
  settings.twoBandDark = preset.twoBandDark;
  settings.twoBandLit = preset.twoBandLit;
  settings.threeBandFirstEdge = preset.threeBandFirstEdge;
  settings.threeBandSecondEdge = preset.threeBandSecondEdge;
  settings.threeBandDark = preset.threeBandDark;
  settings.threeBandMiddle = preset.threeBandMiddle;
  settings.threeBandLit = preset.threeBandLit;
  settings.shadowThreshold = preset.shadowThreshold;
  settings.highlightThreshold = preset.highlightThreshold;
  settings.highlightStrength = preset.highlightStrength;
  settings.highlightFollowsRamp = preset.highlightFollowsRamp;
  settings.toonAmbient = preset.toonAmbient;
  settings.ambientColor = preset.ambientColor;
}


// Copy a mix into the settings, the blend sliders and nothing else
void applyMix(Settings& settings, const MixPreset& preset) {
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    settings.weights[i] = preset.weights[i];
  }
  settings.toneMappingWeight = preset.toneMappingWeight;
}

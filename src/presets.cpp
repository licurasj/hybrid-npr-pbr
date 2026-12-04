#include "presets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>


// Toon styles
// The values follow the order of the fields in ToonStylePreset, one group per line.
// Soft toon is the same as the defaults in settings.h, and Classic toon keeps the band colors at
// their default white, so both look as they did before the band colors were added. All three
// put the rim light settings back to their defaults (rim off), so a style never turns it on by surprise,
// and turn Band colors, Toon shadow and Highlight on, so a style always shows all of itself.
// The three-band first and second edges must stay at least 0.05 apart, like the sliders keep them,
// because applyToonStyle copies them as they are.
// White band color, which leaves the base color as it is
static const glm::vec3 WHITE = glm::vec3(1.0f, 1.0f, 1.0f);

const ToonStylePreset TOON_STYLE_PRESETS[TOON_STYLE_PRESET_COUNT] = {
  {
    "Soft toon", "Two bands, sky ambient, highlight over the bands (the defaults)",
    0,                                // rampChoice: two bands
    0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
    0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
    WHITE, WHITE,                     // two-band colors: dark, lit
    WHITE, WHITE, WHITE,              // three-band colors: dark, middle, lit
    true,                             // bandColorsOn
    true, 0.5f,                       // shadow: toon shadow on, threshold
    true, 0.5f, 1.0f, false,          // highlight: on, threshold, strength, follows ramp
    TOON_AMBIENT_SKY,                 // toonAmbient
    glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
    true,                             // ambientTakesBandColors
    false, WHITE, 0.3f, 1.0f, true,   // rim: on, color, width, strength, lit side only
    false,                            // rim uses normal maps
  },
  {
    "Classic toon", "Three bands, banded sky ambient, highlight dimmed by the bands",
    1,                                // rampChoice: three bands
    0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
    0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
    WHITE, WHITE,                     // two-band colors: dark, lit
    WHITE, WHITE, WHITE,              // three-band colors: dark, middle, lit
    true,                             // bandColorsOn
    true, 0.5f,                       // shadow: toon shadow on, threshold
    true, 0.5f, 1.0f, true,           // highlight: on, threshold, strength, follows ramp
    TOON_AMBIENT_SKY_BANDED,          // toonAmbient
    glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
    true,                             // ambientTakesBandColors
    false, WHITE, 0.3f, 1.0f, true,   // rim: on, color, width, strength, lit side only
    false,                            // rim uses normal maps
  },
  {
    "Cool to warm", "Three bands from a cool blue shadow to a warm lit side, sky ambient tinted too",
    1,                                // rampChoice: three bands
    0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
    0.55f, 0.70f, 0.35f, 0.7f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
    WHITE, WHITE,                     // two-band colors: dark, lit
    glm::vec3(0.47f, 0.55f, 0.84f),   // three-band dark color: cool blue
    glm::vec3(0.88f, 0.84f, 0.90f),   // three-band middle color: between the two
    glm::vec3(1.0f, 0.93f, 0.80f),    // three-band lit color: warm
    true,                             // bandColorsOn
    true, 0.5f,                       // shadow: toon shadow on, threshold
    true, 0.5f, 1.0f, false,          // highlight: on, threshold, strength, follows ramp
    TOON_AMBIENT_SKY,                 // toonAmbient
    glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
    true,                             // ambientTakesBandColors
    false, WHITE, 0.3f, 1.0f, true,   // rim: on, color, width, strength, lit side only
    false,                            // rim uses normal maps
  },
};


// Mixes
// Weights in the order shadow, diffuse, specular, ambient, reflections, rim; 0 is PBR and 1 is NPR.
// The rim follows the toon side of each mix: full where the diffuse is toon, none where it is real.
const MixPreset MIX_PRESETS[MIX_PRESET_COUNT] = {
  //  name, tip,
  //  { shadow, diffuse, specular, ambient, reflections, rim }, tone mapping
  { "Toon shading, real shine", "Toon shadow, diffuse, ambient and rim with real highlights and reflections",
    { 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f }, 1.0f },
  { "Real shading, toon highlight", "Physical light and reflections with a toon highlight, no rim",
    { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f }, 0.0f },
  { "Half and half", "Every term halfway between PBR and NPR (the defaults)",
    { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f }, 0.5f },
  { "Toon light, real sky", "Toon light from the sun, physical fill and reflections from the sky",
    { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f }, 1.0f },
};


// Styles
// The values follow the order of the fields in StylePreset, the NPR shading in the order of
// ToonStylePreset. Picked by eye on the sphere, the sphere grid and FlightHelmet, all with the
// partly cloudy sky so the looks are easy to compare. Every style keeps Toon normal maps on and
// the Natural blend Softness at its default. The panel wraps the tips to the tooltip width.
const StylePreset STYLE_PRESETS[STYLE_PRESET_COUNT] = {
  {
    "Anime cel",
    "Full toon: every blend slider at 1, so Hybrid looks like NPR. "
    "Hard two-tone shadow, thin colored line.",
    "Modelled on the Guilty Gear Xrd art style.",
    {
      nullptr, nullptr,
      0,                                // rampChoice: two bands
      0.55f, 0.6f, 1.0f,                // two bands: edge, dark, lit
      0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
      glm::vec3(0.80f, 0.70f, 0.90f),   // two-band dark color: light violet
      WHITE,                            // two-band lit color
      WHITE, WHITE, WHITE,              // three-band colors: dark, middle, lit
      true,                             // bandColorsOn
      true, 0.5f,                       // shadow: toon shadow on, threshold
      true, 0.7f, 1.0f, true,           // highlight: on, threshold, strength, follows ramp
      TOON_AMBIENT_FLAT,                // toonAmbient
      glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
      true,                             // ambientTakesBandColors
      true, WHITE, 0.12f, 0.5f, true,   // rim: on, color, width, strength, lit side only (thin)
      false,                            // rim uses normal maps
    },
    TOON_REFLECTIONS_OFF, 0.75f, false,                   // toon reflections: menu, share, edges
    true, glm::vec3(0.15f, 0.10f, 0.20f), 1.0f,           // outline: on, color, width
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, 1.0f,   // blend sliders, tone mapping
    { false, false, false, false, false, false, false },  // Natural blend ticks
    { 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f },  // Natural blend Softness
    true, true,                                           // toon normal maps, NPR uses tone mapping
    0, 1.0f, 0,                                           // tone curve Off, exposure, partly cloudy
  },
  {
    "Soft illustration",
    "Mixed: half-toon shadow and ambient, softened diffuse, real highlights and reflections, "
    "toon rim.",
    "Modelled on Team Fortress 2.",
    {
      nullptr, nullptr,
      1,                                // rampChoice: three bands
      0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
      0.55f, 0.70f, 0.35f, 0.7f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
      WHITE, WHITE,                     // two-band colors: dark, lit
      glm::vec3(0.47f, 0.55f, 0.84f),   // three-band dark color: cool blue
      glm::vec3(0.88f, 0.84f, 0.90f),   // three-band middle color: between the two
      glm::vec3(1.0f, 0.93f, 0.80f),    // three-band lit color: warm
      true,                             // bandColorsOn
      true, 0.5f,                       // shadow: toon shadow on, threshold
      true, 0.5f, 1.0f, false,          // highlight: on, threshold, strength, follows ramp
      TOON_AMBIENT_SKY,                 // toonAmbient
      glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
      true,                             // ambientTakesBandColors
      true, WHITE, 0.2f, 0.3f, true,    // rim: on, color, width, strength, lit side only
      false,                            // rim uses normal maps
    },
    TOON_REFLECTIONS_OFF, 0.75f, false,                   // toon reflections: menu, share, edges
    false, glm::vec3(0.08f, 0.06f, 0.06f), 2.0f,          // outline: on, color, width
    { 0.5f, 0.6f, 0.0f, 0.5f, 0.0f, 1.0f, 1.0f }, 0.5f,   // blend sliders, tone mapping
    { false, false, false, false, false, false, false },  // Natural blend ticks
    { 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f },  // Natural blend Softness
    true, true,                                           // toon normal maps, NPR uses tone mapping
    0, 1.0f, 0,                                           // tone curve Off, exposure, partly cloudy
  },
  {
    "Comic",
    "Full toon: every blend slider at 1, so Hybrid looks like NPR. "
    "Deep black shadows, thick black line.",
    "Modelled on the Spider-Verse films.",
    {
      nullptr, nullptr,
      1,                                // rampChoice: three bands
      0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
      0.50f, 0.75f, 0.1f, 0.5f, 1.0f,   // three bands: first edge, second edge, dark, middle, lit
      WHITE, WHITE,                     // two-band colors: dark, lit
      WHITE, WHITE, WHITE,              // three-band colors: dark, middle, lit
      true,                             // bandColorsOn
      true, 0.5f,                       // shadow: toon shadow on, threshold
      true, 0.6f, 1.5f, false,          // highlight: on, threshold, strength, follows ramp
      TOON_AMBIENT_OFF,                 // toonAmbient
      glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
      true,                             // ambientTakesBandColors
      false, WHITE, 0.3f, 1.0f, true,   // rim: on, color, width, strength, lit side only
      false,                            // rim uses normal maps
    },
    TOON_REFLECTIONS_STEPPED, 0.75f, false,               // toon reflections: menu, share, edges
    true, glm::vec3(0.0f, 0.0f, 0.0f), 4.0f,              // outline: on, color, width (thick black)
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, 1.0f,   // blend sliders, tone mapping
    { false, false, false, false, false, false, false },  // Natural blend ticks
    { 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f },  // Natural blend Softness
    true, true,                                           // toon normal maps, NPR uses tone mapping
    0, 1.0f, 0,                                           // tone curve Off, exposure, partly cloudy
  },
  {
    "Real with toon accents",
    "Mostly realistic: only the highlight and the rim come from toon.",
    "Our own look.",
    {
      nullptr, nullptr,
      0,                                // rampChoice: two bands
      0.55f, 0.3f, 1.0f,                // two bands: edge, dark, lit
      0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
      WHITE, WHITE,                     // two-band colors: dark, lit
      WHITE, WHITE, WHITE,              // three-band colors: dark, middle, lit
      true,                             // bandColorsOn
      true, 0.5f,                       // shadow: toon shadow on, threshold
      true, 0.5f, 1.0f, false,          // highlight: on, threshold, strength, follows ramp
      TOON_AMBIENT_SKY,                 // toonAmbient
      glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
      true,                             // ambientTakesBandColors
      true, WHITE, 0.3f, 0.6f, true,    // rim: on, color, width, strength, lit side only
      false,                            // rim uses normal maps
    },
    TOON_REFLECTIONS_OFF, 0.75f, false,                   // toon reflections: menu, share, edges
    false, glm::vec3(0.08f, 0.06f, 0.06f), 2.0f,          // outline: on, color, width
    { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f }, 0.0f,   // blend sliders, tone mapping
    { false, false, false, false, false, false, false },  // Natural blend ticks
    { 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f },  // Natural blend Softness
    true, true,                                           // toon normal maps, NPR uses tone mapping
    2, 1.0f, 0,                                           // tone curve ACES fit, exposure, partly cloudy
  },
  {
    "Test1",
    "Toon light and shadow with mostly real highlights and reflections, softened by Natural "
    "blend.",
    "Inspired by the PBR and toon mix of Arknights: Endfield. Use Own blend per material for "
    "the full look.",
    {
      nullptr, nullptr,
      0,                                // rampChoice: two bands
      0.5f, 0.3f, 1.0f,                 // two bands: edge, dark, lit
      0.55f, 0.70f, 0.25f, 0.6f, 1.0f,  // three bands: first edge, second edge, dark, middle, lit
      glm::vec3(0.80f, 0.70f, 0.68f),   // two-band dark color: warm peach gray
      WHITE,                            // two-band lit color
      WHITE, WHITE, WHITE,              // three-band colors: dark, middle, lit
      true,                             // bandColorsOn
      true, 0.5f,                       // shadow: toon shadow on, threshold
      true, 0.6f, 0.6f, true,           // highlight: on, threshold, strength, follows ramp
      TOON_AMBIENT_SKY,                 // toonAmbient
      glm::vec3(0.2f, 0.2f, 0.2f),      // ambientColor
      true,                             // ambientTakesBandColors
      true,                             // rim on
      glm::vec3(0.85f, 0.90f, 1.0f),    // rim color: cool white
      0.15f, 0.4f, true,                // rim: width, strength, lit side only
      false,                            // rim uses normal maps
    },
    TOON_REFLECTIONS_PLAIN, 0.5f, false,                  // toon reflections: menu, share, edges
    true, glm::vec3(0.30f, 0.20f, 0.18f), 0.6f,           // outline: on, color, width
    { 1.0f, 0.8f, 0.3f, 0.5f, 0.2f, 1.0f, 1.0f }, 0.3f,   // blend sliders, tone mapping
    { false, true, true, true, true, false, false },      // Natural blend ticks
    { 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f },  // Natural blend Softness
    true, true,                                           // toon normal maps, NPR uses tone mapping
    0, 1.0f, 0,                                           // tone curve Off, exposure, partly cloudy
  },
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
  settings.twoBandDarkColor = preset.twoBandDarkColor;
  settings.twoBandLitColor = preset.twoBandLitColor;
  settings.threeBandDarkColor = preset.threeBandDarkColor;
  settings.threeBandMiddleColor = preset.threeBandMiddleColor;
  settings.threeBandLitColor = preset.threeBandLitColor;
  settings.bandColorsOn = preset.bandColorsOn;
  settings.toonShadowOn = preset.toonShadowOn;
  settings.shadowThreshold = preset.shadowThreshold;
  settings.highlightOn = preset.highlightOn;
  settings.highlightThreshold = preset.highlightThreshold;
  settings.highlightStrength = preset.highlightStrength;
  settings.highlightFollowsRamp = preset.highlightFollowsRamp;
  settings.toonAmbient = preset.toonAmbient;
  settings.ambientColor = preset.ambientColor;
  settings.ambientTakesBandColors = preset.ambientTakesBandColors;
  settings.rimOn = preset.rimOn;
  settings.rimColor = preset.rimColor;
  settings.rimWidth = preset.rimWidth;
  settings.rimStrength = preset.rimStrength;
  settings.rimLitSideOnly = preset.rimLitSideOnly;
  settings.rimUsesNormalMaps = preset.rimUsesNormalMaps;
}


// Copy a mix into the settings, the first six blend sliders and Tone mapping, nothing else
// The Outline slider is left as it is.
void applyMix(Settings& settings, const MixPreset& preset) {
  for (int i = 0; i < WEIGHT_OUTLINE; i++) {
    settings.weights[i] = preset.weights[i];
  }
  settings.toneMappingWeight = preset.toneMappingWeight;
}


// Copy a style into the settings: every saved preset value, the tone curve, exposure and the sky
void applyStyle(Settings& settings, const StylePreset& style) {
  applyToonStyle(settings, style.shading);
  settings.toonReflections = style.toonReflections;
  settings.reflectionShare = style.reflectionShare;
  settings.reflectionEdges = style.reflectionEdges;
  settings.outlineOn = style.outlineOn;
  settings.outlineColor = style.outlineColor;
  settings.outlineWidth = style.outlineWidth;
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    settings.weights[i] = style.weights[i];
    settings.naturalBlend[i] = style.naturalBlend[i];
    settings.naturalSoftness[i] = style.naturalSoftness[i];
  }
  settings.toneMappingWeight = style.toneMappingWeight;
  settings.toonNormalMaps = style.toonNormalMaps;
  settings.toonUsesToneMapping = style.toonUsesToneMapping;
  // The tone curve, exposure and the sky are not in the saved preset list, so styleStillOn
  // names these six itself
  settings.toneCurve = style.toneCurve;
  settings.exposure = style.exposure;
  // The sky as it comes, so every style looks the same on any start
  settings.environmentChoice = style.environmentChoice;
  settings.environmentRotation = 0.0f;
  settings.environmentIntensity = 1.0f;
  settings.backgroundChoice = BACKGROUND_SKY;
}


// Names an older version of the program wrote that it no longer reads
// toonMetalMix was a menu for how a metal's toon reflection went with its toon shading, which the
// Reflection share slider replaced. naturalBlend and naturalSoftness were one Natural blend tick and
// Softness for all terms, before each blend slider got its own.
static const char* OLD_PRESET_KEYS[] = { "toonMetalMix", "naturalBlend", "naturalSoftness" };

// Names of the Natural blend tick and Softness of each blend slider, in the order of weights
static const char* NATURAL_BLEND_KEYS[WEIGHT_COUNT] = {
  "shadowNatural", "diffuseNatural", "specularNatural", "ambientNatural", "reflectionsNatural", "rimNatural",
  "outlineNatural"
};
static const char* NATURAL_SOFTNESS_KEYS[WEIGHT_COUNT] = {
  "shadowNaturalSoftness", "diffuseNaturalSoftness", "specularNaturalSoftness",
  "ambientNaturalSoftness", "reflectionsNaturalSoftness", "rimNaturalSoftness",
  "outlineNaturalSoftness"
};

// The settings a saved preset holds, with their names in the file
// This list is the only place that names them: saving, loading and applying all go through it.
// It covers the 37 values of applyToonStyle and applyMix together, plus the three toon reflections
// settings, the three outline settings, the Outline blend slider, the seven Natural blend ticks
// and their seven Softness values, Toon normal maps and NPR uses tone mapping (60 in all).
// Of the built-in presets only the styles set all of them. The weights and the Natural blend
// values are arrays in Settings, so they get their own names here.
// A file saved before a setting was added has no line for it, and the setting keeps its default
// (toon reflections Off, or Highlight on, for example).
std::vector<PresetField> presetFields(Settings& s) {
  return {
    // NPR shading, what a toon style sets
    { "rampChoice", nullptr, &s.rampChoice, nullptr, nullptr, 0.0f, 1.0f },
    { "twoBandEdge", &s.twoBandEdge, nullptr, nullptr, nullptr, 0.05f, 0.95f },
    { "twoBandDark", &s.twoBandDark, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "twoBandLit", &s.twoBandLit, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "threeBandFirstEdge", &s.threeBandFirstEdge, nullptr, nullptr, nullptr, 0.05f, 0.95f },
    { "threeBandSecondEdge", &s.threeBandSecondEdge, nullptr, nullptr, nullptr, 0.05f, 0.95f },
    { "threeBandDark", &s.threeBandDark, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "threeBandMiddle", &s.threeBandMiddle, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "threeBandLit", &s.threeBandLit, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "twoBandDarkColor", nullptr, nullptr, nullptr, &s.twoBandDarkColor, 0.0f, 1.0f },
    { "twoBandLitColor", nullptr, nullptr, nullptr, &s.twoBandLitColor, 0.0f, 1.0f },
    { "threeBandDarkColor", nullptr, nullptr, nullptr, &s.threeBandDarkColor, 0.0f, 1.0f },
    { "threeBandMiddleColor", nullptr, nullptr, nullptr, &s.threeBandMiddleColor, 0.0f, 1.0f },
    { "threeBandLitColor", nullptr, nullptr, nullptr, &s.threeBandLitColor, 0.0f, 1.0f },
    { "bandColorsOn", nullptr, nullptr, &s.bandColorsOn, nullptr, 0.0f, 1.0f },
    { "toonShadowOn", nullptr, nullptr, &s.toonShadowOn, nullptr, 0.0f, 1.0f },
    { "shadowThreshold", &s.shadowThreshold, nullptr, nullptr, nullptr, 0.05f, 0.95f },
    { "highlightOn", nullptr, nullptr, &s.highlightOn, nullptr, 0.0f, 1.0f },
    { "highlightThreshold", &s.highlightThreshold, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "highlightStrength", &s.highlightStrength, nullptr, nullptr, nullptr, 0.0f, 4.0f },
    { "highlightFollowsRamp", nullptr, nullptr, &s.highlightFollowsRamp, nullptr, 0.0f, 1.0f },
    { "toonAmbient", nullptr, &s.toonAmbient, nullptr, nullptr, (float)TOON_AMBIENT_FLAT,
      (float)TOON_AMBIENT_OFF },
    { "ambientColor", nullptr, nullptr, nullptr, &s.ambientColor, 0.0f, 1.0f },
    { "ambientTakesBandColors", nullptr, nullptr, &s.ambientTakesBandColors, nullptr, 0.0f, 1.0f },
    { "rimOn", nullptr, nullptr, &s.rimOn, nullptr, 0.0f, 1.0f },
    { "rimColor", nullptr, nullptr, nullptr, &s.rimColor, 0.0f, 1.0f },
    { "rimWidth", &s.rimWidth, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "rimStrength", &s.rimStrength, nullptr, nullptr, nullptr, 0.0f, 2.0f },
    { "rimLitSideOnly", nullptr, nullptr, &s.rimLitSideOnly, nullptr, 0.0f, 1.0f },
    { "rimUsesNormalMaps", nullptr, nullptr, &s.rimUsesNormalMaps, nullptr, 0.0f, 1.0f },
    // Toon reflections, which the toon styles leave as they are
    { "toonReflections", nullptr, &s.toonReflections, nullptr, nullptr, (float)TOON_REFLECTIONS_OFF,
      (float)TOON_REFLECTIONS_STEPPED },
    { "reflectionShare", &s.reflectionShare, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "reflectionEdges", nullptr, nullptr, &s.reflectionEdges, nullptr, 0.0f, 1.0f },
    // Outline, which the toon styles leave as it is
    { "outlineOn", nullptr, nullptr, &s.outlineOn, nullptr, 0.0f, 1.0f },
    { "outlineColor", nullptr, nullptr, nullptr, &s.outlineColor, 0.0f, 1.0f },
    { "outlineWidth", &s.outlineWidth, nullptr, nullptr, nullptr, 0.0f, OUTLINE_WIDTH_MAX },
    // Blend sliders, what a mix sets
    { "shadowWeight", &s.weights[0], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "diffuseWeight", &s.weights[1], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "specularWeight", &s.weights[2], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "ambientWeight", &s.weights[3], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "reflectionsWeight", &s.weights[4], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "rimWeight", &s.weights[5], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "outlineWeight", &s.weights[6], nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "toneMappingWeight", &s.toneMappingWeight, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[0], nullptr, nullptr, &s.naturalBlend[0], nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[1], nullptr, nullptr, &s.naturalBlend[1], nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[2], nullptr, nullptr, &s.naturalBlend[2], nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[3], nullptr, nullptr, &s.naturalBlend[3], nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[4], nullptr, nullptr, &s.naturalBlend[4], nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[5], nullptr, nullptr, &s.naturalBlend[5], nullptr, 0.0f, 1.0f },
    { NATURAL_BLEND_KEYS[6], nullptr, nullptr, &s.naturalBlend[6], nullptr, 0.0f, 1.0f },
    { NATURAL_SOFTNESS_KEYS[0], &s.naturalSoftness[0], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    { NATURAL_SOFTNESS_KEYS[1], &s.naturalSoftness[1], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    { NATURAL_SOFTNESS_KEYS[2], &s.naturalSoftness[2], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    { NATURAL_SOFTNESS_KEYS[3], &s.naturalSoftness[3], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    { NATURAL_SOFTNESS_KEYS[4], &s.naturalSoftness[4], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    { NATURAL_SOFTNESS_KEYS[5], &s.naturalSoftness[5], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    { NATURAL_SOFTNESS_KEYS[6], &s.naturalSoftness[6], nullptr, nullptr, nullptr, 0.0f, 0.5f },
    // Two switches from other sections that a saved preset keeps too, as they change the toon look
    { "toonNormalMaps", nullptr, nullptr, &s.toonNormalMaps, nullptr, 0.0f, 1.0f },
    { "toonUsesToneMapping", nullptr, nullptr, &s.toonUsesToneMapping, nullptr, 0.0f, 1.0f },
  };
}


// Copy the values of one field list into another made the same way, and nothing else
void copyFields(const std::vector<PresetField>& to, const std::vector<PresetField>& from) {
  for (int i = 0; i < (int)to.size(); i++) {
    if (to[i].number != nullptr) {
      *to[i].number = *from[i].number;
    } else if (to[i].choice != nullptr) {
      *to[i].choice = *from[i].choice;
    } else if (to[i].flag != nullptr) {
      *to[i].flag = *from[i].flag;
    } else {
      *to[i].color = *from[i].color;
    }
  }
}


// Copy every field of the saved preset list from one Settings into another, and nothing else
static void copyPresetFields(Settings& to, Settings& from) {
  copyFields(presetFields(to), presetFields(from));
}


// Whether two numbers are the same within the tolerance of the style buttons
// 0.0005 is far below what a slider step changes, but still covers rounding.
static bool sameNumber(float a, float b) {
  return std::fabs(a - b) <= 0.0005f;
}


// What each style gives, made once with applyStyle itself on default settings
// applyStyle sets all the saved preset values, so the defaults underneath never show through.
// styleResultFields is the saved preset list of each result, also made once. Its pointers point
// into styleResults, which never moves, so they stay good.
static Settings styleResults[STYLE_PRESET_COUNT];
static std::vector<PresetField> styleResultFields[STYLE_PRESET_COUNT];
static bool styleResultsMade = false;


// Whether every value applyStyle sets still has the style's value: the saved preset list, then
// the six values the list does not have (the ones at the end of applyStyle)
// currentFields is the saved preset list of current and wantedFields the one of wanted, so the
// lists are not made again for every style.
static bool styleStillOn(Settings& current, const std::vector<PresetField>& currentFields,
                         Settings& wanted, const std::vector<PresetField>& wantedFields) {
  for (int i = 0; i < (int)currentFields.size(); i++) {
    const PresetField& a = currentFields[i];
    const PresetField& b = wantedFields[i];
    if (a.number != nullptr && !sameNumber(*a.number, *b.number)) {
      return false;
    }
    if (a.choice != nullptr && *a.choice != *b.choice) {
      return false;
    }
    if (a.flag != nullptr && *a.flag != *b.flag) {
      return false;
    }
    if (a.color != nullptr && (!sameNumber(a.color->r, b.color->r) ||
                               !sameNumber(a.color->g, b.color->g) ||
                               !sameNumber(a.color->b, b.color->b))) {
      return false;
    }
  }
  return current.toneCurve == wanted.toneCurve && sameNumber(current.exposure, wanted.exposure) &&
         current.environmentChoice == wanted.environmentChoice &&
         sameNumber(current.environmentRotation, wanted.environmentRotation) &&
         sameNumber(current.environmentIntensity, wanted.environmentIntensity) &&
         current.backgroundChoice == wanted.backgroundChoice;
}


// The style whose values the settings still have, or -1 when none
// The panel asks this every frame, so the style results and their lists are made only once, the
// list of the settings once per call, and the settings are not copied.
int matchingStyle(Settings& settings) {
  if (!styleResultsMade) {
    for (int i = 0; i < STYLE_PRESET_COUNT; i++) {
      applyStyle(styleResults[i], STYLE_PRESETS[i]);
      styleResultFields[i] = presetFields(styleResults[i]);
    }
    styleResultsMade = true;
  }
  std::vector<PresetField> settingsFields = presetFields(settings);
  for (int i = 0; i < STYLE_PRESET_COUNT; i++) {
    if (styleStillOn(settings, settingsFields, styleResults[i], styleResultFields[i])) {
      return i;
    }
  }
  return -1;
}


// Read one number and keep it in the field's range, returns false when it is not a number
static bool readNumber(std::istringstream& line, const PresetField& field, float& value) {
  if (!(line >> value) || !std::isfinite(value)) {
    return false;
  }
  value = std::clamp(value, field.low, field.high);
  return true;
}


// Read the value of one setting line into a field
// Returns false when the value is not valid or when anything but spaces follows it, and then the
// field keeps its old value.
bool readField(std::istringstream& line, const PresetField& field) {
  if (field.number != nullptr) {
    float value = 0.0f;
    if (!readNumber(line, field, value)) {
      return false;
    }
    std::string rest;
    if (line >> rest) {
      return false;
    }
    *field.number = value;
  } else if (field.choice != nullptr) {
    int value = 0;
    std::string rest;
    if (!(line >> value) || (line >> rest)) {
      return false;
    }
    *field.choice = std::clamp(value, (int)field.low, (int)field.high);
  } else if (field.flag != nullptr) {
    bool value = false;
    std::string rest;
    if (!(line >> std::boolalpha >> value) || (line >> rest)) {
      return false;
    }
    *field.flag = value;
  } else {
    glm::vec3 value;
    if (!readNumber(line, field, value.r) || !readNumber(line, field, value.g) ||
        !readNumber(line, field, value.b)) {
      return false;
    }
    std::string rest;
    if (line >> rest) {
      return false;
    }
    *field.color = value;
  }
  return true;
}


// A name has 1 to SAVED_PRESET_NAME_MAX bytes and no "##" (a UTF-8 letter can take up to 4 bytes)
// ImGui hides everything after "##" in a button, so such a name would show wrong.
bool validPresetName(const std::string& name) {
  return !name.empty() && (int)name.size() <= SAVED_PRESET_NAME_MAX &&
         name.find("##") == std::string::npos;
}


// The file has one line "preset <name>" for each preset, then one line per setting with its
// name from presetFields and its value, for example "twoBandEdge 0.55" or "ambientColor 0.2 0.2 0.2".
// Empty lines and lines starting with # are skipped. A setting that is missing keeps its default,
// so a file saved before a setting existed (the band colors or the rim light, for example) still
// loads.
// A line that can not be read is skipped and counted. An unknown name ends the current preset, so
// a mistyped "preset" line can not let the next settings change the preset before it. Names of
// settings the program no longer has (see OLD_PRESET_KEYS) are skipped quietly.
std::vector<SavedPreset> loadSavedPresets(const std::string& path, std::string& message) {
  std::vector<SavedPreset> presets;
  message = "";
  // Binary mode, because in text mode Windows stops reading at a Ctrl+Z byte
  std::ifstream file(readableFile(path), std::ios::binary);
  if (!file) {
    return presets;
  }

  int badLines = 0;
  // Index of the preset the setting lines belong to, -1 when there is none
  int current = -1;
  std::string text;
  while (std::getline(file, text)) {
    // A file edited on Windows ends each line with a carriage return
    if (!text.empty() && text.back() == '\r') {
      text.pop_back();
    }
    std::istringstream line(text);
    std::string key;
    if (!(line >> key) || key[0] == '#') {
      continue;
    }
    bool old = false;
    for (const char* oldKey : OLD_PRESET_KEYS) {
      if (key == oldKey) {
        old = true;
      }
    }
    if (old) {
      continue;
    }

    if (key == "preset") {
      // The name is the rest of the line, without the spaces around it
      std::string name;
      std::getline(line, name);
      name.erase(0, name.find_first_not_of(' '));
      name.erase(name.find_last_not_of(' ') + 1);
      current = -1;
      if (!validPresetName(name)) {
        badLines++;
        continue;
      }
      // A name that comes twice starts over, so each name stays one preset
      for (int i = 0; i < (int)presets.size(); i++) {
        if (presets[i].name == name) {
          current = i;
          presets[i].values = Settings();
        }
      }
      if (current == -1) {
        presets.push_back({ name, Settings() });
        current = (int)presets.size() - 1;
      }
      continue;
    }

    // A setting line: find its field and read the value
    bool known = false;
    bool read = false;
    if (current != -1) {
      for (const PresetField& field : presetFields(presets[current].values)) {
        if (key == field.key) {
          known = true;
          read = readField(line, field);
        }
      }
    }
    if (!known) {
      current = -1;
    }
    if (!read) {
      badLines++;
    }
  }

  if (badLines > 0) {
    message = "Skipped " + std::to_string(badLines) + " line(s) of the saved presets file that could not be read";
  }
  return presets;
}


// A number as short text that still reads back as exactly the same float
// Six digits are enough for slider values such as 0.55. Nine digits always read back exactly
// (std::numeric_limits<float>::max_digits10), so the loop stops at nine at the latest.
std::string numberText(float value) {
  std::string text;
  for (int digits = 6; digits <= 9; digits++) {
    std::ostringstream out;
    out << std::setprecision(digits) << value;
    text = out.str();
    float readBack = 0.0f;
    std::istringstream(text) >> readBack;
    if (readBack == value) {
      break;
    }
  }
  return text;
}


// Write one setting line: the field's name and its value, true or false for a tick box
void writeField(std::ostream& file, const PresetField& field) {
  file << field.key;
  if (field.number != nullptr) {
    file << " " << numberText(*field.number);
  } else if (field.choice != nullptr) {
    file << " " << *field.choice;
  } else if (field.flag != nullptr) {
    file << " " << (*field.flag ? "true" : "false");
  } else {
    file << " " << numberText(field.color->r) << " " << numberText(field.color->g) << " "
         << numberText(field.color->b);
  }
  file << "\n";
}


// Close the finished temporary file and put it in place of the file at path
// Returns false, and leaves the old file as it was, when anything went wrong.
// rename does not replace an existing file on Windows, so the old file is first renamed to
// "<path>.old" and only removed once the new one is in place. If the program stops in between,
// one of the two is always there, and readableFile finds it at the next start.
bool replaceWithTempFile(std::ofstream& file, const std::string& tempPath, const std::string& path) {
  // Closing writes what is left in the buffer, so a full disk can still show up here
  file.close();
  if (file.fail()) {
    std::remove(tempPath.c_str());
    return false;
  }
  std::string oldPath = path + ".old";
  bool hadFile = (bool)std::ifstream(path);
  if (hadFile) {
    // A .old left from an earlier stop is not needed while the file itself is there
    std::remove(oldPath.c_str());
    if (std::rename(path.c_str(), oldPath.c_str()) != 0) {
      // The old file could not be moved (it is read-only, for example), so it stays as it was
      std::remove(tempPath.c_str());
      return false;
    }
  }
  if (std::rename(tempPath.c_str(), path.c_str()) != 0) {
    // The old file goes back; the temporary file is kept in case that did not work either
    if (hadFile) {
      std::rename(oldPath.c_str(), path.c_str());
    }
    return false;
  }
  // The new file has everything, so the old one (or one left from an earlier stop) can go
  std::remove(oldPath.c_str());
  return true;
}


// The file to read for path: path itself, or "<path>.old" when only that one is there because the
// program stopped while replacing the file (see replaceWithTempFile)
std::string readableFile(const std::string& path) {
  if (!std::ifstream(path) && std::ifstream(path + ".old")) {
    return path + ".old";
  }
  return path;
}


// Writes every preset in the format loadSavedPresets reads, true and false for the tick box
// The list goes to a temporary file first, and only when that worked does it replace the old
// file, so a failed write never loses the presets that were there.
bool writeSavedPresets(const std::string& path, const std::vector<SavedPreset>& presets) {
  std::string tempPath = path + ".tmp";
  std::ofstream file(tempPath);
  if (!file) {
    return false;
  }
  file << "# Saved presets of the viewer, written by the Save current button\n";
  file << "# \"preset <name>\" starts a preset, then each line is a setting and its value\n";
  for (const SavedPreset& preset : presets) {
    Settings values = preset.values;
    file << "\npreset " << preset.name << "\n";
    for (const PresetField& field : presetFields(values)) {
      writeField(file, field);
    }
  }
  return replaceWithTempFile(file, tempPath, path);
}


// A saved preset made from the current settings: the 60 values of the list, the rest at defaults
SavedPreset makeSavedPreset(const std::string& name, const Settings& settings) {
  SavedPreset preset = { name, Settings() };
  // presetFields needs a Settings it can point into, so it gets a copy
  Settings current = settings;
  copyPresetFields(preset.values, current);
  return preset;
}


// Copy each field of the list from the preset into the settings
void applySavedPreset(Settings& settings, const SavedPreset& preset) {
  // presetFields needs a Settings it can point into, and the preset is const, so it gets a copy
  Settings values = preset.values;
  copyPresetFields(settings, values);
}

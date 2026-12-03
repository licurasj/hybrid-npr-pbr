#pragma once

#include <glm/glm.hpp>

#include <map>
#include <string>
#include <vector>

// The first two entries of the model menu, which are built by the program and not loaded from files
const int MODEL_SPHERE = 0;
const int MODEL_SPHERE_GRID = 1;

// Entries of the sphere material menu: Plain is the sphere with the panel's material,
// the others put a texture set from assets/materials onto it (see SPHERE_MATERIAL_SETS in main.cpp)
const int SPHERE_MATERIAL_PLAIN = 0;
const int SPHERE_MATERIAL_COUNT = 8;
const char* const SPHERE_MATERIAL_NAMES[SPHERE_MATERIAL_COUNT] = {
  "Plain", "Cloth", "Leather", "Metal", "Stone", "Wood", "Velvet", "Gold",
};

// Entries of the background menu
const int BACKGROUND_SKY = 0;
const int BACKGROUND_BLURRED_SKY = 1;
const int BACKGROUND_PLAIN = 2;

// Entries of the environment method menu
// shaders/pbr_terms.glsl has the same numbers (METHOD_SIMPLE); change both together.
const int METHOD_SIMPLE = 0;
const int METHOD_PREFILTERED = 1;

// Entries of the toon ambient menu
// shaders/npr_terms.glsl has the same numbers (TOON_AMBIENT_FLAT and the others); change both together.
// Off came last, so the numbers in older saved presets files keep their meaning.
const int TOON_AMBIENT_FLAT = 0;
const int TOON_AMBIENT_SKY = 1;
const int TOON_AMBIENT_SKY_BANDED = 2;
const int TOON_AMBIENT_OFF = 3;

// Entries of the toon reflections menu
// shaders/npr_terms.glsl has the same numbers (TOON_REFLECTIONS_OFF and the others); change both together.
const int TOON_REFLECTIONS_OFF = 0;
const int TOON_REFLECTIONS_PLAIN = 1;
const int TOON_REFLECTIONS_STEPPED = 2;

// Starting value of the Reflection share: the part of a metal's toon shading that its toon
// reflection takes over (0 keeps the toon shading, 1 shows only the reflection)
// Picked by eye; 0.75 makes gold read as gold in the sun and still shows the light side.
const float DEFAULT_REFLECTION_SHARE = 0.75f;

// Starting value of the Natural blend Softness: the extra half width of the toon edges at Hybrid
// weight 0, in each edge's own units (it shrinks to 0 at weight 1)
// Picked by eye; 0.25 keeps the toon shapes visible at weight 0.5, 0.5 hides most bands there.
const float DEFAULT_NATURAL_SOFTNESS = 0.25f;

// Entries of the shadow map size menu, the side of the square depth image in texels
const int SHADOW_MAP_SIZE_COUNT = 3;
const int SHADOW_MAP_SIZES[SHADOW_MAP_SIZE_COUNT] = { 1024, 2048, 4096 };

// Number of blend sliders: shadow, diffuse, specular, ambient, reflections, rim and outline
const int WEIGHT_COUNT = 7;
// Place of the outline among them, the last one
// The outline is drawn by its own pass, not by the shading, and the mixes leave it as it is.
const int WEIGHT_OUTLINE = 6;

// Outline width range and starting value, in pixels as seen at the start view in a window
// 1080 pixels high (see outlineWorldWidth in renderer.cpp)
const float OUTLINE_WIDTH_MAX = 8.0f;
const float DEFAULT_OUTLINE_WIDTH = 2.0f;

// Range of a material's own outline width, as a factor of the common width
// 0 removes that material's line, 3 makes it three times as wide.
const float OUTLINE_WIDTH_FACTOR_MAX = 3.0f;

// The blend sliders of one material of a model file
// When own is ticked the Hybrid view draws the material with these seven weights instead of the
// model-wide ones. The first tick copies the model-wide sliders, so nothing jumps. Unticking
// keeps the weights (kept stays true), so ticking again brings them back.
// Own outline works the same way, on its own: when ownOutline is ticked the material's line has
// its own color and a width factor times the common width. The first tick copies the common
// color, and unticking keeps both values (outlineKept stays true).
struct MaterialBlend {
  bool own = false;
  bool kept = false;
  float weights[WEIGHT_COUNT] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };

  bool ownOutline = false;
  bool outlineKept = false;
  // Picked by eye like the common outline color, so it is an sRGB value
  glm::vec3 outlineColor = glm::vec3(0.08f, 0.06f, 0.06f);
  float outlineWidthFactor = 1.0f;
};

// Every value the control panel can change
// The panel writes these and the drawing code reads them.
struct Settings {
  // Light direction in degrees, set by the right mouse button or the panel
  float lightYaw = 45.0f;
  float lightPitch = 30.0f;

  // Light brightness, the light color is white
  float lightIntensity = 3.0f;

  // Brightness factor before the tone curve, 1 leaves the picture as it is
  float exposure = 1.0f;

  // Tone curve that squeezes bright values into what the screen can show,
  // in the order of the tone curve menu: 0 Off, 1 Reinhard, 2 ACES fit
  int toneCurve = 0;

  // Whether the NPR view also gets exposure and the tone curve
  // When it is off, the NPR colors are shown as computed, only cut off at 1.
  bool toonUsesToneMapping = true;

  // Whether a debug view gets exposure and the tone curve
  // It is set again each time the debug view changes, see the debug view menu in the panel.
  // The normal lit picture always gets them.
  bool debugViewToneMapping = true;

  // Shadow of the light
  // Whether the light casts shadows at all, off lights everything as if nothing were in the way
  bool shadowsOn = true;
  // Distance between the shadow map reads that are averaged for the soft edge, in shadow map texels
  // 0 reads one place only (still a little soft from the linear filter), 2 gives the widest edge.
  float shadowSoftness = 1.0f;
  // Extra margin, in shadow map texels, on top of the soft edge's width: each point is moved out
  // along its normal by Bias plus Softness texels before it is looked up. It keeps a lit surface
  // from shadowing itself in small spots.
  float shadowBias = 2.0f;
  // Size of the shadow map, an entry of SHADOW_MAP_SIZES (0 is 1024, 1 is 2048, 2 is 4096)
  int shadowMapSizeChoice = 1;

  // Environment image that lights the PBR side and is shown as the sky,
  // in the order of the environment menu (0 is the partly cloudy sky)
  int environmentChoice = 0;
  // What is drawn behind the model, see BACKGROUND_SKY and the others above
  // The environment lights the model and shows in its reflections whichever is picked.
  int backgroundChoice = BACKGROUND_SKY;
  // Turn of the environment around the vertical axis in degrees
  float environmentRotation = 0.0f;
  // Brightness factor for the whole environment: sky, fill light and reflections
  float environmentIntensity = 1.0f;
  // How the fill light and the reflections are worked out: the simple method reads the ordinary
  // mip levels of the environment, the prefiltered method the maps made at startup
  int environmentMethod = METHOD_PREFILTERED;

  // Which entry of the model menu is shown, see MODEL_SPHERE and MODEL_SPHERE_GRID above
  // The model files come after those two.
  int modelChoice = 0;

  // Which texture set is on the sphere, see SPHERE_MATERIAL_NAMES above
  // The sphere grid and the model files do not use it.
  int sphereMaterialChoice = SPHERE_MATERIAL_PLAIN;

  // Whether the edges of cut-out parts (leaves, hair cards, labels with holes) are smoothed
  // using the samples of each pixel, instead of a hard stair-stepped cut
  bool smoothCutoutEdges = true;

  // Normal maps: fine bumps and dents from a texture bend the normal used for the lighting
  // Each side has its own switch, so the realistic and the toon picture can be compared with and
  // without them. Strength multiplies the bend the file asks for: 0 flat, 1 as the file says,
  // 2 twice as strong.
  bool realisticNormalMaps = true;
  bool toonNormalMaps = true;
  float normalStrength = 1.0f;

  // Material of the sphere, a loaded model uses the values from its file
  glm::vec3 baseColor = glm::vec3(0.8f, 0.3f, 0.2f);
  float metallic = 0.0f;
  float roughness = 0.5f;

  // Stylized shading
  // How many bands the toon diffuse has, in the order of the ramp menu:
  // 0 two bands, 1 three bands
  int rampChoice = 0;
  // Each ramp keeps its own band edges and band brightness. An edge is the position from 0 (dark
  // end) to 1 (lit end) where one band turns into the next; 0.5 is where the light stops reaching.
  // The brightness of a band multiplies the base color, 1 is as lit as the physical side facing
  // the light. Brightness values are linear.
  float twoBandEdge = 0.55f;
  float twoBandDark = 0.3f;
  float twoBandLit = 1.0f;
  // The second edge is kept at or above the first one
  float threeBandFirstEdge = 0.55f;
  float threeBandSecondEdge = 0.70f;
  float threeBandDark = 0.25f;
  float threeBandMiddle = 0.6f;
  float threeBandLit = 1.0f;
  // Each band also has a color, which multiplies the base color like the brightness does, so the
  // darker bands and the cast shadow can turn warm or cool instead of only darker. White leaves
  // the picture as it is. Picked by eye like the ambient color, so they are sRGB values; the
  // renderer turns them into linear ones.
  glm::vec3 twoBandDarkColor = glm::vec3(1.0f, 1.0f, 1.0f);
  glm::vec3 twoBandLitColor = glm::vec3(1.0f, 1.0f, 1.0f);
  glm::vec3 threeBandDarkColor = glm::vec3(1.0f, 1.0f, 1.0f);
  glm::vec3 threeBandMiddleColor = glm::vec3(1.0f, 1.0f, 1.0f);
  glm::vec3 threeBandLitColor = glm::vec3(1.0f, 1.0f, 1.0f);
  // Whether the band colors are used; off, the bands are white (the colors above are kept)
  bool bandColorsOn = true;
  // Whether the toon side has cast shadows; off, every point counts as lit on the toon side
  // (the bands still turn dark where the surface faces away from the light)
  bool toonShadowOn = true;
  // Shadow visibility where the toon shadow edge sits: a point counts as in shadow when less
  // than this part of the 9 shadow map reads see the light
  float shadowThreshold = 0.5f;
  // Whether the toon highlight is drawn at all
  bool highlightOn = true;
  // Where the edge of the toon highlight sits: 0.5 puts it where the GGX shape of the highlight
  // has fallen to half its peak, a higher value makes the spot smaller
  float highlightThreshold = 0.5f;
  // Brightness of the toon highlight, 1 is as bright as a white surface facing the light
  float highlightStrength = 1.0f;
  // Whether the toon highlight is dimmed by the ramp band it falls in
  bool highlightFollowsRamp = false;
  // Where the toon ambient light comes from, see TOON_AMBIENT_FLAT and the others above:
  // a flat color, the sky's fill light, the sky's fill light put into the ramp bands, or none
  int toonAmbient = TOON_AMBIENT_SKY;
  // Flat ambient color, used only when the toon ambient is Flat
  glm::vec3 ambientColor = glm::vec3(0.2f, 0.2f, 0.2f);
  // Whether the toon ambient is also tinted by the band colors (not their brightness), so a
  // colored shadow is not washed out by an untinted fill light
  bool ambientTakesBandColors = true;
  // Rim light: a bright edge where the surface turns away from the camera, added on top
  // Off by default, so the toon picture stays as it was until it is turned on.
  bool rimOn = false;
  // Rim color, picked by eye like the band colors, so it is an sRGB value
  glm::vec3 rimColor = glm::vec3(1.0f, 1.0f, 1.0f);
  // How far the rim reaches in from the outline: 0 shows nothing, 1 covers the side facing the camera
  float rimWidth = 0.3f;
  // Brightness of the rim, 1 is as bright as a white surface facing the light
  float rimStrength = 1.0f;
  // Whether the rim shows only where the light reaches (not in shadow, not on the far side)
  bool rimLitSideOnly = true;
  // Whether the rim uses the normal map (then it follows Toon normal maps); off it uses the plain
  // normal, which gives a clean ring instead of specks on bumpy surfaces
  bool rimUsesNormalMaps = false;
  // Toon reflections: metals reflect the sky on the toon side, see TOON_REFLECTIONS_OFF above
  // Off by default, so the toon picture stays as it was until it is turned on. Plain sky shows the
  // reflection as it is, Stepped sky cuts its brightness into the ramp's steps.
  int toonReflections = TOON_REFLECTIONS_OFF;
  // Part of a metal's toon diffuse and ambient that its reflection takes over, 0 to 1:
  // toon metal = (1 - share) x toon shading + share x reflection (times metallic)
  float reflectionShare = DEFAULT_REFLECTION_SHARE;
  // Whether the share grows toward the outline, as a real metal mirrors more at grazing angles
  bool reflectionEdges = false;

  // Outline: a dark line around the model in the NPR and Hybrid views
  // Off by default, so the toon picture stays as it was until it is turned on.
  bool outlineOn = false;
  // Outline color, picked by eye like the rim color, so it is an sRGB value
  glm::vec3 outlineColor = glm::vec3(0.08f, 0.06f, 0.06f);
  // Outline width in pixels as seen at the start view in a window 1080 pixels high
  // It is turned into a fixed distance in the world, so the line grows when zooming in.
  float outlineWidth = DEFAULT_OUTLINE_WIDTH;

  // Blend weights for shadow, diffuse, specular, ambient, reflections, rim and outline
  // 0 is physical and 1 is stylized. The rim and the outline have no physical version, so 0 there
  // is no rim and no outline.
  float weights[WEIGHT_COUNT] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };

  // Blend weight for the tone mapping of the Hybrid view
  // 0 shows it like the PBR view and 1 like the NPR view.
  // When the NPR view uses tone mapping too, both ends are the same.
  float toneMappingWeight = 0.5f;

  // Natural blend, on or off for each blend slider, in the same order as weights
  // When on, the term's toon edges go from soft to sharp as its slider moves toward NPR (the PBR
  // and NPR versions are still mixed); for Rim the rim's reach grows too, and for Reflections the
  // toon reflections morph. For Outline the line keeps its full width and fades instead of
  // getting thinner. Off, the term is mixed as usual.
  bool naturalBlend[WEIGHT_COUNT] = { false, false, false, false, false, false, false };
  // Extra half width of each term's toon edges at weight 0 with Natural blend, 0 to 0.5
  // The outline has no toon edges, so its value is kept but not used.
  float naturalSoftness[WEIGHT_COUNT] = { DEFAULT_NATURAL_SOFTNESS, DEFAULT_NATURAL_SOFTNESS,
                                          DEFAULT_NATURAL_SOFTNESS, DEFAULT_NATURAL_SOFTNESS,
                                          DEFAULT_NATURAL_SOFTNESS, DEFAULT_NATURAL_SOFTNESS,
                                          DEFAULT_NATURAL_SOFTNESS };

  // Blend sliders of each material, one list per model file, found by the file's path
  // They are kept while the program runs, so switching back to a model brings its values back.
  // A model only ever reads its own list. The sphere and the sphere grid have none.
  std::map<std::string, std::vector<MaterialBlend>> materialBlends;
  // Path of the shown model file, the key of its list above; empty for the sphere and sphere grid
  std::string shownModelFile;
  // Material picked in the Materials list of the panel, a number into the model's material list
  int selectedMaterial = 0;
  // How strongly the picked material is tinted right now, from 0 (not at all) to 1
  // The Flash selected button sets it to 1 and the panel lets it fade out again.
  float flashStrength = 0.0f;

  // Whether the maps made at startup could be built, set by the program each frame so the panel
  // can grey out what would change nothing without them: the toon reflections read the
  // prefiltered map, and the prefiltered method needs all three maps (else Simple is used)
  bool prefilteredMapReady = true;
  bool prefilteredMethodReady = true;
  // Edges reflect more reads the BRDF lookup table, so it needs that one too
  bool lookupTableReady = true;

  // Which views are shown side by side, in the order of the view mode menu
  // 0 shows PBR, Hybrid and NPR side by side.
  int viewMode = 0;

  // Which value the shader shows on its own, in the order of the debug view menu
  // 0 is the normal lit picture.
  int debugView = 0;

  // Floor grid and the axis indicator in the corner of each view
  bool showGrid = true;
  // Gray ground plane just under the grid, which catches the shadow
  bool showGround = true;
  bool showAxes = true;
};

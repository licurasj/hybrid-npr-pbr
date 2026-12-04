#include "ui.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>

#include "presets.h"
#include "setups.h"


// Panel width and text size before scaling for the monitor
const float PANEL_WIDTH = 380.0f;
const float UI_SIZE = 1.3f;

// Monitor scale used for the panel
float uiScale = 1.0f;

// OpenGL version text shown in the info block
std::string glVersionText;

// System fonts with Chinese and Japanese letters, tried in this order; the first one found is
// added to the panel font. ImGui's own font only has Latin letters, and these fonts come with the
// system, so no font file has to be part of the project.
// Windows: Microsoft YaHei, Yu Gothic, Meiryo. macOS: PingFang, Hiragino.
// Linux: Noto Sans CJK, where the common distributions put it.
static const char* const CJK_FONT_FILES[] = {
  "C:/Windows/Fonts/msyh.ttc",
  "C:/Windows/Fonts/YuGothM.ttc",
  "C:/Windows/Fonts/meiryo.ttc",
  "/System/Library/Fonts/PingFang.ttc",
  "/System/Library/Fonts/Hiragino Sans GB.ttc",
  "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
  "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
  "/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc",
};

// Whether one of the fonts above was found, so the panel can show names in those letters
bool panelHasCjkFont = false;

// Saved presets shown in the Presets section, the file they are kept in, and a message when the
// file could not be read or written
std::vector<SavedPreset> savedPresets;
std::string savedPresetsPath;
std::string savedPresetsMessage;

// Text in the name box next to the Save current button
// One more than the longest name, for the 0 at the end of the text
char newPresetName[SAVED_PRESET_NAME_MAX + 1] = "";
// The name box of the material editor's Presets part, kept apart so typing in one box does not
// show up in the other
char newMaterialPresetName[SAVED_PRESET_NAME_MAX + 1] = "";

// Model setups: the ready-made ones from the assets folder (never written), the saved ones and
// the file they are kept in
std::vector<ModelSetup> readyMadeSetups;
std::vector<ModelSetup> savedSetups;
std::string savedSetupsPath;
// What reading the files at start found (skipped lines, a file too large); it stays until the
// next start, because saving does not change it
std::string setupsFileNote;
// When the saved file was too large to read whole, Save setup and Delete are off, so the part that
// was read can never replace the whole file
bool savedSetupsTooLarge = false;
// A message from the last Save setup or Delete
std::string setupsMessage;
// Text in the name box next to the Save setup button
char newSetupName[SAVED_PRESET_NAME_MAX + 1] = "";
// How many materials of the last clicked setup the shown model did not have, and for which model
// the setup was clicked, so the note goes away with another model
int setupMaterialsNotFound = 0;
std::string setupClickedModel;


// Size factor of the main monitor
float getMonitorScale() {
  return ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());
}


// Size factor used for the panel and the other sizes on screen
float getUiScale() {
  return uiScale;
}


// Width of the control panel in window units
float getPanelWidth() {
  return PANEL_WIDTH * uiScale;
}


// Neutral dark gray colors in the style of desktop graphics tools
// Every panel color is set here so the look can be changed in one place.
static void applyPanelTheme() {
  ImGuiStyle& style = ImGui::GetStyle();
  ImVec4* colors = style.Colors;

  ImVec4 panel = ImVec4(0.196f, 0.196f, 0.196f, 1.0f);
  ImVec4 dark = ImVec4(0.125f, 0.125f, 0.125f, 1.0f);
  ImVec4 line = ImVec4(0.11f, 0.11f, 0.11f, 1.0f);
  ImVec4 accent = ImVec4(0.29f, 0.53f, 0.80f, 1.0f);
  ImVec4 accentBright = ImVec4(0.38f, 0.62f, 0.90f, 1.0f);

  colors[ImGuiCol_Text] = ImVec4(0.86f, 0.86f, 0.86f, 1.0f);
  colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.55f, 0.55f, 1.0f);
  colors[ImGuiCol_WindowBg] = panel;
  colors[ImGuiCol_PopupBg] = ImVec4(0.16f, 0.16f, 0.16f, 1.0f);
  colors[ImGuiCol_Border] = line;
  colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

  // Input fields are darker than the panel, like recessed boxes
  colors[ImGuiCol_FrameBg] = dark;
  colors[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.16f, 0.16f, 1.0f);
  colors[ImGuiCol_FrameBgActive] = ImVec4(0.19f, 0.19f, 0.19f, 1.0f);

  // Plain gray title bar instead of the bright blue one
  colors[ImGuiCol_TitleBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
  colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
  colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);

  // Section headers are slightly lighter bars
  colors[ImGuiCol_Header] = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
  colors[ImGuiCol_HeaderHovered] = ImVec4(0.30f, 0.30f, 0.30f, 1.0f);
  colors[ImGuiCol_HeaderActive] = ImVec4(0.33f, 0.33f, 0.33f, 1.0f);

  colors[ImGuiCol_Button] = ImVec4(0.27f, 0.27f, 0.27f, 1.0f);
  colors[ImGuiCol_ButtonHovered] = ImVec4(0.33f, 0.33f, 0.33f, 1.0f);
  colors[ImGuiCol_ButtonActive] = accent;

  // Slider handles are light gray, a bit lighter while dragged
  colors[ImGuiCol_SliderGrab] = ImVec4(0.50f, 0.50f, 0.50f, 1.0f);
  colors[ImGuiCol_SliderGrabActive] = ImVec4(0.60f, 0.60f, 0.60f, 1.0f);
  colors[ImGuiCol_CheckMark] = accentBright;
  colors[ImGuiCol_TextSelectedBg] = ImVec4(0.29f, 0.53f, 0.80f, 0.4f);

  colors[ImGuiCol_Separator] = line;
  colors[ImGuiCol_ScrollbarBg] = panel;
  colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.30f, 0.30f, 0.30f, 1.0f);
  colors[ImGuiCol_ResizeGrip] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

  // Square panel with small rounding on the controls
  style.WindowRounding = 0.0f;
  style.WindowBorderSize = 1.0f;
  style.FrameRounding = 3.0f;
  style.GrabRounding = 3.0f;

  // Grayed-out controls are drawn fainter than ImGui's default (0.6) so they stand out at a glance
  style.DisabledAlpha = 0.20f;
}


// Names in the debug view menu, in the order the shader checks them
// Kept in step by hand with the uDebugView checks in shaders/hybrid_main.glsl and the DEBUG_
// numbers in renderer.cpp (and the 8 below): a new view changes all three.
static const char* const DEBUG_VIEW_NAMES[] = {
  "Default", "Base color", "Emissive", "Metallic", "Roughness", "Normal", "Occlusion",
  "Shadow visibility", "Diffuse only", "Specular only", "Ambient only", "Reflections only",
  "Rim only",
};


// Whether a debug view gets exposure and the tone curve when it is picked
// Base color, emissive, metallic, roughness, normal, occlusion and shadow are shown as they are stored,
// while the diffuse, specular, ambient, reflection and rim terms are light that can go above 1.
static bool debugViewWantsToneMapping(int debugView) {
  return debugView == 0 || debugView >= 8;
}


// Width of the number box next to each slider, wide enough for -180.0
static float numberBoxWidth() {
  return ImGui::CalcTextSize("-180.0").x + ImGui::GetStyle().FramePadding.x * 2.0f;
}


// Small square button with a circular arrow drawn in it, returns true when clicked
// The default font has no arrow symbol, so the arrow is drawn with lines: three quarters of a
// circle and a small triangle at its end.
static bool resetArrowButton(const char* id, const char* tip) {
  const float PI = 3.14159265f;
  float size = ImGui::GetFrameHeight();
  bool clicked = ImGui::InvisibleButton(id, ImVec2(size, size));
  ImGui::SetItemTooltip("%s", tip);

  ImU32 color = ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);
  ImVec2 corner = ImGui::GetItemRectMin();
  ImVec2 center = ImVec2(corner.x + size * 0.5f, corner.y + size * 0.5f);
  float radius = size * 0.28f;
  float head = size * 0.14f;
  ImDrawList* draw = ImGui::GetWindowDrawList();

  // From the top, clockwise round to the left side
  draw->PathArcTo(center, radius, -0.5f * PI, PI, 16);
  draw->PathStroke(color, size * 0.08f);

  // Arrow head at the left end of the arc, pointing up
  ImVec2 end = ImVec2(center.x - radius, center.y);
  draw->AddTriangleFilled(ImVec2(end.x - head, end.y), ImVec2(end.x + head, end.y),
                          ImVec2(end.x, end.y - head * 1.3f), color);
  return clicked;
}


// Reset arrow after a control, shown only while the value differs from its default
// The first version returns true when the arrow was clicked. The others put the default back
// themselves, one for each kind of value the panel has.
static bool resetArrow(const char* label, bool changed) {
  if (!changed) {
    return false;
  }
  ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
  ImGui::PushID(label);
  bool clicked = resetArrowButton("##reset", "Back to the default");
  ImGui::PopID();
  return clicked;
}

// Whether two numbers differ by at least the given step
// The panel only shows a few digits, so a difference smaller than that counts as no change.
static bool differs(float a, float b, float tolerance) {
  return std::fabs(a - b) >= tolerance;
}

// Half of the last digit a number box shows, for a format like "%.2f" (0.005)
static float halfLastDigit(const char* format) {
  int digits = format[2] - '0';
  return 0.5f * std::pow(10.0f, (float)-digits);
}

// Number formats of the number boxes, also used to tell whether a value has changed
static const char* const ANGLE_FORMAT = "%.1f";
static const char* const VALUE_FORMAT = "%.2f";

// Whether a slider value differs from its default in the digits its number box shows
static bool sliderChanged(float value, float defaultValue, const char* format) {
  return differs(value, defaultValue, halfLastDigit(format));
}

static void resetArrow(const char* label, float* value, float defaultValue, const char* format) {
  if (resetArrow(label, sliderChanged(*value, defaultValue, format))) {
    *value = defaultValue;
  }
}

static void resetArrow(const char* label, int* value, int defaultValue) {
  if (resetArrow(label, *value != defaultValue)) {
    *value = defaultValue;
  }
}

static void resetArrow(const char* label, bool* value, bool defaultValue) {
  if (resetArrow(label, *value != defaultValue)) {
    *value = defaultValue;
  }
}

// Width of a control whose label is longer than most, such as one with the "(PBR)" mark
// The usual width leaves a fixed room for the label, which a long label and its reset arrow
// overflow. This leaves exactly the room the label and the arrow need.
static float widthForLongLabel(const char* label) {
  float gap = ImGui::GetStyle().ItemInnerSpacing.x;
  return ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(label).x - ImGui::GetFrameHeight() -
         gap * 2.0f;
}


// A color channel as the color box shows it, a whole number from 0 to 255
static int colorByte(float channel) {
  return (int)(channel * 255.0f + 0.5f);
}

// Colors count as changed only when the numbers in the color box differ
// A plain tolerance of half a step would not work here: the default green 0.3 is 76.5 on the
// 0 to 255 scale, exactly half a step from 77, which is what the box stores after an edit.
static bool colorChanged(glm::vec3 value, glm::vec3 defaultValue) {
  return colorByte(value.r) != colorByte(defaultValue.r) ||
         colorByte(value.g) != colorByte(defaultValue.g) ||
         colorByte(value.b) != colorByte(defaultValue.b);
}

static void resetArrow(const char* label, glm::vec3* value, glm::vec3 defaultValue) {
  if (resetArrow(label, colorChanged(*value, defaultValue))) {
    *value = defaultValue;
  }
}


// Color box that always shows red, green and blue from 0 to 255
// The right-click menu that switches to other number styles is turned off, so the reset arrow,
// which compares these 0 to 255 numbers, always matches what the box shows.
static void colorBox(const char* label, glm::vec3* value) {
  float width = widthForLongLabel(label);
  ImGui::SetNextItemWidth(width);
  ImGui::ColorEdit3(label, &value->x, ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_Uint8 |
                                      ImGuiColorEditFlags_NoOptions);

  // ImGui keeps the color square at full color in a grayed-out row, so here it is covered with
  // the panel color to fade it as much as the rest of the row. The stored color is not touched.
  // The square is the last part of the box, so its right edge is at the box width.
  if (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) {
    ImGuiStyle& style = ImGui::GetStyle();
    float size = ImGui::GetFrameHeight();
    ImVec2 boxStart = ImGui::GetItemRectMin();
    ImVec2 squareMin(boxStart.x + width - size, boxStart.y);
    ImVec2 squareMax(boxStart.x + width, boxStart.y + size);
    ImVec4 cover = style.Colors[ImGuiCol_WindowBg];
    // GetColorU32 would fade this cover too, so the color is converted directly
    cover.w = 1.0f - style.DisabledAlpha;
    ImU32 coverColor = ImGui::ColorConvertFloat4ToU32(cover);
    ImGui::GetWindowDrawList()->AddRectFilled(squareMin, squareMax, coverColor, style.FrameRounding);
  }
}


// Button of a preset row, put next to the button before it while it still fits in the panel
// When it does not fit, it starts a new line, so the rows wrap in a narrow or scaled panel.
// first is true for the first button of a row, which always starts on its own line.
// tip can be nullptr when the caller shows its own tooltip.
static bool wrappingButton(const char* label, const char* tip, bool first) {
  ImGuiStyle& style = ImGui::GetStyle();
  float width = ImGui::CalcTextSize(label).x + style.FramePadding.x * 2.0f;
  if (!first) {
    // The cursor is at the start of the next line here, so this is the right edge of the panel
    float panelRight = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    float lastRight = ImGui::GetItemRectMax().x;
    if (lastRight + style.ItemSpacing.x + width <= panelRight) {
      ImGui::SameLine();
    }
  }
  bool clicked = ImGui::Button(label);
  if (tip != nullptr) {
    ImGui::SetItemTooltip("%s", tip);
  }
  return clicked;
}


// Section header with a reset arrow at its right end, shown only while the section has changed
// Returns whether the section is open, and returns true in resetClicked when the arrow was clicked.
// The header and the arrow sit in two columns of a small table. ImGui only lets the mouse reach
// the part of an item inside its own column, so the header and the arrow never share a spot,
// and a click on the arrow can not fold the section.
static bool sectionHeader(const char* name, bool changed, bool* resetClicked) {
  *resetClicked = false;
  bool open = false;
  ImGui::PushID(name);
  ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));
  if (ImGui::BeginTable("##header", 2)) {
    float arrowColumn = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
    ImGui::TableSetupColumn("##name", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("##arrow", ImGuiTableColumnFlags_WidthFixed, arrowColumn);
    ImGui::TableNextColumn();
    // Every section starts closed; ImGui keeps each header's open state while the program runs
    open = ImGui::CollapsingHeader(name);
    ImGui::TableNextColumn();
    if (changed) {
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetStyle().ItemInnerSpacing.x);
      *resetClicked = resetArrowButton("##resetSection", "Reset this section");
    }
    ImGui::EndTable();
  }
  ImGui::PopStyleVar();
  ImGui::PopID();
  return open;
}


// Slider that was double-clicked and is waiting for the mouse button to be let go
// The slider keeps following the mouse while the button is down, so the reset happens on release.
static float* resetOnRelease = nullptr;


// A slider bar, a small number box, the label and a reset arrow on one row
// Both change the same value, so dragging updates the box and typing moves the bar.
// A typed value is kept inside the slider range, and a value that is not a real number is ignored.
// A double-click on the bar or a click on the arrow puts the default value back.
static void sliderWithBox(const char* label, float* value, float defaultValue, float min, float max,
                          const char* format, const char* tip = nullptr) {
  float gap = ImGui::GetStyle().ItemInnerSpacing.x;
  ImGui::PushID(label);

  // The bar has no number inside, the box shows it instead
  // Typing into the bar itself is turned off because the box is there for typing,
  // which also leaves the double-click free for the reset.
  ImGui::SetNextItemWidth(ImGui::CalcItemWidth() - numberBoxWidth() - gap);
  ImGui::SliderFloat("##bar", value, min, max, "", ImGuiSliderFlags_NoInput);
  if (tip != nullptr) {
    ImGui::SetItemTooltip("%s\nDouble-click resets, type in the box", tip);
  } else {
    ImGui::SetItemTooltip("Double-click resets, type in the box");
  }
  // Only when the double-click really grabbed this slider, see the end of buildUi
  if (ImGui::IsItemActive() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
    resetOnRelease = value;
  }
  if (ImGui::IsItemDeactivated() && resetOnRelease == value) {
    *value = defaultValue;
    resetOnRelease = nullptr;
  }

  ImGui::SameLine(0.0f, gap);
  ImGui::SetNextItemWidth(numberBoxWidth());
  float oldValue = *value;
  if (ImGui::InputFloat("##box", value, 0.0f, 0.0f, format)) {
    // Text such as nan or inf is not a number we can use, so keep the old value
    if (!std::isfinite(*value)) {
      *value = oldValue;
    }
    if (*value < min) {
      *value = min;
    }
    if (*value > max) {
      *value = max;
    }
  }

  ImGui::SameLine(0.0f, gap);
  ImGui::TextUnformatted(label);
  ImGui::PopID();
  resetArrow(label, value, defaultValue, format);
}


// Smallest gap between the two three-band edges, and the range both edges stay in
// With no gap the middle band would have no width at all.
const float EDGE_GAP = 0.05f;
const float EDGE_MIN = 0.05f;
const float EDGE_MAX = 0.95f;

// Keep the two three-band edges in order, at least EDGE_GAP apart
// The edge the user moved stays where it was put and pushes the other one along, so dragging
// the first edge up pushes the second one up, and moving the second edge below the first one
// (by dragging or by its reset arrow) pushes the first one down. firstMoved says which one moved.
static void keepEdgesApart(Settings& settings, bool firstMoved) {
  float& first = settings.threeBandFirstEdge;
  float& second = settings.threeBandSecondEdge;
  // Leave room for the other edge inside the range
  first = std::fmin(std::fmax(first, EDGE_MIN), EDGE_MAX - EDGE_GAP);
  second = std::fmin(std::fmax(second, EDGE_MIN + EDGE_GAP), EDGE_MAX);
  if (second - first < EDGE_GAP) {
    if (firstMoved) {
      second = first + EDGE_GAP;
    } else {
      first = second - EDGE_GAP;
    }
  }
}


// Whether anything in a section differs from its default, as the panel shows it
// These use the same tests as the reset arrows after each control.
static bool viewChanged(const Settings& s, const Settings& d) {
  return s.viewMode != d.viewMode || s.debugView != d.debugView || s.showGrid != d.showGrid ||
         s.showGround != d.showGround || s.showAxes != d.showAxes;
}

static bool modelChanged(const Settings& s, const Settings& d) {
  return s.modelChoice != d.modelChoice || s.sphereMaterialChoice != d.sphereMaterialChoice ||
         s.smoothCutoutEdges != d.smoothCutoutEdges;
}

// The camera angles and position have no number boxes, so any move of at least a hundredth counts
// The fly speed uses the same test as its slider.
static bool cameraChanged(const Camera& c) {
  Camera d;
  float step = 0.01f;
  return c.mode != d.mode || differs(c.yaw, d.yaw, step) || differs(c.pitch, d.pitch, step) ||
         differs(c.distance, d.distance, step) || differs(c.target.x, d.target.x, step) ||
         differs(c.target.y, d.target.y, step) || differs(c.target.z, d.target.z, step) ||
         sliderChanged(c.flySpeed, d.flySpeed, VALUE_FORMAT);
}

static bool lightChanged(const Settings& s, const Settings& d) {
  return sliderChanged(s.lightYaw, d.lightYaw, ANGLE_FORMAT) ||
         sliderChanged(s.lightPitch, d.lightPitch, ANGLE_FORMAT) ||
         sliderChanged(s.lightIntensity, d.lightIntensity, VALUE_FORMAT);
}

static bool shadowChanged(const Settings& s, const Settings& d) {
  return s.shadowsOn != d.shadowsOn ||
         sliderChanged(s.shadowSoftness, d.shadowSoftness, VALUE_FORMAT) ||
         sliderChanged(s.shadowBias, d.shadowBias, VALUE_FORMAT) ||
         s.shadowMapSizeChoice != d.shadowMapSizeChoice;
}

// The default of the debug view tick depends on the debug view, the same as when a view is
// picked
static bool toneMappingChanged(const Settings& s, const Settings& d) {
  return sliderChanged(s.exposure, d.exposure, VALUE_FORMAT) || s.toneCurve != d.toneCurve ||
         s.toonUsesToneMapping != d.toonUsesToneMapping ||
         s.debugViewToneMapping != debugViewWantsToneMapping(s.debugView);
}

static bool environmentChanged(const Settings& s, const Settings& d) {
  return s.environmentChoice != d.environmentChoice || s.backgroundChoice != d.backgroundChoice ||
         sliderChanged(s.environmentRotation, d.environmentRotation, ANGLE_FORMAT) ||
         sliderChanged(s.environmentIntensity, d.environmentIntensity, VALUE_FORMAT) ||
         s.environmentMethod != d.environmentMethod;
}

static bool materialChanged(const Settings& s, const Settings& d) {
  return colorChanged(s.baseColor, d.baseColor) ||
         sliderChanged(s.metallic, d.metallic, VALUE_FORMAT) ||
         sliderChanged(s.roughness, d.roughness, VALUE_FORMAT);
}

static bool nprChanged(const Settings& s, const Settings& d) {
  return s.rampChoice != d.rampChoice ||
         sliderChanged(s.twoBandEdge, d.twoBandEdge, VALUE_FORMAT) ||
         sliderChanged(s.twoBandDark, d.twoBandDark, VALUE_FORMAT) ||
         sliderChanged(s.twoBandLit, d.twoBandLit, VALUE_FORMAT) ||
         sliderChanged(s.threeBandFirstEdge, d.threeBandFirstEdge, VALUE_FORMAT) ||
         sliderChanged(s.threeBandSecondEdge, d.threeBandSecondEdge, VALUE_FORMAT) ||
         sliderChanged(s.threeBandDark, d.threeBandDark, VALUE_FORMAT) ||
         sliderChanged(s.threeBandMiddle, d.threeBandMiddle, VALUE_FORMAT) ||
         sliderChanged(s.threeBandLit, d.threeBandLit, VALUE_FORMAT) ||
         colorChanged(s.twoBandDarkColor, d.twoBandDarkColor) ||
         colorChanged(s.twoBandLitColor, d.twoBandLitColor) ||
         colorChanged(s.threeBandDarkColor, d.threeBandDarkColor) ||
         colorChanged(s.threeBandMiddleColor, d.threeBandMiddleColor) ||
         colorChanged(s.threeBandLitColor, d.threeBandLitColor) ||
         s.bandColorsOn != d.bandColorsOn || s.toonShadowOn != d.toonShadowOn ||
         sliderChanged(s.shadowThreshold, d.shadowThreshold, VALUE_FORMAT) ||
         s.highlightOn != d.highlightOn ||
         sliderChanged(s.highlightThreshold, d.highlightThreshold, VALUE_FORMAT) ||
         sliderChanged(s.highlightStrength, d.highlightStrength, VALUE_FORMAT) ||
         s.highlightFollowsRamp != d.highlightFollowsRamp ||
         s.toonAmbient != d.toonAmbient || colorChanged(s.ambientColor, d.ambientColor) ||
         s.ambientTakesBandColors != d.ambientTakesBandColors ||
         s.rimOn != d.rimOn || colorChanged(s.rimColor, d.rimColor) ||
         sliderChanged(s.rimWidth, d.rimWidth, VALUE_FORMAT) ||
         sliderChanged(s.rimStrength, d.rimStrength, VALUE_FORMAT) ||
         s.rimLitSideOnly != d.rimLitSideOnly || s.rimUsesNormalMaps != d.rimUsesNormalMaps ||
         s.toonReflections != d.toonReflections ||
         sliderChanged(s.reflectionShare, d.reflectionShare, VALUE_FORMAT) ||
         s.reflectionEdges != d.reflectionEdges ||
         s.outlineOn != d.outlineOn || colorChanged(s.outlineColor, d.outlineColor) ||
         sliderChanged(s.outlineWidth, d.outlineWidth, VALUE_FORMAT);
}

static bool blendChanged(const Settings& s, const Settings& d) {
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    if (sliderChanged(s.weights[i], d.weights[i], VALUE_FORMAT)) {
      return true;
    }
  }
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    if (s.naturalBlend[i] != d.naturalBlend[i] ||
        sliderChanged(s.naturalSoftness[i], d.naturalSoftness[i], VALUE_FORMAT)) {
      return true;
    }
  }
  return sliderChanged(s.toneMappingWeight, d.toneMappingWeight, VALUE_FORMAT) ||
         s.realisticNormalMaps != d.realisticNormalMaps || s.toonNormalMaps != d.toonNormalMaps ||
         sliderChanged(s.normalStrength, d.normalStrength, VALUE_FORMAT);
}


// Put one section back to its defaults
static void resetView(Settings& s, const Settings& d) {
  s.viewMode = d.viewMode;
  s.debugView = d.debugView;
  s.debugViewToneMapping = debugViewWantsToneMapping(d.debugView);
  s.showGrid = d.showGrid;
  s.showGround = d.showGround;
  s.showAxes = d.showAxes;
}

static void resetModel(Settings& s, const Settings& d) {
  s.modelChoice = d.modelChoice;
  s.sphereMaterialChoice = d.sphereMaterialChoice;
  s.smoothCutoutEdges = d.smoothCutoutEdges;
}

static void resetLight(Settings& s, const Settings& d) {
  s.lightYaw = d.lightYaw;
  s.lightPitch = d.lightPitch;
  s.lightIntensity = d.lightIntensity;
}

static void resetShadow(Settings& s, const Settings& d) {
  s.shadowsOn = d.shadowsOn;
  s.shadowSoftness = d.shadowSoftness;
  s.shadowBias = d.shadowBias;
  s.shadowMapSizeChoice = d.shadowMapSizeChoice;
}

static void resetToneMapping(Settings& s, const Settings& d) {
  s.exposure = d.exposure;
  s.toneCurve = d.toneCurve;
  s.toonUsesToneMapping = d.toonUsesToneMapping;
  s.debugViewToneMapping = debugViewWantsToneMapping(s.debugView);
}

static void resetEnvironment(Settings& s, const Settings& d) {
  s.environmentChoice = d.environmentChoice;
  s.backgroundChoice = d.backgroundChoice;
  s.environmentRotation = d.environmentRotation;
  s.environmentIntensity = d.environmentIntensity;
  s.environmentMethod = d.environmentMethod;
}

static void resetMaterial(Settings& s, const Settings& d) {
  s.baseColor = d.baseColor;
  s.metallic = d.metallic;
  s.roughness = d.roughness;
}

static void resetNpr(Settings& s, const Settings& d) {
  s.rampChoice = d.rampChoice;
  s.twoBandEdge = d.twoBandEdge;
  s.twoBandDark = d.twoBandDark;
  s.twoBandLit = d.twoBandLit;
  s.threeBandFirstEdge = d.threeBandFirstEdge;
  s.threeBandSecondEdge = d.threeBandSecondEdge;
  s.threeBandDark = d.threeBandDark;
  s.threeBandMiddle = d.threeBandMiddle;
  s.threeBandLit = d.threeBandLit;
  s.twoBandDarkColor = d.twoBandDarkColor;
  s.twoBandLitColor = d.twoBandLitColor;
  s.threeBandDarkColor = d.threeBandDarkColor;
  s.threeBandMiddleColor = d.threeBandMiddleColor;
  s.threeBandLitColor = d.threeBandLitColor;
  s.bandColorsOn = d.bandColorsOn;
  s.toonShadowOn = d.toonShadowOn;
  s.shadowThreshold = d.shadowThreshold;
  s.highlightOn = d.highlightOn;
  s.highlightThreshold = d.highlightThreshold;
  s.highlightStrength = d.highlightStrength;
  s.highlightFollowsRamp = d.highlightFollowsRamp;
  s.toonAmbient = d.toonAmbient;
  s.ambientColor = d.ambientColor;
  s.ambientTakesBandColors = d.ambientTakesBandColors;
  s.rimOn = d.rimOn;
  s.rimColor = d.rimColor;
  s.rimWidth = d.rimWidth;
  s.rimStrength = d.rimStrength;
  s.rimLitSideOnly = d.rimLitSideOnly;
  s.rimUsesNormalMaps = d.rimUsesNormalMaps;
  s.toonReflections = d.toonReflections;
  s.reflectionShare = d.reflectionShare;
  s.reflectionEdges = d.reflectionEdges;
  s.outlineOn = d.outlineOn;
  s.outlineColor = d.outlineColor;
  s.outlineWidth = d.outlineWidth;
}

static void resetBlend(Settings& s, const Settings& d) {
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    s.weights[i] = d.weights[i];
    s.naturalBlend[i] = d.naturalBlend[i];
    s.naturalSoftness[i] = d.naturalSoftness[i];
  }
  s.toneMappingWeight = d.toneMappingWeight;
  s.realisticNormalMaps = d.realisticNormalMaps;
  s.toonNormalMaps = d.toonNormalMaps;
  s.normalStrength = d.normalStrength;
}


// Set up Dear ImGui for this window
void setupUi(GLFWwindow* window, float monitorScale) {
  uiScale = monitorScale;

  ImGui::CreateContext();
  ImGui::StyleColorsDark();
  applyPanelTheme();

  // Make the text and the sliders a bit larger than the default
  // and scale everything for high resolution screens.
  ImGuiStyle& style = ImGui::GetStyle();
  style.ScaleAllSizes(UI_SIZE * uiScale);
  style.FontScaleMain = UI_SIZE;
  style.FontScaleDpi = uiScale;

  glVersionText = (const char*)glGetString(GL_VERSION);

  // The second argument lets ImGui install its own mouse and keyboard callbacks
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 410 core");

  // The panel font: ImGui's own font, which ImGui would otherwise add by itself on the first frame,
  // and the first system font with Chinese and Japanese letters merged into it. Merging fills in
  // only the letters ImGui's font does not have, so the Latin text looks the same as before.
  // ImGui draws each letter the first time it is shown, so only the letters in use cost anything.
  ImGuiIO& io = ImGui::GetIO();
  io.Fonts->AddFontDefault();
  for (const char* path : CJK_FONT_FILES) {
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
      continue;
    }
    ImFontConfig config;
    config.MergeMode = true;
    // Font 0 of a .ttc collection file, the regular style
    config.FontNo = 0;
    if (io.Fonts->AddFontFromFileTTF(path, 0.0f, &config) != nullptr) {
      panelHasCjkFont = true;
      std::printf("Panel font for Chinese and Japanese names: %s\n", path);
      break;
    }
  }
  if (!panelHasCjkFont) {
    std::printf("No font with Chinese or Japanese letters found, such names show as ?\n");
  }
}


// Read the saved presets at start; a message under the buttons says when lines were skipped
void loadSavedPresetList(const std::string& path) {
  savedPresetsPath = path;
  savedPresets = loadSavedPresets(path, savedPresetsMessage);
}


// Read the ready-made and the saved setups at start; a note says when lines were skipped
void loadSetupLists(const std::string& readyMadePath, const std::string& savedPath) {
  std::string readyMadeMessage;
  std::string savedMessage;
  bool readyMadeTooLarge = false;
  readyMadeSetups = loadSetups(readyMadePath, readyMadeMessage, readyMadeTooLarge);
  savedSetupsPath = savedPath;
  savedSetups = loadSetups(savedPath, savedMessage, savedSetupsTooLarge);
  if (savedSetupsTooLarge) {
    savedMessage += "\nSave setup and Delete are off, so the rest of the file is not lost";
  }
  setupsFileNote = readyMadeMessage;
  if (!readyMadeMessage.empty() && !savedMessage.empty()) {
    setupsFileNote += "\n";
  }
  setupsFileNote += savedMessage;
}


// Save the NPR shading and blend settings under the name in the given name box
// A preset with the same name is replaced, so saving under the same name again updates it.
// With a material, its seven blend sliders are saved in place of the model-wide ones.
static void saveCurrentPreset(const Settings& settings, char* nameBox, const MaterialBlend* material) {
  // The name without the spaces around it
  std::string name = nameBox;
  name.erase(0, name.find_first_not_of(' '));
  name.erase(name.find_last_not_of(' ') + 1);
  if (!validPresetName(name)) {
    savedPresetsMessage = "Type a name of 1 to " + std::to_string(SAVED_PRESET_NAME_MAX) +
                          " bytes (fewer letters in scripts like Chinese), without ##";
    return;
  }
  // The new list is written first and only kept when the file was written,
  // so the buttons always match the file
  SavedPreset newPreset = makeSavedPreset(name, settings);
  if (material != nullptr) {
    for (int w = 0; w < WEIGHT_COUNT; w++) {
      newPreset.values.weights[w] = material->weights[w];
    }
  }
  std::vector<SavedPreset> newList = savedPresets;
  bool replaced = false;
  for (SavedPreset& preset : newList) {
    if (preset.name == name) {
      preset = newPreset;
      replaced = true;
    }
  }
  if (!replaced) {
    newList.push_back(newPreset);
  }
  if (!writeSavedPresets(savedPresetsPath, newList)) {
    savedPresetsMessage = "Could not write " + savedPresetsPath;
    return;
  }
  savedPresets = newList;
  savedPresetsMessage = "";
  // Empty the name box, so the next name is typed fresh instead of added to this one
  nameBox[0] = '\0';
}


// A collapsible part inside a section, such as Presets or Materials in the Blend section
// It starts closed (or open with startOpen) and keeps its open state while the program runs.
// Its heading is a box across the panel like the section headers, but a little darker and about
// as low as a line of text, so the two kinds of heading are easy to tell apart. This function
// does not indent the contents, so the sliders of a top-level part keep the full panel width;
// where a part sits inside another one, or should look nested, the caller indents it with
// ImGui::Indent. The label may end in "###id" to keep the same ID (and open state) when the
// shown text changes.
static bool subPart(const char* label, bool startOpen = false) {
  ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_NoTreePushOnOpen;
  if (startOpen) {
    flags |= ImGuiTreeNodeFlags_DefaultOpen;
  }
  ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.22f, 0.22f, 0.22f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.26f, 0.26f, 0.26f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.29f, 0.29f, 0.29f, 1.0f));
  ImVec2 padding = ImGui::GetStyle().FramePadding;
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(padding.x, padding.y * 0.5f));
  bool open = ImGui::TreeNodeEx(label, flags);
  ImGui::PopStyleVar();
  ImGui::PopStyleColor(3);
  return open;
}


// Whether the Natural blend ticks are shown in the Blend section
// Only the panel uses it: it starts hidden, is not saved, and the ticks keep working while hidden.
static bool naturalTicksShown = false;

// Tooltip of each blend row's Natural blend tick, in the order of the blend sliders
static const char* const NATURAL_TICK_TIPS[WEIGHT_COUNT] = {
  "Natural blend for Shadow: the toon shadow's edge goes from soft to sharp\n"
  "as the slider moves toward NPR (PBR and NPR are still mixed).\n"
  "Greyed out while shadows are off",
  "Natural blend for Diffuse: the band edges go from soft to sharp\n"
  "as the slider moves toward NPR (PBR and NPR are still mixed)",
  "Natural blend for Specular: the highlight's edge goes from soft to sharp\n"
  "as the slider moves toward NPR (PBR and NPR are still mixed).\n"
  "Changes nothing while Highlight on is unticked under NPR shading > Highlight",
  "Natural blend for Ambient: the edges of From sky, banded and of the band color tint\n"
  "go from soft to sharp as the slider moves toward NPR (PBR and NPR are still mixed).\n"
  "Flat and From sky have no edges, so it changes nothing with them\n"
  "unless Ambient takes band colors is ticked",
  "Natural blend for Reflections: a metal's realistic reflection turns into the toon one\n"
  "(blur, steps and color move together), as far as Reflection share sets;\n"
  "the rest stays the ordinary mix of the two.\n"
  "Needs the Prefiltered method in Environment and Look not Off\n"
  "under NPR shading > Reflections",
  "Natural blend for Rim: the rim's edge goes from soft to sharp and its reach grows\n"
  "as the slider moves toward NPR.\n"
  "Greyed out until Rim on is ticked in NPR shading",
  "Natural blend for Outline: the line keeps its full width and fades in\n"
  "as the slider moves toward NPR, instead of getting thinner.\n"
  "It has no Softness, the fade is its softening.\n"
  "Greyed out until Outline on is ticked in NPR shading",
};

// Text size of the Softness rows under the blend rows, as a share of the panel's text size
const float SOFTNESS_TEXT_SIZE = 0.8f;

// One blend slider row of the Blend section, for the term with number i
// While the Natural blend ticks are shown, the term's tick sits before the bar, in the room the
// caller left for it (tickRoom), and a ticked term shows its own Softness slider under the row.
// The Softness row has smaller text and a thinner bar, so it reads as part of the row above, and
// a small gap follows it. Its bar and number box start where the blend row's do.
static void blendRow(const char* label, int i, Settings& settings, const Settings& defaults,
                     const char* tip, float tickRoom) {
  ImGui::PushID(label);
  if (naturalTicksShown) {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() - tickRoom);
    ImGui::Checkbox("##natural", &settings.naturalBlend[i]);
    ImGui::SetItemTooltip("%s", NATURAL_TICK_TIPS[i]);
    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
  }
  sliderWithBox(label, &settings.weights[i], defaults.weights[i], 0.0f, 1.0f, VALUE_FORMAT, tip);
  if (naturalTicksShown && settings.naturalBlend[i]) {
    float boxWidth = numberBoxWidth();
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * SOFTNESS_TEXT_SIZE);
    ImVec2 padding = ImGui::GetStyle().FramePadding;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(padding.x, padding.y * 0.5f));
    // The smaller text makes the number box narrower, so the bar gets that room back
    ImGui::PushItemWidth(ImGui::CalcItemWidth() - boxWidth + numberBoxWidth());
    // The outline has no toon edges to soften (it fades instead), so its Softness is greyed out
    ImGui::BeginDisabled(i == WEIGHT_OUTLINE);
    sliderWithBox("Softness", &settings.naturalSoftness[i], defaults.naturalSoftness[i], 0.0f, 0.5f,
                  VALUE_FORMAT,
                  "Extra softness of this term's toon edges at weight 0 with Natural blend.\n"
                  "It shrinks to none as the slider reaches NPR.\n"
                  "0 keeps the usual edge width, 0.5 hides most bands until about 0.75");
    ImGui::EndDisabled();
    ImGui::PopItemWidth();
    ImGui::PopStyleVar();
    ImGui::PopFont();
    ImGui::Spacing();
  }
  ImGui::PopID();
}


// The saved presets: one button each, a Delete item on right-click, and a name box with a Save
// current button
// With material set to nullptr this is the model-wide list: a button sets the NPR shading, the
// seven blend sliders and the Tone mapping slider, and Save current saves the current settings.
// With a material it is the same list for that material: a button sets only the material's first
// six blend sliders (and ticks Own blend; like the mixes it leaves Outline as it is), and Save
// current saves the material's seven sliders with the
// current model-wide NPR shading and Tone mapping, so the file stays the same kind of file.
static void savedPresetsPart(Settings& settings, MaterialBlend* material) {
  ImGui::PushID(material == nullptr ? "Model presets" : "Material presets");
  char* nameBox = (material == nullptr) ? newPresetName : newMaterialPresetName;
  const char* buttonTip = (material == nullptr)
      ? "Sets the NPR shading and the blend sliders\n"
        "(with Toon normal maps and NPR uses tone mapping)\nRight-click to delete"
      : "Sets this material's blend sliders only (not Outline)\nRight-click to delete";

  // The caption only shows once there is something under it
  if (!savedPresets.empty()) {
    ImGui::TextDisabled("Saved");
  }
  int deleteIndex = -1;
  for (int i = 0; i < (int)savedPresets.size(); i++) {
    ImGui::PushID("Saved");
    ImGui::PushID(i);
    if (wrappingButton(savedPresets[i].name.c_str(), buttonTip, i == 0)) {
      if (material == nullptr) {
        applySavedPreset(settings, savedPresets[i]);
        // A hand-edited file may have the three-band edges too close together
        keepEdgesApart(settings, false);
      } else {
        material->own = true;
        material->kept = true;
        for (int w = 0; w < WEIGHT_OUTLINE; w++) {
          material->weights[w] = savedPresets[i].values.weights[w];
        }
      }
    }
    if (ImGui::BeginPopupContextItem("##savedMenu")) {
      if (ImGui::MenuItem("Delete")) {
        deleteIndex = i;
      }
      ImGui::EndPopup();
    }
    ImGui::PopID();
    ImGui::PopID();
  }
  if (deleteIndex != -1) {
    // As with saving, the list only changes when the file was written
    std::vector<SavedPreset> newList = savedPresets;
    newList.erase(newList.begin() + deleteIndex);
    if (writeSavedPresets(savedPresetsPath, newList)) {
      savedPresets = newList;
      savedPresetsMessage = "";
    } else {
      savedPresetsMessage = "Could not write " + savedPresetsPath;
    }
  }

  // Name box and the button that saves under that name; Enter in the box saves too
  const char* saveText = "Save current";
  float buttonWidth = ImGui::CalcTextSize(saveText).x + ImGui::GetStyle().FramePadding.x * 2.0f;
  ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - buttonWidth -
                          ImGui::GetStyle().ItemSpacing.x);
  bool enterPressed = ImGui::InputTextWithHint("##presetName", "Preset name", nameBox,
                                               SAVED_PRESET_NAME_MAX + 1,
                                               ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SetItemTooltip("Name of the preset to save, the same name replaces it");
  ImGui::SameLine();
  if (ImGui::Button(saveText) || enterPressed) {
    saveCurrentPreset(settings, nameBox, material);
  }
  ImGui::SetItemTooltip(material == nullptr
      ? "Save the NPR shading and the blend sliders under this name\n"
        "(with Toon normal maps and NPR uses tone mapping)"
      : "Save this material's blend sliders under this name\n"
        "(with the model-wide NPR shading and Tone mapping, so it works above too)");
  if (!savedPresetsMessage.empty()) {
    ImGui::TextWrapped("%s", savedPresetsMessage.c_str());
  }
  ImGui::PopID();
}


// Save the current settings, camera and material values as a setup for the shown model, under
// the name in the name box
// A setup of this model with the same name is replaced; the setups of other models stay as they are.
static void saveSetup(const Settings& settings, const Camera& camera, const std::string& modelName,
                      const std::vector<std::string>& materialNames) {
  // The name without the spaces around it
  std::string name = newSetupName;
  name.erase(0, name.find_first_not_of(' '));
  name.erase(name.find_last_not_of(' ') + 1);
  if (!validSetupName(name)) {
    setupsMessage = "Type a name of 1 to " + std::to_string(SAVED_PRESET_NAME_MAX) +
                    " bytes (fewer letters in scripts like Chinese), without ##";
    return;
  }
  // As with the saved presets, the new list is only kept when the file was written
  int leftOut = 0;
  ModelSetup newSetup = makeSetup(name, modelName, settings, camera, materialNames, leftOut);
  std::vector<ModelSetup> newList = savedSetups;
  bool replaced = false;
  for (ModelSetup& setup : newList) {
    if (setup.name == name && setup.model == modelName) {
      setup = newSetup;
      replaced = true;
    }
  }
  if (!replaced) {
    // A file with more setups would be cut off at the next start, so a new name is refused
    if ((int)newList.size() >= SETUPS_MAX) {
      setupsMessage = "The file already holds " + std::to_string(SETUPS_MAX) +
                      " setups; delete one or reuse a name";
      return;
    }
    newList.push_back(newSetup);
  }
  if (!writeSetups(savedSetupsPath, newList)) {
    setupsMessage = "Could not write " + savedSetupsPath;
    return;
  }
  savedSetups = newList;
  setupsMessage = "";
  if (leftOut > 0) {
    setupsMessage = "Saved without " + std::to_string(leftOut) +
                    " material(s) whose name has a tab, a line break or over 255 bytes";
  }
  newSetupName[0] = '\0';
}


// One button for each setup of the shown model in a list; returns the clicked one or nullptr
// With canDelete, right-clicking a button offers Delete, and deleteIndex gets its place in the list.
static const ModelSetup* setupButtons(const std::vector<ModelSetup>& setups, const char* caption,
                                      const std::string& modelName, bool canDelete, int* deleteIndex) {
  const ModelSetup* clicked = nullptr;
  bool first = true;
  ImGui::PushID(caption);
  for (int i = 0; i < (int)setups.size(); i++) {
    if (setups[i].model != modelName) {
      continue;
    }
    // The caption only shows once there is something under it
    if (first) {
      ImGui::TextDisabled("%s", caption);
    }
    ImGui::PushID(i);
    if (wrappingButton(setups[i].name.c_str(), nullptr, first)) {
      clicked = &setups[i];
    }
    ImGui::SetItemTooltip("%s setup for %s\nSets the look, light, sky, camera and material values%s",
                          caption, modelName.c_str(), canDelete ? "\nRight-click to delete" : "");
    if (canDelete && ImGui::BeginPopupContextItem("##setupMenu")) {
      if (ImGui::MenuItem("Delete")) {
        *deleteIndex = i;
      }
      ImGui::EndPopup();
    }
    ImGui::PopID();
    first = false;
  }
  ImGui::PopID();
  return clicked;
}


// The Setups part of the Model section: the ready-made and the saved setups of the shown model,
// a Delete item on right-click of a saved one, and a name box with a Save setup button
// modelName is the shown model's name in the model menu and materialNames its materials (none
// for the sphere and the sphere grid).
static void setupsPart(Settings& settings, Camera& camera, const std::string& modelName,
                       const std::vector<std::string>& materialNames) {
  ImGui::PushID("Setups");
  int deleteIndex = -1;
  const ModelSetup* clicked = setupButtons(readyMadeSetups, "Ready-made", modelName, false, nullptr);
  const ModelSetup* savedClicked = setupButtons(savedSetups, "Saved", modelName,
                                                !savedSetupsTooLarge, &deleteIndex);
  if (savedClicked != nullptr) {
    clicked = savedClicked;
  }
  if (clicked != nullptr) {
    setupMaterialsNotFound = applySetup(*clicked, settings, camera, materialNames);
    setupClickedModel = modelName;
    // A hand-edited file may have the three-band edges too close together
    keepEdgesApart(settings, false);
  }
  if (setupMaterialsNotFound > 0) {
    ImGui::TextWrapped("%d material(s) of this setup were not found", setupMaterialsNotFound);
  }
  if (deleteIndex != -1) {
    // As with saving, the list only changes when the file was written
    std::vector<ModelSetup> newList = savedSetups;
    newList.erase(newList.begin() + deleteIndex);
    if (writeSetups(savedSetupsPath, newList)) {
      savedSetups = newList;
      setupsMessage = "";
    } else {
      setupsMessage = "Could not write " + savedSetupsPath;
    }
  }

  // Name box and the button that saves under that name; Enter in the box saves too
  const char* saveText = "Save setup";
  float buttonWidth = ImGui::CalcTextSize(saveText).x + ImGui::GetStyle().FramePadding.x * 2.0f;
  ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - buttonWidth -
                          ImGui::GetStyle().ItemSpacing.x);
  bool enterPressed = ImGui::InputTextWithHint("##setupName", "Setup name", newSetupName,
                                               SAVED_PRESET_NAME_MAX + 1,
                                               ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SetItemTooltip("Name of the setup to save, the same name replaces it");
  ImGui::SameLine();
  ImGui::BeginDisabled(savedSetupsTooLarge);
  bool saveClicked = ImGui::Button(saveText);
  ImGui::EndDisabled();
  if ((saveClicked || enterPressed) && !savedSetupsTooLarge) {
    saveSetup(settings, camera, modelName, materialNames);
  }
  ImGui::SetItemTooltip("Save the look, light, sky, camera and material values\n"
                        "as a setup for this model under this name");
  if (!setupsFileNote.empty()) {
    ImGui::TextWrapped("%s", setupsFileNote.c_str());
  }
  if (!setupsMessage.empty()) {
    ImGui::TextWrapped("%s", setupsMessage.c_str());
  }
  ImGui::PopID();
}


// The Toon style row at the top of the NPR shading section, right above the settings it sets
// A toon style sets the whole NPR shading section and nothing else, so it goes with any mix of
// the Blend section. See presets.cpp for their values.
static void toonStyleRow(Settings& settings) {
  ImGui::TextDisabled("Toon style");
  for (int i = 0; i < TOON_STYLE_PRESET_COUNT; i++) {
    // The ID keeps these apart from the mix buttons even if a style and a mix share a name
    ImGui::PushID("Toon style");
    if (wrappingButton(TOON_STYLE_PRESETS[i].name, TOON_STYLE_PRESETS[i].tip, i == 0)) {
      applyToonStyle(settings, TOON_STYLE_PRESETS[i]);
    }
    ImGui::PopID();
  }
}


// Tooltip of a Style button, shown while the mouse rests on the button drawn last
// The text is long, so it is wrapped and placed here. Where it does not fit next to the mouse
// (in a small window), ImGui would cut it at the window edge rather than cover the mouse. Here
// it goes below the mouse, else above it, else as low as it fits, and moves left until it fits.
static void styleTooltip(const StylePreset& style) {
  if (!ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
    return;
  }
  char text[512];
  std::snprintf(text, sizeof(text),
                "%s\n%s\nAlso sets the tone curve and the sky.\nMaterials with Own blend keep theirs.",
                style.tip, style.inspiration);

  // About 45 letters a line, narrower when the window is smaller than that
  ImGuiStyle& look = ImGui::GetStyle();
  ImVec2 display = ImGui::GetIO().DisplaySize;
  float wrapWidth = std::fmin(ImGui::GetFontSize() * 22.0f,
                              display.x - look.WindowPadding.x * 2.0f);
  ImVec2 size = ImGui::CalcTextSize(text, nullptr, false, wrapWidth);
  size.x += look.WindowPadding.x * 2.0f;
  size.y += look.WindowPadding.y * 2.0f;

  // Room for the mouse pointer between the pointer and the tooltip
  float gap = ImGui::GetFontSize() * 1.5f;
  ImVec2 mouse = ImGui::GetMousePos();
  ImVec2 pos = ImVec2(mouse.x + gap * 0.5f, mouse.y + gap);
  if (pos.y + size.y > display.y) {
    pos.y = mouse.y - gap * 0.5f - size.y;
  }
  if (pos.y < 0.0f) {
    pos.y = display.y - size.y;
  }
  pos.x = std::fmax(std::fmin(pos.x, display.x - size.x), 0.0f);
  pos.y = std::fmax(pos.y, 0.0f);

  ImGui::SetNextWindowPos(pos);
  ImGui::BeginTooltip();
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + wrapWidth);
  ImGui::TextUnformatted(text);
  ImGui::PopTextWrapPos();
  ImGui::EndTooltip();
}


// The Style button clicked in the frame before, or -1
// ImGui only reports a click while drawing that button, after the buttons before it are already
// drawn. So the click is applied at the start of the next frame, and the picture and the lit
// button change in the same frame.
static int clickedStyle = -1;


// Apply the Style button clicked in the frame before, if any
static void applyClickedStyle(Settings& settings) {
  if (clickedStyle >= 0) {
    applyStyle(settings, STYLE_PRESETS[clickedStyle]);
    clickedStyle = -1;
  }
}


// The Style part of the Blend section, above the Presets part: one button per whole look
// The button of the style whose values all still match is lit in blue, so the panel
// shows which look is on until a setting is changed. See presets.cpp for the values.
static void stylePart(Settings& settings) {
  if (!subPart("Style###blendStyle", true)) {
    return;
  }
  int lit = matchingStyle(settings);
  for (int i = 0; i < STYLE_PRESET_COUNT; i++) {
    const StylePreset& style = STYLE_PRESETS[i];
    if (i == lit) {
      // Blue (37, 125, 224), a little lighter under the mouse
      ImVec4 blue = ImVec4(37.0f / 255.0f, 125.0f / 255.0f, 224.0f / 255.0f, 1.0f);
      ImVec4 lighter = ImVec4(64.0f / 255.0f, 145.0f / 255.0f, 235.0f / 255.0f, 1.0f);
      ImGui::PushStyleColor(ImGuiCol_Button, blue);
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered, lighter);
      ImGui::PushStyleColor(ImGuiCol_ButtonActive, blue);
    }
    ImGui::PushID("Style");
    if (wrappingButton(style.name, nullptr, i == 0)) {
      clickedStyle = i;
    }
    styleTooltip(style);
    ImGui::PopID();
    if (i == lit) {
      ImGui::PopStyleColor(3);
    }
  }
}


// The Presets part of the Blend section: the mixes and the saved presets
// A mix sets the blend sliders and goes with any toon style (at the top of the NPR shading
// section). A saved preset holds the blend sliders, the NPR shading and Tone mapping together.
// See presets.cpp for the mix values.
static void presetsPart(Settings& settings) {
  if (!subPart("Presets###blendPresets")) {
    return;
  }
  ImGui::TextDisabled("Mix");
  for (int i = 0; i < MIX_PRESET_COUNT; i++) {
    ImGui::PushID("Mix");
    if (wrappingButton(MIX_PRESETS[i].name, MIX_PRESETS[i].tip, i == 0)) {
      applyMix(settings, MIX_PRESETS[i]);
    }
    ImGui::PopID();
  }
  savedPresetsPart(settings, nullptr);
}


// Materials list of the Blend section: the filter text, and the flash of the picked material
// The flash belongs to one material of one model file, and stops when either changes.
static char materialFilter[64] = "";
static double flashStartTime = -100.0;
static std::string flashModelFile;
static int flashMaterial = -1;

// How long the Flash selected tint lasts in seconds, and how many times it pulses in that time
const double FLASH_SECONDS = 1.5;
const int FLASH_PULSES = 3;

// Start the flash of one material of one model file
static void startFlash(const std::string& modelFile, int material) {
  flashStartTime = ImGui::GetTime();
  flashModelFile = modelFile;
  flashMaterial = material;
}

// When another model is shown, the filter text and the flash of the old model are cleared,
// so the new model always shows its whole list and never flashes by itself
static std::string lastShownModelFile;

static void clearMaterialsOnModelSwitch(const Settings& settings) {
  if (settings.shownModelFile != lastShownModelFile) {
    lastShownModelFile = settings.shownModelFile;
    materialFilter[0] = '\0';
    flashStartTime = -100.0;
    flashMaterial = -1;
  }
}

// Whether any material in this list uses its own blend values or its own outline, or keeps
// such values from before for its next tick
static bool anyOwnValues(const std::vector<MaterialBlend>& blends) {
  for (const MaterialBlend& blend : blends) {
    if (blend.own || blend.ownOutline || blend.kept || blend.outlineKept) {
      return true;
    }
  }
  return false;
}

// Whether any material of any model file uses or keeps its own blend values or its own outline
static bool anyOwnValues(const Settings& settings) {
  for (const auto& entry : settings.materialBlends) {
    if (anyOwnValues(entry.second)) {
      return true;
    }
  }
  return false;
}

// Per-material blend values of the shown model file, or nullptr for the sphere and sphere grid
static std::vector<MaterialBlend>* shownMaterialBlends(Settings& settings) {
  if (settings.shownModelFile.empty()) {
    return nullptr;
  }
  auto found = settings.materialBlends.find(settings.shownModelFile);
  if (found == settings.materialBlends.end()) {
    return nullptr;
  }
  return &found->second;
}

// Put every material of the shown model back on the model-wide sliders and the common outline
// Their kept values are forgotten too, so the next tick starts from the model-wide values again.
static void resetShownMaterials(Settings& settings) {
  std::vector<MaterialBlend>* blends = shownMaterialBlends(settings);
  if (blends != nullptr) {
    for (MaterialBlend& blend : *blends) {
      blend.own = false;
      blend.kept = false;
      blend.ownOutline = false;
      blend.outlineKept = false;
    }
  }
}

// Called when a material's Own blend tick has just been clicked
// The first tick copies the model-wide sliders, so nothing jumps; a later tick finds the values
// kept from before and leaves them as they are.
static void ownBlendClicked(MaterialBlend& blend, const Settings& settings) {
  if (blend.own && !blend.kept) {
    for (int i = 0; i < WEIGHT_COUNT; i++) {
      blend.weights[i] = settings.weights[i];
    }
    blend.kept = true;
  }
}

// Called when a material's Own outline tick has just been clicked
// Like Own blend: the first tick copies the common outline color and starts at the common width
// (factor 1), so nothing jumps; a later tick finds the values kept from before.
static void ownOutlineClicked(MaterialBlend& blend, const Settings& settings) {
  if (blend.ownOutline && !blend.outlineKept) {
    blend.outlineColor = settings.outlineColor;
    blend.outlineWidthFactor = 1.0f;
    blend.outlineKept = true;
  }
}

// The flash pulses a few times and then stops; it also stops when another material is picked
static void updateFlash(Settings& settings, int picked) {
  double elapsed = ImGui::GetTime() - flashStartTime;
  bool flashing = elapsed < FLASH_SECONDS && flashModelFile == settings.shownModelFile &&
                  flashMaterial == picked;
  if (flashing) {
    // Starts at full strength and goes down and up FLASH_PULSES times
    double pulse = elapsed / FLASH_SECONDS * FLASH_PULSES * 2.0 * 3.14159265;
    settings.flashStrength = (float)(0.5 + 0.5 * std::cos(pulse));
  } else {
    settings.flashStrength = 0.0f;
  }
}

// The text of one row of the Materials list: its number as imported and its name
// Names are kept as they are (UTF-8), so Chinese and Japanese names show in the system font
// found at start. Without such a font, every non-Latin character shows as a "?"; the number then
// keeps such rows apart, and the flash shows which part a row is. Line breaks and other control
// characters always become a "?", so every row stays one line high.
static std::string materialLabel(int index, const std::string& name) {
  std::string label = std::to_string(index) + "  ";
  if (name.empty()) {
    return label + "(no name)";
  }
  for (size_t i = 0; i < name.size(); i++) {
    unsigned char c = (unsigned char)name[i];
    if (c < 0x20 || c == 0x7F) {
      label += '?';
    } else if (c < 0x80 || panelHasCjkFont) {
      label += (char)c;
    } else if ((c & 0xC0) != 0x80) {
      // First byte of a longer UTF-8 character; the bytes after it (10xxxxxx) are skipped
      label += '?';
    }
  }
  return label;
}

// Whether a row matches the filter text, ignoring upper and lower case
// Only the Latin letters have a case; other letters (and the bytes of UTF-8 characters) are
// compared as they are.
static bool matchesFilter(const std::string& label, const char* filter) {
  std::string a = label;
  std::string b = filter;
  for (char& c : a) {
    c = (char)std::tolower((unsigned char)c);
  }
  for (char& c : b) {
    c = (char)std::tolower((unsigned char)c);
  }
  return a.find(b) != std::string::npos;
}

// The Materials part of the Blend section, for a model file with materials
// A list with a tick for each material that has its own blend values, a filter box and a Reset all
// button, then the sliders of the material picked in the list.
// Materials no part uses are left out of the list. Returns false while the part is closed.
static bool materialsPart(Settings& settings, const Model& model) {
  // One ID for every model, so the part stays open or closed when the model changes
  if (!subPart("Materials###materials")) {
    return false;
  }
  const std::vector<std::string>& materialNames = model.materialNames;
  // The list is made the first time a model file is shown, one entry per material
  std::vector<MaterialBlend>& blends = settings.materialBlends[settings.shownModelFile];
  blends.resize(materialNames.size());
  int count = (int)blends.size();
  if (settings.selectedMaterial < 0 || settings.selectedMaterial >= count ||
      !model.materialUsed[settings.selectedMaterial]) {
    // The first material a part uses
    settings.selectedMaterial = 0;
    while (settings.selectedMaterial < count - 1 && !model.materialUsed[settings.selectedMaterial]) {
      settings.selectedMaterial++;
    }
  }

  // Filter box and the Reset all button of the list on one row
  ImGuiStyle& style = ImGui::GetStyle();
  float resetWidth = ImGui::CalcTextSize("Reset all").x + style.FramePadding.x * 2.0f;
  ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - resetWidth - style.ItemSpacing.x);
  ImGui::InputTextWithHint("##materialFilter", "Filter by name or number", materialFilter,
                           sizeof(materialFilter));
  ImGui::SetItemTooltip("Shows only the materials whose number or name has this text");
  ImGui::SameLine();
  ImGui::BeginDisabled(!anyOwnValues(blends));
  if (ImGui::Button("Reset all##materials")) {
    resetShownMaterials(settings);
  }
  ImGui::EndDisabled();
  ImGui::SetItemTooltip("Put every material of this model back on the sliders above\n"
                        "and on the common outline, and forget their kept values");

  // About six rows tall; a longer list scrolls
  // The ticks get no frame padding, so each row is only one text line high.
  float rowHeight = ImGui::GetTextLineHeightWithSpacing();
  ImVec2 listSize = ImVec2(-FLT_MIN, 6.0f * rowHeight + style.FramePadding.y * 2.0f);
  if (ImGui::BeginListBox("##materials", listSize)) {
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0.0f));
    // The list has the same dark background as a tick box, so the boxes get the button gray
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyleColorVec4(ImGuiCol_Button));
    for (int i = 0; i < count; i++) {
      if (!model.materialUsed[i]) {
        continue;
      }
      std::string label = materialLabel(i, materialNames[i]);
      if (materialFilter[0] != '\0' && !matchesFilter(label, materialFilter)) {
        continue;
      }
      ImGui::PushID(i);
      // The tick turns the material's own values on and off, like Own blend below
      if (ImGui::Checkbox("##own", &blends[i].own)) {
        ownBlendClicked(blends[i], settings);
      }
      ImGui::SetItemTooltip("Ticked: this material has its own blend values");
      ImGui::SameLine();
      // The row is a selectable with no text of its own and the name is drawn over it as plain
      // text, so a "#" in a name is shown as it is (ImGui reads "##" in a label as the start
      // of its ID). Clicking a row picks it and flashes it.
      float textX = ImGui::GetCursorPosX();
      if (ImGui::Selectable("##row", i == settings.selectedMaterial)) {
        settings.selectedMaterial = i;
        startFlash(settings.shownModelFile, i);
      }
      // Long names are cut at the edge of the list, so the whole name shows on hover,
      // wrapped onto more lines when it is very long
      if (ImGui::BeginItemTooltip()) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 40.0f);
        ImGui::TextUnformatted(label.c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
      }
      ImGui::SameLine(textX);
      ImGui::TextUnformatted(label.c_str());
      ImGui::PopID();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::EndListBox();
  }

  // The editor of the picked material
  int picked = settings.selectedMaterial;
  MaterialBlend& blend = blends[picked];
  ImGui::TextDisabled("Picked:");
  ImGui::SameLine();
  ImGui::TextUnformatted(materialLabel(picked, materialNames[picked]).c_str());

  if (ImGui::Checkbox("Own blend", &blend.own)) {
    ownBlendClicked(blend, settings);
  }
  ImGui::SetItemTooltip("Ticked: the Hybrid view draws this material with its own sliders below.\n"
                        "Not ticked: it follows the model-wide sliders above; its own values\n"
                        "are kept and come back with the next tick.");
  // Reset (only while a tick is on) and Flash selected at the right end of the same row
  const char* pickedResetText = "Reset";
  const char* flashText = "Flash selected";
  float pickedResetWidth = ImGui::CalcTextSize(pickedResetText).x + style.FramePadding.x * 2.0f;
  float flashWidth = ImGui::CalcTextSize(flashText).x + style.FramePadding.x * 2.0f;
  float rowEnd = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
  if (blend.own || blend.ownOutline) {
    // Whether any of its own values differs from the model-wide one, as the reset arrows test it
    bool differsFromModel = false;
    for (int i = 0; i < WEIGHT_COUNT; i++) {
      if (blend.own && sliderChanged(blend.weights[i], settings.weights[i], VALUE_FORMAT)) {
        differsFromModel = true;
      }
    }
    if (blend.ownOutline && (colorChanged(blend.outlineColor, settings.outlineColor) ||
                             sliderChanged(blend.outlineWidthFactor, 1.0f, VALUE_FORMAT))) {
      differsFromModel = true;
    }
    ImGui::SameLine(rowEnd - flashWidth - style.ItemSpacing.x - pickedResetWidth);
    ImGui::BeginDisabled(!differsFromModel);
    if (ImGui::Button("Reset##picked")) {
      // The ticks stay as they are, and the values from before are forgotten
      if (blend.own) {
        for (int i = 0; i < WEIGHT_COUNT; i++) {
          blend.weights[i] = settings.weights[i];
        }
        blend.kept = false;
      }
      if (blend.ownOutline) {
        blend.outlineColor = settings.outlineColor;
        blend.outlineWidthFactor = 1.0f;
        blend.outlineKept = false;
      }
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Put the ticked kinds of this material's own values back:\n"
                          "with Own blend the sliders to the model-wide ones, with Own outline\n"
                          "the common outline color at width factor 1");
  }
  ImGui::SameLine(rowEnd - flashWidth);
  if (ImGui::Button(flashText)) {
    startFlash(settings.shownModelFile, picked);
  }
  ImGui::SetItemTooltip("Tints this material pink for a moment, to see which part it is");

  // Own outline on the row under Own blend (the row above is full), greyed out while the outline
  // is off, as it changes nothing then
  ImGui::BeginDisabled(!settings.outlineOn);
  if (ImGui::Checkbox("Own outline", &blend.ownOutline)) {
    ownOutlineClicked(blend, settings);
  }
  ImGui::EndDisabled();
  ImGui::SetItemTooltip("Ticked: this material's line has its own color and width below.\n"
                        "Not ticked: it uses the common outline in NPR shading; its own\n"
                        "values are kept and come back with the next tick.");
  // Its own outline color and width, greyed out while the outline or the tick is off
  // Each reset arrow goes back to the common value. A changed value is marked as the material's
  // own, like the blend sliders below.
  ImGui::PushID("Material outline");
  ImGui::BeginDisabled(!settings.outlineOn || !blend.ownOutline);
  // A material that never had its own outline shows the common color and width it really uses
  if (!blend.ownOutline && !blend.outlineKept) {
    blend.outlineColor = settings.outlineColor;
    blend.outlineWidthFactor = 1.0f;
  }
  glm::vec3 colorBefore = blend.outlineColor;
  float factorBefore = blend.outlineWidthFactor;
  colorBox("Outline color", &blend.outlineColor);
  ImGui::SetItemTooltip("Color of this material's line, shown exactly as picked");
  resetArrow("Outline color", &blend.outlineColor, settings.outlineColor);
  ImGui::PushItemWidth(widthForLongLabel("Tone mapping"));
  sliderWithBox("Width factor", &blend.outlineWidthFactor, 1.0f, 0.0f, OUTLINE_WIDTH_FACTOR_MAX,
                VALUE_FORMAT,
                "This material's line width, times the common Width.\n"
                "0 removes its line, 1 is the common width");
  ImGui::PopItemWidth();
  ImGui::EndDisabled();
  if (blend.outlineColor != colorBefore || blend.outlineWidthFactor != factorBefore) {
    blend.outlineKept = true;
  }
  ImGui::PopID();

  // The rest of the editor shows only while the material has its own blend values
  if (!blend.own) {
    updateFlash(settings, picked);
    return true;
  }

  // Its own Presets part: the four mixes and the saved presets, for this material's first six
  // sliders (they leave Outline as it is)
  // only (Tone mapping and the NPR shading stay model-wide)
  // It is a part inside the Materials part, so it is one step indented
  ImGui::Indent();
  if (subPart("Presets###materialPresets")) {
    ImGui::TextDisabled("Mix");
    for (int i = 0; i < MIX_PRESET_COUNT; i++) {
      ImGui::PushID("Material mix");
      if (wrappingButton(MIX_PRESETS[i].name, MIX_PRESETS[i].tip, i == 0)) {
        blend.kept = true;
        for (int w = 0; w < WEIGHT_OUTLINE; w++) {
          blend.weights[w] = MIX_PRESETS[i].weights[w];
        }
      }
      ImGui::PopID();
    }
    savedPresetsPart(settings, &blend);
  }
  ImGui::Unindent();

  // The seven sliders; each reset arrow puts the value back to the model-wide slider
  const char* blendTip = "0 = PBR, 1 = NPR\nThe arrow goes back to the model-wide value";
  const char* labels[WEIGHT_COUNT] = { "Shadow", "Diffuse", "Specular", "Ambient", "Reflections",
                                       "Rim", "Outline" };
  ImGui::PushID("Material sliders");
  // The same width as the model-wide sliders, so the bars line up
  ImGui::PushItemWidth(widthForLongLabel("Tone mapping"));
  // A changed slider marks the values as the material's own, so after the Reset button an edit is
  // still kept when Own blend is unticked and ticked again
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    float before = blend.weights[i];
    // The Shadow slider is greyed out while shadows are off, the Rim slider while the rim is off
    // and the Outline slider while the outline is off, as they change nothing then
    ImGui::BeginDisabled((i == 0 && !settings.shadowsOn) || (i == 5 && !settings.rimOn) ||
                         (i == WEIGHT_OUTLINE && !settings.outlineOn));
    sliderWithBox(labels[i], &blend.weights[i], settings.weights[i], 0.0f, 1.0f, VALUE_FORMAT,
                  blendTip);
    ImGui::EndDisabled();
    if (blend.weights[i] != before) {
      blend.kept = true;
    }
  }
  ImGui::PopItemWidth();
  ImGui::PopID();

  updateFlash(settings, picked);
  return true;
}


// Build the control panel for this frame
void buildUi(Settings& settings, Camera& camera, const std::vector<std::string>& modelNames,
             const std::string& modelMessage, const Model* fileModel) {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
  clearMaterialsOnModelSwitch(settings);
  applyClickedStyle(settings);
  // The note about a setup's missing materials is only for the model it was clicked on
  if (modelNames[settings.modelChoice] != setupClickedModel) {
    setupMaterialsNotFound = 0;
  }

  // The panel fills the right side of the window from top to bottom
  // and the scene is drawn in the space to its left.
  ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(ImVec2(display.x - getPanelWidth(), 0.0f));
  ImGui::SetNextWindowSize(ImVec2(getPanelWidth(), display.y));
  ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
  ImGui::Begin("Controls", nullptr, flags);

  // Default values for the reset arrows and buttons, all taken from Settings
  Settings defaults;
  bool reset = false;

  // Frame rate, and a button that resets the whole panel while anything has changed
  // The text is lined up with a button even when there is none, so the row keeps its height.
  bool anythingChanged = viewChanged(settings, defaults) || modelChanged(settings, defaults) ||
                         cameraChanged(camera) || lightChanged(settings, defaults) ||
                         shadowChanged(settings, defaults) ||
                         environmentChanged(settings, defaults) ||
                         toneMappingChanged(settings, defaults) ||
                         materialChanged(settings, defaults) || nprChanged(settings, defaults) ||
                         blendChanged(settings, defaults) || anyOwnValues(settings);
  float fps = ImGui::GetIO().Framerate;
  ImGui::AlignTextToFramePadding();
  ImGui::Text("%.0f FPS   %.2f ms per frame", fps, 1000.0f / fps);
  if (anythingChanged) {
    const char* resetAllText = "Reset all";
    float buttonWidth = ImGui::CalcTextSize(resetAllText).x +
                        ImGui::GetStyle().FramePadding.x * 2.0f;
    ImGui::SameLine(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttonWidth);
    if (ImGui::Button(resetAllText)) {
      resetView(settings, defaults);
      resetModel(settings, defaults);
      camera = Camera();
      resetLight(settings, defaults);
      resetShadow(settings, defaults);
      resetEnvironment(settings, defaults);
      resetToneMapping(settings, defaults);
      resetMaterial(settings, defaults);
      resetNpr(settings, defaults);
      resetBlend(settings, defaults);
      // Every model's per-material blend values go too
      settings.materialBlends.clear();
      settings.selectedMaterial = 0;
    }
    ImGui::SetItemTooltip("Put every setting and the camera back to the default");
  }
  ImGui::TextDisabled("OpenGL %s", glVersionText.c_str());
  ImGui::Spacing();

  // Sliders stretch across the panel and leave room for their labels
  ImGui::PushItemWidth(-110.0f * uiScale);

  // PBR (the physical look) is always on the left and NPR (the stylized look) on the right
  bool open = sectionHeader("View", viewChanged(settings, defaults), &reset);
  if (reset) {
    resetView(settings, defaults);
  }
  if (open) {
    ImGui::Combo("View mode", &settings.viewMode,
                 "PBR | Hybrid | NPR\0PBR\0Hybrid\0NPR\0"
                 "PBR | Hybrid\0Hybrid | NPR\0PBR | NPR\0");
    resetArrow("View mode", &settings.viewMode, defaults.viewMode);

    // Shows one input or one lighting term on its own in every view
    // A new debug view also sets the exposure and tone curve tick to what suits it.
    ImGui::SetNextItemWidth(widthForLongLabel("Debug view"));
    if (ImGui::Combo("Debug view", &settings.debugView, DEBUG_VIEW_NAMES,
                     IM_ARRAYSIZE(DEBUG_VIEW_NAMES))) {
      settings.debugViewToneMapping = debugViewWantsToneMapping(settings.debugView);
    }
    if (resetArrow("Debug view", settings.debugView != defaults.debugView)) {
      settings.debugView = defaults.debugView;
      settings.debugViewToneMapping = debugViewWantsToneMapping(settings.debugView);
    }

    // Floor grid under the model, the gray ground under the grid that catches the shadow,
    // and the small axes in the corner of each view
    ImGui::Checkbox("Show grid", &settings.showGrid);
    resetArrow("Show grid", &settings.showGrid, defaults.showGrid);
    ImGui::Checkbox("Show ground", &settings.showGround);
    ImGui::SetItemTooltip("Gray floor under the grid, which catches the shadow");
    resetArrow("Show ground", &settings.showGround, defaults.showGround);
    ImGui::Checkbox("Show axes", &settings.showAxes);
    resetArrow("Show axes", &settings.showAxes, defaults.showAxes);
  }

  // 0 is the physical version of a term and 1 the stylized one
  // The section's arrow also puts the shown model's materials back on the model-wide sliders
  std::vector<MaterialBlend>* shownBlends = shownMaterialBlends(settings);
  bool shownOwn = shownBlends != nullptr && anyOwnValues(*shownBlends);
  open = sectionHeader("Blend", blendChanged(settings, defaults) || shownOwn, &reset);
  if (reset) {
    resetBlend(settings, defaults);
    resetShownMaterials(settings);
  }
  bool materialsShown = false;
  if (open) {
    // Style and Presets first, then the model-wide sliders and Normal maps, then the Materials part
    stylePart(settings);
    presetsPart(settings);

    // Natural blend, one tick per blend slider: the button shows or hides the ticks, and its
    // label says how many are on. With a slider's tick on, its toon edges go from soft to sharp
    // as the slider moves toward NPR (the two versions are still mixed); the rim's reach grows
    // and the reflections morph. The arrow points down while the ticks are shown.
    // The button and All sit above the blend rows, so the Softness rows that appear under ticked
    // rows never move them.
    int naturalOn = 0;
    for (int i = 0; i < WEIGHT_COUNT; i++) {
      if (settings.naturalBlend[i]) {
        naturalOn++;
      }
    }
    const char* naturalTip = "Show or hide the Natural blend ticks, one before each blend slider.\n"
                             "With a slider's tick on, each toon edge goes from soft to sharp as the\n"
                             "slider moves toward NPR, and the rim's reach grows; the PBR and NPR\n"
                             "versions are still mixed. The toon reflections morph separately\n"
                             "(needs the Prefiltered method and Look not Off).\n"
                             "A ticked slider gets its own Softness. The ticks work while hidden too";
    if (ImGui::ArrowButton("##naturalArrow", naturalTicksShown ? ImGuiDir_Down : ImGuiDir_Right)) {
      naturalTicksShown = !naturalTicksShown;
    }
    ImGui::SetItemTooltip("%s", naturalTip);
    ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
    std::string naturalLabel = "Natural blend (" + std::to_string(naturalOn) + " on)###naturalBlend";
    if (ImGui::Button(naturalLabel.c_str())) {
      naturalTicksShown = !naturalTicksShown;
    }
    ImGui::SetItemTooltip("%s", naturalTip);
    // All: ticked while all seven are on; a click ticks all seven, or unticks them when all were on
    if (naturalTicksShown) {
      ImGui::SameLine();
      bool all = naturalOn == WEIGHT_COUNT;
      if (ImGui::Checkbox("All##naturalAll", &all)) {
        for (int i = 0; i < WEIGHT_COUNT; i++) {
          settings.naturalBlend[i] = all;
        }
      }
      ImGui::SetItemTooltip("Tick or untick Natural blend for all seven blend sliders");
    }

    // Every row is sized for the longest label, so all bars line up and the reset arrows of
    // Reflections and Tone mapping still fit while the panel has a scroll bar.
    // While the Natural blend ticks are shown, every row (Tone mapping too) starts one tick further
    // right and ends at the same place, so the ticks sit before the bars and the bars still line up.
    // (ImGui::Indent with 0 would use the default indent, so it is only called when needed.)
    float tickRoom = 0.0f;
    if (naturalTicksShown) {
      tickRoom = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
    }
    ImGui::PushItemWidth(widthForLongLabel("Tone mapping") - tickRoom);
    if (naturalTicksShown) {
      ImGui::Indent(tickRoom);
    }

    // PBR over the left end of the slider bars and NPR over the right end
    // The bars end where the number boxes start.
    float barLeft = ImGui::GetCursorPosX();
    float gap = ImGui::GetStyle().ItemInnerSpacing.x;
    float barRight = barLeft + ImGui::CalcItemWidth() - numberBoxWidth() - gap;
    ImGui::TextDisabled("PBR");
    ImGui::SameLine(barRight - ImGui::CalcTextSize("NPR").x);
    ImGui::TextDisabled("NPR");

    // The same tooltip on every blend slider
    const char* blendTip = "0 = PBR, 1 = NPR";
    // Greyed out while shadows are off, as it changes nothing then (its tick and Softness too)
    ImGui::BeginDisabled(!settings.shadowsOn);
    blendRow("Shadow", 0, settings, defaults,
             "0 = PBR, 1 = NPR\nWith Toon shadow on, only the cast shadow's edge changes,\n"
             "from soft to hard; inside stays dark and outside stays lit.\n"
             "With Toon shadow off under NPR shading > Shadow, NPR has no cast shadows,\n"
             "so toward NPR the whole cast shadow fades out.\n"
             "Easiest to see with the Shadow visibility debug view", tickRoom);
    ImGui::EndDisabled();
    blendRow("Diffuse", 1, settings, defaults, blendTip, tickRoom);
    blendRow("Specular", 2, settings, defaults,
             "0 = PBR, 1 = NPR\nWith Highlight on unticked under NPR shading > Highlight,\n"
             "NPR has none, so toward NPR it fades out", tickRoom);
    blendRow("Ambient", 3, settings, defaults,
             "0 = PBR, 1 = NPR\nWith Source Off under NPR shading > Ambient, NPR has none,\n"
             "so toward NPR it fades out", tickRoom);
    blendRow("Reflections", 4, settings, defaults,
             "0 = PBR, 1 = NPR\nWith Look Off under NPR shading > Reflections, NPR has none,\n"
             "so toward NPR they fade out", tickRoom);
    // Greyed out while the rim is off, as it changes nothing then; the value is kept
    ImGui::BeginDisabled(!settings.rimOn);
    blendRow("Rim", 5, settings, defaults,
             "0 = PBR, 1 = NPR\nPBR has no rim light, so toward PBR it fades out.\n"
             "Greyed out until Rim on is ticked in NPR shading.\n"
             "The ground never has a rim", tickRoom);
    ImGui::EndDisabled();
    // Greyed out while the outline is off, as it changes nothing then; the value is kept
    ImGui::BeginDisabled(!settings.outlineOn);
    blendRow("Outline", WEIGHT_OUTLINE, settings, defaults,
             "0 = PBR, 1 = NPR\nPBR has no outline: toward PBR the line gets thinner\n"
             "(with Natural blend it keeps its width and fades instead).\n"
             "Greyed out until Outline on is ticked in NPR shading", tickRoom);
    ImGui::EndDisabled();

    // Exposure and the tone curve of the Hybrid view, between how PBR and NPR get them
    // When NPR uses tone mapping is ticked, both ends are the same and this slider changes nothing,
    // so it is greyed out then.
    ImGui::BeginDisabled(settings.toonUsesToneMapping);
    sliderWithBox("Tone mapping", &settings.toneMappingWeight, defaults.toneMappingWeight,
                  0.0f, 1.0f, VALUE_FORMAT,
                  "0 = PBR, 1 = NPR\nGreyed out while NPR uses tone mapping is ticked,\n"
                  "as both ends are the same then");
    ImGui::EndDisabled();
    if (naturalTicksShown) {
      ImGui::Unindent(tickRoom);
    }

    // Normal maps of a model file or a sphere material, for each side on its own, and how strong
    // they are (the Plain sphere has no normal map)
    if (subPart("Normal maps###normalMaps")) {
      ImGui::Checkbox("Realistic normal maps", &settings.realisticNormalMaps);
      ImGui::SetItemTooltip("Use the model's normal maps in the PBR lighting\n"
                            "(also shown in the Normal debug view)");
      resetArrow("Realistic normal maps", &settings.realisticNormalMaps, defaults.realisticNormalMaps);
      ImGui::Checkbox("Toon normal maps", &settings.toonNormalMaps);
      ImGui::SetItemTooltip("Use the model's normal maps in the toon bands, highlight and banded sky ambient");
      resetArrow("Toon normal maps", &settings.toonNormalMaps, defaults.toonNormalMaps);
      // Its label is longer than "Tone mapping", so its bar is a little shorter to leave room
      ImGui::PushItemWidth(widthForLongLabel("Normal strength"));
      // Greyed out while neither side uses the normal maps
      ImGui::BeginDisabled(!settings.realisticNormalMaps && !settings.toonNormalMaps);
      sliderWithBox("Normal strength", &settings.normalStrength, defaults.normalStrength, 0.0f, 2.0f,
                    VALUE_FORMAT, "How strongly the normal maps bend the light\n0 = flat, 1 = as in the file");
      ImGui::EndDisabled();
      ImGui::PopItemWidth();
    }
    ImGui::PopItemWidth();

    // Own blend sliders for each material of a model file
    if (fileModel != nullptr && !fileModel->materialNames.empty()) {
      materialsShown = materialsPart(settings, *fileModel);
    }
  }

  // The flash only runs while the Materials part is shown
  if (!materialsShown) {
    settings.flashStrength = 0.0f;
  }

  // The sphere, the sphere grid or one of the model files
  // Picking an entry only changes the choice, and the main loop then loads the file.
  open = sectionHeader("Model", modelChanged(settings, defaults), &reset);
  if (reset) {
    resetModel(settings, defaults);
  }
  if (open) {
    const char* shownName = modelNames[settings.modelChoice].c_str();
    if (ImGui::BeginCombo("Model##choice", shownName)) {
      for (int i = 0; i < (int)modelNames.size(); i++) {
        bool selected = (i == settings.modelChoice);
        // "##" and the number make each entry unique for ImGui, even when two files have the same name
        std::string label = modelNames[i] + "##" + std::to_string(i);
        if (ImGui::Selectable(label.c_str(), selected)) {
          settings.modelChoice = i;
        }
      }
      ImGui::EndCombo();
    }
    resetArrow("Model", &settings.modelChoice, defaults.modelChoice);

    // Setups of the shown model, right under the menu that picks it
    if (subPart("Setups###setups")) {
      static const std::vector<std::string> noMaterials;
      setupsPart(settings, camera, modelNames[settings.modelChoice],
                 fileModel != nullptr ? fileModel->materialNames : noMaterials);
    }

    // A texture set for the sphere, only shown while the sphere is picked
    // The main loop loads the set the first time it is picked.
    if (settings.modelChoice == MODEL_SPHERE) {
      ImGui::Combo("Sphere material", &settings.sphereMaterialChoice, SPHERE_MATERIAL_NAMES, SPHERE_MATERIAL_COUNT);
      ImGui::SetItemTooltip("Put a texture set on the sphere: base color, normal map, occlusion, roughness and metallic");
      resetArrow("Sphere material", &settings.sphereMaterialChoice, defaults.sphereMaterialChoice);
    }

    ImGui::Checkbox("Smooth cut-out edges", &settings.smoothCutoutEdges);
    ImGui::SetItemTooltip("Soften the edges of cut-out parts such as leaves, instead of a hard cut");
    resetArrow("Smooth cut-out edges", &settings.smoothCutoutEdges, defaults.smoothCutoutEdges);

    // A model that could not be loaded leaves a message in red
    if (!modelMessage.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", modelMessage.c_str());
      ImGui::PopStyleColor();
    }
  }

  // The camera is moved with the mouse and keys, so it has no position sliders
  // Resetting goes back to the start view in orbit mode.
  open = sectionHeader("Camera", cameraChanged(camera), &reset);
  if (reset) {
    camera = Camera();
  }
  if (open) {
    Camera defaultCamera;
    int mode = camera.mode;
    ImGui::Combo("Mode##camera", &mode, "Orbit\0Fly\0");
    ImGui::SetItemTooltip("Orbit turns around the model, fly moves freely (F switches)");
    if (resetArrow("Mode", mode != defaultCamera.mode)) {
      mode = defaultCamera.mode;
    }
    if (mode != camera.mode) {
      setCameraMode(camera, mode);
    }

    // The speed only matters in fly mode, so it is grayed out in orbit mode
    ImGui::BeginDisabled(camera.mode != CAMERA_FLY);
    sliderWithBox("Fly speed", &camera.flySpeed, defaultCamera.flySpeed, MIN_FLY_SPEED, MAX_FLY_SPEED,
                  VALUE_FORMAT, "How fast fly mode moves, in units per second (a model's longest side is 2 units)");
    ImGui::EndDisabled();
    ImGui::TextWrapped("Fly: W A S D move, E up, Q down, drag to look, wheel forward and back, F switches");

    if (ImGui::Button("Reset camera")) {
      camera = Camera();
    }
  }

  open = sectionHeader("Light", lightChanged(settings, defaults), &reset);
  if (reset) {
    resetLight(settings, defaults);
  }
  if (open) {
    sliderWithBox("Yaw", &settings.lightYaw, defaults.lightYaw, -180.0f, 180.0f, ANGLE_FORMAT);
    sliderWithBox("Pitch", &settings.lightPitch, defaults.lightPitch, -89.0f, 89.0f, ANGLE_FORMAT);
    sliderWithBox("Intensity", &settings.lightIntensity, defaults.lightIntensity, 0.0f, 10.0f,
                  VALUE_FORMAT);
  }

  // Shadow of the light, from a depth image of the model drawn from the light (the shadow map)
  open = sectionHeader("Shadows", shadowChanged(settings, defaults), &reset);
  if (reset) {
    resetShadow(settings, defaults);
  }
  if (open) {
    ImGui::Checkbox("Shadows on", &settings.shadowsOn);
    ImGui::SetItemTooltip("Off lights everything as if nothing were in the way of the light");
    resetArrow("Shadows on", &settings.shadowsOn, defaults.shadowsOn);
    // The rest only changes the shadow, so it is greyed out while shadows are off
    ImGui::BeginDisabled(!settings.shadowsOn);
    sliderWithBox("Softness", &settings.shadowSoftness, defaults.shadowSoftness, 0.0f, 2.0f, VALUE_FORMAT,
                  "Width of the soft shadow edge, in shadow map texels between the reads");
    sliderWithBox("Bias", &settings.shadowBias, defaults.shadowBias, 0.0f, 4.0f, VALUE_FORMAT,
                  "Extra margin on top of the soft edge, in shadow map texels: each point is moved\n"
                  "out along its normal by Bias plus Softness before the shadow lookup.\n"
                  "Too little shows dark specks, too much detaches the shadow");

    // The order matches SHADOW_MAP_SIZES in settings.h
    ImGui::Combo("Map size", &settings.shadowMapSizeChoice, "1024\0" "2048\0" "4096\0");
    ImGui::SetItemTooltip("Texels along each side of the shadow map. Bigger is sharper and slower");
    resetArrow("Map size", &settings.shadowMapSizeChoice, defaults.shadowMapSizeChoice);
    ImGui::EndDisabled();
  }

  // The environment image lights the PBR side from all around and is shown behind the model
  // Picking another image only changes the choice, and the main loop then builds its cubemap.
  open = sectionHeader("Environment", environmentChanged(settings, defaults), &reset);
  if (reset) {
    resetEnvironment(settings, defaults);
  }
  if (open) {
    ImGui::SetNextItemWidth(widthForLongLabel("Environment"));
    ImGui::Combo("Environment", &settings.environmentChoice,
                 "Partly cloudy\0Overcast\0Small studio\0Photo studio\0Sunset\0");
    resetArrow("Environment", &settings.environmentChoice, defaults.environmentChoice);

    // The order matches BACKGROUND_SKY, BACKGROUND_BLURRED_SKY and BACKGROUND_PLAIN
    // Debug views always use the plain background, so the menu is greyed out then
    ImGui::BeginDisabled(settings.debugView != 0);
    ImGui::SetNextItemWidth(widthForLongLabel("Background"));
    ImGui::Combo("Background", &settings.backgroundChoice, "Sky\0Blurred sky\0Plain\0");
    ImGui::SetItemTooltip("What is drawn behind the model in every view.\n"
                          "The environment lights the model either way. Debug views use Plain");
    resetArrow("Background", &settings.backgroundChoice, defaults.backgroundChoice);
    ImGui::EndDisabled();

    // The Light section has an Intensity slider too, so this section gets its own ID scope
    // to keep the two apart
    ImGui::PushID("Environment section");
    sliderWithBox("Rotation", &settings.environmentRotation, defaults.environmentRotation,
                  -180.0f, 180.0f, ANGLE_FORMAT, "Turns the sky, fill light and reflections together");
    sliderWithBox("Intensity", &settings.environmentIntensity, defaults.environmentIntensity,
                  0.0f, 4.0f, VALUE_FORMAT, "Brightness of the sky, fill light and reflections");

    // The order matches METHOD_SIMPLE and METHOD_PREFILTERED
    // Only the PBR side reads the environment this way, hence the mark in the label
    ImGui::SetNextItemWidth(widthForLongLabel("Method (PBR)"));
    ImGui::Combo("Method (PBR)", &settings.environmentMethod, "Simple\0Prefiltered\0");
    ImGui::SetItemTooltip("How the fill light and the reflections are worked out.\n"
                          "Simple: the blurrier copies of the sky, picked by roughness.\n"
                          "Prefiltered: maps blurred like a rough surface, made at startup");
    resetArrow("Method (PBR)", &settings.environmentMethod, defaults.environmentMethod);
    ImGui::PopID();
  }

  // The lighting can be brighter than the screen can show.
  // Exposure scales the picture and the tone curve squeezes it back into the screen range.
  // Off just cuts off everything above 1.
  open = sectionHeader("Tone mapping", toneMappingChanged(settings, defaults), &reset);
  if (reset) {
    resetToneMapping(settings, defaults);
  }
  if (open) {
    sliderWithBox("Exposure", &settings.exposure, defaults.exposure, 0.0f, 4.0f, VALUE_FORMAT);
    ImGui::SetNextItemWidth(widthForLongLabel("Tone curve"));
    ImGui::Combo("Tone curve", &settings.toneCurve, "Off\0Reinhard\0ACES fit\0");
    resetArrow("Tone curve", &settings.toneCurve, defaults.toneCurve);

    // Off shows the NPR colors as they are computed, only cut off at 1
    ImGui::Checkbox("NPR uses tone mapping", &settings.toonUsesToneMapping);
    ImGui::SetItemTooltip("Give the NPR view exposure and the tone curve too");
    resetArrow("NPR uses tone mapping", &settings.toonUsesToneMapping,
               defaults.toonUsesToneMapping);

    // The normal picture always gets exposure and the curve, so the tick is only for debug views
    ImGui::BeginDisabled(settings.debugView == 0);
    ImGui::Checkbox("Tone mapping on debug view", &settings.debugViewToneMapping);
    ImGui::SetItemTooltip("Data views (metallic, roughness, normal, occlusion, shadow) get exposure and the curve\n"
                          "but no sRGB step, so their numbers stay as stored");
    resetArrow("Tone mapping on debug view", &settings.debugViewToneMapping,
               debugViewWantsToneMapping(settings.debugView));
    ImGui::EndDisabled();
  }

  open = sectionHeader("Material", materialChanged(settings, defaults), &reset);
  if (reset) {
    resetMaterial(settings, defaults);
  }
  if (open) {
    // A model file brings its own base color, metallic and roughness
    // The sphere grid uses the base color and sets metallic and roughness for each sphere itself.
    // A texture set on the sphere does the same, so the three controls are greyed out then.
    bool textureSetShown = settings.modelChoice == MODEL_SPHERE &&
                           settings.sphereMaterialChoice != SPHERE_MATERIAL_PLAIN;
    if (settings.modelChoice == MODEL_SPHERE_GRID) {
      ImGui::TextDisabled("The grid uses only Base color");
    } else if (settings.modelChoice != MODEL_SPHERE) {
      ImGui::TextDisabled("A model file uses its own values");
    } else if (textureSetShown) {
      ImGui::TextDisabled("The sphere material uses its own values");
    }
    ImGui::BeginDisabled(textureSetShown);
    colorBox("Base color", &settings.baseColor);
    resetArrow("Base color", &settings.baseColor, defaults.baseColor);
    // sliderWithBox sizes its bar from the item width, so the narrower width is pushed around it
    ImGui::PushItemWidth(widthForLongLabel("Metallic (PBR)"));
    sliderWithBox("Metallic (PBR)", &settings.metallic, defaults.metallic, 0.0f, 1.0f, VALUE_FORMAT,
                  "Metal or not. The NPR side uses it only to tint the toon highlight");
    ImGui::PopItemWidth();
    sliderWithBox("Roughness", &settings.roughness, defaults.roughness, 0.0f, 1.0f, VALUE_FORMAT);
    ImGui::EndDisabled();
  }

  // Settings of the stylized side, they work on every model
  // The edges are put in order before anything is drawn, so the sliders never show them the
  // wrong way round.
  keepEdgesApart(settings, false);
  open = sectionHeader("NPR shading", nprChanged(settings, defaults), &reset);
  if (reset) {
    resetNpr(settings, defaults);
  }
  if (open) {
    // The toon styles first, then the settings they set
    toonStyleRow(settings);

    // The ramp splits the toon diffuse into flat bands
    // A part that starts open. The Ramp menu stays outside the fold, so it can be switched quickly;
    // the band settings sit in three smaller parts inside it, one step indented, which start closed.
    // Each ramp keeps its own values, so only the sliders of the picked one are shown.
    bool rampOpen = subPart("Ramp###ramp", true);
    ImGui::Combo("Ramp", &settings.rampChoice, "Two bands\0Three bands\0");
    resetArrow("Ramp", &settings.rampChoice, defaults.rampChoice);
    if (rampOpen) {
      ImGui::Indent();
      const char* edgeTip = "Where one band turns into the next:\n"
                            "0.5 is where the light stops reaching, higher moves the edge toward the light";
      const char* bandTip = "Brightness of this band, 1 is fully lit";
      // Short labels under small headings, so the reset arrows still fit in the panel
      if (subPart("Band edges###bandEdges")) {
        if (settings.rampChoice == 0) {
          sliderWithBox("Edge", &settings.twoBandEdge, defaults.twoBandEdge, EDGE_MIN, EDGE_MAX,
                        VALUE_FORMAT, edgeTip);
        } else {
          // Whichever edge changed here pushes the other one (see keepEdgesApart)
          float firstBefore = settings.threeBandFirstEdge;
          sliderWithBox("First", &settings.threeBandFirstEdge, defaults.threeBandFirstEdge,
                        EDGE_MIN, EDGE_MAX, VALUE_FORMAT, edgeTip);
          if (settings.threeBandFirstEdge != firstBefore) {
            keepEdgesApart(settings, true);
          }
          float secondBefore = settings.threeBandSecondEdge;
          sliderWithBox("Second", &settings.threeBandSecondEdge, defaults.threeBandSecondEdge,
                        EDGE_MIN, EDGE_MAX, VALUE_FORMAT,
                        "Kept at least 0.05 above the first edge,\nmoving one edge pushes the other");
          if (settings.threeBandSecondEdge != secondBefore) {
            keepEdgesApart(settings, false);
          }
        }
      }
      if (subPart("Band brightness###bandBrightness")) {
        if (settings.rampChoice == 0) {
          sliderWithBox("Dark", &settings.twoBandDark, defaults.twoBandDark, 0.0f, 1.0f,
                        VALUE_FORMAT, bandTip);
          sliderWithBox("Lit", &settings.twoBandLit, defaults.twoBandLit, 0.0f, 1.0f,
                        VALUE_FORMAT, bandTip);
        } else {
          sliderWithBox("Dark", &settings.threeBandDark, defaults.threeBandDark, 0.0f, 1.0f,
                        VALUE_FORMAT, bandTip);
          sliderWithBox("Middle", &settings.threeBandMiddle, defaults.threeBandMiddle, 0.0f, 1.0f,
                        VALUE_FORMAT, bandTip);
          sliderWithBox("Lit", &settings.threeBandLit, defaults.threeBandLit, 0.0f, 1.0f,
                        VALUE_FORMAT, bandTip);
        }
      }
      // Band colors multiply the base color like the brightness does; white changes nothing
      // The Band colors on tick stays outside the fold. The ID keeps these Dark and Lit apart from
      // the brightness sliders above.
      const char* colorTip = "Color of this band, multiplied with the base color.\n"
                             "White leaves it as it is; the cast shadow takes the dark band's color";
      bool colorsOpen = subPart("Band colors###bandColors");
      ImGui::PushID("Band colors");
      ImGui::Checkbox("Band colors on", &settings.bandColorsOn);
      ImGui::SetItemTooltip("Use the band colors below; off, every band is white.\n"
                            "The colors are kept, so ticking it again brings them back.\n"
                            "The colors and Ambient takes band colors are greyed out while this is off");
      resetArrow("Band colors on", &settings.bandColorsOn, defaults.bandColorsOn);
      if (colorsOpen) {
        // Greyed out while the band colors are off, as they change nothing then; the values are kept
        ImGui::BeginDisabled(!settings.bandColorsOn);
        if (settings.rampChoice == 0) {
          colorBox("Dark", &settings.twoBandDarkColor);
          ImGui::SetItemTooltip("%s", colorTip);
          resetArrow("Dark", &settings.twoBandDarkColor, defaults.twoBandDarkColor);
          colorBox("Lit", &settings.twoBandLitColor);
          ImGui::SetItemTooltip("%s", colorTip);
          resetArrow("Lit", &settings.twoBandLitColor, defaults.twoBandLitColor);
        } else {
          colorBox("Dark", &settings.threeBandDarkColor);
          ImGui::SetItemTooltip("%s", colorTip);
          resetArrow("Dark", &settings.threeBandDarkColor, defaults.threeBandDarkColor);
          colorBox("Middle", &settings.threeBandMiddleColor);
          ImGui::SetItemTooltip("%s", colorTip);
          resetArrow("Middle", &settings.threeBandMiddleColor, defaults.threeBandMiddleColor);
          colorBox("Lit", &settings.threeBandLitColor);
          ImGui::SetItemTooltip("%s", colorTip);
          resetArrow("Lit", &settings.threeBandLitColor, defaults.threeBandLitColor);
        }
        ImGui::EndDisabled();
      }
      ImGui::PopID();
      ImGui::Unindent();
    }

    // The toon shadow is a sharp edge cut from the soft shadow
    // A part that starts open, with the Toon shadow tick outside the fold.
    // The ID keeps this Threshold apart from the highlight's Threshold below.
    bool shadowOpen = subPart("Shadow###toonShadow", true);
    ImGui::PushID("Shadow");
    // With shadows off every point counts as lit, so both change nothing then; the tick's reset
    // arrow stays usable
    ImGui::BeginDisabled(!settings.shadowsOn);
    ImGui::Checkbox("Toon shadow", &settings.toonShadowOn);
    ImGui::SetItemTooltip("Cast shadows on the toon side. Off, the toon side has none\n"
                          "(the bands still turn dark where the surface faces away from the light);\n"
                          "the PBR side keeps its shadows.\n"
                          "Greyed out while shadows are off in the Shadow section");
    ImGui::EndDisabled();
    resetArrow("Toon shadow", &settings.toonShadowOn, defaults.toonShadowOn);
    if (shadowOpen) {
      ImGui::BeginDisabled(!settings.shadowsOn || !settings.toonShadowOn);
      sliderWithBox("Threshold", &settings.shadowThreshold, defaults.shadowThreshold,
                    0.05f, 0.95f, VALUE_FORMAT,
                    "How much of the light a point must see to count as lit.\n"
                    "Higher makes cast shadows reach further into their soft edge");
      ImGui::EndDisabled();
    }
    ImGui::PopID();

    // The toon highlight is a flat spot whose size follows the roughness
    // A part that starts open, with the Highlight on tick outside the fold.
    bool highlightOpen = subPart("Highlight###toonHighlight", true);
    ImGui::Checkbox("Highlight on", &settings.highlightOn);
    ImGui::SetItemTooltip("Draw the toon highlight.\n"
                          "The highlight settings below are greyed out while this is off");
    resetArrow("Highlight on", &settings.highlightOn, defaults.highlightOn);
    if (highlightOpen) {
      // Greyed out while the highlight is off, as they change nothing then; the values are kept
      ImGui::BeginDisabled(!settings.highlightOn);
      sliderWithBox("Threshold", &settings.highlightThreshold, defaults.highlightThreshold,
                    0.0f, 1.0f, VALUE_FORMAT,
                    "Higher makes the spot smaller: 0 covers the lit side,\n"
                    "0.5 puts the edge where the GGX peak has halved, 1 hides it");
      sliderWithBox("Strength", &settings.highlightStrength, defaults.highlightStrength,
                    0.0f, 4.0f, VALUE_FORMAT, "1 is as bright as a white surface facing the light");
      ImGui::Checkbox("Follows ramp bands", &settings.highlightFollowsRamp);
      ImGui::SetItemTooltip("Give the highlight the brightness and color of the ramp band it falls in,\n"
                            "like painted toon art.\n"
                            "Off, it is one shape that ends only where the light stops reaching");
      resetArrow("Follows ramp bands", &settings.highlightFollowsRamp, defaults.highlightFollowsRamp);
      ImGui::EndDisabled();
    }

    // Toon reflections: metals reflect the sky, as flat steps or as it is
    // A part that starts open but can fold. The Look menu stays outside the fold, so the
    // reflections can be turned on quickly; the finer settings below it fold away. The menu
    // order matches TOON_REFLECTIONS_OFF and the others.
    bool reflectionsOpen = subPart("Reflections###toonReflections", true);
    ImGui::PushID("Reflections");
    // Without the prefiltered map (its shader did not load) the reflections stay off, so all
    // three controls are greyed out then; the reset arrows stay usable
    ImGui::BeginDisabled(!settings.prefilteredMapReady);
    ImGui::Combo("Look", &settings.toonReflections, "Off\0Plain sky\0Stepped sky\0");
    ImGui::SetItemTooltip("How metals reflect the sky on the toon side.\n"
                          "Plain sky: the blurred sky as it is, like many toon shaders.\n"
                          "Stepped sky: the sky's brightness cut into the ramp's bands,\n"
                          "with the band colors (our own experiment).\n"
                          "Non-metals never reflect here.\n"
                          "Greyed out if the blurred sky maps could not be made");
    ImGui::EndDisabled();
    resetArrow("Look", &settings.toonReflections, defaults.toonReflections);
    if (reflectionsOpen) {
      // These change nothing while the reflections are off. The tick's reset arrow stays usable;
      // the slider's arrow is greyed out with it, like the rim settings below
      bool reflectionsUsed = settings.toonReflections != TOON_REFLECTIONS_OFF &&
                             settings.prefilteredMapReady;
      ImGui::BeginDisabled(!reflectionsUsed);
      // The label is longer than most, so the slider leaves it the room it needs
      ImGui::PushItemWidth(widthForLongLabel("Reflection share"));
      sliderWithBox("Reflection share", &settings.reflectionShare, defaults.reflectionShare,
                    0.0f, 1.0f, VALUE_FORMAT,
                    "How much of a metal's toon shading its reflection takes over.\n"
                    "0 is the same as Look Off, 1 shows only the reflection on fully metal parts.\n"
                    "In between the two are shared, so the sum is never more than the larger one.\n"
                    "Non-metals never reflect here");
      ImGui::PopItemWidth();
      // It also reads the BRDF lookup table, so it is greyed out on its own when that is missing
      ImGui::BeginDisabled(!settings.lookupTableReady);
      ImGui::Checkbox("Edges reflect more", &settings.reflectionEdges);
      ImGui::SetItemTooltip("Raise the share toward the outline, as a real metal mirrors more there\n"
                            "(more on smooth metals; a share of 0 or 1 stays as it is).\n"
                            "The edge then mirrors the horizon and ground, often darker.\n"
                            "Greyed out if the lookup table could not be made");
      ImGui::EndDisabled();
      ImGui::EndDisabled();
      resetArrow("Edges reflect more", &settings.reflectionEdges, defaults.reflectionEdges);
    }
    ImGui::PopID();

    // The rim light is a bright edge where the surface turns away from the camera
    // A part that starts closed, as the rim is off by default; the Rim on tick stays outside the fold.
    // The ID keeps this Strength apart from the highlight's Strength above.
    bool rimOpen = subPart("Rim light###rimLight");
    ImGui::PushID("Rim light");
    ImGui::Checkbox("Rim on", &settings.rimOn);
    ImGui::SetItemTooltip("A bright edge along the outline, added on top of the toon shading.\n"
                          "The Rim slider in Blend says how much of it the Hybrid view shows.\n"
                          "The rim settings below are greyed out while this is off");
    resetArrow("Rim on", &settings.rimOn, defaults.rimOn);
    if (rimOpen) {
      // The rest is greyed out while the rim is off, as it changes nothing then; the values are kept
      ImGui::BeginDisabled(!settings.rimOn);
      colorBox("Color", &settings.rimColor);
      ImGui::SetItemTooltip("Color of the rim, not multiplied with the base color");
      resetArrow("Color", &settings.rimColor, defaults.rimColor);
      sliderWithBox("Width", &settings.rimWidth, defaults.rimWidth, 0.0f, 1.0f, VALUE_FORMAT,
                    "How far the rim reaches in from the outline:\n"
                    "0 shows nothing, 1 covers the side facing the camera");
      sliderWithBox("Strength", &settings.rimStrength, defaults.rimStrength, 0.0f, 2.0f,
                    VALUE_FORMAT, "1 is as bright as a white surface facing the light");
      ImGui::Checkbox("Lit side only", &settings.rimLitSideOnly);
      ImGui::SetItemTooltip("Show the rim only where the light reaches:\n"
                            "not in shadow and not on the side facing away from the light");
      resetArrow("Lit side only", &settings.rimLitSideOnly, defaults.rimLitSideOnly);
      // The rim can only take the bumps the toon side has, so this also needs Toon normal maps
      ImGui::BeginDisabled(!settings.toonNormalMaps);
      ImGui::Checkbox("Rim uses normal maps", &settings.rimUsesNormalMaps);
      ImGui::SetItemTooltip("Let the bumps of a normal map catch the rim (with Toon normal maps on).\n"
                            "Off, the rim follows the smooth surface and stays a clean ring");
      resetArrow("Rim uses normal maps", &settings.rimUsesNormalMaps, defaults.rimUsesNormalMaps);
      ImGui::EndDisabled();
      ImGui::EndDisabled();
    }
    ImGui::PopID();

    // The outline is a dark line around the model and where one part is in front of another
    // A part that starts closed, as the outline is off by default; the Outline on tick stays
    // outside the fold. The ID keeps this Color and Width apart from the rim's.
    bool outlineOpen = subPart("Outline###outline");
    ImGui::PushID("Outline");
    ImGui::Checkbox("Outline on", &settings.outlineOn);
    ImGui::SetItemTooltip("A line of flat color around the model, in the NPR and Hybrid views.\n"
                          "The Outline slider in Blend says how much of it the Hybrid view shows.\n"
                          "The outline settings below are greyed out while this is off");
    resetArrow("Outline on", &settings.outlineOn, defaults.outlineOn);
    if (outlineOpen) {
      // The rest is greyed out while the outline is off; the values are kept
      ImGui::BeginDisabled(!settings.outlineOn);
      colorBox("Color", &settings.outlineColor);
      ImGui::SetItemTooltip("Color of the line, shown exactly as picked:\n"
                            "not lit and not changed by exposure or the tone curve");
      resetArrow("Color", &settings.outlineColor, defaults.outlineColor);
      sliderWithBox("Width", &settings.outlineWidth, defaults.outlineWidth, 0.0f, OUTLINE_WIDTH_MAX,
                    VALUE_FORMAT,
                    "Width of the line in pixels, as seen at the start view\n"
                    "in a window 1080 pixels high. It belongs to the model, so it\n"
                    "grows when zooming in and gets thinner when zooming out.\n"
                    "In a view narrower than tall it shrinks with the model");
      ImGui::EndDisabled();
    }
    ImGui::PopID();

    // The toon ambient is the soft fill light of the stylized side
    // A part that starts open, with the Source menu outside the fold.
    // The order matches TOON_AMBIENT_FLAT, TOON_AMBIENT_SKY, TOON_AMBIENT_SKY_BANDED and
    // TOON_AMBIENT_OFF (Off came last, so older saved numbers keep their meaning).
    // A short label, so its reset arrow still fits in the panel
    bool ambientOpen = subPart("Ambient###toonAmbient", true);
    ImGui::Combo("Source", &settings.toonAmbient, "Flat\0From sky\0From sky, banded\0Off\0");
    ImGui::SetItemTooltip("Flat: the ambient color below, the same everywhere.\n"
                          "From sky: the sky's fill light, turned and scaled by the Environment section.\n"
                          "From sky, banded: the sky's fill light put into the ramp bands.\n"
                          "Off: no toon ambient");
    resetArrow("Source", &settings.toonAmbient, defaults.toonAmbient);
    if (ambientOpen) {
      // The color is used only by Flat
      // Its reset arrow stays usable, so a changed color can still be put back while it is unused.
      ImGui::BeginDisabled(settings.toonAmbient != TOON_AMBIENT_FLAT);
      colorBox("Ambient color", &settings.ambientColor);
      ImGui::EndDisabled();
      resetArrow("Ambient color", &settings.ambientColor, defaults.ambientColor);
      // Greyed out while there is no ambient or no band colors to take; its reset arrow stays usable
      ImGui::BeginDisabled(settings.toonAmbient == TOON_AMBIENT_OFF || !settings.bandColorsOn);
      ImGui::Checkbox("Ambient takes band colors", &settings.ambientTakesBandColors);
      ImGui::SetItemTooltip("Tint the ambient with the band colors (not their brightness),\n"
                            "so a colored shadow is not washed out by the fill light.\n"
                            "Greyed out while Source is Off or Band colors on is unticked");
      ImGui::EndDisabled();
      resetArrow("Ambient takes band colors", &settings.ambientTakesBandColors,
                 defaults.ambientTakesBandColors);
    }
  }

  // A double-click reset waits for the mouse button to be let go. Once the button is up and every
  // slider has had its turn this frame, nothing is waiting any more.
  if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    resetOnRelease = nullptr;
  }

  ImGui::PopItemWidth();
  ImGui::End();
}


// Draw the control panel on top of the scene
void drawUi() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}


// Tell the camera code whether the mouse is over the panel
bool uiWantsMouse() {
  return ImGui::GetIO().WantCaptureMouse;
}


// Tell the key handling whether a text field in the panel is being typed into
bool uiWantsKeyboard() {
  return ImGui::GetIO().WantTextInput;
}


// Tell the fly keys whether the panel uses the keyboard
// ImGui sets WantCaptureKeyboard while a control is in use, but only from the next frame on.
// IsAnyItemActive also covers the frame a slider or number box was just clicked, because
// this is asked after the panel is built.
bool uiHasKeyboard() {
  return ImGui::GetIO().WantCaptureKeyboard || ImGui::IsAnyItemActive();
}


// Clean up Dear ImGui at the end
void shutdownUi() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}

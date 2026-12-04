#include "setups.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "presets.h"


// The camera yaw keeps growing as the camera turns around, so it has no real limit; this wide
// range only keeps out numbers no mouse could reach. The light yaw uses it too and is then brought
// back into -180 to 180.
const float YAW_LIMIT = 1000000.0f;

// The camera position stays within MAX_FLY_RADIUS of the center and the target is at most
// MAX_DISTANCE from the camera, so every part of the target stays within their sum
const float CAMERA_TARGET_LIMIT = MAX_FLY_RADIUS + MAX_DISTANCE;

// Longest model or material name a setup may have, the length of a long file name
const int SETUP_NAME_TEXT_MAX = 255;

// A setups file is read only up to this line length and SETUPS_MAX setups (in setups.h), so a
// huge or broken file can not hang the program; a hand-made file never gets near them
const int SETUP_LINE_MAX = 4096;


// The values a setup holds besides the model and the materials, with their names in the file
// It starts with the saved preset list and adds the rest. This list is the only place that names
// them: saving, loading and applying all go through it. To store one more value in every setup,
// add a line here (a setup saved before has no line for it, and the value keeps its default).
// The ranges are those of the panel's sliders and menus in ui.cpp; the camera ranges are its
// limits in camera.h.
static std::vector<PresetField> setupFields(Settings& s, Camera& c) {
  std::vector<PresetField> fields = presetFields(s);
  std::vector<PresetField> more = {
    // Tone mapping and the environment
    { "toneCurve", nullptr, &s.toneCurve, nullptr, nullptr, 0.0f, 2.0f },
    { "exposure", &s.exposure, nullptr, nullptr, nullptr, 0.0f, 4.0f },
    // The environment menu has five entries (ENVIRONMENT_FILES in main.cpp)
    { "environmentChoice", nullptr, &s.environmentChoice, nullptr, nullptr, 0.0f, 4.0f },
    { "backgroundChoice", nullptr, &s.backgroundChoice, nullptr, nullptr, (float)BACKGROUND_SKY,
      (float)BACKGROUND_PLAIN },
    { "environmentRotation", &s.environmentRotation, nullptr, nullptr, nullptr, -180.0f, 180.0f },
    { "environmentIntensity", &s.environmentIntensity, nullptr, nullptr, nullptr, 0.0f, 4.0f },
    { "environmentMethod", nullptr, &s.environmentMethod, nullptr, nullptr, (float)METHOD_SIMPLE,
      (float)METHOD_PREFILTERED },
    // Model and material sections
    { "sphereMaterialChoice", nullptr, &s.sphereMaterialChoice, nullptr, nullptr, 0.0f,
      (float)(SPHERE_MATERIAL_COUNT - 1) },
    { "baseColor", nullptr, nullptr, nullptr, &s.baseColor, 0.0f, 1.0f },
    { "metallic", &s.metallic, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "roughness", &s.roughness, nullptr, nullptr, nullptr, 0.0f, 1.0f },
    { "smoothCutoutEdges", nullptr, nullptr, &s.smoothCutoutEdges, nullptr, 0.0f, 1.0f },
    // The view mode menu has seven entries
    { "viewMode", nullptr, &s.viewMode, nullptr, nullptr, 0.0f, 6.0f },
    // Light and shadows
    { "lightYaw", &s.lightYaw, nullptr, nullptr, nullptr, -YAW_LIMIT, YAW_LIMIT },
    { "lightPitch", &s.lightPitch, nullptr, nullptr, nullptr, -89.0f, 89.0f },
    { "lightIntensity", &s.lightIntensity, nullptr, nullptr, nullptr, 0.0f, 10.0f },
    { "shadowsOn", nullptr, nullptr, &s.shadowsOn, nullptr, 0.0f, 1.0f },
    { "shadowSoftness", &s.shadowSoftness, nullptr, nullptr, nullptr, 0.0f, 2.0f },
    { "shadowBias", &s.shadowBias, nullptr, nullptr, nullptr, 0.0f, 4.0f },
    // Normal maps (Toon normal maps is already in the saved preset list)
    { "realisticNormalMaps", nullptr, nullptr, &s.realisticNormalMaps, nullptr, 0.0f, 1.0f },
    { "normalStrength", &s.normalStrength, nullptr, nullptr, nullptr, 0.0f, 2.0f },
    // Camera: mode, yaw, pitch, distance and the target's three numbers
    // loadSetups reads the mode itself, because a mode other than 0 or 1 is not valid at all
    { "cameraMode", nullptr, &c.mode, nullptr, nullptr, (float)CAMERA_ORBIT, (float)CAMERA_FLY },
    { "cameraYaw", &c.yaw, nullptr, nullptr, nullptr, -YAW_LIMIT, YAW_LIMIT },
    { "cameraPitch", &c.pitch, nullptr, nullptr, nullptr, -MAX_PITCH, MAX_PITCH },
    { "cameraDistance", &c.distance, nullptr, nullptr, nullptr, MIN_DISTANCE, MAX_DISTANCE },
    { "cameraTarget", nullptr, nullptr, nullptr, &c.target, -CAMERA_TARGET_LIMIT, CAMERA_TARGET_LIMIT },
  };
  fields.insert(fields.end(), more.begin(), more.end());
  return fields;
}


// Whether a text has a line break, a tab or another control character
static bool hasControlCharacter(const std::string& text) {
  for (char c : text) {
    unsigned char u = (unsigned char)c;
    if (u < 0x20 || u == 0x7F) {
      return true;
    }
  }
  return false;
}


// The rest of a line without the spaces around it
static std::string restOfLine(std::istringstream& line) {
  std::string text;
  std::getline(line, text);
  text.erase(0, text.find_first_not_of(' '));
  text.erase(text.find_last_not_of(' ') + 1);
  return text;
}


bool validSetupName(const std::string& name) {
  return validPresetName(name) && !hasControlCharacter(name);
}


// Whether a material name can be written on a material line and found again by it
static bool writableMaterialName(const std::string& name) {
  return !name.empty() && (int)name.size() <= SETUP_NAME_TEXT_MAX && !hasControlCharacter(name);
}


// A setup made from the current values
// The materials stored are those with Own blend or Own outline ticked. Values a material only
// keeps for its next tick are not stored: after loading, the next tick starts from the model-wide
// values again.
ModelSetup makeSetup(const std::string& name, const std::string& model, const Settings& settings,
                     const Camera& camera, const std::vector<std::string>& materialNames,
                     int& leftOut) {
  ModelSetup setup;
  leftOut = 0;
  setup.name = name;
  setup.model = model;
  // The field lists need values they can point into, so the settings and camera get copies
  Settings currentSettings = settings;
  Camera currentCamera = camera;
  copyFields(setupFields(setup.values, setup.camera), setupFields(currentSettings, currentCamera));

  auto found = settings.materialBlends.find(settings.shownModelFile);
  if (!settings.shownModelFile.empty() && found != settings.materialBlends.end()) {
    const std::vector<MaterialBlend>& blends = found->second;
    for (int i = 0; i < (int)blends.size() && i < (int)materialNames.size(); i++) {
      if (!blends[i].own && !blends[i].ownOutline) {
        continue;
      }
      // A name with a line break or a tab, or a very long one, could not be written and found
      // again, and the number alone could point at another material once the model changes, so
      // such a material is left out and counted. A material without any name is kept: its number
      // is all there is to find it by.
      if (!materialNames[i].empty() && !writableMaterialName(materialNames[i])) {
        leftOut++;
        continue;
      }
      SetupMaterial material;
      material.index = i;
      material.name = materialNames[i];
      material.values = blends[i];
      material.values.kept = material.values.own;
      material.values.outlineKept = material.values.ownOutline;
      setup.materials.push_back(material);
    }
  }
  return setup;
}


// Read one number in a range, returns false when it is not a number
static bool readNumberIn(std::istringstream& line, float low, float high, float& value) {
  if (!(line >> value) || !std::isfinite(value)) {
    return false;
  }
  value = std::clamp(value, low, high);
  return true;
}


// Read the rest of a material line (after "material") into a material
// The line has the number, the Own blend tick, the seven weights, the Own outline tick, the
// outline color, the width factor, and then the name as the rest of the line (none for an
// empty name). Returns false when anything is missing or not valid.
static bool readMaterialLine(std::istringstream& line, SetupMaterial& material) {
  // A model with a million materials does not exist, so a larger number is a damaged line
  if (!(line >> material.index) || material.index < 0 || material.index > 1000000) {
    return false;
  }
  MaterialBlend& values = material.values;
  if (!(line >> std::boolalpha >> values.own)) {
    return false;
  }
  for (int i = 0; i < WEIGHT_COUNT; i++) {
    if (!readNumberIn(line, 0.0f, 1.0f, values.weights[i])) {
      return false;
    }
  }
  if (!(line >> std::boolalpha >> values.ownOutline) ||
      !readNumberIn(line, 0.0f, 1.0f, values.outlineColor.r) ||
      !readNumberIn(line, 0.0f, 1.0f, values.outlineColor.g) ||
      !readNumberIn(line, 0.0f, 1.0f, values.outlineColor.b) ||
      !readNumberIn(line, 0.0f, OUTLINE_WIDTH_FACTOR_MAX, values.outlineWidthFactor)) {
    return false;
  }
  values.kept = values.own;
  values.outlineKept = values.ownOutline;
  // One space, then the name exactly as it was (it may start or end with spaces)
  material.name = "";
  int next = line.get();
  if (next == EOF) {
    return true;
  }
  if (next != ' ') {
    return false;
  }
  std::getline(line, material.name);
  return material.name.empty() || writableMaterialName(material.name);
}


// Read one line of the file into text, without the line break; returns false at the end
// tooLong is set when the line is longer than SETUP_LINE_MAX, and the line then counts as the end.
static bool readLine(std::istream& file, std::string& text, bool& tooLong) {
  text.clear();
  int c = file.get();
  if (c == EOF) {
    return false;
  }
  while (c != EOF && c != '\n') {
    if ((int)text.size() == SETUP_LINE_MAX) {
      tooLong = true;
      return false;
    }
    text += (char)c;
    c = file.get();
  }
  return true;
}


// An angle brought into -180 to 180, as the light yaw is when dragging the light
static float wrapAngle(float angle) {
  while (angle > 180.0f) {
    angle -= 360.0f;
  }
  while (angle < -180.0f) {
    angle += 360.0f;
  }
  return angle;
}


// Take empty lines off the end of a setup's text, so they do not pile up with each save
// The text ends with a line break, and its first line is the setup line, which is never empty.
static void trimEmptyLines(std::string& text) {
  while (text.size() >= 2) {
    // Start of the last line
    size_t start = text.rfind('\n', text.size() - 2);
    start = (start == std::string::npos) ? 0 : start + 1;
    std::string last = text.substr(start, text.size() - 1 - start);
    if (last.find_first_not_of(" \t") != std::string::npos) {
      return;
    }
    text.erase(start);
  }
}


// The file has a block for each setup: "setup <name>", "model <name in the model menu>", one line
// per value with its name from setupFields, for example "lightYaw 45", and one line per material,
// for example "material 2 true 0.5 0.5 0.5 0.5 0.5 0.5 0.5 false 0.08 0.06 0.06 1 Leather".
// Empty lines and lines starting with # are skipped. A value that is missing keeps its default.
// A line that can not be read is skipped and counted. Unlike the saved presets, an unknown name
// does not end the setup, so a setup written by a newer version with one more value still loads.
// A setup without a model line is dropped (and counted); of two setups with the same name for
// the same model, the later one is kept.
// Reading stops at the SETUPS_MAX + 1st setup or at a line longer than SETUP_LINE_MAX; tooLarge
// then says so, and the setups read up to there are returned.
std::vector<ModelSetup> loadSetups(const std::string& path, std::string& message, bool& tooLarge) {
  std::vector<ModelSetup> setups;
  message = "";
  tooLarge = false;
  // Binary mode, because in text mode Windows stops reading at a Ctrl+Z byte
  std::ifstream file(readableFile(path), std::ios::binary);
  if (!file) {
    return setups;
  }

  int badLines = 0;
  // Index of the setup the lines belong to, -1 when there is none
  int current = -1;
  bool firstLine = true;
  std::string text;
  while (readLine(file, text, tooLarge)) {
    // Some editors put a byte order mark (EF BB BF) at the start of a UTF-8 file
    if (firstLine && text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
      text.erase(0, 3);
    }
    firstLine = false;
    // A file edited on Windows ends each line with a carriage return
    if (!text.empty() && text.back() == '\r') {
      text.pop_back();
    }
    std::istringstream line(text);
    std::string key;
    bool hasKey = (line >> key) && key[0] != '#';

    if (hasKey && key == "setup") {
      if (current != -1) {
        trimEmptyLines(setups[current].fileText);
      }
      current = -1;
      std::string name = restOfLine(line);
      if (!validSetupName(name)) {
        badLines++;
        continue;
      }
      if ((int)setups.size() == SETUPS_MAX) {
        tooLarge = true;
        break;
      }
      setups.push_back(ModelSetup());
      current = (int)setups.size() - 1;
      setups[current].name = name;
    }

    // Every line of a setup is kept as it was, to be written back unchanged
    if (current != -1) {
      setups[current].fileText += text + "\n";
    }
    if (!hasKey || key == "setup") {
      continue;
    }
    if (current == -1) {
      badLines++;
      continue;
    }

    ModelSetup& setup = setups[current];
    if (key == "model") {
      std::string model = restOfLine(line);
      if (model.empty() || (int)model.size() > SETUP_NAME_TEXT_MAX || hasControlCharacter(model)) {
        badLines++;
      } else {
        setup.model = model;
      }
    } else if (key == "cameraMode") {
      // Only orbit (0) and fly (1) are modes; anything else is a damaged line
      int mode = 0;
      std::string rest;
      if ((line >> mode) && !(line >> rest) && (mode == CAMERA_ORBIT || mode == CAMERA_FLY)) {
        setup.camera.mode = mode;
      } else {
        badLines++;
      }
    } else if (key == "material") {
      SetupMaterial material;
      if (readMaterialLine(line, material)) {
        setup.materials.push_back(material);
      } else {
        badLines++;
      }
    } else {
      bool read = false;
      for (const PresetField& field : setupFields(setup.values, setup.camera)) {
        if (key == field.key) {
          read = readField(line, field);
        }
      }
      // An unknown name or a value that is not valid; the setup goes on either way
      if (!read) {
        badLines++;
      }
    }
  }
  if (current != -1) {
    trimEmptyLines(setups[current].fileText);
  }

  // Drop setups without a model and the earlier one of two with the same name and model
  std::vector<ModelSetup> kept;
  for (int i = 0; i < (int)setups.size(); i++) {
    setups[i].values.lightYaw = wrapAngle(setups[i].values.lightYaw);
    if (setups[i].model.empty()) {
      badLines++;
      continue;
    }
    bool laterOne = false;
    for (int j = i + 1; j < (int)setups.size(); j++) {
      if (setups[j].name == setups[i].name && setups[j].model == setups[i].model) {
        laterOne = true;
      }
    }
    if (!laterOne) {
      kept.push_back(setups[i]);
    }
  }

  std::string fileName = std::filesystem::path(path).filename().string();
  if (badLines > 0) {
    message = "Skipped " + std::to_string(badLines) + " line(s) of " + fileName +
              " that could not be read";
  }
  if (tooLarge) {
    if (!message.empty()) {
      message += "\n";
    }
    message += fileName + " is too large (over " + std::to_string(SETUPS_MAX) +
               " setups or a line over " + std::to_string(SETUP_LINE_MAX) +
               " bytes), so only its start was read";
  }
  return kept;
}


// Writes every setup in the format loadSetups reads
// A setup read from the file is written back as it was; one saved in this run is written from
// its values. The list goes to a temporary file first, as with the saved presets.
bool writeSetups(const std::string& path, const std::vector<ModelSetup>& setups) {
  std::string tempPath = path + ".tmp";
  std::ofstream file(tempPath);
  if (!file) {
    return false;
  }
  file << "# Saved setups of the viewer, written by the Save setup button\n";
  file << "# \"setup <name>\" starts a setup, \"model <name>\" is the model it is for, then each line\n";
  file << "# is a value, and each material line is: number, Own blend, seven weights, Own outline,\n";
  file << "# outline color, width factor, name\n";
  for (const ModelSetup& setup : setups) {
    file << "\n";
    if (!setup.fileText.empty()) {
      file << setup.fileText;
      continue;
    }
    file << "setup " << setup.name << "\n";
    file << "model " << setup.model << "\n";
    // The field list needs values it can point into, so it gets copies
    Settings values = setup.values;
    Camera camera = setup.camera;
    for (const PresetField& field : setupFields(values, camera)) {
      writeField(file, field);
    }
    for (const SetupMaterial& material : setup.materials) {
      const MaterialBlend& v = material.values;
      file << "material " << material.index << " " << (v.own ? "true" : "false");
      for (int i = 0; i < WEIGHT_COUNT; i++) {
        file << " " << numberText(v.weights[i]);
      }
      file << " " << (v.ownOutline ? "true" : "false") << " " << numberText(v.outlineColor.r) << " "
           << numberText(v.outlineColor.g) << " " << numberText(v.outlineColor.b) << " "
           << numberText(v.outlineWidthFactor);
      if (!material.name.empty()) {
        file << " " << material.name;
      }
      file << "\n";
    }
  }
  return replaceWithTempFile(file, tempPath, path);
}


// Which material of the shown model a material of the setup is, or -1 when there is none
// First by name, when exactly one material of the model has it; else by number, when the
// material with that number has the same name. A material stored without a name is found by its
// number only.
static int findMaterial(const SetupMaterial& material, const std::vector<std::string>& materialNames) {
  int count = (int)materialNames.size();
  if (material.name.empty()) {
    return material.index < count ? material.index : -1;
  }
  int found = -1;
  int times = 0;
  for (int i = 0; i < count; i++) {
    if (materialNames[i] == material.name) {
      found = i;
      times++;
    }
  }
  if (times == 1) {
    return found;
  }
  if (material.index < count && materialNames[material.index] == material.name) {
    return material.index;
  }
  return -1;
}


int applySetup(const ModelSetup& setup, Settings& settings, Camera& camera,
               const std::vector<std::string>& materialNames) {
  // The field lists need values they can point into, so the setup's values get copies
  // The camera numbers are set as they are (not through setCameraMode, which would turn the
  // camera toward the center), and the fly speed stays as it is.
  Settings values = setup.values;
  Camera stored = setup.camera;
  copyFields(setupFields(settings, camera), setupFields(values, stored));

  // The sphere and the sphere grid have no materials, so every material line is not found
  if (settings.shownModelFile.empty()) {
    return (int)setup.materials.size();
  }
  std::vector<MaterialBlend>& blends = settings.materialBlends[settings.shownModelFile];
  blends.resize(materialNames.size());
  for (MaterialBlend& blend : blends) {
    blend.own = false;
    blend.kept = false;
    blend.ownOutline = false;
    blend.outlineKept = false;
  }
  // A material that two lines of the setup point at takes the first one; the second counts as
  // not found
  std::vector<bool> filled(blends.size(), false);
  int notFound = 0;
  for (const SetupMaterial& material : setup.materials) {
    int index = findMaterial(material, materialNames);
    if (index == -1 || filled[index]) {
      notFound++;
    } else {
      blends[index] = material.values;
      filled[index] = true;
    }
  }
  return notFound;
}

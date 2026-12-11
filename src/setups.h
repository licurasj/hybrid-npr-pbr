#pragma once

#include <string>
#include <vector>

#include "camera.h"
#include "settings.h"

// Model setups: everything needed to show one model file in a prepared way, in one click
// A setup belongs to one model, found by its name in the model menu, never by a full path
// It holds every value a saved preset holds, plus the sky, light, shadows, view, camera and the
// own values of each material; not the debug view, shadow map size, grid, ground, axes or fly speed

// One material of a setup: its number in the model file, its name, and its own values
// The name is empty only when the material has no name; such a material is found by its number.
struct SetupMaterial {
  int index = 0;
  std::string name;
  MaterialBlend values;
};

struct ModelSetup {
  std::string name;
  // Name of the model in the model menu
  std::string model;
  // The stored values; everything a setup does not hold stays at the defaults here
  Settings values;
  // The stored view: mode, yaw, pitch, distance and target (the fly speed is not used)
  Camera camera;
  std::vector<SetupMaterial> materials;
  // The lines of this setup as they were in the file, empty for a setup saved in this run
  // They are written back unchanged, so saving never changes the setups of other models, not
  // even lines this program does not know (from a newer version, for example).
  std::string fileText;
};

// The most setups a file may hold; reading stops after this many, and Save adds no more
const int SETUPS_MAX = 1000;

// Whether a name can be used for a setup: the same rule as saved presets (1 to 32 bytes, no
// "##"), and no line breaks or other control characters
bool validSetupName(const std::string& name);

// A setup with this name for this model, made from the current settings, camera and materials
// A material whose name can not be written is left out, and leftOut says how many were
ModelSetup makeSetup(const std::string& name, const std::string& model, const Settings& settings,
                     const Camera& camera, const std::vector<std::string>& materialNames,
                     int& leftOut);

// Read the setups from a file
// A missing file gives an empty list; lines that can not be read are skipped and counted in message
// A file with more than SETUPS_MAX setups or a line over 4096 bytes is read only up to there;
// tooLarge is then true, and such a file must not be written back
std::vector<ModelSetup> loadSetups(const std::string& path, std::string& message, bool& tooLarge);

// Write the whole list to the file, returns false when the file can not be written
// The old file is only replaced once the new one is complete.
bool writeSetups(const std::string& path, const std::vector<ModelSetup>& setups);

// Copy a setup into the settings and the camera; the shown model stays as it is
// Materials the setup names get its values, every other one goes back to the model-wide values
// Returns how many materials of the setup were not found in the shown model
int applySetup(const ModelSetup& setup, Settings& settings, Camera& camera,
               const std::vector<std::string>& materialNames);

#pragma once

#include <string>
#include <vector>

#include "camera.h"
#include "settings.h"

// Model setups: everything needed to show one model file in a prepared way, in one click
// A setup belongs to one model, found by its name in the model menu (the file name with its
// extension, or "Sphere" and "Sphere grid"), never by a full path. It holds every value a saved
// preset holds, the tone curve, exposure, the sky, the sphere material, Smooth cut-out edges, the
// view mode, the light, the shadows, Realistic normal maps, Normal strength, the camera and the
// values of each material that has its own blend or its own outline.
// Not part of a setup: the debug view, the shadow map size, grid, ground and axes, the fly speed
// and which material is picked in the Materials list.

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

// A setup with this name for this model, made from the current settings, camera and the
// materials of the shown model file (materialNames is empty for the sphere and the sphere grid)
// A material whose name has a line break, a tab or more than 255 bytes is left out, and leftOut
// says how many were.
ModelSetup makeSetup(const std::string& name, const std::string& model, const Settings& settings,
                     const Camera& camera, const std::vector<std::string>& materialNames,
                     int& leftOut);

// Read the setups from a file
// A missing file gives an empty list (or the "<path>.old" copy, see readableFile in presets.h).
// Lines that can not be read are skipped, and message then says how many; otherwise message is
// left empty. Numbers are kept in the panel's slider ranges and a value that is missing keeps its
// default. A file with more than 1000 setups or a line over 4096 bytes is read only up to there;
// tooLarge is then true and message says so, and such a file must not be written back.
std::vector<ModelSetup> loadSetups(const std::string& path, std::string& message, bool& tooLarge);

// Write the whole list to the file, returns false when the file can not be written
// The old file is only replaced once the new one is complete.
bool writeSetups(const std::string& path, const std::vector<ModelSetup>& setups);

// Copy a setup into the settings and the camera; the shown model stays as it is
// The materials of the shown model file that the setup names get its values, every other one
// goes back to the model-wide sliders and the common outline. Returns how many materials of the
// setup were not found in the shown model.
int applySetup(const ModelSetup& setup, Settings& settings, Camera& camera,
               const std::vector<std::string>& materialNames);

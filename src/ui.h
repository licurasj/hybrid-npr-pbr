#pragma once

#include <string>
#include <vector>

#include "camera.h"
#include "model.h"
#include "settings.h"

struct GLFWwindow;

// Size factor of the main monitor, for example 2 on a Windows screen set to 200 percent
// It is always 1 on a Mac, which scales windows by itself.
float getMonitorScale();

// Size factor used for the panel and the other sizes on screen
float getUiScale();

// Width of the control panel on the right side of the window, in window units
float getPanelWidth();

// Set up Dear ImGui for this window, scaled for the monitor
void setupUi(GLFWwindow* window, float monitorScale);

// Read the saved presets from this file, which the Save current button also writes
void loadSavedPresetList(const std::string& path);

// Read the model setups: the ready-made ones (only ever read) and the saved ones, whose file the
// Save setup button also writes
void loadSetupLists(const std::string& readyMadePath, const std::string& savedPath);

// Build the control panel for this frame, with the camera for its Camera section, resets and setups
// The model menu shows the model names, with a message under it saying why a model did not load
// fileModel is the shown model file, whose materials the list shows, or nullptr for sphere and grid
void buildUi(Settings& settings, Camera& camera, const std::vector<std::string>& modelNames,
             const std::string& modelMessage, const Model* fileModel);

// Draw the control panel on top of the scene
void drawUi();

// Tell the camera code whether the panel is using the mouse (over it, or dragging in it)
bool uiWantsMouse();

// Tell the key handling whether a text field in the panel is being typed into
bool uiWantsKeyboard();

// Tell the fly keys whether the panel uses the keyboard (a slider is dragged or a field typed into)
bool uiHasKeyboard();

// Clean up Dear ImGui at the end
void shutdownUi();

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "camera.h"
#include "color.h"
#include "environment.h"
#include "framebuffer.h"
#include "mesh.h"
#include "model.h"
#include "renderer.h"
#include "settings.h"
#include "shader.h"
#include "texture.h"
#include "ui.h"


// Window size when it is not maximized
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 800;

// Least room left for the scene next to the panel, before scaling for the monitor
// The panel has a fixed width, so a narrower window would cut it off on the left. 150 is our own
// pick: three strips of about 50 each, where the strip labels already hide themselves.
const float MIN_SCENE_WIDTH = 150.0f;

// Least window height, before scaling for the monitor
// The panel scrolls, so this only keeps a few rows in view. Also our own pick. GLFW on Windows uses
// a minimum size only when both the width and the height are given.
const float MIN_WINDOW_HEIGHT = 200.0f;

// Values changed by the control panel
Settings settings;

// The camera, in orbit or fly mode
Camera camera;

// Shader folder that CMake passes in as SHADER_DIR
// On another computer that folder does not exist, so main switches to the shaders folder next to the program.
std::string shaderFolder = SHADER_DIR;

// Asset folder that CMake passes in as ASSET_DIR, with the same fallback as the shaders
std::string assetFolder = ASSET_DIR;

// The fragment shader is joined from these files in this order
std::vector<std::string> fragmentFiles = { "common.glsl", "environment.glsl", "pbr_terms.glsl", "npr_terms.glsl",
                                           "hybrid_main.glsl" };

// The sky's fragment shader is joined the same way, so it reads the environment like the model does
std::vector<std::string> skyFragmentFiles = { "environment.glsl", "skybox.frag" };

// Environment images in assets/environments, in the same order as the environment menu in the panel
// All five are from Poly Haven, see assets/CREDITS.md.
const int ENVIRONMENT_COUNT = 5;
const char* ENVIRONMENT_FILES[ENVIRONMENT_COUNT] = {
  "kloofendal_48d_partly_cloudy_puresky_2k.hdr",
  "overcast_soil_puresky_2k.hdr",
  "studio_small_03_2k.hdr",
  "brown_photostudio_02_2k.hdr",
  "belfast_sunset_puresky_2k.hdr",
};

// A texture set for the sphere: its folder in assets/materials, how many times it repeats around
// the sphere (U) and from pole to pole (V), and its metallic value
// U goes around a full circle and V only half of one, so U repeats twice as often as V and the
// tiles are about square at the equator (they get narrower toward the poles). Whole numbers leave
// no seam where the texture wraps around. The repeats are picked by eye so each texture looks
// about the right size on the sphere.
// The metallic value multiplies the blue channel of arm.jpg. It is 0 for the materials that are
// not metal, because JPEG compression leaks a little of the other channels into blue there.
struct SphereMaterialSet {
  const char* folder;
  glm::vec2 repeat;
  float metallic;
};

// In the same order as SPHERE_MATERIAL_NAMES in settings.h; Plain has no folder
// All seven sets are from Poly Haven or ambientCG, see assets/CREDITS.md.
const SphereMaterialSet SPHERE_MATERIAL_SETS[SPHERE_MATERIAL_COUNT] = {
  { "", glm::vec2(1.0f, 1.0f), 0.0f },        // Plain
  { "cloth", glm::vec2(12.0f, 6.0f), 0.0f },
  { "leather", glm::vec2(6.0f, 3.0f), 0.0f },
  { "metal", glm::vec2(4.0f, 2.0f), 1.0f },
  { "stone", glm::vec2(4.0f, 2.0f), 0.0f },
  { "wood", glm::vec2(6.0f, 3.0f), 0.0f },
  { "velvet", glm::vec2(8.0f, 4.0f), 0.0f },
  { "gold", glm::vec2(2.0f, 1.0f), 1.0f },
};

// The three textures of one set, 0 until the set is first picked
// arm.jpg holds ambient occlusion in red, roughness in green and metallic in blue, the same
// layout as glTF, so it serves as both the occlusion and the metallic-roughness texture.
struct SphereTextures {
  GLuint baseColor = 0;
  GLuint normal = 0;
  GLuint arm = 0;
};


// Function declarations

// Mouse input
// Camera and light from mouse drags and the wheel
void handleMouse(GLFWwindow* window);
// Called by GLFW when the mouse wheel turns
void scrollCallback(GLFWwindow* window, double xOffset, double yOffset);

// Keyboard input
// Fly mode movement with W A S D, E and Q for this many seconds
void handleFlyKeys(GLFWwindow* window, float seconds);

// Shaders
// Build the shader programs again and keep the old one of each that fails
void reloadShaders(GLuint& program, GLuint& skyProgram, GLuint& lineProgram, GLuint& toneMapProgram,
                   GLuint& depthProgram, GLuint& outlineProgram, EnvironmentMap& environment,
                   GLuint& brdfLookupTable, GLuint emptyVertexArray);

// Textures
// Load an environment image, or a plain gray environment if the file cannot be read
EnvironmentMap loadEnvironment(const std::string& path);
// Load the three textures of a sphere material set, or none if one of them cannot be read
SphereTextures loadSphereTextures(const std::string& folder);
// Free the three textures of a set
void deleteSphereTextures(SphereTextures& textures);

// Models
// The sphere as a model with one part, drawn with white textures and the panel's material
Model createSphereModel();
// 7 x 7 spheres with metallic growing upward and roughness growing to the right
Model createSphereGridModel();
// The gray ground plane under the grid, as a model with one part
Model createGroundModel();
// Paths of the model files in a folder, sorted by name
std::vector<std::string> findModelFiles(const std::string& folder);


// Mouse input

// Last cursor position, to work out how far the mouse moved
double lastMouseX = 0.0;
double lastMouseY = 0.0;

// Mouse wheel turns since the last frame
float scrollAmount = 0.0f;

// How fast the right mouse button turns the light, in degrees per pixel
const float LIGHT_SPEED = 0.3f;

// Left drag orbits the camera (fly mode: looks around), the wheel zooms (fly mode: moves
// forward and back) and right drag turns the light
void handleMouse(GLFWwindow* window) {
  double x, y;
  glfwGetCursorPos(window, &x, &y);
  float dx = (float)(x - lastMouseX);
  float dy = (float)(y - lastMouseY);
  lastMouseX = x;
  lastMouseY = y;
  float scroll = scrollAmount;
  scrollAmount = 0.0f;

  // The panel gets the mouse when the cursor is over it
  if (uiWantsMouse()) {
    return;
  }

  if (camera.mode == CAMERA_FLY) {
    flyWheelCamera(camera, scroll);
  } else {
    zoomCamera(camera, scroll);
  }

  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
    if (camera.mode == CAMERA_FLY) {
      lookAroundCamera(camera, dx, dy);
    } else {
      orbitCamera(camera, dx, dy);
    }
  }

  // Yaw wraps around and pitch stops short of straight up or down
  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
    settings.lightYaw += dx * LIGHT_SPEED;
    // A fast drag can move it by more than a whole turn in one frame
    while (settings.lightYaw > 180.0f) {
      settings.lightYaw -= 360.0f;
    }
    while (settings.lightYaw < -180.0f) {
      settings.lightYaw += 360.0f;
    }
    settings.lightPitch = glm::clamp(settings.lightPitch - dy * LIGHT_SPEED, -89.0f, 89.0f);
  }
}

// Remember how far the mouse wheel turned
// The zoom happens in handleMouse, once the panel has said whether it has the mouse.
void scrollCallback(GLFWwindow* window, double xOffset, double yOffset) {
  scrollAmount += (float)yOffset;
}


// Keyboard input

// W A S D move forward, left, back and right along the view, E moves up and Q down
// The keys are read by where they are on the keyboard, so other layouts work the same.
void handleFlyKeys(GLFWwindow* window, float seconds) {
  float right = 0.0f;
  float up = 0.0f;
  float forward = 0.0f;
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
    forward += 1.0f;
  }
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
    forward -= 1.0f;
  }
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
    right += 1.0f;
  }
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
    right -= 1.0f;
  }
  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
    up += 1.0f;
  }
  if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
    up -= 1.0f;
  }
  flyCamera(camera, right, up, forward, seconds);
}


// Shaders

// Build the shaders again from the files
// If the new version has an error, the old program stays in use.
// The sphere shader, the sky shader, the line shader, the tone mapping shader, the shadow
// depth shader and the outline shader are checked one by one.
// The environment lighting maps and the lookup table are drawn by shaders too, so they are built
// again from the new files; if one of those shaders has an error, the old maps stay.
void reloadShaders(GLuint& program, GLuint& skyProgram, GLuint& lineProgram, GLuint& toneMapProgram,
                   GLuint& depthProgram, GLuint& outlineProgram, EnvironmentMap& environment,
                   GLuint& brdfLookupTable, GLuint emptyVertexArray) {
  GLuint newProgram = loadShaderProgram(shaderFolder, "mesh.vert", fragmentFiles);
  if (newProgram == 0) {
    std::printf("Keeping the old shaders\n");
  } else {
    glDeleteProgram(program);
    program = newProgram;
    std::printf("Shaders reloaded\n");
  }

  GLuint newSkyProgram = loadShaderProgram(shaderFolder, "skybox.vert", skyFragmentFiles);
  if (newSkyProgram == 0) {
    std::printf("Keeping the old sky shaders\n");
  } else {
    glDeleteProgram(skyProgram);
    skyProgram = newSkyProgram;
    std::printf("Sky shaders reloaded\n");
  }

  GLuint newLineProgram = loadShaderPair(shaderFolder, "line.vert", "line.frag");
  if (newLineProgram == 0) {
    std::printf("Keeping the old line shaders\n");
  } else {
    glDeleteProgram(lineProgram);
    lineProgram = newLineProgram;
    std::printf("Line shaders reloaded\n");
  }

  GLuint newToneMapProgram = loadShaderPair(shaderFolder, "fullscreen.vert", "tonemap.frag");
  if (newToneMapProgram == 0) {
    std::printf("Keeping the old tone mapping shaders\n");
  } else {
    glDeleteProgram(toneMapProgram);
    toneMapProgram = newToneMapProgram;
    std::printf("Tone mapping shaders reloaded\n");
  }

  GLuint newDepthProgram = loadShaderPair(shaderFolder, "shadow_depth.vert", "shadow_depth.frag");
  if (newDepthProgram == 0) {
    std::printf("Keeping the old shadow depth shaders\n");
  } else {
    glDeleteProgram(depthProgram);
    depthProgram = newDepthProgram;
    std::printf("Shadow depth shaders reloaded\n");
  }

  GLuint newOutlineProgram = loadShaderPair(shaderFolder, "outline.vert", "outline.frag");
  if (newOutlineProgram == 0) {
    std::printf("Keeping the old outline shaders\n");
  } else {
    glDeleteProgram(outlineProgram);
    outlineProgram = newOutlineProgram;
    std::printf("Outline shaders reloaded\n");
  }

  // The maps need an environment image to start from, which the first frame loads
  if (environment.cubemap != 0) {
    buildEnvironmentLighting(environment, shaderFolder, emptyVertexArray);
  }

  GLuint newLookupTable = createBrdfLookupTable(shaderFolder, emptyVertexArray);
  if (newLookupTable == 0) {
    std::printf("Keeping the old BRDF lookup table\n");
  } else {
    glDeleteTextures(1, &brdfLookupTable);
    brdfLookupTable = newLookupTable;
  }
}


// Textures

// Load an environment image as a cubemap
// A missing or broken file leaves a plain gray environment, so the model is still lit a little.
EnvironmentMap loadEnvironment(const std::string& path) {
  EnvironmentMap environment = loadEnvironmentMap(path, ENVIRONMENT_FACE_SIZE);
  if (environment.cubemap == 0) {
    std::printf("The environment is plain gray instead\n");
    environment = createPlainEnvironmentMap(0.2f);
  }
  return environment;
}

// Load the three textures of a sphere material set
// The base color holds colors, so it is stored as sRGB. The normal map and arm.jpg hold data and
// are read as they are, like the textures of a model file.
// If one image cannot be read, the others are freed again and all three ids stay 0.
SphereTextures loadSphereTextures(const std::string& folder) {
  TextureSettings colorSettings;
  colorSettings.srgb = true;
  TextureSettings dataSettings;

  SphereTextures textures;
  textures.baseColor = loadTextureFile(folder + "/base_color.jpg", colorSettings);
  textures.normal = loadTextureFile(folder + "/normal.jpg", dataSettings);
  textures.arm = loadTextureFile(folder + "/arm.jpg", dataSettings);
  if (textures.baseColor == 0 || textures.normal == 0 || textures.arm == 0) {
    deleteSphereTextures(textures);
  }
  return textures;
}

// Free the three textures of a set
// Deleting texture 0 is ignored by OpenGL, so a set that was never loaded is fine too.
void deleteSphereTextures(SphereTextures& textures) {
  glDeleteTextures(1, &textures.baseColor);
  glDeleteTextures(1, &textures.normal);
  glDeleteTextures(1, &textures.arm);
  textures = SphereTextures();
}


// Models

// The sphere as a model with one part
// White 1 x 1 textures make the shader use the factors as they are,
// and the main loop copies the panel's base color, metallic and roughness into them.
Model createSphereModel() {
  Model sphere;
  GLuint white = createWhiteTexture();
  sphere.textures.push_back(white);

  ModelPart part;
  part.mesh = createSphere(64, 128);
  part.material.baseColorTexture.id = white;
  part.material.metallicRoughnessTexture.id = white;
  part.material.occlusionTexture.id = white;
  part.material.emissiveTexture.id = white;
  sphere.parts.push_back(part);

  // A sphere with radius 1 around the origin
  sphere.boundsMin = glm::vec3(-1.0f);
  sphere.boundsMax = glm::vec3(1.0f);
  return sphere;
}


// Number of spheres along each side of the sphere grid
const int GRID_COUNT = 7;

// Distance between the centers of two neighbouring spheres in the grid, for spheres of radius 1
const float GRID_SPACING = 2.5f;

// 7 x 7 spheres in a wall facing the camera, like the sphere grid on the LearnOpenGL PBR pages
// Metallic goes from 0 in the bottom row to 1 in the top row and roughness from 0 in the left
// column to 1 in the right column. Every sphere is its own part with its own material,
// and the main loop copies the panel's base color into all of them.
Model createSphereGridModel() {
  Model grid;
  GLuint white = createWhiteTexture();
  grid.textures.push_back(white);

  // The middle sphere sits at the origin
  float half = (GRID_COUNT - 1) * 0.5f;
  for (int row = 0; row < GRID_COUNT; row++) {
    for (int column = 0; column < GRID_COUNT; column++) {
      glm::vec3 center((column - half) * GRID_SPACING, (row - half) * GRID_SPACING, 0.0f);

      ModelPart part;
      part.mesh = createSphere(32, 64, center, 1.0f);
      part.material.baseColorTexture.id = white;
      part.material.metallicRoughnessTexture.id = white;
      part.material.occlusionTexture.id = white;
      part.material.emissiveTexture.id = white;
      part.material.metallicFactor = (float)row / (GRID_COUNT - 1);
      part.material.roughnessFactor = (float)column / (GRID_COUNT - 1);
      grid.parts.push_back(part);
    }
  }

  // The box around the outer spheres, which have radius 1
  float edge = half * GRID_SPACING + 1.0f;
  grid.boundsMin = glm::vec3(-edge, -edge, -1.0f);
  grid.boundsMax = glm::vec3(edge, edge, 1.0f);
  return grid;
}


// The ground plane, as big as the floor grid and just under it
// It is a model with one part so it is drawn and lit like any other, with white textures and
// a mid gray, fully rough, non-metal material (our own pick, so the shadow reads clearly).
// It is single-sided, so from below the ground is not drawn and the model can be seen.
Model createGroundModel() {
  Model ground;
  GLuint white = createWhiteTexture();
  ground.textures.push_back(white);

  ModelPart part;
  part.mesh = createPlane(GROUND_HALF_SIZE, FLOOR_HEIGHT - GROUND_GAP);
  part.material.baseColorTexture.id = white;
  part.material.metallicRoughnessTexture.id = white;
  part.material.occlusionTexture.id = white;
  part.material.emissiveTexture.id = white;
  // Mid gray picked by eye, so it is turned into a linear value like the panel colors
  part.material.baseColorFactor = glm::vec4(srgbToLinear(glm::vec3(0.5f)), 1.0f);
  part.material.metallicFactor = 0.0f;
  part.material.roughnessFactor = 1.0f;
  part.material.doubleSided = false;
  ground.parts.push_back(part);

  ground.boundsMin = glm::vec3(-GROUND_HALF_SIZE, FLOOR_HEIGHT - GROUND_GAP, -GROUND_HALF_SIZE);
  ground.boundsMax = glm::vec3(GROUND_HALF_SIZE, FLOOR_HEIGHT - GROUND_GAP, GROUND_HALF_SIZE);
  return ground;
}


// Paths of the glTF, GLB, OBJ and FBX files in a folder, sorted by name
// A missing folder gives an empty list. Entries that cannot be read are skipped.
std::vector<std::string> findModelFiles(const std::string& folder) {
  std::vector<std::string> paths;
  std::error_code error;
  std::filesystem::directory_iterator it(folder, error);
  std::filesystem::directory_iterator end;
  // With an error code the calls report problems there instead of throwing
  for (; !error && it != end; it.increment(error)) {
    if (!it->is_regular_file(error)) {
      continue;
    }
    // Lower case the extension, so ".GLB" counts too
    // tolower needs a value that fits in unsigned char, so each character is converted first.
    std::string extension = it->path().extension().string();
    for (char& c : extension) {
      c = (char)std::tolower((unsigned char)c);
    }
    if (extension == ".gltf" || extension == ".glb" || extension == ".obj" || extension == ".fbx") {
      paths.push_back(it->path().generic_string());
    }
  }
  std::sort(paths.begin(), paths.end());
  return paths;
}


// Open the window, load everything once and run the frame loop
// A model file can be named on the command line, for example: viewer model.glb
int main(int argc, char** argv) {
  // Start GLFW
  if (!glfwInit()) {
    std::printf("Could not start GLFW\n");
    return 1;
  }

  // Ask for an OpenGL 4.1 core context
  // 4.1 is the newest version a Mac supports, and the Mac also needs forward compatibility.
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

  // Open as a normal maximized window so the scene gets most of the screen
  glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);

  // Four samples per pixel in the window too, which smooth the edges of the panel's arrows
  // The scene gets its own samples in the HDR target.
  glfwWindowHint(GLFW_SAMPLES, 4);

  // Scale the window and the panel for high resolution screens
  float monitorScale = getMonitorScale();
  int startWidth = (int)(WINDOW_WIDTH * monitorScale);
  int startHeight = (int)(WINDOW_HEIGHT * monitorScale);
  GLFWwindow* window = glfwCreateWindow(startWidth, startHeight, "Viewer", nullptr, nullptr);
  if (window == nullptr) {
    std::printf("Could not open a window with OpenGL 4.1\n");
    glfwTerminate();
    return 1;
  }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);

  // Load the OpenGL functions
  if (!gladLoadGL(glfwGetProcAddress)) {
    std::printf("Could not load OpenGL\n");
    glfwTerminate();
    return 1;
  }

  // Show the OpenGL version in the title
  std::string title = std::string("Viewer - OpenGL ") + (const char*)glGetString(GL_VERSION);
  glfwSetWindowTitle(window, title.c_str());
  std::printf("%s\n", title.c_str());

  // Our scroll callback goes in before the panel
  // so the panel passes wheel events on to it.
  glfwSetScrollCallback(window, scrollCallback);
  setupUi(window, monitorScale);

  // The window may not get narrower than the panel plus some scene
  int minWidth = (int)(getPanelWidth() + MIN_SCENE_WIDTH * monitorScale);
  int minHeight = (int)(MIN_WINDOW_HEIGHT * monitorScale);
  glfwSetWindowSizeLimits(window, minWidth, minHeight, GLFW_DONT_CARE, GLFW_DONT_CARE);
  glfwGetCursorPos(window, &lastMouseX, &lastMouseY);

  // Use the shaders folder in the current folder when the source folder is not on this computer
  if (!std::ifstream(shaderFolder + "mesh.vert")) {
    shaderFolder = "shaders/";
  }

  // The saved presets are kept in a text file in the folder that holds the shaders folder
  loadSavedPresetList(shaderFolder + "../saved-presets.txt");

  // Load the shaders
  GLuint program = loadShaderProgram(shaderFolder, "mesh.vert", fragmentFiles);
  GLuint lineProgram = loadShaderPair(shaderFolder, "line.vert", "line.frag");
  GLuint toneMapProgram = loadShaderPair(shaderFolder, "fullscreen.vert", "tonemap.frag");
  GLuint skyProgram = loadShaderProgram(shaderFolder, "skybox.vert", skyFragmentFiles);
  GLuint depthProgram = loadShaderPair(shaderFolder, "shadow_depth.vert", "shadow_depth.frag");
  GLuint outlineProgram = loadShaderPair(shaderFolder, "outline.vert", "outline.frag");
  if (program == 0 || lineProgram == 0 || toneMapProgram == 0 || skyProgram == 0 || depthProgram == 0 ||
      outlineProgram == 0) {
    std::printf("Could not load the shaders, stopping\n");
    shutdownUi();
    glfwTerminate();
    return 1;
  }
  bool reloadKeyWasDown = false;
  bool flyKeyWasDown = false;

  // Use the assets folder in the current folder when the source folder is not on this computer
  if (!std::filesystem::is_directory(assetFolder)) {
    assetFolder = "assets/";
  }

  // The ready-made setups come with the assets, the saved ones sit next to the saved presets
  loadSetupLists(assetFolder + "ready-made-setups.txt", shaderFolder + "../saved-setups.txt");

  // The model menu: the sphere and the sphere grid first, then the files in assets/models
  // modelPaths has the file of each menu entry, and an empty path for the two built in ones.
  // A file entry with an empty path (an empty command line argument) fails to load like any
  // other missing file.
  std::vector<std::string> modelNames = { "Sphere", "Sphere grid" };
  std::vector<std::string> modelPaths = { "", "" };
  for (const std::string& path : findModelFiles(assetFolder + "models")) {
    modelNames.push_back(std::filesystem::path(path).filename().string());
    modelPaths.push_back(path);
  }

  // A model file from the command line is added at the end of the menu and shown first
  if (argc > 1) {
    modelNames.push_back(std::filesystem::path(argv[1]).filename().string());
    modelPaths.push_back(argv[1]);
    settings.modelChoice = (int)modelPaths.size() - 1;
  }

  // The sphere and the sphere grid stay loaded the whole time, a model file only while it is shown
  Model sphere = createSphereModel();
  Model sphereGrid = createSphereGridModel();
  Model ground = createGroundModel();
  Model fileModel;
  int shownChoice = 0;

  // The texture sets for the sphere, each loaded the first time it is picked and kept until the end
  SphereTextures sphereTextures[SPHERE_MATERIAL_COUNT];
  int shownMaterial = SPHERE_MATERIAL_PLAIN;

  // Why the last model did not load, shown in the panel
  std::string modelMessage;

  // The environment picked in the panel, loaded in the frame loop like the model
  // shownEnvironment starts at -1, which is no menu entry, so the first frame loads one.
  EnvironmentMap environment;
  int shownEnvironment = -1;

  // The cube the sky is drawn on
  Mesh skyCube = createCube();

  // A 20 by 20 floor grid, which every model rests on
  LineMesh grid = createGrid(20, FLOOR_HEIGHT);

  // Axes for the small indicator in the corner of each view
  LineMesh axes = createAxes(AXIS_LENGTH);

  // The HDR target the scene is drawn into, made for the size the window has now
  // Four samples per pixel are asked for, which smooth the jagged edges of the model.
  int startFramebufferWidth, startFramebufferHeight;
  glfwGetFramebufferSize(window, &startFramebufferWidth, &startFramebufferHeight);
  HdrTarget hdrTarget;
  if (!createHdrTarget(hdrTarget, std::max(startFramebufferWidth, 1), std::max(startFramebufferHeight, 1))) {
    std::printf("Could not make the HDR target, stopping\n");
    shutdownUi();
    glfwTerminate();
    return 1;
  }

  // The shadow map, at the size picked in the panel
  ShadowMap shadowMap;
  if (!createShadowMap(shadowMap, SHADOW_MAP_SIZES[settings.shadowMapSizeChoice])) {
    std::printf("Could not make the shadow map, stopping\n");
    shutdownUi();
    glfwTerminate();
    return 1;
  }

  // The tone mapping triangle has no vertex buffer, but drawing needs a vertex array bound
  GLuint emptyVertexArray;
  glGenVertexArrays(1, &emptyVertexArray);

  // The lookup table of the prefiltered method is the same for every environment
  GLuint brdfLookupTable = createBrdfLookupTable(shaderFolder, emptyVertexArray);

  // Neutral dark gray background, a little darker than the panel
  // It is picked by eye, so it is turned into a linear value like the other colors.
  // Alpha 0 marks it as not part of the scene, so the last pass gives it only the sRGB step.
  float background = srgbToLinear(0.15f);

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_MULTISAMPLE);

  // Blend across the edges of cube faces when a cubemap is read
  // Without it each face is filtered on its own, and the blurry mip levels show the face edges as seams.
  glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

  // Time of the last frame, so fly mode moves by time and not by frames
  // It is taken here, after everything has loaded, so the loading time does not count.
  double lastFrameTime = glfwGetTime();

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    // Seconds since the last frame
    // A slow frame (for example while a model loads) counts as at most 0.1 s, so the camera
    // does not jump forward after it.
    double now = glfwGetTime();
    float frameTime = (float)std::min(now - lastFrameTime, 0.1);
    lastFrameTime = now;

    // While the window is minimized there is nothing to draw, so wait for events
    int framebufferWidth, framebufferHeight;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    if (framebufferWidth == 0 || framebufferHeight == 0) {
      glfwWaitEvents();
      continue;
    }

    // Load the model picked in the menu
    // If it does not load, the model that was shown stays and the menu goes back to it.
    // This comes before the panel is built, so the panel never shows the Materials list of the
    // old model over the new one.
    if (settings.modelChoice != shownChoice) {
      if (settings.modelChoice == MODEL_SPHERE || settings.modelChoice == MODEL_SPHERE_GRID) {
        // The sphere or the sphere grid, which are already loaded
        deleteModel(fileModel);
        shownChoice = settings.modelChoice;
        modelMessage = "";
        settings.shownModelFile = "";
        settings.selectedMaterial = 0;
        settings.flashStrength = 0.0f;
      } else {
        const std::string& path = modelPaths[settings.modelChoice];
        Model newModel = loadModel(path);
        if (newModel.parts.empty()) {
          modelMessage = "Could not load " + modelNames[settings.modelChoice] + ": " + newModel.error;
          settings.modelChoice = shownChoice;
        } else {
          deleteModel(fileModel);
          fileModel = newModel;
          shownChoice = settings.modelChoice;
          modelMessage = "";
          // The per-material blend values of this file stay in settings.materialBlends under its
          // path, so a model shown before gets its own values back. The full path is used, so
          // the same file gets the same values however its path was typed.
          std::error_code error;
          std::filesystem::path fullPath = std::filesystem::weakly_canonical(path, error);
          settings.shownModelFile = error ? path : fullPath.string();
          settings.selectedMaterial = 0;
          settings.flashStrength = 0.0f;
        }
      }
    }

    // Build the panel first so it knows whether it has the mouse this frame
    // before the camera and the keys look at the input.
    // The Materials list shows the materials of a model file; the sphere and sphere grid have none
    const Model* materialModel = settings.shownModelFile.empty() ? nullptr : &fileModel;
    buildUi(settings, camera, modelNames, modelMessage, materialModel);

    // Keys are ignored while a number is being typed into the panel
    bool typing = uiWantsKeyboard();

    // Esc closes the window
    if (!typing && glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
      glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    handleMouse(window);

    // The panel has the keyboard while a slider is dragged or a number is typed in,
    // then F and the fly keys are left alone
    bool panelHasKeys = uiHasKeyboard();

    // F switches between orbit and fly mode, once per key press
    // The key is remembered even while the panel has it, so letting go of a slider while F is
    // held does not count as a new press.
    bool flyKeyDown = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;
    if (flyKeyDown && !flyKeyWasDown && !panelHasKeys) {
      setCameraMode(camera, camera.mode == CAMERA_FLY ? CAMERA_ORBIT : CAMERA_FLY);
    }
    flyKeyWasDown = flyKeyDown;

    if (camera.mode == CAMERA_FLY && !panelHasKeys) {
      handleFlyKeys(window, frameTime);
    }

    // R reloads the shaders once per key press, not every frame it is held
    bool reloadKeyDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (reloadKeyDown && !reloadKeyWasDown && !typing) {
      reloadShaders(program, skyProgram, lineProgram, toneMapProgram, depthProgram, outlineProgram,
                    environment, brdfLookupTable, emptyVertexArray);
    }
    reloadKeyWasDown = reloadKeyDown;

    // Build the cubemap of the environment picked in the menu
    if (settings.environmentChoice != shownEnvironment) {
      deleteEnvironmentMap(environment);
      environment = loadEnvironment(assetFolder + "environments/" + ENVIRONMENT_FILES[settings.environmentChoice]);
      shownEnvironment = settings.environmentChoice;
      buildEnvironmentLighting(environment, shaderFolder, emptyVertexArray);
    }
    // Tell the panel which maps are there (a shader that did not load leaves a map out)
    settings.prefilteredMapReady = environment.prefiltered != 0;
    settings.prefilteredMethodReady = environment.irradiance != 0 && environment.prefiltered != 0 &&
                                      brdfLookupTable != 0;
    settings.lookupTableReady = brdfLookupTable != 0;

    // Load the sphere's texture set the first time it is picked
    // If it cannot be read, the menu goes back to Plain and the panel says why.
    // A new pick clears the message of an earlier set that could not be read.
    int materialChoice = settings.sphereMaterialChoice;
    if (materialChoice != shownMaterial) {
      modelMessage = "";
    }
    if (materialChoice != SPHERE_MATERIAL_PLAIN && sphereTextures[materialChoice].baseColor == 0) {
      double startTime = glfwGetTime();
      sphereTextures[materialChoice] =
          loadSphereTextures(assetFolder + "materials/" + SPHERE_MATERIAL_SETS[materialChoice].folder);
      if (sphereTextures[materialChoice].baseColor == 0) {
        modelMessage = std::string("Could not load the ") + SPHERE_MATERIAL_NAMES[materialChoice] + " textures";
        materialChoice = SPHERE_MATERIAL_PLAIN;
        settings.sphereMaterialChoice = SPHERE_MATERIAL_PLAIN;
      } else {
        std::printf("Loaded the %s textures in %.2f s\n", SPHERE_MATERIAL_NAMES[materialChoice],
                    glfwGetTime() - startTime);
      }
    }

    shownMaterial = materialChoice;

    // Plain: the sphere takes its material from the panel, with white textures and no normal map
    // The panel color is picked by eye, so it is turned into a linear value like the colors of a texture.
    Material& sphereMaterial = sphere.parts[0].material;
    if (materialChoice == SPHERE_MATERIAL_PLAIN) {
      GLuint white = sphere.textures[0];
      sphereMaterial.baseColorFactor = glm::vec4(srgbToLinear(settings.baseColor), 1.0f);
      sphereMaterial.metallicFactor = settings.metallic;
      sphereMaterial.roughnessFactor = settings.roughness;
      sphereMaterial.baseColorTexture.id = white;
      sphereMaterial.metallicRoughnessTexture.id = white;
      sphereMaterial.occlusionTexture.id = white;
      sphereMaterial.normalTexture.id = 0;
      sphereMaterial.uvScale = glm::vec2(1.0f);
    } else {
      // A texture set: the textures give the values, so the factors are 1 (metallic as in the table)
      const SphereTextures& textures = sphereTextures[materialChoice];
      sphereMaterial.baseColorFactor = glm::vec4(1.0f);
      sphereMaterial.metallicFactor = SPHERE_MATERIAL_SETS[materialChoice].metallic;
      sphereMaterial.roughnessFactor = 1.0f;
      sphereMaterial.baseColorTexture.id = textures.baseColor;
      sphereMaterial.metallicRoughnessTexture.id = textures.arm;
      sphereMaterial.occlusionTexture.id = textures.arm;
      sphereMaterial.normalTexture.id = textures.normal;
      sphereMaterial.uvScale = SPHERE_MATERIAL_SETS[materialChoice].repeat;
    }

    // The sphere grid takes only the base color, each sphere keeps its own metallic and roughness
    for (ModelPart& part : sphereGrid.parts) {
      part.material.baseColorFactor = glm::vec4(srgbToLinear(settings.baseColor), 1.0f);
    }

    // Use the framebuffer size read at the top of the frame,
    // which differs from the window size on Mac Retina screens
    int width = framebufferWidth;
    int height = framebufferHeight;
    int windowWidth, windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);

    // The scene gets the space left of the panel
    // The panel width is in window units, so scale it to framebuffer pixels.
    float pixelsPerUnit = (windowWidth > 0) ? (float)width / windowWidth : 1.0f;
    int sceneWidth = width - (int)(getPanelWidth() * pixelsPerUnit);
    if (sceneWidth < 1) {
      sceneWidth = 1;
    }

    // A new window size needs a new HDR target
    // If it cannot be made there is nothing to draw into, so the program stops.
    if (!resizeHdrTarget(hdrTarget, width, height)) {
      std::printf("Could not make the HDR target for the new window size, stopping\n");
      break;
    }

    // A new map size in the panel needs a new shadow map
    // If it cannot be made, the old map stays and the panel goes back to its size.
    if (!resizeShadowMap(shadowMap, SHADOW_MAP_SIZES[settings.shadowMapSizeChoice])) {
      std::printf("Could not make the shadow map for the new size, keeping %d x %d\n", shadowMap.size,
                  shadowMap.size);
      for (int i = 0; i < SHADOW_MAP_SIZE_COUNT; i++) {
        if (SHADOW_MAP_SIZES[i] == shadowMap.size) {
          settings.shadowMapSizeChoice = i;
        }
      }
    }

    const Model* shownModel = &fileModel;
    if (shownChoice == MODEL_SPHERE) {
      shownModel = &sphere;
    } else if (shownChoice == MODEL_SPHERE_GRID) {
      shownModel = &sphereGrid;
    }

    // First the shadow pass draws the model's depth as seen from the light
    // With shadows off the map is not read, so it is not drawn either.
    if (settings.shadowsOn) {
      drawShadowMap(depthProgram, shadowMap, *shownModel, settings);
    }

    // The scene goes into the HDR target, which is cleared as a whole first
    // The shadow pass used its own size, so the viewport is set back to the whole target.
    glBindFramebuffer(GL_FRAMEBUFFER, hdrTarget.framebuffer);
    glViewport(0, 0, width, height);
    glClearColor(background, background, background, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // The scene is drawn in strips, one per view of the view mode
    drawScene(program, skyProgram, lineProgram, outlineProgram, *shownModel, ground, shadowMap,
              environment, brdfLookupTable, skyCube, grid, axes, camera,
              settings, sceneWidth, height, hdrTarget.samples);

    // Draw the HDR picture onto the window with the tone mapping pass
    // It treats each sample on its own and averages them there.
    // The HDR texture cannot be read while it is being drawn into, so the window is bound first.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    drawToneMap(toneMapProgram, hdrTarget.colorTexture, hdrTarget.samples, emptyVertexArray, settings,
                sceneWidth, width, height);

    // The panel is drawn last so it sits on top
    // It goes straight onto the window, so the tone mapping does not change its colors.
    drawUi();

    glfwSwapBuffers(window);
  }

  // Free the buffers and shaders while the OpenGL context still exists
  deleteModel(sphere);
  deleteModel(sphereGrid);
  for (int i = 0; i < SPHERE_MATERIAL_COUNT; i++) {
    deleteSphereTextures(sphereTextures[i]);
  }
  deleteModel(ground);
  deleteModel(fileModel);
  deleteEnvironmentMap(environment);
  glDeleteTextures(1, &brdfLookupTable);
  deleteMesh(skyCube);
  deleteLines(grid);
  deleteLines(axes);
  deleteHdrTarget(hdrTarget);
  deleteShadowMap(shadowMap);
  glDeleteVertexArrays(1, &emptyVertexArray);
  glDeleteProgram(program);
  glDeleteProgram(lineProgram);
  glDeleteProgram(toneMapProgram);
  glDeleteProgram(skyProgram);
  glDeleteProgram(depthProgram);
  glDeleteProgram(outlineProgram);

  shutdownUi();
  glfwTerminate();
  return 0;
}

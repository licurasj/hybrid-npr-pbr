#pragma once

#include <glm/glm.hpp>

// The two ways to move the camera
// Orbit circles around the target, fly moves freely with the keys.
const int CAMERA_ORBIT = 0;
const int CAMERA_FLY = 1;

// Camera that looks at a target point from some distance away
// Angles are in degrees. In both modes the view is built only from yaw, pitch, distance and
// target, so these numbers (and the mode) are all it takes to get the same view back.
struct Camera {
  int mode = CAMERA_ORBIT;
  float yaw = 0.0f;
  float pitch = 20.0f;
  float distance = 3.6f;
  glm::vec3 target = glm::vec3(0.0f);
  // How fast fly mode moves, in units per second (a model's longest side is 2 units)
  float flySpeed = 2.0f;
};

// Pitch stays below straight up or down so the view never flips
const float MAX_PITCH = 89.0f;

// Closest and farthest zoom
const float MIN_DISTANCE = 1.5f;
const float MAX_DISTANCE = 20.0f;

// Fly mode stops the camera this far from the center, well inside the far plane (100)
const float MAX_FLY_RADIUS = 40.0f;

// Range of the fly speed slider
const float MIN_FLY_SPEED = 0.2f;
const float MAX_FLY_SPEED = 10.0f;

// Field of view of the camera from top to bottom, in degrees
// A strip narrower than it is high gets a taller one, see cameraProjection.
const float CAMERA_FOV = 45.0f;

// Unit direction for a yaw and pitch, used for the camera and the light
glm::vec3 directionFromAngles(float yaw, float pitch);

// Where the camera is in the world
glm::vec3 cameraPosition(const Camera& camera);

// The view matrix that looks from the camera at the target
glm::mat4 cameraView(const Camera& camera);

// The projection matrix for the given width to height ratio
glm::mat4 cameraProjection(float aspect);

// Turn the camera around the target by a mouse movement in pixels
void orbitCamera(Camera& camera, float dx, float dy);

// Move the camera closer or farther with the mouse wheel
void zoomCamera(Camera& camera, float scroll);

// Fly mode: move the camera by right, up and forward amounts (each -1 to 1) for this many seconds
void flyCamera(Camera& camera, float right, float up, float forward, float seconds);

// Fly mode: turn the view around the camera position by a mouse movement in pixels
void lookAroundCamera(Camera& camera, float dx, float dy);

// Fly mode: move forward or back with the mouse wheel
void flyWheelCamera(Camera& camera, float scroll);

// Switch between orbit and fly mode
void setCameraMode(Camera& camera, int mode);

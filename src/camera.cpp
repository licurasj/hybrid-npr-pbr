#include "camera.h"

#include <glm/gtc/matrix_transform.hpp>


// How fast the mouse turns the camera, in degrees per pixel
const float ORBIT_SPEED = 0.3f;

// Pitch stays below straight up or down so the view never flips
const float MAX_PITCH = 89.0f;

// Closest and farthest zoom
const float MIN_DISTANCE = 1.5f;
const float MAX_DISTANCE = 20.0f;

// Fly mode stops the camera this far from the center, well inside the far plane (100)
const float MAX_FLY_RADIUS = 40.0f;

// One wheel step in fly mode moves as far as this many seconds of flying
const float WHEEL_FLY_TIME = 0.1f;


// Unit direction for a yaw and pitch
// Yaw turns around the up axis and pitch tilts up or down.
glm::vec3 directionFromAngles(float yaw, float pitch) {
  float y = glm::radians(yaw);
  float p = glm::radians(pitch);
  return glm::vec3(glm::cos(p) * glm::sin(y), glm::sin(p), glm::cos(p) * glm::cos(y));
}


// Where the camera is in the world
glm::vec3 cameraPosition(const Camera& camera) {
  return camera.target + camera.distance * directionFromAngles(camera.yaw, camera.pitch);
}


// The view matrix looks from the camera position at the target
glm::mat4 cameraView(const Camera& camera) {
  return glm::lookAt(cameraPosition(camera), camera.target, glm::vec3(0.0f, 1.0f, 0.0f));
}


// The projection matrix with a 45 degree field of view (CAMERA_FOV)
glm::mat4 cameraProjection(float aspect) {
  float fov = glm::radians(CAMERA_FOV);

  // A narrow strip gets a taller field of view so its width still sees 45 degrees
  // and the model fits across it.
  if (aspect < 1.0f) {
    fov = 2.0f * glm::atan(glm::tan(fov / 2.0f) / aspect);
  }
  return glm::perspective(fov, aspect, 0.1f, 100.0f);
}


// Turn the camera around the target by a mouse movement in pixels
// Dragging right turns the camera left so the model seems to follow the mouse.
void orbitCamera(Camera& camera, float dx, float dy) {
  camera.yaw -= dx * ORBIT_SPEED;
  camera.pitch += dy * ORBIT_SPEED;
  camera.pitch = glm::clamp(camera.pitch, -MAX_PITCH, MAX_PITCH);
}


// Move the camera closer or farther with the mouse wheel
// Each step changes the distance by ten percent, which feels even at any zoom.
void zoomCamera(Camera& camera, float scroll) {
  camera.distance *= glm::pow(0.9f, scroll);
  camera.distance = glm::clamp(camera.distance, MIN_DISTANCE, MAX_DISTANCE);
}


// Put the camera at a new position and keep the view direction
// The target stays in front of the camera at the same distance. The camera stops at
// MAX_FLY_RADIUS from the center so the model never goes past the far plane.
static void moveCameraTo(Camera& camera, glm::vec3 position) {
  float length = glm::length(position);
  if (length > MAX_FLY_RADIUS) {
    position = position * (MAX_FLY_RADIUS / length);
  }
  camera.target = position - camera.distance * directionFromAngles(camera.yaw, camera.pitch);
}


// Fly mode: move the camera by right, up and forward amounts for this many seconds
// Forward and right follow the view, up is always straight up in the world.
// The camera position and the target move together.
void flyCamera(Camera& camera, float right, float up, float forward, float seconds) {
  // The direction points from the target to the camera, so the view looks the other way
  glm::vec3 front = -directionFromAngles(camera.yaw, camera.pitch);
  glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
  glm::vec3 side = glm::normalize(glm::cross(front, worldUp));

  glm::vec3 move = right * side + up * worldUp + forward * front;

  // Nothing to do when no key is held, so the numbers stay exactly as they are
  float length = glm::length(move);
  if (length == 0.0f || seconds == 0.0f) {
    return;
  }
  // Two keys at once (for example W and D) move at the same speed as one key
  if (length > 1.0f) {
    move = move / length;
  }
  moveCameraTo(camera, cameraPosition(camera) + camera.flySpeed * seconds * move);
}


// Fly mode: turn the view around the camera position by a mouse movement in pixels
// Dragging right turns the view right and dragging down looks down.
// The camera position stays where it is and the target swings around it.
void lookAroundCamera(Camera& camera, float dx, float dy) {
  // A held button without a mouse movement changes nothing
  if (dx == 0.0f && dy == 0.0f) {
    return;
  }
  glm::vec3 position = cameraPosition(camera);
  camera.yaw -= dx * ORBIT_SPEED;
  camera.pitch += dy * ORBIT_SPEED;
  camera.pitch = glm::clamp(camera.pitch, -MAX_PITCH, MAX_PITCH);
  moveCameraTo(camera, position);
}


// Fly mode: move forward or back with the mouse wheel
// Each step moves as far as WHEEL_FLY_TIME of flying, so a fast scroll moves farther.
// A trackpad gives small parts of a step, which move a little. Turning the wheel
// back gives a negative time, which moves backward.
void flyWheelCamera(Camera& camera, float scroll) {
  flyCamera(camera, 0.0f, 0.0f, 1.0f, WHEEL_FLY_TIME * scroll);
}


// Switch between orbit and fly mode
// Orbit to fly changes no number, so the picture stays the same.
// Fly to orbit turns the camera to look at the center (0, 0, 0), so orbiting and zooming work
// around the model again. The camera stays where it is unless it is closer than MIN_DISTANCE or
// farther than MAX_DISTANCE (then it moves to that limit) or almost straight above or below
// the center (then the pitch limit moves it a little to the side).
void setCameraMode(Camera& camera, int mode) {
  if (mode == CAMERA_ORBIT && camera.mode == CAMERA_FLY) {
    glm::vec3 position = cameraPosition(camera);
    float length = glm::length(position);
    // Right at the center there is no direction to the camera, so keep the old angles
    if (length > 0.0001f) {
      glm::vec3 direction = position / length;
      // Straight above or below the center any yaw fits, so the old one is kept
      if (glm::abs(direction.x) > 0.0001f || glm::abs(direction.z) > 0.0001f) {
        camera.yaw = glm::degrees(glm::atan(direction.x, direction.z));
      }
      float pitch = glm::degrees(glm::asin(glm::clamp(direction.y, -1.0f, 1.0f)));
      camera.pitch = glm::clamp(pitch, -MAX_PITCH, MAX_PITCH);
    }
    camera.distance = glm::clamp(length, MIN_DISTANCE, MAX_DISTANCE);
    camera.target = glm::vec3(0.0f);
  }
  camera.mode = mode;
}

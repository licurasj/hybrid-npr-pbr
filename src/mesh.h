#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

#include <vector>

// Number of floats in one vertex: position 3, normal 3, texture coordinate 2, tangent 4,
// second texture coordinate 2, color 4
const int FLOATS_PER_VERTEX = 18;

// One drawable mesh on the GPU
// Each vertex has a position, a normal, a texture coordinate, a tangent, a second texture
// coordinate and a color. glTF lets each texture pick one of two sets of texture coordinates. A mesh with
// only one set gets a copy of it as the second set, so the shader can always read both.
// The tangent points along the texture's U direction. Its fourth number is 1 or -1 and says
// which way the bitangent points, the same way glTF stores tangents: the bitangent is
// cross(normal, tangent) times that number and points up the image (the way V shrinks). A model
// file without tangents gets all zeros, and the shader then works the tangent out per pixel.
// The color is the glTF vertex color (red, green, blue, alpha, linear), which multiplies the base
// color and its alpha. Meshes without one get white, which changes nothing.
struct Mesh {
  GLuint vao = 0;
  GLuint vbo = 0;
  GLuint ebo = 0;
  int indexCount = 0;
};

// Upload vertices (FLOATS_PER_VERTEX floats each) and triangle indices to the GPU
Mesh createMesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);

// Make a sphere with the given number of rows and columns
// Without a center and radius it is the unit sphere around the origin.
Mesh createSphere(int stacks, int slices, glm::vec3 center = glm::vec3(0.0f), float radius = 1.0f);

// Make a flat square facing up, from minus half to plus half the size in X and Z at this height
// Its texture coordinates go from 0 to 1 across it.
Mesh createPlane(float halfSize, float height);

// Make a cube from -1 to 1 on every axis, used to draw the sky around the scene
// Only the positions are used, the other vertex values are 0.
Mesh createCube();

// Draw the mesh with the shader program that is in use
void drawMesh(const Mesh& mesh);

// Free the buffers of a mesh
void deleteMesh(Mesh& mesh);

// A set of colored lines on the GPU, used for the floor grid and the axis indicator
// Each vertex has a position and a color, and every two vertices make one line.
struct LineMesh {
  GLuint vao = 0;
  GLuint vbo = 0;
  int vertexCount = 0;
};

// Make a square grid of lines on the floor, from minus half to plus half the size in X and Z
LineMesh createGrid(int size, float height);

// Make three lines from the origin along X, Y and Z, in red, green and blue
LineMesh createAxes(float length);

// Draw the lines with the shader program that is in use
void drawLines(const LineMesh& lines);

// Free the buffers of a set of lines
void deleteLines(LineMesh& lines);

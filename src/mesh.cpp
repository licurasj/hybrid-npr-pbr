#include "mesh.h"

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <vector>

#include "color.h"


// Make a sphere with the given number of rows and columns
// Rows go from the top pole to the bottom pole and columns go around the middle.
Mesh createSphere(int stacks, int slices, glm::vec3 center, float radius) {
  // Each vertex is position, normal, texture coordinate, tangent, second texture coordinate and color
  std::vector<float> vertices;
  for (int i = 0; i <= stacks; i++) {
    // Point on the sphere from two angles: theta from the top pole, phi around the middle
    float theta = glm::pi<float>() * i / stacks;
    for (int j = 0; j <= slices; j++) {
      float phi = 2.0f * glm::pi<float>() * j / slices;
      glm::vec3 p(glm::sin(theta) * glm::cos(phi), glm::cos(theta), glm::sin(theta) * glm::sin(phi));

      // p is the point on a unit sphere, which is also the normal
      glm::vec3 position = center + radius * p;
      // Position, normal, texture coordinate
      vertices.push_back(position.x);
      vertices.push_back(position.y);
      vertices.push_back(position.z);
      vertices.push_back(p.x);
      vertices.push_back(p.y);
      vertices.push_back(p.z);
      vertices.push_back((float)j / slices);
      vertices.push_back((float)i / stacks);

      // The tangent points the way U grows, around the sphere
      // The bitangent should point up the image (toward the top pole), cross(normal, tangent) points
      // the other way, so the fourth number is -1
      vertices.push_back(-glm::sin(phi));
      vertices.push_back(0.0f);
      vertices.push_back(glm::cos(phi));
      vertices.push_back(-1.0f);

      // The second texture coordinate is a copy of the first one
      vertices.push_back((float)j / slices);
      vertices.push_back((float)i / stacks);

      // White, so the base color stays as it is
      for (int k = 0; k < 4; k++) {
        vertices.push_back(1.0f);
      }
    }
  }

  // Two triangles for each grid cell
  // The corners are listed counterclockwise as seen from outside.
  std::vector<unsigned int> indices;
  for (int i = 0; i < stacks; i++) {
    for (int j = 0; j < slices; j++) {
      // Vertex index = row x (slices + 1) + column; b is the vertex one row below a
      unsigned int a = i * (slices + 1) + j;
      unsigned int b = a + slices + 1;
      indices.push_back(a);
      indices.push_back(a + 1);
      indices.push_back(b);
      indices.push_back(a + 1);
      indices.push_back(b + 1);
      indices.push_back(b);
    }
  }

  return createMesh(vertices, indices);
}


// Make a flat square facing up, used for the ground
Mesh createPlane(float halfSize, float height) {
  // The four corners, each with its X and Z and its texture coordinate
  float corners[4][4] = {
    { -halfSize, -halfSize, 0.0f, 0.0f },
    { -halfSize, halfSize, 0.0f, 1.0f },
    { halfSize, halfSize, 1.0f, 1.0f },
    { halfSize, -halfSize, 1.0f, 0.0f },
  };

  std::vector<float> vertices;
  for (int i = 0; i < 4; i++) {
    float values[FLOATS_PER_VERTEX] = {
      corners[i][0], height, corners[i][1],  // position
      0.0f, 1.0f, 0.0f,                      // normal, straight up
      corners[i][2], corners[i][3],          // texture coordinate
      1.0f, 0.0f, 0.0f, 1.0f,                // tangent along X, the way U grows
      corners[i][2], corners[i][3],          // second texture coordinate, a copy of the first
      1.0f, 1.0f, 1.0f, 1.0f,                // color, white
    };
    for (int k = 0; k < FLOATS_PER_VERTEX; k++) {
      vertices.push_back(values[k]);
    }
  }

  // Two triangles, counterclockwise as seen from above
  std::vector<unsigned int> indices = { 0, 1, 2, 0, 2, 3 };
  return createMesh(vertices, indices);
}


// Upload vertices and triangle indices to the GPU
Mesh createMesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices) {
  Mesh mesh;
  mesh.indexCount = (int)indices.size();
  // Vertex array, vertex buffer and index buffer
  glGenVertexArrays(1, &mesh.vao);
  glBindVertexArray(mesh.vao);

  glGenBuffers(1, &mesh.vbo);
  glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

  glGenBuffers(1, &mesh.ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

  // Attributes: 0 position, 1 normal, 2 texture coordinate, 3 tangent, 4 second texture coordinate, 5 color
  GLsizei stride = FLOATS_PER_VERTEX * sizeof(float);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float)));
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, stride, (void*)(12 * sizeof(float)));
  glEnableVertexAttribArray(4);
  glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, stride, (void*)(14 * sizeof(float)));
  glEnableVertexAttribArray(5);

  glBindVertexArray(0);
  return mesh;
}


// Make a cube from -1 to 1 on every axis
// The sky is seen from inside, so the corners could be listed either way round,
// face culling is not turned on.
Mesh createCube() {
  std::vector<float> vertices;
  for (int i = 0; i < 8; i++) {
    // Corner i has x, y and z at -1 or 1 from the three lowest bits of i
    float corner[3] = { (i & 1) ? 1.0f : -1.0f, (i & 2) ? 1.0f : -1.0f, (i & 4) ? 1.0f : -1.0f };
    for (int k = 0; k < FLOATS_PER_VERTEX; k++) {
      vertices.push_back(k < 3 ? corner[k] : 0.0f);
    }
  }

  // Two triangles for each side, by corner number
  std::vector<unsigned int> indices = {
    0, 2, 4, 2, 6, 4,  // x = -1
    1, 5, 3, 3, 5, 7,  // x = 1
    0, 4, 1, 1, 4, 5,  // y = -1
    2, 3, 6, 3, 7, 6,  // y = 1
    0, 1, 2, 1, 3, 2,  // z = -1
    4, 6, 5, 5, 6, 7,  // z = 1
  };
  return createMesh(vertices, indices);
}


// Draw the mesh with the shader program that is in use
void drawMesh(const Mesh& mesh) {
  glBindVertexArray(mesh.vao);
  glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, (void*)0);
}


// Add one line from a to b in one color
// Each vertex is 6 floats, position then color.
static void addLine(std::vector<float>& vertices, glm::vec3 a, glm::vec3 b, glm::vec3 color) {
  glm::vec3 ends[2] = { a, b };
  for (int i = 0; i < 2; i++) {
    vertices.push_back(ends[i].x);
    vertices.push_back(ends[i].y);
    vertices.push_back(ends[i].z);
    vertices.push_back(color.r);
    vertices.push_back(color.g);
    vertices.push_back(color.b);
  }
}


// Upload a list of line vertices to the GPU
static LineMesh uploadLines(const std::vector<float>& vertices) {
  LineMesh lines;
  lines.vertexCount = (int)vertices.size() / 6;
  // Vertex array and vertex buffer
  glGenVertexArrays(1, &lines.vao);
  glBindVertexArray(lines.vao);

  glGenBuffers(1, &lines.vbo);
  glBindBuffer(GL_ARRAY_BUFFER, lines.vbo);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

  // Attribute 0 is the position and 1 the color
  GLsizei stride = 6 * sizeof(float);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);

  glBindVertexArray(0);
  return lines;
}


// Make a square grid of lines on the floor with one unit between lines
// The line along X through the origin is reddish and the one along Z is bluish,
// muted so they do not stand out more than the sphere.
LineMesh createGrid(int size, float height) {
  // The colors are picked by eye, so they are turned into linear values like every color the shaders use
  glm::vec3 gray = srgbToLinear(glm::vec3(0.30f, 0.30f, 0.30f));
  glm::vec3 xColor = srgbToLinear(glm::vec3(0.55f, 0.27f, 0.27f));
  glm::vec3 zColor = srgbToLinear(glm::vec3(0.27f, 0.36f, 0.58f));
  // Grid runs from -half to +half
  float half = size / 2.0f;

  std::vector<float> vertices;
  for (int i = 0; i <= size; i++) {
    // Offset of this line from the middle of the grid
    float offset = i - half;

    // A line along X at this Z
    glm::vec3 color = (offset == 0.0f) ? xColor : gray;
    addLine(vertices, glm::vec3(-half, height, offset), glm::vec3(half, height, offset), color);

    // A line along Z at this X
    color = (offset == 0.0f) ? zColor : gray;
    addLine(vertices, glm::vec3(offset, height, -half), glm::vec3(offset, height, half), color);
  }
  return uploadLines(vertices);
}


// Free the buffers of a mesh
void deleteMesh(Mesh& mesh) {
  glDeleteBuffers(1, &mesh.vbo);
  glDeleteBuffers(1, &mesh.ebo);
  glDeleteVertexArrays(1, &mesh.vao);
}


// Make three lines from the origin along X, Y and Z
LineMesh createAxes(float length) {
  std::vector<float> vertices;
  glm::vec3 origin(0.0f);
  // Colors picked by eye, turned into linear values like the grid colors
  addLine(vertices, origin, glm::vec3(length, 0.0f, 0.0f), srgbToLinear(glm::vec3(0.90f, 0.30f, 0.30f)));
  addLine(vertices, origin, glm::vec3(0.0f, length, 0.0f), srgbToLinear(glm::vec3(0.40f, 0.80f, 0.30f)));
  addLine(vertices, origin, glm::vec3(0.0f, 0.0f, length), srgbToLinear(glm::vec3(0.30f, 0.50f, 1.00f)));
  return uploadLines(vertices);
}


// Draw the lines with the shader program that is in use
// The lines are always 1 pixel wide: a Mac core context does not allow glLineWidth above 1
// On high density screens the lines look thinner
void drawLines(const LineMesh& lines) {
  glBindVertexArray(lines.vao);
  glDrawArrays(GL_LINES, 0, lines.vertexCount);
}


// Free the buffers of a set of lines
void deleteLines(LineMesh& lines) {
  glDeleteBuffers(1, &lines.vbo);
  glDeleteVertexArrays(1, &lines.vao);
}

// Shared part of the passes that build the environment lighting maps
// The program puts the version line in front and irradiance.frag, prefilter.frag or brdf_lut.frag after
// Each pass draws one cube face (or the lookup table) and averages many samples per pixel


const float PI = 3.14159265;

// Which cube face is being drawn, 0 to 5 in the OpenGL order +X, -X, +Y, -Y, +Z, -Z,
// and its width in pixels
uniform int uFace;
uniform float uFaceSize;


// Direction through the middle of the pixel being drawn on the current cube face
// The same face table as the program uses when it builds the cubemap from the panorama
// gl_FragCoord is the pixel center, row 0 at the bottom, which is also the first row of the face
vec3 cubeFaceDirection() {
  float a = 2.0 * gl_FragCoord.x / uFaceSize - 1.0;
  float b = 2.0 * gl_FragCoord.y / uFaceSize - 1.0;
  vec3 d;
  if (uFace == 0) {
    d = vec3(1.0, -b, -a);
  } else if (uFace == 1) {
    d = vec3(-1.0, -b, a);
  } else if (uFace == 2) {
    d = vec3(a, 1.0, b);
  } else if (uFace == 3) {
    d = vec3(a, -1.0, -b);
  } else if (uFace == 4) {
    d = vec3(a, -b, 1.0);
  } else {
    d = vec3(-a, -b, -1.0);
  }
  return normalize(d);
}

// Sample point i of n, spread evenly over the unit square (the Hammersley set)
// (i / n, bits of i in reverse order / 2^32): the points fill the square without clumping
vec2 hammersley(int i, int n) {
  uint bits = bitfieldReverse(uint(i));
  // 2.3283064365386963e-10 is 1 / 2^32
  return vec2(float(i) / float(n), float(bits) * 2.3283064365386963e-10);
}

// Turn a direction given around the z axis into the same direction around N
vec3 aroundNormal(vec3 v, vec3 N) {
  // Any vector not parallel to N gives a side direction
  vec3 up = (abs(N.z) < 0.999) ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
  vec3 tangent = normalize(cross(up, N));
  vec3 bitangent = cross(N, tangent);
  return tangent * v.x + bitangent * v.y + N * v.z;
}

// A half vector around the z axis, picked so that more of them point where the GGX
// distribution is large (importance sampling); a = roughness squared
// cos(theta) = sqrt((1 - u) / (1 + (a^2 - 1) u)) turns an even u into the GGX spread of angles.
vec3 sampleGGX(vec2 u, float a) {
  float phi = 2.0 * PI * u.x;
  float cosTheta = sqrt((1.0 - u.y) / (1.0 + (a * a - 1.0) * u.y));
  float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
  return vec3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
}

// GGX normal distribution D, the same formula as in pbr_terms.glsl
float distributionGGX(float NdotH, float a) {
  float a2 = a * a;
  float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
  return a2 / (PI * d * d);
}

// Mip level of the source cubemap to read for one sample
// lod = 0.5 log2(6 w^2 / (sampleCount pdf)), w the width of a source face
// A rarely picked sample (small pdf) stands for a large patch of directions and reads a
// blurrier level, which keeps a small bright spot such as the sun from turning into speckles
float sourceLevel(float pdf, int sampleCount, float sourceSize) {
  float lod = 0.5 * log2(6.0 * sourceSize * sourceSize / (float(sampleCount) * pdf));
  // Never sharper than level 0 or blurrier than the 1 x 1 level
  return clamp(lod, 0.0, log2(sourceSize));
}

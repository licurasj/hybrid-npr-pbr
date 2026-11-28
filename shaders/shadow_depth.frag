#version 410 core

// Shadow pass: writes nothing but the depth, which OpenGL stores by itself
// Cut-out parts (glTF alpha mode Mask) leave out the pixels below their alpha cutoff, so their
// shadow has the same holes as the part. This is the plain glTF rule without the smooth edge,
// since a depth image has no samples to share out.

in vec2 texCoord;
in vec2 texCoord1;
in vec4 vertexColor;

uniform sampler2D uBaseColorTexture;  // texture unit 0, the same texture as in the lighting pass
uniform int uBaseColorUVSet;
uniform float uBaseColorAlpha;
uniform int uAlphaMask;
uniform float uAlphaCutoff;

void main() {
  if (uAlphaMask == 1) {
    vec2 uv = (uBaseColorUVSet == 1) ? texCoord1 : texCoord;
    float alpha = texture(uBaseColorTexture, uv).a * uBaseColorAlpha * vertexColor.a;
    if (alpha < uAlphaCutoff) {
      discard;
    }
  }
}

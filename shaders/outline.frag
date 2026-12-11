#version 410 core

// Outline pass: one flat color, not lit
// Alpha 0 is the mark for the tone mapping pass to give only the sRGB step, like the grid

in vec2 texCoord;
in vec2 texCoord1;
in vec4 vertexColor;

out vec4 fragColor;

uniform vec3 uOutlineColor;           // linear color
uniform sampler2D uBaseColorTexture;  // texture unit 0, the same texture as in the lighting pass
uniform int uBaseColorUVSet;
uniform float uBaseColorAlpha;
uniform int uAlphaMask;
uniform float uAlphaCutoff;

// Fade of the line, 0 to 1: the share of the pixel's samples the outline is drawn on
// 1 draws on every sample. Below 1 some samples keep the picture behind, so the line fades
// without being made see-through: each sample is either outline color or the normal picture.
uniform float uOutlineFade;
uniform int uSampleCount;  // samples per pixel of the HDR target (4 asked for, the driver may differ)

void main() {
  // Cut-out parts leave out the pixels below their alpha cutoff, with the plain glTF rule
  // (no smooth edge, so with Smooth cut-out edges on the lighting pass can cover a bit more)
  if (uAlphaMask == 1) {
    vec2 uv = (uBaseColorUVSet == 1) ? texCoord1 : texCoord;
    float alpha = texture(uBaseColorTexture, uv).a * uBaseColorAlpha * vertexColor.a;
    if (alpha < uAlphaCutoff) {
      discard;
    }
  }

  // How many of the samples get the line: floor(fade x samples + offset)
  // Ordered dither: each pixel of a 2 by 2 block adds a different quarter, order 0 2 / 3 1,
  // so 4 samples give 16 steps over the block
  int sampleCount = uSampleCount;
  ivec2 block = ivec2(gl_FragCoord.xy) % 2;
  int orders[4] = int[4](0, 2, 3, 1);
  int order = orders[block.x + 2 * block.y];
  float offset = float(order) / 4.0;
  int count = int(floor(uOutlineFade * float(sampleCount) + offset));
  count = clamp(count, 0, sampleCount);

  // Bit n of the mask keeps sample n; the graphics card also drops samples the shell does not
  // cover, so this can only take samples away. It is set on every path, or it would be undefined.
  if (count >= sampleCount) {
    // Full line: every bit set, so every sample the shell covers gets it
    gl_SampleMask[0] = -1;
  } else {
    // Faded line: each pixel of the block starts at a different sample, so the kept samples
    // take turns over the block (with fewer than 4 samples the pixels take the samples in turn)
    int first = (sampleCount >= 4) ? (order * sampleCount) / 4 : order % sampleCount;
    int mask = 0;
    for (int i = 0; i < count; i++) {
      mask = mask | (1 << ((first + i) % sampleCount));
    }
    gl_SampleMask[0] = mask;
  }

  fragColor = vec4(uOutlineColor, 0.0);
}

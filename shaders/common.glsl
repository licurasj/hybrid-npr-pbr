// Shared part of the hybrid shader
// The program puts the version line in front and the side files after this one.


// GLSL has no built in pi
const float PI = 3.14159265;


// What every term function knows about the point being shaded
struct Surface {
  vec3 position;    // world space
  vec3 N;           // unit normal the lighting uses (with the normal map when it is on)
  vec3 V;           // unit direction from the surface to the camera
  vec3 baseColor;   // linear
  float metallic;   // 0 non-metal, 1 metal
  float roughness;  // 0 mirror, 1 fully rough
  float occlusion;  // 1 open, toward 0 in creases the environment light reaches less
};

// What every term function knows about the light
struct Light {
  vec3 L;           // unit direction from the surface to the light
  vec3 radiance;    // light color times intensity, linear
};


// Uniforms used by both sides
uniform vec3 uCameraPos;
uniform vec3 uLightDir;
uniform vec3 uLightRadiance;

// Material of the part being drawn
// Each texture value is multiplied by its factor. A material without a texture gets a 1 x 1 white
// texture, so then the factor is used as it is.
// glTF keeps roughness in the green channel and metallic in the blue channel of one texture.
uniform sampler2D uBaseColorTexture;          // texture unit 0
uniform sampler2D uMetallicRoughnessTexture;  // texture unit 1
uniform int uBaseColorUVSet;                  // which texture coordinates each texture uses, 0 or 1
uniform int uMetallicRoughnessUVSet;
uniform vec3 uBaseColor;
uniform float uBaseColorAlpha;                // alpha of the base color factor
uniform float uMetallic;
uniform float uRoughness;

// Ambient occlusion, red channel of its texture as in glTF (some models keep it in the red channel
// of the metallic-roughness texture, which is then bound here too)
// Strength 0 turns it off, 1 uses it fully.
uniform sampler2D uOcclusionTexture;          // texture unit 9
uniform int uOcclusionUVSet;
uniform float uOcclusionStrength;

// Light the surface gives off by itself, color times the texture (sRGB, so it is read as linear)
// A material without emission has the factor 0, so it adds nothing.
uniform sampler2D uEmissiveTexture;           // texture unit 10
uniform int uEmissiveUVSet;
uniform vec3 uEmissiveFactor;

// Normal map: the direction of the surface's fine bumps, stored as a color (see mappedNormal in
// hybrid_main.glsl). uHasNormalMap is 0 for a material without one.
// Scale is the material's own (glTF normalTexture.scale), strength the panel's slider.
// Each side has its own switch: 1 uses the map in that side's lighting, 0 the plain normal.
uniform sampler2D uNormalTexture;             // texture unit 2
uniform int uNormalUVSet;
uniform int uHasNormalMap;
uniform float uNormalScale;
uniform float uNormalStrength;
uniform int uRealisticNormalMaps;
uniform int uToonNormalMaps;

// Cut-out (glTF alpha mode Mask): pixels whose alpha is below the cutoff are left out
// uAlphaMask is 1 for a cut-out material and 0 for the others, which ignore alpha.
// uSmoothCutoutEdges is 1 when the edge is smoothed with the samples of each pixel instead of a
// hard cut (only for cut-out materials).
uniform int uAlphaMask;
uniform float uAlphaCutoff;
uniform int uSmoothCutoutEdges;

// Shadow map of the light (see shadowVisibility below)
uniform sampler2DShadow uShadowMap;  // texture unit 3, depth compare on
uniform mat4 uLightMatrix;           // world space to the light's box
uniform int uShadowsOn;              // 0 lights everything
uniform float uShadowSoftness;       // distance between the reads, in shadow map texels
uniform float uShadowNormalOffset;   // how far the point moves out along its normal, in world units

// Which value to show on its own, 0 is the normal lit picture
uniform int uDebugView;

// Blend weights, 0 is physical and 1 is stylized
uniform float uWeightShadow;
uniform float uWeightDiffuse;
uniform float uWeightSpecular;
uniform float uWeightAmbient;
uniform float uWeightReflections;
uniform float uWeightRim;           // the rim has no physical version, so 0 is no rim at all

// Tint of the material picked in the panel's Materials list, from 0 (none) to 1, set for a moment
// by the Flash selected button so it is easy to see which part a material name belongs to
uniform float uFlash;


// Half vector, the direction halfway between the light and the camera
// Both sides use it for their highlight.
// When the two point almost exactly opposite ways their sum has almost no length, there is no
// clear halfway direction and normalize would divide by zero or by rounding noise. Then a zero
// vector is returned, so V.H is 0, which is what V.H tends to as the two turn opposite. This only
// happens when the light or the camera is behind the surface or right at its edge, where the
// specular is zero or tiny.
vec3 halfVector(Surface s, Light l) {
  vec3 sum = l.L + s.V;
  if (dot(sum, sum) < 1e-12) {
    return vec3(0.0);
  }
  return normalize(sum);
}


// Small extra depth the looked up point is moved toward the light, in shadow map depth (0 to 1)
// The normal offset does most of the work. This extra is 0.0005 of the box depth, about the size
// of one shadow map texel at 2048 (two at 4096). Smaller values brought back acne rings with a
// wide soft edge and did not tighten the contact shadows visibly.
const float SHADOW_DEPTH_BIAS = 0.0005;

// How much of the direct light reaches this point, 0 in shadow and 1 lit
// The point is first moved a little out along its normal, so a surface facing the light does not
// find its own depth in the map and shadow itself in small spots ("shadow acne").
// The light matrix gives a position from -1 to 1 inside the light's box, moved here to 0 to 1 like
// the shadow map. Each read compares the depth with the map and gives 0 or 1, mixed over nearby
// texels by the linear filter (how is up to the driver, in practice the four nearest ones), and
// the 3 x 3 reads around the point are averaged for a soft edge.
// The reads are offset with computed coordinates: textureOffset would need offsets fixed when the
// shader is compiled.
float shadowVisibility(vec3 position, vec3 N) {
  if (uShadowsOn == 0) {
    return 1.0;
  }
  vec4 lightSpace = uLightMatrix * vec4(position + N * uShadowNormalOffset, 1.0);
  vec3 p = lightSpace.xyz / lightSpace.w * 0.5 + 0.5;

  // A point farther from the light than the far side of the box (the ground under a low light)
  // is compared as if it were on the far side, so whatever is in the box still shadows it.
  float depth = min(p.z, 1.0) - SHADOW_DEPTH_BIAS;

  vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
  float sum = 0.0;
  for (int x = -1; x <= 1; x++) {
    for (int y = -1; y <= 1; y++) {
      vec2 offset = vec2(x, y) * texel * uShadowSoftness;
      sum += texture(uShadowMap, vec3(p.xy + offset, depth));
    }
  }
  return sum / 9.0;
}

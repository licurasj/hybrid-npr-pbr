// Stylized side of the hybrid shader
// Toon diffuse in flat bands and a flat highlight whose size follows the roughness.


// Uniforms used only by the stylized side
uniform int uToonAmbient;           // where the toon ambient comes from, see TOON_AMBIENT_FLAT below
uniform vec3 uAmbientColor;         // flat ambient color, linear
uniform float uBrightestFill;       // luminance of the brightest fill light of the 9 numbers, before Intensity
uniform vec3 uSkyLight[9];          // the sky's fill light as 9 spherical harmonics numbers
uniform int uBandCount;             // 2 or 3 bands in the toon diffuse
uniform float uFirstEdge;           // where the first band edge sits, 0 to 1
uniform float uSecondEdge;          // where the second band edge sits, used only with 3 bands
uniform vec3 uBandBrightness;       // dark, middle and lit band; with 2 bands only x and y are used
uniform float uShadowThreshold;     // visibility where the toon shadow edge sits, 0 to 1
uniform float uHighlightThreshold;  // where the highlight edge sits, 0 to 1
uniform float uHighlightStrength;   // 1 is as bright as a white surface facing the light
uniform bool uHighlightFollowsRamp; // when on, the highlight is dimmed by the ramp band it is in

// Smallest roughness the stylized highlight uses
// Below about 0.15 the highlight would be smaller than a pixel, so smooth surfaces get a small
// but visible one. Only the highlight uses it, the roughness debug view still shows the real value.
const float TOON_MIN_ROUGHNESS = 0.2;

// Smallest soft edge width
// smoothstep needs its first edge below its second. Where a value does not change between pixels
// (the highlight value of a fully rough surface is the same everywhere) its change is 0, so a tiny
// width is kept.
const float MIN_EDGE_WIDTH = 1e-4;

// Entries of the toon ambient menu
// The same numbers are in src/settings.h (TOON_AMBIENT_FLAT and the others); change both together.
const int TOON_AMBIENT_FLAT = 0;
const int TOON_AMBIENT_SKY = 1;
const int TOON_AMBIENT_SKY_BANDED = 2;

// Smallest brightness the banded ambient divides by
// A black sky (or Intensity 0) would otherwise divide by 0.
const float MIN_FILL = 1e-6;


// Brightness of a linear color as the eye sees it, with the Rec. 709 luminance weights
// The same weights are in src/texture.cpp, where the brightest fill light is found.
float luminance(vec3 c) {
  return dot(c, vec3(0.2126, 0.7152, 0.0722));
}


// Half width of a soft edge for the value x, about 0.7 pixels (Gustavson's aastep)
// dFdx and dFdy are how much x changes to the next pixel across and down, so their length is the
// change per pixel across the edge. smoothstep(edge - w, edge + w, x) then goes from 0 to 1 over
// about 1.4 pixels in every direction. This must run for every pixel, so not inside an if.
float edgeWidth(float x) {
  return max(0.7 * length(vec2(dFdx(x), dFdy(x))), MIN_EDGE_WIDTH);
}

// Half width of a band or toon shadow edge for the value x (Gustavson's aastep)
// 0.7071 is half of the square root of 2, so the soft part is about 1.4 pixels wide whichever way
// the edge runs across the screen. Like edgeWidth, this must run for every pixel.
float softWidth(float x) {
  return max(0.7071 * length(vec2(dFdx(x), dFdy(x))), MIN_EDGE_WIDTH);
}

// A step from 0 to 1 at edge, softened over w on each side
float softStep(float edge, float x, float w) {
  return smoothstep(edge - w, edge + w, x);
}

// Shadow with a sharp edge where the visibility crosses the threshold
// The edge is softened over about a pixel so it does not look jagged.
float shadowStylized(float vis) {
  return softStep(uShadowThreshold, vis, softWidth(vis));
}

// Brightness of the bands at position t, from 0 (dark end) to 1 (lit end)
// Each band is flat, and each edge goes from one band to the next over about 1.4 pixels.
// w is the soft half width from softWidth, worked out by the caller.
float bandBrightness(float t, float w) {
  float first = softStep(uFirstEdge, t, w);
  float second = softStep(uSecondEdge, t, w);
  float brightness = mix(uBandBrightness.x, uBandBrightness.y, first);
  if (uBandCount == 3) {
    brightness = mix(brightness, uBandBrightness.z, second);
  }
  return brightness;
}

// Position in the bands for this pixel, from 0 (dark end) to 1 (lit end)
// N dot L is moved from minus 1 to 1 into 0 to 1 without clamping first, so the side facing
// away from the light still has positions below 0.5.
// The shadow moves this position instead of being multiplied on afterward.
float rampPosition(Surface s, Light l, float shadow) {
  return (dot(s.N, l.L) * 0.5 + 0.5) * shadow;
}

// Toon diffuse: the light falls into flat bands
// Metals keep their base color here, a black toon metal would look wrong.
// The edge width is taken from the position with the raw shadow map value vis, not with the
// blended shadow. The toon shadow already used dFdx and dFdy for its own soft edge, and GLSL
// leaves the change of a change (a derivative of a derivative) undefined, so it can differ
// between graphics cards.
vec3 diffuseStylized(Surface s, Light l, float shadow, float vis) {
  float w = softWidth(rampPosition(s, l, vis));
  return s.baseColor / PI * bandBrightness(rampPosition(s, l, shadow), w) * l.radiance;
}

// Toon highlight: the GGX highlight divided by its peak, cut at a threshold
// GGX is D = a^2 / (pi ((N.H)^2 (a^2 - 1) + 1)^2) with a = roughness^2, and its peak at N.H = 1
// is 1 / (pi a^2). Divided by the peak it goes from 1 in the middle of the highlight toward 0,
// so the threshold sits at the same place for every roughness, and a rougher surface gets a
// larger spot.
vec3 specularStylized(Surface s, Light l, float shadow) {
  float roughness = clamp(s.roughness, 0.0, 1.0);
  float r = max(roughness, TOON_MIN_ROUGHNESS);
  float a = r * r;
  float a2 = a * a;
  float NdotH = clamp(dot(s.N, halfVector(s, l)), 0.0, 1.0);
  float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
  // The ratio can not be above 1, but rounding in a2 - 1 + 1 can push it just over. Then
  // Threshold 1 would still leave a tiny spot in the middle, so it is kept at 1 at most.
  float ratio = min((a2 * a2) / (d * d), 1.0);

  // Soft edge about 1.4 pixels wide, so it is not jagged
  // The soft window slides with the threshold: at 0.5 it is centered on the edge, at 1 it lies
  // fully above the peak, so there is no highlight at all, and at 0 fully below 0, so the whole
  // lit side is covered flat.
  float T = uHighlightThreshold;
  float w = edgeWidth(ratio);
  float mask = smoothstep(T - 2.0 * w * (1.0 - T), T + 2.0 * w * T, ratio);

  // No highlight on the side facing away from the light. Instead of a hard cut at N.L = 0 the
  // highlight fades out over the last 1.4 pixels or so of the lit side.
  float NdotL = dot(s.N, l.L);
  float fade = smoothstep(0.0, 2.0 * edgeWidth(NdotL), NdotL);

  // Rougher surfaces get a dimmer highlight, like on the physical side
  // Dividing by pi makes strength 1 as bright as a white surface facing the light.
  float brightness = uHighlightStrength * (1.0 - roughness) / PI;

  // Metals color their highlight with the base color, non-metals keep it white
  vec3 tint = mix(vec3(1.0), s.baseColor, s.metallic);
  vec3 highlight = mask * fade * brightness * tint * l.radiance * shadow;

  // Optional: a large highlight that reaches past a band edge takes that band's brightness,
  // like a painted toon highlight. Off, it is one clean shape that ends only at N.L = 0.
  // The band is looked up without the shadow (shadow 1), because the highlight already took the
  // shadow once above. Looking it up with the shadow would dim a soft shadow edge twice.
  // It is worked out before the if, because softWidth compares with neighbouring pixels.
  float position = rampPosition(s, l, 1.0);
  float band = bandBrightness(position, softWidth(position));
  if (uHighlightFollowsRamp) {
    highlight *= band;
  }
  return highlight;
}

// Fill light in world direction n from the sky's 9 spherical harmonics numbers
// Ramamoorthi and Hanrahan 2001: each number times its function of the direction (the paper's
// equation 3), added up. The CPU already turned the numbers into fill light (see projectSkyLight
// in src/texture.cpp, which has the same formula; change both together).
// The direction is turned like every environment lookup, and Intensity scales the result. The
// sum can dip a little below 0 opposite a very bright sun, so it is kept at 0 or more.
vec3 skyLightAlong(vec3 n) {
  vec3 d = environmentDirection(n);
  vec3 light = uSkyLight[0] * 0.282095
             + uSkyLight[1] * (0.488603 * d.y)
             + uSkyLight[2] * (0.488603 * d.z)
             + uSkyLight[3] * (0.488603 * d.x)
             + uSkyLight[4] * (1.092548 * d.x * d.y)
             + uSkyLight[5] * (1.092548 * d.y * d.z)
             + uSkyLight[6] * (0.315392 * (3.0 * d.z * d.z - 1.0))
             + uSkyLight[7] * (1.092548 * d.x * d.z)
             + uSkyLight[8] * (0.546274 * (d.x * d.x - d.y * d.y));
  return max(light, vec3(0.0)) * uEnvironmentIntensity;
}

// Toon ambient: soft fill light on the stylized side, one of three choices
// Flat: the ambient color times the base color, the same everywhere. The environment does not
// change it.
// From sky: the sky's fill light from the irradiance map times the base color, like the
// physical ambient but without its Fresnel term, its metal cut and the occlusion. Metals keep
// their base color as in the toon diffuse, and the toon side has no occlusion.
// From sky, banded: the sky's color in the normal direction, but its brightness is put into
// the ramp bands. It reads the sky's 9 numbers instead of the irradiance map: their formula is
// smooth, while the map's small sampling noise bent the band edges on slowly changing skies.
// Position t in the bands is the fill light's brightness divided by the brightest fill light
// of the whole sky, so the brightest direction sits at the lit end. The band brightness then
// times that brightest fill light gives the new brightness, so the lit band is about as bright
// as From sky in its brightest direction.
// Rotation and Intensity act on both sky choices.
vec3 ambientStylized(Surface s) {
  vec3 fill = readEnvironmentMap(uIrradianceMap, s.N, 0.0);
  vec3 smoothFill = skyLightAlong(s.N);
  float smoothBrightness = luminance(smoothFill);
  float brightest = max(uBrightestFill * uEnvironmentIntensity, MIN_FILL);
  // Worked out before the if, because softWidth compares with neighbouring pixels
  float skyPosition = smoothBrightness / brightest;
  float band = bandBrightness(skyPosition, softWidth(skyPosition));

  if (uToonAmbient == TOON_AMBIENT_FLAT) {
    return uAmbientColor * s.baseColor;
  }
  if (uToonAmbient == TOON_AMBIENT_SKY) {
    return fill * s.baseColor;
  }
  // The sky's color with brightness 1, then given the band's brightness
  vec3 skyColor = smoothFill / max(smoothBrightness, MIN_FILL);
  return skyColor * band * brightest * s.baseColor;
}

// No stylized reflections yet, so moving the Reflections slider toward NPR fades them out
vec3 reflectionsStylized(Surface s) {
  return vec3(0.0);
}

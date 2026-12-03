// Stylized side of the hybrid shader
// Toon diffuse in flat bands, a flat highlight whose size follows the roughness, the toon
// ambient, a rim light along the outline and the toon reflections of metals.


// Uniforms used only by the stylized side
uniform int uToonAmbient;           // where the toon ambient comes from, see TOON_AMBIENT_FLAT below
uniform vec3 uAmbientColor;         // flat ambient color, linear
uniform float uBrightestFill;       // luminance of the brightest fill light of the 9 numbers, before Intensity
uniform vec3 uSkyLight[9];          // the sky's fill light as 9 spherical harmonics numbers
uniform int uBandCount;             // 2 or 3 bands in the toon diffuse
uniform float uFirstEdge;           // where the first band edge sits, 0 to 1
uniform float uSecondEdge;          // where the second band edge sits, used only with 3 bands
uniform vec3 uBandBrightness;       // dark, middle and lit band; with 2 bands only x and y are used
uniform vec3 uDarkBandColor;        // color of each band, linear; white leaves the base color as it is
uniform vec3 uMiddleBandColor;      // used only with 3 bands
uniform vec3 uLitBandColor;
uniform bool uAmbientTakesBandColors; // when on, the toon ambient is tinted by the band colors
uniform bool uToonShadowOn;         // when off, the toon side has no cast shadows
uniform float uShadowThreshold;     // visibility where the toon shadow edge sits, 0 to 1
uniform bool uHighlightOn;          // whether the toon highlight is drawn at all
uniform float uHighlightThreshold;  // where the highlight edge sits, 0 to 1
uniform float uHighlightStrength;   // 1 is as bright as a white surface facing the light
uniform bool uHighlightFollowsRamp; // when on, the highlight is dimmed by the ramp band it is in
uniform bool uRimOn;                // whether the rim light is drawn at all
uniform vec3 uRimColor;             // rim color, linear
uniform float uRimWidth;            // how far the rim reaches in from the outline, 0 to 1
uniform float uRimStrength;         // 1 is as bright as a white surface facing the light
uniform bool uRimLitSideOnly;       // when on, the rim shows only where the light reaches
uniform bool uRimUsesNormalMaps;    // when on, the rim uses the toon normal with the normal map
uniform int uToonReflections;       // toon reflections of metals, see TOON_REFLECTIONS_OFF below
uniform float uReflectionShare;     // part of a metal's toon shading the reflection takes, 0 to 1
uniform bool uReflectionEdges;      // when on, the share grows toward the outline (see reflectionShare)
uniform bool uNaturalBlend[7];      // Natural blend on or off for each term (TERM_ numbers below)
uniform float uNaturalSoftness[7];  // each term's extra edge half width at weight 0, 0 to 0.5

// Smallest roughness the stylized highlight uses
// Below about 0.15 the highlight would be smaller than a pixel, so smooth surfaces get a small
// but visible one. Only the highlight uses it, the roughness debug view still shows the real value.
const float TOON_MIN_ROUGHNESS = 0.2;

// Smallest soft edge width
// smoothstep needs its first edge below its second. Where a value does not change between pixels
// (the highlight value of a fully rough surface is the same everywhere) its change is 0, so a tiny
// width is kept.
const float MIN_EDGE_WIDTH = 1e-4;

// Largest width in N.L of the fade at N.L = 0 (see fadeAtTerminator)
const float MAX_FADE_WIDTH = 0.02;

// Entries of the toon ambient menu
// The same numbers are in src/settings.h (TOON_AMBIENT_FLAT and the others); change both together.
const int TOON_AMBIENT_FLAT = 0;
const int TOON_AMBIENT_SKY = 1;
const int TOON_AMBIENT_SKY_BANDED = 2;
const int TOON_AMBIENT_OFF = 3;

// Entries of the toon reflections menu
// The same numbers are in src/settings.h (TOON_REFLECTIONS_OFF and the others); change both together.
const int TOON_REFLECTIONS_OFF = 0;
const int TOON_REFLECTIONS_PLAIN = 1;
const int TOON_REFLECTIONS_STEPPED = 2;

// Place of each term in the Natural blend lists above, the order of the blend sliders
// (the same order as weights in src/settings.h)
const int TERM_SHADOW = 0;
const int TERM_DIFFUSE = 1;
const int TERM_SPECULAR = 2;
const int TERM_AMBIENT = 3;
const int TERM_REFLECTIONS = 4;
const int TERM_RIM = 5;
// The outline is drawn by its own pass (outline.vert and outline.frag), not here, but it has a
// place in the lists so they match the blend sliders
const int TERM_OUTLINE = 6;

// Lowest blur level of the prefiltered map the toon reflections read
// A mirror-smooth metal reading the sharp image breaks the sky into many small islands whose
// edges flicker while the camera moves. From level 2 up the sky is one calm shape. Rougher metals
// (roughness above 0.4 with 6 levels) read their own, blurrier level, so they get broader steps.
const float TOON_MIN_REFLECTION_LEVEL = 2.0;

// Part of the sky's brightest fill light that counts as the lit end of the reflection's steps
// The reflection of one direction is much darker than the fill light, which adds up a whole half
// of the sky around the sun, so with the full value almost everything landed in the dark band.
// Our own pick, tried by eye on the five skies.
const float REFLECTION_REFERENCE = 0.5;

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

// Extra half width of the toon edges of one term (a TERM_ number) for its Hybrid weight w
// With Natural blend on for the term, its edges are wide and soft at low weight and sharpen to
// their usual width at weight 1 (where this is 0). The term's Softness slider sets the width at
// weight 0, in each edge's own units (a ramp position, for example). Off, it is always 0 and
// nothing changes. Each edge then takes the larger of its usual width and this one (max), so 0
// leaves it as it was.
float naturalSoftness(int term, float w) {
  if (uNaturalBlend[term]) {
    return uNaturalSoftness[term] * (1.0 - w);
  }
  return 0.0;
}

// Half width of the toon shadow's soft edge
// Where the visibility jumps from 0 to 1 between two pixels, softWidth gets about 0.7, and the
// window threshold - w to threshold + w would reach past 0 or 1: a fully shadowed pixel would
// get some light (up to about 0.45 at Threshold 0.05). Keeping w at most the distance from the
// threshold to 0 and to 1 keeps visibility 0 fully dark and visibility 1 fully lit.
// The Threshold slider and the preset loader keep the threshold in 0.05 to 0.95, so w is never 0.
// With Natural blend for Shadow the edge is widened for its weight (naturalSoftness) before the cap,
// here, so the toon shadow and the band edges inside it (bandSteps) use the same width.
float shadowWidth(float vis) {
  float w = max(softWidth(vis), naturalSoftness(TERM_SHADOW, uWeightShadow));
  return min(w, min(uShadowThreshold, 1.0 - uShadowThreshold));
}

// Shadow with a sharp edge where the visibility crosses the threshold
// The edge is softened over about a pixel so it does not look jagged.
// With Toon shadow off the toon side has no cast shadows, so every point counts as lit. The if
// is on a uniform, which is the same for every pixel, so softWidth may still run inside it.
float shadowStylized(float vis) {
  if (!uToonShadowOn) {
    return 1.0;
  }
  return softStep(uShadowThreshold, vis, shadowWidth(vis));
}

// The blended shadow (physical mixed with toon by the Shadow slider) at visibility v
// w is the toon edge's half width, given by the caller so that it stays the same for every v.
// With Toon shadow off the toon shadow is 1 everywhere, as in shadowStylized.
float blendedShadowAt(float v, float w) {
  v = clamp(v, 0.0, 1.0);
  if (!uToonShadowOn) {
    return mix(v, 1.0, uWeightShadow);
  }
  return mix(v, softStep(uShadowThreshold, v, w), uWeightShadow);
}

// How much the blended shadow changes from this pixel to the next one in one screen direction
// d is dFdx(vis) or dFdy(vis), the change of the raw shadow map value to the next pixel. GLSL
// works d out from a pair of pixels, and this pixel can be either one of the pair, so the
// neighbour sits at vis + d or at vis - d. Both changes are worked out and the larger one is kept
// (both have the same sign, as the shadow only grows with the visibility).
float shadowChange(float vis, float d, float w) {
  float here = blendedShadowAt(vis, w);
  float ahead = blendedShadowAt(vis + d, w) - here;
  float behind = here - blendedShadowAt(vis - d, w);
  return abs(ahead) > abs(behind) ? ahead : behind;
}

// Brightness of the bands, from the steps across the first and the second band edge
// Each step goes from 0 to 1 over about 1.4 pixels (see bandBrightness below).
float bandBrightnessFromSteps(float first, float second) {
  float brightness = mix(uBandBrightness.x, uBandBrightness.y, first);
  if (uBandCount == 3) {
    brightness = mix(brightness, uBandBrightness.z, second);
  }
  return brightness;
}

// Brightness of the bands at position t, from 0 (dark end) to 1 (lit end)
// Each band is flat, and each edge goes from one band to the next over about 1.4 pixels.
// w is the soft half width from softWidth, worked out by the caller.
float bandBrightness(float t, float w) {
  return bandBrightnessFromSteps(softStep(uFirstEdge, t, w), softStep(uSecondEdge, t, w));
}

// A step between two values, written so that two equal values give exactly that value back
// mix(a, b, f) is a * (1 - f) + b * f, which can be off in the last digit when a and b are the
// same. White bands must give exactly 1, or the default picture would change in a few pixels.
vec3 stepBetween(vec3 a, vec3 b, float f) {
  return a + (b - a) * f;
}

// Color of the bands, from the same steps as bandBrightnessFromSteps
// Each band's color multiplies the base color, like its brightness does. White everywhere gives
// exactly 1, so the picture stays as it was without colors.
vec3 bandColorFromSteps(float first, float second) {
  if (uBandCount == 3) {
    return stepBetween(stepBetween(uDarkBandColor, uMiddleBandColor, first), uLitBandColor, second);
  }
  return stepBetween(uDarkBandColor, uLitBandColor, first);
}

// Brightness times color of the bands, from the same steps as bandBrightnessFromSteps
// Each band gets one gain (its brightness times its color), and the gains are blended across the
// edges. Blending brightness and color separately and multiplying them afterward could make an
// edge brighter than both bands, when one band is darker but whiter and the other brighter but
// greyer (a dark white band of 0.25 and a bright grey band of 0.30: blending them separately gives
// 0.41 halfway, more than both). A blend of the gains stays within the gains of the bands that
// meet at the pixel (all three, where two edges overlap). White bands give the same numbers as
// bandBrightnessFromSteps.
vec3 bandGainFromSteps(float first, float second) {
  vec3 dark = uBandBrightness.x * uDarkBandColor;
  if (uBandCount == 3) {
    vec3 middle = uBandBrightness.y * uMiddleBandColor;
    vec3 lit = uBandBrightness.z * uLitBandColor;
    return mix(mix(dark, middle, first), lit, second);
  }
  vec3 lit = uBandBrightness.y * uLitBandColor;
  return mix(dark, lit, first);
}

// Brightness times color of the bands at position t, like bandBrightness
vec3 bandGain(float t, float w) {
  return bandGainFromSteps(softStep(uFirstEdge, t, w), softStep(uSecondEdge, t, w));
}

// Position in the bands for this pixel, from 0 (dark end) to 1 (lit end)
// N dot L is moved from minus 1 to 1 into 0 to 1 without clamping first, so the side facing
// away from the light still has positions below 0.5.
// The shadow moves this position instead of being multiplied on afterward.
float rampPosition(Surface s, Light l, float shadow) {
  return (dot(s.N, l.L) * 0.5 + 0.5) * shadow;
}

// Steps across the first and the second band edge (x and y) for this pixel, with the shadow
// The position is t = plain * shadow, where plain is the position without the shadow. Its change
// to the next pixel is the change of plain times the shadow, plus plain times the change of the
// shadow (the product rule). The shadow's change is worked out by evaluating the blended shadow
// at this pixel's and at the neighbour's visibility (shadowChange), with the toon edge width held
// fixed. Taking dFdx of the shadow itself would be a change of a change, because the toon shadow
// already used dFdx for its own edge, and GLSL leaves that undefined.
// So a band edge inside a cast shadow's edge is about as soft as that edge, both where the shadow
// fades over many pixels and where it jumps from dark to lit between two pixels.
// A shadow can only lower the band position, never raise it, so each step is kept at or below the
// same step without the shadow. Without this, a surface just below a band edge (the floor at a low
// light) got thin bright lines along its cast shadows. Where nothing is in shadow both steps are
// the same.
// soft is the extra half width of Natural blend for the term that asks (see naturalSoftness):
// both widths take at least that much.
// This must run for every pixel, so not inside an if (dFdx compares with neighbouring pixels).
vec2 bandSteps(Surface s, Light l, float shadow, float vis, float soft) {
  float t = rampPosition(s, l, shadow);
  float plain = rampPosition(s, l, 1.0);
  float plainWidth = max(softWidth(plain), soft);
  float toonWidth = shadowWidth(vis);
  float changeX = dFdx(plain) * shadow + plain * shadowChange(vis, dFdx(vis), toonWidth);
  float changeY = dFdy(plain) * shadow + plain * shadowChange(vis, dFdy(vis), toonWidth);
  float w = max(max(0.7071 * length(vec2(changeX, changeY)), MIN_EDGE_WIDTH), soft);
  float first = min(softStep(uFirstEdge, t, w), softStep(uFirstEdge, plain, plainWidth));
  float second = min(softStep(uSecondEdge, t, w), softStep(uSecondEdge, plain, plainWidth));
  return vec2(first, second);
}

// Toon diffuse: the light falls into flat bands
// Metals keep their base color here, a black toon metal would look wrong.
// Each band's brightness and color multiply together (bandGainFromSteps). A cast shadow lowers the
// position, so it gets the dark band's color in the same way as the side facing away from the
// light. soft is the extra edge width of Natural blend for the Diffuse weight.
vec3 diffuseStylized(Surface s, Light l, float shadow, float vis, float soft) {
  vec2 steps = bandSteps(s, l, shadow, vis, soft);
  return s.baseColor / PI * bandGainFromSteps(steps.x, steps.y) * l.radiance;
}

// Fade from 0 at N.L = 0 to 1 a little way into the lit side, for the highlight and the rim
// The fade runs over about 1.4 pixels, but over at most MAX_FADE_WIDTH of N.L. With a normal map
// N.L can jump a lot between two pixels, and the fade would then dim the highlight far into the
// lit side, not just at its last pixels. On a plain surface the cap only matters on small objects.
// Like edgeWidth, this must run for every pixel.
float fadeAtTerminator(float NdotL) {
  float w = min(2.0 * edgeWidth(NdotL), MAX_FADE_WIDTH);
  return smoothstep(0.0, w, NdotL);
}

// Toon highlight: the GGX highlight divided by its peak, cut at a threshold
// GGX is D = a^2 / (pi ((N.H)^2 (a^2 - 1) + 1)^2) with a = roughness^2, and its peak at N.H = 1
// is 1 / (pi a^2). Divided by the peak it goes from 1 in the middle of the highlight toward 0,
// so the threshold sits at the same place for every roughness, and a rougher surface gets a
// larger spot.
// soft is the extra edge width of Natural blend for the Specular weight, used by the highlight's
// edge and by the band look-up of "Follows ramp bands".
vec3 specularStylized(Surface s, Light l, float shadow, float soft) {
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
  float w = max(edgeWidth(ratio), soft);
  float mask = smoothstep(T - 2.0 * w * (1.0 - T), T + 2.0 * w * T, ratio);

  // No highlight on the side facing away from the light. Instead of a hard cut at N.L = 0 the
  // highlight fades out over the last 1.4 pixels or so of the lit side (see fadeAtTerminator).
  float fade = fadeAtTerminator(dot(s.N, l.L));

  // Rougher surfaces get a dimmer highlight, like on the physical side
  // Dividing by pi makes strength 1 as bright as a white surface facing the light.
  float brightness = uHighlightStrength * (1.0 - roughness) / PI;

  // Metals color their highlight with the base color, non-metals keep it white
  vec3 tint = mix(vec3(1.0), s.baseColor, s.metallic);
  vec3 highlight = mask * fade * brightness * tint * l.radiance * shadow;

  // Optional: a large highlight that reaches past a band edge takes that band's brightness and
  // color, like a painted toon highlight. Off, it is one clean shape that ends only at N.L = 0.
  // The band is looked up without the shadow (shadow 1), because the highlight already took the
  // shadow once above. Looking it up with the shadow would dim a soft shadow edge twice.
  // It is worked out before the if, because softWidth compares with neighbouring pixels.
  float position = rampPosition(s, l, 1.0);
  float positionWidth = max(softWidth(position), soft);
  vec3 band = bandGain(position, positionWidth);
  // With Highlight on unticked there is no toon highlight. It is checked only here, after every
  // edge width above, to leave the lines of the usual highlight as they were.
  if (!uHighlightOn) {
    return vec3(0.0);
  }
  if (uHighlightFollowsRamp) {
    highlight *= band;
  }
  return highlight;
}

// Toon rim light: a bright edge where the surface turns away from the camera
// x = 1 - N.V is 0 where the surface faces the camera and 1 at the outline. The rim covers the
// part where x is above E = 1 - Width, with a soft edge about 1.4 pixels wide.
// The soft window slides with the edge like the highlight's: centered on the edge in between, fully
// above 1 at Width 0, so there is no rim at all, and fully below 0 at Width 1, so the whole side
// facing the camera is covered.
// The rim is added on top and is not multiplied with the base color, so it reads as light from
// behind in the rim's own color. Dividing by pi makes strength 1 as bright as a white surface
// facing the light, like the highlight.
// With "Lit side only" it is dimmed by the shadow and faded out at N.L = 0 in the same way as
// the highlight, so it shows only where the light reaches.
// The edge widths are worked out first, before the if, because they compare with neighbouring
// pixels. The shadow passed in is only multiplied, so no change of a change is taken.
// With Natural blend for Rim the edge gets the extra width soft for the Rim weight, and the rim
// reaches in only Width times the weight: a thin soft sheen at low weight that widens and sharpens
// into the full rim at weight 1.
vec3 rimStylized(Surface s, Light l, float shadow, float soft) {
  float x = 1.0 - max(dot(s.N, s.V), 0.0);
  float w = max(edgeWidth(x), soft);
  float fade = fadeAtTerminator(dot(s.N, l.L));
  if (!uRimOn) {
    return vec3(0.0);
  }
  float reach = uRimWidth;
  if (uNaturalBlend[TERM_RIM]) {
    reach = uRimWidth * uWeightRim;
  }
  float E = 1.0 - reach;
  float mask = smoothstep(E - 2.0 * w * (1.0 - E), E + 2.0 * w * E, x);
  vec3 rim = mask * uRimStrength * uRimColor * l.radiance / PI;
  if (uRimLitSideOnly) {
    rim *= fade * shadow;
  }
  return rim;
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

// Toon ambient: soft fill light on the stylized side, one of three choices, or Off for none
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
//
// With "Ambient takes band colors" on, the ambient is also multiplied by the band color (only
// the color, the brightness is left out) at the pixel's place in the bands. Flat and From sky use
// the diffuse's position with the shadow, so the ambient in a cast shadow turns the dark band's
// color like the diffuse does. From sky, banded uses its own sky position. Without this the
// untinted fill would wash out a colored shadow. Flat and From sky use the same band steps as the
// diffuse (bandSteps). The sky position has no shadow in it, so it needs no such care.
// soft is the extra edge width of Natural blend for the Ambient weight. Only the edges widen (From
// sky, banded and the band-color tint); Flat and From sky have none of their own.
vec3 ambientStylized(Surface s, Light l, float shadow, float vis, float soft) {
  vec3 fill = readEnvironmentMap(uIrradianceMap, s.N, 0.0);
  vec3 smoothFill = skyLightAlong(s.N);
  float smoothBrightness = luminance(smoothFill);
  float brightest = max(uBrightestFill * uEnvironmentIntensity, MIN_FILL);
  // Worked out before the ifs, because softWidth compares with neighbouring pixels
  float skyPosition = smoothBrightness / brightest;
  float skyWidth = max(softWidth(skyPosition), soft);
  float band = bandBrightness(skyPosition, skyWidth);
  vec3 bandWithColor = bandGain(skyPosition, skyWidth);
  vec2 lightSteps = bandSteps(s, l, shadow, vis, soft);

  vec3 tint = vec3(1.0);
  if (uAmbientTakesBandColors) {
    tint = bandColorFromSteps(lightSteps.x, lightSteps.y);
  }

  // Off: no toon ambient at all (checked after the edge widths above)
  if (uToonAmbient == TOON_AMBIENT_OFF) {
    return vec3(0.0);
  }
  if (uToonAmbient == TOON_AMBIENT_FLAT) {
    return uAmbientColor * s.baseColor * tint;
  }
  if (uToonAmbient == TOON_AMBIENT_SKY) {
    return fill * s.baseColor * tint;
  }
  // The sky's color with brightness 1, then given the band's brightness (and with "Ambient takes
  // band colors" its color too, blended together like in the diffuse)
  vec3 skyColor = smoothFill / max(smoothBrightness, MIN_FILL);
  if (uAmbientTakesBandColors) {
    return skyColor * bandWithColor * brightest * s.baseColor;
  }
  return skyColor * band * brightest * s.baseColor;
}

// Blur level of the prefiltered map for the toon reflections: the realistic level (roughness 0
// reads the sharp image, roughness 1 the blurriest), but at least TOON_MIN_REFLECTION_LEVEL
float toonReflectionLevel(float roughness) {
  float level = clamp(roughness, 0.0, 1.0) * float(uPrefilteredMipCount - 1);
  return max(level, TOON_MIN_REFLECTION_LEVEL);
}

// Brightness that counts as the lit end of the reflection's steps: REFLECTION_REFERENCE times the
// sky's brightest fill light (at least MIN_FILL, so a black sky does not divide by 0)
float skyReference() {
  return REFLECTION_REFERENCE * max(uBrightestFill * uEnvironmentIntensity, MIN_FILL);
}

// Position of a sky color c in the ramp's bands for Stepped sky: its brightness divided by the
// reference brightness
float skyStepPosition(vec3 c) {
  return luminance(c) / skyReference();
}

// A sky color c with its brightness cut into the ramp's steps, the hue kept
// The same idea as From sky, banded: the band gain at the position (brightness times band color)
// times the reference gives the new brightness, and the color with brightness 1 gives the hue.
// w is the half width of the step edges, worked out by the caller from the read along the plain
// normal (see stepWidth), so no width is ever taken of a value that already used dFdx.
vec3 skySteps(vec3 c, float w) {
  float reference = skyReference();
  float brightness = luminance(c);
  return c / max(brightness, MIN_FILL) * bandGain(brightness / reference, w) * reference;
}

// Half width of the step edges for a sky color read along the plain normal, about a pixel, plus
// soft (the extra half width of Natural blend, 0 otherwise)
// softWidth compares with neighbouring pixels, so this is only called where every pixel runs it
// (outside ifs, or inside ifs on a uniform, which are the same for every pixel).
float stepWidth(vec3 plainSky, float soft) {
  return max(softWidth(skyStepPosition(plainSky)), soft);
}

// The sky color c as the toon reflection shows it: stepped for Stepped sky, as it is for Plain sky
vec3 toonSky(vec3 c, float w) {
  if (uToonReflections == TOON_REFLECTIONS_STEPPED) {
    return skySteps(c, w);
  }
  return c;
}

// Share of a metal's toon shading that its reflection takes over, s in
// toon metal = (1 - s) x (toon diffuse + toon ambient) + s x reflection
// This keeps the sum at or below the larger of the two parts, the way a real metal's mirror takes
// light that is then not also spread out as diffuse. s is the Reflection share times metallic,
// so non-metals keep their toon shading and get no reflection, and part-metal pixels get part
// of it.
// With "Edges reflect more" the share is raised toward the outline, where a real metal mirrors
// most: share x (1 + (1 - share) x edge), at most 1. edge is the environment Fresnel of the
// realistic side with F0 = 0, which is about 0 where the surface faces the camera and grows toward
// the outline (less on rough surfaces). So a share of 0 stays 0 and a share of 1 stays 1.
// The caller passes the surface with the plain normal, like for the reflection itself.
// Off gives 0, so nothing is taken away.
float reflectionShare(Surface s) {
  if (uToonReflections == TOON_REFLECTIONS_OFF) {
    return 0.0;
  }
  float share = uReflectionShare;
  if (uReflectionEdges) {
    float NdotV = clamp(dot(s.N, s.V), 0.0, 1.0);
    float roughness = clamp(s.roughness, 0.0, 1.0);
    float edge = environmentFresnel(vec3(0.0), NdotV, roughness).r;
    share = share * (1.0 + (1.0 - share) * edge);
  }
  return clamp(share, 0.0, 1.0) * s.metallic;
}

// Toon reflections: the sky seen in a metal, read like the realistic reflection but blurrier
// (toonReflectionLevel) and, for Stepped sky, cut into the ramp's steps (toonSky)
// The reflection is multiplied by share (from reflectionShare, metallic already in it) times the
// base color, as a metal reflects its own color. Non-metals have a share of 0. The toon side has
// no occlusion here, like its ambient. The caller passes the surface with the plain normal: the
// bumps of a normal map would fray every step border.
// Off gives no reflection, so moving the Reflections slider toward NPR fades the realistic one out.
vec3 reflectionsStylized(Surface s, float share) {
  if (uToonReflections == TOON_REFLECTIONS_OFF) {
    return vec3(0.0);
  }
  vec3 R = reflect(-s.V, s.N);
  vec3 sky = readEnvironmentMap(uPrefilteredMap, R, toonReflectionLevel(s.roughness));
  return share * s.baseColor * toonSky(sky, stepWidth(sky, 0.0));
}

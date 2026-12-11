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
uniform bool uHighlightFollowsRamp; // when on, the highlight takes its band's brightness and color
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
// Below about 0.15 the highlight would be smaller than a pixel, so 0.2 keeps it visible
const float TOON_MIN_ROUGHNESS = 0.2;

// Smallest soft edge width
// smoothstep needs its first edge below its second, also where a value is the same in every pixel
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
// The sharp image breaks the sky into small islands that flicker while the camera moves
const float TOON_MIN_REFLECTION_LEVEL = 2.0;

// Part of the sky's brightest fill light that counts as the lit end of the reflection's steps
// 0.5 was picked by eye
const float REFLECTION_REFERENCE = 0.5;

// Smallest brightness the banded ambient divides by
// A black sky (or Intensity 0) would otherwise divide by 0.
const float MIN_FILL = 1e-6;


// Brightness of a linear color as the eye sees it, with the Rec. 709 luminance weights
// The same weights are in src/texture.cpp, where the brightest fill light is found.
float luminance(vec3 c) {
  return dot(c, vec3(0.2126, 0.7152, 0.0722));
}


// Half width of a soft edge for the value x, about 0.7 pixels
// w = 0.7 x length(dFdx(x), dFdy(x)), the change of x per pixel
// dFdx and dFdy compare with neighbouring pixels, so this must run for every pixel:
// outside ifs (an if on a uniform is fine), and never on a value that already used dFdx
float edgeWidth(float x) {
  return max(0.7 * length(vec2(dFdx(x), dFdy(x))), MIN_EDGE_WIDTH);
}

// Half width of a band or toon shadow edge for the value x
// 0.7071 = sqrt(2) / 2, so the soft part is about 1.4 pixels wide whichever way the edge runs
float softWidth(float x) {
  return max(0.7071 * length(vec2(dFdx(x), dFdy(x))), MIN_EDGE_WIDTH);
}

// A step from 0 to 1 at edge, softened over w on each side
float softStep(float edge, float x, float w) {
  return smoothstep(edge - w, edge + w, x);
}

// Extra half width of the toon edges of one term (a TERM_ number) at Hybrid weight w
// Natural blend: softness x (1 - w), wide at low weight and 0 at weight 1; off, always 0
float naturalSoftness(int term, float w) {
  if (uNaturalBlend[term]) {
    return uNaturalSoftness[term] * (1.0 - w);
  }
  return 0.0;
}

// Half width of the toon shadow's soft edge, widened by Natural blend for Shadow
// Capped at the distance from the threshold to 0 and to 1,
// so visibility 0 stays fully dark and visibility 1 fully lit
float shadowWidth(float vis) {
  float w = max(softWidth(vis), naturalSoftness(TERM_SHADOW, uWeightShadow));
  return min(w, min(uShadowThreshold, 1.0 - uShadowThreshold));
}

// Toon shadow: a sharp edge where the visibility crosses the threshold, softened over about a pixel
// With Toon shadow off every point counts as lit
float shadowStylized(float vis) {
  if (!uToonShadowOn) {
    return 1.0;
  }
  return softStep(uShadowThreshold, vis, shadowWidth(vis));
}

// Blended shadow (physical mixed with toon by the Shadow slider) at visibility v
// w is the toon edge's half width, held fixed by the caller
float blendedShadowAt(float v, float w) {
  v = clamp(v, 0.0, 1.0);
  if (!uToonShadowOn) {
    return mix(v, 1.0, uWeightShadow);
  }
  return mix(v, softStep(uShadowThreshold, v, w), uWeightShadow);
}

// Change of the blended shadow to the next pixel in one screen direction, d = dFdx(vis) or dFdy(vis)
// The neighbour sits at vis + d or vis - d, so both are tried and the larger change is kept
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
// Each band has one gain (brightness x color) and the gains are blended across the edges
// Blending brightness and color separately could make an edge brighter than both bands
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
// Ramp position: (N.L x 0.5 + 0.5) x shadow
// N.L is not clamped first, so the side facing away from the light has positions below 0.5
float rampPosition(Surface s, Light l, float shadow) {
  return (dot(s.N, l.L) * 0.5 + 0.5) * shadow;
}

// Steps across the first and the second band edge (x and y) for this pixel, with the shadow
// soft is the extra half width of Natural blend (see naturalSoftness)
vec2 bandSteps(Surface s, Light l, float shadow, float vis, float soft) {
  float t = rampPosition(s, l, shadow);
  float plain = rampPosition(s, l, 1.0);
  float plainWidth = max(softWidth(plain), soft);
  float toonWidth = shadowWidth(vis);
  // Change of t = plain x shadow per pixel: change of plain x shadow + plain x change of shadow
  float changeX = dFdx(plain) * shadow + plain * shadowChange(vis, dFdx(vis), toonWidth);
  float changeY = dFdy(plain) * shadow + plain * shadowChange(vis, dFdy(vis), toonWidth);
  float w = max(max(0.7071 * length(vec2(changeX, changeY)), MIN_EDGE_WIDTH), soft);
  // A shadow only lowers the position, so each step stays at or below the step without the shadow
  float first = min(softStep(uFirstEdge, t, w), softStep(uFirstEdge, plain, plainWidth));
  float second = min(softStep(uSecondEdge, t, w), softStep(uSecondEdge, plain, plainWidth));
  return vec2(first, second);
}

// Toon diffuse: the light falls into flat bands
// baseColor / pi x band gain x radiance; metals keep their base color here
vec3 diffuseStylized(Surface s, Light l, float shadow, float vis, float soft) {
  vec2 steps = bandSteps(s, l, shadow, vis, soft);
  return s.baseColor / PI * bandGainFromSteps(steps.x, steps.y) * l.radiance;
}

// Fade from 0 at N.L = 0 to 1 a little way into the lit side, for the highlight and the rim
// About 1.4 pixels wide, but at most MAX_FADE_WIDTH of N.L: with a normal map N.L can jump
// between two pixels and the fade would dim the highlight far into the lit side
float fadeAtTerminator(float NdotL) {
  float w = min(2.0 * edgeWidth(NdotL), MAX_FADE_WIDTH);
  return smoothstep(0.0, w, NdotL);
}

// Toon highlight: GGX divided by its peak, D / D(N.H = 1), cut at a threshold
// The ratio is 1 in the middle of the highlight for every roughness; rougher gives a larger spot
vec3 specularStylized(Surface s, Light l, float shadow, float soft) {
  float roughness = clamp(s.roughness, 0.0, 1.0);
  float r = max(roughness, TOON_MIN_ROUGHNESS);
  float a = r * r;
  float a2 = a * a;
  float NdotH = clamp(dot(s.N, halfVector(s, l)), 0.0, 1.0);
  float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
  // ratio = a^4 / ((N.H)^2 (a^2 - 1) + 1)^2, with a = roughness^2
  // Rounding can push it just over 1, so it is kept at 1 at most
  float ratio = min((a2 * a2) / (d * d), 1.0);

  // Soft edge about 1.4 pixels wide
  // The window slides with the threshold: no highlight at 1, the whole lit side at 0
  float T = uHighlightThreshold;
  float w = max(edgeWidth(ratio), soft);
  float mask = smoothstep(T - 2.0 * w * (1.0 - T), T + 2.0 * w * T, ratio);

  // No highlight on the side facing away from the light (see fadeAtTerminator)
  float fade = fadeAtTerminator(dot(s.N, l.L));

  // Rougher surfaces get a dimmer highlight, like on the physical side
  // Dividing by pi makes strength 1 as bright as a white surface facing the light.
  float brightness = uHighlightStrength * (1.0 - roughness) / PI;

  // Metals color their highlight with the base color, non-metals keep it white
  vec3 tint = mix(vec3(1.0), s.baseColor, s.metallic);
  vec3 highlight = mask * fade * brightness * tint * l.radiance * shadow;

  // Follows ramp bands: the highlight takes the brightness and color of the band it is in
  // Looked up without the shadow, which the highlight already took above
  float position = rampPosition(s, l, 1.0);
  float positionWidth = max(softWidth(position), soft);
  vec3 band = bandGain(position, positionWidth);
  // Highlight off: checked only here, after every edge width (see edgeWidth)
  if (!uHighlightOn) {
    return vec3(0.0);
  }
  if (uHighlightFollowsRamp) {
    highlight *= band;
  }
  return highlight;
}

// Toon rim light: a bright edge where the surface turns away from the camera
// x = 1 - N.V, and the rim covers x above E = 1 - Width, with a soft edge
// Added on top in the rim's own color, not multiplied with the base color
vec3 rimStylized(Surface s, Light l, float shadow, float soft) {
  float x = 1.0 - max(dot(s.N, s.V), 0.0);
  // Edge widths first, before the ifs (see edgeWidth)
  float w = max(edgeWidth(x), soft);
  float fade = fadeAtTerminator(dot(s.N, l.L));
  if (!uRimOn) {
    return vec3(0.0);
  }
  // Natural blend for Rim: the rim reaches in only Width x weight
  float reach = uRimWidth;
  if (uNaturalBlend[TERM_RIM]) {
    reach = uRimWidth * uWeightRim;
  }
  float E = 1.0 - reach;
  float mask = smoothstep(E - 2.0 * w * (1.0 - E), E + 2.0 * w * E, x);
  vec3 rim = mask * uRimStrength * uRimColor * l.radiance / PI;
  // Lit side only: dimmed by the shadow and faded out at N.L = 0
  if (uRimLitSideOnly) {
    rim *= fade * shadow;
  }
  return rim;
}

// Fill light in world direction n from the sky's 9 spherical harmonics numbers
// Each number times its function of the direction, added up
// The same constants are in skyLightBasis in src/texture.cpp; change both together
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
  // The sum can dip a little below 0 opposite a very bright sun
  return max(light, vec3(0.0)) * uEnvironmentIntensity;
}

// Toon ambient: soft fill light on the stylized side
// Flat: ambient color x base color. From sky: irradiance map x base color.
// From sky, banded: the sky's color, its brightness put into the ramp bands
// With "Ambient takes band colors" it is also multiplied by the band color at the pixel
vec3 ambientStylized(Surface s, Light l, float shadow, float vis, float soft) {
  vec3 fill = readEnvironmentMap(uIrradianceMap, s.N, 0.0);
  // Banded reads the sky's 9 numbers: smooth, while the map's sampling noise bent the band edges
  vec3 smoothFill = skyLightAlong(s.N);
  float smoothBrightness = luminance(smoothFill);
  float brightest = max(uBrightestFill * uEnvironmentIntensity, MIN_FILL);
  // Sky position: fill brightness / brightest fill light of the whole sky
  // Worked out before the ifs, like every edge width (see edgeWidth)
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
  // From sky, banded: sky color at brightness 1 x band x brightest fill x base color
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

// A sky color c with its brightness cut into the ramp's steps
// c / max(brightness, MIN_FILL) x band gain(brightness / reference) x reference
// w comes from the caller (see stepWidth)
vec3 skySteps(vec3 c, float w) {
  float reference = skyReference();
  float brightness = luminance(c);
  return c / max(brightness, MIN_FILL) * bandGain(brightness / reference, w) * reference;
}

// Half width of the step edges for a sky color read along the plain normal, at least soft
// Taken of the plain read, so never of a value that already used dFdx (see edgeWidth)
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

// Share s of a metal's toon shading that its reflection takes over:
// toon metal = (1 - s) x (toon diffuse + toon ambient) + s x reflection
// s = metallic x clamp(share x (1 + (1 - share) x edge), 0, 1), share = Reflection share slider
// Edges reflect more: edge = environment Fresnel with F0 = 0 (0 with Reflection edges off)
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

// Toon reflections: the sky seen in a metal, read at a blurrier level and, for Stepped sky,
// cut into the ramp's steps: share x base color x toon sky
// The caller passes the plain normal: the bumps of a normal map would fray every step border
vec3 reflectionsStylized(Surface s, float share) {
  if (uToonReflections == TOON_REFLECTIONS_OFF) {
    return vec3(0.0);
  }
  vec3 R = reflect(-s.V, s.N);
  vec3 sky = readEnvironmentMap(uPrefilteredMap, R, toonReflectionLevel(s.roughness));
  return share * s.baseColor * toonSky(sky, stepWidth(sky, 0.0));
}

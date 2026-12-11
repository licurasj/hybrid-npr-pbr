// Physical side of the hybrid shader
// Cook-Torrance specular and Lambert diffuse for the glTF material,
// plus fill light and reflections from the environment image


// Smallest roughness the physical terms use
// At 0 the highlight is one endlessly bright point and the formulas divide by zero
const float MIN_ROUGHNESS = 0.05;

// Largest value of the physical highlight, before it is blended and summed
// Half floats stop at 65504, so a very sharp highlight is capped below that
const float MAX_SPECULAR = 60000.0;


// alpha = roughness^2, with roughness kept at MIN_ROUGHNESS or more
float alphaFromRoughness(float roughness) {
  float r = clamp(roughness, MIN_ROUGHNESS, 1.0);
  return r * r;
}

// F0: light reflected when the surface is seen straight on
// Non-metals 0.04, metals their base color
vec3 baseReflectance(Surface s) {
  return mix(vec3(0.04), s.baseColor, s.metallic);
}

// Schlick Fresnel: F = F0 + (1 - F0) (1 - V.H)^5
// More light is reflected at grazing angles
vec3 fresnelSchlick(vec3 F0, float VdotH) {
  return F0 + (1.0 - F0) * pow(1.0 - VdotH, 5.0);
}

// GGX distribution: D = a^2 / (pi ((N.H)^2 (a^2 - 1) + 1)^2)
// How many tiny facets point along the half vector
float distributionGGX(float NdotH, float a) {
  float a2 = a * a;
  float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
  return a2 / (PI * d * d);
}

// Smith visibility (height-correlated), already times N.L
// Vis = G / (4 N.L N.V): facets hiding each other, with the divisor built in
// N.L is multiplied in before the division,
// because for very small N.L and N.V the division alone could overflow
float visibilitySmithTimesNdotL(float NdotL, float NdotV, float a) {
  float a2 = a * a;
  float viewPart = NdotL * sqrt(NdotV * NdotV * (1.0 - a2) + a2);
  float lightPart = NdotV * sqrt(NdotL * NdotL * (1.0 - a2) + a2);
  float denominator = viewPart + lightPart;
  // Nothing to divide by
  if (denominator <= 0.0) {
    return 0.0;
  }
  return 0.5 * NdotL / denominator;
}


// Physical shadow: the soft edge as it is
float shadowPhysical(float vis) {
  return vis;
}

// Lambert diffuse: (1 - F) (1 - metallic) baseColor / pi x N.L
// Only the non-metal part has a diffuse color
// (1 - F): light reflected at the surface does not enter it (F0 = 0.04 here)
vec3 diffusePhysical(Surface s, Light l, float shadow) {
  float NdotL = dot(s.N, l.L);
  // Light is behind the surface
  if (NdotL <= 0.0) {
    return vec3(0.0);
  }
  vec3 H = halfVector(s, l);
  float VdotH = clamp(dot(s.V, H), 0.0, 1.0);
  vec3 F = fresnelSchlick(vec3(0.04), VdotH);
  vec3 weight = (1.0 - F) * (1.0 - s.metallic);
  return weight * s.baseColor / PI * NdotL * l.radiance * shadow;
}

// Cook-Torrance: D x Vis x F
vec3 specularPhysical(Surface s, Light l, float shadow) {
  float NdotL = dot(s.N, l.L);
  float NdotV = dot(s.N, s.V);
  // No highlight when the light or the camera is behind the surface
  if (NdotL <= 0.0 || NdotV <= 0.0) {
    return vec3(0.0);
  }
  vec3 H = halfVector(s, l);
  float NdotH = clamp(dot(s.N, H), 0.0, 1.0);
  float VdotH = clamp(dot(s.V, H), 0.0, 1.0);
  float a = alphaFromRoughness(s.roughness);

  // The three terms
  float D = distributionGGX(NdotH, a);
  float visTimesNdotL = visibilitySmithTimesNdotL(NdotL, NdotV, a);
  vec3 F = fresnelSchlick(baseReflectance(s), VdotH);
  vec3 specular = D * visTimesNdotL * F * l.radiance * shadow;
  // Cap for the HDR picture
  return min(specular, vec3(MAX_SPECULAR));
}

// Fresnel for light from the whole environment: N.V takes the place of V.H
// F = F0 + (max(1 - roughness, F0) - F0) (1 - N.V)^5
// Rough surfaces brighten less at the edges
vec3 fresnelSchlickRoughness(vec3 F0, float NdotV, float roughness) {
  return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(1.0 - NdotV, 5.0);
}

// Maps made from the environment, for the prefiltered method
uniform samplerCube uIrradianceMap;   // texture unit 6, fill light for each normal direction
uniform samplerCube uPrefilteredMap;  // texture unit 7, one mip level per roughness step
uniform sampler2D uBrdfLookupTable;   // texture unit 8, A and B for each N.V and roughness
uniform int uPrefilteredMipCount;

// Which method the fill light and the reflections use: 0 simple, 1 prefiltered
// src/settings.h has the same numbers (METHOD_SIMPLE, METHOD_PREFILTERED); change both together.
uniform int uEnvironmentMethod;
const int METHOD_SIMPLE = 0;

// Mip level the simple fill light is read from, counted down from the smallest level
// The 2 x 2 level: the average light, but it still changes with the direction
const float FILL_LEVELS_FROM_TOP = 2.0;


// How much of the environment a surface with base reflectance F0 reflects, prefiltered method
// One bounce: F_one = F A + B, F from fresnelSchlickRoughness, A and B from the lookup table
// Light bouncing between the facets again is added back (multi-bounce):
// E_ms F_one F_avg / (1 - F_avg E_ms), E_ms = 1 - (A + B), F_avg = F0 + (1 - F0) / 21
vec3 environmentFresnel(vec3 F0, float NdotV, float roughness) {
  vec2 ab = texture(uBrdfLookupTable, vec2(NdotV, roughness)).rg;
  vec3 FssEss = fresnelSchlickRoughness(F0, NdotV, roughness) * ab.x + ab.y;
  float Ems = 1.0 - (ab.x + ab.y);
  vec3 Favg = F0 + (1.0 - F0) / 21.0;
  vec3 FmsEms = Ems * FssEss * Favg / (1.0 - Favg * Ems);
  return FssEss + FmsEms;
}

// Ambient: (1 - F) (1 - metallic) baseColor x fill light x occlusion, F with F0 = 0.04
// Simple: the fill light is a very blurred environment sample along the normal
// Prefiltered: the irradiance map, which is already divided by pi
vec3 ambientPhysical(Surface s) {
  float NdotV = clamp(dot(s.N, s.V), 0.0, 1.0);
  float roughness = clamp(s.roughness, 0.0, 1.0);
  if (uEnvironmentMethod == METHOD_SIMPLE) {
    vec3 F = fresnelSchlickRoughness(vec3(0.04), NdotV, roughness);
    float fillLevel = float(uEnvironmentMipCount) - FILL_LEVELS_FROM_TOP;
    return (1.0 - F) * (1.0 - s.metallic) * s.baseColor * sampleEnvironment(s.N, fillLevel) * s.occlusion;
  }
  vec3 F = environmentFresnel(vec3(0.04), NdotV, roughness);
  vec3 fill = readEnvironmentMap(uIrradianceMap, s.N, 0.0);
  return (1.0 - F) * (1.0 - s.metallic) * s.baseColor * fill * s.occlusion;
}

// Reflections: F x environment along the mirrored camera direction x occlusion
// Rougher surfaces read a blurrier mip level
// Simple: the ordinary mip levels, F is the Fresnel above with the mixed F0
// Prefiltered: the prefiltered map, F is the environment Fresnel of non-metal and metal mixed
vec3 reflectionsPhysical(Surface s) {
  float NdotV = clamp(dot(s.N, s.V), 0.0, 1.0);
  float roughness = clamp(s.roughness, 0.0, 1.0);
  vec3 R = reflect(-s.V, s.N);
  if (uEnvironmentMethod == METHOD_SIMPLE) {
    float level = roughness * float(uEnvironmentMipCount - 1);
    vec3 F = fresnelSchlickRoughness(baseReflectance(s), NdotV, roughness);
    return F * sampleEnvironment(R, level) * s.occlusion;
  }
  vec3 dielectric = environmentFresnel(vec3(0.04), NdotV, roughness);
  vec3 metal = environmentFresnel(s.baseColor, NdotV, roughness);
  vec3 F = mix(dielectric, metal, s.metallic);
  float level = roughness * float(uPrefilteredMipCount - 1);
  return F * readEnvironmentMap(uPrefilteredMap, R, level) * s.occlusion;
}

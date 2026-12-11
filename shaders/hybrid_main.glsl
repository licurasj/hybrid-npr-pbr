// Main part of the hybrid shader
// Builds the surface and the light, then mixes the physical and stylized version of each term.


in vec3 worldPos;
in vec3 worldNormal;
in vec4 worldTangent;  // the way U grows, w says which way the bitangent points
in vec2 texCoord;
in vec2 texCoord1;
in vec4 vertexColor;  // glTF vertex color, white when the mesh has none

out vec4 fragColor;


// World-space normal with the normal map, from the plain normal N, the map's texel and its UV
// n = normalize((texel x 2 - 1) x (scale, scale, 1)), in tangent space:
// x along the tangent (the way U grows), y along the bitangent, z out of the surface
// bitangent = cross(normal, tangent) x side, the tangent's fourth number
vec3 mappedNormal(vec3 N, vec3 texel, vec2 uv) {
  vec3 n = normalize(worldNormal);
  vec3 tangent = worldTangent.xyz;
  float side = worldTangent.w;
  if (side == 0.0) {
    // No tangents in the file (side 0): tangent from how position and UV change per pixel
    // Every vertex of the mesh has side 0, so all its pixels come here together, as dFdx needs
    vec3 dpdx = dFdx(worldPos);
    vec3 dpdy = dFdy(worldPos);
    vec2 duvdx = dFdx(uv);
    vec2 duvdy = dFdy(uv);
    float det = duvdx.x * duvdy.y - duvdy.x * duvdx.y;
    if (det == 0.0) {
      // The texture coordinates span no area across the pixel (or the mesh has none)
      return N;
    }
    // dPdu is the tangent; V grows down the image, so the bitangent runs along -dPdv
    tangent = (dpdx * duvdy.y - dpdy * duvdx.y) / det;
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;
    side = (dot(cross(n, tangent), -dpdv) < 0.0) ? -1.0 : 1.0;
  }
  // Tangent straightened to a right angle with the normal (one Gram-Schmidt step)
  vec3 t = tangent - n * dot(n, tangent);
  // A tangent of length 0 or one that runs along the normal leaves almost nothing after the step
  // above. There is no direction to bend the normal in then, so the plain normal is kept.
  if (length(t) <= 0.001 * length(tangent)) {
    return N;
  }
  t = normalize(t);
  vec3 b = cross(n, t) * side;
  // Back face: all three turned around, like the plain normal in main
  if (!gl_FrontFacing) {
    n = -n;
    t = -t;
    b = -b;
  }
  // glTF scale times the strength slider, on x and y only
  float scale = uNormalScale * uNormalStrength;
  vec3 tangentSpace = normalize((texel * 2.0 - 1.0) * vec3(scale, scale, 1.0));
  return normalize(tangentSpace.x * t + tangentSpace.y * b + tangentSpace.z * n);
}


// Reflections for Natural blend: the realistic reflection of a metal turns into the toon one
// Mixing the two pictures would show two suns at weight 0.5, so the metal part is one reflection,
// with blur level, normal, Fresnel part and steps all moving with the weight w
// s is the realistic surface, mirror the toon surface with the plain normal
vec3 reflectionsNatural(Surface s, Surface mirror, float share, float w, float soft) {
  float NdotV = clamp(dot(s.N, s.V), 0.0, 1.0);
  float roughness = clamp(s.roughness, 0.0, 1.0);
  vec3 dielectric = environmentFresnel(vec3(0.04), NdotV, roughness);
  vec3 metal = environmentFresnel(s.baseColor, NdotV, roughness);
  float physicalLevel = roughness * float(uPrefilteredMipCount - 1);
  float toonLevel = toonReflectionLevel(roughness);

  // Non-metal part, fading out like in the plain mix
  vec3 physicalSky = readEnvironmentMap(uPrefilteredMap, reflect(-s.V, s.N), physicalLevel);
  vec3 nonMetal = (1.0 - s.metallic) * dielectric * s.occlusion * physicalSky * (1.0 - w);

  // Metal part, turning into the toon reflection
  vec3 plainSky = readEnvironmentMap(uPrefilteredMap, reflect(-s.V, mirror.N), toonLevel);
  // Step width from the read along the plain normal: the mapped normal may already use dFdx
  float stepEdge = stepWidth(plainSky, soft);
  // Halfway between two opposite normals (an odd normal map) the mix is 0 and has no direction,
  // so the plain normal is used there
  vec3 between = mix(s.N, mirror.N, w);
  vec3 N = mirror.N;
  if (dot(between, between) > 1e-8) {
    N = normalize(between);
  }
  // The one reflection: read along the blended normal, then steps and Fresnel part by w
  vec3 sky = readEnvironmentMap(uPrefilteredMap, reflect(-s.V, N), mix(physicalLevel, toonLevel, w));
  vec3 shaped = mix(sky, toonSky(sky, stepEdge), w);
  vec3 F = mix(s.metallic * metal * s.occlusion, share * s.baseColor, w);
  vec3 metalPart = F * shaped;
  return metalPart + nonMetal;
}


void main() {
  // Inputs every term receives
  Surface s;
  s.position = worldPos;
  s.N = normalize(worldNormal);
  // The back of a double-sided surface is lit like its front, so its normal is turned around.
  // Single-sided surfaces have their back faces culled, so for them this never happens.
  if (!gl_FrontFacing) {
    s.N = -s.N;
  }
  // The plain normal is kept for the shadow lookup (see below)
  vec3 plainN = s.N;
  s.V = normalize(uCameraPos - worldPos);
  // Each texture reads the first or the second set of texture coordinates
  vec2 baseColorUV = (uBaseColorUVSet == 1) ? texCoord1 : texCoord;
  vec2 metallicRoughnessUV = (uMetallicRoughnessUVSet == 1) ? texCoord1 : texCoord;
  vec4 baseColorTexel = texture(uBaseColorTexture, baseColorUV);
  // As in glTF, the base color is the texture times the factor times the vertex color
  s.baseColor = baseColorTexel.rgb * uBaseColor * vertexColor.rgb;

  // Cut-out: alpha = texture alpha x factor alpha x vertex color alpha, not drawn below the cutoff
  // Smooth edges: coverage = (alpha - cutoff) / fwidth(alpha) + 0.5, from empty to full over
  // about one pixel (alpha to coverage); where alpha does not change the plain rule is used
  // fwidth is taken outside the if, because it compares with neighbouring pixels
  float alpha = baseColorTexel.a * uBaseColorAlpha * vertexColor.a;
  float alphaChange = fwidth(alpha);
  float coverage = (alpha < uAlphaCutoff) ? 0.0 : 1.0;
  if (uSmoothCutoutEdges == 1 && alphaChange >= 1e-4) {
    coverage = (alpha - uAlphaCutoff) / alphaChange + 0.5;
  }
  // The pixel is left out only at the end of main, after every texture read: texture reads also
  // compare with neighbouring pixels to pick the image size, and a neighbour that has already
  // stopped would leave them without one.

  // Roughness (green) and metallic (blue) texture, then occlusion (red)
  vec4 metallicRoughness = texture(uMetallicRoughnessTexture, metallicRoughnessUV);
  s.roughness = metallicRoughness.g * uRoughness;
  s.metallic = metallicRoughness.b * uMetallic;
  vec2 occlusionUV = (uOcclusionUVSet == 1) ? texCoord1 : texCoord;
  float occlusionValue = texture(uOcclusionTexture, occlusionUV).r;
  s.occlusion = mix(1.0, occlusionValue, uOcclusionStrength);

  // Glow is the same on both sides, so it is added after the blend
  vec2 emissiveUV = (uEmissiveUVSet == 1) ? texCoord1 : texCoord;
  vec3 emissive = texture(uEmissiveTexture, emissiveUV).rgb * uEmissiveFactor;

  // Normal map. Each side's switch says whether its lighting uses the mapped normal or the plain
  // one, so the toon side gets its own copy of the surface. Without a map both keep the plain
  // normal, so models without one look exactly as before.
  Surface toon = s;
  if (uHasNormalMap == 1 && (uRealisticNormalMaps == 1 || uToonNormalMaps == 1)) {
    vec2 normalUV = (uNormalUVSet == 1) ? texCoord1 : texCoord;
    vec3 mapped = mappedNormal(s.N, texture(uNormalTexture, normalUV).rgb, normalUV);
    if (uRealisticNormalMaps == 1) {
      s.N = mapped;
    }
    if (uToonNormalMaps == 1) {
      toon.N = mapped;
    }
  }

  Light l;
  l.L = normalize(uLightDir);
  l.radiance = uLightRadiance;

  // How much of the direct light reaches this point, from the shadow map
  // The light's own terms take it; the sky's fill light and reflections are not dimmed by it
  // The lookup uses the plain normal: the bumps of a normal map would add speckles
  float vis = shadowVisibility(s.position, plainN);

  // Blend each term, 0 is physical and 1 is stylized
  // With Natural blend on for a term, its stylized side gets extra soft edges for its own weight
  // (0 otherwise, see naturalSoftness); the toon shadow takes its own inside shadowWidth.
  float shadow = mix(shadowPhysical(vis), shadowStylized(vis), uWeightShadow);
  float diffuseSoft = naturalSoftness(TERM_DIFFUSE, uWeightDiffuse);
  float specularSoft = naturalSoftness(TERM_SPECULAR, uWeightSpecular);
  float ambientSoft = naturalSoftness(TERM_AMBIENT, uWeightAmbient);
  float rimSoft = naturalSoftness(TERM_RIM, uWeightRim);
  // The physical terms light the surface s, the stylized terms the surface toon (they differ only
  // in the normal, see the normal map above).
  vec3 diffuse = mix(diffusePhysical(s, l, shadow), diffuseStylized(toon, l, shadow, vis, diffuseSoft),
                     uWeightDiffuse);
  vec3 specular = mix(specularPhysical(s, l, shadow), specularStylized(toon, l, shadow, specularSoft),
                      uWeightSpecular);
  vec3 ambient = mix(ambientPhysical(s), ambientStylized(toon, l, shadow, vis, ambientSoft), uWeightAmbient);
  // The toon reflections always use the plain normal (see reflectionsStylized)
  Surface mirror = toon;
  mirror.N = plainN;
  // With toon reflections on, a metal's toon diffuse and ambient give the reflection its share
  // (see reflectionShare). They are worked out again here, so that with toon reflections off the
  // lines above give exactly the same numbers as before.
  float share = reflectionShare(mirror);
  if (uToonReflections != TOON_REFLECTIONS_OFF) {
    float keep = 1.0 - share;
    diffuse = mix(diffusePhysical(s, l, shadow), diffuseStylized(toon, l, shadow, vis, diffuseSoft) * keep,
                  uWeightDiffuse);
    ambient = mix(ambientPhysical(s), ambientStylized(toon, l, shadow, vis, ambientSoft) * keep,
                  uWeightAmbient);
  }
  // Natural blend for Reflections morphs between the ends (reflectionsNatural)
  // Otherwise, or with nothing to morph into or the Simple method, the two are mixed as before
  bool morph = uNaturalBlend[TERM_REFLECTIONS] &&
               uToonReflections != TOON_REFLECTIONS_OFF && uReflectionShare > 0.0 &&
               uEnvironmentMethod != METHOD_SIMPLE &&
               uWeightReflections > 0.0 && uWeightReflections < 1.0;
  vec3 reflections = mix(reflectionsPhysical(s), reflectionsStylized(mirror, share), uWeightReflections);
  // A pixel with no metal keeps the plain mix exactly, so Natural blend changes only metals. The
  // morph counts as much as the Reflection share, so a small share is close to the plain mix.
  if (morph) {
    vec3 natural = reflectionsNatural(s, mirror, share, uWeightReflections,
                                      naturalSoftness(TERM_REFLECTIONS, uWeightReflections));
    if (s.metallic > 0.0) {
      reflections = mix(reflections, natural, uReflectionShare);
    }
  }
  // The rim light has no physical version, so its blend goes from no rim at 0 to the full rim at 1
  // Plain normal unless Rim uses normal maps is ticked: bumps break the rim into specks
  Surface rimSurface = toon;
  if (!uRimUsesNormalMaps) {
    rimSurface.N = plainN;
  }
  vec3 rim = mix(vec3(0.0), rimStylized(rimSurface, l, shadow, rimSoft), uWeightRim);

  // Debug views show one value on its own, in the same order as the debug view menu
  // The numbers match DEBUG_VIEW_NAMES in src/ui.cpp and the DEBUG_ numbers in src/renderer.cpp
  // Alpha 1 marks the pixel as part of the scene for the last pass
  if (uDebugView == 1) {
    fragColor = vec4(s.baseColor, 1.0);
  } else if (uDebugView == 2) {
    fragColor = vec4(emissive, 1.0);
  } else if (uDebugView == 3) {
    fragColor = vec4(vec3(s.metallic), 1.0);
  } else if (uDebugView == 4) {
    fragColor = vec4(vec3(s.roughness), 1.0);
  } else if (uDebugView == 5) {
    // Move the normal from minus 1 to 1 into the 0 to 1 color range
    // It is the normal of the physical side: with the normal map when Realistic normal maps is on.
    fragColor = vec4(s.N * 0.5 + 0.5, 1.0);
  } else if (uDebugView == 6) {
    // The value in the texture, before the strength
    fragColor = vec4(vec3(occlusionValue), 1.0);
  } else if (uDebugView == 7) {
    // The shadow this strip lights with: the soft shadow in PBR, the hard toon shadow in NPR,
    // and the mix of the two by the shadow blend slider in Hybrid
    fragColor = vec4(vec3(shadow), 1.0);
  } else if (uDebugView == 8) {
    fragColor = vec4(diffuse, 1.0);
  } else if (uDebugView == 9) {
    fragColor = vec4(specular, 1.0);
  } else if (uDebugView == 10) {
    fragColor = vec4(ambient, 1.0);
  } else if (uDebugView == 11) {
    fragColor = vec4(reflections, 1.0);
  } else if (uDebugView == 12) {
    fragColor = vec4(rim, 1.0);
  } else {
    // The lit picture adds the four light terms, the rim light and the glow
    // The glow lights only its own pixels, not other surfaces.
    fragColor = vec4(diffuse + specular + ambient + reflections + rim + emissive, 1.0);
  }

  // Keep the color inside what the HDR picture can hold (see HDR_MAX in environment.glsl)
  fragColor.rgb = min(fragColor.rgb, vec3(HDR_MAX));

  // The flash tint of the picked material, a bright pink, over every view
  fragColor.rgb = mix(fragColor.rgb, vec3(1.0, 0.1, 0.7), 0.7 * uFlash);

  // Cut-out pixels with no coverage are left out
  if (uAlphaMask == 1 && coverage <= 0.0) {
    discard;
  }

  // For a smoothed cut-out edge the alpha output carries the coverage. The renderer also turns
  // on "alpha to one" there, so the stored alpha is still 1 and the pixel stays marked as scene.
  if (uAlphaMask == 1 && uSmoothCutoutEdges == 1) {
    fragColor.a = clamp(coverage, 0.0, 1.0);
  }
}

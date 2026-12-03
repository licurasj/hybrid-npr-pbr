// Main part of the hybrid shader
// Builds the surface and the light, then mixes the physical and stylized version of each term.


in vec3 worldPos;
in vec3 worldNormal;
in vec4 worldTangent;  // the way U grows, w says which way the bitangent points
in vec2 texCoord;
in vec2 texCoord1;
in vec4 vertexColor;  // glTF vertex color, white when the mesh has none

out vec4 fragColor;


// Normal with the normal map, from the plain normal N of the surface (already turned around on
// a back face), the texel read from the map and the texture coordinates the map was read with
// The map stores a direction in "tangent space": x along the tangent (the way U grows), y along
// the bitangent (up the image) and z straight out of the surface. Each was moved from -1..1 into
// a 0..1 color, so it is moved back first. As glTF says, the scale (times our strength slider)
// multiplies only x and y, then the result is made length 1 again:
//   n = normalize((texel * 2 - 1) * vec3(scale, scale, 1))
// The three directions are put together as in the glTF rules and the Khronos glTF Sample
// Viewer: the bitangent is cross(normal, tangent) times the tangent's fourth number (its side).
// The tangent is first straightened to a right angle with the normal (one Gram-Schmidt step),
// because after the blending between corners the two are no longer exactly at a right angle.
// On a back face the normal, tangent and bitangent are all turned around, so the bump is seen
// the same way from both sides.
//
// A model file without tangents gets side 0 from the loader. Then the tangent is worked out
// here for each pixel, as the Khronos viewer does: dFdx and dFdy say how the position and the
// texture coordinates change to the next pixel on the right and the next one up. Solving those
// two pairs for "how the position changes when U grows" gives the tangent (dPdu), and "when V
// grows" gives dPdv. V grows down the image, so the bitangent points the other way, and the side
// is whichever sign makes cross(normal, tangent) point that way. This works for any set of
// texture coordinates, also mirrored ones, because it never looks at the corners of the triangle.
vec3 mappedNormal(vec3 N, vec3 texel, vec2 uv) {
  vec3 n = normalize(worldNormal);
  vec3 tangent = worldTangent.xyz;
  float side = worldTangent.w;
  if (side == 0.0) {
    // The loader gives every vertex of the mesh side 0, so all pixels of the mesh come here
    // together, as dFdx and dFdy need
    vec3 dpdx = dFdx(worldPos);
    vec3 dpdy = dFdy(worldPos);
    vec2 duvdx = dFdx(uv);
    vec2 duvdy = dFdy(uv);
    float det = duvdx.x * duvdy.y - duvdy.x * duvdx.y;
    if (det == 0.0) {
      // The texture coordinates do not change across the pixel (or the mesh has none)
      return N;
    }
    tangent = (dpdx * duvdy.y - dpdy * duvdx.y) / det;
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;
    side = (dot(cross(n, tangent), -dpdv) < 0.0) ? -1.0 : 1.0;
  }
  vec3 t = tangent - n * dot(n, tangent);
  // A tangent of length 0 or one that runs along the normal leaves almost nothing after the step
  // above. There is no direction to bend the normal in then, so the plain normal is kept.
  if (length(t) <= 0.001 * length(tangent)) {
    return N;
  }
  t = normalize(t);
  vec3 b = cross(n, t) * side;
  if (!gl_FrontFacing) {
    n = -n;
    t = -t;
    b = -b;
  }
  float scale = uNormalScale * uNormalStrength;
  vec3 tangentSpace = normalize((texel * 2.0 - 1.0) * vec3(scale, scale, 1.0));
  return normalize(tangentSpace.x * t + tangentSpace.y * b + tangentSpace.z * n);
}


// Reflections for Natural blend: the realistic reflection of a metal turns into the toon one
// Instead of mixing two different pictures (a sharp reflection and a blurrier toon one, which
// shows two suns at weight 0.5), the metal part is read once with inputs that all move with the
// weight w: the blur level from the realistic one to the toon one, the normal from the realistic
// one to the plain one, the Fresnel part from the realistic one (with the occlusion) to the base
// color times the Reflection share, the brightness from the sky's own to the toon steps, whose
// edges are extra soft at low weight (soft, see naturalSoftness).
// The non-metal part has no toon reflection, so it fades out as in the plain mix: its realistic
// reflection times 1 - w. That is a second read of the map.
// The step edge width is taken from the read along the plain normal (stepWidth): the realistic
// normal may come from a normal map worked out with dFdx, and a width of that would be a change
// of a change, which GLSL leaves undefined.
// It is used only between the ends, so weight 0 and 1 give exactly the realistic and the toon
// reflection. Only the prefiltered method has the maps for it.
// s is the realistic surface, mirror the toon surface with the plain normal, share the toon
// reflection's share (see reflectionShare).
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
  float stepEdge = stepWidth(plainSky, soft);
  // Halfway between two opposite normals (an odd normal map) the mix is 0 and has no direction,
  // so the plain normal is used there
  vec3 between = mix(s.N, mirror.N, w);
  vec3 N = mirror.N;
  if (dot(between, between) > 1e-8) {
    N = normalize(between);
  }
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

  // Cut-out, as in the glTF rules: alpha is the texture alpha times the factor alpha times the
  // vertex color alpha, and a pixel with alpha below the cutoff is not drawn at all (no color and
  // no depth).
  // With smooth edges the alpha is turned into how much of the pixel is covered, which the
  // graphics card uses to keep only some of the pixel's 4 samples (alpha to coverage).
  // fwidth says how much alpha changes from one pixel to the next, so dividing by it makes the
  // edge go from empty to full over about one pixel, centered on the cutoff.
  // Where alpha does not change at all there is no edge to smooth, so the plain rule is used:
  // fully covered at or above the cutoff, left out below it.
  // fwidth is worked out here, outside the ifs, because it compares with neighbouring pixels,
  // which must all reach the same line of the shader.
  float alpha = baseColorTexel.a * uBaseColorAlpha * vertexColor.a;
  float alphaChange = fwidth(alpha);
  float coverage = (alpha < uAlphaCutoff) ? 0.0 : 1.0;
  if (uSmoothCutoutEdges == 1 && alphaChange >= 1e-4) {
    coverage = (alpha - uAlphaCutoff) / alphaChange + 0.5;
  }
  // The pixel is left out only at the end of main, after every texture read: texture reads also
  // compare with neighbouring pixels to pick the image size, and a neighbour that has already
  // stopped would leave them without one.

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
  // The light's own terms take it. The physical fill light and the reflections come from the whole
  // sky, so they are not dimmed by the light's shadow. The toon fill (Flat and From sky) only
  // takes the shadowed band's color, when "Ambient takes band colors" is ticked.
  // The lookup is moved out along the plain normal: it only has to leave the real surface, and
  // the bumps of the normal map would move it in a different direction at every pixel and add
  // speckles to the shadow, not detail.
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
  // Natural blend for Reflections morphs between the ends; otherwise, and with toon reflections
  // off or a share of 0 (there is nothing to morph into), the two reflections are mixed as before.
  // Only the morph softens the reflection's edges, so the mix and both ends keep the usual edges.
  // The morph needs the prefiltered maps, so with the Simple method the Reflections tick does
  // nothing.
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
  // The rim light has no physical version (Fresnel is already part of the physical terms), so
  // its blend goes from no rim at 0 to the full toon rim at 1.
  // It uses the plain normal unless Rim uses normal maps is ticked: the bumps of a normal map break
  // the rim into specks, while the plain normal gives a clean ring.
  Surface rimSurface = toon;
  if (!uRimUsesNormalMaps) {
    rimSurface.N = plainN;
  }
  vec3 rim = mix(vec3(0.0), rimStylized(rimSurface, l, shadow, rimSoft), uWeightRim);

  // Debug views show one value on its own, in the same order as the debug view menu
  // The numbers are kept in step by hand with DEBUG_VIEW_NAMES in src/ui.cpp and the DEBUG_
  // numbers in src/renderer.cpp: a new view changes all three.
  // The term views show the blended term for the weights of this strip.
  // Alpha 1 marks the pixel as part of the scene for the last pass (the sky writes 1 too, the plain
  // background and lines write 0).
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

  // The flash tint of the picked material, a bright pink no model uses, over every view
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

// Main part of the hybrid shader
// Builds the surface and the light, then mixes the physical and stylized version of each term.


in vec3 worldPos;
in vec3 worldNormal;
in vec2 texCoord;
in vec2 texCoord1;
in vec4 vertexColor;  // glTF vertex color, white when the mesh has none

out vec4 fragColor;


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

  Light l;
  l.L = normalize(uLightDir);
  l.radiance = uLightRadiance;

  // How much of the direct light reaches this point, from the shadow map
  // Only the light's own terms take it; the fill light and the reflections come from the whole
  // sky, so they are not dimmed by the light's shadow.
  float vis = shadowVisibility(s.position, s.N);

  // Blend each term, 0 is physical and 1 is stylized
  float shadow = mix(shadowPhysical(vis), shadowStylized(vis), uWeightShadow);
  vec3 diffuse = mix(diffusePhysical(s, l, shadow), diffuseStylized(s, l, shadow, vis), uWeightDiffuse);
  vec3 specular = mix(specularPhysical(s, l, shadow), specularStylized(s, l, shadow), uWeightSpecular);
  vec3 ambient = mix(ambientPhysical(s), ambientStylized(s), uWeightAmbient);
  vec3 reflections = mix(reflectionsPhysical(s), reflectionsStylized(s), uWeightReflections);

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
  } else {
    // The lit picture adds the four light terms and the glow
    // The glow lights only its own pixels, not other surfaces.
    fragColor = vec4(diffuse + specular + ambient + reflections + emissive, 1.0);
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

# Milestone guide

A cheat sheet for each part of the project: what gets built, in which files, roughly how, and the
formulas and library calls you'll want. The parts are in the same order as in the work plan
(`work-plan.md`). For how everything fits together, see `architecture.md`.

Treat it as a starting point, not as instructions. If you find a simpler way, go for it. The
parts that are already built describe the code as it is; for the parts still ahead, please
double-check library function names against their docs the first time you use one. The formulas are the standard ones (sources at the end), and our own
function and uniform names are only suggestions.

Symbols used in formulas:

| Symbol | Meaning |
|---|---|
| N | Unit surface normal |
| L | Unit direction from the surface to the light |
| V | Unit direction from the surface to the camera |
| H | Half vector, `normalize(L + V)` |
| R | Reflection of the view direction, `reflect(-V, N)` |
| N.L | Dot product of N and L, clamped to 0 or above unless stated |
| base | Base color, linear |
| radiance | Light color times intensity |

Side labels: **PBR** is the physical side, **NPR** is the stylized side, **Both** is used by both.

---

## Project skeleton (Both)

**What gets done.** The project builds from the README commands and opens a window with an OpenGL
4.1 core context, a clear color and an empty ImGui panel.

**Files.** `CMakeLists.txt`, `src/main.cpp`, `src/ui.h/.cpp`, `src/settings.h`, `third_party/` for
glad and stb.

**How.**

1. CMake: C++17, one executable. `FetchContent_Declare` and `FetchContent_MakeAvailable` for GLFW,
   GLM and Dear ImGui at fixed tags. glad and stb are copied into `third_party/`.
2. Window, in `main.cpp`:
   - `glfwInit()`
   - `glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4)`, `GLFW_CONTEXT_VERSION_MINOR, 1`,
     `GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE`, `GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE`.
     The last one is required on macOS.
   - `glfwCreateWindow`, `glfwMakeContextCurrent`, `glfwSwapInterval(1)`
   - `gladLoadGL(glfwGetProcAddress)` (glad 2; the older glad 1 used `gladLoadGLLoader`)
   - Put `glGetString(GL_VERSION)` in the title with `glfwSetWindowTitle`.
3. ImGui setup: `ImGui::CreateContext()`, `ImGui_ImplGlfw_InitForOpenGL(window, true)`,
   `ImGui_ImplOpenGL3_Init("#version 410 core")`.
4. Frame loop until `glfwWindowShouldClose`:
   - `glfwPollEvents()`
   - `glfwGetFramebufferSize` and `glViewport`. Use the framebuffer size, not the window size.
     They differ on Mac Retina screens.
   - `glClearColor`, `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)`
   - `ImGui_ImplOpenGL3_NewFrame()`, `ImGui_ImplGlfw_NewFrame()`, `ImGui::NewFrame()`
   - `ImGui::Begin("Controls")`, `ImGui::End()`
   - `ImGui::Render()`, `ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData())`
   - `glfwSwapBuffers(window)`
5. `settings.h`: an empty `struct Settings` for now. Later milestones add fields.

---

## Phong sphere (Both)

**What gets done.** A generated sphere lit with Phong shading. The mouse orbits the camera and
moves the light. `R` reloads the shaders.

**Files.** `src/shader.h/.cpp`, `src/mesh.h/.cpp`, `src/camera.h/.cpp`, `shaders/mesh.vert`,
`shaders/phong.frag` (temporary; the term skeleton replaces it with the four shader files).

**How.**

1. `shader` module.
   - Read a file into a string. `glCreateShader`, `glShaderSource`, `glCompileShader`.
   - Check with `glGetShaderiv(id, GL_COMPILE_STATUS, ...)` and print `glGetShaderInfoLog`.
   - `glCreateProgram`, `glAttachShader`, `glLinkProgram`, check `GL_LINK_STATUS` with
     `glGetProgramiv` and `glGetProgramInfoLog`.
   - Uniform setters: `glGetUniformLocation`, then `glUniform1i`, `glUniform1f`, `glUniform3fv`,
     `glUniformMatrix4fv`.
   - Reload: build a new program. If it fails, keep the old one and print the error.
2. `mesh` module.
   - Sphere with `stacks` rows and `slices` columns. For row i and column j:
     `theta = pi * i / stacks`, `phi = 2 * pi * j / slices`,
     `position = (sin(theta) cos(phi), cos(theta), sin(theta) sin(phi))`,
     `normal = position`, `uv = (j / slices, i / stacks)`.
   - Two triangles per grid cell in an index list.
   - Upload: `glGenVertexArrays`, `glBindVertexArray`, `glGenBuffers`, `glBindBuffer`,
     `glBufferData`, then `glVertexAttribPointer` and `glEnableVertexAttribArray` for
     attributes 0 position, 1 normal, 2 UV. (Later parts add 3 tangent, 4 second UV and
     5 vertex color.)
   - Draw: `glBindVertexArray`, `glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0)`.
3. `camera` module. Store `yaw`, `pitch`, `distance`, `target`.
   - `eye = target + distance * (cos(pitch) sin(yaw), sin(pitch), cos(pitch) cos(yaw))`
   - Clamp pitch to about plus or minus 89 degrees so the view never flips.
   - `glm::lookAt(eye, target, up)` and `glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f)`.
   - Input: `glfwGetCursorPos`, `glfwGetMouseButton`, `glfwSetScrollCallback`. Skip camera input
     while `ImGui::GetIO().WantCaptureMouse` is true.
   - The light direction uses the same yaw and pitch idea, on the right mouse button.
4. `mesh.vert`.
   - `worldPos = uModel * vec4(position, 1)`
   - `worldNormal = mat3(transpose(inverse(uModel))) * normal`
   - `gl_Position = uProjection * uView * worldPos`
5. `phong.frag` (later replaced by the four shader files of the term skeleton).
   - `R = reflect(-L, N)`
   - `color = ka * base + kd * base * max(N.L, 0) + ks * pow(max(dot(R, V), 0), shininess)`
6. `glEnable(GL_DEPTH_TEST)` once at startup. `glfwGetKey(window, GLFW_KEY_R)` triggers reload.

---

## Term skeleton and comparison view (Both)

**What gets done.** The hybrid shader structure with stand-in formulas, the four weight sliders,
the three views side by side and the debug view menu. After this, the PBR and NPR sides can be
written at the same time in separate files.

**Files.** `shaders/common.glsl`, `shaders/pbr_terms.glsl`, `shaders/npr_terms.glsl`,
`shaders/hybrid_main.glsl`, `src/shader.cpp`, `src/settings.h`, `src/renderer.h/.cpp`,
`src/ui.cpp`.

**How.**

1. Joining files in `shader`: read the four files and pass them to `glShaderSource` as an array of
   strings, with `"#version 410 core\n"` first. Order: common, pbr_terms, npr_terms, hybrid_main.
2. `common.glsl`: the uniforms, and the `Surface` and `Light` structs from the architecture
   overview.
3. The eight term functions, with stand-ins so everything runs today:

   | Function | Stand-in |
   |---|---|
   | `shadowPhysical(vis)` | `vis` |
   | `shadowStylized(vis)` | `step(0.5, vis)` |
   | `diffusePhysical(s, l, shadow)` | `s.baseColor / pi * N.L * l.radiance * shadow` |
   | `diffuseStylized(s, l, shadow)` | `s.baseColor / pi * step(0.5, (N.L * 0.5 + 0.5) * shadow) * l.radiance` |
   | `specularPhysical(s, l, shadow)` | The Phong highlight from the Phong sphere, times `shadow` |
   | `specularStylized(s, l, shadow)` | `step(0.5, that Phong highlight)`, times `shadow` |
   | `ambientPhysical(s)` | `0.03 * s.baseColor` |
   | `ambientStylized(s)` | `uAmbientColor * s.baseColor` |

   Until the shadow map exists, `vis` is 1. In the stylized diffuse, N.L is not clamped before the remap.
4. `hybrid_main.glsl`: build `Surface` and `Light`, call both versions of each term, blend with
   `mix(physical, stylized, weight)` as shown in the architecture overview, add the three results.
5. Debug view: `if (uDebugView == 1) { fragColor = vec4(s.baseColor, 1); return; }` and so on for
   metallic, roughness, normal (`N * 0.5 + 0.5`), visibility and each single term.
6. `settings.h`: `float weights[4]`, `int viewMode`, `int debugView`.
7. Comparison view in `renderer`: the view mode gives the list of views (PBR, Hybrid, NPR or a
   part of it) and so the number of strips, `count`. Then `glEnable(GL_SCISSOR_TEST)`, and for
   strip i from 0 to count - 1:
   - edges `left = i * w / count` and `right = (i + 1) * w / count`, `stripWidth = right - left`
   - skip the strip if `stripWidth` or `h` is below 1
   - `glViewport(left, 0, stripWidth, h)` and `glScissor` with the same numbers
   - projection aspect is `float(stripWidth) / float(h)`; a strip narrower than it is tall gets a
     wider vertical field of view, so the model still fits across it
   - send weights: all 0 for PBR, the slider values for Hybrid, all 1 for NPR
   - draw the model

   After the loop, `glDisable(GL_SCISSOR_TEST)`, or the next frame's clear only reaches the last
   strip.
8. UI: `ImGui::SliderFloat("Diffuse", &settings.weights[1], 0, 1)` for each weight,
   `ImGui::Combo` for view mode and debug view.

---

## HDR and color space (Both)

**What gets done.** The scene is drawn into a float target that can hold values above 1. A last
pass then applies exposure, a tone curve and the conversion to screen colors (sRGB), strip by
strip, so PBR, Hybrid and NPR can each get their own amount of it.

**Files.** `src/framebuffer.h/.cpp` (the HDR target), `src/color.h/.cpp` (one small sRGB helper),
`shaders/fullscreen.vert`, `shaders/tonemap.frag`, `src/renderer.cpp` (`drawToneMap`),
`src/main.cpp` (frame order), `src/texture.cpp` and `src/model.cpp` (sRGB textures),
`src/settings.h` and `src/ui.cpp` (the Tone mapping section and the fifth blend slider).

**A few words first.** *Multisampling* (MSAA) stores several samples per pixel, here 4, so edges
come out smooth. On an edge some samples belong to the model and some to what is behind it. The
usual way is to average the samples into a normal texture first (the *resolve*), but then the
model and the grid or background on an edge are mixed before the last pass can tell them apart.
So we skip that step: the last pass reads every sample on its own, treats it, and averages after.
*Linear* values are proportional to the amount of light, which is what the lighting math needs; *sRGB* is
the curved scale screens and image files use.

**How.**

1. HDR target, in `framebuffer` (`HdrTarget`, `createHdrTarget`):
   - Color is a multisample texture, so a shader can read its samples:
     `glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, HDR_SAMPLES, GL_RGBA16F, w, h, GL_TRUE)`,
     attached with `glFramebufferTexture2D(..., GL_TEXTURE_2D_MULTISAMPLE, tex, 0)`. It has no
     filters or wrap to set, since samples are read one by one.
   - Depth is only needed while drawing, so it stays a renderbuffer:
     `glRenderbufferStorageMultisample(GL_RENDERBUFFER, HDR_SAMPLES, GL_DEPTH_COMPONENT24, w, h)`,
     attached with `glFramebufferRenderbuffer`.
   - The depth buffer needs the same sample count as the color, and when a texture and a
     renderbuffer are mixed like this, the texture has to use fixed sample positions (the last
     `GL_TRUE`), or the framebuffer is incomplete.
   - 4 is the count we ask for. OpenGL 4.1 only promises 1 sample for a multisample texture
     (renderbuffers get at least 4), so we ask for fewer if `GL_MAX_COLOR_TEXTURE_SAMPLES` is
     lower. The driver may also give more, which works as long as color and depth get the same
     count, so `createHdrTarget` asks how many the color really has
     (`glGetTexLevelParameteriv` with `GL_TEXTURE_SAMPLES`) and the tone mapping pass reads
     that many. `glCheckFramebufferStatus` checks the result; when it fails, ours
     prints the reason and the real sample counts of color and depth (`GL_RENDERBUFFER_SAMPLES`
     for the depth).
   - `resizeHdrTarget` is called every frame with the framebuffer size and only makes everything
     again when the size changed.
2. Frame order, in `main.cpp`: read the framebuffer size once at the top of the frame, bind the
   HDR framebuffer, clear it, draw the strips as before (`drawScene`), bind framebuffer 0 (the
   window), draw the tone mapping pass (`drawToneMap`), then ImGui. Framebuffer 0 has to be bound
   before the pass, since a shader can't safely read a texture that is attached to the
   framebuffer it draws into. The window keeps its own 4 samples too (`GLFW_SAMPLES`), which keep
   the panel's arrows smooth.
3. `fullscreen.vert`: one triangle that covers the screen, with no vertex buffer.
   - `vec2 corner = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);`
   - `gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);`
   - The core profile still wants a vertex array bound for `glDrawArrays(GL_TRIANGLES, 0, 3)`,
     so `main.cpp` makes one empty vertex array for it. The pass unbinds it again at the end.
4. Reading the samples in `tonemap.frag`: the HDR texture is a `sampler2DMS`, bound to
   `GL_TEXTURE_2D_MULTISAMPLE`. The texture is the same size as the window, so the pixel's own
   position is its texel: `ivec2 pixel = ivec2(gl_FragCoord.xy)`. A loop reads each sample with
   `texelFetch(uHdrImage, pixel, i)`, gives it its own treatment (below), adds it up, and divides
   by the sample count at the end. No filtering is involved, so neighbouring pixels and strips
   never mix.
5. The treatment of one sample:
   - Take `max(c, 0)` first: negative values can't be shown, and `pow` is not defined for them.
   - Exposure goes before the curve: `c * uExposure`, then one of
     - Off: `clamp(c, 0, 1)`
     - Reinhard: `c / (1 + c)`
     - ACES fit (Narkowicz): `(c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14)`, and
       the result is clamped to 0..1. It darkens a little on purpose: an input of 1 comes out
       at about 0.8.
   - Then linear to sRGB per channel, on values already in 0..1:
     `c <= 0.0031308 ? 12.92 * c : 1.055 * pow(c, 1.0 / 2.4) - 0.055`.
   - `uToneAmount` says how much of exposure and the curve a strip gets. The shader makes the
     color both ways (only clamped, and with exposure and the curve), does the sRGB step on both,
     and mixes them by the amount.
6. One pass per strip (`drawToneMap` in `renderer.cpp`): the viewport stays the whole window, so
   each pixel reads its own place in the HDR picture, and `glScissor` limits each draw to
   one strip, with the same strip edges as `drawScene`. Depth test is off during the pass. The
   amount per strip:
   - PBR: always 1, the full treatment (in a debug view only while the debug tick is on, see
     Debug views below).
   - NPR: 1 when the "NPR uses tone mapping" tick is on (it starts on), 0 when off, so the NPR
     colors are shown as computed, only cut off at 1.
   - Hybrid: the fifth blend slider "Tone mapping" mixes the two,
     `(1 - w) * 1 + w * nprAmount`. Both ends are treatments of the Hybrid strip itself, with its
     own four blend weights: at 0 it is shown the way PBR is shown, at 1 the way NPR is shown. It
     doesn't turn the Hybrid strip into the PBR or NPR picture. Because the shader mixes the
     results by the amount, mixing the amounts gives the same as mixing the two treated Hybrid
     pictures. With the tick on, both ends are 1 and the slider changes nothing.
   - One more scissored draw with amount 0 covers the area under the panel, so nothing old is
     left there.
7. Scene mark in alpha: the model writes alpha 1 (`hybrid_main.glsl`), the grid and axes write
   0 (`line.frag`), and the clear color has alpha 0. The tone mapping pass gives pixels marked 0
   only the sRGB step, so the background, grid and axes look the same whatever exposure and
   curve are set to. Each sample has a clean 0 or 1, and on the model's edges the pass treats
   the model samples and the background samples each by their own rule before averaging.
8. Hand-picked colors are sRGB: the background gray (0.15), the grid and axis colors, and the
   panel's base color and ambient color were all picked by eye on screen. `srgbToLinear` in
   `color.cpp` turns them into linear values once, before they are used, so after the last pass
   they come out as picked. Later ramp colors should go the same way.
9. Textures, in `texture.cpp` and `model.cpp`: `TextureSettings` has an `srgb` flag. Base color
   and emissive textures set it and are uploaded as `GL_SRGB8_ALPHA8`, so the GPU turns their
   colors into linear values when the shader reads them (alpha is not converted).
   Metallic-roughness, normal and occlusion textures hold data, not colors, so they stay
   `GL_RGBA8`, and so does the shared white fallback (1 stays 1 either way). Since the format
   lives in the texture, "srgb" or "plain" is part of the texture cache key, next to the image
   name, wrap and filter.
10. Debug views:
    - Base color always gets the sRGB step, like the lit picture. The Khronos glTF Sample Viewer
      converts its Base Color view too, with the simpler power `c^(1/2.2)` instead of the sRGB
      curve, so its darkest colors come out a few levels lighter.
    - Metallic, roughness, normal and shadow are data, so they never get the sRGB step. Metallic
      and roughness show their stored values with no sRGB step, like the Khronos viewer. Normal
      shows the normal the PBR side lights with as a color: with Realistic normal maps on that
      is the mapped normal, like the Khronos Shading Normal view, and with it off the mesh
      direction, like its Geometry Normal view (see Normal mapping). Shadow is ours only.
    - The "Tone mapping on debug view" tick decides whether a debug view also gets
      exposure and the curve. It sets itself each time the Debug view menu changes: off for base
      color, metallic, roughness, normal and shadow, on for the diffuse, specular and ambient
      terms, which are light and can go above 1. You can change it afterwards. With it on, the
      data views get exposure and the curve but still no sRGB step. The Default view always gets
      the full treatment, so the tick is grayed out there.
11. Keep `GL_FRAMEBUFFER_SRGB` off. The shader does the conversion, so it happens exactly once,
    and ImGui draws straight onto the window afterwards with its colors unchanged.
12. Why the check numbers work (curve Off, exposure 1, PBR view, Diffuse debug view with the
    debug tick on, so it gets the same treatment as the lit picture): a white sphere with light
    intensity pi gives `1 / pi * 1 * pi = 1`, which is 255. At N.L = 0.5 the linear value 0.5
    becomes 0.735 after the sRGB step, which is 188, not 128. The Default view adds the ambient
    light and the highlight on top, so it reads a bit brighter there (about 192). A gray 128 texture reads 128 in the
    base color debug view: the texture turns it into linear and the last pass turns it back.
    Once Cook-Torrance is in, the PBR diffuse gets the `(1 - F)` weight (about 0.96 here), so the
    same check reads about 250 and 184.

---

## glTF loading (Both)

**What gets done.** A model file (`.gltf`, `.glb`, and also `.obj` or `.fbx`) becomes a list of
mesh and material pairs that the renderer can draw.

**About the loader.** We use Assimp. We expect to mix models from different places, and Assimp
reads OBJ and FBX as well as glTF. It can also work out tangents for us, which helps if we get to
normal mapping. Assimp doesn't decode the images for us, so stb_image does that. Only `model.cpp`
includes Assimp headers; the rest of the program sees the plain `Model` struct.

**Files.** `CMakeLists.txt`, `src/model.h/.cpp`, `src/texture.h/.cpp`, `src/material.h`,
`src/mesh.h/.cpp` (tangent and second UV attributes), `shaders/mesh.vert`,
`src/renderer.cpp` (drawing and fitting),
`shaders/common.glsl` and `shaders/hybrid_main.glsl` (texture reading), `src/main.cpp` and
`src/ui.cpp` (model menu), `third_party/stb/stb_image.h`, `assets/models/`.

**How.**

1. Getting Assimp. In CMake, `FetchContent_Declare(assimp ...)` at tag `v6.0.5`, added to the
   same `FetchContent_MakeAvailable` as the other libraries, and the viewer links
   `assimp::assimp`. Before that, a few `set(... CACHE BOOL "" FORCE)` lines keep the build small:
   `BUILD_SHARED_LIBS OFF` (static library, no DLL to copy),
   `ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF` with `ASSIMP_BUILD_GLTF_IMPORTER`,
   `ASSIMP_BUILD_OBJ_IMPORTER` and `ASSIMP_BUILD_FBX_IMPORTER` ON, `ASSIMP_NO_EXPORT ON`, and
   `ASSIMP_BUILD_TESTS`, `ASSIMP_BUILD_ASSIMP_TOOLS`, `ASSIMP_BUILD_SAMPLES`, `ASSIMP_INSTALL` and
   `ASSIMP_WARNINGS_AS_ERRORS` OFF. `ASSIMP_BUILD_ZLIB ON` makes Assimp build its own copy of
   zlib (it needs it for things like compressed data in FBX files), so Mac and Linux don't need
   zlib installed; Windows does this anyway.
   Configure prints "Enabled importer formats: OBJ FBX GLTF".
   stb_image is one header in `third_party/stb`. Its code is compiled in exactly one `.cpp`
   (`texture.cpp`), which has `#define STB_IMAGE_IMPLEMENTATION` before `#include <stb_image.h>`.
   Assimp has its own renamed copy of stb inside, so the two don't clash.
2. Reading the file: `Assimp::Importer importer;` then
   `const aiScene* scene = importer.ReadFile(path, steps);` with these steps:
   - `aiProcess_Triangulate`: polygons become triangles.
   - `aiProcess_GenSmoothNormals`: makes normals if the file has none.
   - `aiProcess_JoinIdenticalVertices`: shares vertices, so the index buffer is actually used.
   - (We first also asked for `aiProcess_CalcTangentSpace`, tangents worked out by Assimp. Normal
     mapping dropped it again: a file's own tangents come through without it, and the shader
     works out the rest itself.)
   - `aiProcess_FlipUVs`: this one is easy to get wrong. Assimp's glTF importer turns V around
     (`v = 1 - v`) so that V counts from the bottom, like most other formats. FlipUVs turns it
     back, so we get glTF's own UVs, which count from the top of the image.

   The scene is owned by the importer and freed with it, so copy what you need before the
   importer goes away.
3. Error checks. `ReadFile` returns `nullptr` when the file is missing or broken, and
   `importer.GetErrorString()` says why (for example "Unable to open file ..."). Also treat a
   scene with `AI_SCENE_FLAGS_INCOMPLETE` in `scene->mFlags` or without `mRootNode` as a failure.
   Assimp doesn't always fill in the error text, so fall back to a short message of your own.
   We print the message, show it in the panel and keep drawing the sphere.
4. Geometry. For each `scene->mMeshes[i]`:
   - `mVertices`, `mNormals`, `mTextureCoords[0]` and `mTextureCoords[1]` (the first two UV
     sets), `mTangents` and `mBitangents`, all `mNumVertices` long. Check `HasNormals()`,
     `HasTextureCoords(0)`, `HasTextureCoords(1)` and `HasTangentsAndBitangents()` first.
   - `mFaces[f].mIndices`, three per face after Triangulate. Faces with fewer corners are points
     or lines, so we skip them, and a mesh with no triangles at all is left out.
   - `mMaterialIndex` says which `scene->mMaterials[...]` the mesh uses.
   - Vertex color: `mColors[0]` when `HasVertexColors(0)`, white otherwise. It multiplies the
     base color and its alpha (glTF `COLOR_0`). glTF stores it with alpha (`VEC4`) or without
     (`VEC3`), but Assimp gives a color without alpha an alpha of 0 and does not say which kind
     it was. So for glTF files `readGltfColorAlpha` reads the file's JSON text (with the RapidJSON
     headers that come with Assimp) and looks up the type of each primitive's `COLOR_0`; Assimp
     makes one mesh per primitive in the same order. Colors without alpha get alpha 1, and a
     real alpha of 0 stays 0. If the list cannot be read, every glTF color gets alpha 1.
   - Node transforms (`readNode` in `model.cpp`): the meshes hang on a tree of nodes, each with a
     transform relative to its parent (`mTransformation`, stored row by row, so it is transposed
     for glm). Walking the tree from `scene->mRootNode` gives each node's full transform `M`.
     Positions are multiplied by `M`, normals by `transpose(inverse(mat3(M)))` and normalized,
     tangents by `mat3(M)`. When `determinant(mat3(M)) < 0` the node is mirrored, and each
     triangle's corners are listed the other way round so its front stays counterclockwise, as
     glTF asks. A mesh used by two nodes is read once for each. A node scaled to zero along an
     axis has no inverse; there the normal comes out as not a number, and the file's own normal
     is kept instead.
   - Not covered: skinned meshes (meshes moved by bones). glTF places those by their joints and
     ignores the node transform, which this walk does not do. None of our models has bones.
   - Our vertex has 18 floats: position, normal, UV, a tangent as `vec4`, the second UV and the
     vertex color as `vec4` (attributes 0 to 5). The tangent's fourth number is +1 or -1 and says
     on which side the bitangent is, the way glTF stores tangents: `dot(cross(normal, tangent), bitangent) < 0 ? -1 : 1`.
     A mirrored node turns that sign around (see Normal mapping).
   - glTF lets each texture pick a UV set. The viewer keeps sets 0 and 1; a texture that asks
     for a higher set prints a warning and uses set 0. When a mesh has only one set, copy it into
     the second one, so the shader can always read both. The sphere does the same.
   - While copying positions, grow a box (`boundsMin`, `boundsMax`) around all meshes. It's
     used for fitting in step 8.
5. Material. Read the values with `material->Get(key, value)`, which returns `AI_SUCCESS` when
   the key is there:
   - `AI_MATKEY_BASE_COLOR` (an `aiColor4D`), else `AI_MATKEY_COLOR_DIFFUSE` for OBJ and FBX.
   - `AI_MATKEY_METALLIC_FACTOR`, `AI_MATKEY_ROUGHNESS_FACTOR`. OBJ and FBX files often don't have
     them, so start from metallic 0 and roughness 0.5 (a plain non-metal).
   - Also loaded for later: `AI_MATKEY_COLOR_EMISSIVE`, `AI_MATKEY_GLTF_ALPHAMODE`,
     `AI_MATKEY_GLTF_ALPHACUTOFF`, `AI_MATKEY_TWOSIDED`, the normal scale and occlusion strength
     (`AI_MATKEY_GLTF_TEXTURE_SCALE` and `AI_MATKEY_GLTF_TEXTURE_STRENGTH`, from
     `<assimp/GltfMaterial.h>`).

   Textures come from `material->GetTexture(type, 0, &name)`. The types for glTF are
   `aiTextureType_BASE_COLOR` (fall back to `aiTextureType_DIFFUSE` for other formats),
   `aiTextureType_GLTF_METALLIC_ROUGHNESS`, `aiTextureType_NORMALS`,
   `aiTextureType_LIGHTMAP` (Assimp files glTF's occlusion texture under "lightmap") and
   `aiTextureType_EMISSIVE`. The name is either a file next to the model, or `"*0"`, `"*1"` and so
   on for images inside the file (as in `.glb`). For those, `scene->GetEmbeddedTexture(name)` gives
   an `aiTexture`: when `mHeight == 0` it's a compressed PNG or JPEG of `mWidth` bytes in `pcData`
   for `stbi_load_from_memory`; otherwise it's plain pixels in blue, green, red, alpha order.
   Any other name is a file path. In glTF files it is written like a web address, so first turn
   escapes such as `%23` back into the character (`#`); OBJ and FBX names are used as they are.
   Join it to the model's folder with `std::filesystem::path`
   (`folder / name`), but use it as it is when it already starts at a drive or the top folder
   (`has_root_path()`), as some OBJ and FBX files have.

   Each texture also says how to read it. We keep these in a `MaterialTexture` (id, UV set and
   `TextureSettings`):
   - `AI_MATKEY_UVWSRC(type, 0)`: which UV set (glTF's `texCoord`). We keep 0 and 1, anything
     higher falls back to 0.
   - `AI_MATKEY_MAPPINGMODE_U(type, 0)` and `_V`: wrap along U and V. Assimp gives
     `aiTextureMapMode_Wrap`, `_Clamp` or `_Mirror`, which become `GL_REPEAT`,
     `GL_CLAMP_TO_EDGE` and `GL_MIRRORED_REPEAT` (`_Decal`, from other formats, is treated as
     clamp).
   - `AI_MATKEY_GLTF_MAPPINGFILTER_MAG(type, 0)` and `_MIN` (from `<assimp/GltfMaterial.h>`): the
     filters. glTF stores them as the OpenGL numbers (9728 is `GL_NEAREST`, 9729 `GL_LINEAR` and
     so on), so they can be used as they are. They are only there when the file sets them;
     otherwise keep `GL_LINEAR_MIPMAP_LINEAR` and `GL_LINEAR`.

   Keep a map from name plus these settings to texture id, so an image used several times the
   same way loads once. In OpenGL 4.1 the wrap, the filter and the format (sRGB or plain) live in
   the texture itself, so the same image with other settings becomes a second texture. If the base color or
   metallic-roughness texture has a texture transform (`AI_MATKEY_UVTRANSFORM`, from the
   KHR_texture_transform extension), we print a warning, because the viewer doesn't apply it yet.

   One surprise: the glTF importer adds one default material after the materials it imported
   (it only imports the ones the meshes use). A mesh whose glTF primitive has no material uses
   it, so it gets glTF's default values (white, metallic 1, roughness 1).
6. Upload in `texture`:
   - `stbi_load(path, &w, &h, &channels, 4)` (4 asks for RGBA every time), then `glTexImage2D` with
     internal format `GL_SRGB8_ALPHA8` for color textures or `GL_RGBA8` for data textures,
     `glGenerateMipmap(GL_TEXTURE_2D)`, the min and mag filter and the wrap S and T from the
     texture's settings (`glTexParameteri`), and `stbi_image_free`.
   - Base color and emissive textures hold colors, so they are sRGB; metallic-roughness, normal
     and occlusion hold data and stay `GL_RGBA8`. The `srgb` flag in `TextureSettings` carries
     the choice, and it is part of the cache key above. See "HDR and color space" for why.
   - Don't flip the images. Their first row is the top, and with FlipUVs the UVs count from the
     top too, so the two match.
   - A missing texture gets a shared 1 x 1 white texture, so texture times factor is just the
     factor and the shader has one code path. The normal map is the exception: it stays 0,
     because white would tilt the normals.
7. Shader. `mesh.vert` passes both UV sets on as `texCoord` and `texCoord1`. In
   `hybrid_main.glsl` (samplers and uniforms declared in `common.glsl`, base color on texture
   unit 0 and metallic-roughness on unit 1), each texture picks its set with a small uniform,
   `uBaseColorUVSet` and `uMetallicRoughnessUVSet`, set per part from the material:
   - `baseColorUV = (uBaseColorUVSet == 1) ? texCoord1 : texCoord`, same for metallic-roughness
   - `baseColor = texture(uBaseColorTexture, baseColorUV).rgb * uBaseColor`
   - `roughness = texture(uMetallicRoughnessTexture, metallicRoughnessUV).g * uRoughness`
   - `metallic = texture(uMetallicRoughnessTexture, metallicRoughnessUV).b * uMetallic`
8. Fit the model on screen (`fitModelMatrix` in `renderer.cpp`): from the box, scale by
   `2 / largest side`, move the middle of the box's bottom to the origin and put it on the grid
   floor. The scale is the same on every axis, so the normals keep their directions. The sphere
   is drawn as a one-part model with white textures and the panel's material values.

Good to know: Assimp 6.0.5 has two small gaps with glTF files that we decided to live with.
Some compression tools store texture coordinates as packed whole numbers instead of decimals;
Assimp doesn't unpack them, so such a model reads its textures from the wrong place. And a number
written with a decimal point where glTF expects a whole number (a filter of `9728.0` instead of
`9728`) is skipped, so the default is used. Most files don't do either, and a newer Assimp may
fix them.

---

## Test materials (Both)

**What gets done.** Five texture sets (cloth, leather, metal, stone, wood) plus two extra ones
(velvet for Cloth sheen, polished gold for Toon reflections) that can be put on the sphere from a
menu. Finished; this is how it was done.

**Files.** `assets/materials/`, `assets/CREDITS.md`, `src/main.cpp` (the table of sets, loading,
putting the textures on the sphere), `src/settings.h` (menu names and default), `src/material.h`
(`uvScale`), `src/renderer.cpp` and `shaders/mesh.vert`, `shaders/shadow_depth.vert` (the repeat),
`src/ui.cpp` (the menu).

**How.**

1. Sets: all CC0, from Poly Haven and ambientCG, 1K JPG, each in `assets/materials/NAME/` with
   `base_color.jpg`, `normal.jpg` (OpenGL style, green up) and `arm.jpg`. The license was read on
   each site and every set has its line in `CREDITS.md`.
2. `arm.jpg` is already in the glTF layout: red = ambient occlusion, green = roughness, blue =
   metallic. Poly Haven ships it ready; for the two ambientCG metals we built it from their
   roughness and metalness images with red set to white. So the same texture is used as the
   occlusion and as the metallic-roughness texture, and no packing happens in our code.
3. Load with `loadTextureFile`, which calls `stbi_load(path, &w, &h, &channels, 4)`: the base
   color as sRGB, the normal map and `arm.jpg` as plain data. No vertical flip, the same as for
   glTF images; the bricks and the stitching come out the right way up on the sphere. A set loads
   the first time it is picked and stays loaded until the program ends.
4. Repeat: `Material::uvScale` goes to the `uUvScale` uniform, and the vertex shaders multiply the
   texture coordinates by it. Each set has a fixed whole-number repeat, picked by eye, with U twice
   V because U goes all the way round the sphere and V only from pole to pole (so tiles are about
   square at the equator; they get narrower toward the poles). Whole numbers leave no seam where
   the texture wraps around. Models and Plain use 1.
5. Metallic: the five non-metal sets get a metallic factor of 0, metal and gold 1. JPEG
   compression leaks a little of the other channels into blue in the non-metal images, which
   would otherwise show as faint metallic specks.
6. UI: `ImGui::Combo("Sphere material", ...)` in the Model section, only while Sphere is picked.
   Each frame the main loop either gives the sphere the panel's values with white textures
   (Plain, exactly as before) or the set's three textures with base color and roughness factors
   of 1 and the set's metallic value, and greys out the Material controls.

---

## Ramp diffuse and stylized highlight (NPR)

**What gets done.** The real stylized diffuse and specular replace the stand-ins from the term
skeleton. The diffuse falls into flat bands of brightness, and the highlight is a flat spot whose
size follows roughness through the same GGX shape the PBR highlight uses.

The first version read the bands from two small ramp images (256 x 1 PNGs). In Toon look the
images were replaced by bands worked out in the shader, so their edges and brightness could get
sliders and soft edges. This section describes the shader bands.

**Files.** `shaders/npr_terms.glsl`, `src/renderer.cpp` (sets the band uniforms),
`src/settings.h`, `src/ui.cpp`.

**How.**

1. Bands: two ramps, picked in the Ramp menu. Each keeps its own values in `Settings`:
   - Two bands: dark 0.3, then lit 1.0 from the edge at t = 0.55.
   - Three bands: dark 0.25, then 0.6 from the first edge at t = 0.55, then 1.0 from the second
     edge at t = 0.70.

   The brightness numbers are linear and multiply the base color. The renderer sends the picked
   ramp as `uBandCount` (2 or 3), `uFirstEdge`, `uSecondEdge` and `uBandBrightness` (dark, middle,
   lit; with two bands the second number is the lit band).
2. `bandBrightness(t, w)` turns a position into a brightness:
   - `first = softStep(uFirstEdge, t, w)`, `second = softStep(uSecondEdge, t, w)`
   - `b = mix(dark, next, first)`, and with three bands `b = mix(b, lit, second)`
   - `softStep(e, x, w) = smoothstep(e - w, e + w, x)`, and the caller gets the soft half width
     from `softWidth(x) = max(0.7071 * length(vec2(dFdx(x), dFdy(x))), 0.0001)`, Gustavson's
     `aastep`: each edge goes from one band to the next over about 1.4 pixels on screen,
     whichever way it runs.
   - `softWidth` runs for every pixel, before any `if`, because `dFdx` and `dFdy` compare with
     neighbouring pixels.
3. `diffuseStylized` (Lake et al. 2000; the `N.L * 0.5 + 0.5` remap is Valve's Half Lambert,
   used this way in Team Fortress 2):
   - `t = (dot(N, L) * 0.5 + 0.5) * shadow`, with N.L not clamped, so the side facing away from
     the light has positions below 0.5
   - `result = base / pi * gain * radiance`, where the gain comes from the two edge steps
     (`bandSteps` and `bandGainFromSteps` in `npr_terms.glsl`). Each step is
     `min(softStep(edge, t, w), softStep(edge, t_plain, w_plain))`:
     - `t_plain` is the position without any shadow, and `w_plain = softWidth(t_plain)`.
     - `w = 0.7071 * length(change of t)`, where the change of `t = t_plain * shadow` to the next
       pixel is worked out with the product rule: `dFdx(t_plain) * shadow + t_plain *
       shadowChange(vis, dFdx(vis))` (and the same with `dFdy`). `shadowChange` evaluates the
       blended shadow (physical and toon mixed by the Shadow slider) at this pixel's raw shadow
       map value `vis` and at the neighbour's, `vis + dFdx(vis)` or `vis - dFdx(vis)` (the pixel
       can be either one of the pair `dFdx` is taken from, so it keeps the larger of the two), with
       the toon edge width held fixed. Taking `dFdx` of the shadow itself would be a derivative of a
       derivative (the toon shadow already used `dFdx`), which GLSL 4.10 (section 8.10.1) leaves
       undefined. This way a band edge inside a cast shadow's edge is about as soft as that edge,
       both when the shadow's edge is many pixels wide on screen (a close camera, Map size 1024,
       Softness 2) and when it jumps from dark to lit between two pixels.
     - Taking the smaller step means a shadow can only move the band position toward the dark
       end, never toward the lit end. With the default ramps that also means never brighter. A
       ramp whose gain falls toward the lit end (say a white dark band and a dark grey lit band)
       can still come out brighter in shadow, which is what those colors ask for.
     - Where nothing is in shadow both steps are the same.
     - The gain blends each band's brightness times its color with `mix` across the steps, so an
       edge stays within the bands that meet there (all three where two edges overlap); with white
       bands it is the plain brightness.

   The base color is used as it is, also for metals. The shadow only changes `t`, which is what
   Shadow in the ramp needs later.
4. `specularStylized`, the GGX term (Walter et al. 2007, `a = roughness^2` as in glTF) divided by
   its own peak, which is `1 / (pi * a^2)` at N.H = 1:
   - `r = max(roughness, 0.2)`, `a = r * r` (this floor is only used here)
   - `d = (N.H)^2 * (a^2 - 1) + 1`
   - `ratio = min(a^4 / d^2, 1)`. This is 1 at the center of the highlight and falls toward 0.
     It can not go above 1, but rounding in `a^2 - 1` and the `+ 1` can push it just over, which
     would leave a tiny dot at Threshold 1, so it is kept at 1 at most.
   - `w = max(0.7 * length(vec2(dFdx(ratio), dFdy(ratio))), 0.0001)`,
     `mask = smoothstep(T - 2w(1 - T), T + 2wT, ratio)` with `T = uHighlightThreshold`. At
     T = 0.5 this is `smoothstep(T - w, T + w, ratio)`, Gustavson's `aastep`: `dFdx` and `dFdy` say how much `ratio` changes to the next pixel across and down,
     so the edge is about 1.4 pixels soft in every direction and not jagged. The small minimum is
     there because `smoothstep` is undefined when both edges are equal, which happens at
     roughness 1, where `ratio` is 1 everywhere.
   - `tint = mix(vec3(1), base, metallic)`
   - `fade = smoothstep(0, min(2 * wNL, 0.02), N.L)`, with `wNL` worked out from N.L the same way
     as `w` (`fadeAtTerminator`). It is 0 where N.L <= 0 (light behind the surface) and fades in
     over about 1.4 pixels, so the highlight does not end in a jagged arc where it meets the dark
     side. The 0.02 cap matters with normal maps: there N.L can jump between pixels, and without
     the cap the fade dimmed the highlight far into the lit side (on the Stone sphere about three
     quarters of that dimming goes away with it).
   - `result = mask * fade * uHighlightStrength * (1 - roughness) / pi * tint * radiance * shadow`
   - If "Follows ramp bands" is ticked, `result *= bandGain(N.L * 0.5 + 0.5)` (the band
     brightness, and since Shadow color its brightness times its color), the band
     the diffuse has at this pixel when nothing shadows it. The shadow is left out of this lookup
     because `result` already took it once (see "Shadow in the ramp").
   - `dFdx` and `dFdy` are undefined inside an `if` that only some pixels take, so they come first.
     The band for "Follows ramp bands" is also worked out before its `if`.
5. Why the highlight grows with roughness: the mask is on where
   `(N.H)^2 >= (1 - a^2 / sqrt(T)) / (1 - a^2)`. A larger `a` lowers the right side. With
   T = 0.5 the edge sits this far from the center (angle between N and H): 0.37 degrees at
   roughness 0.1 (without the floor, so never used), 1.5 at the 0.2 floor (the smallest spot),
   3.3 at 0.3, 9.6 at 0.5, 21 at 0.7 and 63 at 0.9. At roughness 1 the mask covers the whole lit
   side, but the brightness `(1 - roughness)` is 0 there, so nothing shows.
6. Panel, under "NPR shading": Ramp (Two bands, Three bands), the band sliders of the picked ramp
   (see Toon look), the toon shadow Threshold, and for the highlight Threshold
   (default 0.5), Strength (default 1) and the "Follows ramp bands" tick (default off). Like every
   control in the panel, each has a reset arrow while it differs from its default, and while
   anything in the section differs, the section header has one that resets the whole section.

**Choices and why** (for the slides):

- **Bands in the shader instead of a ramp image.** Lake et al. and Team Fortress 2 read the bands
  from an image, and so did our first version. lilToon, the Unity Toon Shader, MToon and Roystan's
  toon shader work the bands out in the shader from an edge position and a width. We switched in
  Toon look: the edges and brightness become a few numbers that sliders (and later presets) can
  change, and each edge can be softened by exactly about a pixel. With an image, the edge is
  either one texel hard or smeared over a width that depends on how fast the light changes, and
  a screen-steady soft edge would need a second image and two reads. What we give up: gradients
  inside a band. Colored bands can come later as one color per band.
- **`N.L * 0.5 + 0.5` instead of `max(N.L, 0)`.** Lake et al. clamp N.L, which gives the whole
  dark side one value, so no band can sit past the line between light and dark and a cast shadow
  could not look different from the dark side. The remap keeps that line at t = 0.5. Valve squares
  it (Half Lambert), which bends the bands toward the light; we don't need that, the image can put
  the bands anywhere.
- **Times base / pi times radiance.** Team Fortress 2 also multiplies its ramp result by the
  albedo. With the same base / pi factor as the PBR diffuse, a white ramp on a non-metal facing
  the light is as bright as the PBR side (within about 4 percent), so the Hybrid view blends two
  pictures of about the same brightness, and textures show through. Metals differ: the PBR
  diffuse of a metal is 0, the toon one is not.
- **Band values and edges.** Our own picks. The first edge at t = 0.55 (N.L = 0.1, about 84
  degrees from the light) sits a little inside the PBR terminator, so the shadow map's unreliable
  zone later falls in the dark band. Gray ramps keep the base color readable.
- **Band edges with `aastep`.** The same soft edge as the highlight, so all toon edges look
  alike. The second three-band edge moved from 0.75 to 0.70 in Toon look, see there.
- **Metals keep their base color in the toon diffuse.** Physically a metal has no diffuse color,
  but a black toon metal looks wrong. The metal look comes from the tinted highlight instead.
- **GGX over its peak, cut at a threshold.** The usual toon highlight cuts Blinn-Phong, whose size
  follows a shininess number and not our roughness. Dividing GGX by its peak is our own idea. At
  T = 0.5 the toon edge is where this GGX shape has fallen to half its peak, at every roughness,
  so the toon spot follows the same GGX shape as the PBR highlight. The two are not exactly the
  same size: the PBR highlight also has Fresnel, the visibility term and N.L, which change it
  near grazing light, and the toon one has the 0.2 floor.
- **Roughness floor 0.2 in the toon highlight.** Below about 0.15 the spot would be smaller than a
  pixel. Smooth toon highlights come out a little larger than the PBR ones.
- **Brightness `(1 - roughness)`.** Our own rule. Without it a fully rough sphere turns white over
  its whole lit half. Rougher is dimmer, like on the PBR side, though much more gently.
- **Tint `mix(1, base, metallic)`.** Like the PBR side's F0, it turns into the base color at the
  metal end: gold gets a gold highlight, plastic a white one. The PBR F0 starts from 0.04 for
  non-metals, the toon tint from white, so in between they differ (white base, metallic 0.5:
  F0 0.52, tint 1).
- **Soft edge with Gustavson's `aastep`.** A hard `step` gives jagged, crawling edges, and a
  fixed soft width gets blurry up close. The common shortcut `fwidth` (`|dFdx| + |dFdy|`) gives
  edges 2 pixels wide on straight edges and up to 2.8 on diagonals; the length of the two
  derivatives gives about 1.4 pixels in every direction, for one square root per pixel.
- **The soft window slides with the threshold.** Our own construction. With a centered window,
  Threshold 1 still left a faint one-pixel dot at the peak and Threshold 0 left a soft glow on
  smooth surfaces. Sliding the window keeps it centered at 0.5, so 1 means no highlight and 0
  means the whole lit side, flat.
- **"Follows ramp bands", off by default.** Our own switch. Off, the spot is one clean shape that
  ends only at N.L = 0, the same shape as the PBR highlight, so the Hybrid mix stays consistent.
  On, a large spot that reaches past a band edge dims to that band's value, like painted toon
  art, which leaves a step inside the spot at each band edge. It only matters for large spots
  (roughness about 0.6 and up) with the light from the side.
- **Fade at the dark side.** The same soft edge at N.L = 0 instead of a hard cut. The PBR side
  also goes smoothly to 0 there, through its N.L factor.

---

## Cook-Torrance (PBR)

**What gets done.** The real physical diffuse and specular replace the stand-ins from the term
skeleton. We follow the Khronos glTF Sample Viewer (its renderer code), so our PBR view can be
compared with it. D and F are written as in the glTF 2.0 specification (Appendix B). The
visibility term is the height-correlated one that the specification mentions as more accurate
(Heitz 2014). The diffuse weight comes from the specification's blend of a non-metal and a metal,
done the way the viewer does it, with the non-metal's own Fresnel.

**Files.** `shaders/pbr_terms.glsl`. The sphere grid is built in `src/main.cpp`
(`createSphereGridModel`), and `createSphere` in `src/mesh.cpp` takes a center and a radius for it.

**How.** With `a = roughness * roughness`, roughness clamped to at least 0.05 inside these terms
only (the roughness debug view still shows the value as stored):

1. Distribution, GGX: `D = a^2 / (pi * ((N.H)^2 * (a^2 - 1) + 1)^2)`
2. Visibility, the height-correlated Smith term (Heitz 2014, as in the Khronos viewer):
   `Vis = 0.5 / (N.L * sqrt((N.V)^2 * (1 - a^2) + a^2) + N.V * sqrt((N.L)^2 * (1 - a^2) + a^2))`.
   It is the geometry term G already divided by `4 * N.L * N.V`, so there is no separate divisor.
   The shader multiplies N.L on before dividing (`0.5 * N.L / ...`) and returns 0 if the bottom
   is 0, so tiny N.L and N.V cannot overflow.
3. Fresnel, Schlick: `F = F0 + (1 - F0) * (1 - V.H)^5`. The specular uses
   `F0 = mix(vec3(0.04), base, metallic)`.
4. `specularPhysical = D * Vis * F * radiance * N.L * shadow`
5. `diffusePhysical = (1 - F_dielectric) * (1 - metallic) * base / pi * radiance * N.L * shadow`,
   where `F_dielectric` is the same Schlick formula with `F0 = 0.04`.

   `(1 - metallic)` removes the diffuse color from metals. `(1 - F_dielectric)` takes away the
   light the paint reflects at its surface, so it is not counted twice. Using the mixed F here
   instead would also take away what the metal part reflects: at metallic 0.5 that leaves about
   half the diffuse it should have.
6. No light when N.L is 0 or below, and no highlight when N.V is 0 or below. Clamp N.H and V.H
   to 0 to 1, because `pow` of a negative number is undefined in GLSL. When L and V point exactly
   opposite ways there is no half vector; the shader then uses a zero vector (V.H = 0). That only
   happens when the light or the camera is behind the surface, where there is no highlight.
7. The HDR picture stores half floats, which stop at 65504. A very smooth surface seen at a
   grazing angle can go past that, so the specular is capped a little below it.
8. Sphere grid for the check: "Sphere grid" in the Model menu. 7 x 7 spheres, metallic from 0
   (bottom row) to 1 (top row) and roughness from 0 (left) to 1 (right), color from the Base color
   swatch. To compare with the picture on LearnOpenGL's PBR lighting page, set the swatch to a
   dark red, about 191, 0, 0 (the swatch is sRGB, and that is their linear albedo of
   (0.5, 0, 0)). Their demo has four point lights, and its metallic and roughness stop at 6/7, so
   the top row and right column differ a little.

**Choices and why** (for the slides):

- **Distribution.** GGX instead of the older Beckmann distribution. GGX has a longer tail, so
  highlights fade out more softly, and Walter et al. found it fits measured materials better.
- **Geometry term.** We use the height-correlated Smith form (Heitz 2014), which the Khronos
  glTF Sample Viewer uses. The glTF specification writes the simpler separable Smith form and
  names the height-correlated one as more accurate. LearnOpenGL uses the separable Smith with
  Schlick-GGX and `k = (roughness + 1)^2 / 8`, a remap from Disney that Karis used in Unreal
  Engine 4 for direct lights so rough surfaces do not get too bright. That version is 12 to 34
  percent darker at middle angles and up to 80 percent darker near the edge of the sphere. Ours
  matches the Khronos viewer we compare against, for the cost of two square roots.
- **Fresnel.** Schlick's approximation instead of the exact Fresnel equations. For a non-metal
  (index about 1.5) the two differ by up to about 3.6 points of reflectance near grazing angles,
  and for metals the exact form needs a complex index of refraction per color, which glTF
  materials do not store.
- **Diffuse.** Lambert instead of Burley (Disney) or Oren-Nayar. Those are other fits to measured
  data and are not clearly more accurate, and glTF uses Lambert too.
- **Smallest roughness, 0.05.** At roughness 0 the highlight of a single light is one point of
  endless brightness and the formulas divide by zero. 0.05 is the low end of LearnOpenGL's grid.
- **Diffuse weight.** `(1 - F_dielectric) * (1 - metallic)` as in the Khronos viewer, instead of
  the shorter `(1 - F) * (1 - metallic)` with the mixed F (LearnOpenGL, and the short form at the
  end of glTF Appendix B.3.5). They are the same for non-metals and full metals, but in between
  the short form also removes the metal's reflection from the paint: at metallic 0.5 it gives
  about half the diffuse for a light base color.
- **The two sides are almost, not exactly, equal.** With the `(1 - F)` weight a white sphere
  facing the light reads about 250 in the Diffuse view instead of 255, and about 184 instead of
  188 where it is half lit. The toon diffuse has no Fresnel, so there it stays at 255.

---

## Shadow map (Both)

**What gets done.** Two things, cut-outs first because the shadow needs them:

- Cut-out materials: parts whose glTF material says alpha mode Mask (leaves, hair cards, lashes,
  labels with holes) show holes where their texture is transparent, and single-sided parts are
  no longer drawn from behind.
- The shadow: a depth image drawn from the light, and a shared function that turns it into
  `visibility` from 0 (in shadow) to 1 (lit). The model shadows itself and a gray ground plane,
  and cut-out parts cast shadows with the same holes.

**Files.** `shaders/hybrid_main.glsl` (cut-out, back-face normal, shadow lookup call),
`shaders/common.glsl` (uniforms and `shadowVisibility`), `shaders/shadow_depth.vert` and
`shaders/shadow_depth.frag` (new), `src/framebuffer.h/.cpp` (`ShadowMap`), `src/renderer.h/.cpp`
(light matrix, shadow pass, culling, drawing the ground), `src/mesh.h/.cpp` (`createPlane`),
`src/main.cpp` (ground model, frame order, shader reload), `src/settings.h`, `src/ui.cpp`,
`assets/models/` and `assets/CREDITS.md` (two test models).

### Cut-out materials

A few words first. *Alpha* is the fourth number of a color, used here as "how solid": 1 solid,
0 see-through. *Multisampling* keeps 4 samples per pixel in our HDR target, so a pixel on an edge
can be partly model and partly background. *Alpha-to-coverage* is an OpenGL switch that turns
the shader's alpha output into how many of those 4 samples the pixel covers. *Culling* means the
graphics card skips triangles that face away from the camera.

**How.**

1. The glTF rule for Mask: `alpha = base color texture alpha * base color factor alpha * vertex
   color alpha` (the same UV set and texture as the base color). Below the material's cutoff (`alphaCutoff`, 0.5 when the
   file gives none) the pixel is not drawn at all, so it writes no color and no depth: `discard`.
   The `Material` struct already had `alphaMode`, `alphaCutoff` and `doubleSided` from glTF
   loading; the renderer now sends `uBaseColorAlpha`, `uAlphaMask`, `uAlphaCutoff` and
   `uSmoothCutoutEdges` for each part.
2. Smooth edges ("Smooth cut-out edges" tick). A plain discard gives hard stair steps along the
   cut. With the tick on, the shader works out how much of the pixel is covered:
   - `coverage = (alpha - cutoff) / fwidth(alpha) + 0.5`, so the pixel is half covered exactly
     at the cutoff and the edge goes from empty to full over about one pixel
   - where alpha does not change at all (`fwidth(alpha) < 1e-4`) there is no edge, so coverage is
     simply 1 at or above the cutoff and 0 below it; otherwise a flat area right at the cutoff
     would be half covered all over. The other side of this: a real but very slow alpha change
     (less than 1e-4 from one pixel to the next) also gets the plain hard cut.
   - `discard` only where `coverage <= 0`, and only at the end of `main`, after every texture
     read; at the end `fragColor.a = clamp(coverage, 0, 1)`
   - `fwidth` and texture reads with mipmaps compare with the neighbouring pixels (a texture
     read picks its mip level that way), so they all come before the `discard`, and outside any
     `if` whose answer can differ between neighbouring pixels (an `if` on a uniform is fine, as
     in the shadow lookup); GLSL leaves them undefined once a neighbour has been discarded
   - the renderer turns on `GL_SAMPLE_ALPHA_TO_COVERAGE` and `GL_SAMPLE_ALPHA_TO_ONE` around that
     part's draw and turns both off right after it.

   Why alpha-to-one: the tone mapping pass reads each sample's alpha as the mark for "scene" (1)
   or "background, grid, axes" (0), and treats a sample below 0.5 as background. Without
   alpha-to-one the coverage numbers would end up in the samples as alpha, and the edge of a leaf
   would partly get the background's treatment. Alpha-to-one stores 1 in every covered sample, so
   the mark stays right. With the tick off, the discard is exactly `alpha < cutoff`.
3. Blend materials (real see-through ones, such as glass) are still drawn solid, like Opaque
   ones. That is the Transparency extra in the work plan.
4. Culling, also from the glTF rules: a single-sided material gets `glEnable(GL_CULL_FACE)`, so
   its back faces are skipped; a double-sided one gets `glDisable(GL_CULL_FACE)`. `glCullFace` and
   `glFrontFace` stay at their defaults (`GL_BACK`, `GL_CCW`), which match glTF's front faces.
   Culling is turned off again after the model, so the sky cube, grid, axes and the other passes
   never draw with it.
5. Normal flip for double-sided parts: seen from behind, the normal still points the other way,
   so the back of a leaf facing the light would read dark. In `hybrid_main.glsl`:
   `if (!gl_FrontFacing) N = -N;`.
6. Test models: `GlassVaseFlowers.glb` (leaves and petals are cut-outs; the glass is Blend, so it
   shows solid gray) and `AlphaBlendModeTest.glb` (boxes with cutoffs 0.25, 0.5 and 0.75 next to
   Blend and Opaque ones), both from the Khronos glTF Sample Assets, with their lines in
   `CREDITS.md`.

### The shadow

A few words first. *Shadow acne* is a pattern of dark specks or rings on a lit surface that
shadows itself, because the map stores one depth per texel and in steps. *Peter panning* is the
opposite mistake: with too much bias the shadow comes loose from the object, so it seems to
float. A *texel* is one pixel of a texture, here of the shadow map.

**How.**

1. Depth target (`createShadowMap` in `framebuffer.cpp`, a `ShadowMap` with `framebuffer`,
   `depthTexture` and `size`):
   - `glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr)`
   - Filters `GL_LINEAR` for min and mag, together with `GL_TEXTURE_COMPARE_MODE` set to
     `GL_COMPARE_REF_TO_TEXTURE` and `GL_TEXTURE_COMPARE_FUNC` set to `GL_LEQUAL`. With the
     compare on, a read does the depth test itself and gives back 1 (lit) or 0. With the linear
     filter, how the results of nearby texels are mixed is up to the driver (in practice the four
     nearest ones, like normal linear filtering), so one read is already soft at an edge.
   - Wrap `GL_CLAMP_TO_BORDER` with border color 1, 1, 1, 1 (`GL_TEXTURE_BORDER_COLOR`): outside
     the map the depth is the far side of the box, so everything there is lit.
   - `glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, tex, 0)`,
     `glDrawBuffer(GL_NONE)`, `glReadBuffer(GL_NONE)`, then the usual completeness check.
   - `resizeShadowMap` makes it again only when the Map size in the panel changed. It makes the
     new map first and frees the old one only when the new one works (no out-of-memory error,
     framebuffer complete); otherwise the old map stays and the panel goes back to its size.
2. Light box (`lightMatrix` in `renderer.cpp`). The light is far away, so its rays are parallel
   and the box is an orthographic projection looking along the light:
   - the ball around the model: the fitted model's box corners give `center`, and `radius` is
     half the box diagonal
   - `half = radius * 1.05`, a little room so the outer reads of the soft edge stay inside the map
   - `eye = center + toLight * half`, `view = glm::lookAt(eye, center, up)`
   - `up = directionFromAngles(yaw, pitch + 90)`, the way the light moves when its pitch goes
     up. lookAt cannot use an up direction along the view direction, and this one is always at
     a right angle to it, also straight overhead, and turns smoothly as the light moves, so the
     map never jumps. Away from overhead it gives the same box as using the Y axis.
   - `projection = glm::ortho(-half, half, -half, half, 0, 2 * half)`, so the box's depth spans
     exactly the ball
   - `uLightMatrix = projection * view`, the same matrix for drawing and for reading the map.

   The box fits the model only, not the ground: the ground is never drawn into the map.
3. Shadow pass (`drawShadowMap`): bind the shadow framebuffer, `glViewport(0, 0, size, size)`,
   `glClear(GL_DEPTH_BUFFER_BIT)`, `glDisable(GL_CULL_FACE)`, and draw every part of the model with
   the depth program:
   - `shadow_depth.vert`: `gl_Position = uLightMatrix * uModel * vec4(position, 1)`, and it passes
     both UV sets on
   - `shadow_depth.frag` writes no color. For Mask parts it reads the base color alpha the same
     way as the lighting pass and does `discard` below the cutoff (the plain rule without the
     smooth edge, since a depth image has no samples to share out), so cut-out shadows have the
     same holes.
   - No culling here: a closed model casts the same shadow either way, and an open one (a leaf, a
     hair card) still blocks the light from behind.
4. Lookup (`shadowVisibility(position, N)` in `common.glsl`, called in `hybrid_main.glsl` with the
   already flipped normal). The position in the light's box is worked out here from the world
   position, so `mesh.vert` did not change:
   - Shadows off: return 1
   - normal offset: `lightSpace = uLightMatrix * vec4(position + N * uShadowNormalOffset, 1)`.
     The renderer gives the offset in world units: Bias plus Softness (both in texels) times the
     size of one texel, `2 * half / map size`. The reads of the soft edge reach Softness texels
     from the point, so the offset grows with them, and Bias is the margin on top.
   - `p = lightSpace.xyz / lightSpace.w * 0.5 + 0.5`
   - `depth = min(p.z, 1) - SHADOW_DEPTH_BIAS` with `SHADOW_DEPTH_BIAS = 0.0005`, a small extra on
     top of the normal offset, about one texel of the box depth at 2048. Smaller values brought
     back acne with a wide soft edge and did not tighten the contacts visibly. The `min` matters: the ground under a low light can
     lie past the far side of the box, and a shadow the model casts there should still show. The
     usual `if (p.z > 1) return 1` would light those long shadows.
   - `texel = 1.0 / vec2(textureSize(uShadowMap, 0))`
   - average over the 9 offsets x, y in -1, 0, 1 of
     `texture(uShadowMap, vec3(p.xy + vec2(x, y) * texel * uShadowSoftness, depth))`
   - The offsets are computed instead of passed to `textureOffset`, because `textureOffset` needs
     offsets that are fixed when the shader is compiled, and loop counters are not.
   - `uShadowMap` is a `sampler2DShadow` on texture unit 3.
5. What happens with `visibility` did not change: `shadowPhysical(vis)` returns it as is,
   `shadowStylized(vis)` is still `step(0.5, vis)` until Shadow in the ramp, and the Shadow slider
   mixes the two. Only the light's own diffuse and highlight take it. The fill light and the
   reflections come from the whole sky, so the light's shadow does not dim them. The Shadow
   visibility debug view now shows the real shadow.
6. Ground (`createPlane` in `mesh.cpp`, `createGroundModel` in `main.cpp`): a square as big as the
   floor grid (`GROUND_HALF_SIZE = 10`), `GROUND_GAP = 0.005` under the grid lines so the two do
   not flicker through each other, facing up and single-sided (from below you see the model, not
   the ground). It is a one-part model with white textures, mid gray (`srgbToLinear(0.5)`),
   metallic 0 and roughness 1, drawn after the model with the same program and the identity model
   matrix. It receives the shadow but is not drawn into the map, so it casts none and cannot get
   acne from itself.
7. Frame order in `main.cpp`: resize the HDR target, resize the shadow map if needed, run the
   shadow pass (only while Shadows on is ticked), then bind the HDR target again with
   `glViewport(0, 0, width, height)` before the clear, because the shadow pass left its own size
   behind. `drawScene` binds the depth texture on unit 3 and unbinds it at the end, since the next
   frame draws into it again. `R` also reloads the depth shaders ("Shadow depth shaders
   reloaded").
8. Panel: a new Shadows section after Light, and two ticks elsewhere. Every control has its
   default in `settings.h` and a reset arrow, and is part of its section's reset and Reset all.

   | Control | Section | Default | What it does |
   |---|---|---|---|
   | Shadows on | Shadows | on | Off lights everything and skips the shadow pass |
   | Softness | Shadows | 1 (0 to 2) | Distance between the 9 reads, in texels. 0 is still a little soft from the linear filter |
   | Bias | Shadows | 2.0 (0 to 4) | Margin in texels on top of Softness; the normal offset is Bias + Softness. Too little shows acne, too much peter panning |
   | Map size | Shadows | 2048 (1024, 2048, 4096) | Texels along each side. Bigger is sharper and a little slower |
   | Show ground | View | on | The gray ground plane |
   | Smooth cut-out edges | Model | on | The alpha-to-coverage edge for cut-outs; off is the hard cut |

   How the first Bias default was found: on the sphere at Softness 1, an offset a bit below 2
   texels still showed faint acne rings in the Shadow visibility view, and the Hybrid view turned
   the line between light and dark into a striped band; with an offset of 2 texels the Shadow
   visibility view of the sphere was clean, with no loose shadows. With Softness 2 the same 2
   texels left faint rings and 3 was clean. The 9 reads plus the linear filter reach about
   Softness + 1 texels from the point, so the offset is Softness plus a margin (the Bias slider),
   which made Bias slider 1 the first default.

   Later, in Shadow in the ramp, the Bias slider default went up from 1 to 2 (an offset of 3
   texels instead of 2 at Softness 1). With the 2-texel offset the soft shadow still dipped to
   about 0.99 next to the line between light and dark, and the Hybrid view turned those dips into
   single dark dots along the band edges. With 3 texels the dots were gone on the tested sphere
   (light from above and at the default height, both ramps), and the shadow still touches the
   object where it stands on the ground (sphere, Sphere grid, WaterBottle, the vase with its
   cut-out leaves). We also tried the largest offset in world units the defaults allow, Softness 2
   on the 1024 map (4 texels of a twice as large texel): contacts still attached, two dots left on
   the sphere with the light from above. Other models and settings were not tested.

Good to know: a thin noisy line can still show right where light turns to dark in the Shadow
visibility view. There N.L is about 0, so the physical side is dark anyway; Shadow in the ramp
deals with it on the toon side. The shadow pass plus the ground cost about 0.1 ms per frame at
2048 on our machine.

**Choices and why** (for the slides):

- **Cut-out by the glTF rule, with an alpha-to-coverage edge.** The outline is exactly the
  specification's, and with our 4 samples per pixel the edge gets 5 steps instead of a hard cut
  (the method is from Ben Golus's article on anti-aliased alpha testing). Plain alpha-to-coverage
  without the sharpening would turn half-transparent texels into a dither pattern, which is not
  what glTF means by Mask.
- **Culling and the normal flip as in glTF.** Closed models look the same with or without
  culling; open single-sided surfaces disappear from behind as in the Khronos viewer, and
  double-sided leaves are lit correctly from both sides.
- **Hardware compare with a linear filter, 3 x 3 reads.** The usual 3 x 3 average of plain
  compares (LearnOpenGL) gives 10 gray steps across an edge. With the compare in the texture each
  read can already mix neighbouring texels (usually 4, but the exact filter is up to
  the driver), so the edge is a smooth ramp for about the same cost.
  Contact-hardening shadows would be closer to a real sun (sharp at contact, softer farther
  away), but take several times the reads; that is an extra.
- **Normal offset plus a tiny depth bias instead of a slope bias.** LearnOpenGL's
  `max(0.05 * (1 - N.L), 0.005)` is tuned to its own depth range and still trades acne against
  peter panning. Moving the point along its normal by a number of texels follows the map size and
  the model size by itself, and adding Softness to it gives a wider soft edge the room it needs.
- **No front-face culling in the shadow pass.** It is a common acne fix, but it only works for
  closed meshes; leaves, hair cards and a flat floor have no back side to draw.
- **Light box on the model's ball, with a depth clamp.** The box is as small as it can be for any
  light direction, so the texels are as small as they can be. The ground is outside it, and the
  clamp lets shadows that reach past the far side still show.
- **Ground receives but does not cast.** It has nothing to shadow, and keeping it out of the map
  means it cannot shadow itself.
- **Only the light's terms are shadowed.** The sky light comes from everywhere, so one light's
  shadow should not take it away. The sky's own soft shadow under the model would need ambient
  occlusion, listed as an extra.

---

## Shadow in the ramp (NPR)

**What gets done.** On the stylized side the shadow has a hard edge and lands in the same color
bands as the shading, so a cast shadow and the dark side of an object are the same color and join
without a seam.

**Files.** `shaders/npr_terms.glsl` (and `shaders/common.glsl` for the shadow lookup, if the edge
needs work).

**How.**

1. `shadowStylized(vis) = softStep(uShadowThreshold, vis)`: a pixel counts as lit when its
   filtered visibility, the average of the 9 shadow map compare reads (each read can itself be a
   blend of neighbouring texels), is above the threshold (default 0.5). The first version used
   `step(0.5, vis)`, a one-pixel hard edge; Toon look softened it over about 1.4 pixels with the
   same `softStep` as the band edges and added the Threshold slider (0.05 to 0.95). The soft
   half width is kept at most `min(threshold, 1 - threshold)` (`shadowWidth`): where the
   visibility jumps from 0 to 1 between two pixels the width gets about 0.7, and the window would
   reach past 0 or 1, so a fully shadowed pixel got some light (up to about 0.45 at Threshold
   0.05). With the cap, visibility 0 stays fully dark and 1 fully lit.
2. The band function from ramp shading gets `t` already multiplied by the shadow,
   `t = (N.L * 0.5 + 0.5) * shadow`, so a shadowed pixel lands in the darkest band. Nothing
   is multiplied on afterward. This is the same idea the common toon shaders use (Unity Toon
   Shader, lilToon, MToon and Roystan's toon shader all multiply the shadow into the Lambert term
   before the band step). Because the toon shadow is 0 or 1, a shadowed pixel gets `t = 0` and the
   dark side gets `t` below the first edge (0.55), and both land in the darkest band.
3. The highlight takes the shadow once. With "Follows ramp bands" ticked, the band is looked up at
   `N.L * 0.5 + 0.5` without the shadow, then the highlight is multiplied by the shadow once. If
   the band lookup also used the shadow, a soft shadow edge (the Shadow slider toward PBR) would
   dim the highlight twice and it would fade faster than the diffuse. The switch stays off by
   default.
4. Speckles. The toon step hides small acne: a dip in visibility that stays at 0.5 or above
   counts as fully lit. Acne that goes below 0.5 shows as a hard dark speck, and in the Hybrid
   view (Shadow slider below 1) the sharp ramp can turn even small dips into a band step:
   - Normal offset: already in from the Shadow map part (the Bias slider, in texels). If acne
     shows, try a higher Bias before anything else.
   - Front-face culling in the shadow pass is not used: it breaks open meshes such as leaves,
     hair cards and the floor, which have no back side to draw.
   - The first edge sits at t = 0.55 by default (N.L = 0.1), a little above 0.5, so the
     unreliable zone where the surface turns away from the light is already in the dark band.
   - Good to know: in the Hybrid view even a faint dip in the soft shadow next to the terminator
     (visibility about 0.99) pushes a pixel just above a band edge into the darker band, so single
     dark dots can show along the edge. The pure Toon view does not show these, because the step
     turns 0.99 into 1. That is why the Bias slider default is 2: at Bias slider 1 the dots showed
     on the sphere, at 2 they were gone on the tested sphere. The sharp ramp edge can still flip a
     band in the Hybrid view wherever the shadow changes a little near an edge (inside a soft
     shadow edge, for example). If dots come back on a model, try a higher Bias first.
   - Also good to know: with the three-band ramp and the light at its default height (pitch 30),
     the flat ground has t = 0.75. The first three-band ramp had its second edge exactly there, so
     in the Hybrid view the ground just inside a soft shadow edge dropped a band at the smallest
     dip. Toon look moved the default second edge to 0.70, which fixed it (see there). Moving an
     edge slider onto the ground's t brings it back.

**What the shadow slider means.** This is decided: the Shadow slider blends the edge from soft
(PBR) to hard (toon). Inside a shadow both ends are dark and outside both are lit, so only the
edge pixels change; the Shadow visibility debug view shows it best. And the shadow inside the ramp lookup is part of the toon diffuse, so it
follows the Diffuse slider. If it looks wrong once it is built, we can talk about it again.

---

## Environment lighting (PBR)

**What gets done.** The realistic side is lit by a photo of a whole surrounding scene (an
environment image). A sky is drawn behind the model, the model gets soft fill light from all
around, and it reflects the environment, sharp when smooth and blurrier as it gets rougher. We
use the "split sum" method from Unreal Engine 4 (Karis 2013), combined the way the Khronos glTF
Sample Renderer does it, so our PBR view can be compared with the Khronos viewer. The simpler
method this guide first planned stays in as a panel switch (**Method**: Simple / Prefiltered)
so the two can be shown side by side.

Words used below: a **cubemap** is six square pictures on the faces of a cube, read with a
direction instead of a position. Its **mip levels** are smaller and blurrier copies (each half as
wide). **Irradiance** is all the light a surface facing one way receives from its half of the
surroundings, weighted by how steeply it arrives.

**Files.** `src/texture.cpp` (`.hdr` loading, panorama to cubemap), `src/environment.cpp`
(building the lighting maps and the lookup table at startup), `shaders/environment.glsl` (reading
the environment with its rotation and intensity), `shaders/sampling.glsl`,
`shaders/irradiance.frag`, `shaders/prefilter.frag`, `shaders/brdf_lut.frag` (the startup
passes), `shaders/skybox.vert` and `shaders/skybox.frag` (the sky), `shaders/pbr_terms.glsl`
(`ambientPhysical`, `reflectionsPhysical`), `src/mesh.cpp` (`createCube`), `src/renderer.cpp`,
`src/ui.cpp` (the Environment section), `assets/environments/` (five Poly Haven skies).

**How.**

1. **Load the image.** `stbi_loadf(path, &w, &h, &channels, 3)` gives linear floats (no gamma).
   We never flip images on load, so row 0 is the top of the panorama.
2. **Panorama to cubemap, on the CPU, 512 x 512 per face.** For each face pixel take its
   direction `d` (the face table in the OpenGL 4.1 specification, section 3.8.10) and read the
   panorama at `u = atan(d.z, d.x) / (2 * pi) + 0.5`, `v = acos(d.y) / pi`, with bilinear
   filtering. That `v` is only right because the panorama is not flipped (v = 0 is the top row).
   Values are capped at 65504, the largest half float (the sun in the sunny sky is 68612).
3. **Upload.** Each face as `GL_RGBA16F` from `GL_RGB` / `GL_FLOAT` data, then
   `glGenerateMipmap(GL_TEXTURE_CUBE_MAP)`, min filter `GL_LINEAR_MIPMAP_LINEAR`, wrap
   `GL_CLAMP_TO_EDGE` on S, T and R. Once at startup: `glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS)`,
   so the blurry levels do not show the cube edges. Use RGBA16F or RG16F for anything you render
   into: OpenGL 4.1 does not promise that RGB16F can be a render target.
4. **Sky, drawn after the model in each strip.**
   - Remove the camera's position from the view matrix: `mat4(mat3(uView))`.
   - `gl_Position = (uProjection * view * vec4(position, 1)).xyww`, which puts it at maximum depth.
   - `glDepthFunc(GL_LEQUAL)` while drawing it, then back to `GL_LESS`.
   - Alpha 1, so tone mapping treats the sky like the model (exposure and the curve apply to it).
   - Background menu: **Sky** (level 0), **Blurred sky** (level 4, 32 pixel faces) or **Plain**
     (the old gray). Debug views always use Plain so the values they show stay readable.
5. **Rotation and intensity.** Turning the environment by an angle is the same as turning the
   lookup direction the other way around the vertical axis. Intensity multiplies every read. The
   sky, the fill light and the reflections all go through `readEnvironmentMap`, so they always
   stay lined up and equally bright.
6. **Maps made at startup, on each environment switch and on `R`** (all in fragment shaders: one
   full-screen triangle per cube face and mip level, drawn into its own framebuffer).
   - Irradiance map, 32 x 32 per face: for each direction N, 2048 directions around N picked with
     the cosine weight (cosine importance sampling), averaged. It stores irradiance / pi, as
     Khronos does, so `base * irradiance` is the diffuse.
   - Prefiltered map, 512 x 512 with 6 mip levels (512 down to 16), level k for roughness k / 5:
     1024 GGX-distributed directions per pixel (Hammersley points), weighted by N.L, assuming
     the camera looks straight along the normal (N = V = R). Level 0 is a plain copy (a mirror).
   - Both read a blurrier level of the source for rarely picked directions:
     `lod = 0.5 * log2(6 * w^2 / (sampleCount * pdf))`, the line the Khronos viewer uses (its
     version of the Colbert and Krivanek idea, GPU Gems 3 chapter 20). The idea compares the
     patch a sample stands for, `1 / (sampleCount * pdf)`, with the patch one source pixel covers,
     `4 * pi / (6 * w^2)`; Khronos leaves out the `4 * pi`, which reads about 1.8 levels blurrier.
     (GPU Gems itself adds one level on top for the same reason.) Without it the sun turns into
     bright speckles.
   - Building both takes about 16 ms here; a switch including loading the file about 100 ms.
7. **BRDF lookup table, 512 x 512 RG16F, made once.** Across: N.V, up: roughness. Each pixel
   stores A and B, such that a surface with base reflectance F0 reflects `F0 * A + B` of an even
   environment. It uses the same height-correlated visibility term as our direct specular.
8. **Putting it together (Prefiltered).** With `ab = texture(lut, vec2(N.V, roughness)).rg`:
   - `kS = F0 + (max(1 - roughness, F0) - F0) * (1 - N.V)^5` (Fresnel that knows roughness)
   - `FssEss = kS * ab.x + ab.y` (light reflected in one bounce)
   - `Ems = 1 - (ab.x + ab.y)`, `Favg = F0 + (1 - F0) / 21`,
     `FmsEms = Ems * FssEss * Favg / (1 - Favg * Ems)` (light that bounces more than once
     between the tiny facets, Fdez-Aguera 2019)
   - `envF(F0) = FssEss + FmsEms`
   - **Ambient** = `(1 - envF(0.04)) * (1 - metallic) * base * irradiance(N)`
   - **Reflections** = `mix(envF(0.04), envF(base), metallic) * prefiltered(R, roughness * 5)`
9. **Simple method** (the first plan, kept for comparison). Fill light from the 2 x 2 mip level of
   the environment along N, reflections from level `roughness * (levels - 1)` along R, both with
   `kS` instead of the lookup table. The plain mip levels are box blurs, so rough metals show the
   cube faces.
10. **Terms.** Ambient is the fill light only. Reflections are their own term with their own blend
    slider; the stylized end has no reflection yet, so sliding toward NPR fades them out. Specular
    stays the direct highlight only. The direct light's shadow does not dim the environment light,
    which comes from everywhere. There is a "Reflections only" debug view.
11. **Occlusion.** A glTF model can carry an occlusion texture (red channel; WaterBottle keeps it
    in the red channel of its metallic-roughness texture). It says how much of the surroundings a
    point can see, so creases get less. As glTF asks, Ambient and Reflections are multiplied by
    `mix(1, ao, occlusionStrength)`; the direct light and the toon side are not. Models without
    one get the white texture (no change). The "Occlusion" debug view shows the texture value.
12. **Emissive (glow).** Some glTF surfaces give off light themselves, like a screen or a lamp:
    emissive factor times the emissive texture (sRGB, so it is read as linear like the base
    color; black when the model has none). It is added after the blend in all three views, so
    the glow light itself is the same on every side and slider setting. On screen it then goes
    through exposure and the tone curve with the rest, so with "NPR uses tone mapping" off the
    toon side shows it without them, and the Tone mapping slider changes how it looks in the
    middle. It only brightens its own pixels: a soft halo around it on screen would be bloom, and
    lighting other surfaces would need indirect lighting (global illumination). On WaterBottle it is the small cyan time and temperature
    readout on the side. The "Emissive" debug view shows the emissive color. The
    `KHR_materials_emissive_strength` extension (glow brighter than 1) is not read.
13. **OpenGL 4.1 limits.** No compute shaders, so the startup passes are fragment shaders. GLSL
    4.10 has no `textureQueryLevels`, so the program passes the mip count as a uniform.
    `bitfieldReverse` (for the Hammersley points) is there in 4.10.

**Checks we ran.** A white sphere in an even white environment, light off, no tone curve, exposure
1: rough or smooth, metal or not, it reads 1.00 (to within the 0.6 percent steps of an 8-bit
screen), so no light is lost or made up. Fully rough metal is a smooth blur with Prefiltered and
shows the cube faces with Simple. The Sphere grid goes steadily from mirror to blur with no
speckles in the sunny sky.

**Choices and why** (for the slides):

- **Split sum instead of the simple mip trick.** The plain mip levels are box blurs: at high
  roughness they show the cube faces and blocks, and their blur does not follow the GGX highlight
  shape. The split sum is what Unreal Engine 4, the Khronos viewer and LearnOpenGL use. The simple
  one stays as a switch so the difference can be shown.
- **Irradiance by cosine-weighted samples with the blurrier-source trick** (Khronos) instead of
  LearnOpenGL's even sweep over the half sphere. LearnOpenGL's sweep takes about 15700 samples
  per pixel and reads the sharp image, so a small sun can be missed or hit; ours takes 2048 and
  reads a blur that matches each sample's share.
- **Irradiance cubemap instead of spherical harmonics** (a handful of numbers describing very soft
  light). Khronos uses the cubemap too, and it is easier to explain and check. (Later the
  banded toon ambient got a spherical harmonics fit of its own, see "Toon look"; the physical side
  still uses the cubemap.)
- **Sizes.** 512 per face for the sky and the prefiltered map keeps the mirror as sharp as the
  sky. Khronos uses 256, half as wide; in our check its mirror sphere had about 11 % less fine
  detail than ours. 6 levels give roughness steps of 0.2 (Khronos: 5 levels, steps of 0.25).
  Irradiance 32 x 32, as LearnOpenGL; it is very smooth anyway.
- **Sample counts.** 1024 for the prefiltered map and 2048 for irradiance, as Khronos; 1024 for
  the lookup table (Khronos 512 samples in a 1024 x 1024 table, LearnOpenGL 1024). The two maps
  build in about 16 ms and the lookup table in about 4 ms, so there was no need to go lower.
- **Lookup table with the height-correlated visibility term** instead of LearnOpenGL's simpler
  Schlick-GGX with `k = a^2 / 2`. It matches our direct specular and the Khronos viewer.
- **Camera along the normal (N = V = R)** when prefiltering, as Karis and Khronos do. The cost: the
  long stretched reflections you see on wet roads at grazing angles are missing.
- **Multiple-bounce compensation** (Fdez-Aguera 2019, also in Khronos). Without it rough metals
  lose the light that bounces between facets and look too dark; with it the white rough metal
  reads 1.00 in the even white environment.
- **Occlusion on the environment light only**, as the glTF spec and the Khronos viewer do. The
  direct light gets its darkening from the shadow map instead; occlusion on it too would darken
  creases twice.
- **Diffuse weight with the non-metal Fresnel** `(1 - envF(0.04)) * (1 - metallic)`, the same rule
  as the direct diffuse (see Cook-Torrance), instead of the mixed F, which would also remove the
  metal's reflection from the paint.
- **Reflections on their own slider.** Each piece of light (direct or environment, matte or shiny)
  gets its own slider, so the Hybrid view can mix, say, a toon highlight with real reflections.
  With all sliders at PBR the physical result is unchanged.
- **The sky counts as part of the scene** so exposure and the tone curve change it together with
  the model, as in a photo.
- **Rotation starts at 0 degrees.** Our 270 matches the Khronos viewer's default of 90: its
  number names the direction the sky faces and counts the other way, so ours = 360 minus
  theirs (measured in the [reference check](reference-check.md)).
- **Blurred sky level 4** (32 pixel faces): picked by eye, soft enough that the model stands out.
- **Five Poly Haven skies** (CC0, 2k `.hdr`, 4.6 to 6.7 MB each): partly cloudy with sun, overcast,
  a small studio, a photo studio room and a sunset. The Khronos sample environments state no
  license, so we could not use those.

---

## Toon look (NPR)

**What gets done.** The toon side's ambient light, smooth band edges, and sliders for where each
band starts.

**Files.** `shaders/npr_terms.glsl`, `src/settings.h`, `src/ui.cpp`, `src/renderer.cpp`,
`src/renderer.h`, `src/main.cpp` (the ramp image loading is gone), `src/texture.cpp`,
`src/texture.h`. The two ramp images and their lines in `assets/CREDITS.md` were removed.

**How.**

1. Ambient: a menu under "NPR shading", heading "Ambient", label "Source" (short so its reset
   arrow fits), with three choices, sent as the
   `uToonAmbient` uniform; `ambientStylized(s)` in `npr_terms.glsl` works out all three.
   - Flat: `uAmbientColor * s.baseColor`. The Ambient color picker moved here from the Light
     section (default 0.2 gray) and is usable only with Flat. Intensity does not act on it.
   - From sky (default): `readEnvironmentMap(uIrradianceMap, s.N, 0.0) * s.baseColor`, so
     Rotation and Intensity act on it. It is the physical ambient minus three factors: no Fresnel
     term, no `(1 - metallic)` (toon metals keep their base color) and no occlusion. Because the
     two fills are about as bright, the Ambient blend slider moves smoothly between them.
   - From sky, banded: the sky's color along N (the fill divided by its luminance) times the
     band brightness at `t_sky = lum(fill) / brightest`, times `brightest`. Here the fill comes
     from a 9-number fit of the sky (below), not from the irradiance map. `brightest` is the
     luminance of the brightest fill the fit gives in any direction, times Intensity, so the
     brightest direction sits in the lit band and is about as bright there as From sky. The
     bands come from `bandBrightness(t_sky, w)`, the same edges, brightness and soft edges as the
     diffuse. Our own construction.
   - Why a fit: the irradiance map is made by sampling, and each of its pixels carries a small
     error. That is invisible in From sky, but on a slowly changing sky (the partly cloudy one) a
     tiny error moves a band edge a long way, so the banded edges came out kinked. A bigger map
     made it worse (finer wiggles). A spherical harmonics fit (Ramamoorthi and Hanrahan 2001,
     "An Efficient Representation for Irradiance Environment Maps") describes the fill light
     with 9 smooth functions of the direction, so the edges follow smooth curves. The paper gives
     an average error under 1 % for real skies.
   - The fit, in `texture.cpp`, runs once when the panorama is loaded (startup and environment
     switch; R does not reload the image, so the numbers stay right). `projectSkyLight` adds up
     every panorama pixel's color times each of the 9 functions (the paper's equation 3) times
     the part of the sphere the pixel covers, `(pi / height)(2 pi / width) sin(theta)` (its
     equation 10 as a sum), with colors capped at the 16-bit float limit like the cubemap. Then
     order 0, 1 and 2 are multiplied by A_l / pi = 1, 2/3 and 1/4 (equation 9 gives A_l = pi,
     2 pi / 3, pi / 4; the / pi matches the irradiance map, which stores fill light / pi).
     `brightestSkyLight` evaluates the fit in the 6 x 32 x 32 pixel directions of a small cube
     and keeps the largest luminance in `EnvironmentMap::brightestFill`. The plain gray fallback
     sky gets its numbers from a small 64 x 32 gray panorama.
   - The shader's `skyLightAlong(N)` sums the 9 numbers (`uSkyLight[9]`) times the same functions
     along `environmentDirection(N)`, so Rotation turns it like every other lookup, then
     multiplies by Intensity. A sum slightly below 0 (possible opposite a very bright sun) is
     kept at 0. Luminance uses the Rec. 709 weights (0.2126, 0.7152, 0.0722) on both sides.
   - If the irradiance map could not be built, the renderer sends Flat instead, the same way the
     environment Method falls back to Simple. From sky always reads the irradiance map,
     whichever Method is picked.
2. Band edges: the ramp images are gone and the bands are worked out in the shader
   (`bandBrightness(t, w)` in `npr_terms.glsl`, see "Ramp diffuse and stylized highlight"). Each
   edge is `softStep(edge, t, w) = smoothstep(edge - w, edge + w, t)` with
   `w = 0.7071 * length(vec2(dFdx(x), dFdy(x)))` (Gustavson's aastep), so it goes from one band
   to the next over about 1.4 pixels in every direction, like the highlight edge. For the
   diffuse, the change of `t` is worked out from first changes only (product and chain rule, see
   item 3 there), and each step is capped by the same step without any shadow; for the
   highlight and the banded ambient it is their own position. The toon shadow is `softStep(threshold, visibility, w)`
   with `w` from the visibility, the same soft edge. On flat ground under the sun `t` is
   the same everywhere, so `w` is tiny there and the ground is either fully in a band or not.
   The first version took the diffuse's `w` from `t` itself, toon shadow included. Where the cast
   shadow crosses the dark side just past the terminator, `t` jumps from about 0.45 to 0 between
   two pixels, so `w` got large there and a few pixels on that line picked up a little of the
   next band: a faint dotted line in a close-up. Taking `w` from the raw shadow map value
   removed those dots (in our captures they dropped to the same few lone pixels the PBR view
   has), and the shadow edges kept their soft look. That raw value still jumps across the edge
   of the cast shadow, though, so `w` is large there. With a low light (below about 6 degrees,
   where the floor sits just below the band edge, in the dark band) that large `w` reached over
   the edge and the pixels along the shadow came out half lit: thin bright lines on the floor.
   Taking `w` from `t` without any shadow removed the lines, but then the edge of a cast shadow
   on a lit surface became a hard, stair-stepped pixel edge. So `w` stays as it was, and each
   step is capped by the same step without the shadow: a shadow can only lower the band
   position, never raise it. The lines are gone and the lit shadow edges keep their soft pixel.
3. Band sliders, under "NPR shading", for the ramp picked in the Ramp menu (each ramp keeps its own
   values; defaults in `settings.h`):

   | Slider | Two bands | Three bands | Range |
   |---|---|---|---|
   | Band edges: Edge (two bands) or First | 0.55 | 0.55 | 0.05 to 0.95 |
   | Band edges: Second | - | 0.70 | 0.05 to 0.95, at least 0.05 above First |
   | Band brightness: Dark | 0.3 | 0.25 | 0 to 1 |
   | Band brightness: Middle | - | 0.6 | 0 to 1 |
   | Band brightness: Lit | 1.0 | 1.0 | 0 to 1 |
   | Shadow: Threshold | 0.5 | 0.5 | 0.05 to 0.95 |

   The labels are short and sit under small headings so the reset arrows fit in the panel.

   The two three-band edges stay at least 0.05 apart, so the middle band never disappears. The
   edge you move stays where you put it and pushes the other one: dragging First up pushes
   Second up, and dragging Second below First, or its reset arrow putting it back below First,
   pushes First down. So First can go up to 0.90 and Second down to 0.10, and Second's reset
   arrow always gives 0.70. The second three-band edge was 0.75 in the first ramp image; 0.70 keeps it off the
   ground's t = 0.75 at the default light height, so the Hybrid view no longer drops the ground a
   band at the smallest shadow dip. Each slider has its reset arrow, and the section reset covers
   them all.

   Good to know: an edge below 0.5 puts part of the side facing away from the light into a
   lighter band. The sphere's own shadow from the shadow map also starts there, so the line where
   that shadow begins becomes a band edge, and it shows the shadow map's stair-steps (each step
   is a shadow map texel). With the edges at 0.5 or above that line stays inside the dark band.

   Under "Ambient" in the same section: Source (Flat / From sky / From sky, banded, default
   From sky) and Ambient color (default 0.2 gray, used by Flat only). Both have reset arrows and
   are in the section reset.
4. Checking the NPR view against Hybrid: with every blend slider at 1 (Tone mapping too) the
   Hybrid view runs the same shader with the same numbers as the NPR view, so the two should
   match. They do, except for a handful of pixels (about 20 on the sphere and 100 on the sphere
   grid at 4K, almost all off by one step out of 255, a few by up to 7) along the outlines of the
   spheres and the grid lines. These come from where the view sits on the screen, not from the
   shading: the same view drawn at the same place (view mode "Hybrid" alone against "NPR" alone)
   is identical to the last pixel, and PBR against Hybrid with every slider at 0 shows the same
   kind of pixels. When the scene width can not be split into three equal strips, one strip is
   a pixel wider than the others, so its view is a tiny bit wider too and more pixels differ
   (at a scene width of 3271 the strips are 1090, 1090 and 1091 pixels). Most likely the graphics card turns each corner position into a screen
   position by adding the view's left edge, and that sum rounds a tiny bit differently at a
   different left edge, so a few pixels right on an edge get a slightly different share of the
   triangle. Nothing to fix: it is below what the eye can see.

**Choices and why** (for the slides):

- **Bands worked out in the shader, not read from an image.** See "Ramp diffuse and stylized
  highlight". It is what makes the edge and brightness sliders cheap: a few uniforms instead of
  rebuilding an image, and each edge can be softened by exactly about a pixel.
- **Gustavson's `aastep` for every band edge and the toon shadow edge.** The same soft edge the
  toon highlight already had, so all toon edges look alike. It is about 1.4 pixels wide in every
  direction at any distance. The highlight uses 0.7, the number in Gustavson's original listing,
  and the bands use 0.7071 (half the square root of 2), the number in the glsl-aastep code. They
  differ by 1 %, which does not show; the highlight kept the number it was checked with in Ramp
  shading. A fixed width in `t` (how the Unity Toon Shader, MToon and Roystan's
  shader do it) gets blurry up close and jagged far away; `fwidth` gives 2 to 2.8 pixels. We left
  out an extra "softness" slider to keep the panel small.
- **Shadow Threshold slider, default 0.5.** 0.5 is the middle of the soft PBR shadow edge, so the
  toon edge sits where the eye sees the PBR edge. The slider lets the toon shadow grow or shrink
  inside that edge, the same idea as lilToon's and the Unity Toon Shader's shadow border.
- **Second three-band edge 0.70 instead of 0.75.** Our own pick, checked by capture. At the default
  light height the flat ground has `t = 0.75`, so an edge exactly there flipped the ground between
  two bands at the smallest dip in the shadow.
- **Each ramp keeps its own edges and brightness.** Switching between two and three bands keeps
  what you set for each, and presets can store either.
- **From sky as the default ambient.** The PBR ambient is the sky's fill light, so with the toon
  ambient from the same sky the Ambient blend slider mixes two fills of about the same brightness
  ("Keeping the two sides comparable" in the architecture overview). Flat, one color everywhere,
  is the usual toon ambient and was ours until now, so it stays as a choice. It looks the most like
  a cartoon but does not follow the environment at all.
- **From sky, banded.** Our own construction: it keeps the sky's color but puts its brightness
  into the same bands as the diffuse, so the fill light also comes in flat steps. Dividing by the
  brightest fill of the whole sky puts the brightest direction in the lit band on any sky, bright
  or dark.
- **A 9-number fit for the banded ambient only.** The fit is smooth, so its band edges are clean
  curves; the irradiance map's small sampling error bent them. The fit smooths away a little detail
  the map keeps, which is why From sky and the PBR side keep reading the map, so the realistic view
  did not change. The fit itself is the standard one from Ramamoorthi and Hanrahan 2001, a common
  way to store fill light in games.
- **Rec. 709 luminance weights** to compare brightness: the standard weights for linear sRGB colors.

---

## Presets and labels (Both)

**What gets done.** Preset buttons for the toon settings and the blend sliders, a name on each
view, a panel order that puts the most used parts first, and the Shadow visibility debug view
showing each view's own shadow.

**Files.** `src/presets.h` and `src/presets.cpp` (new), `src/ui.cpp`, `src/main.cpp`, `src/renderer.cpp`,
`shaders/hybrid_main.glsl`, `CMakeLists.txt` (the new file), `.gitignore` (the saved presets file).

**How.**

1. Presets come in two rows, first in a "Presets" section right under View; since Blend per
   material they are a collapsible Presets part at the top of the Blend section, and since Shadow
   color the Toon style row sits at the top of the NPR shading section instead (see Shadow color):
   - **Toon style** sets every setting of the NPR shading section (Ramp, both ramps' edges,
     brightness and band colors, Shadow threshold, the highlight's Threshold, Strength and Follows
     ramp bands, Ambient source, Ambient color and Ambient takes band colors, and the rim light)
     and nothing else.

     | Toon style | Ramp | Ambient | Highlight follows ramp bands | Rim light | Everything else |
     |---|---|---|---|---|---|
     | Soft toon | Two bands | From sky | off | defaults (off) | defaults |
     | Classic toon | Three bands | From sky, banded | on | defaults (off) | defaults |
     | Cool to warm | Three bands, dark 0.35, middle 0.7, cool blue to warm colors | From sky | off | defaults (off) | defaults |

     All three leave the band colors they do not list white and the rim light at its defaults
     (off); Cool to warm is described under Shadow color.

   - **Mix** sets the six blend sliders and the Tone mapping blend slider and nothing else (the
     Outline slider added later is left alone)
     (0 is PBR, 1 is NPR):

     | Mix | Shadow | Diffuse | Specular | Ambient | Reflections | Rim | Tone mapping |
     |---|---|---|---|---|---|---|---|
     | Toon shading, real shine | 1 | 1 | 0 | 1 | 0 | 1 | 1 |
     | Real shading, toon highlight | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
     | Half and half | 0.5 | 0.5 | 0.5 | 0.5 | 0.5 | 0.5 | 0.5 |
     | Toon light, real sky | 1 | 1 | 1 | 0 | 0 | 1 | 1 |

   Light, exposure, tone curve, shadows, environment, material, model and view are never touched,
   so any style goes with any mix, and pressing a preset a second time changes nothing.
   The values live in two plain arrays in `presets.cpp`, one row per preset with a comment
   naming each number, so changing a preset means changing one line. `applyToonStyle` and
   `applyMix` copy one row into `Settings`, one line per field. Soft toon and Half and half are
   the same as the defaults in `settings.h`. Every reset arrow still compares with the defaults,
   so after a preset the arrows show what it changed.
2. The buttons wrap: `wrappingButton` puts a button on the same line as the one before it only
   when it still fits in the panel (the last button's right edge plus the spacing plus its own
   width, against the panel's right edge), otherwise it starts a new line. So the rows fit at
   any window size and at 200 % scaling.
3. Panel order: View, Presets, Blend, then Model, Camera, Light, Shadows, Environment, Tone
   mapping, Material, NPR shading. Environment Method and Material Metallic got "(PBR)" in their
   label because only the realistic side uses them (Metallic only tints the toon highlight).
   The longer label would push its reset arrow past the panel edge, so those two rows get a width
   worked out from their label (`widthForLongLabel`: what is left after the label, the arrow and
   two gaps). The Blend rows all use the width for their longest label, "Tone mapping", so the
   bars still line up and the arrows of Reflections and Tone mapping fit while the panel shows a
   scroll bar; once presets changed those sliders, their arrows had run past the edge.
4. View labels: `drawStripLabel` in `renderer.cpp` writes "PBR", "Hybrid" or "NPR" centered at
   the top of each strip, white text on a black box at 60 % opacity with rounded corners. It uses
   `ImGui::GetForegroundDrawList()` like the axis letters, so it shows in every view mode and
   debug view, and its size, padding and margin follow the UI scale. A strip too narrow for the
   box gets no label, so a label never reaches into the next strip or under the panel.
5. Debug views: Shadow visibility now shows the shadow each view lights with, the same blended
   value the light terms use: the soft shadow in PBR, the hard toon shadow in NPR and their mix by
   the Shadow blend slider in Hybrid. Before, it showed the raw shadow map value in every view.
   Occlusion stays the value in the texture before its strength (the toon side does not use
   occlusion), and Reflections only stays black in the NPR view unless Toon reflections is on
   (then it shows the metals' toon reflection).
6. Saved presets: under the two rows, a name box and a **Save current** button save the NPR
   shading settings, the blend sliders and the Tone mapping slider together under one name (the same name replaces
   the old one). Each saved preset becomes a button under "Saved" that sets both rows at once;
   right-click gives Delete. The list lives in `saved-presets.txt` next to the `shaders` folder
   (in the project folder when the source folder is there), read at start and written in full on
   every save and delete, so comments and skipped lines in it do not survive a save. The file is
   plain text:

   ```
   preset Soft and shiny
   rampChoice 0
   twoBandEdge 0.55
   ambientColor 0.2 0.2 0.2
   shadowWeight 1
   ...
   ```

   The names are the field names in `settings.h`, except the six weights: `settings.h` keeps them
   in one `weights` array, so the file names them `shadowWeight`, `diffuseWeight`, `specularWeight`,
   `ambientWeight`, `reflectionsWeight` and `rimWeight` (and `outlineWeight`
   since the Outline, see below). Tick boxes are written `true` or `false`,
   colors as three numbers. In `presetFields` (`presets.cpp`) the settings are listed once (34 since
   the band colors and the rim light; older files without those load with the defaults) with their names and slider ranges,
   and saving, loading and applying all walk that one list, so adding a setting means adding one
   line there. A missing file just means no saved presets. A loaded number is pulled into its
   slider's range; a line that can not be read (a wrong value, text after the value, an unknown
   setting) is skipped, an unknown setting also ends the preset it is in, and the panel says how
   many lines were skipped. After applying, the same rule as the sliders keeps the two three-band
   edges 0.05 apart. Saving writes a temporary file first and only then replaces the old one, so a
   failed save keeps the old file and the old buttons.

**Choices and why** (for the slides):

- **Two rows instead of whole looks.** A style and a mix are picked on their own, so three styles
  and four mixes give twelve combinations from seven buttons, and the demo can show "same toon
  style, different mix". There are no PBR or NPR buttons because the outer views already show
  those.
- **Each preset sets everything in its row.** Then a preset always sets its row the same way, no
  matter what was set before; one that set only some fields would depend on the history. The
  picture is the same too as long as the other row and the scene (model, light, sky) match.
- **Values in a plain table.** The values are first picks, chosen from test pictures, and easy to
  change; one row per preset also makes later saved presets simple, since a saved one can hold
  the same fields.
- **Dark box behind the labels.** Plain white text disappears on the bright cloudy sky and black
  text on the dark ones; a see-through dark box reads on both and still lets the sky show.
- **"(PBR)" marks instead of PBR / Shared / NPR groups.** A PBR group would have held only two
  controls, and the sections people know stay where they were.
- **One saved preset holds both rows.** A saved look is usually a style and a mix together, so
  one name brings back the whole look; the built-in rows still mix freely.
- **Plain text file next to the shaders.** Readable and editable by hand, no extra library, and
  the program finds it the same way it finds the shaders, whatever folder it is started from.
  Numbers are written as short as they can be while still reading back exactly, so the saved
  values come back exactly after a restart (and with the same light, model and view, so does the
  picture).
- **Blended shadow in the debug view.** The view should show what that view actually uses, so the
  NPR view's hard edge and the Shadow threshold slider can be seen and checked there.

---

## Reference check (PBR)

**What gets done.** A short written comparison with screenshots. No new code unless it finds a bug.

**How.** Follow "The reference check" in the work plan. Material inputs are compared one at a time
with the debug views, and the measured differences are written down. The lit result is compared by eye, and the
differences are written down with their reason. The result is in
[reference-check.md](reference-check.md).

---

## Demo and report material (Both)

**What gets done.** Final screenshots, the finished README, and a rehearsed 10 minute demo script.

**How.** Write the script as a list of steps with the preset or slider for each. Take screenshots
of the same model at pure PBR, pure NPR and each interesting mix. One of us runs the script from a
fresh clone without touching code.

---

## Blend per material (Both)

**What gets done.** Each material of a loaded model can have its own blend sliders (five at first,
six once the Rim light added a Rim weight, seven since the Outline; everything below works the same
for them; where this section says six, read seven today, except that the material's presets
still set only the first six), so one
model can show, say, realistic cloth next to toon skin and hair. This is the per-term blend of the
whole project, applied per material. A Materials part in the Blend section lists the materials
and edits one at a time.

**Files.** `src/model.h`, `src/model.cpp`, `src/settings.h`, `src/renderer.cpp`, `src/ui.h`,
`src/ui.cpp`, `src/main.cpp`, `shaders/common.glsl`, `shaders/hybrid_main.glsl` (the flash tint
only).

**How.**

1. The loader keeps two things it used to throw away: each part's material number
   (`ModelPart::materialIndex`, Assimp's `mMaterialIndex`) and the name of every material in the
   order Assimp imports them (`Model::materialNames`). Two parts with the same material share one entry. It also notes
   which materials a part uses (`Model::materialUsed`): Assimp adds an unnamed default material to
   some files (FlightHelmet has one), and the panel leaves unused materials out of the list.
2. `Settings` gets a `MaterialBlend` per material: an `own` tick, six weights and a `kept`
   flag that says the weights hold values from an earlier tick. They sit in a
   `std::map` from the model file's path to that model's list, and `shownModelFile` says which
   list belongs to the model on screen (empty for the sphere and the sphere grid). `main.cpp` sets
   it when a model loads, from the file's full path (`std::filesystem::weakly_canonical`), so the
   same file opened by two spellings of its path shares one list. The panel makes the list the first time it shows a model, so a model
   shown again finds its old list, and a model never reads another model's list.
3. Drawing: `drawModel` sets the six weight uniforms before every part instead of once per strip.
   PBR gets zeros and NPR ones as before. Hybrid gets the material's own weights when `own` is on,
   otherwise the model-wide sliders. The ground is drawn with no list, so it always follows the
   model-wide sliders. Tone mapping is a pass over the whole picture after the scene, so it cannot
   differ per material and its slider stays model-wide. A material left alone gets exactly the
   same numbers as before, so its pixels do not change.
4. Panel, under the Blend sliders: a filter box with a Reset all button, a list about six rows
   tall (each row a tick for `own`, then the material's number and name; hovering shows the whole
   name), and the editor for the picked material: Own blend and Flash selected on one row, and
   only while Own blend is ticked a Reset button on that row, its own Presets part (the four mixes
   and the saved presets, weights only) and the six sliders. Hiding them while unticked keeps the
   editor short. The first tick copies the model-wide sliders, so nothing jumps. Unticking keeps
   the material's values and ticking again brings them back, so a quick untick compares the
   material with the model-wide look without losing its values. The reset arrows of the sliders
   go back to the model-wide value.
5. Resets: the editor's Reset puts the picked material's six values back to the model-wide
   sliders and forgets the kept ones (Own blend stays ticked, like the slider arrows). The list's
   Reset all unticks every material of the shown model, the Blend header arrow does that together
   with the model-wide sliders, and the panel's Reset all clears every model. All three also
   forget the kept values, so the next tick starts from the model-wide sliders again.
6. Presets stay model-wide: the Mix row and the saved presets in the Blend section's Presets
   only set the model-wide sliders, so materials with their own values keep them. In the material
   editor's Presets, a saved preset sets only the material's six weights, and Save current saves
   a normal preset whose six weights are the material's and the rest the current model-wide
   settings. So there is one list for both levels and the saved presets file did not change; old
   files still load.
7. Names: ImGui's own font only has Latin letters. At start, `setupUi` adds that font itself
   (`AddFontDefault`, the same one ImGui would pick) and merges in the first system font found
   from a short list (`CJK_FONT_FILES`: Microsoft YaHei, Yu Gothic, Meiryo, PingFang, Hiragino,
   Noto Sans CJK) with `ImFontConfig::MergeMode`. Merging only fills in letters the first font does
   not have, so the Latin text stays the same. ImGui 1.92 and later draws each letter into its
   texture the first time it is shown, so no letter ranges are needed. The font file is read
   into memory (about 20 MB for Microsoft YaHei), which costs about 10 ms at start. Without such a
   font the names show `?` for every non-Latin letter; the number in front of each name keeps
   such rows apart, and the flash shows which part a row is: clicking a row or Flash selected
   makes the shader mix the picked material's color 70 % toward pink for 1.5 seconds, pulsing
   three times (`uFlash`, set per part like the weights). A line break or other control character
   in a name also shows as `?`, so every row stays one line. A `#` in a name is shown as it is: the
   row is an empty selectable with the text drawn over it, because ImGui reads `##` in a label as
   the start of its ID. The filter text and the flash are cleared when the shown model changes, and
   the model switch happens before the panel is built, so the panel never shows the old model's
   list over the new one.
8. A shorter panel: the old Presets section moved into Blend as a Presets part, and Materials and
   the material editor's Presets are parts too (`subPart` in `ui.cpp`, an ImGui tree node without
   indent, so the sliders keep their width). Every section and part starts closed and ImGui keeps
   each one's open state while the program runs. The Materials part has one ID for every model
   (`Materials###materials`), so switching models, even through the sphere which has no Materials
   part, never opens or closes it. The new panel order is View, Blend, then Model and the rest.

**Choices and why** (for the slides):

- **Override, not multiply.** A material's own values replace the model-wide ones. Multiplying
  would be harder to explain and could never reach full NPR while the model-wide slider is under
  1. Game engines' material instances also override their parent's values (from memory).
- **Weights only.** Only the six blend weights are per material. The toon settings (bands,
  highlight) stay model-wide, which keeps the panel to one small editor.
- **Uniforms per part, no shader change for the blend.** The renderer already set each material's
  factors and textures before each part, so six more uniforms there cost almost nothing, and the
  shader stays the same for every part. The only shader addition is the flash tint.
- **One list and one editor.** Characters can have twenty or more materials. One line per
  material and one set of sliders keeps the panel short, and the filter finds a material by name.
- **Kept while the program runs, not saved.** Material names and counts belong to one file, so
  values are kept per file path and only in memory. Saving them by name in the saved presets
  would be possible later.
- **Everything starts closed.** The panel had grown long enough to need a lot of scrolling;
  with all sections closed the user opens only what the moment needs, and they stay that way.
- **One saved list for both levels.** Materials get saved presets without a second file or a new
  file format: a preset saved from a material is an ordinary preset, and a material only takes its
  six weights.
- **A system font for Chinese and Japanese names.** Models made with Chinese or Japanese tools
  often name their materials in those letters. Borrowing the font that comes with the system adds
  nothing to the repository and needs no font license or credit; shipping a font with these
  letters would add several MB. The cost is about 20 MB of memory, and on a system without one of
  the listed fonts the names fall back to `?`.
- **Flash instead of click-to-pick.** A tint shows on screen which part a name belongs to with no
  picking pass; clicking a part on the model to pick its material could come later.

## Normal mapping (Both)

**What gets done.** Models that come with a normal map show its detail (stitching, scratches,
pressed letters, dents) in the lighting, on the PBR side and on the toon side. A normal map is a
texture whose color at each texel says which way the surface leans there, compared with the
smooth mesh. Two switches (one per side) and a strength slider let you show the difference live.
Models without a normal map, the sphere and the sphere grid look exactly as before.

**Files.** `src/model.cpp` (tangent sign for mirrored nodes, file tangents only), `src/mesh.cpp` (sphere tangent
sign), `src/material.h`, `src/mesh.h` (comments), `src/settings.h`, `src/ui.cpp`,
`src/renderer.cpp`, `shaders/mesh.vert`, `shaders/common.glsl`, `shaders/hybrid_main.glsl`.

**How.**

1. **Tangents.** To use the map the shader needs three directions at each point: the normal `n`,
   the tangent `t` (the way U grows along the surface) and the bitangent `b` (up the image, the
   way V shrinks: in glTF green means "up"). The loader already stored `t` and a sign `w` per
   vertex (see glTF loading), and glTF builds `b = cross(n, t) * w`.
   - A file with its own tangents (FlightHelmet, WaterBottle): Assimp makes its bitangent with
     the glTF formula, so our sign is the file's.
   - A file without tangents: the loader stores `w = 0`, and the shader works the tangent out
     for each pixel (step 3). We first used Assimp's computed tangents here
     (`aiProcess_CalcTangentSpace`), but a small test model showed two faults: a normal map on the
     second UV set got a frame made from the first set, and where mirrored UVs meet at a fold
     with shared vertices, one row of triangles got a mixed-up frame (Assimp keeps one tangent per
     shared vertex).
   - A mirrored node (a negative scale) turns `cross(n, t)` around but not the bitangent, so the
     sign of a file tangent is turned around there (the per-pixel way sees the mirrored positions
     and needs nothing). Checked with NormalTangentTest and NormalTangentMirrorTest given a scale
     of -1 along X.
   - The sphere's `w` is -1: its V grows from the top pole down, and `cross(n, t)` points down, so
     the glTF bitangent (up the image) is the opposite. It has no normal map, so nothing changes
     on screen; a texture set given to it later will come out the right way round.
2. `mesh.vert` reads the tangent (attribute 3) and passes `worldTangent = vec4(mat3(uModel) *
   tangent.xyz, tangent.w)`. A tangent lies along the surface, so it turns with the model
   matrix itself, not with the inverse transpose the normal uses.
3. **The mapped normal** (`mappedNormal` in `hybrid_main.glsl`), as in the glTF specification
   and the Khronos glTF Sample Viewer:
   - `n = normalize(worldNormal)`; `t = normalize(T - n * dot(n, T))` straightens the
     interpolated tangent `T` to a right angle with `n` (one Gram-Schmidt step);
     `b = cross(n, t) * w`.
   - On a back face of a double-sided part `t`, `b` and `n` are all turned around (glTF asks for
     the normal; Khronos turns all three), so a dent looks like a dent from both sides.
   - The texel is moved from 0..1 back to -1..1 and the glTF scale applied:
     `m = normalize((texel * 2 - 1) * vec3(s, s, 1))` with `s = normalTexture.scale * strength`.
   - Without file tangents (`w = 0`), `t` and `w` come from the pixel itself, as in the Khronos
     viewer: `dFdx` and `dFdy` give how the position `p` and the map's own UVs change to the next
     pixel across and up. Solving the two pairs gives `dp/du` (the tangent) and `dp/dv`; V grows
     down the image, so `w` is the sign that makes `cross(n, t)` point along `-dp/dv`. This works
     for either UV set and for mirrored UVs, because it never looks at the triangle's corners.
     All pixels of such a mesh take this path together, as `dFdx` needs.
   - `N = normalize(m.x * t + m.y * b + m.z * n)`. A tangent of length 0, or one that runs along
     the normal, leaves almost nothing after the straightening step, and normalizing that has no
     defined result. So the shader checks that length first and keeps the plain normal then.
   - The map is read with the linear format (it holds data, not colors) on texture unit 2, with
     the material's UV set. A material without a map reads nothing and keeps the plain normal.
4. **Where it is used.** The shader keeps two copies of the surface: `s` for the PBR terms and
   `toon` for the stylized ones. Realistic normal maps puts the mapped normal into `s` (Lambert,
   Cook-Torrance, environment fill light and reflections, and the Normal debug view); Toon
   normal maps puts it into `toon` (ramp bands, toon highlight, banded sky ambient). The shadow
   lookup always moves out along the plain normal: the offset only has to leave the real surface,
   and the bumps would push it a different way at every pixel and add speckles, not detail.
   With Toon normal maps on, the soft width of the band edges is measured on the mapped normal,
   which was itself built from screen-space slopes; GLSL leaves the slope of a slope undefined, so
   on very bumpy maps those edges can look a little noisier. Turning the switch off gives clean
   edges again.
5. **Panel.** A collapsible Normal maps part in the Blend section, right under the model-wide
   sliders (the switches decide per side, PBR or NPR, so they sit with the other per-side
   controls): Realistic normal maps, Toon normal maps (both on) and Normal strength (0 to 2,
   default 1), defaults in `settings.h`, with reset arrows, covered by the arrow on the Blend
   header and Reset all. They are not saved in presets: they are a view switch like Smooth
   cut-out edges, not part of a look.

**Checks.** Both switches off gives the same picture as before this part, pixel for pixel. The
shadow debug view stays the same with the switches on while the light goes all the way round.
On the Khronos test models the mapped balls match the real ones, also from behind and with a
mirrored node. See the reference check for the SciFiHelmet next to the Khronos viewer.

**Choices and why** (for the slides):

- **File tangents first, per pixel otherwise.** File tangents match the tool the map was baked
  with exactly (the main demo models have them). Without them the frame is worked out per pixel
  from screen-space derivatives, the Khronos viewer's own fallback. It needs no vertex data and
  handles any UV set and mirrored UVs, which Assimp's computed tangents got wrong on our test
  model. Its tangent can change direction where two triangles meet, a small step on very coarse
  meshes; the normal itself stays smooth, because the tangent is straightened against the
  blended vertex normal. Neither way is the MikkTSpace frame the glTF specification recommends
  for files without tangents, so a map baked against MikkTSpace can look slightly off there.
- **One switch per side.** The toon side can lose detail on its own when the bands get too busy,
  while the PBR side keeps it.
- **Strength slider.** Not part of glTF; it multiplies the file's scale so the detail can be
  exaggerated or flattened for the demo. At 1 the picture is the glTF one.
- **Plain normal for the shadow offset.** Our own pick, see step 4.

---

## Shadow color (NPR)

**What gets done.** The toon bands get a color and not only a brightness, so the dark band and the
cast shadow can turn warm (rosy skin) or cool (a blue evening shadow) instead of just gray-dark.
The colors alone change nothing: with white bands, the default, every pixel has the same color as
without them. (The band-edge widths along cast shadows were changed at the same time, see "Band
edges" in Toon look, so a few edge pixels differ from the older build.)

**Files.** `shaders/npr_terms.glsl`, `shaders/hybrid_main.glsl`, `src/settings.h`, `src/ui.cpp`,
`src/renderer.cpp`, `src/presets.h`, `src/presets.cpp`.

**How.**

1. **One color per band.** Two bands have Dark and Lit, three bands Dark, Middle and Lit. Each
   ramp keeps its own colors, like its brightness values. They are picked by eye, so `settings.h`
   keeps them as sRGB and `renderer.cpp` turns them into linear values (`srgbToLinear`) before
   sending `uDarkBandColor`, `uMiddleBandColor` and `uLitBandColor`. With two bands the middle
   color is sent as white and not used.
2. **The diffuse.** The band brightness was already worked out from two soft steps, one across
   each band edge. The color uses the same two steps, so a color edge sits exactly on the
   brightness edge:

   ```glsl
   vec2 steps = bandSteps(s, l, shadow, vis);           // first and second edge, capped (see above)
   vec3 gain = bandGainFromSteps(steps.x, steps.y);     // brightness x color: dark -> middle -> lit
   return base / PI * gain * radiance;
   ```

   Each band gets one gain, its brightness times its color, and the gains are blended across the
   edges with `mix`. The first version blended brightness and color separately and multiplied
   them afterward; then an edge could be brighter than both of its bands when one band is darker
   but whiter and the other brighter but greyer (a dark white band of 0.25 and a bright grey band
   of 0.30: blending them separately gives 0.41 halfway, more than both). A blend of the gains
   stays within the gains of the bands that meet there (all three where two edges overlap). With
   white bands each gain is the plain brightness, so the colors change nothing. The highlight with
   "Follows ramp bands" and From sky, banded use the same gains.
3. **The cast shadow.** Nothing new is needed: the shadow already moves the band position `t`
   down (see Shadow in the ramp), so a cast shadow lands in the dark band and takes its color. The
   dark side and the cast shadow join without a seam.
4. **The ambient.** With the tick "Ambient takes band colors" (default on) the toon ambient is
   multiplied by the band color too. Flat and From sky take only the color (they have no band
   brightness; `bandColorFromSteps`, which steps with `a + (b - a) * f` so that white stays
   exactly 1); From sky, banded takes the band gain in place of its band brightness. Flat and From sky use
   the diffuse's position `t` with the shadow, so the fill inside a cast shadow turns the dark
   band's color as well. From sky, banded uses its own sky position, the same one that picks its
   band brightness. Without the tick the untinted fill washes a colored shadow back toward gray.
   The highlight takes the colors only when "Follows ramp bands" is ticked: then it is multiplied
   by the band color as well as the band brightness, both at the same position without the
   shadow, so a warm lit band gives a warm highlight. Off, the highlight stays white (or the
   metal's color) as before.
5. **Panel.** A "Band colors" heading under "Band brightness" in NPR shading, one color box with
   a reset arrow per band of the picked ramp, and the tick under Ambient color. Reset arrows, the
   section arrow, Reset all, the toon styles and the saved presets all cover them; an older saved
   file without them loads with white and the tick on.
6. **Cool to warm.** A third toon style: three bands from a cool blue dark band (sRGB 120, 140,
   214) through a pale middle band to a warm lit band (255, 237, 204), with brighter dark and
   middle bands (0.35 and 0.7) so the colors show, From sky ambient and the tick on. The values
   are our own pick from three test versions; the strongest one turned the lit ground clearly
   beige.
7. **Toon style row moved.** The Toon style buttons moved from the Blend section's Presets part to
   the top of the NPR shading section. NPR shading is the last section, so after pressing a style
   the settings it changed were far down the panel; now the buttons sit right above them. The Mix
   row and the saved presets stay in the Presets part: a mix sets the blend sliders right below
   it, and a saved preset holds the blend sliders, the NPR shading and Tone mapping together.
   What each button sets did not change, and each row keeps its own ID, so a style and a mix
   with the same name never clash.

**Choices and why** (for the slides):

- **A color per band, multiplied with the base color.** lilToon does the same: one color for each
  shadow band, multiplied with the base color (or with a shade texture that takes its place).
  Unity Toon Shader and MToon instead replace the base color with a shade color (Unity Toon
  Shader's "Base as 1st shade" reuses the base texture, without the base color factor), and
  Roystan's tutorial shader has no shade color at all, only an ambient color. Multiplying keeps the texture's detail in the
  shadow, keeps the brightness sliders and old presets working, and white changes nothing.
- **Every band, the lit one too.** A Lit color lets one ramp go from cool to warm, which made the
  "cool-to-warm ramp" extra a toon style instead of new code.
- **Cast shadow through the band position.** lilToon and Unity Toon Shader also put the cast
  shadow into the band position before the step, so it gets the shade color the same way.
- **Ambient takes the colors.** Our own construction. lilToon lifts the shadow toward the plain
  base color, MToon adds the fill untinted. Without it the fill light washes out the shadow tint,
  which is one reason skin in the shadow looked pale.

---

## Rim light (NPR)

**What gets done.** A bright edge along the outline, where the surface turns away from the camera,
like a light from behind. It has an on/off tick, a color, a width and a strength, follows the
camera, and has its own blend slider so the Hybrid view can show it on its own. Off (the default)
it adds nothing to the picture.

**Files.** `shaders/npr_terms.glsl`, `shaders/hybrid_main.glsl`, `shaders/common.glsl`,
`src/settings.h`, `src/ui.cpp`, `src/renderer.cpp`, `src/presets.h`, `src/presets.cpp`.

**How.**

1. **The rim term** (`rimStylized` in `npr_terms.glsl`):

   ```glsl
   float x = 1.0 - max(dot(N, V), 0.0);        // 0 facing the camera, 1 at the outline
   float w = edgeWidth(x);                      // about 0.7 pixels, from dFdx and dFdy
   float E = 1.0 - uRimWidth;                   // where the rim starts
   float mask = smoothstep(E - 2.0 * w * (1.0 - E), E + 2.0 * w * E, x);
   vec3 rim = mask * uRimStrength * uRimColor * radiance / PI;
   if (uRimLitSideOnly) rim *= fade * shadow;
   ```

   - The edge is soft over about 1.4 pixels (Gustavson's aastep), like the band and highlight
     edges, so the rim is one flat shape with a clean edge. The soft window slides with the edge
     exactly as the highlight's does with its Threshold: at Width 0 it lies fully above the
     outline (x = 1), so there is no rim at all, and at Width 1 fully below 0, so the whole side
     facing the camera is covered. A plain step centered on the edge would leave a faint line at
     the outline at Width 0.
   - The rim is added on top and is not multiplied with the base color: it reads as light from
     behind in the rim's own color. Dividing by pi makes Strength 1 as bright as a white surface
     facing the light, like the highlight.
   - "Lit side only" (default on) multiplies by the blended shadow and by the highlight's fade at
     N.L = 0 (`fadeAtTerminator`, with the same 0.02 cap), so the rim stays out of shadows and off
     the side facing away from the light.
   - The two edge widths use `dFdx` and `dFdy`, so they are worked out before the `if`, for every
     pixel. The shadow coming in is only multiplied, so no derivative of a derivative is taken.
2. **Which normal.** By default the rim uses the plain surface normal (the smooth mesh, without
   the normal map), so it stays a clean ring. With the tick "Rim uses normal maps" it uses the toon
   surface instead and follows the Toon normal maps switch: bumps in the map then catch the rim too.
   On a bumpy surface such as the Stone sphere that breaks the ring into white specks along the
   brick edges, which is why it is off by default. In `hybrid_main.glsl` the rim gets its own copy
   of the toon surface whose normal is put back to the plain one while the tick is off.
   With the tick on, the rim's edge width is measured on the mapped normal, which already comes
   from screen-space slopes; GLSL leaves the slope of a slope undefined, so on very bumpy maps the
   rim edge can look a little noisier. With the tick off the edge stays clean.
3. **Its own blend weight.** The rim has no physical version: Fresnel is already a factor inside
   Cook-Torrance, the reflections and the diffuse's `(1 - F)`, not a term of its own. So it gets a
   sixth weight, "Rim", whose physical side is black:

   ```glsl
   vec3 rim = mix(vec3(0.0), rimStylized(toon, l, shadow), uWeightRim);
   fragColor = vec4(diffuse + specular + ambient + reflections + rim + emissive, 1.0);
   ```

   The PBR view sends 0, so it never changes, and Hybrid with every blend slider at 0 (Tone
   mapping included) stays exactly PBR.
   `WEIGHT_COUNT` went from 5 to 6, so the model-wide sliders, Blend per material (own values,
   reset arrows, Reset, kept values) and the saved presets (`rimWeight`) all got it through their
   existing loops. The default is 0.5 like the others.
4. **Panel.** A "Rim light" heading after Highlight in NPR shading: Rim on (off), Color (white),
   Width (0 to 1, default 0.3), Strength (0 to 2, default 1), Lit side only (on) and Rim uses
   normal maps (off), with reset
   arrows, covered by the section arrow and Reset all. The Rim blend slider sits after
   Reflections. While Rim on is off, the Rim blend slider (also in the material editor) and the
   rim's other controls are greyed out; their values are kept. The ground never gets the rim (the renderer turns it off for that draw): seen at a
   low angle, its whole far part would count as outline and turn white. All three toon styles set the rim back to its defaults, so a style never turns
   it on by surprise. Saved presets keep all six rim settings and the Rim weight; an older file
   without them loads with the defaults.
5. **Debug view.** A new "Rim only" view at the end of the menu shows the blended rim on its
   own (black in PBR). Specular only stays the highlight alone, so it still compares one to one
   with the PBR highlight.

**Choices and why** (for the slides):

- **`1 - N.V` with a hard edge.** All four start from how far the surface turns away from the
  camera. Unity Toon Shader raises it to a power and ramps it linearly; lilToon also uses a power,
  with its own border and blur controls for the edge; Roystan's shader multiplies by N.L first and
  then cuts with a smoothstep of plus or minus 0.01; MToon keeps a soft falloff with no edge. With a hard edge a power control only moves the edge, which Width already does, so there
  is no power slider. The aastep edge matches every other toon edge in the viewer.
- **Width 0.3.** Our own pick from test pictures: a clear edge on the sphere and the helmet
  without covering the face of the model.
- **Added, not times the base color, with the light's color.** lilToon, Unity Toon Shader and MToon
  do the same by default; Roystan multiplies with the base color.
- **Lit side only, default on.** Roystan always masks with N.L; lilToon and Unity Toon Shader
  have a light mask that is off by default, MToon none. On keeps the rim from glowing inside a
  cast shadow, and the tick lets the demo show both.
- **Its own blend slider.** Bundling the rim with Specular or Diffuse would make Hybrid at 0 (with
  Tone mapping at 0 too) no longer exactly PBR and would hide the rim's own effect. With its own slider the rim can be
  compared on its own. The Mix presets give it 1 where the diffuse is toon (Toon shading, real
  shine; Toon light, real sky), 0 in Real shading, toon highlight and 0.5 in Half and half.
- **Plain normal by default, normal map on a tick.** Unity Toon Shader leaves the normal map out
  of the rim by default, lilToon uses it. We first followed the toon switch, but on bumpy surfaces
  the rim broke into specks, so the plain normal is the default and the bumpy rim is one tick away.
- **No rim on the ground.** Our own pick: a flat floor seen at a low angle counts as outline over
  its whole far half, which turned white.

## Toon reflections (NPR)

**What gets done.** Metals on the toon side reflect the sky, so a toon gold sphere reads as metal
and not as a flat yellow ball. A menu picks the look: Off (the default, the picture stays exactly as
before), Plain sky (the blurred sky as it is, the usual route in toon shaders, and the one we
suggest) or Stepped sky (the sky's brightness cut into the ramp's flat bands, our own experiment). A
"Reflection share" slider says how much of the metal's toon shading the reflection takes over, and
an "Edges reflect more" tick raises that share toward the outline. A "Natural blend" tick in Blend
makes the Reflections slider turn one reflection into the other instead of mixing two pictures.

**Files.** `shaders/npr_terms.glsl`, `shaders/hybrid_main.glsl`, `src/settings.h`, `src/ui.cpp`,
`src/renderer.cpp`, `src/presets.h`, `src/presets.cpp`.

**How.**

1. **The read** (`reflectionsStylized` in `npr_terms.glsl`). The same idea as the physical
   reflection: mirror the view direction on the normal and read the prefiltered map there.

   ```glsl
   vec3 R = reflect(-V, N);                        // N is always the plain normal here
   float level = max(roughness * (mips - 1), 2.0); // never sharper than level 2
   vec3 sky = readEnvironmentMap(uPrefilteredMap, R, level); // with the sky's turn and Intensity
   vec3 toon = share * base * toonSky(sky, stepWidth(sky, 0.0)); // share: see step 3
   ```

   - **Level 2 at least.** A mirror metal reading the sharp image shows every small cloud, and
     their edges flicker as the camera moves. From level 2 the sky becomes one calm shape. Rough
     metals (roughness above 0.4) still read their own blurrier level, so they get broader steps.
   - **Plain normal.** The bumps of a normal map frayed every step border, so the reflection
     ignores them (like the rim by default). The bumps still show in the diffuse and highlight.
   - **Metals only.** The reflection is multiplied by the share (which has metallic in it) times
     the base color, as a metal reflects in its own color. Non-metals stay exactly as before. No
     occlusion, like the toon ambient.
2. **The steps** (`skySteps`, Stepped sky only). The same trick as "From sky, banded": the
   position in the bands is the reflection's brightness (luminance) divided by a reference, the
   ramp gives a band gain there (brightness times band color, edges softened over about a pixel),
   and the color keeps its hue:

   ```glsl
   float reference = 0.5 * max(brightestFill * intensity, MIN_FILL); // no divide by 0 on a black sky
   float brightness = luminance(sky);
   float t = brightness / reference;
   vec3 stepped = sky / max(brightness, MIN_FILL) * bandGain(t, w) * reference;
   ```

   So the steps follow the ramp: two or three bands, their brightness and their colors (a blue
   dark band turns the dark part of the reflection blue, matching the diffuse).
3. **Reflection share** (`reflectionShare` in `npr_terms.glsl`). Today's toon gold is already
   past white in the sun: the lit band multiplies the light (intensity 3) by gold's bright base
   color and the sky fill adds on top, about 2.26 in red at the sphere's center before any
   reflection. Adding the reflection on top only clips more. A real metal has no diffuse at all,
   but taking the toon bands away completely loses the toon light and dark side. So the two share:

   ```glsl
   float s = share * metallic;            // or, with Edges reflect more, see below
   diffuse = toonDiffuse * (1.0 - s);     // the same for the toon ambient
   reflections = s * base * toonSky(sky); // highlight and rim are added as before
   ```

   Share 0 is exactly Look Off (also with the tick and Natural blend below), and share 1 shows only
   the reflection on fully metal parts (a pixel with metallic 0.5 keeps half of its toon shading).
   In between the sum never goes past the larger of the two parts, which is the same idea as the
   glTF metal-rough model mixing a non-metal and a metal result by metallic. Non-metals have
   `s = 0`, so nothing changes for them. In `hybrid_main.glsl` the give-way sits inside an `if` on
   the Look menu, and the diffuse and ambient lines are left as they were: folding it into one line
   changed how the compiler rounds the diffuse mix, and the Off picture then differed from the old
   one in a few pixels by 1/255.

   - **Edges reflect more.** With the tick on, the share becomes
     `share * (1 + (1 - share) * edge)`, at most 1 (our own simple rule), where `edge` is the
     environment Fresnel the realistic side already uses (the BRDF lookup table with its
     multiple-bounce step) with F0 = 0. Facing the camera `edge` is about 0, so the share stays;
     toward the outline it grows (less on rough metals), like a real metal that mirrors most at
     grazing angles. A share of 0 stays 0 and a share of 1 stays 1. When the lookup table could not
     be made, the renderer sends the tick as off and the panel greys it out. At the edge it mirrors the horizon and the
     ground, which are usually darker than the lit band it replaces, so on gold it shows as a
     darker outline rather than a bright one.
   - **Gold in the studio sky still clips.** With share 0.75 the sunny gold center is 1.00, 0.84,
     0.43 (Plain sky), just under 1. In the small studio sky it is 1.88, 1.65, 0.78, and even share
     1 is 1.68: the studio's light box is very bright in the reflection itself. Turning on a tone
     curve (Reinhard or ACES fit) with "NPR uses tone mapping" ticked brings it back under white.

4. **Natural blend** (`reflectionsNatural` in `hybrid_main.glsl`). Mixing a sharp realistic
   reflection with a blurrier toon one shows two suns at 0.5. With the tick on, the metal part is
   read once instead, and everything that differs moves with the weight `w`: the blur level, the normal
   (realistic to plain), the color factor (metallic times the realistic Fresnel with occlusion, to
   the share times base), and the brightness (the sky's own to the steps). The step edges get an extra soft half
   width of `Softness * (1 - w)` (Softness 0.25 by default), wide at low weight and back to a pixel at 1 (`naturalSoftness`). The
   color factor ends at the share times base, so the morph lands on the same picture. The morph
   counts as much as the share (`mix(plain mix, morph, share)`), and a share of 0 skips it, so then
   the picture is exactly Look Off. Halfway between two opposite normals (an odd normal map) the
   blended normal has no direction, so the plain normal is used there. The step edge width is taken from the
   read along the plain normal: the realistic normal can come from a normal map worked out with
   `dFdx`, and a width of that would be a change of a change, which GLSL leaves undefined. The
   non-metal part has no toon reflection, so it keeps the plain fade (a second map read), and a
   pixel with no metal at all gets exactly the plain mix. It is used only between the ends, so 0
   and 1 give exactly PBR and NPR. It needs the Prefiltered method; with Simple the slider mixes as
   before. Natural blend now has a tick for every blend slider, each with its own Softness (see
   "Toon switches, panel folds and Natural blend" below); with the Reflections tick on and its
   Softness at the default 0.25 the reflections look exactly as here.
5. **Panel and presets.** A "Reflections" part after Highlight in NPR shading: Look (Off) always
   shows under its heading, and Reflection share (0.75) and Edges reflect more (off), both greyed
   out while Off, sit in a fold below it that starts open (`subPart` takes a `startOpen` flag), with
   reset arrows, the section arrow and Reset all. The starting share is one constant,
   `DEFAULT_REFLECTION_SHARE` in `settings.h`. Natural blend (off) sits under the blend sliders. The
   toon styles and the Mix presets leave all four alone. Saved presets keep them
   (`toonReflections`, `reflectionShare`, `reflectionEdges`, and Natural blend, which later became
   one tick per slider, see below); an older file without them loads with Off and the defaults. When the prefiltered map is missing, the
   renderer sends Off.

**Choices and why** (for the slides):

- **Off, Plain sky or Stepped sky.** No toon shader we looked at steps the sky reflection: Unity
  Toon Shader, MToon and the Genshin-style fan shaders use a painted matcap, lilToon reads the
  blurred cubemap unstepped. Plain sky is that lilToon route; Stepped sky is our own, after
  Blender's "shade, then a constant color ramp" idea (community practice, from memory). Off by
  default keeps every older picture.
- **Brightness stepped, hue kept.** Stepping each color channel on its own gave green and pink
  fringes on gold; picking fixed tints of the base color lost the sky's blue on chrome.
- **Reference 0.5 x brightest fill.** Our own pick from pictures of the five skies: the full
  brightest fill put almost everything in the dark band, half splits each sky into readable shapes
  (the sun's cloud, the sunset glow, the studio softbox). Overcast stays one band (its sky is even).
- **Level 2 at least.** Our own pick: level 1 still left small islands, level 3 made rough and
  smooth metals look alike. In our flicker test (8 camera steps of 0.2 degrees) the lit toon picture
  flickers about as much with the reflections on as off.
- **Plain sky as the look we suggest.** It is the only look whose share 0.75 keeps the sunny gold
  center under 1 (Stepped sky rounds the reflection up to the next band, 1.25), it matches what
  other toon shaders do, and it adds no second set of hard shapes to the toon picture. Stepped sky
  stays as the experiment.
- **A share instead of a menu.** We first tried three choices: the reflection added on top (gold
  shone white), the reflection alone (the toon light side was gone) and the reflection taking the
  diffuse's dark band (looked odd). One slider from 0 (today's toon metal) to 1 (the reflection
  alone) covers the useful range, and the energy split never adds up past the larger of the two parts (that part can still be past
  white: studio gold, see the note above). The
  starting 0.75 is our own pick from comparison pictures: gold reads as gold with a bright sun
  spot, and the light and dark side still shows. 0.5 still looked cream-white.
- **Edges reflect more off by default.** It is the physically right direction, but in our skies
  the edge mirrors darker horizon and ground, so it reads as a dark outline. Cost: one lookup
  table read per pixel while it is on.
- **Natural blend.** Our own idea; the soft-to-sharp edge is like the "feather" or border-blur
  slider of common toon shaders, tied to the blend weight. It costs two or three extra map reads
  per pixel while the tick is on and the slider is between the ends.

---

## Toon switches, panel folds and Natural blend (Both)

**What gets done.** On/off switches for the parts of the toon look, so each one can be shown or
hidden with one click while its settings are kept: Highlight on, Toon shadow, Band colors on, and
an Off choice at the end of the Ambient Source menu. Saved presets also keep Toon normal maps and NPR
uses tone mapping. Every part inside a panel section becomes a fold with its own heading box, and
in NPR shading each part's main switch stays above its fold. Natural blend from Toon reflections
grows into one tick per blend slider, each with its own Softness, shown by a "Natural blend"
button under the sliders.

**Files.** `shaders/npr_terms.glsl`, `shaders/hybrid_main.glsl`, `src/settings.h`,
`src/renderer.cpp`, `src/presets.h`, `src/presets.cpp`, `src/ui.cpp`.

**How.**

1. **The switches** (all on by default, so the picture does not change until you use them):
   - *Highlight on*: a uniform like Rim on; `specularStylized` returns 0 while it is off.
   - *Toon shadow*: while it is off the toon shadow is 1 everywhere, so the toon side has no cast
     shadows (the dark side still comes from the bands) and the PBR side keeps its shadows.
     `blendedShadowAt`, which the band edges use for their width, does the same, so the band edges
     stay as soft as before.
   - *Band colors on*: nothing in the shader; while it is off the renderer sends white for the
     band colors. White is already the "no color" value, and the colors you picked stay saved.
   - *Ambient Off*: a fourth Source choice that gives no toon ambient. It is last in the menu, so
     the numbers in older saved presets keep their meaning.

   Each `if` sits after the lines that work out the edge widths (they need every pixel), and the
   lines of the usual path are left as they are. That keeps the default picture exactly the same,
   pixel for pixel: changing an existing line even slightly can change the rounding in a few pixels.

2. **Grey-outs.** A switch that is off greys the settings it makes useless (Highlight: Threshold,
   Strength, Follows ramp bands; Toon shadow: Threshold; Band colors: the color boxes and Ambient
   takes band colors; Ambient Off: Ambient color and Ambient takes band colors). The blend sliders
   stay usable, since they still fade the PBR term; their tooltips say that toward NPR the term
   fades out.

3. **Presets.** The saved presets file gets five new lines (`highlightOn`, `toonShadowOn`,
   `bandColorsOn`, `toonNormalMaps`, `toonUsesToneMapping`). A file saved before has none of them,
   so they keep their default (on). The three toon styles turn the three NPR switches on and leave
   Toon normal maps and NPR uses tone mapping alone; the mixes do not touch any switch.

4. **Folds.** `subPart` in `ui.cpp` draws each part heading as an ImGui tree node with a frame
   (`ImGuiTreeNodeFlags_Framed`), a gray a little darker than the section headers and a smaller
   frame padding, so the box is about as high as a line of text. A part inside a part (the band
   parts in Ramp, the Presets inside Materials) is moved in one step with `ImGui::Indent`. The
   main switch of a part is drawn after its heading but before the `if` on its open state, like
   the Look menu of Reflections, so it shows even while the part is folded. ImGui keeps the open
   state while the program runs (it is not written to `imgui.ini`).

   | Part (NPR shading) | At start | Always shown |
   |---|---|---|
   | Ramp | open | Ramp menu |
   | Band edges, Band brightness, Band colors (inside Ramp) | closed | Band colors on (under Band colors) |
   | Shadow | open | Toon shadow |
   | Highlight | open | Highlight on |
   | Reflections | open | Look |
   | Rim light | closed | Rim on |
   | Ambient | open | Source |

   In the Blend section, Presets, Normal maps and Materials start closed as before.

5. **Natural blend for every term.** A plain mix of a sharp toon edge and a smooth PBR term shows
   a faint hard edge at half strength, like a second picture laid on top. With Natural blend on for
   a slider, each toon edge of that term goes from soft to sharp as the slider moves toward NPR,
   and the rim's reach grows; the PBR and NPR versions are still mixed. The edge gets an extra half
   width `soft = S x (1 - w)` (`naturalSoftness(term, w)` in `npr_terms.glsl`), where `S` is that
   slider's Softness (0 to 0.5, default 0.25, `DEFAULT_NATURAL_SOFTNESS`) and `w` is its weight.
   The edge takes `max(usual width, soft)`, and the term is still `mix(PBR, NPR, w)`. So at low
   weight the toon shape is soft and faint, and it sharpens into the usual crisp edge as the slider
   reaches 1, with no hard half-strength line on the way. The reflections morph separately (step 4
   of Toon reflections). Per term:
   - *Shadow*: the toon shadow edge (`shadowWidth`), widened before its cap at
     `min(threshold, 1 - threshold)`, so near the ends of the Threshold slider it barely softens.
     The band edges inside cast shadows use the same width, so they stay in step.
   - *Diffuse*: both band edge widths in `bandSteps`.
   - *Specular*: the highlight edge in its sliding window, so a soft glow grows into the toon spot;
     with Follows ramp bands the band look-up softens the same way.
   - *Ambient*: only the edges it has, From sky, banded and the band-color tint (`bandSteps` with
     the Ambient weight). Flat and From sky have no edge, so they mix as before.
   - *Reflections*: the morph from Toon reflections, with this slider's Softness for its step
     edges. It needs the Prefiltered method and Look not Off.
   - *Rim*: the edge softens and the rim also reaches in only `Width x w`, so it starts as a thin
     soft sheen along the outline and widens into the full toon rim.
   - *Tone mapping*: no tick; mixing two curves per pixel is already one smooth curve.

   The ticks and Softness values are arrays in `Settings` like the weights (six when this part was
   built, `naturalBlend[6]`, `naturalSoftness[6]`; seven since the Outline, which adds its own tick,
   see below), sent as the uniform arrays `uNaturalBlend` and `uNaturalSoftness`; the shader finds
   each shading term's place with `TERM_SHADOW` to `TERM_RIM` (`TERM_OUTLINE` only keeps the
   arrays the right size). The
   rim's growing reach runs only with the Rim tick on, and the morph only with the Reflections
   tick on. The ends stay exact: at `w = 1` the extra width is 0, and at `w = 0` the mix takes only
   the PBR term. With a tick off its `soft` is 0 and `max(width, 0)` is the width itself, so with
   all ticks off the picture is the same as before, pixel for pixel. The ticks are model-wide; a
   material with its own blend sliders uses them with its own weights, since those are the weights
   the shader sees for its pixels.

6. **Natural blend in the panel.** Above the blend sliders, a "Natural blend" button with an arrow shows
   or hides the ticks (hidden at start; this is panel state only, a `static bool` in `ui.cpp` that
   is not saved, and the ticks keep working while hidden). Its label counts the ticks that are on,
   for example "Natural blend (2 on)". While shown, an "All" tick next to it ticks all of them
   (six then, seven since the Outline), or unticks them when all were on. Both sit above the rows, so the Softness rows that appear
   below never push them down the panel. Each blend row gets a small tick at its left end
   (`blendRow` in `ui.cpp`). A ticked row shows its own Softness slider just under it, in smaller
   text (`ImGui::PushFont(nullptr, size)`) with a thinner bar and a small gap after it; its bar
   starts and ends like the blend bars. So that the bars still line up, every row of
   the block (Tone mapping too) starts one tick further right while the ticks are shown and ends
   at the same place. The Shadow tick greys out with the Shadow slider (shadows off) and the Rim
   tick with the Rim slider (rim off). Reset Blend and Reset all put all the values back. Saved
   presets keep them as `shadowNatural` ... `rimNatural` and `shadowNaturalSoftness` ...
   `rimNaturalSoftness`. An older file's single `naturalBlend` and `naturalSoftness` lines are
   skipped quietly like other old names, so such a file loads with all ticks off and 0.25 (one saved
   with the old tick on loses only its natural reflections, the one thing that tick changed). The
   toon styles and the mixes leave them alone.

**Choices and why** (for the slides):

- **A switch instead of setting a value to zero.** Highlight off gives the same picture as Strength
  0, and Band colors off the same as white colors, but a switch keeps your values and is one click
  to compare with and without.
- **Toon shadow off keeps the dark side.** The cast shadow goes, but the bands still turn dark
  where the surface faces away from the light, so the shape still reads. A soft PBR shadow on the
  toon side was the other idea; we kept the toon side free of physical shadows instead.
- **Off at the end of the Ambient menu.** At the start it would read more naturally, but every
  saved preset would then need its number moved.
- **Soft edges tied to the weight.** Soft toon edges themselves are common: toon shaders such as
  UTS2 and lilToon have "feather" sliders that blur the border between light and shadow (from
  memory). Tying the softness to the blend weight, and letting the rim's reach grow with its
  weight, is our own pick; side-by-side pictures showed it reads as one picture instead of two.
  Cost: one `max` per edge and a multiply per term (with the tick off the `max` just keeps the
  usual width).
- **A tick per slider, hidden behind a button.** It lets us compare Natural blend term by term.
  A Softness of 0 alone would not switch a term off, since the rim's reach and the reflection
  morph would still run, so each term needs its own tick. The button keeps the Blend section as
  short as before until you want the ticks. Softness 0.25 keeps the toon shapes visible at weight
  0.5, while 0.5 hides most bands until about 0.75.

## Outline (NPR)

**What gets done.** A line of flat color around the model and wherever one part sits in front of
another, in the NPR and Hybrid views. Off at the start, so the picture does not change until you
tick it. One common color and width for the whole model, and any material can get its own color
and width ("Own outline"), for example reddish brown around skin and black around cloth.

**Files.** `shaders/outline.vert`, `shaders/outline.frag`, `src/renderer.cpp`, `src/renderer.h`,
`src/settings.h`, `src/camera.h`, `src/main.cpp`, `src/presets.h`, `src/presets.cpp`, `src/ui.cpp`,
`shaders/npr_terms.glsl` (array sizes only).

**How.**

1. **Inverted hull.** "Hull" means a shell around the model. After the model and the ground, and
   before the sky, the model is drawn a second time with the outline shader, which pushes every
   corner out along its normal:

   ```glsl
   vec4 world = uModel * vec4(position, 1.0);
   world.xyz += worldNormal * uOutlineWidth;   // width in world units
   ```

   With `glCullFace(GL_FRONT)` only the back faces of this slightly bigger shell are drawn. The
   model's own front hides them everywhere except just past its edge, where they show as a band:
   the line. Parts in front of other parts get a line too, as the shell of the front part shows
   over the part behind it. The depth test does all the work, so no extra target is needed, and
   the 4x multisampling smooths the line like any other edge. Cut-out parts (leaves, fences)
   leave out the pixels below the same alpha cutoff as in the lighting pass, without the edge
   smoothing, so they match it exactly only with Smooth cut-out edges off. Culling goes back to normal afterwards.
2. **Width rule.** The Width (0 to 8, default 2) is in pixels as seen at the start view in a
   window 1080 pixels high. `outlineWorldWidth` turns it into world units: the scene at the
   camera's start distance is `2 x distance x tan(field of view / 2)` high, spread over 1080
   pixels. The shell keeps that distance in the world, so the line grows when you zoom in, gets
   thinner when you zoom out and keeps the same share of the picture at any window size. Every
   model is fitted to the same size, so this works the same for every model. The 1080 pixels hold
   for a view at least as wide as it is tall. A narrower view (each strip of the three-view mode
   in a wide window, for example) widens the vertical field of view to fit the model, so model and
   line both get smaller in pixels: the line keeps its share of the model, not its pixel count.
3. **Exact color.** The outline shader writes the color with alpha 0, the same mark the grid
   uses. The tone mapping pass gives such pixels only the sRGB step, so the line shows exactly the
   picked color: not lit, not brightened by exposure or the tone curve. The color is picked by
   eye, so it is sRGB in the panel and turned into linear before it is sent. The outline is never
   drawn into the shadow map, so it casts no shadow.
4. **Hybrid weight and the fade.** Outline is the seventh blend slider, next to Rim, also in a
   material's Own blend. PBR never draws it and NPR always draws the full line. In Hybrid the
   weight scales the width (0 no line, 1 full width). With its Natural blend tick on, the line
   keeps its full width and fades instead: the shader keeps it on only a share of the pixel's 4
   samples through `gl_SampleMask`. Each sample is then either exactly the outline color or the
   normal picture, so the color never mixes with tone-mapped light. Four samples alone would give
   only four steps, so a 2 x 2 dither (each pixel of a 2 x 2 block rounds a little differently)
   spreads that to 16 steps. Each pixel of the block also starts at a different sample, so the
   kept samples take turns and the line's soft edge stays as smooth as the full line's. The
   shader is told the real sample count of the HDR target (the driver may give more or fewer than
   the 4 asked for), and the full line sets every bit of the mask. Its Softness row is greyed, as
   the fade is the softening.
5. **Per material.** In the Materials part of Blend, the picked material has an "Own outline" tick
   under "Own blend", with Outline color and Width factor (0 to 3, default 1) under it. The first
   tick copies the common color, so nothing jumps; 0 removes that material's line. Like Own blend,
   the values are kept while the program runs (unticking keeps them) and are not written to a
   file. `drawOutline` sets the color and width for each part, so a part with Own outline gets its
   own. The material's Outline blend weight still comes from Own blend. The material's Reset, the
   list's Reset all and the panel's Reset all cover it; everything is greyed while the outline is
   off.
6. **Panel and presets.** An "Outline" fold in NPR shading after Rim light, with Outline on above
   the fold and Color and Width inside. Toon style presets and the Mix presets leave the outline
   alone. Saved presets store the outline settings under new keys; an older file loads with the
   defaults.

**Known limits.**

- Thin single-sheet parts such as leaves mostly get no line: a sheet has faces on one side only,
  so seen from the front its shell has no back faces to show.
- Hard-edged corners split: where a mesh has two normals at one corner (a sharp edge), the shell
  opens a small gap there. This goes away once normals are smoothed (the "Smooth toon normals"
  extra).
- Below about 1.5 pixels in Hybrid (without the Natural tick), the inner lines drop out before the
  silhouette.
- Ribbed parts such as the helmet's hose: each rib's shell covers the next groove, so wider lines
  merge and fill the grooves with the line color. Give such a part Own outline with a small width
  factor, or 0 for no line there.

**Choices and why** (for the slides):

- **Inverted hull, not edge detection on the picture.** Unity Toon Shader, lilToon and Guilty Gear
  Xrd all use the hull. It gives each material its own color and width for free (one setting per
  part), costs about 0.01 ms on the helmet, and the multisampling smooths it. A screen-space line
  (looking for jumps in depth and normals) cost 0.13 to 2.3 ms in our tests and finds leaves and
  sharp edges better, but would need an extra image of material numbers for per-material colors.
- **Width that belongs to the model.** The default in Unity Toon Shader and lilToon. Guilty Gear
  keeps the line the same on screen instead; that would be one extra line of code if we ever want
  it.
- **Fade by samples, not see-through.** A see-through blend would mix the plain outline color with
  tone-mapped light in one sample. Dropping samples is the same idea as the smooth cut-out edges
  (alpha to coverage).

---

## Fly camera (Both)

**What gets done.** A second way to move the camera: fly freely through the scene with the
keyboard and mouse, next to the orbit camera. Orbit stays the default. `F` or the Mode menu in the
Camera section switches; the section also has a Fly speed slider and a line listing the keys.

**Files.** `src/camera.h`, `src/camera.cpp`, `src/main.cpp`, `src/ui.cpp`, `src/ui.h`.

**How.**

1. **Same numbers as orbit.** `Camera` keeps `yaw`, `pitch`, `distance` and `target` and gains
   `mode` (`CAMERA_ORBIT` or `CAMERA_FLY`) and `flySpeed`. The view is still
   `eye = target + distance * direction(yaw, pitch)` and `glm::lookAt(eye, target, up)`, so
   `cameraView` and `cameraProjection` did not change, and orbit to fly changes no number (no jump).
   In fly mode the target is simply a point `distance` in front of the eye.
2. **Moving.** `flyCamera(camera, right, up, forward, seconds)`:
   - `front = -direction(yaw, pitch)` (the direction points from the target to the eye),
     `side = normalize(cross(front, (0, 1, 0)))`, `up = (0, 1, 0)`.
   - `move = right * side + up * worldUp + forward * front`. With no key held it returns at once,
     so the numbers stay exactly as they are. When two keys add up to more than length 1 (W and D
     together), `move` is divided by its length, so every direction goes at the same speed.
   - `eye += flySpeed * seconds * move`, then
     `target = eye - distance * direction(yaw, pitch)`, so eye and target move together.
   - If the eye ends up more than 40 units from the center it is pulled back onto that sphere
     (`eye * 40 / length(eye)`), well inside the far plane at 100.
3. **Keys.** `handleFlyKeys` in `main.cpp` adds up `glfwGetKey(window, GLFW_KEY_W)` (and S, A, D,
   E, Q) == `GLFW_PRESS` into right, up and forward. GLFW names keys by their place on a US
   keyboard, so they stay in the same spot on other layouts. `F` toggles the mode once per press,
   with the same "was it down last frame" check as `R`. The key's state is stored every frame, even
   while the panel has the keyboard, so letting go of a slider with `F` held is not a new press.
4. **Frame time.** `glfwGetTime()` at the start of each frame minus the last frame's time, capped
   at 0.1 s with `std::min`, so a slow frame (a model load) does not throw the camera forward. The
   first time is taken right before the loop, after loading. Speed times this time gives the same
   distance per second at 30 or 144 fps; below 10 fps the cap makes flying slower.
5. **Looking around.** `lookAroundCamera(camera, dx, dy)` uses the orbit's 0.3 degrees per pixel and
   signs (`yaw -= dx * 0.3`, `pitch += dy * 0.3`), clamps pitch to plus or minus 89 so the view
   never flips, and keeps the eye where it is: the target swings around it (no mouse movement, no
   change). The wheel calls `flyWheelCamera`, which flies forward for 0.1 s times the wheel steps
   (a trackpad gives fractions of a step, so it moves smoothly; turning back gives a negative time).
6. **Back to orbit.** `setCameraMode` keeps the eye and points it at the center:
   `yaw = degrees(atan(eye.x, eye.z))` (kept as it was when the eye is straight above or below the
   center, where any yaw fits), `pitch = degrees(asin(eye.y / length))` clamped to 89,
   `distance = clamp(length(eye), 1.5, 20)` and `target = (0, 0, 0)`. The clamps can move the eye
   a little. So orbit, zoom and their
   limits work as before. Reset camera and Reset all set `camera = Camera()`: the start view in
   orbit mode, speed 2.
7. **Panel and the keyboard.** `ImGui::Combo("Mode##camera", &mode, "Orbit\0Fly\0")`, then
   `sliderWithBox` for Fly speed (0.2 to 10, default 2) inside `ImGui::BeginDisabled(...)` /
   `ImGui::EndDisabled()` so it is greyed in orbit mode, and `ImGui::TextWrapped` for the keys. The
   fly keys and `F` are skipped while `ImGui::GetIO().WantCaptureKeyboard` is true, which ImGui
   sets while any control is in use: typing in a number box and also dragging a slider. ImGui sets
   it inside `NewFrame` from the last frame, so on the frame a slider is clicked it is still false;
   `ImGui::IsAnyItemActive()`, asked after the panel is built, covers that frame. Mouse look and the
   wheel are skipped while `WantCaptureMouse` is true, as for orbit.

**Choices and why** (for the slides):

- **One description for both modes.** A separate fly camera (position plus a front vector, as in
  the LearnOpenGL camera chapter) would need converting back and forth on every switch. Reusing the
  orbit numbers needs no conversion, so switching to fly cannot jump, and a saved view is just the
  mode, yaw, pitch, distance and target.
- **Pointer stays free.** Looking around is a left drag, like orbiting, so the panel stays usable
  and nothing needs releasing; it works with a trackpad click-drag too. Capturing the pointer would
  allow endless turning but would need its own way out and more care on a Mac.
- **W A S D with E up and Q down.** The usual layout in game engines' and 3D editors' fly modes. Space and Shift are left free for a later "faster" key.
- **Speed in units per second.** Every model is scaled so its longest side is 2 units, so the
  default of 2 is about one model length per second for every model; no extra scaling by model size
  is needed. Two keys at once go at the same speed as one.
- **Stop at 40 units.** Keeps the model inside the far plane, so near (0.1) and far (100) stay as
  they are. A far plane that grows with distance would be more code with nothing to gain in our
  scenes.

---

## Style presets (Both)

**What gets done.** A "Style" part in the Blend section, right above Presets and open at start,
with five buttons. One click sets a whole look that works on any model: everything the Style owns
comes out the same whatever you had before. The view mode and debug view, the model, the camera and
each material's Own blend and Own outline stay as they are, so a material with Own blend keeps its
own mix of Hybrid and NPR.

**Files.** `src/presets.h`, `src/presets.cpp`, `src/ui.cpp`. No shader change.

**How.**

1. **One struct per look.** `StylePreset` holds the name, the tooltip text, a whole
   `ToonStylePreset` for the NPR shading, then Toon reflections, the outline, all seven blend
   sliders and Tone mapping, the seven Natural blend ticks and Softness values, Toon normal maps,
   NPR uses tone mapping, the tone curve, exposure and the environment entry. The five looks are
   one table, `STYLE_PRESETS`, like the toon styles and mixes.
2. **Nothing left over.** `applyStyle` calls `applyToonStyle`, then copies every other value, so
   it sets all 60 values a saved preset holds plus the tone curve, exposure and sky (rotation 0,
   intensity 1, Sky as background). Because every value is set, pressing the same button twice
   gives exactly the same picture.
3. **Highlight.** `matchingStyle` returns the Style whose values are all still in place, or -1.
   The first time it runs it applies each style once to a default `Settings` with `applyStyle`
   itself and keeps the results, so the wanted values can never differ from what the button sets.
   Each frame it compares the settings with those results through the saved preset list
   (`presetFields`) and the six extra values: numbers within 0.0005, menus and ticks exactly. No
   settings are copied per frame. The panel draws the matching button with
   `ImGui::PushStyleColor` for `ImGuiCol_Button` (blue 37, 125, 224), `ImGuiCol_ButtonHovered` (a
   little lighter) and `ImGuiCol_ButtonActive`, and pops the three after it.
4. **Click on the next frame.** ImGui reports a click only while it draws that button, when the
   buttons before it are already drawn. So a click is stored and applied at the start of the next
   frame (`applyClickedStyle` right after `ImGui::NewFrame`); the picture and the lit button then
   change in the same frame.
5. **Panel.** `stylePart` is a `subPart` with `startOpen` true; the buttons go through
   `wrappingButton`, so they wrap in a narrow panel, inside `ImGui::PushID("Style")` so they never
   clash with the Mix or Toon style buttons. The tooltips are long, so `styleTooltip` wraps them at
   about 22 font sizes (less in a very small window) and places them itself with
   `ImGui::SetNextWindowPos` before `ImGui::BeginTooltip`: below the mouse, else above it, else as
   low as fits, moved left until it fits. ImGui's own placement would rather cut a tooltip at the
   window edge than cover the mouse, which happened in the smallest window.

**The looks** (W = the seven blend sliders Shadow, Diffuse, Specular, Ambient, Reflections, Rim,
Outline; TM = Tone mapping slider; all use Partly cloudy, exposure 1, Toon normal maps and NPR uses
tone mapping on):

| Style | NPR shading | Outline | W, TM | Tone curve |
|---|---|---|---|---|
| Anime cel | two bands, dark 0.6 light violet, flat ambient, highlight 0.7 follows bands, thin rim 0.12 / 0.5 | on, dark violet, width 1 | all 1, 1 | Off |
| Soft illustration | three bands from cool blue to warm, ambient from sky, highlight 0.5, rim 0.2 / 0.3 | off | 0.5 0.6 0 0.5 0 1 1, 0.5 | Off |
| Comic | three bands, dark 0.1, highlight 0.6 strength 1.5, ambient Off, no rim, Stepped sky reflections | on, black, width 4 | all 1, 1 | Off |
| Real with toon accents | default bands, rim 0.3 / 0.6 | off | 0 0 1 0 0 1 1, 0 | ACES fit |
| Test1 | two bands, edge 0.5, dark 0.3 warm peach gray, highlight 0.6 / 0.6 follows bands, cool white rim 0.15 / 0.4, Plain sky reflections share 0.5 | on, warm dark brown, width 0.6 | 1 0.8 0.3 0.5 0.2 1 1, 0.3, Natural blend on Diffuse to Reflections | Off |

**Checks.** With no Style clicked the picture is the same as before this part, pixel for pixel, in
every view mode and a few debug views, with and without shadows. Each Style gives the same
picture from the defaults, from every other Style and from a messed-up panel, as long as the
settings it leaves alone (light, camera, view, Own blend materials) are the same, and a second
click changes nothing. The light,
shadows, view, camera, model and material values stay exactly as they were. The reset arrows,
Reset all, the Toon style and Mix buttons and saved presets work as before; resets go to the
program defaults.

---

## Model setups (Both)

**What gets done.** A "Setups" part under the model menu in the Model section. A setup is a saved
snapshot of nearly the whole panel for one model, so a prepared view for the demo opens in one
click: the look, light, sky, camera and each material's own values. Ready-made setups for the
sample models come with the repository; your own go to a local file that Git ignores.

**Files.** `src/setups.h`, `src/setups.cpp` (new), `src/presets.h`, `src/presets.cpp`,
`src/camera.h`, `src/camera.cpp`, `src/ui.h`, `src/ui.cpp`, `src/main.cpp`, `CMakeLists.txt`,
`.gitignore`, `assets/ready-made-setups.txt` (new). No shader change.

**How.**

1. **One list of values.** `setupFields(settings, camera)` starts with the saved preset list
   (`presetFields`, now shared from `presets.h` together with `readField`, `writeField`,
   `numberText` and the temporary-file write) and adds the tone curve, exposure, the sky, the
   sphere material with color, metallic and roughness, Smooth cut-out edges, the view mode, the
   light, the shadows, Realistic normal maps, Normal strength and five camera lines (`cameraMode`,
   `cameraYaw`, `cameraPitch`, `cameraDistance`, `cameraTarget`). Making, reading, writing and
   applying a setup all go through this one list, so a new value is one more line there.
2. **The file.** The same text format as `saved-presets.txt`: `setup <name>`, `model <name>`, one
   `key value` line per field and one `material` line per material with its number, Own blend,
   seven weights, Own outline, outline color, width factor and the name last (names may have
   spaces). Numbers are clamped to the slider ranges; `cameraDistance` uses the camera's own limits
   1.5 to 20, moved to `camera.h` for that. Unlike saved presets, an unknown key does not end the
   setup: it is skipped and counted, so a file from a newer version with one more value still
   loads. `cameraMode` must be 0 or 1; any other number is a bad line, not clamped. The file is
   opened in binary mode (a stray Ctrl+Z byte would end a text-mode read on Windows), a byte order
   mark at the start and a carriage return at the end of a line are dropped. Reading stops after
   1,000 setups or at a line over 4 KB; the panel then says the file is too large, and Save setup
   and Delete are off so the part that was read never replaces the whole file. Save setup also
   refuses a new name once the file holds 1,000 setups, so it never makes such a file. The light yaw is
   brought back into -180 to 180 rather than clamped (a fast drag could go past 180 before).
3. **Keeping other setups.** Each setup read from the file keeps its lines as they were
   (`fileText`), and `writeSetups` writes those back unchanged; only a setup saved in this run is
   written from its values. So saving never changes another model's setups, not even lines this
   version does not know. Blocks that can not be read (no `model` line, a bad name, an older copy
   with the same name) and the comments at the top are not kept, so they disappear at the next
   save; the README says so. The new file goes to `saved-setups.txt.tmp` first; then the old file
   is renamed to `saved-setups.txt.old`, the new one takes its name, and `.old` is removed. If the
   program stops in between, the next start reads `.old`. The saved presets use the same steps.
4. **Which model.** A setup stores the model's name in the menu (`FlightHelmet.gltf`, `Sphere`,
   `Sphere grid`), never a full path, so a folder name never ends up in the file. The panel lists
   only the setups whose model name matches the shown model.
5. **Materials.** `makeSetup` stores every material with Own blend or Own outline ticked.
   `applySetup` first unticks both for every material of the shown model, then finds each stored
   material: by name when exactly one material has it, else by its number when that material has
   the same name (a material stored without a name is found by number). A material whose name has
   a tab or a line break, or over 255 bytes, is not stored at all, because its number alone could
   point at another material later; the panel says how many were left out. When two stored
   materials land on the same material, the first one wins and the second counts as not found.
   The ones not found are counted, and the panel shows "N material(s) of this setup were not found" until the next setup
   click or model change.
6. **Camera.** The mode and the camera numbers (yaw, pitch, distance and the target's x, y, z) are
   copied straight into `Camera`. `setCameraMode` is not used,
   because switching to orbit turns the camera to the center, which would move a saved fly view.
   The fly speed is not part of a setup.
7. **Panel.** `setupsPart` shows "Ready-made" and "Saved" buttons through `wrappingButton`, a
   right-click `BeginPopupContextItem` with Delete on the saved ones, and an
   `InputTextWithHint` name box with Save setup (Enter saves too). Saving and deleting write the
   file first and change the list only when that worked. A clicked setup goes through
   `keepEdgesApart`, so a hand-edited file can not leave the three-band edges crossed.

**Ready-made setups** (all in the three-strip view; numbers in `assets/ready-made-setups.txt`):

| Setup | Model | What it sets |
|---|---|---|
| Helmet, leather realistic | FlightHelmet | Classic toon, mix Toon light, real sky, light -30 / 15, LeatherPartsMat Own blend 0 0 0 0 0 1 (Outline 1), closer camera |
| Helmet, Test1 | FlightHelmet | Test1 Style, Own blend on every material: hose, rubber and plastic toon-leaning (1 1 0.6 0.8 0.5 1), metal realistic (0 0 0 0 0 0.5), leather (0.3 0.2 0 0.2 0 0.5), lenses all 0 including the Outline weight (Own outline stays off), closer camera |
| Helmet, two materials | FlightHelmet | as "leather realistic" plus RubberWoodMat Own blend 0 0 1 0 0 0 |
| Gold sphere, toon reflections | Sphere | Gold sphere material, every blend slider 0.5, Partly cloudy, Look Plain sky, share 0.75 |
| Grid, shadow close-up | Sphere grid | Classic toon, mix Toon light, real sky, light 70 / 35, camera close on the bottom corner from behind (yaw 150, pitch 30, distance 1.5) |

The helmet ones use the closer helmet camera of the Style pictures (yaw 25, pitch 10, distance 1.6,
looking at 0, 0.35, 0), because at the start view the helmet is small in each strip.

**Choices and why** (for the slides):

- **A setup per model, a Style for any model.** A Style is a look that works everywhere; a setup is
  "this model, exactly like this", including the per-material blends a Style can not know about.
- **Name in the menu, not the path.** The same setup works on another computer, and no private
  folder names end up in a file.
- **Two files.** The ready-made file is tracked and never written by the program, so the samples
  can not be changed by accident; `saved-setups.txt` and `assets/models/*` are in `.gitignore`, so a
  setup or model you may not share stays on your machine.
- **Missing materials go back to model-wide.** Applying a setup gives the same picture whatever was
  clicked before, which is what a demo step needs.
- **Debug view and shadow map size stay out.** A setup leaves the debug view as it is (a debug
  view such as Metallic stays on), and the map size is a speed choice for each computer.

**Checks.** Save, change everything (style, light, sky, view, exposure, tone curve, normal maps,
shadows, materials, camera in fly mode), click the setup: the same picture pixel for pixel, also
after a restart. With no setup clicked the picture is the same as before this part. A damaged or
hand-edited file (garbage, unknown keys, huge or missing numbers, very long lines) loads without a
crash, with a note how many lines were skipped. An Own outline width factor of 0 comes back as 0.
Saved presets, the Style, Toon style and Mix buttons and every reset work as before.

---

## Sources

- LearnOpenGL, the PBR chapters (theory, lighting, IBL) and the shadow mapping chapter, for the
  Cook-Torrance, shadow map and cubemap formulas. The two IBL chapters (Diffuse irradiance,
  Specular IBL) were the starting point for environment lighting and the comparison in its
  "Choices and why".
- Brian Karis, "Real Shading in Unreal Engine 4" (2013), for `a = roughness^2`, as background
  for the `k` remap in LearnOpenGL's geometry term (we use Heitz's visibility term instead), and
  for the split sum of environment lighting (prefiltered map plus lookup table, N = V = R).
- The glTF 2.0 specification, for the material layout and accessor structure, and its Appendix B
  for the Cook-Torrance formulas.
- Walter, Marschner, Li and Torrance, "Microfacet Models for Refraction through Rough Surfaces"
  (2007), where GGX comes from. The toon highlight uses it too.
- Schlick, "An Inexpensive BRDF Model for Physically-based Rendering" (1994), for the Fresnel
  approximation.
- Eric Heitz, "Understanding the Masking-Shadowing Function in Microfacet-Based BRDFs" (2014), for
  the height-correlated visibility term.
- Khronos glTF Sample Renderer (the code behind the glTF Sample Viewer), `brdf.glsl` and
  `pbr.frag`, for how the visibility term and the diffuse weight are put together, and `ibl.glsl`
  and `ibl_filtering.frag` for the environment maps and how they are combined.
- Mark Colbert and Jaroslav Krivanek, "GPU-Based Importance Sampling" (GPU Gems 3, chapter 20,
  2007), for reading a blurrier source level for rarely picked samples.
- Carmelo J. Fdez-Aguera, "A Multiple-Scattering Microfacet Model for Real-Time Image-based
  Lighting" (Journal of Computer Graphics Techniques, 2019), for the multiple-bounce compensation.
- Poly Haven (polyhaven.com), for the five environment images (CC0; see `assets/CREDITS.md`).
- Lake, Marshall, Harris and Blackstein, "Stylized Rendering Techniques for Scalable Real-Time 3D
  Animation" (NPAR 2000), for the ramp lookup of the toon diffuse.
- Mitchell, McTaggart and Green, "Shading in Valve's Source Engine" (SIGGRAPH 2006 course), for
  Half Lambert, and Mitchell, Francke and Eng, "Illustrative Rendering in Team Fortress 2" (NPAR
  2007), for the same remap into a ramp, multiplied by the albedo.
- Stefan Gustavson, "Procedural Textures in GLSL" (OpenGL Insights, chapter 7, 2012), for the
  `aastep` soft edge of the toon highlight.
- Krzysztof Narkowicz, "ACES Filmic Tone Mapping Curve" (2016), for the ACES fit.
- Ravi Ramamoorthi and Pat Hanrahan, "An Efficient Representation for Irradiance Environment
  Maps" (SIGGRAPH 2001), equations 3, 7, 9 and 10, for the 9-number fit of the sky used by the
  banded toon ambient.
- lilToon (lilxyzw, `lil_common_frag.hlsl` and `lts.shader`), Unity Toon Shader (Unity
  Technologies, `UniversalToonBodyDoubleShadeWithFeather.hlsl` and `UnityToon.shader`), the MToon
  1.0 specification (VRM Consortium) and Roystan's toon shader tutorial (`Toon.shader`), compared
  for Shadow color and Rim light: how each colors the shadow bands, treats the cast shadow and the
  ambient, and shapes, masks and colors its rim.
- The outline pages of the Unity-Chan Toon Shader 2 manual and Unity Toon Shader docs, lilToon's
  outline docs and code (`lil_vert_outline.hlsl`), and Arc System Works' Guilty Gear Xrd outline
  slides, compared for the Outline: method, width unit, color and hard edges.

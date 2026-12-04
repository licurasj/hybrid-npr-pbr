# Architecture overview

How the viewer is put together, written so that either of us can explain it out loud. This is the
planned design. Update it when the code changes shape.

Terms the course did not cover are explained in the [glossary](#glossary) at the end.

## 1. The idea in one paragraph

The program loads a model, then draws it every frame in three passes: a shadow pass, a lighting
pass and a tone mapping pass. All of the interesting work is in the lighting pass, in one fragment
shader. That shader computes every lighting term twice, once the physical way and once the stylized
way, and then mixes the two results with a weight per term. Pure PBR is all weights at 0, pure NPR
is all weights at 1, and the hybrid is whatever the sliders say. The side-by-side view is the same
scene drawn three times with three sets of weights.

## 2. Modules

Each module is one `.h` and `.cpp` pair in `src/`. There is no scene graph, no entity system and no
material class hierarchy.

| Module | Responsible for | Hands on |
|---|---|---|
| `main.cpp` | Creates the window, loads everything once, runs the frame loop | Calls the modules below in order |
| `settings.h` | One plain struct with every value the UI can change: blend weights (five terms, the rim and the outline plus tone mapping), light direction, shadow settings (on/off, softness, bias, map size), exposure, tone curve and the two tone mapping ticks, ramp choice with each ramp's band edges, band brightness and band colors, the toon switches (Band colors on, Toon shadow, Highlight on), the toon shadow threshold, toon highlight threshold, strength and the follows-ramp tick, the toon ambient source (Off among them) with its flat color, the ambient-takes-band-colors tick, the toon reflections (look, Reflection share, Edges reflect more), the rim light (on, color, width, strength, lit side only, uses normal maps), the outline (on, color, width), environment choice, background, rotation, intensity and method, view mode, debug view, the grid, ground and axes ticks, the smooth cut-out edges tick, the Natural blend tick and Softness of each blend slider; the per-material values (an Own blend tick and seven weights, and an Own outline tick with an outline color and width factor, for each material; one list per model file, kept while the program runs), the picked material and its flash strength | Read by the renderer, written by the UI |
| `camera` | The camera in orbit or fly mode: turns mouse and key input (and, in fly mode, the time since the last frame) into a view matrix and a projection matrix; switches between the two modes | Two matrices to the renderer |
| `shader` | Reads GLSL files, joins them, compiles, links, reports errors, sets uniforms, reloads on request | A program id |
| `texture` | Loads images with stb_image and creates GPU textures with the right color space. Loads the `.hdr` environment image and turns it into a cubemap | Texture ids |
| `environment` | Builds the environment lighting maps from the cubemap (irradiance and prefiltered maps) and the BRDF lookup table, with small fragment-shader passes | Texture ids |
| `mesh` | Holds one vertex array (positions, normals, UVs) and draws it. Can generate a sphere, the cube for the sky and the flat ground plane | A drawable mesh |
| `model` | Reads a model file with Assimp (glTF first, but OBJ and FBX work too) and turns it into meshes and materials; each part remembers the number of its material, and the model keeps the material names | A list of mesh and material pairs, the material names |
| `material.h` | A plain struct: the texture ids and constant factors for one material, plus its glTF alpha mode, alpha cutoff and double-sided flag | Bound by the renderer before drawing |
| `color` | One small helper, `srgbToLinear`, for colors picked by eye (background, grid, axes, panel colors) | Linear colors |
| `framebuffer` | Creates the off-screen targets: the HDR target (a 4x multisample float color texture and a multisampled depth buffer) and the shadow map (a depth texture with depth compare on and its own framebuffer) | Framebuffer and texture ids |
| `renderer` | Runs the passes for one frame: works out the light's box, draws the shadow map, then the scene (model and ground) and the tone mapping | The final image on screen |
| `ui` | Draws the ImGui control panel: View and Blend first, then the other sections, all closed at start. Inside a section, each part is a fold with its own heading box (`subPart`: an ImGui tree node with a frame, a little darker and lower than the section headers; a part inside a part is indented one step). The Blend section holds a Style part (five whole-look buttons; the one whose values all still match is drawn in blue), a Presets part (mixes, saved presets), a Normal maps part and, for a model file, a Materials part: a list of the model's materials and the blend sliders and presets of the one picked. The Model section has a Setups part under the model menu: the ready-made and saved setups of the shown model, a name box and Save setup. The NPR shading section starts with the toon style buttons, then the Ramp, Shadow, Highlight, Reflections, Rim light and Ambient parts; each keeps its main switch (Ramp menu, Toon shadow, Highlight on, Look, Rim on, Source) just under its heading, outside the fold. At start it adds a system font with Chinese and Japanese letters to the panel font when one is found | Changes to `Settings` |
| `presets` | The built-in presets in three plain tables, toon styles (every NPR shading setting), mixes (the blend sliders) and Style presets (a whole look: every saved preset setting plus tone curve, exposure and sky), and the functions that copy one into `Settings` (`applyStyle`; `matchingStyle` tells the panel which Style is still in place); also reads, writes and applies the saved presets in `saved-presets.txt`, through one list of the settings a saved preset holds (`presetFields`; the milestone guide's "Presets and labels" part has the table) | Changes to `Settings`, the saved presets file |
| `setups` | Model setups: a snapshot of nearly the whole panel for one model, found by its name in the model menu. Reads the ready-made setups in `assets/ready-made-setups.txt` (never written) and reads and writes the saved ones in `saved-setups.txt`; makes a setup from `Settings`, the camera and each material with its own values, and applies one back (materials found by name, else by number when the material with that number has the same name). Its list of values is the saved preset list (`presetFields`) plus the rest (`setupFields`), read and written by the same functions as the saved presets | Changes to `Settings` and the camera, the saved setups file |

```mermaid
flowchart TD
  main[main.cpp<br/>window, loading, frame loop]
  ui[ui<br/>ImGui panel]
  settings[settings.h<br/>all adjustable values]
  camera[camera<br/>orbit and fly camera]
  model[model<br/>glTF loading]
  texture[texture<br/>images, cubemap]
  environment[environment<br/>lighting maps]
  mesh[mesh<br/>vertex arrays]
  material[material.h<br/>texture ids and factors]
  shader[shader<br/>compile, link, uniforms]
  framebuffer[framebuffer<br/>shadow map, HDR target]
  color[color<br/>sRGB helper]
  renderer[renderer<br/>shadow, lighting, tone map]

  main --> ui
  main --> camera
  main --> model
  main --> renderer
  ui -->|writes| settings
  settings -->|read by| renderer
  camera -->|view and projection| renderer
  model --> mesh
  model --> material
  model --> texture
  material --> texture
  main --> environment
  environment --> renderer
  mesh --> renderer
  material --> renderer
  shader --> renderer
  framebuffer --> renderer
  color --> renderer
```

The shaders live in `shaders/` as separate files:

| File | Contents |
|---|---|
| `mesh.vert` | Vertex shader for the lighting pass |
| `common.glsl` | Uniforms, the `Surface` and `Light` structs, texture reading, the shadow map lookup |
| `environment.glsl` | Reading the environment cubemaps with their rotation and intensity (used by the hybrid shader and the sky) |
| `pbr_terms.glsl` | The physical version of each lighting term |
| `npr_terms.glsl` | The stylized version of each lighting term |
| `hybrid_main.glsl` | `main()`: builds the inputs, calls both versions, blends, debug views |
| `shadow_depth.vert`, `shadow_depth.frag` | Shadow pass: depth only, cut-out parts leave out the same pixels as in the lighting pass |
| `fullscreen.vert`, `tonemap.frag` | Tone mapping pass |
| `skybox.vert`, `skybox.frag` | The sky behind the model |
| `sampling.glsl`, `irradiance.frag`, `prefilter.frag`, `brdf_lut.frag` | Startup passes that build the environment lighting maps and the lookup table |
| `outline.vert`, `outline.frag` | Outline pass: the model pushed out along its normals, one flat color, cut-out parts leave out the pixels below the same alpha cutoff (without the edge smoothing) |

GLSL has no `#include`. The `shader` module joins `common.glsl`, `environment.glsl`, `pbr_terms.glsl`,
`npr_terms.glsl` and `hybrid_main.glsl` in that order into one fragment shader. The split exists so that the two of
us can each work in our own file.

## 3. One frame, step by step

### On the CPU

1. Measure the time since the last frame (at most 0.1 s, so a slow frame such as a model load
   does not make the camera jump). Read mouse and keyboard input. Update the camera (orbit or
   fly mode; fly mode moves by speed times that time, so it feels the same at any frame rate above 10 fps) and
   the light direction.
2. Build the control panel. Slider changes go into `Settings`.
3. Compute the light's view-projection matrix: an orthographic box that looks along the light
   direction and encloses the ball around the model (not the ground, which casts no shadow).
4. When the Environment menu changed (and on the first frame): load the `.hdr` image, turn it into
   a cubemap and build its lighting maps (see "Made at startup" below).
5. When the Map size in the panel changed: make the shadow map again at the new size (if that
   fails, the old map and size are kept).

**One set of numbers for both camera modes.** The camera is always five values: the mode, yaw,
pitch, distance and a target point. The eye sits `distance` away from the target in the direction
given by yaw and pitch, and looks at the target. Orbit mode turns the eye around the target, which
stays at the scene center (0, 0, 0). Fly mode moves eye and target together with the keys and
swings the target around the eye with the mouse. Switching from orbit to fly changes no number, so
the picture does not jump. Switching back points the eye at the center again and keeps it where
it is, unless orbit's limits move it (closer than 1.5 or farther than 20 units, or almost straight
above or below). Saving these numbers (target as three) and reading them back gives exactly the
same view.

### Made at startup

These are drawn once with small fragment shaders, each a single triangle covering one face or
the whole table, and kept until the program ends or the environment changes:

| Map | Size | What it holds |
|---|---|---|
| Environment cubemap | 512 x 512 per face, all mip levels, RGBA16F | The sky itself, built on the CPU from the panorama |
| Irradiance map | 32 x 32 per face, RGBA16F | The soft light a matte surface facing each direction receives (fill light) |
| Prefiltered map | 512 x 512 per face, 6 mip levels, RGBA16F | The environment blurred for roughness 0, 0.2, ... 1, one level each (reflections) |
| BRDF lookup table | 512 x 512, RG16F | Two numbers per N.V and roughness that turn the prefiltered color into the reflected amount; made once, it does not depend on the image |

### On the GPU

| Pass | Draws | Reads | Writes into |
|---|---|---|---|
| 1. Shadow (skipped while Shadows on is unticked) | The model, seen from the light, depth only, every face (no culling). Cut-out parts leave out pixels below their alpha cutoff | Vertex positions, light matrix; for cut-out parts also the texture coordinates, vertex color alpha, base color texture alpha and factor alpha | Shadow map: a square 24-bit depth texture, 1024, 2048 (the start) or 4096 texels wide as picked in the panel, with its own framebuffer and viewport. Afterwards the HDR target is bound again and the viewport set back to the window |
| 2. Lighting | The model with the hybrid shader, once per view, then the gray ground plane (while Show ground is ticked, same shader), then the outline (step 2b), then the sky (a cube at the far depth, drawn only where nothing else is; skipped for the Plain background and in debug views), then the grid and axes | Material textures, shadow map, environment cubemap and its lighting maps, BRDF lookup table, camera and light uniforms, blend weights | HDR target: 16-bit float color and depth the size of the window, 4 samples per pixel. Alpha marks scene pixels (model, ground and sky 1, everything else 0) |
| 2b. Outline (while Outline on is ticked; NPR and Hybrid views only, not in debug views, never in the shadow pass) | Inside each view, after the model and the ground and before the sky: the model again with the outline shader, every corner pushed out along its normal by a fixed world distance (the Width, given in pixels at the start view in a 1080-pixel-high window), front faces culled so only the back of this bigger shell shows past the model's edge. A material with Own outline ticked uses its own color and its width factor (0 to 3) times the Width. Flat color with alpha 0, so the tone mapping gives it only the sRGB step. Hybrid: the Outline weight scales the width, or with its Natural blend tick keeps the width and draws on only a share of the pixel's samples (`gl_SampleMask`, with a 2 x 2 dither that also rotates which samples are kept; the real sample count is passed in). Culling is put back afterwards | Vertex positions and normals; for cut-out parts the texture coordinates, vertex color alpha and base color alpha; outline color, width and fade | The same HDR target, color and depth |
| 3. Tone mapping | One triangle that covers the screen, drawn once per view and once more for the area under the panel. Each sample of a pixel gets its own treatment, then they are averaged | Every sample of the HDR target, exposure, tone curve, tone amount of each view | The window's own framebuffer |
| 4. UI | The ImGui panel | ImGui draw data | The window's own framebuffer |

```mermaid
flowchart LR
  subgraph CPU
    input[Input, camera, light]
    panel[UI panel to Settings]
    lightmat[Light matrix]
  end

  subgraph GPU
    shadow[Pass 1: shadow<br/>depth from the light]
    smap[(Shadow map<br/>depth texture)]
    lighting[Pass 2: lighting<br/>hybrid shader, once per view]
    outline[Pass 2b: outline<br/>NPR and Hybrid views, when on]
    hdr[(HDR target<br/>float color, 4 samples)]
    tonemap[Pass 3: tone mapping<br/>each sample: exposure, tone curve, sRGB<br/>then average, once per view]
    screen[(Window)]
    imgui[Pass 4: UI panel]
  end

  textures[(Material textures,<br/>environment maps, lookup table)]

  input --> lightmat --> shadow
  shadow --> smap --> lighting
  textures --> lighting
  panel -->|weights| lighting
  panel -->|outline color, width, weight| outline
  panel -->|exposure, curve, tone amount| tonemap
  lighting --> hdr
  outline --> hdr
  hdr --> tonemap --> screen
  imgui --> screen
```

### The side-by-side view

In pass 2 the window is split into three vertical strips with `glViewport` and `glScissor`. The
model is drawn once into each strip with the same camera and light. Only the weights differ:
all 0 for PBR, the slider values for the hybrid, all 1 for NPR. The shadow pass runs once and is
shared. Drawing the scene three times is wasteful, but our scenes are one model, and it means the
comparison needs no extra shader code.

The tone mapping pass uses the same strips. It runs once per strip, cut to the strip with
`glScissor`, and each strip gets its own tone amount: how much of exposure and the tone curve it
gets. PBR always gets all of it (in a debug view only while the debug tick is on). NPR gets all of
it while the "NPR uses tone mapping" tick is on (the start) and none when it is off, so its colors
are shown as computed, only cut off at 1. The Hybrid view is set by a sixth blend slider, "Tone
mapping": 0 shows the Hybrid strip the way PBR is shown, 1 the way NPR is shown. Both ends are
the Hybrid strip's own shading, so the slider mixes two display treatments of it, not the PBR and
NPR pictures. With the tick on, both ends are the same and the slider changes nothing. One more
draw with amount 0 covers the area under the panel.

Each strip gets its name ("PBR", "Hybrid", "NPR") centered at its top, drawn with ImGui's
foreground draw list like the axis letters, white on a see-through dark box so it reads on any
sky. A strip too narrow for the box gets no label, so it never covers the next strip or the panel.

### Color space rule

All lighting math happens in linear color. Three places enforce this, and nowhere else touches it:

1. **Loading.** Base color and emissive textures are created with an sRGB
   format, so the GPU converts them to linear when the shader reads them. Metallic-roughness,
   normal and occlusion textures hold data, not colors, and are created with a plain format. The
   environment image is loaded as floats that are already linear. Colors we pick by eye, the
   background, grid and axis colors and the panel's base color and ambient color, are sRGB too:
   `srgbToLinear` turns each into linear once before it is used.
2. **Lighting.** The HDR target stores linear values, including values above 1. Its alpha channel
   marks what is scene: the model and the sky write 1, the plain background, grid, axes and
   outline 0 (so the outline shows exactly its picked color).
3. **Tone mapping.** The last shader applies exposure, a tone curve that brings bright values into
   the 0 to 1 range, and then the linear to sRGB conversion. Pixels marked as not scene get only
   the conversion, so the background, grid and axes look the same in every mode. `GL_FRAMEBUFFER_SRGB`
   stays off, so the conversion happens exactly once and ImGui is drawn afterward untouched.

Debug views follow the same idea. Base color and emissive are colors, so they get the sRGB step.
Metallic, roughness, normal, occlusion and shadow are data and are shown as stored, never
converted, so they match the Khronos glTF Sample Viewer. Whether a debug view also gets exposure and
the curve is a panel tick that sets itself when the debug view changes: off for base color,
emissive and the data views, on for the
diffuse, specular, ambient and reflection terms, which are light.
The term views and Shadow visibility show the blended value each view uses, so the NPR view shows
its hard toon shadow and Hybrid the mix. Occlusion is the value in the texture before its
strength, since only the PBR side uses it.

## 4. Data flow for one material

```
Files on disk           model.gltf or .glb, with its images
                        or a folder of loose textures (base color, roughness, metallic)
        |
        v  model + texture modules, on the CPU, once at startup
Loaded data             Mesh: positions, normals, UVs, tangents, indices
                        Material: base color texture (sRGB), metallic-roughness, normal and
                        occlusion textures (linear), constant factors
        |
        v  uploaded to the GPU once
GPU objects             Vertex array with attributes 0 position, 1 normal, 2 UV, 3 tangent,
                        4 second UV, 5 vertex color
                        2D textures
        |
        v  renderer, every frame, before drawing the mesh
Uniforms and bindings   Matrices: model, view, projection, light
                        Alpha mode, alpha cutoff and base color alpha (cut-outs)
                        Camera position, light direction, color and intensity
                        Texture units: 0 base color, 1 metallic-roughness, 2 normal (optional),
                        3 shadow map, 4 environment cubemap, 6 irradiance map,
                        7 prefiltered map, 8 BRDF lookup table, 9 occlusion, 10 emissive
                        Environment rotation, intensity, method and mip counts
                        Stylized parameters (band count, edges and brightness, shadow
                        threshold, highlight), debug view number
                        Normal map switches (Realistic, Toon) and Normal strength
        |
        v  renderer, before each part of the model
Per part                Material factors and textures, alpha and double-sided settings,
                        normal map scale and whether the material has a normal map,
                        texture repeat (uvScale, 1 except for the sphere's texture sets)
                        Seven blend weights: the material's own ones when it has them (Hybrid
                        view only), otherwise the model-wide sliders
                        Outline pass only: the material's own outline color and width
                        factor when Own outline is ticked, otherwise the common ones
                        Flash tint of the material picked in the panel
        |
        v  mesh.vert, per vertex
Passed to fragments     World position, world normal, world tangent (with its sign), both UV
                        sets times the texture repeat, vertex color (white when the mesh has none)
                        (the position in the light's box is worked out per pixel)
        |
        v  hybrid shader, per pixel
Linear HDR color        Written to the HDR target, several samples per pixel
        |
        v  tonemap.frag, each sample treated, then averaged
Final pixel             sRGB color in the window
```

glTF stores roughness in the green channel and metallic in the blue channel of one texture. The
sphere's texture sets in `assets/materials/` come already packed in that layout (`arm.jpg`, with
ambient occlusion in red), so the shader only ever sees one layout. The built-in sphere is a model
with one part: on Plain the main loop gives it white textures and the panel's base color, metallic
and roughness; with a texture set it swaps in the set's three textures, sets base color and
roughness factors to 1 and metallic to the set's value (0 for the non-metals, 1 for metal and
gold), so from the renderer on it is drawn like any model part.

## 5. Inside the hybrid shader

### Inputs every term receives

`hybrid_main.glsl` builds two structs once per pixel and passes them to every term function.
Before that it handles two things from the glTF material:

- **Cut-out** (alpha mode Mask): alpha is the base color texture's alpha times the factor's alpha
  times the vertex color's alpha. A pixel below the material's cutoff is dropped (`discard`), so it
  leaves no color and no depth. With "Smooth cut-out edges" ticked the shader instead turns alpha
  into how much of the pixel is covered, going from empty to full over about one pixel centered on
  the cutoff, so a pixel just below the cutoff can still keep part of its samples; it writes that
  share as its alpha output; alpha-to-coverage then keeps only that share of the 4
  samples, and alpha-to-one stores 1 in the kept ones, so the scene mark the tone mapping reads
  stays right. Blend materials are drawn solid for now.
- **Back faces**: single-sided parts have them culled. Double-sided parts are drawn from both
  sides, and on a back face (`gl_FrontFacing` false) the normal is turned around, so the back of
  a leaf is lit like its front.
- **Normal map**: when the material has one, the normal is bent by it (tangent, bitangent and
  normal built per pixel, the glTF scale times the Normal strength slider). The tangent comes from
  the file, or, when the file has none, from how the position and the map's UVs change between
  neighbouring pixels. The PBR terms get the
  bent normal when Realistic normal maps is on, the stylized terms when Toon normal maps is on, so
  the shader keeps a second copy of the surface, `toon`, for the stylized side. The shadow lookup
  always uses the plain normal. Details in the milestone guide, "Normal mapping".

```glsl
struct Surface {
  vec3 position;    // world space
  vec3 N;           // unit normal the lighting uses (with the normal map when it is on)
  vec3 V;           // unit direction from the surface to the camera
  vec3 baseColor;   // linear
  float metallic;   // 0 non-metal, 1 metal
  float roughness;  // 0 mirror, 1 fully rough
  float occlusion;  // 1 open, toward 0 in creases the environment light reaches less
};

struct Light {
  vec3 L;           // unit direction from the surface to the light
  vec3 radiance;    // light color times intensity, linear
};
```

### Two versions of each term, one interface

| Term | Physical version, in `pbr_terms.glsl` | Stylized version, in `npr_terms.glsl` |
|---|---|---|
| Shadow: `float shadow*(float visibility)` | Returns the filtered shadow map result as is: a soft edge | Sharpens it into an edge about 1.4 pixels soft: `softStep(threshold, visibility, w)` with `w` from `softWidth(visibility)`, kept at most `min(threshold, 1 - threshold)` so visibility 0 stays dark and 1 lit, lit where the filtered visibility (the average of the 9 shadow map compare reads) is above the Shadow Threshold (default 0.5). A cast shadow then falls in the darkest band, the same band as the dark side. With Toon shadow off it is 1 everywhere (`uToonShadowOn`), and `blendedShadowAt`, which the band edge widths use, follows it |
| Diffuse: `vec3 diffuse*(Surface s, Light l, float shadow)`, the stylized one also takes `vis` and `soft` (Natural blend, see Blending) | Lambert: base color / pi, times N.L, times shadow, times (1 - F)(1 - metallic) with the non-metal F (F0 = 0.04), so metals have none | Base color / pi times the band gain at `t = (N.L * 0.5 + 0.5) * shadow`, times radiance. The gain is each band's brightness times its color (white by default), blended across the edges (`bandGainFromSteps`), so an edge stays within the bands that meet there (all three where two edges overlap). A cast shadow lowers `t`, so it takes the dark band's color. The bands are worked out in the shader from two or three brightness values and one or two edge positions, each edge softened over about 1.4 pixels (`softStep`, Gustavson's aastep). The soft width comes from the change of `t` to the next pixel, worked out from first changes only: the change of N.L times the shadow, plus N.L's position times the change of the blended shadow, found by evaluating it at this pixel's raw `vis` and at the neighbour's (`shadowChange`, with the toon edge width held fixed). The toon shadow already used `dFdx` and `dFdy`, and GLSL leaves a derivative of a derivative undefined. So a band edge inside a cast-shadow edge is as soft as that edge, whether the shadow fades over many pixels or jumps between two. Each edge step is capped by the same step without any shadow (`bandSteps`), so a shadow can only move the band position toward the dark end, never toward the lit end: without the cap, a floor just below a band edge got thin bright lines along its cast shadows at a low light. With the default ramps that also means never brighter; a custom ramp whose gain falls toward the lit end (for example a white dark band and a dark grey lit band) can still be brighter in shadow, as the colors ask for. The shadow moves `t`. It is not multiplied on afterward. Metals keep their base color here |
| Specular: `vec3 specular*(Surface s, Light l, float shadow)`, the stylized one also takes `soft` | Cook-Torrance as in the Khronos glTF Sample Viewer: GGX, height-correlated Smith visibility, Schlick Fresnel, times N.L, times shadow | The GGX term divided by its own peak, cut at a threshold with a soft edge about 1.4 pixels wide, and faded out where it meets the dark side (over about 1.4 pixels, at most 0.02 of N.L). The result is a flat highlight whose size grows with roughness and whose brightness fades as roughness grows. Metals tint it with their base color. Times shadow, once. With "Follows ramp bands" ticked it also takes the band gain (brightness times color) at `N.L * 0.5 + 0.5`, looked up without the shadow so a soft shadow edge does not dim it twice. With Highlight on unticked (`uHighlightOn`) it is 0 |
| Ambient: `vec3 ambient*(Surface s)`, the stylized one is `ambientStylized(s, l, shadow, vis, soft)` | Fill light from the environment: the irradiance map along N times the base color, times (1 - F)(1 - metallic) with the non-metal environment F, so metals have none. Times the glTF occlusion; not dimmed by the shadow | Toon ambient, one of three, or Off (0; a uniform switch): Flat = an ambient color times the base color; From sky = the irradiance map along N times the base color, no Fresnel, metal cut or occlusion; From sky, banded = the sky's color along N with its brightness put into the ramp bands at t = brightness / brightest fill of the sky, both from a 9-number spherical harmonics fit of the sky made when the image loads (smooth, so the band edges have no kinks). With "Ambient takes band colors" on, Flat and From sky are also times the band color (not the brightness) at the diffuse's `t` with the shadow (the same band steps as the diffuse, that is why it takes `l`, `shadow` and `vis`); From sky, banded takes the band gain (brightness times color) at its sky position in place of the band brightness |
| Reflections: `vec3 reflectionsPhysical(Surface s)`, `vec3 reflectionsStylized(Surface s, float share)` | The environment seen along the reflection direction: the prefiltered map at the level for the roughness, times the environment Fresnel from the BRDF lookup table (with the multiple-bounce compensation). Times the glTF occlusion; not dimmed by the shadow | Off by default (black), so sliding toward NPR fades the reflections out. With Toon reflections on, metals only: the prefiltered map along the reflection of the plain normal, at the roughness level but at least level 2, times `share` (from `reflectionShare`: Reflection share times metallic, raised toward the outline with "Edges reflect more": share x (1 + (1 - share) x the environment Fresnel with F0 = 0), at most 1) and base color; Stepped sky cuts its brightness into the ramp's bands (hue kept, measured against half the sky's brightest fill), Plain sky leaves it as it is |
| Rim: `vec3 rimStylized(Surface s, Light l, float shadow, float soft)` | None (black): Fresnel is already a factor inside Cook-Torrance, the reflections and the diffuse, not a term of its own | Off unless Rim on is ticked. `x = 1 - max(N.V, 0)`, a flat mask where `x` is above 1 - Width with an edge about 1.4 pixels soft (the highlight's sliding window), times Strength, rim color and radiance / pi; added, not times the base color. With "Lit side only" also times the shadow and the highlight's fade at N.L = 0 (at most 0.02 of N.L wide). Uses the plain normal, or the toon normal when "Rim uses normal maps" is ticked. The ground never gets it (the renderer turns it off for that draw) |

The shadow map lookup itself is shared code in `common.glsl`: `shadowVisibility(position, N)`
moves the point a little out along its (flipped) normal, puts it into the light's box with the
light matrix, and averages 9 reads of the shadow map around it, each with the hardware depth
compare and a linear filter. It produces `visibility`, a number from 0 (in shadow) to 1 (lit),
or 1 everywhere while Shadows on is unticked. The ground gets it like the model. Only the light's
diffuse and specular take it. The physical ambient and the reflections do not; the toon ambient
(Flat and From sky) takes only the shadowed band's color, when "Ambient takes band colors" is on.

### Blending

```glsl
float shadow = mix(shadowPhysical(vis),          shadowStylized(vis),          uWeightShadow);
vec3 diffuse  = mix(diffusePhysical(s, l, shadow),  diffuseStylized(s, l, shadow, vis), uWeightDiffuse);
vec3 specular = mix(specularPhysical(s, l, shadow), specularStylized(s, l, shadow), uWeightSpecular);
vec3 ambient  = mix(ambientPhysical(s),             ambientStylized(s, l, shadow, vis), uWeightAmbient);
vec3 reflections = mix(reflectionsPhysical(s),     reflectionsStylized(mirror, share), uWeightReflections);
vec3 rim      = mix(vec3(0.0),                      rimStylized(s, l, shadow),      uWeightRim);
fragColor = vec4(diffuse + specular + ambient + reflections + rim + emissive, 1.0);
```

(In the shader the stylized terms get `toon`, the copy of the surface whose normal follows Toon
normal maps; the rim gets the plain normal unless "Rim uses normal maps" is ticked.) The rim has no physical version, so its blend goes from no rim at 0 to the full toon
rim at 1, and with every weight at 0 (and the Tone mapping slider at 0) the Hybrid view is still
exactly the PBR view. The seventh weight, Outline, is not mixed in this shader: the outline pass
(step 2b) reads it and draws no line at 0.

Two exceptions to the plain mix, both only while Toon reflections is on. A metal's toon diffuse
and ambient are multiplied by `1 - share` before their mix, so the toon metal is
`(1 - share) x (toon diffuse + toon ambient) + share x reflection` and never adds up past the
larger part (the lines above stay as they are and an `if` on the Look menu redoes them, so Off gives the
same numbers as before). And with Natural blend ticked for Reflections, the reflections
of a metal are not two pictures mixed but one picture read with inputs that move with the weight
(blur level, normal, color factor, brightness steps whose edges get the extra softness below):
`reflectionsNatural`, used only between 0 and 1 and only with the Prefiltered method, so both ends
stay exact. Non-metals keep the plain mix. `mirror` is the toon surface with
the plain normal, and `share` comes from `reflectionShare(mirror)` (0 for non-metals).

Natural blend is a tick per blend slider (seven on/off values and seven Softness values in
`Settings`, sent as the uniform arrays `uNaturalBlend[7]` and `uNaturalSoftness[7]`, in the order
of the weights; the shader names the places `TERM_SHADOW` to `TERM_OUTLINE`; the outline's tick is
read by the outline pass instead, which fades the line, and its Softness is not used). With a term's tick on,
each of its toon edges goes from soft to sharp as its slider moves toward NPR, and the rim's reach
grows. The term still uses the mix above, but its toon edges get an extra half width
`soft = S x (1 - w)` (`naturalSoftness(term, w)`), where `S` is that term's Softness and `w` is
its own weight (a material's own weights when it has them; the ticks are model-wide). Each edge
takes `max(usual width, soft)`, so at `w = 1` (or with the tick off, where `soft` is 0) it is
exactly the usual edge, and at `w = 0` the mix takes only the PBR term. The rim's growing reach
runs only with the Rim tick on, and the reflection morph above only with the Reflections tick on.

| Term (weight) | What gets the extra width |
|---|---|
| Shadow | the toon shadow edge in `shadowWidth`, before the cap at `min(threshold, 1 - threshold)`, so it barely softens near the ends of the Threshold slider; the band edges inside cast shadows (`bandSteps`) use the same width |
| Diffuse | both band edge widths in `bandSteps` (with and without the shadow) |
| Specular | the highlight edge in the sliding window, and the band look-up of Follows ramp bands (the fade at N.L = 0 is unchanged) |
| Ambient | only From sky, banded (its sky position width) and the band-color tint (`bandSteps` with the Ambient weight); Flat and From sky have no edge |
| Reflections | the step edges of the morph above |
| Rim | the rim edge, and the reach: the edge sits at `1 - Width x w` instead of `1 - Width`; the strength is still times `w` through the mix |
| Tone mapping | unchanged (two curves mixed per pixel are already one smooth curve) |

The toon side also has on/off switches: Toon shadow, Highlight on and Ambient Source Off are
uniforms checked in their own `if`. Highlight on and Ambient Off are checked after the term's edge
widths are worked out (the width lines need every pixel and stay as they are). The Toon shadow
check returns before the shadow's width; that is safe because it depends only on a uniform, which
is the same for every pixel, and the band steps still work out the width themselves. So a switch
that is on gives exactly the same numbers as before. Band colors on is not in the shader at
all: while it is off the renderer sends white for the three band colors, which leaves the base
color as it is, and the picked colors stay in `Settings`. A switch that is off gives the same picture as the matching zero or white value would
(for example Highlight on off equals Strength 0), but keeps the value. The blend sliders keep
working: toward NPR the switched-off term fades out.

`emissive` (the glTF glow, factor times texture) is not a term with two versions: it is the same on
both sides, so it is added after the blend and the glow light is the same in every view. What you
see on screen can still differ: with "NPR uses tone mapping" off, the toon side shows it without
exposure and the tone curve.

A weight of 0 is physical and 1 is stylized. Both versions are always computed. That costs a little
GPU time and keeps the shader free of branches, so any mix can be dialed in while the program runs.

The Method switch in the panel (Simple / Prefiltered) picks how the physical ambient and
reflections read the environment: Simple uses the plain mip levels of the cubemap, Prefiltered the
maps made at startup. It is a uniform, so switching costs nothing.

The view modes are not in the shader. The renderer picks which weights to send: zeros, ones, or the
slider values.

Blend per material works the same way. Before each part of a model file is drawn, the renderer
sets the weights again: zeros in the PBR view and ones in the NPR view as always, and in the
Hybrid view the part's material's own values when its Own blend tick is on, or the model-wide
sliders when it is off. The ground always uses the model-wide sliders. The shader does not know
about materials at all; it only gets different weights for different parts. Tone mapping is one
pass over the whole picture, so its blend slider stays model-wide. The values live in `Settings`
in one list per model file, found by the file's full path, so switching back to a model brings its
values back and a model never sees another model's list. Unticking keeps a material's values, so
ticking it again brings them back. They are not saved to a file. The only
shader addition is `uFlash`, a short pink tint the renderer turns on for the parts of the material
picked in the panel when its row is clicked or Flash selected is pressed.

Own outline is kept in the same per-material entry, next to the Own blend values, but works on its
own: the outline pass (step 2b) gives a part with Own outline ticked its material's own color and
width factor, in the NPR and Hybrid views alike, and the common color and width otherwise. The
Hybrid view's Outline weight still comes from Own blend, as for every other term.

A `uDebugView` uniform makes the shader output one thing on its own: base color, metallic,
roughness, the normal, shadow visibility, or a single lighting term (the rim included). We use this to check our work
against a reference viewer one input at a time.

### Keeping the two sides comparable

Both diffuse versions use the same light and the same base color / pi factor. The bands only replace
the N.L factor. A lit band of brightness 1 gives almost the same brightness the physical side has where the
surface faces the light directly, so the two sides stay in the same range and differences on screen
come from the shading model, not from mismatched brightness. Almost, because the physical diffuse
also loses the few percent of light that the surface reflects as highlight (the non-metal Fresnel
term; a white sphere reads about 250 instead of 255), and the stylized side has no Fresnel.

The display step is shared the same way: by default both sides get the same exposure and tone
curve. Unticking "NPR uses tone mapping" takes them away from the NPR side, which is handy for
seeing its colors as computed, but then part of the difference on screen comes from the display
step and not from the shading.

## 6. Why it is arranged this way

- **One forward lighting pass.** We have one light and one model. Deferred shading would add several
  more render targets to explain and debug for no benefit here.
- **Terms as separate functions with a fixed interface.** The project asks which combinations look
  good. A new idea should mean changing one function, and the blend code should never need to
  change.
- **Shader split into files by side.** Two people can work on the physical and stylized sides at
  the same time without editing the same file.
- **One `Settings` struct.** Every adjustable value is in one place, so the UI and the renderer
  cannot disagree and a new slider is two lines.
- **OpenGL 4.1 core.** It is the newest version that runs on macOS, so the same code builds on every
  platform.

Kept simple on purpose:

- One directional light. No point lights or light lists.
- Environment lighting maps are made once per image when it is loaded, not every frame, and the
  prefiltered map assumes the camera looks along the normal (no stretched reflections at grazing
  angles). The simpler method with the cubemap's ordinary mip chain stays in as a switch for
  comparison.
- One shadow map that encloses the model, with a size picked in the panel. No cascades.
- The scene is drawn three times for the comparison view, not composited in a cleverer way.
- No hot paths are optimized. The target is one model at interactive frame rates.
- Loading supports what our test assets need from glTF: triangles, positions, normals, one UV set
  and the metallic-roughness material. No animation, skinning or cameras.

## Glossary

- **PBR, physically based rendering.** Shading that follows measured rules of how light reflects, so
  a material looks right under any lighting.
- **NPR, non-photorealistic rendering.** Shading that aims for a drawn or painted look instead.
- **BRDF.** A function that says how much light arriving from one direction leaves a surface toward
  another direction. Phong is a simple BRDF.
- **Microfacet model, Cook-Torrance.** Treats a surface as many tiny mirrors. Three parts: **D**
  (GGX) says how many tiny mirrors face the right way, **G** (Smith) says how many are hidden by
  their neighbors, **F** (Fresnel, Schlick's approximation) says how reflective they are at this
  viewing angle.
- **Metallic and roughness.** The two numbers that describe a PBR material besides its base color.
  Metals have no diffuse color and tint their reflections. Rough surfaces have wide, dim highlights.
- **Linear and sRGB.** Image files store colors on a curve (sRGB) that suits displays. Lighting math
  is only correct on values proportional to light energy (linear). Convert on the way in and on the
  way out.
- **HDR, high dynamic range.** Storing colors as floats that can exceed 1, so bright highlights are
  not clipped during lighting.
- **Tone mapping.** Squeezing HDR values into the 0 to 1 range a display can show.
- **Exposure.** A brightness factor applied before the tone curve, like a camera setting.
- **MSAA, multisampling.** Storing several samples per pixel (we use 4) so edges look smooth.
- **Multisample texture.** A texture that keeps every sample of each pixel. A shader reads one
  sample at a time with `texelFetch`. We use it instead of a *resolve*, the usual step that
  averages the samples into a normal texture first, so the model and the background on an edge
  can each get their own treatment before they are averaged.
- **Normal map, tangent.** A normal map is a texture whose color says which way the surface leans
  at each texel, so fine bumps light correctly without extra triangles. Its directions are given
  relative to the surface: along the tangent (the way the texture's U grows), along the bitangent
  (up the image) and straight out along the normal.
- **Framebuffer.** An off-screen image the GPU can draw into. Its textures can be read by a later
  pass.
- **Shadow map.** A depth image drawn from the light. A pixel is in shadow if it is farther from the
  light than the depth stored there.
- **PCF, percentage closer filtering.** Averaging several shadow comparisons around a pixel to
  soften the shadow edge.
- **Shadow acne.** Speckled false shadows on lit surfaces, where a surface finds its own depth in
  the map and shadows itself, because the map stores one depth per texel and in steps. Fixed with
  a bias: we move each point a little out along its normal (normal offset) and add a tiny depth
  offset.
- **Peter panning.** The opposite mistake: too much bias, and the shadow comes loose from the
  object that casts it, so the object seems to float.
- **Cut-out (alpha test).** A material whose transparent texels are simply not drawn, such as a
  leaf drawn on a flat card. glTF calls it alpha mode Mask.
- **Alpha-to-coverage.** An OpenGL switch for multisampled targets: the shader's alpha output says
  how many of a pixel's samples are covered, which smooths the edge of a cut-out.
- **Back-face culling.** Skipping the triangles that face away from the camera. glTF asks for it on
  single-sided materials.
- **Cubemap.** Six square textures arranged as a cube and looked up with a direction. Used for the
  environment.
- **Mip level.** A smaller, blurrier copy of a texture. Higher levels are blurrier.
- **Ramp.** The list of flat bands the stylized diffuse uses: where each band starts and how
  bright it is. Smooth shading falls into these bands. Many toon renderers store it as a small
  1D image; ours is a few numbers in the shader.
- **Inverted hull.** An outline method: draw the model again slightly enlarged, showing only its
  back faces, in the outline color.

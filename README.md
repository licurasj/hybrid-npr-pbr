# Hybrid PBR / NPR Shading Viewer

A real-time 3D viewer with one shader that mixes physically based rendering (PBR) and
non-photorealistic rendering (NPR, also called stylized or toon shading) inside a single material.

You can look at the same model with realistic shading, with toon shading and with a mix of the
two, side by side, under a light you can move. In the mix, each part of the lighting (shadow,
diffuse, highlight, fill light, reflections, rim light) has its own slider between the two.

Final project for CSCI 420 Computer Graphics at the University of Southern California, Fall 2026.

> **Status: finished.** Everything described below is in the viewer. The build steps have been
> checked on Windows, and one of us has also run the viewer on macOS. Linux has not been tried.

## What it does

- **Realistic side.** The usual metallic and roughness material model, lit by one directional
  light and by a sky image that also shows up in reflections.
- **Toon side.** Two or three flat color bands with softened edges, a hard-edged highlight, and
  an optional rim light, outline and sky reflection on metals.
- **Shadows.** The light casts a shadow. On the toon side it falls into the dark band, so it
  looks like part of the drawing.
- **Hybrid.** One blend slider per part of the lighting, changeable while the program runs. A
  model's materials can each have their own blend.
- **Ready-made looks.** Five styles, smaller presets you can combine and save, and setups that
  bring back a whole prepared view of one model.
- **Test content.** Sample models, a sphere with seven textured materials (cloth, leather, metal,
  stone, wood, velvet, gold) and a grid of spheres.
- **Camera.** Orbit around the model or fly through the scene.

See-through glass and special shading for skin or hair are outside the project. The
[architecture overview](docs/architecture.md) explains the shading model and has a glossary.

## Requirements

All platforms need a GPU and driver with OpenGL 4.1 core profile, CMake 3.24 or newer, Git, and an
internet connection the first time you configure, because CMake downloads GLFW, GLM, Dear ImGui and
Assimp then. Nothing else needs to be installed by hand.

- **Windows.** Install [Visual Studio 2022 or newer](https://visualstudio.microsoft.com/) (the
  free Community edition works) with the **Desktop development with C++** workload, plus
  [CMake](https://cmake.org/download/) and [Git](https://git-scm.com/download/win). Let both
  installers add themselves to the PATH.
- **macOS.** Install the Xcode command line tools with `xcode-select --install`, then CMake and
  Git, for example with [Homebrew](https://brew.sh/): `brew install cmake git`. The build may show
  warnings that OpenGL is deprecated. They are harmless.
- **Linux.** Install a C++ compiler, Git, pkg-config and the window system packages GLFW needs.
  On Ubuntu or Debian:

  ```
  sudo apt install build-essential cmake git pkg-config libwayland-dev libxkbcommon-dev xorg-dev
  ```

  Then check `cmake --version`. If your distribution's CMake is older than 3.24, install a newer
  one from [cmake.org](https://cmake.org/download/).

## Build and run

Get the code, then configure and build from the folder that holds `CMakeLists.txt`:

```
git clone https://github.com/licurasj/hybrid-npr-pbr.git
cd hybrid-npr-pbr
cmake -S . -B build
cmake --build build --config Release
```

The first build takes a while, because Assimp is built along with the viewer. Then start the
program: `build\Release\viewer.exe` on Windows, `./build/viewer` on macOS and Linux.

On Windows, CMake normally picks Visual Studio by itself, and that is what puts the program in
`build\Release`. If it picks another generator, add one to the first `cmake` command, for example
`-G "Visual Studio 17 2022"`.

Good to know:

- Messages and shader errors go to the console. If the window does not open, check there first,
  and check that your GPU and driver support OpenGL 4.1 core.
- The program reads `shaders/` and `assets/` from the copy it was built from. If you move or
  rename the project folder, delete `build` and run the two `cmake` commands again.
- If you were given a ready-made Windows build, keep `viewer.exe` in the same folder as `shaders`
  and `assets` and start it from that folder (double-click it, or run `.\viewer.exe` in a terminal
  opened there). It needs no Visual C++ install, but it still needs an OpenGL 4.1 driver.
- After editing a file in `shaders/`, press `R` to see the change. If a shader has an error, the
  viewer keeps the old one and prints the file name and line in the console.

## Controls

| Input | Action |
|---|---|
| Left mouse drag | Orbit the camera around the model (fly mode: look around) |
| Mouse wheel | Zoom (fly mode: move forward and back) |
| Right mouse drag | Move the light direction |
| `F` | Switch between orbit and fly mode |
| `W` `A` `S` `D` | Fly mode: move forward, left, back and right |
| `E` / `Q` | Fly mode: move up / down |
| `R` | Reload shaders from disk |
| `Esc` | Quit |

Use the mouse over the scene, not over the panel. Everything else is in the control panel on the
right. While you type in a box or drag a slider there, the keys above are left alone.

### Load a model and try a setup

The quickest way to see what the viewer does:

1. Open the **Model** section of the panel and pick a model from the Model menu. It lists
   "Sphere", "Sphere grid" and every `.gltf`, `.glb`, `.obj` and `.fbx` file directly inside
   `assets/models/`.
2. Open **Setups** just below and click one of the ready-made setups. A setup brings back a whole
   prepared view of that model: the look, the light, the camera and the blend of each material.
   FlightHelmet has three, the sphere and the sphere grid one each.
3. Or open the **Blend** section and click one of the five **Style** buttons, then move the blend
   sliders and watch the Hybrid view.

To try your own model, copy it into `assets/models/` and start the viewer again, or give its path
when you start the program (`build\Release\viewer.exe C:\path\to\model.glb`).

- Keep the files a model refers to, such as its `.bin` file and textures, where they are relative
  to the model. A self-contained `.glb` is the easiest to copy.
- The model is centered on the grid and scaled so its longest side is 2 units, the size of the
  test sphere.
- If a file cannot be loaded, the reason shows in red under the Model menu and the model that was
  shown stays.
- Files you add to `assets/models/` are ignored by Git, so a model that is not yours to share does
  not end up in the repository by accident.
- "Sphere grid" shows 7 x 7 spheres: metallic goes from 0 in the bottom row to 1 in the top row,
  and roughness from 0 on the left to 1 on the right.

Known limits: real see-through materials (such as the glass of GlassVaseFlowers) are drawn solid.
Texture transforms are not applied, and only the first two sets of texture coordinates are kept.
The console prints a warning in both cases.

### Fly camera

Press `F`, or pick Fly in the Mode menu of the Camera section, which also lists the keys.
`W` `A` `S` `D` move along where you look, `E` and `Q` go straight up and down, dragging with the
left button looks around, and the wheel moves forward and back.

- **Fly speed** (0.2 to 10, default 2) is in units per second, so the default is about one model
  length per second.
- The camera stops 40 units from the center of the scene.
- Switching back to orbit turns the camera to face the center again. It only moves if it is
  outside orbit's distance limits (1.5 to 20 units) or almost straight above or below the center.
- Reset camera and Reset all go back to the start view in orbit mode.

Known limits: below 10 frames per second flying slows down. Flying into a solid model shows its
inside, and with the outline on, the Hybrid and NPR views fill with the outline color there.

### The panel

The top of the panel shows the frame rate and the OpenGL version. Below are ten sections that
start closed; click a header to open one.

| Section | What is in it |
|---|---|
| View | View mode, Debug view, Show grid, Show ground, Show axes |
| Blend | Style buttons, Presets, the blend sliders with Natural blend, Normal maps, and for a model file its Materials |
| Model | The Model menu, Setups, Sphere material, Smooth cut-out edges |
| Camera | Orbit or Fly mode, Fly speed, Reset camera |
| Light | Yaw and Pitch of the light (default 45 and 30 degrees), Intensity (0 to 10, default 3) |
| Shadows | Shadows on, Softness, Bias, Map size |
| Environment | The sky image, the background, Rotation, Intensity, Method (PBR) |
| Tone mapping | Exposure, Tone curve and which views get them |
| Material | Base color, Metallic (PBR) and Roughness of the sphere |
| NPR shading | The toon settings |

A few things work the same everywhere:

- You can type a value in the small box next to a slider, and hovering a control tells you what
  it does. Colors are typed as red, green and blue from 0 to 255.
- A control that would change nothing right now is greyed out but keeps its value.
- A changed value gets a small round arrow that puts its default back. An arrow on a section
  header resets that section, and **Reset all**, which appears at the top once anything has
  changed, resets every setting and the camera.
- Parts inside a section, such as Presets or Rim light, fold away. In NPR shading the main switch
  of a part (such as Rim on) stays visible while the part is folded.

### Views and debug views

The **View mode** menu picks which versions of the model you see next to each other:

- **PBR** uses only the realistic lighting.
- **NPR** uses only the toon lighting.
- **Hybrid** uses the blend sliders, so the sliders only change this view.

"PBR | Hybrid | NPR" shows all three; the other modes show one view or a pair. PBR is always on
the left and NPR on the right, each with its name at the top. All views share one camera and one
light.

The **Debug view** menu shows a single value instead of the finished picture: a material value
such as base color, roughness or the normal, or one part of the lighting such as the diffuse or
the reflections alone. Shadow visibility, for example, is white where the light reaches and black
in shadow. Pick Default to get the normal picture back. Debug views use the plain background and
show no outline.

Show grid, Show ground and Show axes turn the helpers on and off: a gray ground that catches the
shadow, a grid on it, and small axes in the corner (X red, Y green, Z blue).

### Blend sliders

A blend slider at 0 uses the realistic version of its part of the lighting and at 1 the toon
version; values in between mix the two. All start at 0.5.

| Slider | At 0 (PBR) | At 1 (NPR) |
|---|---|---|
| Shadow | Soft shadow | Toon shadow with a hard edge |
| Diffuse | Smooth diffuse light | Toon bands |
| Specular | Realistic highlight | Toon highlight |
| Ambient | Fill light from the sky | The toon fill light (from the sky by default) |
| Reflections | Reflections of the sky | Toon reflections, for metals only |
| Rim | No rim | Full rim light |
| Outline | No line | Full line; it gets wider on the way |
| Tone mapping | Hybrid is shown the way PBR is | Hybrid is shown the way NPR is |

Good to know:

- When the toon side has none of something, its slider simply fades that part out toward NPR.
  This is the case for Reflections at the start, because toon reflections are off by default.
- Rim and Outline are greyed out until Rim on or Outline on is ticked in NPR shading.
- With the toon shadow on, the Shadow slider only changes the shadow's edge from soft to hard.
  That is a pixel or two wide and easiest to see in the Shadow visibility debug view.

### Natural blend

Normally a toon edge stays sharp all the way along a slider and just gets fainter toward PBR.
With Natural blend the edge itself goes from soft to sharp as the slider moves toward NPR, which
often looks more natural halfway. Both ends of the slider stay exactly PBR and NPR.

Click the **Natural blend** button above the sliders to show a tick in front of each blend row,
then tick the rows you want or use **All**. While the ticks are showing, each ticked row has its
own **Softness** slider (0 to 0.5, default 0.25) for how soft its edges are at the PBR end.

Two rows work a little differently. The outline fades in at full width instead of getting wider,
so its Softness is greyed out. For Reflections, a metal's realistic reflection changes gradually
into the toon one; that needs toon reflections on and the Prefiltered environment method. The
[milestone guide](docs/milestone-guide.md#toon-switches-panel-folds-and-natural-blend-both)
describes what happens for each row.

### Styles and presets

There are three kinds of one-click buttons, from big to small. Hover any of them to read what it
does.

**Style** (top of the Blend section) sets a whole look: all the toon settings, the blend sliders,
Natural blend, the tone mapping and the sky. Your model, camera, light and shadow settings stay
as they are, and so do materials that have their own blend.

| Style | Look |
|---|---|
| Anime cel | Full toon with a hard two-tone shadow and a thin colored line, after Guilty Gear Xrd |
| Soft illustration | A soft mix with real highlights and reflections and a toon rim, after Team Fortress 2 |
| Comic | Full toon with deep black shadows and a thick black line, after the Spider-Verse films |
| Real with toon accents | Mostly realistic; only the highlight and the rim are toon |
| Test1 | Toon light and shadow with mostly real highlights and reflections, softened by Natural blend, in the manner of recent anime-style games that mix the two. It looks best with a blend per material |

The button of the style that is still fully in place is drawn in blue. The reset arrows go back
to the program defaults, not to the last style.

**Toon style** (top of the NPR shading section) changes only the toon bands, shadow, highlight,
fill light and rim: Soft toon (the default), Classic toon or Cool to warm. All three switch the
band colors, the toon shadow and the highlight on and the rim off. They leave the outline and the
toon reflections alone.

**Mix** (in the Presets part of the Blend section) changes only the blend sliders, for example
"Toon shading, real shine" or "Half and half" (everything at 0.5). The Outline slider stays as it
is. Any toon style goes with any mix.

**Saved presets** keep your own combination of the two. Type a name under the Mix buttons and
click **Save current**; saving with an existing name replaces it. Click a saved preset to use it
and right-click it to delete it. A name can have up to 32 bytes (some letters, such as Chinese
ones, take more than one) and cannot contain `##`.

Saved presets are kept in `saved-presets.txt` in the project folder, a plain text file that is
not part of the repository. You can edit it by hand, but the viewer rewrites the whole file on
the next save or delete, so comments you add are lost. The panel tells you about lines it could
not read.

### Blend per material

For a model file, the Blend section has a **Materials** part, so each material can have its own
blend: for example realistic leather on a toon helmet.

Pick a material in the list by its name or number; the filter box narrows the list. The picked
material flashes pink on the model for a moment, and **Flash selected** does it again, which also
helps when a name does not display well. Then:

- **Own blend** gives the material its own blend sliders, starting at the model-wide values, and
  its own Presets part (these set the first six sliders, not Outline).
- **Own outline** gives it its own outline color and a **Width factor** (0 to 3, default 1) that
  multiplies the common outline width; 0 removes this material's line.
- **Reset** puts the picked material's values back to the model-wide ones. **Reset all** next to
  the filter box clears every material of this model.

Good to know:

- Only the Hybrid view uses the per-material blend. Own outline shows in NPR and Hybrid.
- Unticking Own blend or Own outline keeps the values, so you can tick it again to compare.
- The model-wide sliders, mixes and presets leave materials with their own values alone.
- The values are remembered per model while the viewer runs, but not after you close it. Save a
  setup to keep them.

### Saving your own setups

Besides the ready-made setups, **Setups** in the Model section keeps your own. Type a name and
click **Save setup**; the same name for the same model replaces it, and right-clicking a saved
setup deletes it. Names follow the same rule as preset names.

A setup holds nearly the whole panel: the look, the light and shadows, the view mode, the sky,
the sphere material, the camera and each material's own blend and outline. It leaves out the
debug view, the shadow map size, the grid, ground and axes and the fly speed.

Good to know:

- A setup belongs to a model by its name in the Model menu. Clicking a setup does not switch the
  model.
- Materials are found by their name (unnamed ones by their number). If one is not found, it is
  skipped and the panel says how many were.
- Saved setups are kept in `saved-setups.txt` next to `saved-presets.txt`, also outside the
  repository. Ready-made ones are in `assets/ready-made-setups.txt`, which the viewer only reads.
- Both saved files are read once at the start. With two viewers open, the last one to save
  overwrites what the other saved.
- While saving, the viewer briefly keeps the old file as `saved-setups.txt.old` (or
  `saved-presets.txt.old`). At the start it reads that copy if the main file is missing.

Known limits: the viewer reads a setups file up to 1,000 setups or the first line longer than
4,096 bytes. If your saved file goes past that, Save setup and Delete are turned off so nothing
beyond is lost; at exactly 1,000 you can still replace or delete one. A material whose name is
longer than 255 bytes or contains a tab or line break is left out of a new setup, and the panel
says so. The [milestone guide](docs/milestone-guide.md#model-setups-both) describes the file.

### Sphere materials and the Material section

While "Sphere" is shown, the **Sphere material** menu puts a textured material on it: cloth,
leather, metal, stone, wood, velvet or gold. Plain, the default, uses the three controls of the
Material section instead (Base color, Metallic and Roughness). The sphere grid uses only Base
color, and a model file uses its own materials, so the controls that do not apply are greyed out.

The textures repeat around the sphere and squeeze together at the top and bottom, where the
sphere's texture coordinates meet. See the [asset credits](assets/CREDITS.md) for their sources.

### Cut-outs and normal maps

A cut-out is a material with holes given by a texture, such as a leaf painted on a flat card.
Its shadow has the same holes. **Smooth cut-out edges** in the Model section (default on) softens
the edges of the holes; untick it to see the hard cut. GlassVaseFlowers and AlphaBlendModeTest
show cut-outs.

A normal map is a texture that adds fine detail to the lighting, such as stitching or scratches,
without changing the model's shape. The **Normal maps** part of the Blend section has
**Realistic normal maps** and **Toon normal maps** (both on by default), so each side can use
them or not, and **Normal strength** (0 to 2, default 1), where 0 makes the surface flat again.
The rim light has its own tick for normal maps, and toon reflections never use them.

### NPR shading

This section holds the settings of the toon side. Each part has an on/off switch or a menu;
while it is off, its other settings are greyed out and keep their values. The formulas behind
all of this are in the [milestone guide](docs/milestone-guide.md).

**Ramp.** The toon side sorts the light into flat bands. The Ramp menu picks two bands (the
default) or three, and each keeps its own values.

- **Band edges** say where one band turns into the next; higher moves the edge toward the light.
  The defaults are 0.55 for two bands and 0.55 and 0.70 for three.
- **Band brightness** multiplies the base color. The defaults are 0.3 and 1 for two bands and
  0.25, 0.6 and 1 for three.
- **Band colors** tint each band (default white), so shadows can turn warm or cool instead of
  only darker. The **Band colors on** tick switches them all off and keeps your colors.

**Shadow.** **Toon shadow** (default on) gives the toon side its cast shadow, which lands in the
dark band. **Threshold** (0.05 to 0.95, default 0.5) says how much of the light a point must see
to count as lit.

**Highlight.** A flat bright spot, small on smooth surfaces and larger and dimmer on rough ones.
Metals color it with their base color.

- **Highlight on** (default on).
- **Threshold** (0 to 1, default 0.5): higher makes the spot smaller.
- **Strength** (0 to 4, default 1): its brightness.
- **Follows ramp bands** (default off): a large highlight that crosses a band edge takes that
  band's brightness and color, like a painted toon highlight.

**Reflections.** Lets metals reflect the sky on the toon side; non-metals never do.

- **Look** (default Off): Plain sky shows the blurred sky as it is, which is the one we suggest.
  Stepped sky cuts its brightness into the ramp's bands.
- **Reflection share** (0 to 1, default 0.75): how much of a metal's toon shading the reflection
  replaces. Rougher metals get a blurrier reflection.
- **Edges reflect more** (default off): the share grows toward the edge of the object, as on a
  real metal.

**Rim light.** A bright edge where the surface turns away from the camera, like a light from
behind. It moves with the camera.

- **Rim on** (default off) and its **Color** (default white).
- **Width** (0 to 1, default 0.3): how far the rim reaches in from the edge.
- **Strength** (0 to 2, default 1).
- **Lit side only** (default on): no rim in shadow or on the far side.
- **Rim uses normal maps** (default off): lets fine bumps catch the rim too. On a rough surface
  this breaks the rim into specks.

**Outline.** A line of flat color around the model, in the NPR and Hybrid views. The color is
shown exactly as picked; it is not lit and not tone mapped.

- **Outline on** (default off) and its **Color** (default near black: 20, 15, 15).
- **Width** (0 to 8, default 2): in pixels at the start view in a window 1080 pixels high. The
  line belongs to the model, so it grows when you zoom in.

Known limits: thin single-sheet parts such as leaves mostly get no line, and on models with hard
edges the line can show gaps at sharp corners.

**Ambient.** The fill light of the toon side. The **Source** menu picks where it comes from:

- **From sky** (the default): the sky's fill light, about as bright as on the PBR side.
- **From sky, banded**: the same, with its brightness sorted into the ramp's bands.
- **Flat**: one **Ambient color** (default a dark gray) everywhere.
- **Off**: none.

**Ambient takes band colors** (default on) tints the fill light with the band colors, so it does
not wash a colored shadow back to gray.

### Shadows

With **Shadows on** (the default), the model casts a shadow on itself and on the ground. The sky
light is not darkened by it, because it comes from everywhere.

- **Softness** (0 to 2, default 1): how wide the soft edge of the shadow is.
- **Bias** (0 to 4, default 2): raise it if lit surfaces show dark specks or rings, lower it if
  the shadow pulls away from the object.
- **Map size** (1024, 2048 or 4096, default 2048): bigger is sharper and a little slower.

Known limit: with the light only a few degrees above the floor, the shadow's edge on the floor
turns into long steps. Map size 4096 makes them finer. The
[milestone guide](docs/milestone-guide.md#shadow-map-both) explains how the shadow is made.

### Tone mapping

**Exposure** (0 to 4, default 1) scales the brightness of the picture. **Tone curve** (default
Off) decides how very bright spots fit on the screen: Off simply cuts them off, while Reinhard
and ACES fit squeeze them back into range.

In the normal picture, the model and the sky in each view are treated the same way:

- The PBR view always gets exposure and the curve.
- The NPR view gets them while **NPR uses tone mapping** is ticked (the default). Untick it to
  see the toon colors exactly as computed.
- The Hybrid view sits in between, set by the Tone mapping slider in the Blend section. While
  NPR uses tone mapping is ticked both ends are the same, so that slider is greyed out.

**Tone mapping on debug view** decides whether a debug view gets this step. It sets itself each
time you pick a debug view: on for the views that show light, off for the ones that show a
material value. Leave it off when you want to read those values as they are. The plain
background, the grid and the axes never get it. The
[architecture overview](docs/architecture.md#color-space-rule) has the details on color handling.

### Environment lighting

The PBR side is lit by a photo of a whole surrounding scene, and by default the toon fill light
comes from it too. The Environment section has:

- **Environment**: Partly cloudy (the default), Overcast, Small studio, Photo studio and Sunset.
  Switching takes a moment.
- **Background**: Sky, Blurred sky (softer, so the model stands out) or Plain gray. The model is
  lit by the environment in every case.
- **Rotation** (-180 to 180, default 0): turns the sky, the fill light and the reflections
  together. Set it to -90 to match the default of the Khronos glTF Sample Viewer; the
  [reference check](docs/reference-check.md#sky-rotation-opposite-counting) writes the same turn
  as 270.
- **Intensity** (0 to 4, default 1): brightness of the whole environment.
- **Method (PBR)**: Prefiltered (the default) is the accurate one. Simple is there for
  comparison and shows blocky shapes on rough metals.

On the PBR side, a model with an occlusion texture (such as WaterBottle) gets less sky light in
its creases.

## Documentation

- [Architecture overview](docs/architecture.md): how the program is put together
- [Work plan](docs/work-plan.md): the parts of the project and their order
- [Milestone guide](docs/milestone-guide.md): files, steps and formulas for each part
- [Reference check](docs/reference-check.md): our PBR view next to the Khronos glTF Sample Viewer

## Credits

### Libraries

| Library | Version | Use | License |
|---|---|---|---|
| [GLFW](https://www.glfw.org/) | 3.5.1 | Window and input | zlib |
| [GLM](https://github.com/g-truc/glm) | 1.0.3 | Vector and matrix math | MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) | 1.93.0 | Control panel | MIT |
| [glad](https://github.com/Dav1dde/glad) | 2.0.8 | OpenGL 4.1 core function loader, generated into `third_party/glad` | Generated files: WTFPL or CC0, with Apache 2.0 for the parts from the Khronos registry |
| [stb_image](https://github.com/nothings/stb) | 2.30 | Image loading, copied into `third_party/stb` | MIT or public domain |
| [Assimp](https://github.com/assimp/assimp) | 6.0.5 | Model loading (glTF, OBJ and FBX) | BSD 3-Clause |
| [zlib](https://zlib.net/) | 1.2.13 | Unpacking compressed data for Assimp, built from the copy inside Assimp | zlib |

### Assets

Every model, texture and environment map is listed with its author, source and license in
[assets/CREDITS.md](assets/CREDITS.md). All assets are CC0 or CC BY.

### References

- Karis, "Real Shading in Unreal Engine 4," SIGGRAPH 2013 course.
  https://blog.selfshadow.com/publications/s2013-shading-course/
- de Vries, LearnOpenGL, "PBR: Theory," "PBR: Lighting" and "Specular IBL."
  https://learnopengl.com/PBR/Theory and https://learnopengl.com/PBR/Lighting
- Khronos Group, "glTF 2.0 Specification," Appendix B: BRDF Implementation.
  https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html
- Khronos Group, "PBR in glTF." https://www.khronos.org/gltf/pbr
- Walter, Marschner, Li and Torrance, "Microfacet Models for Refraction through Rough Surfaces,"
  Eurographics Symposium on Rendering 2007.
  https://www.cs.cornell.edu/~srm/publications/EGSR07-btdf.html
- Schlick, "An Inexpensive BRDF Model for Physically-based Rendering," Computer Graphics Forum
  13(3), 1994. https://doi.org/10.1111/1467-8659.1330233
- Heitz, "Understanding the Masking-Shadowing Function in Microfacet-Based BRDFs," Journal of
  Computer Graphics Techniques 3(2), 2014. https://jcgt.org/published/0003/02/03/
- Lake, Marshall, Harris and Blackstein, "Stylized Rendering Techniques for Scalable Real-Time 3D
  Animation," NPAR 2000. https://doi.org/10.1145/340916.340918
- Mitchell, McTaggart and Green, "Shading in Valve's Source Engine," SIGGRAPH 2006 course
  "Advanced Real-Time Rendering in 3D Graphics and Games." https://advances.realtimerendering.com/s2006/
- Gooch, Gooch, Shirley and Cohen, "A Non-Photorealistic Lighting Model for Automatic Technical
  Illustration," SIGGRAPH 1998. https://doi.org/10.1145/280814.280950
- Mitchell, Francke and Eng, "Illustrative Rendering in Team Fortress 2," NPAR 2007.
  https://www.cs.princeton.edu/courses/archive/fall07/cos597B/papers/mitchell-team-fortress.pdf
- Gustavson, "Procedural Textures in GLSL," in Cozzi and Riccio (eds.), OpenGL Insights, chapter 7,
  CRC Press, 2012.
- kwandrus, "Non-Photorealistic GLSL Shaders."
  https://github.com/kwandrus/Non-Photorealistic-GLSL-Shaders
- LZJU-1, "NPR-PBR," a Unity project that combines toon and PBR shading on a character. The closest
  existing project we found. https://github.com/LZJU-1/NPR-PBR

## Authors

Lucas Jin and Marios Tsotras

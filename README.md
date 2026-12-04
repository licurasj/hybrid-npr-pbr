# Hybrid PBR / NPR Shading Viewer

A real-time 3D viewer with one shader that mixes physically based rendering (PBR) and
non-photorealistic rendering (NPR, also called stylized or toon shading) inside a single material.

Each lighting term (diffuse, specular, shadow, ambient, reflections, and the toon rim light) can be fully physical, fully stylized, or a
weighted blend of the two, set with sliders while the program runs. The viewer shows the pure PBR,
pure NPR and hybrid versions of the same model side by side under a light you can move.

Final project for CSCI 420 Computer Graphics at the University of Southern California, Fall 2026.

> **Status: early development.** The window, the control panel, an orbit and fly camera and a test sphere
> work. The sphere already uses the hybrid shader with its blend sliders and is shown as
> PBR, Hybrid and NPR side by side. The PBR side has its real Cook-Torrance shading and the NPR
> side its ramp diffuse and toon highlight. The PBR side is also lit by an environment image (a sky
> behind the model, soft fill light and reflections), and the NPR ambient can take its light from it too.
> The build steps have been checked on Windows; macOS and Linux are not tested yet.

## What it does

- **Physical side.** Cook-Torrance microfacet BRDF (GGX distribution, Smith geometry term, Schlick
  Fresnel) with Lambert diffuse, driven by base color, metallic and roughness textures. HDR
  rendering with tone mapping. Image-based lighting from an environment image: fill light and
  reflections that blur as roughness increases (the split-sum method), with the sky drawn behind
  the model.
- **Stylized side.** Toon diffuse in flat bands (two or three, with sliders for where each band
  starts and how bright it is), and a hard-edged highlight whose size still follows roughness.
  All toon edges are softened over about a pixel, so at the default settings they have no
  stair-steps.
- **Shadows.** One shadow-mapped directional light. On the stylized side the shadow goes into the
  bands, so shadow edges form the same bands as the shading.
- **Hybrid.** One blend weight per lighting term, changeable at run time.
- **Test materials.** Opaque textured surfaces: cloth, leather, metal trim, stone and wood.

Skin, hair, glass and anything that needs subsurface scattering or transmission are out of scope.

## Requirements

All platforms need a GPU and driver with OpenGL 4.1 core profile, CMake 3.24 or newer, Git, and an
internet connection the first time you configure, because CMake downloads GLFW, GLM, Dear ImGui and
Assimp then. Assimp brings its own copy of zlib, so you don't need zlib installed. glad and
stb_image are already in `third_party/`.

### Windows

1. Install [Visual Studio 2022 or newer](https://visualstudio.microsoft.com/) (the free Community
   edition works) with the **Desktop development with C++** workload.
2. Install [CMake](https://cmake.org/download/) and [Git](https://git-scm.com/download/win). Let both
   installers add themselves to the PATH.
3. Make sure your graphics driver is up to date.

### macOS

1. Install the Xcode command line tools: `xcode-select --install`
2. Install CMake and Git, for example with [Homebrew](https://brew.sh/): `brew install cmake git`

macOS supports OpenGL up to 4.1, which is the version we use. Apple marks OpenGL as deprecated, so
the build may show warnings that mention deprecation. They are harmless.

### Linux

Install a C++ compiler, CMake, Git and the window system packages GLFW needs. On Ubuntu or Debian:

```
sudo apt install build-essential cmake git libwayland-dev libxkbcommon-dev xorg-dev
```

## Build and run

Get the code, then configure and build from the folder that holds `CMakeLists.txt`:

```
git clone <repository url>
cd hybrid-npr-pbr
cmake -S . -B build
cmake --build build --config Release
```

On Windows use PowerShell or the Command Prompt; CMake finds Visual Studio by itself. Then start the
program.

On Windows:

```
build\Release\viewer.exe
```

On macOS and Linux:

```
./build/viewer
```

You can also double-click `viewer.exe`. A console window opens next to the viewer and shows shader
errors and other messages.

If you received a ready-made `viewer.exe` for Windows, keep it in the same folder as the `shaders`
and `assets` folders and double-click it; nothing needs to be installed.

The program reads its shaders from the `shaders/` folder of the copy it was built from, so editing a
shader and pressing `R` shows the change right away. If you move or rename the project folder,
delete the `build` folder and run the two `cmake` commands again.

If the window stays empty or the program stops at once, read the console. "Could not open a window
with OpenGL 4.1" means the driver does not offer OpenGL 4.1; updating it usually helps.

## Controls

| Input | Action |
|---|---|
| Left mouse drag | Orbit the camera around the model (fly mode: look around) |
| Mouse wheel | Zoom (fly mode: move forward and back) |
| Right mouse drag | Move the light direction |
| `F` | Switch between orbit and fly mode |
| `W` `A` `S` `D` | Fly mode: move forward, left, back and right |
| `E` / `Q` | Fly mode: move up / down |
| `R` | Reload shaders from disk (the environment lighting maps are rebuilt with them) |
| `Esc` | Quit |

**Fly camera.** Besides orbiting, the camera can fly freely through the scene. Switch with `F` or
the Mode menu (Orbit / Fly) in the Camera section of the panel, which also lists the fly keys.
`W` `A` `S` `D` move along where you look, `E` and `Q` move straight up and down, dragging with
the left mouse button looks around from where you stand, and the wheel (or two-finger scroll on a
trackpad) moves forward and back. The Fly speed slider in the Camera section sets how fast (units
per second, default 2; every model is scaled so its longest side is 2 units, so that is about one
model length per second), and the speed is the same at any frame rate above 10 fps (a slower frame
counts as 0.1 s, so flying slows down there). The fly keys and `F` do nothing while you type in a
number box or drag a slider. Switching back to orbit turns the camera to face the center of the
scene, so orbiting and zooming work as usual from there. The camera stays where it is, unless it
is closer than 1.5 or farther than 20 units from the center (it moves to that limit) or almost
straight above or below it (it moves a little to the side). Flying into a solid model shows its
inside, and with Outline on the Hybrid and NPR views fill with the outline color, because the
outline is a slightly bigger copy of the model drawn around it. The camera stops 40 units from the
center, so the model never disappears behind the far end of the view. Reset camera and Reset all
go back to the start view in orbit mode.

The control panel on the right shows the frame rate and OpenGL version, then from the top: the view
mode and debug view, the Blend section with its Style buttons and its Presets (the preset buttons
and your saved presets, see Presets below), the blend sliders (Shadow, Diffuse, Specular, Ambient,
Reflections, Rim, Outline, Tone mapping), the Natural blend button and, for a model file, its
Materials (see Blend per material below), the model, the Camera section (Orbit or Fly mode, Fly
speed and Reset camera), the light direction and intensity, the shadows (see Shadows below), the
environment (see Environment lighting below), exposure and the tone curve with two
ticks (see Tone mapping below), the base color, metallic and roughness, and the NPR shading settings
(see below). Controls marked "(PBR)", the environment Method and Metallic, are mainly for the PBR
side: Method only changes PBR (and with Simple, Natural blend mixes the reflections as usual), and Metallic also
tints the NPR highlight. A blend slider at 0 uses
the physical version of that term and at 1 the stylized version; values in between mix the two. The
small PBR and NPR labels above the sliders mark these two ends, and hovering a slider says the same.
Each slider has a small number box next to it where you can type a value and press Enter.
A control that would change nothing right now is greyed out but keeps its value: for example the
shadow settings while Shadows on is off, the rim settings while Rim on is off, Reflection share,
Edges reflect more while Look is Off under NPR shading > Reflections, Normal strength while both
normal map ticks are off, and the NPR shading parts whose on/off switch is off (see NPR shading
below).
A control that differs from its default shows a small round arrow after its label; clicking it
puts the default back, and so does double-clicking a slider bar. While anything in a section has
changed, an arrow at the right end of its header resets that whole section, and a Reset all
button next to the frame rate puts every setting and the camera back. "Changed" means changed in
the digits the panel shows, and the color boxes always show red, green and blue from 0 to 255.
The last blend slider, Tone mapping, works the same way for the screen step described below.
The PBR diffuse and specular are real Cook-Torrance shading, and the NPR diffuse and specular are
the ramp shading and toon highlight described below. The PBR ambient and reflections come from
the environment, and so does the NPR ambient by default (see NPR shading below). The NPR side has
reflections only for metals and only when Toon reflections is turned on (see NPR shading below);
while it is Off, moving the Reflections slider toward NPR fades them out. In the same way, when you
switch the NPR highlight or the NPR ambient off (see NPR shading below), the Specular or Ambient
slider still works: NPR then has none of that term, so toward NPR it fades out. The rim light (see
NPR shading below) is the other way round: the PBR side has none, so the Rim slider fades it in
toward NPR. The Rim slider is greyed out while the rim is off, and so are the rim settings in NPR
shading. The Outline slider says how much of the outline (see NPR shading below) the Hybrid view
shows: at 0 there is no line, toward 1 it gets wider up to the full line. It is greyed out while
the outline is off. The Shadow slider mixes the soft PBR shadow with the NPR one. With Toon shadow on (under
NPR shading > Shadow), only the cast shadow's edge changes, from soft to hard: the inside of a
shadow stays dark and the outside stays lit, so the difference is a pixel or two wide and easiest
to see in the Shadow visibility debug view. With Toon shadow off, NPR has no cast shadows, so
toward NPR the whole cast shadow fades out.

**Natural blend** changes how a slider gets from PBR to NPR. The Natural blend button above the
blend sliders shows or hides a small tick at the left end of each of the seven blend rows; the ticks
are hidden when the viewer starts, the button says how many are on (for example "Natural blend
(2 on)"), and they keep working while hidden. With a slider's tick on, each toon edge of that term
goes from soft to sharp as the slider moves toward NPR, and the rim's reach grows; the PBR and NPR
versions are still mixed, only with softer toon edges on the way. The edges are the toon shadow
edge (Shadow), the band edges (Diffuse), the highlight edge and, with Follows ramp bands, its band
look-up (Specular), the bands of From sky, banded and the band-color tint (Ambient), and the rim
edge (Rim), whose reach grows from nothing to its full Width as the Rim slider goes to 1. With the Outline tick the line keeps its full width and fades
instead of getting thinner (it is drawn on only part of each pixel's samples, so its color stays
exact); its Softness is greyed out, as the fade is the softening. The
Reflections tick works separately: a metal's realistic reflection morphs into the toon one (the
blur, steps and color move together), but only as far as Reflection share sets; the rest stays the
ordinary mix of the two. That needs the Prefiltered method and Look not Off. The **All** tick next to the button ticks all seven, or unticks them when
all seven were on. A ticked row shows its own, smaller **Softness** slider just under it (0 to 0.5, default
0.25), which sets how soft that term's edges are at weight 0: the extra softness is Softness x
(1 - weight), so 0 keeps the usual edges and 0.5 hides most bands until about 0.75. All ticks start
off. Both ends of each slider stay exactly PBR and NPR, Tone mapping mixes as before, and a
material with its own blend sliders uses the same ticks with its own weights. The Shadow tick is
greyed out with the Shadow slider while shadows are off, and the Rim tick with the Rim slider while
the rim is off.
The window opens maximized.

Every section of the panel starts closed when the viewer starts; click its header to open it.
Inside a section, each part (such as Presets, Normal maps and Materials in the Blend section, or
Ramp and Highlight in NPR shading) has its own heading in a slightly darker, lower box with a fold
arrow, and a part inside a part is moved in one step. In the Blend section the parts start
closed, except Style.
In NPR shading the main switch of a part stays just under its heading, so you can flip it even while
the part is folded, and the finer settings fold away below it. Band colors on sits inside the Ramp
part: it shows while Ramp is open, also when Band colors is folded. Ramp, Shadow, Highlight, Reflections
and Ambient start open; Rim light and Outline start closed, and so do Band edges, Band brightness and Band
colors inside Ramp. Every part stays open or closed the way you left it while the viewer runs,
also when you switch models.

### Presets

The **Style** part at the top of the Blend section (open at start, right above Presets) has five
buttons. Each one sets a whole look in one click: the settings it owns come out the same whatever
you had before (what it leaves alone, such as the view mode or a debug view, stays as it was):

| Style | How it blends | Modelled on |
|---|---|---|
| Anime cel | Full toon: every blend slider at 1, so Hybrid looks like NPR. Hard two-tone shadow, thin colored line | Guilty Gear Xrd |
| Soft illustration | Mixed: half-toon shadow and ambient, softened diffuse, real highlights and reflections, toon rim | Team Fortress 2 |
| Comic | Full toon: every blend slider at 1, so Hybrid looks like NPR. Deep black shadows, thick black line | the Spider-Verse films |
| Real with toon accents | Mostly realistic: only the highlight and the rim come from toon | our own look |
| Test1 | Toon light and shadow with mostly real highlights and reflections, softened by Natural blend | the PBR and toon mix of Arknights: Endfield (Own blend per material gives the full look) |

A Style sets everything a saved preset holds (all of NPR shading with the outline and Toon
reflections, all seven blend sliders and Tone mapping, the Natural blend ticks and their Softness,
Toon normal maps and NPR uses tone mapping), plus the tone curve, exposure and the sky (Partly
cloudy, Rotation 0, Intensity 1, Sky as background). It leaves the light, the shadows, the view
mode and debug view, the camera, the model, the sphere material, Realistic normal maps, Normal
strength and the environment Method alone. Materials with their own blend or outline (see Blend
per material below) keep theirs, so "Hybrid looks like NPR" holds for the materials that follow
the model-wide blend. The button of the Style whose values are all still in place is drawn in blue;
change any of them and the highlight goes away, set it back and it returns. The reset arrows and
Reset all still go back to the program defaults, not to the last Style.

Below that there are two more rows of preset buttons. The **Toon style** row at the top of the NPR
shading section sets every NPR shading setting and nothing else: "Soft toon" is the default look
(two bands, fill light from the sky), "Classic toon" uses three bands, the sky's fill light in bands
and a highlight dimmed by the band it falls in, and "Cool to warm" uses three bands colored from a
cool blue shadow to a warm lit side. All three put the rim light settings back to their defaults
(rim off), turn Band colors, Toon shadow and Highlight on, and leave the outline, Toon reflections,
the Natural blend ticks and their Softness, Toon normal maps and NPR uses tone mapping as they are.
The **Mix** row in the Presets part at the top of the Blend section sets the blend sliders and
nothing else: "Toon shading, real shine", "Real shading, toon highlight", "Half and half" (the
default) and "Toon light, real sky" (toon light from the sun, physical fill and reflections from the
sky). The Rim slider goes with the toon diffuse: 1 in the two toon mixes, 0 in "Real shading, toon
highlight" and 0.5 in "Half and half". The mixes leave the Outline slider as it is. Any toon style
(from the Toon style row) goes with any mix (from the Mix row), and the light, environment, material
and everything else stay as they are. Hover a button to see what it does; the reset arrows then show
what it changed. The buttons wrap onto more lines when the panel is narrow.

Under the Mix row you can keep your own looks. Type a name (up to 32 bytes: 32 English letters, fewer in scripts such as Chinese, where a letter takes 3) in the box and
click **Save current** (or press Enter): this saves the NPR shading settings and the blend sliders
(with the seven Natural blend ticks and their Softness values, Toon normal maps and NPR uses tone mapping) together under that name, and saving with a name that already exists replaces it. Saved presets
show as buttons under "Saved"; clicking one sets what both rows set at once, and right-clicking it gives a
Delete item. They are kept in `saved-presets.txt` in the project folder (next to `shaders/`), which
the viewer reads when it starts and writes again in full on every save and delete. It is plain
text, one `preset <name>` line followed by one `setting value` line per setting (the tick box is
`true` or `false`), so you can also edit it by hand. A setting that is left out keeps its default,
numbers are pulled into the range of their slider (a file saved before the on/off switches existed
loads with all of them on; that also turns Toon normal maps and NPR uses tone mapping on, as such a
file did not save them either. A file from before Natural blend had a tick per slider loads with
all ticks off and Softness 0.25, as its single tick is no longer read), and lines the viewer can not read are skipped
with a note in the panel. Because the whole file is rewritten, comments and skipped lines you added
by hand are gone after the next save or delete. The file is not part of the repository.

### Blend per material

For a model file, the Blend section also has a **Materials** part, so each material (cloth, skin,
hair, metal) can have its own blend: for example realistic cloth with toon skin and hair. The
sphere and the sphere grid have no materials list.

- The list shows each material as its number (in the order the model loader gives them) and its
  name, about six rows at a time (scroll for more). Materials no part of the model uses are left
  out. The tick in front of a row means that material has its own blend values. Hover a row to see
  its whole name when it is too long for the list.
  Chinese and Japanese names show as they are: at start the viewer borrows a font with those
  letters from the system (Microsoft YaHei, Yu Gothic or Meiryo on Windows, PingFang or Hiragino
  on macOS, Noto Sans CJK on Linux) and prints which one it found. If it finds none, such letters
  show as `?`; use the number or the flash to tell those rows apart. Line breaks in a name always
  show as `?`.
- Type in the filter box to show only the materials whose number or name contains that text
  (upper and lower case only count as the same for Latin letters). The filter is emptied when you
  switch models.
- Click a row to pick it; the picked material also flashes pink for a moment, so you can see which
  part of the model it is (**Flash selected** under the list does the same again). Under the list,
  **Own blend** turns that material's own values on and off. Its Presets part and its seven
  sliders only show while it is ticked; its **Reset** button shows while Own blend or Own outline
  is ticked. The first time you tick it, its sliders start
  at the model-wide values, so nothing jumps. Unticking keeps its values: tick it again and they
  come back, so you can quickly compare a material with the model-wide look.
- The picked material has its own **Presets** part with the same four mixes and the same saved
  presets as the Blend section's Presets, but they set only this material's first six sliders
  (its Outline slider stays as it is, and Tone mapping and the NPR shading are for the whole
  picture, so they stay model-wide). **Save current**
  there saves a normal saved preset: its blend sliders are this material's, everything else
  is the current model-wide setting, so it also works in the Blend section's Presets.
- The seven sliders work like the model-wide ones. Their reset arrows go back to the model-wide
  value. **Reset** next to Flash selected puts back whatever is ticked: the seven sliders to the
  model-wide ones with Own blend, and the outline color and width factor to the common ones with
  Own outline. It forgets those kept values; both ticks stay as they are.
- **Own outline**, on the row under Own blend, gives the picked material its own outline: an
  **Outline color** and a **Width factor** (0 to 3, default 1) that multiplies the common Width
  from NPR shading > Outline; 0 removes that material's line. The first time you tick it, the color
  starts at the common color, so nothing jumps. It works in the NPR and Hybrid views and on its
  own, without Own blend; the material's Outline slider (how much line Hybrid shows) comes from
  Own blend as usual. The two controls are greyed out while Own outline is unticked, and
  everything is greyed out while the outline is off. Their reset arrows go back to the common color
  and factor 1. Unticking keeps the values, like Own blend. While Own outline is ticked, **Reset** also puts
  them back to the common color and factor 1. The tick in front of a row in the list still means Own blend only.
- Only the Hybrid view uses the per-material blend values; PBR stays fully physical and NPR fully
  toon. Own outline shows in both the NPR and the Hybrid view.
- The model-wide sliders, the Mix buttons and the saved presets in the Blend section's Presets only
  change the model-wide values; materials with their own values keep them.
- **Reset all** next to the filter box is there whenever a material of this model uses or keeps
  its own values (also kept values with both ticks off). It unticks Own blend and Own outline for
  every material of this model and forgets their kept values. The arrow on the Blend header shows
  and does that too, together with the model-wide sliders, and the panel's Reset all clears the
  per-material values of every model.
- The values are kept for each model file while the viewer runs: switch to another model and back,
  and they are still there. They are not saved when you close the viewer, unless you keep them in a
  setup (see Model setups below).

### Loading a model

The Model menu in the panel lists "Sphere", "Sphere grid" and every model file in
`assets/models/` (glTF `.gltf` and `.glb`, and also `.obj` and `.fbx`). Pick one and it replaces
what is shown. A `.gltf` file needs its `.bin` file and its images next to it; a `.glb` file holds
everything in one file. To try your own model, copy it into `assets/models/` and start the viewer
again, or give its path when you start the program:

```
build\Release\viewer.exe C:\path\to\model.glb
```

The model is moved to the middle of the grid and scaled so its largest side is as big as the test
sphere, with its bottom on the grid. It is drawn with its own base color, metallic and roughness
values and textures.

"Sphere grid" shows 7 x 7 spheres for checking the PBR shading: metallic goes from 0 in the bottom
row to 1 in the top row, and roughness from 0 on the left to 1 on the right.

### Model setups

A setup is a snapshot of nearly the whole panel for one model, so a prepared view comes back in one
click. Open **Setups** under the Model menu. It lists the setups of the model that is shown, in two
groups:

- **Ready-made** setups come with the repository in `assets/ready-made-setups.txt`: three for
  FlightHelmet (realistic leather on a toon helmet, the Test1 look with a blend for each material,
  and two realistic materials), a gold sphere with toon reflections and a close-up of the sphere
  grid's shadows. The viewer only reads that file.
- **Saved** setups are your own. Type a name (up to 32 bytes, like a saved preset) in the box and
  click **Save setup** (or press Enter). Saving again with the same name for the same model replaces
  it. Right-click a saved setup and pick **Delete** to remove it; there is no rename.

Clicking a setup sets everything a Style sets (see Presets above) plus the tone curve, exposure,
the sky and its rotation, the light, the shadows (on, Softness, Bias), the view mode, the sphere
material and the Material section's color, metallic and roughness, Smooth cut-out edges, Realistic
normal maps, Normal strength, the environment Method and the camera (orbit or fly, its angles,
distance and the point it looks at). It also sets the materials: each material that had Own blend
or Own outline ticked when you saved gets those values back, and every other material goes back to
the model-wide sliders and the common outline. A setup leaves out the debug view, the shadow map
size, the grid, ground and axes, the fly speed and which material is picked in the list.

A setup belongs to a model by its name in the Model menu (the file name with its extension, or
"Sphere" and "Sphere grid"), never by its folder, so two model files with the same name share their
setups. Clicking a setup does not switch the model. Materials are found by their name. When the
model has that name more than once, the material with the stored number is used if it has the
name; a material without a name is found by its number. A material that is not found is skipped,
and the panel says how many ("2 material(s) of this setup were not found") until you click another
setup or switch models. That happens when the model file was changed after you saved.

Saved setups are kept in `saved-setups.txt` next to `saved-presets.txt`. The file is ignored by
Git, so it stays on your machine, also for models you are not allowed to share. It is plain text
like the saved presets: a `setup <name>` line, a `model <name>` line, one `setting value` line per
value and one `material` line per material. A value that is missing keeps its default, numbers are
pulled into their slider's range, and lines the viewer can not read are skipped with a note in the
panel. Saving writes the setups you did not touch back as they were (line endings aside), so the
setups of other models stay as they are. A setup the viewer can not read at all (no `model` line,
a bad name, or an older copy of a setup with the same name) and comments at the top of the file are
removed the next time it saves. A material whose name has a tab or a line break, or is over 255 bytes, is left out of a
new setup, and the panel says so. The viewer reads at most 1,000 setups (Save setup adds no new one past that) and lines up to 4 KB; for a
larger saved file it reads only the start and turns Save setup and Delete off, so the rest is never
lost.

The saved setups and the saved presets are read once when the viewer starts. If two viewer windows
are open, close the others before saving or deleting a setup or a preset, or the last one to save
overwrites what the others saved. While the viewer writes either file it briefly keeps the old one
as `saved-setups.txt.old` (or `saved-presets.txt.old`); if the program stops at that moment, the
next start reads the `.old` file.

Files you copy into `assets/models/` are ignored by Git too, so a model that is not yours to share
never ends up in the repository by accident. To add a new public sample model on purpose, add it by
name with `git add -f assets/models/<file>`; the samples already in the repository stay tracked.

### Sphere materials

While "Sphere" is picked, a **Sphere material** menu under the Model menu puts a real material
on the sphere: Cloth (denim), Leather, Metal (brushed steel), Stone (red brick), Wood, Velvet or
Gold (polished). Each one has three textures: its color, a normal map for the fine bumps (weave,
stitching, bricks and mortar, wood grain) and one image with occlusion, roughness and metallic.
**Plain** (the default) is the sphere with the Material section's color, metallic and roughness,
as before. While a texture set is on, those three controls are greyed out, because the textures
give the values. The Normal maps controls in the Blend section work on the sets too.

The textures repeat a few times around the sphere so they show at a sensible size. At the top
and bottom of the sphere they squeeze together into rings, because the sphere's texture
coordinates all meet there. A set loads the first time you pick it. Reset all and the arrow on
the Model header put the menu back to Plain. The texture sets are from Poly Haven and ambientCG,
see `assets/CREDITS.md`.

Two test models show cut-outs: GlassVaseFlowers (leaves and petals) and AlphaBlendModeTest (a
row of boxes with different cutoffs). A cut-out is a material whose see-through texels are not
drawn at all, such as a leaf painted on a flat card (glTF calls it alpha mode Mask), and its
shadow has the same holes. "Smooth cut-out edges" under the Model menu softens their edges using
the 4 samples each pixel has (alpha-to-coverage); untick it to see the hard cut. Real
see-through materials (glTF alpha mode Blend, such as the vase's glass) are still drawn solid.
As glTF asks, single-sided parts are not drawn from behind, and double-sided ones are lit the
same from both sides.

Models that come with normal maps (FlightHelmet, WaterBottle and many other glTF models) show
their fine bumps and dents in the lighting: stitching, scratches, pressed letters. A normal map is
a texture that stores, for each texel, which way the surface leans. Three controls in the
**Normal maps** part of the Blend section, just under the model-wide sliders, change it while you
watch:

- **Realistic normal maps**: use them in the PBR lighting (also in the Normal debug view).
- **Toon normal maps**: use them in the toon bands, the toon highlight and the banded sky ambient.
- **Normal strength** (0 to 2, default 1): 0 makes the surface flat again, 1 is as strong as the
  file says, 2 twice as strong.

Untick both to see the model exactly as it looks without normal maps. These three are not part
of the presets; Reset all and the arrow on the Blend header put them back to on, on and 1.

Which Material controls change what: on "Sphere" the Base color, Metallic and Roughness controls
all apply (with Sphere material on Plain). On "Sphere grid" only Base color applies (every sphere takes it), because each sphere
has its own metallic and roughness. A model file uses none of them; its color, metallic and
roughness come from the file.

### NPR shading

The NPR side shades with a ramp: the light falls into flat bands. The Ramp menu under "NPR
shading" picks two bands or three bands, and the sliders in the folds below it, "Band edges" and "Band
brightness", belong to the picked ramp (each ramp keeps its own values):

| Slider | Two bands | Three bands | Range |
|---|---|---|---|
| Band edges: Edge (two bands) or First | 0.55 | 0.55 | 0.05 to 0.95 (First up to 0.90) |
| Band edges: Second | - | 0.70 | 0.10 to 0.95, at least 0.05 above First |
| Band brightness: Dark | 0.3 | 0.25 | 0 to 1 |
| Band brightness: Middle | - | 0.6 | 0 to 1 |
| Band brightness: Lit | 1.0 | 1.0 | 0 to 1 |

An edge is the brightness position where one band turns into the next: 0.5 is where the light
stops reaching, and higher moves the edge toward the light. The band numbers multiply the base
color (1 is as bright as the PBR diffuse facing the light). The two three-band edges stay at
least 0.05 apart: moving one of them pushes the other along. Shadow: the "Toon shadow" tick
(default on) gives the NPR side its cast shadows; off, the NPR side has none (the bands still turn
dark where the surface faces away from the light) while the PBR side keeps them. Threshold (default 0.5,
0.05 to 0.95) sets how much of the light a point must see to count as lit; higher makes cast
shadows reach further into their soft edge. It is greyed out while Toon shadow is off. Band edges and the shadow edge are softened over about
a pixel. The toon highlight is a flat spot whose size follows
roughness through the same GGX shape the PBR highlight uses: small on smooth surfaces, large and
dimmer on rough ones. "Highlight on" (default on) turns it off and on; while it is off, the
highlight settings below it are greyed out and keep their values. Metals color it with their base color. Threshold moves its edge (higher makes the spot
smaller; 0.5 puts the edge where the GGX shape has fallen to half its peak, 0 covers the whole lit
side and 1 turns the highlight off) and Strength sets how bright it is (1 is as
bright as a white surface facing the light). With "Follows ramp bands" ticked, a large highlight
that reaches past a band edge takes that band's brightness and band color, like a painted toon highlight; off,
it is one shape that ends only where the light stops reaching. Unlike the PBR side, NPR metals keep their base color
in the diffuse.

Under "Band colors" each band of the picked ramp has a color (default white), which multiplies
the base color like the band brightness does, so shadows can turn warm (rosy skin) or cool
instead of only darker. The cast shadow falls in the dark band, so it takes the dark band's color
and joins the dark side without a seam. "Ambient takes band colors" (under Ambient, default on)
tints the NPR ambient with the same colors, so the fill light does not wash a colored shadow back
to gray; off, the fill stays untinted. The "Band colors on" tick (default on, shown even while the
fold is closed) switches all band colors off at once: the bands are then white, the colors you
picked are kept for when you tick it again, and the color boxes and "Ambient takes band colors" are
greyed out.

The rim light, under "Rim light" (a part that starts folded, with Rim on shown above the fold), is a bright edge along the outline where the surface turns
away from the camera, like a light from behind. It is added on top in its own color (not
multiplied with the base color) and moves with the camera. The ground never gets it.

| Control | Default | Range | What it does |
|---|---|---|---|
| Rim on | off | | Turns the rim light on |
| Color | white | | Color of the rim |
| Width | 0.3 | 0 to 1 | How far the rim reaches in from the outline: 0 shows nothing, 1 covers the side facing the camera |
| Strength | 1 | 0 to 2 | Brightness, 1 is as bright as a white surface facing the light |
| Lit side only | on | | Show the rim only where the light reaches, not in shadow or on the far side |
| Rim uses normal maps | off | | Let the bumps of a normal map catch the rim too |

By default the rim follows the smooth surface, so it is a clean ring even on bumpy materials. With
"Rim uses normal maps" ticked (and Toon normal maps on) the bumps catch it as well, which on a
rough surface breaks it into small specks. The ground under the model never gets a rim. Hybrid
shows as much of it as the Rim blend slider says.

The outline, under "Outline" (a part that starts folded, with Outline on shown above the fold), is
a line of flat color around the model and wherever one part sits in front of another, in the NPR
and Hybrid views (never in PBR). It is drawn as a slightly bigger copy of the model, of which only
the back shows past the edge. The color is shown exactly as picked: it is not lit and not changed
by exposure or the tone curve, and it casts no shadow. Each material can have its own color and
width, see Blend per material above.

| Control | Default | Range | What it does |
|---|---|---|---|
| Outline on | off | | Turns the outline on |
| Color | near black (20, 15, 15) | | Color of the line for every material without Own outline |
| Width | 2 | 0 to 8 | Width in pixels as seen at the start view in a window 1080 pixels high. The line belongs to the model, so it grows when you zoom in, gets thinner when you zoom out and keeps the same share of the picture at any window size. In a view narrower than it is tall (such as each strip of the three views side by side) the whole model is drawn smaller, and the line shrinks with it |

Hybrid shows as much of it as the Outline blend slider says. Thin single-sheet parts such as
leaves mostly get no line, and on meshes with hard edges the line can split at sharp corners.

Toon reflections, under "Reflections", let metals reflect the sky on the NPR side. Non-metals never
get them. The Look menu always shows, so you can turn them on quickly; the other two controls sit
below it in a part that starts open and can be folded away. Plain sky is the look we suggest.

| Control | Default | What it does |
|---|---|---|
| Look | Off | Off: no NPR reflections (as before). Plain sky: the blurred sky as it is. Stepped sky: the blurred sky with its brightness cut into the ramp's bands and band colors |
| Reflection share | 0.75 | How much of a metal's toon shading (its bands and ambient) the reflection takes over. 0 is the same as Look Off, 1 shows only the reflection on fully metal parts (a part-metal pixel keeps some toon shading); in between the two are shared, so the sum is never more than the larger of the two (it can still be past white, for example gold in a bright studio sky). The highlight and rim stay on top. Greyed out while Look is Off |
| Edges reflect more | Off | The share grows toward the outline, as a real metal mirrors more at grazing angles (more on smooth metals; a share of 0 or 1 stays as it is). The edge then mirrors the horizon and ground, which are often darker than the lit side. Greyed out while Look is Off, or if the lookup table could not be made |

The reflection is never sharper than a fixed blur, so mirror metals show calm shapes instead of
flickering clouds, and it ignores normal maps so the step borders stay clean. Rough metals get
broader shapes.

The NPR ambient (the soft fill light) has four choices in the Source menu under "Ambient":

- **Flat**: the Ambient color (default a dark gray, 0.2) times the base color, the same everywhere.
  The Environment section does not change it. The color picker is usable only with this choice.
- **From sky** (the default): the sky's fill light in the direction the surface faces, times the
  base color. It is the PBR ambient without its small Fresnel loss, without the metal cut (NPR
  metals keep their base color) and without occlusion. Rotation and Intensity in the Environment
  section act on it, so the Ambient blend slider mixes two fills of about the same brightness.
- **From sky, banded**: the sky's color in that direction, but its brightness falls into the
  ramp bands. The position in the bands is how bright the fill is there compared with the
  brightest fill direction of the whole sky, so the brightest direction is in the lit band. It
  uses the same band edges, band brightness and soft edges as the diffuse. For this choice the
  sky's fill light comes from a 9-number fit of the sky (spherical harmonics, worked out when the
  environment image loads), because it is perfectly smooth and so the band edges follow clean
  curves.
- **Off**: no NPR ambient at all. The Ambient color and "Ambient takes band colors" are greyed out.

Each texture uses the UV set (first or second) and the wrap and filter settings the file gives it.
Texture transforms (the glTF KHR_texture_transform extension) are not applied yet; the console
prints a warning when the base color or metallic-roughness texture has one. If a file cannot be
loaded, the reason shows in red under the Model menu and in the console, and the model that was
shown before stays.

The View mode menu at the top of the panel picks which versions of the model you see next to each
other. There are three views: PBR uses only the physical terms (all blend sliders at 0), NPR uses
only the stylized terms (all at 1), and Hybrid uses the slider values, so the sliders only change
the Hybrid view. "PBR | Hybrid | NPR" shows all three, and the other modes show one view or a pair.
PBR is always on the left and NPR on the right, and each view has its name in a small dark box at
the top. All views share one camera and one light, so
dragging the mouse anywhere left of the panel turns all of them together. Narrow views get a wider
field of view from top to bottom, so the model still fits across each one.

The Debug view menu under it shows one value on its own in every view: Default is the normal
picture, then base color, emissive (the glow some models have, such as the small readout on the
side of WaterBottle; black for most), metallic, roughness, the surface normal (as a color, x red, y green, z
blue), the occlusion texture (how much of the surroundings each point sees, white where the
model has none, before the occlusion strength), shadow visibility (white where the light reaches,
black in shadow: the soft shadow in PBR, the hard toon shadow in NPR and their mix in Hybrid), and the diffuse, specular,
ambient, reflections or rim term alone (Rim only is black in PBR, which has no rim). Specular is the highlight from the light, Ambient the fill light
from the environment and Reflections the environment seen in the surface. Debug views use the plain
background. Both sides use metallic and roughness: the NPR side only for its highlight.

Each view also shows a gray ground under the model that catches its shadow, a faint grid on it,
with the X axis line in red and the Z axis line in blue, and a small set of axes in its bottom
left corner: X red, Y green, Z blue. The corner axes turn with the camera, so they show which way
you are looking. The Show grid, Show ground and Show axes checkboxes under the Debug view menu
turn them on and off. The ground is only drawn from above, so from below you see the model.

The shader is split into five files in `shaders/`: `common.glsl` (shared values),
`environment.glsl` (reading the environment), `pbr_terms.glsl` (physical side), `npr_terms.glsl`
(stylized side) and `hybrid_main.glsl` (mixes the two). The
program joins them in that order. If a file has an error, `R` keeps the old picture and the console
shows the file name and line.

Planned: middle mouse drag to pan, `1` `2` `3` `4` as shortcuts for the view modes, and `Tab` to
show or hide the panel.

### Shadows

The light casts a shadow: the model shadows itself and the ground. Before each frame the program
draws the model's depth as seen from the light into a square image, the shadow map, and every
point then checks whether something nearer the light is in the way. The Shadows section of the
panel has:

- **Shadows on**: off lights everything as if nothing were in the way.
- **Softness**: how wide the soft shadow edge is, in shadow map texels (pixels of that image).
  0 gives the thinnest edge.
- **Bias** (default 2): extra margin on top of the soft edge. Each point is moved out along its normal (straight away from the surface) by
  Bias plus Softness texels before the check, so a wider edge gets more room by itself. Too little shows
  "shadow acne", dark specks or rings on lit surfaces that shadow themselves; too much makes the
  shadow come loose from the object ("peter panning").
- **Map size**: 1024, 2048 or 4096 texels along each side. Bigger is sharper and a little slower.

The sky light (the fill light and the reflections) is not darkened by this shadow, because it
comes from everywhere; see Environment lighting below.

Known limit: with the light only a few degrees above the floor, the shadow's edges on the floor
turn into long steps. Each pixel of the shadow map then covers a long strip of floor, so every
step of the map's edge is stretched along the light. Map size 4096 halves the steps.

### Tone mapping

The lighting can get brighter than a screen can show, so the picture goes through one last step
before it reaches the window. The Tone mapping section of the panel has the Exposure slider (it
scales the brightness, 1 leaves it as it is) and the Tone curve menu: Off just cuts everything
above 1 off, while Reinhard and ACES fit (a film-like curve) squeeze bright values back into range.
The sky gets them like the model does. The plain background, the grid and the axes skip exposure and the curve, so they look the same whatever
you pick here. The base color and ambient color you pick in the panel are read as normal screen
colors, the same way color textures are, and turned into light values before the shading.

The PBR view always gets exposure and the curve (in a debug view only while the debug tick below
is on). The NPR uses tone mapping tick decides whether the NPR view gets them too; untick it to see
the NPR colors exactly as computed (only cut off at 1). The Hybrid view sits in between: the Tone
mapping slider in the Blend section shows the Hybrid view the way PBR is shown at 0 and the way NPR
is shown at 1. It only changes how the Hybrid view is shown, not its shading. While the tick is
on, both ends are the same, so that slider changes nothing.

The Tone mapping on debug view tick decides whether a debug view gets this step too. It
sets itself each time you pick a debug view: off for base color, emissive, metallic, roughness,
normal, occlusion and shadow, on for the diffuse, specular, ambient, reflections and rim terms (which are light and can go
above 1). You
can change it afterwards. Metallic, roughness, normal, occlusion and shadow are numbers rather than colors, so
they are always shown as stored, without the sRGB step. The Default view always
gets the full step, so the tick is grayed out there.

### Environment lighting

The PBR side is lit by a photo of a whole surrounding scene (an `.hdr` environment image from
`assets/environments/`). The Environment section of the panel has:

- **Environment**: Partly cloudy (with sun), Overcast, Small studio, Photo studio and Sunset. The
  lighting is rebuilt when you switch, which takes about a tenth of a second.
- **Background**: Sky, Blurred sky (softer, so the model stands out) or Plain (the gray from
  before). The model is lit by the environment in every case.
- **Rotation**: turns the environment around the vertical axis. To match the Khronos glTF Sample
  Viewer's default, set it to 270: that viewer names the direction the sky faces and counts the
  other way round, so its default of 90 is our 270 (our value = 360 minus theirs).
  See the [reference check](docs/reference-check.md).
- **Intensity**: brightness of the whole environment (sky, fill light and reflections).
- **Method**: Prefiltered is the accurate one (light maps made from the image when it loads).
  Simple uses plain blurred copies of the image; it is there for comparison and shows blocky cube
  faces on rough metals.

The environment light is not darkened by the shadow of the direct light, because it comes from
everywhere. A model with a glTF occlusion texture (such as WaterBottle) gets less of it in
its creases, as glTF intends; the direct light ignores that texture.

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

Yonghao Jin and Marios Tsotras

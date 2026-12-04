# Work plan

Here's a rough plan for getting the viewer done by the demo. It's a suggestion, so change anything
that doesn't work for you. Dates and hours are guesses.

- `architecture.md` explains how the program is put together.
- `milestone-guide.md` has the details for each part: files, steps, formulas.

## Course dates

Please double-check these on Brightspace.

| When | What |
|---|---|
| Sat Nov 21 | Code demo: a short zip showing we've started |
| Thu Dec 3, in class | Final demo |
| During finals, date to be confirmed | Final turn-in: code and report |

## How we split the work

No fixed roles. Pick any part whose "Needs first" is done, tell the other person you're on it, and
grab the next one when you finish.

Each part has a label so you know what kind of work it is:

- **PBR**: the realistic side
- **NPR**: the stylized, toon side
- **Both**: the viewer itself, which both sides use

Only the first two parts are open at the start, so one of us does those. Meanwhile the other can
set up their machine and look for nice free textures and models.

## Progress

Put your name next to a part while you're working on it. When it works, set the status to
Finished and take your name off again.

| Part | Working on it | Status |
|---|---|---|
| Project skeleton | | Finished |
| Phong sphere | | Finished |
| Term skeleton and comparison view | | Finished |
| HDR and color | | Finished |
| glTF loading | | Finished |
| Test materials | | Finished |
| Ramp shading and stylized highlight | | Finished |
| Cook-Torrance | | Finished |
| Shadow map | | Finished |
| Shadow in the ramp | | Finished |
| Environment lighting | | Finished |
| Toon look | | Finished |
| Presets and labels | | Finished |
| Reference check | | Finished |
| Demo and report material | | Not started |

## The parts

| Part | What you'll see when it works | Side | Hours | Needs first | Aim for |
|---|---|---|---|---|---|
| Project skeleton | A window with a background color and an empty control panel | Both | 4 | nothing | Nov 20 |
| Phong sphere | A lit sphere. The mouse orbits the camera and moves the light. `R` reloads the shaders | Both | 5 | Project skeleton | Nov 21 |
| Term skeleton and comparison view | Three views side by side, four blend sliders, a debug view menu, a floor grid and an axis indicator. Simple placeholder shading for now | Both | 7 | Phong sphere | Nov 24 |
| HDR and color | Same picture, now tone mapped, with an exposure slider | Both | 5 | Phong sphere | Nov 23 |
| glTF loading | A sample model with its textures | Both | 9 | Phong sphere | Nov 26 |
| Test materials | Cloth, leather, metal, stone and wood on the sphere, picked from a menu | Both | 8 | Phong sphere | Nov 27 |
| Ramp shading and stylized highlight | Banded toon shading and a hard-edged highlight | NPR | 9 | Term skeleton | Nov 27 |
| Cook-Torrance | Metals and non-metals that look right at every roughness | PBR | 7 | Term skeleton, HDR and color | Nov 28 |
| Shadow map | The model casts a soft shadow on itself and on the ground | Both | 5 | Phong sphere | Nov 29 |
| Shadow in the ramp | On the toon side, shadows fall into the same color bands as the shading | NPR | 7 | Ramp shading, Shadow map | Nov 30 |
| Environment lighting | A sky behind the model. Metals reflect it, blurrier as they get rougher | PBR | 9 | HDR and color, Cook-Torrance | Dec 1 |
| Toon look | Toon ambient light (a switch: flat color, from the sky, or from the sky in the ramp bands), smooth band edges without stair-steps, sliders that move where each band starts | NPR | 9 | Ramp shading, Shadow in the ramp, Environment lighting | Dec 1 |
| Presets and labels | Preset buttons for nice mixes, labels on the three views | Both | 4 | Toon look | Dec 1 |
| Reference check | Screenshots comparing our PBR view with a reference viewer | PBR | 4 | Cook-Torrance, Environment lighting | Dec 2 |
| Demo and report material | Final screenshots, finished README, a practiced 10 minute demo | Both | 8 | everything | Dec 2 |

That's about 100 hours in total, which is a full two weeks. The extras further down are only for
when we have time left.

## What holds up what

| Part | Side | Holds up |
|---|---|---|
| Project skeleton | Both | Everything |
| Phong sphere | Both | Everything after it |
| Term skeleton and comparison view | Both | Both shading sides: Ramp shading and Cook-Torrance, and everything built on them |
| HDR and color | Both | Cook-Torrance, Environment lighting |
| glTF loading | Both | Nothing, though the Reference check uses its models |
| Test materials | Both | Nothing |
| Ramp shading and stylized highlight | NPR | Shadow in the ramp, Toon look |
| Cook-Torrance | PBR | Environment lighting, Reference check |
| Shadow map | Both | Shadow in the ramp |
| Shadow in the ramp | NPR | Toon look |
| Environment lighting | PBR | Toon look, Reference check |
| Toon look | NPR | Presets and labels |
| Presets and labels | Both | Nothing |
| Reference check | PBR | Nothing |
| Demo and report material | Both | Nothing |

In short:

- The first two parts come first, and one person does them. Nothing else can start before the
  sphere is on screen.
- Right after that, five parts open at once: Term skeleton, HDR and color, glTF loading, Test
  materials and Shadow map.
- Term skeleton is the next one to grab, since neither shading side can start without it.
- The longest chain is Project skeleton, Phong sphere, Term skeleton (with HDR and color),
  Cook-Torrance, Environment lighting, Reference check. A delay there moves the end date.

## A few things that will help

- Let's get the main parts working before starting any extras.
- When a part works, it's worth a quick try on the other person's computer too. Mac and Windows
  sometimes disagree, and it's easier to catch early.
- Let's try to stop adding features around Tuesday, December 1, so there's time for screenshots
  and practicing the demo.

## How to tell a part is done

Quick things to look for. They're there to catch mistakes early, not to be ticked off formally.

- **Project skeleton.** It builds from the README commands, and the window title shows OpenGL 4.1
  or higher.
- **Phong sphere.** The highlight moves when the light moves. Orbiting and zooming never flip the
  view. Editing a shader and pressing `R` changes the picture.
- **Term skeleton and comparison view.** Sliders at 0 and at 1 give clearly different pictures.
  The left and right views match the middle one when its sliders are all 0 or all 1.
- **HDR and color.** With the tone curve off and exposure 1, take a screenshot and read colors
  with a color picker. A white sphere under a white light of intensity pi reads 255 where it faces
  the light, and about 188 (not 128) where it is half lit. Later, a gray 128 texture reads 128 in
  the base color debug view. Once Cook-Torrance is in, the PBR diffuse loses the few percent of
  light that the surface reflects as highlight, so the same check reads about 250 and 184 in the
  Diffuse debug view.
- **glTF loading.** The base color, metallic, roughness and normal debug views look the same as in
  the Khronos glTF Sample Viewer. Nothing is flipped or swapped.
- **Test materials.** Metal is white in the metallic debug view and cloth is black. Every file has
  a line in `assets/CREDITS.md`.
- **Ramp shading and stylized highlight.** A two-color ramp gives exactly one sharp edge. The
  highlight is small on smooth surfaces, large on rough ones, and clean-edged on both.
- **Cook-Torrance.** The Sphere grid entry of the model menu (metallic going up, roughness going
  right) looks like the reference picture on LearnOpenGL's PBR lighting page when the base color
  is a dark red. Metals have no diffuse color, and edges get brighter at grazing angles.
- **Shadow map.** A sphere above the ground casts a round shadow in the right place as the light
  moves. No speckles on lit surfaces, and the shadow stays attached to the object.
- **Shadow in the ramp.** With a three-band ramp, the cast shadow and the dark side of the shading
  are the same color and join without a seam. Turn the light all the way around and look for
  speckles.
- **Environment lighting.** A perfectly smooth metal sphere mirrors the sky with no seams, the
  right way up. A fully rough one shows a smooth blur.
- **Toon look.** Each ambient choice gives a clearly different toon picture. Band edges look
  smooth up close, with no stair-steps. Moving a band slider moves that edge on the model, and
  the cast shadow still joins the dark side.
- **Presets and labels.** Each preset looks the same after a restart. Each debug view shows what its
  name says.
- **Reference check.** We load the same sample models in our viewer and in the
  [Khronos glTF Sample Viewer](https://github.khronos.org/glTF-Sample-Viewer-Release/). The
  material debug views should match exactly. The lit picture will be close but not identical,
  for example because our environment maps use other sizes and sample counts. We write down where
  it differs and why.
- **Demo and report material.** One of us runs the demo from a fresh copy without touching code.

## If we run short on time

Nothing is cut for now. If we do fall behind, these are the easiest things to drop, in this order.
The main idea, blending each lighting term separately, survives all of them.

1. Presets and labels, the whole part
2. Two of the five test materials (keep cloth, leather and metal)
3. Reflections: use a plain ambient color on the PBR side
4. Soft shadow edges: use a single hard shadow sample

If glTF loading is still giving trouble around November 27, we can carry on with the sphere and
the test materials and come back to it later.

## Extras, if there's time

| Extra | What you'll see | Hours | Needs first |
|---|---|---|---|
| Ramp presets | Finished, as part of Shadow color: the cool-to-warm ramp is the "Cool to warm" Toon style preset (band colors from a cool blue shadow to a warm lit side), next to Soft toon and Classic toon | 2 | Ramp shading |
| Rim light | Finished. A bright edge where the surface turns away from the camera, with color, width, strength and a lit-side-only tick, and its own Rim blend slider; how it works is in the milestone guide | 2 | Ramp shading |
| Normal mapping | Finished. Weave, grain, stitching and dents show in the lighting on both sides, with a switch for each side and a strength slider under Blend; how it works is in the milestone guide | 4 | glTF loading |
| Outline | Finished. A dark outline around the model in the toon and hybrid views, with its own Outline blend slider. Each material can have its own outline color and width, e.g. reddish brown around skin and black around cloth, as many anime models set it; how it works is in the milestone guide | 4 to 6 | Ramp shading |
| Shadow color | Finished. The toon bands get a color instead of only a brightness, so shadows can turn warm and rosy on skin rather than just gray-dark, as most toon shaders allow; the ambient can take the colors too; how it works is in the milestone guide | 1 to 2 | Ramp shading |
| Smooth toon normals | A toon-only switch that smooths the normals when the model loads, so the bands and the toon highlight form calmer shapes on detailed meshes | 2 to 3 | Ramp shading |
| Face shadow map | On faces, the toon shadow comes from a painted shadow texture instead of the normals, so it sweeps cleanly across the face as the light turns, like in anime games. Only for models that come with such a texture | 3 to 4 | Ramp shading |
| Cloth sheen | A soft bright edge on cloth at grazing angles | 4 | Cook-Torrance |
| Stretched highlight | For brushed metal or satin | 5 | Cook-Torrance, Normal mapping |
| Toon reflections | Finished. Metals on the toon side reflect the sky, as it is (Plain sky) or as flat steps (Stepped sky), Off by default, plus Natural blend for the Reflections slider, which later got a tick for every blend slider (see "Toon switches, panel folds and Natural blend" in the milestone guide); how it works is in the milestone guide | 2 | Environment lighting |
| ~~Accurate reflections~~ | Already covered: Environment lighting ended up using the accurate method, so there's nothing left to do here | - | - |
| Blend per material | Finished. Each material of a model (cloth, skin, hair) can get its own blend sliders, e.g. PBR cloth with NPR skin and hair; how it works is in the milestone guide | 3 | glTF loading, Presets and labels |
| Fly camera | Finished. Next to the orbit camera, a fly mode: `F` or the Camera section switches, W A S D and E / Q move, left drag looks around, the wheel moves forward and back, with a Fly speed slider; how it works is in the milestone guide | 4 | Phong sphere |
| Style presets | Finished. A row of five Style buttons above the presets in the Blend section (Anime cel, Soft illustration, Comic, Real with toon accents, Test1): one click gives a whole look on any model, from toon shading and outline to the blend sliders, tone curve and sky, and leaves the light, camera, view and each material's own blend alone; how it works is in the milestone guide | 5 to 7.5 | Presets and labels, Outline |
| Model setups | Finished. A Setups part under the model menu saves nearly the whole panel for one model (look, light, sky, camera and each material's own blend) and brings it back in one click; ready-made setups for the sample models come with the repository, your own stay in a local file; how it works is in the milestone guide | 4.5 to 7 | Style presets, Blend per material, Fly camera |
| Per-region mask | A painted mask texture fine-tunes the blend inside a material, e.g. a soft fade from skin to sleeve. Works on top of the per-material blend | 6 | Blend per material |
| Transparency (blend) | See-through materials such as glass and thin fabric are drawn see-through instead of solid, with a panel switch | 2 to 3 | glTF loading |
| Contact-hardening shadows | Shadows sharp where the object touches the ground and softer farther away, like under a real sun, with a sun-size slider | 3 | Shadow map |
| Sky occlusion | The sky's own soft shadow under and around the model (screen-space ambient occlusion). A maybe, only if everything else is done | not estimated | Environment lighting |

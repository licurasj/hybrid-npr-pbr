# Reference check: our PBR view next to the Khronos glTF Sample Viewer

We put our realistic (PBR) view next to the Khronos glTF Sample Viewer, the viewer the glTF
group maintains to show how glTF materials are meant to look. We used the same models and the same
sky in both. The short version:

- **Material debug views match.** Base color, metallic, roughness, normal, occlusion and emissive
  agree within one brightness level on 96 to 100 % of model pixels in our front and close views
  (74 to 94 % on the helmet seen small, where textures are shrunk a lot), once we allow for a
  small difference in how each viewer turns numbers into screen colors (the display step,
  explained below).
- **The lit picture is close but not identical.** Every difference has a cause we showed or a
  likely one. Two causes are shown by a number or a picture (the display step and the normal
  maps, which we did not have at first); the others are likely but not proven.
- **Normal maps, added later,** close most of the gap on the SciFiHelmet: model pixels within 8
  levels of the reference went from 54 % to 88 % in the three-quarter close-up (see Normal maps
  below; the other pictures and numbers on this page were taken before normal maps).
- **Sky rotation:** the two viewers count the angle in opposite directions. Our Rotation 270
  gives the closest match to the reference's default.
- **Map size:** the reference's sky and mirror look a little softer than ours, most likely from
  our 512 pixel sky maps against its 256. The difference is small on a sphere and shows as fine
  detail only.

In all pictures our viewer is on the left and the reference is on the right.

## What we compared and how

**Reference.** The hosted Khronos glTF Sample Viewer as of 30 November 2026, built from viewer
commit b44caaf (glTF-Sample-Viewer) and renderer commit 858ac4d (glTF-Sample-Renderer).

**Models.** Four free (CC0) glTF sample models: WaterBottle, Avocado, SciFiHelmet and
MetalRoughSpheresNoTextures (a grid of spheres that steps metallic and roughness from 0 to 1,
including a perfect mirror). Credits are at the end.

**Same light on both sides.** We loaded our Small studio sky (`studio_small_03_2k.hdr` from
Poly Haven) into the reference and checked that the file was byte for byte the same as ours.
The sky lights the model on both sides. Our direct light and shadows were off, because the
reference adds no lamp while its sky lighting is on. We used one more sky (Kloofendal partly
cloudy) for the rotation test only.

**Same settings.** The tone curve squeezes bright light into the range a screen can show. We used
ACES fit in ours and "ACES Filmic (Narkowicz)" in the reference, which is the same curve.
Exposure 1 on both (0 stops in the reference's setting), sky background without blur, and 4x
MSAA on both (multisample anti-aliasing: each pixel is shaded once but its coverage is tested at
4 points, which smooths the edges).

**Same camera.** The reference can export its camera. We placed our camera at the same spot,
looking the same way, with a vertical field of view of 45 degrees and the same 4:3 canvas in both
(2048 x 1536 pixels for most shots). The model's outline box lines up within one pixel (97 %
overlap or better) in the debug shots; the lit pairs were checked by eye.

**How we measured.** Both viewers saved lossless PNG screenshots of the drawing area only (no
buttons or menus). We compared them pixel by pixel over the area the model covers in both,
skipping 2 pixels at the edges. Values are 8-bit screen levels (0 to 255). "Within 1" means
every color channel differs by at most one level.

**The display step.** A screen expects colors that are brightened for its own response curve,
so every viewer runs a last step that turns light values into screen values (often called
"gamma"). We use the exact sRGB curve, the standard one for PC screens. The reference uses the
simpler power `c^(1/2.2)` (the value raised to the power 1/2.2). The two curves differ by under
1.5 levels in the bright half, but the power curve makes the darkest colors up to about 8.5
levels lighter and some mid-bright colors 1 to 1.5 levels darker. To compare like with like, we
put our screenshots through the reference's curve before measuring (we undid sRGB, then applied
the 2.2 power). The numbers below are after this step.

## Debug views: they match

A debug view shows one material value (from a texture or a plain number) or the mesh direction,
without lighting, so it should come out the same in any correct viewer. Base color is the
surface's own color, metallic says whether it is metal (1) or not (0), and roughness how blurry
its reflections are (0 is a mirror). Occlusion is a texture that darkens creases the
surrounding light cannot reach well.

![WaterBottle Base Color view in both viewers](images/reference-check/debug-base-color.jpg)

*Base Color view of WaterBottle. The reference's background was set to a plain color so the
model's outline could be cut out for measuring.*

![WaterBottle Metallic, Roughness and Normal views in both viewers](images/reference-check/debug-views.jpg)

*Metallic, Roughness and Normal views of WaterBottle, same shot and crop. On the reference side
the bottom row is its Geometry Normal view (see Normal below).*

| Model and view | Base color | Metallic | Roughness | Normal | Occlusion |
|---|---|---|---|---|---|
| Spheres, front | 99.5 % | 99.9 % | 99.9 % | 99.4 % | no map |
| WaterBottle, front | 97.2 % | 97.9 % | 96.0 % | 98.5 % | 96.2 % |
| SciFiHelmet, close (fills the frame) | 99 % | 99.8 % | 99.9 % | 99.9 % | 99.8 % |
| Avocado, front | 96 % | 100 % | 100 % | 99.5 % | no map |

*Share of model pixels within 1 level.*

- **The spheres agree exactly.** Metallic and roughness at all 49 sphere centres are identical
  in both viewers. The base color is 204 in ours and 203 in the reference, which is exactly what
  the display step predicts for that gray.
- **Emissive** (light the surface gives off by itself). In the side view that shows the glow,
  10 253 of the 10 254 glowing pixels are within 1 level (one is off by 2).
- **Normal.** At the time of this check our Normal view showed the smooth surface direction of
  the mesh, because we did not use normal maps yet. A normal map is a texture that stores small
  bumps and grooves as tilted surface directions. So we compared against the reference's
  "Geometry Normal" view, which shows the same thing. Our viewer now uses normal maps, and with
  Realistic normal maps unticked its Normal view is still that same picture.
- **Small spread when a texture is tiny on screen.** On the SciFiHelmet seen whole, only 78 % of
  base color pixels are within 1. Here the textures are shrunk a lot, and the spread is most
  likely because each viewer picks and blends a different mip level. A mip level is one of the
  smaller, pre-shrunk copies of a texture that the GPU reads from when the texture is far away.
  The close-up of the same helmet matches to 99 % for base color and 99.6-99.9 % for the other views, and the
  average difference stays at 0, so no value is shifted.
- About 1 % of pixels differ by more than 15 levels, at sharp texture edges and inner outlines,
  where the two viewers resolve partly covered pixels a little differently (same 4 samples).
- Without the display-step correction, base color would be 6-15 levels off on 40 % of the
  WaterBottle pixels. With it, the average difference is 0.6 level or less everywhere.

No channel is swapped, flipped or shifted. The metallic in the blue channel and the roughness in
the green channel are read correctly.

## Lit picture: close, not identical

![WaterBottle lit in both viewers](images/reference-check/lit-water-bottle.jpg)

![MetalRoughSpheresNoTextures lit in both viewers](images/reference-check/lit-spheres.jpg)

*The spheres from the front. The top (mirror) row is cut off by the frame; the mirror is shown
in the map size section.*

![Avocado lit in both viewers](images/reference-check/lit-avocado.jpg)

| Shot | Sky: mean difference (reference minus ours) | Model: brightness ratio (reference / ours) | Model pixels within 8 levels (every channel) |
|---|---|---|---|
| WaterBottle, front | 0.0 levels | 1.02 | 72 % |
| Spheres, front | 0.0 levels | 1.00 | 98 % |
| Avocado, front | -0.1 levels | 1.00 | 90 % |
| SciFiHelmet, front | 0.1 levels | 0.99 | 53 % |

On the spheres, the reference is between 1.3 % darker and 1.8 % brighter than ours at each of
the 42 visible sphere centres, and within 0.3 % on the non-metal spheres.

### Differences and their causes

Shown by a number or picture:

- **Display step.** Without the correction above, our sky is 7.6 levels darker on average than
  the reference's. With it, the difference is 0.0 to 0.1 level on all four front shots. This also
  shows that exposure, the tone curve and the sky brightness are the same on both sides.
- **Normal maps.** At first we did not use them, so the SciFiHelmet lost its panel grooves,
  vents and bevels. It had the biggest spread of all models: its bright parts were 4-5 % darker
  in the reference and its dark parts 21-25 % lighter, which fits the bumps breaking up the
  reflections. The same effect is smaller on WaterBottle (scratches, raised logo) and Avocado. The
  spheres have no textures at all and match best.

  We later added normal maps and took the three-quarter close-up again with them off and on. The
  camera was set up again from the numbers we noted the first time, so it is close but not exact:
  the new picture with normal maps off matches the old one on 99.8 % of the pixels within 2 of 255
  levels. With them on, the grooves and vents appear
  where the reference has them, and the numbers over the model (reference minus ours, after the
  display step) move a long way toward the reference:

  | SciFiHelmet, three-quarter | Normal maps off | Normal maps on |
  |---|---|---|
  | Spread of the difference | 29.1 levels | 9.7 levels |
  | Model pixels within 8 levels | 54 % | 88 % |
  | Dark parts, brightness ratio (reference / ours) | 1.25 | 1.03 |
  | Bright parts, brightness ratio | 0.96 | 1.00 |

  ![SciFiHelmet close-up: ours with normal maps off and on, and the reference](images/reference-check/normal-maps.jpg)

  *SciFiHelmet, three-quarter close-up: ours with normal maps off, ours with them on, the
  reference. The table further up uses the front shot, taken before normal maps.*

Likely, but not proven:

- **Softer sky in the reference.** The reference's background is visibly softer: it has 22 %
  less fine detail over the studio light (measured on the crop below as the average brightness
  change between neighbouring pixels). Our sky is stored as a cube map with 512 x 512 pixels per
  face, the reference's with 256. A cube map stores the surroundings as six square pictures, one
  per side of a cube around the viewer. The half as wide cube faces are the most likely reason;
  we did not try ours at 256, and the viewers also build and filter their maps differently.
  Where bright and dark sky meet, the softer sky also raises the average brightness a little
  (8-12 % on the three-quarter shots), most likely because the blur happens before the tone
  curve.

  ![Studio light in the background, full size: softer on the right](images/reference-check/sky-detail.jpg)

  *The studio light in the background of the WaterBottle front shot, full size (no scaling).*

- **Blur level spacing for shiny but not mirror-like metals.** Both viewers prepare blurred
  copies of the sky for each roughness, called blur levels. We make 6 levels (roughness steps
  of 0.2), the reference makes 5 (steps of 0.25), and both blend between the two nearest. Per
  sphere, the metals differ by +0.4 to +1.8 % at roughness 0.17 and 0.33 and by -0.9 to -1.3 %
  at 0.5, and agree within 0.1 % from 0.67 to 1. This pattern fits where each viewer sits
  between its levels. Together with the missing normal map, it is the likely reason the gold
  WaterBottle body is 3.5 % brighter in the reference. We did not isolate it.
- **Dark parts of the model 2-4 levels lighter in the reference** (spheres, WaterBottle, Avocado).
  It is not the edges (skipping 8 pixels instead of 2 changes nothing) and not the display step.
  Possible causes are the lookup table that each viewer builds for the shiny part of the light
  (a small precomputed picture that the shader reads instead of doing that sum every frame), and
  dark reflections at grazing angles (where the surface is seen almost edge-on). It is small,
  and we have not proven a cause.

Ruled out: the anti-aliasing sample count (4x on both), shadows (off on both), light setup (sky
only on both), the roughness floor (we use it only for the direct light, which was off), and the
occlusion texture (on WaterBottle, the brightness ratio shows no trend with the occlusion
value).

Not tested: both viewers blur the sky with the same sample counts (1024 for shiny, 2048 for soft
light). Our lookup table is 512 x 512 with 1024 samples per entry, the reference's 1024 x 1024
with 512; we did not test whether that shows.

## Sky rotation: opposite counting

![Rotation test: our 270 against the reference default, our 90 against the reference -Z](images/reference-check/rotation.jpg)

The reference names a direction: its "Orientation" buttons +X, +Z, -X and -Z mean 0, 90, 180
and 270 degrees, where the middle of the sky photo faces, and the default is +Z (90). Our
Rotation says how far the sky turns counter-clockwise seen from above. The two count in opposite
directions, so:

**our Rotation = 360 - reference angle** (0 stays 0).

| Reference Orientation | Best matching Rotation in ours |
|---|---|
| +X (0) | 0 |
| +Z (90, the default) | 270 |
| -X (180) | 180 |
| -Z (270) | 90 |

We measured this on the partly cloudy sky by trying our Rotation every 30 degrees, plus 265 and
275. At each orientation one of our angles is a clear best match. At the default, for example,
the average sky difference (ignoring sign) is 8.5 levels at 270, 10.9 at 265, 11.5 at 275 and
14.9 at the next best 30-degree step. The studio sky gives the same answer. Both ways of
counting are fine. We kept ours, so to compare with the reference's default, set Rotation
to 270.

## Map size: a little sharper in ours, as fine detail only

![Mirror sphere close-up: 512 pixel sky maps in ours, 256 in the reference](images/reference-check/mirror-sphere.jpg)

On the mirror sphere (metallic 1, roughness 0), the umbrella ribs, cables and floor marks are a
little crisper in ours. The reference's mirror has about 11 % less fine detail (the same
measure as above), and its sky background 15-22 % less. Large edges and brightness are the same:
the umbrella's edge and the lamp's edge change over the same single pixel in both.

Why it is small on a sphere: a sphere squeezes the whole surroundings into one disc. Near the
middle of this 640 pixel wide sphere there are about 2.8 screen pixels per degree of sky, while a
256 cube face already holds about 2.8 pixels per degree. So the extra resolution mostly helps
where the sky is magnified, like the background, at about 34 screen pixels per degree. The
neighbouring sphere at roughness 0.17 is brighter in the reference, probably because of the
blur level spacing above (not proven).

## What we did not test

- Our viewer with 256 pixel maps, or with 5 blur levels. That needs a code change, so the map size
  answer rests on the comparison with the reference, which also differs in level count.
- The cause of the small dark-region difference and of the gold bottle's +3.5 %. Isolating them
  would also need a code change.
- Normal maps on the other shots. Only the SciFiHelmet three-quarter close-up was taken again
  with them; the WaterBottle, Avocado and front shots above still show our viewer without them.
- Our direct light and shadows, the other tone curves and the blurred background. The setup above
  was the only one compared.
- Other canvas sizes. The reference was captured at one size only.
- The reference with its 8-bit framebuffer setting (the framebuffer is the picture the viewer
  draws into before it goes to the screen). We used its default 32-bit one.

## Credits

The models and skies are free to use (CC0). The pictures are our own screenshots. The right
halves were drawn with the [Khronos glTF Sample Viewer](https://github.khronos.org/glTF-Sample-Viewer-Release/)
([source code](https://github.com/KhronosGroup/glTF-Sample-Viewer)), which is under the
[Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0). This page is not made or
endorsed by The Khronos Group.

| Shown | Author | Source | License |
|---|---|---|---|
| WaterBottle | Microsoft, 2017 | [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/WaterBottle) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |
| Avocado | Microsoft, 2017 | [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/Avocado) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |
| SciFiHelmet | Michael Pavlovic, 2017; glTF conversion by Norbert Nopper | [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/SciFiHelmet) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |
| MetalRoughSpheresNoTextures | Krill Gavrilov, 2019 | [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/MetalRoughSpheresNoTextures) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |
| Studio Small 03 sky | Greg Zaal | [Poly Haven](https://polyhaven.com/a/studio_small_03) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |
| Kloofendal 48d Partly Cloudy (Pure Sky) | Greg Zaal (original), Jarod Guest (sky edits) | [Poly Haven](https://polyhaven.com/a/kloofendal_48d_partly_cloudy_puresky) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |

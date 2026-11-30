---
status: accepted
date: 2026-11-30
decision-makers: Luka Dornhecker
---

# Comparison screenshots are taken by the engine from camera lists, with the game clock stopped, and compared in CIELAB by a tool of the repository

## Context and Problem Statement

M4 ends with a harness that produces stable images, run to run, at fixed camera
positions on a fixed set of maps; from M5 the new renderer's images are compared with
the legacy renderer's, "perceptual difference under a threshold"
([design document](../design.md), sections 7 and 8). Reference images are made from
the retail data and are never committed; they are generated into the build directory.

The engine can already take a screenshot (`screenshot_tga`), run on an offscreen OpenGL
context (the render smoke test), advance by a fixed time per frame (`fixedtime`), and
place the player (`setviewpos x y z yaw`, a cheat). How are the camera positions
written down, how is a picture made the same every time, and how are two pictures
compared?

## Decision Drivers

* The same build, data and camera list give the same pixels, run after run, so that
  any difference between the renderers is the renderers'.
* The picture shows the world as the renderer draws it: no HUD, no weapon, no player
  model in front of the camera, no menus.
* Nothing extracted from or rendered with the game data is committed; positions are
  numbers chosen by hand.
* No new library; tooling is C++ under `tools/` (ADR-0011).
* The game logic is not changed ("port, don't improve").

## Considered Options

How the pictures are taken:

* An engine command that reads a camera list, overrides the view of the scene the game
  draws, stops the game clock and writes one TGA file per camera
* A console script per map of `setviewpos` and `screenshot_tga`, run with cheats on
* Saved games placed at each position, loaded one after the other

How two pictures are compared:

* Colour difference per pixel in CIELAB (ΔE of 1976), with a limit on the share of
  pixels above a just-noticeable difference and on the largest difference
* Equality of the bytes
* A perceptual metric from a library (FLIP, SSIM implementations)

## Decision Outcome

Chosen options: "an engine command" and "colour difference in CIELAB", because only the
command gives a camera with pitch and roll, no player in view and a clock that stands
still, and because ΔE is a few dozen lines of code, needs no library, and degrades to
byte equality when its limits are zero.

**Camera lists.** One text file per map in `tests/cameras/`, named after the map. Each
line other than blank lines and `#` comments is `name x y z pitch yaw roll fov`: a name
for the picture, the eye position in world units, the angles in degrees as the engine
uses them, and the horizontal field of view.

**Taking the pictures.** A client command, `camerashots <list>`, is given after the
map has loaded. It

1. lets the game run a fixed number of frames at `fixedtime`, so that the entities that
   move at the start of a level have moved the same way each time;
2. stops the game clock as the pause of the menus does, so that animated shaders,
   effects, models and the weather stand still;
3. for each camera, replaces the origin, axes and field of view of the 3D scene the
   game hands to the renderer, draws nothing in 2D, renders a fixed number of frames so
   that whatever the renderer settles over frames has settled, and writes
   `camerashots/<renderer>/<map>/<name>.tga` under the home path;
4. quits.

The override lives in the client, between the game's scene and `re.RenderScene`; the
game module is not changed. Runs are made with SDL's offscreen video driver and the
dummy sound device, as the render smoke test is.

**Comparing.** `tools/compare-images` reads two TGA files, converts each pixel from
sRGB to CIELAB, and reports the largest ΔE, the mean, and the share of pixels whose ΔE
exceeds 2.3. It fails when the largest ΔE or the share exceed the limits given on its
command line. With limits of zero it demands identical pictures.

**Tests.** With game data and an offscreen OpenGL context, a ctest test takes the
pictures of every camera list twice with the legacy renderer, into separate
directories under the build directory, and compares them with limits of zero (M4).
From M5 a second test compares the new renderer's pictures with the legacy renderer's,
with limits per camera list, set in M5.

### Consequences

* Good, because the pictures do not depend on the game's player, HUD or timing.
* Good, because the comparison and its limits are code in the repository, testable
  with images the self-test makes itself.
* Bad, because a stopped clock shows one instant of each effect; differences in how
  an animation runs are not seen. The play test covers those.
* Bad, because the warm-up at `fixedtime` relies on the game simulating the same way
  each run; anything that reads the wall clock or an unseeded random number makes the
  pictures differ, and has to be found when the test says so.
* Bad, because ΔE per pixel is not a model of perception: a picture shifted by a pixel
  scores badly. If M5 shows that this rejects pictures that look the same, the measure
  is revisited in a new record.

### Confirmation

The test passes on Linux with the legacy renderer: two runs give pictures equal in
every byte. `tools/compare-images` has a self-test with pictures it generates: equal,
one pixel off by a known ΔE, and different sizes.

## Pros and Cons of the Options

### An engine command

* Good, because the camera is free in all angles and the field of view, and the scene
  holds only the world.
* Good, because one start of the engine takes all pictures of a map.
* Bad, because it is new engine code, in the client.

### A console script of `setviewpos` and `screenshot_tga`

* Good, because no code is needed.
* Bad, because `setviewpos` sets yaw only, places the player rather than a camera, and
  needs cheats; the HUD, the weapon and the running game are in the picture.

### Saved games at each position

* Good, because the state of the level is exactly reproduced.
* Bad, because a saved game is made with the game data and cannot be committed, the
  player is in the picture, and the clock runs on after loading.

### ΔE in CIELAB

* Good, because simple, no library, and limits that mean something: 2.3 is about one
  just-noticeable difference.
* Bad, because it does not model structure or masking.

### Byte equality

* Good, because exact, and the right test run to run.
* Bad, because two renderers never draw the same bytes; it cannot be the M5 test.

### A perceptual metric from a library

* Good, because closer to what a viewer sees.
* Bad, because a new dependency, for a need that M5 has not yet shown.

## More Information

* The maps of the camera lists are chosen when the lists are written; M4 starts with
  the opening level, `yavin1b`, which the smoke tests already load.

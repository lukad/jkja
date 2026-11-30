---
status: accepted
date: 2026-11-30
decision-makers: Luka Dornhecker
---

# The renderer is a statically linked library behind `refexport_t`, chosen at start-up; Ghoul2's model data, skeleton and skins belong to the engine

## Context and Problem Statement

M4 puts the renderer behind a hard boundary, so that a null renderer can stand in for
it and a new renderer can be built beside it in M5 ([design document](../design.md),
sections 6.2 and 8). Today there is no boundary:

* `tr_local.h`, the renderer's private header, reaches about 80 engine files through
  the precompiled header `src/server/exe_headers.h`, and `ghoul2/`, `sys/` and two
  server files include it directly.
* Besides `re`, the `refexport_t` table, the client, server, collision, sound, menu and
  zone code call about 30 renderer functions and read renderer globals directly:
  `glConfig`, `tr.distanceCull`, `tr.rangedFog`, the distortion settings, the weather
  queries the game imports, the image decoders the terrain collision uses, and the
  engine-wide level-load counter in `tr_model.cpp`.
* Game logic depends on the renderer. Ghoul2's skeleton, bone cache and bolts are in
  `tr_ghoul2.cpp`; the model table that turns a file name into a handle and holds the
  Ghoul2 data is the renderer's `tr.models`; the surface switches a skin makes, which
  the game sees, come from the renderer's skins. A null renderer would leave the game
  without skeletons.
* The renderer calls the engine directly too (file system, cvars, memory, collision,
  cinematics, sound); there is no import table.

What is the boundary, which side owns what, and how is a renderer chosen?

## Decision Drivers

* The legacy renderer keeps its behaviour, and the play test passes unchanged ("port,
  don't improve").
* The engine, with the game, runs and passes the smoke test with the null renderer.
* M5 builds a second renderer against the same interface, and the legacy one is
  removed at the end of M5 ([design document](../design.md), section 9).
* Save games hold model, skin and shader handles; their values must not change.
* Small diffs against the original where the code is not the boundary itself.

## Considered Options

How a renderer is linked and chosen:

* Statically linked libraries, one `GetRefAPI` each, chosen by a cvar at start-up
* Shared libraries loaded at start-up, with an import table for the engine's services
  (the way of Quake III's later renderers)

Where Ghoul2's model data and skins live:

* In the engine, beside the skeleton code, with the renderer keeping only what it draws
* In the renderer, with the engine asking for them through `refexport_t`

## Decision Outcome

Chosen options: "statically linked libraries, chosen by a cvar", because the boundary
is the interface and the header discipline, not the file a renderer is in, and a shared
library would need an import table of about a hundred engine functions that M5's
renderer does not need either; and "in the engine", because game logic needs them
whatever renderer runs, or none.

**Interface**

* `refexport_t` in `tr_public.h`, with the types of `tr_types.h`, is the only way the
  engine reaches a renderer. Every direct call and global listed above becomes an
  entry of it or moves to the engine: the settings the client and the menus read or
  write (texture limits, distance cull, ranged fog, distortion), the queries of the
  weather the game imports, `inPVS`, the terrain hooks. An entry the null renderer
  cannot answer meaningfully answers as if the effect were absent (not outside, no
  wind, no fog).
* Outside the renderers' directories no file includes a header of a renderer other
  than `tr_public.h` and `tr_types.h`. The repository check enforces it, and also that
  no `qgl` or `gl` call exists outside a renderer.
* A renderer calls the engine directly, as now, through the engine's public headers
  (`qcommon.h`, the file system, collision, cinematics, sound, `ghoul2/`). The engine
  never calls a renderer except through `re`.

**Libraries and choice**

* Directories: `src/renderer/` keeps the interface (`tr_public.h`, `tr_types.h`) and is
  where M5's renderer is built; the legacy renderer moves to `src/renderer_legacy/`
  ([design document](../design.md), section 4.1), in a mechanical commit of its own; the
  null renderer is new, in `src/renderer_null/`.
* Each renderer is a static library with a `GetRefAPI` of its own name. The engine,
  built as a static library too, is linked into `jasp` with all renderers, and into a
  test executable with the null renderer alone, which proves that nothing else is
  needed.
* The cvar `r_renderer` (`legacy`, the default, or `null`; set on the command line or
  in the configuration) chooses the renderer at start-up and at `vid_restart`. An
  unknown name falls back to `legacy` with a message.
* The null renderer opens no window, draws nothing and registers nothing beyond what
  the engine's side needs; `sys_headless` keeps the legacy renderer on its no-op OpenGL,
  as the headless smoke test uses it today. A smoke test with `r_renderer null` is
  added.
* The OpenGL binding (`sys_qgl.cpp`'s function pointers) moves into the legacy
  renderer; the platform layer offers a window and an OpenGL context through its own
  header and no longer reads `glConfig` or `r_` cvars, which the renderer passes in.

**Ghoul2 and the model table**

* The model table moves to the engine, in `src/ghoul2/` for its Ghoul2 part and
  `src/qcommon/` for the handle space and the file cache: one handle space, as now,
  allocated in the same order by the same calls, so that handles keep their values.
  An entry holds the name, the kind, the Ghoul2 data (MDXM, MDXA), its LOD count; the
  renderer keeps what it draws (MD3 surfaces, brush models, the shaders of Ghoul2
  surfaces) in tables of its own under the same handle.
* The shader of each Ghoul2 surface, which the loader today writes into the file data,
  is kept by the renderer in its own table instead.
* The skeleton, bone cache, bolts, `matcomp` and the parsing of MDXM and MDXA move from
  `tr_ghoul2.cpp` to `src/ghoul2/`, with their globals and the registration of the
  `r_Ghoul2*` and `broadsword*` cvars. The renderer keeps culling, LOD choice, surface
  submission and skinning for display, and calls the skeleton through `ghoul2/`.
* Skins (the `.skin` files: surface name to shader name) move to the engine; the
  renderer resolves their shader names to shaders.
* The engine-wide level-load counter and the purge of the shared file cache
  (`RE_RegisterMedia_*`) move to the engine; renderers are told through `re`.
* The image decoders that the terrain collision and the random-mission code use move
  to `src/qcommon/`, without OpenGL types.

### Consequences

* Good, because the game runs without a renderer, and a renderer can be tested without
  the game's rendering being involved.
* Good, because M5's renderer has one documented interface to implement, and the
  removal of the legacy renderer at the end of M5 deletes a directory.
* Good, because one executable, no import table, no symbols exported across libraries.
* Bad, because every renderer is linked into every build of the engine.
* Bad, because a renderer may still call any public engine function; the boundary is
  one-way. An import table can be added if a renderer is ever to be loaded at run time.
* Bad, because the Ghoul2 split touches thousands of lines of legacy code, which has to
  keep its behaviour exactly; save games of before and after must load the same.
* Bad, because with the null renderer, weather and other effects the game asks the
  renderer about are absent; that is meant for tests, not play.

### Confirmation

* The repository check fails on a private renderer header included outside a renderer
  and on an OpenGL call outside one.
* The test executable with the null renderer links, and the smoke test with
  `r_renderer null` loads `yavin1b` and runs its frames.
* The legacy renderer passes the play test of M2, including saving and loading, and the
  smoke tests are unchanged.

## Pros and Cons of the Options

### Statically linked, chosen by a cvar

* Good, because simple, and every engine function stays callable from a renderer.
* Bad, because the renderers' code is always in the executable.

### Shared libraries with an import table

* Good, because a renderer can be replaced without relinking the engine.
* Bad, because the import table has to list every engine service a renderer uses, and
  Ghoul2's, and both sides need it kept in step; for one executable that ships both
  renderers there is no gain.

### Ghoul2 data and skins in the engine

* Good, because game logic, collision and save games do not depend on a renderer.
* Bad, because the model table and the renderer's tables have to be kept in step under
  one handle.

### Ghoul2 data and skins in the renderer

* Good, because less code moves.
* Bad, because every renderer, the null one included, would have to load models and
  skins and evaluate skeletons for the game.

## More Information

* The order of work follows the M4 roadmap: interface entries and moves to the engine
  first, then the Ghoul2 split, then the directory move and the null renderer, then the
  harness of screenshots at fixed camera positions.
* An analysis of every crossing made for this record lists the call sites; the
  design document's section 6.2 is updated with the outcome.

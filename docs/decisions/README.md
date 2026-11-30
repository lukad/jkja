# Decision log

Architectural decisions for this project, recorded as
[MADR](https://adr.github.io/madr/) 4.0.0 records
([ADR-0000](0000-use-markdown-architectural-decision-records.md)).

| # | Decision | Status |
|---|---|---|
| [0000](0000-use-markdown-architectural-decision-records.md) | Use Markdown Architectural Decision Records | accepted |
| [0001](0001-start-from-the-raven-source-release.md) | Start from the Raven source release, not from OpenJK | accepted |
| [0002](0002-single-player-first.md) | Single-player first; multiplayer tree leaves the working tree | accepted |
| [0003](0003-target-platforms.md) | Target platforms: Linux, Windows, macOS; 64-bit only | accepted |
| [0004](0004-build-system-and-toolchain.md) | CMake presets with Ninja, C++20, no IDE project files | accepted |
| [0005](0005-platform-layer-sdl3.md) | SDL3 as the only platform layer | accepted |
| [0006](0006-drop-retail-savegame-compatibility.md) | Drop retail savegame compatibility | accepted |
| [0007](0007-game-data-location.md) | Game data location is run-time configuration | superseded by [ADR-0025](0025-game-data-asked-for-once.md) |
| [0008](0008-renderer-feature-scope.md) | Renderer scope: rasterised HDR, shadows, PBR; no ray tracing | accepted |
| [0009](0009-graphics-api.md) | Graphics API: SDL3 GPU | accepted |
| [0010](0010-project-and-binary-names.md) | Project name `jasp`; binaries keep their original names | accepted |
| [0011](0011-repository-tooling-in-cpp.md) | Repository tooling is written in C++ and built by the project | accepted |
| [0012](0012-dependencies.md) | Dependencies are pinned and built by the project; nothing is taken from the system | accepted |
| [0013](0013-typed-cgame-interface.md) | The cgame interface is a pair of structs of typed function pointers | accepted |
| [0014](0014-audio-software-mixer-only.md) | Audio: the engine's software mixer only; the OpenAL and EAX path is removed | accepted |
| [0015](0015-savegame-format.md) | Savegame format: every saved structure is written field by field, with its schema in the file | accepted |
| [0016](0016-menu-mouse-handling.md) | The menus' missing mouse handling is taken from Raven's Jedi Outcast release | accepted |
| [0017](0017-missing-pc-code-from-jedi-outcast.md) | PC code that the release lacks is taken from the Jedi Outcast release, case by case | accepted |
| [0018](0018-brightness-without-a-gamma-ramp.md) | Brightness is applied by a pass over the finished frame, in the legacy renderer's back end | accepted |
| [0019](0019-gamepads-use-the-standard-layout.md) | Gamepads are read through SDL3's standard layout, not through the release's joystick model | accepted |
| [0020](0020-window-title-and-icon.md) | The window is titled "Jedi Academy" and has no icon of its own until the platforms are packaged | accepted |
| [0021](0021-continuous-integration.md) | Continuous integration runs on GitHub Actions' hosted runners, one job per preset | superseded by [ADR-0023](0023-continuous-integration-with-build-dependencies.md) |
| [0022](0022-windows-cross-build-on-linux.md) | The Windows build is also made on Linux, with clang-cl and MSVC's libraries, and run under Wine | accepted |
| [0023](0023-continuous-integration-with-build-dependencies.md) | Continuous integration as in ADR-0021, with each platform's build environment set up before the presets run | accepted |
| [0024](0024-macos-application-bundle.md) | The macOS build is an application bundle, "Jedi Academy.app", for macOS 11 and later, signed ad hoc | accepted |
| [0025](0025-game-data-asked-for-once.md) | Game data location is run-time configuration; without it, the engine asks once and remembers | accepted |
| [0026](0026-project-icon.md) | The project has an icon of its own, drawn as an SVG and turned into each platform's form by the build | accepted |
| [0027](0027-renderer-boundary.md) | The renderer is a statically linked library behind `refexport_t`, chosen at start-up; Ghoul2's model data, skeleton and skins belong to the engine | accepted |
| [0028](0028-screenshot-harness.md) | Comparison screenshots are taken by the engine from camera lists, with the game clock stopped, and compared in CIELAB by a tool of the repository | accepted |

## How to add a decision

1. Copy [adr-template.md](adr-template.md) to `NNNN-title-with-dashes.md`, using the next
   free number.
2. Fill it in. List the options that were really considered, including the ones that
   lost, and say why they lost.
3. Set `status: proposed` and add a row to the table above.
4. The record is accepted or rejected. Until then it stays in the working tree and is not
   committed. An accepted record is committed with `status: accepted`, in one commit with
   its row; only then is work started that depends on it. A rejected record is deleted.

## Rules

- **Accepted records are not edited**, apart from the status line. A decision that
  changes gets a new record; the old one is marked `superseded by ADR-NNNN`.
- A record is `accepted` only once acceptance has been stated explicitly. A
  recommendation is `proposed`, however obvious it seems.
- One decision per record.
- Decisions still to be made are listed in [design.md, section 9](../design.md#9-decisions).

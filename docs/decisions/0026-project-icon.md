---
status: accepted
date: 2026-11-30
decision-makers: Luka Dornhecker
---

# The project has an icon of its own, drawn as an SVG and turned into each platform's form by the build

Takes up the icon that [ADR-0020](0020-window-title-and-icon.md) left to the packaging
of M3. The window's title stays as that record decided.

## Context and Problem Statement

The window, `jasp.exe` in the Windows Explorer and `Jedi Academy.app`
([ADR-0024](0024-macos-application-bundle.md)) all show the system's generic icon.
[ADR-0020](0020-window-title-and-icon.md) chose between a new icon made for the project
and the icon of the player's retail copy installed by a tool, and left that choice to
now. Each platform takes the icon from a different place:

* Windows: the Explorer from an icon resource in the executable, the taskbar from the
  window;
* macOS: the Finder and the Dock from an `.icns` file in the bundle;
* Linux: X11 and the few Wayland compositors that support the toplevel icon protocol
  from the window; most Wayland compositors only from an installed desktop entry whose
  name matches the program's identifier.

The retail icon cannot reach the Explorer at all: a resource is built into the
executable, and the executable is the project's. What does the project's icon look like,
where is its source, and how does it get into each of these places?

## Decision Drivers

* Nothing may suggest an official product: no logo, lettering or artwork of the game,
  its publisher or its studio ([ADR-0020](0020-window-title-and-icon.md),
  [ADR-0010](0010-project-and-binary-names.md)).
* No binaries in the repository, and no images made from game data.
* Recognisable among other windows, down to 16 pixels.
* One source for every size and platform.
* Dependencies: pinned, built by the project, or single-header libraries under
  `external/` ([ADR-0012](0012-dependencies.md)); repository tooling in C++
  ([ADR-0011](0011-repository-tooling-in-cpp.md)).

## Considered Options

* A new icon, drawn as an SVG, rasterised by a tool of the project at build time
* A new icon, with its PNG, ICO and ICNS files committed
* The icon of the player's retail copy, installed by a tool
* No icon

## Decision Outcome

Chosen option: "a new icon, drawn as an SVG, rasterised at build time", because it is
the only option that reaches every place a platform takes an icon from, with nothing
in the repository that is not text and the project's own.

* **The icon** is a glowing blade with a short hilt, laid diagonally on a dark blue
  rounded square with a few stars. It has no lettering and copies no artwork of the
  game. It is drawn on Apple's 1024-pixel grid (a rounded square of 824 pixels with a
  margin of 100), so it sits among other icons on macOS and is used unchanged
  elsewhere. Its source is `packaging/jasp.svg`, under the project's licence. It uses
  only what the rasteriser below supports: paths, basic shapes, strokes, opacity and
  gradients; no filters, masks or clipping.
* **Rasteriser:** nanosvg (`nanosvg.h` and `nanosvgrast.h`, zlib licence), committed
  unmodified under `external/nanosvg/` at a pinned commit, with its licence. PNG files
  are written with `stb_image_write`, which is already there.
* **Tool:** `tools/make-icon`, C++ and built with the project. From the SVG it writes,
  into the build directory:
  * `jasp.ico` with 16, 24, 32, 48, 64 and 256 pixels, each stored as PNG;
  * `jasp.icns` with 16, 32, 64, 128, 256, 512 and 1024 pixels, each stored as PNG;
  * PNG files of 16 to 512 pixels for the Linux icon theme;
  * a C++ source file with the 256-pixel image as RGBA, for the window.
  In the cross build ([ADR-0022](0022-windows-cross-build-on-linux.md)) the tool runs
  under Wine, as the tests do.
* **Windows:** a resource script in `src/sys/` puts `jasp.ico` into `jasp.exe`.
* **macOS:** `jasp.icns` goes to `Contents/Resources/` of the bundle, named by
  `CFBundleIconFile` in `Info.plist`, before the bundle is signed.
* **Window:** on every platform the engine sets the icon with `SDL_SetWindowIcon` when
  it creates the window.
* **Linux:** the engine gives SDL the identifier `io.github.lukad.jasp`, as on macOS
  ([ADR-0024](0024-macos-application-bundle.md)), which becomes the Wayland app ID and
  the X11 window class. `cmake --install <build directory> --prefix <directory>` installs
  the engine and the module in `bin/`, the desktop entry
  `share/applications/io.github.lukad.jasp.desktop` (name "Jedi Academy", starting the
  installed engine), and the icon as
  `share/icons/hicolor/<size>/apps/io.github.lukad.jasp.png` and as `scalable/` SVG.
  `--prefix ~/.local` installs it for one user. Nothing is installed on Windows and
  macOS, where the executable and the bundle carry their icons.

### Consequences

* Good, because the game has its icon in the window, the taskbar, the Explorer, the
  Finder and the Dock, and on Wayland once installed.
* Good, because the repository gains one small text file of artwork and two
  single-header libraries, and no binary.
* Good, because the icon is changed by editing one file.
* Bad, because the icon is not the one players of the release know.
* Bad, because the build runs a tool of its own before the engine links, under Wine in
  the cross build, which makes that build slower.
* Bad, because the SVG is limited to what nanosvg draws; a glow is built from layered
  strokes instead of a blur.
* Bad, because the identifier on Linux now names the repository's owner, as on macOS.
* Neutral, because the motif is the game's subject, which says what the program is
  without claiming to be the official one.

### Confirmation

* `make-icon` has a self-test that rasterises the SVG and checks the sizes and the
  structure of the ICO and ICNS files it writes.
* On Windows CI the executable carries an icon resource; on macOS CI the test
  `macos-bundle` also checks for `Contents/Resources/jasp.icns`.
* On Linux, after `cmake --install` into `~/.local`, the game is listed with its icon
  among the desktop's applications, and the running game's window shows it. Checked
  here on the desktop used for play tests.
* In the Explorer, the Finder and the Dock: by a person on real machines, with the exit
  criteria of M3.

## Pros and Cons of the Options

### SVG, rasterised at build time

* Good, because the source is text and every size comes from it.
* Bad, because of the rasteriser and the tool.

### Committed image files

* Good, because no tool and no rasteriser.
* Bad, because PNG, ICO and ICNS are binaries, which the repository does not take.

### The retail icon

* Good, because it is the icon players know.
* Bad, because it cannot reach the Explorer, and needs a reader for Windows resources
  and an installer step on every platform.
* Bad, because the macOS release has no `jasp.exe` to read it from
  ([ADR-0020](0020-window-title-and-icon.md)).

### No icon

* Good, because no work.
* Bad, because the game is hard to find among windows and applications, which is what
  ADR-0020 put the icon off for, not away.

## More Information

* nanosvg: <https://github.com/memononen/nanosvg>.
* Apple's icon grid: "App icons", Human Interface Guidelines.
* The ICNS types used are `icp4`, `icp5`, `icp6`, `ic07`, `ic08`, `ic09` and `ic10`,
  which hold PNG data on macOS 10.7 and later.
* freedesktop.org: Desktop Entry Specification; Icon Theme Specification.

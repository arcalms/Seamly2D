# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What is Seamly2D

Seamly2D is an open-source Qt-based desktop application for sewing pattern design (GPLv3+). It ships two executables:
- **Seamly2D** — the main pattern-drafting application
- **SeamlyMe** — the companion measurements editor

Supported platforms: Windows 10/11, macOS 12+, Linux (AppImage / Flatpak).

## Build Requirements

- Qt 6.5.3 (with `qtmultimedia` module)
- C++14 compiler (GCC/Clang/MSVC 2019)
- `libxerces-c-dev` (Linux system package) or vendored static lib (Win/Mac)
- `poppler-utils` (`pdftops`) — only needed for PS/EPS export

## Build Commands (Linux)

```bash
# Full build (run from repo root)
qmake Seamly2D.pro
make -j$(nproc)

# Build without tests (faster)
qmake Seamly2D.pro CONFIG+=noTests
make -j$(nproc)

# Install (default prefix /usr)
sudo make install

# Update translation source files
make lupdate
```

## Running Tests

```bash
# Run all test suites (requires xvfb on Linux headless)
xvfb-run -a make check

# Run a single test suite directly (after build)
./src/test/ParserTest/bin/ParserTest
./src/test/Seamly2DTest/bin/Seamly2DTest
./src/test/CollectionTest/bin/CollectionTest
./src/test/TranslationsTest/bin/TranslationsTest
```

Tests are Qt Test (`QTest`) binaries. `CONFIG += testcase` wires them into `make check`.

## Repository Layout

```
Seamly2D.pro          # Root qmake project (subdirs: src, out)
common.pri            # Project-wide qmake settings (C++14, PCH, warn flags)
src/
  src.pro             # Subdirs: libs, app, test
  libs/               # All shared static libraries
  app/
    seamly2d/         # Main application
    seamlyme/         # Measurements editor
  test/               # Four test executables
share/
  translations/       # .ts source files; built into .qm at compile time
```

### Core Libraries (`src/libs/`)

| Library | Purpose |
|---|---|
| `vmisc` | App-wide utilities, settings, logging, `VAbstractApplication` base |
| `vgeometry` | Geometric primitives: arcs, bezier curves, splines |
| `vpatterndb` | Pattern data container (`VContainer`), variables, measurements, formulas |
| `vlayout` | Nesting/layout engine for placing pattern pieces on fabric |
| `vtools` | All interactive drawing tools, undo/redo commands, visualization overlays |
| `vwidgets` | Reusable Qt widgets (color/line-type/weight combo boxes, etc.) |
| `ifc` | XML I/O: pattern file read/write, schema validation (XSD), format converters |
| `vformat` | Measurements file I/O, SVG export, label templates |
| `vdxf` | DXF export |
| `vobj` | OBJ format support |
| `qmuparser` | Vendored math expression parser (Simplified BSD) |
| `vpropertyexplorer` | Vendored property browser widget (LGPLv2.1) |
| `xerces-c` | Vendored Xerces-C XML parser (static, Win/Mac; system lib on Linux) |
| `fervor` | Auto-update framework |
| `vtest` | Shared test helpers (static lib linked by test executables) |
| `tools` | Additional shared tool utilities |

### Pattern File Format

Pattern files (`.val`) and measurement files (`.vit` individual, `.vst` multi-size) are XML with versioned XSD schemas in `src/libs/ifc/schema/`. The `ifc` library contains format converters that migrate older files to the current schema version on open.

### Application Entry Points

- `src/app/seamly2d/main.cpp` → `MainWindow` (`mainwindow.cpp`)
- `src/app/seamlyme/main.cpp` → `TMainWindow` (`tmainwindow.cpp`)

`MainWindowsNoGUI` (`mainwindowsnogui.cpp`) handles the command-line export path.

### Tools Architecture

Drawing tools live in `src/libs/vtools/tools/`. Each tool:
1. Subclasses `VAbstractTool` (or `VInteractiveTool` for interactive creation)
2. Has a corresponding undo command in `undocommands/`
3. Has a visualization overlay in `visualization/`
4. Reads/writes its state via the `ifc` XML layer

### Key Design Patterns

- **`VContainer`** (`vpatterndb/vcontainer`) is the central data store passed around throughout the app; it holds all geometric objects, variables, and measurements for the open pattern.
- **Formula evaluation** uses `qmuparser` wrapped by `VFormula` and `Calculator`.
- **Undo/redo** is implemented with Qt's `QUndoStack`; every tool mutation has an undo command class.
- **Precompiled headers** (`stable.h` / `stable.cpp`) are used in release builds; each library has its own `stable.h`.

## Translations

Translations are managed via [Weblate](https://hosted.weblate.org/engage/seamly/). Do not edit `.ts` files directly for new translations — contribute via Weblate instead. Run `make lupdate` to extract new strings from source into the `.ts` files.

## Commit and PR Conventions

Follow [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/). Valid tags: `fix`, `feat`, `build`, `ci`, `chore`, `docs`, `perf`, `refactor`, `revert`, `style`, `test`.

Branch naming: `issue-#<number>` (e.g. `issue-#155`). PRs target the `develop` branch. `master` is releases only.

## Icons and Images

Use SVG for icons unless the SVG contains text (use PNG then to avoid font issues). Images embedded in patterns are stored as base64 bytearrays in the `.val` XML file.

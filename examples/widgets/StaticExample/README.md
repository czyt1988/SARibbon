# StaticExample

## Description

This example shows how to integrate SARibbon using the 3.0 amalgamated single-file approach (`SARibbonWidgets.h` and `SARibbonWidgets.cpp`). Instead of linking against a built library, the two generated files are compiled directly into the application executable.

The products are not committed; generate them once from the repository root with `bash tools/Amalgamate.sh` (Git Bash/WSL) or `pwsh -File tools/Amalgamate.ps1` (Windows), or download them from the GitHub Release assets. The example then builds guarded: if the products are missing it warns and skips.

It demonstrates a self-contained CMake setup that bundles the ribbon source by including `${SARIBBON_DIR}/SARibbonWidgets.h` and `${SARIBBON_DIR}/SARibbonWidgets.cpp` in the project sources. The example builds a simple ribbon window with two categories, action buttons, and a theme-switching combo box.

## Key Classes

- `MainWindow` — inherits `SARibbonMainWindow`, sets up ribbon programmatically in the constructor
- `SARibbonWidgets` — the amalgamated single-header/single-source include, combining all SARibbon core and widget classes
- `SARibbonBar` — manages categories, panels, and layout styles
- `SARibbonCategory` — tab pages hosting ribbon panels
- `SARibbonPanel` — groups of actions with support for different item sizes (large, medium, small)

## Building

```bash
cd examples/widgets/StaticExample
# StaticExample can be built standalone, no SARibbon library pre-built
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt"
cmake --build build
```

Or from the main SARibbon build:

```bash
cmake --build . --target StaticExample
```

## What to Look For

The CMakeLists.txt shows the amalgamated integration pattern: `SARIBBON_DIR` points to the `src/` folder, and `SARibbonWidgets.h`/`SARibbonWidgets.cpp` are added directly to `PROJECT_SOURCES`. No `find_package(SARibbon)` is needed. The MainWindow code creates categories, panels, and actions entirely in C++ without Qt Designer. Note the comment about setting ribbon theme in the constructor being partially ineffective, with `QTimer::singleShot` as a workaround.

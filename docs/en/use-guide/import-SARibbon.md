# Importing the SARibbon Library

- ✅ **Static embedding**: add `SARibbonWidgets.h` + `SARibbonWidgets.cpp` to your project (provided as release assets)
- ✅ **CMake find_package**: install SARibbon and consume it with `find_package(SARibbon COMPONENTS Widgets)`
- ✅ **Optional QWindowKit**: enable borderless windows and Windows 11 Snap Layout through preprocessor macros
- ✅ **Static library resource init**: `Q_INIT_RESOURCE` loads the resources when SARibbon is built statically
- ⚠️ **No qmake support**: 3.0 no longer ships any qmake build or `.pri` inclusion files; qmake projects should use the amalgamated files

---

## Choosing an integration method

```mermaid
flowchart TD
    A[Choose an integration method] --> B{Build SARibbon separately?}
    B -->|Yes| C{Shared library?}
    C -->|Yes| D[CMake shared library<br/>find_package]
    C -->|No| E[CMake static library<br/>SARIBBON_BUILD_STATIC_LIBS=ON]
    B -->|No| F{Project size}
    F -->|Small project<br/>quick integration| G[Amalgamated files<br/>copy .h + .cpp]
    F -->|Large project<br/>shared by modules| H[CMake add_subdirectory<br/>or installed find_package]
```

!!! tip "Quick choice"
    - **Fastest start**: use the `SARibbonWidgets.h` + `SARibbonWidgets.cpp` pair
    - **Production project**: build a shared library and use `find_package`
    - **qmake project**: 3.0 has no qmake integration; add the amalgamated files to `HEADERS`/`SOURCES` yourself (C++17 + moc required). There is no one-line `.pri` include any more

## Direct inclusion (amalgamated files)

The 3.0 amalgamated files are generated from the sources by Amalgamate and are **not committed**. There are four products:

| Product | Contents | Use case |
|---------|----------|----------|
| `SARibbonWidgets.h` + `SARibbonWidgets.cpp` | core + widgets | Almost every application; copy just this pair |
| `SARibbonCore.h` + `SARibbonCore.cpp` | core only (layout engines, theme data, ...) | Projects that do not use the widgets frontend |

`SARibbonWidgets.h` already contains every core declaration, so no per-class header is needed.

Get the files in one of two ways:

1. Download the amalgamated files attached to the GitHub Release (the four files, or the packaged zip).
2. Generate them locally (they are written to `src/`, which is git-ignored):

   ```powershell
   # Windows PowerShell
   pwsh -File tools/Amalgamate.ps1
   ```

   ```bash
   # Git Bash / MSYS2 / WSL
   bash tools/Amalgamate.sh
   ```

Copy `SARibbonWidgets.h` and `SARibbonWidgets.cpp` into your project (or point at the `src/` directory) and add them to the build target. The amalgamated files define `SA_RIBBON_BAR_NO_EXPORT` / `SA_COLOR_WIDGETS_NO_DLL` internally, so you do not need to define them yourself.

QWindowKit (qwk) is disabled by default. To enable it, add the preprocessor macros:

- Set `SARIBBON_USE_3RDPARTY_FRAMELESSHELPER` to 1
- Set `SARIBBON_ENABLE_SNAP_LAYOUT` to 1 (optional)

For CMake:

```cmake
target_compile_definitions(${YOUR_TARGET} PRIVATE
    SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1
    SARIBBON_ENABLE_SNAP_LAYOUT=1
)
```

For a Visual Studio project:

- Right-click the project → Properties
- Select C/C++ → Preprocessor
- Add the macros under Preprocessor Definitions

!!! warning "qmake projects"
    3.0 removed every qmake inclusion file (`cmake/*.pri`, `importSARibbonBarLib.pri`, ...) and no longer ships a
    SARibbon `.pro` project; qmake build/inclusion is not supported. If you must use SARibbon from qmake, add the amalgamated
    files to `HEADERS` and `SOURCES` yourself and configure C++17 and moc. That path is not covered by the
    project's CI.

## Bringing SARibbon into a CMake project

Build and install SARibbon with CMake first.

### 1. Tell CMake where SARibbon was installed

Point `SARibbon_DIR` to the folder that contains `SARibbonConfig.cmake`, e.g.

```cmake
set(SARibbon_DIR "C:/src/Qt/SARibbon/bin_qt6.7.3_MSVC_x64/lib/cmake/SARibbon")
```

### 2. Load the package

3.0 uses a component-based package: `find_package(SARibbon ...)` loads
`lib/cmake/SARibbon/SARibbonConfig.cmake`, which sets the include paths, compile
definitions and dependencies (Qt, optionally QWindowKit):

```cmake
find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)   # or Core / Qml
```

> **Migrating from 2.x**: 3.0 only keeps the `SARibbon` package and the
> `SARibbon::Core` / `SARibbon::Widgets` targets. The legacy `SARibbonBar`
> package name and the old include paths are gone. See the
> [3.0 migration guide](../migration-3.0.md) for the one-to-one replacements.

### 3. Link your target

```cmake
target_link_libraries(${YOUR_TARGET} PUBLIC SARibbon::Widgets)
```

That is all that is required.

## Importing a static library

If SARibbon was built statically (`SARIBBON_BUILD_STATIC_LIBS=ON`), consume it
exactly like the shared library, but initialize the resources manually in
`main()`:

```c++ hl_lines="4-6"
int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
#ifdef SA_RIBBON_BAR_NO_EXPORT
    Q_INIT_RESOURCE(SARibbonResource);  // load resources of a static build
#endif
    MyRibbonWindow w;
    w.show();
    return a.exec();
}
```

## Public preprocessor macros

When consuming a **pre-built** SARibbon library (especially with MSVC) you must
define the same macros that were used while building it:

| Macro | Value | Meaning |
|-------|-------|---------|
| `SARIBBON_USE_3RDPARTY_FRAMELESSHELPER` | 1/0 | Built with/without QWindowKit |
| `SARIBBON_ENABLE_SNAP_LAYOUT` | 1/0 | Snap-layout support (only if the previous one is 1) |

## Complete CMakeLists.txt example for direct inclusion

Below is a complete CMakeLists.txt for embedding `SARibbonWidgets.h` and
`SARibbonWidgets.cpp` into your project (referenced from
`examples/widgets/StaticExample`):

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyRibbonApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# The 3.0 amalgamated files always use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Svg)

# Path to the amalgamated files (adjust; may also point at the extracted release assets)
set(SARIBBON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/SARibbon/src)

add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ${SARIBBON_DIR}/SARibbonWidgets.h
    ${SARIBBON_DIR}/SARibbonWidgets.cpp
)

# Resolve #include "SARibbonWidgets.h"
target_include_directories(${PROJECT_NAME} PRIVATE ${SARIBBON_DIR})

# Must be 0 when QWindowKit is not enabled (same as StaticExample)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0
)

# Ribbon icons and theme resources use Qt Svg
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
)
```

!!! tip "Tip"
    Direct inclusion is the simplest approach and is suitable for a quick start. For larger projects or when sharing SARibbon across multiple projects, build it as a shared library and include it via `find_package`.

# Articulus – Software Engineer (C++) Assignment

## Overview

This repository contains complete, original C++14 solutions (with zero third-party libraries beyond the supplied OpenGL/GLUT framework) for:

1. **Problem 1 – Circle Rasterization** (`Problem1_CircleRasterization/`)
2. **Problem 2 – Best-Fit Circle** (`Problem2_BestFitCircle/`)
3. **Extra Credit – Best-Fit Ellipse** (`ExtraCredit_BestFitEllipse/`)
4. **Automated Algorithm Test Suite** (`Tests/`)

All applications share a modular architecture under `Common/` that cleanly separates OpenGL rendering (`Canvas`), viewport coordinate transformation (`CoordinateMapper`), logical grid state (`GridModel`), and linear algebra/geometric primitives (`GeometryUtils`).

---

## Development Environment & Dependencies

- **OS:** Windows (tested on Windows with MSVC v142 / Visual Studio 2019 Build Tools, Windows SDK 10.0.19041.0)
- **Architecture:** Win32 (`x86`), matching the supplied 32-bit `glut32.lib` and `glut32.dll`
- **Language Standard:** C++14 (`/W4`, 0 warnings)
- **Dependencies:** OpenGL (`opengl32.lib`, `glu32.lib` via Windows SDK) and the supplied `Common/glut.h`, `Common/glut32.lib`, `Common/glut32.dll` (no external libraries)

---

## Project Structure

```text
Articulus_Cpp_Assignment/
├── Articulus_Cpp_Assignment.sln
├── README.md
├── Common/
│   ├── glut.h, glut32.lib, glut32.dll
│   ├── Canvas.h / Canvas.cpp
│   ├── CoordinateMapper.h / CoordinateMapper.cpp
│   ├── GeometryUtils.h / GeometryUtils.cpp
│   └── GridModel.h / GridModel.cpp
├── Problem1_CircleRasterization/
│   ├── Problem1_CircleRasterization.vcxproj (.filters)
│   ├── CircleRasterizer.h / CircleRasterizer.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── main.cpp
├── Problem2_BestFitCircle/
│   ├── Problem2_BestFitCircle.vcxproj (.filters)
│   ├── CircleFitter.h / CircleFitter.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── main.cpp
├── ExtraCredit_BestFitEllipse/
│   ├── ExtraCredit_BestFitEllipse.vcxproj (.filters)
│   ├── EllipseFitter.h / EllipseFitter.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── main.cpp
├── Tests/
│   ├── Tests.vcxproj
│   └── test_algorithms.cpp
└── Documentation/
    ├── Algorithm_Explanation.md
    └── Testing_Report.md
```

---

## Build Instructions

### Option A: Visual Studio IDE
1. Open `Articulus_Cpp_Assignment.sln` in Visual Studio 2019 or newer.
2. Select **Debug | Win32** or **Release | Win32** (do not switch to x64 because `glut32.lib` is 32-bit).
3. Build the solution (`Ctrl+Shift+B`). A post-build step copies `glut32.dll` into each executable's output folder under `bin/<Config>/<ProjectName>/`.
   - *Note:* If opening in Visual Studio 2013 (`v120`) or Visual Studio 2022 (`v143`), retarget the solution Platform Toolset in Project Properties if prompted.

### Option B: Command Line (MSBuild)
From a Visual Studio Developer Command Prompt:
```bat
msbuild Articulus_Cpp_Assignment.sln /p:Configuration=Release /p:Platform=Win32 /m
```

---

## Run Instructions & Controls

Executables are generated in `bin\Release\<ProjectName>\` (or `bin\Debug\<ProjectName>\`):

### 1. Problem 1 – Circle Rasterization
Run `bin\Release\Problem1_CircleRasterization\Problem1_CircleRasterization.exe`:
- **Left Mouse Down:** Sets the exact (un-snapped) circle center and resets any previous result.
- **Left Mouse Drag:** Live-updates the circle radius and renders a preview circle.
- **Left Mouse Up:** Clears the preview, highlights the nearest representing grid points in **blue**, draws the user's original circle in **thick blue**, and draws the concentric inner and outer bounding circles in **thin red**.
- **`C`:** Resets the grid to all gray points.
- **`ESC`:** Exits the application.

### 2. Problem 2 – Best-Fit Circle
Run `bin\Release\Problem2_BestFitCircle\Problem2_BestFitCircle.exe`:
- **Left Mouse Click:** Toggles the nearest grid point (within selection threshold) between **gray** and **blue**.
- **`G`:** Computes and displays the best-fit circle for all selected points (requires at least 3 non-collinear points).
- **`C`:** Resets all 400 grid points to gray and clears the fitted circle.
- **`ESC`:** Exits the application.

### 3. Extra Credit – Best-Fit Ellipse
Run `bin\Release\ExtraCredit_BestFitEllipse\ExtraCredit_BestFitEllipse.exe`:
- **Left Mouse Click:** Toggles the nearest grid point between **gray** and **blue**.
- **`G`:** Computes and displays the best-fit rotated 2D ellipse for all selected points (requires at least 5 non-collinear, non-degenerate points).
- **`C`:** Resets all 400 grid points to gray and clears the fitted ellipse.
- **`ESC`:** Exits the application.

### 4. Automated Unit Tests
Run `bin\Release\Tests\Tests.exe` to execute the C++ algorithm unit test suite covering coordinate mapping, grid selection, circle rasterization, best-fit circle, and best-fit ellipse edge cases.

---

## Documentation & Limitations

- Detailed mathematical derivations and complexity analysis are in [Documentation/Algorithm_Explanation.md](Documentation/Algorithm_Explanation.md).
- Build and unit-test verification results are recorded in [Documentation/Testing_Report.md](Documentation/Testing_Report.md).
- **Known Limitations:**
  - Links against the supplied 32-bit `glut32.lib` / `glut32.dll`, so builds target **Win32** (`x86`).
  - GUI interactive rendering was tested in a headless/non-interactive Windows session where window creation succeeded, while physical mouse-drag visual inspection should be performed on an interactive desktop.

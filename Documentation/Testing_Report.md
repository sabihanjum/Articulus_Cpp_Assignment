# Testing Report

## 1. Build Verification

All four projects in `Articulus_Cpp_Assignment.sln` (`Problem1_CircleRasterization`, `Problem2_BestFitCircle`, `ExtraCredit_BestFitEllipse`, and `Tests`) were compiled using MSBuild 16.11 (`v142`, Win32, `/W4`, C++14) in both **Debug** and **Release** configurations:

| Configuration | Platform | Warnings | Errors | Result |
| :--- | :--- | :---: | :---: | :--- |
| Debug | Win32 | 0 | 0 | Pass |
| Release | Win32 | 0 | 0 | Pass |

---

## 2. Automated Algorithm Unit Test Suite (`Tests.exe`)

Executed in both `Debug\Tests\Tests.exe` and `Release\Tests\Tests.exe` after the final code edit:

| Module / Test Group | Cases Verified | Status |
| :--- | :--- | :--- |
| `CoordinateMapper` | Uniform X/Y spacing on non-square `(800x500)` viewport; bi-directional round-trip (`tol = 1e-12`) | Pass |
| `GridModel` | 400 initial unselected points; nearest-point threshold hit vs dead-zone miss (`-1`); toggle on/off; `clearSelection()` | Pass |
| `CircleRasterizer` | Non-integer center `(9.37, 10.61), r = 4.65` across all 8 octants with `|d - r| <= 0.5`; inner/outer radius bounds; boundary-clipped circle; zero-radius and out-of-grid empty-selection handling | Pass |
| `CircleFitter` | Exact 12-point circle recovery (`tol = 1e-8`); shallow 3-point grid arc; noisy grid-quantized circle (`RMS < 0.5`); rejection of 0, 1, 2 points, repeated 2-point inputs, horizontal/diagonal collinear points | Pass |
| `EllipseFitter` | Horizontal, vertical, `+35 deg` rotated, `-48 deg` rotated, and circular ellipses (`tol = 1e-6`); noisy grid-quantized rotated ellipse (`RMS < 0.5`); rejection of `< 5` points, collinear points, and parallel-line degenerate conics | Pass |

---

## 3. GUI Executable Startup Verification

Each Release Win32 executable was launched directly from its build output directory (verifying `glut32.dll` resolution and OpenGL/GLUT window initialization):

| Executable | Window Created | Window Title | Status |
| :--- | :---: | :--- | :--- |
| `Problem1_CircleRasterization.exe` | Yes | `Problem 1 - Circle Rasterization` | Pass |
| `Problem2_BestFitCircle.exe` | Yes | `Problem 2 - Best-Fit Circle` | Pass |
| `ExtraCredit_BestFitEllipse.exe` | Yes | `Extra Credit - Best-Fit Ellipse` | Pass |

*Note:* Interactive mouse dragging and visual frame inspection require a live interactive desktop session (not available in the headless build environment used for automated verification).

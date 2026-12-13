# Articulus – Software Engineer (C++) Assignment

**Candidate:** Venkata Durgeswar Reddy Challa
**Contents:** Problem 1 (circle rasterization), Problem 2 (best-fit circle) and the extra-credit best-fit ellipse (inside the Problem 2 program).
**Third-party libraries:** none (only the GLUT/OpenGL framework supplied with the assignment).

## Folder layout

| Folder | Contents |
|---|---|
| `Framework/` | Supplied `Canvas`, `glut.h`, `glut32.lib/.dll` – extended (see *Changes to the starter*) |
| `Common/` | Code shared by both programs: `Geometry.h`, `LinearSolver`, `GridModel`, `GridMapper`, `GridCanvas` |
| `Problem1_CircleRasterization/` | `CircleRasterizer` (algorithm) + `MyCanvas` (input/UI) + `main.cpp` |
| `Problem2_BestFit/` | `CircleFitter`, `EllipseFitter` (algorithms) + `MyCanvas` (input/UI) + `main.cpp` |
| `Tests/` | `TestMain.cpp` – dependency-free unit tests for all math modules |
| `Documentation/` | `Algorithm_Explanation.md`, `Testing_Report.md`, `Screenshots/` |

## Build and run – Windows (Visual Studio)

1. Open `Articulus_Assignment.sln` (Visual Studio 2013 or newer; newer versions ask to retarget the platform toolset – accept).
2. Build configuration **Win32** (the supplied `glut32.lib` is 32-bit – do not switch to x64).
3. Build the solution. Two programs are produced in `bin\<Configuration>\`:
   `Problem1_CircleRasterization.exe` and `Problem2_BestFit.exe`. A post-build step copies `glut32.dll` next to them.
4. Run either program (set it as startup project or start the `.exe`). `ESC` quits.

All paths in the projects are relative (`$(SolutionDir)`), there are no machine-specific paths.

## Build and run – Linux / macOS

```
sudo apt install freeglut3-dev g++ make      # Debian/Ubuntu
make            # builds ./problem1 ./problem2 ./tests
make check      # runs the unit tests (no display needed)
./problem1
./problem2
```

## Problem 1 – controls

* The 20 × 20 grid of gray points is shown at start.
* **Left mouse button down** sets the circle center at the *exact* mouse position (no snapping) and clears any earlier result.
* **Drag** – the radius follows the mouse; a thick blue preview circle is drawn.
* **Release** – the preview is replaced by the result: the grid points that best represent the circle turn blue, the original circle is drawn thick blue, the inner and outer circles of the highlighted points are drawn thin red.
* Starting a new drag resets the grid and removes the old circles.
* The window title and console show the radius, number of selected points and inner/outer radii (grid units).

## Problem 2 – controls

* **Left click** a grid point: toggles gray ⇄ blue (clicks that are not close to a point are ignored).
* **G** – draw the best-fit circle through the blue points (red).
* **E** – *extra credit*: draw the best-fit ellipse instead (needs 5 points).
* **C** – clear: all points gray, fitted shape removed.
* **ESC** – quit.
* If a fit is impossible (fewer than 3 / 5 points, collinear points, …) nothing is drawn and the reason is shown in the window title and on the console.
* Changing the selection removes the displayed shape (it would no longer match the points); press G/E again.

## Algorithms in one paragraph each (details in `Documentation/Algorithm_Explanation.md`)

* **Coordinate spaces.** Canvas pixels and grid units are kept separate. `GridMapper` converts between them; all geometry (user circle, rasterization, fitting) is computed in grid space (neighbours 1.0 apart), so results do not depend on the window size and the circle center is never snapped.
* **Rasterization.** The circle is split at ±45°. In the flat parts every grid column crosses the circle, in the steep parts every grid row does; in each such line the nearest grid point to the crossing is selected if its radial error is ≤ ½ grid step. This yields one point per step (a thin, 8-connected digital circle), costs O(columns + rows) and never selects "everything inside the circle". Inner/outer circle radii = min/max distance from the original center to the selected points.
* **Circle fit.** Algebraic least squares (`x²+y²+Ax+By+C=0` → 3×3 normal equations → Gaussian elimination with partial pivoting) on centroid-centred, scaled data, followed by a few Gauss-Newton steps on the true geometric error (the algebraic fit is biased for partial arcs).
* **Ellipse fit.** Direct least squares (Fitzgibbon/Halir–Flusser): constrained conic fit reduced to a 3×3 eigenproblem solved in closed form; conic → center, semi-axes, rotation.

## Changes to the starter code

All changes are additive; the original behaviour is unchanged.

* `Canvas`: new virtual `onMouseMotion()` + `MotionFunc` registered with `glutMotionFunc` (the missing piece for dragging); helpers `setLineWidth`, `setPointSize`, `setWindowTitle`, sub-pixel `drawCircleF`, `drawEllipseF`.
* `Canvas::drawCircle`: replaced the MSVC-only `std::atan2f/cosf/sinf` spellings with portable `std::cos/sin` so the same source also builds with g++/clang.
* `main.cpp`/`MyCanvas`: window is 600 × 600; `MyCanvas` now derives from the shared `GridCanvas`.

## Design notes

* `GridCanvas` implements the drawing sequence once (clear → gray points → blue points → problem-specific overlay → swap) – both programs share it, no duplicated rendering code.
* Algorithm classes (`CircleRasterizer`, `CircleFitter`, `EllipseFitter`, `LinearSolver`) contain no OpenGL and no pixel logic; they are unit-tested in isolation.
* Grid size lives in one place (`kGridCols/kGridRows` in `GridModel.h`); margins, thresholds and tolerances are named constants.

## Known limitations

* Problem 1 and Problem 2 are two separate executables (as the assignment describes "a new program").
* The unit tests and a headless GUI session were run with g++/freeglut on Linux. The `.vcxproj` files were written by hand for the Visual Studio 2013 toolset; build them once in Visual Studio before submitting and fix anything the IDE reports.
* The fitted shape is drawn with 144 line segments, so extremely large shapes look slightly polygonal.

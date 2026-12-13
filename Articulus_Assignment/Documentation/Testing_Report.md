# Testing Report

**Environment of the recorded run:** g++ 13 / freeglut 3.4 on Ubuntu 24.04, headless X server (Xvfb) driven with scripted mouse/keyboard events (`xdotool`). Unit tests: `make check`.
**Not covered by this run:** a build with Visual Studio on Windows (repeat the manual checks below there before submitting).

## 1. Automated unit tests (`Tests/TestMain.cpp`) – 111,709 checks, 0 failed

| Area | What is verified |
|---|---|
| Linear solver | solves a system that needs a row swap; rejects a singular matrix |
| Grid model | 400 points, all start unselected; toggle on/off; out-of-range indices ignored; picking accepts a click near a point, rejects clicks between points and outside the grid |
| Grid mapper | canvas⇄grid round trip for 6 window sizes; grid centered with equal margins; zero-size window does not break |
| Circle fit | 0/1/2 points, repeated points, collinear (diagonal and horizontal), nearly collinear → rejected without NaN; exact circles (full and partial arcs, off-grid center, radius 0.05 … 90) recovered to 1e-6; 3-point circle exact; noisy data: radius close, RMS ≤ RMS of true circle; point order does not matter |
| Ellipse fit | <5 points, collinear → rejected; horizontal, vertical, rotated, nearly circular, large/offset ellipses recovered (center, axes, angle) to 1e-6; exactly 5 points; partial arc; circular data gives equal axes; 500 random grid selections never give NaN/invalid ellipse |
| Rasterizer | radius 0, negative, tiny, NaN, huge, far away, enclosing the grid → empty result, no crash; r = 5 around a grid point selects all 12 exact lattice points; 5,000 random circles: every point within ½ step, inner/outer = true min/max, result 8-connected, point count ≤ 8r+8, no gap larger than 1.5 grid units (measured worst case over 300,000 circles: 1.43); 2,000 random circles partly outside the grid stay in range |

## 2. GUI tests (scripted session, screenshots in `Screenshots/`)

| # | Test | Expected | Actual | Status |
|---|---|---|---|---|
| 1 | Problem 1 startup | 400 gray points, white window | `P1_01_initial_grid.png` – 20 × 20 gray grid, centered | Pass |
| 2 | Circle drag | thick blue preview follows the mouse | `P1_02_dragging_preview.png` | Pass |
| 3 | Rasterization | points highlighted blue, original thick blue, inner+outer thin red | `P1_03_rasterized.png` – r = 5.01, 28 points, inner 4.59, outer 5.50 | Pass |
| 4 | Problem 1 reset | second drag clears old circle and blue points | `P1_04_second_circle_resets.png` – only the new circle (r = 2.45, 14 points) | Pass |
| 5 | Circle near boundary | no crash, only in-grid points | `P1_05_near_boundary.png` – r = 5.76, 13 points | Pass |
| 6 | Click without drag (radius 0) | nothing drawn, no crash | `P1_06_zero_radius_click.png`, title reports "no grid point close enough" | Pass |
| 7 | Problem 2 startup | 400 gray points | `P2_01_initial_grid.png` | Pass |
| 8 | Two points + G | message, no circle | `P2_02_two_points_rejected.png` – "not enough distinct points selected" | Pass |
| 9 | Four collinear points + G | message, no circle | `P2_03_collinear_rejected.png` – "points are (nearly) collinear" | Pass |
| 10 | Point selection / toggle | click → blue, click again → gray | `P2_04_selected_points.png` (point (9,9) selected then deselected) | Pass |
| 11 | Best-fit circle, points on a circle | circle through the points | `P2_05_best_fit_circle.png` – center (10,10), r = 5.000, rms 0.000 | Pass |
| 12 | Best-fit circle, scattered points | least-squares circle | `P2_06_circle_noisy.png` – r = 5.277, rms 0.737 | Pass |
| 13 | C clears | grid gray, circle gone | `P2_07_cleared.png` | Pass |
| 14 | Best-fit ellipse (E) | rotated ellipse through 14 selected points | `P2_08_best_fit_ellipse.png` – center (9.5, 9.5), axes 7.29 × 3.67, angle 24.6° (data from 7 × 3.5 at 30°, snapped to the grid) | Pass |
| 15 | G after E on the same points | circle replaces ellipse | `P2_09_circle_on_same_points.png` | Pass |

## 3. Manual checklist to repeat on Windows / Visual Studio

- [ ] Clean build of the solution (Win32, Debug and Release) without errors
- [ ] Problem 1: drag, release, drag again; resize the window while a result is shown
- [ ] Problem 2: select / deselect, G, E, C, ESC
- [ ] Both `.exe` start from `bin\<Configuration>\` (glut32.dll copied by the post-build step)

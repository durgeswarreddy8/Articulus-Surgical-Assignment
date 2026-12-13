# Algorithm Explanation

## 0. Shared foundation

**Grid.** 20 × 20 = 400 points. A point `(col,row)` lives at *grid coordinates* `(col,row)`; neighbours are exactly 1.0 apart (`GridModel`). The model stores only the selected/unselected flag per point.

**Two logical spaces.** `GridMapper` maps between canvas pixels and grid units:

```
spacing  = 0.8 * min(width,height) / 19          (10 % margin on every side)
origin   = ((width - 19*spacing)/2, (height - 19*spacing)/2)   (grid centred)
canvas   = origin + grid * spacing        grid = (canvas - origin) / spacing
```

The mapper is recomputed from the current window size before every draw and every event, so resizing works. The user's circle (center, radius) is stored in grid space as `double`; it becomes pixels only inside `drawGridCircle()`. The center is the exact mouse position converted to grid space – never snapped.

**Picking.** A click is converted to grid space; the nearest lattice point is found by rounding both coordinates (O(1), because the lattice is regular) and accepted only if it is within 0.4 grid units.

## 1. Problem 1 – circle rasterization

### 1.1 Radius
`r = sqrt((x−cx)² + (y−cy)²)` computed in grid space in floating point on every motion event.

### 1.2 What does "nearest grid points of a circle" mean?
For a lattice point `p` with center distance `d`, the radial error is `e = |d − r|`. Thresholding `e ≤ ε` alone is a poor definition: ε too small leaves gaps, ε large gives a thick band with unpredictable point count. The goal is the digital analogue of the circle: **one point per step along the circle, no gaps, no doubles**, and each selected point as close to the circle as the lattice allows.

### 1.3 Method (sweeps at ±45°)
Split the circle at the diagonals.

* **Flat parts** (`|x−cx| ≤ r/√2`): every grid column `x = i` crosses the circle in two places, `y = cy ± √(r²−(i−cx)²)`. In each column, take the lattice neighbour of the crossing (one of the two integers around it) with the smaller radial error.
* **Steep parts** (`|y−cy| ≤ r/√2`): the same with the roles of rows and columns exchanged.

Candidate points are kept if `e ≤ 0.5` (half a grid step). Why 0.5: the distance function is 1-Lipschitz, so if the circle crosses a column at `y*` the lattice point at most 0.5 above/below has `e ≤ 0.5`. Candidates with `e > 0.5` appear only when the circle leaves the grid, and are dropped – so circles partly outside the canvas work.

Because every sweep advances by one lattice step along the axis in which the circle moves fastest, consecutive selected points are 8-connected, and the point count is proportional to the circumference (≈ 4·√2·r) rather than the area. Tiny circles (diameter below ~1.4) may not be crossed by any line within their sectors; for those, a plain `e ≤ 0.5` threshold over the 400 points is used as fallback.

**Complexity:** O(columns + rows) = O(40) lattice checks (O(400) only in the tiny-circle fallback).

### 1.4 Inner and outer circles
The assignment does not give a formula; the interpretation used is:

```
r_inner = min over selected points of distance(point, original center)
r_outer = max over selected points of distance(point, original center)
```

Both circles use the **original center**; together they form the thinnest annulus around that center containing all highlighted points. An empty selection (radius 0, or no point close enough) yields no inner/outer circle (`hasBounds = false`) and nothing is drawn.

### 1.5 Reset
Mouse-down clears all selected flags, the result and the radius, then stores the new center.

## 2. Problem 2 – best-fit circle

### 2.1 Selection
Clicking a point toggles its flag (blue ⇄ gray). `G` passes the grid-space positions of the selected points to `CircleFitter`; `C` resets the model and removes the displayed shape.

### 2.2 Algebraic least squares
A circle `(x−a)² + (y−b)² = r²` is rewritten as

```
x² + y² + A x + B y + C = 0,   a = −A/2,  b = −B/2,  r² = (A²+B²)/4 − C
```

For each point the residual is `zᵢ + A xᵢ + B yᵢ + C` with `zᵢ = xᵢ² + yᵢ²`. Minimising the sum of squared residuals is **linear** in (A,B,C). Setting the derivatives to zero gives the normal equations

```
| Σx²  Σxy  Σx |   |A|     | −Σxz |
| Σxy  Σy²  Σy | · |B|  =  | −Σyz |
| Σx   Σy   n  |   |C|     | −Σz  |
```

The sums are accumulated in one pass (O(n)); the 3×3 system is solved by Gaussian elimination with **partial pivoting** (`LinearSolver`). A pivot below `1e-10 × max|entry|` means the matrix is singular – exactly the case of collinear points – and is reported as such.

**Conditioning.** The matrix contains 4th powers of the coordinates, so the data is first moved to its centroid and divided by its RMS spread; the result is transformed back afterwards.

### 2.3 Geometric refinement
Algebraic least squares minimises a quantity that is not the geometric distance and is biased for short arcs (it prefers smaller circles). Starting from the algebraic result, a few **Gauss-Newton** iterations minimise `Σ(dᵢ − r)²` with `dᵢ = |pᵢ − center|`. The Jacobian row is `(−(x−a)/d, −(y−b)/d, −1)`; each step solves a 3×3 system with the same solver. The refined circle is accepted only if it is valid and its RMS error is not worse.

### 2.4 Invalid input handling

| Situation | Result |
|---|---|
| 0, 1 or 2 distinct points | `TooFewPoints` – message, nothing drawn |
| duplicate points | removed before counting (the grid cannot produce them, the module is still safe) |
| 3 or more collinear points | singular normal matrix → `Collinear` |
| nearly collinear points | `r > 10⁶ ×` data spread → `Collinear` |
| `r² ≤ 0`, NaN or infinity anywhere | `Unstable` |

## 3. Extra credit – best-fit ellipse (key `E`)

Conic `A x² + B xy + C y² + D x + E y + F = 0`. Plain least squares on the conic can return a hyperbola or parabola. **Fitzgibbon–Pilu–Fisher** minimise the algebraic error under the constraint `4AC − B² = 1`, which only ellipses satisfy. In the numerically stable form of **Halir–Flusser**, with quadratic part `D₁ = [x², xy, y²]` and linear part `D₂ = [x, y, 1]`:

```
S₁ = D₁ᵀD₁,  S₂ = D₁ᵀD₂,  S₃ = D₂ᵀD₂
T  = −S₃⁻¹ S₂ᵀ              (linear coefficients a₂ = T a₁)
M  = C₁⁻¹ (S₁ + S₂ T)       (C₁ = constraint matrix)
M a₁ = λ a₁                 →  3×3 eigenproblem
```

The eigenvalues are the roots of the characteristic cubic (closed form, then two Newton steps); each eigenvector is the cross product of two rows of `M − λI`. Exactly one eigenvector satisfies `4a₁₀a₁₂ − a₁₁² > 0`; it is the ellipse. The conic is then converted to geometry: center from `[2A B; B 2C]·c = −[D E]`, axes from the eigenvalues of `[[A, B/2],[B/2, C]]` and the value of the conic at the center, rotation `θ = ½·atan2(B, A−C)` (direction of the shorter axis; the angle is corrected so it describes the major axis). Needs ≥ 5 distinct non-collinear points; fewer → `TooFewPoints`, collinear (singular `S₃`) → `Collinear`. Drawing uses 144 line segments of the parametric ellipse rotated by the angle.

## 4. Complexity summary

| Operation | Cost |
|---|---|
| draw grid | O(400) |
| pick point | O(1) |
| rasterize circle | O(cols + rows) (+O(400) tiny-circle fallback) |
| inner/outer radii | O(k), k = selected points |
| circle fit | O(n) sums + O(1) 3×3 solve + O(25·n) refinement |
| ellipse fit | O(n) sums + O(1) 3×3 algebra |
| draw circle / ellipse | O(72) (starter `drawCircle`) / O(144) |

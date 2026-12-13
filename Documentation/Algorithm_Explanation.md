# Algorithm & Architecture Explanation

## 1. Separation of Logical Grid Space and Canvas Space

Both mandatory problems and the extra-credit task separate **canvas pixel space** $[0, W] \times [0, H]$ from **logical grid space** $[0, 19] \times [0, 19]$ via `CoordinateMapper` and `GridModel`:

- **`GridModel`** stores 400 logical points `(col, row)` for `col, row ∈ {0, ..., 19}` along with each point's boolean selection state. It has zero dependency on pixels, OpenGL, or GLUT.
- **`CoordinateMapper`** maps uniformly between logical grid space and canvas pixel space:
  $$\text{spacing} = \frac{\min(W, H) - 2 \cdot \text{margin}}{19}, \qquad \text{origin}_x = \frac{W - 19 \cdot \text{spacing}}{2}, \qquad \text{origin}_y = \frac{H - 19 \cdot \text{spacing}}{2}$$
  Using identical horizontal and vertical spacing ensures isotropic scaling: circles in canvas pixel space map to exact circles in logical grid space, and ellipse orientation angles remain invariant under window resizing.

### Canvas Framework Extensions
The starter `Canvas` class registered `glutMouseFunc` and `glutKeyboardFunc`, but lacked mouse-drag forwarding. We extended `Canvas` (`Common/Canvas.h`, `Common/Canvas.cpp`) with:
- `virtual void onMouseMotion(int x, int y)` wired to `glutMotionFunc`.
- Sub-pixel floating-point `drawCircleF` and `drawEllipseF` with explicit `glLineWidth` control (restoring `kDefaultLineWidth = 1.3f` after each call).
- `drawText` using `glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, ...)` for non-intrusive status feedback.

---

## 2. Problem 1 – Circle Rasterization (`CircleRasterizer`)

### Exact Center Preservation & Radius Calculation
On `GLUT_DOWN`, the mouse pixel position $(x_1, y_1)$ is converted to floating-point grid coordinates $(c_x, c_y)$ without snapping to any integer grid point. During `onMouseMotion`, the current cursor $(x_2, y_2)$ is mapped to $(p_x, p_y)$ and the floating-point radius is computed via Euclidean distance:
$$r = \sqrt{(p_x - c_x)^2 + (p_y - c_y)^2}$$

### Nearest-Point Selection Strategy (Dual-Axis Grid-Intersection)
A classic midpoint/Bresenham rasterizer assumes integer center and integer radius. To rasterize an **arbitrary continuous circle** $(c_x, c_y, r)$ on the discrete grid $\mathbb{Z}^2 \cap [0, 19]^2$ without 45° gaps or thick double-bands, `CircleRasterizer::rasterize` sweeps both grid axes:

1. **Row Sweep:** For each integer row $j \in [\max(0, \lceil c_y - r \rceil), \min(19, \lfloor c_y + r \rfloor)]$, solve $(x - c_x)^2 + (j - c_y)^2 = r^2$ for the real intersections $x^* = c_x \pm \sqrt{r^2 - (j - c_y)^2}$, and select the nearest integer column $i = \operatorname{llround}(x^*)$ if $i \in [0, 19]$.
2. **Column Sweep:** For each integer column $i \in [\max(0, \lceil c_x - r \rceil), \min(19, \lfloor c_x + r \rfloor)]$, solve $(i - c_x)^2 + (y - c_y)^2 = r^2$ for $y^* = c_y \pm \sqrt{r^2 - (i - c_x)^2}$, and select the nearest integer row $j = \operatorname{llround}(y^*)$ if $j \in [0, 19]$.

**Radial Error Guarantee:** Suppose $(i, j)$ was selected from row $j$ at intersection $(x^*, j)$. By the triangle inequality:
$$|\|(i, j) - c\| - r| = |\|(i, j) - c\| - \|(x^*, j) - c\|| \le \|(i, j) - (x^*, j)\| = |i - x^*| \le 0.5$$
The same bound holds symmetrically for column sweeps. Thus every selected grid point is guaranteed to lie within $0.5$ grid units radially of the true circumference, while forming a connected, single-point-thin boundary across all 8 octants.

**Complexity:** $O(\text{rows} + \text{cols}) = O(40)$ intersection evaluations + $O(400)$ index scan to collect the deduplicated marked set.

### Inner and Outer Circles
Let $S$ be the set of selected grid points. When $S \neq \emptyset$:
$$r_{\text{inner}} = \min_{p \in S} \|p - c\|, \qquad r_{\text{outer}} = \max_{p \in S} \|p - c\|$$
Both circles share the user's exact center $c = (c_x, c_y)$. If $S = \emptyset$ (zero-radius click or circle completely outside the grid), inner/outer circle rendering is safely skipped.

---

## 3. Problem 2 – Best-Fit Circle (`CircleFitter`)

### Point Selection
Left-clicking maps $(x, y)$ to logical grid space and calls `GridModel::findNearestPointIndex(gridPos, 0.42)`. A threshold of `0.42` grid units (just under half the unit grid spacing) ensures clicks near a dot toggle it reliably while clicks in empty gaps between dots are ignored.

### Two-Stage Circle Fitting: Centered Algebraic Init + Geometric LM Refinement
1. **Deduplication & Degeneracy Validation:**
   - Coincident points within $10^{-9}$ are deduplicated.
   - Fewer than 3 unique points are rejected cleanly.
   - Coordinates are centered at the centroid $(\bar{x}, \bar{y})$: $u_k = x_k - \bar{x},\; v_k = y_k - \bar{y}$.
   - From the $2 \times 2$ covariance scatter terms $S_{uu} = \sum u_k^2$, $S_{vv} = \sum v_k^2$, $S_{uv} = \sum u_k v_k$, we check $\operatorname{trace} = S_{uu} + S_{vv} > 10^{-12}$ and $\det = S_{uu} S_{vv} - S_{uv}^2 > 10^{-8} \cdot \operatorname{trace}^2$. This detects collinear and near-collinear configurations before matrix inversion.

2. **Centroid-Normalized Algebraic Least Squares (Kåsa):**
   Minimizing $\sum (u_k^2 + v_k^2 + A' u_k + B' v_k + C')^2$ with $\sum u_k = \sum v_k = 0$ yields $C' = -(S_{uu} + S_{vv})/n$ and a well-conditioned $2 \times 2$ normal system:
   $$\begin{pmatrix} S_{uu} & S_{uv} \\ S_{uv} & S_{vv} \end{pmatrix} \begin{pmatrix} u_c \\ v_c \end{pmatrix} = \frac{1}{2} \begin{pmatrix} S_{uuu} + S_{uvv} \\ S_{vvv} + S_{uuv} \end{pmatrix}$$
   solved via partial-pivoting Gaussian elimination (`GeometryUtils::solveLinearSystem`), giving initial radius $r = \sqrt{u_c^2 + v_c^2 + (S_{uu} + S_{vv})/n}$ and center $(\bar{x} + u_c, \bar{y} + v_c)$.

3. **Levenberg–Marquardt Geometric Refinement (for $n > 3$):**
   Algebraic fitting is exact for $n = 3$, whereas for $n > 3$ points along partial arcs it slightly underestimates radius. We refine $(c_x, c_y, r)$ by minimizing true orthogonal Euclidean residuals:
   $$J(c_x, c_y, r) = \frac{1}{2} \sum_{k=1}^{n} \left(\sqrt{(x_k - c_x)^2 + (y_k - c_y)^2} - r\right)^2$$
   using damped Gauss–Newton (Levenberg–Marquardt) steps solved via `GeometryUtils::solveLinearSystem`.

**Complexity:** $O(n)$ moment accumulation + $O(1)$ per $3 \times 3$ LM step.

---

## 4. Extra Credit – Best-Fit Ellipse (`EllipseFitter`)

`EllipseFitter` implements the numerically stable **Halíř & Flusser (1998)** block-eliminated Direct Least-Squares Ellipse Fit for the conic $a x^2 + b x y + c y^2 + d x + e y + f = 0$ subject to the ellipse constraint $4ac - b^2 > 0$:

1. **Validation & Normalization:**
   Requires at least 5 distinct non-collinear points (since a general conic has 5 degrees of freedom). Points are translated to centroid $(\bar{x}, \bar{y})$ and scaled by RMS spread $s = \sqrt{(S_{xx} + S_{yy})/n}$ so all design matrix entries are $O(1)$.
2. **Block Schur Complement Reduction:**
   Partitioning the design matrix into quadratic $D_1 = [u^2, uv, v^2]$ and linear $D_2 = [u, v, 1]$ columns produces $3 \times 3$ scatter blocks $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$. Eliminating $\mathbf{a}_2 = [d, e, f]^T = -S_3^{-1} S_2^T \mathbf{a}_1$ via `solveLinearSystem` reduces the constrained problem to a $3 \times 3$ symmetric scatter matrix:
   $$M = S_1 - S_2 S_3^{-1} S_2^T$$
3. **Constrained Generalized Eigensolve via $3 \times 3$ Jacobi:**
   Using our in-house `GeometryUtils::jacobiEigenSymmetric3x3`:
   - If the smallest eigenvalue of $M$ is near zero ($e_0 \le 10^{-11} e_2$), we check whether its nullspace vector satisfies $4 a c - b^2 > 10^{-10}$ (exact noise-free ellipse) or $\le 10^{-10}$ (degenerate non-elliptical conic such as two parallel lines, which is rejected).
   - Otherwise, forming $K = M^{1/2} C_1^{-1} M^{1/2}$ (where $C_1 = \begin{pmatrix} 0 & 0 & 2 \\ 0 & -1 & 0 \\ 2 & 0 & 0 \end{pmatrix}$) yields a $3 \times 3$ symmetric matrix whose unique positive eigenvalue's eigenvector $\mathbf{w}$ maps directly to $\mathbf{a}_1 = M^{-1/2}\mathbf{w}$.
4. **Parameter Extraction:**
   Center $(u_c, v_c)$, semi-axes $(r_a, r_b)$, and rotation angle $\theta = \frac{1}{2}\operatorname{atan2}(-b, c - a)$ are extracted in normalized space and scaled/translated back to grid space, with strict positivity and finiteness checks.

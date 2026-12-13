(() => {
  const ROWS = 20;
  const COLS = 20;
  const CANVAS_SIZE = 600;
  const MARGIN = 48;
  const SPACING = (CANVAS_SIZE - 2 * MARGIN) / (COLS - 1);
  const ORIGIN_X = MARGIN;
  const ORIGIN_Y = MARGIN;
  const POINT_RADIUS = 5;
  const CLICK_THRESHOLD_GRID = 0.42;

  const canvas = document.getElementById("gridCanvas");
  const ctx = canvas.getContext("2d");
  const statusBanner = document.getElementById("statusBanner");
  const modeTitle = document.getElementById("modeTitle");
  const modeDesc = document.getElementById("modeDesc");
  const algoSummary = document.getElementById("algoSummary");
  const metricsList = document.getElementById("metricsList");
  const btnActionPrimary = document.getElementById("btnActionPrimary");
  const btnReset = document.getElementById("btnReset");
  const presetsBlock = document.getElementById("presetsBlock");
  const presetButtons = document.getElementById("presetButtons");
  const tabs = Array.from(document.querySelectorAll(".tab"));

  const state = {
    mode: "problem1",
    selected: new Array(ROWS * COLS).fill(false),
    isDragging: false,
    userCircle: null,
    rasterResult: null,
    fittedCircle: null,
    fittedEllipse: null,
    statusError: false,
  };

  function gridToCanvas(gx, gy) {
    return { x: ORIGIN_X + gx * SPACING, y: ORIGIN_Y + gy * SPACING };
  }

  function canvasToGrid(cx, cy) {
    return { x: (cx - ORIGIN_X) / SPACING, y: (cy - ORIGIN_Y) / SPACING };
  }

  function dist(a, b) {
    return Math.hypot(a.x - b.x, a.y - b.y);
  }

  function idxOf(row, col) {
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return -1;
    return row * COLS + col;
  }

  function getPointerCanvasPos(evt) {
    const rect = canvas.getBoundingClientRect();
    const scaleX = canvas.width / rect.width;
    const scaleY = canvas.height / rect.height;
    return {
      x: (evt.clientX - rect.left) * scaleX,
      y: (evt.clientY - rect.top) * scaleY,
    };
  }

  function selectedGridPoints() {
    const pts = [];
    for (let r = 0; r < ROWS; r++) {
      for (let c = 0; c < COLS; c++) {
        if (state.selected[r * COLS + c]) {
          pts.push({ x: c, y: r });
        }
      }
    }
    return pts;
  }

  function findNearestPointIndex(gp, maxDist) {
    let bestIdx = -1;
    let bestDistSq = maxDist * maxDist;
    for (let r = 0; r < ROWS; r++) {
      for (let c = 0; c < COLS; c++) {
        const dx = gp.x - c;
        const dy = gp.y - r;
        const dSq = dx * dx + dy * dy;
        if (dSq <= bestDistSq) {
          bestDistSq = dSq;
          bestIdx = r * COLS + c;
        }
      }
    }
    return bestIdx;
  }

  // --- Shared Linear Algebra Helpers (mirrors Common/GeometryUtils.cpp) ---
  function solveLinearSystem(matrixIn, rhsIn, pivotEps = 1e-12) {
    const n = rhsIn.length;
    const A = matrixIn.map((row) => row.slice());
    const b = rhsIn.slice();

    let maxNorm = 0;
    for (let r = 0; r < n; r++) {
      for (let c = 0; c < n; c++) {
        maxNorm = Math.max(maxNorm, Math.abs(A[r][c]));
      }
    }
    if (maxNorm === 0) return null;
    const absEps = maxNorm * pivotEps;

    for (let col = 0; col < n; col++) {
      let pivotRow = col;
      let bestPivot = Math.abs(A[col][col]);
      for (let row = col + 1; row < n; row++) {
        const cand = Math.abs(A[row][col]);
        if (cand > bestPivot) {
          bestPivot = cand;
          pivotRow = row;
        }
      }
      if (bestPivot <= absEps) return null;
      if (pivotRow !== col) {
        [A[col], A[pivotRow]] = [A[pivotRow], A[col]];
        [b[col], b[pivotRow]] = [b[pivotRow], b[col]];
      }
      const invPivot = 1 / A[col][col];
      for (let row = col + 1; row < n; row++) {
        const factor = A[row][col] * invPivot;
        if (factor === 0) continue;
        A[row][col] = 0;
        for (let k = col + 1; k < n; k++) {
          A[row][k] -= factor * A[col][k];
        }
        b[row] -= factor * b[col];
      }
    }

    const x = new Array(n).fill(0);
    for (let i = n - 1; i >= 0; i--) {
      let sum = b[i];
      for (let k = i + 1; k < n; k++) sum -= A[i][k] * x[k];
      const val = sum / A[i][i];
      if (!Number.isFinite(val)) return null;
      x[i] = val;
    }
    return x;
  }

  function jacobiEigenSymmetric3x3(mat) {
    const A = mat.map((r) => r.slice());
    A[0][1] = A[1][0] = 0.5 * (A[0][1] + A[1][0]);
    A[0][2] = A[2][0] = 0.5 * (A[0][2] + A[2][0]);
    A[1][2] = A[2][1] = 0.5 * (A[1][2] + A[2][1]);

    const V = [
      [1, 0, 0],
      [0, 1, 0],
      [0, 0, 1],
    ];
    const diagScale = Math.abs(A[0][0]) + Math.abs(A[1][1]) + Math.abs(A[2][2]);
    const tol = 1e-15 * Math.max(diagScale, 1);

    for (let sweep = 0; sweep < 50; sweep++) {
      let p = 0;
      let q = 1;
      let maxOff = Math.abs(A[0][1]);
      if (Math.abs(A[0][2]) > maxOff) {
        p = 0;
        q = 2;
        maxOff = Math.abs(A[0][2]);
      }
      if (Math.abs(A[1][2]) > maxOff) {
        p = 1;
        q = 2;
        maxOff = Math.abs(A[1][2]);
      }
      if (maxOff <= tol) break;

      const app = A[p][p];
      const aqq = A[q][q];
      const apq = A[p][q];
      const tau = (aqq - app) / (2 * apq);
      const t = tau >= 0
        ? 1 / (tau + Math.sqrt(1 + tau * tau))
        : -1 / (-tau + Math.sqrt(1 + tau * tau));
      const c = 1 / Math.sqrt(1 + t * t);
      const s = t * c;

      A[p][p] = app - t * apq;
      A[q][q] = aqq + t * apq;
      A[p][q] = 0;
      A[q][p] = 0;

      for (let r = 0; r < 3; r++) {
        if (r !== p && r !== q) {
          const arp = A[r][p];
          const arq = A[r][q];
          A[r][p] = A[p][r] = c * arp - s * arq;
          A[r][q] = A[q][r] = s * arp + c * arq;
        }
        const vrp = V[r][p];
        const vrq = V[r][q];
        V[r][p] = c * vrp - s * vrq;
        V[r][q] = s * vrp + c * vrq;
      }
    }

    const evals = [A[0][0], A[1][1], A[2][2]];
    for (let i = 0; i < 2; i++) {
      let minIdx = i;
      for (let j = i + 1; j < 3; j++) {
        if (evals[j] < evals[minIdx]) minIdx = j;
      }
      if (minIdx !== i) {
        [evals[i], evals[minIdx]] = [evals[minIdx], evals[i]];
        for (let r = 0; r < 3; r++) {
          [V[r][i], V[r][minIdx]] = [V[r][minIdx], V[r][i]];
        }
      }
    }
    return { eigenvalues: evals, eigenvectors: V };
  }

  // --- Problem 1: Dual-Axis Grid-Intersection Rasterizer ---
  function rasterizeCircle(circle) {
    if (!circle || circle.radius <= 1e-6) {
      return { selectedIndices: [], innerRadius: 0, outerRadius: 0, hasSelection: false };
    }
    const { x: cx, y: cy } = circle.center;
    const r = circle.radius;
    const rSq = r * r;
    const marked = new Array(ROWS * COLS).fill(false);

    const mark = (row, col) => {
      const idx = idxOf(row, col);
      if (idx >= 0) marked[idx] = true;
    };

    const rowMin = Math.max(0, Math.ceil(cy - r));
    const rowMax = Math.min(ROWS - 1, Math.floor(cy + r));
    for (let row = rowMin; row <= rowMax; row++) {
      const dy = row - cy;
      const dx = Math.sqrt(Math.max(0, rSq - dy * dy));
      mark(row, Math.round(cx + dx));
      mark(row, Math.round(cx - dx));
    }

    const colMin = Math.max(0, Math.ceil(cx - r));
    const colMax = Math.min(COLS - 1, Math.floor(cx + r));
    for (let col = colMin; col <= colMax; col++) {
      const dx = col - cx;
      const dy = Math.sqrt(Math.max(0, rSq - dx * dx));
      mark(Math.round(cy + dy), col);
      mark(Math.round(cy - dy), col);
    }

    const selectedIndices = [];
    let minDist = Infinity;
    let maxDist = 0;
    let maxRadialError = 0;

    for (let i = 0; i < marked.length; i++) {
      if (!marked[i]) continue;
      selectedIndices.push(i);
      const col = i % COLS;
      const row = Math.floor(i / COLS);
      const d = Math.hypot(col - cx, row - cy);
      minDist = Math.min(minDist, d);
      maxDist = Math.max(maxDist, d);
      maxRadialError = Math.max(maxRadialError, Math.abs(d - r));
    }

    return {
      selectedIndices,
      innerRadius: selectedIndices.length ? minDist : 0,
      outerRadius: selectedIndices.length ? maxDist : 0,
      maxRadialError,
      hasSelection: selectedIndices.length > 0,
    };
  }

  // --- Problem 2: Centered Algebraic + Levenberg-Marquardt Circle Fit ---
  function fitCircle(points) {
    if (points.length === 0) return { success: false, message: "No points selected. Click grid points first." };
    if (points.length < 3) return { success: false, message: "Insufficient points (need at least 3 distinct points)." };

    const n = points.length;
    let meanX = 0;
    let meanY = 0;
    for (const p of points) {
      meanX += p.x;
      meanY += p.y;
    }
    meanX /= n;
    meanY /= n;

    let suu = 0, svv = 0, suv = 0, suuu = 0, svvv = 0, suvv = 0, suuv = 0;
    for (const p of points) {
      const u = p.x - meanX;
      const v = p.y - meanY;
      const uu = u * u;
      const vv = v * v;
      suu += uu;
      svv += vv;
      suv += u * v;
      suuu += uu * u;
      svvv += vv * v;
      suvv += u * vv;
      suuv += uu * v;
    }

    const trace = suu + svv;
    const det = suu * svv - suv * suv;
    if (!Number.isFinite(trace) || trace <= 1e-12 || det <= 1e-8 * trace * trace) {
      return { success: false, message: "Points are collinear or degenerate; circle is undefined." };
    }

    const offset = solveLinearSystem(
      [[suu, suv], [suv, svv]],
      [0.5 * (suuu + suvv), 0.5 * (svvv + suuv)]
    );
    if (!offset) return { success: false, message: "Linear system failed for circle fit." };

    const [uc, vc] = offset;
    const rSq = uc * uc + vc * vc + trace / n;
    if (!Number.isFinite(rSq) || rSq <= 1e-12) {
      return { success: false, message: "Degenerate circle fit (non-positive radius)." };
    }

    let cx = meanX + uc;
    let cy = meanY + vc;
    let r = Math.sqrt(rSq);

    const geomCost = (ax, ay, ar) => {
      let s = 0;
      for (const p of points) {
        const e = Math.hypot(p.x - ax, p.y - ay) - ar;
        s += e * e;
      }
      return 0.5 * s;
    };

    let cost = geomCost(cx, cy, r);
    if (points.length > 3) {
      let lambda = 1e-3;
      for (let iter = 0; iter < 30; iter++) {
        const H = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
        const g = [0, 0, 0];
        for (const p of points) {
          const dx = p.x - cx;
          const dy = p.y - cy;
          const d = Math.hypot(dx, dy);
          if (d <= 1e-12) continue;
          const err = d - r;
          const j0 = -dx / d;
          const j1 = -dy / d;
          const j2 = -1;
          H[0][0] += j0 * j0; H[0][1] += j0 * j1; H[0][2] += j0 * j2;
          H[1][1] += j1 * j1; H[1][2] += j1 * j2;
          H[2][2] += j2 * j2;
          g[0] -= j0 * err;
          g[1] -= j1 * err;
          g[2] -= j2 * err;
        }
        H[1][0] = H[0][1];
        H[2][0] = H[0][2];
        H[2][1] = H[1][2];
        for (let k = 0; k < 3; k++) H[k][k] += lambda * Math.max(H[k][k], 1e-6);

        const delta = solveLinearSystem(H, g);
        if (!delta) {
          lambda *= 10;
          continue;
        }
        const nCx = cx + delta[0];
        const nCy = cy + delta[1];
        const nR = r + delta[2];
        if (!Number.isFinite(nCx) || !Number.isFinite(nCy) || !Number.isFinite(nR) || nR <= 1e-6) {
          lambda *= 10;
          continue;
        }
        const nCost = geomCost(nCx, nCy, nR);
        if (nCost < cost) {
          const stepNorm = Math.hypot(delta[0], delta[1], delta[2]);
          cx = nCx;
          cy = nCy;
          r = nR;
          cost = nCost;
          lambda = Math.max(lambda * 0.3, 1e-9);
          if (stepNorm < 1e-10) break;
        } else {
          lambda *= 5;
          if (lambda > 1e8) break;
        }
      }
    }

    return {
      success: true,
      circle: { center: { x: cx, y: cy }, radius: r },
      rmsError: Math.sqrt((2 * cost) / n),
    };
  }

  // --- Extra Credit: Halir-Flusser Direct Ellipse Fit ---
  function mul3x3(A, B) {
    const C = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
    for (let i = 0; i < 3; i++) {
      for (let j = 0; j < 3; j++) {
        C[i][j] = A[i][0] * B[0][j] + A[i][1] * B[1][j] + A[i][2] * B[2][j];
      }
    }
    return C;
  }

  function mul3x3Vec(A, v) {
    return [
      A[0][0] * v[0] + A[0][1] * v[1] + A[0][2] * v[2],
      A[1][0] * v[0] + A[1][1] * v[1] + A[1][2] * v[2],
      A[2][0] * v[0] + A[2][1] * v[1] + A[2][2] * v[2],
    ];
  }

  function pointToEllipseDist(p, ell) {
    const cosPhi = Math.cos(ell.angleRad);
    const sinPhi = Math.sin(ell.angleRad);
    const dx = p.x - ell.center.x;
    const dy = p.y - ell.center.y;
    const px = Math.abs(dx * cosPhi + dy * sinPhi);
    const py = Math.abs(-dx * sinPhi + dy * cosPhi);
    const a = ell.semiMajor;
    const b = ell.semiMinor;

    let t = Math.atan2(a * py, b * px);
    for (let iter = 0; iter < 8; iter++) {
      const ct = Math.cos(t);
      const st = Math.sin(t);
      const f = (a * a - b * b) * ct * st - px * a * st + py * b * ct;
      const df = (a * a - b * b) * (ct * ct - st * st) - px * a * ct - py * b * st;
      if (Math.abs(df) < 1e-14) break;
      const nextT = Math.max(0, Math.min(Math.PI / 2, t - f / df));
      if (Math.abs(nextT - t) < 1e-11) {
        t = nextT;
        break;
      }
      t = nextT;
    }
    return Math.hypot(a * Math.cos(t) - px, b * Math.sin(t) - py);
  }

  function fitEllipse(points) {
    if (points.length === 0) return { success: false, message: "No points selected. Click grid points first." };
    if (points.length < 5) return { success: false, message: "Insufficient points (need at least 5 for an ellipse)." };

    const n = points.length;
    let meanX = 0;
    let meanY = 0;
    for (const p of points) {
      meanX += p.x;
      meanY += p.y;
    }
    meanX /= n;
    meanY /= n;

    let sxx = 0, syy = 0, sxy = 0;
    for (const p of points) {
      const dx = p.x - meanX;
      const dy = p.y - meanY;
      sxx += dx * dx;
      syy += dy * dy;
      sxy += dx * dy;
    }
    const trace = sxx + syy;
    const det2 = sxx * syy - sxy * sxy;
    if (!Number.isFinite(trace) || trace <= 1e-12 || det2 <= 1e-7 * trace * trace) {
      return { success: false, message: "Points are collinear or degenerate; ellipse is undefined." };
    }
    const scale = Math.sqrt(trace / n);

    const S1 = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
    const S2 = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
    const S3 = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];

    for (const p of points) {
      const u = (p.x - meanX) / scale;
      const v = (p.y - meanY) / scale;
      const d1 = [u * u, u * v, v * v];
      const d2 = [u, v, 1];
      for (let i = 0; i < 3; i++) {
        for (let j = 0; j < 3; j++) {
          S1[i][j] += d1[i] * d1[j];
          S2[i][j] += d1[i] * d2[j];
          S3[i][j] += d2[i] * d2[j];
        }
      }
    }

    const T = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
    for (let col = 0; col < 3; col++) {
      const sol = solveLinearSystem(S3, [-S2[col][0], -S2[col][1], -S2[col][2]]);
      if (!sol) return { success: false, message: "Linear scatter block is singular; ellipse is undefined." };
      for (let row = 0; row < 3; row++) T[row][col] = sol[row];
    }

    const S2T = mul3x3(S2, T);
    const M = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
    for (let i = 0; i < 3; i++) {
      for (let j = 0; j < 3; j++) M[i][j] = S1[i][j] + S2T[i][j];
    }

    const { eigenvalues: evalM, eigenvectors: evecM } = jacobiEigenSymmetric3x3(M);
    if (evalM[2] <= 1e-14) return { success: false, message: "Degenerate point distribution." };

    let a1 = null;
    if (evalM[0] <= 1e-11 * evalM[2]) {
      const v0 = [evecM[0][0], evecM[1][0], evecM[2][0]];
      if (4 * v0[0] * v0[2] - v0[1] * v0[1] > 1e-10) {
        a1 = v0;
      } else {
        return { success: false, message: "Points lie on a degenerate or non-elliptical conic." };
      }
    }

    if (!a1) {
      const floorEig = 1e-10 * evalM[2];
      const Vsqrt = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
      const VinvSqrt = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
      const evecMT = [[0, 0, 0], [0, 0, 0], [0, 0, 0]];
      for (let i = 0; i < 3; i++) {
        for (let k = 0; k < 3; k++) {
          const ek = Math.max(evalM[k], floorEig);
          Vsqrt[i][k] = evecM[i][k] * Math.sqrt(ek);
          VinvSqrt[i][k] = evecM[i][k] / Math.sqrt(ek);
          evecMT[i][k] = evecM[k][i];
        }
      }
      const Msqrt = mul3x3(Vsqrt, evecMT);
      const MinvSqrt = mul3x3(VinvSqrt, evecMT);
      const C1Inv = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]];
      const K = mul3x3(Msqrt, mul3x3(C1Inv, Msqrt));
      const { eigenvalues: evalK, eigenvectors: evecK } = jacobiEigenSymmetric3x3(K);
      if (evalK[2] <= 0) return { success: false, message: "No valid ellipse constraint eigenvector found." };
      a1 = mul3x3Vec(MinvSqrt, [evecK[0][2], evecK[1][2], evecK[2][2]]);
    }

    const a2 = mul3x3Vec(T, a1);
    let [a, b, c] = a1;
    let [d, e, f] = a2;
    if (a < 0) {
      a = -a; b = -b; c = -c; d = -d; e = -e; f = -f;
    }

    const disc = 4 * a * c - b * b;
    if (!Number.isFinite(disc) || disc <= 1e-10 || a <= 0 || c <= 0) {
      return { success: false, message: "Points do not form a bounded ellipse." };
    }
    const uc = (b * e - 2 * c * d) / disc;
    const vc = (b * d - 2 * a * e) / disc;
    const q = -(a * uc * uc + b * uc * vc + c * vc * vc + d * uc + e * vc + f);
    if (!Number.isFinite(q) || q <= 1e-12) {
      return { success: false, message: "Degenerate ellipse fit." };
    }

    const traceQ = a + c;
    const diffDisc = Math.hypot(a - c, b);
    const lambdaMin = 0.5 * (traceQ - diffDisc);
    const lambdaMax = 0.5 * (traceQ + diffDisc);
    if (lambdaMin <= 1e-9 * lambdaMax) {
      return { success: false, message: "Fitted conic is nearly parabolic/unbounded." };
    }

    const semiMajorNorm = Math.sqrt(q / lambdaMin);
    const semiMinorNorm = Math.sqrt(q / lambdaMax);
    if (!Number.isFinite(semiMajorNorm) || semiMajorNorm > 200) {
      return { success: false, message: "Fitted ellipse axes are unbounded." };
    }

    const angleRad = diffDisc <= 1e-12 * traceQ ? 0 : 0.5 * Math.atan2(-b, c - a);
    const ellipse = {
      center: { x: meanX + scale * uc, y: meanY + scale * vc },
      semiMajor: scale * semiMajorNorm,
      semiMinor: scale * semiMinorNorm,
      angleRad,
    };

    let sumSq = 0;
    for (const p of points) {
      const distVal = pointToEllipseDist(p, ellipse);
      sumSq += distVal * distVal;
    }
    return { success: true, ellipse, rmsError: Math.sqrt(sumSq / n) };
  }

  // --- Rendering ---
  function drawCircleGrid(center, radius, color, lineWidth) {
    if (!Number.isFinite(radius) || radius <= 0) return;
    const c = gridToCanvas(center.x, center.y);
    ctx.save();
    ctx.beginPath();
    ctx.arc(c.x, c.y, radius * SPACING, 0, Math.PI * 2);
    ctx.strokeStyle = color;
    ctx.lineWidth = lineWidth;
    ctx.stroke();
    ctx.restore();
  }

  function drawEllipseGrid(ell, color, lineWidth) {
    const c = gridToCanvas(ell.center.x, ell.center.y);
    ctx.save();
    ctx.translate(c.x, c.y);
    ctx.rotate(ell.angleRad);
    ctx.beginPath();
    ctx.ellipse(0, 0, ell.semiMajor * SPACING, ell.semiMinor * SPACING, 0, 0, Math.PI * 2);
    ctx.strokeStyle = color;
    ctx.lineWidth = lineWidth;
    ctx.stroke();
    ctx.restore();
  }

  function render() {
    ctx.fillStyle = "#ffffff";
    ctx.fillRect(0, 0, canvas.width, canvas.height);

    // Draw 20x20 grid points
    for (let r = 0; r < ROWS; r++) {
      for (let c = 0; c < COLS; c++) {
        const pt = gridToCanvas(c, r);
        const isSel = state.selected[r * COLS + c];
        ctx.beginPath();
        ctx.arc(pt.x, pt.y, POINT_RADIUS, 0, Math.PI * 2);
        ctx.fillStyle = isSel ? "#005aeb" : "#8c8c8c";
        ctx.fill();
      }
    }

    if (state.mode === "problem1") {
      if (state.isDragging && state.userCircle && state.userCircle.radius > 1e-4) {
        drawCircleGrid(state.userCircle.center, state.userCircle.radius, "#0046dc", 1.6);
      } else if (state.userCircle && state.rasterResult) {
        drawCircleGrid(state.userCircle.center, state.userCircle.radius, "#0046dc", 3.2);
        if (state.rasterResult.hasSelection) {
          drawCircleGrid(state.userCircle.center, state.rasterResult.innerRadius, "#d71e1e", 1.2);
          drawCircleGrid(state.userCircle.center, state.rasterResult.outerRadius, "#d71e1e", 1.2);
        }
      }
    } else if (state.mode === "problem2" && state.fittedCircle) {
      drawCircleGrid(state.fittedCircle.center, state.fittedCircle.radius, "#d71e1e", 2.4);
    } else if (state.mode === "extracredit" && state.fittedEllipse) {
      drawEllipseGrid(state.fittedEllipse, "#d71e1e", 2.4);
    }
  }

  function setStatus(text, isError = false) {
    statusBanner.textContent = text;
    statusBanner.classList.toggle("error", isError);
  }

  function setMetrics(entries) {
    metricsList.innerHTML = "";
    for (const [k, v] of entries) {
      const dt = document.createElement("dt");
      dt.textContent = k;
      const dd = document.createElement("dd");
      dd.textContent = v;
      metricsList.appendChild(dt);
      metricsList.appendChild(dd);
    }
  }

  function updateUIInfo() {
    if (state.mode === "problem1") {
      modeTitle.textContent = "Problem 1 – Circle Rasterization";
      modeDesc.textContent =
        "Click and drag anywhere to define an un-snapped circle center and radius. On release, nearest grid points turn blue, the original circle draws in thick blue, and concentric inner/outer bounding circles draw in thin red.";
      algoSummary.textContent =
        "Dual-Axis Grid-Intersection Rasterization sweeps intersected horizontal rows and vertical columns, selecting the nearest grid index along each crossing. By the triangle inequality, every selected point satisfies |d - r| <= 0.5 grid units without 45-degree gaps.";
      btnActionPrimary.classList.add("hidden");
      presetsBlock.classList.add("hidden");
    } else if (state.mode === "problem2") {
      modeTitle.textContent = "Problem 2 – Best-Fit Circle";
      modeDesc.textContent =
        "Click grid points to toggle them blue/gray. Press G (or Fit Circle) to compute the best-fit circle, and C to clear.";
      algoSummary.textContent =
        "Centroid-normalized Kasa algebraic least squares computes an initial center and radius via Gaussian elimination, then Levenberg-Marquardt refines (cx, cy, r) to minimize true orthogonal radial residuals.";
      btnActionPrimary.classList.remove("hidden");
      btnActionPrimary.textContent = "Fit Circle (G)";
      presetsBlock.classList.remove("hidden");
      renderPresets([
        { label: "Sample Circle", pts: [[9,3],[13,4],[15,7],[15,11],[13,14],[9,15],[5,14],[3,11],[3,7],[5,4]] },
        { label: "Shallow Arc (3 pts)", pts: [[1,9],[9,11],[18,9]] },
        { label: "Collinear (Invalid)", pts: [[3,9],[7,9],[11,9],[15,9]] },
      ]);
    } else {
      modeTitle.textContent = "Extra Credit – Best-Fit Ellipse";
      modeDesc.textContent =
        "Click grid points to toggle them blue/gray. Press G (or Fit Ellipse) to compute a general rotated 2D ellipse, and C to clear.";
      algoSummary.textContent =
        "Halir-Flusser (1998) block-eliminated Direct Least-Squares Ellipse Fit enforces 4ac - b^2 > 0 via Schur complement reduction and a 3x3 symmetric Jacobi eigensolver on RMS-normalized coordinates.";
      btnActionPrimary.classList.remove("hidden");
      btnActionPrimary.textContent = "Fit Ellipse (G)";
      presetsBlock.classList.remove("hidden");
      renderPresets([
        { label: "Rotated Ellipse", pts: [[4,6],[7,4],[11,4],[15,7],[16,11],[13,14],[9,15],[5,13],[3,9]] },
        { label: "Horizontal Ellipse", pts: [[2,9],[5,6],[9,5],[14,6],[17,9],[14,12],[9,13],[5,12]] },
        { label: "Parallel Lines (Invalid)", pts: [[5,6],[8,6],[11,6],[5,9],[8,9],[11,9]] },
      ]);
    }
    refreshMetrics();
  }

  function renderPresets(list) {
    presetButtons.innerHTML = "";
    for (const item of list) {
      const btn = document.createElement("button");
      btn.className = "preset-btn";
      btn.textContent = item.label;
      btn.addEventListener("click", () => {
        resetAll();
        for (const [col, row] of item.pts) {
          const idx = idxOf(row, col);
          if (idx >= 0) state.selected[idx] = true;
        }
        runFit();
        render();
      });
      presetButtons.appendChild(btn);
    }
  }

  function refreshMetrics() {
    if (state.mode === "problem1") {
      if (state.userCircle && state.rasterResult) {
        setMetrics([
          ["Center (grid)", `(${state.userCircle.center.x.toFixed(2)}, ${state.userCircle.center.y.toFixed(2)})`],
          ["User Radius", `${state.userCircle.radius.toFixed(3)}`],
          ["Selected Points", `${state.rasterResult.selectedIndices.length}`],
          ["Inner Radius", state.rasterResult.hasSelection ? state.rasterResult.innerRadius.toFixed(3) : "-"],
          ["Outer Radius", state.rasterResult.hasSelection ? state.rasterResult.outerRadius.toFixed(3) : "-"],
          ["Max |d - r|", state.rasterResult.hasSelection ? state.rasterResult.maxRadialError.toFixed(4) : "-"],
        ]);
      } else {
        setMetrics([["Status", "Waiting for circle drag"]]);
      }
    } else if (state.mode === "problem2") {
      const count = selectedGridPoints().length;
      if (state.fittedCircle) {
        setMetrics([
          ["Selected Points", `${count}`],
          ["Center (grid)", `(${state.fittedCircle.center.x.toFixed(2)}, ${state.fittedCircle.center.y.toFixed(2)})`],
          ["Radius", `${state.fittedCircle.radius.toFixed(3)}`],
          ["RMS Error", `${state.fittedCircle.rmsError.toFixed(4)}`],
        ]);
      } else {
        setMetrics([["Selected Points", `${count}`], ["Fitted Circle", "-"]]);
      }
    } else {
      const count = selectedGridPoints().length;
      if (state.fittedEllipse) {
        const deg = (state.fittedEllipse.angleRad * 180) / Math.PI;
        setMetrics([
          ["Selected Points", `${count}`],
          ["Center (grid)", `(${state.fittedEllipse.center.x.toFixed(2)}, ${state.fittedEllipse.center.y.toFixed(2)})`],
          ["Semi-Major (a)", `${state.fittedEllipse.semiMajor.toFixed(3)}`],
          ["Semi-Minor (b)", `${state.fittedEllipse.semiMinor.toFixed(3)}`],
          ["Angle", `${deg.toFixed(1)} deg`],
          ["RMS Error", `${state.fittedEllipse.rmsError.toFixed(4)}`],
        ]);
      } else {
        setMetrics([["Selected Points", `${count}`], ["Fitted Ellipse", "-"]]);
      }
    }
  }

  function resetAll() {
    state.selected.fill(false);
    state.isDragging = false;
    state.userCircle = null;
    state.rasterResult = null;
    state.fittedCircle = null;
    state.fittedEllipse = null;
    if (state.mode === "problem1") {
      setStatus("Click and drag anywhere on the 20x20 grid to draw a circle.");
    } else if (state.mode === "problem2") {
      setStatus("Click grid points to toggle, then press G to fit a circle or C to clear.");
    } else {
      setStatus("Click grid points to toggle, then press G to fit an ellipse or C to clear.");
    }
    refreshMetrics();
    render();
  }

  function runFit() {
    const pts = selectedGridPoints();
    if (state.mode === "problem2") {
      const res = fitCircle(pts);
      if (res.success) {
        state.fittedCircle = { ...res.circle, rmsError: res.rmsError };
        setStatus(`Circle fitted: center=(${res.circle.center.x.toFixed(2)}, ${res.circle.center.y.toFixed(2)}), r=${res.circle.radius.toFixed(2)}, RMS=${res.rmsError.toFixed(3)}`);
      } else {
        state.fittedCircle = null;
        setStatus(res.message, true);
      }
    } else if (state.mode === "extracredit") {
      const res = fitEllipse(pts);
      if (res.success) {
        state.fittedEllipse = { ...res.ellipse, rmsError: res.rmsError };
        const deg = (res.ellipse.angleRad * 180) / Math.PI;
        setStatus(`Ellipse fitted: center=(${res.ellipse.center.x.toFixed(2)}, ${res.ellipse.center.y.toFixed(2)}), a=${res.ellipse.semiMajor.toFixed(2)}, b=${res.ellipse.semiMinor.toFixed(2)}, ang=${deg.toFixed(1)} deg`);
      } else {
        state.fittedEllipse = null;
        setStatus(res.message, true);
      }
    }
    refreshMetrics();
    render();
  }

  // --- Events ---
  canvas.addEventListener("pointerdown", (evt) => {
    canvas.setPointerCapture(evt.pointerId);
    const cPos = getPointerCanvasPos(evt);
    const gPos = canvasToGrid(cPos.x, cPos.y);

    if (state.mode === "problem1") {
      state.selected.fill(false);
      state.rasterResult = null;
      state.userCircle = { center: gPos, radius: 0 };
      state.isDragging = true;
      setStatus("Dragging... release to rasterize circle.");
      render();
    } else {
      const idx = findNearestPointIndex(gPos, CLICK_THRESHOLD_GRID);
      if (idx >= 0) {
        state.selected[idx] = !state.selected[idx];
        state.fittedCircle = null;
        state.fittedEllipse = null;
        const count = selectedGridPoints().length;
        setStatus(`Selected ${count} point(s). Press G to fit or C to clear.`);
        refreshMetrics();
        render();
      }
    }
  });

  canvas.addEventListener("pointermove", (evt) => {
    if (state.mode !== "problem1" || !state.isDragging || !state.userCircle) return;
    const cPos = getPointerCanvasPos(evt);
    const gPos = canvasToGrid(cPos.x, cPos.y);
    state.userCircle.radius = dist(state.userCircle.center, gPos);
    setMetrics([
      ["Center (grid)", `(${state.userCircle.center.x.toFixed(2)}, ${state.userCircle.center.y.toFixed(2)})`],
      ["Preview Radius", `${state.userCircle.radius.toFixed(3)}`],
    ]);
    render();
  });

  canvas.addEventListener("pointerup", (evt) => {
    if (state.mode !== "problem1" || !state.isDragging || !state.userCircle) return;
    const cPos = getPointerCanvasPos(evt);
    const gPos = canvasToGrid(cPos.x, cPos.y);
    state.userCircle.radius = dist(state.userCircle.center, gPos);
    state.isDragging = false;

    if (state.userCircle.radius > 1e-4) {
      const res = rasterizeCircle(state.userCircle);
      state.rasterResult = res;
      for (const idx of res.selectedIndices) state.selected[idx] = true;
      if (res.hasSelection) {
        setStatus(`Rasterized ${res.selectedIndices.length} points | r=${state.userCircle.radius.toFixed(2)} | r_in=${res.innerRadius.toFixed(2)} | r_out=${res.outerRadius.toFixed(2)}`);
      } else {
        setStatus(`No grid points intersected (r=${state.userCircle.radius.toFixed(2)}). Drag again.`);
      }
    } else {
      state.userCircle = null;
      state.rasterResult = null;
      setStatus("Click and drag anywhere on the 20x20 grid to draw a circle.");
    }
    refreshMetrics();
    render();
  });

  tabs.forEach((tab) => {
    tab.addEventListener("click", () => {
      tabs.forEach((t) => {
        t.classList.remove("active");
        t.setAttribute("aria-selected", "false");
      });
      tab.classList.add("active");
      tab.setAttribute("aria-selected", "true");
      state.mode = tab.dataset.mode;
      updateUIInfo();
      resetAll();
    });
  });

  btnActionPrimary.addEventListener("click", runFit);
  btnReset.addEventListener("click", resetAll);

  window.addEventListener("keydown", (evt) => {
    if (evt.key === "g" || evt.key === "G") {
      if (state.mode !== "problem1") runFit();
    } else if (evt.key === "c" || evt.key === "C") {
      resetAll();
    }
  });

  updateUIInfo();
  resetAll();
})();

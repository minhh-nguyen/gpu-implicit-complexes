# PMPP final project: GPU-accelerated implicit complexes

[../AGENTS.md](../AGENTS.md) and the global rules apply, except that agents may write code here on request.

**Goal:** correct, then fast, CUDA adaptive tet-grid refinement (Ju et al., ACM TOG 2024) for the best grade.
Bonus up to 2/3 grade, only if the exam is passed. Supervisor Sebastian Besler; grading may be automatic.
Must run on Lichtenberg GPUs. Required: GPU data structures, proxy construction, GPU-parallel refinement.

## Rules

- Default: teach and review (explain, `file:line`, hints).
- **Write code, including the three TODOs, only when the user asks**, and only the part asked for. A question
  or review request is not a request for code. This overrides "No code writing" and "Never fill TODOs".
- The user must be able to explain every submitted line.
- Never claim correctness or speed without a run. No local GPU: the dev container only compiles.

## Sources (by authority)

1. Comments and signatures in `src/`.
2. [Topic slides](docs/06-Programming_Massively_Parallel_Processors-Final_Project_Topics.md).
3. Paper [PDF](docs/Adaptive%20grid%20generation%20for%20discretizing%20implicit%20complexes.pdf) /
   [Markdown](docs/Adaptive%20grid%20generation%20for%20discretizing%20implicit%20complexes.md). Markdown
   formulas are scrambled: search there, verify in the PDF, read page ranges only. Proxy and tests p5-7,
   Algorithm 1 p7, active components and LREB p7-8, Algorithm 2 p9, Appendices A and B p17.

## Code

| Where                              | What                                                                                                                                                                      |
| ---------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `src/main.cpp:84` `copy_to_device` | **TODO 1**: copy vertices, vdata, tets to the device                                                                                                                      |
| `src/kernel.cu:38` `proxy`         | **TODO 2**: write `refine[t]` (0/1)                                                                                                                                       |
| `src/kernel.cu:74` `split_marked`  | **TODO 3**: split marked tets on the GPU, return number of split edges                                                                                                    |
| `src/main.cpp:41` `make_grid`      | `n^3` cubes, 6 tets each around diagonal `v0-v6`                                                                                                                          |
| `src/main.cpp:115` `run`           | times proxy (10 runs), writes flags, up to 2 split + mark rounds                                                                                                          |
| `src/include/`                     | `complexes.hpp` (`sheets`, `spherecube`; `eval` is host+device), `mesh.hpp` (`Vec3`, `Vec4`, `VertexData`, `TetMesh`, `NUM_FUNCS = 2`), `helpers.hpp` (`make_cuda_array`) |

**Do not modify** `complexes.hpp`, `mesh.hpp`, timing/printing in `run()`, `threshold`. Keep both
`split_marked` instantiations.

Outputs in `src/out/`: `refine_<name>_<n>.bin` (1 byte per tet, tet order); after a split `vertices_*.bin`
(3 doubles) and `tets_*.bin` (4 ints).

## TODO 2: criterion

Implicit arrangement (IA), `n = 3`, `m = 2`; no CSG or material-interface rules.

**Proxy:** per function a cubic Bezier tet with 20 control values `b`:

- 4 vertices: `b = f(p)`
- 12 edge points, the one nearer `p_j` on edge `p_j p_k`: `f(p_j) + (1/3) grad f(p_j) · (p_k - p_j)`
- 4 face centroids: `(1/4) Σ(face's 6 edge values) - (1/6) Σ(its 3 vertex values)`

**Algorithm 1:**

1. Function `i` is active if `min(b_i) <= 0 <= max(b_i)`.
2. Refine if any active function passes the distance test (`m = 1`).
3. Only if both are active: zero-crossing test, i.e. origin in the 2D convex hull of the 20 points
   `(b_1, b_2)` (brute force: paper §7.4).
4. If inside, refine if the distance test (`m = 2`) passes. Otherwise keep.

**Distance test** (Eq. 16, inversion-free): refine if any control point has
`det(v)^2 |r|^2 > threshold^2 det(u)^2`, where `r = w · adj(u) · (b - b_lin)`

- `v` (3×3): columns `p_k - p_1`
- `h` (`m×3`): row = function, column = `f(p_k) - f(p_1)`
- `w = adj(v)^T h^T` (`3×m`), `u = w^T w` (`m×m`); `adj(u) = 1` if `m = 1`
- `b_lin`: linear interpolation of **vertex** values at the control point (vertices never pass)

The paper's sizes for `h` and `w` (`n×m`, `m×m`) are wrong; use the ones above.

**Edge cases to test:** `sheets` has `f1 = z` with a grid plane at `z = 0` (exact zeros: `<=` vs `<` matters);
collinear or zero gradients give `det(u) ≈ 0` (rounding decides); collinear/coincident hull points;
`spherecube` gradient jumps between cube faces and is zero at the sphere centre.

## TODO 3: refinement

The paper's LREB is sequential (priority queue). The parallel GPU version must keep:

- **Conformity:** all tets containing a split edge are split on it, including unmarked ones.
- **One edge per tet per sub-step,** conflicts resolved by a strict total order.
- **Determinism:** many edges have equal length; all sharing tets must break ties identically
  (e.g. sorted global vertex indices).
- **One midpoint vertex per split edge,** `vdata` from `Complex::eval`.
- **Orientation:** children keep the parent's.
- **Host mesh** (`vertices`, `vdata`, `tets`) consistent on return (`mark()` re-copies it). Return 0 only if
  nothing was split, since that stops the loop. Children are re-evaluated, not inheriting flags.

Be ready to explain: edge choice, race freedom, output slot allocation (e.g. prefix sum), difference from
the sequential result.

## Verify before optimizing

- GPU flags equal a simple CPU reference byte for byte, both cases, several `n` (from 4, 8).
- After each split: total volume 8 (domain `[-1,1]^3`), no zero or inverted tet, interior faces in exactly
  2 tets and boundary faces in 1, no duplicate vertices.
- Test harnesses go in separate files.

## Performance

Record proxy Mtets/s from `run()` before and after; one change at a time. Candidates (unproven): early exit
when nothing is active; build only needed control values; less divergence; small per-thread arrays
(`-Xptxas=-v`); `double` cost and memory access (AoS `VertexData`, scattered indices); block size; split
fully on the GPU with few round trips and reallocations. No `float` unless flags stay identical.

## Build and run (`ssh lcluster`)

From `src/` (`run.sh` expects `src/build/`):

```bash
module load cuda/12.9 gcc/13.5
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
sbatch run.sh
```

Logs `project.out`, `project.err`. 5-minute limit; keep the `kurs00108` settings. Grid size argument:
`../build/pmpp_final sheets 16`.

## Open questions (ask, do not assume; record answers with source)

- Grading: correctness, proxy speed, refinement speed, code quality, report or talk?
- Exact comparison of flags and meshes? Then which boundary rules, tolerance, ordering?
- Per round, split every marked tet or only one conflict-free set?
- Deadline and submission format?

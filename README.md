# GPU-accelerated implicit complexes

PMPP final project, group 18. We implement adaptive tetrahedral grid refinement in CUDA, based on
Ju et al., _Adaptive grid generation for discretizing implicit complexes_ (ACM TOG 2024).

The project gives a bonus of up to 2/3 of a grade (only if the exam is passed). Supervisor:
Sebastian Besler. Everything must run on the Lichtenberg cluster.

## The problem in plain words

- An **implicit surface** is the set of points where a function is zero, `f(x, y, z) = 0`. A sphere is
  `f = R - sqrt(x² + y² + z²)`.
- We have **two** such functions at once. We want both surfaces and the curve where they cross.
- Space is cut into **tetrahedra** ("tets"). Where the surfaces are curved, the tets must be smaller.
- So we repeat: decide for every tet whether it is too coarse, then split the ones that are.

One round:

1. **Proxy:** approximate each function inside a tet by a cubic Bezier polynomial, described by 20
   numbers (control values) computed from the values and gradients at the 4 corners.
2. **Zero-crossing test:** can the surface (or the crossing curve) pass through this tet? If not, skip it.
3. **Distance test:** is a flat (linear) approximation further than `0.01` from the polynomial? If yes,
   mark the tet.
4. **Split:** cut a marked tet at the midpoint of its longest edge. Every tet sharing that edge must be cut
   too, otherwise the mesh gets a crack (a "hanging node").

Exact formulas and rules are in [AGENTS.md](AGENTS.md) ("TODO 2" and "TODO 3").

## Tasks

The framework is given. Three parts are ours; all were still open when this was written.

| #   | Task                             | Where                              | Notes                                    |
| --- | -------------------------------- | ---------------------------------- | ---------------------------------------- |
| 1   | Copy the mesh to the GPU         | `copy_to_device` in `src/main.cpp` | Small; needed before anything else runs  |
| 2   | Decide which tets to refine      | `proxy` in `src/kernel.cu`         | Its run time is measured                 |
| 3   | Split the marked tets on the GPU | `split_marked` in `src/kernel.cu`  | Hardest: parallel conflicts between tets |

Suggested order: 1, then a simple CPU reference of task 2 (to compare against), then 2 on the GPU, then 3.

Do not modify `src/include/complexes.hpp`, `src/include/mesh.hpp`, the timing and printing in `run()`, or
the thresholds.

## Folder layout

| Path                        | Content                                                                                        |
| --------------------------- | ---------------------------------------------------------------------------------------------- |
| `src/`                      | Code, `CMakeLists.txt`, SLURM script `run.sh`                                                  |
| `docs/`                     | Topic slides and the paper (PDF is authoritative; formulas in the Markdown version are broken) |
| `.devcontainer/`, `.clangd` | Local editor and compile setup                                                                 |
| `AGENTS.md`                 | Rules and specification for AI assistants; also a compact spec for us                          |

Start reading: the topic slides, then paper pages 5-9 and 17, then `src/main.cpp`.

## Local setup (compile only, no GPU)

The dev container lets you edit with code completion and check that the code compiles. It cannot run it.

1. Install Docker and an editor with dev container support (Zed or VS Code).
2. Open the project folder and choose "open in dev container".

Before the first start:

- **Git identity:** `.devcontainer/git-config.sh` sets a fixed name and email. Change them to yours, or your
  commits will carry someone else's name. Do not commit that change.
- **CPU type:** the `libcudacxx_DIR` path in `devcontainer.json` is for ARM (Apple Silicon). On Intel/AMD,
  replace it with the folder this prints inside the container:

    ```bash
    find /usr/local/cuda/ -name libcudacxx-config.cmake
    ```

To rebuild after changes:

```bash
cmake --build src/build -j
```

## Run on Lichtenberg

`lcluster` below is an SSH alias for the cluster login node; set it up in `~/.ssh/config` with your TU-ID.

Copy the code (from the project folder):

```bash
rsync -avz --exclude=build --exclude=out --exclude=.cache src/ lcluster:/home/kurse/kurs00108/<tu-id>/pmpp_final_project/
```

Then, on the cluster, in that folder:

```bash
module load cuda/12.9 gcc/13.5
```

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build -j
```

```bash
sbatch run.sh
```

The job runs both test cases (`sheets`, `spherecube`) with a 5 minute limit. Logs are in `project.out` and
`project.err`, results in `out/`. Keep the `kurs00108` lines in `run.sh`.

The cluster uses CUDA 12.9 while the container uses 13.5, so always confirm a build on the cluster.

## How we check our results

- GPU flags must equal the CPU reference byte for byte, first on small grids (`n = 4`, `8`).
- After splitting: total volume stays 8, no flat or inverted tets, no hanging nodes, no duplicate vertices.
- Make it correct first, then fast. Measure before and after every optimization.
- Everyone should be able to explain every line we submit.

## Open questions for the supervisor

- What is graded: correctness, speed, code quality, report, presentation?
- Are flags and meshes compared exactly? With which tolerance and output order?
- Per round, must every marked tet be split, or only a conflict-free set?
- Deadline and submission format?

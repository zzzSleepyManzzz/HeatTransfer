# Heat Transfer

[![Build & Test](https://github.com/zzzSleepyManzzz/HeatTransfer/actions/workflows/build.yml/badge.svg)](https://github.com/zzzSleepyManzzz/HeatTransfer/actions/workflows/build.yml)

A C++23 desktop app for steady-state and transient 3D heat conduction in STL parts. Import a part, click its surfaces to set boundary conditions, and solve on a voxel grid with a multigrid-preconditioned conjugate gradient solver.

![Diamond lattice bowl](docs/images/diamond_bowl.png)
<sub>Diamond lattice bowl on a 201 × 201 × 98 grid, solved in 7 iterations and 1.71 s.</sub>

## Features

- **STL import**: binary and ASCII files in millimetres, inches or metres, voxelised with libigl's fast winding number. Parts over 30,000 triangles are decimated to 30,000 with meshoptimizer
- **Surface picking**: triangles are grouped into surfaces at sharp edges. Click or Ctrl+click surfaces to set a fixed temperature, heat flux or convection
- **Steady-state and transient analysis**: transient runs use backward Euler and can be played back one time step at a time
- **Fast solver**: conjugate gradient preconditioned by a geometric multigrid V-cycle, parallelised with OpenMP
- **Results**: 3D temperature and residual views with slice planes and colour maps, convergence plots and a summary panel, updated live while the solver runs on a background thread
- **VTK export**: temperature, residual and the part mask on a structured grid, ready for ParaView

| Surface picking | Convergence |
| :---: | :---: |
| ![Surface picking](docs/images/surface_picking.png) | ![Convergence plot](docs/images/convergence.png) |

## Performance

Test problem: a 40 mm cube with 200³ grid points (8 million), held at 350 K on one face and 250 K on the opposite face, with the other faces insulated. Each solver runs until the largest residual is below 10⁻³. Times include voxelising and setup (4.2 s on one thread). Measured on an Intel Core Ultra 7 255H with GCC 15.2 and `-O3`.

| Solver (one thread) | Iterations | Time | Relative time |
| --- | ---: | ---: | ---: |
| MG-PCG | 8 | 10.8 s | 1× |
| SOR (best ω = 1.981) | 680 | 63.9 s | 5.9× |
| Gauss–Seidel | 33,360 | 2,888 s (48 min) | 267× |

The iteration count stays almost constant as the grid grows, so the time grows linearly with the number of points (all threads):

| Grid points | Iterations | Time |
| --- | ---: | ---: |
| 50³ (125 thousand) | 7 | 0.25 s |
| 100³ (1 million) | 8 | 0.77 s |
| 150³ (3.4 million) | 8 | 2.02 s |
| 200³ (8 million) | 8 | 4.65 s |
| 250³ (15.6 million) | 8 | 8.8 s |
| 300³ (27 million) | 8 | 15.3 s |

## How it works

1. **Import**: the STL reader detects binary or ASCII files, and the importer scales the triangles to metres. Parts over 30,000 triangles are decimated to 30,000 by meshoptimizer, which keeps the 3D view at 60 FPS.
2. **Voxelise**: the grid spacing comes from the number of cells along the part's longest side (200 by default). Grid points inside the part are found with libigl's fast winding number.
3. **Split surfaces**: neighbouring triangles join the same surface unless the angle between them is above the split angle (30° by default). Each surface keeps its own boundary condition.
4. **Discretise**: a vertex-centred finite-volume stencil on the voxel grid, with surface conditions applied to the boundary points.
5. **Solve**: each conjugate gradient iteration applies one multigrid V-cycle as the preconditioner: three red-black SOR sweeps before and after each coarsening, full-weighting restriction, trilinear prolongation and averaged coefficients on the coarse grids. The post-smoothing sweeps run backwards so the preconditioner stays symmetric. Transient runs solve each backward Euler time step the same way.
6. **Display**: the solver runs on a `std::jthread` and the GUI (Dear ImGui, ImPlot and ImPlot3D) shows each update as it arrives.

## Building

Requirements: a C++23 compiler (GCC or Clang), CMake 3.20 or later, Conan 2 and Ninja. On Linux, the file dialog also needs the D-Bus development files (`libdbus-1-dev` on Ubuntu) and xdg-desktop-portal.

```bash
conan install . --profile=./conan_profile --output-folder=build --build=missing -s build_type=Release
cmake --preset release
cmake --build --preset release
```

## Running

```bash
./build/apps/HeatTransferApp/HeatTransferApp
```

1. Pick an example part or import an STL file from the **Setup** panel.
2. Select surfaces on the **Part** tab and set their conditions. The other surfaces share an editable default condition (convection to 300 K).
3. Click **Run**, then look at the results on the **Temperature**, **Residual** and **Convergence** tabs.
4. Use **File › Export results…** to save a `.vtk` file. In ParaView, apply a Threshold filter on `PointMask` (minimum 1) to show only the part.

**Help › Controls** lists the mouse controls. Two headless runners, `HeatTransferSteadyStateRunner` and `HeatTransferTransientRunner`, solve the default part from the command line.

## Testing

```bash
ctest --test-dir build --output-on-failure
```

Unit and integration tests use Catch2. GitHub Actions checks formatting with clang-format, then builds and runs the tests on every push.

## Project structure

| Directory | Contents |
| --- | --- |
| `libs/Core` | Tensors, parameters and boundary condition types |
| `libs/IO` | STL reader and VTK writer |
| `libs/Solver` | Voxeliser, discretisation, smoothers and the multigrid-preconditioned CG solver |
| `libs/SimulationRunner` | Part import, surface splitting, simulation runs and result export |
| `libs/Visualisation` | ImGui panels, 3D views and plots |
| `libs/Orchestration` | Application entry points |
| `apps` | The GUI app and the two headless runners |
| `tests` | Unit and integration tests |
| `assets` | Example parts and fonts |

## License

MIT, see [LICENSE](LICENSE).

Third-party libraries: Eigen, libigl, meshoptimizer, GLFW, glad, Dear ImGui, ImPlot, ImPlot3D, nativefiledialog-extended, Tracy and Catch2. The Noto Sans fonts are under the [SIL Open Font License 1.1](assets/fonts/OFL.txt). All four example parts were made for this project.

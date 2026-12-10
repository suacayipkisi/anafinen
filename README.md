# ANAFINEN

**Analyze Finite Element Engineering**: an open-source 3D finite element analysis engine and visualizer, written in C++23 with an OpenGL 4.6 GUI. *Under active development.*

<!-- Release & Downloads Badges -->
[![GitHub Release](https://img.shields.io/github/v/release/suacayipkisi/anafinen?include_prereleases&style=flat-square&color=blue)](https://github.com/suacayipkisi/anafinen/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/suacayipkisi/anafinen/total?style=flat-square&color=green)](https://github.com/suacayipkisi/anafinen/releases)

[ANAFINEN Website](https://suacayipkisi.github.io/anafinen/)

![anafinen: narrow-body airliner airframe solved with beam elements, stress coloring, bending moment diagram and solver log](docs/images/anafinen-beam-fuselage.png)

*A built-in large structure (a complete 38 m narrow-body airliner airframe on its landing gear: 961 nodes, 2910 beam elements, aluminium 2024-T3 / 7075-T6 and a steel gear) solved with 3D beam elements: real cross-sections colored by displacement magnitude (up to 245 mm at the wing tips; von Mises stress coloring is one click away), the bending moment diagram and end forces of the selected element, and the solver log with the energy check.*

## Video Tutorial

[![ANAFINEN GUI tutorial on YouTube](https://img.youtube.com/vi/JjmFkoa7xvk/maxresdefault.jpg)](https://youtu.be/JjmFkoa7xvk)

*A 3.5-minute walkthrough of the GUI (English subtitles): build a steel portal frame node by node, add supports and loads, solve, read the stress colors and the beam diagrams, pin the beam ends, and solve the built-in football stadium (3312 elements). Recorded on v0.2.1-alpha.*

## Features

- **3D truss solver**: static displacement, axial force and stress under nodal loads and self weight; inclined supports.
- **3D beam / frame solver** (new in v0.2.0-alpha):
  - Euler-Bernoulli and Timoshenko elements (no shear locking), chosen per element.
  - Cross-section library: rectangle, circle, pipe, box, I with fillets; a catalogue of 118 standard profiles (IPE, HEA, HEB, CHS, SHS, RHS, ...).
  - Uniform and self-weight loads, nodal forces and moments, inclined supports, end releases (hinges) by static condensation.
  - Exact displacement and N / V / T / M diagrams along each element; normal, shear and von Mises stresses with a yield check.
- **Solvers:** sparse direct (SuiteSparse CHOLMOD or Eigen LDLT) and an OpenMP block conjugate gradient solver for large models; every solve is checked by an energy balance (external work = 2 × strain energy). The direct solvers detect mechanisms (an unstable or under-supported model) and name the node and the direction that can move or rotate freely, instead of returning a meaningless result.
- **Command line** (new in v0.2.1-alpha): `anafinen-cli` builds, solves and exports the same truss and beam models without the GUI, at a prompt, from a script file or with `-e "..."` (see [Command Line](#command-line)).
- **File formats:** Gmsh MSH, legacy VTK, VTU and ParaView `.pvd`; STEP, IGES and BREP through Gmsh + OpenCASCADE (import and export); HDF5 array store readable from Python / MATLAB.
- **GUI:** Dear ImGui docking interface, instanced rendering of real beam sections with level of detail, picking, model and section editors, diagrams with ImPlot, a Welcome panel with a solved example, seven color themes (Settings > Theme), movable and collapsible viewport legends.
- **Built-in models:** 49 beam / frame models (buildings, bridges, machines, aerospace, hinged structures, and large structures of about 3000 elements: a stadium, an airport terminal, a complete airliner airframe) and a truss library, each tested against the generator.
- **Tests:** closed-form checks (cantilevers, clamped beams, three-hinged frame, published section tables) and file round trips through every format, on GCC and Clang with zero warnings.

**Not available yet:** dynamic analysis of any kind (modal, harmonic, transient). The GUI already offers a "Dynamic Load" analysis type that shows the planned inputs (mode count, mass matrix), but it cannot be run in v0.2.2-alpha; every solve is linear static. Modal analysis is the next step.

## Roadmap

**Focus:** structural dynamics and flutter of small aircraft, UAVs and small satellites, for preliminary design and education.

Dates are estimates; ANAFINEN is a one-person project next to university studies.

| # | Stage | Contents | Estimate |
| --- | --- | --- | --- |
| 1 | Linear statics | Trusses, beams / frames, hinges, section library | ✅ Done (v0.2.x) |
| 2 | 3D solid elements (linear statics) | Tet4 / tet10 and hex8 / hex20 elements, STEP → Gmsh → solve, pressure and body loads, 3D stresses (von Mises, principal), stress recovery, contour plots | Winter 2026–27 |
| 3 | Modal analysis | Element-independent mass matrices (truss, beam, solid), natural frequencies, mode shapes | Spring 2027 |
| 4 | Linear buckling and thermal loads | Buckling loads and modes, thermal loads | Spring 2027 |
| 5 | Frequency response and random vibration | Harmonic response, PSD / random vibration | Early summer 2027 |
| 6 | Nastran interoperability | `.bdf` import / export (incl. solid cards), comparison with MYSTRAN; semi-rigid joints | Summer 2027 |
| 7 | Flutter (strip theory) | Theodorsen strip theory, p-k method, Goland wing | Fall 2027 |
| 8 | 3D aerodynamics | VLM and DLM | no date |
| 9 | State-space export | State-space matrices for control design | no date |
| 10 | Shells and composites | Shells, composite laminates | no date |
| 11 | Heat transfer and nonlinear elasticity | Heat conduction, geometric nonlinearity | no date |
| 12 | CFD |  | Last; no date |

Every stage ends with closed-form or published reference checks in the test suite before it is released.

## 📦 Downloads (v0.2.2-alpha)

Pre-compiled binary releases for Windows and Linux are available under [GitHub Releases](https://github.com/suacayipkisi/anafinen/releases). v0.2.2-alpha contains the truss and the beam / frame solvers (linear static analysis only; dynamic analysis is not available yet), the GUI `anafinen` and the command line `anafinen-cli` in one package.

| Platform | File | Quick Run / Install Command |
| --- | --- | --- |
| **Windows** (10/11 x64 Portable) | [`anafinen-0.2.2-windows-AMD64-alpha.zip`](https://github.com/suacayipkisi/anafinen/releases/download/v0.2.2-alpha/anafinen-0.2.2-windows-AMD64-alpha.zip) | Extract the `.zip` into a folder you can write to (not `Program Files`) and run `anafinen.exe` (GUI) or `anafinen-cli.exe` (command line). The MSVC runtime is included; no Visual C++ Redistributable is needed. |
| **Linux** (Fedora 45, Latest Only, Copr) | `suacayipkisi/anafinen` | `sudo dnf copr enable suacayipkisi/anafinen` then `sudo dnf install anafinen`; updates come with `dnf upgrade` |
| **Linux** (Fedora 45, Latest Only) | [`anafinen-0.2.2-alpha.rpm`](https://github.com/suacayipkisi/anafinen/releases/download/v0.2.2-alpha/anafinen-0.2.2-alpha.rpm) | `sudo dnf install ./anafinen-0.2.2-alpha.rpm` |
| **Linux** (Debian / Ubuntu / DEB-based) | [`anafinen-0.2.2-alpha.deb`](https://github.com/suacayipkisi/anafinen/releases/download/v0.2.2-alpha/anafinen-0.2.2-alpha.deb) | `sudo apt install ./anafinen-0.2.2-alpha.deb` |
| **Linux** (Arch/CachyOS/Arch-based) | [`anafinen-0.2.2_alpha-1-x86_64.pkg.tar.zst`](https://github.com/suacayipkisi/anafinen/releases/download/v0.2.2-alpha/anafinen-0.2.2_alpha-1-x86_64.pkg.tar.zst) | `sudo pacman -U anafinen-0.2.2_alpha-1-x86_64.pkg.tar.zst` (needs `gmsh` or `gmsh-bin` from the AUR) |

Each release lists the SHA-256 checksums of its files (`SHA256SUMS.txt`).

## Command Line

`anafinen-cli` is installed next to the GUI. Commands start with `-`; `-help` lists them and `-help <command>` shows the exact forms. Units are SI, ids are 0-based. A steel cantilever (IPE 300, 2 m) with a 1 kN tip load:

```text
# cantilever.anaf
-new beam
-gravity off
-node add 0 0 0  2 0 0
-element add 0 1 section="IPE 300" material=#0
-support 0 fixed
-load node 1 0 -1000 0
-solve
-results nodes 1
-export cantilever_solved.msh
```

```bash
anafinen-cli cantilever.anaf          # run a script (stops at the first error, exit code 1)
anafinen-cli                          # interactive prompt
anafinen-cli -e "-library list beam"  # single commands
```

The same models can be built from the built-in libraries (`-library load <id>`), imported and exported (`-import`, `-export`), and opened in the GUI. A solved file written by the CLI opens in the GUI with its results.

## References

This is an educational project; the theory follows these books:
- D. L. Logan, *A First Course in the Finite Element Method*, 5th ed.
- K.-J. Bathe, *Finite Element Procedures*, 1996
- G. H. Golub, C. F. Van Loan, *Matrix Computations*, 4th ed.
- S. S. Rao, *Mechanical Vibrations*, 5th ed.
- S. C. Chapra, R. P. Canale, *Numerical Methods for Engineers*, 7th ed.

## AI Assistance

Parts of this project were developed with the help of an AI coding assistant, mainly for:
- **File handling:** the `anaf_io` library (MSH / VTK / VTU / STEP / IGES / BREP import and export, async I/O)
- **GUI:** panels such as the model editor, import / export dialogs and status bar
- **Tests:** the `anaf_io` and truss test suites and the built-in truss library checks

The FEM theory, the solver design and the overall architecture are my own work, based on the books above. All AI-assisted code is reviewed (some of it is still under review), built and tested before it is committed.

## Libraries
- Calculation: Eigen, Spectra, SuiteSparse CHOLMOD
- Visualisation and GUI: OpenGL, GLAD, GLFW, Dear ImGui, ImGuizmo, ImPlot, glm, portable-file-dialogs
- File formats (import/export): Gmsh MSH 1/2.2/4.0/4.1, VTK legacy 2.0-5.1, VTK XML (.vtu), STEP/IGES/BREP (via Gmsh + OpenCASCADE)
- Binary matrix / vector / tensor files: HDF5 (C API; readable by h5py, SciPy, MATLAB)
- Multithreading: OpenMP and threaded SuiteSparse/BLAS backends

# Build (Windows and Linux)

macOS is not supported (no test hardware).

## Windows

- Open cmd or PowerShell; Git must be installed.
- Building from the command line: use the **x64 Native Tools Command Prompt for VS**. Its header must say
  `Environment initialized for: 'x64'`. The "x64_x86 Cross Tools" prompt targets 32-bit and CMake stops
  with a 32-bit compiler error; in that case run `vcvars64.bat` (or open the right prompt) and delete the
  build folder before configuring again.

### Clone This Repo

```cmd
git clone --recursive https://github.com/suacayipkisi/anafinen.git
```

`--recursive` also fetches the submodules (Dear ImGui, ImPlot, ImGuizmo, Spectra, GLFW). For an existing clone run `git submodule update --init --recursive` inside `anafinen`.

### Install vcpkg

```cmd
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

### Install Libraries

Calculation libs:
```cmd
.\vcpkg install eigen3:x64-windows
.\vcpkg install spectra:x64-windows
.\vcpkg install suitesparse:x64-windows
.\vcpkg install hdf5:x64-windows
```

HDF5 is required. vcpkg builds it once into `installed/x64-windows`; the anafinen
build only links it. The packaging script copies every DLL the executables import into the ZIP.

SuiteSparse is optional at configure time. When its headers and libraries are
found, the build uses Eigen's CHOLMOD backend; otherwise it uses Eigen's
built-in sparse LDLT solver.

Windows builds use MSVC with vcpkg; a MinGW (cross-)build is not supported.

GUI and visualization (GLFW is not a vcpkg port here: it is built from the `external/glfw`
submodule with the patch in `external/patches/`, for the integrated title bar):
```cmd
.\vcpkg install freetype:x64-windows
.\vcpkg install glad:x64-windows
.\vcpkg install "imgui[core,docking-experimental,freetype,glfw-binding,opengl3-binding]:x64-windows" --recurse
.\vcpkg install implot:x64-windows
.\vcpkg install imguizmo:x64-windows
.\vcpkg install libpng:x64-windows
.\vcpkg install glm:x64-windows
.\vcpkg install nlohmann-json:x64-windows
```

Mesh engine:  
- vcpkg usually has no working Gmsh; download the SDK instead:  
- https://gmsh.info/bin/Windows/?C=M;O=D  
- As of 2 Sep 2026 the latest is "gmsh-4.15.2-Windows64-sdk.zip". Do not use the git snapshots.  
- Extract the `.zip` anywhere, for example `C:\libs\gmsh-sdk` (the folder must contain `bin`, `include`, `lib` and `share`).
- Leave the SDK as it is. It is built with MinGW, so MSVC cannot link its C++ API; CMake copies the SDK's `include\gmsh.h_cwrap` (the same API over Gmsh's C interface) into the build folder as `gmsh.h` and uses that instead. No renaming inside the SDK is needed, also after an SDK update.
- CMake finds the SDK and vcpkg on its own, on any drive: `GMSH_SDK_DIR` / `VCPKG_ROOT` environment variables, `vcpkg` on `PATH`, then folders such as `<drive>:\libs\gmsh-sdk`, `<drive>:\gmsh-*-Windows64-sdk` and `<drive>:\vcpkg`. The configure log prints what it found (`Gmsh SDK auto-detected: ...`). For any other location set `GMSH_SDK_DIR` (environment variable or `-DGMSH_SDK_DIR=...`).

### Finally Open Visual Studio

- Open the folder as a CMake project and select an **x64** configuration (a 32-bit kit stops at configure time with a message).
- The vcpkg toolchain is detected automatically. Only for an unusual location, open Project -> CMake Settings and set the CMake toolchain file to `<your vcpkg folder>/scripts/buildsystems/vcpkg.cmake`, then press ctrl+s.
- Check that the configure step succeeds.

### Start to Build

- Press Ctrl+Shift+B to build.
- Press F5 to run with the debugger, or Ctrl+F5 to run without it.

## Linux

Build instructions are provided for Fedora, Arch/CachyOS, and Debian/Ubuntu.
When SuiteSparse development files are available, CMake automatically enables
Eigen's CHOLMOD backend; otherwise it falls back to Eigen's built-in sparse
LDLT solver.

Other distributions are not tested; reports of a successful build are welcome.

### Libraries

#### Libraries Fedora

```bash
sudo dnf install -y \
    gcc-c++ \
    cmake \
    ninja-build \
    git \
    eigen3-devel \
    suitesparse-devel \
    mesa-libGL-devel \
    gmsh-devel \
    wayland-devel \
    libxkbcommon-devel \
    libX11-devel \
    libXrandr-devel \
    libXinerama-devel \
    libXcursor-devel \
    libXi-devel \
    libXext-devel \
    spectra-devel \
    libpng-devel \
    zlib-devel \
    json-devel \
    hdf5-devel \
    freetype-devel \
    glm-devel \
    librsvg2-tools \
    ImageMagick \
    zenity
```

#### Libraries Arch-CachyOS
```bash
# Spectra comes from the git submodule (it is not in the official repos); OpenMP is GCC's libgomp (gcc-libs).
sudo pacman -S glibc gcc-libs eigen suitesparse wayland libxkbcommon libx11 libxrandr libxinerama libxcursor libxi libxext mesa cmake ninja git glm libpng zlib nlohmann-json hdf5 freetype2 librsvg zenity

# gmsh comes from the AUR (user-maintained packages): review the PKGBUILD before installing,
# or use the official Gmsh SDK from gmsh.info as on Windows.
paru -S gmsh-bin
```

#### Libraries Debian-Ubuntu
```bash
sudo apt-get update
sudo apt-get install -y cmake ninja-build build-essential pkg-config libeigen3-dev libsuitesparse-dev libpng-dev libwayland-dev libxkbcommon-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev libgmsh-dev libspectra-dev libgl1-mesa-dev libglm-dev zlib1g-dev nlohmann-json3-dev libhdf5-dev libfreetype-dev librsvg2-bin zenity
```

### Clone This Repo

```bash
# at your project folder -> cd ../(your projects location)
git clone https://github.com/suacayipkisi/anafinen.git
```

### Submodules

```bash
# at ../anafinen
git submodule update --init --recursive
```

### Start Build
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

File > Import / Export uses the desktop's own file chooser: install `zenity` (GNOME and most desktops) or `kdialog` (KDE).

### Built-in library generators (optional)
The models under `assets/objects/` are generated from `trussLibrary.cpp` / `beamLibrary.cpp`; never edit them by hand.
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DANAFINEN_BUILD_TOOLS=ON
cmake --build build --target anaf_truss_library_tool anaf_beam_library_tool
./build/tools/anaf_truss_library_tool && ./build/tools/anaf_beam_library_tool
```

## Packaging

- Linux: `./package/package.sh` picks RPM (Fedora), pacman (Arch / CachyOS) or DEB (Debian / Ubuntu) by itself.
- Debian and Arch packages can also be built in clean containers (podman or docker): `package/tools/container-check.sh all package`. The packages land in `build-containers/<distro>/`.
- Windows: `package/package-windows.ps1` builds a Release binary and the portable `.zip` (CPack).

See [package/PACKAGE_BUILD.md](package/PACKAGE_BUILD.md) for details.


## Licensing & Third Party Library and Font Licenses

This project is open-source software licensed under the **GNU General Public License v3.0 (GPLv3)**.

Copyright (c) 2026 Abdurrahman Konuk, professionally known as Ufuk Deniz Konuk. Both names refer to the same person, the sole copyright holder of this project; "Ufuk Deniz Konuk" is used in source headers, packages and releases. See the [LICENSE](LICENSE) and [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) file for details.

### Commercial & Enterprise Licensing

**Using anafinen is free under the GPLv3, including commercial use.** Companies may run it for engineering work, sell services or reports produced with it, and modify it for internal use without publishing their changes. The GPLv3 obligations (providing the source code under the GPLv3) apply only when the program, or software containing it, is **distributed** to others.

A separate commercial license is needed only to **embed anafinen in a proprietary, closed-source product and distribute that product** without the GPLv3 copyleft terms. Such licenses and custom support agreements are available from the copyright holder.

A commercial license covers anafinen's own code only. Third-party components licensed under the GPL are not the copyright holder's to relicense:
- Gmsh (used for CAD meshing)
- the GPL modules of SuiteSparse CHOLMOD (optional solver)

A commercially licensed build either excludes these components, or the licensee obtains their licenses separately. Permissively licensed components (MIT, zlib, MPL-2.0, LGPL with dynamic linking) keep their own notice requirements; see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

For commercial inquiries: `konuki8523@gmail.com`

### Contributing
Contributions are welcome. By submitting a pull request, you agree to our [Contributor License Agreement (CLA)](.github/CLA.md), granting the maintainer the right to re-license contributions under both GPLv3 and commercial terms.

#### Commit messages

Commits follow [Conventional Commits](https://www.conventionalcommits.org/):

```text
<type>(<scope>): <short summary, at most ~72 characters>

<body: what changed and why>

Phase: <development phase, e.g. 3.1>
```

- **type:** `feat` (new feature), `fix` (bug fix), `refactor` (no behavior change), `perf`, `docs`, `test`, `build` (CMake, packaging, dependencies), `chore` (version bumps, cleanup).
- **scope** (optional): `truss`, `beam`, `solver`, `io`, `gui`, `cli`, `bridge`, `numeric`, `package`.
- **Phase** trailer: the development phase the change belongs to; `git log --grep="Phase: 3.1"` lists a phase.

Examples:

```text
feat(numeric): add error definitions and root-finding methods
refactor(truss): move stiffness assembly to assembleStiffness()
docs(readme): aerospace-focused roadmap with estimated dates
```

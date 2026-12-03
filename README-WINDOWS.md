# Building Triangle on Windows x64

Install CMake 3.21 or later, Ninja, and the standalone Microsoft C++ Build
Tools with **Desktop development with C++** and a Windows SDK. Put CMake and
Ninja on `PATH` and run these commands from the repository root in an
**x64 Native Tools Command Prompt** for the Build Tools.

```text
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

For a headless CI job, initialize the same x64 compiler and SDK environment
with the Build Tools' `vcvars64.bat` in the command shell running CMake.
Configure with `-DBUILD_TESTING=OFF` to build only the libraries.

## Build outputs

| File in `build` | Purpose |
| --- | --- |
| `triangle.dll` | Shared library |
| `triangle.lib` | Import library for the DLL |
| `triangle-static.lib` | Static library |

The MSVC build uses `/fp:strict` to preserve the operations used by Triangle's
exact predicates. It links the Microsoft runtime statically (`/MT` for
Release and `/MTd` for Debug).

## Tests and reference meshes

CTest runs the Unity tests, compares the golden meshes and predicate signs,
checks the mesh contracts, and exercises triangulation and memory release
through the DLL. The golden test compares all generated dumps with the
baselines in `test\golden` after normalizing line endings.

Run both generators to refresh the baselines after an intentional output
change, then review the Git diff.

```text
.\build\golden_runner.exe test\golden
.\build\predicate_oracle.exe test\golden
```

`phase_runner.exe` generates intermediate meshes for inspection. Give it an
existing output directory.

```text
cmake -E make_directory build\phase-meshes
.\build\phase_runner.exe build\phase-meshes
```

The optional LLVM coverage utility, `test\coverage.ps1`, uses PowerShell and
LLVM-MinGW. It runs separately from the CMake build and CTest suite.

## DLL consumers, including JNA

Load `triangle.dll` (for example, JNA `Native.load("triangle", ...)`). The
Windows x64 build uses double-precision coordinates and exports `triangulate`
and `trifree`.

Free Triangle-owned outputs through **the DLL's `trifree`**. Free caller-owned
inputs through their original allocator.

Copy the DLL into a JNA consumer's
`src\main\resources\win32-x86-64\triangle.dll` when updating that consumer.
Native callers can link `triangle.lib` for the DLL or `triangle-static.lib`
for static linking. Match the MSVC runtime setting when linking statically.

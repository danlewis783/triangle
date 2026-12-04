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
Configure with `-DBUILD_TESTING=OFF` to build the mesher, libraries, and
static-library example without the CTest smoke tests.

## Build outputs

| File in `build` | Purpose |
| --- | --- |
| `triangle.exe` | Standalone mesher |
| `triangle.dll` | Shared library |
| `triangle.lib` | Import library for the DLL |
| `triangle-static.lib` | Static library |
| `tricall.exe` | Example linked against the static library |

The MSVC build uses `/fp:strict` to preserve the operations used by Triangle's
exact predicates. It links the Microsoft runtime statically (`/MT` for
Release and `/MTd` for Debug).

## Smoke tests

CTest runs the mesher on `A.poly`, repeats it with quality meshing enabled,
runs the static-library example, and exercises triangulation and memory
release through the DLL. Each mesher test verifies that the node, element,
and segment output files were created in its own build directory.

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

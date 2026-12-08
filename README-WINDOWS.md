# Building Triangle on Windows x64

Install Visual Studio or the standalone Microsoft C++ Build Tools, 2022
version 17.13 or later (earlier versions of MSBuild cannot read
`triangle.slnx`), with **Desktop development with C++** and a Windows SDK.
Run these commands from
the repository root in a **Developer PowerShell** or **Developer Command
Prompt**, which put MSBuild on `PATH`.

```text
msbuild triangle.slnx -p:Configuration=Release -p:Platform=x64
msbuild test\test.proj -p:Configuration=Release
```

The first command builds the libraries and the test programs. The second
builds them too if needed, then runs the tests. Use `-p:Configuration=Debug`
for an unoptimized build with debug information. Visual Studio opens
`triangle.slnx` as well. To build only the libraries, build their projects:
`msbuild msvc\triangle.vcxproj` and `msbuild msvc\triangle-static.vcxproj`,
with the same properties.

For a headless CI job, run MSBuild by its full path, which needs no other
environment. `vswhere`, which the Visual Studio installer puts in
`%ProgramFiles(x86)%\Microsoft Visual Studio\Installer` (in PowerShell,
`${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer`), prints it:

```text
vswhere -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\amd64\MSBuild.exe
```

## Build outputs

| File in `build\Release` or `build\Debug` | Purpose |
| --- | --- |
| `triangle.dll` | Shared library |
| `triangle.lib` | Import library for the DLL |
| `triangle-static.lib` | Static library |

The test programs are built into the same directory. The projects for the
libraries are in `msvc`, those for the test programs in `test`, and the
settings they share are in `msvc\Triangle.props`. The build uses `/fp:strict`
to preserve the operations used by Triangle's exact predicates. It links the
Microsoft runtime statically (`/MT` for Release and `/MTd` for Debug).

Everything the build and the tests write goes under `build`: the outputs
above in `build\Release` and `build\Debug`, intermediate files in
`build\obj`, and test output in `build\test`. For a clean build, delete
`build` and build again. `-t:Rebuild` on the solution does not remove the
test output.

```text
Remove-Item -Recurse -Force build
msbuild test\test.proj -p:Configuration=Release
```

## Tests and reference meshes

`test\test.proj` runs the Unity tests, compares the golden meshes and
predicate signs, checks the mesh contracts, and exercises triangulation and
memory release through the DLL. The golden test writes all dumps into
`build\test\Release\golden-actual` (or `Debug`) and compares them with the
baselines in `test\golden` after normalizing line endings. Every test runs
even if an earlier one fails, and the build fails at the end if any did.

Run both generators to refresh the baselines after an intentional output
change, then review the Git diff. For a Debug build, use the programs in
`build\Debug` here and below.

```text
.\build\Release\golden_runner.exe test\golden
.\build\Release\predicate_oracle.exe test\golden
```

`phase_runner.exe` generates intermediate meshes for inspection. Give it an
existing output directory.

```text
mkdir build\phase-meshes
.\build\Release\phase_runner.exe build\phase-meshes
```

## DLL consumers, including JNA

Load `triangle.dll` (for example, JNA `Native.load("triangle", ...)`). The
Windows x64 build uses double-precision coordinates and exports `triangulate`,
`trifree`, and `tristrerror`.

`triangulate` returns 0 on success and otherwise one of the `TRIANGLE_E` codes
in `triangle.h`, leaving the output structure as it was; `tristrerror` returns
a description of a code. A JNA interface that declares `triangulate` as `void`
keeps working but does not see errors. Declare it `int` to see them:

```java
int triangulate(String switches, TriangulateIO in, TriangulateIO out,
                Pointer vorout);
String tristrerror(int status);
```

`vorout` remains only so that existing callers keep the same signature. Voronoi
output has been removed and Triangle never reads or writes `vorout`, so pass
`null` (or `NULL` from C).

Several threads may call `triangulate` at once.

Free Triangle-owned outputs through **the DLL's `trifree`**. Free caller-owned
inputs through their original allocator.

Copy `build\Release\triangle.dll` into a JNA consumer's
`src\main\resources\win32-x86-64\triangle.dll` when updating that consumer.
Native callers can link `triangle.lib` for the DLL or `triangle-static.lib`
for static linking. `triangle-static.lib` uses the static runtime, so a
program that links it must also compile with `/MT` (Release) or `/MTd`
(Debug).

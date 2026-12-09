# Building Triangle on Windows x64

Install Visual Studio or the standalone Microsoft C++ Build Tools with
**Desktop development with C++** and a Windows SDK. Run these commands from
the repository root in a **Developer PowerShell** or **Developer Command
Prompt**, which put MSBuild on `PATH`.

```text
msbuild triangle.slnx -p:Configuration=Release -p:Platform=x64
msbuild test\test.proj -p:Configuration=Release
```

The first command builds the mesher, libraries, and static-library example.
The second builds them too if needed, then runs the smoke tests. Use
`-p:Configuration=Debug` for an unoptimized build with debug information.
Visual Studio opens `triangle.slnx` as well.

For a headless CI job, run MSBuild by its full path, which needs no other
environment. `vswhere`, which the Visual Studio installer puts in
`%ProgramFiles(x86)%\Microsoft Visual Studio\Installer`, prints it:

```text
vswhere -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\amd64\MSBuild.exe
```

## Build outputs

| File in `build\Release` or `build\Debug` | Purpose |
| --- | --- |
| `triangle.exe` | Standalone mesher |
| `triangle.dll` | Shared library |
| `triangle.lib` | Import library for the DLL |
| `triangle-static.lib` | Static library |
| `tricall.exe` | Example linked against the static library |

The projects are in `msvc`, and the settings they share are in
`msvc\Triangle.props`. The build uses `/fp:strict` to preserve the operations
used by Triangle's exact predicates. It links the Microsoft runtime statically
(`/MT` for Release and `/MTd` for Debug).

## Smoke tests

`test\test.proj` runs the mesher on `A.poly`, repeats it with quality meshing
enabled, runs the static-library example, and exercises triangulation and
memory release through the DLL with `msvc-dll.exe`, which also checks the
error status and each input that crashed the original (see "Bug fixes" in
`README`). Each mesher test verifies
that the node, element, and segment output files were created in its own
directory under `build\test`. Every test runs even if an earlier one fails,
and the build fails at the end if any did.

## DLL consumers, including JNA

Load `triangle.dll` (for example, JNA `Native.load("triangle", ...)`). The
Windows x64 build uses double-precision coordinates and exports `triangulate`,
`trifree`, and `tristrerror`. `triangulate` returns `TRIANGLE_OK`, or
`TRIANGLE_ERROR` after printing the error; it keeps global state, so call it
from one thread at a time.

Free Triangle-owned outputs through **the DLL's `trifree`**. Free caller-owned
inputs through their original allocator.

Copy `build\Release\triangle.dll` into a JNA consumer's
`src\main\resources\win32-x86-64\triangle.dll` when updating that consumer.
Native callers can link `triangle.lib` for the DLL or `triangle-static.lib`
for static linking. Match the MSVC runtime setting when linking statically.

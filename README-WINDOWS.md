# Building Triangle with Microsoft MSVC on Windows x64

Build and test the reduced, library-only Triangle source from PowerShell 7 on
Windows 11 x64.

```powershell
.\build.ps1
.\verify-reproducible.ps1 -Offline
.\test\run-tests.ps1
```

The build uses Microsoft `cl.exe`, `link.exe`, `lib.exe`, and `nmake.exe`,
with Microsoft C runtime libraries and Windows SDK headers/libraries.
The behavioral tests use the same MSVC toolchain. Reproducibility verification
also uses Microsoft `dumpbin.exe`.

## Prerequisites

Install Visual Studio or Visual Studio Build Tools with **Desktop development
with C++**, including the versions pinned in `native-dependencies.json`:

- MSVC tools: **14.51.36231** (Hostx64/x64).
- Windows SDK: **10.0.28000.0**.

`bootstrap.ps1` locates Visual Studio using the installed `vswhere.exe` and
the Windows SDK using the registry, then validates the required paths. It
does not install software or download archives. It fails if the pinned
versions are unavailable; install them through Visual Studio Installer, or
deliberately update the pins and rerun verification.

No developer prompt or global PATH changes are needed. All three scripts
retain `-BuildRoot` (default `.build`) and `-Offline` for compatibility;
parameters must be named, so `.\build.ps1 clean` is rejected rather than
treated as a build root. `.\build.ps1 -Clean` removes `.build/out` and every
`repro-*` verification tree and stops; anything else left in `.build` is
not a build input and can be deleted by hand.
Every build is now offline; there is no archive cache requirement.

## Outputs

The supported outputs are in `.build/out`:

| File | Purpose |
| --- | --- |
| `triangle.obj` | Callable MSVC COFF object |
| `triangle-static.lib` | Static library |
| `triangle.dll` | Shared library |
| `triangle.lib` | DLL import library, distinct from the static library |
| `msvc-dll.exe` | DLL triangulation and allocation smoke test |

`SHA256SUMS` records all five hashes, and the build saves a copy of the
dependency manifest alongside it. The build always recompiles.

## Build settings

The NMAKE makefile compiles C with `/O2 /fp:strict /MT /DNO_TIMER`.
Strict floating-point behavior preserves the arithmetic ordering needed by
Triangle's robust predicates and disables contraction. The x64 target uses
SSE2; it does not define `CPU86` or attempt unsupported x87 precision control.

The Microsoft runtime is linked statically (`/MT`), so deployment does not
require a separate Visual C++ runtime DLL. Windows system DLLs are still
required. `triangle.def` explicitly exports `triangulate` and `trifree`.

The Win64 pointer tagging fixes using `uintptr_t` remain in place. Verbose
pointer diagnostics now use `%p` with `void *`, avoiding 64-bit truncation.

References: [Microsoft floating-point settings](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior)
and [x64 floating-point control limitations](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/control87-controlfp-control87-2).

## Reproducibility and verification

The build selects pinned tool/header/library directories, clears compiler,
linker, and make environment overrides, and restores the process environment
even on failure. It compiles stable relative source names in the output
directory. `/Brepro`, `/experimental:deterministic`, and `/pathmap` suppress
variable timestamps and normalize embedded build paths; incremental linking
is disabled. Some of these reproducibility switches are experimental or
undocumented, so changing the toolchain requires rerunning verification.

Verification builds in two unique directories (one containing spaces),
compares all five artifacts by SHA-256, exercises triangulation and memory
release through the DLL, and checks both exports with `dumpbin`. Results
are retained for inspection.

This checks reproducibility on the current host. Version pins are not hashes
of every installed Microsoft file; identical sources, scripts, and toolchain
inputs are required for a cross-machine comparison.

## Behavioral tests

`test/run-tests.ps1` builds the test programs through `build.ps1 -Tests` and
runs the Unity unit tests, the golden mesh corpus, the exact-sign predicate
oracle, and the topology and mesh contract validators. The Unity and golden
tests link against the static library. Generated dumps go to
`.build/out/golden-actual`, and the runner compares them against `test/golden`
after normalizing line endings. Use `-Update` on the test runner to refresh
the baselines after an intentional output change.

The test build also provides `phase_runner.exe` for inspecting intermediate
meshes. Run the generator with an existing output directory.

```powershell
$phaseOutput = New-Item -ItemType Directory -Force '.build/phase-meshes'
& '.build/out/test/phase_runner.exe' $phaseOutput.FullName
```

Optional source coverage uses `test/coverage.ps1` with `clang`,
`llvm-profdata`, and `llvm-cov` from LLVM-MinGW on `PATH` or under
`C:\tools\llvm-mingw\bin`. The script instruments the Unity and golden
tests and writes its results under `test/.coverage`.

## DLL consumers, including JNA

Load `triangle.dll` (for example, JNA `Native.load("triangle", ...)`).
The target remains Windows x64 with double-precision coordinates and the
existing `triangulate`/`trifree` interface.

Free memory allocated by Triangle through **that DLL's `trifree`**. Free
caller-owned inputs using their original allocator. This matters with the
statically linked runtime: do not free DLL-owned outputs with a caller's
`free`, Java allocator, or another CRT.

Copy `.build/out/triangle.dll` into a consumer's
`src/main/resources/win32-x86-64/triangle.dll` when updating that consumer.
Native clients can link `triangle.lib` for the DLL or `triangle-static.lib`
for static linking; the static library requires compatible MSVC `/MT` settings.

## Direct NMAKE use

From an **x64 Native Tools** prompt at the project root:

```text
nmake /nologo
nmake /nologo trilibrary
nmake /nologo shared
nmake /nologo tests
nmake /nologo distclean
```

Direct NMAKE writes to the current directory and uses the prompt's tools;
it does not enforce manifest pins or isolate environment overrides.
Prefer `build.ps1` for the verified build.

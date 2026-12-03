# triangle: Repository Instructions

- Use the scripts documented in [README-WINDOWS.md](README-WINDOWS.md) to build, verify reproducibility, and run the behavioral tests.
- `bootstrap.ps1` locates Visual Studio through `vswhere.exe` and the Windows SDK through the registry, and validates the versions pinned in `native-dependencies.json`. Do not initialize a developer prompt by hand.
- If the pinned MSVC or Windows SDK version is missing, report it; do not change the pins unless asked.

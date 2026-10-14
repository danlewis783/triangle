# triangle: Repository Instructions

- Build and verify with the scripts documented in [README-WINDOWS.md](README-WINDOWS.md): `.\build.ps1`, then `.\verify-reproducible.ps1 -Offline`.
- `bootstrap.ps1` locates Visual Studio through `vswhere.exe` and the Windows SDK through the registry, and validates the versions pinned in `native-dependencies.json`. Do not initialize a developer prompt by hand.
- If the pinned MSVC or Windows SDK version is missing, report it; do not change the pins unless asked.

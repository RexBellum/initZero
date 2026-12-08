# initZero — `init(0)`

**Initialize with purpose.** | Bellum Labs

A native Windows session orchestration utility. Define purpose-built profiles, manage startup applications and dynamically transition between workspaces.

## Status
Read-only prototype. Registry Run/RunOnce, user/common Startup folders and visible scheduled boot/logon tasks are inventoried. Registry Run and Startup folder state may have heuristic evidence from undocumented StartupApproved binary markers 02/03; missing or unfamiliar records remain unknown. RunOnce remains unknown. This evidence is not authoritative and is never used to modify settings. Task state reflects configured triggers, not whether a task will actually run for this user. Executable candidates are conservative hints, not verified identities. Duplicate flags mean matching path strings only. No settings are changed or processes launched/terminated.

## Build
Windows 10/11 x64, Visual Studio 2022 (Desktop development with C++), CMake 3.25+.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
.\build\Debug\initZero.exe
```

Scan as a normal user. Access errors are reported and may mean incomplete inventory; exit code 1 indicates warnings. Output can contain local paths, so review before sharing. License not yet selected.

## Application intelligence
Task executable actions are inspected without execution. Current-session processes are enumerated using limited query access and correlated by path only; a match does not establish ownership or management eligibility. Every entry requires review; no automatic protection classification is implemented. GitHub Actions builds and tests on Windows and Linux (portable core only). Runtime discovery still needs Windows validation.

## Optional metadata
Run `initZero.exe --metadata` for file version company/product claims and cached/offline Authenticode checks of resolved executable hints. No online revocation checking; catalog-only signatures may be missed. Fixed-drive paths only, direct reparse points skipped; parent junctions are not fully handled. Metadata is not verified publisher identity or management permission. CI run #1 passed Windows and portable tests.

## Profile preview (experimental)
The versioned `examples/profiles.izp` file stores logical application IDs and profile memberships, not executable paths or commands. Edit a copy in a text editor. Preview using explicitly supplied simulated running IDs:

```powershell
.\build\Debug\initZero.exe --preview examples/profiles.izp work gaming editor fancontrol security
```

The planner reports CLOSE, RETAIN and LAUNCH without acting. Protected IDs cannot be assigned to launch profiles; persistent IDs remain desired across profiles. This is a portable stream serializer, not yet an atomic on-disk profile editor or a verified application catalog.

## Live transition preview
Copy `examples/bindings.izb` and replace placeholder paths with your actual executable paths. The separate UTF-8 binding file (no BOM) maps logical IDs to quoted absolute executable paths, not commands. Backslashes are literal. Then run:

```powershell
.\build\Debug\initZero.exe --live-preview examples/profiles.izp examples/bindings.izb work gaming
```

Only current-session path matches are observed; missing paths and unbound IDs are unknown, and an unmatched path is not proof of a stopped process. Close and launch candidates are informational only. No process or startup changes are made. Active profile is supplied by the user, not tracked automatically.

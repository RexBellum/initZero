# initZero — `init(0)`

**Initialize with purpose.** | Bellum Labs

A lightweight, native Windows session orchestration utility designed to put users in control of their computing environment. Define purpose-built profiles, manage startup applications, dynamically transition between workspaces, and reclaim system resources by running only what you need, when you need it.

## Status
Initial read-only prototype. No startup settings are changed and no processes are terminated.

## Build
Windows 10/11 x64, Visual Studio 2022 (Desktop development with C++), CMake 3.25+.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
.\build\Debug\initZero.exe
```

The CLI enumerates Registry Run entries; these are candidates, not necessarily enabled startup applications. Other startup sources, UI and execution are future work. License not yet selected.

# WinUI Control Center

The owner-generated C++ WinUI packaged project is now integrated at initZeroControlCenter/initZeroControlCenter.vcxproj. The project uses v143 and the exact packages.config versions from the template (Windows App SDK 2.7.0, C++/WinRT 3.1.261203.4). Restore packages to repository-root packages/; the project imports them relative to that location. No package upgrades were made.

From repository root, build native x64 Debug libraries:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Open apps/control-center/initZeroControlCenter/initZeroControlCenter.vcxproj in Visual Studio (or add it to a local solution). Restore NuGet packages if required; from a developer command prompt with nuget.exe available, use:

```powershell
nuget restore apps/control-center/initZeroControlCenter/packages.config -PackagesDirectory packages
```

Build x64 Debug and launch with F5. Use matching toolset, CRT and configuration for the native libraries. Packaged deployment remains the template default for initial validation. No signing key is committed. If deployment fails, inspect local package signing/developer configuration rather than disabling system protections.

The integrated project is now the source of truth; overlay and integration script are historical scaffolding, do not reapply them. WinUI build/runtime and package restoration still require validation. Overview and Startup are live read-only pages; remaining pages are placeholders. No process or startup changes.

The owner confirmed the initial integrated WinUI application runs. Subsequent source adds live overview statistics, startup filters/sorting/details and a graphical profile editor. To test Profiles, enter an absolute local .izp path in an existing directory and Create new or Open; edits save immediately to the loaded path. Use a disposable profile file and one editor at a time. Logical IDs and binding files remain separate; no process or startup actions. Updated WinUI source has not yet been compiled.

The catalog and transition pages now share the loaded .izp file and sibling .izb bindings. Native CI run #87 passed; WinUI compilation is not covered by that workflow. Recovery record codec and encrypted file storage are native infrastructure only, with no registry access or GUI recovery operations yet.

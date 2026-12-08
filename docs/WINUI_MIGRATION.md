# WinUI 3 migration
Decision: WinUI 3 with C++/WinRT is the primary desktop GUI. Keep existing CMake CLI and Win32 inventory as diagnostic fallback. No rewrite of the core, no .NET or web runtime requirement.

## Toolchain
Install Visual Studio with Desktop development with C++, WinUI application development and C++ WinUI app development tools; MSVC x64, Windows SDK, MSBuild, NuGet and CMake 3.25+. Current Microsoft quickstart uses VS 2026; retain VS 2022 for existing core CI. Validate selected WinUI template and exact package/toolset compatibility before pinning. Use stable Microsoft.WindowsAppSDK, Microsoft.Windows.CppWinRT and template-required SDK build tools; commit exact resolved versions and restore reproducibly. No preview/experimental packages. Reference https://learn.microsoft.com/en-us/windows/apps/windows-app-sdk/stable-channel and https://learn.microsoft.com/en-us/windows/uwp/cpp-and-winrt-apis/intro-to-using-cpp-with-winrt .

## Build boundary
Generate native C++ WinUI desktop project under apps/control-center using supported Visual Studio template; MSBuild owns XAML/IDL generation, CMake owns core and Windows adapter static libraries. Link x64 libraries built with matching MSVC toolset, configuration, CRT and iterator debug level. Avoid copying business logic into UI or parsing CLI output. Preserve existing CMake build without WinUI dependency. Separate Windows UI CI job restores pinned packages, builds Release and Debug and runs noninteractive smoke checks; interactive smoke tests on desktop/VM.

## Deployment
Prototype unpackaged desktop app (WindowsPackageType=None), framework-dependent runtime installed explicitly. Evaluate app-local self-contained distribution and installer later; do not assume single-file native publishing. No package identity required for baseline; revisit identity-dependent APIs separately. Run as standard user; no startup registration by default. Keep GUI out of background agent. Reference https://learn.microsoft.com/en-us/windows/apps/windows-app-sdk/deploy-unpackaged-apps .

## Milestones
1. Refactor reusable Windows adapter library and typed application facade, preserve CLI/legacy GUI behavior and CI.
2. Generate WinUI project, pin toolchain/packages, compile and launch blank shell; add Windows UI CI.
3. NavigationView shell, theme dictionaries, DPI and keyboard/accessibility, responsive layout.
4. Real inventory page, background scan, filter/search, evidence and warnings; no fake data in production.
5. Profiles and bindings editor, validated saves, live dry-run transition preview, overrides.
6. Recovery view and history; real mutation controls remain disabled until durable journal, conflict handling and VM tests pass.
7. Optional separate Win32 tray agent, launch GUI on demand; benchmark Release private bytes, idle CPU and launch latency.
8. Installer, runtime servicing strategy, clean Windows VM testing and accessibility review.
Acceptance: existing CI stays green, no XAML dependency in core/CLI, standard-user GUI, no system changes from preview, no fabricated statistics, no blocking UI scan. Version pin and supported OS matrix remain pending template validation.

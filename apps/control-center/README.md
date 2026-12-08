# WinUI Control Center source overlay

This directory is not yet a standalone MSBuild project. It contains the actual XAML shell, C++/WinRT window implementation and native link settings. The official Visual Studio template is needed to generate the XAML compiler, IDL, app initialization and package references; no hand-written fake project or unverified package pin is supplied.

1. Install the supported C++ WinUI tools (see docs/WINUI_MIGRATION.md).
2. In Visual Studio create a **C++ WinUI Blank App (Packaged)** project named exactly **initZeroControlCenter**, location `apps/control-center`; keep the project in `apps/control-center/initZeroControlCenter`. If the template creates another nesting level, set InitZeroRoot explicitly in the project. Keep generated App.xaml, App.xaml.cpp/h, pch, MainWindow.idl and other template files. Confirm the generated MainWindow namespace is initZeroControlCenter (otherwise adjust the overlay namespace and x:Class consistently).
3. Build and launch the untouched template in x64 Debug first. For initial testing packaged is acceptable; switch to unpackaged using the official Microsoft deployment instructions after baseline success. Install the matching Windows App Runtime for framework-dependent unpackaged execution.
4. From repository root, build native libraries using the same MSVC toolset, SDK, architecture, configuration and dynamic CRT as the template:

   ```powershell
   cmake -S . -B build -A x64
   cmake --build build --config Debug
   ctest --test-dir build -C Debug --output-on-failure
   ```

   If using a different VS generator/toolset than the existing build, use a new build directory and set InitZeroBuild explicitly.
5. Copy overlay/MainWindow.xaml, MainWindow.xaml.h, MainWindow.xaml.cpp and InitZero.Native.props beside the generated .vcxproj (replace only the MainWindow files). Ensure the template pch includes winrt/Microsoft.UI.Xaml.Controls.h, winrt/Microsoft.UI.Xaml.h, winrt/Windows.Foundation.h and winrt/Windows.Foundation.Collections.h. Remove obsolete template event declarations from MainWindow.idl if any; keep runtimeclass and constructor.
6. Add `<Import Project="InitZero.Native.props" />` to the generated vcxproj after the configuration ItemDefinitionGroups and before the Microsoft.Cpp.targets import. Build x64 Debug in Visual Studio. Keep the generated package versions exact; do not mix Debug/Release libraries. Commit generated project and exact package versions only after validating the template and overlay.
7. Smoke test Overview, Startup, filter, refresh, resizing and closing during a scan. Other pages are placeholders. No startup or process modification is performed.

The overlay is not compiled in existing CMake CI. Current limitations: simple virtualized text rows, no detail pane, no profile editor, no cancellation of an in-flight Windows API scan; weak window reference prevents applying results after destruction. Theme resources are currently local to the shell; move to dedicated dictionaries when the project is validated. High contrast, accessibility and responsive layout still need runtime verification.

References: https://learn.microsoft.com/en-us/windows/apps/winui/winui3/get-started-winui3-for-desktop and https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/unpackage-winui-app .

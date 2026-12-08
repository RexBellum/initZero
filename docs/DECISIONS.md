# Architecture decisions
## ADR-001 — WinUI 3 primary GUI
Status: accepted by owner, 2026-12-08.
Use WinUI 3 / C++/WinRT with XAML for the primary control center. Preserve existing native C++23 engine, CMake CLI, and Win32 diagnostic inventory. Rationale: native Windows controls, accessibility, theme resources and maintainable visual structure without a managed or browser runtime. Trade-offs: Windows App SDK dependency, XAML build complexity, runtime servicing and measured overhead. Use MSBuild for template-based UI and CMake for reusable libraries. Prototype unpackaged framework-dependent deployment; final installer and exact package versions pending validation. See WINUI_MIGRATION.md and UI_DESIGN.md.

# Control Center design system
Primary GUI: WinUI 3 / C++/WinRT, XAML. Existing Win32 inventory remains a diagnostic fallback.

## Navigation
Use NavigationView with persistent left pane, compact mode and keyboard access. Overview, Startup, Applications, Profiles, Transitions, Resources, Recovery, History; Settings and About at bottom. Use real data and explicit unavailable/unknown/preview states. No invented memory savings or active profile. First pages: Overview and Startup. Other routes may show honest unimplemented placeholders.

## Tokens
Dark default: background #0C0F13, panel #121720, border #29323B, accent #63E5B3, foreground #E7EDF2, muted #93A1AF, warning #E5B76B, danger #E57878. Use semantic theme resource dictionaries, system high contrast resources and accessible text contrast. Segoe UI body, Consolas technical text/wordmark; no external font requirement. Type sizes in effective pixels: body 14, caption 12, section 20, page 28, wordmark 32. Spacing scale 4/8/12/16/24/32; radius 4/8/12; compact/comfortable density. Initial left pane 240 epx, compact 48 epx. Use native controls and symbols, subtle 120–180ms motion respecting reduced motion, no default blur/glow or continuous animations. Themes modular; user-imported themes are data-only in future, never executable XAML.

## Pages and behavior
Overview: observed inventory counts, selected/active profile distinction, scan status and quick preview. Startup: searchable/filterable list with source, evidence, path, running matches and detail pane. Applications: explicit catalog and binding validation. Profiles: create/edit/delete and persistent/protected policy. Transitions: current/target, close/retain/launch/unknown groups, one-time overrides; dry-run only until execution gates pass. Recovery: journal state and conflicts, no automatic restore. History: redacted local events. Resources: measured values only, opt-in sampling. Settings: themes, density, scan behavior, privacy, future tray options.

## Components
AppShell, PageHeader, StatCard, EvidenceBadge, InventoryRow, EmptyState, ErrorBanner, ProfileCard, TransitionGroup, ConfirmationDialog. Virtualized ListView with custom columns (do not assume DataGrid is built in). Use automation names, keyboard focus, non-color state labels, screen reader checks and DPI-aware layouts at 100/125/150/200%. Background refresh supports cancellation or stale-result rejection and clear errors. Avoid UI thread blocking and raw command-line logging.

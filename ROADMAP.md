# Roadmap
- [ ] 0.1: read-only discovery and Windows validation.
  - [x] Registry Run and RunOnce candidates.
  - [x] User/common Startup folder candidates and shortcut target hints.
  - [x] Visible scheduled logon/boot tasks with configured trigger state.
  - [x] Conservative executable candidate and possible duplicate flags.
  - [x] Portable planner and inventory test source.
  - [x] Windows and portable build/test workflow configured.
  - [x] Scheduled task executable hints and current-session path correlation.
  - [x] First Windows and portable CI build/test baseline passed.
  - [x] Optional file metadata and offline signature trust hints.
  - [ ] Windows desktop validation of new features.
  - [x] Conservative StartupApproved marker evidence for Run and Startup folders.
  - [ ] Validate StartupApproved mappings on Windows; verified signer/process identity and protection classification.
- [ ] 0.2: reversible adoption, recovery journal, profile persistence and sign-in selection.
  - [x] Versioned profile stream parser/serializer and validation.
  - [x] Example configuration and simulated CLI transition preview.
  - [x] Explicit path bindings and live read-only transition preview.
  - [x] Validated CLI profile edits and same-directory configuration replacement.
  - [ ] Windows storage integration tests, concurrent edit protection, binding edits, verified executable identity and active session tracking.
  - [x] In-memory registry snapshot and conflict-aware recovery decision model.
  - [x] Bounded recovery record codec and DPAPI current-user encrypted file storage (source and tests).
  - [x] Read-only HKCU Run capture, explicit view and owner SID in v2 recovery format; backup/inspect CLI source.
  - [x] Owner validated real read-only Battle.net backup and inspection.
  - [x] Backend-independent adoption/restoration transaction engine and isolated Registry sandbox test source.
  - [ ] Validate sandbox CI, bind journal to actual source identity, harden concurrency and replay handling, preserve StartupApproved evidence, and implement ordinary startup adoption.
- [ ] 0.3: dynamic transition preview and graceful execution.
- [ ] 0.4: native UI, tray, CLI and recovery UX.
  - [x] Experimental native inventory window and background refresh.
  - [x] Owner approved WinUI 3 / C++/WinRT; architecture, design tokens and migration plan documented.
  - [x] Reusable Windows adapter library and application facade (native CI passed).
  - [x] Owner-generated WinUI project, template-pinned dependencies and native linking integrated.
  - [x] Initial WinUI launch and discovery confirmed by owner (73 entries, 3 matched entries, zero warnings in screenshot).
  - [ ] Independent WinUI CI and updated UI runtime validation.
  - [x] Navigation shell, theme resources and live inventory source integrated; runtime validation pending.
  - [x] Expanded overview, startup filtering/sorting/details, graphical profile editor source.
  - [x] Graphical binding editor and live transition preview source.
  - [ ] Application icons, executable picker, recovery view and runtime validation.
  - [ ] DPI/accessibility, desktop runtime validation, performance measurements and tray.
- [ ] 0.5: capture, telemetry and conditional launch.
- [ ] 0.6+: optional environment modules.
- [ ] 1.0: stable release after safety validation.

### Recovery safety gate
- [x] CI #117 passed isolated registry adoption/restoration cycle.
- [x] IZR3 explicit source scope, sandbox transaction identity and read-only interrupted-state reconciliation source.
- [ ] Validate latest CI, production source binding, StartupApproved preservation, concurrency and replay handling before ordinary startup adoption.

- [x] Eligibility module and approval capture integrated; IZR4 combined backup codec and CLI comparison.
- [x] Native file identity query and test source; restoration backend identity check.
- [ ] Validate IZR4 on Windows, link identity to adoption policy, transaction locking, production backend and GUI.

- [x] Cooperative per-user transaction mutex and Windows identity-review adapter source, registered in build.
- [ ] Validate lock and review integration; durable interrupted-owner latch, production journal and backend, replay protection, graphical adoption.

- [x] CI #156 passed lock and identity baseline.
- [x] Append-only encrypted stage journal, sequence validation, sandbox integration and tests (source).
- [ ] Production journal directory discovery, persistent global mutation gate, replay resistance and production backend.

- [x] CI #164 passed append-only sandbox journal tests; owner reports local tests passed.
- [x] Central journal root resolution, read-only catalog, conservative sandbox gate and CLI diagnostics (source).
- [ ] Production root initialization, gate integration into every mutation, managed catalog, ordinary startup backend and recovery UI.

- [x] Explicit journal initialization and persistent sandbox coordinator, enforced gate, CLI and integration tests (source).
- [ ] Production startup backend, managed app catalog, interrupted transaction repair, production ACL and replay guarantees.

# initZero roadmap — 2026-12-08

Current phase: 0.2. CI #298 passed corrected journal security; owner confirmed tests. Isolated native production lifecycle integration registered in CTest; validation pending. Production startup writes disabled.

Legend: [x] implemented (validation qualifications noted); [ ] remaining. Milestone numbers are planning targets, not released versions.

## 0.1 — Discovery and native foundation
- [x] C++23 portable core, CMake Windows/Linux CI, native Windows adapter.
- [x] Registry Run/RunOnce, startup folders, scheduled logon/boot task discovery.
- [x] StartupApproved marker hints, duplicate flags, conservative executable parsing.
- [x] Process path correlation, optional offline signature/metadata hints.
- [x] Initial Windows desktop discovery validation.
- [ ] Verified signer/process identity, protection classification and expanded desktop validation.

## 0.2 — Reversible startup management (active)
- [x] Profile persistence, validated editing, explicit executable bindings and dry-run planning.
- [x] DPAPI recovery storage, IZR1–4 compatibility, combined Run/StartupApproved capture.
- [x] User SID, source scope, transaction identity and file identity review.
- [x] Cooperative transaction mutex, append-only journal, catalog discovery and sandbox gate.
- [x] Persistent sandbox initialization, adoption and cross-launch restoration (CI #180 and owner validation).
- [x] Read-only sandbox managed catalog projection and CLI (CI #188 passed).
- [x] IZR5 production record scope and preliminary source conflict policy (CI #196 passed).
- [x] Separate production journal scope and catalog projection (CI #209 passed). 
- [x] Read-only production candidate review and dedicated journal integration test (CI #217 passed).
- [x] Explicit production journal initialization (CI #222 passed; owner validated).
- [x] Single-use in-process snapshot-bound adoption consent (CI #229 passed; owner validated).
- [x] Portable consent-gated production adoption transaction engine and failure tests (CI #236 passed; owner validated).
- [x] Portable conflict-aware production restoration engine and retry tests (CI #243 passed; owner validated).
- [x] Native negative protection screening integrated into live review (CI #251 passed).
- [x] Explicit owner-reviewed profile-bound classification and diagnostic CLI (CI #263 passed).
- [x] Service executable negative screening and production snapshot generation (CI #273 passed build/tests).
- [x] Native production observation and read-only consent rehearsal (CI #283 passed build/tests).
- [x] Private production journal directory creation and owner/DACL verification (CI #298 passed; owner validated).
- [x] Isolated native Registry lifecycle integration with production transaction engines and private encrypted journals (registered; validation pending).
- [ ] Trusted executable protection policy, canonical Windows source identity and explicit approval.
- [ ] Production journal ACL/path hardening, interruption handling, replay/rollback safeguards and concurrent external changes.
- [ ] Production managed catalog with multiple applications and per-entry conflict handling.
- [ ] Reversible production adoption and restoration of eligible HKCU Run entries, preserving approval state.
- [ ] Sign-in selection and concurrent profile edit protection.
Exit: controlled ordinary-app adoption/restoration verified; no protected application changes; interrupted operations recover safely.

## 0.3 — Dynamic session execution
- [x] Simulated and live read-only transition preview.
- [ ] Launch configuration preserving arguments, context and working directory.
- [ ] Verified process identity, protected/persistent application enforcement.
- [ ] Controlled launching, graceful shutdown, timeout/failure handling; no forced termination by default.
- [ ] Active profile tracking, transition reconciliation and actual dynamic switching.
Exit: reliable profile transitions without reboot, with recoverable failures.

## 0.4 — Control Center and tray
- [x] WinUI 3 C++/WinRT selected; native link and initial desktop launch validated.
- [x] Navigation shell, overview, startup inventory filters/details, profile and binding editors, transition preview (source).
- [ ] Independent WinUI CI, current runtime validation, application icons and native executable picker.
- [ ] Adoption review, managed indicators, graphical recovery/history and transition execution.
- [ ] Tray agent, sign-in controls, accessibility, DPI, theme and error handling.
Exit: core workflows usable graphically without CLI.

## 0.5 — Telemetry and conditional launch
- [ ] Resource monitoring and measured overhead.
- [ ] Conditional launch policies and resource-aware orchestration.
- [ ] Privacy-respecting local diagnostics.

## 0.6+ — Optional environment modules
- [ ] Define and implement optional modules after core reliability is established.

## 1.0 — Stable release
- [ ] End-to-end Windows validation, crash and conflict tests, installer/update/uninstall and recovery documentation.
- [ ] Performance measurement, security review, accessibility and release packaging.
- [ ] Owner-approved licensing and release readiness.

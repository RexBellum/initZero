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

## Profile editing
Use a personal file, not the repository example. Commands:

```powershell
.\build\Debug\initZero.exe --profile-init myprofiles.izp
.\build\Debug\initZero.exe --profile-edit myprofiles.izp add-app steam
.\build\Debug\initZero.exe --profile-edit myprofiles.izp add-profile gaming
.\build\Debug\initZero.exe --profile-edit myprofiles.izp assign gaming steam close
.\build\Debug\initZero.exe --profile-list myprofiles.izp
```

Other edits: delete-profile PROFILE, unassign PROFILE APP, policy APP normal|persistent|protected. Protected policy removes existing profile assignments. Assign without close sets launch-only membership. Save validates and re-parses serialized data, writes and flushes a unique sibling temporary file, then publishes by same-directory rename. Init will not overwrite an existing file. Use a local fixed drive and only one editor at a time; concurrent edits are not locked, parent junctions are not fully checked, and crash durability is not guaranteed on every filesystem. Binding editing is still manual. No Windows startup or process changes.

## Graphical inventory (experimental)
Launch ` .\\build\\Debug\\initZeroGUI.exe` (without the leading space) for the native Win32 inventory window. Refresh scans in a worker thread. Columns show source, startup evidence, process path matches and executable hints. No profile editing or startup modification is exposed yet. Close is deferred while a scan runs; standard Windows controls may retain their default styling. See docs/UI_DESIGN.md.

The recovery model is an in-memory decision scaffold for a future explicitly adopted current-user Run value. It does not capture, save, delete or restore actual registry values.

## Primary GUI direction
WinUI 3 with C++/WinRT is the selected Control Center framework. The current CMake CLI and Win32 inventory remain functional; the generated WinUI project and Control Center source are integrated; build/runtime validation is pending. See [Control Center build instructions](apps/control-center/README.md). See [migration plan](docs/WINUI_MIGRATION.md), [design system](docs/UI_DESIGN.md) and [architecture decisions](docs/DECISIONS.md).

## Recovery backup (read-only)
`initZero.exe --backup-run VALUE ABSOLUTE.izr` explicitly captures one current-user Run value in the 64-bit registry view, encrypts it, saves without overwrite, and verifies the saved record. `initZero.exe --inspect-backup ABSOLUTE.izr` verifies the owner SID and compares the current value without displaying command bytes. No registry writes. Legacy ownerless records cannot be inspected as actionable backups. Do not share recovery files. Native CI #98 passed; new capture code awaits testing.

## Reversible adoption sandbox
CI and local CTest include `adoption_tests` (portable transaction simulation) and `windows_adoption_sandbox_tests` (real Registry operations in a unique isolated HKCU Software test key, not a startup key). Run `ctest --test-dir build -C Debug -R adoption --output-on-failure` after rebuilding. The sandbox uses an inert string and encrypted temporary journal, with best-effort cleanup. No ordinary startup entry can be removed or restored by the application yet.

Recovery format IZR3 distinguishes legacy records, read-only user Run backups and sandbox transactions. Adoption/restore currently accept sandbox scope only and require a backend identity match. Legacy backups remain inspectable with inferred scope, not eligible for mutation. Reconciliation is read-only and does not establish causality for an absent entry. Sandbox CI #117 passed; new scope and reconciliation changes await validation. Production mutation remains disabled.

IZR4 backups include opaque StartupApproved data or its observed absence. Backup rechecks both values before saving; inspection reports approval comparison separately. Older records do not contain approval data. Native executable identity queries now expose volume/file ID, size and last-write time; these are observational only. Production mutation remains disabled.

Native adoption review now compares a supplied expected executable identity with the current Run command and inventory evidence. The cooperative per-user transaction mutex is available as infrastructure; it does not yet guard production writes. Ordinary startup mutation is still disabled. CI #147 passed the preceding IZR4 and identity baseline.

The sandbox transaction test now uses an append-only encrypted journal with four stage files and the cooperative transaction lock. `windows_journal_tests` checks stage ordering, identity mismatches, duplicate stages and missing intermediate files. Journal inspection classifies incomplete, adopted, restored and invalid sequences. No production startup writes are enabled.

`initZero.exe --journal-status` reads the proposed central journal root in LocalAppData/Bellum Labs/initZero/Journal under the cooperative lock. It reports sandbox journal states and a conservative gate; an uninitialized root is unavailable, not clear. This command does not create directories or alter startup settings. Production mutation remains disabled.

Persistent sandbox CLI: `--journal-init` initializes local journal directories, `--sandbox-begin` creates a unique non-startup HKCU Software test key and adopts an inert value, `--journal-status` reports persisted state, and `--sandbox-restore {GUID}` restores the exact inert value. The gate blocks new transactions until prior journals are restored. Restored sandbox keys and journals are retained for inspection. No ordinary startup mutation is enabled.

`--managed-status` projects verified sandbox journal histories into a read-only managed catalog, excluding restored transactions and rejecting unresolved histories. This is journal evidence, not live Registry verification or permission to launch applications. CI #180 passed persistent sandbox tests; owner reports local workflow passed.

Production journal scope and separate ProductionJournal root resolution are implemented, with production catalog projection and duplicate-source detection. IZR5 records preserve file identity; production records cannot be opened by default sandbox journal APIs. Native Run and approval capture now bind to the process SID hive and reject impersonation. Production writes remain disabled.

`--review-run VALUE` performs preliminary live source and filesystem checks and inspects production journal history under the mutex. It always reports blocked because trusted protection classification and production authorization are not implemented. Missing production journal root is not treated as an empty history. No writes occur.

`--production-journal-init` explicitly initializes the separate production journal directory and checks its history. It never clears existing records or modifies startup entries. CI #217 passed production review and scoped journal tests; owner confirmed Battle.net preliminary source evidence passed.

The portable adoption consent component binds explicit confirmation to an exact production recovery snapshot and consumes that consent once, including on rejected attempts. Fresh protection classification and transaction history are required at consumption. This component is not connected to production mutation; protection classification remains unresolved.

The portable production transaction engine now consumes snapshot-bound consent, requires verified capture and intent journal stages before calling a backend removal callback, and records verified completion only after an absence check. Tests use an in-memory backend; no Windows production writer is registered.

Portable production restoration requires explicit confirmation, reloading a verified production journal, conflict-aware observation and verified completion. If restoration succeeded but journal append failed, a retry can verify the original state without rewriting it. No native production writer is connected.

Native production review now screens Windows system directory paths as protected and rejects promotion of unknown or ambiguous executable paths. This is negative screening only; third-party executables remain unclassified pending a trusted positive policy. No production startup writes are enabled.

`--review-profile-run VALUE PROFILES BINDINGS APP_ID --confirm-nonessential` performs read-only owner-reviewed classification. Requires exact executable binding, profile membership, no protected/persistent policy and successful native negative screening. It does not save consent or authorize startup mutation.

Production review now checks registered Win32 service executable identities through read-only SCM queries. Incomplete service enumeration/configuration evidence blocks positive classification. A successful profile review constructs a transient IZR5 snapshot after recapture and identity checks; it does not save consent or modify startup.

`--preflight-run VALUE PROFILES BINDINGS APP_ID --confirm-nonessential` rehearses live production consent with two snapshots, locked history revalidation and read-only original/approval/file identity observation. It never writes a journal or modifies startup. The profile files are loaded once for this diagnostic, not transaction-safe persistent policy inputs.

Production journal initialization now creates a private directory granting access to the current user and SYSTEM, and verifies existing production directory and record ACLs. Existing directories with broader permissions are rejected without changing them; do not delete existing recovery records. Production Registry writes remain disabled.

The Windows `windows_production_lifecycle_tests` CTest target exercises adoption and restoration engines using a unique inert HKCU Software test key and temporary private production-format journal. It does not touch Windows Run keys or launch applications.

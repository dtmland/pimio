# Implementation Progress

This is the single status board for the increments defined in
[pimio-v1-implementation.md](pimio-v1-implementation.md). An increment is
**Complete** only when every deliverable exists and its listed automated
acceptance evidence runs in CI. **In progress** means material deliverables or
evidence exist but the increment is not finished. Anything else is **Not
started**.

Update this file in the same change that moves an increment forward. Keep it
short: record the outcome and the evidence names, not a deliverable-by-
deliverable narrative. Older detail is available in git history.

## Status board

| # | Increment | Status |
| --- | --- | --- |
| 0 | Project skeleton and observable CI | Complete |
| 1 | Stable contracts and test corpus | Complete |
| 2 | LORE feasibility gate | Complete (go) |
| 3 | SQLite projection, migrations, and jobs | Complete |
| 4 | Incremental scan and media identity | Complete |
| 5 | Metadata read, query, and search | Complete |
| 6 | Thumbnails, models, and basic browser | Complete |
| 7 | Watching and reconciliation | Complete |
| 7.5 | Browsing controls and settings | Complete |
| 7.6 | Progressive scanning and thumbnail retention | Complete |
| 7.7 | Library, revision, and author identity | Complete |
| 7.8 | Library storage-model gate (managed originals) | Complete (superseded by 7.8c) |
| 7.8a | LORE 0.9 adoption and recovery simplification | Complete (now on 0.14.0) |
| 7.8b | Offline-to-server promotion gate | Complete (promotion enabled; alpha risk accepted) |
| 7.8c | Storage-model decision revisit | Complete (managed originals for v1) |
| 7.9 | Library manager and lifecycle | Complete |
| 8 | Save, portable metadata, and image recipes | Complete |
| M0 | libumm: decisions, licensing, spike ([plan](libumm-migration.md)) | Complete (Apache-2.0 source license; three-platform spike; U15 filed upstream) |
| M1 | libumm: build integration of the pin in every context | Complete (libumm 0.3.2 pin; `metadata.umm_link`; build contract) |
| M2 | libumm: canonical metadata model in core | Complete (canonical JSON model; schema 3) |
| M3 | libumm: read adapter replaces built-in reader | In progress (adapter, selective `readMany`, parser removal, adapter tests, and shared worker done; multi-platform CI confirmation remains) |
| M4 | libumm: projection and search on canonical properties | Complete (canonical columns and non-canonical FTS) |
| M5 | libumm: write path via `umm::write` | Complete (embedded/sidecar capability, durable Save and rollback) |
| M6 | libumm: canonical editor, read-only "All metadata", capability gating | Complete (conflict choice, access reasons, rollback/retry) |
| M7 | libumm: packaging, ExifTool discovery, GPL-3.0 notices and source | In progress (implementation and contracts done; multi-platform CI remains) |
| M8 | libumm: cleanup and documentation pass | Not started |
| 9 | Timestamp repair and organization workflows | Not started |
| 10 | Video playback, trim, and scene suggestions | Not started |
| 11 | Basic location | Not started |
| 12 | Resilience, performance, packaging, release candidate | In progress (packaging partial) |

## Where the project stands

- **Done:** durable LORE-backed Library with stable identity, managed
  originals, scan/watch, metadata read and search, browser, Library Manager
  lifecycle (create/open/rename/move/backup/restore), offline-to-server
  promotion, Save with embedded metadata writes, and crop/rotation recipes.
  These are production code paths, not spikes.
- **Not started:** timestamp repair and organization (9), video playback and
  trim (10), and location assignment (11). GPS is read but cannot yet be
  edited; `EditOperationKind::Trim` is only reserved.
- **In progress:** release hardening (12). Unsigned multi-platform archives
  ship; the remaining release gates are listed below.
- **Alpha data policy:** no compatibility promise for saved pimio data
  before 1.0.0; format and dependency changes need no migration
  ([conventions](../conventions.md#alpha-data-compatibility-policy)).
- **LORE pin:** 0.14.0, adopted per
  [lore-0.14-upgrade.md](lore-0.14-upgrade.md); multi-OS CI confirmation is
  the remaining step. Known LORE defects and their workarounds are tracked in
  [lore-upstream-issues.md](lore-upstream-issues.md).
- **Known accepted alpha risk:** an interrupted first push during server
  promotion may need server-side repair
  ([EpicGames/lore#191](https://github.com/EpicGames/lore/issues/191)); still
  present on 0.14.0.
- **Supporting docs that match the code:** [library-model.md](../library-model.md),
  [library-service-api.md](../library-service-api.md), decisions 0001–0008,
  [testing.md](../testing.md), and [build-architecture.md](../build-architecture.md).

## Completed increments: outcome and evidence

CTest names are the acceptance evidence and run in CI on Linux, Windows, and
macOS, except display-bound `studio`-labeled tests such as
`studio.empty_library`, which run through the `studio` test preset. Offline build contracts run with
`python -m unittest discover -s tests/build -v` before provisioning in CI and
Release.

| # | Outcome | Evidence | Decision |
| --- | --- | --- | --- |
| 0 | CMake/presets project on pinned Qt 6, core library, app shell, Qt Test | `core.version`, `app.smoke` | — |
| 1 | UI-independent identity, metadata, recipe, job, and error types; storage, metadata, media, clock, and filesystem boundaries; owned fixtures | `core.serialization`, `core.contracts`, `fixtures.manifest` | — |
| 2 | LORE adapter behind `pimio::lore`, checksum-pinned download; go with single-writer lock and visible repair | `lore.adapter`, `lore.faults`, `lore.projection` | [0001](../decisions/0001-lore-durable-store.md) |
| 3 | Versioned SQLite projection rebuildable from the store; persistent priority job queue and dispatcher | `projection.migrations`, `projection.rebuild`, `projection.jobs` | — |
| 4 | Incremental scanner with SHA-256 identity that survives move/rename; symlink, permission, and cancellation policy | `scan.incremental`, `scan.qt_file_system` | — |
| 5 | Built-in EXIF/XMP/PNG/ISO-BMFF reader with explicit precedence and conflicts; total-order queries and FTS5 search | `metadata.golden`, `projection.metadata` | [0002](../decisions/0002-metadata-adapter.md) |
| 6 | Thumbnail cache, image/video renderers, browser model, QML grid and progressive detail view | `thumbnail.cache`, `thumbnail.service`, `thumbnail.video`, `browser.model`, `browser.thumbnail_image_provider`, `app.smoke`, `studio.empty_library` | — |
| 7 | Debounced native watching converging with full-scan reconciliation | `watch.contract`, `watch.native`, `watch.reconciliation` | — |
| 7.5 | Central settings, sorting, tile-size thumbnail tiers, keyboard/wheel navigation | `settings.store`, `projection.sort`, `browser.model`, `app.smoke` | [0003](../decisions/0003-settings-and-view-controls.md) |
| 7.6 | Batched progressive scan, bounded thumbnail retention, scan activity feedback | `scan.incremental`, `projection.rebuild`, `browser.model`, `app.smoke` | [0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md) |
| 7.7 | Library descriptor id, checkpoint author/app-version/parent provenance, v1 grant-all authorization boundary | `core.serialization`, `core.contracts`, `lore.adapter` | [library-model.md](../library-model.md) |
| 7.8 | Binary-content spike; initial no-go for managed originals, later reversed by 7.8c | `lore.binary_content` | [0005](../decisions/0005-managed-versus-referenced-originals.md) |
| 7.8a | LORE 0.9.0 in every context; 0.8.5 store migration; whole-store backup workaround removed while keeping lock, flush-before-ack, staged input, checkout restore, visible repair | `lore.faults` (the 0.8.5 `lore.migration` check was retired with the 0.14.0 upgrade) | [0001](../decisions/0001-lore-durable-store.md), [0006](../decisions/0006-local-first-lore-topology.md) |
| 7.8b | Known-remote promote/push/clone preserves identity, records, bytes, and history (lazy history hydration); ID preflight; `config.toml` attach; interrupted-push retry accepted as alpha risk | `lore.server_promotion` | [0006](../decisions/0006-local-first-lore-topology.md) |
| 7.8c | Managed originals for v1; metadata commits corpus-independent; scanner stages originals with records | `lore.binary_content`, `scan.incremental` | [0005](../decisions/0005-managed-versus-referenced-originals.md) |
| 7.9 | `LibraryService`/`LibraryManager` lifecycle, checksummed `.pimio-backup`, restore rebuilds caches, Library Manager dialog | `app.library_manager` | [library-service-api.md](../library-service-api.md) |
| LORE 0.14 | Pin moved 0.9.0 → 0.14.0 (portable arm64 Linux build); 0.9.0 fan-out and killed-commit allowances removed; #190/#191 allowances re-gated; LORE user config isolated in CTest; migration fixture retired under the alpha policy | `lore.faults`, `lore.server_promotion`, `lore.binary_content` | [lore-0.14-upgrade.md](lore-0.14-upgrade.md) |
| 8 | Staged edits with Save/Cancel; ExifTool embedded XMP writes (no sidecars) verified on readback; one-revision commit with rollback; crop/rotation recipes and derivative export | `metadata.embedded_write`, `editing.metadata_save`, `editing.image_recipes`, `lore.binary_content` | [0007](../decisions/0007-embedded-metadata-writes.md) |
| M0 | Apache-2.0 source-license decision; libumm v0.3.0 verification spike; U15 zero-byte behavior filed upstream | CI run [47013286956](https://github.com/dtmland/pimio/actions/runs/47013286956), [dtmland/libumm#138](https://github.com/dtmland/libumm/issues/138) | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M1 | libumm 0.3.2 pin and link in every build context | `metadata.umm_link`, build contracts | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M2 | libumm-free canonical core model; record schema 3 | `core.serialization`, `core.contracts` | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M4 | Canonical projection fields and non-canonical metadata search | `projection.metadata` | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M5 | libumm writes with embedded-first policy, managed sidecar commits, readback and rollback | `metadata.embedded_write`, `editing.metadata_save` | [0007](../decisions/0007-embedded-metadata-writes.md), [0008](../decisions/0008-libumm-metadata-engine.md) |
| M6 | Canonical editor, read-only metadata inspector, libumm access reasons and conflict selection | `app.smoke`, `editing.metadata_save` | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M7 | Runtime ExifTool path, first-run gate, packaged notices/helper and GPL source offer | `settings.store`, build contracts, release archive layout checks | [0008](../decisions/0008-libumm-metadata-engine.md) |

Increment 8 CI evidence: run
[`34595938015`](https://github.com/dtmland/pimio/actions/runs/34595938015)
(commit `b699315`) passed Linux, Windows, and macOS. The Local Linux container
job is excluded from CI and must be run manually.

Known follow-ups from completed increments (not blocking their status):
crop has a session API but no rubber-band control; derivative export has no
dedicated dialog; manual field-notes entries for Save are not yet in
[manual-testing.md](manual-testing.md).

## Remaining work

### libumm metadata migration (M0–M8) — In progress

[Decision 0008](../decisions/0008-libumm-metadata-engine.md) replaces the
built-in reader (Increment 5) and the ExifTool writer (Increment 8) with
libumm. The migration also moves the metadata model to libumm canonical
properties, which are cross-media first. Every non-canonical field is shown
read-only. The increments are in [libumm-migration.md](libumm-migration.md),
and gaps go to [libumm-upstream-requests.md](libumm-upstream-requests.md).
The plan was revised on 2026-12-02 for libumm
[v0.3.0](https://github.com/dtmland/libumm/releases/tag/v0.3.0): the blocking
upstream requests (concurrency, capability reasons, technical fields,
cancellation, selective reads, shift helpers, durable writes) are delivered,
so M0 is now a verification spike and M1 adopts the 0.3.0 pin. Increments
9–12 build on the migrated model. The M0 maintainer decisions are resolved: pimio source is Apache-2.0
(2026-12-03), ExifTool is located at runtime with a required user
configuration step (0008 §7), sidecar merging follows libumm and sidecars are
library items (0008 §5), and writes use embedded storage wherever available
with libumm-written sidecars only where there is no embedded writer (0007).
M0–M2 and M4–M6 are implemented. M3's adapter, parser removal,
batched/selective scan reads, and shared metadata worker are in place; M3 and
M7 remain in progress pending multi-platform CI confirmation. M7 now probes
ExifTool before the first scan, provides the path setting and doctor status,
installs libumm's acquisition helper and legal notices, and creates a GPL
corresponding-source offer without bundling ExifTool or Perl.

### Increment 9 — Timestamp repair and organization — Not started

Batch timestamp shift, ordered redistribution, drag/drop reordering,
timezone suggestions, and related groups. Organization today is scan/watch
plus metadata search and filtering.

### Increment 10 — Video playback, trim, and scene suggestions — Not started

Video today is thumbnail/frame extraction only. Missing: playback adapter,
trim recipe application, stream-copy eligibility, scene suggestions.

### Increment 11 — Basic location — Not started

Existing GPS is read. Missing: manual assignment/correction UI, undo, and an
optional map-provider adapter.

### Increment 12 — Resilience, performance, packaging, RC — In progress

Landed: unsigned release archives from `.github/workflows/release.yml` with
Qt, LORE, libumm notices and corresponding source (ExifTool is not bundled),
launchers, `pimio-doctor`, layout
verification, and packaged offscreen launch smoke on all three platforms;
shared packaging assets under `packaging/`; extensive fault and recovery
coverage from earlier increments.

Still required for Complete:

- Library-health UI for roots, watchers, jobs, conflicts, disk space, and cache.
- Resource limits and measured large-library responsiveness with published
  results.
- Completed dependency/legal review against
  [../dependency-bom.md](../dependency-bom.md) (including HEVC patent and
  notice obligations, and GPL-3.0 conveyance with corresponding source for
  libumm/Exiv2) and platform policy confirmation in
  [../supported-platforms.md](../supported-platforms.md).
- Full manual platform checklist sign-off. Signing and notarization remain
  separate release operations.
- Resolution of the promotion alpha risk, or an explicit decision to ship 1.0
  with it ([EpicGames/lore#191](https://github.com/EpicGames/lore/issues/191)
  is still present on 0.14.0; see
  [lore-upstream-issues.md](lore-upstream-issues.md)).

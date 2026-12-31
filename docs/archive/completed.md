# Completed increments: outcome and evidence

> Historical test names and CI evidence, not a list of tests to run today.
> See the [status board](../plan/progress.md) for open work and the
> [testing guide](../testing.md) for current commands.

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
| 5 | Original metadata reader and search; reader superseded by M3 | `metadata.golden`, `projection.metadata` | [0002](../decisions/0002-metadata-adapter.md) (superseded) |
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
| 8 | Staged edits with Save/Cancel, verified metadata writes, one-revision commit with rollback, crop/rotation recipes and derivative export; original write adapter superseded by M5 | `metadata.embedded_write`, `editing.metadata_save`, `editing.image_recipes`, `lore.binary_content` | [0007](../decisions/0007-embedded-metadata-writes.md) |
| M0 | Apache-2.0 source-license decision; libumm v0.3.0 verification spike; U15 zero-byte behavior filed upstream | CI run [47013286956](https://github.com/dtmland/pimio/actions/runs/47013286956), [dtmland/libumm#138](https://github.com/dtmland/libumm/issues/138) | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M1 | libumm 0.3.2 pin and link in every build context | `metadata.umm_link`, build contracts | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M2 | libumm-free canonical core model; record schema 3 | `core.serialization`, `core.contracts` | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M3 | libumm reader, selective batch scans, shared worker and removal of built-in parsers | `metadata.golden`, `metadata.umm_reader`; [three-platform CI](https://github.com/dtmland/pimio/actions/runs/47491359085) | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M4 | Canonical projection fields and non-canonical metadata search | `projection.metadata` | [0008](../decisions/0008-libumm-metadata-engine.md) |
| M5 | libumm writes with embedded-first policy, managed sidecar commits, readback and rollback | `metadata.embedded_write`, `editing.metadata_save` | [0007](../decisions/0007-embedded-metadata-writes.md), [0008](../decisions/0008-libumm-metadata-engine.md) |
| M6 | Canonical editor, read-only metadata inspector, libumm access reasons and conflict selection | `app.smoke`, `editing.metadata_save` | [0008](../decisions/0008-libumm-metadata-engine.md) |

Increment 8 CI evidence: run
[`34595938015`](https://github.com/dtmland/pimio/actions/runs/34595938015)
(commit `b699315`) passed Linux, Windows, and macOS. The Local Linux container
job is excluded from CI and must be run manually.

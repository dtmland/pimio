# libumm Metadata Migration Plan

> Historical migration design and results. See [current status](../plan/progress.md)
> for M7–M8 acceptance and [decision 0008](../decisions/0008-libumm-metadata-engine.md)
> for the metadata contract.

This plan moves every metadata read and write in pimio onto
[libumm](https://github.com/dtmland/libumm). The decision record is
[0008](../decisions/0008-libumm-metadata-engine.md). Gaps found in libumm are
tracked in [libumm-upstream-requests.md](../plan/libumm-upstream-requests.md).

**Revised 2026-12-04 for libumm v0.3.2.** The feature requests that this plan
was blocked on (U1, U2, U4, U5, U7–U14) are delivered in
[v0.3.0](https://github.com/dtmland/libumm/releases/tag/v0.3.0), with limits
recorded in the upstream-requests file; U15's cross-platform zero-byte error
was fixed in [v0.3.1](https://github.com/dtmland/libumm/releases/tag/v0.3.1).
U3 (video technical values without ExifTool) and U6's embedded writes are not
delivered. U16 (cross-media getter transpositions) and U17 (multi-carrier
conflict resolution) are delivered and adopted in v0.3.2. The current Pimio
pin and implementation target is v0.3.2. The M0 spike verified v0.3.0
behavior; follow-up CI on v0.3.1 passed on Linux, Windows, and macOS.
Local v0.3.2 verification passes the metadata, editing, core, projection,
and app suites using distro Qt 6.4.2.

Each increment below (M0–M8) is sized for one implementation session. Each
one leaves `main` green and pushable. The increments are inserted before the
remaining v1 increments 9–12, which depend on them. See
[pimio-v1-implementation.md](../plan/pimio-v1-implementation.md) and
[progress.md](../plan/progress.md).

## Implementation complexity ranking

Rank 1 is the lightest session, 5 the heaviest. Risk notes show what can
make a session overrun; split it if it does.

| Inc | Rank | Why | Main risk |
| --- | --- | --- | --- |
| M8 | 1 | Cleanup and docs | Hidden references to removed code |
| M0 | 2 | Docs plus a throwaway spike | Measurements on three platforms; ExifTool-less behavior |
| M2 | 3 | Pure model and JSON rewrite, no libumm calls | Wide ripple through core, fakes and contracts |
| M4 | 3 | Projection columns and FTS from the new model | Schema change, rebuild tests, non-canonical FTS needs full reads |
| M7 | 4 | Packaging in all contexts, notices, first-run ExifTool check | Four build contexts, Windows Sandbox, GPL source offer |
| M1 | 4 | Pin in all four build contexts with contracts | Static Exiv2/Expat/zlib prerequisites; local container rebuild |
| M6 | 4 | Canonical editor, "All metadata" panel, conflict UI, gating | QML and accessibility work; U16/U17 adopted in v0.3.2 |
| M3 | 5 | Reader adapter, worker pool, `readMany`/selective reads, upcasts; deletes the built-in reader | Concurrency and cancellation; rewriting the golden tests |
| M5 | 5 | Writer adapter, sidecar writes committed with the original in one LORE revision, durable and cancel semantics | Save/rollback rules, library-item handling of sidecars, ExifTool-dependent tests |

Suggested order stays M0 to M8. M3 and M5 are the sessions most likely to
need splitting (for example M3a adapter and tests, M3b worker pool and
`readMany`).

## Ground rules (apply to every increment)

1. **No reinvention.** If a step would need pimio to parse a container, map a
   tag, cast between photo and video, merge sidecars, detect conflicts, or
   choose a backend, stop. Record the need in the upstream-requests file and
   request it from libumm. Do not implement it in pimio.
2. **Canonical first, cross-media first.** New metadata features are written
   against libumm canonical ids and cross-media accessors. A feature defined
   only for photos or only for videos needs a stated reason, for example
   "libumm maps it only in one domain" with an upstream request linked.
3. **Edit only canonical properties; read everything.** pimio writes only
   canonical properties. It shows every non-canonical entry libumm reads, as
   read-only.
4. **Capabilities come from libumm.** pimio keeps no file-extension or format
   tables for metadata. It uses `umm::capabilities` /
   `capabilitiesForType` for per-type overviews and `umm::propertyAccess` /
   `propertyAccessAll` for per-property read/write decisions, and reports
   libumm's `AccessReason` when something is unavailable.
5. **libumm types stay inside `src/metadata/`.** `pimio::core`, projection,
   editing, app, and QML depend on pimio's own canonical model. Tests above the
   metadata module keep using fakes.
6. **One pin.** The current libumm version (0.3.2), URL, and SHA-256 live only
   in `cmake/PimioUmm.cmake`. v0.3.x is a pre-release and its C++ ABI is not
   stable (`SOVERSION` 0.3), so each pin bump is a deliberate change that
   reruns the adapter tests; `AccessReason` strings are stable only within a
   minor version. Every build context consumes that file. See the
   build rules in `.github/copilot-instructions.md`.
7. **Use delivered libumm APIs, not substitutes.** Read through
   `umm::readMany` with `ReadOptions::properties`, honor `CancelToken` and
   deadlines, write with `WriteOptions::durable`, and use `umm::shift`,
   `umm::payloadDigest`, `umm::diff`, and `importTrack`/`matchTrack` where the
   feature needs them. Do not write pimio equivalents.
8. **Alpha data policy.** Projection schemas, LORE record JSON, and backups
   may change format. Note the break in the PR description; do not add
   migration code.

## Inventory: what is thrown away, retrofitted, or kept

| Area | Today | After migration |
| --- | --- | --- |
| `src/metadata/src/{image_reader,tiff_reader,iso_bmff_reader,xmp_reader,media_signature,field_set}` | Built-in parsers | **Deleted** |
| `BuiltinMetadataReader` | Implements `core::MetadataReader` | **Replaced** by `UmmMetadataReader` (libumm adapter) |
| `ExifToolMetadataWriter` | ExifTool JSON import | **Replaced** by `UmmMetadataWriter` (`umm::write`, libumm-selected embedded/sidecar policy) |
| Sidecar precedence (`UserEdit > Sidecar > Embedded`) | In pimio | **Deleted**; libumm `merge_sidecar` and resolution |
| libumm `Metadata::technical()` | n/a | **Used** for camera make/model/lens, orientation, and pixel size (typed, with source keys); no pimio tag parsing |
| `core::MediaMetadata` fixed fields | caption/rating/tags/camera/… | **Retrofitted** into a canonical property model plus a read-only non-canonical entry list; libumm-free |
| `core::MetadataConflict` | pimio-computed | **Retrofitted** to carry libumm resolution/sources |
| `core::MetadataReader` / `MetadataWriter` boundaries | Present | **Kept**, with signatures updated to the canonical model and capabilities |
| `core::CaptureTime` | Wall clock + optional offset | **Kept**; filled from canonical `dateCreated` (libumm partial-precision `DateTime`); FS-time fallback stays in pimio |
| `editing::MetadataEditService` | Stages caption/rating/tags | **Retrofitted** to stage canonical property edits; fingerprint check, readback, and one-revision commit kept |
| `scan::Scanner` | Calls the reader if `supports()` | **Kept**; calls go through one metadata worker (0008 §8) |
| Projection columns + FTS | camera/rating/caption/lat-lon | **Retrofitted** to canonical-derived columns plus an FTS column for non-canonical text |
| `DetailView.qml` editor | Caption/rating/tags | **Retrofitted** to a canonical editor plus a read-only "All metadata" panel |
| `cmake/PimioExifTool.cmake`, ExifTool in archives | Bundled | **Retained**; libumm configures the bundled runtime, with optional override |
| `tests/metadata/tst_metadata_golden.cpp` | Golden tests of parsers | **Rewritten** as adapter tests against libumm |
| `tests/metadata/tst_metadata_write.cpp` | ExifTool round trip | **Rewritten** for `umm::write` round trip |
| `tools/fixture_generator` EXIF builder | Writes fixtures | **Kept** (fixture independence is still useful) |
| `tests/support` `FakeMetadataReader` | Fake | **Kept**, updated to the new model |

## Increments

### M0 — Decisions, licensing, and verification spike (docs + throwaway branch)

- The maintainer decisions in 0008 §5–7 and 0007 are resolved. The source
  license and its binary-distribution distinction are recorded here:
  - **Pimio source license: decided 2026-12-03.** Use Apache-2.0, following
    libumm's source-license pattern. Binaries containing Exiv2 are still
    conveyed under GPL-3.0. The root `LICENSE` was added in this increment;
    this is a source-license choice, not a change to the binary conveyance
    requirements in 0008 §6 and `dependency-bom.md`;
  - **ExifTool: original decision (2026-12-02).** v0.3.0 reads no video (Exiv2 video
    build is off) and no HEIC/HEIF (Exiv2 reads are rejected) without
    ExifTool. See "New findings" in
    [libumm-upstream-requests.md](../plan/libumm-upstream-requests.md). The
    maintainer initially chose runtime discovery without bundling. That
    decision was superseded on 2026-12-04: pimio bundles ExifTool and still
    checks for a working backend before scanning (0008 §7);
  - the sidecar policy: **decided 2026-12-03** (0008 §5): `merge_sidecar =
    true` everywhere; written sidecars commit to LORE with their original in
    one revision; sidecar `.xmp` files are library items. Follow libumm's
    lead on sidecars generally;
  - the write policy: **decided 2026-12-02** (0007): embedded wherever libumm
    supports it (including RAW), libumm-written sidecars only where libumm has
    no embedded writer (BMP, MKV, AVI, WAV, ASF; libumm U6). Verify RAW
    embedded writes with real RAW samples in M5; M0's synthetic RAW fixture
    was not recognized by libumm;
- Spike on a throwaway branch: link libumm v0.3.0 with FetchContent in a
  scratch target. The documented v0.3.0 behavior is taken as the starting
  point; verify the following on all three CI platforms, with and without
  ExifTool:
  1. `umm::read` on each fixture in `tests/fixtures` (canonical and
     non-canonical types, including BMP, MKV, AVI, and WAV if available), and
     the HEIC/HEIF `unsupported_capability` behavior without ExifTool;
  2. `Metadata::technical()` for camera make/model/lens, orientation, and
     pixel size on JPEG, RAW, HEIC, and MP4/MOV, and the `videoTechnical`
     upcast for video duration, frame size, and audio;
  3. build time, binary size, and MSVC/Clang/GCC warnings, including whether
     libumm's private Exiv2 build needs system zlib/expat;
  4. concurrent `umm::read` behavior with `ExifToolConfig::max_processes`
     of 1, 2 and 4, and that Exiv2 reads serialize (U1);
  5. cost per file of full reads versus `ReadOptions::properties` and
     `umm::readMany` on a large fixture set (U10);
  6. cancellation latency with `CancelToken` (U9) and `durable` write cost
     (U11).
- Record the findings in the upstream-requests file. Only gaps not already
  in the tracker are filed upstream (candidates: an Exiv2-only video path,
  embedded writes for the sidecar-only types, measured `readMany` gains).
  The ready-to-file text for U1–U14 in
  [libumm-feature-requests.md](libumm-feature-requests.md) is historical; U15
  was filed and resolved by v0.3.1.
- **Done:** the decisions above are recorded, the spike results are recorded,
  and the newly found zero-byte behavior was filed as
  [dtmland/libumm#138](https://github.com/dtmland/libumm/issues/138). M0 is
  complete; M3 retains the empty-media regression expectation without a
  Pimio-side workaround.

#### M0 spike results

The temporary spike passed on Linux, Windows, and macOS in CI
([run 47013286956](https://github.com/dtmland/pimio/actions/runs/47013286956)),
with and without ExifTool. The fixture corpus contains 23 files; it has no
BMP, MKV, AVI, WAV, ASF, or real RAW samples.

- **Fixture reads:** with ExifTool, Linux/macOS read 18/23 and Windows 19/23;
  without ExifTool, Linux/macOS read 15/23 and Windows 16/23. The only extra
  Windows success is the zero-byte JPEG, now tracked as U15. HEIC/HEIF reads
  without ExifTool returned the documented `unsupported_capability`.
- **Technical metadata:** the synthetic MP4 `videoTechnical` upcast returned
  duration 5 seconds, frame size 1920x1080, and orientation 1 on all three
  platforms with ExifTool. Without ExifTool, the upcast returned no properties.
  The selected JPEG had make, model, orientation, and pixel size; its lens
  model was absent.
- **Build:** clean scratch builds took about 77 seconds on Linux, 87 seconds
  on macOS, and 179 seconds on Windows. Probe binaries were 6,177,368,
  4,297,608, and 3,286,528 bytes respectively; these are not product-size
  estimates. The Linux build also passed with system Expat/zlib discovery
  hidden, exercising libumm's FetchContent copies. Nonfatal dependency
  warnings appeared on Linux and macOS.
- **Concurrency and selective reads:** 16 concurrent reads completed without
  failures for Exiv2 and ExifTool at process counts 1, 2, and 4. ExifTool
  timings showed no consistent gain from increasing its process count, so
  retain the default `max_processes = 1`. Selective `readMany` results varied
  across platforms and backends on this small corpus; they do not justify a
  general speedup claim.
- **Cancellation and durable writes:** cancellation after the first
  `readMany` callback returned `cancelled` for both backends on all platforms.
  ExifTool cancellation took 81–237 ms in these runs; Exiv2 completed in under
  1 ms. Five durable embedded title writes per platform succeeded and
  readback verified the saved value. Average write times were about 1.1–1.3 ms
  on Linux, 4.5–6.7 ms on macOS, and 12.0–12.4 ms on Windows; these small-fixture
  timings are not product performance estimates.

- **v0.3.1 regression verification:** after upstream resolved U15, the Pimio
  CI run on v0.3.1 passed on Windows, Linux, and macOS, including
  `metadata.golden`'s empty-JPEG `corruptData` assertion
  ([run 47132511102](https://github.com/dtmland/pimio/actions/runs/47132511102)).

### M1 — Build integration of the libumm pin in every context

- Add `cmake/PimioUmm.cmake` to hold the single libumm pin (version, URL,
  SHA-256) and `pimio_acquire_umm()`. The current pin is libumm 0.3.2, source
  archive `libumm-0.3.2-src.tar.gz` with the SHA-256 from the release
  `SHA256SUMS` (recorded in the upstream-requests file). It uses FetchContent
  with `URL_HASH`, `BUILD_SHARED_LIBS OFF`, and `UMM_BUILD_TESTS OFF`, and
  links `umm::umm`. The original M1 pin was 0.3.0; it was updated after the
  U15 fix was released and verified in Pimio CI, then updated to 0.3.2 to
  adopt U16 and U17.
  Follow umm's `CMakeLists.txt` and its `tools/build/libumm.env` pattern,
  adapted to pimio's rule that pins live in `cmake/`. Use
  `UMM_REQUIRE_EXIV2=ON`; leave `UMM_REQUIRE_EXIFTOOL` OFF at configure time
  (ExifTool is located at runtime, never required to build). Set
  `UMM_TIER_B` OFF. libumm needs CMake >= 3.24 and C++20.
- Optionally add `PIMIO_USE_SYSTEM_LIBUMM` (`find_package(umm CONFIG)`), the
  equivalent of umm's `UMM_CLI_USE_SYSTEM_LIBUMM`.
- Add libumm's build prerequisites to `tools/build/linux-packages.txt`.
  libumm's install guide says the static build installs a private Exiv2 and
  fetches Expat 2.6.4 and zlib 1.3.1 with FetchContent, and that Windows needs
  Perl separately. Verify whether any system `zlib1g-dev`/`libexpat1-dev`
  or `perl` is still needed on Linux/macOS, and only add what is proven
  necessary. Confirm Windows needs (Perl is already provisioned by
  `pinned.ps1`) and macOS needs. Pin drift: the Exiv2/Expat/zlib/ExifTool
  pins belong to libumm; pimio must not repeat them.
- Add a build contract in `tests/build/test_build_contracts.py`. It asserts
  that the pin exists once, that `CMakeLists.txt` includes it, and that no
  workflow or local harness repeats the literal.
- Build in CI, Release, Local Linux (container rebuilt), and Local Windows
  (Windows PowerShell 5.1 readers, plus a Sandbox run if available).
- Nothing calls libumm yet; the library is only linked into `pimio_metadata`.
- **Done when:** all contexts build with libumm, build contracts pass, and
  `docs/build-architecture.md` describes the pin.
- **Done (2026-12-03):** `cmake/PimioUmm.cmake` holds the pin and
  `pimio_acquire_umm()`; `PIMIO_USE_SYSTEM_LIBUMM` is provided. `pimio_metadata`
  links `umm::umm` and exposes `linkedUmmVersion()`, checked by
  `metadata.umm_link`. No new system packages: M0 showed FetchContent copies
  of Expat/zlib suffice. Because FetchContent needs only CMake, no workflow or
  harness change was required.

### M2 — Canonical metadata model in core

- Replace the fixed fields of `core::MediaMetadata` with a libumm-free model:
  - canonical values keyed by libumm property id;
  - a domain value (photo/video/unknown);
  - per-property resolution and sources (embedded/sidecar, conflict);
  - a read-only list of non-canonical entries `{family, key, value}`.
- Provide typed cross-media getters for the properties pimio uses everywhere:
  `dateCreated`, `title`, `description`, `headline`, `keywords`, `rating`,
  `creator`, `locationCreated` (GPS), and `locationShown`. They are named after
  libumm's accessors, not pimio's old names (caption/tags).
- JSON round-trip for LORE records and backups. Alpha policy applies, so the
  old record format is not read.
- Update `FakeMetadataReader`, `core.serialization`, and `core.contracts`.
- **Done when:** core and its consumers compile against the new model using
  fakes, and the old field names are gone.
- **Done (2026-12-03):** `MediaMetadata` is now libumm-free and stores canonical
  properties with resolution/source data, metadata domain, typed technical
  values, and read-only non-canonical entries. Its typed cross-media accessors
  cover the properties used by pimio; serialization and all current consumers
  use the new model, with the old fixed metadata fields removed. The serialized
  record schema is now version 3 and intentionally breaks alpha-era record
  data; no migration path is provided.

### M3 — libumm read adapter replaces the built-in reader

- Add `UmmMetadataReader : core::MetadataReader`. It calls `umm::read`
  (`readMany` for scans), converts canonical values, the unmapped view, and
  `Metadata::technical()` into the M2 model, and maps `umm::ErrorCode`
  (including `cancelled` and `deadline_exceeded`) to `core::ErrorCode`.
  `supports()` comes from `umm::capabilities` and is true when libumm can
  read anything at all.
- Scans read with `ReadOptions::properties` (the canonical ids plus
  `technical.*` pseudo-ids) through `umm::readMany`, so first scans avoid
  full reads. A full read (`dumpAll()`/`dumpUnmapped()`) runs on demand for
  the "All metadata" panel and for the FTS non-canonical column (M4), which
  needs full reads. Video duration/size and legacy sources use
  `ReadOptions::upcast` (`videoTechnical`, and optionally `windowsXP`,
  `pngText`, `quickTimeUserData`, `hierarchicalKeywords`; `regionsPeople`
  later), whose values carry `cast:<group>` provenance.
- Add a metadata worker pool (0008 §8). It bounds libumm calls for scan,
  watch, and Save, passes a `CancelToken` and a deadline, and sets
  `ExifToolConfig::max_processes` from the M0 measurements. Exiv2 reads stay
  serialized inside libumm (U1); pimio must not assume more parallelism than
  the ExifTool pool provides. `configureExifTool` is called once at startup
  and again only when the user changes the path (it applies to later calls).
- Delete `BuiltinMetadataReader`, the parsers, and their private headers. Update
  `library_session.cpp`.
- Rewrite `metadata.golden` as adapter tests over the fixture corpus. They
  cover canonical values for photo and video, cross-media equivalence (the
  same canonical getters on JPEG and MP4), non-canonical entries present and
  read-only, non-canonical-only types (for example BMP), and libumm conflicts
  surfaced.
- ExifTool-dependent assertions (video, HEIC/HEIF, `videoTechnical`) are
  skipped with a visible reason when libumm reports `backend_unavailable` or
  `unsupported_capability`. CI installs ExifTool (see M7) so that they
  run there.
- **In progress (2026-12-03):** `UmmMetadataReader` is wired into production
  scanning and reads canonical values, unmapped entries, technical metadata,
  video technical upcasts, and libumm conflict reports. `metadata.umm_reader`
  covers JPEG/video reads, sidecar merging, and stable error mapping. Direct
  reads are full reads; scan refreshes now use selective `umm::readMany`
  batches. A conflict report adds a second libumm read only when a property
  is conflicted. All Pimio-side libumm entry points now dispatch synchronously
  through one metadata-module worker thread, shared by scan, watch-reconcile,
  and Save readback calls; concurrent adapter entry is covered by
  `metadata.umm_reader`.
- **Done (2026-12-04):** `BuiltinMetadataReader` and the built-in parsers are
  deleted, and `metadata.golden` is rewritten as adapter tests over the
  fixture corpus (ExifTool-dependent cases skip with libumm's reason). The
  write test now rereads through `UmmMetadataReader`. libumm's behavior
  differs from the old reader in these ways, which the tests record:
  empty and non-media files with a `.jpg` extension report `corruptData`
  (not `unsupportedMedia`), the garbage-EXIF fixture is rejected as
  unrecognized media instead of read with a warning, and a sidecar that
  records the same instant as the embedded block yields no conflict. The
  scanner still indexes unreadable files with a warning. `readMany`/selective
  scan reads and a shared metadata worker are now in place.
- **M3 follow-up (2026-12-03):** the scan boundary now batches metadata reads
  for supported files whose identities require refresh. The libumm adapter
  uses `umm::readMany` with the registry's canonical ids and all
  `technical.*` pseudo-ids, preserves per-file outcomes and input order, and
  maps scan cancellation to libumm's `CancelToken`. The single-file `read()`
  remains a full read for the on-demand metadata view. A shared metadata
  worker serializes all Pimio-side libumm entry points; scan and watch use it
  through `UmmMetadataReader`, and Save readback uses the same adapter.
- **Acceptance:** scanning goes through libumm, and `metadata.*` tests passed
  on Linux, Windows, and macOS in
  [CI run 47491359085](https://github.com/dtmland/pimio/actions/runs/47491359085).

### M4 — Projection and search on canonical properties

- Projection columns are derived from canonical getters: capture time,
  rating, `locationCreated` GPS, and keywords. Camera filters and sizing use
  the typed `Metadata::technical()` values (camera make/model/lens,
  orientation, pixel size); read-only data may still be indexed. Video
  duration and frame size come from the `videoTechnical` upcast, and are
  absent, with libumm's reason, when ExifTool is missing.
- FTS5 indexes canonical text (title, description, headline, keywords,
  creator) plus a column for non-canonical text values. This lets users find
  files by any metadata they can see.
- Filters behave the same for photos and videos.
- **Done (2026-12-03):** the projection derives its browse fields from the
  canonical accessors and libumm technical values. FTS5 now covers title,
  description, headline, keywords, creator, read-only non-canonical text
  values, and file names. A projection migration recreates the FTS index and
  clears its state token so startup rebuilds it from durable records. Tests
  verify the canonical search fields, the same canonical title query matching
  both a photo and a video, and read-only non-canonical text search. All
  projection tests pass.

### M5 — Write path via `umm::write`

- Add `UmmMetadataWriter : core::MetadataWriter`. It checks each changed
  canonical property with `propertyAccess`: use `embedded_only` when writable,
  otherwise use `sidecar_only` only when libumm reports it writable. It never
  retries a failed embedded write as a sidecar. Call `umm::write` with
  `WriteOptions::durable = true` and a `CancelToken`. Check `WriteReport` and reread with
  `UmmMetadataReader`. Whether a property can be written comes from
  `umm::propertyAccess(path, id, policy)` and replaces `supportsEmbeddedWrite`;
  `dry_run` previews the keys. A write that has
  already renamed reports success even if cancelled, and a post-rename flush
  failure reports `io_write_failed` with the file already replaced, so Save
  always rereads before deciding. Legacy tags (XP*, UserComment, PNG text,
  `lr:hierarchicalSubject`) are never rewritten by canonical writes (F12);
  show that disagreement as a conflict, do not fix it in pimio.
- Retrofit `MetadataEditService` to stage edits to canonical properties. The
  fingerprint check, the single LORE revision per Save, and reset on failure
  are kept.
- Delete `ExifToolMetadataWriter`.
- Rewrite `metadata.embedded_write` and `editing.metadata_save`:
  - round trips on JPEG, PNG, and TIFF (Exiv2 path);
  - MP4 (ExifTool path, skipped with a reason if ExifTool is absent);
  - checks that non-canonical entries are preserved byte-for-value after a
    canonical write;
  - RAW and HEIC embedded writes with `embedded_only` where libumm supports
    them;
  - types without an embedded writer use a libumm paired `.xmp` via
    `StoragePolicy::sidecar_only` only when `propertyAccess` reports the
    changed property writable; BMP confirms this can be property-specific
    (for example, `iptc.photo.imageRating` is sidecar-writable);
  - checks cancellation and `durable` failure behavior (reread decides).
- **Done when:** Save writes canonical properties for photos and videos
  through libumm only.
- **Implemented:** Save now uses libumm's property-level embedded/sidecar
  capability, writes canonical values with libumm's cross-media keyword and
  creator setters, verifies the reported write and readback, and stages a
  returned `.xmp` sidecar as a managed item in the same LORE revision as its
  original. Focused write tests cover JPEG, PNG, TIFF, MP4, and BMP sidecar
  writes; a Save test confirms the sidecar and original commit together. The
  committed HEIC sample has no media payload, so it cannot validate an HEIC
  write; no real RAW/HEIC write sample is currently in the fixture corpus.
  With v0.3.2, the reader uses libumm's cross-media keyword/creator getters
  for typed display and projection while retaining the raw registered
  canonical values. The `accessorValue` snapshot is serialized with each
  relevant canonical property; no Pimio-side transposition is added. Recreate
  alpha test libraries to populate the new snapshots; no migration is provided.

### M6 — UI: canonical editor, read-only "All metadata", capability gating

- Change the DetailView editor to edit canonical properties through
  cross-media labels (Title, Description, Keywords, Rating, Creator, Date
  created, Location). The same editor serves photos and videos.
- Add a collapsible **All metadata** inspector. It lists every non-canonical
  entry grouped by family, read-only, and can be copied. For types without a
  canonical mapping it is the only metadata panel.
- Display conflicting values and sources with "choose value". Save passes
  the chosen raw canonical value to libumm's `resolveConflict` with
  `durable = true`, reconciles existing contributing carriers only, and
  verifies a fresh read before committing.
- Controls are enabled from `umm::propertyAccessAll(path)` and disabled with
  libumm's `AccessReason` text when unavailable (`backend_unavailable`,
  `container_read_only`, `policy_requires_sidecar`, `no_mapping_for_type`,
  `property_read_only`). "Install ExifTool to read or edit video and HEIC
  metadata" is one such reason.
- Add manual-testing entries for these behaviors.

**M6 implementation status:** The canonical editor, read-only inspector,
per-property capability gating, and conflict selection are implemented.
The v0.3.1 U17 blocker is resolved by adopting v0.3.2. Changed originals and
libumm-reported sidecars commit in one checkpoint, with readback metadata
stored in the durable records. A failed Save restores both carriers and
retains the original staged choice for retry. Automated tests cover choosing
each title candidate (including the current value), multi-keyword video and
creator display, raw canonical type preservation, and rollback/retry.
Manual platform sign-off remains in MT-6.8/6.9.

### M7 — Packaging, ExifTool discovery, notices, corresponding source

- Bundle pimio's pinned ExifTool script on Linux/macOS, and its matching
  checksum-verified Windows portable distribution. The bundled version is
  13.64; libumm's helper uses its own 13.59 pin for tests. Use Perl from the user's
  PATH on Linux/macOS, not a build-host path; Windows needs no separate Perl.
  The build rule is shared by all contexts (0008 §7).
- Add the required first-run ExifTool check: probe the configured or
  discovered ExifTool, block the first scan until it works or the user
  explicitly continues without it, and show libumm's reason per affected
  file afterwards.
- Follow libumm's "Shipping an application that links libumm" guide
  (`docs/sysadmin/install.md`) for notices, corresponding source (Exiv2
  0.28.9, Expat 2.6.4, zlib 1.3.1 tarballs ship with the release), and
  ExifTool discovery, except that pimio bundles ExifTool by maintainer decision.
- Add a pimio setting for the ExifTool path, passed to `configureExifTool`;
  a changed path applies to later calls without a restart.
  `pimio-doctor` reports ExifTool status and libumm capabilities and points
  to libumm's `tools/get-exiftool` helpers.
- CI installs ExifTool for tests, using the libumm/umm `get-exiftool` script
  with the ExifTool pin libumm records (13.59 for v0.3.2). That way
  ExifTool-dependent tests run on all platforms.
- Ship libumm's `share/doc/libumm/` (LICENSE, NOTICE.md,
  THIRD-PARTY-NOTICES.md, licenses/, corresponding-source.json) in every
  archive. Add pimio's `LICENSE` and a GPL-3.0 source offer, or a source
  archive with the release. Update `packaging/README-*.txt`.
- **Done when:** release archives contain the bundled runtime and notices,
  packaged smoke tests probe it without configuration, and missing-backend
  degradation is verified on each platform.
- **In progress:** implementation and three-platform CI tests are in place
  ([run 47491359085](https://github.com/dtmland/pimio/actions/runs/47491359085)).
  Release-archive smoke tests for the bundled runtime remain to be verified
  on all three platforms; the successful CI run is not release evidence.

### M8 — Cleanup and documentation pass

- Remove stale descriptions of the built-in reader or ExifTool writer from
  code, tests, and current documentation; keep clearly historical references.
- Mark 0002 superseded in fact, and update migration increment statuses in
  `progress.md` only as their acceptance evidence is available.
- Check the upstream-requests file: close resolved items and bump the libumm
  pin for any delivered ones. (U1–U14 are adopted by M1; the remaining gaps
  are U3, embedded writes for U6, and any new findings.)
- Run the repository metrics and refactor if needed.
- **In progress:** cleanup and status reconciliation are done. M7's
  release-archive acceptance remains open, so the migration is not yet
  marked complete.

## How the remaining v1 increments consume libumm

| v1 increment | Uses |
| --- | --- |
| 9 Timestamp repair | Read and write canonical `dateCreated` (photo and video via the same accessor). Batch shifts use `umm::shift` / `umm::withOffset` (U8), which keep partial precision, never invent an offset, and accept only zero shifts at year and year-month precision. Writes go through `umm::write`. |
| 10 Video | MP4/MOV canonical read/write through libumm (needs ExifTool for reads and writes). Duration, frame size, frame rate, and audio come from the `videoTechnical` upcast and `Metadata::technical()`; they are absent without ExifTool. Playback/trim stays with Qt Multimedia (media decoding, not metadata). |
| 11 Location | `locationCreated` (photo) / `locationShot` (video) GPS through the cross-media accessor; `locationShown` for depicted places. GPS-track import and capture-time matching use libumm's `importTrack`/`matchTrack`, not a pimio parser. Keys-role GPS and Composite GPS rules are libumm's. |
| 12 Packaging/legal | GPL-3.0 conveyance, libumm notices, corresponding source, bundled ExifTool and visible missing-backend recovery (0008 §7, applied in M7). |

# libumm Upstream Requests

pimio does not reimplement metadata behavior
([0008](../decisions/0008-libumm-metadata-engine.md) §1). When pimio needs
something libumm does not provide, it is recorded here, filed with
[dtmland/libumm](https://github.com/dtmland/libumm), and adopted by bumping
the libumm pin in `cmake/PimioUmm.cmake`. Workarounds are allowed only with
maintainer approval and a removal condition recorded here.

Pinned libumm version: **0.3.2** (pinned in
`cmake/PimioUmm.cmake` by [libumm-migration.md](libumm-migration.md) M1). This
is a GitHub pre-release,
[v0.3.2](https://github.com/dtmland/libumm/releases/tag/v0.3.2), source
archive `libumm-0.3.2-src.tar.gz`, SHA-256
`f11c619c268402a6be0ab3cc53146076c90afb259a0a384a78cffaaba1c42a5f`
(downloaded and verified against the release `SHA256SUMS`). v0.3.2 fixes
U16/U17; v0.3.1 fixes U15; U1–U14 were delivered in
v0.3.0. The v0.3.0 behavior review below was recorded on 2026-12-02 against
the libumm tag sources: `docs/feature-request-1.md` (the owner's U1–U14 status
table), `docs/developer/release-notes.md`, and `docs/supported-types.md`.

The text to send upstream — use case, evidence from the libumm source,
proposed API, and acceptance criteria, with no pimio references — is in
[libumm-feature-requests-upstream.md](libumm-feature-requests-upstream.md).
The internal copy, including interim notes, is in
[libumm-feature-requests.md](libumm-feature-requests.md). This table is the
status tracker.

Status words: **Delivered** (in v0.3.0, request closed once the pin is
adopted at M1; U15 was delivered in v0.3.1, U16/U17 in v0.3.2), **Delivered, limits** (in
v0.3.0 with recorded limitations that pimio must design around), **Open** (not
delivered; follow-up needed).
libumm's own wording is "Partial" for several rows; that is quoted where it
changes what pimio can rely on. The libumm owner accepted shipping v0.3.0
with those disclosed limitations, so they are not defects to re-file unless
pimio hits them.

| # | Need | Status against adopted v0.3.2 | What pimio uses | Remaining gap / design constraint |
| --- | --- | --- | --- | --- |
| U1 | Concurrent reads | **Delivered, limits.** Thread safety documented per entry point. ExifTool has a process pool (`ExifToolConfig::max_processes`, default 1); **Exiv2 stays serialized** (process-global XMP toolkit). Tested under TSan. | Call libumm from a bounded pool; set `max_processes` deliberately. The single metadata worker in M3 becomes a small pool, not a requirement. | Process-shutdown behavior is untested upstream. Exiv2 reads do not scale with threads. |
| U2 | Typed technical fields | **Delivered, limits.** `Metadata::technical()` / `TechnicalInfo` (camera make/model/lens, orientation, pixel size) with source keys, for JPEG, HEIC, RAW, MP4/MOV; selective `technical.*` ids. | Camera filters and sizing read `technical()`; no tag parsing. | No real-camera HEIC coverage upstream. Bundled Exiv2 fills no video technical values. Exposure and focal length stay unmapped (read-only view only). |
| U3 | Video technical without ExifTool | **Not delivered (by decision F10).** `videoTechnical` is an opt-in upcast (`ReadOptions::upcast`) for duration, frame size, frame rate, coding, audio sample rate/channels, orientation, and **requires ExifTool**. The Exiv2 video build is off. | Video duration/size come from the `videoTechnical` upcast with ExifTool. | Without ExifTool, MP4/MOV/MKV/AVI/WAV/ASF cannot be read at all (see "Exiv2-only builds" below). Open question for the maintainer: ExifTool is effectively required for video. |
| U4 | Capability with a reason | **Delivered, limits.** `umm::propertyAccess(path, id, policy)` and `propertyAccessAll(path)` return `AccessReason` (`ok`, `unknown_property`, `backend_unavailable`, `container_read_only`, `policy_forbids_sidecar`, `policy_requires_sidecar`, `property_read_only`, `no_mapping_for_type`). Reason strings stable within a minor version. | M5/M6 gate every editor control on `propertyAccess`; show libumm's reason. | Verified for a representative type/property/policy matrix, not every combination. Pin per minor version. |
| U5 | Read from bytes | **Delivered (bytes only).** `umm::read(std::span<const std::byte>, ReadOptions, file_type_hint)`. No incremental streams. No sidecar pairing for buffers. | Optional: read from a LORE blob without checkout. Not required. | Streams are not supported. ExifTool stages bytes in a private temp file. |
| U6 | Mappings for BMP/MKV/AVI/WAV/ASF | **Delivered, limits (sidecar-only).** These types read through ExifTool and are edited **only through a paired `.xmp` sidecar**; embedded writes are rejected. AVI/WAV/ASF now map canonical video properties; BMP and MKV have no canonical mapping. | Read-only view as before. | **Conflicts with decision 0007** (embedded writes, no sidecars). **Approved 2026-12-02 (0007):** libumm-written sidecars only where libumm has no embedded writer; embedded everywhere else. See "Sidecar-only types". |
| U7 | Packaging guidance | **Delivered.** libumm `docs/sysadmin/install.md` section "Shipping an application that links libumm": notices, corresponding source, ExifTool discovery, runtime reconfiguration (`configureExifTool` applies to calls that start after it returns; in-flight children retire when done), pool sizing. | M7 follows the API guidance but bundles ExifTool by maintainer decision (0008 §7). Changing the path no longer needs a restart. | Platform-specific deployment prose is not independently tested upstream. |
| U8 | Timestamp shift helpers | **Delivered.** `umm::shift` and `umm::withOffset` in `value.hpp`; backend-free; keep partial precision; unknown offset is not UTC; ±18:00 offset limit. Year and year-month precision accept only zero shifts. | Increment 9 batch shift. | pimio must handle the zero-shift-only precisions in the UI (explain, do not widen precision). |
| U9 | Cancellation and deadlines | **Delivered, limits.** `CancelToken` and deadline on `ReadOptions`, `WriteOptions`, `SyncOptions`, `CastOptions`; `ErrorCode::cancelled` / `deadline_exceeded`. ExifTool in-flight cancel within 500 ms bound (child killed, next call clean). | Scan/watch/save cancellation and shutdown. Map both codes in the adapter. | A write already renamed returns success. Mixed-carrier cancellation can leave a committed first carrier (F3); the pimio readback plus LORE commit remains the truth. |
| U10 | Selective and batch reads | **Delivered, limits.** `ReadOptions::properties` (registry ids and `technical.*`) and `umm::readMany` (per-path callback; ExifTool batches 32 paths per `-execute`). A selective read empties `dumpAll()`/`dumpUnmapped()`. | First scan uses `readMany` with a property allow-list; the "All metadata" panel does a full read on demand. | Speedup is not asserted upstream (HEIC benchmark missing). pimio must measure in M0/M3. FTS of non-canonical text (M4) needs full reads. |
| U11 | Durable write | **Delivered.** `WriteOptions::durable` / `SyncOptions::durable` (default `false`): fsync / `F_FULLFSYNC` / `FlushFileBuffers`. A post-rename flush failure reports `io_write_failed` although the file is replaced. | Set `durable = true` on Save, per the flush-before-acknowledge rule. | Power-loss durability is not tested upstream. |
| U12 | Legacy and hierarchical keywords | **Delivered, limits.** Opt-in read-time up groups: `windowsXP`, `exifUserComment`, `pngText`, `quickTimeUserData`, `hierarchicalKeywords` (`castCandidates()`; provenance `cast:<group>`). Writes never rewrite legacy tags (F12). | Offer as an import-time option on `ReadOptions::upcast`. | Exiv2 reads only PNG Description; other PNG text and QuickTime user data need ExifTool. Fixtures are synthetic. |
| U13 | People regions | **Delivered, limits.** `regionsPeople` up group reads MWG and Microsoft names into photo `personShown` (union). | Post-v1 face tagging can start from this. | No MWG write mirroring and no video regions (F13). |
| U14 | Payload fingerprint | **Delivered, limits.** `umm::payloadDigest(path)` (SHA-256 of media essence, scheme `exiftool-imagedatahash-sha256`) for JPEG, PNG, WebP, MP4/MOV; plus `umm::diff` and `umm::compareFiles`. | Duplicate detection across metadata edits. | Other types return `unsupported_capability`; truncated JPEG scans can still produce a digest. |
| U15 | Consistent errors for zero-byte media | **Delivered in v0.3.1** ([dtmland/libumm#138](https://github.com/dtmland/libumm/issues/138), fixed by [PR #139](https://github.com/dtmland/libumm/pull/139)). Pimio's v0.3.1 CI confirms the empty-JPEG error on Windows, Linux, and macOS. | M3 adapter preserves the empty-media failure contract without a Pimio workaround. | Fixed upstream by rejecting zero-byte media before backend parsing. |
| U16 | Cross-media accessor getter transpositions | **Delivered in v0.3.2** ([dtmland/libumm#140](https://github.com/dtmland/libumm/issues/140), closed). | Reader snapshots libumm's `keywords()` / `creator()` accessor results for display and projection, alongside the raw registered canonical value. | No Pimio transposition. Round-trip tests cover multi-keyword video values, creator names, and preservation of raw video types through serialization. |
| U17 | Resolve canonical conflicts across embedded metadata and sidecars | **Delivered in v0.3.2** ([dtmland/libumm#141](https://github.com/dtmland/libumm/issues/141), closed). | M6 stages a reported candidate; Save calls `resolveConflict` with durability and cancellation, reads back, and commits reported sidecar changes with the original. | Atomic per carrier, not across carriers; Save restores the committed checkout on failure. No new paired sidecar is created by resolution. Tests cover each candidate, unchanged selected values, and rollback/retry. |

## New findings from the v0.3.0 review

Items 1–5 record decisions and build constraints. Item 6 is tracked as U15.

1. **Exiv2-only builds are narrow.** `docs/supported-types.md` lists Exiv2
   as identify-only for HEIC/HEIF, GIF, BMP and TGA, and its video build is
   off. v0.3.0 **rejects all HEIC/HEIF Exiv2 reads** with
   `unsupported_capability` because Exiv2 0.28.9 can silently miss embedded
   EXIF/XMP in some item layouts (Exiv2 issue
   [#2162](https://github.com/Exiv2/exiv2/issues/2162) is open). HEIC
   therefore needs ExifTool for reads as well as writes. Combined with U3,
   a shipped build without ExifTool can read no video and no HEIC. Decision
   0008 §7 was revisited with this evidence. **Decided 2026-12-02:** do not
   bundle; "install ExifTool" is a required first-run
   configuration step that `pimio-doctor` and the UI explain.
2. **Sidecar-only types.** RAW, HEIC/HEIF, AVIF, JXL, CR3, GIF, BMP, MKV,
   AVI, WAV and ASF resolve to `sidecar` under the default
   `StoragePolicy::preferred`. `StoragePolicy::embedded_only` writes the
   embedded container where a writer exists (it is what the migration plan
   uses). BMP/MKV/AVI/WAV/ASF have no embedded writer. The maintainer approved
   (0007, 2026-12-02) libumm-written sidecars for exactly those cases and
   embedded writes wherever libumm supports them, so pimio uses
   `embedded_only` for everything else, including RAW and HEIC.
3. **Pin discipline.** v0.3.0 is a pre-release. `SOVERSION` is `0.3` and the
   C++ ABI is not stable; the `AccessReason` strings are stable only within
   a minor version. Bump the pin deliberately and rerun the adapter tests.
4. **Licensing is settled.** libumm's own source is Apache-2.0 (decision S1d,
   confirmed 2026-12-02). Binaries containing Exiv2 are conveyed under
   GPL-3.0 with static or dynamic linkage. ExifTool is never bundled by
   libumm; its `tools/get-exiftool/` script acquires the pinned ExifTool
   (13.59). Release assets include corresponding source for Exiv2 0.28.9,
   Expat 2.6.4 and zlib 1.3.1, and `SHA256SUMS`.
5. **Build prerequisites.** `docs/sysadmin/install.md` says the static build
   installs a private Exiv2 and uses FetchContent for Expat and zlib; Windows
   needs Perl separately. Confirm in M1 whether the system `zlib1g-dev` and
   `libexpat1-dev` packages in `tools/build/linux-packages.txt` are still
   needed. CMake >= 3.24 and C++20 are required.
6. **Cross-platform zero-byte behavior (U15, resolved in v0.3.1).** In the
   Exiv2-only run, the zero-byte `malformed/empty.jpg` fixture fails with
   `corrupt or truncated media` on Linux and macOS but is accepted as readable
   on Windows. The with-ExifTool run shows the same extra Windows success.
   This is the sole fixture-readability difference in the 23-file corpus.
   The upstream report is
   [dtmland/libumm#138](https://github.com/dtmland/libumm/issues/138).
   libumm v0.3.1 fixed the behavior in
   [PR #139](https://github.com/dtmland/libumm/pull/139); Pimio CI on that pin
   now passes the empty-media regression test on all three platforms. No
   Pimio-side workaround was added.

## Withdrawn, deferred, and new requests

U15 was filed as
[dtmland/libumm#138](https://github.com/dtmland/libumm/issues/138) and resolved
in v0.3.1. Add new rows to the table above as they are found. Candidates to
watch from the M0 spike: an Exiv2-only video read path (U3), embedded writes
for the sidecar-only types (U6), and measured `readMany` gains (U10).

Never close a row without a libumm release that pimio has adopted, or a
recorded decision that the need was withdrawn. U1–U14 were delivered in
v0.3.0, U15 in v0.3.1, and U16/U17 in v0.3.2; all are adopted by Pimio's
current M1 pin. The
"remaining gap" column is carried as design constraints in
[libumm-migration.md](libumm-migration.md).

## New finding from M5

The v0.3.1 `Metadata::setKeywords` setter transposes video keyword lists to a
joined `x-default` value, and `setCreator` transposes names to `EntityWRole`
structures. The inverse helpers exist in libumm, but `Metadata::getConcept`
returns those stored video values without applying the inverse transposition.
Pimio must use libumm's setters and retain the library's stored representation;
splitting the keyword string or extracting creator names in Pimio would
duplicate libumm's mapping behavior.

**Resolved and adopted in v0.3.2:** libumm applies the inverse transpositions.
Pimio keeps the raw value and serializes the libumm accessor result separately,
so existing typed UI/projection accessors now receive keyword lists and
creator names without duplicating libumm's conversion logic.

## New finding from M6

The v0.3.1 writer does not resolve a canonical conflict spanning embedded
metadata and a paired XMP sidecar. A JPEG title was written to its embedded
metadata, then a sidecar with a different title was added. Choosing the
embedded value and writing it with `StoragePolicy::embedded_only` returned
`The written property remains in conflict.` on readback because the sidecar
still contributed the other value. The regression case was exercised in
`metadata.embedded_write`. Track the missing multi-carrier resolution behavior
as U17 in [dtmland/libumm#141](https://github.com/dtmland/libumm/issues/141).
**Resolved and adopted in v0.3.2:** M6 offers conflict choices through the new
`resolveConflict` API. Only libumm reconciles carrier representations; Pimio
stages its reported sidecar changes in the same checkpoint and restores both
carriers after a failed Save.

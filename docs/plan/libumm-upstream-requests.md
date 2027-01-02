# libumm Upstream Requests

pimio does not reimplement metadata behavior
([0008](../decisions/0008-libumm-metadata-engine.md) §1). When pimio needs
something libumm does not provide, it is recorded here, filed with
[dtmland/libumm](https://github.com/dtmland/libumm), and adopted by bumping
the libumm pin in `cmake/PimioUmm.cmake`. Workarounds are allowed only with
maintainer approval and a removal condition recorded here.

**Watch:** video technical data still requires ExifTool (U3), some formats
only support sidecar writes (U6), and selective read performance needs
measurement (U10). Disclosed limits are not requests to re-file unless they
block a feature. Some tested capture-time writes and video-date reads need
upstream changes (U21–U23); record-only reconciliation is separate.

## Request status

Add new requests here with their use case, upstream link, and remaining gap.
Close a request only after adopting the release that delivers it or recording
a decision to withdraw it. See the [pin](../../cmake/PimioUmm.cmake) and
[archived request examples](../archive/libumm-feature-requests-upstream.md).

| # | Need | Status against adopted v0.3.2 | What pimio uses | Remaining gap / design constraint |
| --- | --- | --- | --- | --- |
| U1 | Concurrent reads | **Delivered, limits.** Thread safety documented per entry point. ExifTool has a process pool (`ExifToolConfig::max_processes`, default 1); **Exiv2 stays serialized** (process-global XMP toolkit). Tested under TSan. | M3 uses one shared metadata worker and the default ExifTool pool size; M0 showed no consistent gain from increasing the pool. | Process-shutdown behavior is untested upstream. Exiv2 reads do not scale with threads. |
| U2 | Typed technical fields | **Delivered, limits.** `Metadata::technical()` / `TechnicalInfo` (camera make/model/lens, orientation, pixel size) with source keys, for JPEG, HEIC, RAW, MP4/MOV; selective `technical.*` ids. | Camera filters and sizing read `technical()`; no tag parsing. | No real-camera HEIC coverage upstream. Bundled Exiv2 fills no video technical values. Exposure and focal length stay unmapped (read-only view only). |
| U3 | Video technical without ExifTool | **Not delivered (by decision F10).** `videoTechnical` is an opt-in upcast (`ReadOptions::upcast`) for duration, frame size, frame rate, coding, audio sample rate/channels, orientation, and **requires ExifTool**. The Exiv2 video build is off. | Video duration/size come from the `videoTechnical` upcast with ExifTool. | Without ExifTool, MP4/MOV/MKV/AVI/WAV/ASF cannot be read at all (see "Exiv2-only builds" below). pimio bundles ExifTool and reports an unavailable backend. |
| U4 | Capability with a reason | **Delivered, limits.** `umm::propertyAccess(path, id, policy)` and `propertyAccessAll(path)` return `AccessReason` (`ok`, `unknown_property`, `backend_unavailable`, `container_read_only`, `policy_forbids_sidecar`, `policy_requires_sidecar`, `property_read_only`, `no_mapping_for_type`). Reason strings stable within a minor version. | M5/M6 gate every editor control on `propertyAccess`; show libumm's reason. | Verified for a representative type/property/policy matrix, not every combination. Pin per minor version. |
| U5 | Read from bytes | **Delivered (bytes only).** `umm::read(std::span<const std::byte>, ReadOptions, file_type_hint)`. No incremental streams. No sidecar pairing for buffers. | Optional: read from a LORE blob without checkout. Not required. | Streams are not supported. ExifTool stages bytes in a private temp file. |
| U6 | Mappings for BMP/MKV/AVI/WAV/ASF | **Delivered, limits (sidecar-only).** These types read through ExifTool and writable canonical properties use a paired `.xmp` sidecar; embedded writes are rejected. | Show unmapped values read-only; permit canonical edits only when libumm reports the property writable through a sidecar. | **Approved 2026-12-02 (0007):** libumm-written sidecars only where libumm has no embedded writer; embedded everywhere else. See "Sidecar-only types". |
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
| U18 | Read Picasa `.picasa.ini` metadata keys | **Withdrawn, not filed** (2026-12-31). Proposed for [Browser mode](browser-and-library-modes.md) and [#119](https://github.com/dtmland/pimio/issues/119), then withdrawn when the maintainer decided (Q10) that `.picasa.ini` belongs to pimio, not libumm. | `pimio::picasa` reads stars and the additional read-only data approved in Q20; other keys are preserved ([Browser editing](picasa-browser-editing.md#7-metadata-edits-in-browser-mode)). | None. Recorded so the number is not reused. |
| U19 | Transfer metadata to a re-rendered file | **Proposed, not filed** (2026-12-31, for Browser Save to Disk). Copy EXIF, IPTC, and XMP from a source file into a newly encoded output (JPEG first). Reset orientation in EXIF and XMP, set the new pixel size, regenerate or remove the embedded thumbnail (it must not show the picture as it was before the edit), add no capture date the source lacked, write durably, and report anything not carried over. ExifTool `-tagsFromFile` and Exiv2 both support copying. | Nothing yet. Today's `ImageRecipeRenderer::exportImage` writes with `QImageWriter` and carries no embedded metadata. | Blocks Save to Disk (BL6), which replaces the user's photo. It would also let Export a Copy and Library exports keep their metadata. Rendering and atomic replacement stay in pimio. |
| U20 | Metadata evidence classification | **Proposed, not filed** (2027-01-02). Cross-media, explainable Legacy / Modern / Unknown assessment for datetime and location reliability, using metadata as a whole. | Library Groups of Interest and Time Travel repair prioritization; display upstream confidence and reasons. | No local classifier. Classification must not assert camera/manual authorship without evidence, or classify backend failures as Legacy. See the request below. |
| U21 | Keep an unknown offset unknown through a write | **Proposed, not filed** (2026-12-31, for [capture time](capture-time-and-time-zones.md#7-supporting-research-and-constraints)). Measured on v0.3.2: `dateCreated` with no offset, written in the JPEG and PNG cases tested, stores IPTC `TimeCreated` as `HH:MM:SS+00:00`, and the next read returns the date with `+00:00`. The tested WebP and BMP sidecar keep the offset unknown. This contradicts H12 (absent means unknown, not UTC). Requested: never store or return an offset the caller did not give. | Nothing yet. pimio's read-back check would reject the result (`umm_metadata_writer.cpp:805`), so the save fails visibly. That step follows from the code and was not run. | Blocks unknown-offset file writes in the affected cases, including shifts and today's date field. Other formats need testing. [Evidence](capture-time-evidence.md#42-a-clock-time-without-an-offset). |
| U22 | A date write that leaves every representation agreeing | **Proposed, not filed** (2026-12-31, for capture time). Measured: `umm::write` leaves `OffsetTimeOriginal` behind when the new value has no offset, leaves the old EXIF and IPTC date beside a year-only or year-month XMP value, and turns a date-only value into midnight with the old offset. `resolveConflict` removes the stale tags for a year-only value, but for an unknown offset and for a date-only value it fails after changing the file, and it refuses when the property is absent. Requested: after a write every representation agrees with the value at its precision, and a representation that cannot express it is removed. | Nothing yet. | Blocks removing a wrong offset and dating scans to a year, month, or day in the tested cases. Until then other programs keep showing the old EXIF date. [Evidence](capture-time-evidence.md#43-dates-without-a-time-of-day). |
| U23 | Movie-header dates in MP4 and MOV | **Proposed, not filed** (2026-12-31, for capture time). Measured: with the `videoCreated` upcast an unset header date (all zeros) becomes `0-00-00T00:00:00` and overrides a valid `©day` value from `quickTimeUserData`, in either order. Writing `dateCreated` updates XMP and `Keys:CreationDate` and leaves `QuickTime:CreateDate` as it was. Requested: treat an unset header date as absent and establish a safe, documented policy for capture-time interoperability and reporting unchanged container fields. Movie, track, and media creation fields do not necessarily mean capture; do not assume they should all be overwritten. | pimio asks only for `videoTechnical` today, so a video whose date is only in the header falls back to its file date. | Blocks reliable reading of these camera-video dates and needs an interoperability decision for programs that read the container time. [Evidence](capture-time-evidence.md#44-video). |
| U24 | Typed GPS date and time | **Proposed, not filed** (2026-12-31, for capture time). `Exif.GPSInfo.GPSDateStamp` and `GPSTimeStamp` arrive only as unmapped text (`3/1 0/1 2/1`); `GpsCoordinate::gps_time` is filled only by track matching. Requested: the GPS UTC time as a typed value on read. | Nothing. pimio must not parse tags. | Needed to use GPS time as evidence for an offset. Not blocking record-only reconciliation. |
| U25 | A write that changed nothing must not report success | **Proposed, not filed** (2026-12-31, for capture time). Measured: for a HEIC with no media data, ExifTool reports "0 image files updated" and `umm::write` returns success with a list of written keys. The file is byte-identical. | pimio's read-back check catches it. | Not blocking. The read-back check must stay. [Evidence](capture-time-evidence.md#45-other-observations). |
| U26 | Equal instants should agree | **Proposed, not filed** (2026-12-31, for capture time). Measured: EXIF `12:00:00` with `−04:00` beside XMP `16:00:00Z` is `reconciled`, and the value becomes `16:00` with `+00:00`, losing the clock time. Requested: treat date-times with known offsets that name one instant as equivalent, and keep the form that has the local time. | Nothing. | Not blocking. Such files show UTC as their clock time. |

## U20 — Metadata evidence classification

Use case: identify media that may need day and sequence repair—scans,
stripped downloads and uncertain older captures—without encouraging changes
to reliable modern capture times. The
[classification design](media-capabilities-and-conversion.md#11-media-metadata-classification)
defines the provisional labels and their use in Groups of Interest (#122)
and Library Time Travel.

Ask libumm for a read-only, photo/video-consistent assessment based on canonical
datetime/location accessors and available technical/provenance evidence:

- a small classification, confidence or uncertainty, and machine-readable
  reasons with supporting source evidence;
- explicit missing versus unavailable versus conflicting evidence;
- datetime precision and offset status, valid location evidence, and capture
  context where known; missing GPS alone must not imply Legacy;
- no claim that metadata is camera-authored or manually assigned merely
  because it is rich, sparse or has an editing-software tag;
- documented deterministic behavior, versioned analysis semantics, and fixtures
  covering both media types and the edge cases in the design.

No issue has been filed and no API or delivery release is assumed. Adopt the
upstream release before enabling automatic classification. Explicit timestamp
editing can ship independently; missing classification must not become a
pimio-side workaround. Classification must never write metadata, synthesize a
time, or silently approve a repair.
libumm cannot infer pimio's own estimate history from a precise timestamp.
pimio displays that durable provenance separately and uses it to keep known
estimates distinguishable from reliable capture evidence.

## Backend constraints

These findings come from the 2026-12-02 review of libumm v0.3.0
(`docs/feature-request-1.md`, `docs/developer/release-notes.md`, and
`docs/supported-types.md`). See the [migration record](../archive/libumm-migration.md)
for spike results and the [BOM](../dependency-bom.md) for packaging and licensing.

1. **Exiv2-only builds are narrow.** `docs/supported-types.md` lists Exiv2
   as identify-only for HEIC/HEIF, GIF, BMP and TGA, and its video build is
   off. v0.3.0 **rejects all HEIC/HEIF Exiv2 reads** with
   `unsupported_capability` because Exiv2 0.28.9 can silently miss embedded
   EXIF/XMP in some item layouts (Exiv2 issue
   [#2162](https://github.com/Exiv2/exiv2/issues/2162) is open). HEIC
   therefore needs ExifTool for reads as well as writes. Combined with U3,
   a build without ExifTool can read no video and no HEIC. The original
   2026-12-02 decision not to bundle was superseded on 2026-12-04: pimio
   bundles ExifTool and visibly handles a missing backend (0008 §7).
2. **Sidecar-only types.** RAW, HEIC/HEIF, AVIF, JXL, CR3, GIF, BMP, MKV,
   AVI, WAV and ASF resolve to `sidecar` under the default
   `StoragePolicy::preferred`. `StoragePolicy::embedded_only` writes the
   embedded container where a writer exists. BMP/MKV/AVI/WAV/ASF have no
   embedded writer. The maintainer approved
   (0007, 2026-12-02) libumm-written sidecars for exactly those cases and
   embedded writes wherever libumm supports them, so pimio uses
   `embedded_only` for everything else, including RAW and HEIC.
3. **Pin discipline.** v0.3.0 is a pre-release. `SOVERSION` is `0.3` and the
   C++ ABI is not stable; the `AccessReason` strings are stable only within
   a minor version. Bump the pin deliberately and rerun the adapter tests.

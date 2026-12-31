# Remaining v1 implementation

The [release plan](pimio-v1.md) defines scope. This page defines the work and
acceptance criteria; update the [status board](progress.md) as evidence lands.
Keep each change focused on one increment, include its automated tests, and
follow the [pull request requirements](../conventions.md#pull-requests).
Use [Field Notes](../manual-testing.md) for checks that need a real desktop.

All increments use [libumm](../decisions/0008-libumm-metadata-engine.md) for
metadata. Record missing behavior in the [upstream tracker](libumm-upstream-requests.md)
rather than duplicating it here. Keep organization data in the durable library,
not just the index. Never modify originals without an explicit supported write.

## Metadata release checks (M7 and M8)

Before proceeding with increments 9–12, finish verifying the libumm transition:

- Test the actual Linux, Windows, and macOS release archives. Verify bundled
  ExifTool discovery without configuration, the first-scan prompt, path
  override, and visible behavior when the backend is missing. Follow
  [MT-M7.1 and MT-M7.2](../manual-testing.md#libumm-m7--exiftool-setup-and-release-packaging).
- Check the bundled runtime, notices, licenses, and corresponding source
  against the [dependency bill of materials](../dependency-bom.md). Ordinary
  CI builds do not establish what a release archive contains.
- Close M8 only after M7 passes and the documentation and upstream tracker
  reflect the verified behavior. See the [migration record](../archive/libumm-migration.md)
  for the original design and spike results.

## Increment 9 — Timestamp Repair and Organization Workflows

**Deliverables**

- Batch timestamp shifts, ordered redistribution, drag/drop reordering, and
  confidence-bearing timezone suggestions.
- Capture time is libumm's canonical `dateCreated`, read and written through
  the same cross-media accessor for photos and videos. pimio respects libumm's
  partial precision and its rule never to invent a UTC offset. It does no
  date arithmetic on raw tags; batch shifts use libumm's `umm::shift` and
  `umm::withOffset` (U8). Explain why year and year-month values permit only
  zero shifts instead of silently widening their precision.
- Related-time/location group suggestions that never modify metadata silently.

**Automated acceptance**

- Table-driven tests cover DST gaps/folds, leap days, missing zones, ambiguous
  locations, mixed selections, undo-before-save, and reload-after-save.
- QML interaction tests verify preview, confirmation, cancellation, and
  accessibility of uncertainty messages.

## Increment 10 — Video Playback, Trim, and Scene Suggestions

**Deliverables**

- Playback adapter with software fallback, video detail view, trim recipe, and
  export path.
- Stream-copy eligibility reporting and optional scene suggestions.
- Video metadata (MP4/MOV) is read and written through libumm canonical
  `iptc.video.*` properties and the shared cross-media editor. Writes need
  ExifTool at runtime and degrade visibly without it. Duration, frame size,
  and audio come from libumm's `videoTechnical` upcast and
  `Metadata::technical()`, which need ExifTool (upstream request U3 was not
  delivered for Exiv2-only builds). Qt Multimedia is used only for playback and
  decoding.

**Automated acceptance**

- Generated clips cover rotation, audio/no-audio, variable frame rate,
  unsupported codecs, black opening frames, keyframe-aligned and unaligned
  trims, cancellation, and corrupt input.
- Output duration and selected streams are probed; stream-copy claims are
  verified rather than inferred from file extension.
- Playback initialization and software fallback smoke tests run on all three
  platform runners. Hardware acceleration remains a manual hardware test.

## Increment 11 — Basic Location

**Deliverables**

- Existing-GPS display and manual assignment/correction for images and videos.
  This uses libumm's cross-media `locationCreated` accessor (photo
  `locationCreated` ↔ video `locationShot`, GPS on entry 0) and
  `locationShown`. Any GPS-track work uses libumm's `importTrack` and
  `matchTrack`, not a pimio parser.
- Optional map-provider adapter with non-blocking offline/error behavior.

**Automated acceptance**

- Coordinate validation, precision, metadata round trip, undo, provider
  timeout, no-network, and malformed-response tests pass.
- The application remains usable when the map component cannot initialize.

## Increment 12 — Resilience, Performance, Packaging, and Release Candidate

**Deliverables**

- Library-health UI for roots, watchers, jobs, conflicts, disk space, and cache.
- Resource limits and measured large-library responsiveness.
- Unsigned installable artifacts for each supported platform; signing and
  notarization are separate controlled release operations.
- Complete the [dependency and legal review](../dependency-bom.md), including
  HEVC patents, GPL-3.0 distribution with corresponding source, pimio's
  `LICENSE`, and bundled ExifTool. Confirm [platform policy](../supported-platforms.md)
  and sign off the [manual checklist](../manual-testing.md) on each platform.
- Resolve interrupted first-push recovery or explicitly accept the risk for
  1.0. The [current acceptance](../decisions/0006-local-first-lore-topology.md)
  covers alpha only.

**Automated acceptance**

- Fault tests cover restart, cache deletion/corruption, low disk, unavailable
  roots, event loss, unsupported media, failed jobs, and metadata conflicts.
- Performance tests publish results without hiding functional failures; agreed
  regressions become blocking only after stable baselines exist.
- Clean-runner install/package smoke tests launch the packaged app and archive
  logs and artifacts.

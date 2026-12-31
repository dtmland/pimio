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

**Order of work:** the Browser and Library modes stream (BL0–BL10, below) comes
first. M7–M8 and increments 9–12 follow it. The design, risks, and open
questions are in [Browser and Library modes](browser-and-library-modes.md).
BL work is sequential through BL2; BL3 can run alongside BL2.

## Browser and Library modes (BL0–BL10)

Sources: [#117](https://github.com/dtmland/pimio/issues/117), with
[#118](https://github.com/dtmland/pimio/issues/118),
[#119](https://github.com/dtmland/pimio/issues/119),
[#120](https://github.com/dtmland/pimio/issues/120), and
[#121](https://github.com/dtmland/pimio/issues/121).

Rules for the whole stream:

- BL0–BL7 are proposed for 1.0. BL8–BL10 follow unless the maintainer pulls
  them in (design question Q6).
- Browser mode never creates, changes, or touches a file in a browsed folder
  until the user saves an edit. Browser mode never exposes Lore.
- Browser mode must not edit a file inside a library directory.
- New components follow the [layout and naming conventions](../conventions.md);
  a build change (a new Qt module, for example) is propagated to every build
  context, as `.github/copilot-instructions.md` requires.
- Each increment updates the [status board](progress.md), the
  [manual checklist](../manual-testing.md) where it adds Field Notes, and any
  document that describes the behavior it changes.

## Increment BL0 — Decisions and spikes

**Deliverables**

- Maintainer answers to questions Q1–Q8 in the [design](browser-and-library-modes.md#9-questions-and-concerns-for-the-maintainer),
  and accepted decision records 0009 (modes, tabs, workspace state) and 0010
  (Browser persistence, identity, write safety). Final component and module
  names.
- **S1, two libraries in one process.** Open two `LoreDurableStore`s, each with
  a projection and dispatcher, commit to both concurrently and in turn,
  then close one while the other works. Outcome: go, or fall back to one open
  library at a time.
- **S2, Browser listing at scale.** List 10,000 files in one folder through
  `core::FileSystem`, render thumbnails with a path-and-stat key, and read
  capture time through libumm batches while a detail read is issued. Record
  time to first tile, time to full sort, memory, and the delay a bulk read
  imposes on an interactive libumm call. Outcome: batch size, and whether
  `UmmWorker` needs a priority lane.
- **S3, UI primitives on the pinned Qt.** On Linux (X11 and Wayland), Windows,
  and macOS, check a tab bar, a menu bar (in-window or native), a folder
  dialog, drops of a folder and a file from the OS file manager, and a
  non-recursive watch. Record which Qt modules are needed.
- **S4, Picasa characterization.** With maintainer-supplied folders, record the
  INI file name, the four states in #119, and what each operation looks like
  on disk.

**Automated acceptance**

- S1 and S2 are committed as tests (`lore.multi_open`, `folders.listing_scale`)
  that report their measurements and fail only on correctness, not speed.
- Each spike's result is in the decision record it informs. No product code
  depends on an unfinished spike.

## Increment BL1 — Split the session and make tiles source-agnostic

Two reviewable steps, with no change in behavior.

**BL1a, tile layer**

- Extract `MediaListSource` from `MediaLibraryModel`; add
  `ProjectionMediaSource`. Rename the module per BL0.
- Namespace thumbnail image URLs and retention per model. Move the
  path-key normalization and `kindFromExtension` out of the scanner into shared
  code, and state the ordering contract (keys, case-insensitive names,
  ascending tie-break on descending sorts) once, so the projection's SQL order
  and Browser mode's in-memory order are tested against the same cases.

**BL1b, session split**

- Replace `LibrarySession` with `LibraryRegistry` (known libraries,
  lifecycle; `LibraryService::close(id)`), `LibraryRuntime` (one open
  library, leased and reference counted, with suspend and resume), and a
  per-tab library facade that keeps the existing QML-callable surface.
- Move the ExifTool setup gate to an app-wide `MetadataSetupGate`.
- Split helper code (metadata presentation) out of `library_session.cpp` so
  no resulting file is over the size guideline without a stated reason.

**Automated acceptance**

- Existing `app.*`, `browser.*` (renamed), `projection.*`, `scan.*`, and
  `studio.*` tests pass without changing what they assert.
- Two models over one provider do not evict each other's images, and a
  retention eviction in one never greys a tile in the other.
- A runtime is created on first lease and released on last. Rename, move,
  backup, and restore with two leases suspend and resume both, and the views
  keep their sort and selection. A second lease on a locked library fails
  with the writer-lock error.
- The startup-feedback test still passes: the first frame is shown before
  storage work starts.

## Increment BL2 — Tab host and Library tabs

**Deliverables**

- `TabHost` and a tab model, a tab bar, and the commands New Tab, Close Tab,
  Duplicate Tab, and next/previous, with platform-standard shortcuts.
- A menu bar with File: New Tab, Close Tab, Open Library…, New Library…,
  Close Library, Open Directory… (enabled once BL4 lands), Quit. Folder
  pickers replace the typed paths in the Library dialog.
- Per-tab view state (sort, tile size, selection, scroll, preview). Stored
  settings become defaults for new tabs.
- Multiple tabs on one library share a runtime; tabs on different libraries
  follow the BL0 outcome of S1. The unsaved-edits marker shows on every tab of
  a library, and closing the last tab of a library with staged edits asks to
  save or discard.
- Inactive tabs release decoded thumbnails and re-request them on activation.
- `workspace.json` persists tabs and restores them at launch. A tab whose
  library is missing or locked is shown with an explanation, not dropped.

**Automated acceptance**

- QML and C++ tests: three tabs with independent sort and tile size;
  Duplicate Tab; closing a library's last tab releases its runtime; Save in one
  tab clears the marker in the other; closing with staged edits prompts.
- Workspace round trip, including a missing library, a locked library, and an
  unknown field written by a newer build (preserved).
- Retained images across all models stay within one budget while tabs are
  opened and switched.
- Headless smoke test of the shell with tabs.

## Increment BL3 — Library probe and the library as a distinct object

**Deliverables**

- `core::LibraryProbe` with a `pimio::lore` implementation. It reads the
  descriptor, never opens Lore, never takes the writer lock, and reports
  library, inside-a-library, not-a-library, unreadable, or newer-format.
- Default library location under Pictures (through `QStandardPaths`), with
  a visible, movable folder. The registry lists unknown but valid libraries
  with an "Open" action. Duplicated library directories (same id) are
  reported and resolved by the user.
- A shared exclusion policy for scans: library directories, `.lore`, and
  store internals.

**Automated acceptance**

- Table-driven probe tests: library, nested path, moved, copied (duplicate
  id), restored, locked by another process, corrupt descriptor, newer format,
  missing. None writes anything; a tree hash before and after is identical.
- A directory containing a library, scanned by the Library scanner and by the
  Browser listing, yields no records from inside the library.

## Increment BL4 — Browser mode, read-only

**Deliverables**

- `FolderTreeModel` (lazy, with library nodes shown opaque and read errors
  visible) and a sidebar; selection of one or several directories.
- `FolderMediaSource`: non-recursive listing, path-and-stat identity, progressive
  capture-time sort, non-recursive watch, and in-memory refresh. Thumbnails
  from a global size-bounded cache.
- The shared detail and preview views work for Browser items; metadata is
  read-only until BL5.
- Start folder: Pictures on a first launch with no state (Home if absent),
  the last-browsed folder afterwards, with a fallback when it is gone.
- File → Open Directory…, folder drop, file drop (containing folder, file
  selected and previewed), command-line paths, and the OS "open with"
  path. Library directories and paths inside them prompt to open the library.
- Drops on a Library tab are handled as in BL6; a Browser tab never imports.
- ExifTool first-run prompt, app-wide, on the first metadata read in any mode.

**Automated acceptance**

- `folders.listing` over an in-memory file system: deleted and appearing
  files, permission errors, symlinks (not followed), 10,000 entries listed
  progressively, and names Windows cannot represent.
- `folders.never_writes`: browsing, thumbnailing, and metadata reads leave the
  folder tree byte- and timestamp-identical.
- Drop and open table: folder, file, library, path inside a library, mixed
  items, non-`file:` URL, unsupported type. Each has a specified tab result.
- Browser and Library order identical items identically for every sort key,
  including descending ties.
- Browser rows never carry a Lore `MediaId` and are never written to Lore.

**Field Notes**: real drag from Explorer, Finder, and a Linux file manager
(X11 and Wayland); first launch opening Pictures with OS permission prompts;
a 10,000-image folder; scrolling with several tabs open.

## Increment BL5 — Browser mode metadata edits

**Deliverables**

- `BrowserEditSession`: stage in memory, explicit Save, libumm embedded write
  with atomic replacement and readback. No Lore and no durable store.
- Size-and-mtime check before writing, with a visible conflict if the file
  changed. Read-only files, locked files, and missing ExifTool are reported.
- Save labeling and first-write confirmation per the answer to Q4. Per-file
  capability and refusal reasons come from libumm.
- Refusal to edit any file inside a library directory.

**Automated acceptance**

- `editing.browser_save` with the fixture corpus: round trip, failure leaves
  the original intact, external modification detected, read-only file
  reported, ExifTool-dependent types skip with a reason.
- The test target links no `pimio::lore`.
- A file inside a library directory is refused.

## Increment BL6 — Library import, timeline, and commit policy

**Deliverables**

- Empty-library state with Import Files and Import Directory, by menu and drop,
  with a confirmation that states how many files and how much space. A
  visible import job with progress, cancel, and a report of partial work.
- Import from a Browser tab (command and drag to a Library tab).
- Capacity preflight; the source is kept until the commit succeeds; sources are
  never deleted ([decision 0005](../decisions/0005-managed-versus-referenced-originals.md)).
  Commit on import, with the history presentation chosen in Q8; decision 0012.
- Timeline navigation: year, month, and day buckets with counts, jump to a date,
  and an undated bucket, with a stated rule for year-only and year-month dates.
- The Library tab replaces the folder tree with the timeline.

**Automated acceptance**

- `projection.timeline`, table-driven: full, year-only, year-month, and
  missing dates; time zones at day boundaries; empty library.
- Importing 1,000 generated files commits in batches and appears progressively;
  cancel keeps committed batches; low space fails visibly and leaves sources
  untouched; duplicate content is handled as decided.
- Import handlers: drop of files, folders, mixed content, and nested libraries.

**Field Notes**: importing a large real library on each platform, and
dragging between a Browser tab and a Library tab.

## Increment BL7 — Media capability labels

**Deliverables**

- A computed capability for each file (View-only, Supported, Preferred),
  derived from libumm's capability reports, the renderers, and the available
  recipe operations. No pimio format table for metadata.
- Badges and disabled controls that explain why, in both modes. Browser mode
  never prompts for conversion. Decision 0014.

**Automated acceptance**

- Capability tests over the fixture corpus, including a type libumm reads but
  cannot write and a type no renderer decodes.
- Disabled controls expose their reason to accessibility APIs.

## Increment BL8 — Picasa-compatible Browser editing (#118)

Gated on the Q5 approval, S4, and decision 0013.

**Deliverables**

- A parser and writer for the INI and `.picasaoriginals` conventions: reads
  existing data; writes only fields Picasa understands; preserves unknown
  sections, keys, order, and line endings; atomic writes; bounded and hostile
  input safe. Dependency review recorded.
- Rotate and resize first, mapped to `EditOperation`. Unsupported operations
  stay on disk, are flagged in the UI, and are never dropped.
- Original preservation in `.picasaoriginals` when an edit is saved to disk.

**Automated acceptance**

- Fixtures captured in S4 round-trip byte-for-byte when nothing changes.
- Fuzz and malformed-input tests; folders with INI from other tools.
- A folder edited by pimio loads in Picasa (Field Notes, where a Picasa
  install is available).

## Increment BL9 — Picasa library import (#119)

Gated on BL6, BL8, and decisions 0012 and 0013.

**Deliverables**

- Discovery of the four states in #119 across an import root.
- Replay into baseline, saved-edits, and pending states, with the legacy
  INI and `.picasaoriginals` not stored in the repository. Source folders are
  not modified.

**Automated acceptance**

- One fixture per state, with the resulting history asserted, and a
  mixed-state tree.
- Unsupported operations are reported, not lost.

## Increment BL10 — Format conversion (#121)

Gated on BL7, Increment 10's export path, and decision 0014 on how conversion
appears in history.

**Deliverables**

- Voluntary conversion in either mode, with a suggestion to try Library mode
  from Browser mode.
- Library conversion targets chosen at library creation; history shows
  conversion as one step and keeps the original reachable.

**Automated acceptance**

- A conversion keeps the original reachable and records an explicit
  relationship, never a naming convention.
- Interrupted conversion leaves the original and the history intact.

## Metadata release checks (M7 and M8)

These follow the BL stream. Before proceeding with increments 9–12, finish
verifying the libumm transition:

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
- BL4 moves the first-run ExifTool prompt from the library scan to the first
  metadata read in any mode. Re-specify and re-run MT-M7.1 against that
  behavior; bundled ExifTool discovery and the notices do not depend on it.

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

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
questions are in [Browser and Library modes](browser-and-library-modes.md) and
[Picasa-compatible editing](picasa-browser-editing.md). After BL3, the Browser
track (BL4–BL6) and the Library track (BL7) can run in parallel.

## Browser and Library modes (BL0–BL10)

Sources: [#117](https://github.com/dtmland/pimio/issues/117), with
[#118](https://github.com/dtmland/pimio/issues/118),
[#119](https://github.com/dtmland/pimio/issues/119),
[#120](https://github.com/dtmland/pimio/issues/120), and
[#121](https://github.com/dtmland/pimio/issues/121).

Rules for the whole stream:

- All of BL0–BL10 ships before pimio 1.0 (Q6). 1.0 may need further work
  defined elsewhere.
- Browser mode never exposes Lore and never edits a file inside a library
  directory. It writes nothing into a folder until the user edits, and then
  only that folder's `.picasa.ini`, its `.picasaoriginals`, and the edited
  photo.
- Embedded metadata is read and written only through libumm. Save to Disk
  waits for libumm request U19 rather than work around it. `.picasa.ini`
  belongs to `pimio::picasa`, including stars (Q10).
- New modules follow the [layout and naming conventions](../conventions.md). A
  build change (for example linking Qt Network) is made in every build context,
  as `.github/copilot-instructions.md` requires.
- Each increment updates the [status board](progress.md), adds its Field Notes
  to the [manual checklist](../manual-testing.md), and updates any document
  whose behaviour it changes.

## Increment BL0 — Decisions and spikes

**Deliverables**

- Accepted decisions 0009 (windows, tabs, workspace), 0010 (Browser mode),
  and 0013 (Picasa persistence and stars, amending 0007 and 0008), recording
  the [maintainer's answers](browser-and-library-modes.md#2-maintainer-decisions-so-far).
  Final component names.
- U19 filed with libumm and its status kept in the
  [upstream tracker](libumm-upstream-requests.md).
- **S1, two libraries in one process.** Open two `LoreDurableStore`s, each with
  a projection and dispatcher. Commit to both at once and in turn, then close
  one while the other works. Outcome: go, or one library at a time.
- **S2, Browser scale.** Discovery over a tree of 5,000 folders and 100,000
  files. Listing a 10,000-file folder with path-and-stat keys. Capture-time
  reads through libumm batches while an interactive read waits. Record time to
  first tile, time to a complete sort, memory, and the interactive delay.
  Outcome: batch size, whether `UmmWorker` needs a priority lane, and whether a
  folder index cache is needed.
- **S3, platform primitives on the pinned Qt**, on Linux (X11 and Wayland),
  Windows, and macOS:
  - several top-level windows from one QML engine;
  - a tab bar;
  - a menu bar, native on macOS, including with no window open;
  - a folder dialog;
  - folders and files dropped from the OS file manager;
  - macOS `QFileOpenEvent`;
  - a per-user `QLocalServer` for single instance;
  - the Windows hidden attribute;
  - a non-recursive watch.

  Record the Qt modules each one needs.
- **S4, the Picasa INI round trip.** Run a throwaway line-model parser over the
  spec's examples and edge cases (ini §11, §12); no sample folders are needed.
  Where a Picasa 3.9 installation exists, also check the spec's unknowns that
  affect pimio: Revert after a non-Picasa Save, and which crop key Picasa
  honours.
- **S5, one commit per import** (Q8). Commit 10,000 records with their
  originals, several gigabytes in total, as one checkpoint. Measure time,
  memory, and peak disk use, then reopen and verify. If Lore has a practical
  limit, the maintainer chooses between a maximum import size and grouped
  batches.

**Automated acceptance**

- S1, S2, and S5 are committed as tests (`lore.multi_open`,
  `folders.discovery_scale`, `lore.import_commit_scale`) that report
  measurements and fail only on correctness, never on speed. S5's default
  size stays small enough for CI, with an environment variable for the full
  run, as `lore.binary_content` does.
- Each spike's outcome is recorded in the decision it informs. No product code
  depends on an unfinished spike.

## Increment BL1 — Tile layer and session split

Two reviewable steps, neither of which changes behaviour.

**BL1a, tile layer**

- Rename `pimio::browser` to `pimio::tiles`, and the `browser.*` CTest names to
  `tiles.*`.
- Extract `MediaListSource` and add `ProjectionMediaSource`.
- Give each model its own image-URL namespace, and add one process-wide budget
  for retained thumbnails.
- Move path-key normalization and `kindFromExtension` out of the scanner into
  shared code. Write the ordering contract down once, and test the projection's
  SQL and the in-memory sort against the same cases.

**BL1b, session split**

- Replace `LibrarySession` with:
  - `LibraryRegistry`: known libraries and lifecycle calls, with
    `LibraryService::close(id)`;
  - `LibraryRuntime`: one per open library, with leases, suspend, and resume;
  - a per-tab library facade that keeps today's QML-callable operations.
- Move the ExifTool setup gate into an app-wide `MetadataSetupGate`.
- Remove the root context singletons.
- Split metadata presentation helpers out of `library_session.cpp`, so that no
  resulting file exceeds the size guideline without a stated reason.

**Automated acceptance**

- The existing `app.*`, `tiles.*`, `projection.*`, `scan.*`, and `studio.*`
  tests pass without changing what they check.
- Two models sharing a provider do not evict each other's images. An eviction in
  one never turns a tile grey in the other. The total stays within the budget.
- A runtime is created on the first lease and released on the last. Rename,
  move, backup, and restore with two leases suspend and resume both, and both
  views keep their sort and selection. A second process gets the writer-lock
  error.
- The first frame still appears before storage work starts.

## Increment BL2 — Windows, tabs, workspace, and single instance

**Deliverables**

- `Workspace`, `WindowController`, and a tab model. Commands: New Window, New
  Tab, Duplicate Tab, Close Tab, Close Window, Move Tab to New Window, Move to
  Window ▸, and next and previous tab, with the usual shortcuts on each
  platform.
- A menu bar with Library commands (New, Open, Close, Import, which is enabled
  in BL7). Folder pickers replace typed paths in the Library dialog.
- View state per tab, with stored settings as defaults for new tabs (revises
  0003).
- Tabs of the same library, in any window, share its runtime and its unsaved
  marker. Closing a library's last tab while it has unsaved edits asks first.
- `workspace.json` records windows (with geometry, moved back onto a visible
  screen if needed) and their tabs. Only each window's active tab starts work
  on restore. A missing or locked library keeps its tab, with an explanation.
- Single instance: a second launch passes its paths to the running instance and
  exits. macOS file-open events are handled the same way.
- Inactive tabs release their thumbnails.

**Automated acceptance**

- Two windows with three tabs, each with its own sort and tile size. Moving a
  tab keeps its state. Saving in one window clears the unsaved marker in the
  other. Closing the last tab of a library releases its runtime.
- A workspace round trip with a missing library, a locked library, an
  off-screen window, and an unknown field (kept).
- Routing between instances, tested through the router interface: a path from
  a second launch opens in the first; a stale socket is taken over.
- Retained images across all windows stay within the budget.

**Field Notes:** windows on several monitors, native menus on macOS, and
opening pimio from each OS file manager while it is running.

## Increment BL3 — Library probe

**Deliverables**

- `core::LibraryProbe`, implemented in `pimio::lore`. It reads the descriptor,
  never opens Lore, and never takes the writer lock. It reports library, inside
  a library, not a library, unreadable, or newer format.
- New libraries are folders named `<name>.pimio` (Q12), under Pictures by
  default. Move keeps the suffix. Rename changes only the display name. The
  descriptor, not the suffix, decides what is a library.
  The registry offers to open valid libraries it does not yet know. Copied
  libraries (the same id twice) are reported, and the user chooses one.
- One shared exclusion rule for scans: library directories, `.lore`, store
  internals, and Picasa originals folders.

**Automated acceptance**

- A table of cases: a library; a path inside one; a moved, copied, restored, or
  locked library; a corrupt descriptor; a newer format; a missing folder; a
  `.pimio` folder with no descriptor.
- Create and Move produce `<name>.pimio` folders, adding the suffix if the
  chosen path lacks it.
  Nothing is written, and hashing the tree before and after gives the same
  result.
- Neither the Library scanner nor the Browser discovery produces anything from
  inside a library.

## Increment BL4 — Browser mode, read-only

**Deliverables**

- `pimio::folders`: discovery (recursive, directory entries only, stops at the
  BL3 boundaries, cancellable), listing (selected folders only, path-and-stat
  identity, capture time read in the background), non-recursive watching, and
  the folder tree model. Add the folder index cache if S2 calls for it.
- A sidebar with roots and media counts. Several folders can be selected, with a
  header for each. The library card offers Open Library and Open in New Window.
- The shared preview and inspector work for Browser items, read-only.
- Start in Pictures on a first launch (Home if there is none). Open Directory…,
  drops of folders and files, command-line paths, and OS open requests.
- The ExifTool first-run prompt appears on the first metadata read in any mode.
- A disposable, size-limited Browser thumbnail cache, with a Settings action
  to clear it.

**Automated acceptance**

- `folders.discovery` and `folders.listing` over an in-memory file system:
  - files deleted and appearing;
  - permission errors;
  - symlinks and junctions, which are not followed;
  - a user folder named `Originals`, which is shown, next to a Picasa one, which is hidden;
  - a 10,000-entry folder listed progressively.
- `folders.never_writes`: browsing, thumbnails, and metadata reads leave the
  tree byte-identical, with the same timestamps.
- Every open and drop case in the design has a defined result.
- Both modes give the same order for every sort key, including ties in
  descending order.

**Field Notes:**

- dragging from Explorer, Finder, and a Linux file manager (X11 and Wayland);
- opening Pictures on first launch, including OS permission prompts;
- a 10,000-image folder;
- scrolling with several windows open.

## Increment BL5 — Picasa edit files and non-destructive edits

**Deliverables**

- `pimio::picasa`, the INI engine described in the
  [Browser editing design](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa):
  - a byte-preserving line model, with both file names;
  - refusal to write files that are not UTF-8;
  - `backuphash` and `moddate`;
  - finding the originals folder, and the Windows hidden attribute.
- Translation between Picasa sections and `core::EditRecipe` in both
  directions, with normalized `Crop` parameters added to the core.
- Picasa stars read from `.picasa.ini` and shown read-only: a badge and a
  "Starred" filter, kept apart from the file's rating (B13).
- Thumbnails and previews that show recipes, cached by recipe digest, in both
  modes. Badges for Picasa edits pimio cannot show, using the rule for
  partially understood chains.
- In Browser mode: rotate and crop are written to `.picasa.ini` when applied,
  with Undo and Redo through `filters`/`redo` (and in-session undo for
  rotation), and Undo All Edits.
- Watch `.picasa.ini` in each displayed folder and reload recipes when it changes.
- Export a Resized Copy: a new file, with no change to the ini.

**Automated acceptance**

- `picasa.ini`:
  - every example and edge case in the spec round-trips byte for byte when
    nothing changes;
  - each kind of edit changes only its own lines;
  - BOM, mixed line endings, duplicate sections, `]` inside names, and keys
    containing spaces;
  - fuzzed input, with no crash and no write.
- `picasa.recipes`: Picasa's geometry order, the 65535 `rect64` divisor, the
  mirrored crop keys, and unknown tokens kept as they are.
- `picasa.stars`: only exactly `yes` counts as starred, and stars survive
  every edit unchanged.
- `tiles.recipe_thumbnails`: editing in either mode changes the tile without
  touching the source file.
- Applying, undoing, redoing, and Undo All Edits never change the photo's
  bytes or timestamps.

## Increment BL6 — Save to Disk, Undo Save, Revert, and metadata edits

Save to Disk needs libumm metadata transfer (U19). Metadata edits do not, and
can land first.

**Deliverables**

- `BrowserEditService`: Save to Disk, following the ordered steps in the
  [design](picasa-browser-editing.md#6-save-to-disk), with recovery on the next
  open; Undo Save; and Revert to Original. JPEG only (Q11). Other formats stay
  editable as recipes and exportable, with Save to Disk shown as unavailable
  and the reason given.
- Canonical metadata edits written in place through libumm, with in-session
  undo. Immediately before the first write to a file, its original is kept
  (Q9). Files are never backed up ahead of a requested change. The space needed is shown
  before writing, totalled for batches.
- Re-reading before each write, with visible conflicts; the operating system's
  reason shown for refused writes (read-only file, locked file, controlled
  folder access).
- A one-time prompt per folder before libumm creates an `.xmp` sidecar.
- Clear naming: **Save to Disk** in Browser mode, **Save** in Library mode.

**Automated acceptance**

- `editing.browser_save` with the fixture corpus:
  - inject a failure at each Save to Disk step: the folder ends up as it was,
    or recoverably saved;
  - Undo Save restores the exact bytes and mtime;
  - canonical metadata survives Save to Disk (once U19 is in);
  - the original is backed up immediately before the first metadata write,
    never again, and never for files that are only viewed or have only
    `.picasa.ini` edits;
  - a file changed outside pimio is reported, not overwritten;
  - files inside a library are refused.
- The test target does not link `pimio::lore`.

**Field Notes:** where a Picasa 3.9 installation exists, Picasa and pimio
round trips (see [verification](picasa-browser-editing.md#10-verification)).

**Follow-up (required, after BL6):** Save to Disk for other formats, each saved
in its own format, in the order and under the conditions in
[Other formats](picasa-browser-editing.md#other-formats-q11).

## Increment BL7 — Library import, timeline, and import history

**Deliverables**

- An empty-library state with Import Files…, Import Folder…, and drag and drop. A
  confirmation shows how many files and how much space. The import runs as a
  visible job with progress, cancel, and a report of anything left undone.
- One Lore checkpoint per import (Q8, decision 0012). Files are prepared in
  `<library>.pimio/import/<import-id>/`, outside Lore's staging area, and
  checked against their SHA-256. They are moved into staging and committed
  only at the end. Incoming items appear at once in an "Importing" group,
  rendered from the source files. Leftover import folders are removed when a
  library opens, and the user is told what was left out. See
  [section 9 of the design](browser-and-library-modes.md#9-how-an-import-appears-in-history-q8).
- Import from a Browser tab (Import into ▸, or drag onto a Library tab), and
  Create Library from This Folder.
- Free space checked first; sources kept until the commit succeeds and never
  deleted ([0005](../decisions/0005-managed-versus-referenced-originals.md)).
- Timeline navigation (years, months, days, Undated, jump to a date) with the
  partial-date rule, replacing the folder tree in Library tabs.

**Automated acceptance**

- `projection.timeline`: full, year-only, year-month, and missing dates; time
  zones near midnight; an empty library.
- Importing 1,000 generated files adds exactly one checkpoint, and every
  item appears in the "Importing" group before it is committed.
- Cancelling, failing, or killing the process at any point commits nothing.
  After a kill, reopening removes the working folder and reports the loss.
  Sources are never changed.
- Save of a Library metadata edit succeeds while an import is running, and
  its checkpoint contains none of the import's items. Cancelling an edit
  leaves the import untouched.
- Low space fails visibly before copying starts.
- Dropping files, folders, mixed items, and nested libraries.

**Field Notes:** a large real import on each platform, and dragging from a
Browser tab to a Library tab in another window.

## Increment BL8 — Capability labels and operations per mode

**Deliverables**

- A capability computed for each file (view only, supported, preferred), from
  libumm's capability reports, the renderers, and the recipe operations. pimio
  keeps no metadata format table of its own.
- The operations table in the [design](browser-and-library-modes.md#55-what-each-mode-can-do)
  is enforced in each mode. Unavailable actions say why. Browser mode never
  pushes conversion. Decision 0014.

**Automated acceptance**

- Fixture cases include a type libumm reads but cannot write, and a type no
  renderer can decode. Library-only actions are absent from Browser tabs.
- Disabled controls expose their reason to accessibility tools.

## Increment BL9 — Picasa library import (#119)

**Deliverables**

- Using `pimio::picasa`, sort each file into one of the four states in #119,
  across an import root. Stars become a library attribute on each record (B14).
- Replay them into Lore history as a baseline, saved edits, and pending edits.
  Pending edits become a recipe where they map to pimio operations, and are
  kept raw otherwise. Legacy `.picasa.ini` files and `.picasaoriginals` are not
  stored in the library. Source folders are not modified.

**Automated acceptance**

- One fixture per state and a tree mixing all four, each checked against the
  resulting history. Operations pimio does not support are reported, never
  lost.

## Increment BL10 — Format conversion (#121)

Waits for BL8, Increment 10's export path, and decision 0014 on how a
conversion appears in history.

**Deliverables**

- Conversion on request in either mode. In Browser mode, pimio suggests trying
  Library mode.
- Conversion targets chosen when a library is created. History shows the
  conversion as one step and keeps the original reachable.

**Automated acceptance**

- A conversion records an explicit link between original and result, never a
  naming convention, and the original stays reachable.
- An interrupted conversion leaves the original and the history intact.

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
- Works in both modes. In Browser mode, writes follow BL6's rules: keeping
  originals, re-reading before each write, and showing conflicts. Group
  suggestions are Library-only (see the
  [operations per mode](browser-and-library-modes.md#55-what-each-mode-can-do)).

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

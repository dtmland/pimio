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

**Order of work:** the Browser and Library modes stream (BL0–BL10) and the
interface stream (UX0–UX5) come first, in the order of the
[dependency table](browser-and-library-modes.md#10-increments). M7–M8 and
increments 9–12 follow. After UX2 and BL3, two tracks can run in parallel:
Browser (BL4–BL6, with UX3) and Library (BL7, with UX4). One step is out of
sequence: video conversion (BL10b) follows Increment 10, whose video export it
shares an encoder with.

## Browser and Library modes (BL0–BL10)

Sources: [#117](https://github.com/dtmland/pimio/issues/117), with
[#118](https://github.com/dtmland/pimio/issues/118),
[#119](https://github.com/dtmland/pimio/issues/119),
[#120](https://github.com/dtmland/pimio/issues/120), and
[#121](https://github.com/dtmland/pimio/issues/121). Each increment implements
a design page:

| Increments | Design |
| --- | --- |
| BL0–BL4 | [Browser and Library modes](browser-and-library-modes.md) |
| BL5, BL6 | [Picasa-compatible editing](picasa-browser-editing.md) |
| BL7 | [Library storage and history](library-storage-and-history.md) |
| BL8, BL10 | [Media capabilities and format conversion](media-capabilities-and-conversion.md) |
| BL9 | [Picasa library import](picasa-library-import.md) |
| UX0–UX5 | [Interface design](interface-design.md) |

Rules for the whole stream:

- All of BL0–BL10 ships before pimio 1.0 (Q6), and the interface increments
  ship with them. 1.0 may need further work defined elsewhere.
- Browser mode never exposes Lore and never edits a file inside a library
  directory. It writes nothing into a folder until the user edits, and then
  only that folder's `.picasa.ini`, its `.picasaoriginals`, and the picture
  being changed.
- Embedded metadata is read and written only through libumm. Save to Disk
  waits for libumm request U19 rather than work around it. `.picasa.ini`
  belongs to `pimio::picasa`, including stars (Q10).
- A library never changes or deletes a source file, and an item's original
  always stays reachable.
- New interface uses the theme, components, and command definitions from UX1.
  Each increment names its interface work.
- New modules follow the [layout and naming conventions](../conventions.md). A
  build change (for example linking Qt Network) is made in every build context,
  as `.github/copilot-instructions.md` requires.
- Each increment updates the [status board](progress.md), adds its Field Notes
  to the [manual checklist](../manual-testing.md), and updates any document
  whose behaviour it changes.

## Increment BL0 — Decisions and spikes

**Deliverables**

- Accepted decisions 0009 (windows, tabs, workspace), 0010 (Browser mode),
  0012 (library storage and history, after S5 and S6), and 0013 (Picasa
  persistence and stars, amending 0007 and 0008). They record the
  [maintainer's answers](browser-and-library-modes.md#2-maintainer-decisions)
  and the answers to the
  [open questions](browser-and-library-modes.md#14-open-questions-and-defaults).
  Final component names.
- U19 filed with libumm and its status kept in the
  [upstream tracker](libumm-upstream-requests.md).
- **S1, two libraries in one process.** Open two `LoreDurableStore`s, each with
  a projection and dispatcher. Commit to both at once and in turn, then close
  one while the other works. Outcome: go; or each library's store in its own
  helper process; or, as a last resort the maintainer must agree to, one
  library at a time.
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
  limit, imports are split into parts that share an id, and the maintainer
  confirms.
- **S6, earlier versions and store growth**
  ([storage design](library-storage-and-history.md#9-spikes-decisions-and-questions)):
  - the LORE calls that list one item's versions and read a file as it was at
    an earlier checkpoint;
  - that read still matching byte for byte after a backup and restore, a
    move, and a reopen;
  - how much the store grows after metadata is written into a large file, and
    after a file is replaced;
  - whether LORE can prune history.

  Outcome: the item model as designed, or its fallback; and whether batch
  metadata writes need a warning.

Spike S7 (the interface in a packaged build) belongs to UX0. Spike S8
(encoders for conversion) is described under BL10. It should start during
BL0, because Q18 and Increment 10's video export depend on its answer.

**Automated acceptance**

- S1, S2, S5, and S6 are committed as tests (`lore.multi_open`,
  `folders.discovery_scale`, `lore.import_commit_scale`,
  `lore.item_versions`) that report measurements and fail only on correctness,
  never on speed. Default sizes stay small enough for CI, with an environment
  variable for the full run, as `lore.binary_content` does.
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
  - `LibraryRuntime`: one per open library, with leases, suspend, and resume,
    and one queue for all writes to that library;
  - a per-tab library facade that keeps today's QML-callable operations.
- Move the ExifTool setup gate into an app-wide `MetadataSetupGate`.
- Remove the root context objects.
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
- **Interface:** the [application frame](interface-design.md#5-the-window),
  built on UX1: menu bar, tab strip, toolbar, status bar, and the sidebar and
  inspector as resizable panels. New Library and Open Library use the system's
  folder dialog. Preferences and About windows.
- View state per tab, with stored settings as defaults for new tabs (revises
  0003).
- Tabs of the same library, in any window, share its runtime and its unsaved
  marker. Closing a window or a library's last tab with unsaved edits asks
  first.
- `workspace.json` records windows (with geometry and panel sizes, moved back
  onto a visible screen if needed) and their tabs. Only each window's active
  tab starts work on restore. A missing or locked library keeps its tab, with
  an explanation.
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
- Every menu command comes from a command definition, and none is missing a
  name or shares a shortcut.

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
- The registry offers to open valid libraries it does not yet know. Copied
  libraries (the same id twice) are reported, and the user chooses one.
- One shared exclusion rule for discovery and import: library directories,
  `.lore`, store internals, and Picasa originals folders.
- Decision 0011.

**Automated acceptance**

- A table of cases: a library; a path inside one; a moved, copied, restored, or
  locked library; a corrupt descriptor; a newer format; a missing folder; a
  `.pimio` folder with no descriptor. The probe writes nothing: hashing the
  tree before and after gives the same result.
- Create and Move produce `<name>.pimio` folders, adding the suffix if the
  chosen path lacks it.
- Neither the importer nor the Browser discovery produces anything from inside
  a library.

## Increment BL4 — Browser mode, read-only

**Deliverables**

- `pimio::folders`: discovery (recursive, directory entries only, stops at the
  BL3 boundaries, cancellable), listing (selected folders only, path-and-stat
  identity, capture time read in the background), non-recursive watching, and
  the folder tree model. Add the folder index cache if S2 calls for it.
- **Interface:** the sidebar's folder tree with media counts; one group per
  selected folder; the library card with Open Library and Open in New Window;
  the viewer and inspector from UX2, read-only; filtering of the folders
  shown.
- Start in Pictures on a first launch (Home if there is none). Open Directory…,
  drops of folders and files, command-line paths, and OS open requests.
- The ExifTool first-run prompt appears on the first metadata read in any mode.
- A disposable, size-limited Browser thumbnail cache, with a Preferences action
  to clear it.

**Automated acceptance**

- `folders.discovery` and `folders.listing` over an in-memory file system:
  - files deleted and appearing;
  - permission errors;
  - symlinks and junctions, which are not followed;
  - an `Originals` folder holding kept originals, which are hidden, and one
    unmatched picture, which is shown;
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
- **Interface:** the [editor](interface-design.md#7-viewer-and-editor) from
  UX3.
- Watch `.picasa.ini` in each displayed folder and reload recipes when it changes.
- Export a Resized Copy: a new file, with no change to the ini.
- A folder pimio cannot write to is browsed normally, and edit commands there
  say why they are unavailable.
- One write queue per folder, shared by every tab and window.

**Automated acceptance**

- Two tabs editing pictures in the same folder at the same time lose neither
  change.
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

## Increment BL6 — Browser writes: metadata, Save to Disk, and file operations

Three steps. BL6a and BL6c need nothing from libumm beyond what exists. BL6b
needs metadata transfer (U19).

**BL6a, metadata edits**

- Canonical metadata edits written in place through libumm, with in-session
  undo.
- Immediately before the first write to a file, its original is kept (Q9).
  Files are never backed up ahead of a requested change. The space needed is
  shown before writing, totalled for batches.
- Each target is re-read before it is written, and conflicts are shown. A
  refused write shows the operating system's reason (read-only file, locked
  file, controlled folder access).
- A one-time prompt per folder before libumm creates an `.xmp` sidecar. Where
  metadata goes into a sidecar, the sidecar as it was is what is kept, not a
  copy of the picture.
- pimio asks about keeping originals once per folder, not once per file.

**BL6b, Save to Disk, Undo Save, and Revert**

- `BrowserEditService`: Save to Disk, following the ordered steps in the
  [design](picasa-browser-editing.md#6-save-to-disk); Undo Save; and Revert to
  Original.
- A kept original is never overwritten. The
  ["Saving again"](picasa-browser-editing.md#6-save-to-disk) rules decide what
  a second Save renders from, and when it is unavailable. pimio records the
  hash of each file it saves, in its own data folder, to apply them.
- A journal in pimio's data folder for Save to Disk, Undo Save, Revert, and
  (in BL6c) moves and renames. Recovery after a crash reads the journal and
  never infers an interrupted operation from a folder's contents.
- The saved file keeps the source's colour profile.
- JPEG only (Q11). Other formats stay editable as recipes and exportable, with
  Save to Disk shown as unavailable and the reason given.
- Save to Disk for a selection, and for a folder from its header, as one job
  with progress and Cancel.
- Clear naming: **Save to Disk** in Browser mode, **Save** in Library mode.

**BL6c, move, rename, and delete**

- Move to Trash, Rename, Move to Folder, and Copy to Folder, following the
  [rules](picasa-browser-editing.md#8-moving-renaming-and-deleting): the
  picture's `.picasa.ini` section and its kept original travel with it.
- Dragging a picture onto a folder in the sidebar.

**Automated acceptance**

- `editing.browser_metadata` (BL6a):
  - the original is backed up immediately before the first metadata write,
    never again, and never for files that are only viewed or have only
    `.picasa.ini` edits;
  - a metadata change to a picture with a waiting rotation leaves that
    rotation in the main section, and a later Save applies it once;
  - for a type whose metadata goes into a sidecar, the first change creates
    the sidecar and Revert removes it; a sidecar changed by another program
    since is not removed without asking;
  - a file changed outside pimio is reported, not overwritten;
  - files inside a library are refused.
- `editing.browser_save` (BL6b), with the fixture corpus:
  - inject a failure at each Save to Disk step: the folder ends up as it was,
    or recoverably saved;
  - an original kept earlier, by a metadata change or a previous save, is
    byte-identical after a later Save, after a failed Save, and after its
    rollback;
  - a picture that was saved and then edited again is not mistaken for an
    interrupted Save;
  - a second Save of a file pimio saved, unchanged since, renders from the
    kept original, and Revert then restores that original with all edits
    listed as unsaved;
  - the same holds when the earlier save included a mirror;
  - a saved picture that another program has since changed, even by a small,
    low-contrast retouch, is rendered from the current file, never from its
    original, and the retouch survives the Save;
  - a second Save over edits pimio cannot render is refused with a reason;
  - Undo Save returns the folder exactly to its state before the Save. After a
    metadata change followed by a first Save, that state is the picture with
    its changed metadata, and the kept original is untouched;
  - canonical metadata and the colour profile survive Save to Disk;
  - in a batch, one failing picture is reported and the rest are saved.
- `editing.browser_file_operations` (BL6c):
  - after a rename or a move, the picture shows the same edits, and Revert to
    Original still restores its kept original;
  - a picture restored from the trash shows its edits again;
  - stopping at each step of a move or rename, including a move across
    volumes, ends in a completed or undone operation after the next start,
    never a lost picture;
  - name collisions, read-only destinations, and library directories are
    refused.
- None of these test targets links `pimio::lore`.

**Field Notes:** where a Picasa 3.9 installation exists, Picasa and pimio
round trips (see [verification](picasa-browser-editing.md#11-verification)).

**Follow-up (required, after BL6):** Save to Disk for other formats, each saved
in its own format, in the order and under the conditions in
[Other formats](picasa-browser-editing.md#other-formats-q11).

## Increment BL7 — Library import, timeline, and history

Three steps, following
[Library storage and history](library-storage-and-history.md).

**BL7a, import**

- Import Files…, Import Folder…, drag and drop, Import into ▸ from a Browser
  tab, and Create Library from This Folder.
- The [four import steps](library-storage-and-history.md#62-one-checkpoint-prepared-outside-lores-staging-area):
  plan, prepare in `<name>.pimio/import/<import-id>/`, commit once, and
  finish. A journal makes an interrupted import end as complete or as not
  started.
- Checkpoints carry a structured operation, and each import leaves an import
  record.
- Every record carries its origin from the moment it is imported: the import,
  and the fingerprint, size, format, and name of the bytes as imported. BL7c
  builds on this; duplicate detection needs it at once.
- At the commit step, under the library's write queue, the prepared work is
  checked against the library as it then is.
- [What an import accepts](library-storage-and-history.md#64-what-an-import-accepts):
  every listed media type; duplicates skipped and listed (B15); the same
  content with different edit data listed apart and never skipped silently;
  other files reported; libraries refused. Until BL9, a source with Picasa edit data is
  reported before anything is copied.
- Free space is checked first. Sources are never changed or deleted.
- If Q16 is accepted, `--library <folder>` and the watched-folder scan are
  retired.
- **Interface:** the import confirmation, the "Importing" group, and the
  summary, from UX4.

**BL7b, timeline**

- Timeline navigation (years, months, days, Undated, jump to a date) with the
  partial-date rule, replacing the folder tree in Library tabs.
- A date-range filter beside the search and filters UX2 delivered.

**BL7c, item versions and history**

- `DurableStore` gains an item's history and reading a file at an earlier
  checkpoint, as S6 established.
- Records carry their earlier states, and an item's sidecar is tied to it, so
  that both are restored together
  ([item model](library-storage-and-history.md#4-items-versions-and-relationships)).
- Revert to Original, which keeps the item's metadata unless the user chooses
  otherwise; Restore; Export Original; Undo Import; and Remove from Library.
- **Interface:** the item's history in the inspector and the library's recent
  operations, from UX4.

**Automated acceptance**

- Importing 1,000 generated files adds exactly one checkpoint, and every item
  appears in the "Importing" group before it is committed.
- Cancelling, failing, or killing the process at any step commits nothing or
  everything. After a kill, reopening cleans up and reports what happened.
  Sources are never changed.
- Saving a Library metadata edit succeeds while an import is preparing, and
  its checkpoint contains none of the import's items. Cancelling an edit
  leaves the import untouched.
- A second import of the same files adds nothing and lists them as already
  present, including files whose library copy has since had metadata written
  into it or has been converted. A file with the same content but a different sidecar is listed
  apart, not skipped.
- A Save that lands while an import is preparing is not lost, and an item it
  touched is not reported as a duplicate by mistake.
- Low space fails visibly before copying starts.
- Dropping files, folders, mixed items, and nested libraries.
- `projection.timeline`: full, year-only, year-month, and missing dates; time
  zones near midnight; an empty library.
- `lore.item_versions`: after metadata is written into an item, Export
  Original yields the imported bytes exactly and changes nothing in the
  library. Revert to Original with "discard metadata changes" makes those
  bytes current; without it, the picture data matches the original and the
  canonical metadata matches the item's. A reverted state can itself be
  restored. An item with a sidecar is restored together with it. All of this
  still holds after a backup and restore and a move.
- Undo Import removes exactly that import's items, and asks about items changed
  since.

**Field Notes:** a large real import on each platform, and dragging from a
Browser tab to a Library tab in another window.

## Increment BL8 — Capability labels and operations per mode

**Deliverables**

- [Capabilities](media-capabilities-and-conversion.md#2-capabilities-are-computed-for-each-file)
  computed for each file from libumm's access report, the renderers, and the
  recipe operations, and cached. pimio keeps no format table of its own.
- The four [labels](media-capabilities-and-conversion.md#3-labels): Preferred,
  Supported, View-only, and Not viewable.
- A content check for files whose extension pimio does not know. Files it
  cannot identify are counted in the folder header.
- The [operations table](browser-and-library-modes.md#55-what-each-mode-can-do)
  is enforced in each mode. Every unavailable command gives its reason.
  Browser mode never suggests conversion.
- **Interface:** badges for View-only and Not viewable, the label and reasons
  in the inspector, a filter, and counts by label in the import summary.
- Decision 0014, capabilities part.

**Automated acceptance**

- `capabilities.report` runs the fixture corpus and prints the capability
  table. It is checked into the test output, so a change in a dependency that
  alters a capability is visible in review.
- Fixture cases include a type libumm reads but cannot write, a type no
  renderer can decode, and a file whose content does not match its extension.
- Library-only commands are absent from Browser tabs.
- Disabled controls expose their reason to accessibility tools.

## Increment BL9 — Picasa library import (#119)

Follows [Picasa library import](picasa-library-import.md). It also imports
folders edited in pimio's Browser mode, which writes the same files.

**Deliverables**

- Classification of each picture into the
  [states](picasa-library-import.md#3-classifying-each-picture) of the design,
  using `pimio::picasa`.
- Two checkpoints for a folder with Picasa edit data: originals, then Picasa's
  edits (Q14). All files for both are prepared before the first commit, and an
  interruption between them is completed on the next open.
- Unsaved Picasa edits become recipes (Q15). Operations pimio does not support
  are kept in place as raw tokens.
- Each picture's `.picasa.ini` section is kept with its item (B17), stars are
  kept (B14), and folder data goes into the import record.
- Kept originals are recognized file by file. One with no picture beside it
  is listed, not imported, unless the user asks (B16). Other files in a
  visible `Originals` folder are imported as pictures.
- Each picture is read together with its section and its original under the
  folder's write queue.
- A picture already in the library whose edits have changed in the source is
  listed as "same picture, different edits".
- `.picasa.ini` files and originals folders are not stored as files. Source
  folders are not modified.
- **Interface:** the import summary counts each state and each unsupported
  operation. An item's history lists "Original" and "Saved in Picasa".
- Decision 0017.

**Automated acceptance**

- One fixture folder per state and a tree mixing them. For each item, the
  origin equals the file in the originals folder byte for byte, the current
  bytes equal the picture file, and the recipe equals the translation of the
  waiting edits.
- Revert to Original on a saved picture restores the true original.
- Unsupported operations survive a pimio edit and a save unchanged and in
  place.
- Stopping at every step, including between the two checkpoints, ends in a
  complete import or none after the next open.
- The source tree is byte-identical before and after, with the same
  timestamps. A second import of the same folder adds no items, including
  after a saved picture's item has had metadata written into it and has been
  converted.
- An `Originals` folder with matched originals and one unmatched file imports
  the matched ones as originals and the other as a picture.
- An import that overlaps a Save to Disk in the same folder never produces a
  saved picture with its saved edits still waiting.

## Increment BL10 — Format conversion (#121)

Follows [conversion](media-capabilities-and-conversion.md#6-conversion), in two
steps. Both are required before 1.0 (Q6).

**S8, conversion spike.** The encoder routes on all three platforms; quality,
speed, and size on fixture clips; metadata carried through libumm with the
capture time unchanged. Its result completes decision 0014 and informs Q18.
It starts during BL0.

**BL10a, images, and the conversion machinery.** Waits for BL7c and BL8.

- **Convert…** in a library: the selected items' bytes are replaced in one
  checkpoint. Each record gains an earlier-state entry. Restore, Revert to
  Original, and Export Original work.
- **Convert a Copy…** in Browser mode: a new file beside the original. The
  picture's `.picasa.ini` section is copied to the new name, and the original
  and its data are left untouched.
- Conversion targets chosen from the preferred formats, stored in the library.
  An option, off by default, converts after each import as a separate
  checkpoint (Q17).
- The [conversion rules](media-capabilities-and-conversion.md#6-conversion):
  geometry and timing kept, metadata carried, the result checked, preferred
  formats left alone, and unsuitable files refused with a reason.
- A conversion is prepared outside Lore's staging area, with progress, Cancel,
  and a space check. Before the commit, each item is checked against the state
  it was converted from.

**BL10b, video.** Waits for BL10a, Increment 10's video export, and an encoder
cleared by Q18.

- Video conversion through the same commands, with duration, frame rate, and
  rotation kept.
- If Q18 clears no encoder, the maintainer decides whether video conversion is
  dropped. It is not left out silently.

**Automated acceptance**

- After a conversion the item has the same id, and its capture time, frame
  size, orientation, and duration are unchanged.
- Canonical metadata reads back equal.
- Restoring the state before conversion yields the pre-conversion bytes
  exactly, including after a further edit to the converted item.
- For an item with an earlier original, such as a picture saved in Picasa,
  Revert to Original with metadata discarded yields the imported bytes
  exactly, not the pre-conversion ones.
- A Save that lands on an item while it is being converted is not overwritten:
  that item is converted again or reported.
- An interrupted conversion leaves the items and the history as they were.
- Files that are Not viewable, RAW files, and animations are refused with a
  reason.
- Convert a Copy leaves the original file, its section, and its kept original
  unchanged, and the copy shows the same unsaved edits.

## Interface stream (UX0–UX5)

These increments implement the [interface design](interface-design.md). They
run alongside the BL increments, which name the interface work they depend on.

### UX0 — Interface decisions and prototype

**Deliverables**

- Decision 0015: the control style, the theme and its default (Q19), the
  tokens, the icon set and its licence, and how icons are drawn.
- Decision 0016: the selection rules, command definitions, shortcuts, the undo
  list, and the rules for dialogs and messages.
- A prototype of the frame, grid, viewer, and inspector with sample data, in
  light and dark.
- **S7, the interface in a packaged build:** the style, the icons, the
  system's file dialogs, and the application icon all work from a release
  archive on each platform. Any Qt module this adds is recorded as a build
  change for every context.
- An assessment of showing photos in the display's colour space.

**Automated acceptance**

- The prototype starts from a packaged archive on all three platforms, and its
  screenshots are attached to decision 0015.
- The build contract tests pass with any added module.
- No product code depends on the prototype.

### UX1 — Design system and commands

Follows BL1, because its rules forbid the process-wide QML objects that BL1b
removes.

**Deliverables**

- `Pimio.Ui`: the theme and the building blocks. `ApplicationWindow` with the
  chosen style replaces the bare `Window`.
- Command definitions, from which menus, toolbars, and the shortcuts list are
  built.
- The gallery program.
- The application icon, in each platform's packaging.
- Today's screens restyled with the theme and components, with no change in
  behaviour.

**Automated acceptance**

- Rule tests fail on: a colour value or pixel font size outside `Pimio.Ui`; an
  interactive item with no accessible name; a command with no name or a shared
  shortcut; a QML file that reads a process-wide object.
- Every text and background pair in the theme meets its contrast target, in
  both schemes.
- The existing `app.*` and `studio.*` tests pass without changing what they
  check.
- Studio saves gallery screenshots in both schemes for review.

### UX2 — Grid interaction, viewer, inspector, and search

Follows BL2, because the viewer and inspector live inside the frame.

**Deliverables**

- A selection model in `pimio::tiles`, with the
  [gestures and keys](interface-design.md#62-selection-mouse-and-keyboard) of
  the design. A click selects; a double-click opens.
- Context menus, tooltips, and dragging pictures out to other programs.
- Group headers and badges.
- The viewer inside the tab: zoom, pan, filmstrip, and full screen. Photos
  that carry a colour profile are converted for display; stored and exported
  files keep their own.
- The inspector: information, a metadata form with a control suited to each
  property, all metadata, and editing several items at once.
- The search field and filters, working for a library through the existing
  projection queries. Browser tabs gain filtering in BL4.
- Designed empty and error states.

**Automated acceptance**

- `tiles.selection`: every row of the gesture table, across groups.
- Studio: click, Ctrl+click, Shift+click, rubber band, keyboard, and context
  menu; zoom and pan; a metadata change applied to several items; mixed
  values.
- The existing smoke tests are updated for "a click selects", and say so.
- With pictures selected and the focus in an inspector field, typing digits,
  deleting text, selecting all, and undoing affect only the field.
- Adobe RGB and Display P3 fixtures are shown with the expected colours, and
  an export of each keeps its profile.
- The accessibility walk passes for every screen.

**Field Notes:** wheel and touchpad feel is unchanged (MT-7.5.1 to MT-7.5.3).

### UX3 — Editor

**Deliverables**

- Rotate and crop tools. The crop overlay has handles, fixed proportions, and
  a thirds guide, and works from the keyboard.
- Undo and Redo as buttons, menu items that name the step, and shortcuts. A
  library has one undo list shared by its tabs; a Browser tab has its own.
- Compare with the unedited picture. The state line.
- The Save to Disk, Revert, and Save confirmations, and Save to Disk from a
  group header.

**Automated acceptance**

- Crop geometry: normalized rectangles, fixed proportions, and crop after
  rotation.
- The undo list: each command, its name, and its inverse.
- Studio: rotate, crop, undo, redo, and compare, with the picture file
  unchanged throughout.

### UX4 — Activity, import, and history interface

**Deliverables**

- The activity panel and notifications, fed by the job queue.
- The import confirmation, the "Importing" group, and the import summary.
- The timeline sidebar, with a label that names the date in view while
  scrolling.
- The item's history, and the library's recent operations.
- Library commands as guided steps with system dialogs, replacing the Library
  Manager dialog. Preferences regrouped by purpose.

**Automated acceptance**

- Every long job appears with progress and Cancel, and a failed job stays
  visible until dismissed.
- Studio: an import, a cancelled import, and Undo Import.
- No dialog asks for a path as text.

### UX5 — Accessibility, translation readiness, and polish

**Deliverables**

- A screen-reader pass and a keyboard-only pass on each platform.
- Reduced motion and system text size honoured.
- The placeholder-text run and a right-to-left check.
- A review against each platform's conventions.
- The [fluidity](interface-design.md#15-fluidity) measurements.
- An interface checklist in the manual tests.

**Automated acceptance**

- The accessibility walk finds no unnamed interactive item on any screen.
- The placeholder-text run shows no clipped label.
- Fluidity numbers are published with the performance results.

**Field Notes:** the interface checklist, signed off on each platform.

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

Follows the [capture time design](capture-time-and-time-zones.md)
([#126](https://github.com/dtmland/pimio/issues/126)), which is proposed and
has [open decisions](capture-time-and-time-zones.md#14-open-decisions-and-defaults)
T1–T5. Its [evidence page](capture-time-evidence.md) holds the test dates and
expected results. The increment is delivered in steps. Start with 9a and
9b's verified known-offset cases; other formats and recovery need testing.
9c and 9e wait for upstream requests.

Rules for the whole increment:

- Capture time is libumm's canonical `dateCreated`, read and written through
  the same cross-media accessor for photos and videos. pimio respects libumm's
  partial precision and its rule never to invent a UTC offset. It does no
  date arithmetic on raw tags; shifts and offset changes use libumm's
  `umm::shift` and `umm::withOffset` (U8).
- pimio saves a clock time and a numeric offset, never a zone name. It never
  uses the computer's time zone unless the user has accepted it as the home
  time zone, never writes an assumed offset, and never chooses between two
  candidates for a write. Ambiguous timeline placement uses the marked,
  deterministic convention in the design.
- Nothing is written without a preview and the user's Apply. A change that
  cannot be written is shown with libumm's reason, and is never counted as
  done.
- Works in both modes, and follows BL6a and BL7c. In Browser mode, writes
  follow BL6a's rules: keeping originals, re-reading before each write, and
  showing conflicts. In a library, a batch shows the space it will add before
  it writes ([storage costs](library-storage-and-history.md#3-what-storage-costs)).

**Spikes and decisions**

- **S9, clock rules in every build context.** Build CCTZ and a bundle of the
  IANA database in CI, Release, the Linux container, and the Windows harness.
  Run the test dates on all three platforms, beside Qt's own `QTimeZone`.
  Outcome: decision T2, with measured Windows and macOS results. Committed as
  `timezone.rules` and `timezone.platform_rules`; the second reports and never
  fails.
- **S10, the lookup from coordinates.** Build ZoneDetect with each compiler,
  load a database pimio built from the boundary data, and compare a fixed list
  of places and a random sample with stored reference results. Outcome:
  decision T3.
- Decisions 0018, the capture time model and order (T1), and 0019, time zone
  data and components (T2 and T4), before 9a. S10's result adds the lookup
  (T3) to 0019 before 9d.
- Requests U20–U25 filed with libumm and tracked in the
  [upstream tracker](libumm-upstream-requests.md) (T5).

**9a, time model, rules, and order** (needs S9)

- The rules engine and its data, behind `core::TimeZoneRules`. It never reads
  the computer's time zone.
- `CaptureTime` carries its precision. An item's place on the timeline is its
  instant when the offset is known, and its clock time read in the home time
  zone when it is not, marked as assumed. Until a home time zone is accepted,
  order stays by clock time, as today.
- The home time zone: one per library, stored with it, and one in Preferences
  for Browser tabs. pimio proposes the computer's zone and uses it only once
  accepted.
- "No time zone" and "No capture date" filters. The file-date fallback no
  longer depends on the computer's time zone.
- The cases join BL1a's ordering contract, and BL7b's timeline uses them.

**9b, the command and the time zone job**

- **Adjust Date and Time…** for the selection: a plan with each item's time
  now, its time after, the resulting instant, and a status; then Apply.
- The time zone job: where the items were taken and what the camera's clock
  was set to. The first adds an offset and leaves the clock time alone. When
  the two differ, the clock time moves by the difference between the zones on
  that date.
- A searchable city and zone picker, with an offset as a last resort.
- Offer the accepted home zone as a weak, labelled suggestion.
- A clock time that happened twice, or never, gives two candidates and no
  choice by pimio. Items that already record an offset are skipped unless the
  user includes them.
- In a library, the Save records the job, its inputs, the choices made, and
  the data versions in the checkpoint's operation.
- **Interface:** the dialog, and the inspector's date control from UX2 showing
  precision, offset, and "time zone not recorded". Changing a clock time keeps
  the recorded offset in view and says when it no longer fits.

**9c, shift and set** (needs U20 and U21)

- Shift: by an amount, or by correcting one item so that the rest follow.
  Explain why year and year-month values permit only a zero shift instead of
  silently widening their precision.
- Set: one date for the selection at the precision known, optionally spaced
  to keep the order on screen (ordered redistribution).

**9d, suggestions** (the lookup needs S10)

- Suggestions from coordinates in the file and from neighbouring items that
  have an offset, alongside the home-zone suggestion in 9b. Each names its
  evidence and carries its warnings in words: near a border, before 1970,
  newer than the data.
- No suggestion at sea, where no zone is found, or before a place had
  standard time. The lookup is optional at run time, and says why when it is
  unavailable.
- A "Time zone does not match location" filter.

**9e, videos and GPS time** (needs U22 and U23)

- A date held only in a video's container is read, shown with its two
  readings (UTC, or the camera's clock), and written back.
- GPS time as a cross-check on the clock time.

**9f, reordering and group suggestions**

- Drag/drop reordering ([#123](https://github.com/dtmland/pimio/issues/123)).
- Related-time/location group suggestions that never modify metadata silently
  ([#122](https://github.com/dtmland/pimio/issues/122)). Group suggestions are
  Library-only (see the
  [operations per mode](browser-and-library-modes.md#55-what-each-mode-can-do)).

**Automated acceptance**

- `timezone.rules`, on all three platforms with the shipped data: every row of
  the [test dates](capture-time-evidence.md#21-test-dates-and-expected-results)
  with the same expected values everywhere, covering DST gaps and folds, leap
  days, offsets that are not whole hours, old dates, and unknown zone names.
- `core.capture_placement`: order by instant with a home time zone and by
  clock time without one; assumed items reported as assumed; ties; a
  file-date fallback that does not change with the computer's zone. The
  projection's SQL and the in-memory sort give the same results.
- `editing.time_adjust_plan`: the status of every item in a mixed selection
  for each job. Nothing with two candidates is applied without a choice.
- `metadata.capture_time_write`: for each file type the value reads back
  equal through libumm, ExifTool finds it in the tags the design lists, and
  all other metadata and the payload digest are unchanged. Cases that wait
  for U20–U22 are expected failures tied to the pinned libumm version.
- Undo before Save and reload after Save in a library. In a Browser tab the
  original is kept before the first write, and a cancelled batch reports what
  it wrote and leaves the rest byte-identical.
- A saved value does not change when the rules data is replaced.
- `timezone.lookup` (9d): places with one zone, two zones, and none, and the
  unavailable state.
- QML interaction tests verify preview, a choice between two candidates,
  confirmation, cancellation, and accessibility of uncertainty messages.

**Field Notes:** the
[interoperability matrix](capture-time-evidence.md#64-manual-interoperability-matrix),
signed off where the programs are available.

## Increment 10 — Video Playback, Trim, and Scene Suggestions

**Deliverables**

- Playback adapter with software fallback, video detail view, trim recipe, and
  export path.
- Stream-copy eligibility reporting and optional scene suggestions.
- The encoder for re-encoded export is the one that spike S8 and question Q18
  settle. Video conversion
  ([BL10b](#increment-bl10--format-conversion-121)) builds on this export
  path.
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
- When a location is assigned or corrected on an item that has a time of day,
  pimio offers the matching time zone as a suggestion
  ([Increment 9d](#increment-9--timestamp-repair-and-organization-workflows))
  and never applies it. Neither increment waits for the other.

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

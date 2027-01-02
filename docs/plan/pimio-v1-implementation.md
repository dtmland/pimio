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
| BL0–BL3 | [Browser and Library modes](browser-and-library-modes.md) |
| BL4 | [Browsing folders](browser-folders.md) |
| BL5, BL6 | [Picasa-compatible editing](picasa-browser-editing.md); [files and folders](browser-file-operations.md) |
| BL7 | [Library storage and history](library-storage-and-history.md) |
| BL8, BL10 | [Media capabilities and format conversion](media-capabilities-and-conversion.md) |
| BL9 | [Picasa library import](picasa-library-import.md) |
| UX0–UX5 | [Interface design](interface-design.md) |
| BL1a, UX2, BL4, BL7b, Increment 9 | [Custom order](custom-order.md) (#123) |
| All | [What pimio takes from Picasa](picasa-review.md), with the specification's reference and tag for each fact |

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
- Everything pimio keeps for itself is marked durable or disposable
  ([where state lives](browser-and-library-modes.md#9-where-state-lives)).
  Nothing the user made is in a cache, and Clear Caches removes only what
  can be rebuilt.
- A statement about how Picasa behaves cites the specification. Where the
  specification marks a fact as inferred or unknown, pimio's rule is its own
  and a test or a Field Note checks it.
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
  [open questions](browser-and-library-modes.md#14-open-questions-and-defaults),
  including Q20.
  Final component names.
- Track the proposed U19 metadata-transfer request and U20 classification
  request in the [upstream request log](libumm-upstream-requests.md), including
  filing and adoption status.
- **S1, two libraries in one process.** Open two `LoreDurableStore`s, each with
  a projection and dispatcher. Commit to both at once and in turn, then close
  one while the other works. Outcome: go; or each library's store in its own
  helper process; or, as a last resort the maintainer must agree to, one
  library at a time.
- **S2, Browser scale.** Discovery over a tree of 5,000 folders and 100,000
  files. Listing a 10,000-file folder with path-and-stat keys. Capture-time
  reads through libumm batches while an interactive read waits. Record time to
  first tile, time to a complete sort, memory, and the interactive delay.
  Also ([browsing folders](browser-folders.md#11-spike-s2-and-verification)):
  - a root of 5,000 folders shown with Include Subfolders;
  - the sidebar's list by date, with and without the folder index;
  - the folder index: its size for 100,000 files, and what a second visit
    saves;
  - whether a cheap content key is worth computing, so that the index and
    thumbnails survive a moved folder.

  Outcome: batch size, whether `UmmWorker` needs a priority lane, the size
  and form of the folder index, and whether the continuous view needs a
  limit.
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
  affect pimio ([the list](picasa-review.md#20-unknowns-that-pimio-depends-on)):
  - Revert after a Save that Picasa did not make, and whether Picasa offers
    Revert for an original that another program kept;
  - which crop key Picasa honours;
  - the frame of a crop on a picture that is also rotated, and whether
    `rotate=` turns the picture before or after its EXIF orientation
    (orientations 3, 6, and 8);
  - whether an edit removed from `.picasa.ini` comes back from Picasa's
    database;
  - whether a description written through libumm shows as Picasa's caption,
    and the reverse;
  - how Picasa's own drag looks when pictures are rearranged, for #123.

  The crop and rotation results are a gate for BL5's authoring. The
  removed-edit result is a gate for BL6b.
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
BL0, because Increment 10's video export and conversion on import (Q17) both
depend on its answer.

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
- The contract includes **Browser-only Custom**: the folder source can be
  arranged; the projection rejects arrangements and stays chronological
  ([custom order](custom-order.md#8-the-tile-layer)). No interface for it yet.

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
- `tiles.custom_order`: Browser handles unarranged and removed items and
  selected blocks; Library rejects Custom and file-based sorts. Shared
  chronology tests cover stable ties and partial dates.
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
  onto a visible screen if needed), their tabs, and the Browser roots. A
  Browser tab's sort state can be Custom; Library stays chronological.
  Only each window's active
  tab starts work on restore. A missing or locked library keeps its tab, with
  an explanation.
- pimio's own files are written atomically. Quit asks only when work is
  pending and never cuts a job short. After an exit that was not clean, or
  with Shift held at start, journals are replayed and no tab starts work
  until the user chooses it
  ([windows and tabs](browser-and-library-modes.md#51-windows-and-tabs)).
- Single instance: a second launch passes its paths to the running instance and
  exits. macOS file-open events are handled the same way.
- Inactive tabs release their thumbnails.

**Automated acceptance**

- Two windows with three tabs, each with its own sort and tile size. Moving a
  tab keeps its state. Saving in one window clears the unsaved marker in the
  other. Closing the last tab of a library releases its runtime.
- A workspace round trip with a missing library, a locked library, an
  off-screen window, and an unknown field (kept).
- Killing pimio while it writes the workspace leaves the previous workspace
  readable. A start after that restores the tabs and starts none of them.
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

Two steps, following [Browsing folders](browser-folders.md). Neither writes
anything into a user's folder.

**BL4a, folders and listing**

- `pimio::folders`:
  - discovery: recursive, directory entries only, cancellable, expanded
    folders first, with the written
    [list of what it does not enter](browser-folders.md#51-what-discovery-does-not-enter);
  - listing: the folders shown, path-and-stat identity, capture time read in
    the background;
  - watching without recursion: an event means list again and compare;
    Refresh;
  - the sidebar's tree model.
- Roots that are remembered, Remove from Sidebar, and Skip This Folder.
- The [folder index](browser-folders.md#7-the-folder-index): the folders
  found, each file's size, dates, and kind, the files that could not be read,
  and the versions of the components that read them. What it holds is shown
  first and then checked.
- **Interface:** the sidebar's folder tree with media counts; one group per
  selected folder, with its header and the folder menu; Next Folder and
  Previous Folder; the library card with Open Library and Open in New Window;
  the viewer and inspector from UX2, read-only; filtering of the folders
  shown. Commands that write appear with BL5 and BL6.
- Start in Pictures on a first launch (Home if there is none), with the
  statement that nothing is moved, copied, or changed. Open Directory…,
  drops of folders and files, command-line paths, and OS open requests.
- The ExifTool first-run prompt appears on the first metadata read in any mode.
- A disposable, size-limited Browser thumbnail cache, with a Preferences action
  to clear it.

**BL4b, the list by date, the continuous view, and custom order**

- The sidebar's [list by date](browser-folders.md#32-a-tree-or-a-list-by-date),
  under a heading for each year, with a folder's date taken from the index.
- Include Subfolders: a folder and everything below it as one scroll, with
  groups listed as they come near the view.
- Search and filters over folders that are not yet listed, as a background
  job.
- [Custom order](custom-order.md) in Browser tabs: the arrangements of
  folders in pimio's own data, Arrange By, Clear Arrangement, and the note at
  first use. UX2 provides the dragging.

**Automated acceptance**

- `folders.discovery` and `folders.listing` over an in-memory file system:
  - files deleted and appearing;
  - permission errors;
  - symlinks and junctions, which are not followed;
  - each kind of folder that discovery does not enter, and the same folder
    opened directly, which is shown;
  - an `Originals` folder holding kept originals, which are hidden, and one
    unmatched picture, which is shown; the sidebar's count agrees with the
    listing;
  - a video's `.THM` companion and a Picasa project file, which are not
    listed;
  - a 10,000-entry folder listed progressively.
- `folders.index`: a folder visited before sorts without reading metadata
  first; a file whose size or time changed is read again at once; a file
  changed with its times put back is caught by the background read; Clear
  Caches removes the index and nothing else the user would miss.
- `folders.never_writes`: browsing, thumbnails, metadata reads, the index,
  the list by date, and arranging leave the tree byte-identical, with the
  same timestamps.
- `folders.arrangements`: an arrangement survives a restart and Clear Caches;
  two tabs on one folder show the same order; a folder that disappears and
  returns keeps its arrangement
  ([the full list](custom-order.md#10-verification)).
- Every open and drop case in the design has a defined result.
- Both modes agree on shared chronological cases and stable ties. Browser
  file-based sorts and Custom are absent from Library tabs.

**Field Notes:**

- dragging from Explorer, Finder, and a Linux file manager (X11 and Wayland);
- opening Pictures on first launch, including OS permission prompts;
- a 10,000-image folder;
- a root with thousands of folders, in the list by date and with Include
  Subfolders;
- scrolling with several windows open.

## Increment BL5 — Picasa edit files and non-destructive edits

**Deliverables**

- `pimio::picasa`, the INI engine described in the
  [Browser editing design](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa):
  - a byte-preserving line model, with both file names;
  - refusal to write files that are not UTF-8;
  - `backuphash` and `moddate`;
  - finding the originals folder, and the Windows hidden attribute;
  - the rules for a key that appears twice, and for names the file cannot
    carry.
- Translation between Picasa sections and `core::EditRecipe` in both
  directions, with normalized `Crop` parameters added to the core.
- Picasa's own rules for reading a section
  ([mapping](picasa-browser-editing.md#5-mapping-to-pimios-recipe-model)):
  - only the last crop of a chain is applied, a new crop replaces a crop that
    is the chain's last entry, and the `crop=` key always equals it;
  - one test for [edits waiting](picasa-browser-editing.md#what-counts-as-an-edit),
    by which `rotate(0)` is not an edit;
  - the chain is read as strictly as Picasa reads it, and its text is kept.
- Picasa stars read from `.picasa.ini` and shown read-only: a badge and a
  "Starred" filter, kept apart from the file's rating (B13).
- Read and display Picasa folder information, hidden marks, and INI-only
  captions, keywords, and geotags separately from file metadata (Q20).
  Hidden items are badged and filterable, not omitted by default.
- Thumbnails and previews that show recipes, cached by recipe digest, in both
  modes. Badges for Picasa edits pimio cannot show, using the rule for
  partially understood chains.
- In Browser mode: rotate and crop are written to `.picasa.ini` when applied,
  with Undo and Redo through `filters`/`redo` (and in-session undo for
  rotation), and Undo All Edits. Undo in the editor reaches entries from
  earlier sessions and from Picasa.
- **Interface:** the [editor](interface-design.md#7-viewer-and-editor) from
  UX3.
- Watch `.picasa.ini` in each displayed folder and reload recipes when it changes.
- [Export a Copy](browser-file-operations.md#6-export-a-copy): new files at
  a chosen size and quality, with no change to the folder or its ini. Names
  can carry a number that preserves the order shown. A copy that is encoded
  again carries no metadata until U19 arrives, and the dialog says so.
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
  mirrored crop keys, and unknown tokens kept as they are. Also:
  - a chain with several crops renders the last one only;
  - a second crop straight after a first leaves one entry, and undoing a
    crop shows the one before it;
  - `rotate(0)`, an empty `flipped`, and a text overlay that is switched off
    are not edits;
  - a chain with an entry Picasa would reject renders what Picasa renders,
    and is written back unchanged;
  - an active text overlay, or a `crop=` key that differs from the chain,
    leaves the section not fully recognized.
- `picasa.stars`: only exactly `yes` counts as starred, and stars survive
  every edit unchanged.
- INI folder information and hidden marks appear as specified; INI-only
  captions, keywords, and geotags remain separate from conflicting file
  metadata. Reading them changes neither INI nor media, and hidden items
  remain included by default.
- `tiles.recipe_thumbnails`: editing in either mode changes the tile without
  touching the source file.
- Applying, undoing, redoing, and Undo All Edits never change the photo's
  bytes or timestamps.
- Export a Copy leaves the folder byte-identical; a copy of an unchanged
  picture is byte-identical to its source; an existing destination loses
  nothing.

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
- Where a picture's section has a `backuphash`, it is stamped again after a
  write that changes the file, as Picasa does.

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
- The saved file keeps the source's colour profile. Its embedded thumbnail
  is replaced or removed, and no capture date is added that the source did
  not have.
- JPEG only (Q11), decided by the file's content. Other formats stay editable
  as recipes and exportable, with Save to Disk shown as unavailable and the
  reason given.
- Save to Disk for a selection, and for a folder from its header, as one job
  with progress and Cancel. Before it starts, it counts what it will leave
  out and why.
- Right after a save, Undo reads Undo Save to Disk. Revert says so when the
  saved file has changed since. Reveal Original shows a kept original.
- The route for saving a [rotate-only JPEG](picasa-browser-editing.md#rotate-only-jpegs)
  without a round of compression is decided, with its dependency review if
  it needs one.
- Clear naming: **Save to Disk** in Browser mode, **Save** in Library mode.

**BL6c, files and folders**

Follows [Files and folders in Browser mode](browser-file-operations.md).

- For pictures: Move to Trash, Rename, Move to Folder, Copy to Folder, Move
  to New Folder, Split Folder Here, and Cut, Copy, and Paste. The picture's
  `.picasa.ini` section and its kept original travel with it, and so do the
  people and albums its section names, a video's `.THM` companion, and its
  place in a hand-made order.
- Rename for several pictures: one name and a number, in the order shown,
  with every new name previewed.
- For folders: New, Rename, Move, and Move to Trash. A folder moves as one
  unit, and pimio brings its tabs, arrangement, and index into line.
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
  - the saved file's embedded thumbnail shows the saved picture, and a file
    with no capture date still has none;
  - a `.png` file that holds JPEG data is treated as a JPEG;
  - a picture with an active text overlay is not saved, and says why;
  - in a batch, one failing picture is reported and the rest are saved, and
    the count of pictures left out matches what was announced.
- `editing.browser_file_operations` (BL6c;
  [the full list](browser-file-operations.md#7-verification)):
  - after a rename or a move, the picture shows the same edits, and Revert to
    Original still restores its kept original;
  - a move to another folder carries the contact and album definitions its
    section names, and a video's `.THM` companion;
  - Split Folder Here moves the pictures from the chosen one to the end of
    the order shown, and Undo brings them all back;
  - renaming several pictures numbers them in the order shown;
  - a folder moved or renamed keeps its edits, originals, arrangement, and
    tabs;
  - a picture restored from the trash shows its edits again;
  - stopping at each step of a move or rename, including a move across
    volumes, ends in a completed or undone operation after the next start,
    never a lost picture;
  - name collisions, read-only destinations, and library directories are
    refused.
- None of these test targets links `pimio::lore`.

**Field Notes:** where a Picasa 3.9 installation exists, Picasa and pimio
round trips (see [verification](picasa-browser-editing.md#11-verification)),
including that an edit pimio removed does not come back, and that a
description written in one program shows as the caption in the other.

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
- `--library <folder>` and the watched-folder scan are retired (Q16). A
  library path on the command line opens that library in a Library tab. A
  folder path opens a Browser tab once BL4a has shipped; before that it is
  refused with a message, and never imported. The [README](../../README.md),
  the [library model](../library-model.md), and the
  [manual checklist](../manual-testing.md) describe the old option and change
  with it.
- The import plan, confirmation, and record have a place for the conversion
  that follows an import (Q17). BL10 turns it on. Until then the summary
  lists the files a later version would convert.
- **Interface:** the import confirmation, the "Importing" group, and the
  summary, from UX4.

**BL7b, timeline**

- Timeline navigation (years, months, days, Undated, jump to a date) with the
  partial-date rule, replacing the folder tree in Library tabs.
- A date-range filter beside the search and filters UX2 delivered.
- Strict chronological capture-datetime order, with stable equal-time ties.
  No Custom or file-based sorting, including Undated and partly dated groups.
  Use the proposed calendar-local policy recorded by BL0 in decision 0012.
  [Time Travel](custom-order.md#52-library-mode-time-travel) follows in
  Increment 9, using datetime edits rather than stored positions.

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
- Library offers no Custom sort or arrangement field. Metadata datetime
  changes move items chronologically into the appropriate day or partial-date
  group, and that order survives reopen, backup/restore and move.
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
  From Picasa-era folders: `.mpg` and `.asf` videos, a video's `.THM`
  companion, a collage project (`.cxf`), and a movie project (`.mxf` holding
  XML, which is not a video).
- Library-only commands are absent from Browser tabs.
- Disabled controls expose their reason to accessibility tools.

## Increment BL9 — Picasa library import (#119)

Follows [Picasa library import](picasa-library-import.md). It also imports
folders edited in pimio's Browser mode, which writes the same files.

**Deliverables**

- Classification of each picture into the
  [states](picasa-library-import.md#3-classifying-each-picture) of the design,
  using `pimio::picasa` and its one test for
  [edits waiting](picasa-browser-editing.md#what-counts-as-an-edit).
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
- A picture whose only edit key is `rotate(0)` imports as untouched.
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

**S8, conversion spike.** Q18 decided that pimio uses the best codecs and
that patent concerns do not limit the choice. S8 therefore compares the
[candidate codecs](media-capabilities-and-conversion.md#8-preferred-formats-and-conversion-targets)
on merit, through both encoder routes, on all three platforms: quality at a
given size, where the result plays, and speed, on fixture clips; moving
streams without re-encoding; metadata carried through libumm with the capture
time unchanged; and how to ship HEIC/HEIF and AVIF still encoders on all three
platforms. An encoder's licence must be compatible with GPL-3.0. Its result
completes decision 0014. It starts during BL0.

**BL10a, images, and the conversion machinery.** Waits for BL7c and BL8.

- **Convert…** in a library: the selected items' bytes are replaced in one
  checkpoint. Each record gains an earlier-state entry. Restore, Revert to
  Original, and Export Original work.
- **Convert a Copy…** in Browser mode: a new file beside the original. The
  picture's `.picasa.ini` section is copied to the new name, and the original
  and its data are left untouched.
- Conversion targets stored in the library: encodable Preferred formats, plus
  HEIC/HEIF and AVIF even if their metadata support prevents Preferred status.
- Ship HEIC/HEIF and AVIF decoding and encoding on all supported platforms.
  Their Save to Disk support also needs libumm metadata transfer (U19), as
  described in [Other formats](picasa-browser-editing.md#other-formats-q11).
- [Conversion on import](media-capabilities-and-conversion.md#61-conversion-on-import-q17)
  (Q17): after an import commits, its files that are not Preferred are
  converted as a further history entry. The confirmation shows what will be
  converted and offers Keep original formats (B20). A Preferred file is never
  converted by an import.
- Undo Conversion on the history entry.
- The [conversion rules](media-capabilities-and-conversion.md#62-rules):
  geometry and timing kept, metadata carried, the result checked, Preferred
  files left alone, unsuitable files refused with a reason, and no more loss
  than the change of format needs.
- A conversion is prepared outside Lore's staging area, with progress, Cancel,
  and a space check. Before the commit, each item is checked against the state
  it was converted from.

**BL10b, video.** Waits for BL10a, Increment 10's video export, and the
encoder S8 chooses.

- Video conversion through the same commands and on import, with duration,
  frame rate, and rotation kept.
- If S8 finds no encoder that can be built and shipped on all three
  platforms, the maintainer decides whether video conversion is dropped. It
  is not left out silently.

**Automated acceptance**

- On Linux, Windows, and macOS, HEIC/HEIF and AVIF fixtures decode and encode;
  conversion to each format produces a readable result with the conversion
  rules and metadata-transfer checks applied.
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
- An import of Preferred and other files adds two entries. The first holds
  every file exactly as found. The second changes only the files that were
  not Preferred, and no Preferred file's bytes differ from its source.
- With Keep original formats chosen, the import adds one entry and converts
  nothing.
- A non-Preferred HEIC or AVIF file already matching the selected image
  target is imported unchanged and reported, not re-encoded.
- Killing the process during the conversion that follows an import leaves the
  import complete and nothing of the conversion committed. Continuing it
  converts the remaining files and adds one entry.
- Undo Conversion restores every item's earlier bytes exactly and asks about
  items changed since.
- A file whose metadata cannot be written only because ExifTool is missing is
  not converted on that ground.
- A lossless source converts to pixels equal to the original's.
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
  the design. A click selects; a double-click opens. The drawn picture is the
  tile's handle, and the space around it starts the rubber band.
- Restore Selection, the Selected Only filter, and the rule that a selection
  covers what the filters show.
- Context menus, tooltips, and dragging pictures out to other programs.
- [Arranging by hand](interface-design.md#66-arranging-by-hand): the drag,
  the gap and its marker, scrolling at the edges, Escape, the offer to
  switch in a sorted view, and the Arrange commands, against a source that
  can be arranged.
- Group headers, the folder menu, and badges. Next Folder and Previous
  Folder on the scroll control. The selection's dates in the status bar. The
  caption choices under tiles.
- The viewer inside the tab: zoom, pan, filmstrip, and full screen. Photos
  that carry a colour profile are converted for display; stored and exported
  files keep their own.
- The inspector: information, a metadata form with a control suited to each
  property, all metadata, and editing several items at once.
- The search field and filters, working for a library through the existing
  projection queries. Browser tabs gain filtering in BL4.
- Designed empty and error states.

**Automated acceptance**

- `tiles.selection`: every row of the gesture table, across groups. A press
  beside a fitted picture starts the band. Restore Selection brings back a
  selection lost to one click. A selection change reads no file.
- Studio: dragging a tile, and a selection, to a new place in Custom order;
  Escape puts everything back; a drop in a sorted view changes nothing and
  offers the switch; the Arrange commands reach every place and are
  announced.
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

- Rotate and crop tools. The crop overlay has handles,
  [Picasa's list of proportions](interface-design.md#7-viewer-and-editor),
  a thirds guide, a swap of portrait and landscape, a held preview, and
  Reset, and works from the keyboard.
- Crop is applied or cancelled: Enter applies, Escape cancels, and leaving
  with a changed crop asks Apply Changes, Discard Changes, or Cancel.
- Undo and Redo as buttons, menu items that name the step, and shortcuts. A
  library has one undo list shared by its tabs; a Browser tab has its own.
  In a Browser tab's editor, Undo reaches steps from earlier sessions.
- Compare with the unedited picture. The state line.
- The Save to Disk, Revert, and Save confirmations, and Save to Disk from a
  group header.

**Automated acceptance**

- Crop geometry: normalized rectangles, fixed proportions, and crop after
  rotation.
- The undo list: each command, its name, and its inverse.
- Leaving an open crop by paging, closing the tab, or quitting asks once and
  honours each answer. With "don't ask" set, it applies, and Preferences can
  bring the question back.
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
([#126](https://github.com/dtmland/pimio/issues/126)), which is proposed.
Its [open decisions](capture-time-and-time-zones.md#9-open-decisions) include
dataset retention, Browser handoff and publication. Its
[evidence page](capture-time-evidence.md) holds test cases and measurements.

Rules for the whole increment:

- Capture time is libumm's canonical `dateCreated`, read and written through
  the same cross-media accessor for photos and videos. pimio respects libumm's
  partial precision and its rule never to invent a UTC offset. It does no
  date arithmetic on raw tags; batch shifts use libumm's `umm::shift` and
  `umm::withOffset` (U8). Explain why year and year-month values permit only
  zero shifts instead of silently widening their precision.
- Retain original observations, known or inferred zone and source,
  identifiable rules and boundary datasets when known, uncertainty, evidence,
  accepted correction and last-reviewed reference per library item. Never
  infer an exact source revision from a matching offset.
- Store accepted corrections separately from the original metadata by
  default. Compare updates and preview before explicit acceptance; no dataset
  update silently changes a correction or file. Publishing to a file is a
  separate explicit action through libumm.
- Durable record updates follow BL7c; Browser review is session-only until a
  transfer design is chosen. Explicit Browser file writes follow BL6a. Make
  unsupported writes, conflicts, partial failures and recovery visible.
- **Apply Order to Capture Times** is ordered redistribution from a
  [custom order](custom-order.md#61-apply-order-to-capture-times) (#123) in
  Browser mode: Date taken order afterwards equals the arrangement, pictures
  whose times already agreed are untouched, and every old and new time is
  shown before anything is written. Library mode has no Custom arrangement.
- **Time Travel** is an opt-in Library tile edit toggle. Single/batch
  inter-day drags change the date; intra-day drags propose times between
  neighbours. Selected items stay in relative order. Preview old/new values,
  precision, offsets, estimated values and protected anchors; Confirm stages
  one undoable datetime edit and Save commits it through libumm and Lore.
  Cancel writes nothing. Manual editing and batch shifts remain available.
  Follow the [estimation and safety rules](custom-order.md#52-library-mode-time-travel):
  preserve reliable times where possible, prioritize day and sequence, never
  invent an offset or move across midnight to create space, and require
  explicit consent to widen partial-date precision or redistribute anchors.
- **Media Metadata Classification**, via proposed libumm U20, provides
  provisional Legacy / Modern / Unknown labels, confidence and evidence
  ([design](media-capabilities-and-conversion.md#11-media-metadata-classification)).
  It guides Groups of Interest (#122) and Time Travel review. Legacy media
  needing repair is the focus; Modern times are protected by default and
  Unknown does not authorize synthesis. No local classifier; explicit repair
  can ship before upstream classification, without automatic guidance.
- Preserve user-confirmed estimated-time provenance in durable edit history,
  not new metadata tags. Recompute the disposable classification view after
  metadata changes, but annotate known estimates separately so a Modern label
  does not make them reliable capture evidence. Without U20, explicit reviewed
  Time Travel remains available and Groups of Interest omit classification.
- Share confirmed pending datetime values through the Library runtime overlay;
  re-sort and re-group by effective datetime, never manual positions. Keyboard
  Propose Earlier/Later and Propose Day… follow the drag confirmation path.
  BL0 records the calendar-local grouping policy in decision 0012.
- A batch shift keeps the two modes of Picasa's Adjust Date and Time, by an
  amount or to one time (dialogs §6.1), beside the order mode. The command
  is in the Picture menu and the tile's menu, not only under Tools.
- A capture time in a file may not be the camera's. Picasa's saver fills a
  missing capture date from the file's modification time
  (metadata-interop §3.3). Suggestions treat a date in a file that Picasa
  saved as uncertain.
- Increment 9 works in both modes and follows BL6a and BL7c. In Browser mode,
  writes follow BL6a's rules: keep originals, re-read before each write, and
  show conflicts. In a library, a batch shows the space it will add before
  it writes ([storage costs](library-storage-and-history.md#3-what-storage-costs)).
  Group suggestions are Library-only (see the
  [operations per mode](browser-and-library-modes.md#55-what-each-mode-can-do)).

**Spikes and decisions**

- **S9, rules and retention:** compare Qt and a bundled-rules candidate on
  all supported platforms. Evaluate identifiable simultaneous datasets,
  historical corrections, missing bundles, archival and backup cost.
- **S10, coordinate lookup:** evaluate ZoneDetect and alternatives with
  historical limitations, data licensing and known reference points. Resolve
  packaging in every relevant build context before adopting a dependency.
- Decide dataset retention, Browser handoff, file publication, ordering and UX
  before committing to a storage or workflow implementation.
- Requests U21–U26 are **proposed, not filed** in the
  [upstream tracker](libumm-upstream-requests.md); prioritize them against
  the confirmed scope.

**Provenance and reconciliation**

- Extend the durable library item model to retain observation, source and
  reference dataset identities, zone and evidence, correction, and review
  status. Commit these and the relevant history together; detect changed
  inputs, and preserve the original observation across corrections.
- Compare known source rules to a chosen reference, including historical
  corrections. For unknown sources, report matches as evidence, never fact.
  Missing rules or insufficient inputs remain unverified. Keep actual
  datasets available as decided by S9, or report comparison unavailable.
- Provide selected-item and batch review: original and candidate values,
  evidence, uncertainty, gap/fold decisions and per-item outcomes. Reindex
  accepted effective instants without silently publishing metadata.
- A separate opt-in file publication uses libumm, capability checks,
  read-back, and mode-specific recovery. Respect U21–U26 and the measured
  format limitations. Browser-only review does not promise durable provenance.

**Other Increment 9 work**

- Batch timestamp shifts and ordered redistribution. U21 and U22 affect the tested
  unknown-offset and partial-date file writes.
- Drag/drop reordering ([#123](https://github.com/dtmland/pimio/issues/123)).
- Related-time/location group suggestions that never modify metadata silently
  ([#122](https://github.com/dtmland/pimio/issues/122)).

**Automated acceptance**

- Known-source R1/R2 and unknown-source cases, including the Alice, Bob and
  Carol example, older historical corrections, R3 updates, unchanged rules,
  missing datasets and non-equivalent dataset builds.
- Save/reload, backup/restore, projection rebuild, input changes, undo and
  interrupted commits preserve or invalidate the correct item provenance.
  Dataset updates never modify original files or accepted corrections.
- Gap, fold, manual offset, GPS uncertainty, unknown zone and mixed-batch
  cases require appropriate review; cancellation and errors are visible.
- Resolved items sort by the effective instant; unresolved claims are
  deterministic and visibly uncertain. Test grouped and ungrouped views.
- Independent metadata read-back and unrelated-metadata preservation for
  explicitly published corrections; unsupported writes are not counted.
- UI tests cover preview, confirmation, per-item status and accessible
  uncertainty; test Browser session-only disclosure.
- Table-driven tests cover DST gaps/folds, leap days, missing zones, ambiguous
  locations, mixed selections, undo-before-save, and reload-after-save.
- Apply Order: the Date taken order afterwards equals the Browser folder
  arrangement; pictures that already agreed are unchanged; a
  year-only date is explained, not widened; undo restores every time.
- QML interaction tests verify preview, confirmation, cancellation, and
  accessibility of uncertainty messages.
- Time Travel covers photo/video single and batch drags within and across
  days; selected order, fixed anchors, equal times, insufficient precision,
  midnight boundaries, partial dates, absent offsets and unavailable writers.
  Failed or cancelled plans change nothing; confirmed edits update strict
  chronology across tabs, survive Save/reopen and undo exactly.
- Classification fixtures cover Legacy, Modern and Unknown, absent GPS in
  otherwise rich captures, stripped/manual metadata, conflicts and missing
  backends. Suggestions write nothing and do not silently synthesize Modern
  or Unknown timestamps. Until U20 lands, no automatic label is inferred.

**Field Notes:** the
[interoperability matrix](capture-time-evidence.md#64-manual-interoperability-matrix),
signed off where the programs are available.

## Increment 10 — Video Playback, Trim, and Scene Suggestions

**Deliverables**

- Playback adapter with software fallback, video detail view, trim recipe, and
  export path.
- Stream-copy eligibility reporting and optional scene suggestions.
- The encoder for re-encoded export is the one that spike S8 chooses under
  Q18. Video conversion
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
- When a location is assigned or corrected, it can offer a labelled zone
  suggestion for [capture-time review](capture-time-and-time-zones.md#4-review-workflow);
  it never silently applies a correction. Neither increment requires a map
  display to perform the other.
- A **No location** filter, beside No capture date, in both modes.

**Automated acceptance**

- Coordinate validation, precision, metadata round trip, undo, provider
  timeout, no-network, and malformed-response tests pass.
- The application remains usable when the map component cannot initialize.

## Increment 12 — Resilience, Performance, Packaging, and Release Candidate

**Deliverables**

- Library-health UI for jobs, conflicts, disk space, and cache. Since Q16 a
  library has no source roots or watchers. A folder that is missing,
  unreadable, or no longer watched is reported in the Browser tab that shows
  it.
- Resource limits and measured large-library responsiveness.
- Unsigned installable artifacts for each supported platform; signing and
  notarization are separate controlled release operations.
- Complete the [dependency and legal review](../dependency-bom.md), including
  HEVC patents, GPL-3.0 distribution with corresponding source, pimio's
  `LICENSE`, and bundled ExifTool. Q18 decided that patents do not limit
  which codecs pimio ships, so for them the review records the position
  taken; it does not reopen the choice. Confirm
  [platform policy](../supported-platforms.md) and sign off the
  [manual checklist](../manual-testing.md) on each platform.
- Resolve interrupted first-push recovery or explicitly accept the risk for
  1.0. The [current acceptance](../decisions/0006-local-first-lore-topology.md)
  covers alpha only.

**Automated acceptance**

- Fault tests cover restart, cache deletion/corruption, low disk, unavailable
  folders and missed change events in Browser mode, unsupported media, failed
  jobs, and metadata conflicts.
- Performance tests publish results without hiding functional failures; agreed
  regressions become blocking only after stable baselines exist.
- Clean-runner install/package smoke tests launch the packaged app and archive
  logs and artifacts.

# Browser and Library modes, windows, and tabs

> **Status: proposed design, revision 2 (2026-12-31). Nothing here is
> implemented.** Revision 2 adds the maintainer's answers (section 2),
> separate windows, Picasa-compatible undo, and a reordered set of increments.
> Later answers settle Q6 and Q8–Q13, so no questions remain open
> (section 15).
> Requirements and acceptance criteria are in the
> [implementation plan](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10);
> progress is on the [status board](progress.md). Browser editing is detailed
> in [Picasa-compatible editing](picasa-browser-editing.md).

Sources: [#117](https://github.com/dtmland/pimio/issues/117) and the issues it
links, [#118](https://github.com/dtmland/pimio/issues/118) (Browser editing),
[#119](https://github.com/dtmland/pimio/issues/119) (Picasa import),
[#120](https://github.com/dtmland/pimio/issues/120) (library storage and
history), and [#121](https://github.com/dtmland/pimio/issues/121)
(capabilities and conversion). Section 16 covers the other related issues.

## 1. Summary

- pimio can open **several windows**. Each window holds **tabs**, and each tab
  is fixed in one **mode**, **Browser** or **Library**. Any number of each may
  be open, and several libraries may be open at once.
- **Browser mode** is the default. It shows a folder tree and the media in the
  selected folders as tiles, where the files already are. There is no copy, no
  library, and no Lore. Edits are kept the way Picasa keeps them: as a recipe in
  the folder's `.picasa.ini`, with the original moved to `.picasaoriginals`
  when the user saves to disk. That gives undo and leaves the folder usable in
  Picasa.
- **Library mode** is the managed, Lore-backed library pimio has today, plus
  what it lacks: import and timeline navigation.
- Moving between modes is always explicit and opens or focuses a tab. A library
  found while browsing is shown as a single object with an **Open Library**
  action; closing a library returns to browsing.
- Two refactors come first, because tabs cannot be built on today's structure:
  split the one-library `LibrarySession`, and make the tile model independent
  of the library database.

## 2. Maintainer decisions so far

| # | Question | Answer (2026-12-31) | Effect on this plan |
| --- | --- | --- | --- |
| Q1 | Can a tab change mode? | No: a tab's mode is fixed. | Opening a library opens or focuses a Library tab. Closing a library closes its tabs. |
| Q2 | Several libraries open at once? | Yes, if spike S1 passes. | One runtime per open library, shared by all of that library's tabs in every window. |
| Q3 | Separate windows? | Yes, they must be supported. | Windows are in scope from BL2. A single running instance becomes necessary (section 5.1). |
| Q4 | Undo for Browser edits | Use a method similar to Picasa ([#118](https://github.com/dtmland/pimio/issues/118); the Picasa non-destructive editing spec). | Edits live in `.picasa.ini` until Save to Disk, which keeps the original in `.picasaoriginals`, with Undo Save and Revert. See [Browser editing](picasa-browser-editing.md). |
| Q5 | Picasa INI as persistence | Follow the [`.picasa.ini` specification](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/picasa-ini.md). | The spec replaces the sample-folder spike. This is decision 0007 approval for `.picasa.ini` and `.picasaoriginals` (confirmed by Q13). |
| Q6 | Where is the 1.0 line? | All of BL0–BL10 ships before pimio 1.0. 1.0 may need further work defined elsewhere. | Every increment here is 1.0 scope. The formats they define are settled while the alpha policy still applies (section 11). |
| Q7 | Rename `pimio::browser` to `pimio::tiles` | Yes. | Done in BL1a, along with the CTest names. |
| Q8 | How should import appear in history? | Option B: one Lore checkpoint at the end of each import. | Section 9. An import is one entry in Lore history. Its work happens outside Lore's staging area, so Save and crashes cannot split it. |
| Q9 | Keep the original before a metadata write in Browser mode? | Yes, but only immediately before a change the user asked for. | A file gets a backup only when a write to it is about to happen, and only if it has none yet. Viewing, browsing, and unedited files never cause a backup. |
| Q10 | Picasa metadata keys | pimio reads stars itself; libumm is not asked to handle `.picasa.ini`. | `pimio::picasa` owns `.picasa.ini` entirely; libumm request U18 is withdrawn. Browser mode shows Picasa stars read-only (B13). |
| Q11 | Save to Disk for JPEG only at first? | Yes, and document clearly that other formats must follow. | BL6 covers JPEG. The other formats are a named follow-up ([Browser editing](picasa-browser-editing.md#other-formats-q11)). |
| Q12 | A suffix for library folders? | Yes: `.pimio`, for example `mylibrary.pimio`. | New libraries are created as `<name>.pimio` (section 6.5). |
| Q13 | Do Q4 and Q5 approve writing `.picasa.ini` and `.picasaoriginals`? | Yes. | This is decision 0007's explicit approval, recorded by decision 0013. |

## 3. What the code does today

Library mode exists only in part. The library lifecycle (create, open, rename,
move, backup, restore, promote) and a sortable grid exist, but there is no
import and no timeline, and the app assumes exactly one window and one library.

| Finding | Evidence | Consequence |
| --- | --- | --- |
| One class is the library registry, runtime, and QML facade, for one library. | `LibrarySession` is 1285 lines (`src/app/src/library_session.cpp`). Its `Private` (line 317) owns the store, projection, job queue, scanner, watchers, thumbnails, edit service, and `LibraryManager`. | Split it before tabs (BL1b). |
| QML gets process-wide singletons. | `prepare()` sets `mediaLibraryModel`, `libraryActivity`, `librarySession`, and `libraryManager` as root context properties and registers one `thumbnail` image provider (lines 1002–1008). | Each window and tab needs its own objects. |
| "Current library" is global. | `LibraryManager::currentLibraryId`; `LibraryService::close(error)` takes no library id (`library_manager.h`). | Lifecycle calls must take a library id. |
| A library can be open only once. | An exclusive `QLockFile` on the store (`lore_durable_store.cpp:128-130`; [0001](../decisions/0001-lore-durable-store.md#locking)). | One runtime per library per process. A second pimio process would hit the lock, so a single instance is needed. |
| The tile model is tied to the library database. | `MediaLibraryModel::setDatabase` and `setDurableStore` (`media_library_model.h:65-66`). | Add a source interface so a folder can feed the same model. |
| One image provider, keyed by media id. | The model owns eviction ([0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md)). | Two models sharing it would evict each other's images (the "grey tiles" failure). Give each model its own URL namespace and share one budget. |
| Thumbnails ignore edit recipes. | Nothing in `src/thumbnail` or `src/browser` reads a recipe. `MediaRequest` has only an integer `recipeRevision`. | Rotated or cropped items show unedited tiles in both modes. Picasa folders need edit-aware tiles (BL5). |
| Export drops embedded metadata. | `ImageRecipeRenderer::exportImage` writes with `QImageWriter`. | Save to Disk must not do that to a user's photo, so it needs libumm metadata transfer (U19). |
| libumm has no metadata transfer. | The libumm 0.3.2 API has `read`, `write(Metadata)`, `synchronize`, and `cast`, and nothing to copy metadata between files. | Upstream request [U19](libumm-upstream-requests.md#request-status). `.picasa.ini` is pimio's own domain (Q10). |
| One FIFO thread serves every libumm call. | `UmmWorker` (`umm_worker.h:40,53`). | Bulk Browser reads can delay an interactive read. Spike S2 measures it. |
| Watching is recursive and goes through the durable job queue. | `watchRecursively` (`qt_directory_watch_adapter.h:64`); `WatchService` needs a `JobQueue`. | Browser mode needs a non-recursive watch with no jobs. |
| Scanner classification is private. | `kindFromExtension` sits in an anonymous namespace (`scanner.cpp:58`). | Share it so both modes classify files the same way. |
| No menu bar, tab bar, sidebar, drop area, folder dialog, or second window. | None of these in `src/app/qml`; the Library dialog takes typed paths. Qt Network (for a local socket) is not linked. | New UI foundations; spike S3. |
| No import from the UI. | Creating or opening a library in the UI clears the root list (`library_session.cpp:578,859`). Only `--library` scans roots. | Import is new (BL7). |
| Batch scans commit many checkpoints. | One `Scan: <root>` checkpoint per batch (`scanner.cpp:256`); the batch size defaults to 64 (`settings.cpp:46`). | Import commits once instead (Q8, section 9). |
| Lore staging is shared and survives a crash. | `stage` and `stageOriginal` write into one on-disk staging area, and `commit` takes all of it (`lore_durable_store_commit.cpp`). Library Save refuses while anything is staged, and Cancel discards everything staged (`metadata_edit_service.cpp`). Opening a store does not clear staging. | A long import must not sit in Lore's staging area (section 9). |
| Recipes already keep operations pimio cannot apply. | `EditRecipe::isFullyRecognized`, `EditOperation::rawKind`. | Picasa chains can round-trip without loss. |
| The ExifTool first-run prompt gates only the library scan. | `LibrarySession::start()` checks `exifToolSetupAcknowledged`. | Make it app-wide; MT-M7.1 changes. |

## 4. Vocabulary

| Term | Meaning |
| --- | --- |
| Window | A top-level window with its own tab strip, menus, and geometry. |
| Tab | One view: a fixed mode, a location, and view state (sort, tile size, selection, scroll, preview). |
| Mode | Browser or Library. |
| Browser root | A top-level folder in the sidebar: the start folder, or any folder the user has opened. |
| Library directory | A folder that the library probe recognizes as a pimio library (section 6.5). Shown as one object, never as an ordinary folder. |
| Library runtime | Everything needed to work with one open library: store, projection, job queue, scanner, watchers, thumbnails, staged edits. At most one per library per process. |
| Workspace | The persisted windows, tabs, and last browsed folder. Not a "session setting" in [0003](../decisions/0003-settings-and-view-controls.md)'s sense, since those never persist. |

## 5. User experience

### 5.1 Windows and tabs

| Action | Behaviour |
| --- | --- |
| New Window | A window with one Browser tab at the last browsed folder. |
| New Tab | A Browser tab at the active tab's folder, or at the start folder. |
| Duplicate Tab | Same mode and location, with independent view state. |
| Move Tab to New Window; Move to Window ▸ | Moves the tab with its state. Dragging a tab out of the strip comes later (B7). |
| Close Tab or Close Window | The library stays open while any tab in any window shows it. Closing its last tab releases it, after asking about unsaved Library edits. |
| Open Directory… or drop a folder | The active tab navigates if it is a Browser tab; otherwise a new Browser tab opens. Holding a modifier opens a new tab. |
| Open Library… or New Library… | Focuses an existing tab for that library, wherever it is, or opens a Library tab. |
| Open from the OS (file manager, "open with", command line) while pimio runs | The running instance opens it in a new tab of the most recently active window (B8). macOS delivers these as `QFileOpenEvent`s. |
| Quit, then start again | Windows, tabs, and geometry are restored. Only each window's active tab starts work; the rest load when first activated. A missing or locked folder or library keeps its tab with an explanation. |

A single instance matters because a second process cannot open a library the
first holds, and both would overwrite the same workspace file. pimio would use
a per-user `QLocalServer`/`QLocalSocket` (Qt Network). Qt Network is part of
Qt's base install, so `tools/build/qt.env` does not change, but linking it is a
build change (section 14).

### 5.2 Browser mode

- **Sidebar.** Browser roots, each with a folder tree that fills in while it
  is discovered. Each node shows its media count. Empty folders can be hidden.
  A library directory appears as one node with its own icon and name.
  `.picasaoriginals` and Picasa `Originals` folders are not shown.
- **Content.** The media in the selected folders. Several folders can be
  selected; each gets a header. Sorting uses the same keys as Library mode.
  Capture-time order arrives once metadata has been read; until then the view
  stays in file-date order with a "sorting" indicator, and re-sorts once with
  the selected tile kept in view.
- **Preview and inspector.** The same detail view as Library mode. It shows
  Picasa edits when pimio can render them, and says when it cannot.
- **Start folder.** Pictures on a first launch with no saved workspace (Home if
  there is no Pictures folder). Afterwards, the restored workspace.

| Input | Result |
| --- | --- |
| A folder (menu, drop, command line) | A Browser tab at that folder; it becomes a root if it is not inside one |
| A file | Its folder opens with the file selected, scrolled into view, and previewed, as though chosen there |
| A library directory, or a path inside one | The library card (section 5.4) |
| Several items | Distinct folders are all selected; files are selected within their folders |
| An unsupported type, an unreadable path, or a non-`file:` URL | Ignored, with a visible message |
| Anything dropped on a Library tab | Import, after confirmation (section 9). A Browser tab never imports. |

### 5.3 Library mode

- **Empty library.** A new library opens empty with Import Files…, Import Folder…,
  and a drop target.
- **Timeline** instead of a folder tree. Years, months, and days with counts;
  jump to a date; an "Undated" group. Dates known only to the year or month go
  in their own group at that level, never in an invented day.
- **Create Library from This Folder** in a Browser tab creates a library and
  imports the folder. This is the shortest path from browsing to a library.
- **Location.** New libraries go under Pictures by default, as a folder named
  `<name>.pimio` (Q12), and can be moved (section 6.5).
- **Remote libraries** come later ([#125](https://github.com/dtmland/pimio/issues/125)).
  Tabs refer to a library by id, and the registry keeps the
  [`LibraryService`](../library-service-api.md) request and response shape.

### 5.4 Moving between modes

This answers #117's question about how switching modes is presented.

- **Library found while browsing.** Selecting a library node shows a card
  instead of tiles: the library's name, its location, **Open Library**, and
  **Open in New Window**. Enter or double-click opens it. It is shown in place,
  not as a modal dialog, so browsing past a library is not interrupted. A file
  inside a library shows the same card for the library it belongs to.
- **Opening a library** adds a Library tab next to the current tab and focuses
  it, or focuses an existing tab for it. The Library tab remembers which tab it
  was opened from.
- **Close Library** asks about unsaved edits, then closes that library's tabs in
  every window. Focus returns to the tab it was opened from, or a Browser tab
  opens at the last browsed folder.
- **Signals.** Tab icons and window titles show the mode ("Pictures/2024 —
  Folders", "Family — Library"). Only Library tabs show Lore features.
- **From Browser to Library.** Select items, then choose Import into ▸ (any open
  library, or New Library…). Dragging tiles onto a Library tab does the same,
  with confirmation.

### 5.5 What each mode can do

This answers #117's question about which operations each mode offers.
Operations that need a stable identity across sessions, durable organization
data, or an index of the whole collection are Library-only.

| Operation | Browser | Library | Applies to |
| --- | --- | --- | --- |
| View, preview, metadata inspector | yes | yes | Whatever a renderer decodes; metadata wherever libumm can read it |
| Edit canonical metadata | yes: written to the file in place, original kept (Q9) | yes: staged, then Save | Where libumm reports the property writable |
| Rotate, crop | yes: in `.picasa.ini`, without changing the file | yes: recipe stored in Lore | Images pimio decodes |
| Picasa stars | shown, read-only (B13) | kept through Picasa import (B14) | Any file with a `.picasa.ini` section |
| Other Picasa edits | kept, and shown when renderable | through Picasa import (#119) | Images |
| Save to Disk | yes, Picasa-style | not applicable; export a copy instead | JPEG first; other formats follow (Q11) |
| Undo and history | Undo/Redo, Undo Save, Revert | Lore checkpoints | |
| Export a copy (resized) | yes | yes, recorded as a derivative | Images |
| Timestamp repair (Increment 9) | yes, once BL6 is done | yes | Where `dateCreated` is writable |
| Location (Increment 11) | yes | yes | Where location is writable |
| Video trim (Increment 10) | as a recipe, once Picasa's trim unit is verified | as a recipe | Video |
| Search | filter the current folders | whole library | |
| Groups of interest (#122), custom order (#123), faces | no | yes | |
| Backup, restore, promotion, history | no | yes | |
| Conversion (#121) | on request, with a suggestion to try Library mode | per-library targets | BL10 |

## 6. Architecture

```
Process: Workspace ── InstanceRouter (single instance, OS open events)
   │       ├─ LibraryRegistry ── LibraryRuntime ×N (one per open library)
   │       ├─ MetadataSetupGate, Settings, UmmWorker, ThumbnailBudget
   │       └─ WindowController ×N ── TabModel
   │              ├─ BrowserTab ── FolderTree ── FolderDiscovery
   │              │      ├─ FolderMediaSource ──┐
   │              │      └─ BrowserEditService ─┼→ picasa::FolderEdits, MetadataWriter
   │              └─ LibraryTab ── TimelineModel│
   │                     └─ ProjectionMediaSource┤ (lease on a LibraryRuntime)
   │                                             ▼
   │                              tiles::TileModel (one per tab) → ThumbnailService
```

The names are proposals; BL0 settles them.

| Scope | Owns |
| --- | --- |
| Process | Workspace persistence, single instance, library registry and runtimes, settings, libumm worker, one thumbnail memory budget, image provider |
| Window | Tab strip, menus, geometry, which tab is active |
| Tab | Mode, location, view state, tile model, edit service (Browser) or lease (Library) |
| Library runtime | Store, projection, job queue, scanner, watchers, staged edits shared by all of its tabs |

### 6.1 Modules

| Module | Change |
| --- | --- |
| `pimio::tiles` | Renamed from `pimio::browser` (Q7). Holds `TileModel`, `MediaListSource`, `ProjectionMediaSource`, and the image provider with a per-model URL namespace (`image://thumbnail/<model>/<id>`). |
| `pimio::folders` (new) | Folder discovery, folder listing, `FolderMediaSource`, the folder tree model, a non-recursive watch. Qt Core only, through `core::FileSystem`. |
| `pimio::picasa` (new) | `.picasa.ini` line model, translation between Picasa sections and recipes, reading stars, the originals folder. Qt Core only; no libumm and no Lore. It owns `.picasa.ini` entirely (Q10). See [Browser editing](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa). |
| `pimio::editing` | Adds `BrowserEditService`. The recipe renderer is shared by thumbnails, previews, and Save to Disk. |
| `pimio::thumbnail` | Renders through the recipe renderer, so thumbnails show edits. BL1 settles which module depends on which. |
| `pimio::core` | Adds the `LibraryProbe` interface and the normalized `Crop` parameters. `MediaRequest` gains a recipe digest so edited thumbnails are cached separately. |
| `pimio::lore` | Adds the probe implementation, keeping Lore behind its boundary. |
| `pimio::app` | Adds `Workspace`, `WindowController`, tab controllers, `LibraryRegistry`, `LibraryRuntime`, `InstanceRouter`, and `MetadataSetupGate`, and removes the root context singletons. |

### 6.2 Tiles

- `MediaListSource` gives the row count, the item at each row, the order, and
  change signals. Both sources follow one ordering contract: the same keys,
  case-insensitive names, and an ascending tie-break on descending sorts. Tests
  check the projection's SQL and the in-memory sort against the same cases.
- Decision 0004's retention rule stays inside each model. A single process-wide
  budget caps all models together; inactive tabs release their images and
  re-request them when activated. With today's 512-image limit per model, the
  worst case per tab is about 128 MiB at the 256 px tier and 512 MiB at the
  512 px tier (square images). Without the shared budget, memory would grow with
  every open tab.
- Edit-aware tiles: thumbnails render through the recipe renderer, and the cache
  key includes the recipe digest. This fixes stale tiles in Library mode too.

### 6.3 Library registry and runtimes

`LibraryRegistry` keeps the known-library list and handles lifecycle calls,
including `close(id)`. A `LibraryRuntime` is created when the first tab takes a
lease on it and released when the last lease ends. Rename, move, backup, and
restore suspend the runtime, notify every tab in every window, and then resume
it. Unsaved Library edits belong to the runtime, so every tab of that library
shows the same unsaved marker and Save acts on the library.

### 6.4 Browser scanning

Browser mode scans differently from Library mode, as #117 expects:

- **Discovery** walks each root recursively, so the tree can show which
  folders contain media. It reads only directory entries: no metadata, no
  hashing. It does not follow symlinks or Windows junctions, and stops at
  library directories, `.lore`, Picasa originals folders, and hidden folders.
  It fills the tree as it goes and can be cancelled. It never descends into a
  library: that is the boundary #117 asks for.
- **Listing** covers only the selected folders (not their subfolders). It reads
  file names and sizes, then reads metadata through libumm in batches, visible
  tiles first.
- **Identity** is the canonical path plus size and modification time, labelled
  with its own algorithm name so it can never be mistaken for a content
  fingerprint. It lasts only for the session and is never written to Lore.
- **Watching** covers each displayed folder and its `.picasa.ini`, without
  recursion and without jobs. Expanded tree nodes refresh when their folders
  change.
- **Caches** are disposable: thumbnails in a size-limited global cache, and,
  if S2 shows it is needed, a folder index (path, size, mtime, then capture
  time and kind) so sorting is fast the next time. A Settings action clears
  both.

### 6.5 Library probe

`core::LibraryProbe` reports whether a path is a library, is inside a library,
is not a library, is unreadable, or uses a newer format. It reads the
descriptor (`records/.pimio-library.json` under `<location>/store/repository`),
never opens Lore, and never takes the writer lock. A copied library has the
same id as its source: the probe reports this, and the registry asks which copy
to keep.

**The `.pimio` suffix (Q12).**

- New Library asks for a name and a parent folder, and creates
  `<parent>/<name>.pimio`, for example `~/Pictures/mylibrary.pimio`.
- Move keeps the suffix, and adds it if the chosen destination lacks it.
- Rename changes the library's display name only, as today
  (`LibraryManager::rename`). The folder keeps its name, so a
  folder name may differ from its display name.
- The descriptor stays authoritative: the probe recognizes a library by its
  descriptor, never by the suffix alone. A folder named `*.pimio` without a
  valid descriptor is reported as damaged or foreign, and is browsed like any
  other folder.
- Browser mode labels a `.pimio` folder as a library before probing it, so the
  tree shows libraries immediately.
- On macOS, declaring `.pimio` as a document package lets Finder show a library
  as one item that opens in pimio. That needs a custom `Info.plist`, which is a
  packaging and build change, and is optional. Windows and Linux cannot
  associate folders with an application, so there a double-click opens the
  folder in the file manager.
- During alpha, existing libraries without the suffix need no conversion
  ([alpha policy](../conventions.md#alpha-data-compatibility-policy)).

### 6.6 One recipe model, two places to keep it

Library mode keeps `core::EditRecipe` in Lore records and stages changes until
Save. Browser mode keeps the same recipes in `.picasa.ini` and writes them
when an edit is applied, as Picasa does. Thumbnails, previews, export, and Save
to Disk all use one renderer, so an edit looks the same in both modes.

## 7. Browser editing

The design is in [Picasa-compatible editing](picasa-browser-editing.md). In
summary:

- Applying a rotation or crop writes `.picasa.ini` straight away and leaves the
  photo untouched. Undo, Redo, and Undo All Edits follow Picasa's model.
- Save to Disk keeps the original in `.picasaoriginals`, replaces the photo with
  the rendered JPEG (keeping its metadata, which needs U19), and offers Undo
  Save and Revert.
- Metadata edits are written into the file through libumm. Before the first
  change to a file, pimio keeps its original (Q9). Files that are only viewed
  are never copied.
- pimio reads Picasa stars from `.picasa.ini` itself and shows them read-only
  (Q10). Picasa's other keys (`caption`, `keywords`, `geotag`, and so on) are
  kept unchanged.

## 8. Library mode

- **Import.** A visible job with progress, cancel, and a report of anything left
  undone. It checks free space first and copies originals into the library, and
  never deletes source files ([0005](../decisions/0005-managed-versus-referenced-originals.md)).
  Duplicate content keeps today's behaviour: each copy gets its own id.
- **Timeline.** A projection query grouped by year, month, and day, with the
  partial-date rule in section 5.3.
- **Close Library** behaves as described in section 5.4.

## 9. How an import appears in history (Q8)

"History" means the library's Lore history. A pimio library is one Lore
repository, and every commit pimio makes adds a checkpoint to it. Backup,
restore, promotion, and a future history or undo view all work from that
history.

**What happens today.** The scanner commits every `scanBatchSize` files
(a stored setting, default 64, range 8–2048), so tiles appear while a scan
runs and a cancelled scan keeps the batches it finished
([0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md)).
Each commit is one Lore checkpoint labelled `Scan: <folder>`
(`d->store->commit(...)` in `src/scan/src/scanner.cpp`). Importing 5,000
files that way would create ⌈5000 ÷ 64⌉ = 79 checkpoints.

**Decision: option B.** An import is one Lore checkpoint, committed when the
whole import has been prepared, for example "Import: 5,000 items from
Pictures/2024". Undoing an import later is one new checkpoint that removes its
items, because Lore history is append-only. Decision 0012 records this.

Option B needs care in three places, because of how pimio uses Lore today:

1. **Staging.** Lore's staging area is shared, lives on disk, and is committed
   as a whole. Library Save refuses to run while anything is staged, and Cancel
   discards everything staged. An import that staged thousands of files for
   minutes would block Save and could be thrown away by an unrelated Cancel.
   So an import prepares its files in its own working folder inside the
   library (`<library>.pimio/import/<import-id>/`, outside the Lore store). Each
   original is copied there, flushed, and checked against its SHA-256.
   Only at the end are the prepared files moved into Lore's staging area (a
   rename on the same disk) and committed. Save and edits are unaffected,
   except during that final step. Imports into one library run one at a
   time. Rename, move, backup, and restore wait for a running import, or
   offer to cancel it.
2. **Visibility.** Decision 0004 exists because committing only at the end
   once made a large library look empty for minutes. An import therefore shows
   its incoming items straight away, in an "Importing" group at the top of the
   Library tab. They are rendered from the source files, the way Browser mode
   renders them, with progress, the current file, and Cancel. When the
   checkpoint lands, they are replaced by the library's own tiles. Decision
   0004 still applies to the `--library` root scan.
3. **Interruption.** Cancel or a failure deletes the working folder and commits
   nothing. After a crash, opening the library removes any leftover import
   folders and says how many files an interrupted import left out. Source files
   are never changed. Running the import again starts from the beginning.

Option B also puts a whole import, which can be tens of gigabytes, into one
Lore commit. That size has not been measured, so spike S5 measures it in BL0.
If Lore has a practical limit, the maintainer chooses between a maximum
import size and grouped batches (option C).

## 10. Where state lives

| State | Location | Notes |
| --- | --- | --- |
| Preferences | `pimio.conf` | Defaults for new tabs (revises 0003) |
| Windows, tabs, view state, last browsed folder | `workspace.json` in the application data folder | Carries `schemaVersion` and keeps unknown fields. No migration during alpha ([alpha policy](../conventions.md#alpha-data-compatibility-policy)). |
| Browser thumbnails and folder index | Global cache folder, size-limited | Disposable |
| Browser edits and originals | `.picasa.ini` and `.picasaoriginals` in the user's folders | Written only when the user edits |
| Library records, originals, history | Lore | Unchanged |
| A running import's prepared files | `<library>.pimio/import/<import-id>/`, outside the Lore store | Temporary. Removed after the commit, on cancel, or when the library is next opened. |
| Library projection, job queue, thumbnails | Per library id | Unchanged |

## 11. Increments

Requirements and acceptance criteria are in the
[implementation plan](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10).

| ID | Title | Depends on |
| --- | --- | --- |
| BL0 | Decisions and spikes | none |
| BL1 | Tile layer and session split | BL0 |
| BL2 | Windows, tabs, workspace, single instance | BL1 |
| BL3 | Library probe | BL1 (can run alongside BL2) |
| BL4 | Browser mode, read-only | BL2, BL3 |
| BL5 | Picasa edit files and non-destructive edits | BL4 |
| BL6 | Save to Disk, Undo Save, Revert, metadata edits | BL5; U19 for Save to Disk |
| BL7 | Library import, timeline, import history | BL2, BL3 (can run alongside BL4–BL6) |
| BL8 | Capability labels and per-mode operations | BL4, BL7 |
| BL9 | Picasa library import (#119) | BL5, BL6, BL7 |
| BL10 | Format conversion (#121) | BL8, Increment 10 |

Two tracks can run in parallel after BL3: Browser (BL4–BL6) and Library (BL7).
All of BL0–BL10 ships before pimio 1.0 (Q6). Useful internal milestones:

- **Both modes usable:** BL0–BL4 and BL7.
- **Browser editing complete:** add BL5 and BL6.
- **Stream complete:** add BL8–BL10.

Increment 9 (timestamp repair) should follow BL6, so that it works in both modes.

Because the whole stream lands before 1.0, the formats it defines are settled
while the alpha policy still applies. That covers the `.pimio` folder,
`workspace.json`, import checkpoints, and what pimio writes into `.picasa.ini`.
After 1.0, stored data must stay compatible. Save to Disk for formats other
than JPEG is a follow-up outside BL0–BL10 and has no release assigned yet.

## 12. Risks

| Risk | Mitigation |
| --- | --- |
| BL1 reworks the core of the app. | No behaviour changes; the existing tests are the safety net; split into two reviewable steps. |
| Two libraries may not be safe together in one process. | Spike S1 checks before BL2. Fallback: one library at a time. |
| A large import is one Lore commit (Q8). | Spike S5 measures it. Imports prepare files outside Lore's staging area and show incoming items while they run (section 9). |
| Save to Disk replaces the user's file. | Backup first, ordered steps, crash tests at every step, read-back, and a confirmation. Blocked on U19 rather than lose metadata. |
| Picasa and pimio editing the same folder at once. | Re-read before every write, change only pimio's own lines, and document "close Picasa first". |
| Backups double the space used by edited files. | Only files the user changes are backed up, once each, just before the first write (Q9). The space needed is shown before writing. |
| Bulk reads slow down interactive ones. | Small batches and a priority lane; S2 measures. |
| Memory grows with tabs and windows. | One budget for the whole process; inactive tabs release images. |
| Platform behaviour differs (drops, OS open events, native menus, hidden files, permission prompts). | Spike S3, then Field Notes on every platform. |
| Corrupt or hostile `.picasa.ini` files and library descriptors | Fuzz and corpus tests, bounded reads, and a refusal to write files that are not UTF-8. |
| Scope creep from Picasa features | Only rotate and crop are authored first; everything else is kept but not authored. |

## 13. Decisions to record

| Decision | Needed by |
| --- | --- |
| 0009 Windows, tabs, fixed modes, workspace state (revises 0003) | BL0 |
| 0010 Browser mode: identity, scan boundaries, caches, write invariants | BL0 |
| 0011 Library probe, directory boundary, and the `.pimio` suffix | BL3 |
| 0012 One checkpoint per import, its working folder, and crash cleanup (Q8; revises 0004 for imports) | BL7 |
| 0013 Picasa-compatible persistence, undo, and stars; amends 0007 (Q4, Q5, Q13) and 0008 (Q10: pimio owns `.picasa.ini`) | BL0, before BL5 |
| 0014 Capability model and how conversion appears in history | BL8, BL10 |

## 14. Build and documentation impact

This revision changes only documentation. When the increments land:

- Linking `Qt6::Network` (single instance) and adding any new QML import (for
  example QtQuick.Dialogs) are build changes. Each one must be checked in CI,
  Release, the Linux container, and the Windows harness, as
  `.github/copilot-instructions.md` requires, with
  `python -m unittest discover -s tests/build -v`. Qt Network ships with Qt's
  base install, so `tools/build/qt.env` should not need to change; S3 confirms.
  Deployment goes through `qt_generate_deploy_qml_app_script`, which should
  pick up the new library; the release workflow confirms it.
- New modules need rows in the [conventions layout](../conventions.md#layout).
  CTest names follow `<area>.<subject>`, and `browser.*` becomes `tiles.*`.
- The [library service API](../library-service-api.md), the
  [manual checklist](../manual-testing.md) (new MT-BL entries, and MT-M7.1),
  the [README](../../README.md), and [supported platforms](../supported-platforms.md)
  change with the increments that affect them.
- Run `tools/metrics/generate_repo_metrics.py` after each increment. BL1 should
  bring `library_session.cpp` under the file-size guideline.

## 15. Open questions

None. Section 2 records the maintainer's answers to Q1–Q13. The defaults below
apply unless the maintainer objects.

### Defaults used unless you object

- **B1.** View state is per tab, and stored settings are defaults for new tabs.
- **B2.** The workspace is restored lazily; a first launch opens Pictures.
- **B3.** A selected folder shows its own media only. Several folders can be
  selected. "Include subfolders" comes later.
- **B4.** Opening a file selects it, scrolls to it, and previews it.
- **B5.** Unknown extensions are hidden. Known but unsupported media appears
  with a view-only badge once BL8 lands.
- **B6.** No deleting, renaming, or moving files in Browser mode during this
  stream; that would also mean moving Picasa sections and originals.
  **Reveal in File Manager** is offered instead.
- **B7.** Move Tab to New Window comes first; dragging tabs between windows
  comes later.
- **B8.** OS open requests go to the running instance, in a new tab of the most
  recently active window.
- **B9.** A drop on a Browser tab navigates; a drop on a Library tab imports,
  after confirmation.
- **B10.** Files inside a library directory are never edited from Browser mode.
- **B12.** Renaming a library changes its display name, not its `.pimio`
  folder name. Move can give the folder a new name.
- **B13.** In Browser mode a Picasa star (`star=yes`; any other value counts
  as not starred) appears as a star badge and as a "Starred" filter. It is not
  merged with the file's rating, which libumm reads from the file. Setting or
  clearing stars is not part of this stream.
- **B14.** Picasa import (BL9) keeps each star as a library attribute next to
  the record, not as a rating, so nothing is written into the file.
- **B11.** libumm's approved `.xmp` sidecars are created in Browser mode only
  after a one-time prompt per folder.

## 16. Related issues

| Issue | Relationship |
| --- | --- |
| [#123](https://github.com/dtmland/pimio/issues/123) Custom tile ordering | Library mode first; it needs per-tab sort state and a source that supports custom order. The `.picasa.ini` spec finds no manual order in the file (its §8 and §14.8), so Browser mode has no Picasa-compatible place to keep one. |
| [#122](https://github.com/dtmland/pimio/issues/122) Groups of interest | Library-only (section 5.5). Uses capabilities (BL8). |
| [#124](https://github.com/dtmland/pimio/issues/124) Add-ons manager | Capabilities can later report "requires an add-on". |
| [#125](https://github.com/dtmland/pimio/issues/125) Future server | Tabs refer to libraries by id; the registry keeps the `LibraryService` shape. |
| [#126](https://github.com/dtmland/pimio/issues/126) Timezone reconstruction | Feeds Increment 9, which follows BL6 so that it works in both modes. |
| [#115](https://github.com/dtmland/pimio/issues/115) MCP | Services must not depend on windows or tabs. MCP would address libraries and folders, not tabs. |

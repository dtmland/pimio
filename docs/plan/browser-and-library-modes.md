# Browser and Library modes, windows, and tabs

> **Status: proposed design. Nothing here is implemented.** Requirements and
> acceptance criteria are in the
> [implementation plan](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10);
> progress is on the [status board](progress.md).

This page is the overview. It covers
[#117](https://github.com/dtmland/pimio/issues/117) directly, and links to a
companion page for each related topic.

## 1. Summary

- pimio can open **several windows**. Each window holds **tabs**, and each tab
  is fixed in one **mode**, **Browser** or **Library**. Any number of each may
  be open, and several libraries may be open at once.
- **Browser mode** is the default. It shows a folder tree and the media in the
  selected folders as tiles, where the files already are. There is no copy, no
  library, and no Lore. Edits are kept the way Picasa keeps them, so they can
  be undone and the folder stays usable in Picasa.
- **Browser mode takes its shape from Picasa**: folders listed by date as
  well as in a tree, one continuous scroll through them, and commands that
  move a picture together with its edits. A [review](picasa-review.md) of how
  Picasa worked records what pimio adopts and what it leaves out.
- **Browser Custom sorting** arranges files without changing metadata.
  **Library mode stays strictly chronological**; opt-in Time Travel stages
  confirmed datetime edits to change that order ([design](custom-order.md)).
- **Library mode** is the managed, Lore-backed library pimio has today, plus
  what it lacks: import, a timeline, search, and a usable history.
- Moving between modes is always explicit and opens or focuses a tab.
- **One item model** serves the library: an item keeps its identity while its
  bytes are replaced, whether by a metadata change, an edit saved in Picasa, or
  a conversion. The original always stays reachable.
- **Capabilities are computed** for each file, and every unavailable command
  says why. A library converts on import only what is not in a Preferred
  format, and keeps the original.
- **The interface is rebuilt** in step with this work, on one visual system and
  a standard application frame.
- Two refactors come first, because none of this fits today's structure:
  split the one-library `LibrarySession`, and make the tile model independent
  of the library database.

| Topic | Page | Issue | Increments |
| --- | --- | --- | --- |
| Modes, windows, tabs, architecture | this page | [#117](https://github.com/dtmland/pimio/issues/117) | BL0–BL3 |
| Folders in Browser mode | [Browsing folders](browser-folders.md) | [#117](https://github.com/dtmland/pimio/issues/117) | BL4 |
| Editing in Browser mode | [Picasa-compatible editing](picasa-browser-editing.md) | [#118](https://github.com/dtmland/pimio/issues/118) | BL5, BL6 |
| Moving, renaming, and copying in Browser mode | [Files and folders in Browser mode](browser-file-operations.md) | [#118](https://github.com/dtmland/pimio/issues/118) | BL5, BL6c |
| Browser Custom and Library Time Travel | [Custom order](custom-order.md) | [#123](https://github.com/dtmland/pimio/issues/123) | BL1a, UX2, BL4, BL7b, Increment 9 |
| Library storage, import, and history | [Library storage and history](library-storage-and-history.md) | [#120](https://github.com/dtmland/pimio/issues/120) | BL7 |
| Importing Picasa folders | [Picasa library import](picasa-library-import.md) | [#119](https://github.com/dtmland/pimio/issues/119) | BL9 |
| Capability labels and conversion | [Media capabilities and format conversion](media-capabilities-and-conversion.md) | [#121](https://github.com/dtmland/pimio/issues/121) | BL8, BL10 |
| Look, layout, and interaction | [Interface design](interface-design.md) | none | UX0–UX5 |
| What pimio takes from Picasa | [Picasa review](picasa-review.md) | none | all |

## 2. Maintainer decisions

Q1–Q19 were answered on 2026-12-31; Q20 was answered on 2027-01-02.

| # | Question | Answer | Effect on this plan |
| --- | --- | --- | --- |
| Q1 | Can a tab change mode? | No: a tab's mode is fixed. | Opening a library opens or focuses a Library tab. Closing a library closes its tabs. |
| Q2 | Several libraries open at once? | Yes, if spike S1 passes. | One runtime per open library, shared by all of that library's tabs in every window. |
| Q3 | Separate windows? | Yes, they must be supported. | Windows are in scope from BL2. A single running instance becomes necessary (section 5.1). |
| Q4 | Undo for Browser edits | Use a method similar to Picasa. | Edits live in `.picasa.ini` until Save to Disk, which keeps the original in `.picasaoriginals`, with Undo Save and Revert. |
| Q5 | Picasa INI as persistence | Follow the [`.picasa.ini` specification](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/picasa-ini.md). | The specification replaces a sample-folder spike. |
| Q6 | Where is the 1.0 line? | All of BL0–BL10 ships before pimio 1.0. 1.0 may need further work defined elsewhere. | Every increment here is 1.0 scope, so the formats they define settle while the alpha policy still applies. |
| Q7 | Rename `pimio::browser` to `pimio::tiles`? | Yes. | Done in BL1a, along with the CTest names. |
| Q8 | How should an import appear in history? | One Lore checkpoint at the end of each import. | [Import design](library-storage-and-history.md#6-import). Q14 and Q17 each add one further entry: Picasa's edits, and conversion. |
| Q9 | Keep the original before a metadata write in Browser mode? | Yes, but only immediately before a change the user asked for. | A file is backed up once, just before its first write. Viewing never causes a backup. |
| Q10 | Picasa stars | pimio reads them itself; libumm is not asked to handle `.picasa.ini`. | `pimio::picasa` owns `.picasa.ini`. Stars are shown read-only (B13). |
| Q11 | Save to Disk for JPEG only at first? | Yes, and document that other formats must follow. | BL6 covers JPEG. The rest is a [named follow-up](picasa-browser-editing.md#other-formats-q11). |
| Q12 | A suffix for library folders? | Yes: `.pimio`, for example `mylibrary.pimio`. | New libraries are created as `<name>.pimio` (section 6.5). |
| Q13 | Do Q4 and Q5 approve writing `.picasa.ini` and `.picasaoriginals`? | Yes. | This is decision 0007's explicit approval, recorded by decision 0013. |
| Q14 | Two history entries for a Picasa import? | Yes, two entries. | Originals, then Picasa's edits ([details](picasa-library-import.md#5-checkpoints)). |
| Q15 | What becomes of Picasa edits that were never saved? | As designed. | They are imported as edit recipes and committed, so they stay reversible and survive a crash ([details](picasa-library-import.md#6-edits-that-picasa-had-not-saved)). |
| Q16 | Do libraries stop watching source folders? | Yes. | A library imports only when asked. BL7a retires `--library <folder>` and the watched-folder scan. Browser mode is the live view of folders ([details](library-storage-and-history.md#65-sources-are-not-watched)). |
| Q17 | Does import never convert? | It converts, but only a file whose format is not already a pimio Preferred format. | Import gains a conversion step with its own history entry, after the originals are committed. A Preferred file is never re-encoded ([details](media-capabilities-and-conversion.md#61-conversion-on-import-q17)). |
| Q18 | Which video codecs may pimio ship? | The best codecs, patent concerns aside. | Spike S8 chooses on merit. An encoder's licence must still be compatible with GPL-3.0 ([details](media-capabilities-and-conversion.md#8-preferred-formats-and-conversion-targets)). |
| Q19 | Default theme? | Follow the system's light or dark setting. | Preferences can force either ([details](interface-design.md#42-theme)). |
| Q20 | May Browser mode read more of `.picasa.ini`? | Yes. | Read the folder information, hidden marks, and Picasa-only captions, keywords, and geotags read-only, separately from file metadata ([details](browser-folders.md#10-picasas-own-data-about-a-folder)). |

## 3. What the code does today

Library mode exists only in part. The library lifecycle (create, open, rename,
move, backup, restore, promote) and a sortable grid exist. There is no import
command, no timeline, no search field, and no history view, and the app assumes
exactly one window and one library. The interface has its own
[audit](interface-design.md#2-where-the-interface-stands-today).

| Finding | Evidence | Consequence |
| --- | --- | --- |
| One class is the library registry, runtime, and QML facade, for one library. | `LibrarySession` is 1285 lines (`src/app/src/library_session.cpp`). Its `Private` (line 317) owns the store, projection, job queue, scanner, watchers, thumbnails, edit service, and `LibraryManager`. | Split it before tabs (BL1b). |
| QML gets process-wide objects. | `prepare()` sets `mediaLibraryModel`, `libraryActivity`, `librarySession`, and `libraryManager` as root context properties and registers one `thumbnail` image provider (lines 1002–1008). | Each window and tab needs its own objects. |
| "Current library" is global. | `LibraryManager::currentLibraryId`; `LibraryService::close(error)` takes no library id (`library_manager.h`). | Lifecycle calls must take a library id. |
| A library can be open only once. | An exclusive `QLockFile` on the store (`lore_durable_store.cpp:128-130`; [0001](../decisions/0001-lore-durable-store.md#locking)). | One runtime per library per process. A second pimio process would hit the lock, so a single instance is needed. |
| A library is fed by scanning folders. | `--library <folder>` scans the folder into a library, copies its files in, and watches it (`main.cpp`, `library_session.cpp`). Creating or opening a library in the interface clears the folder list (`library_session.cpp:578,859`). | Import is new (BL7). The scanned-folder route is retired (Q16). |
| Scans commit in batches. | One `Scan: <root>` checkpoint per batch (`scanner.cpp:256`); the batch size defaults to 64 (`settings.cpp:46`). | An import commits once instead (Q8). |
| Lore staging is shared and survives a crash. | `stage` and `stageOriginal` write into one on-disk staging area, and `commit` takes all of it. Library Save refuses while anything is staged, and Cancel discards everything staged (`lore_durable_store_commit.cpp`, `metadata_edit_service.cpp`). | A long import must not sit in Lore's staging area. |
| History can be listed but not read. | `DurableStore` has `history(limit)` and nothing to list one item's versions or read a file at an earlier checkpoint. | Needed for originals and revert; spike S6. |
| A checkpoint is described only by a message. | The Lore commit message carries JSON with the message, author, version, and parent (`lore_durable_store_commit.cpp`). | Add a structured operation, so history can be shown in the user's terms. |
| A file's path in a library does not identify it. | The path is `originals/<aa>/<item>/<content>.<ext>`, built at import (`scanner.cpp:30`). A metadata save rewrites the file in place under the same path (`metadata_edit_service.cpp`). | The item's record is its continuous identity. An earlier version is found by a checkpoint and the path recorded then. |
| A sidecar is a separate record. | A sidecar libumm writes is stored as its own record beside the media file, with nothing tying the two together (`metadata_edit_service.cpp`). | An item's bytes must include its sidecar, or a restore would leave newer metadata in place. |
| The tile model is tied to the library database. | `MediaLibraryModel::setDatabase` and `setDurableStore` (`media_library_model.h:65-66`). | Add a source interface so a folder can feed the same model. |
| One image provider, keyed by media id. | The model owns eviction ([0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md)). | Two models sharing it would evict each other's images. Give each model its own URL namespace and share one budget. |
| Thumbnails ignore edit recipes. | Nothing in `src/thumbnail` or `src/browser` reads a recipe. `MediaRequest` has only an integer `recipeRevision`. | Rotated or cropped items show unedited tiles in both modes (BL5). |
| Order is one of five sort keys, computed by the database. | `ProjectionDatabase::SortKey` (`projection_database.h:114`); [decision 0003](../decisions/0003-settings-and-view-controls.md#sort-keys). | Browser gains Custom; Library UI restricts ordering to capture datetime (BL1a; [tile contract](custom-order.md#8-the-tile-layer)). |
| Export drops embedded metadata. | `ImageRecipeRenderer::exportImage` writes with `QImageWriter`. | Save to Disk needs libumm metadata transfer ([U19](libumm-upstream-requests.md#request-status)). |
| One FIFO thread serves every libumm call. | `UmmWorker` (`umm_worker.h:40,53`). | Bulk Browser reads can delay an interactive read. Spike S2 measures it. |
| Watching is recursive and goes through the durable job queue. | `watchRecursively` (`qt_directory_watch_adapter.h:64`); `WatchService` needs a `JobQueue`. | Browser mode needs a non-recursive watch with no jobs. |
| Files are classified privately, in the scanner. | A file is media if its extension is on a list (`kindFromExtension`, `scanner.cpp:58`) or libumm says it can read it (`scanner.cpp:309`). | Share the rule with Browser mode, and add a check by the renderers (BL8). |
| pimio ships no video encoder. | The [dependency list](../dependency-bom.md) has decoders only; FFmpeg and x264/x265 are candidates. | Conversion needs an encoder first. Q18 settled that pimio uses the best codecs; spike S8 chooses them. |
| Recipes already keep operations pimio cannot apply. | `EditRecipe::isFullyRecognized`, `EditOperation::rawKind`. | Picasa chains can round-trip without loss. |
| The ExifTool first-run prompt gates only the library scan. | `LibrarySession::start()` checks `exifToolSetupAcknowledged`. | Make it app-wide; MT-M7.1 changes. |

## 4. Vocabulary

| Term | Meaning |
| --- | --- |
| Window | A top-level window with its own tab strip, menus, and geometry. |
| Tab | One view: a fixed mode, a location, and view state (sort, tile size, selection, scroll, preview). |
| Mode | Browser or Library. |
| Browser root | A top-level folder in the sidebar: the start folder, or any folder the user has opened. Roots are remembered, and can be removed. |
| Folder index | pimio's cache of what it found in folders: the folders under each root, and each file's size, dates, and kind. Disposable. |
| Arrangement | The metadata-independent hand-made order of one Browser folder ([custom order](custom-order.md)). Never a Library ordering field. |
| Time Travel | Library-only tile edit mode: drag to preview and confirm datetime changes, with strict chronology preserved. |
| Library directory | A folder that the library probe recognizes as a pimio library (section 6.5). Shown as one object, never as an ordinary folder. |
| Library runtime | Everything needed to work with one open library: store, projection, job queue, importer, thumbnails, unsaved edits. At most one per library per process. |
| Item | One photo or video in a library, with a stable id. Its bytes may be replaced; its identity does not change. |
| Origin, earlier state | The bytes an item had when imported, and the bytes it had before a later replacement. Both stay reachable. |
| Operation | What a history entry records: an import, a save, a conversion, a revert. |
| Workspace | The persisted windows, tabs, Browser roots, and last browsed folder. |

## 5. User experience

The layout, controls, and interaction rules are in the
[interface design](interface-design.md). This section says what each mode does.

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
| Quit | Asks only when work is pending: unsaved Library edits, a crop not yet applied, or a job that is writing. A job is never cut short: pimio finishes the step in hand and leaves the rest to its journal. Escape steps back one view and never quits. |
| Quit, then start again | Windows, tabs, and geometry are restored. Only each window's active tab starts work; the rest load when first activated. A missing or locked folder or library keeps its tab with an explanation. |
| Start after pimio did not exit cleanly, or with Shift held | Journals are replayed first. Tabs are restored but none starts work until the user chooses it, so that a folder or file that stopped pimio cannot stop it again. |

A single instance matters because a second process cannot open a library the
first holds, and both would overwrite the same workspace file. pimio would use
a per-user `QLocalServer`/`QLocalSocket` (Qt Network). Qt Network is part of
Qt's base install, so `tools/build/qt.env` does not change, but linking it is a
build change (section 13).

### 5.2 Browser mode

The folder side is detailed in [Browsing folders](browser-folders.md).

- **Sidebar.** Browser roots and their folders. They are shown as a tree that
  fills in while it is discovered, or as one list by date under a heading for
  each year, which was Picasa's default view. Each row shows its media count.
  Empty folders can be hidden. A library directory appears as one node with
  its own icon and name. `.picasaoriginals` is never shown, and a visible
  `Originals` folder shows only the files in it that are not kept originals.
- **Content.** The media in the selected folders. Several folders can be
  selected; each gets a header, which carries the folder's own menu. Include
  Subfolders adds every folder below them, for one continuous scroll. Sorting
  offers file-based keys and Date taken; Custom shows the folder's
  [hand-made order](custom-order.md). Capture-time order arrives once
  metadata has been read; until then the view stays in file-date order with a
  "sorting" indicator, and re-sorts once with the selected tile kept in view.
  A folder visited before sorts at once, from the folder index.
- **Viewer and inspector.** The same as Library mode. They show Picasa edits
  when pimio can render them, and say when it cannot.
- **Start folder.** Pictures on a first launch with no saved workspace (Home if
  there is no Pictures folder). Afterwards, the restored workspace. A first
  launch says that pimio never moves or copies pictures, and changes nothing
  in a folder until the user edits.

| Input | Result |
| --- | --- |
| A folder (menu, drop, command line) | A Browser tab at that folder; it becomes a root if it is not inside one |
| A file | Its folder opens with the file selected, scrolled into view, and previewed, as though chosen there |
| A library directory, or a path inside one | The library card (section 5.4) |
| Several items | Distinct folders are all selected; files are selected within their folders |
| An unsupported type, an unreadable path, or a non-`file:` URL | Ignored, with a visible message |
| Anything dropped on a Library tab | Import, after confirmation. A Browser tab never imports. |

### 5.3 Library mode

- **Empty library.** A new library opens empty with Import Files…, Import Folder…,
  and a drop target.
- **Import** copies files in as one history entry, shows them while it runs,
  and can be cancelled ([import design](library-storage-and-history.md#6-import)).
  Folders with Picasa edits keep their originals, saved edits, and unsaved
  edits ([Picasa import](picasa-library-import.md)). Files that are not in a
  Preferred format are then converted, as a further history entry, with their
  originals kept ([conversion on import](media-capabilities-and-conversion.md#61-conversion-on-import-q17)).
  A library never watches the folders it imported from (Q16).
- **Timeline** instead of a folder tree. Years, months, and days with counts;
  jump to a date; an "Undated" group. Dates known only to the year or month go
  in their own group at that level, never in an invented day.
- **Strict chronology.** Capture date and time alone determine Library order,
  with a stable tie-break; there is no Custom sorting, even within a day.
  The proposed calendar-local default groups by the recorded date, not the
  computer's timezone; BL0 settles it in decision 0012.
- **Time Travel** (Increment 9) changes datetime through confirmed tile drags,
  within or across days, for one item or a selection
  ([design](custom-order.md#52-library-mode-time-travel)).
- **Metadata classification** guides Time Travel and Groups of Interest:
  provisional Legacy, Modern and Unknown labels, provided by libumm U20,
  with confidence and reasons, not automatic repairs
  ([design](media-capabilities-and-conversion.md#11-media-metadata-classification)).
- **Search** covers the whole library.
- **History.** Each item lists its earlier states, with Revert to Original and
  Export Original. The library lists recent operations, with Undo Import.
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
  Folders", "Family — Library"). Only Library tabs show history.
- **From Browser to Library.** Select items, then choose Import into ▸ (any open
  library, or New Library…). Dragging tiles onto a Library tab does the same,
  with confirmation.

### 5.5 What each mode can do

This answers #117's question about which operations each mode offers.
Operations that need a stable identity across sessions, durable organization
data, or an index of the whole collection are Library-only. A folder's
hand-made order is the one exception: pimio keeps it for the folder, as
Picasa did, and can write it into the pictures. Whether an
operation applies to a particular file is decided by its
[capabilities](media-capabilities-and-conversion.md#2-capabilities-are-computed-for-each-file).

| Operation | Browser | Library |
| --- | --- | --- |
| View, preview, inspect metadata | yes | yes |
| Edit canonical metadata | yes: written to the file in place, original kept (Q9) | yes: saved as a checkpoint |
| Rotate, crop | yes: in `.picasa.ini`, without changing the file | yes: a recipe in the item's record |
| Picasa stars | shown, read-only (B13) | kept through Picasa import (B14) |
| Other Picasa edits | kept, and shown when renderable | kept through Picasa import |
| Save to Disk | yes, Picasa-style; JPEG first (Q11) | not applicable; export a copy |
| Undo and history | Undo and Redo, Undo Save, Revert | Undo before Save; item history, Revert to Original, Undo Import |
| Move, rename, delete, split a folder; folder commands | yes, carrying the picture's Picasa data ([files and folders](browser-file-operations.md)) | Remove from Library |
| Export a copy, at a chosen size | yes ([Export a Copy](browser-file-operations.md#6-export-a-copy)) | yes, recorded as a derivative |
| Search and filter | the folders shown | the whole library |
| Custom order (#123) | yes: one arrangement for each folder, kept by pimio; metadata unchanged | no: strictly chronological |
| Time Travel datetime editing | no: Apply Order is a separate timestamp command | yes: confirmed single/batch drags within or across days |
| Timestamp repair (Increment 9), including Apply Order to Capture Times | yes, once BL6 is done | yes |
| Location (Increment 11) | yes | yes |
| Video trim (Increment 10) | as a recipe, once Picasa's trim unit is verified | as a recipe |
| Conversion | Convert a Copy, on request | On import, for files not in a Preferred format (Q17), and on request. The item's bytes are replaced and the original kept. |
| Groups of interest (#122), faces | no | yes |
| Backup, restore, promotion | no | yes |

## 6. Architecture

```
Process: Workspace ── InstanceRouter (single instance, OS open events)
   │       ├─ LibraryRegistry ── LibraryRuntime ×N (one per open library)
   │       │                        └─ importer, history, write queue
   │       ├─ MetadataSetupGate, Settings, UmmWorker, ThumbnailBudget, Capabilities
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
| Process | Workspace persistence, single instance, library registry and runtimes, settings, libumm worker, one thumbnail memory budget, image provider, capability answers, the folder index, the arrangements of folders |
| Window | Tab strip, menus, geometry, which tab is active |
| Tab | Mode, location, view state, tile model, selection, edit service and undo list (Browser) or lease (Library) |
| Library runtime | Store, projection, job queue, importer, history, and the unsaved edits and undo list shared by all of its tabs. All writes to one library go through one queue. |

### 6.1 Modules

| Module | Change |
| --- | --- |
| `pimio::tiles` | Renamed from `pimio::browser` (Q7). Holds `TileModel`, `MediaListSource`, `ProjectionMediaSource`, the selection model, the ordering contract including Custom, and the image provider with a per-model URL namespace (`image://thumbnail/<model>/<id>`). |
| `pimio::folders` (new) | Folder discovery and its skip rules, folder listing, `FolderMediaSource`, the sidebar's tree and by-date models, the folder index, the arrangements of folders, a non-recursive watch. Qt Core only, through `core::FileSystem`. |
| `pimio::picasa` (new) | `.picasa.ini` line model, translation between Picasa sections and recipes, reading stars, the originals folder, and classifying a picture's state for import. Qt Core only; no libumm and no Lore. It owns `.picasa.ini` entirely (Q10). |
| `pimio::editing` | Adds `BrowserEditService`, including file and folder operations that carry Picasa data, one write queue per folder, and a journal for operations with several steps. The recipe renderer is shared by thumbnails, previews, Save to Disk, and Export a Copy. |
| `pimio::scan` | Becomes the import engine: plan, prepare outside staging, commit, journal, and recovery. Mirroring a watched folder is retired (Q16). |
| `pimio::thumbnail` | Renders through the recipe renderer, so thumbnails show edits. BL1 settles which module depends on which. |
| `pimio::core` | Adds the `LibraryProbe` interface, normalized `Crop` parameters, the operation carried by a checkpoint, an item's origin and earlier states, and capability types. `MediaRequest` gains a recipe digest so edited thumbnails are cached separately. |
| `pimio::lore` | Adds the probe implementation, an item's history, and reading a file at an earlier checkpoint, keeping Lore behind its boundary. |
| `pimio::app` | Adds `Workspace`, `WindowController`, tab controllers, `LibraryRegistry`, `LibraryRuntime`, `InstanceRouter`, and `MetadataSetupGate`, and removes the root context objects. Its QML is reorganized into the [modules of the interface design](interface-design.md#16-how-the-qml-is-organized). |

### 6.2 Tiles

- `MediaListSource` gives the row count, the item at each row, the order, and
  change signals. The contract declares mode-specific choices: Browser offers
  file-based sorts and Custom; Library offers strict capture chronology with
  a stable item-id tie-break. Tests check shared chronological cases in SQL
  and memory, and reject Browser-only choices in Library mode.
- Decision 0004's retention rule stays inside each model. A single process-wide
  budget caps all models together; inactive tabs release their images and
  re-request them when activated. With today's 512-image limit per model, the
  worst case per tab is about 128 MiB at the 256 px tier and 512 MiB at the
  512 px tier (square images). Without the shared budget, memory would grow with
  every open tab.
- Edit-aware tiles: thumbnails render through the recipe renderer, and the cache
  key includes the recipe digest. This fixes stale tiles in Library mode too.
- Browser Custom joins the contract: only a folder source can be arranged
  and take "move these items before that one"; the projection rejects it
  ([custom order](custom-order.md#8-the-tile-layer)).
- A tile does not wait blank when another size of its thumbnail is at hand.
  It shows that one, scaled, until the right size arrives. Picasa's four
  sizes stand in for one another in the same way (thumbnail-cache §6).

### 6.3 Library registry and runtimes

`LibraryRegistry` keeps the known-library list and handles lifecycle calls,
including `close(id)`. A `LibraryRuntime` is created when the first tab takes a
lease on it and released when the last lease ends. Rename, move, backup, and
restore suspend the runtime, notify every tab in every window, and then resume
it. Unsaved Library edits belong to the runtime, so every tab of that library
shows the same unsaved marker and Save acts on the library. Imports, saves,
conversions, and reverts take turns in the runtime's write queue.

### 6.4 Browser scanning

Browser mode scans differently from Library mode, as #117 expects. The rules
are set out in [Browsing folders](browser-folders.md#5-finding-folders).

- **Discovery** walks each root recursively, so the sidebar can show which
  folders contain media. It reads only directory entries: no metadata, no
  hashing. It does not follow symlinks or Windows junctions. It does not
  enter library directories, `.lore`, `.picasaoriginals`, hidden folders, the
  system's and applications' own folders, or packages
  ([the list](browser-folders.md#51-what-discovery-does-not-enter)). It fills
  the sidebar as it goes, starting with what is expanded, and can be
  cancelled. It never descends into a library: that is the boundary #117 asks
  for.
- **Listing** covers only the folders shown. It reads file names and sizes,
  takes what the folder index holds, then reads metadata through libumm in
  batches, visible tiles first.
- **Identity** is the canonical path plus size and modification time, labelled
  with its own algorithm name so it can never be mistaken for a content
  fingerprint. It lasts only for the session and is never written to Lore.
- **Watching** covers each displayed folder and its `.picasa.ini`, without
  recursion and without jobs. An event means that the folder changed: pimio
  lists it again and compares. Expanded tree nodes refresh when their folders
  change.
- **Caches** are disposable: thumbnails in a size-limited global cache, and
  the [folder index](browser-folders.md#7-the-folder-index), which remembers
  the folders found and each file's size, dates, and kind, so that a folder
  visited before appears and sorts at once. The index is a hint: what it
  holds is shown first, then checked. A Preferences action clears both.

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

Library mode keeps `core::EditRecipe` in Lore records and saves changes as
checkpoints. Browser mode keeps the same recipes in `.picasa.ini` and writes
them when an edit is applied, as Picasa does. Thumbnails, previews, export, and
Save to Disk all use one renderer, so an edit looks the same in both modes.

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
- Moving and renaming a picture carry its edits and its original with it.
  Deleting leaves them in place, so that restoring the picture from the trash
  restores its edits. A folder moves as one unit
  ([files and folders](browser-file-operations.md)).
- pimio renders a chain as Picasa would: it applies only the last crop, stops
  at an entry Picasa would reject, and does not count `rotate(0)` as an edit.
- pimio reads Picasa stars from `.picasa.ini` itself and shows them read-only
  (Q10). Picasa's other keys are kept unchanged.

## 8. Library mode

- **Storage, import, and history** are in
  [Library storage and history](library-storage-and-history.md). It answers
  #120: what a library costs in space, why import commits at once, how an
  import is made crash-safe, and how an item's earlier versions stay reachable.
- **Picasa folders** are in [Picasa library import](picasa-library-import.md).
- **Capabilities and conversion** are in
  [Media capabilities and format conversion](media-capabilities-and-conversion.md).
- **Timeline.** A projection query grouped by year, month, and day, with the
  partial-date rule in section 5.3.
- **Close Library** behaves as described in section 5.4.

## 9. Where state lives

| State | Location | Kind | Notes |
| --- | --- | --- | --- |
| Preferences | `pimio.conf` | Durable | Defaults for new tabs (revises 0003) |
| Windows, tabs, view state, panel sizes, Browser roots, skipped folders, last browsed folder | `workspace.json` in the application data folder | Durable | Carries `schemaVersion` and keeps unknown fields. No migration during alpha ([alpha policy](../conventions.md#alpha-data-compatibility-policy)). |
| The arrangements of folders ([custom order](custom-order.md#51-browser-mode-in-pimios-own-data)) | pimio's application data folder | Durable | The user's work. Never in the user's folders, and never removed by Clear Caches. |
| The journal of Browser operations in progress, and the hashes of the files and sidecars pimio wrote | pimio's application data folder | Durable | Never in the user's folders. Used to finish or undo an interrupted Save to Disk, Revert, move, or rename; to let Revert remove a sidecar pimio created; and to know whether a saved file is still as pimio left it. |
| Browser thumbnails and the folder index | Global cache folder, size-limited | Disposable | Removed by Clear Caches. An entry is checked when it is read, and dropped if it is damaged. |
| Browser edits and originals | `.picasa.ini` and `.picasaoriginals` in the user's folders | The user's files | Written only when the user edits |
| Library items, their bytes, import records, history, confirmed timestamp-estimation provenance | Lore, inside `<name>.pimio` | Durable, with the library | No manual arrangements. [Layout](library-storage-and-history.md#2-what-a-library-is-on-disk) |
| A library's conversion targets | Lore, with the library | Durable, with the library | They travel with it |
| A running import's or conversion's prepared files | `<name>.pimio/import/<id>/`, outside the Lore store | Temporary | Removed when the job ends, or by recovery |
| Library projection, job queue, thumbnails, working copies for processing | Per library id, in the user's data and cache folders | Disposable | Rebuildable from the library |

**Durable or disposable.** Picasa kept its hand-made picture order in a file
that looked like a search cache, and lost it whenever its database was
rebuilt ([review](picasa-review.md#2-folders-and-scanning)). pimio marks
every store it keeps:

- nothing the user made is in a disposable store;
- Clear Caches removes disposable stores only;
- pimio's durable files are written atomically: a temporary file, a flush,
  then a rename.

## 10. Increments

Requirements and acceptance criteria are in the
[implementation plan](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10).
BL numbers are unchanged; BL4, BL6, BL7, and BL10 are delivered in lettered
steps.

| ID | Title | Depends on |
| --- | --- | --- |
| BL0 | Decisions and spikes | none |
| UX0 | Interface decisions and prototype | none (alongside BL0) |
| BL1 | Tile layer (BL1a) and session split (BL1b) | BL0 |
| UX1 | Design system and commands | UX0, BL1 |
| BL2 | Windows, tabs, workspace, single instance | BL1, UX1 |
| BL3 | Library probe | BL1 (alongside BL2) |
| UX2 | Grid interaction, viewer, inspector, library search | UX1, BL2 |
| BL4a | Browser mode, read-only: folders, listing, the folder index | BL3, UX2 |
| BL4b | The list by date, the continuous view, and custom order in Browser tabs | BL4a |
| BL5 | Picasa edit files and non-destructive edits | BL4a |
| BL6a | Metadata edits in Browser mode | BL5 |
| BL6b | Save to Disk, Undo Save, Revert | BL5, U19 |
| BL6c | Files and folders in Browser mode: move, rename, delete, split, and the folder commands | BL5 |
| UX3 | Editor | UX2; delivered with BL5 and BL6 |
| BL7a | Library import | BL3, UX2, spike S5 |
| BL7b | Strict chronological timeline, no Custom sort | BL7a |
| BL7c | Item versions and history | BL7a, spike S6 |
| UX4 | Activity, import, and history interface | UX2; delivered with BL7 |
| BL8 | Capability labels and per-mode operations | BL4a, BL7a |
| BL9 | Picasa library import | BL5, BL7c |
| BL10a | Conversion of images; Convert a Copy; library targets; conversion on import | BL7c, BL8, spike S8 |
| BL10b | Conversion of video | BL10a, Increment 10, the encoder S8 chooses |
| UX5 | Accessibility, translation readiness, and polish | everything above; before Increment 12 |

The frame (BL2) comes before the grid, viewer, and inspector that live in it
(UX2). After UX2 and BL3, two tracks can run in parallel: Browser (BL4–BL6,
with UX3) and Library (BL7, with UX4). Useful milestones:

- **Foundations:** BL0, UX0, BL1, UX1.
- **Both modes usable:** add BL2, BL3, UX2, BL4, BL7a, BL7b.
- **Browser editing complete:** add BL5, BL6, UX3.
- **Library history complete:** add BL7c, UX4, BL8, BL9.
- **Stream complete:** add BL10, UX5.

Two increments outside this stream are tied to it:

- **Increment 9** (timestamp repair) should follow BL6a and BL7c, so that it
  works in both modes and its storage cost is known. It also delivers Apply
  Order to Capture Times, which makes a
  [custom order](custom-order.md#6-making-the-order-last) last.
- **Increment 10** (video) provides the video export that BL10b's conversion
  shares an encoder with. BL10b is therefore the one step of this stream that
  comes after Increment 10. Spike S8 runs early so both can plan.

All of BL0–BL10 ships before pimio 1.0 (Q6). The interface increments are
assumed to ship with them (B18), because BL2 and BL4 are built on UX1 and UX2.
The formats this stream defines settle while the alpha policy still applies:
the `.pimio` folder, item records, checkpoint operations, `workspace.json`, and
what pimio writes into `.picasa.ini`. After 1.0, stored data must stay
compatible. Save to Disk for formats other than JPEG is a follow-up outside
BL0–BL10 with no release assigned.

## 11. Risks

| Risk | Mitigation |
| --- | --- |
| BL1 reworks the core of the app. | No behaviour changes; the existing tests are the safety net; split into two reviewable steps. |
| Two libraries may not be safe together in one process. | Spike S1 checks before BL2. If it fails, the first fallback keeps the feature: each library's store runs in its own helper process. One library at a time is the last resort, and the maintainer's call. |
| Earlier versions cannot be read back from Lore. | Spike S6, before anything depends on it. Fallback: keep replaced originals as files ([storage](library-storage-and-history.md#4-items-versions-and-relationships)). |
| Batch metadata writes grow a library by the size of every file touched. | S6 measures; space checks and a warning. |
| A large import is one Lore commit. | Spike S5; split imports that share an id. |
| Save to Disk replaces the user's file. | Backup first, ordered steps, crash tests at every step, read-back, and a confirmation. Blocked on U19 rather than lose metadata. |
| Picasa and pimio editing the same folder at once. | Re-read before every write, change only pimio's own lines, and document "close Picasa first". |
| No video encoder can be built and shipped on all three platforms. | Spike S8 early. Q18 removed the patent question, so the choice is technical. Image conversion (BL10a) does not wait. Dropping video conversion would need the maintainer's decision. |
| Conversion on import changes a file the user wanted kept, or makes a large import slow. | Originals are committed first and stay reachable; the confirmation shows what will be converted and can decline it; the import is complete before conversion starts ([conversion on import](media-capabilities-and-conversion.md#61-conversion-on-import-q17)). |
| Two tabs, or an import and an edit, change the same folder or item at once. | One write queue per folder in Browser mode and one per library; prepared work is checked against the current state before it is committed. |
| A crash leaves a folder half-changed. | Operations with several steps are journalled outside the user's folders and finished or undone from the journal. |
| The interface work is large and easy to underestimate. | A prototype first (UX0); components and rules before screens (UX1); each BL increment names its interface work. |
| Bulk reads slow down interactive ones. | Small batches and a priority lane; S2 measures. |
| Memory grows with tabs and windows. | One budget for the whole process; inactive tabs release images. |
| Platform behaviour differs (drops, OS open events, native menus, hidden files, permission prompts). | Spike S3, then Field Notes on every platform. |
| Corrupt or hostile `.picasa.ini` files and library descriptors | Fuzz and corpus tests, bounded reads, and a refusal to write files that are not UTF-8. |
| Scope creep from Picasa features | Only rotate and crop are authored first; everything else is kept but not authored. The [review](picasa-review.md) marks what is for later, so that leaving it out is a decision. |
| A hand-made order kept by pimio does not travel with the folder. | pimio says so when a folder is first arranged. Apply Order writes the order into capture times or names. pimio's own rename and move keep it. |
| One continuous scroll over a large root is slow, or uses too much memory. | Groups load when they are needed; S2 measures a root of 5,000 folders; Include Subfolders is off by default. |
| Picasa, working from its own database, brings back an edit pimio removed, or applies one twice. | The user guide says to close Picasa first. S4 and a Field Note check it before BL6b ships. |
| Most pictures edited in Picasa carry edits pimio cannot render yet. | They show their rotation and crop with a badge, and nothing is lost. The [next renderers](picasa-browser-editing.md#which-picasa-edits-to-render-next) are ordered by how often each edit occurs. |

## 12. Decisions to record

| Decision | Needed by |
| --- | --- |
| 0009 Windows, tabs, fixed modes, workspace state (revises 0003) | BL0 |
| 0010 Browser mode: identity, roots, what discovery does not enter, the folder index, durable and disposable stores, write invariants | BL0 |
| 0011 Library probe, directory boundary, and the `.pimio` suffix | BL3 |
| 0012 Library storage and history: commit on import, one checkpoint per import, operations, the item model, datetime edits and estimation provenance (revises 0004 for imports; builds on 0005) | BL0, after S5 and S6 |
| 0013 Picasa-compatible persistence, undo, and stars: what counts as an edit, crop entries, what blocks Save to Disk, the JPEG quality; amends 0007 (Q4, Q5, Q13) and 0008 (Q10) | BL0, before BL5 |
| 0014 Capability labels, what makes a file Preferred and a format a target, the codecs chosen (Q18), and conversion, including on import (Q17) | BL8, BL10 |
| 0015 Interface foundation: control style, theme, tokens, icons | UX0 |
| 0016 Interaction: selection, arranging by hand, commands, shortcuts, undo, dialogs and messages | UX0 |
| 0017 Picasa import: the states, the two checkpoints (Q14), unsaved edits as recipes (Q15), what is kept | Before BL9 |

## 13. Build and documentation impact

This change is documentation only. When the increments land, each of these is
a build change that must be checked in CI, Release, the Linux container, and
the Windows harness, as `.github/copilot-instructions.md` requires, with
`python -m unittest discover -s tests/build -v`:

- linking `Qt6::Network` for the single instance. It ships with Qt's base
  install, so `tools/build/qt.env` should not change; S3 confirms.
- new QML imports, such as QtQuick.Dialogs for system file dialogs, and the
  Fusion style;
- icons and how they are drawn. If that needs Qt SVG, UX0 confirms the module
  is present in every context and is deployed.
- the application icon in each platform's packaging;
- any encoder chosen for conversion (S8), which is a new dependency and needs
  the review the [dependency list](../dependency-bom.md) describes;
- a library for lossless JPEG rotation, if BL6b chooses that route for
  [rotate-only saves](picasa-browser-editing.md#rotate-only-jpegs). It is a
  new dependency with the same review.

Deployment goes through `qt_generate_deploy_qml_app_script`; the release
workflow confirms that each addition reaches the archives.

Documentation that changes with the increments:

- new modules need rows in the [conventions layout](../conventions.md#layout).
  CTest names follow `<area>.<subject>`, and `browser.*` becomes `tiles.*`.
- the [library service API](../library-service-api.md), the
  [library model](../library-model.md), the
  [manual checklist](../manual-testing.md), the [README](../../README.md), and
  [supported platforms](../supported-platforms.md).
- Run `tools/metrics/generate_repo_metrics.py` after each increment. BL1 should
  bring `library_session.cpp` under the file-size guideline.

## 14. Open questions and defaults

### Questions for the maintainer

Q1–Q20 are answered ([section 2](#2-maintainer-decisions)). Q20 approves
reading more `.picasa.ini` data in Browser mode: folder name, description and
date; hidden marks; and Picasa-only captions, keywords and geotags. These are
shown read-only, separately from file metadata, and are not merged into it.
Decision 0013 records the widened exception to decision 0008.

### Defaults used unless you object

- **B1.** View state is per tab, and stored settings are defaults for new tabs.
- **B2.** The workspace is restored lazily; a first launch opens Pictures.
- **B3.** A selected folder shows its own media only. Several folders can be
  selected. Include Subfolders is a View option, off by default, and gives
  one continuous scroll through a folder and everything below it
  ([browsing folders](browser-folders.md#41-what-is-shown)).
- **B4.** Opening a file selects it, scrolls to it, and previews it.
- **B5.** Files pimio cannot identify as media are not shown; the folder header
  counts them. Media it cannot display appears with a Not viewable badge (BL8).
- **B6.** Browser mode gets Move to Trash, Rename, and Move or Copy to Folder in
  BL6c, each carrying the picture's Picasa data. Until then, Reveal in File
  Manager is offered. (Earlier drafts left these out.) BL6c also brings
  Picasa's Move to New Folder and Split Folder Here; Cut, Copy, and Paste;
  Rename for several pictures at once; and New, Rename, Move, and Delete for
  folders ([files and folders](browser-file-operations.md)).
- **B7.** Move Tab to New Window comes first; dragging tabs between windows
  comes later.
- **B8.** OS open requests go to the running instance, in a new tab of the most
  recently active window.
- **B9.** A drop on a Browser tab navigates; a drop on a Library tab imports,
  after confirmation.
- **B10.** Files inside a library directory are never edited from Browser mode.
- **B11.** libumm's approved `.xmp` sidecars are created in Browser mode only
  after a one-time prompt per folder.
- **B12.** Renaming a library changes its display name, not its `.pimio`
  folder name. Move can give the folder a new name.
- **B13.** In Browser mode a Picasa star (`star=yes`; any other value counts
  as not starred) appears as a star badge and as a "Starred" filter. It is not
  merged with the file's rating. Setting or clearing stars is not part of this
  stream.
- **B14.** Picasa import keeps each star with its item, not as a rating, so
  nothing is written into the file.
- **B15.** An import skips files that are already in the library with the same
  edit data, and lists them. "Import duplicates anyway" is offered. A file
  with the same content but different edits is never skipped silently.
- **B16.** A kept original with no picture beside it is not imported unless
  the user asks, because the picture may have been deleted on purpose.
- **B17.** Each imported picture's `.picasa.ini` section is kept word for word
  with its item, so nothing Picasa stored is lost.
- **B18.** The interface increments (UX0–UX5) ship before 1.0 with BL0–BL10.
  The interface design lists its own
  [defaults](interface-design.md#20-decisions-questions-and-defaults).
- **B19.** In a library, Revert to Original restores the original picture and
  keeps the item's current metadata, unless the user chooses to discard it
  too. In Browser mode, Revert restores the file exactly, as Picasa's does
  ([why](library-storage-and-history.md#4-items-versions-and-relationships)).
- **B20.** Conversion on import (Q17) is on by default and can be declined.
  The import confirmation shows what will be converted and offers Keep
  original formats for that import; the library's settings hold the default.
  The conversion is its own history entry after the import's, so every
  original is in history first
  ([details](media-capabilities-and-conversion.md#61-conversion-on-import-q17)).
- **B21.** A file is Preferred when pimio decodes it everywhere with its own
  components and libumm writes its metadata into the file. An encoder is no
  longer part of that definition; it is what makes a Preferred format a
  conversion target. This avoids converting a format solely because its
  encoder is unavailable
  ([details](media-capabilities-and-conversion.md#8-preferred-formats-and-conversion-targets)).
- **B22.** Browser mode keeps a folder's hand-made order in pimio's own data,
  not in the folder. It is durable, but it does not travel with the folder;
  Apply Order writes it into capture times or names
  ([custom order](custom-order.md#5-where-the-arrangement-is-kept)).
- **B23 (maintainer requirement).** Custom is Browser-only. Library mode is
  strictly chronological; Time Travel changes datetime metadata, never
  arbitrary order. Increment 9 owns its confirmation and timestamp writes.
- **B24.** An arrangement starts with the first move, from the order then
  shown. Files not yet arranged follow, in the tab's last sorted order.
- **B25.** The sidebar starts as a tree. The list by date, which was Picasa's
  default, is offered ([browsing folders](browser-folders.md#32-a-tree-or-a-list-by-date)).
- **B26.** Discovery does not enter hidden folders, the system's and
  applications' own folders, or packages, unless the user opens them
  directly.
- **B27.** The folder index is a fixed part of Browser mode. It is a
  disposable cache, and what it holds is checked after it is shown.
- **B28.** In the editor, Undo acts on the picture's chain, so it can take
  back a step made in an earlier session or in Picasa. Right after a Save to
  Disk it reads Undo Save to Disk
  ([commands](picasa-browser-editing.md#commands)).
- **B29.** A JPEG that was only rotated should be saved without a round of
  compression. BL6b chooses how, and the choice may add a dependency
  ([rotate-only JPEGs](picasa-browser-editing.md#rotate-only-jpegs)).

## 15. Related issues

| Issue | Relationship |
| --- | --- |
| [#123](https://github.com/dtmland/pimio/issues/123) Custom tile ordering | Browser-only [Custom order](custom-order.md). `.picasa.ini` holds no manual order (ini §5.4, §8); Picasa used its database (pmp-tables §5.6). Library stays chronological; Increment 9 Time Travel changes timestamps through confirmed drags. |
| [#122](https://github.com/dtmland/pimio/issues/122) Groups of interest | Library-only (section 5.5). Uses libumm U20 [metadata classification](media-capabilities-and-conversion.md#11-media-metadata-classification) to prioritize review, never silently repair. Processing reads [working copies](media-capabilities-and-conversion.md#5-advanced-processing-does-not-force-conversion), not converted originals. |
| [#124](https://github.com/dtmland/pimio/issues/124) Add-ons manager | Capabilities can later report "requires an add-on". |
| [#125](https://github.com/dtmland/pimio/issues/125) Future server | Tabs refer to libraries by id; the registry keeps the `LibraryService` shape; the item model allows an item whose bytes are not local. |
| [#126](https://github.com/dtmland/pimio/issues/126) Timezone reconstruction | Proposed in [Capture-time provenance and reconciliation](capture-time-and-time-zones.md). Increment 9 uses durable library item records and BL7c, with explicit file writes following BL6a. |
| [#115](https://github.com/dtmland/pimio/issues/115) MCP | Services must not depend on windows or tabs. MCP would address libraries and folders, not tabs. |

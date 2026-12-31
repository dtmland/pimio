# Browser and Library modes, with workspace tabs

> **Status: proposed design. Nothing here is implemented.** Checked against
> `main` on 2026-12-31. Requirements and acceptance criteria are in the
> [implementation plan](pimio-v1-implementation.md#increment-bl0--decisions-and-spikes);
> progress is on the [status board](progress.md). Open questions are in
> [section 9](#9-questions-and-concerns-for-the-maintainer).

Sources: [#117](https://github.com/dtmland/pimio/issues/117) (modes) and the
drafts it links: [#118](https://github.com/dtmland/pimio/issues/118) (Picasa-compatible
Browser editing), [#119](https://github.com/dtmland/pimio/issues/119) (Picasa
import), [#120](https://github.com/dtmland/pimio/issues/120) (storage and Lore
history), [#121](https://github.com/dtmland/pimio/issues/121) (capabilities and
conversion). Neighbouring issues are triaged in [section 10](#10-related-issues).

## 1. The proposal in brief

- A pimio window hosts **tabs**. Every tab is in one **mode**, **Browser** or
  **Library**, and any number of tabs may exist in either mode.
- **Browser mode** (the default) shows a folder tree and tiles for media *in
  place*. No copy, no Lore, no library. It reads only; it writes a file only
  when the user saves an edit.
- **Library mode** is the managed, Lore-backed library pimio has today, plus
  what it lacks: an import flow and timeline navigation.
- Switching is explicit and *opens or focuses a tab*. It never silently
  converts a folder into a library or the reverse.
- Two refactors come first, because tabs cannot exist on today's structure:
  split the one-library `LibrarySession`, and make the tile model independent
  of the projection database and durable store.
- Proposed order: decisions and spikes (BL0), refactor (BL1), tabs (BL2),
  library detection (BL3), Browser read-only (BL4), Browser edits (BL5),
  Library import and timeline (BL6), capability labels (BL7). Picasa
  compatibility and conversion (BL8–BL10) follow. This whole stream runs
  ahead of M7–M8 and increments 9–12.

## 2. What the code does today

Library mode is present only in part. The lifecycle (create, open, rename,
move, backup, restore, promote) and a sortable grid exist. Import and
timeline navigation do not, and the structure assumes exactly one library.

| Finding | Evidence | Consequence |
| --- | --- | --- |
| One class is registry, runtime, and QML facade, for one library at a time. | `LibrarySession` is 1285 lines (`src/app/src/library_session.cpp`; its `Private` at line 317 owns the store, projection, queue, scanner, watchers, thumbnails, edit service, and `LibraryManager`). The repository health guide suggests 400–500. | Split it before adding tabs (BL1). |
| QML receives process-wide singletons. | `LibrarySession::prepare` sets `mediaLibraryModel`, `libraryActivity`, `librarySession`, and `libraryManager` as root context properties and registers one `thumbnail` image provider (lines 1002–1008). | Per-tab objects replace them. |
| "Current library" is global. | `LibraryManager::currentLibraryId` and `LibraryService::close(error)` take no id (`library_manager.h`). | Closing and lifecycle operations need an id. |
| A library can be open in only one place. | The store holds an exclusive `QLockFile` (`lore_durable_store.cpp:128-130`; [decision 0001](../decisions/0001-lore-durable-store.md#locking)). | One runtime per library per process, shared by that library's tabs. |
| The tile model is welded to the library. | `MediaLibraryModel::setDatabase` and `setDurableStore` (`media_library_model.h:65-66`); rows are `MediaId`s loaded from the projection. | Introduce a source interface so a folder can feed the same model. |
| Thumbnail retention is subtle and shared. | One provider keyed by media id; the model owns eviction ([decision 0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md)). | Two models sharing a provider would evict each other's images, the 0004 "grey tiles" failure. Namespace keys per model. |
| One FIFO thread serves all libumm calls. | `UmmWorker` (`umm_worker.h:40,53`). | A Browser tab's bulk reads can delay a detail-view read or a library scan. |
| Watching is recursive and feeds the durable job queue. | `watchRecursively` (`qt_directory_watch_adapter.h:64`); `WatchService` needs a `JobQueue`. | Browser needs a non-recursive, job-free path. Recursively watching Pictures is not acceptable. |
| Scanner classification is private. | `kindFromExtension` in an anonymous namespace (`scanner.cpp:58`). | Extract so Browser and Library classify identically ([#121](https://github.com/dtmland/pimio/issues/121)). |
| The UI has no menu bar, tab bar, sidebar, drop area, or folder dialog. | No `MenuBar`, `DropArea`, `FileDialog`, or `FolderDialog` in `src/app/qml`; the Library dialog takes typed paths. | New UI foundations. Check Qt module availability in `tools/build/qt.env` (spike S3). |
| No UI path imports media into a library. | Creating or opening a library in the UI clears the root list (`library_session.cpp:578,859`); only the `--library` option scans roots (README "Everyday use"). | Import is new work in BL6, not a refinement. |
| No timeline. | `Main.qml` shows one flat grid; `TopBar.qml` offers sort keys only. | Timeline navigation is new (BL6). |
| Recipes already preserve operations pimio cannot apply. | `EditRecipe::isFullyRecognized`, `EditOperation::rawKind` (`edit_recipe.h`). | The model for Picasa operations pimio cannot render ([#118](https://github.com/dtmland/pimio/issues/118)). |
| Settings are app-wide, stored or memory-only. | [Decision 0003](../decisions/0003-settings-and-view-controls.md). | Per-tab view state and restored tabs are a third category. |
| The first-run ExifTool prompt gates only the library scan. | `LibrarySession::start()` checks `exifToolSetupAcknowledged`. | Browser mode reads metadata on first launch, so the gate must become app-wide (BL4); MT-M7.1 must be re-specified. |

## 3. Vocabulary

| Term | Meaning |
| --- | --- |
| **Mode** | Browser or Library. A property of a tab. |
| **Tab** | One view in the window: a mode, a location, and view state (sort, tile size, selection, scroll). |
| **Browser location** | One or more selected directories, the tree roots they sit under, and an optional selected file. Held in memory and in workspace state. Never in Lore. |
| **Library** | Unchanged: one Lore repository with a stable id ([library model](../library-model.md)). |
| **Library directory** | A directory pimio recognises as a library by probing it (section 4.4). It is an object, not an ordinary folder. |
| **Library runtime** | The open composition for one library: store, projection, job queue, scanner, watchers, thumbnail service, edit service. At most one per library per process. |
| **Workspace state** | Persisted tab list and last-browsed folder. Not a "session setting" in 0003's sense, which never persists. |

## 4. Design

### 4.1 Tabs

| Action | Behaviour |
| --- | --- |
| New Tab | Opens a Browser tab at the active tab's folder (or the start folder). |
| Open Directory… / drop a folder | Navigates the active tab if it is a Browser tab; otherwise opens a new Browser tab. A modifier key opens a new tab. |
| Open Library… | Focuses an existing tab for that library, or opens a new Library tab. |
| Close Tab | Closes one tab. The library stays open while another tab shows it. Closing a library's last tab releases its runtime. |
| Close Library | Closes every tab of the current library and returns to the most recent Browser tab, or opens one at the last-browsed folder. |
| Duplicate Tab | Same mode and location, independent view state. |
| Restart | Restores the tab list. A tab whose folder or library is missing or locked stays visible with an explanation. |

A tab's mode is fixed at creation. This keeps behaviour predictable and
gives the useful side-by-side layout of a folder in one tab and a library in
another, with import by drag or by command between them. The alternative, a
tab that changes mode in place, is Q1.

### 4.2 The two modes

| | Browser | Library |
| --- | --- | --- |
| Navigation | Folder hierarchy in a sidebar; multi-select directories | Timeline (years, months, days, undated) |
| Files | Originals in place | Copies owned by the library |
| Identity | Path plus size and mtime. No content hash. | Content fingerprint and stable `MediaId` |
| Persistence | None until an edit; disposable thumbnail cache | Lore records, projection, per-library caches |
| History | None. Edits overwrite the file. | Lore checkpoints; undo |
| Scan | Non-recursive listing of selected directories | Whole repository; import roots |
| Watching | Displayed directories only, no jobs | Import roots through the reconcile job queue |
| Lore features | Never shown | Save, history, promotion |
| Edits | In-place metadata; later Picasa-compatible recipes | Recipes and metadata, committed on Save |

Both modes share the file-system boundary, classification, `FileIdentity`,
thumbnail service, libumm reader and writer, and the tile model. They differ
in scanning boundaries on purpose, as #117 anticipates.

### 4.3 Architecture

```
Window ── TabHost (list model of tabs; workspace persistence)
   ├─ BrowserTab ── FolderTreeModel ── core::FileSystem
   │       └─ FolderMediaSource ─┐
   │       └─ BrowserEditSession ─→ MetadataWriter (libumm)
   ├─ LibraryTab ── TimelineModel ┤
   │       └─ ProjectionMediaSource ┐
   │                               ▼
   │                       TileModel (per tab) ──→ ThumbnailService
   └─ LibraryRegistry ── LibraryRuntime (one per open library, leased by tabs)
Process-wide: Settings, UmmWorker, LibraryRegistry, thumbnail renderers
```

Names are proposals; BL0 fixes them.

- `MediaListSource` is the one new abstraction: count, id and record at a
  row, ordering, change signals. `ProjectionMediaSource` wraps today's
  projection and store. `FolderMediaSource` lists a directory. The model keeps
  [decision 0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md)'s
  retention logic for both modes.
- `LibraryRegistry` owns the known-library list and lifecycle requests
  (today's `LibraryManager` and `LibraryService`, with `close(id)`).
  `LibraryRuntime` holds one open library and is acquired and released
  through leases. Rename, move, backup, and restore suspend the runtime, tell
  its tabs, and resume; tabs refer to libraries by id, never by path.
- Staged edits belong to the runtime, so Save and Cancel act on the library.
  Every tab of that library shows the unsaved marker.
- `TileModel` is today's `MediaLibraryModel` renamed (Q7). Image URLs become
  `image://thumbnail/<modelId>/<mediaId>` so models cannot evict each other.
- Inactive tabs release decoded thumbnails and keep their view state. Each
  model retains up to 512 images by default; at the 256 px tier that is about
  128 MiB, and 512 MiB at the 512 px tier (upper bounds, assuming square
  images), so memory would grow with every open tab otherwise.
- A shared `MetadataSetupGate` replaces the library-only ExifTool gate.
- Startup keeps today's order: show the first frame, then do storage and
  watch work.

### 4.4 Library directories as distinct objects

A `LibraryProbe` answers, without opening Lore or taking the writer lock,
whether a path is a library, inside one, or neither:

| Result | Used for |
| --- | --- |
| Library (id, name, format) | Open prompt; sidebar node with its own icon; the Browser scan never recurses into it |
| Inside a library | Prompt for the owning library; Browser refuses to edit the file |
| Not a library | Ordinary folder |
| Unreadable or newer format | Visible explanation |

The probe interface lives in `pimio::core`; the Lore-aware implementation
lives in `pimio::lore`, which keeps Lore behind its boundary. It reads the
existing descriptor (`records/.pimio-library.json`, inside
`<location>/store/repository`) and adds no marker file (B7). Editing a
managed original in Browser mode would bypass Lore, so the "inside a library"
check is a safety rule, not a nicety. A library in Pictures therefore appears
as a single node under Pictures.

### 4.5 Browser mode

**Listing and identity.** `FolderMediaSource` lists each selected directory
non-recursively through `core::FileSystem`, skips symlinks, and skips library
directories and tool directories (`.lore`, `.picasaoriginals`). A tile's
key is a hash of the canonical path, size, and mtime, tagged with its own
algorithm name so it cannot be mistaken for a content fingerprint. It is
session-scoped, never persisted, never written to Lore. Thumbnails use a
global disk cache with `ThumbnailDiskCache::trim()`. No file is hashed.

**Order.** Name, file date, type, and size are known immediately. Capture
time arrives progressively through libumm's selective batch reads, and the
tiles re-sort as it does. Browser and Library must order identically, so the
ordering contract (including the ascending tie-break on descending sorts) is
stated once and tested against both the projection's SQL and the in-memory
sort.

**Watching.** A non-recursive mode for the existing adapter, with debounce,
refreshes a displayed directory in memory. Recursive watches are limited to
what is displayed, because platform watch limits are finite.

**Read-only until asked.** Browsing, thumbnailing, and metadata reads create
no file and change no timestamp in the browsed folders. This extends MT-G.1
and is tested by hashing the tree before and after.

**Opening things.**

| Input | Result |
| --- | --- |
| Folder (menu, drop, command line) | Browser tab at that folder |
| File | Browser tab at its folder, the file selected, scrolled into view, and previewed as if chosen there (B4) |
| Library directory, or a path inside one | Prompt "Open library?"; accepting focuses or opens a Library tab |
| Several items | Distinct folders become selected directories of one tab; files select within their folders |
| Non-`file:` URL, unreadable path, unsupported type | Ignored with a visible message |
| Anything dropped on a **Library** tab | Import (section 4.6), after confirmation. Dropping on a Browser tab never imports. |

**Edits.** `BrowserEditSession` mirrors `MetadataEditService` without a
durable store: stage in memory, explicit Save, libumm embedded write with
atomic replacement and readback ([decision 0007](../decisions/0007-embedded-metadata-writes.md)),
and a size-and-mtime check before writing so a file changed by another
program becomes a visible conflict. Per-file capability and the reason for
any refusal come from libumm's `propertyAccess`, as in Library mode.

### 4.6 Library mode

- **Import.** A new library opens empty and offers Import Files and Import
  Directory, by menu or drop. Import copies originals into the repository and
  commits them. [Decision 0005](../decisions/0005-managed-versus-referenced-originals.md)
  requires a capacity preflight, retaining the source until the commit
  succeeds, and visible partial work. Nothing deletes source files.
- **Commit policy.** #120 prefers committing everything on import. Batches
  (`scanBatchSize`, default 64) already commit as the scan proceeds, so a
  large import is many revisions. Whether history presents it as one entry
  is Q8.
- **Timeline.** The folder tree is replaced by year, month, and day buckets
  with counts, a jump-to-date control, and an undated bucket. Capture dates
  can have year-only or year-month precision, so bucketing must say where a
  partial date belongs.
- **Close Library** is the tab behaviour in section 4.1.
- **Remote libraries** (#117, #125) are later. Tabs refer to a library by
  id, and the registry keeps the request and response shape of
  [`LibraryService`](../library-service-api.md), so a remote entry can join
  the same list.

### 4.7 Where state lives

| State | Location | Notes |
| --- | --- | --- |
| Preferences (default tile size, sort, scroll) | `pimio.conf` | Defaults for new tabs |
| Tabs, locations, last-browsed folder, per-tab view state | `workspace.json` under application data | Carries `schemaVersion` and keeps unknown fields. No migration under the [alpha policy](../conventions.md#alpha-data-compatibility-policy). |
| Browser thumbnails | Global cache directory, size-bounded | Disposable |
| Library records, originals, history | Lore | Unchanged |
| Library projection, jobs, thumbnails | Per library id | Unchanged |
| Picasa INI and originals | The browsed folders | Only when editing, after BL8 |

### 4.8 Picasa compatibility (#118, #119)

Browser mode has no repository to hold recipes or a copy of the original.
The options for non-destructive edits there are Picasa-style INI files with
`.picasaoriginals`, a pimio sidecar, or baking edits into the file with a
backup. A pimio sidecar is not proposed: decision 0007 allows sidecars only with a
recorded necessity and the maintainer's explicit approval. INI files need the
same approval, which #118 amounts to; Q5 asks for it.

Proposed approach, to be confirmed by spike S4 against real Picasa folders:

- A pure parser and writer (no Qt GUI, `core::FileSystem` only) that
  preserves unknown sections, keys, order, and line endings, writes
  atomically, and writes only fields Picasa understands. It must treat input
  as hostile because folders arrive from anywhere. QSettings cannot be
  assumed to preserve the format, so a purpose-built parser is likely;
  record the dependency review in the decision.
- Operations map to `EditOperation`. One pimio cannot apply keeps its raw
  kind and parameters, is flagged in the UI, and is never dropped, matching
  `isFullyRecognized`.
- Phase 1 is rotate and resize; colour operations follow with their
  renderers.
- The file name is unresolved: the notes use both `picasa.ini` and
  `.picasa.ini`. S4 decides from real data.
- For import (#119), the classification table in that issue (pristine,
  unsaved, saved, saved plus pending) drives a replay of baseline, saved,
  and pending states into Lore. Legacy INI and `.picasaoriginals` are not
  stored in the repository, and source folders are never cleaned up unless the
  maintainer says so.

### 4.9 Capabilities and conversion (#121)

Three categories (View-only, Supported, Preferred) become a computed
capability, not a format list. Metadata capability comes from libumm
(`propertyAccess`), decoding from the renderers, and editing from the recipe
operations available. Pimio keeps no metadata format table
([decision 0008](../decisions/0008-libumm-metadata-engine.md)). BL7 delivers
labels and disabled controls that explain themselves. A Browser tab never
pushes conversion.

Conversion history is an open decision. The existing model leans one way:
managed originals are stored under content-derived names with a whitelisted
extension (`scanner.cpp`), and derivatives are explicit records
(`DerivativeRelationship`). Tracking the old and new files with a recorded
relationship therefore fits better than an extensionless object. The
conversion action itself needs Increment 10's export path, so it comes
after.

## 5. Increments

Requirements and acceptance criteria are in the
[implementation plan](pimio-v1-implementation.md#increment-bl0--decisions-and-spikes).

| ID | Title | Depends on | Proposed release |
| --- | --- | --- | --- |
| BL0 | Decisions and spikes | none | 1.0 |
| BL1 | Split the session; source-agnostic tile model | BL0 | 1.0 |
| BL2 | Tab host, Library tabs, menus, workspace restore | BL1 | 1.0 |
| BL3 | Library probe and library as a distinct object | BL1 | 1.0 |
| BL4 | Browser mode, read-only, with open, drop, and mode transitions | BL2, BL3 | 1.0 |
| BL5 | Browser mode metadata edits | BL4 | 1.0 |
| BL6 | Library import, timeline, commit policy | BL2, BL3 | 1.0 |
| BL7 | Capability labels | BL4, BL6 | 1.0 |
| BL8 | Picasa-compatible Browser editing (#118) | BL5, S4 | After 1.0 unless Q6 says otherwise |
| BL9 | Picasa library import (#119) | BL6, BL8 | After 1.0 |
| BL10 | Format conversion (#121) | BL7, Increment 10 | After 1.0 |

Lazy or thumbnail-first checkout from #120 is not an increment. It needs
evidence of what Lore can fetch on demand and belongs with server work.

## 6. Risks and mitigations

| Risk | Mitigation |
| --- | --- |
| BL1 rewrites the core of the app. | No behaviour change; the existing `app.*`, `browser.*`, and `studio.*` tests are the safety net; two reviewable steps. |
| Two libraries in one process may not be safe in liblore. | Spike S1 tests it before BL2 commits to the design. Fallback: one open library at a time. |
| Browser writes cannot be undone. | Q4: confirmation or a backup; do not ship silent overwrites. |
| A file changes between load and save. | Size-and-mtime check; visible conflict. |
| Bulk Browser reads starve interactive libumm calls. | Small batches and a priority lane in `src/metadata/`; measured in S2. |
| Memory grows per tab. | Inactive tabs release images; one retained-image budget across models. |
| Watch limits on large trees. | Watch only displayed directories; fall back to refresh on activation. |
| OS integration differs (drag from Explorer, Finder, Nautilus; open events; permission prompts). | Cannot be automated; Field Notes on every platform. |
| Hostile or corrupt INI and descriptors. | Fuzz and corpus tests; bounded reads; never trust ids from a probe. |
| Copied library directories share an id. | Probe reports it; the registry shows both and asks which to keep. Define in BL3. |
| Scope: Picasa work could swallow the release. | The 1.0 line is explicit; BL8 and BL9 are separately gated. |

## 7. Decisions to record

Numbers are reserved in order; write each record when it is accepted.

| Decision | Needed by |
| --- | --- |
| 0009 Modes, tabs, per-tab state, workspace state (revises 0003) | BL0 |
| 0010 Browser-mode persistence, identity, thumbnail cache, write safety | BL0 |
| 0011 Library directory probe and boundary | BL3 |
| 0012 Import and commit policy (resolves #120's commit question) | BL6 |
| 0013 Picasa-compatible persistence (amends 0007 if approved) | BL8 |
| 0014 Capability model and conversion history | BL7 / BL10 |

## 8. Build and documentation impact

None of this change touches build files. When the increments land:

- Any new Qt module (for example Qt Quick Dialogs) must be added through
  `tools/build/qt.env` and verified in CI, Release, the Linux container, and
  the Windows harness, with `python -m unittest discover -s tests/build -v`
  and the cross-context matrix in `.github/copilot-instructions.md`.
- New components need rows in [conventions](../conventions.md#layout) and CTest
  names in the `<area>.<subject>` form.
- Update [library service API](../library-service-api.md) (registry, runtime,
  `close(id)`), the [manual checklist](../manual-testing.md) (MT-BL entries,
  MT-M7.1), the [README](../../README.md) user instructions, and the
  [supported platforms](../supported-platforms.md) for drag-and-drop and
  OS-open behaviour.
- Run `tools/metrics/generate_repo_metrics.py` at the end of each increment;
  BL1 should take `library_session.cpp` under the file-size guideline.

## 9. Questions and concerns for the maintainer

Each question (Q1–Q8) names the default this plan assumes. Defaults B1–B9
need an answer only if you disagree.

### Needed before BL0 closes

1. **Q1: Do tabs change mode in place?** Assumed: no. Mode is fixed per tab.
   Open Library focuses or opens a Library tab; Close Library closes that
   library's tabs and returns to a Browser tab. Your note says "Close Library
   returns to Browser mode", which also fits a tab that morphs.
2. **Q2: How many libraries may be open at once?** Assumed: any number, in
   separate tabs, if spike S1 passes. Several tabs may show one library and
   share a runtime. Otherwise: one library at a time, with a prompt.
3. **Q3: Separate windows?** "Different views or windows" could mean tear-off
   OS windows. Assumed: not in this stream. The design keeps a `TabHost`
   per window so it can be added.
4. **Q4: Browser writes have no history.** Saving metadata overwrites the
   original, and Library mode's undo does not exist there. Assumed: a
   confirmation on the first write per session, and a backup once `.picasaoriginals`
   exists (BL8). Also: libumm's approved sidecar fallback (0007) would write
   `.xmp` files beside user files in Browser mode. Disclose before creating
   one, or treat those types as view-only?
5. **Q5: Picasa INI.** Do you approve INI files and `.picasaoriginals` as
   Browser mode's persistence, as an amendment to 0007? Assumed scope:
   edit operations only; metadata stays embedded through libumm. Should
   captions, keywords, and stars also be mirrored into the INI so Picasa
   shows them? Could you supply sample folders saved by real Picasa
   versions (for the file name and the four states in #119)?
6. **Q6: Where is the 1.0 line?** Assumed: BL0–BL7 in 1.0; Picasa editing,
   Picasa import, and conversion after. Pull BL8–BL9 in only if Picasa
   interoperability is a 1.0 promise.
7. **Q7: Module names.** The existing `pimio::browser` module is the tile view,
   which collides with "Browser mode" and with the CTest names `browser.*`.
   Assumed: rename it `pimio::tiles` in BL1 and call the folder code
   `pimio::folders`.
8. **Q8: Import semantics.** Assumed: one-shot copy; sources are never deleted
   or watched afterwards; duplicates keep today's behaviour (each gets its
   own id). Is "keep watching this folder" wanted? And is it acceptable
   that importing 5,000 files shows as roughly 80 revisions, or should
   history show one import entry (at the cost of staging everything before
   the first commit)?

### Defaults I will use unless you object

- **B1.** View state (sort, tile size, selection, scroll) is per tab, with the
  stored settings as defaults for new tabs. This revises 0003.
- **B2.** Tabs are restored at launch. A first launch with no state opens
  Pictures (or Home if absent). A path on the command line opens a new tab.
- **B3.** Selecting a folder shows that folder's own media only; several
  directories can be selected. "Include subfolders" is later.
- **B4.** Opening a file selects it, scrolls it into view, and opens the
  preview. Say if you meant only the selection.
- **B5.** Unknown extensions are hidden. Known but unsupported media shows
  with a view-only badge once BL7 lands.
- **B6.** No delete, rename, or move of files in Browser mode in this stream,
  and a "reveal in file manager" command instead.
- **B7.** The library keeps its current layout and is detected by the probe.
  A visible marker file or folder extension is a later option.
- **B8.** No single-instance forwarding yet. A second process opening a
  library that is already open gets the existing writer-lock refusal.
- **B9.** Drops on a Browser tab navigate; drops on a Library tab import after
  confirmation. A large drop never copies silently.

### Concerns

- **Same word, different meaning.** "Save" is a Lore checkpoint in Library
  mode and an overwrite in Browser mode. The labels and confirmations must
  differ.
- **First-run ExifTool.** With Pictures opening at first launch, the setup
  prompt now appears before any library exists. MT-M7.1 must be rewritten,
  and the prompt re-verified after BL4.
- **Accessibility.** The tab bar, folder tree, and drop targets need keyboard
  and screen-reader behaviour; the roadmap already tests accessibility.
- **Privacy and platform permissions.** Opening Pictures automatically
  reads personal folders; check OS permission prompts on each platform.
- **Alpha policy.** `workspace.json` and the registry format may change
  between builds without migration.

## 10. Related issues

| Issue | Relationship |
| --- | --- |
| [#123](https://github.com/dtmland/pimio/issues/123) Custom tile ordering | Needs per-tab sort state and a place to keep order: Lore in Library mode, undecided in Browser mode. `MediaListSource` should allow a custom-order provider. Not in this stream. |
| [#122](https://github.com/dtmland/pimio/issues/122) Groups of interest | Consumes capabilities (BL7) and possibly add-ons. Hook only. |
| [#124](https://github.com/dtmland/pimio/issues/124) Add-ons manager | Capabilities may later report "requires add-on". Hook only. |
| [#125](https://github.com/dtmland/pimio/issues/125) Future server | Library ids in tabs and the `LibraryService` shape keep a remote library possible. No code. |
| [#126](https://github.com/dtmland/pimio/issues/126) Timezone reconstruction | Increment 9 consumes it. Increment 9 builds on `MediaListSource` and the edit sessions, so it must work in both modes. |
| [#115](https://github.com/dtmland/pimio/issues/115) MCP | Services must not depend on tab UI; MCP addresses libraries and folders, not tabs. Hook only. |

# Browsing folders

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md). It
> details the folder side of Browser mode for
> [#117](https://github.com/dtmland/pimio/issues/117). The increment is
> [BL4](pimio-v1-implementation.md#increment-bl4--browser-mode-read-only),
> and spike S2 measures it.

Browser mode takes its shape from Picasa. Picasa references such as
"library-and-folders §10" point into the
[picasa-legacy specification](https://github.com/dtmland/picasa-legacy/tree/main/docs);
the [Picasa review](picasa-review.md#how-to-read-this-page) lists the page
each short name stands for and explains the tags V, S, I, and ?.

## 1. Summary

- **The sidebar lists folders two ways:** as a tree, or as one list in date
  order with a heading for each year. The list is Picasa's own default view.
- **The content shows the selected folders**, each under a header, and can
  include every folder below them in one continuous scroll, as Picasa's did.
- **Each folder has one menu**, the same from its header, its sidebar row,
  and the empty space of its group.
- **pimio finds folders by reading directory entries only.** It skips places
  that cannot hold the user's pictures, and never enters a library.
- **A folder index remembers what was found**, so a folder visited before
  appears and sorts at once. It is a cache: shown first, then checked.
- **Nothing is written into a folder** by browsing it.

## 2. What Picasa did

| Picasa | Reference | Tag |
| --- | --- | --- |
| The library is a set of known folders. Pictures are never moved or copied, and the first-run panel says so. | library-and-folders §1 | V |
| Each folder is Scan Always (watched), Scan Once (the default), or Remove from Picasa. A folder inherits from its parent. | library-and-folders §1, §5 | V |
| The scanner never enters folders named `thumbs`, `RECYCLER`, `Originals`, `.picasaoriginals`, or `.Picasa3Temp`, nor `windows`, `winnt`, `temp`, `Program Files`, the Internet cache, or `AppData`. It does not check the hidden attribute. | library-and-folders §5.2 | S |
| A change signal is recursive and carries no file names, so Picasa scans the folder again and compares. | library-and-folders §6; architecture §1.2 | S |
| The folder list has a **Flat Folder View**, which a fresh install starts in, and a **Tree View**. | library-window §5.5 | S |
| The flat list sorts by date, recent changes, size, or name, and can be reversed. By date it shows a label for each year. | library-window §5.3, §5.4 | S |
| A folder's date is stored: the earliest picture time when the folder was first added. | timeline §3.1 | S |
| The grid is one continuous scroll of folder sections. Each has a header and its own selection. | mouse-and-selection §5.1 | S |
| A folder header shows an icon, the title, the date, a row of actions, and a description. | library-window §6.4 | S |
| One folder menu opens from the header, the folder's row in the list, and the empty area of the grid. | context-menus §6 | V |
| The scroll control has buttons that jump to the next and previous folder. | library-window §6.3 | S |
| The capture date is read once, at the first scan, and never refreshed. | metadata-interop §5 | V |
| A folder's display name, description, and date are in the `[Picasa]` section of its `.picasa.ini`. Hide Folder writes `P2category=Hidden Folders` there. | ini §5.1; library-and-folders §9.3 | V; S |

## 3. The sidebar

### 3.1 Roots

A **root** is a folder the user opened: the start folder, or any folder
opened later. Opening a folder that is not inside a root adds it as one.

- **Roots are remembered.** They are one list for the whole application, kept
  in the workspace and restored at the next start.
- **Remove from Sidebar** removes a root. It never touches files.
- **Skip This Folder** leaves a folder inside a root out of the sidebar, with
  everything below it. The skipped folders are listed in Preferences, where
  each can be brought back. The list is kept in pimio's own data. Picasa's
  equivalent was Remove from Picasa (library-and-folders §9.4).
- A folder the user opens directly is always shown, whatever the rules in
  section 5.1 say, unless it is a library.

### 3.2 A tree, or a list by date

**View ▸ Folder List** chooses how the sidebar lists folders.

| | Tree (the default) | By Date |
| --- | --- | --- |
| Shows | Each root and the folders below it, as they are on disk | Every folder under the roots that holds media, as one flat list |
| Order | By name | By folder date, newest year first, under a heading for each year. By Name is offered too, and either can be reversed. |
| Good for | Finding a folder by where it is | Seeing a collection in time, and spotting a folder that sorts under the wrong year |

- **A folder's date** is the earliest capture time among its media, taken
  from the folder index (section 7). Until pimio has read a folder, it uses
  the earliest file date and marks the row as approximate. Picasa froze this
  date when a folder was first scanned (timeline §3.1); pimio brings it up to
  date when the folder changes.
- Folders with no dated media come first, under "No date".
- The choice belongs to the window, like the sidebar's width.

Picasa started in the flat list. pimio starts in the tree, because Browser
mode is first a view of folders where they are
([default B25](browser-and-library-modes.md#14-open-questions-and-defaults)).

### 3.3 Rows

- A row shows the folder's name and its media count. A library appears as one
  entry with its own icon
  ([library probe](browser-and-library-modes.md#65-library-probe)).
- Empty folders can be hidden in the tree.
- The full path is in the tooltip.
- **A row that will receive a drop** looks clearly different from a row under
  the pointer and from the selected row. Picasa's drop and hover colours are
  one step apart (mouse-and-selection §8.3).
- Several rows can be selected.

## 4. The content

### 4.1 What is shown

- **The selected folders.** Each selected folder is a group with a header, in
  the sidebar's order. A selected folder shows its own media.
- **Include Subfolders** (a View option, off by default, kept for each tab)
  also shows every folder below the selected ones, as consecutive groups.
  With it, selecting a root gives Picasa's continuous view of everything
  (mouse-and-selection §5.1). In the list by date, selecting every row does
  the same, in date order.
- **Groups load when they are needed.** A group's size is known from
  discovery, so the scroll range is right from the start. A folder is listed
  when its group comes near the view, and its metadata is read for the
  visible tiles first. S2 measures this on a root of 5,000 folders.
- A folder with no media has no group.

### 4.2 Folder headers

A header shows the folder's name, its media count, and the dates of its
first and last picture once they are known. It stays in view while its tiles
scroll.

- **It marks what the user should know:** that the folder is in Custom order;
  how many files are not shown because pimio cannot identify them as media
  ([default B5](browser-and-library-modes.md#14-open-questions-and-defaults));
  that the folder cannot be written to.
- **It carries the actions for the whole folder**, as Picasa's header does
  (library-window §6.4): Select All in Folder, and Save Folder to Disk when
  the folder has edited pictures.
- **One folder menu** opens from the header, from the folder's row in the
  sidebar, and from the empty space of its group, as in Picasa
  (context-menus §6). It holds:

  | Group | Commands |
  | --- | --- |
  | Selection | Select All in Folder |
  | Order | [Arrange By ▸](custom-order.md#34-arrange-by), Clear Arrangement |
  | Edits | Save Folder to Disk |
  | Folders | New Folder…, Rename Folder…, Move Folder…, Move Folder to Trash ([folder commands](browser-file-operations.md#5-folders)) |
  | Elsewhere | Reveal in File Manager, Refresh |
  | Library | Import into Library ▸, Create Library from This Folder |
  | Sidebar | Remove from Sidebar, or Skip This Folder |

### 4.3 Moving between folders

- The scroll control gains **Next Folder** and **Previous Folder**, beside
  its jumps to the start and the end. Picasa's control had the same two
  buttons (library-window §6.3). Each has a shortcut.
- While the control is dragged, a label names the folder in view.
- In the sidebar, the folder in view is marked, so the user can see where
  they are in a long scroll.

### 4.4 Order

Within a folder, tiles follow the tab's Sort By. Capture-time order arrives
once metadata has been read; until then tiles stay in file-date order with a
"sorting" indicator, and re-sort once with the selected tile kept in view.
With the folder index that wait happens only on a first visit.

**Custom** shows the folder's own arrangement
([custom order](custom-order.md)).

### 4.5 Search and filters

- **A search or a filter covers what the tab shows.** With Include Subfolders
  on a root, that is everything below the root.
- When it covers folders that are not yet listed, it runs as a background job
  with progress, and uses the folder index where the index is current.
- Results stay grouped by folder. Folders with no match have no group.
- **There is one way back:** clearing the search field, or Escape. The folder
  selection is as it was. Picasa's search is likewise a state with one exit,
  Back to View All (search-and-filtering §1).
- Two filters serve chronological work in particular: **No capture date**,
  and, with Increment 11, **No location**.

## 5. Finding folders

**Discovery** walks each root so that the sidebar can show which folders
hold media. It reads only directory entries: no metadata, no hashing, and no
`.picasa.ini`. It fills the sidebar as it goes, starts with the folders that
are expanded or selected, and can be cancelled.

### 5.1 What discovery does not enter

| Not entered | Why |
| --- | --- |
| A pimio library, and any `.lore` folder | A library is one object ([boundary](browser-and-library-modes.md#65-library-probe)). This is the boundary #117 asks for. |
| `.picasaoriginals` | It holds kept originals, not pictures to show |
| `.Picasa3Temp`, and the system's trash folders | Picasa skips its own temporary folder too (library-and-folders §5.2) |
| Hidden folders | They are rarely the user's pictures. Picasa did not check this; pimio does. |
| Symbolic links and Windows junctions | They can loop, and they can leave the root |
| The operating system's and applications' own folders, such as `Windows`, `Program Files`, and `AppData`, or `/System` and `Library` | They hold thousands of images that are not the user's. Picasa skipped the Windows ones (library-and-folders §5.2). |
| A macOS package, such as an Apple Photos library | It is one object to the user, and its inside belongs to another program |
| Folders on the user's Skip list (section 3.1) | The user said so |

A folder the user opens directly is not subject to the name rules. Only a
library keeps its boundary.

### 5.2 Originals folders

- **`.picasaoriginals`** is never shown and never counted.
- **A visible `Originals` folder** may be Picasa's or the user's own, so it is
  judged file by file when it is listed
  ([the rule](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa)).
  Picasa itself skips every folder with that name (library-and-folders §5.2).
- **For the sidebar's counts**, discovery uses names only, because it does
  not read ini files. A file in `Originals` is left out of the count when the
  parent folder holds a picture of the same name and either folder holds a
  Picasa ini. Listing then applies the full rule.

## 6. Listing a folder

Listing covers one folder, not its subfolders.

1. Read file names, sizes, and dates. Tiles appear.
2. Take what the folder index holds, if it is current.
3. Read metadata through libumm in batches, visible tiles first.
4. Sort once the capture times are in.

- **Identity** is the canonical path plus size and modification time, named
  as its own algorithm so that it can never be mistaken for a content
  fingerprint. It lasts for the session and is never written to Lore.
- **What is listed** follows the
  [capability rules](media-capabilities-and-conversion.md#2-capabilities-are-computed-for-each-file).
  Three things found in Picasa folders are not pictures and are not listed: a
  video's `.THM` companion, a collage project (`.cxf`), and a movie project
  (`.mxf` holding XML). A `.mxf` file can also be a real video, so pimio
  decides by content.

## 7. The folder index

Earlier drafts made this index optional. It is now a fixed part of Browser
mode, because the list by date needs it and because sorting a folder again
on every visit is a wait the user should have once.

| It holds | So that |
| --- | --- |
| The folders found under each root, and their media counts | The sidebar appears at once at the next start, and is checked in the background |
| For each file: name, size, modification time, capture time, kind | A folder visited before sorts at once, and has a date for the list |
| Files that could not be read, and the versions of libumm and the decoders | A broken file is not tried again on every visit, and everything is read again after an upgrade |

- **It is a hint, never the truth.** What it holds is shown first. Any file
  whose size or modification time has changed is read again at once. The rest
  are read again in the background, because a program can change a file and
  put its times back: Picasa's caption and date writes do exactly that
  (metadata-interop §3.1).
- **It is disposable.** It lives in pimio's cache folder, is limited in size,
  and is removed by Clear Caches. Nothing the user made is in it.
- **It is keyed by path.** S2 decides whether a cheap content key is worth
  computing while metadata is read, so that the index and thumbnails survive
  a renamed or moved folder. Picasa's key hashed the file size with the first
  and last 16,834 bytes of the file (pmp-tables §3.6).
- It is never written into the user's folders.

## 8. Noticing changes

- pimio watches each displayed folder and its `.picasa.ini`, without
  recursion and without jobs.
- **An event means "this folder changed".** pimio lists the folder again and
  compares names, sizes, and dates. Picasa's signal carried no file names
  either (library-and-folders §6).
- A folder is also checked when its tab becomes active, and by **Refresh**
  (F5), which lists it again and rebuilds its thumbnails. Picasa had Refresh
  Thumbnails in the folder menu (context-menus §6).
- Expanded sidebar nodes refresh when their folders change.
- **A folder that cannot be reached is unknown, not deleted.** Its tab stays,
  with an explanation, and nothing pimio holds for it is discarded: not its
  arrangement, and not its index.

## 9. What a first launch says

A first launch opens Pictures, or Home if there is none. It says once, in the
empty area and not in a dialog: pimio shows pictures where they are, never
moves or copies them, and changes nothing in a folder until the user edits.
Picasa's first-run panel made the same promise (startup-and-shutdown §5.2).

## 10. Picasa's own data about a folder

A `.picasa.ini` can hold a display name, a description, and a date for the
folder, and marks for folders and pictures the user hid in Picasa. Browser
mode reads none of this today: the maintainer's approval covers edit recipes
and stars. Whether to read more is
[question Q20](browser-and-library-modes.md#14-open-questions-and-defaults).
If it is approved:

- the header shows Picasa's name for the folder, where it differs, and its
  description, on a second line and read-only;
- a folder or picture hidden in Picasa is shown with a badge and can be
  filtered. It is not left out: a file browser that hides files makes Select
  All and Move leave them behind, and Picasa's hiding was never access
  control (library-and-folders §9.3).

## 11. Spike S2 and verification

S2 already measures discovery and listing. It gains:

- a root of 5,000 folders with Include Subfolders: time to the first tile,
  memory, and scrolling to the far end;
- the list by date: the time until every folder has a date, with and without
  the index;
- the index: its size for 100,000 files, and the time a second visit saves;
- whether a content key is worth its cost.

Automated checks:

- the skip rules of section 5.1, each with a case that is skipped and a case
  opened directly;
- an `Originals` folder with kept originals and one unmatched picture: the
  count and the listing agree;
- a file changed with its times restored is noticed by the background read;
- a folder that disappears and returns keeps its arrangement;
- browsing, with the index and every view of this page, leaves the tree
  byte-identical with the same timestamps.

## 12. Defaults

These are used unless the maintainer objects, and are listed with the others
in the [overview](browser-and-library-modes.md#14-open-questions-and-defaults).

- **B3** (changed). A selected folder shows its own media. Several folders
  can be selected. Include Subfolders is a View option, off by default.
- **B25.** The sidebar starts as a tree. The list by date is offered.
- **B26.** Discovery does not enter hidden folders, system and application
  folders, or packages, unless the user opens them directly.
- **B27.** The folder index is a fixed part of Browser mode, and is a
  disposable cache.

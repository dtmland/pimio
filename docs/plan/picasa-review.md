# What pimio takes from Picasa

> **Status: a review, not a design. Nothing here is implemented.** This page
> is part of the [Browser and Library modes design](browser-and-library-modes.md).
> It records how Picasa 3 worked, and what pimio adopts, changes, or leaves
> out. The linked design pages decide; where this page and a design page
> differ, the design page is right.

The [vision](pimio.md#vision) asks for an interface "similar in spirit to
Google Picasa", and Browser mode reuses Picasa's files. This review reads the
whole [picasa-legacy specification](https://github.com/dtmland/picasa-legacy/tree/main/docs)
against pimio's plan: 49 pages, at commit `de5857b` of 2026-12-30.

## How to read this page

**The specification is reverse-engineered.** Nothing in it is official, so it
tags every claim. This page repeats the tag of each fact it uses.

| Tag | Meaning |
| --- | --- |
| V | Verified: two sources agree, or it was measured |
| S | A single source states it |
| I | Inferred |
| ? | Unknown, or disputed |

**References** name a page and a section, for example "ini §9.1". The
[interface design](interface-design.md) writes the interface pages with a
`gui/` prefix, as in "gui/menus §2".

| Short name | Page under `docs/` | Short name | Page under `docs/` |
| --- | --- | --- | --- |
| albums | `features/albums-and-collections.md` | menus | `gui/menus.md` |
| architecture | `overview/architecture.md` | metadata-interop | `storage/metadata-interop.md` |
| backup | `features/backup.md` | mouse-and-selection | `gui/mouse-and-selection.md` |
| collage | `features/collage.md` | movie | `features/movie.md` |
| context-menus | `gui/context-menus.md` | non-destructive | `storage/non-destructive-editing.md` |
| design-tokens | `gui/design-tokens.md` | options | `gui/options-dialog.md` |
| dialogs | `gui/dialogs.md` | photo-tray | `gui/photo-tray.md` |
| editing-tools | `features/editing-tools.md` | pmp-tables | `storage/pmp-tables.md` |
| editor-layout | `gui/editor-layout.md` | print | `features/print.md` |
| effects | `features/effects.md` | profile-directory | `storage/profile-directory.md` |
| export-and-sharing | `features/export-and-sharing.md` | search-and-filtering | `features/search-and-filtering.md` |
| faces | `features/faces-and-people.md` | startup-and-shutdown | `features/startup-and-shutdown.md` |
| filters | `storage/filters-reference.md` | supported-file-types | `overview/supported-file-types.md` |
| import | `features/import.md` | tags | `features/tags-captions-and-stars.md` |
| ini | `storage/picasa-ini.md` | thumbnail-cache | `storage/thumbnail-cache.md` |
| keyboard-shortcuts | `gui/keyboard-shortcuts.md` | timeline | `features/timeline.md` |
| library-and-folders | `features/library-and-folders.md` | viewer-and-slideshow | `features/viewer-and-slideshow.md` |
| library-window | `gui/library-window.md` | web-albums | `features/web-albums.md` |

**Verdicts.** **Adopt**: pimio does the same. **Adapt**: pimio takes the idea
and changes it. **Not copied**: pimio differs on purpose. **Later**: not in
this stream, and listed so that leaving it out is a decision.

## 1. What this review changed

Each item links to the design that now carries it.

| Change | Design |
| --- | --- |
| Custom order is Browser-only and changes no metadata. Library stays chronological; Time Travel changes datetime through confirmed drags. Picasa kept its manual order in its database, so Browser arrangements in pimio's own data follow that model. | [Custom order and Time Travel](custom-order.md) |
| The sidebar can list folders by date under year headings, as Picasa's default view did, as well as in a tree. | [Browsing folders §3.2](browser-folders.md#32-a-tree-or-a-list-by-date) |
| A tab can show a folder with everything below it as one continuous scroll. | [Browsing folders §4.1](browser-folders.md#41-what-is-shown) |
| Roots are remembered and can be removed. Discovery has a written list of what it does not enter. | [Browsing folders §3.1, §5.1](browser-folders.md#31-roots) |
| The folder index is a fixed part of Browser mode, and is treated as a hint. | [Browsing folders §7](browser-folders.md#7-the-folder-index) |
| Every store of pimio's own is marked durable or disposable. Clear Caches removes only what is disposable. | [Where state lives](browser-and-library-modes.md#9-where-state-lives) |
| Only the last crop of a chain is applied, and a new crop replaces a crop that is the chain's last entry. | [Browser editing §5](picasa-browser-editing.md#crop-entries) |
| "Has edits waiting" follows Picasa's own test. `rotate(0)` is not an edit. | [Browser editing §2](picasa-browser-editing.md#what-counts-as-an-edit) |
| An active text overlay, or a chain entry Picasa itself would reject, blocks Save to Disk. | [Browser editing §5](picasa-browser-editing.md#5-mapping-to-pimios-recipe-model) |
| A picture's chain is its undo history in any session, and Undo reads "Undo Save to Disk" after a save. | [Browser editing §2](picasa-browser-editing.md#commands) |
| Save to Disk checks the format by content, refreshes the embedded thumbnail, and never invents a capture date. | [Browser editing §6](picasa-browser-editing.md#6-save-to-disk) |
| New commands: Move to New Folder, Split Folder Here, folder commands, Cut, Copy, Paste, Reveal Original, and Rename for many pictures. | [Files and folders](browser-file-operations.md) |
| Moving a picture carries the contact and album rows its section refers to, and a video's `.THM` companion. | [Files and folders §3](browser-file-operations.md#3-pictures) |
| Export a Copy has a design: size, quality, metadata, and names. | [Files and folders §6](browser-file-operations.md#6-export-a-copy) |
| The grid states what part of a tile is the handle, protects a selection that spans folders, and shows the selection's dates. | [Interface design §6](interface-design.md#6-the-grid) |
| Crop is a tool that is applied or cancelled, with Picasa's list of proportions. Leaving it asks. | [Interface design §7](interface-design.md#7-viewer-and-editor) |
| Quit never cuts a write short, and a safe start exists. | [Interface design §10](interface-design.md#10-telling-the-user-what-is-happening) |
| Statements about Picasa that went further than the specification were corrected. | [Section 19](#19-corrections-made) |
| Browser mode reads additional `.picasa.ini` data read-only. | [Q20](browser-and-library-modes.md#2-maintainer-decisions) |

## 2. Folders and scanning

| Picasa | Reference | pimio |
| --- | --- | --- |
| The library is a set of known folders. Pictures are never moved or copied, and the first-run panel says so. | library-and-folders §1 (V); startup-and-shutdown §5.2 (S) | **Adopt.** Browser mode shows folders in place, and says so on a first launch. |
| The Folder Manager gives each folder one of three states: Scan Always, Scan Once, Remove from Picasa. A folder inherits from its parent. | library-and-folders §1, §5 (V) | **Adapt.** Roots the user opens, Remove from Sidebar, and Skip This Folder. No Scan Once: such a folder goes stale without saying so. |
| The first run can search the whole computer. | startup-and-shutdown §5.2 (S) | **Not copied.** pimio opens Pictures and looks only under roots the user opened. |
| The scanner never enters `thumbs`, `RECYCLER`, `Originals`, `.picasaoriginals`, `.Picasa3Temp`, or the system's own folders. It does not check the hidden attribute. | library-and-folders §5.2 (S) | **Adapt.** The same idea for every platform, plus hidden folders, links, and packages. A visible `Originals` folder is judged file by file. |
| A change signal is recursive and carries no file names. Picasa scans again and compares. | library-and-folders §6 (S); architecture §1.2 | **Adapt.** pimio watches only displayed folders. An event means: list again and compare. |
| Nothing scans once Picasa is closed, and there is no background mode. | library-and-folders §6 (S); startup-and-shutdown §6 (S) | **Adopt.** |
| A running Picasa does not notice a change to `.picasa.ini` until the picture's own time changes. At its next folder scan it reads a newer ini again. | ini §9.2 (S, V) | **Adapt.** pimio watches the ini and reloads. It never changes a picture's time to be noticed. |
| The capture date is read once, at the first scan, and frozen. A file with none takes its modification time. | metadata-interop §5 (V) | **Not copied.** pimio reads the capture time again when a file changes, and shows "No capture date" as such. |
| Deleting the database loses the manual picture order, the Hidden Folders password, and the record of removed folders. Everything in `.picasa.ini` survives. | profile-directory §8 (S) | **Adopt the lesson.** Nothing the user made lives in a cache. |

Design: [Browsing folders](browser-folders.md).

## 3. The folder list

| Picasa | Reference | pimio |
| --- | --- | --- |
| Flat Folder View, which a fresh install starts in, and Tree View. | library-window §5.5 (S) | **Adapt.** Both. pimio starts in the tree. |
| The flat list sorts by date, recent changes, size, or name, and can be reversed. By date it shows a label for each year, newest first. | library-window §5.2–§5.4 (S) | **Adapt.** By date under year headings, or by name, either reversed. Recent changes and size: **Later**. |
| A folder's date is stored: the earliest picture time when it was first added. | timeline §3.1 (S) | **Adapt.** The earliest capture time, kept up to date. |
| Rows show an icon, the name, and a count. An option shows a small picture in place of the icon. | library-window §5.2, §5.4 (S) | **Adopt** name and count. A cover picture: **Later**. |
| Collections (Albums, People, Projects, Folders) group the rows. | library-window §5.2 (S) | **Not copied.** Albums: **Later**. |
| The row that will receive a drop is drawn one shade from the row under the pointer. | mouse-and-selection §8.3 (S) | **Not copied.** The three row states look clearly different. |
| A folder's display name, description, and date are in `[Picasa]`. Hide Folder writes `P2category=Hidden Folders`. | ini §5.1 (V); library-and-folders §9.3 (S) | **Adapt.** Show read-only folder information and badge hidden folders (Q20). |
| The Hidden Folders password is an unsalted MD5 kept only in the database. The files stay as they are. | library-and-folders §9.3 (S) | **Not copied.** |

## 4. The grid

| Picasa | Reference | pimio |
| --- | --- | --- |
| The grid is one continuous scroll of folder sections, each with a header. | mouse-and-selection §5.1 (S) | **Adapt.** The selected folders, and Include Subfolders for the continuous view. |
| A header shows an icon, the title, the date, a row of actions, and a description. | library-window §6.4 (S) | **Adapt.** Name, count, dates, and the actions for the whole folder. |
| One folder menu opens from the header, the folder's row, and the empty area. | context-menus §6 (V) | **Adopt.** |
| The picture is fitted and centred in its cell. Only the drawn picture can be clicked; the space around it starts the rubber band. | mouse-and-selection §4, §7.2 (S) | **Adopt.** |
| A drag starts on the first move, with no threshold. | mouse-and-selection §7.1 (S) | **Not copied.** The platform's drag distance. |
| A selected picture has a frame of two colours. Nothing changes under the pointer. | library-window §6.4 (S) | **Adopt** the idea: a frame that shows on any photo, and no hover effect that could pass for selection. |
| Thumbnail Caption offers None, Filename, Caption, Tags, and Resolution. | menus §5.2 (V) | **Adapt.** None, file name, date taken, description, keywords, and dimensions. The date serves chronological work. |
| Thumbnails show the picture with its edits. | thumbnail-cache §7 (V) | **Adopt.** pimio's cache key includes the edits, so a tile is never stale. |
| The scroll control jumps to the next and previous folder, and has a position mark. | library-window §6.3 (S) | **Adopt.** |
| For several selected pictures the information strip shows the count, the first and last date, and the size on disk. | library-window §9.1 (S) | **Adopt.** The status bar shows the selection's dates. |
| Badges mark a star, a video, a geotag, and more. | library-window §6.5 (S) | **Adapt.** pimio's own set. |
| A magnifier shows the picture at full size under the pointer. | library-window §7 (V) | **Later.** |

Design: [Interface design §6](interface-design.md#6-the-grid).

## 5. Selection, mouse, and keyboard

| Picasa | Reference | pimio |
| --- | --- | --- |
| A click selects, Ctrl+click changes one picture, Shift+click selects a range, a drag from empty space draws a band, a double-click opens. | mouse-and-selection §4, §6 (S) | **Adopt.** |
| A selection never spans folders. Select All means the current folder. | mouse-and-selection §5.1 (S); menus §4 (V) | **Not copied.** A selection can span folders. Select All in Folder keeps Picasa's scope as a command. |
| The tray gathers the selection and "held" pictures across folders, and the output buttons act on it. It is lost at exit. | photo-tray §1, §1.1 (S, V) | **Not copied.** No tray. **Adapt** what it protected: Restore Selection, a Selected Only filter, and a selection kept with its tab. |
| Hidden pictures are never selected. | mouse-and-selection §5.4 (S) | **Adopt** as a rule: selection and commands cover what the filters show. |
| The arrow keys stop at the end of a folder. Shift+arrow moves the anchor. The Page keys only scroll. Ctrl+A needs the grid to have the focus. | mouse-and-selection §5, §11, §12 (S) | **Not copied.** The platform's rules. |
| With nothing selected, Right selects the first picture and Left the last. | mouse-and-selection §12 (S) | **Adopt.** |
| What a right-click, a click on empty space, and a press on one of several selected pictures do is not recorded. | mouse-and-selection §4, §6 (?) | pimio defines all three in decision 0016. |
| A drop on a folder asks first, then offers to rename or skip on a name clash. | mouse-and-selection §8.3 (S) | **Adapt.** No question, because it can be undone. Rename or skip stays. |
| A drag to another program offers copy, move, and link. | mouse-and-selection §8.2 (S) | **Adapt.** Copy only. A move made by another program would leave the picture's edits and original behind. |
| Edit ▸ Select Starred. | menus §4 (V) | **Adopt**, since stars are shown. |
| Keys reach pictures only while the grid has the focus. In a text field they act on the field. | keyboard-shortcuts §1 (V) | **Adopt.** |
| A selection change is one pass and one repaint, with no file access. | mouse-and-selection §5.5 (S) | **Adopt** as a test of the selection model. |

## 6. Order

Picasa kept one hand-made order for each folder, in its database, and "Sort
By" rewrote it once. The facts and pimio's design are in
[Custom order](custom-order.md#2-what-picasa-did).
This applies to Browser Custom only. Library order is strictly chronological:
its Time Travel interaction proposes datetime edits, not Picasa-style manual
positions. That new feature is pimio's design, not a claim about Picasa.

## 7. Viewer

| Picasa | Reference | pimio |
| --- | --- | --- |
| A double-click opens the editor. Zoom and pan belong to its canvas. | editing-tools §2 (S) | **Adapt.** A viewer first; the editor is a third view. |
| Fit and 1:1 buttons, and a slider up to 400%. Zoom never goes below fit, and stops at exactly 100% on the way past. | editing-tools §10 (S, V) | **Adopt.** |
| The filmstrip has seven places, and the current picture is always in the middle. | editing-tools §2.1 (S) | **Adopt** the centred current picture. |
| The caption strip under the picture saves on Enter and on losing the focus, and discards on Escape. | tags §3.3 (V) | **Adapt.** Inspector fields, with the same keys. |
| Slideshow, the Timeline show, two pictures side by side, and Display Modes. | menus §5 (V); editing-tools §11 | **Later.** |
| A separate Picasa Photo Viewer opens files from the system. | viewer-and-slideshow §4 (S) | **Not copied.** Files from the system open in a tab. |
| A histogram, with focal length, shutter, aperture, and ISO. | editing-tools §13 (S) | **Later.** The exposure fields need libumm to map them first. |

## 8. Editor

| Picasa | Reference | pimio |
| --- | --- | --- |
| The tools are in a panel on the left, beside the picture. | editor-layout §2 (V) | **Adopt.** |
| A tool is one-click, a slider, or modal with Apply and Cancel. Escape cancels a modal tool. | editing-tools §1, §2 (S) | **Adopt.** Rotate is one-click. Crop is modal. |
| Leaving an open, changed tool asks: Apply Changes, Discard Changes, or Cancel. "Always apply" cannot be taken back. | editing-tools §2; dialogs §4.6 (S) | **Adopt** the question. The choice can be reset. |
| Crop offers Manual with the live size, the picture's own ratio, print sizes, Square, 4:3, 16:10, 16:9, 5:3, and named custom ratios. A button swaps portrait and landscape, Preview shows the result while held, and Reset removes the crop. There is no thirds grid. | editing-tools §6.1 (S) | **Adopt** the list and the three buttons. pimio adds a thirds guide. |
| Two crops in a row are one history step. Of several crops in a chain, only the last is applied. | editing-tools §6.1 (S); filters §2.4 | **Adopt.** |
| Undo and Redo are buttons that name the step. There is no menu item, and Ctrl+Z does nothing. | non-destructive §2.2 (S); menus §4 (V); keyboard-shortcuts §5 (V) | **Adapt.** The named steps stay. pimio adds the menu items and the shortcuts. |
| The chain is the undo list, so a step can be undone in a later session. | non-destructive §2.2 (S) | **Adopt.** |
| Straighten, Redeye, Retouch, Text, three one-click fixes, Fill Light, Tuning, and 36 effects. | editing-tools §6, §7; effects §3 | **Later.** Each is kept, and shown once pimio can render it. |
| Retouch and Red-eye rewrite the file when applied, and their undo cannot be redone. | non-destructive §4 (V) | **Not copied.** |
| Batch Edit rotates and applies one-click fixes to the whole selection. | menus §7.1 (S) | **Adapt.** Rotate acts on the whole selection. |
| Copy All Effects and Paste All Effects. | menus §4 (V) | **Later.** |

Design: [Interface design §7](interface-design.md#7-viewer-and-editor).

## 9. Edits on disk

| Picasa | Reference | pimio |
| --- | --- | --- |
| Apply writes the edit into `.picasa.ini` at once. The file is not touched, and other programs see it unedited. | non-destructive §1, §2.1 (V) | **Adopt.** |
| Keeping every line as it is, and changing only the lines edited, reproduces all 859 files of the corpus. | ini §11 | **Adopt.** |
| Picasa rewrites a section from its database and drops a key it does not know. | ini §9.1 (S) | **Not copied.** pimio keeps every key and section. |
| The chain reader is strict. An unknown name, the wrong case, or the wrong number of values rejects that entry and everything after it. | filters §2.2 (V) | **Adopt** for display: pimio stops where Picasa would. It keeps the text. |
| The order is flip, then rotate, then the chain. | non-destructive §2.3 (I) | **Adopt**, and check in spike S4. |
| The crop is stored twice: `crop64` in the chain and the `crop=` key. Which one Picasa renders from is not settled. | filters §2.4 (?) | **Adopt** writing both. A section whose two crops disagree is not fully recognized. |
| Picasa's own test for "modified": active text, a chain that is not empty, a valid crop, a flip, or a rotation other than zero. `rotate(0)` stays in the file after rotating back. | non-destructive §3.4 (S); ini §6.2 (V) | **Adopt** as the one definition. |
| `backuphash` is a time stamp, not a hash of the file. It is stamped again when an edit, a caption, or a keyword changes. | ini §6.3 (V) | **Adopt**, for metadata writes too. |
| `.picasa.ini` is hidden. `rect64` values are written without leading zeros. An empty value removes the line. | ini §2, §4, §11 | **Adopt.** |
| The text overlay is two keys outside the chain, and Save writes it into the picture. | non-destructive §2.2, §3.2 (V) | Kept. An active overlay blocks Save to Disk until pimio can render it. |
| Video trim points are chain entries that carry a value where others carry a flag. Their unit is probably 100 ns. | ini §6.4 (S) | Kept as text. Not rendered until the unit is confirmed. |

Design: [Picasa-compatible editing](picasa-browser-editing.md).

## 10. Saving, originals, and undo

| Picasa | Reference | pimio |
| --- | --- | --- |
| Save asks once, keeps the original with its time, writes a JPEG under the same name, and moves the edit keys to the originals folder's ini. | non-destructive §3.1, §3.2 (V) | **Adapt.** The same steps, journalled, with metadata carried by libumm. |
| Save always writes JPEG data, and warns that other formats will be saved as JPEG. Picasa 3.9 has no other encoder. | non-destructive §3.1, §3.2 (S) | **Not copied.** pimio saves each file in its own format. |
| The saver sets the EXIF modification date to the time of saving, removes the orientation and the colour profile, and rebuilds the embedded thumbnail. | metadata-interop §3.3 (V) | **Adapt.** pimio resets the orientation and refreshes the thumbnail. It keeps the colour profile. |
| The saver fills a missing capture date from the file's modification time. | metadata-interop §3.3 (V) | **Not copied.** pimio never invents a capture date. Increment 9 should treat such a date in a file Picasa saved as uncertain. |
| Edited pictures are saved at quality 85 by default. | non-destructive §3.4 (S) | **Adapt.** pimio's default is not lower. Decision 0013 sets it. |
| A lossless quarter turn exists in the e-mail path. Whether Save uses it for a picture that was only rotated is unknown. | non-destructive §3.4; metadata-interop §6.3 (S, ?) | pimio decides its own lossless path in BL6b. |
| Undo Save is the Undo button after a save. It asks nothing, restores the bytes and the time, and leaves an empty originals ini behind. | non-destructive §5.1 (V) | **Adapt.** The same place. pimio returns the folder exactly, and leaves nothing behind. |
| Revert is offered only when an original is kept. Its dialog has Revert, Undo Save, and a "revert anyway" button, and has wording for a file that changed. | non-destructive §5.2; dialogs §4.2 (S) | **Adopt**, with a warning for a file changed since the save. |
| Undo All Edits asks, then removes the chain. Whether it removes the rotation and the crop key is unknown. | non-destructive §5.3 (V, ?) | **Adapt.** pimio removes them, and records the choice. |
| Locate ▸ Original on Disk appears for one picture that has a kept original. | context-menus §3.2 (V) | **Adopt** as Reveal Original. |
| Save a Copy writes `<name>-001.jpg` and changes nothing else. | non-destructive §8 (S) | **Adopt** the name pattern for copies. |

Design: [Save to Disk](picasa-browser-editing.md#6-save-to-disk).

## 11. Files

| Picasa | Reference | pimio |
| --- | --- | --- |
| A move inside Picasa carries the picture's section, its original, and a video's `.THM` companion. The empty folder stays. | non-destructive §7 (S); ini §9.3 (S) | **Adopt.** pimio also carries the contact and album rows the section names. |
| Rename (F2) is one dialog for one or many files, with options to add the date and the pixel size. A clash gets `-001`. | dialogs §6.1 (S) | **Adapt.** Many files get one name and a number, in the order shown, with every new name previewed. |
| Move to New Folder, and Split Folder Here: "pictures from here on go to a new folder". | menus §3 (S); context-menus §3 (V) | **Adopt.** |
| Folder ▸ Move and Delete exist. What they do to the ini and the originals is unknown. | menus §6 (V); library-and-folders §9.5 (?) | **Adapt.** A folder moves as one unit, so everything inside goes with it. |
| Delete from Disk asks, then uses the Recycle Bin. Where there is none it says "(This cannot be undone.)". | dialogs §4.3 (S) | **Adapt.** No question where there is a trash. Where there is none, Picasa's plain wording, with the safe button as the default. |
| Cut, Copy, and Paste act on files. | menus §4 (V) | **Adopt.** |
| A file replaced by another program keeps its edits, which then apply to the new picture. | non-destructive §7 (S) | pimio says so on the picture when it saw the change. |
| Show Duplicate Files filters the grid to files with the same content. It deletes nothing. | menus §8.2 (V); search-and-filtering §7 (S) | **Later.** |

Design: [Files and folders in Browser mode](browser-file-operations.md).

## 12. Captions, keywords, stars, dates, places, and people

| Picasa | Reference | pimio |
| --- | --- | --- |
| A star is one level, `star=yes`, toggled with F4. It is never written into the file. | tags §2 (V); metadata-interop §1 (V) | **Adapt.** Shown read-only, apart from the file's rating. |
| A caption on a JPEG is written into the original file (IPTC), and usually has no line in the ini. On other files it exists only in the ini. | metadata-interop §1, §3.2 (V) | **Adapt.** pimio writes the description through libumm and keeps the original first. INI-only captions are shown separately, read-only (Q20). |
| A keyword on a JPEG probably goes into the file as well. | metadata-interop §1 (S) | **Adapt.** File keywords through libumm; INI-only keywords separately, read-only (Q20). |
| Caption and date writes put the file's times back afterwards. | metadata-interop §3.1 (V) | Path, size, and time are therefore only a hint for pimio's index. |
| Adjust Date and Time shifts every date by one amount, or sets them all to one time. On a file that is not a JPEG it changes only the file's creation time. | dialogs §6.1 (S); metadata-interop §5 (V) | **Adapt.** Increment 9 writes the capture time through libumm, and adds a mode that writes an order. |
| A geotag is one pair of numbers in the ini. Picasa writes it into a file only when it saves or exports a JPEG. | metadata-interop §3.3 (S) | **Adapt.** File location writes go through libumm (Increment 11); an INI-only geotag is shown separately, read-only (Q20). |
| Faces are rectangles in the ini, with names in `[Contacts2]`. | faces §6.3 (V) | Kept, and carried when a picture moves. Showing them: **Later**. |
| Picture ▸ Hide writes `hidden=yes`, and View ▸ Hidden Pictures shows such pictures again. | menus §5, §7 (V) | **Adapt.** Badge and allow filtering, without hiding pictures by default (Q20). |
| Album membership is `albums=` with `[.album:…]` sections. | ini §5.4 (V) | Kept. Albums: **Later**. |
| Tagging more than 30 items asks first. Ten Quick Tag buttons. | dialogs §4.4 (S); tags §4 | **Later.** |

## 13. File types

| Picasa | Reference | pimio |
| --- | --- | --- |
| Switches decide which types are shown. PNG, GIF, and TGA are off by default. | supported-file-types §1 (S) | **Not copied.** Capabilities are computed. A PNG that pimio edits may therefore not show in Picasa. |
| Files are found by extension and typed by content. | supported-file-types §2.3 (S) | **Adopt.** Save to Disk checks the content, not the name. |
| RAW files are never rewritten. | metadata-interop §1 (S) | **Adopt.** |
| Video depends on decoders installed on the computer. | supported-file-types §1, §5 (S) | **Not copied.** What pimio itself ships decides what is [Preferred](media-capabilities-and-conversion.md#8-preferred-formats-and-conversion-targets). |

## 14. Thumbnails and caches

| Picasa | Reference | pimio |
| --- | --- | --- |
| Four sizes are kept: 72, 144, 288, and 640 pixels. The two small ones are made for every picture, the large ones when needed, and one stands in for another. | thumbnail-cache §2, §6 (V) | **Adapt.** pimio's sizes are 128, 256, and 512. Another size stands in, scaled, while the right one loads. |
| A stamp of the path, the time, and the size tells when a thumbnail is stale. | thumbnail-cache §5.1 (V) | **Adapt.** S2 decides on a key that survives a moved folder. |
| The stores only grow, and can hold a thumbnail older than the current edits. | thumbnail-cache §4, §7 (V) | **Not copied.** A size limit, and the edits in the key. |
| The hand-made order lived in a file that looked like a search cache. | profile-directory §5.4 (S) | **Not copied.** |

## 15. Menus, shortcuts, dialogs, and options

| Picasa | Reference | pimio |
| --- | --- | --- |
| Eight menus: File, Edit, View, Folder or Album, Picture, Create, Tools, Help. | menus §2.1 (V) | **Adapt.** The same shape without Create; Folder or Library. |
| A context menu leaves out what cannot apply, greys what does not apply now, and marks the default in bold. | context-menus §1 (S) | **Adopt.** |
| Ctrl+R and Ctrl+Shift+R rotate. Ctrl+Enter reveals the file. F2 renames. Ctrl+S saves. Alt+Enter shows properties. F11 is full screen. | keyboard-shortcuts §2–§4 (V, S) | **Adopt.** |
| Ctrl+Tab and Ctrl+Shift+Tab change tab, and Ctrl+W closes one. | keyboard-shortcuts §4.4 (S) | **Adopt.** |
| Ctrl+I inverts the selection, Ctrl+D clears it, and Ctrl+T opens Tags. | menus §4, §5 (V) | **Not copied** where the platform says otherwise: Ctrl+I is Information and Ctrl+T is New Tab. |
| Most "Don't ask again" boxes cannot be taken back. Options has switches for the two delete questions. | dialogs §4.1; options §4.1 (S) | **Not copied.** Preferences can bring every question back. |
| Options is a dialog that applies on OK. | options §1 (S) | **Not copied.** Settings take effect at once. |
| Tooltips appear after 600 ms, and can be switched off. | library-window §10 (S) | **Adapt.** Tooltips cannot be switched off, because they carry the reason a command is unavailable. |

## 16. Search and filters

| Picasa | Reference | pimio |
| --- | --- | --- |
| Search is a state of the window with one way out, Back to View All. It covers every folder. | search-and-filtering §1 (S) | **Adopt** the single way back. A Browser tab searches what it shows. |
| The filter buttons combine: all of them must hold. | search-and-filtering §3 | **Adopt.** |
| "Filter by date range" is a slider of age. | search-and-filtering §4 (S) | **Adapt.** A range from one date to another. |
| Which fields the search box reads is unknown. | search-and-filtering §9 (?) | pimio states its own. |

## 17. Import, export, and other outputs

| Picasa | Reference | pimio |
| --- | --- | --- |
| Import copies from a camera or card into folders, optionally one for each day, and can delete from the card. | import §5.2, §6 (S, I) | **Not copied.** pimio's import copies into a library and never changes its source. One folder for each day: **Later**. |
| Exclude Duplicates is on by default, and compares content, not names. | import §7 (V, S) | **Adapt.** Duplicates are skipped and listed, and edits are compared too ([B15](browser-and-library-modes.md#14-open-questions-and-defaults)). |
| Export to Folder sets the longer side from a list of sizes, never enlarges, offers named qualities, and copies an unedited JPEG byte for byte. | export-and-sharing §2 (S, V) | **Adopt** as Export a Copy. |
| Exporting to a folder that exists deletes what was in it, and every exported file gets the time of the export. | export-and-sharing §2.3 (S) | **Not copied.** |
| "Add numbers to file names to preserve order". | export-and-sharing §2.3 (S) | **Adopt.** |
| E-mail, print, web pages, collage, movie, poster, and uploads. | menus §3, §8.1 (V) | **Later**, or not at all ([not planned](interface-design.md#19-not-planned-yet)). |
| Picasa leaves its own files among the pictures: collage projects (`.cxf`), movie projects (`.mxf` holding XML), and poster tiles in the source folder. | collage §7; movie §4; print §8 (S) | Project files are not listed as pictures. Their outputs are ordinary pictures. |
| The backup keeps a stamp for each backup set in the picture's ini section. | backup §4 (S) | Kept, and carried with the section. |
| Web album ids are ini keys whose names contain the account name. | web-albums §3.1 (S) | Kept byte for byte. |

## 18. Starting, quitting, and staying sound

| Picasa | Reference | pimio |
| --- | --- | --- |
| Escape steps back one level and never quits. Exit asks nothing unless work is pending. | startup-and-shutdown §7 (S) | **Adopt.** |
| Worker threads are killed at exit, so a write can be cut short. The remedy for a damaged database is to delete it. | startup-and-shutdown §7.4 (S); architecture §4.3 (I) | **Not copied.** pimio finishes the step in hand, journals the rest, writes its own data atomically, and has a safe start. |
| The window, its size, and the last view are restored. | startup-and-shutdown §2 (S) | **Adopt.** |
| The interface is drawn in software by Picasa's own toolkit. The shipped program uses neither OpenGL nor Direct3D. | architecture §1.1 (V) | Qt Quick. What made Picasa feel quick is what pimio copies: small thumbnails made early, selection that costs nothing, and folders loaded when opened. |

## 19. Corrections made

The earlier design pages cited the specification with the right section
numbers throughout. These statements went further than the cited text, and
are now corrected.

| Page | Earlier statement | The specification |
| --- | --- | --- |
| [Browser editing](picasa-browser-editing.md) §2, §7 | Picasa "keeps no backup" for caption and date writes | Whether a backup is made "is not stated" (tags §6.2) |
| §4 | "52 of the 181" visible `Originals` folders have an ini | 181 counts both names: 54 `.picasaoriginals` and 127 `Originals`. 52 of those have an ini (non-destructive §3.3). |
| §5 | The geometry order, given as fact | Inferred (non-destructive §2.3) |
| §5 | The catalogue marks the tokens that resize, "filters §4" | The list is the `resize` flag in filters §2.5. `tilt` and `crop64` change geometry without it. |
| §6 | "Picasa re-encodes on Save", under rotate-only JPEGs | True of edited pictures. For a rotation alone it is unknown (non-destructive §3.4). |
| §6 | `photo.png` "ends up holding a JPEG" | The warning and "replaces the file under the same name" are stated. The outcome was measured for JPEG sources only. |
| §7 | Caption, keywords, geotag, and faces are "never inside the image file" | Never in a file: star, edits, the hide flag, and albums. A JPEG's caption is in the file. Geotags and faces are written when Picasa rewrites a JPEG (metadata-interop §1, §3.3). |
| §9 | Picasa does not notice an ini change until the picture's time changes | That is a *running* Picasa. At its next scan it reads a newer ini (ini §9.2). |
| §1 | Folders stay usable in "Picasa 3.x" | The forms pimio writes are attested for 3.9. |
| [Picasa import](picasa-library-import.md) §12 | Use the chain's crop when the two disagree | The one measurement points to the `crop=` key (filters §2.4). pimio now treats a disagreement as not recognized. |
| [Interface design](interface-design.md) §4.2, §5.1, §6.1, §6.3 | Picasa used light greys "for the same reason"; it had no tabs; the tray existed "because" a selection could not span folders; captions offered a date; a position mark is "added" | The greys are there and no reason is given. Picasa had a tab bar for collage and movie projects. The tray's stated role is a gathering place. Captions had no date. The scroll control already had a mark. |
| §10 | Picasa cannot bring a suppressed question back | True for most. Options has switches for the two delete questions (options §4.1). |

The overview's note on #123 was right that `.picasa.ini` holds no order. It
is now completed: the specification does say where the order was.

## 20. Unknowns that pimio depends on

Spike S4 and Field Notes check these where a Picasa 3.9 installation exists.

| Unknown | Reference | pimio until it is known |
| --- | --- | --- |
| Whether `rotate=` turns the picture as stored, or after its EXIF orientation is applied | metadata-interop §6.2 (?) | Follow the specification's inference in one place in the code. Test with orientations 3, 6, and 8. |
| The frame of a crop on a picture that is also rotated or flipped | non-destructive §2.3 (I) | A fixture from Picasa is a gate before BL5's authoring ships. |
| Whether the chain's crop or the `crop=` key is rendered | filters §2.4 (?) | Write both. Treat a disagreement as not recognized. |
| Whether a key pimio removes comes back when Picasa next writes the section from its database | ini §9.1, §9.2 | Tell users to close Picasa first. Check after Save to Disk and Undo All Edits. |
| Whether Picasa offers Revert for an original that pimio kept | non-destructive §5.2 (S) | Do not promise it until a Field Note confirms it. |
| How Revert differs from Undo Save | non-destructive §5.2 (?) | pimio defines both. |
| What Rename and Delete do to a section and an original | non-destructive §7 (?) | Rename both with the picture. Leave both on delete. |
| Whether a JPEG caption written through libumm shows as Picasa's caption | metadata-interop §2.2, §2.5 | Check both directions. If libumm does not keep the IPTC caption in step, record a request. |
| The unit of video trim points | ini §6.4 (S) | Keep the text. |
| How the drag looked when rearranging | mouse-and-selection §8.3 (?) | Build from #123. |

## 21. Where the specification disagrees with itself

These matter when a design cites it.

- **Revert.** One page says Revert deletes the edit keys (architecture §1.7).
  Another says the chain moves back, and calls the difference from Undo Save
  unknown (non-destructive §5.2). pimio's Revert is its own definition.
- **Manual order.** The ini page lists where the order is kept as an open
  question (ini §14). Two other pages answer it (albums §4.1,
  pmp-tables §5.6).
- **The basis of `backuphash`.** "Now" in one page (ini §6.3, V), the file's
  last-write time in another (backup §4, S). pimio stamps straight after the
  write, so both give the same value.
- **When Red-eye and Retouch reach the file.** At Apply, measured for
  Retouch (non-destructive §4), or "baked at Save" (filters §4.1).

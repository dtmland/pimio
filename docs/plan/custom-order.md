# Custom order

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md) and
> covers [#123](https://github.com/dtmland/pimio/issues/123). It is delivered
> in steps of BL1a, UX2, BL4, BL7b, and Increment 9
> ([section 9](#9-delivery)).

Picasa references such as "albums §4.1" point into the
[picasa-legacy specification](https://github.com/dtmland/picasa-legacy/tree/main/docs).
The [Picasa review](picasa-review.md#how-to-read-this-page) lists the page
each short name stands for, and explains the confidence tags V, S, I, and ?.

## 1. Summary

- **Custom is a choice in Sort By**, beside Date taken, File name, File date,
  File type, and File size. In Custom, the user drags a tile, or the whole
  selection, to where it belongs, and sees where it will land (#123).
- **One arrangement for each folder** in Browser mode, and **for each day** in
  a library. Every tab and window that shows it shows the same order.
- **Choosing another sort does not lose it.** Returning to Custom brings the
  arrangement back. In Picasa, sorting overwrote it.
- **The arrangement belongs to pimio, not to the folder.** Browser mode keeps
  it in pimio's own data, as Picasa kept its own. A library keeps it in the
  library, and saves it like any other change.
- **Apply Order makes it last.** Writing the order into capture times, or into
  file names, makes it visible to every program. This is the chronological
  workflow #123 describes for scans that have neither dates nor useful names.

## 2. What Picasa did

#123 notes that Picasa kept a manual order across restarts without changing
its Sort By setting, and that where it stored the order was not known. The
specification answers both.

| Picasa | Reference | Tag |
| --- | --- | --- |
| Every folder and album has one stored order: a list. The grid shows that list as it is. | albums §4.1, §4.3 | S |
| Dragging pictures inside the thumbnail area moves them to the drop position in the list. | albums §4.2 | S |
| **Sort Folder By ▸ Date, Name, Size, Reverse order** rearranges the list once. It is a command, not a mode: "after it runs the new order is the stored order". | albums §4.3; context-menus §6 | S; V for the menu |
| No sort mode is stored anywhere. This is why #123 saw no setting change: pictures had no Sort By setting. | albums §4.1 | S |
| The list is kept in Picasa's own database (`db3\wordhash.dat`), keyed by catalogue row numbers. It is not in `.picasa.ini`, and it does not travel with the folder. | pmp-tables §5.6; ini §5.4, §8 | V |
| Deleting or rebuilding the database loses the order. | profile-directory §8 | S |
| Picasa drops a key it does not know the next time it rewrites a picture's ini section. | ini §9.1, §9.2 | S |
| The drag image, an insertion mark, and thumbnails moving aside are **not described**. The drop inside the grid is "not described in the sources", and "drag image/cursor" is an open question. | mouse-and-selection §8.3; photo-tray, open question 5 | ? |
| Export can "Add numbers to file names to preserve order". | export-and-sharing §2.3 | S |
| Adjust Date and Time shifts every date by one amount, or sets them all to one time. It has no way to write an order. | dialogs §6.1 | S |

So the feedback #123 remembers (a translucent thumbnail, neighbours making
room) rests on that description alone. Where a Picasa 3.9 installation
exists, a Field Note records it before UX2 builds the interaction.

**What pimio takes, and what it changes.** pimio keeps Picasa's model of one
arrangement per folder, held outside the folder. It makes Custom a visible
mode, as #123 asks, so that sorting by date no longer destroys an hour of
arranging. And it adds what Picasa lacked: a way to turn the arrangement into
dates.

## 3. The model

### 3.1 A sort choice

Sort By offers Date taken, File name, File date, File type, File size, and
**Custom**. The first five can be ascending or descending. Custom has no
direction; reversing an arrangement is a command (section 3.4).

Like every sort choice, Custom belongs to the tab
([default B1](browser-and-library-modes.md#14-open-questions-and-defaults)).
The arrangement it shows does not: it belongs to the folder or the day.

Pictures can be arranged by hand only in Custom. In any other sort the order
is decided by the sort, and pimio does not change the sort by itself
(section 4.3).

### 3.2 One arrangement for each container

| Mode | Container | Why |
| --- | --- | --- |
| Browser | A folder | It is the unit Picasa arranged, and the unit a scanner fills. |
| Library | A day of the timeline. Undated items, and each group of items dated only to a year or a month, form containers of their own. | A library is chronological. Across days the timeline's order stands, and moving a picture to another day is a change of date (section 6.1). |

Two tabs that show the same folder, or the same day, show the same
arrangement, in any window.

### 3.3 How an arrangement starts and changes

- **It starts with the first move.** Looking at a folder in Custom creates
  nothing. When the user first moves a picture, the arrangement is created
  from the order then shown, with that move applied. Nothing else changes
  place.
- **Whatever is not arranged is shown in the tab's last sorted order.** That
  covers a whole folder with no arrangement, and files that appeared after
  the folder was arranged. Those new files follow the arranged ones, after a
  thin divider labelled "Not arranged", until the user moves them.
- **Files that are gone drop out.** A file deleted or moved away leaves the
  arrangement.
- **pimio's own operations keep a picture's place.** Rename keeps it. Move to
  Folder takes the picture out of the source arrangement; in the destination
  it lands where it was dropped, or among the files not arranged.
- **Clear Arrangement** removes a container's arrangement, and it shows in
  sorted order again.

### 3.4 Arrange By

**Arrange By ▸ Date Taken, File Name, File Date, File Size**, and
**Reverse**, rewrite a container's arrangement once. They are Picasa's Sort
Folder By (albums §4.3), kept as commands: a quick way to start from date
order and then correct a few pictures by hand. They are in the folder's
header menu and the Folder menu, are available in Custom, and are each one
undo step.

## 4. Rearranging

### 4.1 With the pointer

- **The picture is the handle.** A press on the drawn picture, followed by a
  move past the platform's drag distance, starts a drag. A press in the gap
  between tiles starts the rubber band
  ([grid rules](interface-design.md#62-selection-mouse-and-keyboard)).
- **What moves.** The tile under the pointer. If it is part of the selection,
  the whole selection moves as one unit and keeps its own order.
- **What the user sees** (#123):
  - a translucent image of the dragged tile follows the pointer, with a count
    when several are moving;
  - the tiles at the pointer move apart to open a gap, and a marker in the
    gap shows exactly where the drop will land;
  - the dragged tiles are dimmed where they were;
  - the view scrolls when the pointer nears its top or bottom edge.

  With reduced motion, the tiles stay still and only the marker shows.
  The marker is the requirement and the moving tiles are the aim: #123 asks
  for the spirit of Picasa's feedback, not its exact animation.
- **Drop** puts the pictures in the gap. **Escape**, or a drop outside any
  target, cancels, and every tile returns to its place.
- **Nothing in the folder is touched.** A move changes only the arrangement.

### 4.2 The target decides

One drag can mean several things. The place where it ends decides which.

| Dropped on | Result |
| --- | --- |
| The same folder's group, in Custom | The pictures move to the gap |
| Another folder's group in the grid | The pictures move to that folder ([file operations](browser-file-operations.md#3-pictures)), landing at the gap if that folder is shown in Custom |
| A folder in the sidebar | Move on the same volume, copy across volumes |
| A Library tab | Import, after confirmation |
| Another program | Copy, in the order shown |
| Another day, in a Library tab | Not a rearrangement: a change of date, which Increment 9 owns. It asks first and shows what will be written. |

A selection can span folders. Only pictures of the container where the drag
ends are rearranged; the others are treated as a move to that folder.

### 4.3 In a sorted view

Outside Custom, no gap opens inside the grid. A drop there shows a short
message, "These pictures are sorted by date taken. To arrange them by hand,
switch to Custom", with one action, **Switch to Custom**. pimio never
switches by itself: #123 asks that users choose the mode explicitly.

### 4.4 With the keyboard

Everything the pointer can do needs a keyboard equivalent
([accessibility](interface-design.md#12-accessibility)). **Picture ▸ Arrange**
holds Move Earlier, Move Later, Move to Start, and Move to End. They act on
the selection, in Custom only, and decision 0016 chooses their shortcuts. A
screen reader hears the result, for example "Moved to position 5 of 48".

### 4.5 Undo

Each move, each Arrange By command, and Clear Arrangement is one undo step,
named in the Edit menu ("Undo Move in Order"). In a library, a rearrangement
is an unsaved change like any other until Save.

## 5. Where the arrangement is kept

### 5.1 Browser mode: in pimio's own data

For each arranged folder, pimio stores the folder's path and its file names
in order, in its application data folder.

- **It is the user's work, not a cache.** Clear Caches leaves it alone. It is
  written atomically, like the workspace
  ([where state lives](browser-and-library-modes.md#9-where-state-lives)).
- **Nothing is written into the folder.** This keeps the rule that Browser
  mode adds no files or keys of its own to the user's folders.
- **Why not `.picasa.ini`?** Three reasons.
  1. Picasa has no key for an order. Its own order was in its database
     (pmp-tables §5.6).
  2. Picasa would delete a key it does not know the next time it rewrote the
     section (ini §9.1).
  3. pimio writes only Picasa's own keys, in Picasa's own form
     ([#118](picasa-browser-editing.md#2-the-model)).
- **It does not travel with the folder.** If the folder is renamed or moved
  outside pimio, or opened on another computer, the arrangement is not found.
  The folder then shows in sorted order, and nothing else is lost. Picasa had
  the same limit. pimio says so the first time a folder is arranged, and
  points to Apply Order (section 6).
- **pimio's own Rename Folder and Move Folder carry it**, because pimio knows
  the new path.
- **Arrangements whose folder is gone are kept**, since a missing folder may
  be on a drive that is not connected. Preferences can list and remove them.

### 5.2 Library mode: in the library

An arrangement in a library is organization data, so it is durable and
belongs to the library, not only to the index.

- A rearrangement is an unsaved change. **Save** commits it as one history
  entry, "Arranged 14 items".
- Each arranged item carries its place within its day in its record. Decision
  0012 settles the form. The aim is that moving a few pictures rewrites only
  their records, at the measured cost of a record-only checkpoint
  ([storage costs](library-storage-and-history.md#3-what-storage-costs)).
- Sorting stays in the projection, as
  [decision 0003](../decisions/0003-settings-and-view-controls.md) requires:
  Custom orders by day, then place, then the tab's last sorted order.
- An item whose date changes leaves its day's arrangement and arrives in the
  new day not arranged.
- The arrangement travels with the library: through a move, a backup and
  restore, and promotion.

## 6. Making the order last

An arrangement is pimio's. To make an order part of the pictures, so that it
shows in any program and survives a moved folder, pimio writes it into
something every program reads.

### 6.1 Apply Order to Capture Times

#123 describes the workflow: arrange scans that have neither dates nor useful
names, then encode the order as timestamps so that date sorting works later.
This is Increment 9's "ordered redistribution", and it works from the
arrangement. Picasa had nothing like it (section 2).

#123 calls the technique "an idea, not a defined algorithm". Increment 9
defines it. This design sets what it must do:

- **After it runs, Date taken order equals the arrangement.**
- **It changes as little as possible.** Pictures whose capture times already
  agree with the order keep them and act as fixed points. A picture between
  two fixed points gets a time between them. A run with no fixed point before
  or after it needs a start time and a spacing from the user.
- **It follows libumm's rules** for capture time: its shift helpers, its
  partial precision, and its rule never to invent a UTC offset
  ([Increment 9](pimio-v1-implementation.md#increment-9--timestamp-repair-and-organization-workflows)).
  A date known only to the year is not widened silently.
- **It shows before it writes:** every old and new time, the number of files
  it will change, and the space this needs. In Browser mode the first write
  to a file keeps its original
  ([Q9](picasa-browser-editing.md#7-metadata-edits-in-browser-mode)).
- **It can be undone:** in Browser mode with Undo during the session and
  with Revert afterwards; in a library before Save, and through the item's
  history afterwards.
- **It works on a folder, a day, or a selection**, in either mode.

Afterwards pimio offers to switch the tab to Date taken and clear the
arrangement, which is no longer needed.

In a Library tab, dragging a picture to another day is the same kind of
change for one picture: a new date. Increment 9 delivers it with the same
preview and confirmation.

### 6.2 Number the file names

Names are the other thing every program sorts by.

- **Rename** for several pictures gives them one name and a number, in the
  order shown ([renaming several pictures](browser-file-operations.md#4-renaming-several-pictures)).
- [**Export a Copy**](browser-file-operations.md#6-export-a-copy) can add
  numbers to file names to preserve the order shown, as Picasa's export does
  (export-and-sharing §2.3).

## 7. What follows the order shown

Whatever the sort, these all use the order on screen: the arrow keys,
stepping in the viewer and its filmstrip, a Shift+click range, the file list
handed to another program by a drag, Rename's numbers, Export's numbers, and
**Split Folder Here**, which moves a picture and everything after it into a
new folder. Custom therefore lets the user decide where a folder is split.

## 8. The tile layer

BL1a writes down one ordering contract for both sources
([tiles](browser-and-library-modes.md#62-tiles)). Custom joins it:

- a source says whether it can be arranged, and takes "move these items
  before that one";
- the folder source applies the arrangement in memory, and the projection
  source orders by the stored place in SQL;
- both are tested against the same cases, including items not arranged,
  items removed, and a selection moved as a unit.

A tab's stored sort state gains Custom, and remembers the last sorted order
for the items that are not arranged.

## 9. Delivery

| Step | Delivers |
| --- | --- |
| BL1a | Custom in the ordering contract; sources that can be arranged; the same tests for both |
| BL2 | A tab's sort state includes Custom and is restored |
| UX2 | The interaction: the drag, the gap and marker, edge scrolling, Escape, the message in sorted views, the Arrange commands, and their announcements, tested against a source that can be arranged |
| BL4 | Browser mode: the arrangement store in pimio's data, Custom in Browser tabs, Arrange By, Clear Arrangement, and the first-use note |
| BL6c | Rename, Move, and the folder commands keep arrangements in step; Rename numbers in the order shown; Split Folder Here |
| BL7b | Library mode: Custom within a day, stored in the library and saved as a history entry |
| Increment 9 | Apply Order to Capture Times, and dragging to another day, in both modes |

## 10. Verification

- **Contract:** the folder source and the projection source give the same
  order for the same arrangement, with items not arranged, removed, and
  added.
- **Durability:** a Browser arrangement survives a restart and Clear Caches.
  A library arrangement survives Save, reopen, a backup and restore, and a
  move.
- **Sharing:** two tabs on one folder show a move made in either. Switching
  to Date taken and back to Custom restores the arrangement exactly.
- **Untouched folder:** arranging in Browser mode leaves the folder's tree
  byte-identical, with the same timestamps.
- **Unit moves:** a selection moved as a unit keeps its own order, including
  a selection that spans folders.
- **Sorted views:** a drop inside the grid in a sorted view changes nothing
  and offers Switch to Custom.
- **Keyboard:** the Arrange commands reach every position, and each move is
  announced.
- **Apply Order (Increment 9):** afterwards Date taken order equals the
  arrangement; pictures that already agreed are unchanged; undo restores
  every time.
- **Field Notes:** the feel of the drag on each platform, and, where Picasa
  3.9 exists, a comparison with its drag.

## 11. Defaults and unknowns

These defaults are used unless the maintainer objects. They are listed with
the others in the
[overview](browser-and-library-modes.md#14-open-questions-and-defaults).

- **B22.** Browser mode keeps an arrangement in pimio's own data, not in the
  folder. It is durable, but it does not travel with the folder.
- **B23.** In a library, Custom arranges pictures within a day. Moving a
  picture to another day is a change of date.
- **B24.** An arrangement starts with the first move and is seeded from the
  order shown. Files not arranged follow, in the tab's last sorted order.

| Unknown | pimio's answer |
| --- | --- |
| How Picasa's drag looked (section 2) | Build from #123's description; record a Field Note where Picasa 3.9 exists |
| Where Picasa put new files in a manual order, and what its "default order" was (albums §4.3) | pimio's own rule: after the arranged ones (section 3.3) |
| The algorithm that writes an order into dates (#123) | Increment 9 defines it within section 6.1 |

# Files and folders in Browser mode

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md). It
> covers the file commands of [#118](https://github.com/dtmland/pimio/issues/118)
> and continues [Picasa-compatible editing](picasa-browser-editing.md). The
> increments are
> [BL6c](pimio-v1-implementation.md#increment-bl6--browser-writes-metadata-save-to-disk-and-file-operations)
> for the commands and BL5 for Export a Copy.

Picasa references such as "non-destructive §7" point into the
[picasa-legacy specification](https://github.com/dtmland/picasa-legacy/tree/main/docs).
The [Picasa review](picasa-review.md#how-to-read-this-page) lists the page
each short name stands for.

## 1. Summary

- **A picture is more than its file.** Its edits are in the folder's
  `.picasa.ini` under its name, and its original is in the originals folder
  under the same name. A file manager moves the file and leaves both behind.
- **pimio's own commands carry all of it:** the section, the original, the
  people and albums the section names, a video's companion file, and the
  picture's place in a hand-made order.
- **A folder moves as one unit**, so everything inside it goes along.
- **Every command can be undone, or is journalled, or both.** None leaves a
  folder half-changed.
- **Export a Copy** writes new files and changes nothing in the folder.

## 2. What Picasa did

| Picasa | Reference | Tag |
| --- | --- | --- |
| A move inside Picasa writes the picture's section into the destination's ini, removes it from the source, and takes the original and a video's `.THM` companion along. The empty folder stays. | non-destructive §7; ini §9.3 | S |
| What Rename and Delete from Disk do to the section and the original is not documented. | non-destructive §7 | ? |
| File ▸ Move to New Folder moves the selected pictures into a new folder. Split Folder Here sends "pictures from here on" to a new folder. | menus §3; context-menus §3 | S; V |
| Rename (F2) is one dialog for one file or many. Several files get the same name; a clash gets `-001`. | dialogs §6.1 | S |
| Cut, Copy, and Paste act on files. | menus §4 | V |
| Folder ▸ Move and Delete exist. Their effect on the ini and the originals is unknown. | menus §6; library-and-folders §9.5 | V; ? |
| Delete from Disk asks, then uses the Recycle Bin. | dialogs §4.3 | S |
| Locate ▸ Original on Disk shows the kept original of one saved picture. | context-menus §3.2 | V |
| A section can refer to rows defined elsewhere in the same ini: people in `[Contacts2]`, albums in `[.album:…]`. | faces §6.3; ini §5.4 | V |
| Export to Folder sets a size and a quality, and can number the file names. Exporting into an existing folder deletes what was there. | export-and-sharing §2 | S |

## 3. Pictures

| Command | The picture | Its `.picasa.ini` section | Its kept original | Undone by |
| --- | --- | --- | --- | --- |
| Move to Trash | Goes to the system trash | Stays | Stays | Restoring it from the trash: the section and original still match by name |
| Rename | Renamed | Renamed in the folder's ini | Renamed, with its section in the originals ini | Undo |
| Move to Folder | Moved | Moved to the destination's ini, which is created if needed | Moved to the destination's originals folder, with its section | Undo |
| Copy to Folder | Copied | Copied | Copied | Deleting the copy |
| Move to New Folder… | As Move to Folder, into a folder pimio creates under a name the user gives | As Move | As Move | Undo, which also removes the new folder if it is empty |
| Split Folder Here… | The picture, and every picture after it in the order shown, move to a new folder | As Move | As Move | Undo, as one step |
| Cut, Copy, Paste | Paste after Cut is Move to Folder. Paste after Copy is Copy to Folder. | As those | As those | As those |

Move to New Folder and Split Folder Here are Picasa's (menus §3;
context-menus §3). Each turns part of a long folder into its own folder in
one step. Split follows the order on screen, so in
[Custom order](custom-order.md#7-what-follows-the-order-shown) the user
decides where the folder divides. The command says how many pictures will
move before it runs.

- **Picasa moves the section and the original** when a picture is moved inside
  Picasa, and the specification advises other tools to treat the file and its
  section as one unit (non-destructive §7). pimio follows that for move and
  rename.
- **What a section refers to goes with it.** A section can name people and
  albums that are defined elsewhere in the same ini. On a move or a copy to
  another folder, pimio copies those definitions to the destination ini if
  they are missing there: the `[Contacts2]` and `[Contacts]` rows for the ids
  in `faces=`, and the `[.album:…]` sections named in `albums=`. Without the
  row, Picasa shows such a face as an unknown person (faces §6.3). pimio
  never removes a definition from the source, where other pictures may use
  it.
- **A video's `.THM` companion goes with it.** Cameras write a small picture
  beside some videos, under the same name. Picasa moves it with its video
  (non-destructive §7). pimio does the same on move and rename, and does not
  list it as a picture.
- **A picture's place in a hand-made order is kept**
  ([custom order](custom-order.md#33-how-an-arrangement-starts-and-changes)).
- **Delete is deliberately gentler than Picasa is expected to be.** The
  specification expects Picasa to remove the section and the original with the
  file, but could not confirm it. pimio leaves both, so that restoring the
  picture from the trash restores its edits as well.
- **Leftovers are harmless.** A section or an original whose picture is gone is
  left alone, as it is when a file is deleted outside pimio.
- **Order.** The destination's data is written first and the picture moves
  last. Each move and rename is journalled
  ([invariants](picasa-browser-editing.md#3-invariants)), with its source,
  destination, and file hashes, so an interrupted one is finished or undone
  exactly. A move across volumes copies, verifies, and only then removes the
  source.
- **Refused, with a reason:** anything inside a library directory; a name that
  already exists at the destination (pimio offers to rename or skip); a
  location pimio cannot write to; a picture whose name the ini cannot carry
  ([the ini engine](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa)).
- **Where the system has no trash**, pimio asks before deleting for good. It
  uses Picasa's plain form: the number of files, "This cannot be undone", a
  button that says what it does, and the safe button as the default
  (dialogs §4.3).
- **Sidecars** that libumm wrote move with their file.
- **Dragging** a picture onto a folder in the sidebar moves it on the same
  volume and copies it across volumes, as file managers do. A drag to another
  program copies only: a move made by another program would leave the
  section and the original behind.

## 4. Renaming several pictures

Rename is one dialog for one picture or many, as Picasa's is (dialogs §6.1).

- For one picture, the name is filled in and selected.
- For several, the user gives one name, and pimio adds a number in the order
  shown: `Holiday-001.jpg`, `Holiday-002.jpg`. The number has as many digits
  as the count needs.
- **Every new name is shown before anything is renamed.**
- The whole rename is one undo step, and each file carries its section and
  its original, as above.

Picasa gives several files the same name and numbers only those that clash.
Numbering every file, in the order on screen, is what makes Rename a way to
[keep an order](custom-order.md#62-number-the-file-names).

## 5. Folders

A folder holds its own `.picasa.ini` and `.picasaoriginals`, so a folder that
moves as one unit takes everything with it. What Picasa's folder commands do
to those files is unknown (library-and-folders §9.5); moving the unit makes
the question moot.

| Command | What happens |
| --- | --- |
| New Folder… | An empty folder inside the selected one |
| Rename Folder… | The folder is renamed on disk |
| Move Folder… | The folder moves with everything in it. Across volumes pimio copies, verifies, and only then removes the source. |
| Move Folder to Trash | The whole folder goes to the system trash, after a question that names the folder and counts its files |

- pimio brings what it keeps by path into line: open tabs, the folder's
  [arrangement](custom-order.md#51-browser-mode-in-pimios-own-data), the
  folder index, and the sidebar.
- Each is journalled and can be undone, except that a folder in the trash is
  restored from the trash.
- **Refused, with a reason:** a library, or a folder that holds an open
  library; a folder in which a job is writing; a name that exists; a location
  pimio cannot write to.

## 6. Export a Copy

**"Resize" in #118.** Picasa's chain has no resize edit; size is an option of
its Export Picture to Folder (export-and-sharing §2). Browser mode offers it
as **Export a Copy…**, which writes new files and does not change
`.picasa.ini`, as Picasa's Save a Copy does not (non-destructive §8).

| Choice | pimio | Picasa (export-and-sharing §2) |
| --- | --- | --- |
| Size | The original size, or a length for the longer side, from a short list or typed. Never enlarged. | The same, with stops from 320 to 1600 |
| Quality | As the source, or a named level, or a number | Automatic, Normal (85), Maximum, Minimum, Custom |
| Edits | Applied, where pimio renders them all. Otherwise the copy is refused for that picture, with the reason. | Applied |
| An unchanged picture | Copied byte for byte when nothing would change | The same, for an unedited JPEG |
| Format | The source's own, where pimio can write it. Otherwise the user chooses one that it can, and the dialog says the format will change. | JPEG; there is no choice of format (non-destructive §8) |
| Metadata | Carried through libumm into a copy that had to be encoded again, once [U19](libumm-upstream-requests.md#request-status) is delivered. Until then such a copy carries none, and the dialog says so before it runs. The colour profile is kept. A capture time is never changed or invented. | Rebuilt; the profile is dropped, and a missing capture date is filled from the file's time (metadata-interop §3.3) |
| Names | The source's name. A clash gets `-001`, as Picasa's Save a Copy does. Optionally a number in front, to preserve the order shown. | "Add numbers to file names to preserve order" |
| Destination | A folder the user chooses. What is already there is never deleted. | Exporting into an existing folder deletes its contents |
| Videos | Copied whole | First frame, or the whole movie |
| `.picasa.ini` | None is written | The specification's pages disagree |

The numbers in front of names are one of the two ways to make a
[custom order](custom-order.md#6-making-the-order-last) last.

**Metadata waits for libumm.** Today's export writes pixels only. Under
[decision 0008](../decisions/0008-libumm-metadata-engine.md) pimio does not
copy metadata itself, so an encoded copy gains its metadata when U19 arrives,
which is also what [Save to Disk](picasa-browser-editing.md#6-save-to-disk)
waits for. A copy that needs no encoding is the source byte for byte, and so
has everything from the start.

## 7. Verification

`editing.browser_file_operations` (BL6c):

- after a rename or a move, the picture shows the same edits, and Revert
  still restores its kept original;
- a move to another folder carries the contact and album definitions its
  section names, and leaves the source's definitions in place;
- a video's `.THM` companion follows a move and a rename;
- a picture restored from the trash shows its edits again;
- Split Folder Here moves exactly the pictures from the chosen one to the
  end of the order shown, and Undo brings them all back;
- renaming several pictures numbers them in the order shown, and nothing is
  renamed if any new name would clash;
- a folder moved or renamed keeps its edits, its originals, its arrangement,
  and its open tabs;
- stopping at each step of a move or rename, including a move across
  volumes, ends in a completed or undone operation after the next start,
  never a lost picture;
- name collisions, read-only destinations, library directories, and names
  the ini cannot carry are refused.

Export a Copy (BL5): the folder is byte-identical afterwards; a copy of an
unchanged picture is byte-identical to its source; the colour profile
survives; an existing destination loses nothing. With U19 (BL6b): an encoded
copy keeps its capture time and the rest of its metadata.

## 8. Unknowns

| Unknown | pimio's answer |
| --- | --- |
| What Picasa does to a section and an original on rename and delete (non-destructive §7) | On rename, rename both with the picture. On delete, leave both in place. |
| Whether an album's definition must exist in every folder that holds one of its pictures (ini §5.4) | Copy the definition to the destination if it is missing; never remove one |
| What Picasa's folder Move and Delete do (library-and-folders §9.5) | Move the folder as one unit |
| The order in which Picasa numbers renamed files (dialogs §6.1) | pimio numbers in the order shown, and previews every name |

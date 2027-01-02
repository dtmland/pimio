# Picasa-compatible editing in Browser mode

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md) and
> covers [#118](https://github.com/dtmland/pimio/issues/118). The increments
> are [BL5 and BL6](pimio-v1-implementation.md#increment-bl5--picasa-edit-files-and-non-destructive-edits).
> The editor's controls are in the [interface design](interface-design.md#7-viewer-and-editor).

The file formats are specified in the picasa-legacy project:
[`.picasa.ini`](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/picasa-ini.md),
[edit, Save, Undo Save, Revert](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/non-destructive-editing.md),
[filter chains](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/filters-reference.md),
and [metadata inside image files](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/metadata-interop.md).
Those pages are the reference for formats; this page decides what pimio does
with them and does not restate them. Section numbers below (for example
"ini §11") point into them. Other pages of the specification are cited by the
short names that the [Picasa review](picasa-review.md#how-to-read-this-page)
lists. The review also gives the tag (verified, single source, inferred, or
unknown) of each fact used here, and what pimio takes from Picasa as a whole.

## 1. Direction and approval

The maintainer decided on 2026-12-31 that Browser mode supports undo "using a
method similar to Picasa" (Q4) and pointed to the `.picasa.ini` specification
(Q5). This design therefore uses Picasa's own mechanism, the per-folder
`.picasa.ini` file plus a `.picasaoriginals` folder, as Browser mode's only
edit persistence. It adds no pimio-specific files. Folders edited by pimio
should stay usable in Picasa 3.9, the version the specification describes.
Older versions may not understand the forms it writes.

[Decision 0007](../decisions/0007-embedded-metadata-writes.md) requires the
maintainer's explicit approval before pimio writes files beside user media.
The maintainer confirmed (Q13) that the Q4 and Q5 answers are that approval,
limited to `.picasa.ini` and `.picasaoriginals`. Decision 0013 will quote all
three answers.

## 2. The model

Picasa has no "saved" flag. A picture's state follows from what exists on disk
(non-destructive §1):

| State | Picture file | `.picasaoriginals/<name>` | Folder `.picasa.ini` section | Originals `.picasa.ini` section |
| --- | --- | --- | --- | --- |
| Unedited | original | none | none, or metadata keys only | none |
| Edited, not saved | original, untouched | none | edit keys (`filters`, `crop`, `rotate`, …) and `backuphash` | none |
| Saved | new JPEG with edits baked in | the original bytes and mtime | `backuphash` (plus unrelated keys) | the previous edit keys, `moddate`, `width`, `height` |
| Retouch or Red-eye applied in Picasa | new JPEG, written when the tool was applied | the original bytes | the marker (`retouch=1;` or `redeye=1;`) and `backuphash` | the same marker, `moddate`, `width`, `height` |
| Bytes changed by a metadata write (pimio addition, Q9) | original with new embedded metadata | the original bytes and mtime | unchanged edit keys | `moddate`, `width`, `height`, no edit keys |

pimio reads the fourth state and never creates it: it authors neither tool
(non-destructive §4).

Picasa writes caption and date edits into a JPEG in place
(metadata-interop §1, §3.1). The specification records no backup for those
writes. The last row is pimio's extension, approved in
Q9: the first write that changes a photo's bytes keeps the original first, so
**Revert to Original** can undo metadata changes too. Only files the user asks
to change get a backup, and only immediately before the write.

### What counts as an edit

A picture has **edits waiting** when Picasa's own test says it is modified
(non-destructive §3.4): its chain holds an entry, it has a valid crop, a
flip, a rotation other than zero, or an active text overlay. pimio uses that
test, with one change: the markers `redeye`, `retouch`, and `picnik` stand
for pixels already in the file, so a chain that holds only markers has
nothing waiting.

Three things look like edits and are not:

- `rotate=rotate(0)`. Picasa leaves it behind when a picture is rotated back,
  and it is the most common rotate value in the specification's corpus: 1,735
  of 2,426 (ini §6.2);
- an empty `flipped=`;
- a text overlay that is switched off (`textactive=0`).

The pencil badge, Save to Disk, and the
[states of Picasa import](picasa-library-import.md#3-classifying-each-picture)
all use this one test.

### Commands

| pimio command | Picasa equivalent | Picture file | `.picasa.ini` files | Asks first? |
| --- | --- | --- | --- | --- |
| Apply an edit (rotate, crop) | Apply, Rotate | untouched | Main section: `rotate=`, or a chain entry plus the `crop=` mirror ([crop entries](#crop-entries)). `backuphash` re-stamped. | no |
| Undo / Redo | editor Undo / Redo | untouched | Moves the last chain entry between `filters` and `redo`. A quarter-turn rotation is not part of Picasa's chain; pimio undoes it in-session only. | no |
| Undo All Edits | Picture ▸ Undo All Edits | untouched | Removes `filters`, `redo`, `crop`, `rotate`, and `flipped`. Keeps `text` and all metadata keys. Picasa's handling of the geometry keys is unknown (non-destructive §5.3), so this choice is recorded in decision 0013. | yes: the edits may be years old, and pimio's undo lasts only while the tab is open |
| Save to Disk | File ▸ Save | backed up, then replaced by the rendered JPEG | Edit keys move to the originals section; the main section keeps `backuphash`. | yes, "A backup of this file will be made", with "Don't ask again" |
| Undo Save (until the tab closes) | Undo Save | returned exactly to its state before the Save | Returned to their state before the Save | no |
| Revert to Original (at any time) | File ▸ Revert | the kept original's bytes and mtime restored; the backup removed | Every edit since the original moves back into the main section as unsaved edits; the originals section is removed. | yes, and it says so if the saved file has changed since pimio saved it |
| Edit metadata | caption setter, Adjust Date and Time | written in place through libumm | `backuphash` re-stamped where the section has one (section 7) | once per folder, with the space the kept originals need; "Don't ask again" is offered |

**Undo is the picture's own history.** In Picasa the chain is the undo list:
the editor's Undo button names the last entry ("Undo Crop"), and the entry
can be undone in any later session (non-destructive §2.2). pimio keeps that.

- In the editor, Undo and Redo act on the picture's chain, whoever wrote the
  entry and whenever. The button and the Edit menu name the step.
- Elsewhere, Undo steps back through what was done in the tab during this
  session. Undoing an edit there is the same move of a chain entry.
- Right after a Save to Disk, Undo reads **Undo Save to Disk**, as Picasa's
  button reads Undo Save (non-destructive §5.1). It is also in the picture's
  menu until the tab closes.
- Picasa has no Undo menu item and no Ctrl+Z (menus §4). pimio has both.

Revert is pimio's own definition. The specification gives two readings of
Picasa's: that the edits move back, and that they are deleted
([review §21](picasa-review.md#21-where-the-specification-disagrees-with-itself)).
pimio moves them back, so nothing is lost.

Library mode keeps its own word, **Save**, for a Lore checkpoint. Browser mode
uses Picasa's **Save to Disk** so the two never look alike.

**Save to Disk for many pictures.** The command also applies to a selection,
and to every edited picture in a folder from the folder's header. The
specification infers that Picasa has the same batch save (non-destructive
§3.1). One confirmation covers the batch
and shows the space the backups need. Before the job starts, pimio counts
what it will leave out and why: pictures that are not JPEGs, pictures with
edits it cannot render, and pictures with an active text overlay. Picasa
offers Skip for the first group (non-destructive §3.1). The work runs as a job
with progress and Cancel, and a picture that fails is reported without
stopping the rest.

#118 asks that pimio write only what Picasa understands. It does: pimio writes
Picasa's own keys in Picasa's own form, and adds no keys of its own.

## 3. Invariants

- Browser mode writes nothing until the user applies an edit, edits metadata,
  or saves. Browsing, thumbnails, and metadata reads leave a folder unchanged.
- It writes only the folder's `.picasa.ini`, its `.picasaoriginals` folder (the
  backup file and that folder's `.picasa.ini`), and the photo being edited. The
  one exception is libumm's approved `.xmp` sidecar for types with no embedded
  writer (decision 0007). pimio asks once per folder before creating one.
- Every write is atomic (a temporary file in the same folder, then a rename) and
  flushed before pimio reports success. Edited photos are read back.
- **One queue per folder.** All of pimio's writes to a folder, to its
  `.picasa.ini`, its originals folder, and its pictures, go through one queue
  shared by every tab and window. Two tabs can therefore never interleave a
  read and a write of the same file.
- Before each write, pimio re-reads the target. A changed `.picasa.ini` is parsed
  again, and only pimio's own change is applied to it. A changed photo is a visible
  conflict.
- **A kept original is never overwritten or deleted**, except by the commands
  that exist to restore it (Undo Save and Revert).
- **Operations with several steps are journalled.** Save to Disk, Undo Save,
  Revert, and moving or renaming a picture each record their steps, paths, and
  file hashes in a journal in pimio's own data folder, never in the user's
  folders. After a crash, pimio finishes or undoes the operation from the
  journal. It never guesses from what it finds in a folder.
- **Quitting never cuts a write short.** pimio finishes the step in hand and
  leaves the rest of a job to its journal, which offers the job again at the
  next start. Picasa killed its worker threads at exit
  (startup-and-shutdown §7.4).
- pimio never edits a file inside a library directory, never deletes unknown
  keys or sections, and never changes a photo's mtime just to make Picasa notice an edit.
- A folder pimio cannot write to, such as a read-only disc or a share without
  permission, is browsed normally. Edit commands are unavailable there and say
  why.

## 4. The INI engine (`pimio::picasa`)

A new module that links only Qt Core and `pimio::core`, reaches files through
`core::FileSystem`, and knows nothing about libumm, Lore, or QML.

- **Line model.** Follow the round-trip writing algorithm (ini §11): keep each
  physical line with its own line ending. Change only the lines being edited;
  preserve the BOM, encoding, key order, section order, duplicates, junk lines,
  and final-newline state. Match section names case-insensitively and write
  into the first of any duplicates. The spec reports that this model
  reproduces all 859 files of its corpus byte for byte.
- **Names.** Read `.picasa.ini`, then the legacy `Picasa.ini` (ini §2). Write to
  whichever file was read; create `.picasa.ini` only when neither exists.
- **Encoding.** UTF-8, with or without a BOM. A file that is not valid UTF-8 is
  read with a fallback but treated as read-only: pimio refuses to edit it rather
  than re-encode it (ini §3).
- **Typed values.** `rect64` with the 65535 divisor, read with left-padding to
  16 digits and written without padding, as Picasa writes it (ini §11);
  `rotate(N)`; `flipped(N)`; the `backuphash` time-stamp formula (ini §6.3);
  and `moddate` as little-endian FILETIME hex (ini §6.2). Never write
  `[encoding]`.
- **Chains are kept as text.** A chain is read with Picasa's strict rules
  (section 5) and its text is never rewritten as a whole. Two video entries
  carry a value where every other entry carries the flag `1`
  (`moviestart=<hex>;`, ini §6.4), so the reader does not assume one form.
- **A key that appears twice.** A section should hold a key once. Where it
  holds one twice, the last is the one read (ini §10.2). pimio changes the
  line that is read, then reads the section back to confirm that its edit
  took effect.
- **Names the file cannot carry.** A section is named after its file, and
  names are matched without regard to case. pimio therefore does not edit a
  picture when another file in the folder differs from it only by case, or
  when the picture's whole name is that of a reserved section, such as
  `Picasa` or `Contacts2`. It says why.
- **Small rules of form** (ini §11). A section that loses its last key keeps
  its header. A new section goes after the last picture's section and before
  any `[.album:…]` block. An originals ini of 0 bytes, which Picasa leaves
  behind after Undo Save, is valid.
- **Originals folder.** Look up `.picasaoriginals`, then `Originals`, and create
  `.picasaoriginals` when neither exists (non-destructive §3.3).
  - Everything in a `.picasaoriginals` folder is a kept original.
  - A visible folder named `Originals` may be Picasa's or the user's own, and
    most originals folders have no ini: 52 of the 181 in the specification's
    corpus have one, counting both names (non-destructive §3.3). It is
    therefore judged **file by file**. A file in it is a kept
    original when the folder has a Picasa ini describing it, or when the parent
    folder has a Picasa ini and a picture of the same name.
  - Kept originals are not shown as pictures. Any other file in an `Originals`
    folder is an ordinary picture and is shown, so one unmatched file never
    changes how the rest are treated.
- **Stars.** `star=yes` marks a starred picture; any other value or no key
  means not starred (ini §6.1). pimio reads stars itself, because `.picasa.ini`
  is pimio's own domain and not libumm's (maintainer decision Q10). Stars are
  read-only in this stream.
- **Hidden attribute.** On Windows, preserve the attribute on `.picasa.ini`,
  and set it on a new `.picasa.ini` and a new `.picasaoriginals` (ini §2). Qt
  has no API for this, so it needs a small platform adapter.

## 5. Mapping to pimio's recipe model

The rendering engine is shared: `core::EditRecipe` and
`editing::ImageRecipeRenderer`. Library mode keeps recipes in Lore records, and
Browser mode keeps them in `.picasa.ini`. A Picasa section is translated into an
`EditRecipe` in Picasa's geometry order: flip, then rotate, then the chain.
The specification infers this order (non-destructive §2.3). The source is
decoded with its EXIF orientation applied,
as pimio's renderer already does; the spec infers that Picasa does the same
(metadata-interop §6.2). Whether `rotate=` then turns the oriented picture or
the stored one was not measured. Spike S4 checks both inferences, and the
frame of a crop on a rotated picture, against a real Picasa before BL5's
authoring ships.

| Picasa | pimio operation | Rendered | Authored by pimio |
| --- | --- | --- | --- |
| `rotate=rotate(N)` | `Rotate`, 90·N degrees clockwise | yes | BL5 |
| `crop64=1,<rect64>` in the chain, with the `crop=rect64(…)` mirror | `Crop` with a normalized rectangle (a new parameter form; today's `Crop` is in pixels). Only the chain's last `crop64` is applied. | yes | BL5. pimio always writes both keys, kept equal (non-destructive §6). |
| `flipped=flipped(N)` | `Orientation` 2, 4, or 3 (mirror horizontally, vertically, or both) | yes | later |
| `tilt` and colour, tone, and effect tokens | unrecognized; kept raw | no | later, one renderer at a time |
| `redeye`, `retouch` | markers only; the pixels are already in the file | not applicable | no |
| `text=` and `textactive=` | kept raw | no | later |
| `moviestart`, `movieend` | `Trim` (Increment 10), once the time unit (believed to be 100 ns) is verified | no | later |

### Crop entries

A chain can hold several crops: 38 of the 763 cropped chains in the
specification's corpus do (filters §2.4).

- **Only the last `crop64` is applied.** Earlier ones are history. They are
  not applied one after another.
- **Applying a crop** rewrites the chain's last entry if that entry is a
  `crop64`, and keeps the redo list. Otherwise it adds a new `crop64` at the
  end and clears the redo list. Two crops in a row are therefore one step.
- **Undoing a crop** shows the crop before it, if the chain holds one.
- **The `crop=` key always equals the chain's last `crop64`**, after every
  apply, undo, and redo. It is removed when no crop is left.
- **A section whose `crop=` key is missing, or differs from the last
  `crop64`, is not fully recognized.** Which of the two Picasa renders from is
  not settled, and the one measurement points to the key (filters §2.4).

### Partially understood chains

pimio renders a chain in full when it recognizes every operation. If it does
not, it applies only the operations it recognizes, provided every skipped one
is a colour or tone token that keeps the geometry unchanged. The tokens that
change the picture's size carry the `resize` flag (filters §2.5), and `tilt`
and `crop64` change geometry too. Otherwise it shows the file unedited. In
both cases a badge says "Some Picasa edits are not shown". Save to Disk stays
disabled until the section is fully recognized, matching the existing rule
that a recipe must not be flattened while it has operations pimio does not
know (`EditRecipe::isFullyRecognized`).

Two more things keep a section from being fully recognized:

- **An entry Picasa itself would reject.** Picasa's reader is strict. An
  unknown name, a name in the wrong case, or the wrong number of values
  rejects that entry and everything after it (filters §2.2). pimio stops
  where Picasa would, so both programs show the same picture, and it keeps
  the text of the whole chain.
- **An active text overlay.** Picasa's Save writes the overlay into the
  picture (non-destructive §3.2). pimio cannot draw it yet, so a save would
  lose it.

**This is the usual case for a picture edited in Picasa.** In the
specification's corpus the first entry of a chain is `enhance` (I'm Feeling
Lucky) in 45% of chains and `autolight` (Auto Contrast) in 36%
(filters §2.3). Until pimio renders those two, most Picasa-edited pictures
show their rotation and crop, carry the badge, and cannot be saved to disk
from pimio. Nothing is lost: the chain is kept, and Picasa still renders it.

### Which Picasa edits to render next

BL5 renders rotation and crop. Later renderers come one at a time, in an
order set by how often a token occurs in the specification's corpus
(filters §4.8) and how completely its arithmetic is specified.

| Token | Uses | How well specified | Order |
| --- | --- | --- | --- |
| `fill` (Fill Light) | 1,089 | A complete formula, checked against exports (editing-tools §6.7) | First |
| `tilt` (Straighten) | 102 | Angle, direction, scale, and resampling are verified (editing-tools §6.2). It is also what a Straighten tool of pimio's own would write. | Second |
| `autolight` (Auto Contrast) | 2,612 | The rule is verified; its sampling is loosely described (editing-tools §6.4) | Third, with reference renders |
| `bw`, `sepia`, `sat`, `Invert` | 110 or fewer each | Simple and specified (effects §4) | With the above |
| `enhance` (I'm Feeling Lucky) | 3,045 | "A little extra mid-tone lift" is not quantified | Not until measured |
| `autocolor`, `finetune2`, `Vignette`, `warm` | 54 to 561 | Partly specified | Later |

Each token has two levels. A token pimio renders closely enough to *show* is
not necessarily one it may *write into the file*. Save to Disk needs every
entry at the second level, so an approximate auto-fix is never baked in.

### Resize

**"Resize" in #118.** Picasa's chain has no resize edit; size is an option of
its Export Picture to Folder (export-and-sharing §2). Browser mode offers it
as [Export a Copy](browser-file-operations.md#6-export-a-copy), which writes
new files and does not change `.picasa.ini`.

## 6. Save to Disk

The steps are ordered so that a crash leaves either the picture as it was or
the new file with its original kept, never a missing photo. Each step is
recorded in the journal (section 3).

1. **Check.** The source is a JPEG by its content, whatever its name (Q11;
   other formats follow, see below). Picasa types files by content too, and
   one catalogue it examined holds 33 `.png` files that are JPEGs
   (supported-file-types §2.3).
   The section is fully recognized, the photo is unchanged since it was
   loaded, there is space for a backup and a temporary output, and libumm can
   transfer the metadata (U19).
2. **Find the originals folder** (section 4), and whether an original is
   already kept for this picture. A same-named file there that nothing
   identifies as this picture's original is a collision: pimio refuses and
   explains. Picasa's own rule for this case is unknown.
3. **Keep the original, once.** If none is kept, copy the picture into the
   originals folder, keeping its mtime, then flush and verify the copy. If one
   is already kept, leave it exactly as it is.
4. **Write the originals section** atomically: the edit keys being saved,
   `moddate`, `width`, `height`, and `textactive`. The width and height are
   the kept original's. If the section already
   holds edits from an earlier save, it is rewritten to describe everything
   applied since the original, as one equivalent flip, rotation, and crop in
   Picasa's order.
5. **Render** the recipe to a temporary file in the same folder (see "Saving
   again" for which file is rendered). Transfer the current file's EXIF, IPTC,
   and XMP through libumm (U19), and keep its colour profile. Reset
   orientation in EXIF and XMP, record the new pixel size, and replace or
   remove the embedded thumbnail, so that no program shows the picture as it
   was before the edit. Add nothing the source did not have: in particular, no
   capture date. Flush.
6. **Replace** the photo atomically with the temporary file.
7. **Update the main section:** remove the edit keys and re-stamp `backuphash`.
8. **Read back:** decode the new file and compare its canonical metadata
   through libumm.

**Where pimio's saved file differs from Picasa's.** Picasa's saver drops the
colour profile, and fills a missing capture date from the file's modification
time (metadata-interop §3.3). pimio keeps the profile and never invents a
date. Both reset the orientation and renew the embedded thumbnail.

**If a step fails**, pimio undoes only what this Save did. It removes the
temporary file. It removes the backup and the originals section only if this
Save created them, and restores the section's earlier lines if it changed
them. An original kept by an earlier operation is never touched.

**After a crash**, the journal says which step was reached, and pimio finishes
or undoes the Save from there. A backup beside a main section that still has
edit keys is not evidence of an interrupted Save: it is also the normal state
of a picture that was saved and then edited again.

**Saving again.** A picture may already have a kept original: from an earlier
Save to Disk in pimio or Picasa, from Retouch or Red-eye, or from a metadata
change (Q9). The specification found no rule for this case (non-destructive
§3.3), so pimio's is:

| Earlier change | pimio renders from | Result |
| --- | --- | --- |
| Metadata only | The current file, whose picture data is still the original's | One encoding, as for a first Save |
| Edits pimio renders, in a file **pimio itself saved** and that is byte for byte unchanged since | **The kept original**, with the earlier and the new edits combined | Still one encoding from the original: nothing is lost to saving twice |
| Edits pimio renders, in a file pimio cannot vouch for: saved by Picasa, or changed since pimio saved it | The current file | A second encoding, which pimio says before saving. Whatever the file holds is kept. |
| Edits pimio cannot render, or an original kept with no record of what was applied (as in a legacy `Originals` folder without an ini) | Nothing | Save to Disk is unavailable, and says why. pimio could not record what was applied in a form that replays. The new edits stay as unsaved edits, and Export a Copy is offered. |

**Why the second row needs proof.** A recorded recipe does not prove what is in
the file. Another program may have changed the picture after it was saved, and
its recipe would look the same. Rendering from the kept original would then
erase that change. Comparing pictures is not proof either: a small retouch can
hide within the error of re-encoding. So pimio records, in its own data
folder, the hash of each file it saves. It renders from the kept original only
when the current file has exactly that hash. In every other case it starts
from the current file, so nothing in it can be lost.

**Undo Save** is offered until the tab closes, and returns the folder exactly
to how it was before the Save. What that takes depends on whether this Save
created the backup:

- If it did, Undo Save restores the picture from the backup and removes it, as
  Picasa does. Picasa leaves an empty originals folder and a 0-byte ini
  behind (non-destructive §5.1, §5.4). pimio removes what this Save created.
- If an original was already kept, whether by a metadata change or by an
  earlier save, the file this Save replaced is not the original. pimio holds
  that file in its journal until the tab closes, puts it back, restores the
  originals section's earlier lines, and leaves the kept original alone.

**Revert to Original** is available at any time and returns to the kept
original, with every edit since moved back into the main section as unsaved
edits. If the current file is not the one pimio saved, because another
program has changed it since, Revert says that this change will be lost
before it asks. Picasa's Revert dialog has wording for a changed file too
(dialogs §4.2).

**Reveal Original** shows the kept original in the file manager. It is
offered for one picture that has one, as Picasa's Locate ▸ Original on Disk
is (context-menus §3.2). Without it the original could not be found from
pimio, which does not show originals folders.

The JPEG quality is a stored setting. Picasa's default is 85
(non-destructive §3.4). pimio's default is not lower, and decision 0013
records it.

**Why U19 is required.** Today's export (`ImageRecipeRenderer::exportImage`)
writes pixels through `QImageWriter`, which carries no EXIF, IPTC, or XMP.
That is tolerable for a separate exported copy, but not when the output
replaces the user's photo. libumm 0.3.2 has no call that copies metadata from
one file to another; its `write()` takes a `Metadata` value. Under
[decision 0008](../decisions/0008-libumm-metadata-engine.md), pimio must not
copy metadata itself. The need is recorded as
[U19](libumm-upstream-requests.md#request-status).

### Other formats (Q11)

BL6 delivers Save to Disk for JPEG only. **Other formats are required follow-up
work, not dropped scope.** The status board tracks them as a follow-up until
they land.

- Until then, a non-JPEG photo can still be edited: its recipe is kept in
  `.picasa.ini`, with Undo, Redo, and Undo All Edits, and it can be exported as
  a copy. Only Save to Disk is unavailable, and pimio says why.
- pimio will save each file **in its own format**, under its own name. Picasa
  does not: it warns "Non-JPEG files will be saved as JPEG", has no other
  encoder, and replaces the file under the same name
  (non-destructive §3.1–§3.2). By that reading `photo.png` ends up holding a
  JPEG; the specification measured the Save only for JPEG sources. pimio will
  not copy that behaviour.
- Each format needs three things: an encoder that pimio ships, libumm
  metadata transfer for that format (U19), and fixture tests. Likely order:
  PNG and TIFF (Qt's own writers), then WebP (Qt image formats plugin), then
  HEIC/HEIF and AVIF (no writer today; required encoders need dependency and
  licence review first).
- RAW files are never saved over. Their edits stay as recipes, and a rendered
  copy can be exported.
- Decision 0014's capability labels report, for each file, whether Save to Disk
  is available.

### Rotate-only JPEGs

Rotation is one of the two edits pimio authors. Saving a picture that was
only rotated should not cost it a round of JPEG compression.

- Picasa's Save always re-encodes an edited picture. Whether it does so for a
  rotation alone is unknown. Its e-mail path has a lossless quarter turn
  (non-destructive §3.4; metadata-interop §6.3).
- The 1.0 scope already asks for lossless JPEG transforms "where the source
  and operation permit them" ([images](pimio-v1.md#images)).
- **BL6b decides before it ships** which of two routes it takes: a lossless
  JPEG transform, or writing the orientation into the file's metadata through
  libumm. The first needs a library for the transform, which is a new
  dependency with its own review; libjpeg-turbo is the
  [listed candidate](../dependency-bom.md#anticipated-dependencies-not-yet-integrated).
  The second needs libumm to write orientation, which would be a new request.
- Until then a rotate-only Save re-encodes, and the confirmation says so.

## 7. Metadata edits in Browser mode

- Canonical properties are written through libumm (`embedded_only`, plus
  approved sidecar types) to the file in place, as in Library mode. Picasa
  writes captions and dates the same way.
- **Keeping the original (Q9, decided).** Immediately before the first write
  that changes a photo's bytes, copy the original into the originals folder as
  Save to Disk does (its steps 2 and 3). The originals section written for it
  holds only `moddate`, `width`, `height`, and `textactive=0`: what Picasa
  writes for a picture saved with no edits. Edits waiting in the main
  section stay there: they have not been applied to the file, and recording
  them as applied would make the next Save apply them twice. If an original is
  already kept, nothing in the originals folder changes. Backups are never
  made ahead of time: browsing, viewing, rotating, or cropping (which only
  change `.picasa.ini`) never copy a file. Revert to Original
  then undoes both metadata and baked edits. pimio asks once per folder, not
  once per file, and shows the space the kept originals will take. For a
  batch, such as Increment 9's timestamp shifts, it shows the total. The
  specification records no copy kept by Picasa for its own caption and date
  writes.
- **`backuphash`.** Picasa stamps `backuphash` again when a caption or a
  keyword changes (ini §6.3), and its backup compares that stamp with the one
  it kept for each backup set (backup §4). So where a picture's section
  already has a `backuphash`, pimio stamps it again after a write that
  changes the file. Otherwise Picasa's backup could take a changed file for
  one it has already copied. pimio does not create a section for this.
- **Sidecars.** For a type whose metadata libumm writes into an `.xmp` sidecar,
  the picture itself does not change, so no copy of it is made. What is kept is
  the sidecar as it was before the first change, in the originals folder, and
  Revert restores it. Where no sidecar existed, pimio records in its own data
  folder that it created one, with the file's hash. Revert then removes that
  sidecar, provided it is still as pimio last wrote it. If another program has
  changed it since, pimio asks. If pimio has no record of creating it, for
  example because the folder came from another computer, it cannot tell the
  sidecar from one that was always there, so it leaves it and says so.
  In-session undo still puts
  values back.
- **In-session undo.** pimio keeps each previous value in memory and can write it
  back while the tab stays open.
- **Where Picasa keeps its own metadata** (metadata-interop §1, §3):

  | Datum | In `.picasa.ini` | In the image file |
  | --- | --- | --- |
  | Star, album membership, the hide flag | Always | Never |
  | Caption | For files that are not JPEGs | For a JPEG: written into the original (IPTC) |
  | Keywords | For files that are not JPEGs | For a JPEG: probably the same |
  | A geotag set in Picasa | Yes | Only in a JPEG that Picasa saved or exported |
  | Named faces | Yes | Only in a JPEG that Picasa rewrote, if its option was on |

  The maintainer decided (Q10) that `.picasa.ini` belongs to pimio, not
  libumm. pimio shows stars (section 4), hidden marks, and Picasa-only
  captions, keywords, and geotags read-only, apart from file metadata (Q20).
  It does not merge them into the file or write these INI values. Other keys
  are preserved; faces and albums remain later work. Captions and keywords
  that Picasa wrote into JPEGs reach pimio through libumm.
- **Reading each other's captions.** Picasa reads a JPEG's caption from one
  IPTC field, and whether it reads the XMP description is not established
  (metadata-interop §2.2, §2.5). A Field Note checks both directions: a
  description written by pimio shows as the caption in Picasa, and the
  reverse. If libumm does not keep that IPTC field in step, the gap is
  recorded as a request to libumm.

## 8. Moving, renaming, and deleting

A picture's edits are stored under its file name in its folder's `.picasa.ini`,
and its original under the same name in the originals folder. Moving or
renaming the file alone would leave both behind. Browser mode therefore offers
these commands itself (BL6c), and each one carries the picture's data with it.

The design is on its own page,
[Files and folders in Browser mode](browser-file-operations.md):

- Move to Trash, Rename, Move and Copy to Folder, Move to New Folder, Split
  Folder Here, and Cut, Copy, and Paste, for pictures;
- Rename for several pictures at once;
- New, Rename, Move, and Delete for folders, which move as one unit.

## 9. Concurrency and other programs

- Picasa rewrites whole sections from its database and drops keys it does not
  know (ini §9.1). While it is running, it does not notice an ini change until
  the photo's own time changes, and it can write over what pimio wrote. At
  its next folder scan it reads a newer ini again, whatever the photo's time
  (ini §9.2). So a pimio edit reaches Picasa at its next start without pimio
  touching the photo. The user guide says to close Picasa while editing the
  same folders in pimio.
- **A key pimio removed may come back.** Picasa also keeps each chain in its
  database. Whether reading an ini that lacks a key clears it there is not
  stated. If it does not, Picasa could write an old chain back after pimio's
  Undo All Edits or Save to Disk. Spike S4 and a Field Note check this before
  BL6b ships.
- pimio watches `.picasa.ini` in each displayed folder and reloads recipes when
  it changes. In-session undo entries for the affected files are dropped.
- Within pimio, the folder's queue (section 3) orders every write, including
  an [import into a library](picasa-library-import.md#2-what-the-importer-reads)
  that is reading the same folder.
- A file renamed outside pimio leaves an orphaned section. pimio shows the file
  unedited and leaves the orphan alone.
- **A picture replaced by another program** keeps its waiting edits in
  `.picasa.ini`, and they now apply to the new picture, as they do in Picasa
  (non-destructive §7). The ini cannot show this: `backuphash` is a time
  stamp, not a hash of the file (ini §6.3). Where pimio saw the change
  happen, because the folder was displayed, it says so on the picture and
  offers Undo All Edits.
- **Other programs see the file as it is on disk.** Until Save to Disk, that
  is the picture without its edits (non-destructive §1). Open in Default
  Program and a drag to another program say so for a picture with edits
  waiting, and offer Export a Copy.
- Write failures show the operating system's reason. For example, Windows
  Controlled Folder Access can block writes to Pictures, and macOS can deny
  folder access.

## 10. Reuse by Picasa library import (#119)

The same engine classifies each picture when a folder is imported into a
library, whether Picasa or pimio's Browser mode wrote its data. The design is
in [Picasa library import](picasa-library-import.md).

## 11. Verification

- **Automated:** build a fixture corpus from the spec's examples (ini §12) and
  edge list (ini §11). Required: a byte-identical round trip when nothing
  changes; a minimal diff for each kind of edit; fuzzed and malformed input; a
  crash injected at every Save to Disk step; and Undo Save restoring exact
  bytes and mtime. Also: a chain with several crops renders only the last;
  `rotate(0)` and a switched-off text overlay are not edits; a chain with an
  entry Picasa would reject renders what Picasa renders; a move to another
  folder carries the contact and album definitions its section names.
- **Field Notes, where a Picasa 3.9 installation exists:** a pimio edit shows the
  same rotation and crop in Picasa, and a Picasa edit renders the same in
  pimio, including on a picture with an EXIF orientation and on one that is
  both rotated and cropped. Picasa's Undo Save works after a pimio Save to
  Disk, and the reverse. Picasa's Revert works after a pimio metadata backup.
  Edits pimio removed do not come back. A description written in either
  program shows as the caption in the other.

## 12. Unknowns in the spec and pimio's conservative answer

| Unknown (spec section) | pimio's answer |
| --- | --- |
| Originals-folder name collisions (non-destructive §10.1) | Refuse and explain |
| Saving a picture that already has a kept original (non-destructive §3.3) | Never replace the kept original. Render from it only when pimio itself saved the current file and it is unchanged; otherwise from the current file, or not at all ("Saving again"). |
| Revert compared with Undo Save (§10.2) | Undo Save returns to the state just before the Save; Revert returns to the kept original (section 6). Revert asks first. |
| Undo All Edits and the geometry keys (§10.8) | Remove them; record the choice in 0013 |
| Whether the `crop=` key or the chain's `crop64` wins (§10.7) | Always write both, kept equal. Treat a section where they differ as not fully recognized. |
| Whether `rotate=` turns the picture as stored or after its EXIF orientation (metadata-interop §6.2) | Follow the specification's inference in one place in the code; check in S4 with orientations 3, 6, and 8 |
| The frame of a crop on a picture that is also rotated or flipped (non-destructive §2.3) | A fixture made in Picasa is a gate before BL5's authoring ships |
| Whether a key pimio removed is written back from Picasa's database (ini §9.1, §9.2) | Close Picasa first; check in S4 before BL6b |
| Whether Picasa offers Revert for an original that pimio kept; its Revert is decided by its database (non-destructive §5.2) | Do not promise it until a Field Note confirms it |
| What triggers `redo=` (ini §14.3) | Read it and preserve it; write it only for pimio's own undo |
| The `moviestart` time unit (ini §14.4) | Preserve it; do not render until verified |
| Encoding on non-English Windows (ini §14.2) | Refuse to write files that are not UTF-8 |
| What Picasa does to a section and an original on rename and delete (non-destructive §7) | On rename, rename both with the picture. On delete, leave both in place. |

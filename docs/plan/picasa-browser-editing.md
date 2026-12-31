# Picasa-compatible editing in Browser mode

> **Status: proposed design, revision 2 (2026-12-31). Nothing here is
> implemented.** This page is part of the
> [Browser and Library modes design](browser-and-library-modes.md) and covers
> [#118](https://github.com/dtmland/pimio/issues/118). The increments are
> [BL5 and BL6](pimio-v1-implementation.md#increment-bl5--picasa-edit-files-and-non-destructive-edits).

The file formats are specified in the picasa-legacy project:
[`.picasa.ini`](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/picasa-ini.md),
[edit, Save, Undo Save, Revert](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/non-destructive-editing.md),
[filter chains](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/filters-reference.md),
and [metadata inside image files](https://github.com/dtmland/picasa-legacy/blob/main/docs/storage/metadata-interop.md).
Those pages are the reference for formats; this page decides what pimio does
with them and does not restate them. Section numbers below (for example
"ini §11") point into them.

## 1. Direction and approval

The maintainer decided on 2026-12-31 that Browser mode supports undo "using a
method similar to Picasa" (Q4) and pointed to the `.picasa.ini` specification
(Q5). This design therefore uses Picasa's own mechanism, the per-folder
`.picasa.ini` file plus a `.picasaoriginals` folder, as Browser mode's only
edit persistence. It adds no pimio-specific files. Folders edited by pimio
should stay usable in Picasa 3.x.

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
| Bytes changed by a metadata write (pimio addition, Q9) | original with new embedded metadata | the original bytes and mtime | unchanged edit keys | `moddate`, `width`, `height`, no edit keys |

Picasa writes caption and date edits into a JPEG in place and keeps no backup
(metadata-interop §1, §3.1). The last row is pimio's extension, approved in
Q9: the first write that changes a photo's bytes keeps the original first, so
**Revert to Original** can undo metadata changes too. Only files the user asks
to change get a backup, and only immediately before the write.

### Commands

| pimio command | Picasa equivalent | Picture file | `.picasa.ini` files | Asks first? |
| --- | --- | --- | --- | --- |
| Apply an edit (rotate, crop) | Apply, Rotate | untouched | Main section: `rotate=`, or a chain entry plus the `crop=` mirror. `backuphash` re-stamped, `redo` cleared. | no |
| Undo / Redo | editor Undo / Redo | untouched | Moves the last chain entry between `filters` and `redo`. A quarter-turn rotation is not part of Picasa's chain; pimio undoes it in-session only. | no |
| Undo All Edits | Picture ▸ Undo All Edits | untouched | Removes `filters`, `redo`, `crop`, `rotate`, and `flipped`. Keeps `text` and all metadata keys. Picasa's handling of the geometry keys is unknown (non-destructive §5.3), so this choice is recorded in decision 0013. | yes |
| Save to Disk | File ▸ Save | backed up, then replaced by the rendered JPEG | Edit keys move to the originals section; the main section keeps `backuphash`. | yes, "A backup of this file will be made", with "Don't ask again" |
| Undo Save | Undo Save | original bytes and mtime restored; backup deleted | Edit keys move back; the originals section is removed. | no |
| Revert to Original | File ▸ Revert | as Undo Save | as Undo Save | yes |
| Edit metadata | caption setter, Adjust Date and Time | written in place through libumm | none (section 7) | the first time per file, with the space a backup needs |

Library mode keeps its own word, **Save**, for a Lore checkpoint. Browser mode
uses Picasa's **Save to Disk** so the two never look alike.

## 3. Invariants

- Browser mode writes nothing until the user applies an edit, edits metadata,
  or saves. Browsing, thumbnails, and metadata reads leave a folder unchanged.
- It writes only the folder's `.picasa.ini`, its `.picasaoriginals` folder (the
  backup file and that folder's `.picasa.ini`), and the photo being edited. The
  one exception is libumm's approved `.xmp` sidecar for types with no embedded
  writer (decision 0007). pimio asks once per folder before creating one.
- Every write is atomic (a temporary file in the same folder, then a rename) and
  flushed before pimio reports success. Edited photos are read back.
- Before each write, pimio re-reads the target. A changed `.picasa.ini` is parsed
  again, and only pimio's own change is applied to it. A changed photo is a visible
  conflict.
- pimio never edits a file inside a library directory, never deletes unknown
  keys or sections, and never changes a photo's mtime just to make Picasa notice an edit.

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
- **Typed values.** `rect64` with the 65535 divisor and left-padding,
  `rotate(N)`, `flipped(N)`, the `backuphash` time-stamp formula (ini §6.3),
  and `moddate` as little-endian FILETIME hex. Never write `[encoding]`.
- **Originals folder.** Look up `.picasaoriginals`, then `Originals`, and create
  `.picasaoriginals` when neither exists (non-destructive §3.3). Most legacy
  `Originals` folders have no ini of their own, so a folder named `Originals`
  counts as Picasa's when its parent folder has a Picasa ini and every file in
  it has a same-named counterpart in the parent. Otherwise it is an ordinary
  user folder and is browsed normally. Nothing inside an originals folder is
  shown as a photo.
- **Stars.** `star=yes` marks a starred picture; any other value or no key
  means not starred (ini §6.1). pimio reads stars itself, because `.picasa.ini`
  is pimio's own domain and not libumm's (maintainer decision Q10). Stars are
  read-only in this stream.
- **Hidden attribute.** On Windows, preserve the attribute on `.picasa.ini` and
  set it on a new `.picasaoriginals`. Qt has no API for this, so it needs a
  small platform adapter.

## 5. Mapping to pimio's recipe model

The rendering engine is shared: `core::EditRecipe` and
`editing::ImageRecipeRenderer`. Library mode keeps recipes in Lore records, and
Browser mode keeps them in `.picasa.ini`. A Picasa section is translated into an
`EditRecipe` in Picasa's geometry order: flip, then rotate, then the chain
(non-destructive §2.3). The source is decoded with its EXIF orientation applied,
as pimio's renderer already does; the spec infers that Picasa does the same
(metadata-interop §6.2).

| Picasa | pimio operation | Rendered | Authored by pimio |
| --- | --- | --- | --- |
| `rotate=rotate(N)` | `Rotate`, 90·N degrees clockwise | yes | BL5 |
| `crop64=1,<rect64>` in the chain, with the `crop=rect64(…)` mirror | `Crop` with a normalized rectangle (a new parameter form; today's `Crop` is in pixels) | yes | BL5. pimio always writes both keys, kept equal (non-destructive §6). |
| `flipped=flipped(N)` | `Orientation` 2, 4, or 3 (mirror horizontally, vertically, or both) | yes | later |
| `tilt` and colour, tone, and effect tokens | unrecognized; kept raw | no | later, one renderer at a time |
| `redeye`, `retouch` | markers only; the pixels are already in the file | not applicable | no |
| `text=` and `textactive=` | kept raw | no | later |
| `moviestart`, `movieend` | `Trim` (Increment 10), once the time unit (believed to be 100 ns) is verified | no | later |

**Partially understood chains.** pimio renders a chain in full when it
recognizes every operation. If it does not, it applies only the operations it
recognizes, provided every skipped one is a colour or tone token that keeps the
geometry unchanged (the filter catalogue marks the tokens that resize; filters
§4). Otherwise it shows the file unedited. In both cases a badge says "Some
Picasa edits are not shown". Save to Disk stays disabled until the chain is
fully recognized, matching the existing rule that a recipe must not be
flattened while it has operations pimio does not know
(`EditRecipe::isFullyRecognized`).

**"Resize" in #118.** Picasa's chain has no resize edit; size is an option of
export. Browser mode offers it as Export a Resized Copy, which writes a new
file and does not change `.picasa.ini`, as Picasa's Save a Copy does
(non-destructive §8).

## 6. Save to Disk

The steps are ordered so that a crash leaves either the untouched original or
the new file with its backup, never a missing photo:

1. **Check.** The source is a JPEG (Q11; other formats follow, see below). The chain is fully recognized,
   the photo is unchanged since it was loaded, there is space for a backup and a
   temporary output, and libumm can transfer the metadata (U19).
2. **Find the originals folder** (section 4). A same-named file there that the
   originals ini does not describe is a collision: pimio refuses and explains.
   Picasa's own rule for this case is unknown.
3. **Copy the original** into it, keeping its mtime, then flush and verify the copy.
4. **Write the originals section** atomically: the previous edit keys,
   `moddate`, `width`, `height`, and `textactive`.
5. **Render** the recipe to a temporary file in the same folder. Transfer the
   source's EXIF, IPTC, and XMP through libumm (U19). Reset orientation, record
   the new pixel size, and flush.
6. **Replace** the photo atomically with the temporary file.
7. **Update the main section:** remove the edit keys and re-stamp `backuphash`.
8. **Read back:** decode the new file and compare its canonical metadata
   through libumm.

A failure before step 6 removes the temporary file, the backup, and the
originals section, leaving the folder as it was. On the next open, pimio
detects a Save interrupted after step 6 (a backup exists, but the main section
still has edit keys) and offers to finish or undo it. The JPEG quality is a
stored setting whose default decision 0013 records.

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
  does not: it warns "Non-JPEG files will be saved as JPEG" and writes JPEG
  data under the original name, so `photo.png` ends up holding a JPEG
  (non-destructive §3.1–§3.2). pimio will not copy that behaviour.
- Each format needs three things: an encoder that pimio ships, libumm
  metadata transfer for that format (U19), and fixture tests. Likely order:
  PNG and TIFF (Qt's own writers), then WebP (Qt image formats plugin), then
  HEIC/HEIF and AVIF (no writer today; adding one is a new dependency and needs
  review first).
- RAW files are never saved over. Their edits stay as recipes, and a rendered
  copy can be exported.
- Decision 0014's capability labels report, for each file, whether Save to Disk
  is available.

### Rotate-only JPEGs

 Picasa re-encodes on Save (non-destructive §3.4). A
lossless path is possible later, either by writing EXIF orientation through
libumm or with a lossless JPEG transform. The transform would be a new
dependency and needs a review first.

## 7. Metadata edits in Browser mode

- Canonical properties are written through libumm (`embedded_only`, plus
  approved sidecar types) to the file in place, as in Library mode. Picasa
  writes captions and dates the same way.
- **Keeping the original (Q9, decided).** Immediately before the first write
  that changes a photo's bytes, copy the original into the originals folder
  exactly as Save to Disk does (steps 2–4). Backups are never made ahead of
  time: browsing, viewing, rotating, or cropping (which only change
  `.picasa.ini`) never copy a file. A file that already has an original is not
  copied again, so later writes keep the first original. Revert to Original then undoes both
  metadata and baked edits. The confirmation shows how much space the backups
  will take. For a batch, such as Increment 9's timestamp shifts, it shows the
  total. Picasa itself keeps no copy for these writes.
- **In-session undo.** pimio keeps each previous value in memory and can write it
  back while the tab stays open.
- **Picasa's metadata keys** (`star`, `caption`, `keywords`, `geotag`, `faces`,
  `albums`, `hidden`) exist **only** in `.picasa.ini` (and in Picasa's own
  database), never inside the image file (metadata-interop §1). The maintainer
  decided (Q10) that `.picasa.ini` belongs to pimio, not libumm. pimio reads
  stars and shows them read-only (section 4). The other keys are kept unchanged
  and not shown. For JPEGs, Picasa also writes captions and keywords into the
  file, so those reach pimio through libumm.

## 8. Concurrency and other programs

- Picasa rewrites whole sections from its database and can drop keys it did not
  write. It also does not notice an ini change until the photo's mtime changes
  (ini §9.2). The user guide therefore says to close Picasa while editing the
  same folders in pimio.
- pimio watches `.picasa.ini` in each displayed folder and reloads recipes when
  it changes. In-session undo entries for the affected files are dropped.
- A file renamed outside pimio leaves an orphaned section. pimio shows the file
  unedited and leaves the orphan alone.
- Write failures show the operating system's reason. For example, Windows
  Controlled Folder Access can block writes to Pictures, and macOS can deny
  folder access.

## 9. Reuse by Picasa library import (#119)

The same engine sorts each file into one of the four states in #119. BL9 replays
them into Lore history as a baseline, a saved state, and pending edits. Stars
are kept as a library attribute on each record, not as a rating (default B14). The legacy
`.picasa.ini` and `.picasaoriginals` are not stored in the library, and source
folders are not modified.

## 10. Verification

- **Automated:** build a fixture corpus from the spec's examples (ini §12) and
  edge list (ini §11). Required: a byte-identical round trip when nothing
  changes; a minimal diff for each kind of edit; fuzzed and malformed input; a
  crash injected at every Save to Disk step; and Undo Save restoring exact
  bytes and mtime.
- **Field Notes, where a Picasa 3.9 installation exists:** a pimio edit shows the
  same rotation and crop in Picasa, and a Picasa edit renders the same in
  pimio. Picasa's Undo Save works after a pimio Save to Disk, and the reverse.
  Picasa's Revert works after a pimio metadata backup.

## 11. Unknowns in the spec and pimio's conservative answer

| Unknown (spec section) | pimio's answer |
| --- | --- |
| Originals-folder name collisions (non-destructive §10.1) | Refuse and explain |
| Revert compared with Undo Save (§10.2) | Treat them as the same, but confirm before Revert |
| Undo All Edits and the geometry keys (§10.8) | Remove them; record the choice in 0013 |
| Whether the `crop=` key or the chain's `crop64` wins (§10.7) | Always write both, kept equal |
| What triggers `redo=` (ini §14.3) | Read it and preserve it; write it only for pimio's own undo |
| The `moviestart` time unit (ini §14.4) | Preserve it; do not render until verified |
| Encoding on non-English Windows (ini §14.2) | Refuse to write files that are not UTF-8 |

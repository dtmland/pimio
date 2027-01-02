# Picasa library import

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md) and
> covers [#119](https://github.com/dtmland/pimio/issues/119). The increment is
> [BL9](pimio-v1-implementation.md#increment-bl9--picasa-library-import-119).
> It builds on the item model in
> [Library storage and history](library-storage-and-history.md#4-items-versions-and-relationships)
> and on the `.picasa.ini` engine in
> [Picasa-compatible editing](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa).

Format references ("ini §6", "non-destructive §4") point into the
[picasa-legacy specification](https://github.com/dtmland/picasa-legacy/tree/main/docs/storage).
The [Picasa review](picasa-review.md) gives the tag of each fact used here.

## 1. Summary

When a folder that Picasa managed is imported into a library, pimio keeps what
Picasa knew about each picture:

- the **true original**, even where Picasa saved an edit over it;
- the **state the user saved** in Picasa;
- **edits not yet saved**, still reversible;
- everything else Picasa stored, even where pimio cannot use it yet.

The same import handles folders edited in pimio's own Browser mode, because
Browser mode writes the same files. Source folders are never changed.

#119 proposes three passes: a baseline commit, a saved-edits commit, and
uncommitted pending edits. This design keeps the first two as two checkpoints
and replaces the third: pending edits are imported as edit recipes and
committed. Sections 5 and 6 explain why. The maintainer accepted both
(Q14 and Q15).

## 2. What the importer reads

For each folder under the import root, through `pimio::picasa`:

- the folder's `.picasa.ini`, or the legacy `Picasa.ini` (ini §2);
- its originals folder: `.picasaoriginals`, or the files in an `Originals`
  folder that the file-by-file rule in the
  [Browser editing design](picasa-browser-editing.md#4-the-ini-engine-pimiopicasa)
  recognizes as kept originals;
- that folder's own `.picasa.ini`, which holds the edits Picasa applied when it
  saved (non-destructive §3.2).

Kept originals are read as the originals of the pictures beside them, and are
never imported as separate items. Other files in a visible `Originals` folder
are ordinary pictures and are imported as such.

**A consistent reading.** A picture, its ini section, and its kept original are
read together under the folder's write queue, the one Browser mode uses for
its own writes. An import therefore cannot catch a Save to Disk halfway, with
the edits already written into the picture but still listed as waiting.

## 3. Classifying each picture

#119 lists four states. The specification shows more, and each needs a rule.
"Edit keys" are `filters`, `crop`, `rotate`, `flipped`, and `text`, and they
count only when they hold an edit that is waiting, by the
[one test](picasa-browser-editing.md#what-counts-as-an-edit) Browser mode
uses. A `rotate(0)` left behind by Picasa, an empty `flipped`, and a text
overlay that is switched off are not edits. The
`retouch` and `redeye` entries of a chain are markers for pixels Picasa has
already written, not edits waiting to be applied (non-destructive §4).

| # | State | How it is recognized | Imported as |
| --- | --- | --- | --- |
| 1 | Untouched | No original kept; no edit keys | One item with the file as it is |
| 2 | Edited, not saved | No original kept; edit keys present | The file as it is, plus the edits as a recipe |
| 3 | Saved | An original is kept; no edit keys waiting | The original, then the saved file as the current version |
| 4 | Saved, then edited again | An original is kept; edit keys waiting | As 3, plus the new edits as a recipe on the saved file |
| 5 | Retouch or Red-eye applied | An original is kept; the main chain holds only `retouch` or `redeye` markers | As 3. Picasa writes these tools into the file when applied. |
| 6 | Original kept before a metadata change | An original is kept; its section has no edit keys | As 3, labelled "before metadata changes". pimio's Browser mode creates this state (Q9). |
| 7 | Kept original in a legacy `Originals` folder with no ini | A picture of the same name beside the folder; no record of the edits | As 3, with the applied edits unknown |
| 8 | An original with no picture beside it | A file only in `.picasaoriginals`, or only in an `Originals` folder whose own ini describes it | Not imported by default. Listed, with "Import these too". It may be a picture the user deleted. |
| 9 | A section with no file | An ini section only | Ignored and counted |
| 10 | Content that does not match the extension | For example a `.png` holding JPEG data. Picasa's Save writes JPEG data under the file's own name (non-destructive §3.1, §3.2), and one catalogue the specification examined holds 33 such files (supported-file-types §2.3). | Imported as it is. The record notes the real format, and exports use the matching extension. |

A file changed by another program after Picasa saved it cannot be told apart
from state 3. It is imported as state 3.

## 4. How each state is stored

Using the [item model](library-storage-and-history.md#4-items-versions-and-relationships):

| Part of the item | States 1–2 | States 3–7 |
| --- | --- | --- |
| Origin (never changes) | The picture file | The file from the originals folder. The origin also lists the saved picture file, so that importing the folder again recognizes both. |
| Current bytes | The picture file | The picture file, as Picasa saved it |
| Recipe | Empty (1), or the waiting edits (2) | Empty, or the edits made after the save (4) |
| Earlier state | None | "Original, before edits saved in Picasa", with the checkpoint that holds it and the edits Picasa applied, kept as text |

The edits Picasa applied to a saved file are a record of what happened. pimio
never applies them again, because the saved file already contains them.

`.picasa.ini` files and originals folders are not stored in the library as
files. What they hold is carried in the items and the import record
(section 7).

## 5. Checkpoints

A folder with no Picasa edit data imports as one checkpoint, like any other
import ([Q8](library-storage-and-history.md#62-one-checkpoint-prepared-outside-lores-staging-area)).
A folder with Picasa edit data imports as **two**:

1. **Originals.** Every item with its original bytes and no edits: untouched
   pictures, pictures with unsaved edits, and the true originals of saved
   pictures. This is #119's baseline, "the original, unedited collection".
2. **Picasa's edits.** For saved pictures, the saved file becomes the current
   version. For pictures with waiting edits, the recipe is added.

History then reads, for example, "Imported 5,000 originals from Pictures" and
"Kept edits from Picasa: 212 saved, 340 not yet saved".

Two checkpoints are needed because an original can only be reached through
history if a checkpoint holds it. They also give two useful properties: Revert
to Original means the same thing for every item, and the whole second step can
be undone at once.

**Interruption.** All files for both steps are prepared and verified before
the first commit. If pimio stops between the two, the next open completes the
second from the prepared files, so a library is never left showing unedited
originals where the user had saved edits.

**Alternative, not taken.** One checkpoint, with each true original kept as a
separate file in the library. That keeps Q8 without exception but costs a
second working copy for every saved picture, permanently. The maintainer chose
two entries (Q14).

## 6. Edits that Picasa had not saved

#119 suggests rendering these edits into the working files and leaving them
uncommitted until the user saves. This design does neither.

- **Not rendered into files.** In a library, an edit is a recipe and the file
  is never changed by it ([vision](pimio.md#media-editing)). Rendering would
  turn a reversible edit into pixels, and pimio could do it only for the
  operations it supports.
- **Not left uncommitted.** Unsaved Library edits are held in memory and are
  lost when pimio quits. Edits to hundreds of imported pictures cannot depend
  on that.
- **Committed as recipes.** This is what "not saved" means in Picasa: the edit
  is stored (in `.picasa.ini`) but not written into the picture. A recipe in a
  library record is the same thing. The picture's file stays as it was, and
  the edit can be changed or removed at any time.

So the third commit in #119, "explicit user commit of active modifications",
is simply the next time the user changes one of these recipes and saves. The
maintainer accepted this (Q15).

## 7. Nothing is silently lost

| Picasa data | Where it goes | Shown in pimio |
| --- | --- | --- |
| Edit operations pimio supports (rotate, crop) | Recipe operations | Yes |
| Edit operations pimio does not support | Kept in the recipe in their place, as raw tokens. pimio never drops or reorders them when the user edits. | A badge, "Some Picasa edits are not shown", using the [rule for partly understood chains](picasa-browser-editing.md#5-mapping-to-pimios-recipe-model) |
| The edits Picasa applied before saving | Text on the item's earlier-state entry | In the item's history |
| The star | Kept with the item (default B14) | A star badge and a "Starred" filter |
| Captions on non-JPEG files, keywords, geotags, faces, album membership, the hidden flag | The picture's ini section, kept word for word with the item | Not in this stream. Captions and keywords that Picasa wrote into JPEG files already reach pimio through libumm. |
| Folder data: display name, description, date, album definitions, contacts | The import record, word for word | Not in this stream |
| Video trim points | Raw tokens, until their time unit is confirmed (ini §14.4) | Badge |

The import summary counts each state, each unsupported operation, the
originals with no picture, and everything skipped.

**"Nothing" means nothing that is in the folders.** Picasa kept some things
only in its own database, and an import of folders cannot bring them: faces
that were never named, its suggestions for names, the hand-made order of
pictures ([custom order](custom-order.md#2-what-picasa-did)), and the
password of its Hidden Folders (profile-directory §8). pimio does not read
Picasa's database.

Mapping Picasa's captions, keywords, or geotags onto pimio's canonical
metadata would write into the files. That is a separate, explicit command for
later, and needs the maintainer's approval under
[decision 0008](../decisions/0008-libumm-metadata-engine.md).

## 8. Source folders

The import copies. It never changes, moves, or deletes anything in the source,
including `.picasa.ini` and the originals folders. #119 notes that the
original text says legacy files are purged "from the disk". Nothing is purged
anywhere: the source stays as it was, and the library never receives those
files.

## 9. After the import

- A saved picture shows as Picasa left it. Its history lists "Original" and
  "Saved in Picasa". **Revert to Original** makes the original picture current
  again and keeps the item's metadata; **Export Original…** copies the
  original out exactly.
- A picture with unsaved edits shows them, where pimio can render them.
  **Undo All Edits** clears the recipe.
- Importing the same folder again adds nothing: every file matches one its
  item was imported from, with the same edit data. That holds however the item
  has changed since, for example after a metadata change and a conversion.
- If the folder was edited again in Picasa or in Browser mode after the first
  import, the pictures whose edits changed are listed as "same picture,
  different edits", and nothing is skipped silently
  ([import rules](library-storage-and-history.md#64-what-an-import-accepts)).
  Updating an existing item's edits from its source is not part of this
  stream.

## 10. Conversion

Conversion comes last. An import converts only files that are not in a
Preferred format
([Q17](media-capabilities-and-conversion.md#61-conversion-on-import-q17)), and
only after the originals and Picasa's saved states are in history, exactly as
found. A Picasa folder can therefore import as three entries: originals,
Picasa's edits, and the conversion.

- The conversion works on the item's **current bytes**: the saved file, where
  Picasa saved one. This answers #119's question about which file becomes the
  working copy: the saved file, converted if it is not Preferred, until the
  user reverts.
- The origin stays the true original. Revert to Original and Export Original
  still reach the file from the originals folder, and Restore reaches the
  state saved in Picasa.
- Few saved pictures will need converting. Picasa's Save always writes JPEG
  data, whatever the file is called (non-destructive §3.2), and a JPEG is
  Preferred. A Picasa folder's conversion step mostly holds media that Picasa
  never rewrote, such as old video.
- A recipe made from edits Picasa had not saved stays on the item.
  [Conversion keeps geometry](media-capabilities-and-conversion.md#62-rules),
  so the recipe still applies.

## 11. Verification

- One fixture folder per state in section 3, and a tree that mixes them.
- For each item: the origin equals the file in the originals folder byte for
  byte; the current bytes equal the picture file; the recipe equals the
  translation of the waiting edit keys.
- Unsupported operations survive an edit and a save unchanged and in place.
- Stopping at every step, including between the two checkpoints, ends in a
  complete import or none after the next open.
- The source tree is byte-identical before and after, with the same timestamps.
- A second import of the same folder adds no items, including after a saved
  picture's item has had metadata written into it and has been converted.
  After a new edit in the source, the changed pictures are listed and not
  skipped silently.
- A legacy `Originals` folder holding matched originals and one unmatched file
  imports the matched ones as originals and the unmatched one as a picture.
- An import that overlaps a Save to Disk in the same folder never yields a
  saved picture with its saved edits still listed as waiting.
- A folder that holds Picasa edits and a file that is not Preferred imports as
  three entries in order. An item that has both a kept original and a
  conversion still reverts to the file from the originals folder.

Decision 0017 records the states, the two checkpoints, the treatment of
unsaved edits, and what is kept, before BL9 starts.

## 12. Unknowns and pimio's conservative answer

| Unknown | Answer |
| --- | --- |
| Whether a file in an originals folder with no picture was deleted on purpose | Do not import by default; list it (state 8) |
| A picture changed by another program after Picasa saved it | Import as saved (state 3) |
| An originals-folder section whose file is missing | Ignore the section; classify by what exists |
| Which crop key Picasa honours (non-destructive §10.7) | Use the chain's last `crop64` when the `crop=` key agrees with it. Where they differ, or the key is missing, keep both as raw tokens and show the badge: the one measurement points to the key (filters §2.4). |
| The unit of video trim points (ini §14.4) | Keep raw |
| How large a two-checkpoint import can be | Spike S5 |

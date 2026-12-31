# Media capabilities and format conversion

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md) and
> covers [#121](https://github.com/dtmland/pimio/issues/121). The increments
> are [BL8](pimio-v1-implementation.md#increment-bl8--capability-labels-and-operations-per-mode)
> and [BL10](pimio-v1-implementation.md#increment-bl10--format-conversion-121).
> Conversion uses the item model in
> [Library storage and history](library-storage-and-history.md#4-items-versions-and-relationships).

## 1. Summary

- pimio works out **what it can do with each file** from what its own
  components can do, and never from a hand-kept list of formats.
- Each file gets one **label** that sums this up: Preferred, Supported,
  View-only, or Not viewable. The label explains; it does not decide. Every
  command is enabled by its own capability and says why when it is not.
- **Advanced processing does not require conversion.** Where pimio cannot work
  on an original directly, it works on a disposable copy it generates.
- **Conversion is always the user's choice.** In Browser mode it makes a copy.
  In a library it replaces the item's bytes in one history step, and the
  original stays reachable.
- **Import never converts.**

## 2. Capabilities are computed for each file

| Capability | Meaning | What decides it |
| --- | --- | --- |
| Listed | pimio treats the file as a photo or video | Today, its extension is on pimio's list, or libumm says it can read the file (`scanner.cpp:58,309`). BL8 adds a check by the renderers for files neither recognizes. |
| Viewable | A thumbnail and a preview can be made | The renderers: Qt's image readers with the bundled plugins, and Qt Multimedia for video. Known only by trying, so the result is cached. |
| Metadata readable | Its metadata can be shown | libumm |
| Metadata writable | Canonical properties can be changed | libumm's access report for that file: in the file, in a sidecar, or not at all, with a reason. The detail view already shows this. |
| Editable | Rotate and crop for images; trim for video (Increment 10) | The recipe renderer can decode the file |
| Savable in place | Browser mode's Save to Disk can rewrite it | An encoder for its format, and libumm metadata transfer ([U19](libumm-upstream-requests.md#request-status)) |
| Convertible | It can be the source or the target of a conversion | A decoder, or an encoder, that pimio ships and may distribute |

Under [decision 0008](../decisions/0008-libumm-metadata-engine.md) pimio keeps
no metadata format table of its own. The same holds here for every capability:
the answer comes from asking the component. A **capability report** test runs
the fixture corpus through this logic and prints the resulting table, so the
supported formats are documented by the build, not by hand.

## 3. Labels

#121 proposes three categories. This design keeps them, defines them by
capabilities, and adds a fourth for files pimio lists but cannot show.

| Label | Definition | The user can |
| --- | --- | --- |
| **Preferred** | Supported, with metadata written into the file itself, in a format on the preferred list (section 8) | Do everything pimio offers, with no working copy needed for processing |
| **Supported** | Viewable, and at least one kind of change applies: metadata, or edits | Make the changes that apply. The inspector says which. |
| **View-only** | Viewable, but no change applies | Look, export, and import it |
| **Not viewable** | Listed, but no renderer can decode it | Keep it safe in a library, see its metadata where libumm can read it, and open it in another program |

**How labels are shown** (#121 asks how to mark media so that unavailable
operations make sense):

- **Tiles** carry a badge only for the exceptions: View-only and Not viewable.
  Most files are Supported or Preferred and stay unmarked.
- **The inspector** shows the type and label on one line, for example "WMV
  video — View-only", with a short reason and a list of what can and cannot be
  done.
- **A command that does not apply** is disabled and gives its reason in a
  tooltip, for example "This file type cannot store a description".
- **A filter** finds View-only and Not viewable files.
- **The import summary** counts files by label.

## 4. What each mode does

| | Browser mode | Library mode |
| --- | --- | --- |
| Files shown | Everything listed as media. Other files are counted in the folder header. | Everything imported |
| Types accepted | Not applicable | Every listed type, whatever its label. #121 asks whether a library should accept only some types: no. A library is where media is kept safe, and refusing a type would force users to keep a second archive. Files that are not media are skipped and reported. |
| Advanced processing (groups, faces, scene detection) | No | Yes. It needs a stable identity and an index of the whole collection ([operations per mode](browser-and-library-modes.md#55-what-each-mode-can-do)). |
| Conversion | Only when asked; makes a copy; suggests a library | Only when asked, or after an import if the library is set to; replaces the item's bytes |

## 5. Advanced processing does not force conversion

#121 notes that analysis may prefer modern formats, and that older ones might
need temporary conversions or expensive streaming. Making users convert their
archive so that pimio can analyse it would put pimio's convenience ahead of
their originals.

Instead, a processing feature reads a **working copy** of the item: the
original when it is Preferred, and otherwise a reduced copy that pimio
generates. Working copies are derived data, like thumbnails: stored per
library outside Lore, rebuildable, and safe to delete. So processing is
limited to Library mode, not by format, and "Preferred" means "needs no
working copy".

No processing feature exists yet. This section states the rule they must
follow; it adds no deliverable to this stream.

## 6. Conversion

Conversion re-encodes a file into another format. It can make a View-only file
Supported, a Supported file Preferred, or a large file smaller.

| | Browser mode: **Convert a Copy…** | Library mode: **Convert…** |
| --- | --- | --- |
| Result | A new file beside the original | The same item, with new current bytes |
| What is converted | The file as stored, not how it looks with its unsaved edits | The item's current bytes |
| Unsaved edits | The picture's `.picasa.ini` section is copied to the new name, so the copy shows the same edits and they stay reversible. A kept original is not copied. | The recipe stays on the item |
| The file before | Untouched, with its `.picasa.ini` data | Reachable: Restore the state before conversion, Revert to Original, and Export Original |
| History | None | One checkpoint for the whole selection |
| Suggestion | "A library keeps the original for you and remembers the conversion" | None |

To get a file that *looks* like the edited picture, with the edits written into
it, the command is Export, not Convert.

Rules for both:

1. **Asked for, never automatic.** Browser mode never suggests converting
   until the user chooses the command. A library converts after imports only
   if its settings say so, and that option is off by default.
2. **Not part of import.** Import brings files in exactly as found, so every
   original is in history before anything replaces it. A conversion that
   follows an import is a separate job with its own checkpoint. This is Q17.
3. **Geometry and timing are kept.** Frame size, orientation, duration, and
   frame rate do not change, so edit recipes still apply. Resizing belongs to
   export. A conversion that cannot keep them is refused.
4. **Metadata is carried by libumm.** The capture time must read back
   unchanged, so an item never moves on the timeline because it was
   converted.
5. **The result is checked.** It must decode, and its canonical metadata is
   read back and compared.
6. **Files already in a preferred format are left alone** unless the user
   insists. Re-encoding one lossy format into another loses quality each time.
7. **Refused, with a reason:** files that are Not viewable (nothing can decode
   them); RAW files (export a rendered copy instead); and files with more than
   one frame or stream that the target cannot hold, such as animations.
8. **Prepared outside Lore's staging area**, like an import, with progress,
   cancel, a space check, and the same recovery rules
   ([storage](library-storage-and-history.md#62-one-checkpoint-prepared-outside-lores-staging-area)).
   Before the commit, each item is checked against the state it was converted
   from. If its bytes or metadata have changed since, for example through a
   Save, that item is converted again or left out and reported. A conversion
   never overwrites a change it did not see.

## 7. Conversion in history

#121 gives the example: convert a WMV to MP4, remove the WMV, make further
edits to the MP4, and still be able to return to the WMV. It names two ways to
record that. With the
[item model](library-storage-and-history.md#4-items-versions-and-relationships)
neither is needed as stated:

- pimio does not track "an extensionless object", and does not keep the WMV
  and MP4 as two files joined by a relationship.
- It tracks the **item**. The item's record has a stable id and points at its
  current file. Converting replaces that file, in one checkpoint, "Converted
  1 video to MP4". The record gains an earlier-state entry: "before conversion
  to MP4", with the checkpoint that holds the WMV, its fingerprint, and its
  format.
- Later edits to the MP4 are ordinary checkpoints on the same item.
- **Restore** the state before conversion makes the WMV current again, exactly
  as it was, as a new checkpoint.
- **Revert to Original** goes back further where there is further to go: to
  the bytes as imported, keeping the item's metadata where they can hold it
  ([revert rules](library-storage-and-history.md#4-items-versions-and-relationships)).
  In this example the WMV is also the original.
- **Export Original…** copies it out without changing anything.

Inside the library the two files do have different names, as #121 expects. The
record is what ties them together.

**Cost.** The working copy holds only the current file. Lore's store keeps
both, so a conversion adds the size of the new file
([storage costs](library-storage-and-history.md#3-what-storage-costs)).

**With Picasa import.** An item may have an original, a state saved in Picasa,
and then a conversion. Each is one entry in the item's history, and the origin
is always the true original
([Picasa import](picasa-library-import.md#10-conversion)).

## 8. Preferred formats and conversion targets

A format is **preferred** when all four hold in the build the user is running:

1. pimio decodes it on every platform with components it ships;
2. libumm writes its canonical metadata into the file;
3. pimio can encode it, so it can be a conversion target and be saved in place;
4. pimio may distribute that decoder and encoder.

This makes the preferred list a result of the build. It is published by the
capability report, and it grows as components are added.

**Where the build stands** ([dependency list](../dependency-bom.md)):

- Images decode through Qt and the bundled WebP, AVIF, and HEIC plugins. AVIF
  and HEIC are decode-only. Only Qt's own image writers can encode.
- Video decodes through Qt Multimedia. **pimio ships no video encoder.** FFmpeg
  and x264/x265 are listed as candidates with patent questions attached.
- No RAW decoder is integrated.

So today's preferred list can hold some image formats and **no video format**.
Video conversion, the case #121 leads with, needs an encoder first. Spike S8
evaluates two routes: Qt Multimedia's own recorder, which since Qt 6.8 accepts
frames from the application (`QVideoFrameInput`), and a bundled FFmpeg run as a
separate program, the way ExifTool is. Which codecs pimio may ship is a legal
and product decision. This is Q18.

**Each library chooses its targets** from the preferred list: by default one
for images and one for video. They are stored in the library, so they travel
with it. Changing them affects only later conversions.

**Delivery in two steps.** Image conversion, Convert a Copy, library targets,
and conversion in history are BL10a. Video conversion is BL10b. It shares its
encoder with Increment 10's video export, so it follows that increment, and it
is still required before 1.0 (Q6). If Q18 rules out every encoder, dropping
video conversion is the maintainer's decision, not a silent omission.

## 9. Spikes, decisions, and questions

- **S8, conversion:** run early, because Increment 10's video export needs the
  same answer. The two encoder routes on all three platforms; quality,
  speed, and size on fixture clips; rotation, variable frame rate, and audio;
  metadata carried through libumm with the capture time unchanged; what a
  reduced working copy costs to make.
- **Decision 0014** records the capability model, the label definitions, the
  preferred-format criteria, the conversion rules, and how a conversion appears
  in history.
- **Open:** [Q17 and Q18](browser-and-library-modes.md#14-open-questions-and-defaults).

## 10. Risks

| Risk | Mitigation |
| --- | --- |
| No video encoder is cleared for distribution | S8 and Q18 early; image conversion (BL10a) does not wait; dropping video conversion needs the maintainer's decision |
| A conversion overwrites a change made while it was running | Each item is checked against the state it was converted from before the commit |
| Conversion loses metadata the canonical set does not cover | The original stays reachable; the result is compared; the summary lists what was not carried |
| A converted item moves on the timeline | Capture time is checked after every conversion; a mismatch fails that item |
| Platform codecs differ, so "viewable" differs between machines | Capability is computed where pimio runs and never stored in the library |
| Labels are read as a quality judgement | Wording explains what the user can do, not what the file is worth |
| Conversion grows the library | The confirmation shows the space needed ([storage](library-storage-and-history.md#3-what-storage-costs)) |

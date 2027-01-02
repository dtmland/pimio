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
  View-only, or Not viewable. Every command is enabled by its own capability
  and says why when it is not.
- **Advanced processing does not require conversion.** Where pimio cannot work
  on an original directly, it works on a disposable copy it generates.
- **A library converts on import, but only what is not Preferred** (Q17). The
  originals go into history first, so each stays reachable. A file that is
  already Preferred is never re-encoded.
- **Everywhere else, conversion is the user's choice.** In Browser mode it
  makes a copy. In a library it replaces the item's bytes in one history step.
- **pimio uses the best codecs** (Q18). Patent questions do not limit the
  choice, and spike S8 chooses on merit.
- **HEIC/HEIF and AVIF handling and encoding are required** on all supported
  platforms. Patent concerns do not remove either format from scope.

## 2. Capabilities are computed for each file

| Capability | Meaning | What decides it |
| --- | --- | --- |
| Listed | pimio treats the file as a photo or video | Today, its extension is on pimio's list, or libumm says it can read the file (`scanner.cpp:58,309`). BL8 adds a check by the renderers for files neither recognizes. Content decides where a name misleads: a Picasa movie project is named `.mxf` and holds XML. |
| Viewable | A thumbnail and a preview can be made | The renderers: Qt's image readers with the bundled plugins, and Qt Multimedia for video. Known only by trying, so the result is cached. |
| Metadata readable | Its metadata can be shown | libumm |
| Metadata writable | Canonical properties can be changed | libumm's access report for that file: in the file, in a sidecar, or not at all, with a reason. The detail view already shows this. |
| Editable | Rotate and crop for images; trim for video (Increment 10) | The recipe renderer can decode the file |
| Savable in place | Browser mode's Save to Disk can rewrite it | An encoder for its format, and libumm metadata transfer ([U19](libumm-upstream-requests.md#request-status)) |
| Convertible | It can be the source or the target of a conversion | A decoder, or an encoder, that pimio ships |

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
| **Preferred** | Supported, decoded by pimio's own components on every platform, with metadata written into the file itself (section 8) | Make every change that applies to its type. Processing reads it directly, and an import leaves it as it is. |
| **Supported** | Viewable, and at least one kind of change applies: metadata, or edits | Make the changes that apply. The inspector says which. |
| **View-only** | Viewable, but no change applies | Look, export, and import it |
| **Not viewable** | Listed, but no renderer can decode it | Keep it safe in a library, see its metadata where libumm can read it, and open it in another program |

A label explains what the user can do, and every command is still enabled by
its own capability. The label decides one thing: a library converts on import
the files that are not Preferred, where it can
([section 6.1](#61-conversion-on-import-q17)).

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
- **The import confirmation and summary** count files by label, and say which
  will be converted and to what.

## 4. What each mode does

| | Browser mode | Library mode |
| --- | --- | --- |
| Files shown | Everything listed as media. Other files are counted in the folder header. | Everything imported |
| Types accepted | Not applicable | Every listed type, whatever its label. #121 asks whether a library should accept only some types: no. A library is where media is kept safe, and refusing a type would force users to keep a second archive. Files that are not media are skipped and reported. |
| Advanced processing (groups, faces, scene detection) | No | Yes. It needs a stable identity and an index of the whole collection ([operations per mode](browser-and-library-modes.md#55-what-each-mode-can-do)). |
| Conversion | Only when asked; makes a copy; suggests a library | On import, for files that are not Preferred (Q17), and when asked; replaces the item's bytes |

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

| | Browser mode: **Convert a Copy…** | Library mode: on import, and **Convert…** |
| --- | --- | --- |
| Starts | Only when the user chooses the command | With an import, for files that are not Preferred (section 6.1); or when the user chooses the command |
| Result | A new file beside the original | The same item, with new current bytes |
| What is converted | The file as stored, not how it looks with its unsaved edits | The item's current bytes |
| Unsaved edits | The picture's `.picasa.ini` section is copied to the new name, so the copy shows the same edits and they stay reversible. A kept original is not copied. | The recipe stays on the item |
| The file before | Untouched, with its `.picasa.ini` data | Reachable: Restore the state before conversion, Revert to Original, and Export Original |
| History | None | One entry for the whole import or selection, with Undo Conversion |
| Suggestion | "A library keeps the original for you and remembers the conversion" | None |

To get a file that *looks* like the edited picture, with the edits written into
it, the command is Export, not Convert.

### 6.1 Conversion on import (Q17)

The maintainer decided (Q17) that an import converts, **but only files whose
format is not already Preferred**. #121 gives the aim: modern formats that suit
processing and stay compatible.

- **What is converted.** A file that is not Preferred, that pimio can decode,
  and for which the library has a [target](#8-preferred-formats-and-conversion-targets).
  Today that means the types whose metadata libumm can write only into a
  sidecar, such as AVI, ASF (WMV), MKV, and BMP
  ([libumm limits](libumm-upstream-requests.md#backend-constraints)), and
  files that only a platform's own codecs can decode.
- **What is left alone.** Every Preferred file, whatever its age, size, or
  codec. Preferred does not mean newest: a JPEG is Preferred, and re-encoding
  a good file into a newer codec would lose quality to save space. Files that
  already match the selected target, including non-Preferred HEIC or AVIF,
  are also left alone and listed in the summary. Files that rule 7 refuses
  are imported as they are and listed in the summary.
- **Originals first.** Every file is imported exactly as found and committed
  ([import design](library-storage-and-history.md#6-import)). Only then does
  the conversion replace the bytes of those items, as a second history entry:
  "Converted 312 videos from Pictures/2024 to MP4". Each original is therefore
  in history before anything replaces it, and Revert to Original, Export
  Original, and Undo Conversion all work. A
  [Picasa folder](picasa-library-import.md#10-conversion) can import as three
  entries: originals, Picasa's edits, and the conversion.
- **The import is complete without it.** The first entry makes the import
  durable. Converting video can take hours, so the conversion then runs as a
  job of the same import, with progress, Pause, and Cancel, and commits once
  at its end. Cancel asks whether to keep the files already converted. If
  pimio stops part-way, nothing is committed and every item keeps its own
  format; the finished files wait in the working folder, and pimio offers to
  continue on the next start. Until an item is converted it shows in its own
  format, with its ordinary label.
- **Shown before it starts.** The import confirmation says how many files will
  be converted, from which formats to which, and the space and rough time this
  adds. It offers **Keep original formats** for this import (default B20), and
  the library's settings hold the default.
- **Decided by the build, not by a fault.** A file does not become "not
  Preferred" because a backend is missing on this computer. If libumm reports
  that ExifTool is unavailable, pimio says so and converts nothing on that
  ground.
- **Delivery.** Import arrives in BL7a, before any encoder. Until BL10a
  (images) and BL10b (video) turn conversion on, an import brings every file
  in as it is and its summary lists the files a later version would convert.
  Convert… can convert them afterwards.

### 6.2 Rules

For every conversion:

1. **In a library, on import or on request. In Browser mode, only on
   request.** Browser mode never suggests converting until the user chooses
   the command.
2. **After the original is safe, never instead of it.** In a library the
   bytes being replaced are already in history. In Browser mode the original
   file is left untouched and the result is a copy.
3. **Geometry and timing are kept.** Frame size, orientation, duration, and
   frame rate do not change, so edit recipes still apply. Resizing belongs to
   export. A conversion that cannot keep them is refused.
4. **Metadata is carried by libumm.** The capture time must read back
   unchanged, so an item never moves on the timeline because it was
   converted.
5. **The result is checked.** It must decode, and its canonical metadata is
   read back and compared.
6. **Files that are already Preferred are left alone** by an import. On
   request the user may still convert one, after a warning: re-encoding one
   lossy format into another loses quality each time.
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
9. **No more loss than the change of format needs.**
   - Where only the container is unsuitable and the streams inside are
     already in a target codec, pimio moves them into the new container
     without re-encoding, if the encoder route allows it (S8).
   - A lossless source gets a lossless encoding, and pimio compares the
     decoded pixels of the two.
   - A lossy source is encoded at a quality S8 sets for each target so that
     the difference is not visible. Its original stays in history either way.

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
- **Undo Conversion**, on the history entry, restores every item of that
  conversion in one new checkpoint, and asks about items changed since. It
  matters most for conversions that an import started.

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

**A file is Preferred** when both of these hold in the build the user is
running:

1. pimio decodes it on every supported platform with components it ships. It
   then looks the same on any computer, and processing can read it directly;
2. libumm writes its canonical metadata into the file itself, with no sidecar.

For a video, "format" means the container together with the codecs of its
streams. An MP4 file is Preferred only if pimio also decodes what is inside
it.

**A Preferred format is also a conversion target** when pimio ships an encoder
for it. HEIC/HEIF and AVIF are required image conversion targets even if
libumm's metadata support means they do not meet the Preferred definition.
The same encoder is what lets Browser mode's Save to Disk rewrite a file of
that format, once metadata transfer is available.

Both lists are a result of the build. The capability report publishes them,
and they grow as components are added.

**Why "Preferred" no longer requires an encoder.** While the label only
explained, it did no harm to require one. Q17 makes the label decide what an
import converts. A format can be suitable for processing without being
encodable by the build. #121 describes Preferred as formats "suited to
advanced processing", which is about reading a file, not writing one. Being
a target is therefore a separate property (default B21). HEIC/HEIF and AVIF
must still meet both criteria to be Preferred; the answer depends on libumm's
embedded-write capabilities and pimio's
[storage policy](libumm-upstream-requests.md#backend-constraints).

**Where the build stands** ([dependency list](../dependency-bom.md)):

- Images decode through Qt and the bundled WebP, AVIF, and HEIC plugins. AVIF
  and HEIC are decode-only. Only Qt's own image writers can encode, so the
  image targets today are the Preferred formats among those they write.
- Video decodes through Qt Multimedia. **pimio ships no video encoder**, so
  there is no video target yet. FFmpeg and x264/x265 are listed as candidates.
- No RAW decoder is integrated.

Video conversion, the case #121 leads with, therefore needs an encoder first.

**Which codecs (Q18).** The maintainer decided that pimio uses the best
codecs, and that patent concerns are set aside. Spike S8 therefore chooses on
merit:

- **Candidates:** H.264, HEVC (H.265), and AV1 for video; AAC and Opus for
  audio; in an MP4 container. H.264 plays almost everywhere. HEVC and AV1 give
  the same quality in a smaller file and ask more of the hardware.
- **Criteria:** quality at a given size; whether the result plays on the
  supported platforms and on the devices people share with; encoding speed,
  with and without hardware help; whether libumm writes canonical metadata
  into the result; and whether streams can be moved without re-encoding.
- **Routes:** Qt Multimedia's own recorder, which since Qt 6.8 accepts frames
  from the application (`QVideoFrameInput`), and a bundled FFmpeg run as a
  separate program, the way ExifTool is.
- **One limit remains, and it is about licences, not patents.** pimio's
  binaries are conveyed under GPL-3.0
  ([decision 0008](../decisions/0008-libumm-metadata-engine.md)), so an
  encoder's own licence must be compatible with it. The dependency list
  records x264 and x265 as compatible. Each encoder is still a new dependency
  with its own review, notices, and source.
- **Still images are required too.** HEIC is coded with HEVC and AVIF with
  AV1. S8 determines whether the same components can encode both, or chooses
  other suitable encoders. Both must be shipped as image targets on all three
  platforms in BL10a; Save to Disk also needs metadata transfer
  ([other formats](picasa-browser-editing.md#other-formats-q11)).

**Each library chooses its targets** from the conversion targets: by default
one for video and one for images, set to the best the build offers. They are
stored in the library, so they travel with it. Changing them affects only
later conversions.

**Delivery in two steps.** Image conversion, Convert a Copy, library targets,
conversion on import, and conversion in history are BL10a. Video conversion is
BL10b. It shares its encoder with Increment 10's video export, so it follows
that increment, and it is still required before 1.0 (Q6). If S8 finds no
encoder that can be built and shipped on all three platforms, dropping video
conversion is the maintainer's decision, not a silent omission.

## 9. Spikes, decisions, and questions

- **S8, conversion:** run early, because Increment 10's video export needs the
  same answer. The two encoder routes on all three platforms; the candidate
  codecs of section 8, compared on its criteria with fixture clips; rotation,
  variable frame rate, and audio; moving streams without re-encoding; metadata
  carried through libumm with the capture time unchanged; the quality setting
  for each target; what a reduced working copy costs to make; and how to
  ship HEIC/HEIF and AVIF still encoders on all three platforms.
- **Decision 0014** records the capability model, the label definitions, what
  makes a file Preferred and a format a target, the codecs S8 chooses, the
  conversion rules including conversion on import, and how a conversion
  appears in history.
- **Decided:** [Q17 and Q18](browser-and-library-modes.md#2-maintainer-decisions).
  Defaults B20 and B21 follow from Q17 and are
  [listed with the others](browser-and-library-modes.md#14-open-questions-and-defaults).

## 10. Risks

| Risk | Mitigation |
| --- | --- |
| An encoder cannot be built and shipped on all three platforms | S8 early. Patent concerns do not limit codec choice. HEIC/HEIF and AVIF encoding is required in BL10a; dropping video conversion needs the maintainer's decision. |
| An import converts a file the user wanted kept as it was | The confirmation shows what will be converted and offers Keep original formats; the original stays in history; Undo Conversion restores a whole step |
| Conversion on import makes a large import slow | The import is complete and durable before conversion starts; conversion runs as a job that can be paused, cancelled, and continued |
| "Not Preferred" is decided by a fault, such as a missing backend | Decided by what the build can do; a missing backend is reported and converts nothing |
| A conversion loses quality | Lossless sources stay lossless and are compared pixel for pixel; streams are moved without re-encoding where possible; S8 sets the quality for lossy targets |
| A conversion overwrites a change made while it was running | Each item is checked against the state it was converted from before the commit |
| Conversion loses metadata the canonical set does not cover | The original stays reachable; the result is compared; the summary lists what was not carried |
| A converted item moves on the timeline | Capture time is checked after every conversion; a mismatch fails that item |

## 11. Media Metadata Classification

**Proposed feature, not implemented.** Classification describes the evidence
in a photo or video's metadata, not its format, age, quality, or capability
label. It helps identify Library **Groups of Interest** (#122) and prioritize
[Time Travel](custom-order.md#52-library-mode-time-travel) repair. It never
changes metadata or automatically chooses timestamps.

Keep the provisional vocabulary small:

| Classification | Meaning | Repair guidance |
| --- | --- | --- |
| **Legacy** | Sparse, incomplete or uncertain capture-time/location evidence, often associated with scans, older cameras, stripped downloads or prior manual assignments | Candidate for review and, where needed, estimated day/sequence repair |
| **Modern** | Rich, internally consistent capture metadata, especially a precise datetime with offset and supporting location/device evidence | Protect reliable timestamps; do not target for synthesis by default |
| **Unknown** | Insufficient, conflicting or unavailable evidence to justify either label | Ask for review; do not treat uncertainty as permission to synthesize |

These are working names, not proven provenance. Missing GPS alone does not
make media Legacy: a modern camera may omit location or a user may remove it.
Rich metadata does not prove camera authorship, and the presence of an editor
tag does not prove a timestamp was manually set. Classify the metadata as a
whole, with confidence and explainable evidence, not by extension, capture
year, one missing field, or a guessed device. Backend failures must appear as
unavailable evidence, not as sparse metadata.

Request this behavior from libumm as
[U20](libumm-upstream-requests.md#u20--metadata-evidence-classification):
cross-media canonical datetime and location, precision/offset availability,
technical capture context, and provenance where libumm can actually establish
it. libumm owns the analysis; pimio displays its result and uses it as a
ranking/filter input. Do not implement a local tag-based classifier while
waiting. Until upstream delivers it, explicit Time Travel and timestamp tools
remain usable with manual review, without automatic classification.

The Library inspector shows the label, confidence and reasons. Groups of
Interest combine that evidence with time/location gaps and sequence anomalies
to suggest reviewable groups. A Legacy label is not itself a repair order;
Modern exceptions remain repairable after explicit confirmation. Recompute
classification after metadata changes; the projection is a disposable view,
not the only record of user-confirmed estimated timestamps.
The inspector and Groups of Interest separately annotate known pimio estimates
from durable history. This is edit provenance, not a local reclassification:
an upstream Modern label does not turn a known estimate into camera evidence.
Time Travel consults both and never treats estimates as reliable fixed anchors
solely because they are now precise. Before U20 is available, Groups of Interest
can use existing time/location review signals but show classification as
unavailable, not invent a Legacy label.

**Acceptance:** representative photos and videos cover sparse scans, older
cameras, rich smartphone captures, privacy-stripped location, manually edited
dates, partial dates, conflicts and missing backends. Check explainability,
uncertainty and cross-media consistency. Classification and group suggestions
write nothing; Modern and Unknown items receive no automatic synthesis.
| Platform codecs differ, so "viewable" differs between machines | Capability is computed where pimio runs and never stored in the library |
| Labels are read as a quality judgement | Wording explains what the user can do, not what the file is worth |
| Conversion grows the library | The confirmation shows the space needed ([storage](library-storage-and-history.md#3-what-storage-costs)) |

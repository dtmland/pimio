# Library storage and history

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md) and
> covers [#120](https://github.com/dtmland/pimio/issues/120). It also defines
> the item model that [Picasa import](picasa-library-import.md) (#119) and
> [format conversion](media-capabilities-and-conversion.md) (#121) build on.
> The increments are
> [BL7 and BL0's spikes S5 and S6](pimio-v1-implementation.md#increment-bl7--library-import-timeline-and-history).

## 1. Answers to #120 in brief

| Question in #120 | Answer | Section |
| --- | --- | --- |
| What is a library? | One movable folder, `<name>.pimio`, holding a Lore repository with the media inside it. Already decided ([0005](../decisions/0005-managed-versus-referenced-originals.md), Q12). | 2 |
| How much space does it take? | About twice the imported size, measured. Later changes add to that; how much depends on the change. | 3 |
| Does keeping history for revert double the storage again? | No. An earlier version costs space only in Lore's store, never a second working copy. | 3 |
| Commit on import, or defer untouched media? | Commit on import, always, as one checkpoint. | 6 |
| Must pimio fetch objects that a clone did not check out? | Not for current media. Only earlier versions load lazily, and only in a cloned library. | 7 |
| Thumbnails first, full media on demand? | A later, server-era feature. The item model leaves room for it. | 7 |
| How do Picasa's saved edits and format conversion fit one history? | An item keeps one identity while its bytes are replaced. The record names the earlier states. | 4 |

## 2. What a library is on disk

Paths are from the code (`library_manager_storage.cpp`,
`lore_durable_store_private.h`, `scanner.cpp:30`).

```
Family.pimio/                       the library folder (Q12)
  store/
    .pimio-writer.lock              one process writes at a time
    repository/                     Lore's working copy
      records/…/<item>.json         one record per item, and the library descriptor
      originals/<aa>/<item>/<content>.<ext>
                                    each item's current bytes
      .lore/                        Lore's immutable store: every committed version
    staging/                        changes on their way into a checkpoint
  import/<import-id>/               a running import's prepared files (new; section 6)
```

- **Durable:** everything under `store/repository`. Moving, backing up,
  restoring, or promoting a library carries all of it.
- **Rebuildable:** the SQLite projection, the job queue, and thumbnails. They
  live in the user's application data and cache folders, keyed by library id,
  and can be deleted at any time.
- **A file's path inside the library does not identify it.** The path is built
  at import from the item id, a hash of the content, and the extension. A
  metadata save then rewrites the file in place under the same path
  (`metadata_edit_service.cpp`), while a change of format needs a new one. So
  the same path can hold different content at different checkpoints, and one
  item can have different paths over time. The item's *record* is what stays
  put, and an earlier version is found by a checkpoint together with the path
  the record had then.

## 3. What storage costs

[Decision 0005](../decisions/0005-managed-versus-referenced-originals.md)
measured the baseline with a 256 MiB file on LORE 0.9.0, and the gate still
passes on 0.14.0:

- One file rests at **2.0017 times** its size: one copy in the working copy,
  one in Lore's store.
- The same content at a second path adds a second working copy but only 0.12%
  to the store.
- A commit that changes only a record adds about 5 KiB.
- A backup is a second complete copy, so a library and its backup together
  take about four times the imported size.

That confirms #120's estimate of "around twice" as the baseline. What happens
after import depends on the operation:

| Operation on an item of size S | Working copy | Lore's store | Basis |
| --- | --- | --- | --- |
| Import | +S | +S | Measured |
| Change the record only (recipe, organization) | 0 | about 5 KiB per checkpoint | Measured |
| Write metadata into the file | 0 | between almost nothing and +S | **Not measured.** It depends on whether Lore shares unchanged parts of the file with the old version. Spike S6. |
| Replace the bytes with a different file of size R (a state saved in Picasa, a conversion) | R − S | +R | Follows from the model; S6 confirms |
| Remove the item | −S | 0 | History keeps the bytes |

**Revert and the "twice" estimate.** #120 asks how "revert need not double
storage" fits with "about twice the imported size". Both hold. Twice is the
baseline. An earlier version kept for revert is stored once, in Lore's store,
and never as a second working copy. Each replaced file does add its own size to
the store.

**Example.** Import 100 GB: the library takes about 200 GB. Convert 20 GB of old
video into 8 GB of MP4: the working copy shrinks by 12 GB and the store grows by
8 GB, for 196 GB in all, with every original still recoverable. The figures
are the same whether the import converts that video (Q17) or the user does
later.

**The unmeasured case matters.** Timestamp repair (Increment 9) writes metadata
into many files at once. If Lore stores each rewritten file whole, repairing
every item in a 100 GB library adds up to another 100 GB. S6 measures this
before BL7, and the result decides whether batch metadata writes need a
warning, a space check, or a different approach.

**Space checks.** Every operation that adds bytes (import, conversion, batch
metadata writes) estimates what it needs from this table, checks free space
first, and shows the number in its confirmation. The size of a converted file
is not known until it is made, so an import that will convert shows an
estimate, and checks again before the conversion starts.

**Shrinking a library.** Lore's store keeps every version, so it only grows.
Removing or replacing an item frees its space in the working copy and nothing
in the store, and pimio reports the two figures separately. Whether LORE can
prune history is not known; S6 records what it finds, and a question goes to
the [LORE tracker](lore-upstream-issues.md) if nothing exists.

## 4. Items, versions, and relationships

#119 (a Picasa original replaced by a saved edit), #121 (a WMV replaced by an
MP4), and metadata written into a managed file are the same situation: **an
item's bytes are replaced, and the earlier bytes must stay reachable.** One
model covers all three.

**An item is one identity.** Its record (`MediaRecord`) has a stable id. The
record points at the item's current bytes and holds its metadata and edit
recipe. Albums, ordering, and every other reference use the id, so they survive
any change to the bytes.

**Replacing is not adding.**

| The operation… | Result | Examples |
| --- | --- | --- |
| **replaces** what the item is | The same item, with new current bytes. The earlier bytes stay in history. | Metadata written into the file; a state saved in Picasa (#119); conversion (#121); Revert to Original |
| **adds** something beside it | A new item, linked to its source by the existing `DerivativeRelationship` | Export a copy; a clip cut from a video; a duplicate |

This answers #121's two alternatives. pimio does not track "an extensionless
object", and it does not show a WMV and an MP4 as two items. The item's record
is the continuous thread. The file it points to may change name and format
from one checkpoint to the next.

**An item's bytes are every file that carries it.** That is the media file,
and its metadata sidecar where libumm keeps one. Origin, earlier states,
Revert, Restore, Export Original, conversion, and duplicate detection all
treat them as one unit. Otherwise restoring a picture while leaving a newer
sidecar beside it would not restore its metadata. Today a sidecar is stored as
a separate record next to its media file (`metadata_edit_service.cpp`), with
nothing that ties the two together; BL7c adds that tie.

**The record names its earlier states.** Finding an original should not mean
walking history. Each record carries:

- **Origin:** the import that brought the item in, and, for every file that
  import read for it, the fingerprint, size, format, and file name. That is
  the picture, and where they exist its kept original and its sidecar. This
  never changes, however the item changes later.
- **Earlier states**, one entry for each time an import replay, a conversion,
  or a revert replaced the bytes: the reason, the checkpoint in which those
  bytes were last current, their path at that checkpoint, and their
  fingerprint, format, and size. Ordinary metadata saves do not add entries;
  their versions remain in history.

With these, pimio can offer for any item:

- **Revert to Original:** a new checkpoint that makes the original picture
  current again and clears the recipe. Nothing is lost; the reverted state is
  itself in history.
  - **The item's metadata is kept by default.** Dates, keywords, and ratings
    are the user's organizing work, and reverting a picture should not undo
    them. pimio writes the item's current canonical metadata into the restored
    original through libumm, in the same checkpoint. The confirmation offers
    "Also discard metadata changes" for an exact return to the imported file.
  - Where the original's format cannot hold that metadata, the confirmation
    says so before anything changes.
- **Restore an earlier state** exactly as it was, metadata included.
- **Export Original…** copies out the exact imported bytes, without changing
  the library.

Browser mode's Revert is different on purpose: it restores the file exactly,
as Picasa's does, because there the kept original is the only record of the
earlier state.

**What the code has, and what it lacks.** Records, fingerprints, managed paths,
and derivative links exist. `DurableStore` can list checkpoints
(`history(limit)`), but it cannot list one item's versions or read a file as it
was at an earlier checkpoint. The LORE calls its adapter uses create, inspect,
and flush a repository; stage, unstage, and reset files; commit; list
revisions; and push (`lore_api.cpp`). None reads an earlier version. Spike S6
finds the LORE calls for both, and checks that an
earlier version still reads back byte for byte after a backup and restore, a
move, and a reopen.

**Fallback.** If S6 shows earlier versions cannot be read reliably, replaced
originals are kept as ordinary files inside the repository instead. That costs
a second working copy for each replaced item, and the choice returns to the
maintainer.

**Consequence for cloned libraries.** A clone of a promoted library has the
current bytes but fetches earlier versions only on request
([0006](../decisions/0006-local-first-lore-topology.md#history-hydration-and-retention)).
Revert to Original in a clone therefore needs the server, unless a later
feature keeps originals offline. This does not affect 1.0, where every
library is local and complete.

## 5. History is a list of operations

"LORE is invisible" ([vision](pimio.md#lore-is-invisible)): users see what they
did, never commits.

- **One checkpoint per user action.** This is already the
  [1.0 rule](pimio-v1.md#versioning-and-commit-strategy-lore-ground-truth).
- **Each checkpoint says what it was.** Today a checkpoint stores a message,
  author, application version, and parent, as JSON in the Lore commit message
  (`lore_durable_store_commit.cpp`). It gains a structured *operation*: its
  kind, an id, counts, and the source. History views read the operation and
  never parse messages.

| Operation | Shown as | Changes |
| --- | --- | --- |
| Create library, rename library | "Library created", "Renamed to Family" | The descriptor |
| Import | "Imported 5,000 items from Pictures/2024" | New items |
| Import, saved-in-Picasa step | "Kept 212 edits saved in Picasa" | Bytes of those items ([Picasa import](picasa-library-import.md#5-checkpoints)) |
| Save | "Changed 14 items" | Metadata, recipes |
| Time Travel | "Adjusted capture times of 14 items" | Canonical datetime edits and confirmed estimation provenance, never manual positions ([Time Travel](custom-order.md#52-library-mode-time-travel)) |
| Import, conversion step | "Converted 312 videos from Pictures/2024 to MP4" | Bytes and format of those items ([section 6.6](#66-conversion-follows-the-import)) |
| Convert | "Converted 312 videos to MP4" | Bytes and format |
| Revert, restore | "Reverted 3 items to their originals" | Bytes and recipes |
| Remove | "Removed 12 items" | Items leave the current state |
| Undo import | "Undid the import from Pictures/2024" | Removes that import's items |
| Undo conversion | "Undid the conversion of 312 videos" | Puts the earlier bytes back |

**What 1.0 shows.** A richer history browser is planned for after 1.0
([1.0 plan](pimio-v1.md#release-acceptance)). This stream delivers the minimum
that makes history usable:

- an item's history in the inspector, with Revert to Original, Restore, and
  Export Original;
- the library's recent operations, with Undo for an import and for a
  conversion.

## 6. Import

### 6.1 Commit on import

Every imported file is committed in the checkpoint that ends its import. #120
leans this way, and four things settle it:

1. **Decided already.** Managed originals are committed with their records
   (0005), and an import is one checkpoint (Q8).
2. **Identity.** An item needs a record and a history before it can be dated,
   edited, grouped, or reverted. "Deferred" items would be second-class.
3. **No surprise later.** Promotion and backup carry what is committed. A
   deferred area would mean a large hidden commit at promotion time.
4. **Simplicity.** Deferring needs a second storage area with its own rules
   for crashes, backups, and moves. The saving is temporary: timestamp repair
   alone touches most files soon after import.

### 6.2 One checkpoint, prepared outside Lore's staging area

Lore's staging area is shared, lives on disk, survives a crash, and is
committed whole. Library Save refuses while anything is staged, and Cancel
discards all of it (`lore_durable_store_commit.cpp`,
`metadata_edit_service.cpp`). A long import must not sit there.

1. **Plan.** List the sources, classify each file (section 6.4), and show a
   confirmation: how many items, how many skipped and why, which files will be
   converted afterwards (section 6.6), and the space needed.
2. **Prepare.** Copy each file into `import/<import-id>/` inside the library
   folder. Flush it, check it against its SHA-256, and read its metadata. A
   journal in that folder records progress.
3. **Commit.** Take the library's write queue. Check the prepared work
   against the library as it is now, because a Save may have landed since the
   plan was made: duplicates are looked for again, and anything prepared from
   an item that has since changed is redone or left out and reported. Then
   move the prepared files into staging (a rename on the same disk) and
   commit once. A Save waits only for this step.
4. **Finish.** Remove the working folder and report what happened.

**While it runs**, the incoming items appear straight away in an "Importing"
group at the top of the Library tab, drawn from the source files as Browser
mode draws them. This keeps what
[decision 0004](../decisions/0004-progressive-scan-and-thumbnail-retention.md)
protects: a large import never looks like an empty window.

**If it is interrupted**, the journal decides:

| Interrupted… | On the next open |
| --- | --- |
| before the commit | The working folder and any staged leftovers are removed. Nothing was added. pimio says so and offers to import again. |
| after the commit | pimio removes the working folder. |
| between the two checkpoints of a [Picasa import](picasa-library-import.md#5-checkpoints) | pimio completes the second checkpoint from the prepared files. |
| during the conversion that follows an import (section 6.6) | The import stands. Nothing of the conversion is committed. The files already converted are kept, and pimio offers to continue. |

Sources are never changed or deleted, and stay untouched until the commit
succeeds.

**Size.** One checkpoint may hold tens of gigabytes. Spike S5 measures time,
memory, and peak disk use. If LORE has a practical limit, large imports are
split into parts with a shared import id, and the maintainer confirms.

### 6.3 Each import leaves a record

An **import record** is stored beside the item records: the import's id, time,
source folders, and counts, and what was skipped and why. It gives history its
"Imported … from …" entry, makes Undo Import possible, and holds folder-level
data that belongs to no single item, such as
[Picasa folder data](picasa-library-import.md#7-nothing-is-silently-lost).

### 6.4 What an import accepts

| Found in the source | Result |
| --- | --- |
| A photo or video pimio lists as media, whatever its [capability label](media-capabilities-and-conversion.md#3-labels) | Imported. A library is a place to keep media safe, so nothing is refused for being view-only. |
| A file already in the library: its content matches a file an item was imported from (its origin lists them all) or the item's current bytes, and it brings no different edit data | Skipped and listed. "Import duplicates anyway" is offered. |
| The same content as a library item, but with different edit data (a `.picasa.ini` section, a star, or a sidecar that differs from what the item was imported with) | Never skipped silently. Listed apart as "same picture, different edits", with a choice: skip, or import as a separate item. |
| The same content twice within one import | Imported once if the edit data also match; otherwise as separate items. The other paths are listed. |
| A metadata sidecar beside a media file | Travels with its item, as libumm reports it. |
| Picasa edit data (`.picasa.ini`, `.picasaoriginals`) | Read and translated, never stored as files ([Picasa import](picasa-library-import.md)). Until BL9 delivers that, an import that finds such data says the edits will not be carried over, before anything is copied. |
| Anything else | Not imported; counted and listed. |
| A pimio library, or a folder inside one | Refused. |

### 6.5 Sources are not watched

Today a library is fed by `--library <folder>`: pimio scans the folder, copies
its files in, and watches it for changes (`main.cpp`, `library_session.cpp`).
The 1.0 plan described these as import roots. With two modes, that role
splits:

- **Browser mode** is the live view of folders.
- **Library mode** imports when asked.

The maintainer decided (Q16) that a library has no watched source folders in
1.0. BL7a retires `--library <folder>` and the watched-folder scan: a folder
path opens a Browser tab, and a library path opens a Library tab. The
[1.0 scope](pimio-v1.md#library-and-resilience) is changed to match. A
"watched folder that imports new files automatically" could return later as
its own feature.

### 6.6 Conversion follows the import

The maintainer decided (Q17) that an import converts the files that are not in
a Preferred format. The rules are in
[conversion on import](media-capabilities-and-conversion.md#61-conversion-on-import-q17).
For storage and history they mean:

- **The import commits first, exactly as found.** It is complete and durable
  before any conversion starts, so section 6.1 holds unchanged: every original
  is in history.
- **The conversion is the import's next step and its own history entry.** It
  is prepared and committed like any other conversion, through the library's
  write queue.
- **The import record remembers it:** that a conversion was planned, which
  files it covers, and whether it finished. An interrupted one can therefore
  be continued.
- **Cost.** Each converted item adds the size of its new file to the store,
  and its working copy changes from the old size to the new (section 3).
- **Undo.** Undo Import removes the import's items whether or not they were
  converted. Undo Conversion puts the earlier bytes back and keeps the items.

## 7. Loading and availability

- **1.0.** A library is local and complete. Every item's current bytes are in
  the working copy and every earlier version is in the store. Nothing needs to
  be fetched, and #120's worry about iterating objects does not arise.
- **Cloned libraries (after 1.0).** Decision 0006 measured this: a clone has the
  current view, and earlier versions arrive on request. So current media needs
  no extra fetching either.
- **Thumbnails first, full media on demand.** This belongs to the
  [server roadmap](pimio-v2.md). The model leaves room for it: a record already
  carries the fingerprint, size, kind, and metadata needed to list an item whose
  bytes are not present. Nothing in this stream may assume that an item's bytes
  are always local without going through the durable store.

## 8. Undo, revert, and removal in Library mode

| Situation | Mechanism |
| --- | --- |
| Edits not yet saved | Undo, Redo, and Cancel. Unsaved edits are held in memory (`MetadataEditService`) and are lost if pimio quits, so pimio asks before closing. |
| After Save | History only grows. Undoing means a new checkpoint that restores an earlier state: Revert to Original (which keeps metadata unless told otherwise), or Restore. |
| An import | Undo Import removes its items in one checkpoint. If some were changed since, pimio asks whether to keep those. |
| A conversion | Undo Conversion puts back the earlier bytes of its items in one checkpoint. If some were changed since, pimio asks whether to keep those as they are. |
| Remove from Library | One checkpoint. The item's working copy is freed; its bytes stay in the store, and pimio says so. Export first is offered. |

## 9. Spikes, decisions, and questions

- **S5:** one very large commit (10,000 items, several gigabytes): time, memory,
  and peak disk use.
- **S6:** earlier versions and store growth:
  - the LORE calls to list one item's versions and to read a file as of a
    checkpoint;
  - byte-for-byte reads after backup and restore, a move, and a reopen;
  - store growth after writing metadata into a large file, and after
    replacing a file;
  - whether LORE can prune history.
- **Decision 0012** records commit on import, one checkpoint per import, the
  working folder and its recovery rules, operations in checkpoints, the
  item model, datetime-edit history and estimation provenance. Library order
  is strictly chronological, not an arrangement. It revises 0004 for imports
  and builds on 0005.
- **Decided:** [Q16](browser-and-library-modes.md#2-maintainer-decisions)
  (sources are not watched) and Q17 (conversion follows the import).

## 10. Risks

| Risk | Mitigation |
| --- | --- |
| Earlier versions cannot be read back reliably | S6 before any design depends on it; the fallback in section 4 |
| Batch metadata writes grow the store by the size of every file touched | S6 measures; space checks and a warning before batch writes |
| A single huge commit strains LORE | S5; split imports with a shared id |
| A crash between prepare and commit leaves staged files | The journal and the recovery table in section 6.2; crash tests at each step |
| Work prepared from one state is committed over another | Everything prepared is checked against the current library under the write queue before it is committed |
| A picture is restored but its sidecar is not | An item's bytes include its sidecar (section 4) |
| Libraries only grow | Say so in the interface; ask LORE about pruning |
| The item model changes stored records | Alpha: no migration ([policy](../conventions.md#alpha-data-compatibility-policy)). It must settle before 1.0. |

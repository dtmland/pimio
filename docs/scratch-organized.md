# Pimio Ideas: Organized Notes

This document organizes the ideas from [scratch.md](scratch.md) by theme. It
captures possible directions and unresolved questions, not a plan reconciled
with Pimio's current implementation.

## At a glance

The ideas connect across a few recurring themes:

- **Two operating contexts:** Browser mode works with media where it already
  lives; Library mode imports media into a managed collection.
- **History and compatibility:** Browser mode would emulate Picasa's
  non-destructive editing files, while Library import could translate that
  legacy state into Lore history.
- **Chronology:** Detection, grouping, custom ordering, and timestamp editing
  can help organize older media that lacks useful dates or names.
- **Optional capability:** Media format support, conversions, add-ons, and a
  future server could each affect which processing features are available.

These are connections between ideas, not settled requirements or an
implementation sequence.

## 1. Operating modes

### Browser mode

<a id="browser-navigation"></a>

Browser mode is the proposed default for ad hoc browsing. It would open a
familiar location such as the user's Pictures folder and show a folder
hierarchy alongside image and video tiles, in a style inspired by Picasa. A
dropped folder would be opened as with **File → Open Directory**. Opening or
dropping a file would navigate to its containing directory and show that file
in the tile view's preview, rather than opening a separate single-file view.

<a id="browser-in-place"></a>

Browser mode would work directly with the files in their existing locations:
users could view or edit media and metadata without importing or copying it
into a library. It would not create a Pimio library or Lore repository. It
would also emulate Picasa's `picasa.ini` and `.picasaoriginals` behavior for
compatible, non-destructive edits (see
[Picasa compatibility and import history](#4-picasa-compatibility-and-import-history)).

<a id="browser-library-boundary"></a>

When browsing, a Pimio library directory should be recognized as a distinct
object rather than recursively scanned as an ordinary folder. Selecting it
could prompt the user to open it and switch into Library mode. This suggests
that Browser and Library mode may need different scanning behavior, even if
they share implementation.

### Library mode

<a id="library-navigation"></a>

Library mode would begin when a user creates or opens a library. Unlike the
folder-oriented Browser mode, it would focus on a chronological timeline.
A library could be opened through **File → Open Library**, among other paths.
A new library would start empty and prompt users to import media by selecting
directories or dropping files and directories onto Pimio.

<a id="library-location"></a>

Imported media would be copied into the library, which is a directory that
could be created in a visible location such as the user's Pictures or Photos
folder and moved if desired. The library would contain a Lore repository for
version history. Users could close a library and return to Browser mode,
possibly at the last browsed location.

<a id="library-remote-access"></a>

The ideas also envision connecting a library to a remote Lore server to pull
down libraries and, eventually, support collaboration.

Library import is also where legacy Picasa state could be translated into
Lore history. That import-specific proposal is distinct from Browser mode's
ongoing Picasa-compatible behavior; see
[the proposed replay pipeline](#proposed-library-import-replay-pipeline).

## 2. Media capabilities and conversion

### Capability categories

<a id="processing-format-constraints"></a>

Advanced processing—such as OpenCV- or model-based operations—may work best
with modern image and video formats. Supporting older formats for every
operation could require temporary conversions or expensive streaming
transformations. The notes raise whether library media types or advanced
processing should therefore be limited, and whether such processing should be
available only in Library mode.

Three tentative media categories are proposed:

<a id="media-categories"></a>

| Category | Intended meaning |
| --- | --- |
| **Pimio View-Only** | Unknown or known formats that can be viewed but do not support modifications such as metadata edits. |
| **Pimio Supported** | Known formats that support the applicable modifications. |
| **Pimio Preferred** | Supported formats particularly suitable for advanced processing, potentially including modern high-efficiency formats. |

<a id="unsupported-format-indication"></a>

If some formats cannot use a feature, Pimio should make that limitation clear,
potentially by marking unsupported or view-only media in the interface.

### Library import conversion

<a id="browser-conversion"></a>

Browser mode would accept and view supported file types without encouraging
conversion. Users could convert files themselves, with a gentle suggestion
that Library mode offers a more managed workflow.

<a id="library-conversion-preferences"></a>

Library mode could convert imported media to modern formats to improve
compatibility with advanced features. Each library would have default
conversion targets. If multiple formats qualify as Pimio Preferred, a library
might let its owner choose among them. How that preference would be expressed
and applied is undecided.

Conversion during import intersects with Picasa-history translation: an
import may need both to preserve the legacy edit sequence and to decide which
media representation becomes the library's working copy.

### Conversion and file history

<a id="conversion-history-goal"></a>

There is an unresolved question about how a format conversion should appear in
a file's history. For example, a user may convert a WMV video to MP4, remove
the WMV file, and then edit the MP4. It would be useful to navigate from the
MP4's history back to the original WMV, but version-control history usually
treats the two extensions as separate files.

<a id="conversion-history-options"></a>

Possible directions raised in the notes:

- Keep a single extensionless object whose content changes from WMV to MP4.
- Track the WMV and MP4 as distinct files, with a relationship that Pimio can
  present as a continuous user-facing history.

No approach is chosen.

## 3. Library storage and Lore

<a id="library-storage-cost"></a>

The library is envisioned as a directory containing its media and an embedded
Lore repository. This gives users granular history and the ability to revert,
at the cost of storage: in a worst case, the checked-out media and repository
blobs could make the library around twice the size of its imported media.
The notes consider this an acceptable trade-off, particularly if it enables
future remote collaboration.

<a id="library-loading"></a>

The immediate loading strategy is also open. One approach is to check out all
library content so it is available for browsing; this might require iterating
over Lore's object list to fetch objects a simple clone does not check out.
A more sophisticated future approach could check out lightweight thumbnails
or animated video previews first, then retrieve larger or full-resolution
media on demand. The simpler initial idea is to load the whole library.

<a id="library-commit-timing"></a>

There is a related question about when imported media enters Lore:

- **Commit on import:** all imported objects are committed immediately. This
  avoids a potentially surprising bulk commit before a later remote push.
- **Defer untouched media:** unmodified objects remain outside the repository
  until they need changes, potentially saving space for a time.

The notes lean toward committing everything at import, partly because
timestamp repair or other edits may soon require most media to enter Lore
anyway.

## 4. Picasa compatibility and import history

Picasa's `picasa.ini` files and `.picasaoriginals` directories are treated as a
useful legacy editing model with two distinct roles in the ideas:

1. <a id="picasa-browser-compatibility"></a>**Browser mode compatibility:**
   read and write the familiar files and directories, including only fields
   Picasa understands, so the resulting folders remain usable by Picasa.
2. **Library import translation:** recognize those files and directories
   while importing, then represent the media's original, saved, and unsaved
   states as Lore history rather than retaining the Picasa structures in the
   library.

This distinction explains why the notes describe both retaining Picasa
structures during browsing and removing them after library ingestion.

### Phased support for Picasa edits

<a id="picasa-phased-edits"></a>

Picasa edit support could be introduced incrementally. An initial phase would
support simple operations such as rotate and resize. Later phases could add
other Picasa-defined operations, such as color corrections. Until supported,
unknown or unimplemented operations could remain present in existing INI
data without being applied by Pimio.

The notes point to these references:

- [Picasa non-destructive editing overview](https://github.com/dtmland/picasa-legacy/blob/main/overview.md#64-picasa-non-destructive-editing)
- [Picasa INI file format](https://github.com/dtmland/picasa-legacy/blob/main/ini/format.md#picasa-ini-file-format)

### Proposed library import replay pipeline

The detailed pipeline below applies specifically to importing legacy Picasa
folders into a Pimio library, not to ordinary Browser-mode use. Its goal is to
turn Picasa's multiple on-disk states into a linear, Lore-backed history.
The source notes flag that the original pipeline wording needs to make this
scope clearer.

#### Discover the Picasa state

<a id="picasa-discovery"></a>

The importer would recursively scan the imported folder tree and classify
media using the main file, any matching
`.picasaoriginals` copy, and edit data in `.picasa.ini`:

| Picasa state | Main file | `.picasaoriginals` | INI state | Interpretation |
| --- | --- | --- | --- | --- |
| <a id="picasa-state-pristine"></a>**Pure pristine** | Untouched original | None | No edits listed | Never altered. |
| <a id="picasa-state-unsaved"></a>**Unsaved edits** | Untouched original | None | Active edit metadata | Edits exist only as metadata. |
| <a id="picasa-state-saved"></a>**Saved edits** | Modified, baked copy | True original present | Marked saved | A past edit was written to disk. |
| <a id="picasa-state-saved-unsaved"></a>**Saved plus new unsaved edits** | Modified, baked copy | True original present | Saved state plus active metadata | A saved edit was followed by further unbaked edits. |

#### Reconstruct the history

<a id="picasa-replay-states"></a>

The proposed process initializes a Lore repository in the library and moves
through three states:

1. <a id="picasa-baseline"></a>**Baseline commit:** assemble the original,
   unedited version of every asset. Use pristine and unsaved-edit main files,
   and recover originals from `.picasaoriginals` for saved edits. Copy them
   into a layout matching their destination paths and commit this as the
   initial baseline.
2. <a id="picasa-saved-edits"></a>**Saved-edits commit:** replace baseline
   files with the baked copies for assets whose edits were saved in Picasa,
   then commit that historical saved state.
3. <a id="picasa-unsaved-edits"></a>**Unsaved working state:** apply
   remaining active INI edits with Pimio's rendering engine to the working
   files without committing them, including new unsaved edits following an
   earlier save.

This produces a proposed history of original media, Picasa-saved edits, and
currently unsaved edits.

#### Map the resulting state to the interface

<a id="picasa-cleanup"></a>

After import, this proposal removes the legacy `picasa.ini` files and
`.picasaoriginals` directories from the library rather than storing them in
Lore. The source also says they are purged "from the disk", while elsewhere
describing import as copying media into a library. Whether cleanup would affect
the source folders or only imported copies needs clarification.

<a id="picasa-ui-state"></a>

Lore status would drive the interface:

- Rendered, uncommitted edits would appear in the working files; modified or
  staged files would show a **Save Changes** action.
- Saving would commit the current edits and clear the unsaved indicator.
- Undo or revert would check out the previous committed version.

The source describes this revert as avoiding a doubled storage footprint; how
that relates to the separate library-wide storage estimate is not resolved.

The exact import behavior, supported edit operations, and relationship to
format conversion remain design questions.

## 5. Detection, classification, and groups of interest

### Recovering dates from image content

<a id="date-stamp-detection"></a>

Pimio could detect the date printed in red on older film-camera photos. More
generally, visual artifacts and metadata signatures might help distinguish:

- <a id="analog-digital-classification"></a>Analog photographs scanned from
  negatives or prints, which may have no meaningful digital capture timestamp.
- Older digital-camera images with incorrect timestamps.
- Digital photographs of analog prints, such as a phone camera capture of a
  physical photo.

These distinctions could help users assess which timestamps are trustworthy.

### Groups of interest

<a id="goi-definition"></a>

A **group of interest (GOI)** is a set of media sharing a detectable pattern
that may indicate a relationship, even when Pimio does not yet know what the
relationship means. GOIs could help users reason about chronology and organize
media that lack dependable metadata.

Examples from the notes:

- <a id="goi-scan-sessions"></a>Scanned prints may have timestamps reflecting
  scan sessions rather than when the photos were taken. Similar timestamps
  could reveal batches scanned together; separate sessions could form groups.
- <a id="goi-printed-dates"></a>Scanned photos with printed date watermarks
  could be grouped by day, even when the time of day is unknown. A printed
  date is only as reliable as the camera clock that produced it.

These patterns are clues, not proof that the images are chronologically or
otherwise related.

## 6. Custom sorting and chronological ordering

<a id="custom-sort-drag"></a>

The tile view could offer an explicit **custom sort mode** in which users drag
one image or a selected group to choose its position. The interface should
show where the item would land while dragging. Picasa's translucent dragged
thumbnail and neighboring tiles shifting to make room are inspirations, while
allowing that Qt may not reproduce the exact animation.

<a id="custom-sort-mode"></a>

Picasa retained the custom order across restarts without changing the
currently selected **Sort By** setting. Pimio could instead make custom
sorting an explicit mode selected through its sorting control.

<a id="custom-sort-chronology"></a>

Custom ordering is especially useful for scanned images without meaningful
timestamps or filenames. A related idea is to let users arrange these images
manually, then use a timestamp-editing workflow to preserve that sequence so
ordinary date sorting can be used later. The specific timestamp technique
remains to be discussed.

## 7. Add-ons and optional components

<a id="addon-purpose"></a>

An add-ons manager could support both Pimio-provided and user-created
components, including components needed for advanced operations but omitted
from the installer. Add-ons could cover capabilities that are too large,
frequently updated independently of Pimio, or restricted from inclusion in
the main installer, such as:

- <a id="addon-examples"></a><a id="addon-models"></a>LLM or other model files
  used by advanced features, which may be too large to bundle.
- <a id="addon-tiles"></a>Offline map tile sets.
- <a id="addon-updates"></a>A timezone lookup database that can be updated
  independently of Pimio.
- <a id="addon-licenses"></a>Components with license restrictions.

<a id="addon-unavailable"></a>

If an add-on and any suitable shared server capability are unavailable, the
related feature could be disabled, with controls greyed out and clear
explanations in the UI and MCP interface.

<a id="addon-installation"></a>

The manager could download add-ons directly from the internet by default,
but also let users supply the artifacts themselves for offline installation.
When a Pimio server is available, a desktop could also use
[shared server capabilities](#shared-desktop-capabilities). Users could retain
local add-ons for independent use, or avoid downloading their own copy when
they prefer to rely on the server.

## 8. Future Pimio server

<a id="server-scope"></a>

A server is out of scope for the proposed v1 desktop application, but desktop
design could leave room for future server-backed features. Desktop Pimio
should retain full functionality on its own.

### Shared desktop capabilities

The server could both introduce new capabilities and provide shared
alternatives to roles a desktop can perform locally. In a team with multiple
desktop installations, users could point their clients at shared server
services without each needing to download and maintain the same large add-ons.
Local add-ons and features remain available for independent use.

For example, someone using Pimio on a laptop could rely on local capabilities
while travelling, then use a Pimio server for some of the work when they
return to their home or work network. How a user selects or switches between
local and server capabilities remains open.

For example, a desktop's map tile client could use either the server's tile
service or its own built-in tile server and locally downloaded offline tiles.
Similarly, users could point their desktops to a model service on the Pimio
server for desired MCP operations, or use a locally downloaded language model
for MCP-related purposes. A shared
[timezone lookup](#shared-timezone-lookup) is another example.

### Lore hosting and collaboration

<a id="server-collaboration"></a>

A Pimio server could host a Lore server, allowing clients to collaborate
through version control. Beyond that baseline, a Pimio service might add
user-facing collaboration features with explicit users and granular
permissions, similar in spirit to GitHub or GitLab.

### Shared timezone lookup

<a id="server-timezone"></a>

A Pimio server could provide timezone lookups from latitude and longitude so
each desktop client would not need its own offline timezone database. This
connects to the timezone database as a possible downloadable add-on.

### Larger offline map data

<a id="server-offline-maps"></a>

Desktop Pimio might offer several online map options and a moderately sized
open-source or public-domain offline tile set. A server could offer that same
set as well as a larger one. Desktop tile clients could point to the server's
tile service and receive map data as they browse, while retaining the option
to use a local tile set and built-in tile server independently.

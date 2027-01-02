# pimio 1.0.0 Release Plan

This is the target for 1.0, not a list of features available today. See the
[status board](progress.md) for progress and the [implementation plan](pimio-v1-implementation.md)
for the remaining acceptance criteria.

## Release Goal

pimio 1.0.0 is a native, local-first photo and video organizer for repairing
and maintaining chronological media libraries. It prioritizes dependable
indexing, portable metadata, timestamp correction, and responsive everyday
workflows over a custom graphics engine.

Architecturally, 1.0.0 is the **standalone desktop** stage of the
[deployment progression](pimio.md#deployment-progression): pimio loads
`liblore` in-process and uses a local, offline repository on one computer, for
one user. It does not run an embedded LORE server. The Qt 6 frontend uses
standard controls and virtualized QML views. Library services must remain
independent of those views so later clients can reuse them.

## Product Scope

### Operating Modes, Windows, and Tabs

The [overview](browser-and-library-modes.md) and its companion designs cover
this work, and [BL0–BL10 and UX0–UX5](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10)
implement it. The maintainer placed it ahead of all other open work, and **all
of BL0–BL10 ships before 1.0** (design question Q6).

- pimio can open several windows, each with tabs. Each tab is fixed in
  **Browser** or **Library** mode, and any number of either may be open,
  including several libraries. Windows and tabs are restored on the next
  launch, and a running pimio receives files the OS asks it to open.
- **Browser mode** is the default. It shows a folder hierarchy and the media
  in the selected folders as tiles, where they already are, with no copy and no
  Lore. A first launch opens the user's Pictures folder. File → Open Directory
  and dropping a folder open it. Opening or dropping a file opens its folder
  with that file selected. Browsing alone changes nothing.
- [Browser edits follow Picasa](picasa-browser-editing.md): they are kept as
  recipes in the folder's `.picasa.ini` until Save to Disk, which keeps the
  original in `.picasaoriginals`, with Undo Save and Revert. Folders stay
  usable in Picasa. Save to Disk starts with JPEG; other formats follow, each
  saved in its own format. [Moving and renaming](browser-file-operations.md)
  a picture carry its edits and its original with it, and a folder moves as
  one unit.
- [Folders are listed](browser-folders.md) as a tree or by date, and a folder
  can be shown with everything below it as one scroll, as in Picasa. A
  [review](picasa-review.md) records what pimio takes from Picasa.
- Browser folders support metadata-independent [Custom order](custom-order.md).
  Library mode is strictly chronological, with no Custom sorting. Time Travel
  (Increment 9) stages datetime changes through single/batch tile drags within
  or across days, after preview and confirmation. Explicit timestamp tools
  remain available alongside it.
- [Media Metadata Classification](media-capabilities-and-conversion.md#11-media-metadata-classification)
  proposes small Legacy / Modern / Unknown labels via libumm U20. It guides
  Groups of Interest and repair of uncertain dates, not automatic changes to
  reliable modern metadata.
- A pimio library is a folder named `<name>.pimio` and is a distinct object.
  Browser mode does not scan into it, offers to open it, and never edits files
  inside it.
- **Library mode** is the managed library below, with import by menu or drop,
  timeline navigation instead of folders, and search.
  [An import](library-storage-and-history.md#6-import) is one history entry,
  never changes its source, and ends as complete or as not started. A library
  imports only when asked and does not watch the folders it imported from
  (design question Q16).
- [An item keeps its identity](library-storage-and-history.md#4-items-versions-and-relationships)
  while its bytes are replaced by a metadata change, an edit saved in Picasa,
  or a conversion. Its original stays reachable, with Revert to Original and
  Export Original.
- [Folders managed by Picasa](picasa-library-import.md) import with their
  originals, saved edits, and unsaved edits intact.
- [Each file is labelled](media-capabilities-and-conversion.md#3-labels) by
  what pimio can do with it, and every unavailable command says why.
- [An import converts](media-capabilities-and-conversion.md#61-conversion-on-import-q17)
  the files that are not in a Preferred format, after their originals are in
  history, and never re-encodes a file that is already Preferred (design
  question Q17). Elsewhere conversion is the user's choice. pimio uses the
  best codecs (Q18).
- [The interface](interface-design.md) uses one visual system and a standard
  application frame: menus, tabs, a sidebar, an inspector, a status bar,
  selection, context menus, shortcuts, and undo.

### Library and Resilience

- Treat the **Library** as the fundamental, user-facing unit: one library is
  one LORE repository with a stable unique identity independent of its
  location on disk. Provide library management — create, open, close, switch,
  rename, move, back up, and restore libraries — so a library is a portable,
  explicit object rather than an implicit side effect of scanned folders.
  Version 1 stores originals in LORE. Increment 7.8c accepts the measured
  storage amplification so moving, backing up, restoring, or promoting the
  repository carries the current original media.
- Import files and folders into a library when the user asks, by menu or by
  dropping them. Imported originals are copied into the repository. The
  sources are never changed, are not watched, and are not durable
  dependencies.
- Give every imported image and video a stable identity and a content
  fingerprint, so a file offered again is recognized whatever its name or
  folder.
- Store derived state in a SQLite cache with migrations, transactions,
  write-ahead logging, and a persistent job queue.
- Treat LORE as the ground-truth storage layer for durable state and history.
  Treat the SQLite index and generated cache as rebuildable: a corrupted or
  deleted index is reconstructed from the repository, never the reverse.
  Preserve portable metadata and edit recipes with the original media.
- Browser mode watches the folders it shows and refreshes them when they
  change, and reads a folder again when events may have been missed. A library
  has no watched folders.
- Show library health: failed jobs, cache size, low-space conditions, and
  sidecar conflicts. A folder that is missing or cannot be read is reported in
  the Browser tab that shows it.

The second, third, sixth, and seventh bullets replace import roots and watched
folders with explicit import, because Browser mode is the live view of
folders. The maintainer decided this in
[Q16](browser-and-library-modes.md#2-maintainer-decisions). A watched folder
that imports automatically could return later as its own feature.

### Metadata and Chronological Organization

- Read and write all metadata through
  [libumm](https://github.com/dtmland/libumm)
  ([decision 0008](../decisions/0008-libumm-metadata-engine.md)). libumm's
  canonical IPTC photo/video properties are first-class: capture date, title,
  description, keywords, rating, creator, and locations work the same for
  images and videos. Camera fields, orientation, dimensions, duration, and
  audio come from libumm's canonical technical properties or its read-only
  non-canonical view. Filenames and folders come from the file system.
- Show every other metadata field libumm can read, read-only. This includes
  file types for which libumm has no canonical mapping.
- Write portable state as canonical properties, embedded through libumm where
  libumm reports the capability
  ([decision 0007](../decisions/0007-embedded-metadata-writes.md)). Only use
  libumm-written sidecars where no embedded writer exists. Keep
  application-only UI state and cache references in SQLite.
- Surface canonical metadata simply by default, with an inspector for all
  detailed fields.
- Provide chronological timeline browsing, date/type/rating/camera/location
  filtering, and search across filenames, folders, tags, captions, people, and
  metadata.
- Provide batch timestamp repair, drag-and-drop chronological reordering, and
  best-effort timezone correction using GPS location, place, year, and DST
  rules. Present uncertain inferences for user confirmation rather than silently
  changing metadata. See the
  [capture time design](capture-time-and-time-zones.md).
- Detect potentially related groups by time and location as suggestions.

### Images

- Generate persistent image thumbnails and previews in background jobs, using
  embedded RAW previews and decode-time shrinking where practical.
- Present a virtualized image/video grid and timeline using standard QML
  components, requesting only visible thumbnails plus a small prefetch margin.
- Offer a detail viewer with progressive preview loading.
- Support non-destructive crop, orientation, rotation, and duplicate workflows.
- Store edits as ordered, versioned recipes rather than UI or shader commands.
- Export edited copies while retaining originals; use lossless JPEG transforms
  where the source and operation permit them.

### Video

Video is a 1.0.0 feature, not a deferred capability.

- Provide integrated video playback with a reliable cross-platform decoding
  fallback and hardware acceleration where available.
- Extract video thumbnails in background jobs, avoiding unusable black frames
  where practical, and display duration and playback indicators in the library.
- Support non-destructive in/out trimming with an interactive timeline.
- Provide scene detection to identify likely clip boundaries and present them as
  editable suggestions.
- Export trimmed video losslessly only when requested boundaries and the source
  container/keyframes support stream-copy output; otherwise clearly label the
  result as re-encoded.
- Keep trimming and other video edits as recipes, so playback and exports use
  the same source of truth without changing the original.

### Location

- Provide a basic map view for viewing existing GPS locations and manually
  assigning or correcting locations on images and videos.
- Keep map use optional and make failures to load map data non-blocking.
- Defer offline map caching, large-library clustering, GPS-track display,
  reverse geocoding, landmark suggestions, and complex timeline/map
  interactions to 2.0.0.

## Architecture Boundaries

The following services are UI-independent and form the stable contract for
2.0.0:

- Library queries and virtualized media models.
- Metadata reading, conflict handling, and portable writes.
- Thumbnail, preview, and video-frame requests.
- Persistent priority job queue, cancellation, progress, and failure reporting.
- File watching and reconciliation.
- Edit recipes, playback ranges, and export rendering.
- Search and chronological grouping.

pimio additionally maintains the three-layer separation described in
[pimio.md](pimio.md#architectural-layers): UI/application, services, and LORE
storage. LORE is reached only through the `pimio::core::DurableStore`
abstraction; no other component may know LORE exists.

### Contracts to preserve

- Follow the [library model](../library-model.md) for stable library and
  author identities, append-only revisions, and per-library permissions.
  The implicit local user has all permissions in v1.
- Group originals, derivatives, metadata, and revisions by stable asset
  identity. Record derivative relationships explicitly, never by filename.
- Keep the [library service API](../library-service-api.md) in-process.
  The automated [promotion round trip](../decisions/0006-local-first-lore-topology.md)
  proves storage continuity, not a server product. Remote clients, authentication,
  collaboration, and replication belong to the [later roadmap](pimio-v2.md).

### Versioning and Commit Strategy (LORE Ground Truth)

- Use LORE as the authoritative storage layer for library state, metadata
  changes, tags, timestamps, and edit recipes. Use SQLite as an ephemeral
  read/query cache rebuilt from LORE.
- Keep commits user-initiated rather than background-batched. Expose explicit
  "Save" affordances (including per-group checkpoints) so each LORE commit
  maps to a meaningful user action. An import is committed as one checkpoint
  ([decided in Q8](library-storage-and-history.md#6-import)).
- Record author, timestamp, application version, and change description with
  each checkpoint so revisions satisfy the identity requirements above.
- Stage metadata edits, tag changes, timestamp repairs, and recipe updates in
  SQLite during interaction, then commit them to LORE when the user saves.
  Handle failed LORE commits visibly and recoverably without destructive data
  loss.
- Serve interactive queries from SQLite for responsiveness. Rebuild the SQLite
  cache from LORE on startup and after detected external repository changes.
- Allow optional direct LORE access for power users (for example through
  `lore cli`) to inspect or modify repository state; detect those modifications
  and rehydrate the SQLite cache accordingly.
- Treat SQLite loss or corruption as recoverable by rebuilding from LORE.
  Rely on LORE commit history for auditability and user-visible undo points.

Prioritize visible thumbnails and direct interaction above viewer decoding and
export; prioritize those above scans, scene detection, and other optional
analysis. Bound worker concurrency, decoding memory, and queues. Cancel stale
requests as views or selections change.

## Distribution and Licensing

Maintain the [dependency bill of materials](../dependency-bom.md) with each library, enabled
features, license, source location, notices, modifications, and redistribution
status. Review both source-code and model-weight licenses before distribution.

- **LGPL dynamic-link path:** a dependency may usually be delivered beside the
  app as a separate DLL, `.dylib`, or `.so`; users do not normally need to
  download it themselves. Required notices and license text must be included,
  and users must retain the practical ability to replace or relink that library.
  Static linking usually needs additional compliance work or a commercial
  license.
- **GPL linked-library path (chosen for metadata):** linking a GPL dependency
  into the application requires the combined distributed application to be
  GPL-compatible. pimio takes this path. libumm statically includes Exiv2
  (GPL-2.0-or-later), so pimio binaries are conveyed under **GPL-3.0**
  ([decision 0008](../decisions/0008-libumm-metadata-engine.md)). pimio's own
  source is licensed under [Apache-2.0](../../LICENSE).
  Every redistributed dependency must be GPL-3.0-compatible. Archives ship
  libumm's notices and offer the complete corresponding source.
- **Separate-process path:** a GPL program can sometimes be offered as a
  separately installed or separately invoked tool, but this is not an automatic
  exemption from licensing obligations. Obtain legal review for the intended
  packaging and integration. pimio bundles ExifTool as a separate process
  and lets users override its path at runtime (see 0008 §7).
- **Commercial-license path:** use vendor licensing when closed distribution,
  static linking, or simplified operational obligations justify it.

For video, FFmpeg's license depends on its selected configuration. Under
GPL-3.0 conveyance a GPL FFmpeg build is permissible, but it still needs
review. HEVC/HEIC support can also carry
patent licensing considerations. These decisions require legal review before a
release. The maintainer decided
([Q18](browser-and-library-modes.md#2-maintainer-decisions)) that pimio uses
the best codecs and that patent concerns do not limit which are chosen. An
encoder's own licence must still be compatible with GPL-3.0.
HEIC/HEIF and AVIF handling and encoding are required on all supported
platforms, regardless of patent concerns
([conversion plan](media-capabilities-and-conversion.md#8-preferred-formats-and-conversion-targets)).

## Release Acceptance

1. A user can index a large mixed image/video library without blocking normal
   browsing.
2. A user can repair timestamps, edit metadata, crop/rotate images, trim
   videos, review scene suggestions, and export results without altering
   originals unintentionally.
3. Reindexing restores portable metadata and edit recipes after deleting the
   derived cache.
4. The app handles interrupted work, unavailable folders, event loss,
   unsupported media, low disk space, cancellation, and metadata conflicts
   visibly and recoverably.
5. A user can create, open, switch, back up, and restore libraries; a
   restored or moved library is recognized as the same library, and pimio
   reconstructs its index and caches from the repository.
6. Native builds are tested on supported Windows and macOS versions and a
   representative X11/Wayland Linux environment.
7. A Library created locally/offline can be promoted to a test LORE server and
   cloned into a fresh location with the same library identity, revision
   history, and content.
8. A user can open a folder, browse it, edit
   it, undo edits, and revert to the original without creating a library.
   Browsing alone leaves the folder untouched, and edits stay readable by
   Picasa. Opening a library found while browsing works, and several folders
   and libraries can be open in tabs and windows at once. Importing into a
   library adds one history entry and can be cancelled or interrupted without
   leaving a partial import. After an edit saved in Picasa is imported, or an
   item is converted, its original can still be restored and exported.
   Browser pictures arranged by hand keep that order without metadata writes.
   Library stays chronological; Time Travel changes order only through
   confirmed datetime edits, with cancellation and exact undo.
9. *(Proposed.)* The interface passes its checklist on each platform: it can
   be used from the keyboard alone, every control is named for screen readers,
   light and dark themes both work, and menus, shortcuts, and dialogs follow
   the platform.

After 1.0.0, the 1.x series focuses on making the library extremely
dependable before v2 introduces servers: robust backup and restore
verification, library integrity checking, migration between computers,
recovery from interrupted operations, background indexing, storage
monitoring, cache management, and improved version history. A user must be
able to trust a pimio Library before pimio adds collaboration.

These are release-level outcomes, not a single implementation milestone.
Hosted headless CI does not replace [manual testing](../manual-testing.md)
of real desktops, GPUs, signing, or installer security prompts.

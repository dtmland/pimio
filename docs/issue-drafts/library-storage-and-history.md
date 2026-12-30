# Draft: Decide library storage and Lore history strategy

## Summary

Explore how a library stores imported media, makes it available locally, and
records it in Lore. The notes lean toward loading and committing everything
initially, while explicitly acknowledging storage costs and alternatives.

## Library storage

The proposed library is a movable directory containing media and a Lore
repository. Version history enables granular changes and reverts, as well as
future remote collaboration, but a working copy plus repository blobs can
increase storage significantly. The notes estimate that a worst case could
be around twice the imported media size and regard this as an acceptable
trade-off, not a measured guarantee.

## Loading and checkout

The simple initial idea is to make the entire library available for browsing.
Because Lore may load lazily, this might require iterating its object list to
fetch objects a simple clone does not check out; this is a hypothesis to
verify, not an asserted API requirement.

A possible future approach is to load lightweight thumbnails or animated
video previews for the whole library first, and retrieve larger or
full-resolution media when a user opens or zooms into an item.

## When to commit imported media

- **Commit on import:** add all media to Lore immediately. This uses storage
  sooner, but avoids a surprising bulk commit when a library is later
  promoted or pushed to a remote server.
- **Defer untouched media:** keep unmodified objects in a separate directory
  within the library and commit them only when modified, temporarily saving
  space.

The source leans toward committing immediately: timestamp repair and other
edits could require many imported files to enter Lore soon anyway, shortening
the storage-saving period. This is a preference, not a final decision.

## Relationships and questions

The [mode draft](browser-and-library-modes.md) describes library creation,
import, moving, and remote access. The [Picasa import draft](picasa-library-import.md)
proposes multiple replay commits and uncommitted working edits; its source
also makes a separate claim about revert avoiding doubled storage. How these
fit the library-wide estimate and commit timing needs clarification.
[Format conversion](media-capabilities-and-conversion.md) raises an additional
history question across different filenames and formats.

**Source:** [Library storage and Lore](../scratch-organized.md#3-library-storage-and-lore),
[original notes](../scratch.md).

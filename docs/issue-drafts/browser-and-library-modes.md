# Draft: Support Browser and Library operating modes

## Summary

Provide a default, folder-oriented Browser mode for working with media in
place alongside Library mode for chronologically organized, imported media.
The modes differ in navigation, file ownership, persistence, and history;
users should be able to move explicitly between them.

## Browser mode

- On a normal first launch, consider opening the user's Pictures folder.
  Show a folder hierarchy in a sidebar and the images and videos in the
  selected directories as tiles, in the spirit of Picasa.
- Support ad hoc viewing, media edits, and metadata edits without copying
  the files into a library or creating a Lore repository. Browser mode
  operates on the original locations and does not expose Lore features.
- **File → Open Directory** and dropping a folder from an OS file manager
  should open that directory. Dropping or opening an individual file should
  open its containing directory and show that file in the tile-view preview,
  as though the user selected it there, rather than entering an independent
  single-file browsing context.
- Identify a Pimio library directory as a distinct object, stop the Browser
  scanner from recursively treating it as an ordinary folder, and prompt to
  open the library when the user selects it. Accepting would switch modes.
  Browser and Library scanning may have different boundaries even if they
  share code.

Browser mode's proposed Picasa-compatible editing and persistence are detailed
in [Picasa-compatible Browser editing](picasa-browser-editing.md). It should
be able to view supported media without pushing conversion; voluntary conversion
could gently suggest Library mode. See
[media capabilities and conversion](media-capabilities-and-conversion.md).

## Library mode

- Enter Library mode by creating a library or opening an existing one, for
  example with **File → Open Library**. A new library starts empty and
  prompts users to import files or directories, including by drag and drop.
- Replace the Browser folder hierarchy with a timeline-oriented navigation
  view for chronologically organized media, inspired by modern Apple Photos.
- Copy imported media into the library directory and integrate a Lore
  repository for version history. Create the library in a visible location,
  such as the user's Pictures or Photos folder, and allow it to be moved.
- **File → Close Library** returns to Browser mode, potentially at the last
  browsed directory. Eventually connect to remote Lore servers to pull down
  libraries and support collaboration.

Importing Picasa folders can translate legacy originals and edits into Lore
history rather than copying the legacy structures into the repository; see
[Picasa library import](picasa-library-import.md). The storage, checkout,
and commit trade-offs are in [library storage and history](library-storage-and-history.md).

## Questions and boundaries

- How should switching modes, opening a library encountered while browsing,
  and returning to the last folder be presented?
- Which advanced operations should be available in each mode and for which
  media types? See [media capabilities](media-capabilities-and-conversion.md).
- Library mode is already present according to the request that prompted
  these drafts; this is a proposed combined experience, not a claim that
  every Library behavior above is absent or already implemented.

**Source:** [Operating modes](../scratch-organized.md#1-operating-modes),
[original notes](../scratch.md).

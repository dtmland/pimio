# Draft: Translate Picasa edit history during library import

## Summary

When importing a Picasa-managed folder into a Pimio library, detect its
originals, saved edits, and pending edits, and explore replaying those states
into Lore history. This pipeline is specific to library import; Browser mode
instead uses Picasa-compatible files directly.

## Discover legacy state

Recursively inspect the imported root and subdirectories for media, Picasa
INI data, and matching `.picasaoriginals` entries. The proposed classification:

| State | Main file | Original directory | INI data | Meaning |
| --- | --- | --- | --- | --- |
| Pure pristine | Untouched original | None | No edits | Never altered |
| Unsaved edits | Untouched original | None | Active edits | Edits exist as metadata |
| Saved edits | Modified, baked file | True original | Marked saved | A past change was written to disk |
| Saved plus new unsaved edits | Modified, baked file | True original | Saved state and active edits | A saved change followed by pending edits |

## Proposed replay

The source proposes three milestones: an original **baseline commit**, a
**saved-edits commit**, and an uncommitted **working state**. Initialize Lore
in the library and reconstruct them in passes:

1. **Baseline:** collect pristine files, main files with unsaved edits, and
   true originals from `.picasaoriginals` for saved files. Copy them into a
   layout matching their destination paths and commit the original,
   unedited collection.
2. **Saved edits:** select the baked files in the main folders, replace their
   baseline counterparts in the library working tree, and commit the state
   Picasa users explicitly saved. The legacy original copies are represented
   by the baseline history, not retained as legacy directories in Lore.
3. **Pending edits:** render remaining INI filter or crop parameters on the
   relevant working files, including new edits following an earlier save.
   Leave these rendered changes uncommitted.

The original notes use illustrative `lore init`, `lore commit`, `lore status`,
and `lore checkout -- photo.jpg` commands; these describe the intended
history and UI mapping, not a verified command-level implementation. The
example messages for the three proposed commits are:

```text
lore commit -m "Initial baseline: Import original unedited media from Picasa"
lore commit -m "Picasa Save State: Commit historic modifications baked to disk"
lore commit -m "Pimio UI: Explicit user commit of active modifications"
```

The third is the user's later save of pending changes, not a commit during the
pending-edits replay pass.

## Interface and cleanup

Working files with rendered, uncommitted edits appear modified. Lore status
could mark modified or staged assets with **Save Changes**; saving commits the
edits and clears the indicator, while undo/revert checks out the prior
committed version. The original notes suggest revert need not double storage;
how that claim relates to the separate library-wide storage estimate is open.

The library should not store legacy INI files or `.picasaoriginals` directories
as part of Lore; the intended history retains the media states instead.
However, the original text also says the files are purged "from the disk",
while import elsewhere copies source media. **Whether cleanup affects source
folders or only imported copies is unresolved; do not assume source deletion.**
The notes use both `picasa.ini` and `.picasa.ini`; confirm the correct name.

## Related questions

- How are unsupported Picasa operations preserved or represented without
  silently losing edits? See [Browser editing](picasa-browser-editing.md).
- How do this replay and format conversion interact, including which file
  becomes the working copy and how the original remains accessible?
  See [media conversion](media-capabilities-and-conversion.md).
- How does this multi-commit reconstruction relate to the preferred
  commit-on-import policy in [library storage](library-storage-and-history.md)?

**Source:** [Replay pipeline](../scratch-organized.md#proposed-library-import-replay-pipeline),
[original notes](../scratch.md).

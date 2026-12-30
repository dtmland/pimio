# Draft: Add custom tile ordering for chronological organization

## Summary

Provide an explicit custom sort mode so users can arrange individual images
or selected groups of images in the tile view, with clear feedback about
where a drop will land. This is especially useful for media without meaningful
names or capture timestamps.

## Interaction

- Offer custom sort alongside ordinary name, date, and type sorting. Users
  explicitly select the mode using the sorting control and drag a tile or a
  selected group as a unit to a new position.
- While dragging, clearly indicate the insertion point in the graphical view.
  Picasa's translucent dragged thumbnail and neighboring tiles shifting to
  make room are inspirations. Reproduce the spirit of that feedback even if Qt
  cannot reproduce the exact animation.
- Picasa retained manual ordering across restarts without changing its
  selected **Sort By** setting; the source does not know where it stored the
  order. Pimio's proposed explicit custom mode differs in making that state
  visible in the sort control.

## Chronological workflow

Scans from negatives or a flatbed scanner may have neither meaningful
timestamps nor meaningful filenames. Users could manually order tiles to
reflect their understanding of chronology, then use a yet-to-be-designed
timestamp technique to encode the order so normal date sorting works later.
The timestamp technique is an idea, not a defined algorithm.

[Groups of interest](media-detection-and-groups.md) could help users find
candidate sets to arrange, but their relationships are only clues.
[Browser and Library modes](browser-and-library-modes.md) provide the
different contexts in which tile ordering may be useful.

**Source:** [Custom sorting](../scratch-organized.md#6-custom-sorting-and-chronological-ordering),
[original notes](../scratch.md).

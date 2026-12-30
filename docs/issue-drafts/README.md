# Issue drafts from the scratch notes

These are proposed issue bodies, not filed issues or a committed roadmap.
They partition [the organized scratch notes](../scratch-organized.md) into
reviewable topics while preserving tentative ideas, alternatives, and open
questions. The [original notes](../scratch.md) remain available for context.
The links below are document links; no GitHub issues have been created.
When filing issues, replace relative draft links with issue references or
repository links as appropriate.

| Draft | Primary source material |
| --- | --- |
| [Browser and Library modes](browser-and-library-modes.md) | [Operating modes](../scratch-organized.md#1-operating-modes) |
| [Picasa-compatible Browser editing](picasa-browser-editing.md) | [Browser compatibility and phased edit support](../scratch-organized.md#4-picasa-compatibility-and-import-history) |
| [Import Picasa history into a library](picasa-library-import.md) | [Library import replay pipeline](../scratch-organized.md#proposed-library-import-replay-pipeline) |
| [Media capabilities and format conversion](media-capabilities-and-conversion.md) | [Formats, import conversion, and conversion history](../scratch-organized.md#2-media-capabilities-and-conversion) |
| [Library storage and Lore history](library-storage-and-history.md) | [Storage, loading, and commit timing](../scratch-organized.md#3-library-storage-and-lore) |
| [Media detection and groups of interest](media-detection-and-groups.md) | [Date detection, classification, and grouping](../scratch-organized.md#5-detection-classification-and-groups-of-interest) |
| [Custom sorting and chronology](custom-sorting-and-chronology.md) | [Tile ordering and timestamp workflow](../scratch-organized.md#6-custom-sorting-and-chronological-ordering) |
| [Add-ons manager](add-ons-manager.md) | [Optional components and installation](../scratch-organized.md#7-add-ons-and-optional-components) |
| [Future Pimio server](future-pimio-server.md) | [Shared services and collaboration](../scratch-organized.md#8-future-pimio-server) |

The mode draft describes the overall user experience; other drafts own the
details of specific capabilities. Browser-side Picasa compatibility is
separate from library import replay. Format conversion, library history,
detection, ordering, add-ons, and server services cross mode or issue boundaries
as noted in the drafts; links between them are context, not a prescribed
implementation order.

The scratch notes use both `picasa.ini` and `.picasa.ini` spellings. The drafts
retain this as a naming question rather than deciding which on-disk name is
correct. The notes also describe both Picasa-style sidecars in Browser mode
and their exclusion from Lore-backed libraries: these apply to different
contexts and remain proposals for discussion.

## Detailed source map

The organized notes sometimes discuss one concern in several places. This map
identifies where those details are captured, including shared context:

| Source idea | Draft location |
| --- | --- |
| [Browser navigation, in-place editing, and library boundary](../scratch-organized.md#browser-navigation) | [Browser mode](browser-and-library-modes.md#browser-mode) |
| [Library navigation, location, and remote access](../scratch-organized.md#library-navigation) | [Library mode](browser-and-library-modes.md#library-mode), [server collaboration](future-pimio-server.md#lore-hosting-and-collaboration) |
| [Processing constraints, capability categories, and indications](../scratch-organized.md#processing-format-constraints) | [Capabilities and communication](media-capabilities-and-conversion.md#capabilities-and-communication) |
| [Mode-specific conversion and library preferences](../scratch-organized.md#browser-conversion) | [Conversion by mode](media-capabilities-and-conversion.md#conversion-by-mode) |
| [Conversion history and alternatives](../scratch-organized.md#conversion-history-goal) | [Conversion in version history](media-capabilities-and-conversion.md#conversion-in-version-history) |
| [Storage cost](../scratch-organized.md#library-storage-cost) | [Library storage](library-storage-and-history.md#library-storage) |
| [Loading and checkout](../scratch-organized.md#library-loading) | [Loading and checkout](library-storage-and-history.md#loading-and-checkout) |
| [Commit timing](../scratch-organized.md#library-commit-timing) | [When to commit](library-storage-and-history.md#when-to-commit-imported-media) |
| [Browser Picasa compatibility and phased edits](../scratch-organized.md#picasa-browser-compatibility) | [Proposed Browser behavior](picasa-browser-editing.md#proposed-behavior) |
| [Picasa state matrix](../scratch-organized.md#picasa-discovery) | [Discover legacy state](picasa-library-import.md#discover-legacy-state) |
| [Baseline, saved, and unsaved replay](../scratch-organized.md#picasa-replay-states) | [Proposed replay](picasa-library-import.md#proposed-replay) |
| [Import cleanup and save/revert UI](../scratch-organized.md#picasa-cleanup) | [Interface and cleanup](picasa-library-import.md#interface-and-cleanup) |
| [Printed date detection and media classification](../scratch-organized.md#date-stamp-detection) | [Detection and classification](media-detection-and-groups.md#detection-and-classification-ideas) |
| [GOI definition, scan sessions, and printed dates](../scratch-organized.md#goi-definition) | [Groups of interest](media-detection-and-groups.md#example-groups) |
| [Custom sort interaction and Picasa comparison](../scratch-organized.md#custom-sort-drag) | [Interaction](custom-sorting-and-chronology.md#interaction) |
| [Custom ordering and timestamp workflow](../scratch-organized.md#custom-sort-chronology) | [Chronological workflow](custom-sorting-and-chronology.md#chronological-workflow) |
| [Add-on purpose and examples](../scratch-organized.md#addon-purpose) | [Motivation and examples](add-ons-manager.md#motivation-and-examples) |
| [Unavailable add-ons, download, and offline installation](../scratch-organized.md#addon-unavailable) | [Installation and availability](add-ons-manager.md#installation-and-availability) |
| [Server scope and local/server alternatives](../scratch-organized.md#server-scope) | [Shared services and mobility](future-pimio-server.md#shared-services-and-mobility) |
| [Lore hosting and collaboration](../scratch-organized.md#server-collaboration) | [Lore hosting and collaboration](future-pimio-server.md#lore-hosting-and-collaboration) |
| [Shared timezone lookup](../scratch-organized.md#server-timezone) | [Shared services](future-pimio-server.md#shared-services-and-mobility) |
| [Offline map tiles](../scratch-organized.md#server-offline-maps) | [Larger offline map data](future-pimio-server.md#larger-offline-map-data) |

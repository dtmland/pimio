# Draft: Define media capabilities and format conversion

## Summary

Distinguish media that can be viewed, edited, or used for advanced processing,
and explore conversion policies for libraries. Preserve the open question of
how conversion across file formats appears in a single media history.

## Capabilities and communication

OpenCV- or model-based processing may prefer modern image and video formats;
legacy formats might require temporary conversions or expensive streaming.
The notes suggest three tentative categories:

| Category | Intended meaning |
| --- | --- |
| **Pimio View-Only** | Unknown or known formats that can be viewed but not modified, including metadata edits. |
| **Pimio Supported** | Known formats that support applicable modifications. |
| **Pimio Preferred** | Supported formats particularly suited to advanced processing, potentially with modern high-efficiency compression. |

These are proposed classifications, not a confirmed format list. Consider
whether libraries should accept only certain media types, whether advanced
processing should be limited by format or to Library mode, and how to mark
unsupported or view-only media so users understand unavailable operations.

## Conversion by mode

Browser mode should browse supported types without pushing conversion.
Users could still choose to convert and receive a gentle suggestion to try
Library mode.

Library import could convert media to modern formats to improve processing
and compatibility. A new library would have default targets for conversions;
if several types qualify as Pimio Preferred, users might select a library's
preferred targets. Which formats qualify, how preferences are expressed, and
when conversions apply remain undecided.

Import may also translate Picasa history. Conversion and replay need to be
considered together so that the working representation and access to earlier
media states make sense; see [Picasa library import](picasa-library-import.md).

## Conversion in version history

Users may expect a converted file's history to show conversion as one step:
for example, convert WMV to MP4, remove the WMV, and make further MP4 edits,
yet still be able to return to the original WMV. A format change alters the
binary contents and normally produces a different named file, so a simple
file-by-file history may not present that relationship.

Alternatives raised, with no choice made:

- Track an extensionless object whose contents change from WMV to MP4.
- Track the WMV and MP4 as distinct files and record a relationship Pimio can
  present as a continuous history.

See [library storage and history](library-storage-and-history.md) for the
broader Lore trade-offs, and [Browser and Library modes](browser-and-library-modes.md)
for the different contexts.

**Source:** [Media capabilities and conversion](../scratch-organized.md#2-media-capabilities-and-conversion),
[original notes](../scratch.md).

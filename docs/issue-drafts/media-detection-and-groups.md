# Draft: Detect media clues and form groups of interest

## Summary

Use visual and metadata clues to help people investigate chronology when
timestamps and filenames are unreliable. A **group of interest** (GOI) is a
set of media sharing a detectable pattern that suggests a possible
relationship, even if the nature of that relationship is not yet known.
Such clues must not be presented as proof.

## Detection and classification ideas

- Detect dates printed in red on older film-camera photos, potentially with
  OpenCV or model-based processing.
- Use photographic artifacts or metadata signatures to help distinguish
  scans from negatives or prints, older digital camera images with erroneous
  timestamps, and digital photographs of physical prints, such as a phone
  picture of a print.
- Use these distinctions to help users judge whether timestamps represent
  capture time or a later digitization event.

## Example groups

**Scan-session clusters:** A batch of scanned prints may have timestamps from
when they were scanned, not when they were photographed. In a set of 100,
15 files with closely spaced scan timestamps might suggest one session; a
separate group of 50 scanned an hour later might suggest another. Each could
be a GOI, but being scanned together does not guarantee chronological
relatedness.

**Printed-date groups:** Scans of film prints may contain a date watermark in
the lower corner. Photos bearing the same day could form a GOI distinct from
photos bearing another day, helping users arrange them chronologically. The
watermark does not supply a time of day and is only as reliable as the
camera clock that produced it.

## Relationships and open questions

How should a GOI be identified, displayed, reviewed, and used without
overstating an inferred relationship? How should format restrictions and
optional models affect availability? See
[media capabilities](media-capabilities-and-conversion.md) and
[add-ons](add-ons-manager.md). A user may also use
[custom sorting](custom-sorting-and-chronology.md) and a later timestamp
workflow to organize a group whose true ordering is not otherwise known.

**Source:** [Detection and groups](../scratch-organized.md#5-detection-classification-and-groups-of-interest),
[original notes](../scratch.md).

# Road to 1.0

**Next: Browser and Library modes and the interface, starting with
[BL0](pimio-v1-implementation.md#increment-bl0--decisions-and-spikes) and
[UX0](pimio-v1-implementation.md#ux0--interface-decisions-and-prototype).**
The design is complete enough to start the decisions and spikes. The maintainer
has answered [Q1–Q20](browser-and-library-modes.md#2-maintainer-decisions).
A [review of how Picasa worked](picasa-review.md) has since refined Browser
mode.
Custom sorting is Browser-only; Library mode stays strictly chronological.
[Time Travel](custom-order.md#52-library-mode-time-travel) and
[Media Metadata Classification](media-capabilities-and-conversion.md#11-media-metadata-classification)
extend Increment 9, with classification proposed upstream as U20.
All of BL0–BL10 ships before 1.0. Verifying the release archives (M7–M8)
follows this stream: the libumm integration passed
[three-platform CI](https://github.com/dtmland/pimio/actions/runs/47491359085),
but the packaged app still needs checking on Linux, Windows, and macOS.

## Open work

| Increment | Status | What's left |
| --- | --- | --- |
| [BL0–BL10 · Browser and Library modes](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10) | Designed; not started | Windows and tabs; Browser mode with folders by tree or by date, Picasa-compatible edits, and file commands that carry them; Browser-only Custom order ([#123](custom-order.md)); library import, strictly chronological timeline, and history; capability labels; Picasa import; conversion. Required for 1.0. Needs libumm request U19 and spikes S1–S8. See the [overview](browser-and-library-modes.md). |
| [UX0–UX5 · Interface](pimio-v1-implementation.md#interface-stream-ux0ux5) | Designed; not started | One visual system, a standard application frame, selection and commands, the editor, activity and history, and an accessibility pass. BL2 and BL4 build on UX1 and UX2. See the [interface design](interface-design.md). |
| [M7–M8 · Metadata](pimio-v1-implementation.md#metadata-release-checks-m7-and-m8) | In progress | Verify bundled ExifTool, missing-backend behavior, notices, and source in release archives. Cleanup is done; M8 waits for M7. |
| [9 · Time and organization](pimio-v1-implementation.md#increment-9--timestamp-repair-and-organization-workflows) | Proposed; not started | Capture-time provenance, reviewed reconciliation and publication, batch shifts, Browser Apply Order, Library Time Travel, timestamp repair, timezone and Groups of Interest suggestions. Classification awaits libumm U20 without blocking explicit repair. Dataset retention, Browser handoff and ordering remain open; see the [design](capture-time-and-time-zones.md). |
| [10 · Video](pimio-v1-implementation.md#increment-10--video-playback-trim-and-scene-suggestions) | Not started | Go beyond thumbnails to playback, trim, export, and scene suggestions |
| [11 · Location](pimio-v1-implementation.md#increment-11--basic-location) | In progress | The metadata editor accepts coordinates. Add optional maps and verify precision, undo, and round trips. |
| [12 · Release candidate](pimio-v1-implementation.md#increment-12--resilience-performance-packaging-and-release-candidate) | In progress | Library health, resource limits, performance results, legal review, platform sign-off, and promotion risk decision. Unsigned packaging is in place. |

## Follow-ups and risks

- **Browser and Library modes:** five results can change the design.
  - Spike S1 (two libraries in one process) decides whether several libraries
    can be open at once.
  - Spike S6 decides whether an item's earlier versions can be read back from
    Lore, which originals, revert, Picasa import, and conversion all rely on.
    It also measures how much a library grows when metadata is written into
    many files.
  - Save to Disk waits for libumm metadata transfer
    ([U19](libumm-upstream-requests.md#request-status)).
  - Conversion needs encoders. Q18 settled that pimio uses the best codecs;
    spike S8 chooses them and shows they can be built and shipped on every
    platform. Conversion on import (Q17) waits for them.
  - Spike S4 checks pimio's reading of Picasa's files against a real
    Picasa 3.9 where one is available: the frame of a crop on a rotated
    picture, and whether an edit pimio removed comes back from Picasa's
    database. The first gates BL5's authoring and the second BL6b
    ([unknowns](picasa-review.md#20-unknowns-that-pimio-depends-on)).
- **Pictures edited in Picasa:** most carry edits pimio cannot render at
  first. They show their rotation and crop with a badge, lose nothing, and
  cannot be saved to disk from pimio until the
  [next renderers](picasa-browser-editing.md#which-picasa-edits-to-render-next)
  land.
- **Interface:** the work is large. It starts with a prototype (UX0) so the
  look is agreed before screens are built.
- **Capture time:** testing the pinned libumm showed that a time saved without
  an offset in the JPEG and PNG cases tested reads back as UTC, and that
  dates without a time of day are written inconsistently
  ([U21, U22](libumm-upstream-requests.md#request-status)). Affected file
  writes need upstream fixes. Windows and macOS time zone behaviour is
  predicted, not measured: a
  [probe run](capture-time-evidence.md#1-what-was-verified) awaits approval,
  and spike S9 measures it properly.
- **Save to Disk for formats other than JPEG** is required follow-up work after
  BL6 ([Other formats](picasa-browser-editing.md#other-formats-q11)).
- **Not planned yet:** slideshow, side-by-side comparison, albums, printing and
  sharing, and other common features are
  [listed](interface-design.md#19-not-planned-yet) so that leaving them out is
  a decision.
- **LORE verification:** the [0.14 upgrade](../archive/lore-0.14-upgrade.md#acceptance-criteria)
  has local Linux evidence. Confirm the required LORE tests on all three
  CI platforms, the Release workflow, a fresh Linux container, and the Windows
  harness (PowerShell 5.1 and a fresh Sandbox when available).
- **Server promotion:** an interrupted first push may require server-side
  repair. This risk is accepted for alpha only. Track fixes and test allowances
  in [LORE upstream issues](lore-upstream-issues.md).
- **Editing:** crop has a session API but no drag-to-select control; derivative
  export lacks a dedicated dialog. Extend [Field Notes](../manual-testing.md)
  beyond the editor and conflict checks (MT-6.8/6.9) to cover Save failures and retry.
- **Metadata:** see [libumm upstream requests](libumm-upstream-requests.md)
  for capability limits, including video reads without ExifTool and types
  without embedded writers.

## Already implemented

Increments 0–8 cover managed libraries, scan and watch, search, browsing,
backup and restore, server promotion, Save, crop, and rotation. M0–M6 moved
metadata reads, writes, search, and editing to libumm. See the
[completed increments and evidence](../archive/completed.md).

## Updating this board

Update this page in the same change that advances an increment. **In progress**
means deliverables or evidence exist; **complete** requires every deliverable
and its listed acceptance evidence, including required CI and manual checks.
Move completed rows to the [evidence record](../archive/completed.md) with
their outcome and test names. Keep requirements in the
[implementation plan](pimio-v1-implementation.md), not a second status log.

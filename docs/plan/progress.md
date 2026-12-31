# Road to 1.0

**Next: Browser and Library modes, starting with
[BL0](pimio-v1-implementation.md#increment-bl0--decisions-and-spikes).**
The maintainer has answered every design question
([Q1–Q13](browser-and-library-modes.md#2-maintainer-decisions-so-far)), and
all of BL0–BL10 ships before 1.0. BL0 records decisions 0009, 0010, and 0013,
files libumm request U19, and runs spikes S1–S5. Verifying the
release archives (M7–M8) follows this stream: the libumm integration passed
[three-platform CI](https://github.com/dtmland/pimio/actions/runs/47491359085),
but the packaged app still needs checking on Linux, Windows, and macOS.

## Open work

| Increment | Status | What's left |
| --- | --- | --- |
| [BL0–BL8 · Browser and Library modes](pimio-v1-implementation.md#browser-and-library-modes-bl0bl10) | Design revised | Windows and tabs, Browser mode (folders in place, Picasa-compatible edits and undo), library detection, Library import and timeline, capability labels. Required for 1.0. Save to Disk needs libumm request U19. See the [design](browser-and-library-modes.md) and [Browser editing](picasa-browser-editing.md). |
| [BL9–BL10 · Picasa import and conversion](pimio-v1-implementation.md#increment-bl9--picasa-library-import-119) | Not started | Translating Picasa edit history into Lore on import (#119), and format conversion (#121). Required for 1.0. Wait for BL5–BL8. |
| [M7–M8 · Metadata](pimio-v1-implementation.md#metadata-release-checks-m7-and-m8) | In progress | Verify bundled ExifTool, missing-backend behavior, notices, and source in release archives. Cleanup is done; M8 waits for M7. |
| [9 · Time and organization](pimio-v1-implementation.md#increment-9--timestamp-repair-and-organization-workflows) | Not started | Batch shifts, redistribution, drag-and-drop ordering, timezone and group suggestions |
| [10 · Video](pimio-v1-implementation.md#increment-10--video-playback-trim-and-scene-suggestions) | Not started | Go beyond thumbnails to playback, trim, export, and scene suggestions |
| [11 · Location](pimio-v1-implementation.md#increment-11--basic-location) | In progress | The metadata editor accepts coordinates. Add optional maps and verify precision, undo, and round trips. |
| [12 · Release candidate](pimio-v1-implementation.md#increment-12--resilience-performance-packaging-and-release-candidate) | In progress | Library health, resource limits, performance results, legal review, platform sign-off, and promotion risk decision. Unsigned packaging is in place. |

## Follow-ups and risks

- **Browser and Library modes:** spike S1 (two libraries in one process)
  decides whether several libraries can be open at once. Save to Disk waits for
  libumm metadata transfer ([U19](libumm-upstream-requests.md#request-status)),
  and each import becomes one Lore commit (Q8), whose size at scale spike S5
  measures. Keeping the original before a file's first metadata write doubles
  the space that file uses; only changed files are copied.
- **Save to Disk for formats other than JPEG** is required follow-up work after
  BL6 ([Other formats](picasa-browser-editing.md#other-formats-q11)).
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

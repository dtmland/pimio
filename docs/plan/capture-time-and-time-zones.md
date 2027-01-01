# Capture time and time zones

> **Status: proposed design. Nothing here is implemented.** This page answers
> [#126](https://github.com/dtmland/pimio/issues/126) and scopes
> [Increment 9](pimio-v1-implementation.md#increment-9--timestamp-repair-and-organization-workflows).
> What was measured, how, and what could not be checked is in the
> [evidence](capture-time-evidence.md). Open decisions are in
> [section 14](#14-open-decisions-and-defaults).

## 1. Summary

- #126 asks pimio to reconstruct a photo's time zone. The need underneath is
  smaller. **A capture time is two facts: the time the clock showed, and how
  far that clock was from UTC.** The place, the time zone, and the
  daylight-saving rules are only ways to work out the second fact.
- pimio therefore **saves a clock time and a numeric offset, never a zone
  name.** A saved offset is complete in itself. It needs no database to read,
  and no database update can change it. Most of the ticket's questions about
  versions, updates, and provenance go away with that one choice.
- **One command, Adjust Date and Time…,** does the three jobs people have:
  shift a batch whose clock was wrong, set a date on media that has none, and
  say which time zone the clock was in. It previews every change and writes
  only what the user applies.
- pimio **suggests** an offset from what it knows and **never applies a
  suggestion unasked.** Where there are two possible answers it shows both and
  waits.
- **Order** uses the instant where the offset is known. Media without an offset
  needs one stated assumption, the user's *home time zone*, and stays marked
  until it is fixed.
- pimio should **ship its own time zone rules** (one experimental IANA build
  measured about 235 KB), so that platforms use the same rules, including
  historical data on Windows.
  Looking up a zone from coordinates is an optional second step. No online
  service is needed.
- The largest obstacles are outside this design: **six gaps in libumm**, found
  by testing the pinned release. For example, a time saved to a JPEG with no
  offset reads back as UTC.

## 2. What #126 is really asking for

The ticket lists many mechanisms. They serve four needs:

| Need | In the ticket's words |
| --- | --- |
| **Order.** Everything on one timeline, in the order it happened, across cameras, phones, scans, and trips. | "sorted chronologically alongside other media" |
| **The clock on the wall.** A photo taken at noon in Tokyo should say noon. | "Preserve the user's local-clock intent" |
| **Portability.** The repair should travel inside the file. | "understood by other applications" |
| **Honesty.** Nothing invented, doubt shown, confirmed choices left alone. | "a best-effort reconstruction, not a guarantee of historical truth" |

All four rest on one observation. A capture time is two facts:

```
clock time   2023-07-15 12:00       what the camera's clock showed
offset             −04:00           how far that clock was from UTC
             ──────────────────
instant      2023-07-15 16:00 UTC   clock time minus offset
```

- The **clock time** is what people remember and what pimio should show.
- The **offset** places that clock time on the world's one timeline. Ordering
  across time zones needs it, and nothing else does.
- A **place** and a **date** are not part of a capture time. They are
  *evidence* for the offset. A **time zone** is the rule book that turns the
  two into an offset: "New York, in July 2023, was four hours behind UTC."

So reconstructing a time zone means **filling in one missing number.**
Repairing a capture time means correcting the clock time, which Increment 9
already plans as batch shifts. The two belong in one tool.

This is also why the ticket feels large. It mixes the two facts with the many
ways of finding the second one. Sorted by that distinction, each idea gets a
short answer:

| Idea in #126 (and #124, #125) | Answer | Why |
| --- | --- | --- |
| Suggest the zone from where the photo was taken | **Keep, as a suggestion** | The place is the best evidence there is. It fills in the offset and is never applied unasked (section 6). |
| Apply that zone's rules for the date, with daylight saving | **Keep, and ship the rules with pimio** | The rules that come with each operating system differ, and Qt says of Windows' that they "may only be accurate for the current year" (section 8.1). |
| An offline lookup database | **Keep, optional, as a second step** | Everything else works with a city picker alone. The map adds convenience, and its data carries licence duties (section 8.2). |
| An online lookup service | **Leave out** | It sends photo locations to a third party, needs a key and a network, and is no better at history. |
| Historical boundary atlases | **Leave out for now; say what is unreliable instead** | No suitable comprehensive historical boundary dataset was identified. Today's map and each zone's history have known limitations (section 8.2). |
| Gaps and folds at daylight-saving changes | **Keep, as one rule** | A change produces two candidate offsets where there is normally one. pimio shows both and never picks (section 6). |
| Precedence between offsets, zone names, GPS time, and the user | **Simplify** | What the file or the user says is a fact to protect. Everything else is a suggestion. |
| A neighbouring photo as a hint | **Keep** | Cheap, and usually right within a trip. |
| GPS time as independent evidence | **Later** | libumm does not yet expose it as a value (U23). |
| Recording which data produced a result | **Simplify** | One line in the library's history entry. Nothing private in the file. |
| Re-checking saved results when data is updated; keeping old databases | **Replace** | A saved offset is a number and cannot change. A "time zone does not match location" filter does the checking, with whatever data is current. |
| Working out the operating system's database version | **Leave out** | Not needed once pimio ships its own data. |
| Which metadata fields to write, per format | **Keep; it is libumm's job** | Measured for ten file types (section 9). Six gaps go upstream (section 10). |
| Sort by the derived instant | **Keep, with one stated assumption** | Media without an offset has no instant. Placing it needs a home time zone (section 7). |
| A zone name stored with each item | **Leave out** | No standard field holds one, and the offset already says what is needed. |
| A bulk time-zone repair wizard | **Replace** | A "No time zone" filter and the same dialog. |
| A downloadable time-zone data add-on (#124) | **Not needed for the rules initially** | An experimental rules build is small enough to bundle; packaging size still needs measurement. Historical rules can also be corrected in later releases. |
| A lookup server (#125) | **Not needed for this** | Nothing to host when the lookup is a local file. |

**Other photo managers have the same shape.** None of those examined shows
the user a database, a version, or a boundary
([evidence](capture-time-evidence.md#5-other-applications)):

- Apple Photos offers one dialog: a date, a time, and a time zone chosen from
  a map or by city. Google Photos edits a date and time, and for a selection
  either shifts them all or sets one value.
- Lightroom Classic, Photo Mechanic, and digiKam shift a batch by correcting
  one photo, or set one value for all.
- Immich and PhotoPrism work out a zone from coordinates. Immich orders its
  timeline by each item's local day, then by instant.
- Where they fall short is honesty. In a controlled test, Apple Photos fell
  back to the computer's own zone. Immich infers a zone in the background,
  and no confirmation step was found. darktable throws the offset away. None
  was found to ask which of two repeated hours was meant.

pimio's version is the familiar dialog with those gaps closed.

## 3. What pimio does today

| Finding | Evidence | Consequence |
| --- | --- | --- |
| The model already holds both facts. | `core::CaptureTime` is a wall clock with an optional offset (`metadata.h:101`). | Keep it. This design adds no new kind of time. |
| Order ignores the offset. | `CaptureTime::sortKeyMSecs` reads the wall clock as if it were UTC (`metadata.cpp:332`). The projection stores `capture_has_offset` and never uses it. A test meant to prove instants are compared passes either way, because its ids happen to rise with its clock times (`tst_projection_metadata.cpp:78`). | Today's order is clock-time order. Changing it is a decision (section 7). |
| Editing a time keeps the old offset. | `applyDateCreatedEdit` reuses the previous offset when the typed text has none (`library_session.cpp:243`). | Moving a July photo to January keeps July's offset. |
| With no capture date, the file's date is shown in the computer's time zone. | The reader falls back to `QFileInfo::lastModified()` as a wall clock (`umm_metadata_reader.cpp:392`). | The same folder sorts differently on computers in different zones. |
| A date known only to the year or month is not a time. | The reader converts only full date-times (`umm_metadata_reader.cpp:169`); the rest sort first. | BL7b's partial-date rule owns this. |
| A video whose only date is in its container has no capture time. | The reader asks libumm only for `videoTechnical`, so that date is not read. libumm's camera-style test video is such a file. | It sorts by its file date. |
| The date field is one line of ISO text. | [Interface audit](interface-design.md#2-where-the-interface-stands-today). | UX2's date control replaces it. |
| Setting a clock time **with** an offset worked in the tested cases. | Written through the pinned libumm and read back with ExifTool, using a sidecar for BMP ([evidence](capture-time-evidence.md#4-what-libumm-reads-and-writes)). | Start the time zone job with verified cases; test other formats and failure paths. |
| Setting a clock time **without** an offset does not survive in the JPEG and PNG cases tested. | It reads back as `+00:00` (same evidence). pimio's read-back check would then reject the save; that follows from `umm_metadata_writer.cpp:805` and was not run. | Shift and Set are blocked for those cases until libumm changes (section 10). Other formats need testing. |

## 4. The model

**A capture time** is a clock time and, when known, an offset. The clock time
keeps the precision it has: a year, a month, a day, or a time of day. An offset
only has meaning beside a time of day.

| State | Shown as | On the timeline |
| --- | --- | --- |
| Offset known | "15 July 2023, 12:00 (UTC−04:00)" | At its instant |
| Offset unknown | "15 July 2023, 12:00", with "time zone not recorded" in the inspector | Where the home time zone puts it, marked as assumed |
| Date without a time of day | "June 1985" | By BL7b's partial-date rule |
| No capture date | "File date: …" | At the file's own date, marked |

**The home time zone** is where the user's photos were mostly taken. It does
three things: it places media that has no offset, it is the suggestion of last
resort, and it is offered as the camera's clock zone for media taken away from
home. pimio proposes the computer's zone and uses it only once the user has
accepted or changed it. A library keeps its own, so the same library orders
the same way on every computer. Browser tabs use the one in Preferences.

**What pimio never does:**

- use the computer's time zone without the user having accepted it;
- write an assumed offset into a file;
- change a clock time because a time zone was set, unless the user said the
  clock was on another zone's time;
- choose between two candidate offsets for a write on the user's behalf.
  Timeline placement has a separate, explicitly marked convention (section 7).

## 5. Adjust Date and Time

One command in the Picture menu, for the selection, in both modes, for photos
and videos alike.

### 5.1 Three jobs

| Job | When | What changes |
| --- | --- | --- |
| **Shift** | The clock was wrong by a fixed amount: daylight saving forgotten, the wrong year, never set. | Every clock time moves by the same amount. Enter the amount, or correct one item and the rest follow. Offsets stay as they are. |
| **Set** | There is no date, or a meaningless one: scans, files from messaging apps. | One date for all, at the precision known. Optionally spaced a little apart to keep the order on screen, which is how a [custom order (#123)](https://github.com/dtmland/pimio/issues/123) becomes dates. |
| **Time zone** | The clock time is right, or was on another zone's time, and the offset is missing or wrong. | The offset. The clock time changes only in the second case below. |

- **Shift keeps each offset.** A shift long enough to cross a daylight-saving
  change can leave an offset that no longer fits. The preview says so where
  pimio has a suggestion to compare with, and changes nothing.
- **Set replaces the whole capture time.** The old offset goes with the old
  time, unless the time zone questions are answered in the same step.
- The date arithmetic is libumm's (`umm::shift`, `umm::withOffset`, U8),
  reached through the metadata adapter.

### 5.2 The time zone job asks two questions

1. **Where were these taken?** A suggestion is filled in when pimio has one
   (section 6). Otherwise the user types a city or zone, or as a last resort an
   offset.
2. **What was the camera's clock set to?** "The same place" by default.

| Answers | Meaning | Result |
| --- | --- | --- |
| Taken in Tokyo; clock on Tokyo time | The clock was right and the file does not say so. | The offset `+09:00` is added. The clock time is untouched. |
| Taken in Tokyo; clock on New York time | The camera was left on home time. | The clock time moves by the difference between the two zones on that date, and the offset becomes `+09:00`. |

The second question is why this needs no separate "shift by a number of
hours": the user says what happened, and pimio works out the hours, including
across a daylight-saving change in either place. A clock time that happened
twice, or never, in the zone the clock was set to gives two candidates
(section 6.2). Once the instant is known, its clock time in the place's zone
is always single.

### 5.3 Preview, then apply

The dialog lists every selected item with its time now, its time after, the
resulting instant, and a status:

| Status | Meaning |
| --- | --- |
| Will change | A plain before and after. |
| No change | Already as requested. |
| Skipped: has a time zone | The file already records an offset. Left alone unless the user includes it (section 6.3). |
| Needs your choice | Two candidates. Pick one for this item, pick the same way for all like it, or leave it. |
| Cannot be written | With libumm's reason: the file type, a missing backend, a read-only file. |

- **Apply** changes the items that can change and says how many were left.
  Nothing is counted as changed until it has been read back.
- **In Browser mode** the files are written on Apply under
  [BL6a's rules](picasa-browser-editing.md#7-metadata-edits-in-browser-mode):
  the original is kept first, each file is re-read before it is written, and
  the space needed is shown.
- **In a library** the change waits as an unsaved edit. Save makes one history
  entry; Cancel discards it. The dialog shows the
  [space the rewrite will add](library-storage-and-history.md#3-what-storage-costs).
- **A failure** on one item is reported with its reason and does not stop the
  others. **Cancel** during a long run stops before the next item and reports
  what was done.
- **Undo** is the mode's own: in-session undo in a Browser tab, undo before
  Save in a library, and the item's history afterwards.

### 5.4 Finding what needs attention

Three filters, beside the ones UX2 delivers: **No time zone**, **No capture
date**, and **Time zone does not match location**. They replace a repair
wizard: filter, select all, Adjust Date and Time. Tiles get no new badge.

### 5.5 The inspector's date control

The inspector edits one item, or several, by the same rules. It shows the
clock time, its precision, and the offset as separate parts, with "time zone
not recorded" where there is none. Changing the clock time keeps the recorded
offset in view beside it, and says when the new date no longer fits it. Today
the offset is kept out of sight (section 3).

## 6. Suggestions and doubt

### 6.1 What counts as evidence

| Evidence | Gives | Weight | Arrives with |
| --- | --- | --- | --- |
| An offset already in the file | The offset | A fact to protect, not proof (section 6.3) | Today |
| Coordinates in the file | One or more zones, then an offset for that date | Strong, unless near a border | 9d, with the lookup |
| GPS time beside the clock time | The offset directly, with no map | Strong when the two differ by a whole offset to within minutes | 9e, needs U23 |
| Neighbours: items nearby in time, from the same folder or import, that have an offset | Their offset | Medium | 9d |
| The home time zone | Its offset for that date | Weak: an assumption | 9b |
| The user: a city, a zone, or an offset | The offset | Decisive | 9b |

Each suggestion names its evidence in plain words, for example "from the
location in the file (Asia/Tokyo)" or "like 85 photos taken the same day".

### 6.2 One rule for doubt

**A suggestion is a list of candidate offsets, each with a reason.** One
candidate may be filled in with any warning visible, and still needs Apply.
When there are several, the user picks, or leaves the item as it is; pimio
never fills in one of several.

| Situation | What pimio shows | Filled in? |
| --- | --- | --- |
| The clock time happened twice (clocks went back) | Both offsets, as "the first 01:30" and "the second 01:30" | No |
| The clock time never happened (clocks went forward) | That a correctly set clock could not have shown it, and both offsets: the one from before the change (the clock had not yet been moved on) and the one from after (it had been moved on early). If neither fits, the clock time itself is wrong, and Shift corrects it. The clock time is never adjusted silently. | No |
| The place has two zones: a disputed area, or Xinjiang, where two clock times are in use | Each zone with its offset. If all of them give the same offset on that date, there is nothing to choose. | Only if they agree |
| The place is close to a zone border | The suggestion, with "near a time zone border" | Yes, with the warning |
| At sea, or no zone found | No suggestion from the place | — |
| Before 1970 | The suggestion, with "time zone records before 1970 are incomplete" | Yes, with the warning |
| Before the place had standard time | No suggestion when the historical offset has seconds, which the proposed minute-precision representation cannot preserve. | — |
| The date is later than pimio's time zone data | The suggestion, with "newer than pimio's time zone data" | Yes, with the warning |
| The zone name is unknown to the rules data | No suggestion, naming the zone | — |
| No time of day, or no date | The time zone job is unavailable, with the reason | — |
| A video with only a container time | Two readings: the container time is UTC, as the standard says, or it is the camera's clock time. Each shows the clock time it would give. | No |
| libumm reports a conflict for the date | The conflict is settled first, with the choice the inspector already offers | — |

### 6.3 What takes precedence

1. **What the file records**, including anything the user confirmed earlier,
   which is by then simply what the file records. A time zone batch skips
   items that already have an offset and says so. The user can include them,
   and then sees both values.
2. **Suggestions**, in the order of the table in section 6.1, and never
   without Apply.

An offset in a file is not proof. Programs invent them: ExifTool given a time
with no zone writes the offset of the computer it runs on
([evidence](capture-time-evidence.md#4-what-libumm-reads-and-writes)). So pimio
protects a recorded offset from being overwritten by accident, and the "does
not match location" filter finds the ones worth a second look.

## 7. Order

### 7.1 The rule

Each item gets one position:

1. **Offset known:** its instant.
2. **Offset unknown:** its clock time read in the home time zone. The item is
   marked as assumed, and nothing is written. If that clock time falls in a
   gap or fold of the home zone, the earlier of the instants calculated using
   the offsets on either side is used as a deterministic sort key, marked as
   ambiguous. In a gap neither is a valid local-time conversion. This
   convention only places the item; it never chooses an offset for a write.
3. **No home time zone accepted yet:** every item is placed by clock time and
   offsets are ignored, exactly as today. Nothing changes until the user opts
   in.
4. **No time of day:** where BL7b's partial-date rule puts it.
5. **No capture date:** at the file's own date, marked.

Ties fall back to clock time and then to the item id, which ascends in both
directions as it does now.

Changing the home zone or rules data can reorder assumed items; it does not
change their files. Rebuild the relevant keys when either changes and show
the assumption in the interface.

**Days are grouped by each item's own clock date,** so a photo taken at 23:30
belongs to that day wherever it was taken. A view grouped by day orders the
days first and uses the position within each day. A view with no groups uses
the position alone. Immich orders its timeline the same way.

### 7.2 Why an assumption cannot be avoided

An item without an offset has no place on the timeline, so any order that
mixes it with items that have one assumes something about it.

| Situation | By clock time (today) | By instant, unknown read as UTC | By instant, unknown read in the home zone |
| --- | --- | --- | --- |
| At home: a phone that records offsets, a camera that does not | Right | Wrong by the home offset | Right |
| A trip: camera set to local time, no offset; phone records offsets | Right | Wrong | Wrong until "taken in" is set |
| A trip: camera left on home time; phone records offsets | Wrong until shifted | Wrong | Right |
| A travel day across zones, every offset known | Wrong | Right | Right |

No rule is right in every row. Reading unknowns in the home zone is right for
the commonest case, is wrong only where a repair is due anyway, and is the
only choice that becomes fully right as items are fixed. Clock-time order can
never get the last row right: leave Tokyo on Monday afternoon, land in Los
Angeles on Monday morning, and the arrival sorts before the departure.

### 7.3 What changes

- `CaptureTime::sortKeyMSecs` becomes a placement that takes the home time
  zone. The projection's capture key is built from it, and
  `capture_has_offset` drives the "No time zone" filter.
- The cases above join the ordering contract that
  [BL1a](pimio-v1-implementation.md#increment-bl1--tile-layer-and-session-split)
  writes down, so the projection and Browser mode's in-memory sort agree.
- The file-date fallback stops depending on the computer's zone: a file's
  date is an instant. FAT-family volumes store a local time and stay
  best-effort, as the [platform policy](../supported-platforms.md) says.

## 8. Data and components

Two separate questions, as #126 says: which rules turn a zone and a date into
an offset, and which map turns coordinates into a zone.

### 8.1 Clock rules

| Option | Adds | Same answer on every platform | Old dates on Windows | Knows which data it used |
| --- | --- | --- | --- | --- |
| Qt's `QTimeZone` with each platform's data | Nothing | No | Limited where Qt reads the registry, which it documents as "severely limited" | No |
| Qt 6.9 or later with its `std::chrono` backend | A Qt upgrade and a custom Qt build; Qt keeps the backend off by default, citing the standard libraries' defects | No | Depends on the standard library | No |
| C++20 `std::chrono` directly | Nothing | No. Wrong on two of our test dates with GCC 13, and still experimental in the LLVM library that macOS uses | Uses Windows' ICU | Yes |
| **CCTZ reading IANA data that pimio ships** | CCTZ (Apache-2.0) and the data (public domain) | **Yes, with the same bundle** | **Bundled IANA history, subject to its limits** | **Yes, because pimio builds it** |
| Howard Hinnant's `date` with IANA source files | `date` (MIT) and the data | Yes, with the same bundle | IANA history, but it does not read the pre-1970 file | Yes |
| ICU | About 27 MiB of data, by ICU's own example | Yes, with the same data | IANA history, subject to its limits | Yes |

**Recommendation: ship the IANA data and read it with CCTZ.**

- **Old dates are the point** of a repair tool, and they are where platforms
  differ. On Linux, Qt 6.8.3 matched the reference on every date tested. On
  Windows, Qt's source and documentation predict wrong offsets for dates
  before the registry's earliest rule, and distinct zones collapsed into one.
  That prediction is not yet measured (section 13).
- **Small in the experiment.** One compact build with selected pre-1970 data
  measured 234,599 apparent bytes; packaged size and link handling remain to
  be measured.
- **It settles provenance.** `QTimeZone` cannot say which data it used. Data
  that pimio builds has a version and a checksum pimio knows.
- **Checked here.** CCTZ gave the expected answer on each of the 16 test
  dates tried, against three data builds, including the two dates the C++
  standard library got wrong.

Both Qt and CCTZ can report a gap or a fold without choosing; the
[evidence](capture-time-evidence.md#2-clock-rules) shows how. The engine sits
behind one small interface, so spike S9 can still overturn this choice.

**Updates.** New data arrives with a pimio release. Older data can be wrong
for future dates after rule changes, and later releases can also correct
historical entries. Section 6.2 warns for dates newer than the data and
before 1970; those warnings cannot identify every historical error.

### 8.2 From a place to a zone

| Option | Verdict |
| --- | --- |
| **No map; a city and zone picker only** | The first step (9b). Complete on its own. |
| **ZoneDetect**, a small C library, with a database pimio builds | **The candidate for 9d, after spike S10.** Built from the 2026f boundary data, its 5 MB database agreed with a separate implementation on 99.991% of 100,000 random points. Both use the same boundary source, so this is not independent geographic truth. Its smallest database format returned nothing for parts of Dubai, Qatar, and Iran, so that format is not to be used. Maintenance is occasional. |
| tzf-rs | Well maintained and faster, but it is Rust, and no C interface was found: a Rust toolchain or prebuilt libraries in all four build contexts. |
| pimio's own reader over the raw boundary data | No new code dependency, but it rebuilds what the two above already do. |
| An online service | Left out (section 2). Google's own documentation says its service does not account for a place having belonged to another zone. |

All of them draw on the same data, the
[Timezone Boundary Builder](https://github.com/evansiroky/timezone-boundary-builder),
and three rules follow from it:

- **Use the full dataset, never the `-now` variant.** `-now` merges zones that
  agree today, and is wrong for the past by design.
- **The lookup is optional at run time.** Without the data, "suggest from
  location" is unavailable and says why. This is also where a later add-on
  (#124) could plug in.
- **The map is of today's boundaries.** Read with each zone's own history it
  is right wherever the zone database gave a place its own zone when it
  changed, as it did for Beulah, North Dakota. It is wrong where the database
  did not, as in the part of Kearny County, Kansas, that was on mountain time
  until 1990, and it is weaker before 1970. No suitable comprehensive
  historical boundary dataset was identified, so pimio warns where it can
  (section 6.2); a warning cannot catch every incorrect suggestion.

### 8.3 Licences

| Component | Licence | Duty |
| --- | --- | --- |
| IANA time zone database | Public domain | None |
| CCTZ | Apache-2.0 | Notices. Compatible with GPL-3.0 conveyance. |
| ZoneDetect | BSD-3-Clause | Notices |
| Boundary data, and any database built from it | ODbL 1.0 | Attribution, the same licence on the built database, and an offer of that database or of the way it was made |

These go into the [bill of materials](../dependency-bom.md) when they are
integrated, with the usual legal review. This is not legal advice.

### 8.4 Where the code goes

| Scope | Holds |
| --- | --- |
| `pimio::core` | `CaptureTime` with precision; the placement of section 7; the candidate list; the `TimeZoneRules` and `ZoneLookup` interfaces, with fakes for tests |
| `pimio::timezone` (new) | The CCTZ and ZoneDetect adapters and the suggestion engine. Qt Core only. It never reads the computer's time zone. |
| `pimio::metadata` | Shift and offset arithmetic through libumm. No time zone logic. |
| `pimio::editing` | The plan for a selection (each item's before, after, and status) and its application through the existing edit services |
| `pimio::projection`, `pimio::tiles` | The capture key and the three filters |
| `pimio::app` | The dialog, the inspector's date control, and the home time zone |

## 9. What is saved, and where

### 9.1 In the file

pimio writes the canonical `dateCreated` and nothing else. What that becomes
in each file type is libumm's decision. Measured with the pinned release, and
read back with ExifTool:

| File type | Written for a clock time with an offset | Limit |
| --- | --- | --- |
| JPEG, TIFF, DNG | XMP `photoshop:DateCreated`; EXIF `DateTimeOriginal` and `OffsetTimeOriginal`; IPTC date and time | U20, U21 |
| PNG | XMP and IPTC. No EXIF. | A program that reads only EXIF sees no date. U20, U21 |
| WebP, HEIC, AVIF | XMP and EXIF | HEIC and AVIF need ExifTool |
| MP4, MOV | XMP and Apple's `Keys:CreationDate` | The container's own creation time is left as it was (U22), so programs that read only that still see the old time |
| BMP; by libumm's documentation also MKV, AVI, WAV, ASF | An `.xmp` sidecar. An embedded write is refused. | The approved sidecar types of decision 0007 |

Offsets that are not whole hours (`+05:45`, `+13:45`, `−03:30`) round-trip.
Camera makers' own RAW formats were not tested.
What other programs then show is not something pimio can promise. Some honour
the offset, and others order by clock time alone: darktable discards the
offset when it reads a date. The
[manual matrix](capture-time-evidence.md#64-manual-interoperability-matrix)
records what each one does.

### 9.2 In the library's history

Each Save already becomes one history entry, and
[BL7](library-storage-and-history.md#5-history-is-a-list-of-operations) gives
entries a structured operation. For this command it records:

- the job and its inputs: the shift, the date, or the zones chosen;
- for each kind of suggestion used, its evidence and how many items it
  covered;
- the choices made for items with two candidates;
- the versions of the rules data and the boundary data, which pimio knows
  because it ships them.

That is the provenance #126 asks for, kept where history already lives.
Browser mode has no history by design: it keeps the original file and
in-session undo, and nothing more.

### 9.3 Nowhere

No zone name, confidence, or data version is stored with an item, in the file
or in its record. "Time zone assumed" is not stored either: it is simply the
absence of an offset.

### 9.4 When the data changes

Saved values never change. New data changes future suggestions only. pimio
does not recalculate, so it has no need to keep old data. The "time zone does
not match location" filter compares what is saved with what the current data
suggests, on request, and lists the differences for review.

## 10. What libumm must change

Found by writing with libumm 0.3.2 and reading back with ExifTool 13.64. Each
is recorded in the [upstream tracker](libumm-upstream-requests.md#request-status)
and is not to be worked around in pimio.

| # | What happens now | What pimio needs | Blocks |
| --- | --- | --- | --- |
| U20 | A clock time with no offset, written in the tested JPEG and PNG cases, reads back as `+00:00`. | An unknown offset stays unknown through a write. | Shift and Set on those files without an offset (9c) |
| U21 | Writing a value that lacks something the file has leaves the old part behind: a stale offset, or a full EXIF date beside a year-only one. A date without a time reads back as midnight. | After a write, every representation agrees with the value, at its precision. | Removing a wrong offset; dating scans to a year, month, or day (9c) |
| U22 | A date held only in an MP4 or MOV container is read only on request, an unset one becomes "year 0" and overrides a real date, and the tested container time is left unchanged. | Ignore unset dates; define and report appropriate capture-time interoperability without assuming every container creation field means capture. | Camera videos (9e) |
| U23 | GPS date and time arrive as raw text. | A typed UTC value. | GPS time as evidence (9e) |
| U24 | A write that changed nothing can report success. | A failure. | Nothing; pimio's read-back check catches it and must stay |
| U25 | The same instant written as local time with an offset in EXIF and as UTC in XMP is reported as a disagreement, and the UTC form wins. | Equal instants treated as agreeing, keeping the clock time. | Nothing; affects what is shown for such files |

The tested known-offset writes do not need U20 or U21. They do not prove all
formats, existing conflicts, or failure and recovery cases work. Scope 9b to
verified cases and surface unsupported or failed writes; unresolved upstream
issues may still block individual files.

## 11. Increments

Increment 9 is delivered in steps. The
[implementation plan](pimio-v1-implementation.md#increment-9--timestamp-repair-and-organization-workflows)
has the acceptance criteria.

| Step | Delivers | Needs |
| --- | --- | --- |
| 9a Time model, rules, and order | Precision in `CaptureTime`; the rules engine and its data; the placement of section 7; the home time zone; the "No time zone" and "No capture date" filters; a file-date fallback that does not depend on the computer | BL1a, BL7b; spike S9; decisions T1, T2, T4 |
| 9b The command and the time zone job | Adjust Date and Time: the plan, the preview, and its application in both modes. The city and zone picker; the two questions; two candidates at a clock change; recorded offsets protected; the history operation; the inspector's date control | 9a; BL6a, BL7c, UX2 |
| 9c Shift and Set | The other two jobs, at every precision; spacing in the current order | 9b; U20, U21 |
| 9d Suggestions | From coordinates and neighbours, building on the home-zone suggestion in 9b; the "does not match location" filter; an offer after a location is assigned | 9b; spike S10, decision T3 |
| 9e Videos and GPS time | Container dates read with their two readings and written; GPS time as a cross-check | 9b; U22, U23 |

Reordering by drag and drop
([#123](https://github.com/dtmland/pimio/issues/123)) and group suggestions
([#122](https://github.com/dtmland/pimio/issues/122)) stay in Increment 9
unchanged, as step 9f. The steps put tested known-offset cases first; 9b's
remaining format and recovery coverage still needs verification.

**Spikes**

- **S9, clock rules in every build context.** Build CCTZ and the data bundle
  in CI, Release, the Linux container, and the Windows harness, and run the
  [test dates](capture-time-evidence.md#21-test-dates-and-expected-results) on
  all three platforms beside Qt's own `QTimeZone`. Outcome: decision T2, with
  measured Windows and macOS results in place of today's predictions.
- **S10, the lookup.** Build ZoneDetect with each compiler, load a database
  pimio built, and compare a fixed list of places and a random sample with a
  reference. Outcome: decision T3.

**Decisions to record:** 0018, the capture time model and order (T1), and
0019, time zone data and components (T2, T4), both before 9a. S10's result
adds the lookup (T3) to 0019 before 9d.

**Relationship to Increment 11 (location).** The two meet at one point.
Coordinates are evidence for the offset, so when a location is assigned or
corrected on an item with a time of day, pimio offers the matching time zone
as a suggestion, and never applies it. Neither increment waits for the other.
The lookup needs coordinates, not a map display, and the picker needs neither.

**Build impact.** This change is documentation only. CCTZ, the data bundle,
ZoneDetect, and its database are each a build change when they arrive: a pin
with a checksum in one `cmake/` module, checked in every build context, with
rows in the bill of materials and notices in the archives.

## 12. How it is tested

The [test plan](capture-time-evidence.md#6-test-plan) lists the cases and
expected results that #126 asks for. In outline:

| Tier | Checks |
| --- | --- |
| Darkroom | The test dates, table-driven, with the same expected values on all three platforms; the placement and ordering cases; the plan for mixed selections; write and read-back per file type with ExifTool as the independent reader; saved values unchanged after the data is swapped |
| Studio | The dialog: preview, a choice between two candidates, Apply, Cancel, and what a screen reader is told about a warning |
| Field Notes | What other programs show for files pimio wrote, including iCloud and Google Photos where available |

## 13. Risks

| Risk | Mitigation |
| --- | --- |
| Windows and macOS are not measured. The case for shipping rules data rests on Qt's source and documentation. | A probe is ready and waiting for the maintainer to approve its run ([evidence](capture-time-evidence.md#1-what-was-verified)). S9 measures it properly before anything depends on it. |
| libumm changes take time, and 9c waits for two of them. | Start with 9a and verified 9b cases; surface unsupported cases. The requests carry observations for reproduction. |
| A new order surprises users. | Nothing changes until a home time zone is accepted. Assumed items are marked and filterable. |
| The home time zone is wrong for a trip. | It is an assumption that is shown, not a value that is written. Setting "taken in" fixes it. |
| ZoneDetect is lightly maintained and one of its formats is faulty. | The lookup is optional and behind an interface. S10 tests the format pimio would ship. tzf-rs remains the alternative. |
| The boundary data's licence duties are missed. | Recorded in the bill of materials now; attribution and the build method ship with the data. |
| A suggestion for an old date is wrong. | Warnings before 1970 and beyond the data; nothing applied unasked; the original always recoverable. |
| A batch rewrites every file and doubles a library's store. | Spike S6 measures it. The confirmation shows the space. The filters make it natural to work a folder or a trip at a time. |
| A write is reported but did not happen. | The read-back check stays, and Apply counts only what it confirmed. |

## 14. Open decisions and defaults

### Questions for the maintainer

1. **T1: Order by instant, with a home time zone.** Section 7. The alternative
   keeps today's clock-time order, which is simpler and can never order a
   journey across zones. Recommended: by instant, opt-in through the home
   time zone.
2. **T2: Ship the time zone rules.** Section 8.1. The alternative is Qt with
   each platform's data: no new dependency, with different answers for old
   dates on Windows. Recommended: ship them, with CCTZ, confirmed by S9.
3. **T3: A lookup from coordinates.** Section 8.2. Recommended: yes, as 9d,
   with ZoneDetect if S10 passes. The feature is complete without it.
4. **T4: Include the pre-1970 data.** The IANA database keeps this in a
   separate file that it calls less reliable; Debian and Ubuntu include it.
   With it, Oslo in June 1959 is `+02:00`; without it, `+01:00`. Recommended:
   include it, and keep the "before 1970" warning.
5. **T5: File the libumm requests U20–U25.** Section 10. U20 and U21 block
   the batch shifts and redistribution that Increment 9 already plans, with or
   without this design.

### Defaults used unless you object

- **D1.** The command is called Adjust Date and Time… and lives in the
  Picture menu.
- **D2.** pimio saves a clock time and an offset. It saves no zone name.
- **D3.** A time zone batch skips items that already record an offset.
- **D4.** Two candidates are never chosen between automatically for a write,
  including by "the same as last time". Placement uses the marked convention
  in section 7.
- **D5.** No suggestion at sea, or before a place had standard time.
- **D6.** No online lookup in 1.0.
- **D7.** A date held only in a video's container is a clock time with an
  unknown offset until the user says which reading is right.
- **D8.** pimio proposes the computer's zone as the home time zone once, as a
  notification, and uses it only after it is accepted.
- **D9.** Suggestions carry reasons and warnings in words, not a numeric
  score.
- **D10.** Provenance is kept in the history entry only.

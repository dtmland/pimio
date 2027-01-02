# Capture time: evidence and test plan

> **Status: research record for
> [#126](https://github.com/dtmland/pimio/issues/126).** This page backs the
> [capture time design](capture-time-and-time-zones.md). It records what was
> measured on 2026-12-31, with which versions, what could not be checked, and
> the tests Increment 9 should carry. Nothing here is product code.

## 1. What was verified

| Subject | How | Level |
| --- | --- | --- |
| pimio's current behaviour | Reading the code at `d2eb1a2` | **Read, not run.** The environment has no Qt development kit, so pimio was not built. |
| Clock rules on Linux | Three engines on 34 dates (section 2) | **Run** |
| Clock rules on Windows and macOS | Qt's source at `v6.8.3` | **Predicted.** A probe is waiting to run (below). |
| Rules data: size and build options | IANA 2026f built four ways | **Run** |
| Lookup from coordinates | ZoneDetect and four databases built from boundary data 2026f, compared with tzf on 100,000 points | **Run on Linux.** MSVC and Apple Clang builds were not tried. |
| libumm | A test program linked to libumm 0.3.2, built from the pinned archive, with ExifTool 13.64 as backend and as the independent reader. Both checksums matched pimio's pins. | **Run** |
| Other applications | Source read for Immich and darktable; the rest from documentation and third-party reports | **Mixed**, marked per row in section 5 |
| Standards | Adobe's XMP documentation, IANA's `theory.html`, ExifTool's source | **Read.** The CIPA Exif and Metadata Working Group documents could not be reached and are not quoted. |

**Limits of the environment.** Only GitHub and PyPI could be reached. Qt's
download and documentation sites, iana.org, and ZoneDetect's download site
could not. So Qt 6.8.3 was exercised through the QtCore library in the
PySide6 6.8.3 wheel, the IANA database came from its GitHub mirror
(`eggert/tz`, tag `2026f`), Qt's documentation was read from the comments in
its source, and the ZoneDetect database was built here instead of downloaded.

**The probe waiting for approval.** A throwaway branch,
`research/126-tz-probe`, holds a workflow that runs the 34 dates through
`QTimeZone` on `ubuntu-24.04`, `windows-2025`, and `macos-15`, for Qt 6.8.3
and 6.12.1, beside an IANA reference. On Windows it also prints the year
range of the registry's rules. It uses no secrets and has read-only
permissions. GitHub holds runs started by the agent until a maintainer
approves them:
[run 52922262119](https://github.com/dtmland/pimio/actions/runs/52922262119).
Approving it replaces the predictions in section 2.4 with measurements.
Whether or not it is run, the branch can be deleted afterwards.

## 2. Clock rules

### 2.1 Test dates and expected results

A "candidate" is an offset the clock time could have had. The expected values
are those of the IANA database. Rows 1 to 4 are the cases #126 names.

| # | Zone | Clock time | Expected | In the list because |
| --- | --- | --- | --- | --- |
| 1 | America/New_York | 2023-01-15 12:00 | `−05:00`, so 17:00 UTC | Winter |
| 2 | America/New_York | 2023-07-15 12:00 | `−04:00`, so 16:00 UTC | Summer |
| 3 | America/New_York | 2023-11-05 01:30 | Two candidates: `−04:00` (05:30 UTC) and `−05:00` (06:30 UTC) | The clock time happened twice |
| 4 | America/New_York | 2023-03-12 02:30 | No valid instant. Offsets either side: `−05:00`, `−04:00` | The clock time never happened |
| 5 | America/New_York | 2024-02-29 12:00 | `−05:00` | Leap day |
| 6 | Asia/Kathmandu | 2023-06-01 12:00 | `+05:45` | Quarter-hour offset |
| 7 | Asia/Kathmandu | 1985-06-01 12:00 | `+05:30` | The offset changed in 1986 with no daylight saving |
| 8 | Asia/Kolkata | 2023-06-01 12:00 | `+05:30` | Half-hour offset |
| 9 | Australia/Lord_Howe | 2023-01-15 12:00 | `+11:00` | Daylight saving of half an hour |
| 10 | Australia/Lord_Howe | 2023-04-02 01:45 | Two candidates: `+11:00`, `+10:30` | A half-hour fold |
| 11 | Pacific/Chatham | 2023-01-15 12:00 | `+13:45` | Quarter-hour offset with daylight saving |
| 12 | America/St_Johns | 2023-01-15 12:00 | `−03:30` | Negative half-hour offset |
| 13 | America/Caracas | 2010-01-15 12:00 | `−04:30` | In force only from 2007 to 2016 |
| 14 | America/New_York | 2000-03-20 12:00 | `−05:00` | Before 2007, daylight saving began in April |
| 15 | America/New_York | 1980-04-15 12:00 | `−05:00` | Before 1987, it began on the last Sunday of April |
| 16 | America/New_York | 1974-01-15 12:00 | `−04:00` | Emergency daylight saving from January 1974 |
| 17 | Europe/London | 1970-01-15 12:00 | `+01:00` | British Standard Time, all year, 1968 to 1971 |
| 18 | Europe/Berlin | 1975-07-01 12:00 | `+01:00` | No daylight saving in Germany from 1950 to 1979 |
| 19 | Europe/Paris | 1975-07-01 12:00 | `+01:00` | France resumed daylight saving in 1976 |
| 20 | Australia/Sydney | 1971-01-15 12:00 | `+10:00` | New South Wales began daylight saving later in 1971 |
| 21 | Pacific/Apia | 2011-12-30 12:00 | No valid instant. Offsets either side: `−10:00`, `+14:00` | Samoa skipped the whole day |
| 22 | Europe/Moscow | 2012-01-15 12:00 | `+04:00` | Permanent summer time, 2011 to 2014 |
| 23 | Europe/Moscow | 2015-01-15 12:00 | `+03:00` | After that ended |
| 24 | Africa/Cairo | 2012-07-01 12:00 | `+02:00` | Daylight saving suspended, 2011 to 2013 |
| 25 | America/Sao_Paulo | 2018-12-15 12:00 | `−02:00` | Brazil's last daylight-saving season |
| 26 | Europe/Istanbul | 2015-01-15 12:00 | `+02:00` | Before Turkey stayed on `+03:00` |
| 27 | America/North_Dakota/Beulah | 2010-06-01 12:00 | `−06:00` | A zone that exists because its county changed zones in 2010 |
| 28 | America/North_Dakota/Beulah | 2011-06-01 12:00 | `−05:00` | After the change |
| 29 | America/Indiana/Indianapolis | 2000-07-01 12:00 | `−05:00` | Most of Indiana had no daylight saving before 2006 |
| 30 | Asia/Pyongyang | 2016-06-01 12:00 | `+08:30` | In force only from 2015 to 2018 |
| 31 | Europe/Oslo | 1959-06-01 12:00 | `+02:00` with the pre-1970 data; `+01:00` without | Depends on how the data was built (section 2.5) |
| 32 | Asia/Tokyo | 1950-07-01 12:00 | `+10:00` | Before 1970: Japan's daylight saving of 1948 to 1951 |
| 33 | America/New_York | 1880-06-01 12:00 | `−04:56:02` | Before standard time: an offset with seconds |
| 34 | Mars/Olympus_Mons | 2023-01-15 12:00 | Not a zone | An unknown name |

### 2.2 Results by engine

| Engine | Data | Result |
| --- | --- | --- |
| Python 3.12 `zoneinfo` | Ubuntu `tzdata` 2026e | The reference: all 34 as expected |
| Qt 6.8.3 `QTimeZone` | Ubuntu `tzdata` 2026e | Same on all 34 |
| Qt 6.12.1 `QTimeZone` | Ubuntu `tzdata` 2026e | Same on all 34 |
| Qt 6.8.3 `QTimeZone`, `TZDIR` set | A bundle built here from IANA 2026f | Same on all 34 |
| CCTZ `c05f02a` | Ubuntu 2026e; CCTZ's own test data (2026f); the bundle built here | Same on the 16 dates tried, with each of the three data sets, including rows 3, 4, 21, 31, and 33 |
| Python `zoneinfo` | PyPI `tzdata` 2026.6 (IANA 2026f, default build) | 33 the same. Row 31 gives `+01:00`. |
| `std::chrono` in libstdc++ (g++ 13.3.0, runtime 14.2.0) | Ubuntu `tzdata.zi` 2026e | **Wrong on 2 of the 12 tried.** Row 21 is reported as one valid time at `+13:00`. Row 33 is reported as `−03:03:58`: the sign is applied to the hours only. |

Qt itself keeps its `std::chrono` backend switched off through Qt 6.11. The
feature's definition says: "See QTBUG-127598 for gcc's libstdc++'s
deficiencies" (`qtbase` `src/corelib/configure.cmake`, tags `v6.9.0` and
`v6.11.0`).

### 2.3 Finding the candidates

With Qt 6.7 or later, without letting Qt choose:

```cpp
using Resolve = QDateTime::TransitionResolution;
const QDateTime before(date, time, zone, Resolve::PreferBefore);
const QDateTime after(date, time, zone, Resolve::PreferAfter);
const bool keptBefore = before.date() == date && before.time() == time;
const bool keptAfter = after.date() == date && after.time() == time;
// Both kept, same offset:       one candidate.
// Both kept, different offsets: the clock time happened twice.
// Neither kept:                 the clock time never happened.
```

- Compare the date as well as the time. Row 21 skips a whole day.
- Never use the constructor's default. It is `LegacyBehavior`, which Qt
  documents as moving 02:30 in a gap to 03:30 without saying so.
- CCTZ gives the same three answers directly:
  `time_zone::lookup(civil_second)` returns `UNIQUE`, `REPEATED`, or
  `SKIPPED`.

### 2.4 Why platforms differ

Qt 6.8.3 chooses its source of rules at build time
(`src/corelib/time/qtimezone.cpp:23`):

| Platform | Source of rules | Consequence |
| --- | --- | --- |
| Linux | The system's compiled zone files, from `TZDIR`, `/usr/share/zoneinfo`, or `/usr/lib/zoneinfo` | History depends on the installed data and its build options. Agrees with the tested reference (section 2.2). |
| macOS | Foundation's `NSTimeZone` | Expected to be full. **Not run.** |
| Windows | ICU, but only if Qt was built with it. Otherwise the registry. | The official Qt builds are believed to be without ICU. **Not confirmed.** |

Qt's documentation, in the same source file, says of the registry: "Windows
native time zone support is severely limited compared to the standard IANA TZ
Database. Windows time zones cover larger geographic areas and are thus less
accurate in their conversions. They also do not support as much historical
data and so may only be accurate for the current year."

The registry holds one rule per zone, and for some zones a list of rules by
year. Qt reads that list (`qtimezoneprivate_win.cpp:537`) and uses the
earliest rule for every earlier year. Its source says: "We don't have a rule
for before the first, but the first is the best we can offer." Two
**predictions** follow, neither run:

- New York's list is reported to start in 2006. That year's rule begins
  daylight saving on the first Sunday of April, so row 15 (15 April 1980)
  would come out as `−04:00`, and row 16 (January 1974) as `−05:00`.
- Several IANA zones share one Windows zone. The Unicode mapping Qt uses puts
  Beulah, with Chicago, under "Central Standard Time", so row 27 would come
  out as `−05:00`.

Qt does not expose which data it used. `QTimeZone` has no version call.

### 2.5 The data

Built from `eggert/tz` at tag `2026f` with `make posix_only`:

| Build | Size | Compressed | Europe/Oslo |
| --- | --- | --- | --- |
| Default, compact files (`-b slim`) | 207,069 bytes | 76,632 | Identical to Europe/Berlin |
| Default, older file layout (`-b fat`) | 405,895 | 143,011 | Identical to Europe/Berlin |
| **With pre-1970 data for the usual zones, compact** (`PACKRATDATA=backzone PACKRATLIST=zone.tab`) | **234,599** | **82,326** | Its own history |
| With pre-1970 data, older layout | 463,232 | 156,553 | Its own history |

- Each build has 598 names. Qt and CCTZ both read the compact files.
- The build installs no version file. pimio has to record the release and the
  options it used, with a checksum of the result.
- Ubuntu's own package keeps the pre-1970 data, as does the test data CCTZ
  ships, built with these same options. The PyPI `tzdata` package does not.
  That is the whole of the difference in row 31, and it shows why a version
  label alone cannot reproduce a result.
- The database states its own limits. It partitions the world into zones
  "whose clocks all agree about timestamps that occur after the POSIX Epoch",
  and "is not designed for and does not suffice for applications requiring
  accurate handling of all past times everywhere". Of the pre-1970 file it
  says: "this file is less reliable" (`theory.html`).

## 3. From a place to a zone

### 3.1 The boundary data

Every offline lookup draws on the
[Timezone Boundary Builder](https://github.com/evansiroky/timezone-boundary-builder),
release 2026f. Its data is under ODbL 1.0, because it comes from
OpenStreetMap; its code is MIT.

- **Variants.** The full set, a `1970` set that merges zones agreeing since
  1970, and a `now` set that merges zones agreeing today, each with or without
  oceans. Of `now` its README says: "It will provide potentially incorrect
  data for observed timekeeping methods in the past at certain locations."
- **Size.** The full set with oceans is 89,174,185 bytes as a zipped
  shapefile, and 132,775,396 bytes unpacked.
- **What it is not.** The polygons carry no dates. They are today's borders.
- **Overlaps are deliberate.** The project lists 26 expected overlaps. Most
  are disputed borders. For Xinjiang it says: "Xinjiang time might be used by
  some locals in Xinjiang." Section 3.3 shows two of them.

### 3.2 Two implementations compared

Both were given the same 100,000 random points, latitude −60° to 80°, of
which 35,207 are on land. tzf's result is the reference, through its Python
wheel `tzfpy` 2.2.0 with its simplified 2026f data. The ZoneDetect databases
were built here from the 2026f full set with oceans, with ZoneDetect at commit
`81ede72`.

| Implementation | Database | Agrees with tzf | No result | Time per lookup |
| --- | --- | --- | --- | --- |
| tzf (Rust), simplified data | 3.5 MB, reported by the project | — | 0 | 1.6 µs |
| ZoneDetect, newer format, 21-bit | 4,997,653 bytes | 99.991% (9 differ) | 0 | 703 µs |
| ZoneDetect, older format, 16-bit | 3,351,822 | 99.888% (112 differ) | 0 | 181 µs |
| ZoneDetect, newer format, 16-bit | 1,153,420 | 99.875% (125 differ) | **14** | 209 µs |
| ZoneDetect, older format, 21-bit | 12,669,526 | Not compared | — | — |

- Every difference in the 21-bit row and in the older 16-bit row is on a
  border: ZoneDetect's own distance to the nearest border is zero, or nearly,
  for each of them. Often ZoneDetect returns both neighbours there and tzf
  returns one.
- **The newer 16-bit format loses polygons.** The 14 points with no result are
  in Asia/Dubai (7), Asia/Tehran (2), Asia/Qatar (1), and at sea (4). Central
  Dubai (25.2048, 55.2708) and Doha (25.2854, 51.5310) return nothing with
  that file and the right zone with the other three. This reproduces a defect
  reported in ZoneDetect's open pull request 57.
- 0.7 ms a lookup is enough for a dialog, off the interface thread.

### 3.3 Places that test the rules

Both implementations agree on every row unless noted.

| Place | Result | What it shows |
| --- | --- | --- |
| Beulah, North Dakota (47.2633, −101.7779) | America/North_Dakota/Beulah | A county that changed zones has its own zone, so its history is right |
| Winamac, Indiana (41.0514, −86.6031) | America/Indiana/Winamac | The same |
| Urumqi (43.8256, 87.6168) | **Two zones:** Asia/Shanghai (`+08:00`) and Asia/Urumqi (`+06:00`) | Two clock times are in use there. Only the user can say which. |
| Abyei (9.5950, 28.4360) | **Two zones:** Africa/Juba and Africa/Khartoum | Disputed. The two differed in June 2019 (`+03:00`, `+02:00`) and agree in June 2023 (`+02:00`). |
| Mid-Atlantic (30, −30) | Etc/GMT+2 | A nautical zone, not a place's civil time |
| 0°, 0° | Etc/GMT | The same |
| The North Pole | Etc/GMT, flagged "on a border" by ZoneDetect | No sensible answer |
| Western Kearny County, Kansas (37.99, −101.45) | America/Chicago | Wrong before 1990, when this part kept mountain time. The IANA source says: "We don't know where the line used to be within Kearny County, KS, so omit that change for now." In July 1985 the two differ: `−05:00` against `−06:00`. |

The boundary data uses 444 zone names, 26 of them `Etc/` zones. All 444 are known
to Ubuntu's 2026e data, to Qt 6.8.3, and to the PyPI `tzdata` package.

### 3.4 Notes for integrating ZoneDetect

- One `.c` and one `.h`, 1,354 lines, BSD-3-Clause. No releases; the last
  commit was in September 2026.
- `ZD_EXPORT` can be predefined, which a static build with MSVC needs.
- `ZDOpenDatabaseFromMemory` lets pimio load the file itself. That avoids the
  library's own file mapping, including the exclusive open on Windows that an
  unmerged pull request addresses.
- The only shared state is one error handler.
- `ZDLookup` returns every matching zone and marks border hits. Its
  "safezone" distance is not in metres.
- The database carries a notice string but no data version.
- The builder needs shapelib and a Natural Earth attribute table, and crashes
  without the table. Its zone-to-country list is out of date, which does not
  affect lookups.

### 3.5 Alternatives, not measured here

| Option | Notes from its own documentation |
| --- | --- |
| tzf-rs | MIT, Rust, released December 2026. Data built from the 2026f full set with oceans; the simplified file moves borders by up to about 111 m. Returns every matching zone and a data version. No C interface was found. |
| Raw boundary data with Qt's geometry | No new library. pimio would write the index, the point-in-polygon rules, and a compact file format itself. |
| Online services | Google, Azure, TimeZoneDB, and GeoNames all need an account or key and receive the coordinates. Google's client documentation says: "the API does not take historical time zones into account". Google and Azure restrict storing results. |

### 3.6 What the ODbL asks

In outline, and not as legal advice: keep the licence notice with the data;
credit the source wherever the data is used publicly; license any database
built from it under ODbL as well; and offer either that database or the
method used to make it. The licence does not extend to the program that reads
the database.

## 4. What libumm reads and writes

The test program reads with `umm::read`, sets `dateCreated`, and writes with
`umm::write` under `embedded_only`, as pimio's writer does. Test media were
libumm's and pimio's own fixtures.

### 4.1 A clock time with an offset

Written as 2023-07-15 12:00 `−04:00`, then read with
`exiftool -a -G1 -s -time:all`:

| Type | Backend | Tags found afterwards |
| --- | --- | --- |
| JPEG, TIFF, DNG | Exiv2 | `XMP-photoshop:DateCreated` with offset; `ExifIFD:DateTimeOriginal`, `OffsetTimeOriginal`; `IPTC:DateCreated`, `TimeCreated` with offset |
| PNG | Exiv2 | `XMP-photoshop:DateCreated`; `IPTC:DateCreated`, `TimeCreated`. No EXIF. |
| WebP | Exiv2 | `XMP-photoshop:DateCreated`; `ExifIFD:DateTimeOriginal`, `OffsetTimeOriginal` |
| HEIC, AVIF | ExifTool | The same as WebP |
| MP4, MOV | ExifTool | `XMP-photoshop:DateCreated`; `Keys:CreationDate`. `QuickTime:CreateDate` unchanged. |
| BMP | ExifTool | Embedded write refused: "embedded writes are not available for this type". With `sidecar_only`: `XMP-photoshop:DateCreated` in the `.xmp`. |

Also confirmed, each read back through libumm with every representation in
agreement:

- adding `+02:00` to pimio's fixture that has a clock time and no offset;
- replacing `−04:00` with `+09:00`;
- replacing an invented `+00:00` with the true offset;
- the "camera on home time" result, a new clock time and a new offset
  together;
- `+05:45`, `+13:45`, and `−03:30`.

### 4.2 A clock time without an offset

| Case | Result |
| --- | --- |
| New JPEG, 2023-07-15 12:00, no offset | `IPTC:TimeCreated` is written as `12:00:00+00:00`. libumm then reads the date as `…12:00:00+00:00`. |
| pimio's no-offset fixture, clock time moved by an hour | The same: it reads back with `+00:00` |
| New PNG | The same |
| New WebP; BMP through a sidecar | The offset stays unknown. Neither has an IPTC time. |
| File with `−04:00`, written again with no offset | `OffsetTimeOriginal` stays. The date reads back as `−04:00`. |
| The same through `umm::resolveConflict` | The offset tag is removed and the IPTC time becomes `+00:00`. The call then fails with "chosen value did not persist without disagreement", leaving the file changed. |

The cause is the IPTC time field, which cannot be written without an offset.
pimio compares what it reads back with what it asked for
(`umm_metadata_writer.cpp:805`), so each of these would end as a failed save.
That step follows from the code and was not run.

### 4.3 Dates without a time of day

Starting from a JPEG holding 2023-07-15 12:00 `−04:00`:

| Written | With `umm::write` | With `umm::resolveConflict` |
| --- | --- | --- |
| `1985` | XMP becomes `1985`. EXIF and IPTC keep the 2023 date. libumm reads `1985`; ExifTool's EXIF group still shows 2023. | Correct: EXIF and IPTC are removed. |
| `1985-06` | The same pattern | Not tried |
| `1985-06-01` | EXIF becomes `1985:06:01 00:00:00`; the old offset and IPTC time stay. libumm reads `1985-06-01T00:00:00−04:00`. | Fails with the same message as in section 4.2 |

`resolveConflict` also refuses when the file has no date yet: "property has no
contributing representations".

### 4.4 Video

| Fixture | Default read | With the `videoCreated` upcast |
| --- | --- | --- |
| Camera style: container date 2016-01-07 20:05:15, nothing else | No date | 2016-01-07 20:05:15, offset unknown |
| Phone style: `Keys:CreationDate` 2019-09-05 14:23:07 `−04:00` | That value | The same |
| Container date unset, `©day` 2020-01-02 03:04:05 `+00:00` | No date. With the `quickTimeUserData` upcast alone: the `©day` value. | `0-00-00T00:00:00`. With both upcasts, in either order, the zero date still wins. |

After writing 2023-07-15 12:00 `−04:00` to the camera-style file, ExifTool
shows the new value in XMP and `Keys:CreationDate`, and
`QuickTime:CreateDate` still at 2016-01-07 20:05:15.

### 4.5 Other observations

- **GPS time is raw text.** A JPEG with a GPS date and time shows them only
  as unmapped entries: `Exif.GPSInfo.GPSTimeStamp = 3/1 0/1 2/1`.
- **A write that changed nothing reported success.** For a 72-byte HEIC
  fixture with no image data, ExifTool reports "0 image files updated".
  `umm::write` returned success with a list of written keys, and the file was
  byte-identical.
- **One instant, two spellings.** EXIF 12:00 with `−04:00` beside XMP
  `16:00:00Z` is reported as `reconciled`, and the value becomes 16:00
  `+00:00`. The clock time is lost.
- **Other programs invent offsets.** ExifTool, asked to write an IPTC time
  with no zone, added `+00:00` on this machine and `−05:00` with
  `TZ=America/New_York`, for a July date on which New York is at `−04:00`.
  It uses the computer's offset at the moment of writing.

## 5. Other applications

| Application | Behaviour | Basis |
| --- | --- | --- |
| Immich | Groups its timeline by each item's local day, then orders by instant within the day | **Source read:** its query orders by `localDateTime`'s date, then `fileCreatedAt` |
| darktable | Discards the offset when it reads a date | **Source read:** "If TZ data is found in the datetime string we should discard it" |
| exiftool-vendored (PhotoStructure) | Infers a zone from GPS position and, later in its order, from the gap between GPS time and clock time. Warns that an unset zone inherits the computer's. | **Source read** for the warning; the rest reported from its source and not re-read |
| PhotoPrism | Keeps an instant, a local time, and a zone guessed from coordinates. Its default order uses a local-time index. | Reported from its source; not re-read |
| Apple Photos (macOS) | Adjust Date and Time takes a time zone from a map or nearest city. With no offset in the file it used the GPS position if there was one, otherwise the Mac's zone. | Apple's help for the dialog; a third-party controlled test for the fallback |
| Google Photos | Edits one date and time, or shifts a selection keeping its spacing, with a time zone. Says downloads may still show the camera's date. | Google's help. Its fallback and its order are not documented. |
| Lightroom Classic | Edit Capture Time: set one and shift the rest, shift by whole hours, or use the file date | Adobe's help. Users report that it ignores EXIF offsets. |
| digiKam | Adjust Time & Date: add, subtract, copy, or take the difference from a photo of a clock | Its manual |
| Photo Mechanic; HoudahGeo | Shift, set, or a reference photo. HoudahGeo asks which zone the camera clock was set to, and by default leaves photos that already carry a zone alone. | Their documentation |

In the workflows examined, none was found to offer a choice at a repeated
hour, or to show which data produced a suggestion.

## 6. Test plan

Increment 9 turns this section into tests. Tiers are those of the
[testing guide](../testing.md).

### 6.1 Automated tests

| Test | Tier | Checks |
| --- | --- | --- |
| `timezone.rules` | Darkroom, on all three platforms | Every row of section 2.1 against the selected data, with identical expected values everywhere. A second, default-built data set gives row 31's other answer. |
| `timezone.platform_rules` (spike S9) | Darkroom | The same rows through Qt's `QTimeZone`. It reports and never fails, as the BL0 spikes do. |
| `timezone.lookup` (spike S10) | Darkroom | The places of section 3.3, and agreement with a stored list of reference results |
| `core.capture_placement` | Darkroom | Effective instants, recorded claims and unresolved placement in section 6.2 |
| `editing.time_review_plan` | Darkroom, with fakes | Known and unknown provenance, comparison results, mixed selection and decisions |
| `metadata.capture_time_write` | Darkroom, needs ExifTool | Sections 4.1 to 4.4 as assertions. The cases that fail today are expected failures tied to the pinned libumm version, so an upstream fix shows up as an unexpected pass. |
| `studio.capture_time_review` | Studio | Evidence, preview, gap/fold decisions, Apply, Cancel, and accessible uncertainty |

### 6.2 The cases #126 asks for

| Case | Input | Expected |
| --- | --- | --- |
| Winter and summer | Rows 1 and 2, "taken in" New York | One rules candidate each. Accepting records 12:00 `−05:00` and 12:00 `−04:00` separately; the original file stays unchanged. |
| Repeated hour | Row 3 | Status "Needs your choice", with both instants shown. No correction is accepted without a choice. |
| Missing hour | Row 4 | No valid instant under the selected rules; do not silently normalize or treat either adjacent offset as a valid conversion. Leave unresolved or explicitly review a different clock interpretation. |
| pimio's own fixtures | `jpeg-exif-dst-fold.jpg` and `jpeg-exif-dst-gap.jpg`, "taken in" London | 2019-10-27 01:30 happened twice, at `+01:00` and then `+00:00`; 2019-03-31 01:30 never happened. Neither is silently resolved. |
| Offset that is not a whole hour | Rows 6, 9, 11, 12 | One candidate each; if explicitly published, written and read back exactly |
| Older date | Rows 15 and 17 | `−05:00` and `+01:00` under the selected rules; expose the dataset and any known uncertainty. |
| Before 1970 | Row 31 | `+02:00`, with the "before 1970" warning |
| Offset with seconds | Row 33 | Report the precision limitation if the chosen representation cannot preserve the historical offset; never silently round it. |
| A place with two zones | Urumqi coordinates, any date | Two candidates, none filled in |
| Two zones that agree | Abyei, June 2023 | One candidate, `+02:00`. In June 2019: two. |
| At sea; at a pole; no coordinates; no lookup data | — | No suggestion from the place; the picker still works; the reason is given |
| Missing input | No date; a year only; a date only | A unique instant cannot be derived; explain what is missing. |
| Recorded offset disagrees with the place | A JPEG with Paris coordinates and `+09:00` | Flag the discrepancy for review; show both values and protect the recorded offset. |
| Recorded offset agrees | `jpeg-exif-offset.jpg` (Paris, `+02:00`) | Consistent with the selected reference, not proof of the source revision or historical truth. |
| A metadata conflict | `jpeg-exif-offset.jpg` with its conflicting sidecar | The conflict is settled first |
| Mixed batch | Items with known and unknown sources, a year only, a BMP, a read-only file, and row 3 | Show each item's review and publication status. A record-only acceptance leaves files byte-identical; explicit file publication reports success, failure and cancellation per item. |
| Known and unknown revisions | Alice, Bob and Carol from the [design](capture-time-and-time-zones.md#2-the-problem-in-three-photos), with R1 and R2 available | R1/R2 comparison proposes Alice's `−05:00` / 17:30, Bob stays 17:00. Carol's R1 match is only a lead; a simultaneous GPS fix corroborates 17:15 without making R1 her known source. After explicit acceptance the effective order is Bob, Carol, Alice; original observations and files remain intact. |
| Historical correction | A photo predates both dataset releases; old and new builds disagree at its local date | Flag it for review despite the capture date preceding both releases; no correction changes automatically. |
| Subsequent update | Previously reviewed R2 items, reference R3; include an unchanged case and a changed case | Compare against each last-reviewed reference, record R3 comparison for unchanged cases, flag changed cases, and keep unresolved items in the review set. Preserve each original source revision and accepted correction. |
| Data update after confirmation | Row 31 accepted with the pre-1970 data, then compare with the default build | Original and effective values stay `+02:00`, file unchanged; comparison reports a difference for review, not an automatic correction. |
| Missing or non-equivalent dataset | Known release label but missing old bundle; same release with different build options | Report comparison unavailable or differing build identities; do not equate release labels or claim changed intervals were checked. Compare saved observations with the reference where possible and label the limitation. |
| Unknown source, zone or manual offset | Offset matches an older bundle; no zone; or user entered it manually | Matching is not proof of revision; no zone remains unverified; manual offset is protected and reviewed rather than overwritten. |
| Unchanged tested releases | Unknown source and zone known; all *available, identified* rules agree | Report consistency only across checked datasets, not absence of all stale-rule risk or proof of historical truth. |
| Changed inputs | Accept a correction, then externally replace the file or change its capture time or location before applying or reopening | Detect the change, retain original observation, mark dependent review stale or conflicted, and require renewed review; do not attach prior validation silently. |
| Order across zones | Tokyo 2023-07-15 09:00 `+09:00`; London 2023-07-15 01:15 `+01:00`; New York 2023-07-14 21:30 `−04:00`; one item without an offset | Ungrouped resolved order is Tokyo (00:00 UTC), London (00:15), New York (01:30); the unresolved item has deterministic, visibly uncertain placement. Grouped by local day, New York belongs to 14 July and the other resolved items to 15 July. |
| Equal and missing | Two items at one instant; an item with no capture date | Ties by clock time, then id, ascending in both directions. The undated item sits at its file date, marked, wherever the computer is. |
| Save and reload | Accept a record-only correction, save, reopen, rebuild projection, back up and restore | The record retains original, correction, evidence and dataset identities; file bytes remain unchanged and effective order is restored. |
| Interrupted save and recovery | Interrupt a record-only acceptance during commit, retry, and reopen | No success is acknowledged before durable completion; correction and provenance agree after recovery or a visible repair is required. |
| Publish and revert | Explicitly publish an accepted correction, then restore the earlier state | Read back through libumm and independently; prior file bytes and provenance remain recoverable, and a restored state does not silently retain incompatible validation. |
| Browser persistence | Review in Browser mode, close and reopen without a library transfer | Show that review provenance was session-only; do not claim it was retained or silently recreate it. |
| Unsupported write | Explicit publication to a type libumm cannot write; ExifTool missing for a HEIC or a video; the 72-byte HEIC of section 4.5 | "Cannot be written", with libumm's reason, or a failure found by the read-back. Never counted as published. |
| Cancel | Cancel after some of a Browser batch | The files already written are listed, and the rest are byte-identical. In a library, Cancel discards every unsaved change. |
| Unrelated metadata | A fixture with keywords, a rating, GPS, and maker notes | Every other canonical property and every non-canonical entry reads the same afterwards, and `umm::payloadDigest` is unchanged. |

**A limit no test can remove.** For western Kearny County in July 1985 pimio
would suggest `−05:00` with no warning, and the truth was probably `−06:00`.
The protection is that nothing is applied unasked.

### 6.3 Reading files back independently

```
exiftool -a -G1 -s -time:all FILE
exiftool -api QuickTimeUTC=1 -a -G1 -s -time:all VIDEO
```

The first shows every date tag with its group. The second reads a video's
container time as UTC. `exiv2 -pa`, `ffprobe -show_entries format_tags`, and
`mediainfo` give second opinions for stills and containers.

### 6.4 Manual interoperability matrix

Proposed Field Notes for explicit file publication, to be added to the
[manual checklist](../manual-testing.md). For each file, record what the
program shows. No particular behaviour is promised.

**Files**, each written by pimio from a source with no offset: a JPEG, a HEIC,
a PNG, a DNG, an MP4, and a MOV, at 2023-07-15 12:00 `+09:00`; and the same
six at 2023-01-15 12:00 `−05:00`.

**Programs**, as available: Windows Explorer and Photos; macOS Finder and
Photos; iCloud Photos; Google Photos; and one of digiKam, darktable, or
Lightroom.

| Record | Why |
| --- | --- |
| The date and time shown | Is the clock time kept? |
| The time zone or offset shown, if any | Is the offset honoured, ignored, or replaced by the device's? |
| The position among the twelve files when sorted by date | By instant or by clock time? |
| The same after an upload and a download | Does the service rewrite the date? |
| For the videos, whether the old container date reappears anywhere | The cost of U23 |

### 6.5 Environments not available

Windows, macOS, a second Linux distribution, a Wayland session, and every
program in section 6.4 were unavailable. Nothing on this page was observed on
them.

## 7. Reproducing

| Step | Command or source |
| --- | --- |
| Qt 6.8.3 without a Qt installation | `pip install PySide6-Essentials==6.8.3 tzdata==2026.6` |
| The 34 dates | `tz_probe.py` on the branch `research/126-tz-probe` (commit `72c3e5b`), which holds the workflow too |
| CCTZ | Compile its `src/*.cc` with a small `main`; set `TZDIR` to the data under test |
| The rules data | `git clone --branch 2026f https://github.com/eggert/tz`, then `make TOPDIR=out ZFLAGS="-b slim" PACKRATDATA=backzone PACKRATLIST=zone.tab posix_only` |
| The ZoneDetect database | Its `database/builder` with shapelib, the 2026f `timezones-with-oceans.shapefile.zip`, and Natural Earth's `ne_10m_admin_0_countries_lakes.dbf`: `./builder T <shapefile> out.bin 21 "<notice>" 1` |
| The lookup reference | `pip install tzfpy==2.2.0` |
| libumm | Build the archive pinned in `cmake/PimioUmm.cmake`; link a program that calls `umm::read`, `Metadata::setDateCreated`, and `umm::write`; point `ExifToolConfig::exiftool_script` at ExifTool 13.64 |

## 8. Sources

- Qt: `qtbase` at `v6.8.3`, `src/corelib/time/qtimezone.cpp`,
  `qtimezoneprivate_win.cpp`, `qtimezoneprivate_tz.cpp`, `qdatetime.cpp`; and
  `src/corelib/configure.cmake` at `v6.9.0` and `v6.11.0`.
- IANA time zone database, release 2026f, from
  [eggert/tz](https://github.com/eggert/tz): `theory.html`, `Makefile`,
  `backward`, `backzone`, `northamerica`.
- Unicode CLDR release 46, `common/supplemental/windowsZones.xml`, for the
  mapping between Windows zones and IANA zones.
- [CCTZ](https://github.com/google/cctz) at `c05f02a`;
  [Howard Hinnant's date](https://github.com/HowardHinnant/date) at `v3.0.6`,
  whose file list in `src/tz.cpp` omits `backzone`.
- [Timezone Boundary Builder](https://github.com/evansiroky/timezone-boundary-builder)
  2026f; [ZoneDetect](https://github.com/BertoldVdb/ZoneDetect) at `81ede72`;
  [tzf-rs](https://github.com/ringsaturn/tzf-rs) and
  [tzf-dist](https://github.com/ringsaturn/tzf-dist);
  [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/); Google's
  [client library](https://github.com/googlemaps/google-maps-services-js),
  `src/timezone.ts`, for its statement about history.
- [libumm](https://github.com/dtmland/libumm) 0.3.2:
  `docs/reconciliation-policy.md`, `include/umm/value.hpp`,
  `src/core/write_sync.cpp`, `registry/casts/`.
- [ExifTool](https://github.com/exiftool/exiftool) 13.64;
  [Adobe's XMP date type](https://github.com/adobe/xmp-docs/blob/master/XMPNamespaces/XMPDataTypes/CoreProperties.md):
  "When not present, the time zone is unknown, and an XMP processor should not
  assume anything about the missing time zone."
- [Immich](https://github.com/immich-app/immich) at `9fb8ce7`,
  `server/src/queries/asset.repository.sql`;
  [darktable](https://github.com/darktable-org/darktable) at `a798d5f`,
  `src/common/datetime.c`;
  [exiftool-vendored](https://github.com/photostructure/exiftool-vendored.js).
- Help pages for Apple Photos, Google Photos, Lightroom Classic, digiKam,
  Photo Mechanic, and HoudahGeo, and
  [a controlled test of Apple Photos](https://www.publicspace.net/blog/apple-photos-wrong-date-mac/).
  These were gathered by a research pass and not re-read here.

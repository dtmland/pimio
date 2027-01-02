# Dependency Bill of Materials

Status: **stub established in Increment 0.** It currently records only the
dependencies actually used by the repository. Every new dependency must be
added here in the same pull request that integrates it, with exact version,
enabled features, runtime or process boundary, license, notices, source, and
redistribution status.

Legal review is a release gate. CI cannot certify it.

## Runtime dependencies (redistributed)

| Component | Version | Features enabled | Boundary | License | Source | Modified? | Redistributed? |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Qt Core | 6.8.3 | default | Dynamically linked shared library | LGPL-3.0 | https://download.qt.io | No | Yes |
| Qt Gui | 6.8.3 | default | Dynamically linked shared library | LGPL-3.0 | https://download.qt.io | No | Yes |
| Qt Sql | 6.8.3 | QSQLITE driver | Dynamically linked shared library, SQLite bundled by Qt | LGPL-3.0 | https://download.qt.io | No | Yes |
| Qt Qml / Qt Quick | 6.8.3 | default | Dynamically linked shared library | LGPL-3.0 | https://download.qt.io | No | Yes |
| Qt Image Formats | 6.8.3 | WebP plugin with bundled libwebp | Dynamically loaded Qt image plugin | LGPL-3.0 | https://download.qt.io | No | Yes |
| libavif | 1.4.2 | AVIF read with libaom | Statically linked through the AVIF Qt image plugin | BSD-2-Clause | https://github.com/AOMediaCodec/libavif/releases/tag/v1.4.2 | No | Yes |
| libaom | 3.14.1 | AV1 decoder only | Statically linked into libavif | BSD-2-Clause | https://aomedia.googlesource.com/aom/+/refs/tags/v3.14.1 | No | Yes |
| qt-avif-image-plugin | 0.10.3 | Qt 6 image I/O adapter, read capability enabled | Statically linked Qt image plugin | BSD-2-Clause | https://github.com/novomesk/qt-avif-image-plugin/releases/tag/v0.10.3 | No | Yes |
| libheif | 1.23.1 | HEIF parsing and grid composition; HEIC read only | Dynamically linked through the HEIC Qt image plugin | LGPL-3.0-or-later | https://github.com/strukturag/libheif/releases/tag/v1.23.1 | No | Yes |
| libde265 | 1.1.1 | HEVC decoder only | Dynamically linked into libheif | LGPL-3.0-or-later | https://github.com/strukturag/libde265/releases/tag/v1.1.1 | Yes (build-only CMake target rename) | Yes |
| qt-heic-image-plugin | 0.7.1 | Qt 6 HEIC/HEIF image I/O adapter, read capability enabled | Dynamically loaded Qt image plugin | LGPL-2.0-or-later | https://github.com/novomesk/qt-heic-image-plugin/releases/tag/v0.7.1 | No | Yes |
| LORE (`liblore`) | 0.14.0 | C API, offline and local-only | Dynamically loaded shared library, resolved at runtime through `QLibrary` | MIT | https://github.com/EpicGames/lore/releases/tag/v0.14.0 | No | Yes |

Qt is used under the LGPL dynamic-linking path. The application must keep Qt
replaceable by the user, ship the required license text and notices, and avoid
static linking unless a commercial license is obtained.

AVIF decoding uses the maintained libavif codec and qt-avif-image-plugin
adapter rather than a project-specific decoder. They and libaom are pinned and
fetched from their tagged upstream releases; all three use permissive
BSD-2-Clause terms.

HEIC decoding uses the maintained libheif, libde265, and qt-heic-image-plugin
stack. Qt ImageFormats does not provide HEIC, libavif cannot decode HEVC, and
Qt Multimedia's video path does not compose HEIF tile grids. Only the HEVC
decoder is enabled: no HEVC encoder or GPL x265 component is built. The three
LGPL components are shipped as separate shared libraries/plugins with their
license texts so users can replace them. HEVC patent review remains a release
gate that CI cannot certify.

All metadata reads and writes go through libumm. ExifTool is a bundled runtime
backend, with an optional user override. [Decision 0008](decisions/0008-libumm-metadata-engine.md) makes
libumm the only metadata engine and supersedes
[0002](decisions/0002-metadata-adapter.md). Release archives include libumm's
acquisition helpers and pin file as well as ExifTool.

### Metadata stack (decision 0008; migration M1–M7)

| Component | Version | Features enabled | Boundary | License | Source | Modified? | Redistributed? |
| --- | --- | --- | --- | --- | --- | --- | --- |
| libumm | 0.3.2 (pin in `cmake/PimioUmm.cmake`) | Canonical IPTC photo/video read/write, read-only non-canonical view | Statically linked into `pimio_metadata` | Apache-2.0 (binaries with Exiv2 are GPL-3.0) | https://github.com/dtmland/libumm/releases/tag/v0.3.2 | No | Yes |
| Exiv2 | 0.28.9 (pinned by libumm `tools/build/backends.env`) | In-process EXIF/IPTC/XMP backend | Statically linked inside libumm | GPL-2.0-or-later, so the binary is **conveyed under GPL-3.0** | https://github.com/Exiv2/exiv2 | No | Yes |
| Expat | as pinned by libumm | XMP parsing for Exiv2 | Statically linked inside libumm | MIT | per libumm `corresponding-source.json` | No | Yes |
| zlib | as pinned by libumm | Compression for Exiv2 | Statically linked inside libumm | Zlib | per libumm `corresponding-source.json` | No | Yes |
| ExifTool | 13.64 (pimio runtime pin in `cmake/PimioExifTool.cmake`; libumm tests remain pinned to 13.59) | Out-of-process backend: video, HEIC/AVIF/CR3/JXL/GIF writes, extended reads | Bundled process; Windows portable ZIP includes Perl | Perl Artistic License or GPL | https://exiftool.org | No | **Yes** |

**GPL-3.0 conveyance.** Exiv2 is GPL-2.0-or-later, and libumm offers no
Exiv2-free build. Every pimio binary that contains libumm is therefore conveyed
under GPL-3.0, whether Exiv2 is linked statically or dynamically. Release
archives must:

- ship libumm's installed `share/doc/libumm/` contents (`LICENSE`,
  `NOTICE.md`, `THIRD-PARTY-NOTICES.md`, `licenses/`,
  `corresponding-source.json`);
- ship pimio's own `LICENSE` (Apache-2.0; source-license decision recorded
  in 0008 §6);
- provide the complete corresponding source for pimio, libumm, Exiv2, Expat,
  and zlib.

Pimio's own source is licensed under Apache-2.0, following libumm's source
license. This does not change the GPL-3.0 terms applicable to binary
distributions that contain Exiv2.

Every other redistributed dependency must be GPL-3.0-compatible. All current
rows qualify: LGPL-3.0, LGPL-2.0-or-later, BSD-2-Clause, and MIT.

SQLite reaches pimio through Qt's bundled QSQLITE driver rather than as a
separate dependency, so it carries no obligation of its own. If pimio ever
links a system SQLite directly, this table gains a row for it.

LORE is redistributed, so packaging must ship both files that come with the
artifact: its MIT `LICENSE.txt` and its `THIRD-PARTY-NOTICES.txt`, which covers
the Rust crates statically linked into `liblore`. Neither file may be dropped
in favour of a summary. This obligation is part of the Increment 12 packaging
work; the artifact is already extracted with both files intact by
`cmake/PimioLore.cmake`.

The boundary is deliberately narrow. `lore.h` is private to `src/lore/`, the
library is resolved by name at runtime rather than linked at build time, and the
adapter degrades to an unavailable state when it cannot be loaded. A version
bump is therefore contained to `cmake/PimioLore.cmake` and `src/lore/src/`.

## Build- and test-only dependencies (not redistributed)

| Component | Version | Purpose | License | Redistributed? |
| --- | --- | --- | --- | --- |
| LORE CLI (`lore`) | 0.14.0 | Independent verification that pimio's repositories are readable by the reference implementation | MIT | No |
| LORE Server (`loreserver`) | 0.14.0 | CI offline-to-server promotion contract; optional locally | MIT | No |
| CMake | >= 3.24 | Build system | BSD-3-Clause | No |
| Ninja | any recent | Build backend | Apache-2.0 | No |
| NASM | any recent | Assemble libaom's optimized AV1 routines | BSD-2-Clause | No |
| Qt Test | 6.8.3 | Unit and smoke tests | LGPL-3.0 | No |
| Xvfb | distribution version | Linux X11 test display | MIT | No |

Every build context uses LORE 0.14.0 with release-published SHA-256 checksums
from `cmake/PimioLore.cmake`. Linux arm64 uses the portable
`aarch64-unknown-linux-gnu` build. pimio is alpha, so no fixture guards opening
repositories written by earlier LORE versions; see
[the alpha data policy](conventions.md#alpha-data-compatibility-policy).

## GitHub Actions dependencies (CI only)

| Action | Version | Purpose |
| --- | --- | --- |
| `actions/checkout` | v4 | Repository checkout |
| `actions/upload-artifact` | v4 | Publish test results |
| `jurplel/install-qt-action` | v4.3.1 | Install the pinned Qt release |
| `seanmiddleditch/gha-setup-ninja` | v6 | Install Ninja on Windows and macOS |
| `ilammy/msvc-dev-cmd` | v1 | MSVC developer environment on Windows |

## Anticipated dependencies (not yet integrated)

These are candidates from the
[original tools survey](archive/pimio-v1-tools-environment.md) and from later
designs. They are
listed here only so their license questions are not discovered late. None of
them are in the build yet, and each requires its own decision spike before
integration.

| Candidate | Purpose | Known licensing concern |
| --- | --- | --- |
| libraw | RAW decode | LGPL-2.1 / CDDL dual license. Use it under LGPL-2.1: CDDL is not GPL-3.0-compatible (decision 0008). |
| libjpeg-turbo | Lossless JPEG transforms | Permissive. Low risk. |
| FFmpeg | Video decode, thumbnails, trim | License depends on configure flags. Because binaries are conveyed under GPL-3.0 (decision 0008), a GPL build is now permissible. Patent review still applies. |
| x264 / x265 | H.264 / HEVC encode | GPL (compatible with GPL-3.0 conveyance), plus H.264/HEVC patent considerations. |
| MapLibre GL (Qt plugin) | Map rendering | BSD. Tile-provider terms are separate. |
| OpenCV | Optional analysis | Apache-2.0. |
| IANA time zone database | Clock rules for capture times ([design](plan/capture-time-and-time-zones.md#7-supporting-research-and-constraints)) | Public domain. A compiled data bundle would need its release, build options and checksum recorded. |
| CCTZ | Reads the time zone database | Apache-2.0, which is compatible with GPL-3.0 conveyance. |
| ZoneDetect | Looks up a time zone from coordinates | BSD-3-Clause. No releases, so it would be pinned by commit. |
| Timezone Boundary Builder data | The database behind that lookup | ODbL 1.0: attribution, the same license on the database built from it, and an offer of that database or of the method used to build it. Needs legal review before it ships. |

**Codec choice.** The maintainer decided on 2026-12-31
([Q18](plan/browser-and-library-modes.md#2-maintainer-decisions)) that pimio
uses the best codecs and that patent concerns do not limit which are chosen.
The patent notes above therefore no longer decide whether an encoder may be a
candidate. Licence compatibility with GPL-3.0 conveyance still does, and each
encoder still gets its own row, notices, and source when it is integrated.
Spike S8 chooses among the
[candidates](plan/media-capabilities-and-conversion.md#8-preferred-formats-and-conversion-targets).

pimio for macOS
===============

These builds are for Apple Silicon (arm64) only. There is no Intel build; see
docs/supported-platforms.md in the source tree for why.

What is in this archive
-----------------------

  pimio            launcher script -- start the application with this
  pimio-doctor     diagnostic script -- run this when something goes wrong
  pimio.app        the application bundle, with Qt frameworks and plugins inside
  tools/           libumm's pinned ExifTool acquisition helper

How to run it
-------------

  1. Extract the archive anywhere you can write, for example
     tar -xzf pimio-<tag>-macOS-binaries.tar.gz -C ~/pimio
  2. Run the launcher, or open pimio.app from Finder:
     ~/pimio/pimio

ExifTool metadata support
-------------------------

ExifTool is not bundled. It enables video metadata and HEIC/HEIF reads, plus
additional format support. pimio checks for it before the first scan and lets
you continue without it if needed.

Install the pinned copy with the included helper:

     ./tools/get-exiftool/install.sh

Copy the printed ExifTool path into Settings > Metadata support, or set
UMM_EXIFTOOL to that path before starting pimio. pimio-doctor reports its
current availability.

Licensing and source
--------------------

The pimio source is Apache-2.0. Release binaries that contain libumm/Exiv2
are conveyed under GPL-3.0. The archive contains the license notices and
corresponding-source manifest; the matching release also provides a
GPL-source archive with the complete corresponding sources.

Keep pimio.app intact. Everything the application needs lives inside the
bundle; moving files out of Contents/ breaks the plugin and framework search
paths.

Gatekeeper
----------

These builds carry an ad-hoc signature (which macOS requires on Apple Silicon)
but they are not signed with a developer certificate and not notarized, so
macOS quarantines them after download and refuses to open them ("pimio is
damaged" or "cannot be opened because the developer cannot be verified").
Clear the quarantine attribute once, after you have satisfied yourself the
download is genuine:

  xattr -dr com.apple.quarantine ~/pimio/pimio.app

You can also right-click the bundle, choose Open, and confirm the dialog.

Headless machines
-----------------

The bundle also ships the offscreen platform plugin, so it can be started
without a window server, for example to verify an installation over SSH:

  QT_QPA_PLATFORM=offscreen ./pimio --self-check

Resetting local rebuildable state
---------------------------------

Before deleting local state, quit pimio.

pimio stores user-level derived data on this Mac, including a rebuildable
SQLite projection/index and thumbnail/preview caches. Deleting it is safe: it
does not remove the library's durable data, and pimio will recreate it. This
is useful when you want a clean local rebuild between version upgrades.

  rm -rf "$HOME/Library/Application Support/pimio"
  rm -rf "$HOME/Library/Caches/pimio"
  rm -f  "$HOME/Library/Preferences/io.pimio.pimio.plist"

After cleanup, start pimio again and allow it to rebuild its caches/indexes.

When something goes wrong
-------------------------

Run the diagnostic script and attach its report to a bug report:

  ./pimio-doctor

It writes pimio-doctor-report.txt next to itself and prints a short "LIKELY
CAUSE" summary. The report includes the bundle layout, otool dependency output,
the quarantine attribute, and the code signature status, and no environment
variables beyond the display-related ones it names, so it is safe to paste
into a public issue.

Report problems at https://github.com/dtmland/pimio/issues

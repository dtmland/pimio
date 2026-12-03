# 0007 — Prefer embedded metadata writes

Status: **accepted; write adapter superseded.**
[0008](0008-libumm-metadata-engine.md) replaces the ExifTool write adapter
and the license reasoning in "Increment 8 outcome" with libumm (`umm::write`
using `StoragePolicy::embedded_only`). The embedded-first policy, the
no-default-sidecar rule, preservation of unknown fields, atomic replacement,
and readback verification below remain in force.

Decision owner: repository maintainer.

## Decision

pimio should write standards-compatible metadata into managed originals rather
than create metadata sidecar files. A metadata adapter must preserve fields it
does not understand, replace the file atomically where the platform supports
it, leave the prior valid file intact on failure, and verify its output by
rereading it.

Sidecars are not a default fallback. Introducing or defaulting to sidecars
requires:

1. a documented format or workflow limitation that prevents a safe embedded
   update;
2. an interoperability and conflict-handling analysis; and
3. explicit approval from the repository maintainer.

The built-in reader selected by
[decision 0002](0002-metadata-adapter.md) remains the read adapter for now.
Increment 8 must evaluate a mature metadata library, including libexiv2, for
conflict-aware embedded writes. If that evaluation replaces the built-in reader
as well, decision 0002 must be superseded rather than rewritten. Licensing,
redistribution, and all supported build contexts remain release gates.

## Approval: libumm sidecar fallback (2026-12-02)

The maintainer gives explicit approval, for decision 0007's purposes, to
sidecar writes **only where libumm has no embedded writer** for the file type
(for example BMP, MKV, AVI, WAV, ASF). The documented limitation is libumm's:
`umm::propertyAccess(path, id, StoragePolicy::embedded_only)` reports
`container_read_only` or `no_mapping_for_type`, and the paired `.xmp` is
written by libumm (`StoragePolicy::sidecar_only`), not by pimio.

Wherever libumm supports an embedded write, pimio always uses it
(`StoragePolicy::embedded_only`), following libumm's lead, including for types
whose default `preferred` policy is `sidecar` (RAW, HEIC/HEIF, AVIF, JXL, CR3,
GIF). Sidecars are never a default or a fallback for a failed embedded write.
pimio keeps no type lists: the choice comes from `propertyAccess` per file.
Sidecar reads follow the read policy in 0008 §5; interoperability and
conflict handling are libumm's (`merge_sidecar`, resolution).

## Rejected sidecar-only experiment

An Increment 8 implementation attempted a custom XMP-sidecar-only write path. It
used same-directory atomic replacement, edit-session snapshots, a writer lock,
and preservation of XML outside pimio's own RDF description. The experiment
demonstrated that a sidecar can avoid modifying an original, but it was rejected
as the product direction because it:

- did not implement the planned embedded metadata path;
- split authoritative metadata between the managed original and an adjacent
  file;
- relied on a project-owned XML rewrite strategy instead of a mature metadata
  adapter; and
- did not satisfy the independent-tool and fault-injection evidence required
  for Increment 8.

The experiment is retained in repository history, not in production. Its image
recipe renderer, image export service, and explicit derivative provenance were
independent of sidecars and remain useful.

## Consequences

- Increment 8 is complete with embedded writes and their acceptance evidence
  (see the outcome section below and [../plan/progress.md](../plan/progress.md)).
- Managed-original mutation requires stronger safeguards than a sidecar-only
  design: unrelated metadata must survive, failures must preserve the prior
  bytes, concurrent changes must be reported, and successful writes must be
  verified.
- libexiv2 was evaluated and rejected for the write path (GPL-2.0-or-later
  linking risk and missing PNG EXIF write support). Any future write-adapter
  change still requires explicit license review and provisioning in CI,
  Release, Local Linux, and Local Windows.

## Increment 8 outcome

> Superseded by [0008](0008-libumm-metadata-engine.md). Exiv2 is now accepted
> inside libumm, and binaries are conveyed under GPL-3.0. ExifTool becomes a
> runtime-located libumm backend rather than pimio's writer, and libumm covers
> PNG EXIF writes. The text below records the Increment 8 state.

ExifTool 13.59 is the write adapter. It runs as a separate process from a
checksum-pinned upstream distribution and is redistributed under the Perl
Artistic License option. This avoids linking GPL-2.0-or-later libexiv2 into the
application while providing mature embedded EXIF/IPTC/XMP handling for JPEG,
PNG, and TIFF on every supported platform.

libexiv2 0.28.9 was evaluated and rejected for this path. Direct linking would
bring GPL-2.0-or-later obligations into the application, and its published
support matrix does not provide EXIF writes for PNG. ExifTool supports embedded
writes for all three containers and preserves metadata it does not edit, though
metadata block ordering and padding are not byte-stable.

pimio therefore verifies each LORE checkout file against its committed
fingerprint, submits every item in one Save to one ExifTool JSON-import process,
rereads each result with the production reader, and commits the changed files
and records as one LORE revision. It does not make an application-level working
or backup copy: the prior committed LORE revision is the recovery source, and a
failed Save resets the checkout before a retry. ExifTool's normal overwrite
still uses its own temporary output and rename while rewriting each file. Its
similarly named
`overwrite_original_in_place` mode is deliberately not used because it first
builds that output and then copies the entire file back to preserve the inode,
adding a full-file write rather than patching only metadata bytes.

The store checks the committed fingerprint before writing and checks the new
fingerprint again when committing. Unsupported formats fail visibly; there is
no automatic sidecar fallback.

The adapter updates the portable user fields delivered in this increment:
rating, caption, and tags. Timestamp repair and location editing remain assigned
to Increments 9 and 11.

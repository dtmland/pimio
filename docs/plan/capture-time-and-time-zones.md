# Capture-time provenance and reconciliation

> **Status: proposed design; not implemented.** This design addresses
> [#126](https://github.com/dtmland/pimio/issues/126) and incorporates the
> maintainer's [Timezone Provenance for Photo Timestamps](https://github.com/dtmland/pimio/issues/126#issuecomment-8268629928)
> proposal, including its example in [section 2](#2-the-problem-in-three-photos).
> Supporting measurements and proposed tests are in
> [capture-time evidence](capture-time-evidence.md).

## 1. The recommendation

A photo's local time and recorded offset calculate a *claimed* instant. They
do not establish that the camera clock or offset was correct, or which time
zone rules produced it. Rules databases can be stale and later releases can
correct historical data.

**Keep the information needed to revisit that claim with each library item.**
When pimio calculates an offset, record the zone, actual rules and boundary
data identities, inputs, evidence, and user choices. When it cannot know
something, record it as unknown or inferred, never as fact.

When rules change, compare affected items against a chosen reference dataset
and offer a review. Show the recorded and proposed values, evidence, and
uncertainty; never silently change a confirmed result. A confirmed correction
is stored separately from the original metadata by default, is reversible,
and can be published to the file through a separate explicit action.

This replaces the earlier proposal that an offset alone made versions and
provenance unimportant. It makes a stored value reproducible as arithmetic;
it does not make the value accurate or explain its origin.

## 2. The problem in three photos

Adapted from the maintainer's document linked above. Assume a hypothetical
`Region/City` changes from `−04:00` to `−05:00`, R1 lacks the change, R2
contains it, and all three local clocks are correct. In this example only,
the R2 rule and GPS observation are assumed to describe what actually
happened.

| Photo | Local time | Recorded offset | Source revision | Recorded UTC | Actual UTC |
| --- | --- | --- | --- | --- | --- |
| Alice | 12:30 | −04:00 | R1 | 16:30 | 17:30 |
| Bob | 12:00 | −05:00 | R2 | 17:00 | 17:00 |
| Carol | 12:15 | −04:00 | Unknown | 16:15 | 17:15 |

Recorded values sort Carol, Alice, Bob. The actual order is **Bob, Carol,
Alice**. The intended review:

1. Select R2 as the reference and compare R1 with R2 for the known zone and
   local times. Alice's R1-derived offset differs; Bob's R2 value agrees.
2. Carol's GPS suggests the same zone. Her offset matches R1 but not R2;
   this is a lead, not proof she used R1. A trustworthy simultaneous GPS UTC
   fix independently supports 17:15. Without it, the proposed correction
   remains uncertain and requires review.
3. Preview Alice at `−05:00` / 17:30 and Carol at `−05:00` / 17:15;
   leave Bob at `−05:00` / 17:00. Applying a selection stores separate
   corrections and their provenance, without rewriting the original files.
4. On R3, compare against each item's last reviewed reference, not an
   invented source revision. Keep unresolved items available for review.

The latest rules are a **reference**, not proof of truth. A match with a
reference does not validate the camera clock, the zone, the coordinates, or
the historical rules. A camera that started with correct UTC may require
changing the displayed local time instead of holding it fixed; ask rather
than assume.

## 3. What is recorded per item

This is a proposed logical model, not an existing schema or a private
metadata tag. Store it durably in the library's item record, keyed by stable
item identity; keep operation history as well, not as the only way to find
current provenance.

| Information | What to keep |
| --- | --- |
| Original observation | Local date/time and precision, recorded offset or instant if present, their source and import-time values, and relevant file identity. Preserve unknowns. |
| Zone and evidence | IANA zone when known; source and status such as embedded, user-supplied, or location-inferred; location and its precision when used; relevant GPS UTC and its capture/fix relationship when available. |
| Origin of the offset | Known rule-derived, explicitly manual, or unknown/inferred, with the supporting evidence. A matching offset does not prove the originating revision. |
| Source datasets | When actually known, rules release **and build identity/options or checksum**, and the boundary dataset identity if lookup was used. Record unknown separately from a candidate or inference. |
| Review and correction | Original observation; current accepted correction, if any; reference dataset identity; proposed and accepted values; evidence, uncertainty, user decision and when it was made. Keep prior decisions in history. |
| Validation state | Last compared reference, comparison result and what inputs were used. “Consistent with R2” means only that the checked values agree with R2, not verified historical truth. |

Keep the original observation separate from the effective correction. A
correction can be cleared or reverted without losing the observation. Input
precision is not silently widened; a partial date without a time or a missing
zone cannot produce a unique instant.

### 3.1 Where it lives and travels

In **Library mode**, item records and history are durable library data and
travel with the library, including backup and restore. The SQLite projection
is rebuildable and is not the source of provenance. A record-only correction
and its audit entry must be committed together using the library's durable
save/recovery model. Before applying, re-read and check the item and relevant
file identity; a changed file or concurrent edit becomes a visible conflict,
not an unreviewed overwrite. Restoring an earlier item state must restore or
invalidate its corresponding correction and validation state, never silently
attach old evidence to different inputs. Test interruption, retry, and reload.
The eventual schema change is an alpha data-format break; no migration is
required under the repository's alpha policy.

In **Browser mode**, there is no durable per-item library record or history.
Allow an in-session comparison and preview, but label provenance and
corrections as session-only; do not claim they will survive restart, moving the
folder, or import. To retain them, import into a library and conduct or
explicitly transfer the review there; the transfer mechanism is an open
implementation question. Do not introduce a private sidecar or add keys to
`.picasa.ini` for this feature.

Copying a media file out of a library does not automatically carry this
provenance. A future interoperable export/transfer format would need its own
design. No exact source tzdb revision should be manufactured on import.

### 3.2 Publishing a correction

By default, the original file and embedded metadata remain unchanged. The
library uses the accepted correction as its effective capture time, while
showing the original and evidence. A separate, explicit **write corrected
time to file** action may publish a supported canonical `dateCreated` through
libumm, with preview, read-back and the existing save/recovery rules. Library
history must preserve the prior bytes and observation, including after this
action. In Browser mode, an explicit write follows
[BL6a](picasa-browser-editing.md#7-metadata-edits-in-browser-mode), which
keeps an original and offers in-session undo.

Publishing improves portability of the corrected time, not necessarily its
provenance; other applications may interpret fields differently. Follow
[decision 0007](../decisions/0007-embedded-metadata-writes.md): embedded
writes where supported, and libumm sidecars only for approved types without
an embedded writer. Do not invent a private per-image field.

## 4. Review workflow

The entry points are a library-wide **Review capture times** action after a
rules-data update, and the same review for a selected photo or batch from the
inspector. Assigning a location in Increment 11 can offer this review; it
does not apply a change. Exact labels and placement remain UX decisions.

1. **Find candidates.** Select a reference rules bundle, normally the
   newest available. For a known source and zone, compare the actual source
   and reference rules for each relevant local time, or use verified changed
   intervals as an optimization. Include changes introduced by historical
   corrections, not just dates after a release. Grouping by zone, source and
   device can make batches manageable, but never assumes a device used one
   revision throughout a period.
2. **Handle unknown provenance.** Obtain a zone from the user or a labelled
   location suggestion; an offset alone does not identify a zone. Compare the
   recorded offset with the reference and, if available, the explicitly
   identified older datasets. “Matches an older dataset” means *possibly*
   stale, not a known source revision. If none of the datasets checked differ
   for that time, say exactly that—not that there is no possible stale-rule
   risk. With no zone or insufficient evidence, keep the item unverified.
3. **Show evidence.** For each item show original and effective local time,
   recorded and proposed offsets and instants, zone and its source, source
   revision if known, reference and boundary identities, differences,
   uncertainty, and any independent corroboration. GPS time is useful only
   when its fix plausibly coincides with capture; nearby photos and device
   update history are leads, not proof.
4. **Resolve exceptions.** A recorded/manual offset that disagrees with a
   claimed source, unknown zone, conflicting metadata, partial date,
   historical boundary uncertainty, repeated local time or nonexistent local
   time needs review or remains unresolved. A gap has **no valid instant**
   under those rules; do not present its adjacent offsets as valid
   conversions. A fold has two. Never choose or normalize silently.
5. **Preview and apply.** The user may accept, reject, defer, or explicitly
   choose a candidate per item or a verified group. Show per-item results,
   failures and cancellation; preserve the local clock only when that is the
   selected interpretation. Recheck inputs before commit. No dataset update
   or comparison itself changes the file or accepted correction.

| Finding | Review state |
| --- | --- |
| Recorded value agrees with the chosen reference | Consistent with that reference, subject to input uncertainty |
| Known rule-derived source and reference differ | Candidate for review; show both dataset identities and results |
| Unknown source matches an older dataset but not the reference | Possibly stale; seek corroboration, source revision remains unknown |
| Manual offset, or matches none of the datasets checked | Unexplained or intentional; do not overwrite automatically |
| Zone, date, old rules, or necessary inputs unavailable | Unverified or comparison unavailable, with the reason |

## 5. Rules updates and old datasets

The comparison requires actual rule data, not just revision labels. The
recommended baseline is to retain the exact rules bundles pimio used for
library calculations, identified by release, build options and checksum, so
they can be compared after an update. Store or make them durably available
with the library or an explicit archival mechanism; the exact packaging,
retention cost, and backup/restore contract must be settled before
implementation. Boundary datasets and lookup inputs also need an identity;
reproducing a location lookup requires access to the relevant boundary data,
not merely its label.

When an old bundle is missing, mismatched, or cannot be reproduced, **do not
pretend a revision comparison succeeded**. Show that limitation and compare
the recorded observation or saved calculation snapshot with the reference
where possible; this can identify a discrepancy, not reconstruct all changed
intervals. Offer an explicitly identified historical bundle if available;
never download or share coordinates without informed consent.

On R3, compare each known prior reference with R3, including historical
intervals. Items whose checked candidate sets are unchanged may be marked
consistent with R3 while retaining the original source and prior review.
Changed or ambiguous cases enter review; unknown or unavailable inputs remain
unverified. Re-checking alone never changes an accepted correction, and a
changed reference never silently changes effective ordering.

## 6. Ordering and uncertainty

Use the accepted effective instant for resolved library items; otherwise show
the recorded instant as a claim when one exists, with uncertainty visible.
If there is no offset or a gap/fold is unresolved, do not call the result a
known instant. Provide a deterministic placement without inventing a zone;
the exact mixed resolved/unresolved ordering and grouped-day UX remain open.
After a user accepts or reverts a correction, reindex so ordering reflects the
effective value. Compare chronological instants in an ungrouped view; a view
grouped by local day necessarily orders days separately and must not be
described as globally chronological.

Today `CaptureTime::sortKeyMSecs` uses wall-clock time rather than the offset
(`src/core/src/metadata.cpp:332`); the
[evidence](capture-time-evidence.md#6-test-plan) includes a cross-zone test.
This design does not prescribe the earlier home-zone ordering scheme.

## 7. Supporting research and constraints

- **Rules:** Qt's platform data is the existing option. Linux Qt matched the
  tested reference; Windows and macOS remain unmeasured. CCTZ with a bundled
  IANA dataset is a candidate for reproducible, identifiable rules, not an
  adopted dependency. One compact experimental build with selected pre-1970
  data measured 234,599 apparent bytes; packaged size is unmeasured.
  [Results and alternatives](capture-time-evidence.md#2-clock-rules).
- **Coordinates:** geographic boundaries and clock rules are separate.
  Current boundary maps do not constitute a complete historical atlas.
  ZoneDetect and tzf were compared on the same underlying boundary source;
  agreement is not independent geographic truth. Manual zone selection must
  remain possible. Boundary data has ODbL obligations requiring legal review.
  [Results](capture-time-evidence.md#3-from-a-place-to-a-zone).
- **Metadata:** all reads and writes go through libumm. Its tested JPEG and
  PNG unknown-offset writes read back as UTC; partial dates and video fields
  have additional limitations. The [proposed, unfiled requests U20–U25](libumm-upstream-requests.md#request-status)
  and [format observations](capture-time-evidence.md#4-what-libumm-reads-and-writes)
  distinguish measurements from requirements. GPS UTC access needs U23.
- **Confirmation and recovery:** a batch must show which items were accepted,
  skipped, failed or not attempted. File writes use read-back, explicit
  errors, cancellation, and the applicable Browser/Library recovery rules.
  A successful comparison is not a successful file write.

## 8. Proposed implementation scope

Increment 9 should first define the item-level provenance and durable
correction model, then build dataset comparison and a review flow around it.
The [implementation plan](pimio-v1-implementation.md#increment-9--timestamp-repair-and-organization-workflows)
records prerequisites and acceptance criteria; Increment 11 supplies optional
location evidence. The existing plans for batch shifts, reordering and group
suggestions remain separate work, not prerequisites for provenance.

Before selecting dependencies, evaluate Qt and the candidate bundled rules
engine on all supported platforms, including access to two identifiable
datasets at once and behavior when old data is missing. Evaluate coordinate
lookup separately, including data licensing and historical limitations.
Neither CCTZ nor ZoneDetect is integrated by this documentation change.
See the [evidence and test plan](capture-time-evidence.md).

## 9. Open decisions

1. **Dataset retention:** how should exact historical rules and boundary
   bundles be archived, made available offline, backed up, and pruned? What
   cost is acceptable? Until resolved, reproducible comparison is a
   prerequisite, not a promise.
2. **Browser handoff:** how can a user carry a reviewed session result into a
   library without a private sidecar, while making session-only limits clear?
3. **Portable publication:** when should pimio offer the separate file write,
   and what warnings are needed for unsupported formats or consumers?
4. **Ordering and review UX:** how should unresolved claims be placed, and
   where should update notifications and batch review live?
5. **Rules and lookup:** which implementation and data distribution should be
   chosen after cross-platform and retention spikes? How should boundary
   licensing duties be met?
6. **Upstream:** which proposed libumm requests should be filed and prioritized?

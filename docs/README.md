# pimio documentation

**[What's left for 1.0](plan/progress.md)** · [Install and use pimio](../README.md#for-users) ·
[Build from source](../README.md#for-developers)

## Planning

| Question | Start here |
| --- | --- |
| What works today, and what's next? | [Status and open release checks](plan/progress.md) |
| How will Browser and Library modes, windows, and tabs work? | [Overview, decisions, and open questions](plan/browser-and-library-modes.md) |
| How will each part of that work? | [Browsing folders](plan/browser-folders.md); [editing in Browser mode](plan/picasa-browser-editing.md); [files and folders](plan/browser-file-operations.md); [custom order](plan/custom-order.md); [library storage and history](plan/library-storage-and-history.md); [Picasa import](plan/picasa-library-import.md); [capabilities and conversion](plan/media-capabilities-and-conversion.md) |
| What does pimio take from Picasa? | [Review of the Picasa specification](plan/picasa-review.md) |
| How do manual ordering and timestamp repair differ? | [Browser Custom and Library Time Travel](plan/custom-order.md); [Media Metadata Classification](plan/media-capabilities-and-conversion.md#11-media-metadata-classification); [libumm U20 proposal](plan/libumm-upstream-requests.md#u20--metadata-evidence-classification) |
| How should pimio look and behave? | [Interface design](plan/interface-design.md) |
| How will capture-time provenance and corrections work? | [Capture-time provenance and reconciliation](plan/capture-time-and-time-zones.md), with its [evidence and test plan](plan/capture-time-evidence.md) |
| What should 1.0 deliver? | [Release scope and acceptance criteria](plan/pimio-v1.md) |
| What does each remaining increment require? | [Implementation and test criteria](plan/pimio-v1-implementation.md) |
| Where is pimio headed? | [Product vision](plan/pimio.md) and [roadmap beyond 1.0](plan/pimio-v2.md) |

## Development and release

- [Repository conventions](conventions.md) cover the source tree, coding rules,
  alpha data policy, and pull request expectations.
- [Build architecture](build-architecture.md) explains the shared build and the
  [Linux container](../tools/local-build/linux/README.md) and
  [Windows Sandbox](../tools/local-build/windows/README.md) environments.
- [Testing guide](testing.md) explains when to use automated tests and how to
  report results from the [manual checklist](manual-testing.md).
- [Supported platforms](supported-platforms.md) and the [dependency bill of
  materials](dependency-bom.md) cover release targets, licenses, and notices.
- [Repository metrics](metrics/repo-metrics.md) track code and documentation size.

## Architecture and decisions

Start with the [library model](library-model.md) and [service API](library-service-api.md).
The numbered records explain why the project chose each design.

| Area | Decisions | Upstream constraints |
| --- | --- | --- |
| Storage | [LORE durable store](decisions/0001-lore-durable-store.md), [managed originals](decisions/0005-managed-versus-referenced-originals.md), [local-first topology](decisions/0006-local-first-lore-topology.md) | [LORE issues](plan/lore-upstream-issues.md) |
| Metadata | [Embedded writes](decisions/0007-embedded-metadata-writes.md), [libumm](decisions/0008-libumm-metadata-engine.md) (supersedes [the built-in reader](decisions/0002-metadata-adapter.md)) | [libumm requests](plan/libumm-upstream-requests.md) |
| Browsing | [Settings and view controls](decisions/0003-settings-and-view-controls.md), [progressive scan and thumbnail retention](decisions/0004-progressive-scan-and-thumbnail-retention.md) | |

## History

For earlier work, see the [archive](archive/README.md). It preserves test
evidence, original proposals, and implementation notes, not current instructions.

# Draft: Add a manager for optional components

## Summary

Provide a manager for Pimio-delivered and user-created add-ons, including
components required by advanced features but intentionally excluded from
the main installer. Support online downloads and user-supplied artifacts for
offline installations.

## Motivation and examples

Some artifacts are too large to bundle, need independent updates, or have
license restrictions that prevent inclusion in the installer:

- Large LLM or other model files used by advanced features, potentially
  including local MCP-related operations.
- An offline map tile set for the desktop's map view.
- A timezone lookup database that can be updated without releasing a new
  version of Pimio.
- Other components subject to license restrictions, as well as add-ons
  created by users.

These are examples, not a finalized add-on catalog or packaging design.

## Installation and availability

The manager could download an add-on directly from the internet by default,
but users should also be able to provide its artifact manually for an offline
installation. When a needed add-on and any suitable shared server capability
are unavailable, disable the related function rather than pretending it is
available: for example, grey out controls and provide useful explanations in
the UI and MCP interface.

A desktop can also use [shared server capabilities](future-pimio-server.md)
when a Pimio server is available. That is an alternative, not a replacement:
users may keep local models, maps, or databases for independent operation,
or avoid downloading their own copy if they prefer to rely on the server.
How local and server choices are selected or switched remains open.

## Related work

Model- and format-dependent features are discussed in
[media capabilities](media-capabilities-and-conversion.md) and
[media detection](media-detection-and-groups.md). The server draft describes
sharing tiles, models, and timezone lookup across desktop clients without
removing local options.

**Source:** [Add-ons and optional components](../scratch-organized.md#7-add-ons-and-optional-components),
[original notes](../scratch.md).

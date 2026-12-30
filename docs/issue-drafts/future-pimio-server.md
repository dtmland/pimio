# Draft: Plan a future Pimio server and shared services

## Summary

Design desktop Pimio with room for a future server, outside the proposed v1
scope. The server could introduce collaboration features and provide shared
alternatives to work that standalone desktops can already perform locally.
Desktop functionality and local add-ons remain available independently.

## Shared services and mobility

In a team with multiple desktop installations, clients could use shared
server services without every desktop downloading and maintaining the same
large artifacts. Users may still retain local copies and run the same kinds
of functions independently.

For example, someone with Pimio on a laptop could use local capabilities
while travelling, then use a Pimio server to perform some work on a home or
work network. How users choose or switch between local and server services is
not yet defined.

- **Maps:** A desktop tile client could use the server's tile service or its
  own built-in tile server and locally downloaded offline tiles.
- **Models:** A user could point a desktop to a server model service for
  desired MCP operations, or use a locally downloaded language model for
  local MCP-related purposes.
- **Timezone lookup:** A server could look up a timezone from latitude and
  longitude for connected clients, so each client need not download its own
  offline database. Local database add-ons remain an option.

See the [add-ons manager](add-ons-manager.md) for installing local artifacts
and handling unavailable capabilities.

## Lore hosting and collaboration

A Pimio server could host Lore, enabling clients to pull remote libraries and
collaborate through the repository's version-control model. This basic
collaboration does not by itself require Pimio to define users. Beyond it,
Pimio might offer explicit users, collaboration interfaces, and granular
permissions, in the spirit of GitHub or GitLab.

## Larger offline map data

Desktop map view might offer several online options and a moderately sized,
open-source or public-domain offline tile set. A server could download that
same set and also offer a larger set for high-resolution offline browsing.
Connected desktop tile clients could stream the data as users browse, avoiding
the need for each client to manage its own copy while retaining the option
to use a local set and tile server independently.

**Source:** [Future Pimio server](../scratch-organized.md#8-future-pimio-server),
[add-ons](../scratch-organized.md#7-add-ons-and-optional-components),
[original notes](../scratch.md).

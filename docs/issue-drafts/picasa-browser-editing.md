# Draft: Picasa-compatible editing in Browser mode

## Summary

Let Browser mode use Picasa's familiar INI files and `.picasaoriginals`
directories as its primary pseudo-version-control mechanism, so media
folders can continue to be used with Picasa. This is separate from translating
Picasa history when importing into a Lore-backed library.

## Proposed behavior

- Read existing Picasa INI files and `.picasaoriginals` directories, and
  create or update them as needed while editing in Browser mode. Emulate
  Picasa's non-destructive editing and original-preservation behavior rather
  than creating a Lore repository or importing the files into a library.
- Write only INI fields Picasa understands. The intent is that a modified
  folder and its subfolders could be opened by Picasa without losing
  compatibility.
- Introduce operation support in phases: begin with simple rotate and resize
  operations; add corresponding Picasa-defined operations, such as color
  corrections, as Pimio gains those capabilities. Existing unsupported
  operations may remain in INI data even though Pimio cannot apply them yet.

The notes use both `picasa.ini` and `.picasa.ini`; verify the correct legacy
filename and behavior rather than treating the spelling as settled.

## Related work and references

- [Browser and Library modes](browser-and-library-modes.md) defines when this
  behavior applies. [Picasa library import](picasa-library-import.md) describes
  a different, import-only conversion of legacy state into Lore history.
- [Picasa non-destructive editing overview](https://github.com/dtmland/picasa-legacy/blob/main/overview.md#64-picasa-non-destructive-editing)
- [Picasa INI file format](https://github.com/dtmland/picasa-legacy/blob/main/ini/format.md#picasa-ini-file-format)
- [Organized source](../scratch-organized.md#4-picasa-compatibility-and-import-history)
  and [original notes](../scratch.md).

# Interface design

> **Status: proposed design. Nothing here is implemented.** This page is part
> of the [Browser and Library modes design](browser-and-library-modes.md). It
> describes how pimio should look and behave, and how to get there from
> today's interface. The increments are
> [UX0–UX5](pimio-v1-implementation.md#interface-stream-ux0ux5).

The [vision](pimio.md#vision) asks for an interface that feels "fluid and
simple, similar in spirit to Google Picasa". The reference for Picasa's own
interface is the
[picasa-legacy GUI specification](https://github.com/dtmland/picasa-legacy/tree/main/docs/gui);
"gui/…" below points into it.

## 1. Summary

Today's interface is a thumbnail grid with a strip of buttons above it. The
parts that took real work, such as scrolling and thumbnail loading, are good.
Everything around them is missing or improvised: there is no visual system, no
application frame, no selection, no menus, and no consistent way to tell the
user what is happening.

Windows, tabs, and Browser mode all need new interface. Building them on the
current base would multiply the problem, so the interface is rebuilt in step
with them:

1. **One visual system:** a single control style on every platform, a theme
   with named colours and sizes, one icon set, light and dark.
2. **A real application frame:** menu bar, tabs, toolbar, sidebar, content,
   inspector, and status bar, the same in both modes.
3. **Standard interaction:** select, then act. Context menus, shortcuts, drag
   and drop, and undo everywhere.
4. **An interface that explains itself:** progress for long work, a reason for
   every unavailable command, and errors that say what to do.
5. **Built to be checked:** components, a gallery, and tests that keep it from
   drifting back.

## 2. Where the interface stands today

The whole interface is ten QML files, 1,943 lines, in `src/app/qml`.

| Finding | Evidence | Effect |
| --- | --- | --- |
| No visual system | No control style is chosen, so Qt uses a different one on each platform: Fusion on Linux, the macOS style, the Windows style. The custom parts hard-code a dark look: 30 colour values (19 different ones), four font sizes in pixels, about ten spacing values. The window's own colour is never set. | Dark custom parts sit beside controls that follow the platform. pimio looks different on each OS and cannot be re-themed. |
| No icons or artwork | The application has no image, icon, or font file. Buttons are words ("Libraries", "Promote", "Stage"). Arrows are text characters. The empty-library camera is drawn from rectangles. There is no application icon. | It reads as a prototype. |
| No application frame | The root is a bare `Window`. There is no menu bar, status bar, sidebar, or panel. Everything beyond the grid is a modal dialog or a full-window overlay. | Nowhere to put tabs, folders, a timeline, or an inspector. |
| No selection | A single click on a tile opens the viewer (`MediaTile.qml`). Nothing can be selected with the mouse, and only one item at a time with the keyboard. | No batch work, which is the core of organizing. |
| No commands | Zero shortcuts, menus, context menus, tooltips, or drop areas in the QML. Nothing handles closing the window, so unsaved edits are lost without a question. | Features cannot be found, and work can be lost. |
| The viewer is a fixed preview | No zoom or pan, and no video playback. Metadata is a strip of text boxes sized by percentage. Rating is a number box, the date is a raw ISO string, location is typed as "latitude, longitude". "Stage" is an internal term. Reasons a field is read-only are joined into one line of internal names. A crop command exists in the code (`stageCrop`) with no control to reach it. | Viewing and editing metadata, the two main tasks, are the weakest screens. |
| Dialogs ask for typed paths | The Library Manager puts seven operations in one dialog, takes folder and archive paths as text, and shows the library's internal id. Settings are grouped by how they are stored and include the scan batch size. | Error-prone, and it exposes internals the vision says to hide. |
| Feedback is improvised | Status is text in labels inside dialogs. There is no list of background work, no notification, no confirmation, and no common error format. | Users cannot tell whether something worked. |
| Accessibility and platform conventions are absent | Three accessible names in the whole interface. No translations are loaded. The window opens at 1024 × 720 every time. | Unusable with a screen reader; feels foreign on every platform. |
| Colours are not managed | The renderers do not use the colour profile embedded in a photo. | Photos with a wide-gamut profile can show the wrong colours. |
| Structure resists change | QML reads six process-wide objects. `Main.qml` (527 lines) holds key handling and scroll arithmetic. The sort-option helpers are written three times. | Every new screen copies more. |

**Worth keeping.** The grid loads only what is visible and scrolls smoothly.
Wheel speed and acceleration, key-hold acceleration, the Picasa-style scroll
control, and the live thumbnail-size slider all feel right, and they are
tested. The Studio tests already drive the real window. None of this is
thrown away.

## 3. Principles

1. **Pictures first.** The frame is quiet and neutral so that photos carry the
   colour.
2. **One layout for both modes.** The same regions and the same commands in
   the same places. A mode changes the sidebar and what is available, not
   where things are.
3. **Select, then act.** Every action applies to the selection, and the
   selection is always visible.
4. **Direct and reversible.** Changes show at once. Everything can be undone,
   so few things need a question first.
5. **One command, three ways in.** The menu bar holds everything. Context
   menus and the toolbar hold what is used often. Shortcuts cover what is used
   constantly. All three come from one definition.
6. **Always say why.** A disabled command gives its reason. Long work shows
   progress and can be cancelled. An error says what happened and what to do.
7. **Follow the platform** for shortcuts, menus, dialogs, and wording, unless
   there is a reason not to.
8. **Never block.** No file access, decoding, or metadata call runs on the
   interface thread.

## 4. Visual foundation

### 4.1 One control style: Fusion

Qt Quick Controls picks a style per platform unless told otherwise. pimio
should pick one. The options, from Qt 6.8's documentation:

| Style | Fit |
| --- | --- |
| **Fusion (recommended)** | "A platform-agnostic style that offers a desktop-oriented look and feel". It follows the system's light or dark setting and takes its colours from a palette pimio can set. It "looks similar everywhere". |
| macOS and Windows native styles | Today's default on those platforms. Qt states they "are not suitable for customizing", so they cannot be matched to pimio's own parts. |
| Material, Universal, FluentWinUI3 | Other platforms' design languages. Material and Universal are built for touch. |
| Basic | A minimal style meant as a base for building every control by hand. More work than Fusion for the same result. It is the fallback if Fusion cannot be brought close enough. |

Controls come from Fusion with pimio's palette. Parts specific to photos
(tiles, group headers, the filmstrip, the scroll control, the crop overlay) are
pimio's own components. UX0 confirms the choice with a prototype on all three
platforms.

### 4.2 Theme

- **Neutral greys, no tint.** A coloured frame changes how a photo's colours
  look. Picasa used light greys for the same reason (gui/design-tokens §2).
- **Light and dark, both designed.** By default pimio follows the system's
  light or dark setting, and Preferences can force either (Q19).
- **The viewer and editor always use a dark surround**, in both schemes, so a
  photo is judged the same way whatever the theme.
- **Contrast** meets WCAG 2.1 AA: 4.5:1 for text, 3:1 for controls and focus
  rings.

### 4.3 Tokens

Every colour, size, and duration has a name in one place (a `Theme`
singleton). Nothing else may contain a colour value or a pixel font size, and
a test enforces that.

| Group | Examples |
| --- | --- |
| Colour, by role | window, panel, canvas (behind photos), text, muted text, accent, selection, focus ring, separator, danger, warning, badge |
| Spacing | A 4-pixel scale: 4, 8, 12, 16, 24, 32 |
| Type | Caption, body, title, heading, as steps from the system font size |
| Shape | Corner radii 2, 4, 6; border widths |
| Size | Icon sizes 16, 20, 24; control height; minimum pointer target 24 |
| Motion | Fast 100 ms, normal 180 ms; none when the system asks for reduced motion |

### 4.4 Type, icons, and artwork

- **Type** is the system's interface font, at sizes relative to the system
  size. No font is bundled, so text matches the platform and covers every
  script.
- **Icons** come from one set, drawn in one colour and tinted by the theme.
  UX0 chooses the set. It must be licensed for redistribution with a
  GPL-3.0 binary, and listed in the [dependency list](../dependency-bom.md).
  UX0 also chooses how icons are drawn (SVG through Qt SVG, or an icon font)
  and proves it in a packaged build on each platform (spike S7), because a new
  Qt module or asset type is a build change in every context.
- **The application icon** is needed in each platform's format and in the
  window title bar. That is packaging work in every build context.
- **Photo colours.** Photos that carry a colour profile are converted for
  display, so that Adobe RGB and Display P3 pictures do not look dull or
  oversaturated. Only what is shown is converted: stored, saved, and exported
  files keep their own profile. UX0 chooses the method and UX2 delivers it,
  tested with Adobe RGB and Display P3 fixtures. A photo application that
  shows wrong colours cannot be trusted for editing or comparison.

## 5. The window

### 5.1 Anatomy

```
┌────────────────────────────────────────────────────────────────────────────┐
│ File  Edit  View  Folder  Picture  Tools  Help                    menu bar │
├────────────────────────────────────────────────────────────────────────────┤
│ [ Pictures / 2024  x ] [ Family  x ]  +                          tab strip │
├────────────────────────────────────────────────────────────────────────────┤
│ <  >   Pictures > 2024         [ Search ]  filters   Sort v   size  info   │
├────────────────┬─────────────────────────────────────────┬─────────────────┤
│ SIDEBAR        │ Summer                48 items · July   │ INSPECTOR       │
│                │ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ │                 │
│ v Pictures     │ │     │ │     │ │     │ │     │ │     │ │ IMG_2041.JPG    │
│   v 2024       │ └─────┘ └─────┘ └─────┘ └─────┘ └─────┘ │ 12 July 2024    │
│     Summer  48 │ ┌─────┐ ┌─────┐ ┌─────┐                 │ Title           │
│     Winter  12 │ │     │ │     │ │     │                 │ Description     │
│ > Family       │ └─────┘ └─────┘ └─────┘                 │ Keywords        │
│                │ Winter                12 items · Dec    │ Rating          │
├────────────────┴─────────────────────────────────────────┴─────────────────┤
│ 60 items, 3 selected (14 MB)                  Reading metadata, 40 of 60 > │
└────────────────────────────────────────────────────────────────────────────┘
```

| Region | Contents | Behaviour | In Picasa |
| --- | --- | --- | --- |
| Menu bar | Every command | In the window on Windows and Linux; the system menu bar on macOS, which Qt 6.8 provides natively | Native menu bar (gui/menus) |
| Tab strip | One tab per view, with a mode icon | [Windows and tabs](browser-and-library-modes.md#51-windows-and-tabs) | None |
| Toolbar | Back and forward; where you are; search and filters; sort; thumbnail size; inspector switch | Fixed height. Commands for the selection are not here; they are in menus and the inspector. | Top bar, 35 px (gui/library-window §2.1) |
| Sidebar | Browser: folder tree. Library: timeline. | Resizable, collapsible, remembered per window | Folder list, 240 px with a splitter (gui/library-window §2.3) |
| Content | Grid, Viewer, or Editor | Fills the rest | Lightbox, and a separate edit view |
| Inspector | About the selection: information, metadata, history | Resizable, collapsible; a shortcut shows and hides it | Right drawer: People, Places, Tags, Properties (gui/right-drawer) |
| Status bar | Item and selection counts; background work; brief messages | Clicking the activity summary opens the activity panel | Info strip in the bottom bar |

Picasa's bottom bar also held the photo tray and output buttons. The tray
collected pictures because a Picasa selection could not span folders
(gui/mouse-and-selection §5.1). pimio's selection can (section 6.2), so this
stream has no tray.

### 5.2 Three views in every tab

- **Grid:** the thumbnails, in groups.
- **Viewer:** one item, large, with an optional filmstrip. It replaces the
  grid inside the tab, so the sidebar and inspector stay available. Full
  screen hides the frame.
- **Editor:** the viewer with editing tools where the sidebar was, as in
  Picasa's edit view (gui/editor-layout §2).

Enter or a double-click goes from the grid to the viewer. Escape goes back.

### 5.3 Sidebar

| Mode | Shows | Notes |
| --- | --- | --- |
| Browser | Roots and their folders, each with a media count. Libraries appear as single entries with their own icon. | Several folders can be selected. |
| Library | The timeline: years, months, days, and Undated, with counts. Below it, recent imports. | Selecting a period scrolls the grid to it. |

## 6. The grid

### 6.1 Groups and tiles

- **Groups.** Browser tabs show one group per selected folder. Library tabs
  group by day or month. A group header shows the name, the count, and the date
  range, and stays in view while its items scroll. Headers carry the actions
  that apply to the whole group, as Picasa's folder headers do
  (gui/library-window §6.4): for example **Save to Disk** for a folder's
  edited pictures.
- **Tiles** show the whole picture inside a square cell by default; cropping
  to fill the cell is an option. A caption line under the tile (file name,
  date, or none) is a View setting, as in Picasa.
- **Badges** mark only what the user needs to notice:

  | Badge | Meaning |
  | --- | --- |
  | Play mark with duration | Video |
  | Stars | Rating; a Picasa star |
  | Pencil | Edited, not saved to disk (Browser); unsaved changes (Library) |
  | Stacked sheets | An original is kept |
  | Warning | Some Picasa edits are not shown; a metadata conflict |
  | Eye, crossed eye | View-only; Not viewable |
  | Arrow | Being imported |

  Every badge has a tooltip, and none relies on colour alone.

### 6.2 Selection, mouse, and keyboard

| Input | Result |
| --- | --- |
| Click a tile | Selects it alone |
| Ctrl+click (Cmd on macOS) | Adds it to the selection or removes it |
| Shift+click | Selects from the last clicked tile to this one, across groups |
| Drag from empty space | A rubber band; with Ctrl or Shift it adds |
| Click empty space, or Escape | Clears the selection |
| Double-click, Enter, or Space | Opens the viewer |
| Right-click | Selects the tile if it was not selected, then opens its menu |
| Arrow keys | Move and select; with Shift, extend; with Ctrl, move without selecting |
| Home, End, Page Up, Page Down | First, last, a page; with Shift, extend |
| Ctrl+A | Selects everything in the tab |
| Drag selected tiles | To a folder in the sidebar (move or copy), to a Library tab (import), or out to another program (copy) |

Two deliberate differences from Picasa: a selection can span folders, and
right-click behaviour is defined. The specification marks several of Picasa's
own rules as unknown (gui/mouse-and-selection §4–§6).

With several items selected, the viewer steps through the selection only.

### 6.3 Scrolling and size

- Wheel, touchpad, and keyboard scrolling keep today's behaviour and settings.
- The Picasa-style scroll control stays. A position marker is added beside
  it, and while it is dragged a label names the folder or date in view.
- Thumbnail size changes with the slider, Ctrl+wheel, and Ctrl+plus or minus.

### 6.4 Search and filters

The [1.0 plan](pimio-v1.md#metadata-and-chronological-organization) promises
search and filtering, and no remaining increment owned their interface. The
toolbar gets a search field and filter buttons: type (photo, video), rating,
starred, edited, and date range. Filters combine, as Picasa's do. A Library
tab searches the whole library through the projection, which already has the
queries (`searchText`, `idsWithKind`, `idsWithMinimumRating`), so UX2 can
deliver it. A Browser tab filters the folders it shows, from BL4.

### 6.5 Empty and unusual states

Each has a designed message with one clear action: first launch; an empty
folder; no search results; a folder pimio may not read; a missing or locked
library; an empty library ("Import Files…", "Import Folder…", or drop here).

## 7. Viewer and editor

**Viewer**

- Fit, fill, 100%, and free zoom; zoom follows the pointer; drag to pan;
  double-click switches between fit and 100%.
- Previous and next by arrow keys and on-screen buttons. An optional filmstrip.
- The picture appears at once from its thumbnail and sharpens when decoded.
- Video: play and pause, a scrub bar, volume, and frame steps
  ([Increment 10](pimio-v1-implementation.md#increment-10--video-playback-trim-and-scene-suggestions)).
- Full screen, with the frame hidden and controls that fade.

**Editor**

- Tools: rotate left and right, crop (handles, fixed proportions, a thirds
  guide), and later straighten and tone. Each applies at once.
- **Undo and Redo** as buttons and as Ctrl+Z and Ctrl+Shift+Z. Picasa has
  neither shortcut nor menu item for undo (gui/keyboard-shortcuts §5,
  gui/menus §4), and that is one thing not to copy.
- **Compare:** hold a key to see the picture without its edits.
- A state line says where the picture stands: "Edited, not saved to disk",
  "Saved; original kept", or "Unsaved changes".
- The commands that end an edit match the mode: **Save to Disk** and **Revert**
  in Browser mode ([Browser editing](picasa-browser-editing.md#commands)),
  **Save** in Library mode.

## 8. Inspector

One panel about the selection, in sections that open and close:

| Section | Contents |
| --- | --- |
| Information | Name, type and [capability label](media-capabilities-and-conversion.md#3-labels), size, dimensions, capture date, camera, place |
| Metadata | The canonical properties, each with a control that suits it: text for title and description, a keyword field that completes as you type, stars for rating, a date and time control that shows precision and offset, coordinates (a map with Increment 11) |
| All metadata | Everything libumm reads, read-only, grouped, searchable. Conflicts are listed first with a choice. |
| Edits and history | The edit steps. In a library, the item's [history](library-storage-and-history.md#5-history-is-a-list-of-operations), with Revert to Original and Export Original. |

- A field that cannot be changed shows a lock and gives the reason in plain
  words.
- With several items selected, shared values show, differing values show as
  "mixed", and a change applies to all.
- Changes apply when a field loses focus or Enter is pressed. There is no
  "Stage" button.

## 9. Commands

### 9.1 One definition

Each command is defined once: its name, icon, shortcut for each platform,
whether it is available, and the reason when it is not. The menu bar, toolbar,
context menus, and a shortcuts list are all built from these definitions. A
test checks that every command has a name and that no two share a shortcut.

### 9.2 Menu bar

Picasa's menus are File, Edit, View, Folder or Album, Picture, Create, Tools,
and Help (gui/menus §2). pimio keeps that shape:

| Menu | Holds |
| --- | --- |
| File | New Window, New Tab, Open Directory…, Open Library…, New Library…, Import ▸, Export…, Save or Save to Disk, Revert…, Close Tab, Quit |
| Edit | Undo, Redo, Select All, Select None, Invert Selection, Find…, Preferences… |
| View | Grid, Viewer, Editor; thumbnail size; Sort By ▸; Group By ▸; Thumbnail Caption ▸; Sidebar, Inspector, Filmstrip; Full Screen |
| Folder (Browser tabs) or Library (Library tabs) | Browser: Reveal, Save Folder to Disk, Import into Library ▸, Create Library from This Folder. Library: Import ▸, Rename…, Move…, Back Up…, Restore…, Close Library. |
| Picture | Open, Open in Default Program, Rotate Left, Rotate Right, Crop, Undo All Edits, Rating ▸, Convert…, Reveal in File Manager, Copy Path, Move to Trash or Remove from Library, Information |
| Tools | Metadata Setup, Clear Caches, Library Health, Activity |
| Window (macOS) | The platform's window list |
| Help | Keyboard Shortcuts, pimio Help, Report a Problem, About pimio |

UX0 settles the name of the Picture menu, which also covers videos.

### 9.3 Shortcuts

Platform standards come first. Where there is none, Picasa's choice is used if
it is harmless. On macOS, Cmd replaces Ctrl.

| Action | Shortcut |
| --- | --- |
| Undo, Redo | Ctrl+Z, Ctrl+Shift+Z |
| Save or Save to Disk | Ctrl+S |
| Find | Ctrl+F |
| New Tab, Close Tab, New Window | Ctrl+T, Ctrl+W, Ctrl+N |
| Open Directory, Open Library | Ctrl+O, Ctrl+Shift+O |
| Rotate Right, Rotate Left | Ctrl+R, Ctrl+Shift+R (Picasa's) |
| Rating 0 to 5 | 0 to 5 |
| Information | Ctrl+I; Alt+Enter on Windows and Linux |
| Reveal in File Manager | Ctrl+Enter (Picasa's) |
| Rename, Move to Trash | F2, Delete |
| Fit, 100% | Ctrl+0, Ctrl+1 |
| Full Screen | F11; Ctrl+Cmd+F on macOS |
| Next region | F6 |
| Preferences | Ctrl+comma |

**Shortcuts depend on where the focus is.** Keys without a modifier (digits,
Delete, arrows, Space, Enter) act on pictures only while the grid or viewer
has the focus. In a text or date field, typing, text selection, and the
field's own undo come first, and Select All selects the field's text. Escape
returns the focus to the pictures. Tests cover typing digits, deleting text,
and undoing in an inspector field with pictures selected.

### 9.4 Undo

Undo follows what is being edited, and the Edit menu names the step ("Undo
Rotate").

- **A library has one undo list**, shared by all of its tabs, because its
  unsaved changes are shared too.
- **A Browser tab has its own list.** An entry is dropped if the picture or its
  `.picasa.ini` section is changed from elsewhere, including from another
  tab.

| Undone with Ctrl+Z | Reached another way |
| --- | --- |
| Browser: rotate, crop, Undo All Edits; a metadata change made in this session; rename and move | Save to Disk has Undo Save and Revert. The system trash restores deleted files. |
| Library: any change not yet saved | After Save: the item's history, Revert to Original, Undo Import |

## 10. Telling the user what is happening

- **Status bar.** What is shown and selected, and a one-line summary of
  background work.
- **Activity panel.** Every long job: reading folders, importing, saving to
  disk, converting, backing up. Each has a title, progress, a count, and
  Cancel. A finished job leaves its result, and a failed one stays until
  dismissed.
- **Notifications.** Short messages inside the window when background work
  ends or needs attention, with one action such as "Show" or "Undo".
- **Dialogs** are for three things only: choosing something before work can
  start (a folder, a library name); confirming an action with consequences
  (the first Save to Disk, Revert, Remove); and an error that stops work.
  - Buttons are verbs ("Move to Trash", "Cancel"), in the platform's order.
  - The safe choice is the default for destructive actions.
  - "Don't ask again" appears where it helps, and Preferences can bring the
    questions back, which Picasa cannot do (gui/dialogs §4.1).
- **Files and folders** are chosen with the system's dialogs, never typed.
- **Errors** say what happened, to which items, why, and what to do next. The
  technical message is under Details and can be copied.
- **Closing** a window or tab with unsaved changes asks first.

**Words.** The interface uses the user's terms. It never says repository,
commit, checkpoint, staging, or Lore, and it shows no internal ids outside a
Details section. "Stage" goes away. "Scan" becomes "Reading folders".

## 11. Preferences and library management

**Preferences** are grouped by what the user wants to change, and take effect
at once:

| Page | Settings |
| --- | --- |
| General | What opens at startup; where new libraries go; bring back confirmations |
| Appearance | Theme; thumbnail shape; caption |
| Browsing | Scroll speed, scroll acceleration, key-hold acceleration |
| Editing | JPEG quality for Save to Disk |
| Metadata | ExifTool status, and its location chosen with a file dialog |
| Advanced | Cache size and Clear Caches; diagnostics |

The scan batch size leaves Preferences, because imports no longer commit in
batches (Q8).

**Library management** leaves the single dialog. New Library and Open Library
are File commands with folder dialogs and a list of recent libraries. Rename,
Move, Back Up, and Restore are commands in the Library menu, each a short
guided step with its own progress. A library's name, location, size, and item
count are in Library ▸ Information, together with its conversion targets and
whether its imports convert
([Q17](media-capabilities-and-conversion.md#61-conversion-on-import-q17)),
and with its id under Details.

## 12. Accessibility

- Every control can be reached and used from the keyboard. F6 moves between
  the sidebar, content, and inspector. Focus is always visible.
- Every control and every tile has a name and role for screen readers, for
  example "IMG_2041.JPG, photo, 12 July 2024, 4 stars, selected". Changes in
  status are announced.
- Colours meet the contrast targets in section 4.2, and nothing is shown by
  colour alone.
- The interface follows the system's text size and reduced-motion settings.
- A test walks the interface and fails if an interactive item has no name.
  Field Notes cover a screen reader on each platform.

## 13. Readiness for translation

1.0 can ship in English, but the interface must not need rewriting to be
translated:

- every string is marked for translation, with a comment where the meaning is
  unclear;
- no sentence is built by joining pieces; counts use plural forms;
- dates, numbers, and sizes follow the user's locale;
- layouts mirror for right-to-left languages;
- a test runs the interface with lengthened placeholder text to catch
  clipped labels.

## 14. Platform conventions

| | Windows | macOS | Linux |
| --- | --- | --- | --- |
| Menu bar | In the window | System menu bar; application menu holds About, Preferences, Quit | In the window |
| Main modifier | Ctrl | Cmd | Ctrl |
| Deleted files go to | Recycle Bin | Trash | Trash |
| "Reveal" is called | Show in Explorer | Show in Finder | Show in File Manager |
| File dialogs | Native | Native | Native with the GTK platform theme; Qt's own otherwise |
| Application icon | In the executable | In the bundle | A desktop entry and icon files |

Window size, position, and layout are remembered for each window
([workspace](browser-and-library-modes.md#9-where-state-lives)).

## 15. Fluidity

These are targets. They are measured and reported, and become gates only once
stable baselines exist, as
[Increment 12](pimio-v1-implementation.md#increment-12--resilience-performance-packaging-and-release-candidate)
already requires for performance.

- Scrolling a folder whose thumbnails are cached drops no frames through
  pimio's own work.
- Every input shows a response within 100 ms.
- The viewer shows a picture at once from its thumbnail.
- Nothing on the interface thread reads a file, decodes, or calls libumm.
- Animations last 100 to 200 ms and mean something: a panel opening, a tile
  moving.

## 16. How the QML is organized

| Module | Holds |
| --- | --- |
| `Pimio.Ui` | The theme and the building blocks: buttons, panels, headers, badges, tooltips, dialogs, the keyword field, the star control, the date control |
| `Pimio.Shell` | Window, menu bar, tab strip, toolbar, status bar, activity panel, preferences |
| `Pimio.Grid` | Group headers, tiles, selection visuals, the scroll control |
| `Pimio.Viewer` | Viewer, editor tools, filmstrip |
| `Pimio.Inspector` | The inspector sections |

Rules, each enforced by a test where possible:

- No QML file reads a process-wide object. Models and services arrive as typed
  properties (BL1 removes the current ones).
- No colour value or pixel font size outside `Pimio.Ui`.
- Selection, key navigation, and scroll arithmetic live in C++ models, where
  they can be tested without a window.
- Files stay within the repository's size guideline.
- A **gallery** program shows every component in every state, in both
  schemes. It is how the look is reviewed.

## 17. How it is tested

Using the tiers in the [testing guide](../testing.md):

| Tier | Checks |
| --- | --- |
| Darkroom (no display) | The rules in section 16; command definitions; the selection model; the accessibility walk; the placeholder-text run |
| Studio (drives the real window) | Each region's behaviour: selection gestures, menus, shortcuts, drag and drop, dialogs. Screenshots of the gallery and main screens in both schemes are saved for review. They do not gate, because text renders differently on each platform. |
| Field Notes (a person) | How it looks on each OS; screen readers; the feel of a real wheel and touchpad; system dialogs; several monitors |

## 18. Increments

| ID | Delivers | Comes |
| --- | --- | --- |
| UX0 | Decisions 0015 and 0016, and a prototype of the frame, grid, viewer, and inspector with sample data on all three platforms | With BL0 |
| UX1 | `Pimio.Ui`, command definitions, the gallery, the rule tests, the application icon; today's screens restyled with no change in behaviour | After BL1, before BL2 |
| UX2 | Selection, context menus, shortcuts, tooltips, drag out; group headers and badges; the new viewer with colour-correct display; the inspector; library search and filters | After BL2, before BL4 and BL7 |
| UX3 | The editor: rotate, crop, undo and redo, compare, state line, Save to Disk and Revert | With BL5 and BL6 |
| UX4 | Activity panel and notifications; the import steps; the timeline sidebar; item history; library commands | With BL7 |
| UX5 | The accessibility pass, translation readiness, platform review, and the fluidity measurements | Before Increment 12 |

BL2 builds the frame itself (windows, tabs, menu bar, toolbar, status bar,
preferences) on UX1.

## 19. Not planned yet

These are common in photo organizers and have no increment. They are listed
so that leaving them out is a decision:

- slideshow;
- comparing two pictures side by side;
- a tray that holds pictures across folders;
- albums and virtual collections;
- printing, e-mail, and sharing;
- copying edits from one picture to others;
- matching each monitor's own colour profile;
- touch gestures.

## 20. Decisions, questions, and defaults

- **Decision 0015, interface foundation:** the control style, theme, tokens,
  icon set, and how icons are drawn.
- **Decision 0016, interaction:** the selection rules, command definitions,
  shortcuts, the undo list, and the rules for dialogs and messages.
- **Decided:** [Q19](browser-and-library-modes.md#2-maintainer-decisions). The
  theme follows the system's light or dark setting unless Preferences say
  otherwise.
- **Defaults**, used unless the maintainer objects: tiles show the whole
  picture; a selection can span folders; no tray; English only for 1.0.

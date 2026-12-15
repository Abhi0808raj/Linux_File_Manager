# File Manager — design system 0.4

Status: the 0.4 tokens are in [tokens.json](tokens.json) and compiled into the app. The [Figma library](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-972) has the 0.4 variables, text styles, 23 new icons, nine new components and four review screens (updated 2026-12-16). The app's widgets still use 0.3 construction (3 px selection bar, pill buttons) until each screen is revisited. Some Figma work is still open; see [Still to do in Figma](#still-to-do-in-figma). Exact node and variable IDs are in [figma-state.json](figma-state.json); check results are in [figma-validation.json](figma-validation.json), which still describes 0.3.

| Where | What |
|---|---|
| Page 01 · [Foundations](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-972) | Color roles (Light and Dark), type, spacing and radius, density, elevation, interaction states, icons, contrast |
| Page 01 · [Component review · Light](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=7-1021) / [Dark](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=70-2597) | Every comfortable variant of every set as a captioned linked instance; Dark is the same board with the Dark mode set |
| Page 01 · Components sections | Main components grouped as Icons, Actions, Inputs & selection, Navigation, Files, Menus & overlays, Feedback & status |
| Page 01 · [Components · 0.4 additions](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=152-2934) | The nine components new in 0.4 (see [New in 0.4](#new-in-04-built-in-figma-not-yet-in-the-app)) |
| Page 02 · Workspace patterns | Four 0.3 screens (one Dark) and four 0.4 review screens (Home, Folder and context menu, Settings, Home · Dark), all built from instances |
| Page 03 · Complete flows & preferences | 36 flow and settings frames; start at `FM / START HERE · v0.3` |

### Still to do in Figma

- The Settings page is a review screen, not a component.
- The details list has no Size column and no relative-date tooltip. The folder screen's column headers are plain text, not FM / Column header instances.
- Tag colors are not tokens. The Tag card dot is overridden per instance with existing roles.
- The older cards, menus and dialogs still sit on `surface-container`, not `surface-container-high`.
- FM / Icon button is still 40 px in comfortable density; the tokens say controls are 32.
- The 41 unused 0.3 primitives are still in the file.
- The Foundations sheet, the captions on the two component review boards and the 36 page 03 flow frames pick up the new colors and sizes through the variables, but their text and layouts were not revised for 0.4.
- Contrast ratios were not re-checked inside Figma.
- [figma-validation.json](figma-validation.json) still describes 0.3.

Figma's version history has three named versions: "Design system 0.3 (before the 0.4 token update)" (the restore point), "Design system 0.4 tokens…" and "Design system 0.4 components and review screens".

## Changes since 0.3

- **Neutral surfaces** replace the blue-tinted ones. Greys carry the structure; color is kept for meaning.
- **Surface roles re-assigned** (see [Color roles](#color-roles)): `surface` is the file list and page content, `surface-container` is window chrome, `surface-container-high` is raised content.
- **New roles:** `on-surface-muted` (a third text strength) and `selection` (the selected-item fill).
- **Selection fill** is `selection`, not `primary-container`. The accent is only the selection mark.
- **Accent used sparingly:** switches, links, focus ring, selection mark, progress and usage bars.
- **Density:** rows 48 / 32 → 32 / 24, controls 40 / 32 → 32 / 28, nav items 44 / 36 → 36 / 28.
- **Radius:** small 4 → 6, dialog 24 → 16.
- **State layers:** hover 8 % → 6 %, pressed 12 % → 10 %.
- **Type scale reduced:** Display 48 / 56 Bold → 28 / 36 Medium; Headline 32 / 40 → 20 / 28; Title 22 / 28 → 16 / 24; Subtitle 16 / 24 → 14 / 20. Body, Label and Caption are unchanged.
- **No token renamed or removed.** Code that reads tokens by name keeps working.

Migration: cards, menus and dialogs move from `surface-container` to `surface-container-high`. Progress tracks, thumbnail backgrounds and neutral badges move from `surface-container-high` to an `on-surface` 12% layer; the app still paints them with `surface-container-high` (two progress bars in the stylesheet, the file tile, a settings control and the state-panel icon badge), where they are close to invisible in Light until that is changed. Window chrome and the sidebar use `surface-container`. The file list and page content use `surface`.

## Direction

The visual language follows the open-source file manager [rustyfiles](https://github.com/gelenmedya/rustyfiles) (MIT). We follow its design language only. We do not use its name, its logo or its glass and translucent materials.

Five principles:

1. **Neutral surfaces.** Grey layers separate the window, the content and raised items.
2. **Text in three strengths.** `on-surface` for content, `on-surface-variant` for secondary text, `on-surface-muted` for labels and hints.
3. **Quiet selection with an accent mark.** A grey `selection` fill, with a `primary` mark that shows which item is selected.
4. **Sparing accent.** `primary` appears only where it means something: switches, links, focus, selection mark, progress.
5. **Dense rows, radius 8.** Desktop-height rows and controls; corners centre on `radius/medium`.

What we keep that the reference lacks: a visible focus ring, error, warning and success roles, checked contrast for every text pair, and a selection mark that does not rely on fill alone.

Roboto stays bundled with the app. Error, warning and success always pair color with text or an icon.

## Tokens

The token source of truth is [tokens.json](tokens.json). It is compiled into the app and read by name. Every token also has WEB code syntax `var(--fm-<path>)`, e.g. `color/primary` → `var(--fm-color-primary)`.

tokens.json now has 28 color roles. The Figma variables match it: 147 in three collections.

| Collection | Modes | Variables | Contents |
|---|---|---|---|
| `FM / Primitives` | Value | 86 | `palette/<hex>` raw colors; no scopes (hidden from pickers). 43 are the 0.4 neutrals; the other 41 are 0.3 primitives that no color role uses any more but are still in the file |
| `FM / Color` | Light, Dark | 28 | Semantic roles, each an alias of a primitive per mode |
| `FM / Metrics` | Value | 33 | space, radius, density, focus, selection, motion |

### Color roles

| Role | Light | Dark | Use |
|---|---|---|---|
| `surface` | #FFFFFF | #1A1A1A | File list and page content |
| `surface-container` | #F3F3F3 | #202020 | Window, sidebar, tab bar, address bar, command bar, status bar |
| `surface-container-high` | #F9F9F9 | #2C2C2C | Cards, tiles, menus, dialogs. Not for tracks or neutral badges: use `on-surface` at 12% as a separate layer, so they stay visible on a card |
| `scrim` | #000000 | #000000 | Dims the window behind modal dialogs (applied at 32%) |
| `on-surface` | #191919 | #F1F1F1 | Primary text and icons |
| `on-surface-variant` | #525252 | #BABABA | Secondary text, metadata, default icon color |
| `on-surface-muted` | #6B6B6B | #9A9A9A | Section labels, shortcuts, placeholder actions such as "Calculate size"; never body text |
| `outline` | #858585 | #808080 | Borders that must be seen: outlined buttons, fields, selects, switch track, pane-divider grip |
| `outline-variant` | #E0E0E0 | #3A3A3A | Decorative dividers and edges only: menu border and separators, breadcrumb, pane divider line |
| `selection` | #E2E2E2 | #333333 | Selected rows, tiles and navigation items, focused or not |
| `primary` | #005FB8 | #60CDFF | Switches on, links, focus ring, selection mark, progress and drive-usage bars, sidebar place icons |
| `on-primary` | #FFFFFF | #0A0A0A | Content on primary |
| `primary-hover` | #0056A6 | #88DAFF | Filled primary button, hover |
| `primary-pressed` | #004C93 | #A8E4FF | Filled primary button, pressed |
| `primary-container` | #DBE9F5 | #29414C | Tonal buttons only, and the drop-target fill |
| `on-primary-container` | #00315F | #D6F1FF | Content on primary-container |
| `error` | #C42B1C | #FF99A4 | Error text and borders, Danger button, destructive menu items |
| `on-error` | #FFFFFF | #0A0A0A | Content on error |
| `error-container` | #FDE7E9 | #442726 | Error cards, access-error badge |
| `on-error-container` | #5C1310 | #FFD9DD | Content on error-container |
| `success` | #0F7B0F | #6CCB5F | Success text and icons |
| `success-container` | #DFF6DD | #393D1B | Success badge |
| `warning` | #7A5200 | #FCE100 | Warning text and icons |
| `warning-container` | #FFF4CE | #433519 | Warning notice and badge |
| `on-warning-container` | #3D2900 | #FFF4CE | Content on warning-container |
| `inverse-surface` | #2C2C2C | #F1F1F1 | Tooltip, toast |
| `inverse-on-surface` | #F1F1F1 | #1A1A1A | Content on inverse-surface |
| `inverse-primary` | #60CDFF | #005FB8 | Toast action |

Contrast: 32 pairs × 2 modes, all passing. Minimum text ratio 4.76:1 (success on success-container, Light); `on-surface-muted` is at least 4.80:1 (on surface-container, Light). Minimum non-text ratio 3.33:1 (outline on surface-container, Light) against the 3:1 target. The ratios are recomputed from tokens.json and not yet cross-checked in Figma. See [contrast-report.json](contrast-report.json).

### Typography

All Roboto, tracking 0. Use styles, never raw sizes.

| Style | Weight | Size / line | Use |
|---|---|---|---|
| `FM / Display` | Medium | 28 / 36 | Empty-state hero |
| `FM / Headline` | Medium | 20 / 28 | Page titles (Settings, a settings category) |
| `FM / Title` | Medium | 16 / 24 | Dialog and pane titles |
| `FM / Subtitle` | Medium | 14 / 20 | Section headings (Quick access, Drives, Startup) |
| `FM / Body` | Regular | 14 / 20 | File names, list cells, paragraphs |
| `FM / Label` | Medium | 14 / 20 | Buttons, tabs, menu items, navigation |
| `FM / Caption` | Regular | 12 / 16 | Metadata, shortcuts, helper and error text |

### Spacing, radius, density

- **Space** (`space/*`, scope Gap): 0, 2, 4, 8, 12, 16, 20, 24, 32, 40, 48, 64. All component padding and gaps are bound; no off-scale values remain.
- **Radius** (`radius/*`): none 0 · small 6 (checkbox, buttons, fields, search box, context-menu rows) · medium 8 (cards, tiles, setting rows, tabs, preview image) · large 12 (context menu, toast) · panel 16 (window-inset content card, documentation panels) · dialog 16 (Dialog) · pill 999 (switches, select control, address bar, selected sidebar item, badges, usage bars).
- **Density** (`density/<mode>/*`): Comfortable is the default; Compact is a user setting that changes heights only.

| | rowHeight | controlHeight | navHeight |
|---|---|---|---|
| Comfortable | 32 | 32 | 36 |
| Compact | 24 | 28 | 28 |

### Window layout

Fixed sizes for the main window. These are a spec only; they are not yet tokens.

| Part | Size |
|---|---|
| Tab bar | 40 high (compact 32) |
| Address row | 48 high (compact 40) |
| Command bar | 44 high (compact 38) |
| Column header | 32 high |
| Status bar | 32 high |
| Sidebar | 232 wide (min 160, max 420) |
| Preview pane | 300 wide (min 220, max 720) |
| Content card | Inset 8 from the window's right and bottom edges, radius `panel` |

### Elevation

One level: `FM / Elevation / Overlay` (drop shadow 0 8, blur 24, black 18%). It is used by Context menu, Toast and Dialog. Everything else is flat and separated by surface-container tones and outline-variant borders; context menus also carry a 1 px outline-variant border so they stay distinct in Dark mode.

### Interaction tokens

| Token / rule | Value |
|---|---|
| `focus/ring-width`, `focus/ring-offset` | 2 px `primary` ring, 2 px outside the control edge, corners follow the control |
| `selection/indicator-width` | 3 px `primary` leading bar (bottom bar on tabs) |
| Hover | Overlay of the content color at 6%; Filled Primary uses `primary-hover` instead |
| Pressed | Same overlay at 10%; Filled Primary uses `primary-pressed` |
| Disabled | Container `on-surface` 12%, content `on-surface` 38%; not focusable |
| Selected | `selection` fill + 3 px `primary` bar today. When rows are rebuilt this becomes a 1 px `primary` border at 55% on a rounded row. Window inactive: same fill with an `on-surface-variant` mark |
| Drop target | `primary-container` fill + dashed `primary` border |
| Cut | Icon at 38%; text keeps full contrast because cut items remain operable |
| `motion/duration/*` | short 100 ms (state layers, checkbox, switch) · medium 200 ms (menus, tooltips, tab indicator, selection) · long 300 ms (dialogs, toasts, panes) |
| `motion/easing/*` | standard `cubic-bezier(0.2, 0, 0, 1)` for entering/moving · exit `cubic-bezier(0.3, 0, 1, 1)` for leaving. Reduced motion sets durations to 0 except progress bars |

## Component inventory

This table lists the 27 sets documented for 0.3. Five more sets were added to Figma after those docs and are not in the table: Dropdown button, View toggle, Location bar, App toolbar and Operation status (IDs in [figma-state.json](figma-state.json)); Context menu also has a seventh state, New. With the 0.4 additions the library now has 38 component sets, 243 variants, 3 single components and 56 icons. "Comfortable/compact" means a `Density` axis. Text properties are editable on instances; text not listed is variant content (state-specific wording) and is edited directly on the instance.

| Set | Variants | Axes | Properties |
|---|---|---|---|
| **Actions** | | | |
| Button / Filled | 20 | Tone (Primary, Danger) × Density × State (Default, Hover, Pressed, Focus, Disabled) | Label |
| Button / Tonal | 10 | Density × State (same five) | Label |
| Button / Outlined | 10 | Density × State | Label |
| Button / Text | 10 | Density × State | Label |
| Icon button | 10 | Density × State | Icon (swap) |
| **Inputs & selection** | | | |
| Field | 10 | Density × State (Default, Hover, Focus, Error, Disabled) | Value, Message, Leading icon |
| Select | 10 | Density × State (Default, Hover, Focus, Open, Disabled) | Value |
| Checkbox | 8 | State (Off, On, Mixed, Disabled, Off + Focus, On + Focus, Mixed + Focus, On + Disabled) | — |
| Radio option | 5 | State (Off, On, Off + Focus, On + Focus, Disabled) | Label |
| Switch | 6 | State (Off, On, Off + Focus, On + Focus, Disabled, On + Disabled) | — |
| Setting row | 2 | State (Switch, Select) | Label, Description |
| **Navigation** | | | |
| Navigation item | 12 | Density × State (Default, Hover, Selected, Focus, Selected + Focus, Drop target) | Icon, Label |
| Tab | 10 | Density × State (Default, Active, Hover, Focus, Active + Focus) | Icon, Label |
| Breadcrumb | 3 | State (Default, Editing, Error) | Segment 1, Segment 2, Current, Path, Message, Show segment 1, Show segment 2 |
| Pane divider | 4 | State (Default, Hover, Focus, Dragging) | — |
| **Files** | | | |
| File row | 20 | Density × State (Default, Hover, Selected, Focus, Selected + Focus, Selected + Unfocused, Cut, Cut + Selected, Drop target, Rename) | Icon, Name, Kind, Modified |
| File tile | 7 | State (Default, Hover, Selected, Focus, Selected + Focus, Cut, Drop target) | Icon, Name, Detail |
| Column header | 9 | Sort (None, Ascending, Descending) × State (Default, Hover, Focus) | Label |
| **Menus & overlays** | | | |
| Menu item | 20 | Type (Action, Destructive, Submenu, Checkbox, Radio) × State (Default, Hover, Focus, Disabled) | Label, Shortcut, Checked, Indicator column, Show icon (off by default), Icon (swap) |
| Context menu | 6 | State (File, Folder, Selection, Background, Location, Tab) | — |
| Tooltip | 1 | State (Default) | Label |
| Toast | 3 | State (Undo, Success, Error) | — |
| Dialog | 3 | State (Conflict, Destructive, Input) | — |
| **Feedback & status** | | | |
| Status badge | 4 | State (Neutral, Success, Warning, Error) | — |
| Progress | 5 | State (Preparing, Running, Paused, Complete, Error) | — |
| State panel | 4 | State (Loading, Empty, No results, Access error) | — |
| Plugin card | 3 | State (Enabled, Disabled, Incompatible) | Name, Description, Details |

Each set's Figma description holds its full usage rules. The key rules:

- **Buttons:** one Filled action per view. Danger is only for confirming an irreversible action and is paired with a Text "Cancel" that receives initial focus. Tonal keeps its color on hover (on-primary-container layer).
- **Icon button:** requires an accessible name and a matching tooltip; 40 / 32 px (Figma still 40 in comfortable; the token control height is 32 / 28).
- **Field:** Error keeps the typed value, adds a trailing error icon and a message line below; the message is announced with the field.
- **Select vs Radio option:** Radio for up to four options shown in full; Select for five or more. Select's Open state uses Menu item Type=Radio rows.
- **Checkbox:** 18 px box in a 24 px target, always with a clickable label. **Switch** applies immediately and always sits in a Setting row.
- **Navigation item, Tab, File row, File tile:** selection and focus are independent states; selection never relies on color alone (bar, indicator or check badge).
- **Breadcrumb:** Ctrl+L or a click on empty space switches to Editing; Error shows the message below the bar (component grows from 40 to 60 px; 0.3 size, not revised).
- **Pane divider:** 24 px hit area; Left/Right resize in 16 px steps; Home/End collapse a pane.
- **Column header:** Enter or click cycles Ascending → Descending; exposes the sort state.
- **Menu item / Context menu:** turn on Indicator column for every row in a menu that has a Checkbox or Radio row. Destructive (error label) is for recoverable actions such as Move to Trash. Plugin actions appear above the Trash group only when they apply.
- **Tooltip:** after 500 ms hover or immediately on keyboard focus; never interactive.
- **Toast:** auto-dismisses after 6 s, except while focused or hovered; Error stays until dismissed; one action at most.
- **Dialog:** focus is trapped and returns to the invoking control; Escape cancels; the confirming action is last.
- **Progress:** Error keeps what succeeded and offers Retry failed and Show details.
- **State panel:** every state names what happened and offers the next step (Cancel, New folder, Clear search, Go to Home); Access error is visually distinct from Empty.
- **Plugin card:** always shows source and verification ("Not verified" unless the publisher is verified); Incompatible explains why and offers Update instead of a dead-end disabled button.

### New in 0.4 (built in Figma, not yet in the app)

Nine components in the "Components · 0.4 additions" section on page 01.

| Component | Variants | Axes | Properties |
|---|---|---|---|
| Home tile | 3 | State (Default, Hover, Focus) | Label, Icon |
| Drive card | 3 | State (Default, Hover, Nearly full) | Name |
| Tag card | 2 | State (Default, Hover) | Name, Count |
| Sidebar section header | 2 | State (Expanded, Collapsed) | Label |
| Setting card | 3 | Control (Switch, Select, Button) | Title, Description, Show description, Icon |
| Address bar | 2 | State (Default, Focus) | Parent, Current |
| Menu action row | single component | — | — |
| Command bar | single component | — | — |
| Context menu / File 0.4 | single component | — | — |

Navigation item, File row, File tile and Tab now use `selection` for the selected fill and `on-surface` for its content.

The written specs:

1. **Home tile (Quick access).** A card with radius 8 on `surface-container-high` and an `outline-variant` border. A 24 px icon in `primary` sits top-left, with a Label below. Hover adds a 6% state layer. Tiles sit in a grid of equal-width tiles with a 12 px gap. Keyboard: arrow keys move between tiles; Enter opens.
2. **Drive card.** Icon, name (Body), a usage bar and a size line. The usage bar is a 4 px pill: track `on-surface` at 12%, fill `primary`. Over 90% full the fill is `error`, and the text says so too. The size line reads "232 GB free / 460 GB" in Caption, `on-surface-variant`. Keyboard: focusable as one item; Enter opens the drive.
3. **Tag card.** A 10 px color dot, the tag name and an item count. The dot color is never the only label; the name is always shown. Tag colors are not tokens yet; in Figma the dot is overridden per instance with existing roles.
4. **Sidebar section.** A header at Caption size, Medium weight, in `on-surface-muted`, with a collapse chevron. Items are Navigation items. The selected item is a pill with the `selection` fill. Drives show a 2 px usage line under the name. Keyboard: Enter or Space on the header collapses or expands it.
5. **Command bar.** 44 px high, inside the content card. A "New" menu button comes first, then icon buttons: cut, copy, paste, rename, share, delete, properties. A divider follows, then right-aligned toggles for filter, sort, layout and the preview pane. Actions that do not apply are disabled at 38%, never hidden. Each icon button has an accessible name and a tooltip.
6. **Address bar.** A pill, 36 px high in the 48 px row. A home icon, then breadcrumb segments separated by chevrons; the current segment is in Label weight. Search and terminal buttons sit at the trailing end. A click on empty space or Ctrl+L edits the path.
7. **Context menu action row.** The first row holds icon buttons: cut, copy, paste, rename, share, delete, properties, each with a tooltip and an accessible name. A separator follows, then icon-led Menu items: 16 px icon, label, and a trailing shortcut in `on-surface-muted` or a submenu chevron. `outline-variant` separators divide the groups. The menu sits on `surface-container-high`, radius `large`, with Overlay elevation. Keyboard: as for menus; the icon row is reached with the arrow keys like any other row.
8. **Setting card row.** One card per setting, at least 56 px high. A leading 20 px icon in `on-surface-variant`, a title (Body) and an optional description (Caption, `on-surface-variant`), then a trailing control: Switch, Select pill or Outlined button. For a switch, the whole row is the click target. Section headings use Subtitle. Keyboard: Tab reaches the control; Space toggles a switch.
9. **Settings page.** Not a component: in Figma it is only a review screen (`FM / 0.4 · Settings`). A page in a tab, not a dialog. The left column has the Headline "Settings", a search field and a category list of Navigation items. The right column has the category title in Headline and its Setting card rows. An "Experimental" Status badge can follow a category name. Keyboard: arrow keys move in the category list; Tab moves on to the rows.
10. **Details row (update to File row).** Not built: Figma still has the 0.3 File row, with no Size column and no relative dates. 32 / 24 px high. A 16 px icon, the name, then Date modified, Type and Size columns. Size is right-aligned. Recent dates are shown relatively ("12 h ago"), with the full date in the tooltip. States and keyboard are those of File row.

## Construction rules

- Components bind every fill, stroke, radius, padding and gap to a variable, and every text layer uses an `FM /` text style.
- **State layers are layers.** A translucent paint on a variable-bound fill does not reliably propagate to instances, so hover/pressed/disabled overlays are an absolutely positioned `State layer` (or `Border layer`) child. It carries the bound color at 100% with the opacity on the layer. Leaf content (text, icons) uses layer opacity. Do not reintroduce paint-opacity on bound paints.
- The **focus ring** is a separate `Focus ring` layer at a −4 px inset with a 2 px inside stroke, so it never changes the control's size. Containers that host focusable children do not clip content.
- Auto-layout frames do not include strokes in layout, so borders and focus states never shift content.
- Use instance properties and icon swaps; do not detach. Keep construction components outside review frames.

## Workspace and plugin rules

- Single pane and tabs form the default workspace. Split view is an explicit user choice.
- The path and active pane remain identifiable. Selecting a file must not silently switch panes; the inactive pane shows Selected + Unfocused.
- The preview area is a host surface. A plugin supplies preview content; it does not rearrange the main workspace.
- Plugin actions appear in a context menu or actions area only when applicable. Explain unavailable actions where useful.
- Plugin settings use the same field, switch, select and validation patterns as application settings.
- Install/enable/disable/compatibility states are distinct. Do not imply that an enabled plugin is sandboxed or verified.
- Reset appearance/layout is available alongside customization settings.

## Interaction and accessibility

- **Focus vs selection:** arrow keys move focus; Space toggles selection; Shift/Ctrl extend it. Ring and bar can appear together, separately or not at all.
- **Menus:** arrows move, Enter activates, Right/Left open and close submenus, Escape closes. Shift+F10 or the Menu key opens the context menu for the focused item, and focus returns to it on close.
- **Dialogs:** modal dialogs trap focus, start on the safest action (Cancel on destructive dialogs), close on Escape and return focus to the invoking control.
- **Sizing:** rows 32 / 24 px, controls 32 / 28 px, nav items 36 / 28 px. Targets never shrink below 24 × 24 px.
- Theme, density and pane layout are independent settings.
- On macOS adapt shortcuts to Command; on Linux and Windows use platform conventions.
- Long file names truncate in rows and tabs with the full name in a tooltip or Properties. Error messages and destructive consequences are never truncated.
- Disabled content (38%) is exempt from contrast requirements but is never the only way to learn why an action is unavailable.

## Qt mapping

[tokens.json](tokens.json) is compiled into the app as a resource and read by name by the theme loader, which builds the QPalette, the QSS and widget metrics from it. Figma's WEB code syntax is a design-token reference, not evidence that Qt QSS supports CSS custom properties. No Code Connect binding is claimed for Qt/C++.

## Sources

- [rustyfiles](https://github.com/gelenmedya/rustyfiles) and its [themes documentation](https://github.com/gelenmedya/rustyfiles/blob/main/docs/themes.md)
- [WCAG 2.2](https://www.w3.org/TR/WCAG22/)
- [Qt accessibility](https://doc.qt.io/qt-6/accessible.html)
